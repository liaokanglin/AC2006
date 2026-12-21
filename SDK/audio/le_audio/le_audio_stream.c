/*************************************************************************************************/
/*!
*  \file      le_audio_stream.c
*
*  \brief
*
*  Copyright (c) 2011-2023 ZhuHai Jieli Technology Co.,Ltd.
*
*/
/*************************************************************************************************/
#include "generic/atomic.h"
#include "le_audio_stream.h"
#include "le_audio_plc_test.h"
#include "audio_base.h"
#include "circular_buf.h"
#include "system/timer.h"
#include "app_config.h"
#include "wireless_trans.h"
#include "tech_lib/jla_ll_codec_api.h"
#include "media_config.h"
#include "audio_splicing.h"
#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
#include "surround_sound.h"
#endif
#define LE_AUDIO_TX_TEST        0

//设置模拟丢包使能配置
#define LE_AUDIO_PLC_TEST_ENABLE      0 //1:使能PLC测试流程，0：不使能该功能

//设置模拟丢包模式
//PACKET_LOSS_PERIODIC_MODE     	  //周期性丢包模式
//PACKET_LOSS_RANDOM_MODE    		  //随机丢包模式
#define LE_AUDIO_PLC_TEST_MODE   	  PACKET_LOSS_RANDOM_MODE

//PACKET_LOSS_RANDOM_MODE 设置初始丢包率 配置丢包百分比，
#define LE_AUDIO_PLC_LOSS_RATE   PACKET_LOSS_RATE_6_PERCENT //0~99  6:即丢包率是6%

//PACKET_LOSS_PERIODIC_MODE 设置丢包间隔及连续丢包数量
#define LE_AUDIO_PLC_LOSS_INTERVAL   99  //固定丢包的间隔，每多少帧开始丢
#define LE_AUDIO_PLC_LOSS_NUM    	 1 	 //固定丢包的间隔，每次连续丢多少帧


//le_audio tx/rx buf size 配置, 配置可以容纳的编码帧的个数,通过isoIntervalUs_len转换成具体的size
#define LE_AUDIO_TX_BUF_CONTAIN_FREAM_NUMBER       6
#define LE_AUDIO_RX_BUF_CONTAIN_FREAM_NUMBER       10
#define LE_AUDIO_RX_BUF_CONTAIN_FREAM_NUMBER_PCM   4   //本地使用pcm格式同步播放，申请的buf配置.

struct le_audio_stream_buf {
    int size;
    struct le_audio_frame *frame;
    struct list_head frames;
    int len;
};

struct le_audio_tx_stream {
    struct le_audio_stream_buf buf;
    void *tick_priv;
    int (*tick_handler)(void *priv, int len, u32 timestamp);
    void *parent;
    u32 coding_type;
    u16 frame_size;
    u16 iso_interval_data_len;
    u16 frame_head_len;

#if LE_AUDIO_TX_TEST
    u16 test_timer;
    int isoIntervalUs_len;
    void *test_buf;
#endif
};

struct le_audio_rx_stream {
    struct le_audio_frame *frame;
    struct list_head frames;
    int isoIntervalUs_len;
    int frames_len;
    int frames_max_size;
    u32 coding_type;
    atomic_t ref;
    void *parent;
    u32 timestamp;
    u16 fill_data_timer;
    u8 online;
    u8 play_start;
    u8 convert2_1;                          //双声道PCM转单声道标志: 1=需要转换
};

struct le_audio_stream_context {
    u16 conn;
    u8 start;
    u32 start_time;
    struct le_audio_stream_format fmt;
    struct le_audio_tx_stream *tx_stream;
    struct le_audio_rx_stream *rx_stream;
#if LE_AUDIO_PLC_TEST_ENABLE
    struct le_audio_plc_test_hdl *plc_test;
#endif
    spinlock_t lock;
    void *tx_tick_priv;
    int (*tx_tick_handler)(void *priv, int period, u32 timestamp);
    void *rx_tick_priv;
    void (*rx_tick_handler)(void *priv, int cmd);
#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    struct le_audio_tx_stream *tx_stream_2nd;
    void *tx_tick_priv_2nd;
    int (*tx_tick_handler_2nd)(void *priv, int period, u32 timestamp);
#endif
};

extern int bt_audio_reference_clock_select(void *addr, u8 network);
extern u32 bb_le_clk_get_time_us(void);
extern void ll_config_ctrler_clk(uint16_t handle, uint8_t sel);
static void le_audio_stream_local_fill_frame(struct le_audio_rx_stream *rx_stream, u32 timestamp, int latency);

int le_audio_codec_frame_len(u32 coding_type, u16 frame_duration, u32 bit_rate)
{
    int len = 0;
    switch (coding_type) {
    case AUDIO_CODING_LC3:
        len = (frame_duration * bit_rate / 1000 / 8 / 10);
        break;
    case AUDIO_CODING_JLA:
        len = (frame_duration * bit_rate / 1000 / 8 / 10 + 2);
#if JL_CC_CODED_EN
        len += (len & 1); //开fec 编码时会微调码率，使编出来一帧的数据长度是偶数,故如果计算出来是奇数需要+1;
#endif/*JL_CC_CODED_EN*/
        break;
    case AUDIO_CODING_JLA_V2:
        len = (frame_duration * bit_rate / 1000 / 8 / 10 + (JLA_V2_CODEC_WITH_FRAME_HEADER == 0 ? 0 : 2));
        break;
#if (LE_AUDIO_CODEC_TYPE == AUDIO_CODING_JLA_LL)
    case AUDIO_CODING_JLA_LL:
        len = jla_ll_enc_frame_len();
        break;
#endif
    case AUDIO_CODING_JLA_LW:
        len = (frame_duration * bit_rate / 1000 / 8 / 10);
        break;
    default:
        printf(" %s, %d, unsuport this type: 0x%x \n", __func__, __LINE__, coding_type);
        break;
    }
    /* printf(" le_audio_encoder_len:   coding_type: 0x%x  encoder_len: %d\n",coding_type,len); */
    return len;
}

