#include "key_driver.h"
#include "app_main.h"
#include "init.h"
#include "ui/ui_api.h"
#include "ui_manage.h"
#include "audio_config.h"
#include "media/includes.h"
#include "system/includes.h"
#include "iis_player.h"
#include "iis.h"
#include "app_le_broadcast.h"
#include "app_le_connected.h"
#include "le_broadcast.h"
#include "app_le_auracast.h"
#include "bt_event_func.h"

#if TCFG_APP_IIS_EN

int iis_app_msg_handler(int *msg)
{
    const struct key_remap_table *table;

    if (false == app_in_mode(APP_MODE_IIS)) {
        return 0;
    }
    switch (msg[0]) {
    case APP_MSG_CHANGE_MODE:
        printf("app msg key change mode\n");
        app_send_message(APP_MSG_GOTO_NEXT_MODE, 0);
        break;
    case APP_MSG_IIS_START:
        printf("app msg iis start\n");
#if TCFG_USER_EMITTER_ENABLE
        bt_emitter_media_open();
#endif
#if TCFG_LE_AUDIO_APP_CONFIG
        if (le_audio_scene_deal(LE_AUDIO_APP_MODE_ENTER) > 0) {
            //开关广播数据流那不设置播放标志位，所以在这里设
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN))
            if (get_broadcast_role() == BROADCAST_ROLE_TRANSMITTER) {
                iis_set_status(1);
            } else {
                iis_set_status(0);
            }
#endif
            //开关广播数据流那不设置播放标志位，所以在这里设
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SINK_EN | LE_AUDIO_AURACAST_SOURCE_EN))
            if (get_auracast_role() == APP_AURACAST_AS_SOURCE) {
                iis_set_status(1);
            } else {
                iis_set_status(0);
            }
#endif
            //开关广播数据流那不设置播放标志位，所以在这里设
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
            if (get_le_audio_curr_role() == LE_AUDIO_ROLE_AS_TRANSMITTER) {
                iis_set_status(1);
            } else {
                iis_set_status(0);
            }
#endif

            break;
        }
#endif

        iis_start();
        /* UI_REFLASH_WINDOW(true);//刷新主页并且支持打断显示 */
        break;
    case APP_MSG_MUSIC_PP:
        iis_volume_pp();
        break;
    case APP_MSG_VOL_UP:
        iis_key_vol_up();
        break;
    case APP_MSG_VOL_DOWN:
        iis_key_vol_down();
        break;
    case APP_MSG_PITCH_UP:
        break;
    case APP_MSG_PITCH_DOWN:
        break;
    default:
        app_common_key_msg_handler(msg);
        break;
    }

    return 0;
}



#endif


