#include "app_config.h"
#if TCFG_CARPLAY_ENABLE
#include "system/includes.h"
#include "app_main.h"
#include "btstack/avctp_user.h"
#include "power/power_reset.h"
#include "user_cfg_id.h"
#include "car_uart.h"
#include "car_trace.h"
#include "carplay_port.h"

/* 只有蓝牙回调、应用消息处理和 UART 任务访问事件队列，均在任务上下文。
 * 这把锁只保护队列和退出标志。切勿持锁调用 SPP、写 VM 或等待 UART。 */
static OS_MUTEX event_mutex;

int cp_port_init(void)
{
    return os_mutex_create(&event_mutex) == OS_NO_ERR ? 0 : -1;
}

void cp_lock(void)
{
    os_mutex_pend(&event_mutex, 0);
}

void cp_unlock(void)
{
    os_mutex_post(&event_mutex);
}

void cp_notify(void)
{
    car_uart_wake();
}

void cp_trace(unsigned char mode, const char *event)
{
    /* 使用板级 DP 调试口，UART1 始终只发送 AC 69 帧。周期重试和每个数据包
     * 均不打印，避免手机尚未准备好时反复刷屏，或给透传路径增加额外延迟。 */
    (void)mode;
    (void)event;
    CAR_TRACE("[LINK] mode=%u %s\n", (unsigned int)mode, event);
}

unsigned int cp_now(void)
{
    return sys_timer_get_ms();
}

int cp_soft_reset(void)
{
    /* 旧板根据软件复位标记恢复蓝牙开关。两代芯片复位寄存器不同，
     * 新板用 SDK 解析过的复位源，冷启动和看门狗复位都等待主控命令。 */
    return is_reset_source(P33_SOFT_RST) || is_reset_source(MSYS_SOFT_RST);
}

int cp_load(struct cp_settings *settings)
{
    int n = syscfg_read(CFG_CARPLAY_SETTINGS, settings, sizeof(*settings));
    return n == sizeof(*settings) ? 0 : -1;
}

int cp_save(const struct cp_settings *settings)
{
    int n = syscfg_write(CFG_CARPLAY_SETTINGS, settings, sizeof(*settings));
    return n == sizeof(*settings) ? 0 : -1;
}

unsigned char cp_company(const unsigned char *addr)
{
    /* op_flag=0 仅读取 BR67 对该地址保存的厂商信息，沿用 SDK 的苹果值 2。 */
    return bt_remote_dev_company_ioctrl((u8 *)addr, 0, 0);
}

void cp_android_hid(const unsigned char *addr)
{
#if TCFG_BT_SUPPORT_HID
    if (bt_get_curr_channel_state_for_addr((u8 *)addr) & HID_CH) {
        CAR_TRACE("[HID] classic skip already connected\n");
        return;
    }
    int rc = bt_cmd_prepare_for_addr((u8 *)addr, USER_CTRL_HID_CONN, 0, NULL);
    CAR_TRACE("[HID] classic request rc=%d\n", rc);
    (void)rc;
#else
    (void)addr;
    CAR_TRACE("[HID] classic disabled\n");
#endif
}

void cp_read_name(const unsigned char *addr)
{
    /* 成功和失败均异步通知 bt_read_remote_name，不能把命令入队当作读名完成。 */
    int rc = bt_cmd_prepare(USER_CTRL_READ_REMOTE_NAME, 6, (u8 *)addr);
    CAR_TRACE("[NAME] remote request rc=%d\n", rc);
    (void)rc;
}

int cp_scan(unsigned char enabled)
{
    /* 同时切换 Inquiry Scan 和 Page Scan，关闭发现不能代替禁止入连。
     * 部分入队也按失败报告，重试同一组开关不会创建第二条连接。 */
    if (bt_cmd_prepare(enabled ? USER_CTRL_WRITE_SCAN_ENABLE : USER_CTRL_WRITE_SCAN_DISABLE,
                       0, NULL) != CMD_PREPARE_ERR_CODE_OK) {
        return -1;
    }
    return bt_cmd_prepare(enabled ? USER_CTRL_WRITE_CONN_ENABLE : USER_CTRL_WRITE_CONN_DISABLE,
                          0, NULL) == CMD_PREPARE_ERR_CODE_OK ? 0 : -1;
}

int cp_queue_bt(cp_bt_callback callback, unsigned int generation, unsigned int lo, unsigned int hi)
{
    /* BR67 的 Q_CALLBACK 消息依次为函数地址、参数个数、参数值。 */
    int msg[] = { (int)callback, 3, (int)generation, (int)lo, (int)hi };
    return os_taskq_post_type("btstack", Q_CALLBACK, 5, msg);
}

int cp_page(const unsigned char *addr)
{
    /* 只传已校验的 6 字节地址，不沿用旧工程传空指针模拟 HCI 超时的入口。 */
    return bt_cmd_prepare(USER_CTRL_START_CONNEC_VIA_ADDR, 6, (u8 *)addr);
}

void cp_cancel_page(void)
{
    int rc = bt_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL);
    CAR_TRACE("[PAGE] cancel rc=%d\n", rc);
    (void)rc;
}

static int control_command(USER_CMD_TYPE cmd)
{
    /* 03/CC/CE 常与其他命令连续到达。只对明确未入队的暂时性错误重试，
     * 不能把已经入队的断开命令再次提交，误断随后接入的手机。 */
    switch (bt_cmd_prepare(cmd, 0, NULL)) {
    case CMD_PREPARE_ERR_CODE_OK:
        return 0;
    case CMD_PREPARE_ERR_CODE_NO_MALLOC:
    case CMD_PREPARE_ERR_CODE_TOO_FAST:
    case CMD_PREPARE_ERR_CODE_CMD_MAX_NUM:
    case CMD_PREPARE_ERR_CODE_DATA_MAX_NUM:
        return 1;
    default:
        return -1;
    }
}

int cp_drop_br(void)
{
    /* 车机只维护一个手机连接，断开完成以 HCI 事件为准。 */
    return control_command(USER_CTRL_DISCONNECTION_HCI);
}

int cp_delete_bonds(void)
{
    /* SDK 的配对密钥和车机保存的回连地址属于不同记录，CE 会分别清理。 */
    return control_command(USER_CTRL_DEL_ALL_REMOTE_INFO);
}
#endif /* TCFG_CARPLAY_ENABLE */
