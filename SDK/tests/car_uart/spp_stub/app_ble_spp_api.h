#ifndef TEST_APP_BLE_SPP_API_H
#define TEST_APP_BLE_SPP_API_H

/* 仅声明适配层实际调用的 BR67 接口。命令和返回码见 btstack/avctp_user.h，
 * 状态和回调原型见 third_party/common 下的 spp_user.h、app_ble_spp_api.h。 */
#include <stdint.h>
#include <string.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;

u8 bt_get_total_connect_dev(void);
u8 *bt_get_current_remote_addr(void);
void bt_set_user_ctrl_conn_num(u8 num);

enum {
    SPP_USER_ST_CONNECT = 1,
    SPP_USER_ST_DISCONN = 2,
    USER_CTRL_SPP_SEND_DATA_ID_A = 0x85,
    USER_CTRL_SPP_SEND_DATA_ID_B = 0x86,
    USER_CTRL_SPP_DISCONNECT_UPDATE = 0x8c,
    CMD_PREPARE_ERR_CODE_OK = 0,
    CMD_PREPARE_ERR_CODE_NO_MALLOC = 2,
    CMD_PREPARE_ERR_CODE_TOO_FAST = 4,
    CMD_PREPARE_ERR_CODE_CMD_MAX_NUM = 6,
    CMD_PREPARE_ERR_CODE_DATA_MAX_NUM = 7
};

typedef void (*app_spp_recieve_callback_t)(void *, void *, u8 *, u16);
typedef void (*app_spp_state_callback_t)(void *, void *, u8);
typedef void (*app_spp_send_wakeup_callback_t)(void *);

int app_spp_init(void);
int app_spp_exit(void);
void *app_spp_hdl_alloc(u8 local_id);
int app_spp_hdl_free(void *hdl);
int app_spp_recieve_callback_register(void *hdl, app_spp_recieve_callback_t callback);
int app_spp_state_callback_register(void *hdl, app_spp_state_callback_t callback);
int app_spp_wakeup_callback_register(void *hdl, app_spp_send_wakeup_callback_t callback);
int app_spp_set_filter_remote_addr(void *hdl, u8 *addr);
int app_spp_clean_filter_remote_addr(void *hdl);
u8 *app_spp_get_hdl_remote_addr(void *hdl);
int app_spp_disconnect(void *hdl);
u32 bt_cmd_prepare_for_addr(u8 *addr, u32 cmd, u16 len, u8 *data);

#endif /* TEST_APP_BLE_SPP_API_H */
