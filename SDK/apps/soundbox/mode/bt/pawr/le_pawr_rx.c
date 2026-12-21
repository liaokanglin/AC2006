/**
 * @file    le_pawr_rx.c
 * @brief   BLE PAwR Receiver  Application Wrapper with state control
 *
 */
#include "system/includes.h"
#include "app_config.h"
#include "btstack/btstack_task.h"
#include "btstack/bluetooth.h"
#include "le_pawr_rx.h"
#include "ble/hci_ll.h"
#include "btstack/le/le_common_define.h"

#define LOG_TAG             "[LE_PAWR_RX]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

/**************************************************************************************************
 * Macros
 **************************************************************************************************/
#define PAWR_RX_TARGET_SUBEVENT      3   /* subevent index (0-based) */
#define PAWR_RX_TARGET_SLOT          0   /* response slot index (0-based) */
#define PAWR_MATCH_ADV_NAME          "pawr_tx_test_jl"
#define PAWR_RX_SYNC_SUBEVENT_MAX_NUM    1 // 目前仅支持同步一个pawr ap子事件
#define PAWR_RX_RESPONSE_MAX_LEN         64
#define PAWR_RX_RESPONSE_SLOT            PAWR_RX_TARGET_SLOT
/**************************************************************************************************
 * Data Types
 **************************************************************************************************/
/** RX 状态机 */
typedef enum {
    PAWR_RX_STATE_IDLE = 0,     /**< 未启动 */
    PAWR_RX_STATE_SCANNING,     /**< 扫描中 */
    PAWR_RX_STATE_SYNCED,       /**< 已同步 */
} pawr_rx_state_t;

/**************************************************************************************************
 * Local Global Variables
 **************************************************************************************************/
/* 广播响应模板（示例数据） */
static uint8_t pawr_rx_adv_data[] = {
    0x08, 0x1B, 0x01, 0x79, 0x7D, 0x96, 0x04, 0x6F, 0xE9,
    0x11, 0xFF, 0x01, 0x2A, 0x04, 0x6F, 0xE9, 0x06,
    0x00, 0x00, 0x04, 0x00, 0x00, 0x04, 0x01, 0x00,
    0x00, 0x00
};

/* 当前状态（默认 IDLE） */
static pawr_rx_state_t pawr_rx_state = PAWR_RX_STATE_IDLE;
// see core5.4 7.8.127
/* Sync_Handle(2) + Properties(2) + Num_Subevents(1) + Subevent[N] */
static uint8_t le_pawr_rx_hci_sync_subevent_cmd[2 + 2 + 1 + PAWR_RX_SYNC_SUBEVENT_MAX_NUM];
// see core5.4 7.8.125
/* Sync_Handle(2) + Request_Event(2) + Request_Subevent(1)
 * + Response_Subevent(1) + Response_Slot(1) + Response_Data_Length(1)
 * + Response_Data[N]
 */
static uint8_t le_pawr_rx_hci_rsp_data_cmd[2 + 2 + 1 + 1 + 1 + 1 + PAWR_RX_RESPONSE_MAX_LEN];
static uint16_t le_pawr_rx_sync_handle;
/* ========================= External ========================= */
void ll_hci_set_periodic_sync_subevent(u8 *data, u32 size);
void ll_hci_set_periodic_rsp_data(u8 *data, u32 size);
/**************************************************************************************************
 * Static Functions
 **************************************************************************************************/
static uint16_t le_pawr_rx_build_rsp_data_cmd(uint8_t *buf,
        uint16_t buf_size,
        uint16_t sync_handle,
        uint16_t request_event,
        uint8_t request_subevent,
        uint8_t response_subevent,
        uint8_t response_slot,
        const uint8_t *rsp_data,
        uint8_t rsp_data_len)
{
    uint8_t *p = buf;
    uint16_t need_len;

    if (!buf) {
        log_error("rsp data cmd: null buf");
        return 0;
    }

    if (rsp_data_len > PAWR_RX_RESPONSE_MAX_LEN) {
        log_error("rsp data cmd: rsp_data_len too large=%u", rsp_data_len);
        return 0;
    }

    if (rsp_data_len && !rsp_data) {
        log_error("rsp data cmd: rsp_data null");
        return 0;
    }

    need_len = 2 + 2 + 1 + 1 + 1 + 1 + rsp_data_len;
    if (need_len > buf_size) {
        log_error("rsp data cmd: buf too small, need=%u size=%u", need_len, buf_size);
        return 0;
    }

    *p++ = (uint8_t)(sync_handle & 0xff);
    *p++ = (uint8_t)((sync_handle >> 8) & 0xff);

    *p++ = (uint8_t)(request_event & 0xff);
    *p++ = (uint8_t)((request_event >> 8) & 0xff);

    *p++ = request_subevent;
    *p++ = response_subevent;
    *p++ = response_slot;
    *p++ = rsp_data_len;

    if (rsp_data_len) {
        memcpy(p, rsp_data, rsp_data_len);
        p += rsp_data_len;
    }

    return (uint16_t)(p - buf);
}

