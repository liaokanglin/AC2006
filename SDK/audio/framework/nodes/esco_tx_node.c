#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".esco_tx_node.data.bss")
#pragma data_seg(".esco_tx_node.data")
#pragma const_seg(".esco_tx_node.text.const")
#pragma code_seg(".esco_tx_node.text")
#endif
#include "jlstream.h"
#include "classic/hci_lmp.h"
#include "media/audio_base.h"
#include "sync/audio_syncts.h"
#include "app_config.h"
// #include "audio_time.h"
#include "effects/effects_adj.h"
#include "bt_tx_channel.h"

#define ESCO_PCM_BUFFER_TIME 50 // ms

struct esco_tx_sync_node {
    u8 trigger;
    void *syncts;
    struct list_head entry;
};

struct esco_tx_hdl {
    u8 start;
    u8 reference_network;
    u8 swb;
    u8 sync_index;
    u8 tx_frames;
    u8 bt_addr[6];
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
    u8 bt_addr_inited;
    u8 stream_start;
    u32 sample_rate;
    void *tx_ch;              // bt_tx_channel handle
    u32 coding_type;
#endif
    struct stream_node *node;
    struct list_head sync_list;
};

extern void bt_edr_conn_system_clock_init(void *addr, u8 factor);
extern u32 bt_edr_conn_master_to_local_time(void *addr, u32 usec);
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
static int esco_tx_handle_syncts_start(struct esco_tx_hdl *hdl, struct stream_frame *frame)
{
    if (hdl->stream_start) {
        return 1;
    }

    if (!(frame->flags & FRAME_FLAG_TIMESTAMP_ENABLE) || list_empty(&hdl->sync_list)) {
        hdl->stream_start = 1;
        return 1;
    }

    u32 buffered_time = PCM_SAMPLE_TO_TIMESTAMP(bt_tx_channel_buffered_pcms(hdl->tx_ch), hdl->sample_rate);
    u32 now_time = audio_jiffies_usec() * TIMESTAMP_US_DENOMINATOR + buffered_time;

    int diff = frame->timestamp - now_time;
    diff /= TIMESTAMP_US_DENOMINATOR;

    //差值 > 缓冲则表示数据流中出现时间信息错误，严重偏离了时间轴
    if (diff < 0 || diff > ESCO_PCM_BUFFER_TIME * 1000) {
        hdl->stream_start = 1;
        //log_debug("Timestamp already passed, start streaming");
        return 1;
    }

    int silence_len = (u64)diff * hdl->sample_rate / 1000000 * 2;
    int wlen = bt_tx_channel_write_silence(hdl->tx_ch, silence_len);
    int unsend = bt_tx_channel_get_unsend_frames(hdl->tx_ch);
    bt_tx_channel_add_overflow(hdl->tx_ch, wlen / 2 + unsend * hdl->tx_frames);
    printf("esco tx sync [%s]: silence_len=%d, wlen=%d, time_diff=%dus", os_current_task(), silence_len, wlen, diff);
    if (silence_len <= wlen) {
        hdl->stream_start = 1;
        return 1;
    }

    return 0;
}


