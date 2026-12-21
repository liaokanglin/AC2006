#include "bt_tx_channel.h"
#include "os/os_api.h"
#include "jlstream.h"
#include "classic/hci_lmp.h"
#include "media/audio_base.h"
#include "app_config.h"
#include "generic/list.h"
#if (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)
#include "le_audio_tx.h"
#endif

#define LOG_TAG             "[BT_TX]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_BT_TX_CHANNEL_ENABLE

/*
 * bt_tx_channel — 蓝牙通用发送通道抽象层
 * 聚合 ESCO / AI_TX / LE_AUDIO 三种 Transport，提供 cfifo 多路混音。
 * Syncts 由各 node 自行管理，bt_tx_channel 通过 tx_callback 提供 tick 通知。
 */

// =====================================================================
// 私有结构（调度/状态/cfifo，外部不可见）
// =====================================================================
struct bt_tx_channel_priv {
    u8 passthrough;
    u8 state;                  // bt_tx_channel_state
    u8 le_interval_continue;
    u16 tx_limit;
    u8 msg_pending;
    s8 wait_tx;
    u16 encoded_frame_len;
    u16 iso_interval_len;
    u16 delay_time;
    u8 *buffer;
    struct audio_cfifo fifo;
    struct list_head ch_list;
    union {
        u8 bt_addr[6];
        void *bt_ai_tx_hdl;
        void *le_audio;
    };
    OS_MUTEX mutex;
    int (*send_func)(u8 *data, u32 len);
};

static LIST_HEAD(g_bt_tx_list);

// =====================================================================
// 前向声明
// =====================================================================
static void bt_esco_tx_tick_handler(void *priv, u32 clkn);
static int bt_le_audio_tx_tick_handler(void *priv, int period, u32 send_timestamp);
static struct bt_tx_channel_context *bt_tx_channel_create(void *bt_addr,
        u32 buffer_time, u32 coding_type, struct encoder_fmt *fmt, u8 type);
static void bt_tx_channel_destroy(struct bt_tx_channel_context *ctx);

// 生命周期状态机
enum bt_tx_channel_state {
    BT_TX_STATE_CREATED  = 0,
    BT_TX_STATE_PREPARED = 1,
    BT_TX_STATE_STARTED  = 2,
    BT_TX_STATE_STOPPED  = 3,
};

// =====================================================================
// 生命周期管理
// =====================================================================

// Transport 虚表前向声明
static const struct bt_tx_transport_ops transport_ops_table[];

void bt_tx_channel_init(const char *task_name)
{
    if (list_empty(&g_bt_tx_list)) {
        task_create(bt_tx_channel_task, NULL, BT_TX_TASK);
        log_info("BT TX channel task created: %s", BT_TX_TASK);
    }
}