int le_audio_get_encoder_len(u32 coding_type, u16 frame_duration, u32 bit_rate)
{
    return le_audio_codec_frame_len(coding_type, frame_duration, bit_rate);
}


void *le_audio_stream_create(u16 conn, struct le_audio_stream_format *fmt)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)zalloc(sizeof(struct le_audio_stream_context));

    memcpy(&ctx->fmt, fmt, sizeof(ctx->fmt));

    printf("[le audio stream : %d, %d, 0x%x, %d, %d, %d]\n", ctx->fmt.nch, ctx->fmt.bit_rate, ctx->fmt.coding_type,
           ctx->fmt.frame_dms, ctx->fmt.isoIntervalUs, ctx->fmt.sample_rate);
    spin_lock_init(&ctx->lock);
    ctx->conn = conn;
    ASSERT(ctx->conn != 0, "conn is NULL; le_audio sync will not work !!!\n");

    ctx->start = 1;

    return ctx;
}

void le_audio_stream_free(void *le_audio)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    if (ctx) {
        free(ctx);
    }
}

int le_audio_stream_clock_select(void *le_audio)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    bt_audio_reference_clock_select(NULL, 2);
    ll_config_ctrler_clk((uint16_t)ctx->conn, 0); //蓝牙与同步关联 bis_hdl/cis_hdl
    return 0;
}

int le_audio_stream_clock_exit(void *le_audio)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    ll_config_ctrler_clk((uint16_t)ctx->conn, 1); //取消蓝牙与同步关联 bis_hdl/cis_hdl
    return 0;
}

u32 le_audio_stream_current_time(void *le_audio)
{
    return bb_le_clk_get_time_us();
}

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
struct le_audio_frame *le_audio_stream2_get_tx_frame(void *le_audio, u32 timestamp, int latency)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_tx_stream *tx_stream = ctx->tx_stream_2nd;

    spin_lock(&ctx->lock);
    if (list_empty(&tx_stream->buf.frames)) {
        spin_unlock(&ctx->lock);
        return NULL;
    }
    spin_unlock(&ctx->lock);
    struct le_audio_frame *frame = list_first_entry(&tx_stream->buf.frames, struct le_audio_frame, entry);
    if (!frame) {
        return NULL;
    }

    if (ctx->tx_tick_handler_2nd) {
        ctx->tx_tick_handler_2nd(ctx->tx_tick_priv_2nd, ctx->fmt.isoIntervalUs, timestamp);
    }

    if (tx_stream->tick_handler) {
        tx_stream->tick_handler(tx_stream->tick_priv, tx_stream->frame_size, timestamp);
    }
    return frame;
}

void le_audio_stream2_free_tx_frame(void *le_audio, struct le_audio_frame *frame)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_tx_stream *tx_stream = ctx->tx_stream_2nd;
    if (!tx_stream) {
        return;
    }

    spin_lock(&ctx->lock);
    list_del(&frame->entry);
    tx_stream->buf.len -= frame->len;
    spin_unlock(&ctx->lock);
    free(frame);
}

#endif

static int le_audio_local_play_tick(struct le_audio_stream_context *ctx, u32 timestamp, int latency)
{
    struct le_audio_rx_stream *rx_stream = ctx->rx_stream;
    struct le_audio_tx_stream *tx_stream = ctx->tx_stream;

    if (rx_stream) {
        spin_lock(&ctx->lock);
        if ((tx_stream->coding_type == AUDIO_CODING_LC3 || tx_stream->coding_type == AUDIO_CODING_JLA) &&
            rx_stream->coding_type == AUDIO_CODING_PCM) {
            timestamp = (timestamp + (ctx->fmt.frame_dms == 75 ? 4000L : 2500L)) & 0xfffffff;
#if (LE_AUDIO_CODEC_TYPE == AUDIO_CODING_JLA_V2)
        } else if (tx_stream->coding_type == AUDIO_CODING_JLA_V2 && rx_stream->coding_type == AUDIO_CODING_PCM) {
            u16 input_point = ctx->fmt.frame_dms * ctx->fmt.sample_rate / 1000 / 10;
            u32 time_diff = 0;
            if (!(JLA_V2_FRAMELEN_MASK & 0x8000) || input_point >= 160) { //最高位是0或者点数大于160,jla_v2的延时是1/4帧
                time_diff = ctx->fmt.frame_dms * 1000 / 10 /  4; //(us)
            } else {
                time_diff = ctx->fmt.frame_dms * 1000 / 10; //(us)
            }
            timestamp = (timestamp + time_diff) & 0xfffffff;
#endif
        }
        timestamp = (timestamp + latency) & 0xfffffff;
        int frame_num = 1;
        struct le_audio_frame *frame;

        if ((ctx->fmt.isoIntervalUs != ctx->fmt.sdu_period) && (ctx->fmt.sdu_period == 10 * 1000)) { //这里默认10ms 的编码帧才这样处理
            frame_num = ctx->fmt.isoIntervalUs / ctx->fmt.sdu_period;
        }
        //对于sdu_interval 比较大的时，按照sdu_interal填数据，可以节省ram
        list_for_each_entry(frame, &rx_stream->frames, entry) {
            if (frame->available) {
                continue;
            }
            frame->timestamp = timestamp;
            frame->available = 1;
            if (ctx->rx_tick_handler) {
                ctx->rx_tick_handler(ctx->rx_tick_priv, LE_AUDIO_RX_WAKEUP);
            }
            if (--frame_num) {
                timestamp = (timestamp + ctx->fmt.sdu_period) & 0xfffffff;
                continue;
            }
            break;
        }
        spin_unlock(&ctx->lock);
        /*printf("-%d-\n", rx_stream->isoIntervalUs_len);*/
    }
    return 0;
}