// =====================================================================
// Syncts 回调（在 bt_tx_channel tick 时调用）
// =====================================================================
static void esco_tx_syncts_callback(void *priv, u32 pcm_frames, u32 time)
{
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)priv;
    struct esco_tx_sync_node *node;

    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (!node->trigger) {
            if (audio_syncts_support_use_trigger_timestamp(node->syncts)) {
                u32 timestamp;
                u8 enable = audio_syncts_get_trigger_timestamp(node->syncts, &timestamp);
                if (!enable) {
                    continue;
                }
            }
            node->trigger = 1;
            sound_pcm_syncts_latch_trigger(node->syncts);
        }
        sound_pcm_update_frame_num(node->syncts, pcm_frames);
        if (audio_syncts_latch_enable(node->syncts)) {
            u32 local_time = bt_edr_conn_master_to_local_time(hdl->bt_addr, time * 625);
            sound_pcm_update_frame_num_and_time(node->syncts, 0, local_time, hdl->tx_frames);
        }
    }
}
#endif
static void esco_tx_handle_frame(struct stream_iport *iport, struct stream_note *note)
{
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)iport->node->private_data;
    struct stream_frame *frame;

    while (1) {
        frame = jlstream_pull_frame(iport, note);
        if (!frame) {
            break;
        }
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
        if (!esco_tx_handle_syncts_start(hdl, frame)) {
            jlstream_return_frame(iport, frame);
            break;
        }
        // 通过 bt_tx_channel 透传发送（SWB header 由 bt_tx_channel 内部处理）
        int wlen = bt_tx_channel_write(hdl->tx_ch, frame->data + frame->offset, frame->len - frame->offset, 0);
        frame->offset += wlen;
        //printf("<%d, %d>\n", frame->len, frame->offset);
        if (frame->offset < frame->len) {
            //printf("esco tx write full : %d, %d\n", frame->offset, frame->len);
            jlstream_return_frame(iport, frame);
            break;
        }
#else
        /*printf("esco_tx: %d\n", frame->len);*/
        if (hdl->swb) {
            u8 sco_frame[60];
            u8 H2_header_index[4] = {0x08, 0x38, 0xC8, 0xF8};
            sco_frame[0] = 0x01;
            sco_frame[1] = H2_header_index[hdl->sync_index++];
            if (hdl->sync_index >= 4) {
                hdl->sync_index = 0;
            }
            memcpy(&sco_frame[2], frame->data, frame->len);
            lmp_private_send_esco_packet(NULL, sco_frame, 60);
        } else {
            lmp_private_send_esco_packet(NULL, frame->data, frame->len);
        }
#endif

        jlstream_free_frame(frame);
    }
}

void esco_tx_tick_handler(void *priv, u32 clkn)
{
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)priv;
    struct esco_tx_sync_node *node = NULL;

    u32 time = bt_edr_conn_master_to_local_time(hdl->bt_addr, (clkn * 625));
    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (!node->trigger) {
            node->trigger = 1;
            sound_pcm_syncts_latch_trigger(node->syncts);
        }
        sound_pcm_update_frame_num(node->syncts, hdl->tx_frames);
        sound_pcm_update_frame_num_and_time(node->syncts, 0, time, 0);
    }

}

static int esco_tx_bind(struct stream_node *node, u16 uuid)
{
    return 0;
}

static void esco_tx_open_iport(struct stream_iport *iport)
{
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)iport->node->private_data;

    INIT_LIST_HEAD(&hdl->sync_list);
    hdl->reference_network = 0xff;
    hdl->node = iport->node;
#if CONFIG_JLSTREAM_VERSION == 1
    iport->handle_frame = esco_tx_handle_frame;
#endif
}

static void esco_tx_set_bt_addr(struct esco_tx_hdl *hdl, void *bt_addr)
{
    int media_type = lmp_private_get_esco_packet_type() & 0xff;

    memcpy(hdl->bt_addr, bt_addr, 6);

    if (media_type == 2) {
        struct stream_enc_fmt fmt = {
            .channel = 1,           /*Mono*/
            .bit_rate = 62000,      /*61867bits/s*/
            .sample_rate = 32000,   /*32Khz*/
            .frame_dms = 75,        /*7.5ms*/
            .coding_type = AUDIO_CODING_LC3,
        };
        jlstream_node_ioctl(jlstream_for_node(hdl->node), NODE_UUID_ENCODER, NODE_IOC_SET_ENC_FMT, (int)&fmt);
    }

#if TCFG_ESCO_MULTI_TX_CH_ENABLE
    hdl->bt_addr_inited = 1;
#endif
    bt_edr_conn_system_clock_init(hdl->bt_addr, 1);
}

