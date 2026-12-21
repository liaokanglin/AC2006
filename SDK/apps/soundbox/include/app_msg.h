#ifndef APP_MSG_H
#define APP_MSG_H


#include "os/os_api.h"

enum {
    MSG_FROM_KEY =  Q_MSG + 1,

    MSG_FROM_TWS,
    MSG_FROM_BT_STACK,
    MSG_FROM_BT_HCI,

    MSG_FROM_EARTCH,

    MSG_FROM_BATTERY,
    MSG_FROM_CHARGE_STORE,
    MSG_FROM_TESTBOX,
    MSG_FROM_ANCBOX,

    MSG_FROM_PWM_LED,
    MSG_FROM_TONE,

    MSG_FROM_APP,

    MSG_FROM_AUDIO,

    MSG_FROM_CI_UART,
    MSG_FROM_CDC,
    MSG_FROM_CDC_DATA,
    MSG_FROM_CFGTOOL_TWS_SYNC,

    MSG_FROM_DEVICE,

    MSG_FROM_RCSP,
    MSG_FROM_RCSP_BT,
    MSG_FROM_TWS_UPDATE_NEW,

    MSG_FROM_LOCAL_TWS,

    MSG_FROM_BIG,
    MSG_FROM_CIG,
    MSG_FROM_AURACAST,

    MSG_FROM_JLDTP,
    MSG_FROM_RTC,
    MSG_FROM_NET_BT,
};


struct app_msg_handler {
    int owner;
    int from;
    int (*handler)(int *msg);
};


#define APP_MSG_PROB_HANDLER(msg_handler) \
    const struct app_msg_handler msg_handler sec(.app_msg_prob_handler)

extern const struct app_msg_handler app_msg_prob_handler_begin[];
extern const struct app_msg_handler app_msg_prob_handler_end[];

#define for_each_app_msg_prob_handler(p) \
    for (p = app_msg_prob_handler_begin; p < app_msg_prob_handler_end; p++)


#define APP_MSG_HANDLER(msg_handler) \
    const struct app_msg_handler msg_handler sec(.app_msg_handler)

extern const struct app_msg_handler app_msg_handler_begin[];
extern const struct app_msg_handler app_msg_handler_end[];

#define for_each_app_msg_handler(p) \
    for (p = app_msg_handler_begin; p < app_msg_handler_end; p++)



#define APP_KEY_MSG_FROM_TWS    1
#define APP_KEY_MSG_FROM_CIS    2

#define APP_MSG_KEY    0x010000

#define APP_MSG_FROM_KEY(msg)   (msg & APP_MSG_KEY)

#define APP_MSG_KEY_VALUE(msg)  ((msg >> 8) & 0xff)

#define APP_MSG_KEY_ACTION(msg)  (msg & 0xff)


#define APP_KEY_MSG_REMAP(key_value, key_action) \
            (APP_MSG_KEY | (key_value << 8) | key_action)

enum {
    APP_MSG_NULL = 0, /* 0 */
    APP_MSG_KEY_POWER_ON, /* 1 */
    APP_MSG_KEY_POWER_ON_HOLD, /* 2 */
    APP_MSG_KEY_POWER_OFF, /* 3 */
    APP_MSG_KEY_POWER_OFF_HOLD, /* 4 */
    APP_MSG_KEY_POWER_OFF_RELEASE, /* 5 */
    APP_MSG_KEY_POWER_OFF_INSTANTLY, /* 6 */

    APP_MSG_WRITE_RESFILE_START, /* 7 */
    APP_MSG_WRITE_RESFILE_STOP, /* 8 */

