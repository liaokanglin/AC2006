/*************************************************************************************************/
/*!
*  \file      le_audio_source_node.c
*
*  \brief
*
*  Copyright (c) 2011-2023 ZhuHai Jieli Technology Co.,Ltd.
*
*/
/*************************************************************************************************/
#include "app_config.h"
#include "jlstream.h"
#include "sync/audio_syncts.h"
#include "le_audio_stream.h"
#include "le_audio_tx.h"
#include "effects/effects_adj.h"
#include "tech_lib/jla_ll_codec_api.h"
#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
#include "bt_tx_channel.h"
#endif

#define LE_AUDIO_TX_SOURCE      0
#define LE_AUDIO_LOCAL_SOURCE   1

#define LE_AUDIO_PCM_BUFFER_TIME 50 // ms

static int get_le_audio_source_buffer_delay_time(void *iport, void *ch);

struct le_audio_source_syncts {
    u8 start;
    void *syncts;
    u32 timestamp;
    struct list_head entry;
};

struct le_audio_source_context {
    void *le_audio;
    int sample_rate;
    u32 coding_type;
    struct list_head syncts_list;
    spinlock_t lock;
    u32 local_time;
    u32 le_audio_time;
    char name[16];
#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    void *tx_stream;          // dual stream handle (this path bypasses le_audio_tx)
#endif
#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    void *tx_ch;              // bt_tx_channel sub-channel handle
    u8 has_encoder;           // fmt_nego 中记录上游是否存在 encoder
    u8 stream_start;          // sync start 对齐完成标志
    u16 tx_pcm_frames;        // 每 tick 对应的 PCM 帧数
#endif
};

struct le_audio_source_iport {
    u8 attribute;
    u8 channel_mode;
    u32 coding_type;
    int sample_rate;
    u32 bit_rate;
    u16 frame_dms;
    u16 frame_len;
    u8 bit_width;
};

static int le_audio_source_bind(struct stream_node *node, u16 uuid)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)node->private_data;

    if (!ctx) {
        return -ENOMEM;
    }

    spin_lock_init(&ctx->lock);
    INIT_LIST_HEAD(&ctx->syncts_list);
    /*
     *获取配置文件内的参数,及名字
     * */
    int len = jlstream_read_node_config(hdl_node(ctx)->uuid, hdl_node(ctx)->subid, NULL, 0, ctx->name);
    if (!len) {
        printf("%s, read node data err !\n", __FUNCTION__);
        return 0 ;
    }
    printf("%s, read node cfg succ :%s, %d \n", __FUNCTION__, ctx->name, len);
    return 0;
}

