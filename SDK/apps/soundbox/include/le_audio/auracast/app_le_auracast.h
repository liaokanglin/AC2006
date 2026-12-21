#ifndef _APP_LE_AURACAST_H
#define _APP_LE_AURACAST_H

/*  Include header */
#include "typedef.h"
#include "wireless_trans.h"
#include "btstack/le/auracast_sink_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/**************************************************************************************************
  Data Types
**************************************************************************************************/
enum {
    APP_AURACAST_STATUS_STOP,
    APP_AURACAST_STATUS_SUSPEND,
    APP_AURACAST_STATUS_BROADCAST,
    APP_AURACAST_STATUS_SCAN,
    APP_AURACAST_STATUS_SYNC,
};

enum {
    APP_AURACAST_AS_SOURCE = 1,
    APP_AURACAST_AS_SINK,
};

u8 get_auracast_role(void);
u8 get_auracast_status(void);
u8 get_auracast_app_mode_exit_flag(void);
int app_auracast_sink_open();
int app_auracast_sink_close(u8 status);
int app_auracast_source_open();
int app_auracast_source_close(u8 status);
int app_auracast_switch(void);
int update_app_auracast_deal_scene(int scene);
int app_auracast_deal(int scene);
void app_auracast_open_in_other_mode();
void app_auracast_close_in_other_mode();
int auracast_source_media_reset();
void app_auracast_init(void);
void app_auracast_uninit(void);
int app_auracast_open();

#if LE_AUDIO_LOCAL_MIC_EN
void auracast_alone_local_mic_open();
void auracast_alone_local_mic_close();
void auracast_audio_cur_mode_tx_stream_open(void);
void auracast_audio_cur_mode_tx_stream_close(void);
#endif

extern void bt_le_audio_adv_enable(u8 enable);
extern void le_audio_init(u8 mode);
extern void le_audio_uninit(u8 mode);
extern void le_audio_name_reset(u8 *name, u8 len);
int app_auracast_bass_server_event_callback(uint8_t event, uint8_t *packet, uint16_t size);

typedef enum {
    BROADCAST_STATUS_DEFAULT = 0,
    BROADCAST_STATUS_SCAN_START,
    BROADCAST_STATUS_SCAN_STOP,
    BROADCAST_STATUS_START,
    BROADCAST_STATUS_STOP,
} BROADCAST_STATUS;

/**
 * @brief 获取auracast状态
 */
BROADCAST_STATUS le_auracast_status_get();

/**
 * @brief 关闭auracast功能（音频、扫描）
 */
void le_auracast_stop(void);

/**
 * @brief 手机选中广播设备开始播歌
 *
 * @param param 要监听的广播设备
 */
int app_auracast_sink_big_sync_create(auracast_sink_source_info_t *param);

/**
 * @brief 关闭所有正在监听播歌的广播设备
 */
int app_auracast_sink_big_sync_terminate(void);

/**
 * @brief 关闭接收端媒体（播放器+stream+buffer）
 */
int auracast_sink_media_close(void);

/**
 * @brief 手机通知设备开始搜索auracast广播
 */
int app_auracast_sink_scan_start(void);

/**
 * @brief 手机通知设备关闭搜索auracast广播
 */
int app_auracast_sink_scan_stop(void);

u8 get_auracast_switch_onoff(void);

int auracast_source_open_media_stream();
int auracast_source_close_media_stream();

u32 auracast_get_next_tx_algin_us(void);

bool auracast_get_config_as_master();

void app_auracast_reset(void);
#ifdef __cplusplus
};
#endif

#endif