int le_audio_stream_tx_data_handler(void *le_audio, void *data, int len, u32 timestamp, int latency)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    int rlen = 0;

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    spin_lock(&ctx->lock);
    if (!ctx->tx_stream || !ctx->tx_stream_2nd ||
        list_empty(&ctx->tx_stream->buf.frames) || list_empty(&ctx->tx_stream_2nd->buf.frames)) {
        spin_unlock(&ctx->lock);
        return 0;
    }
    spin_unlock(&ctx->lock);
    struct le_audio_frame *frame2 = le_audio_stream2_get_tx_frame(ctx, timestamp, latency);
#endif
    struct le_audio_frame *frame = le_audio_stream_get_tx_frame(ctx, timestamp, latency);

    if (!frame) {
        return 0;
    }
    memcpy(data, frame->data, frame->len);
    /*printf("-%d, %d-\n", len, frame->len);*/
    rlen = frame->len;
    le_audio_stream_free_tx_frame(ctx, frame);

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
    memcpy((u8 *)data + rlen, frame2->data, frame2->len);
    rlen += frame2->len;
    le_audio_stream2_free_tx_frame(ctx, frame2);
#endif

    return rlen;
}

struct le_audio_frame *le_audio_stream_get_tx_frame(void *le_audio, u32 timestamp, int latency)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    if (!ctx->start) {
        u32 time_diff = (timestamp - ctx->start_time) & 0xfffffff;
        if (time_diff > 5000000) {
            return NULL;
        }
        ctx->start = 1;
    }
    spin_lock(&ctx->lock);
    struct le_audio_tx_stream *tx_stream = ctx->tx_stream;
    struct le_audio_rx_stream *rx_stream = ctx->rx_stream;
    struct le_audio_frame *frame = NULL;

    if (!ctx->tx_stream) {
        spin_unlock(&ctx->lock);
        return NULL;
    }
#if LEA_LOCAL_SYNC_PLAY_EN
    if (!ctx->rx_stream || !ctx->rx_stream->play_start) {//广播发送数据的时间，设置在本地播放开始取数据时，避免本地缓存堆满，tx延时不足，tx发空打印 ^uuuu的情况
        spin_unlock(&ctx->lock);
        return NULL;
    }
#endif

    if (tx_stream) {
        if (list_empty(&tx_stream->buf.frames)) {
            spin_unlock(&ctx->lock);
            return NULL;
        }
        frame = list_first_entry(&tx_stream->buf.frames, struct le_audio_frame, entry);
        if (!frame) {
            spin_unlock(&ctx->lock);
            return NULL;
        }

    }

    if (rx_stream) {
        if ((ctx->fmt.isoIntervalUs != ctx->fmt.sdu_period) && (ctx->fmt.sdu_period == 10 * 1000)) { //这里默认10ms 的编码帧才这样处理
            int frame_num =  ctx->fmt.isoIntervalUs / ctx->fmt.sdu_period;
            int unread_frame_num = le_audio_stream_get_frame_num(ctx, 0);
            if (unread_frame_num < frame_num) {
                printf("unread_frame_num: %d, frame_num: %d\n", unread_frame_num, frame_num);
                spin_unlock(&ctx->lock);
                return NULL;
            }
        }

        if (list_empty(&rx_stream->frames)) {
            spin_unlock(&ctx->lock);
            /*y_printf("no data : %u, %d\n", timestamp, latency);*/
            return NULL;
        }
    }
    spin_unlock(&ctx->lock);


    if (tx_stream && frame) {
        if (ctx->tx_tick_handler) {
            ctx->tx_tick_handler(ctx->tx_tick_priv, ctx->fmt.isoIntervalUs, timestamp);
        }

        if (tx_stream->tick_handler) {
            tx_stream->tick_handler(tx_stream->tick_priv, frame->len, timestamp);
        }
    }

    if (rx_stream) {
        le_audio_local_play_tick(ctx, timestamp, latency);
    }

    return frame;
}

void le_audio_stream_free_tx_frame(void *le_audio, struct le_audio_frame *frame)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_tx_stream *tx_stream = ctx->tx_stream;
    if (!tx_stream) {
        return;
    }

    spin_lock(&ctx->lock);
    list_del(&frame->entry);
    tx_stream->buf.len -= frame->len;
    spin_unlock(&ctx->lock);
    free(frame);
}

int le_audio_stream_interval_data_len(void *le_audio)
{
    if (!le_audio) {
        return 0;
    }
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    if (ctx->tx_stream) {
        return ctx->tx_stream->iso_interval_data_len;
    }
    return 0;
}

#if LE_AUDIO_TX_TEST
static void le_audio_tx_test_timer(void *stream)
{
    struct le_audio_tx_stream *tx_stream = (struct le_audio_tx_stream *)stream;

    __le_audio_stream_tx_data_handler(tx_stream, tx_stream->test_buf, tx_stream->isoIntervalUs_len, 0x12345678);
}
#endif

