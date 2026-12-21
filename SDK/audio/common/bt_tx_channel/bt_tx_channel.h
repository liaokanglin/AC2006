#ifndef BT_TX_CHANNEL_H
#define BT_TX_CHANNEL_H

#include "audio_cfifo.h"
#include "encoder_node.h"

// =====================================================================
// 公共 API 部分
// =====================================================================

enum bt_tx_type {
    BT_ESCO_TYPE = 0,
    BT_AI_TX_TYPE,
    BT_LE_AUDIO_TYPE,
};

// === 生命周期管理 ===
void bt_tx_channel_init(const char *task_name);
void *bt_tx_channel_open(void *bt_addr, int buffer_time, u32 coding_type, struct encoder_fmt *fmt, u8 type);
int bt_tx_channel_prepare(void *tx_ch, u16 frame_len, u16 tx_frames);
int bt_tx_channel_start(void *tx_ch);
int bt_tx_channel_stop(void *tx_ch);
void bt_tx_channel_close(void *tx_ch);

// === 数据操作 ===
int bt_tx_channel_write(void *tx_ch, void *data, int len, u32 timestamp);
int bt_tx_channel_write_silence(void *tx_ch, int len);

// === Syncts 回调（各 node 自行管理 syncts，bt_tx_channel 仅提供 tick 通知） ===
void bt_tx_channel_set_tx_callback(void *tx_ch, void *priv,
                                   void (*callback)(void *priv, u32 pcm_frames, u32 time));

// === 状态查询 ===
int bt_tx_channel_buffered_pcms(void *tx_ch);
int bt_tx_channel_get_unsend_frames(void *tx_ch);

// === AI TX 模式控制 ===
void bt_tx_channel_set_passthrough_mode(void *tx_ch, u8 enable);

// === 过载调整（用于 syncts start 延时补偿） ===
void bt_tx_channel_add_overflow(void *tx_ch, int pcms);

// === SWB 标志设置（ESCO H2 header 模式） ===
void bt_tx_channel_set_swb(void *tx_ch, u8 swb);

// =====================================================================
// 内部共享部分（bt_tx_channel.c 与 bt_tx_encode.c 之间）
// =====================================================================

// 内部常量
#define BT_TX_TASK                    "bt_tx"
#define BT_TX_FRAME                   0x1

// 编码器 ops 表（策略模式）
struct bt_tx_encode_ops {
    u32 coding_type;
    void *(*open)(struct encoder_fmt *fmt);
    int (*encode_frame)(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);
    void (*close)(void *encoder);
};

// 共享通道（前向声明）
struct bt_tx_channel_context;

// 子通道结构（每个音频流节点一个）
struct bt_tx_sub_channel {
    u8 fifo_init;
    u8 sco_h2_header_index;
    u16 under_pcm_len;
    struct bt_tx_channel_context *tx;
    int overflow_pcms;
    struct audio_cfifo_channel pcm_ch;
    struct list_head entry;          // 挂在 ctx->ch_list

    // Syncts 回调: node 层自行管理 syncts
    void (*tx_callback)(void *priv, u32 pcm_frames, u32 time);
    void *tx_cb_priv;
};

// =====================================================================
// Transport 后端虚表（对标 bt_tx_encode_ops，消除 type 分发）
// =====================================================================
struct bt_tx_transport_ops {
    void (*send_frame)(struct bt_tx_channel_context *ctx, u8 *enc, int enc_len,
                       u8 *pcm, int pcm_len);
    int (*should_continue)(struct bt_tx_channel_context *ctx);
    int (*pcm_per_codec_frame)(struct bt_tx_channel_context *ctx);
    int (*register_tick)(struct bt_tx_channel_context *ctx, struct bt_tx_sub_channel *ch);
    int (*unregister_tick)(struct bt_tx_channel_context *ctx);
    int (*prepare)(struct bt_tx_channel_context *ctx, u16 frame_len, u16 *frames_per_interval);
};

// 共享通道私有结构（前向声明）
struct bt_tx_channel_priv;

// 共享通道结构（同一 bt_addr + type 的多个子通道共享）
// 公共字段：对外可见，供 bt_tx_encode.c 和上层 node 访问
struct bt_tx_channel_context {
    u8 type;             // BT_ESCO_TYPE / BT_AI_TX_TYPE / BT_LE_AUDIO_TYPE
    u32 coding_type;
    struct encoder_fmt fmt;
    u8 swb;              // ESCO SWB flag (H2 header 模式)
    u16 tx_frames;       // 每 tick 对应的 PCM 帧数
    u16 frame_len;       // 编码后一帧的长度(bytes)
    u16 pcm_frame_len;   // 编码前 PCM 一帧的长度(bytes)
    void *encoder;
    const struct bt_tx_encode_ops *ops;
    const struct bt_tx_transport_ops *transport; // Transport 后端虚表
    struct list_head entry;          // g_bt_tx_list 节点

    // 私有数据（调度/状态/cfifo，外部不可见）
    struct bt_tx_channel_priv *priv;
};

// =====================================================================
// 内部访问器（供 bt_tx_encode.c 跨文件访问私有字段）
// =====================================================================

struct list_head *bt_tx_channel_get_ch_list(struct bt_tx_channel_context *ctx);

// =====================================================================
// 内部接口（跨文件共享）
// =====================================================================

// 编码器表查询
const struct bt_tx_encode_ops *bt_tx_get_encoder_ops(u32 coding_type);

// 编码器生命周期（实现在 bt_tx_encode.c）
int  bt_tx_encoder_open(struct bt_tx_channel_context *ctx, u16 frame_len);
void bt_tx_encoder_close(struct bt_tx_channel_context *ctx);

// 编码帧 PCM 读取（从 cfifo 混音读取）
int bt_tx_encode_read_pcms(struct bt_tx_channel_context *ctx, u8 *buf, int len, u8 from_tx_tick);

// 获取编码帧对应的 PCM 采样数
int bt_tx_get_pcms_of_codec_frame(struct bt_tx_channel_context *ctx);

// ESCO 数据包发送
void bt_esco_tx_packet(struct bt_tx_channel_context *ctx, u8 *data, int len);

// LE Audio 外部 tick 入口
#if (TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE && LE_AUDIO_STREAM_ENABLE)
int bt_le_audio_tx_tick_handler(void *priv, int period, u32 send_timestamp);
#endif

// 编码帧处理（纯编码，实现在 bt_tx_encode.c）
// 返回编码后帧长度，0 表示失败
int bt_tx_encode_frame(struct bt_tx_channel_context *ctx, u8 *pcm_frame, int pcm_len, u8 *enc_frame);

// 编码帧发送（类型分发，由 bt_tx_frame 调用，实现在 bt_tx_channel.c）
int bt_channel_send_frame(struct bt_tx_channel_context *ctx, u8 *enc_frame, int frame_len,
                          u8 *pcm_frame, int pcm_len);

// 通道任务入口（由 bt_tx_channel_init 创建，实现在 bt_tx_channel.c）
void bt_tx_channel_task(void *priv);

#endif // BT_TX_CHANNEL_H