extern uint32_t bb_le_clk_get_time_us(void);
static int le_audio_source_frame_timestamp_handler(struct le_audio_source_context *ctx, struct stream_frame *frame)
{
#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    // Sync start: 音频帧时间戳与 tx 时间对齐
    if (!ctx->has_encoder && !ctx->stream_start) {
        if (!(frame->flags & FRAME_FLAG_TIMESTAMP_ENABLE) || list_empty(&ctx->syncts_list)) {
            ctx->stream_start = 1;
            return 1;
        }

        u32 buffered_time = (u64)bt_tx_channel_buffered_pcms(ctx->tx_ch) * 1000000
                            / ctx->sample_rate * TIMESTAMP_US_DENOMINATOR;
        u32 now_time = audio_jiffies_usec() * TIMESTAMP_US_DENOMINATOR + buffered_time;

        int diff = frame->timestamp - now_time;
        diff /= TIMESTAMP_US_DENOMINATOR;

        // 差值 < 0 或 > 缓冲区时间，表示时间戳异常，直接开始
        if (diff < 0 || diff > LE_AUDIO_PCM_BUFFER_TIME * 1000) {
            ctx->stream_start = 1;
            return 1;
        }

        int silence_len = (u64)diff * ctx->sample_rate / 1000000 * 2;
        int wlen = bt_tx_channel_write_silence(ctx->tx_ch, silence_len);
        int unsend = bt_tx_channel_get_unsend_frames(ctx->tx_ch);
        bt_tx_channel_add_overflow(ctx->tx_ch, wlen / 2 + unsend * ctx->tx_pcm_frames);
        printf("le audio tx sync [%s]: silence_len=%d, wlen=%d, time_diff=%dus",
               os_current_task(), silence_len, wlen, diff);
        if (silence_len <= wlen) {
            ctx->stream_start = 1;
            return 1;
        }

        return 0;
    }
#endif

    // syncts latch（所有路径，每节点仅一次）
    if (!(frame->flags & FRAME_FLAG_TIMESTAMP_ENABLE)) {
#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
        if (!ctx->has_encoder) {
            return 1;
        }
#endif
        return 0;
    }

    struct le_audio_source_syncts *node;
    int time_diff = 0;
    spin_lock(&ctx->lock);
    list_for_each_entry(node, &ctx->syncts_list, entry) {
        if (node->start) {
            continue;
        }
        time_diff = frame->timestamp - node->timestamp;
        if (time_diff >= 0) {
            sound_pcm_syncts_latch_trigger(node->syncts);
            node->start = 1;
            int frame_latency = frame->timestamp - (audio_jiffies_usec() * TIMESTAMP_US_DENOMINATOR);
            u32 start_time = (bb_le_clk_get_time_us() + (frame_latency / TIMESTAMP_US_DENOMINATOR)) & 0xfffffff;
            le_audio_tx_set_start_time(ctx->le_audio, start_time);
            printf("--le audio tx syncts start : %u, %u, %d, %u--\n", frame->timestamp, node->timestamp, frame_latency / TIMESTAMP_US_DENOMINATOR, start_time);
        }
    }
    spin_unlock(&ctx->lock);

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    if (!ctx->has_encoder) {
        return 1;
    }
#endif
    return 0;
}

// 公共 syncts 处理
static void le_audio_syncts_process(struct le_audio_source_context *ctx,
                                    int pcm_frames, u32 tx_timestamp)
{
    struct le_audio_source_syncts *node;

    spin_lock(&ctx->lock);
    list_for_each_entry(node, &ctx->syncts_list, entry) {
        if (!node->start) {
            if (audio_syncts_support_use_trigger_timestamp(node->syncts)) {
                u32 timestamp;
                u8 enable = audio_syncts_get_trigger_timestamp(node->syncts, &timestamp);
                if (!enable) {
                    continue;
                }
            }
            node->start = 1;
            sound_pcm_syncts_latch_trigger(node->syncts);
        }
        sound_pcm_update_frame_num(node->syncts, pcm_frames);
        if (audio_syncts_latch_enable(node->syncts)) {
            sound_pcm_update_frame_num_and_time(node->syncts, 0, tx_timestamp, pcm_frames);
        }
    }
    spin_unlock(&ctx->lock);
}

// LE Audio tick/callback
// =====================================================================
#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
// bt_tx_channel tick → 时间转换 → syncts
static void le_audio_bt_tx_callback(void *priv, u32 pcm_frames, u32 time)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)priv;

    // bt_tx_channel 透传的时间戳
    u32 tx_timestamp = ctx->local_time + ((time - ctx->le_audio_time) & 0xfffffff);
    ctx->local_time = tx_timestamp;
    ctx->le_audio_time = time;

    le_audio_syncts_process(ctx, pcm_frames, tx_timestamp);
}

// has_encoder: le_audio_tx tick → syncts
static int le_audio_enc_tick_handler(void *priv, int period, u32 send_timestamp)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)priv;

    int pcm_frames = period * ctx->sample_rate / 1000000;
    u32 tx_timestamp = ctx->local_time + ((send_timestamp - ctx->le_audio_time) & 0xfffffff);
    ctx->local_time = tx_timestamp;
    ctx->le_audio_time = send_timestamp;

    le_audio_syncts_process(ctx, pcm_frames, tx_timestamp);
    return 0;
}
#endif