void le_audio_stream_set_tx_tick_handler(void *le_audio, void *priv, int (*tick_hanlder)(void *, int, u32), u8 ch)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    if (!ctx) {
        return;
    }

    spin_lock(&ctx->lock);

    if (ch) {
#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
        ctx->tx_tick_handler_2nd = tick_hanlder;
        ctx->tx_tick_priv_2nd = priv;
#endif
    } else {
        ctx->tx_tick_handler = tick_hanlder;
        ctx->tx_tick_priv = priv;
    }
    spin_unlock(&ctx->lock);
}

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE
void *le_audio_dual_stream_tx_open(void *le_audio, int coding_type, int frame_size, u8 ch)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_tx_stream *tx_stream = NULL;

    tx_stream = (struct le_audio_tx_stream *)zalloc(sizeof(struct le_audio_tx_stream));

    int isoIntervalUs_len = (ctx->fmt.isoIntervalUs / 100 / ctx->fmt.frame_dms) * frame_size;
    tx_stream->buf.size = isoIntervalUs_len * LE_AUDIO_TX_BUF_CONTAIN_FREAM_NUMBER;
    tx_stream->buf.len = 0;
    tx_stream->iso_interval_data_len = isoIntervalUs_len;
    printf("tx stream buffer : %d\n", tx_stream->buf.size);
    tx_stream->coding_type = coding_type;
    tx_stream->parent = ctx;
    tx_stream->tick_priv = NULL;
    tx_stream->tick_handler = NULL;
    tx_stream->frame_size = frame_size;
    INIT_LIST_HEAD(&tx_stream->buf.frames);

    if (ch) {
        ctx->tx_stream_2nd = tx_stream;
        /* y_printf("== ctx->tx_stream_2nd, 0x%x\n",(int)ctx->tx_stream_2nd); */
    } else {
        ctx->tx_stream = tx_stream;
        /* y_printf("== ctx->tx_stream, 0x%x\n",(int)ctx->tx_stream); */
    }

    return tx_stream;
}
#endif

void *le_audio_stream_tx_open(void *le_audio, int coding_type, u16 frame_head_len, void *priv, int (*tick_handler)(void *, int, u32))
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_tx_stream *tx_stream = NULL;
    int frame_size = 0;

    if (ctx->tx_stream) {
        return ctx->tx_stream;
    }

    tx_stream = (struct le_audio_tx_stream *)zalloc(sizeof(struct le_audio_tx_stream));
    frame_size = le_audio_get_encoder_len(ctx->fmt.coding_type, ctx->fmt.frame_dms, ctx->fmt.bit_rate) + frame_head_len;
    printf("frame header len : %d\n", frame_head_len);
    int isoIntervalUs_len = (ctx->fmt.isoIntervalUs / 100 / ctx->fmt.frame_dms) * frame_size;
    tx_stream->buf.size = isoIntervalUs_len * LE_AUDIO_TX_BUF_CONTAIN_FREAM_NUMBER;
    tx_stream->iso_interval_data_len = isoIntervalUs_len;
    /*printf("tx stream buffer : %d, iso data len : %d\n", tx_stream->buf.size, tx_stream->iso_interval_data_len);*/
    tx_stream->coding_type = coding_type;
    tx_stream->parent = ctx;
    tx_stream->tick_priv = priv;
    tx_stream->tick_handler = tick_handler;

    spin_lock(&ctx->lock);
    INIT_LIST_HEAD(&tx_stream->buf.frames);
    ctx->tx_stream = tx_stream;
    spin_unlock(&ctx->lock);

#if LE_AUDIO_TX_TEST
    tx_stream->test_timer = sys_hi_timer_add(tx_stream, le_audio_tx_test_timer, ctx->fmt.isoIntervalUs / 1000);
    tx_stream->test_buf = malloc(isoIntervalUs_len);
    tx_stream->isoIntervalUs_len = isoIntervalUs_len;
#else
    /* le_audio_set_tx_data_handler(ctx->conn, tx_stream, le_audio_stream_tx_data_handler); */
#endif

    return tx_stream;
}

void le_audio_stream_tx_close(void *stream)
{
    struct le_audio_tx_stream *tx_stream = (struct le_audio_tx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)tx_stream->parent;

    spin_lock(&ctx->lock);
#if LE_AUDIO_TX_TEST
    if (tx_stream->test_timer) {
        sys_hi_timer_del(tx_stream->test_timer);
    }
    if (tx_stream->test_buf) {
        free(tx_stream->test_buf);
    }
#endif
    le_audio_stream_tx_drain(tx_stream);
    free(tx_stream);
    ctx->tx_stream = NULL;
    spin_unlock(&ctx->lock);
}

int le_audio_stream_tx_buffered_time(void *stream)
{
    struct le_audio_tx_stream *tx_stream = (struct le_audio_tx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)tx_stream->parent;

    int frame_size = le_audio_get_encoder_len(ctx->fmt.coding_type, ctx->fmt.frame_dms, ctx->fmt.bit_rate) + tx_stream->frame_head_len;

    /*return cbuf_get_data_len(&tx_stream->buf.cbuf) / frame_size * ctx->fmt.frame_dms * 100;*/
    return tx_stream->buf.len / frame_size * ctx->fmt.frame_dms * 100;
}

int le_audio_stream_rx_buffered_time(void *stream)
{
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;

    int frame_size = ctx->fmt.frame_dms * ctx->fmt.sample_rate * ctx->fmt.nch * (ctx->fmt.bit_width ? 4 : 2) / 10000;

    return rx_stream->frames_len / frame_size * ctx->fmt.frame_dms * 100;
}


int le_audio_stream_set_start_time(void *le_audio, u32 start_time)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    if (ctx) {
        ctx->start_time = start_time;
        ctx->start = 0;
    }

    return 0;
}

