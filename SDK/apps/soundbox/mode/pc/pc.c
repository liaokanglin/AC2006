#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".pc.data.bss")
#pragma data_seg(".pc.data")
#pragma const_seg(".pc.text.const")
#pragma code_seg(".pc.text")
#endif
#include "system/includes.h"
#include "app_action.h"
#include "audio_config.h"
#include "usb/device/usb_stack.h"
#include "usb/usb_task.h"
#include "usb/device/hid.h"
#include "usb/device/msd.h"
#include "uac_stream.h"
#include "pc.h"
#include "tone_player.h"
#include "app_tone.h"
#include "user_cfg.h"
#include "app_task.h"
#include "app_main.h"
#include "ui/ui_api.h"
#include "ui_manage.h"
#include "local_tws.h"
#include "app_le_broadcast.h"
#include "app_le_connected.h"
#include "app_le_auracast.h"
#include "soundbox.h"
#include "pc_spk_player.h"
#include "bt_event_func.h"

#define LOG_TAG_CONST       PC
#define LOG_TAG             "[PC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
/* #define LOG_DUMP_ENABLE */
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_APP_PC_EN

struct pc_opr {
    s16 volume;
    u8 onoff : 1;
    u8 exiting;
};

static struct pc_opr pc_hdl = {0};
#define __this 	(&pc_hdl)
static u8 pc_idle_flag = 1;



//*----------------------------------------------------------------------------*/
/**@brief    pc 在线检测  切换模式判断使用
  @param    无
  @return   1 linein设备在线 0 设备不在线
  @note
 */
/*----------------------------------------------------------------------------*/
static int app_pc_check(void)
{
#if TCFG_VIR_UDISK_ENABLE
    return true;
#endif

#if ((defined TCFG_PC_BACKMODE_ENABLE) && (TCFG_PC_BACKMODE_ENABLE))
    return false;
#endif//TCFG_PC_BACKMODE_ENABLE

    u32 r = usb_otg_online(0);
    log_info("pc_app_check %d", r);
    if ((r == OTG_STATE_SLAVE_MODE) ||
        (r == OTG_STATE_SLAVE_WAIT_CONFIRMATION) ||
        (r == OTG_STATE_SLAVE_MODE_SUSPEND)) {
        return true;
    }

    return false;
}

//*----------------------------------------------------------------------------*/
/**@brief    pc 打开
  @param    无
  @return
  @note
 */
/*----------------------------------------------------------------------------*/
static void pc_task_start(void)
{
    if (__this->onoff) {
        log_info("PC is start ");
        return ;
    }
    log_info("App Start - PC");

    /* app_status_handler(APP_STATUS_PC); */
#if TCFG_PC_ENABLE
    usb_message_to_stack(USBSTACK_START, 0, 1);
#endif

    __this->onoff = 1;

}

//*----------------------------------------------------------------------------*/
/**@brief    pc 关闭
  @param    无
  @return
  @note
 */
/*----------------------------------------------------------------------------*/
static void pc_task_stop(void)
{
    if (!__this->onoff) {
        log_info("PC is stop ");
        return ;
    }
    __this->onoff = 0;
    u32 state = usb_otg_online(0);
    if (state != OTG_STATE_SLAVE_MODE && state != OTG_STATE_SLAVE_WAIT_CONFIRMATION) {
        log_info("App Stop - PC");
#if TCFG_PC_ENABLE
        usb_message_to_stack(USBSTACK_STOP, 0, 1);
#endif
    } else {
        log_info("App Hold- PC");
#if TCFG_PC_ENABLE
        usb_message_to_stack(USBSTACK_PAUSE, 0, 1);
#endif
    }

    /* tone_play_stop(); */
    /* tone_play_stop_by_path(tone_table[IDEX_TONE_PC]);//停止播放提示音 */

#if (TCFG_DEV_MANAGER_ENABLE)
    dev_manager_list_check_mount();
#endif/*TCFG_DEV_MANAGER_ENABLE*/
}

static int pc_tone_play_end_callback(void *priv, enum stream_event event)
{
    if (false == app_in_mode(APP_MODE_PC)) {
        return 0;
    }
    switch (event) {
    /* case STREAM_EVENT_NONE: */
    case STREAM_EVENT_STOP:
        pc_task_start();
        app_send_message(APP_MSG_PC_START, 0);
        break;
    default:
        break;
    }
    return 0;
}