static void le_audio_source_handle_frame(struct stream_iport *iport, struct stream_note *note)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;
    struct stream_frame *frame;
    int wlen;

    while (1) {
        frame = jlstream_pull_frame(iport, note);
        if (!frame) {
            break;
        }

        int ret = le_audio_source_frame_timestamp_handler(ctx, frame);

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
        if (!ctx->has_encoder) {
            if (!ret) {
                // sync start 未完成，跳过
                jlstream_return_frame(iport, frame);
                break;
            }
        }
        if (ctx->has_encoder) {
            wlen = le_audio_tx_write(ctx->le_audio,
                                     frame->data + frame->offset,
                                     frame->len - frame->offset,
                                     hdl->attribute == LE_AUDIO_TX_SOURCE ? LE_AUDIO_WRITE_TX  : LE_AUDIO_WRITE_PLAY);
        } else {
            wlen = bt_tx_channel_write(ctx->tx_ch,
                                       frame->data + frame->offset,
                                       frame->len - frame->offset, 0);
        }
#else
        wlen = le_audio_tx_write(ctx->le_audio,
                                 frame->data + frame->offset,
                                 frame->len - frame->offset,
                                 hdl->attribute == LE_AUDIO_TX_SOURCE ? LE_AUDIO_WRITE_TX : LE_AUDIO_WRITE_PLAY);
#endif
        frame->offset += wlen;
        if (frame->offset < frame->len) {
            jlstream_return_frame(iport, frame);

            note->state |= NODE_STA_OUTPUT_BLOCKED;
            break;
        }

        jlstream_free_frame(frame);
    }
}

static void le_audio_usec_to_local_usec(struct le_audio_source_context *ctx)
{
    local_irq_disable();
    ctx->local_time = audio_jiffies_usec();
    ctx->le_audio_time = bb_le_clk_get_time_us();
    local_irq_enable();
    /*printf("local le audio switch init : %d, %d\n", ctx->local_time, ctx->le_audio_time);*/
}

static int le_audio_tx_tick_handler(void *priv, int period, u32 send_timestamp)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)priv;

    int pcm_frames = period * ctx->sample_rate / 1000000;
    u32 tx_timestamp = ctx->local_time + ((send_timestamp - ctx->le_audio_time) & 0xfffffff);
    ctx->local_time = tx_timestamp;
    ctx->le_audio_time = send_timestamp;

    le_audio_syncts_process(ctx, pcm_frames, tx_timestamp);
    return 0;
}

static void le_audio_source_open_iport(struct stream_iport *iport)
{
#if CONFIG_JLSTREAM_VERSION == 1
    iport->handle_frame = le_audio_source_handle_frame;
#endif
}

static void le_audio_source_close_iport(struct stream_iport *iport)
{
}

static void le_audio_source_set_bt_addr(struct stream_iport *iport, int arg)
{
    /* struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data; */
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;

    ctx->le_audio = (void *)arg;
    le_audio_tx_init(ctx->le_audio, LE_AUDIO_TX_INIT_RX);

}

// JLA_V2 头部长度
static u16 le_audio_get_head_len(struct stream_iport *iport)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;

    if (hdl->coding_type != AUDIO_CODING_JLA_V2) {
        return 0;
    }

    int feature = 0;
    struct stream_fmt *in_fmt = &iport->prev->fmt;
    iport->prev->node->adapter->ioctl(iport->prev->node->iport,
                                      NODE_IOC_GET_MUX_INFO, (int)&feature);
    if (feature & JLA_V2_FRAME_MUX_NPLC_IN_HEAD) {
        return JLA_V2_MUX_HEAD_LEN * AUDIO_CH_NUM(in_fmt->channel_mode);
    }
    return 0;
}