    APP_MSG_MUSIC_PP, /* 9 */
    APP_MSG_MUSIC_PREV, /* 10 */
    APP_MSG_MUSIC_NEXT, /* 11 */
    APP_MSG_MUSIC_CHANGE_DEV, /* 12 */
    APP_MSG_MUSIC_AUTO_NEXT_DEV, /* 13 */
    APP_MSG_MUSIC_PLAYE_NEXT_FOLDER, /* 14 */
    APP_MSG_MUSIC_PLAYE_PREV_FOLDER, /* 15 */
    APP_MSG_MUSIC_PLAY_FIRST, /* 16 */
    APP_MSG_MUSIC_PLAY_REC_FOLDER_SWITCH,		//播放录音文件 /* 17 */
    APP_MSG_MUSIC_DELETE_CUR_FILE,				//删除当前文件 /* 18 */
    APP_MSG_MUSIC_MOUNT_PLAY_START, /* 19 */
    APP_MSG_MUSIC_PLAY_SUCCESS, /* 20 */
    APP_MSG_MUSIC_PLAY_START, /* 21 */
    APP_MSG_MUSIC_PLAY_START_BY_SCLUST, /* 22 */
    APP_MSG_MUSIC_PLAY_START_BY_DEV, /* 23 */
    APP_MSG_MUSIC_FR, /* 24 */
    APP_MSG_MUSIC_FF, /* 25 */
    APP_MSG_MUSIC_DEC_ERR, /* 26 */
    APP_MSG_MUSIC_PLAYER_END, /* 27 */
    APP_MSG_MUSIC_CHANGE_REPEAT, /* 28 */
    APP_MSG_MUSIC_SPEED_UP, /* 29 */
    APP_MSG_MUSIC_SPEED_DOWN, /* 30 */
    APP_MSG_MUSIC_PLAYER_AB_REPEAT_SWITCH, /* 31 */
    APP_MSG_MUSIC_MUTE, /* 32 */
    APP_MSG_MUSIC_CHANGE_EQ, /* 33 */
    APP_MSG_MUSIC_PLAY_BY_NUM, /* 34 */
    APP_MSG_MUSIC_PLAY_START_AT_DEST_TIME, /* 35 */
    APP_MSG_CALL_ANSWER,						// 接听电话 /* 36 */
    APP_MSG_CALL_HANGUP, /* 37 */
    APP_MSG_CALL_LAST_NO, /* 38 */
    APP_MSG_CALL_THREE_WAY_ANSWER1, /* 39 */
    APP_MSG_CALL_THREE_WAY_ANSWER2, /* 40 */
    APP_MSG_CALL_SWITCH, /* 41 */
    APP_MSG_HID_CONTROL, /* 42 */
    APP_MSG_OPEN_SIRI, /* 43 */
    APP_MSG_VOL_UP, /* 44 */
    APP_MSG_VOL_DOWN, /* 45 */
    APP_MSG_MAX_VOL, /* 46 */
    APP_MSG_MIN_VOL, /* 47 */
    APP_MSG_LOW_LANTECY, /* 48 */
    APP_MSG_ALL_PHONE_CARD, /* 49 */
    APP_MSG_ADD_LINEIN_STREAM,		//叠加linein数据流 /* 50 */
    APP_MSG_POWER_KEY_LONG, /* 51 */
    APP_MSG_POWER_KEY_HOLD, /* 52 */
    APP_MSG_SYS_MUTE, /* 53 */
    APP_MSG_CEC_MUTE, /* 54 */
    APP_MSG_CEC_VOL_UP, /* 55 */
    APP_MSG_CEC_VOL_DOWN, /* 56 */
    APP_MSG_PITCH_UP, /* 57 */
    APP_MSG_PITCH_DOWN, /* 58 */

    APP_MSG_SYS_TIMER, /* 59 */

    APP_MSG_POWER_ON, /* 60 */
    APP_MSG_POWER_OFF, /* 61 */
    APP_MSG_GOTO_MODE, /* 62 */
    APP_MSG_GOTO_NEXT_MODE, /* 63 */
    APP_MSG_ENTER_MODE, /* 64 */
    APP_MSG_EXIT_MODE, /* 65 */

