

#ifndef _3TH_PROTOCOL_EVENT_H
#define _3TH_PROTOCOL_EVENT_H

//该文件只定义库里面和库外面都需要用得的第三方APP协议的消息和状态
#include<string.h>
#include <stdint.h>
#include "typedef.h"

#define DEMO_HANDLER_ID   0x300     /*作为一个使用的例子，同时也可作为客户自己添加协议的ID*/
#define GMA_HANDLER_ID    0x400     /*阿里天猫协议接口ID*/
#define MMA_HANDLER_ID    0x500     /*小米MMA协议接口ID*/
#define DMA_HANDLER_ID    0x600     /*百度DMA协议接口ID*/
#define TME_HANDLER_ID    0x700     /*腾讯酷狗TME协议接口ID*/
#define AMA_HANDLER_ID    0x800     /*亚马逊的AMA协议接口ID*/
#define REALME_HANDLER_ID 0x900     /*oppo真我的协议接口ID*/
#define GFPS_HANDLER_ID   0xA00     /*谷歌快对的协议接口ID*/
//app protocol公共消息
enum {
    APP_PROTOCOL_COMMON_NOTICE = 0x00,
    APP_PROTOCOL_CONNECTING = 0x01,       /*保留，暂未使用*/
    APP_PROTOCOL_CONNECTED_BLE = 0x02,    /*APP通过BLE连接成功状态更新*/
    APP_PROTOCOL_CONNECTED_SPP = 0x03,    /*APP通过SPP连接成功状态更新*/
    APP_PROTOCOL_DISCONNECT = 0x04,       /*APP连接断开状态更新*/
    APP_PROTOCOL_AUTH_PASS = 0x05,        /*连接认证通过标识更新*/
    APP_PROTOCOL_SPEECH_ENCODER_TYPE = 0x06,
    APP_PROTOCOL_SPEECH_START = 0x07,     /*语音识别功能启动状态*/
    APP_PROTOCOL_SPEECH_STOP = 0x08,      /*语音识别功能停止状态*/
    APP_PROTOCOL_SET_VOLUME = 0x09,       /*app配置音量*/
    APP_PROTOCOL_GET_VOLUME = 0x0A,       /*app读取音量*/
    APP_PROTOCOL_GET_AUX_STATUS = 0x0B,   /*保留，暂未使用*/
    APP_PROTOCOL_LIB_TWS_DATA_SYNC = 0x0C,  /*需要更新给另一端tws数据*/
    APP_PROTOCOL_GET_TWS_CHANNEL = 0x0D,   /*库里面获取是左声道还是右声道*/
    APP_PROTOCOL_COMMON_NOTICE_END  = 0x14F,
    //OTA消息
    APP_PROTOCOL_OTA_COMMON_NOTICE = 0x150,
    APP_PROTOCOL_OTA_CHECK = 0x151,
    APP_PROTOCOL_OTA_GET_APP_VERSION = 0x152,
    APP_PROTOCOL_OTA_CHECK_CRC = 0x153,
    APP_PROTOCOL_OTA_BEGIN = 0x154,
    APP_PROTOCOL_OTA_TRANS_DATA = 0x155,
    APP_PROTOCOL_OTA_PERCENT = 0x156,
    APP_PROTOCOL_OTA_END = 0x157,
    APP_PROTOCOL_OTA_SUCCESS = 0x158,
    APP_PROTOCOL_OTA_FAIL = 0x159,
    APP_PROTOCOL_OTA_CANCLE = 0x15A,
    APP_PROTOCOL_OTA_REBOOT = 0x15B,
    APP_PROTOCOL_OTA_COMMON_NOTICE_END = 0x1FF,
};
//GMA私有消息
enum {
    APP_PROTOCOL_GMA_NOTICE_BEGIN           = GMA_HANDLER_ID,
    APP_PROTOCOL_GMA_FMTX_SETFRE = GMA_HANDLER_ID + 1,       /*样机支持FM功能的APP配置fm参数*/
    APP_PROTOCOL_GMA_FMTX_GETFRE = GMA_HANDLER_ID + 2,       /*app获取当前的fm配置参数*/
    APP_PROTOCOL_GMA_NOTICE_END             = GMA_HANDLER_ID + 0xFF,
};
//MMA私有消息
enum {
    APP_PROTOCOL_MMA_NOTICE                 = MMA_HANDLER_ID,
    APP_PROTOCOL_MMA_SAVE_INFO = MMA_HANDLER_ID + 1,           //库里面不直接访问VM接口，有些信息保存外面做
    APP_PROTOCOL_MMA_READ_INFO = MMA_HANDLER_ID + 2,
    APP_PROTOCOL_MMA_SAVE_ADV_COUNTER = MMA_HANDLER_ID + 3,
    APP_PROTOCOL_MMA_READ_ADV_COUNTER = MMA_HANDLER_ID + 4,
    APP_PROTOCOL_MMA_MANUFACTURER_DATA = MMA_HANDLER_ID + 5,         //小米广播包的数据，
    APP_PROTOCOL_MMA_FD2D_SERVICE_DATA = MMA_HANDLER_ID + 6,            //小米广播包的数据，
    APP_PROTOCOL_MMA_SAVE_ACCOUNT_KEY = MMA_HANDLER_ID + 7,
    APP_PROTOCOL_MMA_READ_ACCOUNT_KEY = MMA_HANDLER_ID + 8,
    APP_PROTOCOL_MMA_NOTICE_END             = MMA_HANDLER_ID + 0xFF,
};