static struct bt_tx_channel_context *bt_tx_channel_create(void *bt_addr,
        u32 buffer_time, u32 coding_type, struct encoder_fmt *fmt, u8 type)
{
    struct bt_tx_channel_context *ctx;

    ctx = (struct bt_tx_channel_context *)zalloc(sizeof(struct bt_tx_channel_context));
    if (!ctx) {
        log_error("Failed to allocate channel context");
        return NULL;
    }

    ctx->priv = (struct bt_tx_channel_priv *)zalloc(sizeof(struct bt_tx_channel_priv));
    if (!ctx->priv) {
        log_error("Failed to allocate channel private context");
        free(ctx);
        return NULL;
    }

    int bytes_per_sample = (fmt->bit_width ? 4 : 2) * fmt->ch_num;
    int buffer_size = buffer_time * fmt->sample_rate / 1000 * bytes_per_sample;

    log_info("buffer size : %d\n", buffer_size);
    ctx->priv->buffer = malloc(buffer_size);
    if (!ctx->priv->buffer) {
        log_error("Failed to allocate buffer: size=%d, sample_rate : %d", buffer_size, fmt->sample_rate);
        free(ctx->priv);
        free(ctx);
        return NULL;
    }

    audio_cfifo_init(&ctx->priv->fifo, ctx->priv->buffer, buffer_size, fmt->sample_rate, fmt->ch_num);
    INIT_LIST_HEAD(&ctx->priv->ch_list);
    os_mutex_create(&ctx->priv->mutex);
    ctx->priv->state = BT_TX_STATE_CREATED;
    ctx->type = type;
    memcpy(&ctx->fmt, fmt, sizeof(ctx->fmt));
    ctx->coding_type = coding_type;
    ctx->priv->delay_time = buffer_time;
    ctx->transport = &transport_ops_table[type];

    if (ctx->type == BT_AI_TX_TYPE) {
        // AI_TX: 以 send_func 作为通道标识
        ctx->priv->bt_ai_tx_hdl = bt_addr;
        ctx->priv->send_func = (int (*)(u8 *, u32))bt_addr;
    } else if (ctx->type == BT_ESCO_TYPE) {
        memcpy(ctx->priv->bt_addr, bt_addr, 6);
    } else if (ctx->type == BT_LE_AUDIO_TYPE) {
        // bt_addr 实际为 le_audio_stream 句柄
        ctx->priv->le_audio = bt_addr;
    }

    list_add(&ctx->entry, &g_bt_tx_list);

    log_info("TX channel created: type=%d, buffer_size=%d, sample_rate=%d, ch=%d, bit=%d",
             type, buffer_size, ctx->fmt.sample_rate, ctx->fmt.ch_num, ctx->fmt.bit_width);
    return ctx;
}

static void bt_tx_channel_destroy(struct bt_tx_channel_context *ctx)
{
    if (!ctx) {
        return;
    }

    if (list_empty(&ctx->priv->ch_list)) {
        list_del(&ctx->entry);
        if (ctx->priv->buffer) {
            free(ctx->priv->buffer);
            ctx->priv->buffer = NULL;
        }
        free(ctx->priv);
        free(ctx);
    }

    if (list_empty(&g_bt_tx_list)) {
        task_kill(BT_TX_TASK);
        log_info("BT TX channel task killed");
    }
}

void *bt_tx_channel_open(void *bt_addr, int buffer_time, u32 coding_type, struct encoder_fmt *fmt, u8 type)
{
    struct bt_tx_sub_channel *ch;
    struct bt_tx_channel_context *ctx;

    bt_tx_channel_init(NULL);

    ch = (struct bt_tx_sub_channel *)zalloc(sizeof(struct bt_tx_sub_channel));
    if (!ch) {
        log_error("Failed to allocate sub channel");
        return NULL;
    }

    // 同一 bt_addr + type 复用已有的 channel context
    list_for_each_entry(ctx, &g_bt_tx_list, entry) {
        if (ctx->type == type) {

            if (type == BT_ESCO_TYPE) {
#if TCFG_BT_HELMET_CASCADE_INTERCOM_ENABLE
                if (ctx->type == type && memcmp(ctx->priv->bt_addr, bt_addr, 6) == 0) {
                    ch->tx = ctx;
                    log_info("Reusing existing TX channel for bt_addr");
                    return ch;
                }
#else
                if (ctx->type == type) {
                    ch->tx = ctx;
                    return ch;
                }
#endif
            }
#if TCFG_AI_TX_NODE_ENABLE
            if (type == BT_AI_TX_TYPE && ctx->priv->bt_ai_tx_hdl == bt_addr) {
                ch->tx = ctx;
                return ch;
            }
#endif
        }
    }

    // 创建新的 channel context
    ctx = bt_tx_channel_create(bt_addr, buffer_time, coding_type, fmt, type);
    if (!ctx) {
        free(ch);
        return NULL;
    }
    ch->tx = ctx;
    return ch;
}