    APP_MSG_BT_GET_CONNECT_ADDR, /* 66 */
    APP_MSG_BT_OPEN_PAGE_SCAN, /* 67 */
    APP_MSG_BT_CLOSE_PAGE_SCAN, /* 68 */
    APP_MSG_BT_ENTER_SNIFF, /* 69 */
    APP_MSG_BT_EXIT_SNIFF, /* 70 */
    APP_MSG_BT_A2DP_PAUSE, /* 71 */
    APP_MSG_BT_A2DP_PLAY, /* 72 */
    APP_MSG_BT_A2DP_START, /* 73 */
    APP_MSG_BT_PAGE_DEVICE, /* 74 */
    APP_MSG_BT_IN_PAIRING_MODE, /* 75 */

    APP_MSG_TWS_PAIRED, /* 76 */
    APP_MSG_TWS_UNPAIRED, /* 77 */
    APP_MSG_TWS_PAIR_SUSS, /* 78 */
    APP_MSG_TWS_CONNECTED, /* 79 */
    APP_MSG_TWS_WAIT_PAIR,                      // 等待配对 /* 80 */
    APP_MSG_TWS_START_PAIR,                     // 手动发起配对 /* 81 */
    APP_MSG_TWS_START_CONN,                     // 开始回连TWS /* 82 */
    APP_MSG_TWS_REMOVE_PAIR,                    // 取消配对 /* 83 */
    APP_MSG_TWS_START_REMOVE_PAIR,              // 如果没有配对则发起配对，如果配对了则取消配对 /* 84 */
    APP_MSG_TWS_WAIT_CONN,                      // 等待TWS连接 /* 85 */
    APP_MSG_TWS_START_PAIR_AND_CONN_PROCESS,    // 执行配对和连接的默认流程 /* 86 */
    APP_MSG_TWS_POWERON_PAIR_TIMEOUT,           // TWS开机配对超时 /* 87 */
    APP_MSG_TWS_POWERON_CONN_TIMEOUT,           // TWS开机回连超时 /* 88 */
    APP_MSG_TWS_START_PAIR_TIMEOUT, /* 89 */
    APP_MSG_TWS_START_CONN_TIMEOUT, /* 90 */

    APP_MSG_FM_SCAN_ALL, /* 91 */
    APP_MSG_FM_SCAN_ALL_DOWN, /* 92 */
    APP_MSG_FM_SCAN_ALL_UP, /* 93 */
    APP_MSG_FM_SCAN_DOWN, /* 94 */
    APP_MSG_FM_SCAN_UP, /* 95 */
    APP_MSG_FM_PREV_STATION, /* 96 */
    APP_MSG_FM_NEXT_STATION, /* 97 */
    APP_MSG_FM_PREV_FREQ, /* 98 */
    APP_MSG_FM_NEXT_FREQ, /* 99 */

    APP_MSG_FM_START, /* 100 */
    APP_MSG_LINEIN_START, /* 101 */
    APP_MSG_SURROUND_SOUND_START, /* 102 */
    APP_MSG_IIS_START, /* 103 */
    APP_MSG_SPDIF_START, /* 104 */
    APP_MSG_SPDIF_SWITCH_SOURCE, /* 105 */
    APP_MSG_SPDIF_STREAM_RUN, /* 106 */
    APP_MSG_SPDIF_SET_SOURCE, /* 107 */
    APP_MSG_SPDIF_SOURCE_UPDATE, /* 108 */
    APP_MSG_SPDIF_STATUS_UPDATE, /* 109 */
    APP_MSG_RTC_UP, /* 110 */
    APP_MSG_RTC_DOWN, /* 111 */
    APP_MSG_RTC_SW, /* 112 */
    APP_MSG_RTC_SW_POS, /* 113 */

    APP_MSG_REC_PP, /* 114 */
    APP_MSG_REC_PAUSE,				//暂停录音 /* 115 */
    APP_MSG_REC_DEL_CUR_FILE,		//删除当前录音文件 /* 116 */
    APP_MSG_ENC_START, /* 117 */
    APP_MSG_REVERB_OPNE, /* 118 */
    APP_MSG_MIC_VOL_UP, /* 119 */
    APP_MSG_MIC_VOL_DOWN, /* 120 */
    APP_MSG_MIC_BASS_UP, /* 121 */
    APP_MSG_MIC_BASS_DOWN, /* 122 */
    APP_MSG_MIC_TREBLE_UP, /* 123 */
    APP_MSG_MIC_TREBLE_DOWN, /* 124 */