static void le_pawr_rx_send_response_data(uint16_t request_event,
        uint8_t request_subevent,
        const uint8_t *rsp_data,
        uint8_t rsp_data_len)
{
    uint16_t cmd_len;

    cmd_len = le_pawr_rx_build_rsp_data_cmd(
                  le_pawr_rx_hci_rsp_data_cmd,
                  sizeof(le_pawr_rx_hci_rsp_data_cmd),
                  le_pawr_rx_sync_handle,
                  request_event,
                  request_subevent,
                  request_subevent,          /* 回当前 subevent */
                  PAWR_RX_RESPONSE_SLOT,     /* 固定 slot0 */
                  rsp_data,
                  rsp_data_len
              );
    if (cmd_len == 0) {
        log_error("build HCI_LE_SET_PERIODIC_ADVERTISING_RESPONSE_DATA failed");
        return;
    }

    /* log_info("  send HCI_LE_SET_PERIODIC_ADVERTISING_RESPONSE_DATA"); */
    /* log_info("  sync_handle=0x%04x", le_pawr_rx_sync_handle); */
    /* log_info("  request_event=%u", request_event); */
    /* log_info("  request_subevent=%u", request_subevent); */
    /* log_info("  response_subevent=%u", request_subevent); */
    /* log_info("  response_slot=%u", PAWR_RX_RESPONSE_SLOT); */
    /* log_info("  rsp_len=%u", rsp_data_len); */
    /* put_buf(le_pawr_rx_hci_rsp_data_cmd, cmd_len); */

    ll_hci_set_periodic_rsp_data(le_pawr_rx_hci_rsp_data_cmd, cmd_len);
}

// 测试更新数据demo
static void le_pawr_rx_update_adv_data(const uint8_t *packet, uint16_t size,
                                       uint16_t event_cnt, uint8_t request_sub_index)
{
    static uint8_t seq = 0;
    uint8_t copy_len;

    if (!packet || !size) {
        log_error("update adv data: empty packet");
        return;
    }

    static const uint8_t pawr_rx_adv_data_init[] = {
        0x08, 0x1B, 0x01, 0x79, 0x7D, 0x96, 0x04, 0x6F, 0xE9,
        0x11, 0xFF, 0x01, 0x2A, 0x04, 0x6F, 0xE9, 0x06,
        0x00, 0x00, 0x04, 0x00, 0x00, 0x04, 0x01, 0x00,
        0x00, 0x00
    };

    memcpy(pawr_rx_adv_data, pawr_rx_adv_data_init, sizeof(pawr_rx_adv_data_init));
    uint8_t pawr_rx_adv_data_len = sizeof(pawr_rx_adv_data_init);

    pawr_rx_adv_data[17] = request_sub_index;          /* 当前请求的 subevent */
    pawr_rx_adv_data[18] = (uint8_t)(event_cnt & 0xFF); /* event cnt low byte */
    pawr_rx_adv_data[19] = (uint8_t)(event_cnt >> 8);   /* event cnt high byte */
    pawr_rx_adv_data[20] = seq++;                     /* 本地递增序号 */
    pawr_rx_adv_data[21] = (uint8_t)size;             /* 收到包长度低 8bit */

    copy_len = size;
    if (copy_len > 5) {
        copy_len = 5;
    }

    /* log_info("update pawr_rx_adv_data: len=%u sub=%u evt=%u seq=%u", */
    /*          pawr_rx_adv_data_len, request_sub_index, event_cnt, pawr_rx_adv_data[20]); */
    /* put_buf(pawr_rx_adv_data, pawr_rx_adv_data_len); */
}

