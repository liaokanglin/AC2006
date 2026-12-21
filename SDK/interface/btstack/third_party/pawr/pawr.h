#ifndef __PAWR_H__
#define __PAWR_H__

#include "typedef.h"

typedef enum {
    PAWR_EVENT_SYNC_SUCCESS = 1,   // 周期同步建立成功
    PAWR_EVENT_SYNC_FAIL,          // 同步失败或超时
    PAWR_EVENT_SCAN_START,         // 扫描开启
    PAWR_EVENT_SCAN_STOP,          // 扫描关闭
    PAWR_EVENT_ADV_REPORT,         // 收到扩展广播报告
    PAWR_EVENT_SYNC_LOST           // 同步丢失
} pawr_rx_event_t;

typedef enum {
    PAWR_TX_EVT_SUBEVENT_DATA_REQUEST = 1,
    PAWR_TX_EVT_RESPONSE_REPORT,
} pawr_tx_evt_type_t;

typedef enum {
    PAWR_VENDOR_MODE = 0,
    PAWR_STANDARD_MODE  = 1,
} pawr_mode_t;

typedef struct {
    uint8_t num_subevents;
    uint8_t subevent_interval;
    uint8_t response_slot_delay;
    uint8_t response_slot_spacing;
} pawr_rx_timing_t;

typedef struct {
    uint8_t  subevent;
    uint8_t  slot_index;
    int8_t   rssi;
    uint8_t  len;
    uint8_t  channel_index;
    uint16_t event_cnt;
    const uint8_t *data;
    void    *priv;
} pawr_tx_report_t;

typedef struct {
    uint8_t adv_handle;
    uint8_t subevent_start;
    uint8_t subevent_data_count;
} pawr_tx_evt_subevent_req_t;

typedef struct {
    uint8_t         subevent;    /* subevent index */
    uint8_t         slot_index;  /* response slot index */
    int8_t          rssi;
    const uint8_t  *data;
    uint8_t         len;
    void           *priv;
} pawr_rx_pkt_t;

typedef struct {
    uint8_t adv_handle;
    /* RX packet info */
    pawr_rx_pkt_t pkt;
} pawr_tx_evt_rsp_report_t;

typedef struct {
    pawr_tx_evt_type_t type;
    union {
        pawr_tx_evt_subevent_req_t subevent_req;
        pawr_tx_evt_rsp_report_t   rsp_report;
    } u;
} pawr_tx_evt_t;

typedef void (*pawr_tx_event_cb_t)(const pawr_tx_evt_t *evt);
typedef void (*pawr_rx_app_callback_t)(uint8_t event, uint16_t handle,
                                       void *data, uint16_t len);
typedef struct {
    /* ---- PAwR 五参 ---- */
    uint8_t  rsp_slots;          /* 响应插槽个数（numRspSlots） */
    uint8_t  rsp_slot_space;     /* 响应插槽间隔，单位 0.125 ms（2=250us） */
    uint8_t  sub_nums;           /* 子事件个数（numSubevents） */
    uint8_t  rsp_slot_delay;     /* 第一个响应插槽延迟，字段值（单位 1.25 ms） */
    uint8_t  sub_interval;       /* 子事件间隔，字段值（单位 1.25 ms） */

    /* ---- 广播句柄与间隔 ---- */
    uint8_t  adv_handle;         /* CUR_ADV_HANDLE */
    uint8_t  adv_sid;            /* CUR_ADVERTISING_SID (0x00~0x0F) */

    /* 主扩展广播间隔（单位：ms， */
    uint16_t primary_adv_itvl_min_ms;
    uint16_t primary_adv_itvl_max_ms;

    /* 周期广播间隔（单位：ms， */
    uint16_t periodic_itvl_min_ms;
    uint16_t periodic_itvl_max_ms;

    // ---- 二级广播（Extended ADV，AUX_*）数据 ----
    const uint8_t *ext_adv_data;
    uint16_t       ext_adv_len;

    // ---- 周期广播（Periodic ADV，PADV）数据 ----
    const uint8_t *padv_data;
    uint16_t       padv_len;

} pawr_tx_user_cfg_t;

typedef struct {
    void (*reg_app_cb)(pawr_rx_app_callback_t cb);
    void (*open)(void);
    void (*close)(void);
    int (*rsp_update)(uint8_t *data, uint8_t len);
    void (*set_data_cb)(void (*cb)(uint8_t *packet, uint16_t size, uint16_t event_cnt, uint8_t request_sub_index));
    void (*pawr_sync_start)(uint8_t sub_index, uint8_t sub_slot, uint8_t adv_len, const uint8_t *adv_data);
    void (*rx_set_mode)(uint8_t mode);
} pawr_rx_ops_t;

typedef struct {
    int (*init)(const pawr_tx_user_cfg_t *cfg);
    int (*start)(void);
    int (*stop)(void);
    int (*update_vendor_field)(uint8_t *data, uint8_t len);
    int (*reg_tx_callback)(void (*cb)(uint8_t *packet, uint16_t size));
    int (*reg_event_callback)(pawr_tx_event_cb_t cb);
    void (*release_buf)(void *buf);
    void (*tx_set_mode)(uint8_t mode);
} pawr_tx_ops_t;

typedef struct pawr_api_s {
    void (*tx_open)(uint8_t rsp_slots, uint8_t rsp_slot_space, uint8_t sub_nums, uint8_t rsp_slot_delay, uint8_t sub_interval);
    void (*tx_close)(void);
    void (*tx_set_callback)(void (*cb)(const pawr_tx_report_t *report));
    void (*tx_update_adv_field)(u8 type, const u8 *data, u8 data_len);
    void (*tx_add_adv_field)(u8 type, const u8 *data, u8 data_len);
    void (*tx_acl_scan_hw_get_reg)(u8 enable);
    void (*tx_release_rsp_buf)(void *pkt);
    void (*tx_set_mode)(uint8_t mode);

    void (*rx_set_callback)(void (*cb)(uint8_t *packet, uint16_t size, uint16_t event_cnt, uint8_t request_sub_index));
    void (*rx_init)(uint8_t sub_index, uint8_t sub_slot, uint8_t adv_len, const uint8_t *adv_data);
    void (*rx_close)(void);
    int (*rx_rsp_adv_update)(uint8_t *data, uint8_t len);
    void (*rx_acl_adv_hw_get_reg)(u8 enable);
    void (*rx_set_mode)(uint8_t mode);
} pawr_api_t;

extern const pawr_api_t pawr_api;
extern const pawr_rx_ops_t pawr_rx_ops;
extern const pawr_tx_ops_t pawr_tx_ops;
#endif /* __PAWR_H__ */