int bt_tx_channel_prepare(void *tx_ch, u16 frame_len, u16 tx_frames)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;
    int err = 0;
    u16 frames_per_iso_interval = 1;

    if (!ctx) {
        return -EINVAL;
    }

    if (ctx->priv->state != BT_TX_STATE_CREATED) {
        log_error("bt_tx_channel_prepare: invalid state %d, expected CREATED", ctx->priv->state);
        return -EINVAL;
    }

    os_mutex_pend(&ctx->priv->mutex, 0);

    // Transport 后端初始化
    ctx->transport->prepare(ctx, frame_len, &frames_per_iso_interval);

    // 创建编码器
    ctx->tx_frames = tx_frames * frames_per_iso_interval;
    if (!ctx->encoder && !ctx->priv->passthrough) {
        int ret = bt_tx_encoder_open(ctx, frame_len);
        if (ret == -ENODEV) {
            ctx->priv->passthrough = 1;
            log_info("No encoder for coding_type=0x%x, using passthrough", ctx->coding_type);
        } else if (ret < 0) {
            err = ret;
        }
    }

    if (!err) {
        ctx->priv->state = BT_TX_STATE_PREPARED;
    }

    os_mutex_post(&ctx->priv->mutex);
    return err;
}

int bt_tx_channel_start(void *tx_ch)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (!ctx) {
        return -EINVAL;
    }

    if (ctx->priv->state != BT_TX_STATE_PREPARED) {
        log_error("bt_tx_channel_start: invalid state %d, expected PREPARED", ctx->priv->state);
        return -EINVAL;
    }

    os_mutex_pend(&ctx->priv->mutex, 0);

    // 首个 start: 预缓冲后注册 tick
    if (list_empty(&ctx->priv->ch_list)) {
        ctx->transport->register_tick(ctx, ch);
    }

    ctx->priv->state = BT_TX_STATE_STARTED;

    log_info("Sub channel started");
    os_mutex_post(&ctx->priv->mutex);

    return 0;
}

int bt_tx_channel_stop(void *tx_ch)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (!ctx) {
        return -EINVAL;
    }

    if (ctx->priv->state != BT_TX_STATE_STARTED) {
        log_error("bt_tx_channel_stop: invalid state %d, expected STARTED", ctx->priv->state);
        return -EINVAL;
    }

    os_mutex_pend(&ctx->priv->mutex, 0);

    if (ch->fifo_init) {
        audio_cfifo_channel_del(&ch->pcm_ch);
        local_irq_disable();
        list_del(&ch->entry);
        local_irq_enable();
        ch->fifo_init = 0;
    }

    // 末尾 stop: 注销 tick + 关闭编码器
    if (list_empty(&ctx->priv->ch_list)) {
        ctx->transport->unregister_tick(ctx);
        ctx->priv->state = BT_TX_STATE_STOPPED;
        bt_tx_encoder_close(ctx);
    }

    os_mutex_post(&ctx->priv->mutex);
    log_info("Sub channel stopped");
    return 0;
}

void bt_tx_channel_close(void *tx_ch)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx;

    if (!ch) {
        return;
    }

    ctx = ch->tx;

    // 如果还在 ch_list 中，先 stop
    os_mutex_pend(&ctx->priv->mutex, 0);
    if (ch->fifo_init) {
        audio_cfifo_channel_del(&ch->pcm_ch);
        local_irq_disable();
        list_del(&ch->entry);
        local_irq_enable();
    }
    os_mutex_post(&ctx->priv->mutex);

    free(ch);

    if (ctx) {
        bt_tx_channel_destroy(ctx);
    }
}

// =====================================================================
// 内部访问器（供 bt_tx_encode.c 跨文件访问私有字段）
// =====================================================================

struct list_head *bt_tx_channel_get_ch_list(struct bt_tx_channel_context *ctx)
{
    return &ctx->priv->ch_list;
}