static int esco_tx_ioc_fmt_nego(struct stream_iport *iport)
{
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)iport->node->private_data;
    struct stream_fmt *in_fmt = &iport->prev->fmt;

    int type = lmp_private_get_esco_packet_type();
    int frame_time = (lmp_private_get_esco_packet_type() >> 8) & 0xff;
    int media_type = type & 0xff;
    if (media_type == 0) {
        in_fmt->sample_rate = 8000;
        in_fmt->coding_type = AUDIO_CODING_CVSD;
        hdl->tx_frames = frame_time == 12 ? 60 : 30;
    } else if (media_type == 2) {
        in_fmt->sample_rate = 32000;
        in_fmt->coding_type = AUDIO_CODING_LC3;
        hdl->tx_frames = 60;
        hdl->swb = 1;
    } else {
        // 快速通话挂断会有临界状态lmp_private_get_esco_packet_type会返回-1，
        // 需要保证else下面的编码格式，比如else配置LC3会导致没有LC3编码的项目出现无法获取编码器的断言
        in_fmt->sample_rate = 16000;
        in_fmt->coding_type = AUDIO_CODING_MSBC;
        hdl->tx_frames = frame_time == 12 ? 120 : 60;
    }
    in_fmt->channel_mode = AUDIO_CH_MIX;
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
    hdl->coding_type = in_fmt->coding_type;
    hdl->sample_rate = in_fmt->sample_rate;
#endif

    return NEGO_STA_ACCPTED;
}

static int esco_tx_mount_syncts(struct esco_tx_hdl *hdl, void *syncts, u32 timestamp, u8 network)
{
    struct esco_tx_sync_node *node = NULL;
    list_for_each_entry(node, &hdl->sync_list, entry) {
        if ((u32)node->syncts == (u32)syncts) {
            return 0;
        }
    }

    node = (struct esco_tx_sync_node *)zalloc(sizeof(struct esco_tx_sync_node));
    node->syncts = syncts;

    /*g_printf("esco tx mount syncts : 0x%x, %u\n", (u32)syncts, timestamp);*/
    if (hdl->reference_network == 0xff) {
        hdl->reference_network = network;
    }
    list_add(&node->entry, &hdl->sync_list);

    return 0;
}

static void esco_tx_unmount_syncts(struct esco_tx_hdl *hdl, void *syncts)
{
    struct esco_tx_sync_node *node;

    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (node->syncts == syncts) {
            goto unmount;
        }
    }

    return;

unmount:
    /*g_printf("esco tx unmount syncts : 0x%x\n", syncts);*/
    list_del(&node->entry);
    free(node);
}

static int esco_tx_syncts_handler(struct esco_tx_hdl *hdl, struct audio_syncts_ioc_params *params)
{
    if (!params) {
        return 0;
    }

    switch (params->cmd) {
    case AUDIO_SYNCTS_MOUNT_ON_SNDPCM:
        esco_tx_mount_syncts(hdl, (void *)params->data[0], params->data[1], params->data[2]);
        break;
    case AUDIO_SYNCTS_UMOUNT_ON_SNDPCM:
        esco_tx_unmount_syncts(hdl, (void *)params->data[0]);
        break;
    }

    return 0;
}

