#ifndef LE_AUDIO_TX_H
#define LE_AUDIO_TX_H

#include "typedef.h"

/*
 * le_audio_tx — le_audio_stream 的聚合封装层
 *
 * 以 void *le_audio 作为 key，内部维护全局 context 列表，
 * 调用方无需管理 struct 细节，仅通过接口函数操作。
 *
 * 同时服务于 TCFG_BT_LE_AUDIO_MULTI_CH_ENABLE=0 和 =1 两套路径，
 * 减少 le_audio_source.c 的臃肿程度。
 */

// ===== cmd（le_audio_tx_init） =====
enum {
    LE_AUDIO_TX_INIT_RX = 0,        // 预打开 rx_stream（LEA_LOCAL_SYNC_PLAY_EN）
    LE_AUDIO_TX_INIT_TX,            // 预创建 context
};

// ===== type（le_audio_tx_start） =====
enum {
    LE_AUDIO_TX_START_TX = 0,       // 开启 TX 编码帧流
    LE_AUDIO_TX_START_LOCAL,        // 开启本地 PCM 播放流
};

// ===== mode（le_audio_tx_write） =====
enum {
    LE_AUDIO_WRITE_TX = 0,          // 写入 tx_stream（编码帧）
    LE_AUDIO_WRITE_PLAY,            // 写入 rx_stream（本地播放 PCM）
};

// ===== 生命周期 =====
void le_audio_tx_init(void *le_audio, int cmd);
void le_audio_tx_set_tick(void *le_audio, void *priv,
                          int (*tick_cb)(void *priv, int period, u32 timestamp), u8 ch);
int  le_audio_tx_start(void *le_audio, int type, u32 coding_type, int sample_rate,
                       u16 head_len, u8 nch);
void le_audio_tx_stop(void *le_audio);
void le_audio_tx_close(void *le_audio);

// ===== 数据 =====
int  le_audio_tx_write(void *le_audio, void *data, int len, int mode);
void le_audio_tx_drain(void *le_audio);
int  le_audio_tx_buffered_time(void *le_audio);

// ===== 辅助 =====
void le_audio_tx_sync_time(void *le_audio, u32 *local_time, u32 *le_audio_time);
int  le_audio_tx_pcm_frames(void *le_audio, int sample_rate, int period_us);
void le_audio_tx_set_start_time(void *le_audio, u32 start_time);
void le_audio_tx_set_bit_width(void *le_audio, u8 bit_width);
int  le_audio_tx_has_rx(void *le_audio);
u32 le_audio_tx_iso_interval_len(void *le_audio);

#endif // LE_AUDIO_TX_H
