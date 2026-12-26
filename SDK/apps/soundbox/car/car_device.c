#include "car_trace.h"

#if TCFG_CAR_UART_ENABLE
#include "system/includes.h"
#include "btstack/avctp_user.h"
#include "app_main.h"
#include "user_cfg.h"
#include "audio_config.h"
#include "car_device.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#include "car_media.h"
#endif

/*
 * 与 AC695 的 BT_CONNCTION_FLAG、gx_sco_conn_status 保持同一事件语义。
 * 写者只有 app_core 的两个消息回调，接收任务每次只读取其中一个字节。
 * 回调不保存消息指针、不执行阻塞式 UART 发送，返回 0 让 SDK 继续处理消息。
 */
#if !TCFG_CARPLAY_ENABLE
/* 只有第一阶段单独维护 BR 标记。启用投屏时读 UART 任务核对过的状态。 */
static volatile unsigned char classic_connected;
#endif
static volatile unsigned char sco_connected;

#if TCFG_CARPLAY_ENABLE
/* DB、F1、F6 的主动上报标志都是 01。只在任务中复制投递，发送由车机任务完成。 */
static void report_status(unsigned char cmd, unsigned char value)
{
    const unsigned char status[2] = {1, value};
    int rc = cp_post_report(cmd, status, sizeof(status));
    CAR_TRACE("[MEDIA] event=%02X state=%u post=%d\n", (unsigned)cmd, (unsigned)value, rc);
    (void)rc;
}
#endif

static int car_stack_event(int *message)
{
    const struct bt_event *bt = (const struct bt_event *)message;

    switch (bt->event) {
    case BT_STATUS_INIT_OK:
#if TCFG_CARPLAY_ENABLE
        /* 等待协议栈就绪后才注册回调。此处可能已有主控提前发来的 08/02。 */
        cp_post(CP_READY, NULL, NULL, 0);
#endif
        /* 初始化与退出均清空上一轮的语音标志。 */
    case BT_STATUS_EXIT_OK:
#if !TCFG_CARPLAY_ENABLE
        classic_connected = 0;
#endif
        sco_connected = 0;
#if TCFG_CARPLAY_ENABLE
        car_media_disconnect();
#endif
        break;
    case BT_STATUS_RECONN_OR_CONN:
#if !TCFG_CARPLAY_ENABLE
        classic_connected = 1;
#else
        {
            /* 旧代码同时检查该值和主控回连标志，首配不能抢先反连。 */
            unsigned char reconnect = (bt->value != 0);
            cp_post(CP_BR_UP, bt->args, &reconnect, 1);
        }
        break;
    case BT_STATUS_PHONE_INCOME:
        report_status(GX_SEND_BT_CALL_STATUS, 2);
        break;
    case BT_STATUS_PHONE_OUT:
        report_status(GX_SEND_BT_CALL_STATUS, 3);
        break;
    case BT_STATUS_PHONE_ACTIVE:
        report_status(GX_SEND_BT_CALL_STATUS, 4);
        break;
    case BT_STATUS_PHONE_HANGUP:
        car_media_number(NULL);
        report_status(GX_SEND_BT_CALL_STATUS, 1);
        break;
    case BT_STATUS_PHONE_NUMBER:
        car_media_number((const unsigned char *)bt->value);
        break;
    case BT_STATUS_A2DP_MEDIA_START:
    case BT_STATUS_A2DP_MEDIA_STOP:
        report_status(GX_SEND_A2DP_PLAYING_STATUS, car_device_play_status());
        break;
    case BT_STATUS_CONN_HFP_CH:
        if (cp_sdp_mode() == CP_MODE_CARPLAY) {
            CP_LOG("HFP up\n");
        }
        break;
    case BT_STATUS_CONN_A2DP_CH:
        /* 与 AC695 的 bt.c 一致，A2DP 建链即通知，不必等手机开始播放音乐。
         * 复制事件本身的地址，交给业务任务核对当前手机和模式后再启动定时器。 */
        cp_post(CP_A2DP_UP, bt->args, NULL, 0);
        break;
    case BT_STATUS_PHONE_MANUFACTURER:
        {
            unsigned char company = (unsigned char)bt->value;
            cp_post(CP_COMPANY, bt->args, &company, 1);
        }
#endif
        break;
    case BT_STATUS_SCO_STATUS_CHANGE:
        /* BR67 的 phone_call.c 和 AC695 都以 0xFF 表示 SCO 释放。 */
        sco_connected = (bt->value != 0xff);
#if TCFG_CARPLAY_ENABLE
        report_status(GX_SEND_BT_CALLING_SCO_STATUS, sco_connected);
#endif
        break;
    default:
        break;
    }
    return 0;
}