/**
 * @brief  PAwR RX data callback（底层收到 PADV/响应数据时回调）
 * @param  packet  数据指针
 * @param  size    数据长度
 */
static void le_pawr_rx_scan_callback(uint8_t *packet, uint16_t size, uint16_t event_cnt, uint8_t request_sub_index)
{
    log_info("rx len %d-%d-%d", size, event_cnt, request_sub_index);
    if (!packet || !size) {
        log_error("pawr rx cb: empty packet");
        return;
    }
    le_pawr_rx_update_adv_data(packet, size, event_cnt, request_sub_index);
    le_pawr_rx_send_response_data(event_cnt, request_sub_index, pawr_rx_adv_data, sizeof(pawr_rx_adv_data));
}

/**************************************************************************************************
 * Weak / Overridable Filters
 **************************************************************************************************/
/**
 * @brief  广播匹配（弱函数，可按需覆盖）
 * @param  adv_address 广播者地址(6B)
 * @param  data_length 广播数据长度
 * @param  data        广播数据
 * @return true = 匹配；false = 不匹配
 *
 * @note 默认实现按完整/短名称字段比对 PAWR_MATCH_ADV_NAME。
 */
__attribute__((weak))
bool pawr_rx_resolve_adv_report(u8 *adv_address, u8 data_length, u8 *data)
{
    (void)adv_address;

    u8 i = 0;
    u8 *p = data;
    u8 found = 0;

    while (i < data_length) {
        if (*p == 0) {
            break;
        }

        u8 len = *p++;
        if (len > (data_length - i - 1)) {
            break;
        }

        u8 ad_type = *p++;
        i += (len + 1);

        switch (ad_type) {
        case HCI_EIR_DATATYPE_COMPLETE_LOCAL_NAME:
        case HCI_EIR_DATATYPE_BROADCAST_NAME:
        case HCI_EIR_DATATYPE_SHORTENED_LOCAL_NAME: {
            log_info("remoter_name: ");
            for (u8 j = 0; j < (len - 1); j++) {
                putchar(p[j]);
            }
            putchar('\n');

            if (memcmp(PAWR_MATCH_ADV_NAME, p, len - 1) == 0) {
                found = 1;
                log_info("Matched target device.");
            }
            break;
        }
        default:
            break;
        }

        if (found) {
            log_info("catch pair name ok");
            put_buf(p, len - 1);
        }

        p += (len - 1);
    }

    return (found != 0);
}

/**
 * @brief 发送 HCI_LE_Set_Periodic_Sync_Subevent 命令
 * @param sync_handle 周期同步句柄
 *
 * 参数格式:
 *   Sync_Handle(2)
 *   Periodic_Advertising_Properties(2)
 *   Num_Subevents(1)
 *   Subevent
 */
static void le_pawr_rx_set_sync_subevent_cmd(uint16_t sync_handle)
{
    uint8_t *p = le_pawr_rx_hci_sync_subevent_cmd;

    /* Sync_Handle */
    *p++ = (uint8_t)(sync_handle & 0xff);
    *p++ = (uint8_t)((sync_handle >> 8) & 0xff);

    /* Periodic_Advertising_Properties = 0 */
    *p++ = 0x00;
    *p++ = 0x00;

    /* Num_Subevents = 1 */
    *p++ = 0x01;

    /* Subevent[0] */
    *p++ = PAWR_RX_TARGET_SUBEVENT;

    log_info("  send HCI_LE_Set_Periodic_Sync_Subevent demo");
    log_info("  sync_handle=0x%04x", sync_handle);
    log_info("  properties=0x0000");
    log_info("  num_subevents=1");
    log_info("  subevent[0]=%u", PAWR_RX_TARGET_SUBEVENT);
    put_buf(le_pawr_rx_hci_sync_subevent_cmd, sizeof(le_pawr_rx_hci_sync_subevent_cmd));

    ll_hci_set_periodic_sync_subevent(le_pawr_rx_hci_sync_subevent_cmd,
                                      sizeof(le_pawr_rx_hci_sync_subevent_cmd));
}

/**************************************************************************************************
 * Event & State Callbacks
 **************************************************************************************************/
