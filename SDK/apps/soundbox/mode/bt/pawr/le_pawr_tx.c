/**
 * @file le_pawr_tx.c
 * @brief PAwR TX application demo
 *
 */
#include "system/includes.h"
#include "app_config.h"
#include "btstack/btstack_task.h"
#include "btstack/bluetooth.h"
#include "ble/hci_ll.h"
#include "btstack/le/le_common_define.h"
#include "pawr.h"

#define LOG_TAG         "[LE_PAWR_TX]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

/* ========================= Demo Config ========================= */
/* PAwR 参数 */
#define LE_PAWR_TX_RSP_SLOTS              5   /* 响应槽数量 */
#define LE_PAWR_TX_RSP_SLOT_SPACE         2   /* 响应槽间隔，单位 0.125ms */
#define LE_PAWR_TX_SUBEVENTS              5   /* 子事件个数 */
#define LE_PAWR_TX_RSP_DELAY              2   /* 第一个响应槽延迟，单位 1.25ms */
#define LE_PAWR_TX_SUBINTV                8   /* 子事件间隔，单位 1.25ms */

/* Advertising handle / SID */
#define LE_PAWR_TX_ADV_HANDLE             0
#define LE_PAWR_TX_ADV_SID                5   /* 0 ~ 0x0F */

/* 主广播 / 周期广播间隔（单位 ms） */
#define LE_PAWR_TX_PRIMARY_MS             60
#define LE_PAWR_TX_PERIODIC_MS            60

/* 扩展广播名称 */
#define LE_PAWR_TX_NAME                   "pawr_tx_test_jl"
#define LE_PAWR_TX_NAME_MAX_LEN           31

/* subevent demo payload 最大长度 */
#define LE_PAWR_TX_SUBDATA_MAX_LEN        LE_PAWR_TX_NAME_MAX_LEN

/* 示例 PADV 数据（sub0 / periodic adv） */
static const uint8_t s_periodic_adv_data[] = { 0x11, 0x22, 0x33 };

/* 示例 subevent AD Type 目前默认最大限制31bytes */
#define LE_PAWR_TX_SUBEVENT_AD_TYPE       0xEF

/* ========================= Local Types ========================= */

typedef struct {
    uint8_t     subevent;
    uint8_t     rsp_slot_start;
    uint8_t     rsp_slot_count;
    uint8_t     adv_len;
    const uint8_t *adv_data;
} le_pawr_subdata_item_t;

typedef struct {
    uint8_t                 adv_handle;
    uint8_t                 num_subevents;
    le_pawr_subdata_item_t  sub[LE_PAWR_TX_SUBEVENTS];
} le_pawr_subdata_cmd_t;

/* ========================= Local Buffers ========================= */
/* Complete Local Name AD: [Len][Type][Value...] */
static uint8_t  s_ext_adv_name_buf[2 + LE_PAWR_TX_NAME_MAX_LEN];
static uint16_t s_ext_adv_name_len;

/* subevent demo buffer: [Len][Type][Value...] */
static uint8_t s_subevent_adv_buf[LE_PAWR_TX_SUBEVENTS]
[2 + sizeof(s_periodic_adv_data)];

/* HCI 参数打包缓冲区
 * 格式:
 *   Advertising_Handle
 *   Num_Subevents
 *   { Subevent, Response_Slot_Start, Response_Slot_Count, Subevent_Data_Length, Subevent_Data[] } * N
 */
static uint8_t s_hci_subevent_param_buf[
     2 + LE_PAWR_TX_SUBEVENTS * (4 + LE_PAWR_TX_SUBDATA_MAX_LEN)
 ];

/* ========================= External ========================= */
void ll_hci_set_periodic_sub_data(uint8_t *data, uint32_t size);

/**
 * @brief 构造 Complete Local Name AD
 * 格式: [Len][0x09][name...]
 */
static void le_pawr_build_ext_adv_name_ad(void)
{
    const char *name = LE_PAWR_TX_NAME;
    size_t name_len = strlen(name);

    if (name_len > LE_PAWR_TX_NAME_MAX_LEN) {
        name_len = LE_PAWR_TX_NAME_MAX_LEN;
    }

    s_ext_adv_name_buf[0] = (uint8_t)(1 + name_len);
    s_ext_adv_name_buf[1] = 0x09; /* Complete Local Name */
    memcpy(&s_ext_adv_name_buf[2], name, name_len);

    s_ext_adv_name_len = (uint16_t)(2 + name_len);
}

/**
 * @brief 打包 HCI_LE_SET_PERIODIC_ADVERTISING_SUBEVENT_DATA 参数
 */
