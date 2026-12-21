#include "soundbox.h"
#include "sdk_config.h"
#include "app_main.h"
#include "app_tone.h"
#include "bt_key_func.h"
#include "bt_tws.h"
#include "tws_a2dp_play.h"
#include "a2dp_player.h"
#include "btstack/avctp_user.h"
#include "btstack/btstack_task.h"
#include "dual_conn.h"

#if TCFG_USER_TWS_ENABLE
static void tws_low_latency_tone_cb(int fname_uuid, enum stream_event event)
{
    if (event == STREAM_EVENT_START) {
        int uuid = tone_player_get_fname_uuid(get_tone_files()->low_latency_in);
        if (uuid == fname_uuid) {
            tws_api_low_latency_enable(1);
            a2dp_player_low_latency_enable(1);
            g_printf("tws_api_low_latency_enable 1");
        } else {
            tws_api_low_latency_enable(0);
            a2dp_player_low_latency_enable(0);
            g_printf("tws_api_low_latency_enable 0");
        }
    }
};
REGISTER_TWS_TONE_CALLBACK(tws_low_latency_entry) = {
    .func_uuid = 0x6F90E37B,
    .callback = tws_low_latency_tone_cb,
};

void bt_set_low_latency_mode(int enable, u8 tone_play_enable, int delay_ms)
{
#if (TCFG_LE_AUDIO_APP_CONFIG == 0)
    /*
     * 未连接手机,操作无效
     */
    int state = tws_api_get_tws_state();
    if (state & TWS_STA_PHONE_DISCONNECTED) {
        return;
    }

    //不在蓝牙模式不操作
    if (app_in_mode(APP_MODE_BT) == 0) {
        return;
    }

    const char *fname = enable ? get_tone_files()->low_latency_in :
                        get_tone_files()->low_latency_out;
    g_printf("bt_set_low_latency_mode=%d\n", enable);
    if (state & TWS_STA_SIBLING_CONNECTED) {
        if (delay_ms < 100) {
            delay_ms = 100;
        }
        if (tws_api_get_role() == TWS_ROLE_MASTER) {
            tws_play_tone_file_alone_callback(fname, delay_ms, 0x6F90E37B);
        }
    } else {
        play_tone_file_alone(fname);
        tws_api_low_latency_enable(enable);
        a2dp_player_low_latency_enable(enable);
    }

#if TCFG_BT_DUAL_CONN_ENABLE
    if (enable) {
        if (bt_get_total_connect_dev()) {
            lmp_hci_write_scan_enable(0);
        }
    } else {
        tws_dual_conn_state_handler();
    }
#endif

#endif
}

int bt_get_low_latency_mode()
{
    return tws_api_get_low_latency_state();
}
#else
void bt_set_low_latency_mode(int enable, u8 tone_play_enable, int delay_ms)
{
#if (TCFG_LE_AUDIO_APP_CONFIG == 0)
    /*
     * 未连接手机,操作无效
     */
    if (bt_get_total_connect_dev() == 0) {
        return;
    }

    //不在蓝牙模式不操作
    if (app_in_mode(APP_MODE_BT) == 0) {
        return;
    }

    const char *fname = enable ? get_tone_files()->low_latency_in :
                        get_tone_files()->low_latency_out;
    g_printf("bt_set_low_latency_mode=%d\n", enable);
    play_tone_file_alone(fname);
    tws_api_low_latency_enable(enable);
    a2dp_player_low_latency_enable(enable);

#if TCFG_BT_DUAL_CONN_ENABLE
    if (enable) {
        if (bt_get_total_connect_dev()) {
            lmp_hci_write_scan_enable(0);
        }
    } else {
        dual_conn_state_handler();
    }
#endif

#endif
}

int bt_get_low_latency_mode()
{
    return a2dp_file_get_low_latency_status();
}
#endif