// ENCODER 上游: 打开 TX 流 + 注册 tick
static void le_audio_source_tx_start(struct le_audio_source_context *ctx,
                                     struct le_audio_source_iport *hdl,
                                     struct stream_iport *iport,
                                     int (*tick_cb)(void *, int, u32))
{

    if (iport->prev->node->uuid == NODE_UUID_ENCODER) {
        hdl->attribute = LE_AUDIO_TX_SOURCE;
        u16 head_len = le_audio_get_head_len(iport);
        r_printf("le audio tx encoder start...\n");
        le_audio_tx_start(ctx->le_audio, LE_AUDIO_TX_START_TX,
                          hdl->coding_type, hdl->sample_rate, head_len, 0);
        le_audio_tx_set_tick(ctx->le_audio, ctx, tick_cb, 0);
        le_audio_tx_sync_time(ctx->le_audio, &ctx->local_time, &ctx->le_audio_time);
    } else {
        hdl->attribute = LE_AUDIO_LOCAL_SOURCE;
        r_printf("le audio tx local play start...\n");
        le_audio_tx_start(ctx->le_audio, LE_AUDIO_TX_START_LOCAL,
                          hdl->coding_type, hdl->sample_rate, 0,
                          AUDIO_CH_NUM(hdl->channel_mode));
    }
}

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
// 非 ENCODER: bt_tx_channel open → prepare → start
static int le_audio_start_bt_tx(struct le_audio_source_context *ctx,
                                struct le_audio_source_iport *hdl)
{
    struct encoder_fmt fmt = {
        .sample_rate = hdl->sample_rate,
        .ch_num      = AUDIO_CH_NUM(hdl->channel_mode),
        .bit_width   = hdl->bit_width,
        .frame_dms   = hdl->frame_dms,
        .bit_rate    = hdl->bit_rate,
#if (LE_AUDIO_CODEC_TYPE == AUDIO_CODING_JLA_V2) && (TCFG_JLA_V2_PLC_TYPE == JLA_V2_PLC_JL_ADVANCED_MODE)
        .nplc_mode = JLA_V2_FRAME_MUX_NPLC_IN_HEAD,
#endif
    };

    r_printf("le audio source fmt, coding_type : 0x%x, sample_rate=%d, ch_num=%d, frame_dms=%d, bit_rate=%d\n", ctx->coding_type,
             hdl->sample_rate, AUDIO_CH_NUM(hdl->channel_mode), hdl->frame_dms, hdl->bit_rate);
    ctx->tx_ch = bt_tx_channel_open(ctx->le_audio, LE_AUDIO_PCM_BUFFER_TIME,
                                    ctx->coding_type, &fmt, BT_LE_AUDIO_TYPE);
    if (!ctx->tx_ch) {
        return -1;
    }

    bt_tx_channel_set_tx_callback(ctx->tx_ch, ctx, le_audio_bt_tx_callback);

    u16 tx_frames = hdl->frame_dms * hdl->sample_rate / 10000;
    ctx->tx_pcm_frames = tx_frames;
    ctx->stream_start = 0;
    bt_tx_channel_prepare(ctx->tx_ch, hdl->frame_len, tx_frames);
    bt_tx_channel_start(ctx->tx_ch);

    le_audio_tx_sync_time(ctx->le_audio, &ctx->local_time, &ctx->le_audio_time);
    return 0;
}
#endif

static int le_audio_source_ioc_start(struct stream_iport *iport)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;

    if (!ctx->le_audio) {
        printf("LE Audio source node have no le audio handle.\n");
        return 0;
    }

    if (hdl) {
        le_audio_tx_set_bit_width(ctx->le_audio, hdl->bit_width);
    }

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    if (le_audio_tx_has_rx(ctx->le_audio)) {
        return 0;
    }

    if (!hdl) {
        return 0;
    }
    int frame_size = le_audio_get_encoder_len(hdl->coding_type, hdl->frame_dms, hdl->bit_rate);

    int ch = strcmp(ctx->name, "LEA_Source_CH1") ? 0 : 1;
    ctx->tx_stream = le_audio_dual_stream_tx_open(ctx->le_audio, hdl->coding_type, frame_size, ch);
    le_audio_stream_set_tx_tick_handler(ctx->le_audio, ctx, le_audio_tx_tick_handler, ch);
    hdl->attribute = LE_AUDIO_TX_SOURCE;
    le_audio_usec_to_local_usec(ctx);
    return 0;

#endif

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    if (ctx->has_encoder) {
        r_printf("prev node has encoder, start old tx mode.\n");
        le_audio_source_tx_start(ctx, hdl, iport, le_audio_enc_tick_handler);
    } else {
        hdl->attribute = LE_AUDIO_LOCAL_SOURCE;
        if (!ctx->tx_ch) {
            if (le_audio_start_bt_tx(ctx, hdl)) {
                return 0;
            }
        }
    }
