#ifndef BLE_PAWR_DEMO_H
#define BLE_PAWR_DEMO_H

#include "system/includes.h"
#include "pawr.h"

#define LE_AURACAST_PAWR_TEST_UPDATE   0

typedef struct {
    uint8_t type;
    const uint8_t *data;
    uint8_t length;
} adv_field_t;

typedef struct {
    uint8_t is_full;
    uint8_t subevent;
    uint8_t response_slot;
} pawr_timing_coord_t;

#if LE_AURACAST_PAWR_TEST_UPDATE
/* PAwR TX demo data set test */
static uint8_t pawr_tx_vendor_padv_data1[] = {
    0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC
};

static uint8_t pawr_tx_vendor_padv_data2[] = {
    0x21, 0x43, 0x65, 0x87, 0xA9, 0xCB
};

static uint8_t pawr_tx_vendor_padv_data3[] = {
    0x55, 0xAA, 0x11, 0x22, 0x33, 0x44
};

static uint8_t *const tx_data_list[] = {
    pawr_tx_vendor_padv_data1,
    pawr_tx_vendor_padv_data2,
    pawr_tx_vendor_padv_data3,
};


/* PAwR RX demo response data set */
static  uint8_t pawr_rx_adv_data1[] = {
    0x08, 0x1B, 0x01, 0x1B, 0x79, 0xA2, 0x38, 0x82, 0xD8,
    0x11, 0xFF, 0x01, 0x1A, 0x38, 0x82, 0xD8, 0x02,
    0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0x03, 0x00,
    0x00, 0x00
};

static  uint8_t pawr_rx_adv_data2[] = {
    0x08, 0x1B, 0x01, 0x1B, 0x79, 0xA2, 0x38, 0x82, 0xD8,
    0x11, 0xFF, 0x02, 0x2A, 0x48, 0x92, 0xE8, 0x03,
    0x01, 0x01, 0xEE, 0xEE, 0xEE, 0xEE, 0x04, 0x01,
    0x00, 0x01
};

static  uint8_t pawr_rx_adv_data3[] = {
    0x08, 0x1B, 0x01, 0x1B, 0x79, 0xA2, 0x38, 0x82, 0xD8,
    0x11, 0xFF, 0x03, 0x3A, 0x58, 0xA2, 0xF8, 0x04,
    0x02, 0x02, 0xDD, 0xDD, 0xDD, 0xDD, 0x05, 0x02,
    0x00, 0x02
};

static  uint8_t *const rx_data_list[] = {
    pawr_rx_adv_data1,
    pawr_rx_adv_data2,
    pawr_rx_adv_data3,
};
#endif

extern void app_speaker_create_pawr_sync(u8 sub_num, u8 slot_num);
extern void app_speaker_cancle_pawr_sync(void);
extern void app_speaker_start_pawr(void *priv);
extern void app_speaker_stop_pawr(void);
extern void pawr_slave_exit(void);
extern void pawr_slave_init(void);
extern void ble_pawr_rx_acl_adv_hw_reg(u8 en);
extern void ble_pawr_tx_acl_scan_hw_reg(u8 en);
void ble_client_module_enable(u8 en);
void ble_multi_client_init();
void ble_multi_client_exit(void);
#endif /* BLE_PAWR_DEMO_H */