int le_audio_stream_set_bit_width(void *le_audio, u8 bit_width)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    if (ctx) {
        ctx->fmt.bit_width = bit_width;
        return 0;
    }
    return -1;
}

int le_audio_stream_rx_buf_init(void *le_audio, int coding_type, u8 nch)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_rx_stream *rx_stream = ctx->rx_stream;
    int frame_size = 0;
    int buf_frame_number = 0;

    if (!rx_stream ||  rx_stream->frames_max_size) {
        return -1;
    }

    if (coding_type == AUDIO_CODING_PCM) {
        buf_frame_number = LE_AUDIO_RX_BUF_CONTAIN_FREAM_NUMBER_PCM;
        if (ctx->fmt.isoIntervalUs  / 1000 * LE_AUDIO_RX_BUF_CONTAIN_FREAM_NUMBER_PCM < 40) { //pcm_buf 最小需要能存够40ms的数据,兼容多任务及aac等大帧的数据;
            buf_frame_number  = (40 + (ctx->fmt.isoIntervalUs  / 1000) - 1) / (ctx->fmt.isoIntervalUs  / 1000);//设置40ms及以上的buf,向上取整;
        }
        ASSERT(nch <= ctx->fmt.nch);
        if (nch == 0) {
            nch = ctx->fmt.nch;
        }
        //源端双声道->解码输出单声道时,启用下混转换并按单声道计算buf大小
        if (ctx->fmt.nch == 2 && AUDIO_CH_NUM(LEA_TX_DEC_OUTPUT_CHANNEL) == 1) {
            rx_stream->convert2_1 = 1;
            nch = 1;
        }
        frame_size = ctx->fmt.frame_dms * ctx->fmt.sample_rate * nch * (ctx->fmt.bit_width ? 4 : 2) / 10000;
    } else {
        buf_frame_number = LE_AUDIO_RX_BUF_CONTAIN_FREAM_NUMBER;
        frame_size = le_audio_get_encoder_len(coding_type, ctx->fmt.frame_dms, ctx->fmt.bit_rate);
    }

    int iso_interval_len = (ctx->fmt.isoIntervalUs / 100 / ctx->fmt.frame_dms) * frame_size;
    /*如果存在flush timeout，那么缓冲需要大于flush timeout的数量*/
    rx_stream->frames_max_size = iso_interval_len * (ctx->fmt.flush_timeout ? (ctx->fmt.flush_timeout + 5) : buf_frame_number);
    printf("rx_stream->frames_max_size: %d, iso_interval_len : %d, frame_size : %d, \n", rx_stream->frames_max_size, iso_interval_len, frame_size);
    /*rx_stream->buf.size = rx_stream->frames_max_size;*/
    /*rx_stream->buf.addr = malloc(rx_stream->frames_max_size);*/
    rx_stream->isoIntervalUs_len = iso_interval_len;
    /*cbuf_init(&rx_stream->buf.cbuf, rx_stream->buf.addr, rx_stream->buf.size);*/

    return 0;
}


void *le_audio_stream_rx_open(void *le_audio, int coding_type)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_rx_stream *rx_stream = ctx->rx_stream;

    if (rx_stream) {
        atomic_inc(&rx_stream->ref);
        return rx_stream;
    }

    rx_stream = (struct le_audio_rx_stream *)zalloc(sizeof(struct le_audio_rx_stream));
    if (!rx_stream) {
        return NULL;
    }
    spin_lock(&ctx->lock);
    INIT_LIST_HEAD(&rx_stream->frames);

    rx_stream->parent = ctx;
    rx_stream->coding_type = coding_type;
    rx_stream->online = 1;
    rx_stream->play_start = 0;

    atomic_inc(&rx_stream->ref);
    ctx->rx_stream = rx_stream;
    spin_unlock(&ctx->lock);

    //解码非pcm 格式，可以提前初始化buf,pcm格式需要等设置完位宽参数，才能初始化buf
    if (coding_type != AUDIO_CODING_PCM) {
        le_audio_stream_rx_buf_init(ctx, coding_type, ctx->fmt.nch);
    }

#if LE_AUDIO_PLC_TEST_ENABLE

    struct le_audio_plc_test_param param = {0};
    param.plc_test_mode = LE_AUDIO_PLC_TEST_MODE;
    param.packet_loss_rate = LE_AUDIO_PLC_LOSS_RATE;
    param.packet_loss_interval = LE_AUDIO_PLC_LOSS_INTERVAL;
    param.packet_loss_num = LE_AUDIO_PLC_LOSS_NUM;

    ctx->plc_test = le_audio_plc_test_open(&param);
#endif

    return rx_stream;
}

void le_audio_stream_rx_close(void *stream)
{
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;

    if (!rx_stream) {
        return;
    }

    spin_lock(&ctx->lock);
    if (atomic_dec(&rx_stream->ref) == 0) {
        if (rx_stream->fill_data_timer) {
            sys_hi_timer_del(rx_stream->fill_data_timer);
        }
        le_audio_stream_rx_drain(rx_stream);
#if LE_AUDIO_PLC_TEST_ENABLE
        le_audio_plc_test_close(ctx->plc_test);
#endif
        free(rx_stream);
        ctx->rx_stream = NULL;
    }
    spin_unlock(&ctx->lock);
}