// 统一 post 入口，由 write 和 tick_handler 调用
static int bt_tx_try_post_msg(struct bt_tx_channel_context *ctx, u8 from_tx_tick, int partial_write)
{
    if (ctx->priv->passthrough) {
        return 0;
    }
    if (ctx->priv->msg_pending) {
        return 0;       // 已有消息在队列中
    }
    if (ctx->priv->wait_tx > 0) {
        return 0;       // 等待发送回执
    }
    if (ctx->type == BT_AI_TX_TYPE) {
        if (audio_cfifo_get_unread_samples(&ctx->priv->fifo) <
            ctx->transport->pcm_per_codec_frame(ctx)) {
            return 0;
        }
    }
    int err = os_taskq_post_msg(BT_TX_TASK, 3, (int)BT_TX_FRAME, (int)ctx,
                                ctx->type == BT_AI_TX_TYPE ? partial_write : from_tx_tick);
    if (err == OS_NO_ERR) {
        ctx->priv->msg_pending = 1;
        return 1;
    }
    log_error("bt tx post enc msg error.");
    return 0;
}

// =====================================================================
// 数据操作
// =====================================================================

int bt_tx_channel_write(void *tx_ch, void *data, int len, u32 timestamp)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;
    int wlen;

    if (!ctx) {
        return 0;
    }

    // passthrough: 直接发送，不经过 cfifo/编码器
    if (ctx->priv->passthrough) {
#if (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)
        if (ctx->type == BT_LE_AUDIO_TYPE && ctx->priv->le_audio) {
            return le_audio_tx_write(ctx->priv->le_audio, (u8 *)data, len, LE_AUDIO_WRITE_TX);
        }
#endif
        if (ctx->priv->send_func) {
            return ctx->priv->send_func((u8 *)data, len);
        }
        // ESCO 透传
        if (ctx->type == BT_ESCO_TYPE) {
            bt_esco_tx_packet(ctx, data, len);
        }
        return len;
    }

    // cfifo 写入
    os_mutex_pend(&ctx->priv->mutex, 0);
    if (!ch->fifo_init) {
        audio_cfifo_channel_add(&ctx->priv->fifo, &ch->pcm_ch, ctx->priv->delay_time, WRITE_MODE_BLOCK);
        local_irq_disable();
        list_add(&ch->entry, &ctx->priv->ch_list);
        local_irq_enable();
        ch->fifo_init = 1;
    }
#ifdef BUILD_AUDIO_CFIFO_V0
    wlen = audio_cfifo_channel_write(&ch->pcm_ch, data, len);
#else
    wlen = audio_cfifo_channel_write(&ch->pcm_ch, data, len, 0);
#endif
    os_mutex_post(&ctx->priv->mutex);

    // 统一 post 条件，避免重复 post_msg
    local_irq_disable();
    bt_tx_try_post_msg(ctx, 0, wlen < len ? 1 : 0);
    local_irq_enable();

    return wlen;
}

int bt_tx_channel_write_silence(void *tx_ch, int len)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (!ctx) {
        return 0;
    }

    os_mutex_pend(&ctx->priv->mutex, 0);
    if (!ch->fifo_init) {
        audio_cfifo_channel_add(&ctx->priv->fifo, &ch->pcm_ch, ctx->priv->delay_time, WRITE_MODE_BLOCK);
        local_irq_disable();
        list_add(&ch->entry, &ctx->priv->ch_list);
        local_irq_enable();
        ch->fifo_init = 1;
    }
    int wlen = audio_cfifo_channel_write_fixed_data(&ch->pcm_ch, 0, len);
    r_printf("bt tx channel write silence: %d, %d\n", wlen, len);
    os_mutex_post(&ctx->priv->mutex);
    return wlen;
}

// =====================================================================
// 回调与配置
// =====================================================================

void bt_tx_channel_set_tx_callback(void *tx_ch, void *priv,
                                   void (*callback)(void *priv, u32 pcm_frames, u32 time))
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    ch->tx_cb_priv = priv;
    ch->tx_callback = callback;
}

void bt_tx_channel_set_passthrough_mode(void *tx_ch, u8 enable)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (ctx) {
        ctx->priv->passthrough = enable;
    }
}

void bt_tx_channel_add_overflow(void *tx_ch, int pcms)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    if (!ch) {
        return;
    }
    local_irq_disable();
    ch->overflow_pcms += pcms;
    local_irq_enable();
}

