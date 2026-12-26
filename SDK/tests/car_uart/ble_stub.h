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
typedef int (*test_write_cb)(unsigned short, unsigned short, unsigned short, unsigned short,
                             unsigned char *, unsigned short);
void att_server_init(const unsigned char *db, test_read_cb read, test_write_cb write);
#define CFG_CAR_HID_MAP 37
#define CFG_CAR_BLE_NAME 38
#define CFG_CAR_HID_RESET 39
#define CFG_CAR_BLE_OPEN 40
#define HCI_EVENT_ENCRYPTION_CHANGE 8
#define SM_EVENT_JUST_WORKS_REQUEST 0xd0
#define ATT_EVENT_MTU_EXCHANGE_COMPLETE 0xb5
#define ATT_CTRL_BLOCK_SIZE 188
#define IO_CAPABILITY_NO_INPUT_NO_OUTPUT 3
#define SM_AUTHREQ_BONDING 1
#define ATT_OP_NOTIFY 1
#define ATT_OP_AUTO_READ_CCC 0
int syscfg_read(unsigned short id, void *dst, unsigned short len);
int syscfg_write(unsigned short id, const void *src, unsigned short len);
unsigned char get_vbat_percent(void);
int ble_list_clear_all(void);
int ble_list_pair_accept(unsigned char enable);
void sm_init(void);
void sm_set_io_capabilities(int io);
void sm_set_authentication_requirements(int auth);
void sm_set_encryption_key_size_range(int min, int max);
void sm_event_callback_set(test_hci_cb cb);
void sm_just_works_confirm(unsigned short handle);
void att_server_register_packet_handler(test_hci_cb cb);
unsigned short ble_vendor_set_default_att_mtu(unsigned short mtu);
int ble_op_att_send_init(unsigned short handle, unsigned char *ram, int size, int mtu);
int ble_op_att_set_send_mtu(unsigned short len);
unsigned short att_get_ccc_config(unsigned short attr);
void att_set_ccc_config(unsigned short attr, unsigned short cfg);
int ble_op_att_send_data(unsigned short attr, unsigned char *data, unsigned short len, int type);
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
