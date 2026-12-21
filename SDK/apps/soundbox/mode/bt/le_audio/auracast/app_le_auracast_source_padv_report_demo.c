/**
 * @file      app_le_auracast_source_data_report_demo.c
 * @brief     demo:auracast主机通过周期性广播PADV发射私有数据,从机接收到数据后解析并处理
 *             1.padv周期广播间隔120ms，数据同步有较长的延时，适合对时效性要求不高的场景
 *            2.lock 函数，当lock为1时，sink端接收到的音量同步数据不再做处理，按照需求自行控制锁的上锁和解锁，适合需要sink端临时不想被同步数据打扰的场景
 *
 * @date      2026-06-18
 * @version   V1.0.0
 *
 * @details
 * 1. 添加使用demo
 *
 */

#include "app_main.h"
#include "init.h"
#include "app_config.h"
#include "app_default_msg_handler.h"
#include "system/includes.h"
#include "sdk_config.h"
#include "audio_config.h"
#include "generic/typedef.h"
#include "app_task.h"
#include "scene_switch.h"
#include "app_le_auracast.h"
#include "app_le_auracast_source_padv_report_demo.h"

#if TCFG_LE_AUDIO_PADV_DATA_SYNC_EN

/*
    macro
*/
#define SINK_PADV_REPORT_DATA_OFFSET    46 //sink端接收数据地址偏移

#define SINK_VOLUME_SYNC_LOCK_ENABLE       1//音量同步锁，锁住后，sink接收到的音量同步数据不再做处理

/*
    variable
*/
static s_padv_data *sink_recv_padv_data = NULL;
static s_padv_data *source_emitt_padv_data = NULL;

/*********************************************************/
//source
int auracast_source_padv_data_init(void)
{
    if (!source_emitt_padv_data) {
        source_emitt_padv_data = zalloc(sizeof(s_padv_data));
        source_emitt_padv_data->len = sizeof(s_padv_data);
        source_emitt_padv_data->head = 0xff;
        source_emitt_padv_data->customer_id = CUSTOMER_ID_1;
        source_emitt_padv_data->product_id = PRODUCT_ID_0;
        return 0;
    }
    return -1;
}

int auracast_source_padv_data_deinit(void)
{
    if (source_emitt_padv_data) {
        free(source_emitt_padv_data);
        source_emitt_padv_data = NULL;
        return 0;
    }
    return -1;
}
/*********************************************************/
#if SINK_VOLUME_SYNC_LOCK_ENABLE

int sink_volume_sync_lock = 0;//音量同步锁，锁住后，sink接收到的音量同步数据不再做处理,按照需求自行控制锁的上锁和解锁

void set_sink_volume_sync_lock(u8 lock)
{
    sink_volume_sync_lock = lock;
}

u8 get_sink_volume_sync_lock(void)
{
    return sink_volume_sync_lock;
}
#else
u8 get_sink_volume_sync_lock(void)
{
    return 0;
}
#endif
/*********************************************************/
//在需要的地方调用该函数，或者使用sys_timer_add()周期调用
void auracast_source_emitt_padv_data_update(void)
{
    if (g_bt_hdl.work_mode != BT_MODE_AURACAST) {
        return ;
    }
#if TCFG_APP_BT_EN && (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SINK_EN | LE_AUDIO_AURACAST_SOURCE_EN))
    u8 auracast_role = get_auracast_role();

    if (auracast_role == APP_AURACAST_AS_SINK || !source_emitt_padv_data) {
        return;
    }

    //音量等级
    source_emitt_padv_data->cmd_data[COMMAND_INDEX_VOLUME_LEVEL].current = (u8)app_audio_get_volume(APP_AUDIO_STATE_MUSIC);
    source_emitt_padv_data->cmd_data[COMMAND_INDEX_VOLUME_LEVEL].max = (u8)app_audio_get_max_volume();

    //EQ模式
    source_emitt_padv_data->cmd_data[COMMAND_INDEX_EQ_MODE].current = (u8)get_current_scene();
    source_emitt_padv_data->cmd_data[COMMAND_INDEX_EQ_MODE].max = (u8)get_mode_scene_num();

    printf("update padv data: vol=%d, vol_max=%d\n", source_emitt_padv_data->cmd_data[COMMAND_INDEX_VOLUME_LEVEL].current, source_emitt_padv_data->cmd_data[COMMAND_INDEX_VOLUME_LEVEL].max);
    //update
    auracast_source_update_padv_data((u8 *)source_emitt_padv_data, sizeof(s_padv_data));
#endif
}