void bt_tx_channel_set_swb(void *tx_ch, u8 swb)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (ctx) {
        ctx->swb = swb;
    }
}

// =====================================================================
// 状态查询
// =====================================================================

int bt_tx_channel_buffered_pcms(void *tx_ch)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (!ctx || !ch->fifo_init) {
        return 0;
    }
    return audio_cfifo_channel_unread_samples(&ch->pcm_ch);
}

int bt_tx_channel_get_unsend_frames(void *tx_ch)
{
    struct bt_tx_sub_channel *ch = (struct bt_tx_sub_channel *)tx_ch;
    struct bt_tx_channel_context *ctx = ch->tx;

    if (!ctx) {
        return 0;
    }
    return ctx->priv->tx_limit;
}

// =====================================================================
// Transport 虚表实现
// =====================================================================

// --- ESCO ---
static void esco_transport_send_frame(struct bt_tx_channel_context *ctx, u8 *enc, int enc_len,
                                      u8 *pcm, int pcm_len)
{
    bt_esco_tx_packet(ctx, enc, enc_len);
    local_irq_disable();
    ctx->priv->wait_tx++;
    local_irq_enable();
}

static int esco_transport_should_continue(struct bt_tx_channel_context *ctx)
{
    return 0;  // ESCO: 每次 Tick 只发一帧
}

static int esco_transport_pcm_per_codec_frame(struct bt_tx_channel_context *ctx)
{
    switch (ctx->fmt.sample_rate) {
    case 8000:
        return 60;
    case 16000:
        return 120;
    case 32000:
        return 240;
    default:
        return 120;
    }
}

static int esco_transport_register_tick(struct bt_tx_channel_context *ctx, struct bt_tx_sub_channel *ch)
{
    lmp_esco_set_tx_notify(ctx->priv->bt_addr, ctx, bt_esco_tx_tick_handler);
    log_info("ESCO TX notify registered");
    return 0;
}

static int esco_transport_unregister_tick(struct bt_tx_channel_context *ctx)
{
    lmp_esco_set_tx_notify(ctx->priv->bt_addr, NULL, NULL);
    return 0;
}

static int esco_transport_prepare(struct bt_tx_channel_context *ctx, u16 frame_len, u16 *frames_per_interval)
{
    return 0;
}

// --- AI_TX Transport 后端 ---
static void ai_transport_send_frame(struct bt_tx_channel_context *ctx, u8 *enc, int enc_len,
                                    u8 *pcm, int pcm_len)
{
    if (ctx->priv->send_func) {
        ctx->priv->send_func(enc, enc_len);
    }
    local_irq_disable();
    ctx->priv->wait_tx = 0;
    local_irq_enable();
}

static int ai_transport_should_continue(struct bt_tx_channel_context *ctx)
{
    return 0;  // AI_TX: 每次只发一帧，由 write 路径再次触发
}

static int ai_transport_pcm_per_codec_frame(struct bt_tx_channel_context *ctx)
{
#if TCFG_AI_TX_NODE_ENABLE
    return ctx->fmt.frame_dms * ctx->fmt.sample_rate / 10000;
#else
    return 120;
#endif
}

static int ai_transport_register_tick(struct bt_tx_channel_context *ctx, struct bt_tx_sub_channel *ch)
{
    return 0;  // AI_TX: 数据驱动，不需要 tick
}

static int ai_transport_unregister_tick(struct bt_tx_channel_context *ctx)
{
    return 0;
}

static int ai_transport_prepare(struct bt_tx_channel_context *ctx, u16 frame_len, u16 *frames_per_interval)
{
    return 0;
}