#else
    le_audio_source_tx_start(ctx, hdl, iport, le_audio_tx_tick_handler);
#endif

    return 0;
}

static void le_audio_source_ioc_stop(struct stream_iport *iport)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    if (ctx->tx_ch) {
        bt_tx_channel_stop(ctx->tx_ch);
        bt_tx_channel_close(ctx->tx_ch);
        ctx->tx_ch = NULL;
    }
    ctx->stream_start = 0;
#endif
#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    if (ctx->tx_stream) {
        int ch = strcmp(ctx->name, "LEA_Source_CH1") ? 0 : 1;
        le_audio_stream_set_tx_tick_handler(ctx->le_audio, NULL, NULL, ch);
        le_audio_stream_tx_close(ctx->tx_stream);
        ctx->tx_stream = NULL;
    }
#endif
    le_audio_tx_stop(ctx->le_audio);
}

static void le_audio_source_suspend(struct stream_iport *iport)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    if (ctx->tx_stream) {
        int ch = strcmp(ctx->name, "LEA_Source_CH1") ? 0 : 1;
        le_audio_stream_set_tx_tick_handler(ctx->le_audio, NULL, NULL, ch);
        le_audio_stream_tx_drain(ctx->tx_stream);
    }
#endif
    le_audio_tx_drain(ctx->le_audio);
}

static int le_audio_source_ioc_fmt_nego(struct stream_iport *iport)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;
    struct stream_fmt *in_fmt = &iport->prev->fmt;

    if (!ctx->coding_type) {
        ctx->coding_type = in_fmt->coding_type;
    }

    if (in_fmt->coding_type == 0) {
        in_fmt->coding_type = hdl->coding_type;
    }
    hdl->coding_type = in_fmt->coding_type;
    hdl->bit_width = in_fmt->bit_wide;
    in_fmt->channel_mode = hdl->channel_mode;
    in_fmt->sample_rate = hdl->sample_rate;

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    if (iport->prev->node->uuid == NODE_UUID_ENCODER) {
        ctx->has_encoder = 1;
    }
#endif

    return NEGO_STA_ACCPTED;
}

static int le_audio_source_buffer_delay_time(struct stream_iport *iport)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    if (ctx->has_encoder) {
        return le_audio_tx_buffered_time(ctx->le_audio);
    }
    return bt_tx_channel_buffered_pcms(ctx->tx_ch) * 10000 / ctx->sample_rate;
#else
    return le_audio_tx_buffered_time(ctx->le_audio);
#endif
}

static int get_le_audio_source_buffer_delay_time(void *iport, void *ch)
{
    return le_audio_source_buffer_delay_time(iport);
}

static void le_audio_source_set_encode_fmt(struct stream_iport *iport, int arg)
{
    struct le_audio_source_iport *hdl = (struct le_audio_source_iport *)iport->private_data;
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;
    struct stream_enc_fmt *fmt = (struct stream_enc_fmt *)arg;
    //printf(" =========%s %d,%d,%d,%d, %d\n",ctx->name,fmt->coding_type,fmt->bit_rate,fmt->frame_dms,fmt->sample_rate,fmt->channel);

    hdl->bit_rate = fmt->bit_rate;
    hdl->frame_dms = fmt->frame_dms;
    hdl->sample_rate = fmt->sample_rate;
    hdl->frame_len = hdl->bit_rate * hdl->frame_dms / 8 / 10000;
    hdl->channel_mode = fmt->channel == 2 ? AUDIO_CH_LR : AUDIO_CH_MIX;
    hdl->bit_width = fmt->bit_width;

    ctx->sample_rate = fmt->sample_rate;
    ctx->coding_type = fmt->coding_type;
}

static void le_audio_source_add_syncts(struct le_audio_source_context *ctx, void *syncts, u32 timestamp)
{
    struct le_audio_source_syncts *node = NULL;

    spin_lock(&ctx->lock);
    list_for_each_entry(node, &ctx->syncts_list, entry) {
        if ((u32)node->syncts == (u32)syncts) {
            spin_unlock(&ctx->lock);
            return;
        }
    }
    spin_unlock(&ctx->lock);

    node = (struct le_audio_source_syncts *)zalloc(sizeof(struct le_audio_source_syncts));
    node->syncts = syncts;
    node->timestamp = timestamp;
    spin_lock(&ctx->lock);
    list_add(&node->entry, &ctx->syncts_list);
    spin_unlock(&ctx->lock);
}