/*********************************************************/
//sink
int auracast_sink_padv_data_init(void)
{
    if (!sink_recv_padv_data) {
        sink_recv_padv_data = zalloc(sizeof(s_padv_data));
        return 0;
    }
    return -1;
}

int auracast_sink_padv_data_deinit(void)
{
    if (sink_recv_padv_data) {
        free(sink_recv_padv_data);
        sink_recv_padv_data = NULL;
        return 0;
    }
    return -1;
}

void auracast_sink_recv_padv_data_update(void *packet, uint16_t length)
{
    int private_data_size = sizeof(s_padv_data) + SINK_PADV_REPORT_DATA_OFFSET;
    if (length != private_data_size) {
        putchar('!');
        return;
    }

    if (!sink_recv_padv_data) {
        putchar('@');
        return;
    }

    memcpy(sink_recv_padv_data, (char *)packet + SINK_PADV_REPORT_DATA_OFFSET, sizeof(s_padv_data));

    //进行len、head、produce id、customer id 的验证,默认如果不匹配不做后续处理
    if ((sink_recv_padv_data->len + SINK_PADV_REPORT_DATA_OFFSET) != private_data_size || \
        sink_recv_padv_data->head != 0xff || \
        sink_recv_padv_data->customer_id != CUSTOMER_ID_1 || \
        sink_recv_padv_data->product_id != PRODUCT_ID_0 \
       ) {
        printf("recv padv data invalid,len:%d,head:0x%x,customer_id:0x%x,product_id:0x%x need len:%d\n", \
               sink_recv_padv_data->len, \
               sink_recv_padv_data->head, \
               sink_recv_padv_data->customer_id, \
               sink_recv_padv_data->product_id, \
               private_data_size);

        putchar('#');
        return;
    }

    int process = 1;
    /****************************************************************************** */
    //音量等级同步

    if (!get_sink_volume_sync_lock()) {
        int local_vol_level = app_audio_get_volume(APP_AUDIO_STATE_MUSIC);
        int local_vol_max = app_audio_get_max_volume();
        int remote_vol_level = sink_recv_padv_data->cmd_data[COMMAND_INDEX_VOLUME_LEVEL].current;
        int remote_vol_max = sink_recv_padv_data->cmd_data[COMMAND_INDEX_VOLUME_LEVEL].max;

        if (remote_vol_max != local_vol_max) {
            //音量最大等级不一致，不做处理
            putchar('$');
            process = 0;
        }

        if (local_vol_level != remote_vol_level && process) {
            printf("local_vol_level:%d,remote_vol_level:%d\n", local_vol_level, remote_vol_level);
            app_send_message(APP_MSG_VOLUME_SET, remote_vol_level);
        }
    }
    /****************************************************************************** */
    //EQ模式同步
    process = 1;
    int local_eq_scene = get_current_scene();
    // int local_eq_scene_num = get_mode_scene_num();
    int remote_eq_scene = sink_recv_padv_data->cmd_data[COMMAND_INDEX_EQ_MODE].current;
    /* int remote_eq_scene_num = sink_recv_padv_data->cmd_data[COMMAND_INDEX_EQ_MODE].max; */

    // if(remote_eq_scene_num != local_eq_scene_num) {
    //     //EQ模式场景个数不一致，不做处理
    //     putchar('%');
    //     process = 0;
    // }

    if (local_eq_scene != remote_eq_scene && process) {
        printf("local_eq_scene:%d,remote_eq_scene:%d\n", local_eq_scene, remote_eq_scene);
        app_send_message(APP_MSG_EQ_MODE_SET, remote_eq_scene);
    }

}

static int local_auracast_app_msg_handler(int *msg)
{
    switch (msg[0]) {
    case APP_MSG_VOL_CHANGED:
#if TCFG_LE_AUDIO_PADV_DATA_SYNC_EN
        auracast_source_emitt_padv_data_update();
#endif
        break;
    default:
        break;
    }
    return 0;
}

APP_MSG_HANDLER(local_tws_app_msg) = {
    .owner      = 0xff,
    .from       = MSG_FROM_APP,
    .handler    = local_auracast_app_msg_handler,
};



#endif