// --- LE_AUDIO Transport 后端 ---
#if (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)
static void le_transport_send_frame(struct bt_tx_channel_context *ctx, u8 *enc, int enc_len,
                                    u8 *pcm, int pcm_len)
{
    le_audio_tx_write(ctx->priv->le_audio, enc, enc_len, LE_AUDIO_WRITE_TX);
    if (pcm) {
        le_audio_tx_write(ctx->priv->le_audio, pcm, pcm_len, LE_AUDIO_WRITE_PLAY);
    }
    local_irq_disable();
    ctx->priv->encoded_frame_len += enc_len;
    if (ctx->priv->encoded_frame_len < ctx->priv->iso_interval_len) {
        ctx->priv->le_interval_continue = 1;
        local_irq_enable();
        return;
    }
    ctx->priv->encoded_frame_len = 0;
    ctx->priv->le_interval_continue = 0;
    ctx->priv->wait_tx++;
    local_irq_enable();
}

static int le_transport_should_continue(struct bt_tx_channel_context *ctx)
{
    return ctx->priv->le_interval_continue;
}

static int le_transport_pcm_per_codec_frame(struct bt_tx_channel_context *ctx)
{
    return ctx->fmt.frame_dms * ctx->fmt.sample_rate / 10000;
}

static int le_transport_register_tick(struct bt_tx_channel_context *ctx, struct bt_tx_sub_channel *ch)
{
    le_audio_tx_set_tick(ctx->priv->le_audio, ctx, bt_le_audio_tx_tick_handler, 0);
    log_info("LE Audio TX tick registered");
    return 0;
}

static int le_transport_unregister_tick(struct bt_tx_channel_context *ctx)
{
    le_audio_tx_set_tick(ctx->priv->le_audio, NULL, NULL, 0);
    return 0;
}

static int le_transport_prepare(struct bt_tx_channel_context *ctx, u16 frame_len, u16 *frames_per_interval)
{
    le_audio_tx_start(ctx->priv->le_audio, LE_AUDIO_TX_START_TX,
                      ctx->coding_type, ctx->fmt.sample_rate, 0, 0);
#if LEA_LOCAL_SYNC_PLAY_EN
    le_audio_tx_start(ctx->priv->le_audio, LE_AUDIO_TX_START_LOCAL,
                      AUDIO_CODING_PCM, ctx->fmt.sample_rate, 0, ctx->fmt.ch_num);
#endif
    ctx->priv->encoded_frame_len = 0;
    ctx->priv->iso_interval_len = le_audio_tx_iso_interval_len(ctx->priv->le_audio);
    *frames_per_interval = le_audio_tx_iso_interval_len(ctx->priv->le_audio) / frame_len;
    return 0;
}
#endif // (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)

// Transport 虚表
static const struct bt_tx_transport_ops transport_ops_table[] = {
    [BT_ESCO_TYPE] = {
        .send_frame          = esco_transport_send_frame,
        .should_continue     = esco_transport_should_continue,
        .pcm_per_codec_frame = esco_transport_pcm_per_codec_frame,
        .register_tick       = esco_transport_register_tick,
        .unregister_tick     = esco_transport_unregister_tick,
        .prepare             = esco_transport_prepare,
    },
#if TCFG_AI_TX_NODE_ENABLE
    [BT_AI_TX_TYPE] = {
        .send_frame          = ai_transport_send_frame,
        .should_continue     = ai_transport_should_continue,
        .pcm_per_codec_frame = ai_transport_pcm_per_codec_frame,
        .register_tick       = ai_transport_register_tick,
        .unregister_tick     = ai_transport_unregister_tick,
        .prepare             = ai_transport_prepare,
    },
#endif
#if (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)
    [BT_LE_AUDIO_TYPE] = {
        .send_frame          = le_transport_send_frame,
        .should_continue     = le_transport_should_continue,
        .pcm_per_codec_frame = le_transport_pcm_per_codec_frame,
        .register_tick       = le_transport_register_tick,
        .unregister_tick     = le_transport_unregister_tick,
        .prepare             = le_transport_prepare,
    },
#endif
};

void bt_esco_tx_packet(struct bt_tx_channel_context *ctx, u8 *data, int len)
{
#if TCFG_BT_HELMET_CASCADE_INTERCOM_ENABLE
    lmp_private_send_esco_packet_with_addr(ctx->priv->bt_addr, data, len);
#else
    lmp_private_send_esco_packet(NULL, data, len);
#endif
}