//DMA私有消息
enum {
    APP_PROTOCOL_DMA_NOTICE                 = DMA_HANDLER_ID,
    APP_PROTOCOL_DMA_SAVE_RAND = DMA_HANDLER_ID + 1,          //库里面不直接访问VM接口，有些信息保存外面做
    APP_PROTOCOL_DMA_READ_RAND = DMA_HANDLER_ID + 2,
    APP_PROTOCOL_DMA_TWS_SNED_RAND = DMA_HANDLER_ID + 3,
    APP_PROTOCOL_DMA_TTS_TYPE = DMA_HANDLER_ID + 4,
    APP_PROTOCOL_DMA_SAVE_OTA_INFO = DMA_HANDLER_ID + 5,          //库里面不直接访问VM接口，有些信息保存外面做
    APP_PROTOCOL_DMA_READ_OTA_INFO = DMA_HANDLER_ID + 6,
    APP_PROTOCOL_DMA_NOTICE_END             = DMA_HANDLER_ID + 0xFF,
};

//REALME私有消息
enum {
    APP_PROTOCOL_REALME_FEATURE_SWITCH                     =   REALME_HANDLER_ID,   // 0x0
    APP_PROTOCOL_REALME_FIND_MODE_SET = REALME_HANDLER_ID + 1,
    APP_PROTOCOL_REALME_KEY_FUNC_SET = REALME_HANDLER_ID + 2,
    APP_PROTOCOL_REALME_FREE_MUSIC_SET = REALME_HANDLER_ID + 3,
    APP_PROTOCOL_REALME_NOISE_INFO = REALME_HANDLER_ID + 4,
    APP_PROTOCOL_REALME_COMPACTNESS_DETECT = REALME_HANDLER_ID + 5,                                         // 0x5
    APP_PROTOCOL_REALME_EQ_SET = REALME_HANDLER_ID + 6,
    APP_PROTOCOL_REALME_HIGH_VOL_GAIN_SET = REALME_HANDLER_ID + 7,
    APP_PROTOCOL_REALME_RELATE_DEVICE_INFO = REALME_HANDLER_ID + 8,
    APP_PROTOCOL_REALME_UTC_TIME_SYNC = REALME_HANDLER_ID + 9,
    APP_PROTOCOL_REALME_POWER_OFF_TIME_SET = REALME_HANDLER_ID + 10,                                         // 0xA
    APP_PROTOCOL_REALME_MULTI_CONN_INFO = REALME_HANDLER_ID + 11,
    APP_PROTOCOL_REALME_BASS_ENGINE_VALUE_SET = REALME_HANDLER_ID + 12,
    APP_PROTOCOL_REALME_RESTORE_FACTORY = REALME_HANDLER_ID + 13,
    APP_PROTOCOL_REALME_UPGRADE_OFFSET_SAVE = REALME_HANDLER_ID + 14,
    APP_PROTOCOL_REALME_UPGRADE_OFFSET_READ = REALME_HANDLER_ID + 15,
    APP_PROTOCOL_REALME_UPGRADE_OFFSET_CLEAR = REALME_HANDLER_ID + 16,                                       // 0x10
    APP_PROTOCOL_REALME_UPGRADE_FIRMWARE_ID = REALME_HANDLER_ID + 17,
    APP_PROTOCOL_REALME_UPGRADE_START = REALME_HANDLER_ID + 18,
    APP_PROTOCOL_REALME_UPGRADE_END = REALME_HANDLER_ID + 19,
    APP_PROTOCOL_REALME_UPGRADE_REBOOT = REALME_HANDLER_ID + 20,
    APP_PROTOCOL_REALME_UPGRADE_SYNC = REALME_HANDLER_ID + 21,                                               // 0x15
    APP_PROTOCOL_REALME_UPGRADE_ABORT = REALME_HANDLER_ID + 22,
    APP_PROTOCOL_REALME_DEBUG_START = REALME_HANDLER_ID + 23,
    APP_PROTOCOL_REALME_DEBUG_GET = REALME_HANDLER_ID + 24,
    APP_PROTOCOL_REALME_DEBUG_STOP = REALME_HANDLER_ID + 25,
    APP_PROTOCOL_REALME_DEBUG_DIAGNOSTIC = REALME_HANDLER_ID + 26,                                           // 0x1A
    APP_PROTOCOL_REALME_DEBUG_SET_PARAM = REALME_HANDLER_ID + 27,
    APP_PROTOCOL_REALME_TWS_SYNC_SEND = REALME_HANDLER_ID + 28,
};

