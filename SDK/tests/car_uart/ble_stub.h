#ifndef CAR_BLE_STUB_H
#define CAR_BLE_STUB_H

/* 仅供 PC 验收。替换 SDK 的命令入口，广播状态机和 UART 解帧使用产品源码。
 * 回调的事件字节和参数位置与 BR67 btstack/bluetooth.h 保持一致。 */
#include <stdio.h>
#define TCFG_DEBUG_UART_ENABLE 1
#define ADV_IND 0
#define ADV_CHANNEL_ALL 7
#define BLE_CMD_RET_BUSY (-100)
#define BLE_BUFFER_FULL (-97)
#define HCI_EVENT_PACKET 4
#define HCI_EVENT_DISCONNECTION_COMPLETE 5
#define HCI_EVENT_LE_META 0x3e
#define HCI_SUBEVENT_LE_CONNECTION_COMPLETE 1
#define HCI_SUBEVENT_LE_ENHANCED_CONNECTION_COMPLETE 10
typedef void (*test_hci_cb)(unsigned char, unsigned short, unsigned char *, unsigned short);
typedef unsigned short (*test_read_cb)(unsigned short, unsigned short, unsigned short,
                                       unsigned char *, unsigned short);
void ble_profile_init(void);
void le_device_db_init(void);
void att_server_init(const unsigned char *db, test_read_cb read, void *write);
void hci_event_callback_set(test_hci_cb handler);
int le_controller_get_mac(void *addr);
int le_controller_set_mac(void *addr);
int ble_cmd_handler_is_idle(void);
int ble_op_set_own_address_type(int type);
int ble_op_set_adv_param(int interval, int type, int channels);
int ble_op_set_adv_data(int len, unsigned char *bytes);
int ble_op_set_rsp_data(int len, unsigned char *bytes);
int ble_op_adv_enable(int enabled);
int ble_op_disconnect(unsigned short handle);
#endif