static int car_hci_event(int *message)
{
    const struct bt_event *bt = (const struct bt_event *)message;
#if TCFG_CARPLAY_ENABLE
    /* app_core 只记录控制器事件，业务层仍等 BR_UP，避免提前通知主控。 */
    if (cp_sdp_mode() == CP_MODE_CARPLAY && bt->event == HCI_EVENT_CONNECTION_COMPLETE) {
        CP_LOG("HCI connection complete status=0x%02X\n", (unsigned)bt->value);
    }
#endif
    if (bt->event == HCI_EVENT_DISCONNECTION_COMPLETE) {
        /* 当前产品只连一台手机。仅 RFCOMM 断开不能清除 BR 连接状态。 */
#if !TCFG_CARPLAY_ENABLE
        classic_connected = 0;
#endif
        sco_connected = 0;
#if TCFG_CARPLAY_ENABLE
        unsigned char reason = (unsigned char)bt->value;
        car_media_disconnect();
        cp_post(CP_BR_DOWN, bt->args, &reason, 1);
    } else if ((bt->event == HCI_EVENT_CONNECTION_COMPLETE ||
                bt->event == BTSTACK_EVENT_HCI_CONNECTIONS_DELETE) &&
               bt->value == ERROR_CODE_PAGE_TIMEOUT) {
        /* 与 AC695 一样，两种事件入口都可能携带寻呼超时原因。 */
        cp_post(CP_PAGE_TIMEOUT, bt->args, NULL, 0);
#endif
    }
    return 0;
}

/* 0xff 表示所有前台模式下都接收事件，便于后续进入 IIS 后继续跟踪蓝牙。 */
APP_MSG_HANDLER(car_bt_stack_msg) = {
    .owner = 0xff,
    .from = MSG_FROM_BT_STACK,
    .handler = car_stack_event,
};
APP_MSG_HANDLER(car_bt_hci_msg) = {
    .owner = 0xff,
    .from = MSG_FROM_BT_HCI,
    .handler = car_hci_event,
};

#if CAR_TRACE_ENABLED
/* 04 入队成功只表示请求已提交。跟随 app_core 原有的进入、退出消息，
 * 打印真正的前台变化，不在回调中再次切模式或向主控补发应答。 */
static int car_mode_event(int *msg)
{
    if (msg[0] == APP_MSG_ENTER_MODE || msg[0] == APP_MSG_EXIT_MODE) {
        CAR_TRACE("[BOARD] mode %s id=%u\n", msg[0] == APP_MSG_ENTER_MODE ? "enter" : "exit",
                  (unsigned)(msg[1] & 0xff));
    }
    return 0;
}

APP_MSG_HANDLER(car_mode_msg) = {
    .owner = 0xff,
    .from = MSG_FROM_APP,
    .handler = car_mode_event,
};
#endif

unsigned char car_device_read_name(unsigned char *out, unsigned char capacity)
{
    const char *name = bt_get_local_name();
    unsigned char n = 0;
    /* 名称来自配置区，恰好占满 32 字节时也要停止。线上不发送结尾的 NUL。 */
    while (n < capacity && n < LOCAL_NAME_LEN && name[n]) {
        out[n] = (unsigned char)name[n];
        n++;
    }
    return n;
}

const unsigned char *car_device_mac(void)
{
    /* C9 和 AC695 一样直接使用 SDK 数组的六字节顺序，无字符串转换或倒序。 */
    return bt_get_mac_addr();
}

unsigned char car_device_music_volume(void)
{
    return (unsigned char)app_audio_get_volume(APP_AUDIO_STATE_MUSIC);
}

unsigned char car_device_in_bt(void)
{
    return app_in_mode(APP_MODE_BT);
}

unsigned char car_device_connected(void)
{
#if TCFG_CARPLAY_ENABLE
    return cp_br_connected();
#else
    return classic_connected;
#endif
}

unsigned char car_device_sco_connected(void)
{
    return sco_connected;
}

unsigned char car_device_call_status(void)
{
    /* 进入 BT 模式到协议栈就绪之间不能读取库状态。旧端空闲值使用 01。
     * 对旧代码未初始化的状态，统一按无通话上报，避免泄漏栈中的随机字节。 */
    if (!g_bt_hdl.init_ok || g_bt_hdl.exiting) {
        return 0x01;
    }
    switch (bt_get_call_status()) {
    case BT_CALL_INCOMING: return 0x02;
    case BT_CALL_OUTGOING: return 0x03;
    case BT_CALL_ACTIVE:   return 0x04;
    default:               return 0x01;
    }
}

unsigned char car_device_play_status(void)
{
    /* BR67 是 30 到 35，直接透传会改变主控对播放状态的判断。
     * 按枚举名映射，后续 SDK 增加枚举也不会发生整段偏移。 */
    if (!g_bt_hdl.init_ok || g_bt_hdl.exiting) {
        return 0x2a;
    }
    switch (bt_get_connect_status()) {
    case BT_STATUS_WAITINT_CONN:     return 0x2b;
    case BT_STATUS_AUTO_CONNECTINT:  return 0x2c;
    case BT_STATUS_CONNECTING:       return 0x2d;
    case BT_STATUS_TAKEING_PHONE:    return 0x2e;
    case BT_STATUS_PLAYING_MUSIC:    return 0x2f;
    case BT_STATUS_INITING:
    default:                         return 0x2a;
    }
}
#endif /* TCFG_CAR_UART_ENABLE */