void pc_local_start(void *priv)
{
    pc_task_start();
}

static void app_pc_init()
{
    int ret = -1;
    pc_idle_flag = 0;
    /* ui_update_status(STATUS_PC_MODE); */
    __this->volume =  app_audio_get_volume(APP_AUDIO_STATE_MUSIC);//记录下当前音量
    tone_player_stop();

#if TCFG_LOCAL_TWS_ENABLE
    ret = local_tws_enter_mode(get_tone_files()->pc_mode, NULL);
#endif //TCFG_LOCAL_TWS_ENABLE

    if (ret != 0) {
        ret = play_tone_file_callback(get_tone_files()->pc_mode, NULL, pc_tone_play_end_callback);
        if (ret == -ESRCH) {
            log_error("pc tone play err!!!");
            pc_tone_play_end_callback(NULL, STREAM_EVENT_STOP);
        }
    }

#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SOURCE_EN | LE_AUDIO_UNICAST_SINK_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
    btstack_init_in_other_mode();
#endif

    app_send_message(APP_MSG_ENTER_MODE, APP_MODE_PC);

#if TCFG_VIR_UDISK_ENABLE
    app_send_message(APP_MSG_LE_BROADCAST_SW, 0);
#if TCFG_VIR_UDISK_LED_ENABLE
    virtual_udisk_dongle_led_deal(0);
#endif
#endif
}

//*----------------------------------------------------------------------------*/
/**@brief    pc模式 退出
  @param    无
  @return
  @note
 */
/*----------------------------------------------------------------------------*/
static void app_pc_exit()
{
    app_audio_set_volume(APP_AUDIO_STATE_MUSIC, __this->volume, 1);
#if TCFG_LOCAL_TWS_ENABLE
    local_tws_exit_mode();
#endif
    pc_idle_flag = 1;
    app_send_message(APP_MSG_EXIT_MODE, APP_MODE_PC);
}

struct app_mode *app_enter_pc_mode(int arg)
{
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN))
    int msg[32];
#else
    int msg[16];
#endif
    struct app_mode *next_mode;

    app_pc_init();

    while (1) {
        if (!app_get_message(msg, ARRAY_SIZE(msg), pc_mode_key_table)) {
            continue;
        }
        next_mode = app_mode_switch_handler(msg);
        if (next_mode) {
            break;
        }

        switch (msg[0]) {
        case MSG_FROM_APP:
            pc_app_msg_handler(msg + 1);
            break;
        case MSG_FROM_DEVICE:
            break;
        }

        app_default_msg_handler(msg);
    }

    app_pc_exit();

    return next_mode;
}

static int pc_mode_try_enter(int arg)
{
    if (true == app_pc_check()) {
        return 0;
    }
    return 1;
}

static int pc_mode_try_exit()
{
    int ret = 0;
#if TCFG_USER_EMITTER_ENABLE
    bt_emitter_media_close();
#endif

    /* #if  TCFG_USB_SLAVE_AUDIO_SPK_ENABLE */
    /*     if (__this->exiting) { */
    /*         r_printf("pc exiting~\n"); */
    /* #if TCFG_USB_SLAVE_AUDIO_SPK_ENABLE */
    /*         if (pc_spk_player_runing()) { */
    /*             return -1; */
    /*         } else { */
    /*             __this->exiting = 0; */
    /*             return 0; */
    /*         } */
    /* #else */
    /*         __this->exiting = 0; */
    /*         return 0; */
    /* #endif */
    /*     } */
    /*     __this->exiting = 1; */
    /* #else */
    /*     __this->exiting = 0; */
    /* #endif */

#if  TCFG_USB_SLAVE_AUDIO_SPK_ENABLE
    pc_spk_player_close();
#endif

    __this->exiting = 0;
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)) || \
    (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN))
    le_audio_scene_deal(LE_AUDIO_APP_MODE_EXIT);
#if (!TCFG_BT_BACKGROUND_ENABLE && !TCFG_KBOX_1T3_MODE_EN)
    app_broadcast_close_in_other_mode();
#endif
#endif

#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
    le_audio_scene_deal(LE_AUDIO_APP_MODE_EXIT);