#define REALME_MAX_KEY_NUM  10

struct __realme_special_id {
    char product_id[4];
    char *protocol_version;
    uint8_t protocol_version_len;
    char *version;
    uint8_t version_len;
};
struct __realme_key_func {
    uint8_t key_info[REALME_MAX_KEY_NUM][4];
    uint8_t key_num;
};

struct __realme_nofity_flag {
    bool battery_notify_flag;
    bool earbuds_notify_flag;
    bool noise_notify_flag;
    bool compactness_notify_flag;
    bool game_mode_notify_flag;
    bool multi_conn_notify_flag;
    bool user_ui_notify_flag;
    bool conn_dev_notify_flag;
    bool exception_info_notify_flag;
    bool buried_point_notify_flag;
    bool vol_gain_notify_flag;
};


#define REALME_FEATURE_MAX_NUM      (40)

struct __realme_info {
    // vm
    uint8_t feature_state[REALME_FEATURE_MAX_NUM];
    uint8_t auto_power_off_time;

    uint8_t eq_id;
    uint8_t high_vol_gain_level;
    uint8_t noise_info[2];  //
    char    min_bass_engine;
    char    max_bass_engine;
    char    cur_bass_engine;

    struct __realme_key_func key_func;
    struct __realme_nofity_flag notify_flag;

    // const
    // uint32_t realme_capabilities;
    // uint16_t vid;
    // uint8_t realme_color_id;
    // uint8_t device_id_type; // 0:非 TWS 设备  1:TWS 设备
    // struct __realme_special_id special_id;


    // update
    // uint8_t left_ear_status;
    // uint8_t right_ear_status;
    // uint8_t box_status;
    // uint8_t left_ear_compactness;
    // uint8_t right_ear_compactness;
    // uint8_t left_ear_vol;
    // uint8_t right_ear_vol;
    // uint8_t audio_code;
    // uint32_t time_stamp;
};