static void le_audio_source_remove_syncts(struct le_audio_source_context *ctx, void *syncts)
{
    struct le_audio_source_syncts *node = NULL;

    spin_lock(&ctx->lock);
    list_for_each_entry(node, &ctx->syncts_list, entry) {
        if (node->syncts == syncts) {
            goto remove_node;
        }
    }

    spin_unlock(&ctx->lock);
    return;
remove_node:
    list_del(&node->entry);
    free(node);
    spin_unlock(&ctx->lock);
}

static int le_audio_source_syncts_handler(struct stream_iport *iport, int arg)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;
    struct audio_syncts_ioc_params *params = (struct audio_syncts_ioc_params *)arg;

    if (!params) {
        return 0;
    }

    switch (params->cmd) {
    case AUDIO_SYNCTS_MOUNT_ON_SNDPCM:
        le_audio_source_add_syncts(ctx, (void *)params->data[0], params->data[1]);
        break;
    case AUDIO_SYNCTS_UMOUNT_ON_SNDPCM:
        le_audio_source_remove_syncts(ctx, (void *)params->data[0]);
        break;
    }
    return 0;
}

static int le_audio_source_ioctl(struct stream_iport *iport, int cmd, int arg)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)iport->node->private_data;
    int ret = 0;
    switch (cmd) {
    case NODE_IOC_OPEN_IPORT:
        le_audio_source_open_iport(iport);
        break;
    case NODE_IOC_CLOSE_IPORT:
        le_audio_source_close_iport(iport);
        break;
    case NODE_IOC_SET_BTADDR:
        le_audio_source_set_bt_addr(iport, arg);
        break;
    case NODE_IOC_START:
        le_audio_source_ioc_start(iport);
        break;
    case NODE_IOC_SUSPEND:
        le_audio_source_suspend(iport);
        break;
    case NODE_IOC_STOP:
        le_audio_source_ioc_stop(iport);
        break;
    case NODE_IOC_NEGOTIATE:
        *(int *)arg |= le_audio_source_ioc_fmt_nego(iport);
        break;
    case NODE_IOC_GET_DELAY:
        return le_audio_source_buffer_delay_time(iport);
    case NODE_IOC_SET_ENC_FMT:
        le_audio_source_set_encode_fmt(iport, arg);
        break;
    case NODE_IOC_SYNCTS:
        le_audio_source_syncts_handler(iport, arg);
        break;
#if CONFIG_JLSTREAM_VERSION == 1
    case NODE_IOC_NAME_MATCH:
        if (!strcmp((const char *)arg, ctx->name)) {
            ret = 1;
        }
        break;
#endif
    default:
        break;
    }
    return ret;
}

static void le_audio_source_release(struct stream_node *node)
{
    struct le_audio_source_context *ctx = (struct le_audio_source_context *)node->private_data;

#if TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE
    if (ctx && ctx->tx_ch) {
        bt_tx_channel_stop(ctx->tx_ch);
        bt_tx_channel_close(ctx->tx_ch);
        ctx->tx_ch = NULL;
    }
#endif
    if (ctx && ctx->le_audio) {
        le_audio_tx_stop(ctx->le_audio);
    }
}

REGISTER_STREAM_NODE_ADAPTER(le_audio_source_adapter) = {
#if CONFIG_JLSTREAM_VERSION == 1
    .name       = "le_audio_source",
#endif
    .uuid       = NODE_UUID_LE_AUDIO_SOURCE,
    .bind       = le_audio_source_bind,
    .ioctl      = le_audio_source_ioctl,
    .release    = le_audio_source_release,
#if CONFIG_JLSTREAM_VERSION > 1
    .handle_frame = le_audio_source_handle_frame,
#endif
    .hdl_size = sizeof(struct le_audio_source_context),
    .iport_size = sizeof(struct le_audio_source_iport),
};