int bt_tx_get_pcms_of_codec_frame(struct bt_tx_channel_context *ctx)
{
    return ctx->transport->pcm_per_codec_frame(ctx);
}

int bt_tx_encode_read_pcms(struct bt_tx_channel_context *ctx, u8 *buf, int len, u8 from_tx_tick)
{
    struct bt_tx_sub_channel *ch, *p;
    u8 ch_underrun = 0;
    u16 buf_len = 0;

    // 检查所有子通道是否有欠载
    list_for_each_entry(p, &ctx->priv->ch_list, entry) {
        buf_len = audio_cfifo_channel_unread_samples(&p->pcm_ch) * ctx->fmt.ch_num * (ctx->fmt.bit_width ? 4 : 2);
        if (buf_len < len) {
            ch_underrun = 1;
            p->under_pcm_len = len - buf_len;
            log_debug("PCM underrun: samples=%d, required=%d", buf_len, len);
        }
    }

    if (!from_tx_tick && ch_underrun) {
        return 0;
    }

    // 从 cfifo 读取混音后的 PCM 数据
    u32 rlen = audio_cfifo_read_data(&ctx->priv->fifo, (s16 *)buf, len);
    if (!rlen) {
        return 0;
    }

    // 欠载数据转为过载
    if (from_tx_tick && ch_underrun) {
        list_for_each_entry(p, &ctx->priv->ch_list, entry) {
            if (p->under_pcm_len) {
                p->overflow_pcms += p->under_pcm_len / ctx->fmt.ch_num / (ctx->fmt.bit_width ? 4 : 2);
                p->under_pcm_len = 0;
                //putchar('*');
            }
        }
    }
    return rlen;
}

// =====================================================================
// ISO Tick 处理（核心抽象：ESCO/LE Audio 共用）
//
// pcm_frames: 本次 tick 对应的 PCM 帧数（ESCO 传 ctx->tx_frames，
//             LE Audio 传实时计算的 pcm_frames）
// time:       时间戳（ESCO 传 clkn，LE Audio 传 tx_timestamp）
// =====================================================================
static void bt_iso_tx_tick_handler(struct bt_tx_channel_context *ctx, int pcm_frames, u32 time)
{
    struct bt_tx_sub_channel *ch;

    if (!ctx) {
        return;
    }

    local_irq_disable();
    // Tick 触发编码任务
    ctx->priv->wait_tx--;
    bt_tx_try_post_msg(ctx, 1, 0);

    // 遍历子通道，处理溢载并调用 syncts/tx 回调
    list_for_each_entry(ch, &ctx->priv->ch_list, entry) {
        int effective_frames = pcm_frames;
        if (ch->overflow_pcms) {
            effective_frames -= ch->overflow_pcms;
            ch->overflow_pcms -= pcm_frames;
            if (ch->overflow_pcms < 0) {
                ch->overflow_pcms = 0;
            }
            if (effective_frames < 0) {
                effective_frames = 0;
            }
        }
        if (ch->tx_callback) {
            ch->tx_callback(ch->tx_cb_priv, effective_frames, time);
        }
    }

    local_irq_enable();
}

// =====================================================================
// Tick 处理（ESCO 时钟回调 — 薄封装）
// =====================================================================
static void bt_esco_tx_tick_handler(void *priv, u32 clkn)
{
    struct bt_tx_channel_context *ctx = (struct bt_tx_channel_context *)priv;

    if (!ctx) {
        return;
    }

    bt_iso_tx_tick_handler(ctx, ctx->tx_frames, clkn);
}