    APP_MSG_LE_AUDIO_MIX_MIC_ON_OFF, /* 125 */

    APP_MSG_CHANGE_MODE, /* 126 */
    APP_MSG_SWITCH_SOUND_EFFECT, /* 127 */
    APP_MSG_MIC_EFFECT_ON_OFF, /* 128 */
    APP_MSG_SWITCH_MIC_EFFECT, /* 129 */
    APP_MSG_VOCAL_REMOVE, /* 130 */
    //IR_NUM中间不允许插入msg
    APP_MSG_IR_NUM0, /* 131 */
    APP_MSG_IR_NUM1, /* 132 */
    APP_MSG_IR_NUM2, /* 133 */
    APP_MSG_IR_NUM3, /* 134 */
    APP_MSG_IR_NUM4, /* 135 */
    APP_MSG_IR_NUM5, /* 136 */
    APP_MSG_IR_NUM6, /* 137 */
    APP_MSG_IR_NUM7, /* 138 */
    APP_MSG_IR_NUM8, /* 139 */
    APP_MSG_IR_NUM9, /* 140 */
    //IR_NUM中间不允许插入msg

    APP_MSG_VOL_CHANGED, /* 141 */
    APP_MSG_MUSIC_FILE_NUM_CHANGED, /* 142 */
    APP_MSG_REPEAT_MODE_CHANGED, /* 143 */
    APP_MSG_FM_INIT_OK, /* 144 */
    APP_MSG_FM_REFLASH, /* 145 */
    APP_MSG_FM_STATION, /* 146 */
    APP_MSG_MUSIC_PLAY_STATUS, /* 147 */
    APP_MSG_LINEIN_PLAY_STATUS, /* 148 */
    APP_MSG_INPUT_FILE_NUM, /* 149 */
    APP_MSG_RTC_SET, /* 150 */
    APP_MSG_EQ_CHANGED, /* 151 */
    APP_MSG_MUTE_CHANGED, /* 152 */

    APP_MSG_LCD_OK, /* 153 */
    APP_MSG_LCD_MENU, /* 154 */
    APP_MSG_LCD_UP, /* 155 */
    APP_MSG_LCD_DOWN, /* 156 */
    APP_MSG_LCD_VOL_INC, /* 157 */
    APP_MSG_LCD_VOL_DEC, /* 158 */
    APP_MSG_LCD_MODE, /* 159 */
    APP_MSG_LCD_POWER, /* 160 */
    APP_MSG_LCD_POWER_START, /* 161 */

    APP_MSG_SMART_VOICE_EVENT, /* 162 */

    APP_MSG_TWS_OPEN_LOCAL_DEC, /* 163 */
    APP_MSG_TWS_CLOSE_LOCAL_DEC, /* 164 */

    APP_MSG_LE_BROADCAST_SW, /* 165 */
    APP_MSG_LE_CONNECTED_SW, /* 166 */
    APP_MSG_LE_AUDIO_SW_CONNECT_DEIVCE, /* 167 */
    APP_MSG_LE_AUDIO_ENTER_PAIR, /* 168 */
    APP_MSG_LE_AUDIO_EXIT_PAIR, /* 169 */
    APP_MSG_PC_START, /* 170 */

    APP_MSG_PC_AUDIO_PLAY_OPEN, /* 171 */
    APP_MSG_PC_AUDIO_PLAY_CLOSE, /* 172 */
    APP_MSG_PC_AUDIO_MIC_OPEN, /* 173 */
    APP_MSG_PC_AUDIO_MIC_CLOSE, /* 174 */

    APP_MSG_BT_EMITTER_SW, /* 175 */
    APP_MSG_BT_EMITTER_SEARCH_EN, /* 176 */

    APP_MSG_BT_EMITTER_CALL, /* 177 */
    APP_MSG_BT_EMITTER_HANGUP, /* 178 */
    APP_MSG_BT_WORK_MODE_CHANGE, /* 179 */