int le_audio_stream_get_rx_format(void *le_audio, struct le_audio_stream_format *fmt)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)ctx->rx_stream;

    if (!rx_stream) {
        return -EINVAL;
    }
    fmt->coding_type = rx_stream->coding_type;
    fmt->nch = ctx->fmt.nch;
    fmt->sample_rate = ctx->fmt.sample_rate;
    fmt->frame_dms = ctx->fmt.frame_dms;
    fmt->bit_rate = ctx->fmt.bit_rate;
    fmt->nplc_mode = ctx->fmt.nplc_mode;
    //y_printf("le_audio param : %x,%d,%d,%d,%d\n", fmt->coding_type, fmt->nch, fmt->sample_rate, fmt->frame_dms, fmt->bit_rate);

    return 0;
}

int le_audio_stream_get_dec_ch_mode(void *le_audio)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    if (!ctx) {
        return -EINVAL;
    }

    return ctx->fmt.dec_ch_mode;
}

void le_audio_stream_set_rx_tick_handler(void *le_audio, void *priv, void (*tick_handler)(void *priv, int cmd))
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;

    if (ctx) {
        spin_lock(&ctx->lock);
        ctx->rx_tick_priv = priv;
        ctx->rx_tick_handler = tick_handler;
        spin_unlock(&ctx->lock);
    }
}

int le_audio_stream_tx_write(void *stream, void *data, int len)
{
    struct le_audio_tx_stream *tx_stream = (struct le_audio_tx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)tx_stream->parent;

    spin_lock(&ctx->lock);
    if (tx_stream->buf.len + len > tx_stream->buf.size) {
        spin_unlock(&ctx->lock);
        return 0;
    }
    spin_unlock(&ctx->lock);

    u16 wlen;
    u16 offset = 0;
    u16 remain_len = len;
    struct le_audio_frame *frame;
    while (remain_len) {
        frame = tx_stream->buf.frame;
        if (!frame) {
            frame = malloc(sizeof(struct le_audio_frame) + tx_stream->iso_interval_data_len);
            if (!frame) {
                break;
            }
            frame->len = 0;
            frame->size = tx_stream->iso_interval_data_len;
            frame->data = (u8 *)(frame + 1);
            tx_stream->buf.frame = frame;
        }
        wlen = remain_len > (frame->size - frame->len) ? (frame->size - frame->len) : remain_len;
        memcpy(frame->data + frame->len, (u8 *)data + offset, wlen);
        frame->len += wlen;
        offset += wlen;
        remain_len -= wlen;
        tx_stream->buf.len += wlen;
        /*printf("tx alloc : %d, %d\n", frame->len, frame->size); */
        if (frame->len >= frame->size) {
            spin_lock(&ctx->lock);
            list_add_tail(&frame->entry, &tx_stream->buf.frames);
            spin_unlock(&ctx->lock);
            tx_stream->buf.frame = NULL;
        }
    }

    return len;
}

int le_audio_local_play_write(void *stream, void *data, int len)
{
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;

    //双声道转单声道时,sacle=2用于调整buf容量和帧长度计算
    u8 scale = 1;
    if (rx_stream->convert2_1) {
        scale = 2;
    }

    spin_lock(&ctx->lock);
    if (rx_stream->frames_len + len / scale > rx_stream->frames_max_size) {
        len = (rx_stream->frames_max_size - rx_stream->frames_len) * scale;
        if (len == 0) {
            spin_unlock(&ctx->lock);
            return 0;
        }
    }
    spin_unlock(&ctx->lock);

    u16 wlen;
    u16 offset = 0;
    u16 remain_len = len;
    struct le_audio_frame *frame;

    int frame_len = rx_stream->isoIntervalUs_len;
    if ((ctx->fmt.isoIntervalUs != ctx->fmt.sdu_period) && (ctx->fmt.sdu_period == 10 * 1000)) { //这里默认10ms 的编码帧才这样处理
        frame_len /= (ctx->fmt.isoIntervalUs / ctx->fmt.sdu_period);
    }
    while (remain_len) {
        frame = rx_stream->frame;
        if (!frame) {
            frame = malloc(sizeof(struct le_audio_frame) + frame_len);
            if (!frame) {
                return 0;
            }
            frame->len = 0;
            frame->size = frame_len;
            frame->data = (u8 *)(frame + 1);
            frame->available = 0;
            rx_stream->frame = frame;
        }
        if (rx_stream->convert2_1) {
            //双声道PCM转单声道:输入数据量为输出的2倍,按scale放大写入量
            wlen = remain_len > ((frame->size - frame->len) * scale) ? ((frame->size - frame->len) * scale) : remain_len;
            if (ctx->fmt.bit_width) {
                if (config_ch_adapter_32bit_enable) {
                    pcm_dual_to_single_32bit_optional(frame->data + frame->len, (u8 *)data + offset, wlen, LEA_TX_DEC_OUTPUT_CHANNEL);
                }
            } else {
                pcm_dual_to_single_optional(frame->data + frame->len, (u8 *)data + offset, wlen, LEA_TX_DEC_OUTPUT_CHANNEL);
            }
        } else {
            wlen = remain_len > (frame->size - frame->len) ? (frame->size - frame->len) : remain_len;
            memcpy(frame->data + frame->len, (u8 *)data + offset, wlen);
        }
        frame->len += (wlen / scale);
        spin_lock(&ctx->lock);
        rx_stream->frames_len += (wlen / scale);
        if (frame->len >= frame->size) {
            list_add_tail(&frame->entry, &rx_stream->frames);
            rx_stream->frame = NULL;
        }
        spin_unlock(&ctx->lock);
        remain_len -= wlen;
        offset += wlen;
        /*printf("play alloc : %d, %d\n", frame->len, frame->size); */
    }

    return len;
}

