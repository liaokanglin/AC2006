#include "system/includes.h"
#include "app_config.h"
#include "dual_conn.h"
#include "btstack/avctp_user.h"
#include "ble/ll_config.h"
#include "bt_background.h"
#include "app_msg.h"
#include "classic/hci_lmp.h"

void set_edr_wait_conn_run_slot(u16 idle_run, u8 inquiry_scan_run, u8 page_scan_run, u8 random);
//蓝牙后台le wift detect检测
void app_set_le_wifi_detect(u8 en)
{
    if (config_bb_optimized_ctrl & LE_BB_OPT_FEAT_WIFI_DETEC) {
#if TCFG_BT_BACKGROUND_ENABLE
        bool change_idle_period = false;
        u8 connect_dev = bt_get_total_connect_dev();
        if (connect_dev == 0) {
            change_idle_period = true;
        } else if (connect_dev == 1) {
#if TCFG_BT_DUAL_CONN_ENABLE
            change_idle_period = true;
#endif
        }
        set_edr_wait_conn_run_slot(en ? 2 : 100, 0, 0, 0); //不管连没连上都要修改周期,不然蓝牙模式断开之后周期不会变
        if (en && connect_dev) {
            en = 0;     //如果有经典蓝牙连接就用经典蓝牙的跳频
        }
        if (change_idle_period) { //这些情况需要重新开关，不然可发现可连接的节奏不会改变
            int state = bredr_get_link_state();
            g_printf("%s %x\n", __func__, state);
            u8 conn_enable = !!(state & BREDR_STATE_PAGE_SCAN);
            u8 scan_enable = !!(state & BREDR_STATE_INQURIY_SCAN);
            lmp_hci_write_scan_enable(0);
            lmp_hci_write_scan_enable((conn_enable << 1) | scan_enable);
        }
#endif
        ll_set_wifi_detec_param(en, 0, 2);      //2个周期检测一次
    }
}

static int connction_status_event_handler(int *msg)
{
    if (config_bb_optimized_ctrl & LE_BB_OPT_FEAT_WIFI_DETEC) {
#if TCFG_BT_BACKGROUND_ENABLE
        if (!bt_background_active()) {
            return 0;
        }
#else
        return 0;
#endif
        struct bt_event *bt = (struct bt_event *)msg;
        switch (bt->event) {
        case BT_STATUS_FIRST_CONNECTED:
            ll_set_wifi_detec_param(0, 0, 0);  //连上一台就用edr检测
            y_printf("use edr channel_map!\n");
            break;
        case BT_STATUS_FIRST_DISCONNECT:
            ll_set_wifi_detec_param(1, 0, 2);  //没有手机连接了就切到ble检测
            y_printf("use ble channel_map!\n");
            break;
        }
    }
    return 0;
}
APP_MSG_HANDLER(le_wifi_detect_msg_handler) = {
    .owner      = 0xff,
    .from       = MSG_FROM_BT_STACK,
    .handler    = connction_status_event_handler,
};
