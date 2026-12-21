/*
 * le_audio_tx — le_audio_stream 聚合封装，以 le_audio 为 key 管理 tx/rx 生命周期。
 */
#include "le_audio_tx.h"
#include "le_audio_stream.h"
#include "os/os_api.h"
#include "app_config.h"
#include "generic/list.h"

extern uint32_t bb_le_clk_get_time_us(void);

// =====================================================================
// 内部结构
// =====================================================================
struct le_audio_tx_ctx {
    void *le_audio;           // key
    void *tx_stream;
    void *rx_stream;

    u32 coding_type;
    int sample_rate;
    u8 tick_registered;
    u8 ch;

    struct list_head entry;
};

static LIST_HEAD(g_le_audio_tx_list);

static struct le_audio_tx_ctx *le_audio_tx_find(void *le_audio)
{
    struct le_audio_tx_ctx *ctx;

    list_for_each_entry(ctx, &g_le_audio_tx_list, entry) {
        if (ctx->le_audio == le_audio) {
            return ctx;
        }
    }
    return NULL;
}

static struct le_audio_tx_ctx *le_audio_tx_find_or_create(void *le_audio)
{
    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (ctx) {
        return ctx;
    }

    ctx = (struct le_audio_tx_ctx *)zalloc(sizeof(struct le_audio_tx_ctx));
    if (!ctx) {
        return NULL;
    }
    ctx->le_audio = le_audio;
    list_add(&ctx->entry, &g_le_audio_tx_list);
    return ctx;
}

// =====================================================================
// 生命周期
// =====================================================================