    APP_MSG_SW_WIRED_MIC_OR_WIRELESS_MIC, /* 180 */
    APP_MSG_WIRELESS_MIC_OPEN, /* 181 */
    APP_MSG_WIRELESS_MIC_CLOSE, /* 182 */
    APP_MSG_WIRELESS_MIC0_VOL_UP, /* 183 */
    APP_MSG_WIRELESS_MIC0_VOL_DOWN, /* 184 */
    APP_MSG_WIRELESS_MIC1_VOL_UP, /* 185 */
    APP_MSG_WIRELESS_MIC1_VOL_DOWN, /* 186 */

    APP_MSG_MIC_START, /* 187 */

    APP_MSG_WIRED_MIC_OFFLINE, /* 188 */
    APP_MSG_WIRED_MIC_ONLINE, /* 189 */

    APP_MSG_LOUDSPEAKER_OPEN, /* 190 */
    APP_MSG_LOUDSPEAKER_CLOSE, /* 191 */
    APP_MSG_LOUDSPEAKER_SOURCE_SWITCH, /* 192 */

    APP_MSG_DSP_OPEN, /* 193 */
    APP_MSG_DSP_CLOSE, /* 194 */

    APP_MSG_VM_FLUSH_FLASH, /* 195 */

    APP_MSG_BT_EMITTER_PLAY, /* 196 */
    APP_MSG_BT_EMITTER_PAUSE, /* 197 */

    APP_MSG_FINDMY_ENABLE, /* 198 */
    APP_MSG_FINDMY_DISABLE, /* 199 */

    APP_MSG_PLATE_REVERB_PARAM_SWITCH, /* 200 */
    APP_MSG_PLATE_REVERB_BYPASS, /* 201 */
    APP_MSG_LLNS_DNS_PARAM_SWITCH, /* 202 */
    APP_MSG_LLNS_DNS_BYPASS, /* 203 */

    APP_MSG_LE_AURACAST_SINK_RESCAN,		//auracast sink 重新扫描 /* 204 */
    APP_MSG_CHANGE_AURACAST_DONGLE_MODE, /* 205 */

    //非rcsp触发
    APP_MSG_LEA_RX_ADD_SOURCE, /* 206 */
    APP_MSG_LEA_RX_DEL_SOURCE, /* 207 */
    APP_MSG_LEA_RX_SCAN_OPEN, /* 208 */
    APP_MSG_LEA_RX_SCAN_CLOSE, /* 209 */

    //rcsp触发则需要response
    APP_MSG_LEA_RX_ADD_SOURCE_RCSP, /* 210 */
    APP_MSG_LEA_RX_DEL_SOURCE_RCSP, /* 211 */
    APP_MSG_LEA_RX_SCAN_OPEN_RCSP, /* 212 */
    APP_MSG_LEA_RX_SCAN_CLOSE_RCSP, /* 213 */

    APP_MSG_FM_EMITTER_FREQ_DOWN,/* 214 */
    APP_MSG_FM_EMITTER_FREQ_UP,   /* 215 */

    APP_MSG_START_INTELLIGENT_TALK, /* 216*/

    APP_MSG_VOLUME_SET, /* 217 */
    APP_MSG_EQ_MODE_SET, /* 218 */

    APP_MSG_AI_VOCAL_REMOVER_BYPASS, /* 219 */
    APP_MSG_AI_VOCAL_REMOVER_RATIO_UP, /* 220 */
    APP_MSG_AI_VOCAL_REMOVER_RATIO_DOWN, /* 221 */

    APP_MSG_TRIM_INFO_PROCESS, /*222*/
};


struct key_remap_table {
    u8 key_value;
    const int *remap_table;
    int (*remap_func)(int *event);
};

void app_send_message(int msg, int arg);

void app_send_message2(int _msg, int arg1, int arg2);

void app_send_message_from(int from, int argc, int *msg);

int app_key_event_remap(const struct key_remap_table *table, int *_event);

int app_get_message(int *msg, int max_num, const struct key_remap_table *key_table);


#endif