int le_audio_stream_tx_drain(void *stream)
{
    struct le_audio_tx_stream *tx_stream = (struct le_audio_tx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)tx_stream->parent;

    /*r_printf("tx buffered : %d\n", cbuf_get_data_len(&tx_stream->buf.cbuf));*/
    spin_lock(&ctx->lock);
    struct le_audio_frame *frame, *n;
    list_for_each_entry_safe(frame, n, &tx_stream->buf.frames, entry) {
        __list_del_entry(&frame->entry);
        free(frame);
    }
    if (tx_stream->buf.frame) {
        free(tx_stream->buf.frame);
        tx_stream->buf.frame = NULL;
    }
    tx_stream->buf.len = 0;
    spin_unlock(&ctx->lock);
    return 0;
}

int le_audio_stream_rx_drain(void *stream)
{
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;

    /*r_printf("rx buffered : %d\n", cbuf_get_data_len(&rx_stream->buf.cbuf));*/
    spin_lock(&ctx->lock);
    struct le_audio_frame *frame, *n;
    list_for_each_entry_safe(frame, n, &rx_stream->frames, entry) {
        __list_del_entry(&frame->entry);
        free(frame);
    }
    if (rx_stream->frame) {
        free(rx_stream->frame);
        rx_stream->frame = NULL;
    }
    rx_stream->frames_len = 0;
    spin_unlock(&ctx->lock);
    return 0;
}

int le_audio_stream_rx_frame(void *stream, void *data, int len, u32 timestamp)
{
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;
    struct le_audio_frame *frame = NULL;
    int rlen = len;
    int offset = 0;

#if LE_AUDIO_PLC_TEST_ENABLE
    len = le_audio_plc_test_run(ctx->plc_test, data, len);
#endif

#if LEA_DUAL_STREAM_MERGE_TRANS_MODE //环绕音
    if (len > 2) { //丢包判断
#if (SURROUND_SOUND_FIX_ROLE_EN && (SURROUND_SOUND_ROLE == 1) || (SURROUND_SOUND_ROLE == 2))
        //如果角色固定，并且是立体声数据流
        //立体声(LS(解码左声道)//RS(解码右声道))
        rlen = get_enc_dual_output_frame_len(); //获取立体声编码帧长
#elif (SURROUND_SOUND_FIX_ROLE_EN && (SURROUND_SOUND_ROLE == 3))
        //如果角色固定，并且是单声道数据
        //单声道(SW)    62(立体声的编码长度)
        rlen = get_enc_mono_output_frame_len(); //获取单声道编码帧长
        offset = get_enc_dual_output_frame_len(); // 获取立体声道编码帧长
        /* printf("len :%d",frame->len); */
#elif (SURROUND_SOUND_FIX_ROLE_EN == 0)
        //如果角色不固定
        //立体声(LS(解码左声道)//RS(解码右声道))
        u8 role = get_surround_sound_role();
        if (role == SURROUND_SOUND_RX1_DUAL_L || role == SURROUND_SOUND_RX2_DUAL_R) {
            rlen = get_enc_dual_output_frame_len(); //获取立体声编码帧长
        } else if (role == SURROUND_SOUND_RX3_MONO) {
            //单声道(SW)    62(立体声的编码长度)
            rlen = get_enc_mono_output_frame_len(); //获取单声道编码帧长
            offset = get_enc_dual_output_frame_len(); // 获取立体声道编码帧长
        } else {
            ASSERT(0, "err!! %s, %d, surround sound role is error:%d\n", __func__, __LINE__, role);
        }
#endif
    } else {
        /*丢包*/
        put_buf(data, len);
    }
#endif
    if (rx_stream->frames_len + rlen > rx_stream->frames_max_size) {
        /*printf("frame no buffer.\n");*/
        spin_lock(&ctx->lock);
        if (!list_empty(&rx_stream->frames)) {
            frame = list_first_entry(&rx_stream->frames, struct le_audio_frame, entry);
            list_del(&frame->entry);
            rx_stream->frames_len -= frame->len;
            free(frame);
        }
        spin_unlock(&ctx->lock);
        putchar('H');
        return 0;
    }

    frame = malloc(sizeof(struct le_audio_frame) + rlen);
    if (!frame) {
        return 0;
    }
    frame->data = (u8 *)(frame + 1);
    memcpy(frame->data, (u8 *)data + offset, rlen);
    frame->len = rlen;
    frame->available = 1;
    frame->timestamp = timestamp;
    rx_stream->timestamp = timestamp;

    spin_lock(&ctx->lock);
    list_add_tail(&frame->entry, &rx_stream->frames);
    rx_stream->frames_len += rlen;
    if (ctx->rx_tick_handler) {
        ctx->rx_tick_handler(ctx->rx_tick_priv, LE_AUDIO_RX_WAKEUP);
    }
    spin_unlock(&ctx->lock);
    return len;
}