static uint16_t le_pawr_build_hci_subevent_param(uint8_t *buf,
        uint16_t buf_size,
        const le_pawr_subdata_cmd_t *cmd)
{
    uint8_t *p = buf;
    uint16_t need_len = 2;

    if (!buf || !cmd) {
        return 0;
    }

    for (uint8_t i = 0; i < cmd->num_subevents; i++) {
        need_len += 4 + cmd->sub[i].adv_len;
    }

    if (need_len > buf_size) {
        log_error("subevent param buf too small, need=%u size=%u", need_len, buf_size);
        return 0;
    }

    *p++ = cmd->adv_handle;
    *p++ = cmd->num_subevents;

    for (uint8_t i = 0; i < cmd->num_subevents; i++) {
        const le_pawr_subdata_item_t *item = &cmd->sub[i];

        *p++ = item->subevent;
        *p++ = item->rsp_slot_start;
        *p++ = item->rsp_slot_count;
        *p++ = item->adv_len;

        if (item->adv_len && item->adv_data) {
            memcpy(p, item->adv_data, item->adv_len);
            p += item->adv_len;
        }
    }

    return (uint16_t)(p - buf);
}

/**
 * @brief 通过 HCI 命令批量下发 subevent 数据
 */
static void le_pawr_send_subevent_data_batch(const le_pawr_subdata_cmd_t *cmd)
{
    uint16_t param_len;

    if (!cmd) {
        log_error("subevent batch cmd null");
        return;
    }

    if (cmd->num_subevents == 0 || cmd->num_subevents > LE_PAWR_TX_SUBEVENTS) {
        log_error("bad num_subevents=%u", cmd->num_subevents);
        return;
    }

    param_len = le_pawr_build_hci_subevent_param(
                    s_hci_subevent_param_buf,
                    sizeof(s_hci_subevent_param_buf),
                    cmd
                );
    if (param_len == 0) {
        log_error("build hci subevent param failed");
        return;
    }

    ll_hci_set_periodic_sub_data(s_hci_subevent_param_buf, param_len);
}

/**
 * @brief 构造某个 subevent 的 demo payload
 *
 * 格式:
 *   [Len][Type][Value...]
 *
 * Value 示例:
 *   byte0 = subevent index
 *   byte1 = seq
 *   byte2... = 固定模板数据
 */
static uint8_t *le_pawr_build_one_subevent_demo_payload(uint8_t subevent,
        uint8_t seq,
        uint8_t *out_len)
{
    uint8_t *p;

    if (subevent >= LE_PAWR_TX_SUBEVENTS || !out_len) {
        return NULL;
    }

    p = s_subevent_adv_buf[subevent];

    /* [Len][Type][Value...] */
    p[0] = 1 + sizeof(s_periodic_adv_data);
    p[1] = LE_PAWR_TX_SUBEVENT_AD_TYPE;

    memcpy(&p[2], s_periodic_adv_data, sizeof(s_periodic_adv_data));

    if (sizeof(s_periodic_adv_data) >= 1) {
        p[2] = subevent;
    }
    if (sizeof(s_periodic_adv_data) >= 2) {
        p[3] = seq;
    }

    *out_len = (uint8_t)(2 + sizeof(s_periodic_adv_data));
    return p;
}

/**
 * @brief PAwR 统一事件回调
 *
 * 当前处理：
 * - PAWR_TX_EVT_SUBEVENT_DATA_REQUEST
 * - PAWR_TX_EVT_RESPONSE_REPORT
 */
