#include "app_main.h"
#include "init.h"
#include "app_config.h"
#include "audio_config.h"
#include "soundbox.h"
#include "app_le_auracast.h"
#include "le_audio_common.h"
#include "dual_conn.h"
#include "le_audio_virtual_dongle.h"
#include "system/includes.h"
#include "app_le_broadcast.h"
#include "le_broadcast.h"


#if TCFG_VIR_UDISK_ENABLE


static u8 auracast_dongle_mode = 0;
u8 get_le_audio_dongle_mode(void)
{
    return auracast_dongle_mode;
}

void set_le_audio_dongle_mode(u8 mode)
{
    auracast_dongle_mode = mode;
}


//0、没开广播->开广播作为发送端	0
//1、开着广播，发送端-> 接收端  1
//2、开着广播接收-> 关闭广播    2
void le_audio_dongle_sw_mode()
{
    u8 dongle_mode = get_le_audio_dongle_mode();
    if (dongle_mode == 0) {
        // 打开广播，并作为发送端
        set_le_audio_dongle_mode(1);
        bt_work_mode_select(BT_MODE_AURACAST);
    } else if (dongle_mode == 1) {
        //广播作为接收端
        set_le_audio_dongle_mode(2);
        app_auracast_reset();

        clr_page_mode_active();

        virtual_dongle_record_page_devices();
        bt_cmd_prepare(USER_CTRL_WRITE_SCAN_DISABLE, 0, NULL);
        bt_cmd_prepare(USER_CTRL_WRITE_CONN_DISABLE, 0, NULL);
        bt_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL);
        bt_cmd_prepare(USER_CTRL_CONNECTION_CANCEL, 0, NULL);
        bt_cmd_prepare(USER_CTRL_DISCONNECTION_HCI, 0, NULL);
    } else {
        //关广播
        set_le_audio_dongle_mode(0);
        bt_work_mode_select(BT_MODE_SIGLE_BOX);
        dual_conn_page_device();
    }
    y_printf(">> current dongle_mode:%d\n", get_le_audio_dongle_mode());
}




#endif


