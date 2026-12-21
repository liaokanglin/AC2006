#ifndef LEA_RX_MODE_H
#define LEA_RX_MODE_H

#include "app_main.h"
#include "app_msg.h"
#include "le/auracast_sink_api.h"

//KEY和BASS流程相同，都不带回复参数，用于与带回复参数的rcsp作区分
#define enter_request_KEY_BASS  1
#define enter_request_RCSP 2

#define MSG_NO_PARAM 0

typedef struct {
    u8  status;
    u8  opcode;
    u8  sn;
    u8  tbuf[3];
    u16 ble_con_handle;
    u8  *spp_remote_addr;   // 指向远程地址或其他数据
} lea_rx_rcsp_param_t;

/* 结构体深拷贝函数 */
void *safe_msg_dup_lea_scan(const void *src);
/* 结构体深拷贝释放函数 */
void safe_msg_free_lea_scan(void *p);

/* 外部接口：APP 侧请求进入 LEA RX 模式（由模式 A 的消息处理调用） */
void app_lea_rx_request_enter_from_app(enum app_mode_t from_mode, u8 request_from, auracast_sink_source_info_t *add_source_param);
void app_lea_rx_request_exit_from_app();

/* 如果其它模块需要判断是否为 lea_rx 模式 */
int app_is_in_lea_rx_mode(void);

int app_lea_rx_scan_open(lea_rx_rcsp_param_t *rcsp_param);

int app_lea_rx_scan_close(lea_rx_rcsp_param_t *rcsp_param);

int app_lea_rx_add_source(auracast_sink_source_info_t *add_source_param, lea_rx_rcsp_param_t *rcsp_param);

int app_lea_rx_del_source(lea_rx_rcsp_param_t *rcsp_param);

struct app_mode *app_enter_lea_rx_mode(int arg);

/* key table 声明 */
extern const struct key_remap_table lea_rx_mode_key_table[];

#endif /* __APP_MODE_LEA_RX_H__ */