static void le_pawr_tx_event_handler(const pawr_tx_evt_t *evt)
{
    static uint8_t seq = 0;

    if (!evt) {
        return;
    }

    switch (evt->type) {
    case PAWR_TX_EVT_SUBEVENT_DATA_REQUEST: {
        uint8_t adv_handle         = evt->u.subevent_req.adv_handle;
        uint8_t subevent_start     = evt->u.subevent_req.subevent_start;
        uint8_t subevent_data_count = evt->u.subevent_req.subevent_data_count;
        uint8_t to_send;
        le_pawr_subdata_cmd_t cmd;
        if (subevent_start >= LE_PAWR_TX_SUBEVENTS) {
            log_error("PAwR req start out of range: %u", subevent_start);
            return;
        }

        if (subevent_data_count == 0) {
            return;
        }

        to_send = subevent_data_count;
        if ((uint16_t)subevent_start + to_send > LE_PAWR_TX_SUBEVENTS) {
            to_send = LE_PAWR_TX_SUBEVENTS - subevent_start;
        }

        if (to_send == 0) {
            return;
        }

        memset(&cmd, 0, sizeof(cmd));
        cmd.adv_handle    = adv_handle;
        cmd.num_subevents = to_send;
        // 填入虚拟数据更新pawr 子事件包
        for (uint8_t i = 0; i < to_send; i++) {
            uint8_t sub = subevent_start + i;
            uint8_t adv_len;
            uint8_t *adv_data = le_pawr_build_one_subevent_demo_payload(sub, seq, &adv_len);

            if (!adv_data || adv_len == 0) {
                log_error("build subevent payload failed, sub=%u", sub);
                return;
            }

            cmd.sub[i].subevent       = sub;
            cmd.sub[i].rsp_slot_start = 0;
            cmd.sub[i].rsp_slot_count = LE_PAWR_TX_RSP_SLOTS;
            cmd.sub[i].adv_len        = adv_len;
            cmd.sub[i].adv_data       = adv_data;
        }
        le_pawr_send_subevent_data_batch(&cmd);
        seq++;
        break;
    }

    case PAWR_TX_EVT_RESPONSE_REPORT:
        const pawr_rx_pkt_t *pkt = &evt->u.rsp_report.pkt;

        log_info("sub=%d slot=%d rssi=%d len=%d\n",
                 pkt->subevent,
                 pkt->slot_index,
                 pkt->rssi,
                 pkt->len);

        if (pkt->data && pkt->len) {
            put_buf(pkt->data, pkt->len);
        }

        // 事件推出，内存在外部free
        pawr_tx_ops.release_buf(pkt->priv);

        break;

    default:
        break;
    }
}

/* ========================= Public Demo API ========================= */
/**
 * @brief 启动 PAwR TX demo
 */
int le_pawr_tx_start(void)
{
    int r;
    pawr_tx_user_cfg_t cfg;

    le_pawr_build_ext_adv_name_ad();

    memset(&cfg, 0, sizeof(cfg));

    /* PAwR 参数 */
    cfg.rsp_slots      = LE_PAWR_TX_RSP_SLOTS;
    cfg.rsp_slot_space = LE_PAWR_TX_RSP_SLOT_SPACE;
    cfg.sub_nums       = LE_PAWR_TX_SUBEVENTS;
    cfg.rsp_slot_delay = LE_PAWR_TX_RSP_DELAY;
    cfg.sub_interval   = LE_PAWR_TX_SUBINTV;

    /* 广播句柄与 SID */
    cfg.adv_handle = LE_PAWR_TX_ADV_HANDLE;
    cfg.adv_sid    = (LE_PAWR_TX_ADV_SID & 0x0F);

    /* 主广播 / 周期广播间隔 */
    cfg.primary_adv_itvl_min_ms = LE_PAWR_TX_PRIMARY_MS;
    cfg.primary_adv_itvl_max_ms = LE_PAWR_TX_PRIMARY_MS;
    cfg.periodic_itvl_min_ms    = LE_PAWR_TX_PERIODIC_MS;
    cfg.periodic_itvl_max_ms    = LE_PAWR_TX_PERIODIC_MS;

    /* 扩展广播数据（Complete Local Name） */
    cfg.ext_adv_data = s_ext_adv_name_buf;
    cfg.ext_adv_len  = s_ext_adv_name_len;

    /* PADV / sub0 数据 */
    cfg.padv_data = s_periodic_adv_data;
    cfg.padv_len  = sizeof(s_periodic_adv_data);
    /*  */
    if (!pawr_tx_ops.init) {
        log_error("pawr_tx_ops.init null");
        return -1;
    }

    r = pawr_tx_ops.init(&cfg);
    if (r != 0) {
        log_error("pawr tx init fail: %d", r);
        return r;
    }

    if (!pawr_tx_ops.start) {
        log_error("pawr_tx_ops.start null");
        return -2;
    }

    if (pawr_tx_ops.reg_event_callback) {
        pawr_tx_ops.reg_event_callback(le_pawr_tx_event_handler);
    }

    r = pawr_tx_ops.start();
    if (r != 0) {
        log_error("pawr tx start fail: %d", r);
        return r;
    }

    log_info("le_pawr_tx started, name=%s adv_handle=%u",
             LE_PAWR_TX_NAME, cfg.adv_handle);
    return 0;
}

/**
 * @brief 停止 PAwR TX demo
 */
int le_pawr_tx_stop(void)
{
    if (!pawr_tx_ops.stop) {
        log_error("pawr_tx_ops.stop null");
        return -1;
    }

    return pawr_tx_ops.stop();
}