/**
 * @brief  PAwR 事件回调（由底层触发）
 * @param  event   PAWR_EVENT_xxx
 * @param  handle  附带句柄/参数（如 Sync_Handle / SID）
 * @param  data    附带数据（如广播负载）
 * @param  len     数据长度
 */
static void le_pawr_rx_event_callback(uint8_t event, uint16_t handle,
                                      void *data, uint16_t len)
{
    switch (event) {
    case PAWR_EVENT_SCAN_START:
        log_info("PAwR RX: Scan started.");
        pawr_rx_state = PAWR_RX_STATE_SCANNING;
        break;

    case PAWR_EVENT_SCAN_STOP:
        log_info("PAwR RX: Scan stopped.");
        pawr_rx_state = PAWR_RX_STATE_IDLE;
        break;

    case PAWR_EVENT_SYNC_SUCCESS:
        log_info("PAwR RX: PADV Sync success! handle=0x%04x", handle);
        le_pawr_rx_sync_handle = handle;
        pawr_rx_timing_t *pawr_rx_info = (pawr_rx_timing_t *)data;
        log_info("  Num_Subevents       = %u",     pawr_rx_info->num_subevents);
        log_info("  Subevent_Interval   = %u (1.25 ms units)", pawr_rx_info->subevent_interval);
        log_info("  Response_Slot_Delay = %u (1.25 ms units)",  pawr_rx_info->response_slot_delay);
        log_info("  Response_Slot_Spacing = %u (125 us units)", pawr_rx_info->response_slot_spacing);
        // 默认start从sub0同步 slot0发数
        pawr_rx_ops.pawr_sync_start(0, 0, sizeof(pawr_rx_adv_data), pawr_rx_adv_data);
        pawr_rx_ops.rx_set_mode(PAWR_STANDARD_MODE);
        le_pawr_rx_set_sync_subevent_cmd(handle);
        pawr_rx_ops.set_data_cb(le_pawr_rx_scan_callback);
        pawr_rx_state = PAWR_RX_STATE_SYNCED;
        break;

    case PAWR_EVENT_SYNC_FAIL:
        log_error("PAwR RX: Sync failed or timeout.");
        pawr_rx_state = PAWR_RX_STATE_IDLE;
        break;

    case PAWR_EVENT_ADV_REPORT:
        putchar('&');
        /* log_info("adv_sid:%d", handle); */
        /* ：
         * if (data && len) { put_buf(data, len); }
         */
        break;

    case PAWR_EVENT_SYNC_LOST:
        log_info("PAwR RX: Sync lost, restart scanning.");
        // 先close再open
        pawr_rx_ops.close();
        pawr_rx_ops.open();
        pawr_rx_state = PAWR_RX_STATE_SCANNING;
        break;

    default:
        log_info("PAwR RX: Unknown event %d", event);
        break;
    }
}

/**************************************************************************************************
 * Public API
 **************************************************************************************************/
/**
 * @brief 初始化并启动 PAwR RX
 */
void le_pawr_rx_init(void)
{
    log_info("LE PAwR RX init...");

    switch (pawr_rx_state) {
    case PAWR_RX_STATE_IDLE:
        /* 注册应用层事件回调并开启扫描 */
        pawr_rx_ops.reg_app_cb(le_pawr_rx_event_callback);
        pawr_rx_ops.open();
        pawr_rx_state = PAWR_RX_STATE_SCANNING;
        break;

    case PAWR_RX_STATE_SCANNING:
        log_info("PAwR RX already scanning, skip reinit.");
        break;

    case PAWR_RX_STATE_SYNCED:
        log_info("PAwR RX already synced, skip init.");
        break;

    default:
        pawr_rx_state = PAWR_RX_STATE_IDLE;
        break;
    }
}

/**
 * @brief 停止 PAwR RX
 */
void le_pawr_rx_exit(void)
{
    log_info("LE PAwR RX exit...");

    switch (pawr_rx_state) {
    case PAWR_RX_STATE_SYNCED:
    case PAWR_RX_STATE_SCANNING:
        log_info("Stop scanning or PAwR sync...");
        pawr_rx_ops.close();
        pawr_rx_state = PAWR_RX_STATE_IDLE;
        break;

    case PAWR_RX_STATE_IDLE:
    default:
        log_info("PAwR RX already stopped.");
        break;
    }
}
