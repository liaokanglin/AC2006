#ifndef _APP_LE_AURACAST_SOURCE_PADV_REPORT_DEMO_H_
#define _APP_LE_AURACAST_SOURCE_PADV_REPORT_DEMO_H_


/*
    extern function/variable
*/
extern int get_mode_scene_num();
extern int auracast_source_update_padv_data(u8 *data, u8 len);
extern struct bt_mode_var g_bt_hdl;

/*struct*/
typedef enum  CUSTOMER_ID {
    CUSTOMER_ID_0 = 0x0000,
    CUSTOMER_ID_1,
    CUSTOMER_ID_2,
} CUSTOMER_ID_E;//客户ID

typedef enum PRODUCT_ID {
    PRODUCT_ID_0 = 0x00,
    PRODUCT_ID_1,
    PRODUCT_ID_2,
} PRODUCT_ID_E;//产品ID

typedef enum COMMAND_INDEX {
    COMMAND_INDEX_VOLUME_LEVEL = 0x00,
    COMMAND_INDEX_EQ_MODE,
    COMMAND_INDEX_DUMMY_0,
    COMMAND_INDEX_DUMMY_1,
    COMMAND_INDEX_DUMMY_2,
    COMMAND_INDEX_DUMMY_3,
    COMMAND_INDEX_MAX,
} COMMAND_INDEX_E;//指令索引号

typedef struct cmd_data {
    u8 current; // 当前值
    u8 max;     // 最大值
} s_cmd_data;

typedef struct __attribute__((aligned(4))) padv_data {
    u8 len;
    u8 head;
    u16 customer_id;
    u8 product_id;
    s_cmd_data cmd_data[COMMAND_INDEX_MAX + 1];
} s_padv_data;

/*function*/

int auracast_source_padv_data_init(void);
int auracast_source_padv_data_deinit(void);
void auracast_source_emitt_padv_data_update(void);

int auracast_sink_padv_data_init(void);
int auracast_sink_padv_data_deinit(void);
void auracast_sink_recv_padv_data_update(void *packet, uint16_t length);


//lock
void set_sink_volume_sync_lock(u8 lock);
u8 get_sink_volume_sync_lock(void);

#endif