// GFPS私有消息
enum {
    APP_PROTOCOL_GFPS_RING_STOP_ALL                     =   GFPS_HANDLER_ID,
    APP_PROTOCOL_GFPS_RING_RIGHT = GFPS_HANDLER_ID + 1,
    APP_PROTOCOL_GFPS_RING_LEFT = GFPS_HANDLER_ID + 2,
    APP_PROTOCOL_GFPS_RING_ALL = GFPS_HANDLER_ID + 3,
    APP_PROTOCOL_GFPS_HEARABLE_CONTROLS = GFPS_HANDLER_ID + 4,
};

//APP_PROTOCOL获取电量的类型
#define APP_PROTOCOL_BAT_T_CHARGE_FLAG   0
#define APP_PROTOCOL_BAT_T_MAIN          1
#define APP_PROTOCOL_BAT_T_BOX           2
#define APP_PROTOCOL_BAT_T_TWS_LEFT      3
#define APP_PROTOCOL_BAT_T_TWS_RIGHT     4
#define APP_PROTOCOL_BAT_T_TWS_SIBLING   5
#define APP_PROTOCOL_BAT_T_LOW_POWER     6
#define APP_PROTOCOL_BAT_T_MAX           8

typedef struct _ota_frame_info_t {
    u16 max_pkt_len;
    u16 frame_crc;
    u32 frame_size;
} ota_frame_info;

//*****//
typedef enum {
    USER_NOTIFY_STATE_CONNECTED = 0x00,         /**< 手机APP与设备建立连接 */
    USER_NOTIFY_STATE_DISCONNECTED = 0x01,          /**< 手机APP与设备的连接断开 */
    USER_NOTIFY_STATE_MOBILE_CONNECTED = 0x02,      /**< 手机与设备建立BT连接（A2DP、HFP、AVRCP） */
    USER_NOTIFY_STATE_MOBILE_DISCONNECTED = 0x03,   /**< 手机与设备BT连接（A2DP、HFP、AVRCP）断开 */
    USER_NOTIFY_STATE_SEND_PREPARE_DONE = 0x04,     /**< 设备端进入可向手机发送数据的状态 */
    USER_NOTIFY_STATE_TWS_CONNECT = 0x05,           /**< TWS类设备两端连接成功 */
    USER_NOTIFY_STATE_TWS_DISCONNECT = 0x06,        /**< TWS类设备两端断开连接 */
    USER_NOTIFY_STATE_BOX_OPEN = 0x07,              /**< 盒仓开启 */
    USER_NOTIFY_STATE_BOX_CLOSE = 0x08,             /**< 盒仓关闭 */
    USER_NOTIFY_STATE_ROLE_SWITCH_START = 0x09,     /**< TWS类设备开始进入主从切换流程 */
    USER_NOTIFY_STATE_ROLE_SWITCH_FINISH = 0x0A,    /**< TWS类设备主从切换完成 */
    USER_NOTIFY_STATE_ROLE_SWITCH_REQUEST = 0x0B,   /**< TWS类设备向APP发起主从切换请求 */
    USER_NOTIFY_STATE_DOUBLE_CLICK = 0x0C,          /**< 设备双击按键 */
    USER_NOTIFY_STATE_KEYWORD_DETECTED = 0x0D,      /**< 设备语音唤醒 */
    USER_NOTIFY_STATE_BATTERY_LEVEL_UPDATE = 0x0E,  /**< 通知耳机电量更新 */
    USER_NOTIFY_STATE_ONE_CLICK = 0x0F,             /**< 设备单击按键 */
} USER_NOTIFY_STATE;

typedef enum {
    /*尽量返回简单的1或者0*/
    CHECK_STATUS_TWS_MASTER = 0x00,
    CHECK_STATUS_TWS_SLAVE = 0x01,
    CHECK_STATUS_TWS_PAIR_STA = 0x02, /*1是tws已经配对了，0是未配对*/
    CHECK_STATUS_TWS_SIDE = 0x03,     /*0是单耳，1是左耳，2是右耳*/
    CHECK_STATUS_TWS_REV = 0x04,
    CHECK_STATUS_TWS_REV1 = 0x05,
} CHECK_STATUS;
#endif