static int esco_tx_get_delay(struct esco_tx_hdl *hdl, struct stream_note *note)
{
    int delay = lmp_private_get_esco_tx_packet_num() * 75;
    return delay;
}
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
static int esco_tx_start(struct esco_tx_hdl *hdl)
{
    struct stream_fmt *in_fmt = &hdl->node->iport->prev->fmt;
    int frame_time = (lmp_private_get_esco_packet_type() >> 8) & 0xff;

    if (!hdl->bt_addr_inited) {
        int ret = jlstream_event_notify(STREAM_EVENT_GET_BT_ESCO_ADDR, (int)hdl->bt_addr);
        if (ret == 0) {
            return -EINVAL;
        }
        r_printf("esco tx get bt addr : \n");
        put_buf(hdl->bt_addr, 6);
        hdl->bt_addr_inited = 1;
        bt_edr_conn_system_clock_init(hdl->bt_addr, 1);
    }
    // 创建 tx channel
    struct encoder_fmt fmt = {
        .sample_rate = in_fmt->sample_rate,
        .ch_num = AUDIO_CH_NUM(in_fmt->channel_mode),
        .bit_width = in_fmt->bit_wide,
    };
    hdl->tx_ch = bt_tx_channel_open(hdl->bt_addr, ESCO_PCM_BUFFER_TIME,
                                    hdl->coding_type, &fmt, BT_ESCO_TYPE);
    if (hdl->node->iport->prev->node->uuid == NODE_UUID_ENCODER) {
        bt_tx_channel_set_passthrough_mode(hdl->tx_ch, 1);
    }

    //y_printf("esco tx start : %d, %d, %d\n", in_fmt->sample_rate, AUDIO_CH_NUM(in_fmt->channel_mode), in_fmt->bit_wide);
    bt_tx_channel_prepare(hdl->tx_ch, 60, hdl->tx_frames);
    if (hdl->swb) {
        bt_tx_channel_set_swb(hdl->tx_ch, 1);
    }
    bt_tx_channel_set_tx_callback(hdl->tx_ch, hdl, esco_tx_syncts_callback);
    bt_tx_channel_start(hdl->tx_ch);

    return 0;
}
#endif

static int esco_tx_ioctl(struct stream_iport *iport, int cmd, int arg)
{
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)iport->node->private_data;

    switch (cmd) {
    case NODE_IOC_SET_BTADDR:
        esco_tx_set_bt_addr(hdl, (void *)arg);
        break;
    case NODE_IOC_OPEN_IPORT:
        esco_tx_open_iport(iport);
        break;
    case NODE_IOC_START:
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
        esco_tx_start(hdl);
#else
        lmp_esco_set_tx_notify(hdl->bt_addr, hdl, esco_tx_tick_handler);
#endif
        break;
    case NODE_IOC_STOP:
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
        if (hdl->tx_ch) {
            bt_tx_channel_stop(hdl->tx_ch);
            bt_tx_channel_close(hdl->tx_ch);
            hdl->tx_ch = NULL;
        }
        hdl->stream_start = 0;
#else
        lmp_esco_set_tx_notify(hdl->bt_addr, NULL, NULL);
#endif
        break;
    case NODE_IOC_CLOSE_IPORT:
        break;
    case NODE_IOC_NEGOTIATE:
        *(int *)arg |= esco_tx_ioc_fmt_nego(iport);
        break;
    case NODE_IOC_SYNCTS:
        esco_tx_syncts_handler(hdl, (struct audio_syncts_ioc_params *)arg);
        break;
    case NODE_IOC_GET_DELAY:
        return esco_tx_get_delay(hdl, (struct stream_note *)arg);
    }

    return 0;
}

static void esco_tx_release(struct stream_node *node)
{
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
    struct esco_tx_hdl *hdl = (struct esco_tx_hdl *)node->private_data;
    if (hdl && hdl->tx_ch) {
        bt_tx_channel_close(hdl->tx_ch);
        hdl->tx_ch = NULL;
    }
#endif
}

#if TCFG_BT_SUPPORT_HFP
REGISTER_STREAM_NODE_ADAPTER(esco_tx_adapter) = {
#if CONFIG_JLSTREAM_VERSION == 1
    .name       = "esco_tx",
#endif
    .uuid       = NODE_UUID_ESCO_TX,
    .bind       = esco_tx_bind,
    .ioctl      = esco_tx_ioctl,
    .release    = esco_tx_release,
#if CONFIG_JLSTREAM_VERSION > 1
    .handle_frame = esco_tx_handle_frame,
#endif
    .hdl_size   = sizeof(struct esco_tx_hdl),
};
#endif
