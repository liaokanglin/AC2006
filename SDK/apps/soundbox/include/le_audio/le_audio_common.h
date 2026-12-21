/*************************************************************************************************/
/*!
*  \file      le_audio_common.h
*
*  \brief
*
*  Copyright (c) 2011-2024 ZhuHai Jieli Technology Co.,Ltd.
*
*/
/*************************************************************************************************/
#ifndef __LE_AUDIO_COMMON_H__
#define __LE_AUDIO_COMMON_H__

#include "typedef.h"
#include "app_config.h"
#include "wireless_trans.h"
#include "le_audio_stream.h"
#include "le_audio_player.h"
#include "le_audio_recorder.h"

#if TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN)
#include "app_le_auracast.h"
#endif

#if TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)
#include "app_le_broadcast.h"
#endif

#if TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)
#include "app_le_connected.h"
#endif

int le_audio_scene_deal(int scene);

int update_le_audio_deal_scene(int scene);

u8 get_le_audio_app_mode_exit_flag();

u8 get_le_audio_curr_role(void); //1:transmitter; 2:recevier

u8 get_le_audio_switch_onoff(void); //1:on; 0:off

void le_audio_common_init(void);

/*! \brief 广播角色枚举 */
enum {
    LE_AUDIO_ROLE_UNKNOW,
    LE_AUDIO_ROLE_TRANSMITTER,
    LE_AUDIO_ROLE_RECEIVER,
    LE_AUDIO_ROLE_DUPLEX,
};

enum {
    LE_AUDIO_APP_MODE_ENTER,
    LE_AUDIO_APP_MODE_EXIT,
    LE_AUDIO_A2DP_START,
    LE_AUDIO_A2DP_STOP,
    LE_AUDIO_PHONE_START,
    LE_AUDIO_PHONE_STOP,
    LE_AUDIO_EDR_DISCONN,
    LE_AUDIO_MUSIC_START,
    LE_AUDIO_MUSIC_STOP,
    LE_AUDIO_APP_OPEN,
    LE_AUDIO_APP_CLOSE,
};

/*! \brief 本地音源播放器状态 */
enum {
    LOCAL_AUDIO_PLAYER_STATUS_ERR,
    LOCAL_AUDIO_PLAYER_STATUS_PLAY,
    LOCAL_AUDIO_PLAYER_STATUS_STOP,
};

#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SOURCE_EN | LE_AUDIO_UNICAST_SINK_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
void read_le_audio_product_name(void);

void read_le_audio_pair_name(void);

const char *get_le_audio_product_name(void);

const char *get_le_audio_pair_name(void);

int le_audio_ops_register(u8 mode);

int le_audio_ops_unregister(void);

void le_audio_working_status_switch(u8 en);

void le_audio_all_restart(void);

void le_audio_tws_sync_mic_status(void);

int get_ble_report_addr_is_recorded(u8 *mac_addr);

int ble_resolve_adv_addr_mode(void);

void get_curr_ble_filter_adv_addr(u8 *filter_addr);

u8 get_adv_report_addr_filter_start_flag(void);

void set_curr_ble_filter_adv_addr(u8 *filter_addr);

int le_audio_start_record_mac_addr(void);

int le_audio_stop_record_mac_addr(void);

bool ble_adv_report_match_by_addr(u8 *addr);

int le_audio_switch_source_device(u8 switch_mode); //0:切换设备后不过滤设备；1：切换设备后过滤处理只连接记录的设备

u32 get_le_audio_next_tx_algin_us(void);    //获取下一个tx中断的剩余时间，可能为负值

void le_audio_open_local_player(void);

void le_audio_close_local_player(void);

bool is_le_audio_as_source();       //判断LE_AUDIO是否作为source

int le_audio_transmitter_stream_open(void);

void le_audio_transmitter_stream_close(void);

bool get_le_audio_sync_status(void);

#endif
#endif