// =====================================================================
// LE Audio Tick 处理（内嵌在 bt_tx_channel，通过 ch->tx_callback 关联上层）
//
// 由 le_audio_tx_set_tick 注册，priv = bt_tx_sub_channel *，
// 计算 pcm_frames 后委托 bt_iso_tx_tick_handler 完成 tx_limit/溢载/tx_callback
// =====================================================================
#if (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)
int bt_le_audio_tx_tick_handler(void *priv, int period, u32 send_timestamp)
{
    struct bt_tx_channel_context *ctx = (struct bt_tx_channel_context *)priv;

    int pcm_frames = period * ctx->fmt.sample_rate / 1000000;
    bt_iso_tx_tick_handler(ctx, pcm_frames, send_timestamp);
    return 0;
}
#endif

// =====================================================================
// 通道帧处理
//
// 调用链: bt_tx_channel_task → BT_TX_FRAME → bt_tx_frame()
//         → bt_tx_encode_read_pcms() → bt_tx_encode_frame() → bt_channel_send_frame()
// =====================================================================

// 编码帧发送（类型分发 → Transport 虚表）
int bt_channel_send_frame(struct bt_tx_channel_context *ctx, u8 *enc_frame, int frame_len,
                          u8 *pcm_frame, int pcm_len)
{
    ctx->transport->send_frame(ctx, enc_frame, frame_len, pcm_frame, pcm_len);
    return 1;
}

// bt_tx_frame — 单帧处理: PCM读取 → 编码 → 发送
static void bt_tx_frame(struct bt_tx_channel_context *ctx, u8 from_tx_tick)
{
    u8 *pcm_frame = NULL;
    u8 *enc_frame = NULL;

    if (!ctx) {
        return;
    }
    os_mutex_pend(&ctx->priv->mutex, 0);
    if (ctx->priv->state < BT_TX_STATE_PREPARED || list_empty(&ctx->priv->ch_list)) {
        os_mutex_post(&ctx->priv->mutex);
        return;
    }

    // 积压帧跳过：非 AI_TX 类型在 tx_limit > 0 时跳过本次编码
    if (ctx->priv->tx_limit && ctx->type != BT_AI_TX_TYPE) {
        goto exit;
    }

    pcm_frame = malloc(ctx->pcm_frame_len);
    if (!pcm_frame) {
        os_mutex_post(&ctx->priv->mutex);
        return;
    }

    enc_frame = malloc(ctx->frame_len);
    if (!enc_frame) {
        free(pcm_frame);
        os_mutex_post(&ctx->priv->mutex);
        return;
    }

    do {
        u32 rlen = bt_tx_encode_read_pcms(ctx, pcm_frame, ctx->pcm_frame_len, from_tx_tick);
        if (!rlen) {
            break;
        }

        // 编码: 委托给 bt_tx_encode.c
        int frame_len = bt_tx_encode_frame(ctx, pcm_frame, ctx->pcm_frame_len, enc_frame);
        if (!frame_len) {
            log_error("encode frame failed");
            break;
        }

        // 发送（Transport 虚表分发）
        ctx->transport->send_frame(ctx, enc_frame, frame_len, pcm_frame, ctx->pcm_frame_len);
    } while (ctx->transport->should_continue(ctx));

    free(pcm_frame);
    free(enc_frame);

exit:
    os_mutex_post(&ctx->priv->mutex);
}

// =====================================================================
// 通道任务（bt_tx_channel_task）
//
// 核心调度任务，从 os_taskq 接收 BT_TX_FRAME 消息，
// 委托 bt_tx_frame() 完成 PCM读取 → 编码 → 发送 的完整流程。
// =====================================================================
void bt_tx_channel_task(void *priv)
{
    int res;
    int msg[4];

    while (1) {
        res = os_taskq_pend(NULL, msg, 4);
        if (res != OS_TASKQ) {
            continue;
        }
        struct bt_tx_channel_context *ctx = (struct bt_tx_channel_context *)msg[2];
        switch (msg[1]) {
        case BT_TX_FRAME:
            bt_tx_frame(ctx, msg[3]);
            local_irq_disable();
            ctx->priv->msg_pending = 0;
            local_irq_enable();
            break;
        }
    }
}

#endif // TCFG_BT_TX_CHANNEL_ENABLE