const u8 pcm_err_frame[4] = {0x55, 0xaa, 0xaa, 0x55};
static void le_audio_stream_local_fill_frame(struct le_audio_rx_stream *rx_stream, u32 timestamp, int latency)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;
    struct le_audio_tx_stream *tx_stream = ctx->tx_stream;
    struct le_audio_frame *frame = NULL;

    if (rx_stream->coding_type == AUDIO_CODING_PCM) {
        if ((tx_stream->coding_type == AUDIO_CODING_LC3 || tx_stream->coding_type == AUDIO_CODING_JLA)) {
            timestamp = (timestamp + (ctx->fmt.frame_dms == 75 ? 4000L : 2500L)) & 0xfffffff;
#if (LE_AUDIO_CODEC_TYPE == AUDIO_CODING_JLA_V2)
        } else if (tx_stream->coding_type == AUDIO_CODING_JLA_V2) {
            u16 input_point = ctx->fmt.frame_dms * ctx->fmt.sample_rate / 1000 / 10;
            u32 time_diff = 0;
            if (!(JLA_V2_FRAMELEN_MASK & 0x8000) || input_point >= 160) { //最高位是0或者点数大于160,jla_v2的延时是1/4帧
                time_diff = ctx->fmt.frame_dms * 1000 / 10 /  4; //(us)
            } else {
                time_diff = ctx->fmt.frame_dms * 1000 / 10; //(us)
            }
            timestamp = (timestamp + time_diff) & 0xfffffff;
#endif
        }
        timestamp = (timestamp + latency) & 0xfffffff;
        int len = rx_stream->isoIntervalUs_len;
        if (rx_stream->frames_len + len > rx_stream->frames_max_size) {
            return ;
        }
        frame = malloc(sizeof(struct le_audio_frame) + len);
        if (!frame) {
            return ;
        }
        frame->data = (u8 *)(frame + 1);
        frame->len = len;
        frame->timestamp = timestamp;
        rx_stream->timestamp = timestamp;
        memset(frame->data, 0, len);
        memcpy(frame->data, pcm_err_frame, sizeof(pcm_err_frame));
        spin_lock(&ctx->lock);
        list_add_tail(&frame->entry, &rx_stream->frames);
        rx_stream->frames_len += len;
        if (ctx->rx_tick_handler) {
            ctx->rx_tick_handler(ctx->rx_tick_priv, LE_AUDIO_RX_WAKEUP);
        }
        spin_unlock(&ctx->lock);
    }
}

static void le_audio_stream_rx_fill_frame(struct le_audio_rx_stream *rx_stream)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;

    if (rx_stream->coding_type == AUDIO_CODING_LC3 || rx_stream->coding_type == AUDIO_CODING_JLA || rx_stream->coding_type == AUDIO_CODING_JLA_V2) {
        rx_stream->timestamp = (rx_stream->timestamp + ctx->fmt.isoIntervalUs) & 0xfffffff;
        u8 jla_err_frame[2] = {0x02, 0x00};
        u8 err_packet[10] = {0};
        u8 frame_num = ctx->fmt.isoIntervalUs / 100 / ctx->fmt.frame_dms;
        for (int i = 0; i < frame_num; i++) {
            memcpy(&err_packet[i * 2], jla_err_frame, 2);
        }
        le_audio_stream_rx_frame(rx_stream, err_packet, frame_num * 2, rx_stream->timestamp);
    }

}

void le_audio_stream_rx_disconnect(void *stream)
{
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)stream;
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)rx_stream->parent;

    spin_lock(&ctx->lock);
    rx_stream->online = 0;

    if (ctx->rx_tick_handler) {
        ctx->rx_tick_handler(ctx->rx_tick_priv, LE_AUDIO_RX_DISCONNECT);
    }

    le_audio_stream_rx_fill_frame(rx_stream);

    /* rx_stream->fill_data_timer = sys_hi_timer_add(rx_stream, (void *)le_audio_stream_rx_fill_frame, ctx->fmt.isoIntervalUs / 1000); */

    spin_unlock(&ctx->lock);
}

struct le_audio_frame *le_audio_stream_get_frame(void *le_audio)
{
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_rx_stream *rx_stream = (struct le_audio_rx_stream *)ctx->rx_stream;
    struct le_audio_frame *frame = NULL;

    if (!ctx || !rx_stream) {
        return NULL;
    }

    spin_lock(&ctx->lock);
#if LEA_LOCAL_SYNC_PLAY_EN
    if (!rx_stream->play_start) {
        rx_stream->play_start = 1;
    }
#endif
    /* get_frame: */
    if (!list_empty(&rx_stream->frames)) {
        frame = list_first_entry(&rx_stream->frames, struct le_audio_frame, entry);
        if (!frame->available) {
            frame = NULL;
        } else {
            list_del(&frame->entry);
        }
    }

    //if (!frame && !rx_stream->online) {
    //  if (rx_stream->coding_type == AUDIO_CODING_LC3 || rx_stream->coding_type == AUDIO_CODING_JLA || rx_stream->coding_type == AUDIO_CODING_JLA_V2) {
    //   le_audio_stream_rx_fill_frame(rx_stream);
    //    goto get_frame;
    // }
    //}

    spin_unlock(&ctx->lock);

    return frame;
}

int le_audio_stream_get_frame_num(void *le_audio, u8 available)
{
    if (!le_audio) {
        return 0;
    }
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_rx_stream *rx_stream = ctx->rx_stream;
    struct le_audio_frame *frame = NULL;

    if (!rx_stream) {
        return 0;
    }
    int unread_num = 0;
    int available_num = 0;

    spin_lock(&ctx->lock);
    if (!list_empty(&rx_stream->frames)) {
        list_for_each_entry(frame, &rx_stream->frames, entry) {
            if (frame->available) {
                available_num++;
            } else {
                unread_num++;
            }
        }
    }
    spin_unlock(&ctx->lock);

    if (available) {
        return available_num;
    } else {
        return unread_num;
    }
}

void le_audio_stream_free_frame(void *le_audio, struct le_audio_frame *frame)
{
    if (!le_audio) {
        return;
    }
    struct le_audio_stream_context *ctx = (struct le_audio_stream_context *)le_audio;
    struct le_audio_rx_stream *rx_stream = ctx->rx_stream;
    if (!rx_stream) {
        return;
    }

    spin_lock(&ctx->lock);
    rx_stream->frames_len -= frame->len;
    spin_unlock(&ctx->lock);
    free(frame);
}