#if (!TCFG_BT_BACKGROUND_ENABLE && !TCFG_KBOX_1T3_MODE_EN)
    app_connected_close_in_other_mode();
#endif

#endif
#if (!TCFG_KBOX_1T3_MODE_EN)
    ret = btstack_exit_in_other_mode();
#endif
#endif

#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SINK_EN | LE_AUDIO_AURACAST_SOURCE_EN))
    le_audio_scene_deal(LE_AUDIO_APP_MODE_EXIT);
#if (!TCFG_BT_BACKGROUND_ENABLE)
    app_auracast_close_in_other_mode();
    ret = btstack_exit_in_other_mode();
#endif
#endif

    pc_task_stop();
    return __this->exiting;
}

static const struct app_mode_ops pc_mode_ops = {
    .try_enter = pc_mode_try_enter,
    .try_exit  = pc_mode_try_exit,
};

/* 注册pc模式 */
REGISTER_APP_MODE(pc_mode) = {
    .name 	= APP_MODE_PC,
    .index  = APP_MODE_PC_INDEX,
    .ops 	= &pc_mode_ops,
};

static u8 pc_idle_query(void)
{
    return pc_idle_flag;
}

REGISTER_LP_TARGET(pc_lp_target) = {
    .name = "pc",
    .is_idle = pc_idle_query,
};

REGISTER_LOCAL_TWS_OPS(pc) = {
    .name 	= APP_MODE_PC,
    .local_audio_open = pc_local_start,
#if  TCFG_USB_SLAVE_AUDIO_SPK_ENABLE
    .get_play_status =  pc_spk_player_runing,
#endif
};


#if TCFG_VIR_UDISK_ENABLE && TCFG_VIR_UDISK_LED_ENABLE
static void virtual_udisk_led_timer_cb(void *p)
{
    static u8 status = 0;
    status = !status;
    if (status) {
        gpio_set_mode(PORTB, PORT_PIN_11, PORT_OUTPUT_HIGH);
    } else {
        gpio_set_mode(PORTB, PORT_PIN_11, PORT_OUTPUT_LOW);
    }
}

//参数：0-未连接, 1-连接上
void virtual_udisk_dongle_led_deal(u8 status)
{
    printf("virtual udisk dongle LED status: %d\n", status);
    static u16 virtual_udisk_led_timer_id = 0;
    if (status == 0) {
        //未连接，蓝灯快闪
        if (virtual_udisk_led_timer_id == 0) {
            virtual_udisk_led_timer_id = sys_timer_add(NULL, virtual_udisk_led_timer_cb, 200);
        }
    } else {
        //连接上，蓝灯常亮
        if (virtual_udisk_led_timer_id) {
            sys_timer_del(virtual_udisk_led_timer_id);
            virtual_udisk_led_timer_id = 0;
        }
        gpio_set_mode(PORTB, PORT_PIN_11, PORT_OUTPUT_HIGH);
    }
}

static int virtual_udisk_aruacast_conn_status_event_handler(int *msg)
{
    uint16_t event = msg[0] >> 16;
    uint16_t length = msg[0] & 0xffff;
    uint8_t *packet = (uint8_t *)(msg + 1);
    switch (event) {
    case AURACAST_SINK_BIG_SYNC_CREATE_EVENT:
        printf("[%s] AURACAST_SINK_BIG_SYNC_CREATE_EVENT\n", __func__);
        virtual_udisk_dongle_led_deal(1);

        break;
    case AURACAST_SINK_BIG_SYNC_FAIL_EVENT:
    case AURACAST_SINK_BIG_SYNC_LOST_EVENT:
        printf("[%s] big lost or fail\n", __func__);
        virtual_udisk_dongle_led_deal(0);
        break;
    case AURACAST_SINK_PERIODIC_ADVERTISING_SYNC_LOST_EVENT:
        printf("[%s] big lost or fail event\n", __func__);
        virtual_udisk_dongle_led_deal(0);
        break;

    default:
        printf("[%s] auracast unknow event %x\n", __func__, event);
        break;
    }
    return 0;
}


APP_MSG_PROB_HANDLER(my_app_le_auracast_msg_entry) = {
    .owner = 0xff,
    .from = MSG_FROM_AURACAST,
    .handler = virtual_udisk_aruacast_conn_status_event_handler,
};
#endif
#endif