void le_audio_tx_init(void *le_audio, int cmd)
{
    if (!le_audio) {
        return;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find_or_create(le_audio);
    if (!ctx) {
        return;
    }

    if (cmd == LE_AUDIO_TX_INIT_RX) {
#if LEA_LOCAL_SYNC_PLAY_EN
        // 预打开 rx_stream，避免在发送流挂起时获取不到参数
        if (!ctx->rx_stream) {
            ctx->rx_stream = le_audio_stream_rx_open(le_audio, AUDIO_CODING_PCM);
        }
#endif
    }
    // LE_AUDIO_TX_INIT_TX: context 已创建，后续由 start 完成
}

void le_audio_tx_set_tick(void *le_audio, void *priv,
                          int (*tick_cb)(void *priv, int period, u32 timestamp), u8 ch)
{
    if (!le_audio) {
        return;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        return;
    }

    le_audio_stream_set_tx_tick_handler(le_audio, priv, tick_cb, ch);
    if (tick_cb) {
        ctx->tick_registered = 1;
        ctx->ch = ch;
    } else {
        ctx->tick_registered = 0;
    }
}

int le_audio_tx_start(void *le_audio, int type, u32 coding_type, int sample_rate,
                      u16 head_len, u8 nch)
{
    if (!le_audio) {
        return -1;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        ctx = le_audio_tx_find_or_create(le_audio);
    }
    if (!ctx) {
        return -1;
    }

    ctx->coding_type = coding_type;
    ctx->sample_rate = sample_rate;

    if (type == LE_AUDIO_TX_START_TX) {
        if (!ctx->tx_stream) {
            ctx->tx_stream = le_audio_stream_tx_open(le_audio, coding_type,
                             head_len, NULL, NULL);
        }
    } else if (type == LE_AUDIO_TX_START_LOCAL) {
#if LEA_LOCAL_SYNC_PLAY_EN
        if (!ctx->rx_stream) {
            ctx->rx_stream = le_audio_stream_rx_open(le_audio, coding_type);
        }
        le_audio_stream_rx_buf_init(le_audio, coding_type, nch);
#endif
    }

    return 0;
}

void le_audio_tx_stop(void *le_audio)
{
    if (!le_audio) {
        return;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        return;
    }

    // 注销 tick handler
    if (ctx->tick_registered) {
        le_audio_stream_set_tx_tick_handler(le_audio, NULL, NULL, ctx->ch);
        ctx->tick_registered = 0;
    }

    // 关闭 tx_stream
    if (ctx->tx_stream) {
        le_audio_stream_tx_close(ctx->tx_stream);
        ctx->tx_stream = NULL;
    }

    // 关闭 rx_stream
    if (ctx->rx_stream) {
        le_audio_stream_rx_close(ctx->rx_stream);
        ctx->rx_stream = NULL;
    }
}

void le_audio_tx_close(void *le_audio)
{
    if (!le_audio) {
        return;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        return;
    }

    le_audio_tx_stop(le_audio);

    list_del(&ctx->entry);
    free(ctx);
}

// =====================================================================
// 数据
// =====================================================================

int le_audio_tx_write(void *le_audio, void *data, int len, int mode)
{
    if (!le_audio) {
        return 0;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        return 0;
    }

    if (mode == LE_AUDIO_WRITE_TX) {
        if (!ctx->tx_stream) {
            return 0;
        }
        //putchar('A');
        return le_audio_stream_tx_write(ctx->tx_stream, data, len);
    } else {
#if LEA_LOCAL_SYNC_PLAY_EN
        if (!ctx->rx_stream) {
            return 0;
        }
        //putchar('B');
        int wlen = le_audio_local_play_write(ctx->rx_stream, data, len);
        // printf("<%d, %d>\n", len, wlen);
        return wlen;
#else
        return len;
#endif
    }
}

void le_audio_tx_drain(void *le_audio)
{
    if (!le_audio) {
        return;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        return;
    }

    if (ctx->tx_stream) {
        le_audio_stream_tx_drain(ctx->tx_stream);
    }
    if (ctx->rx_stream) {
        le_audio_stream_rx_drain(ctx->rx_stream);
    }
}

int le_audio_tx_buffered_time(void *le_audio)
{
    if (!le_audio) {
        return 0;
    }

    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    if (!ctx) {
        return 0;
    }

    int delay = 0;
    if (ctx->tx_stream) {
        delay = le_audio_stream_tx_buffered_time(ctx->tx_stream) / 100; // us → 0.1ms
    }
#if LEA_LOCAL_SYNC_PLAY_EN
    if (ctx->rx_stream) {
        int rx_delay = le_audio_stream_rx_buffered_time(ctx->rx_stream) / 100;
        if (rx_delay < delay) {
            delay = rx_delay;
        }
    }
#endif
    return delay;
}

// =====================================================================
// 辅助
// =====================================================================

void le_audio_tx_sync_time(void *le_audio, u32 *local_time, u32 *le_audio_time)
{
    if (!le_audio || !local_time || !le_audio_time) {
        return;
    }

    local_irq_disable();
    *local_time    = audio_jiffies_usec();
    *le_audio_time = bb_le_clk_get_time_us();
    local_irq_enable();
}

// =====================================================================
// le_audio_stream 透传
// =====================================================================

void le_audio_tx_set_start_time(void *le_audio, u32 start_time)
{
    if (!le_audio) {
        return;
    }
    le_audio_stream_set_start_time(le_audio, start_time);
}

u32 le_audio_tx_iso_interval_len(void *le_audio)
{
    return le_audio_stream_interval_data_len(le_audio);
}

void le_audio_tx_set_bit_width(void *le_audio, u8 bit_width)
{
    if (!le_audio) {
        return;
    }
    le_audio_stream_set_bit_width(le_audio, bit_width);
}

int le_audio_tx_pcm_frames(void *le_audio, int sample_rate, int period_us)
{
    return period_us * sample_rate / 1000000;
}

int le_audio_tx_has_rx(void *le_audio)
{
    struct le_audio_tx_ctx *ctx = le_audio_tx_find(le_audio);
    return ctx && ctx->rx_stream ? 1 : 0;
}
