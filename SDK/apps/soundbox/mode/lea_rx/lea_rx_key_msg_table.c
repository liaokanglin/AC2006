#include "app_main.h"   /* 包含 enum app_mode_t、APP_MSG_* 等 */
#include "key_driver.h"
#include "app_main.h"
#include "init.h"
//短按                        //长按                  //hold                       i
//长按抬起                   //双击                       //三击

const int key_lea_rx__ad_num0_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_CHANGE_MODE,    APP_MSG_KEY_POWER_OFF,  APP_MSG_KEY_POWER_OFF_HOLD,
    APP_MSG_KEY_POWER_OFF_RELEASE,  APP_MSG_CHANGE_MODE, APP_MSG_VOCAL_REMOVE,
};
const int key_lea_rx__ad_num1_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_MUSIC_PP,       APP_MSG_CALL_HANGUP,    APP_MSG_NULL,
    APP_MSG_NULL,                APP_MSG_CALL_LAST_NO,          APP_MSG_TWS_START_REMOVE_PAIR,
};
const int key_lea_rx__ad_num2_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_MUSIC_NEXT,     APP_MSG_VOL_UP,         APP_MSG_VOL_UP,
    APP_MSG_NULL,                APP_MSG_OPEN_SIRI,          APP_MSG_CALL_SWITCH,
};
const int key_lea_rx__ad_num3_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_MUSIC_PREV,     APP_MSG_VOL_DOWN,       APP_MSG_VOL_DOWN,
    APP_MSG_NULL,           APP_MSG_CALL_THREE_WAY_ANSWER1,           APP_MSG_NULL,
};
const int key_lea_rx__ad_num4_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_NULL,            APP_MSG_NULL,           APP_MSG_NULL,
    APP_MSG_NULL,            APP_MSG_CALL_THREE_WAY_ANSWER2,           APP_MSG_NULL,
};
const int key_lea_rx__ad_num5_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_NULL,            APP_MSG_NULL,           APP_MSG_NULL,
    APP_MSG_NULL,            APP_MSG_SWITCH_SOUND_EFFECT,           APP_MSG_REC_PP,
};
const int key_lea_rx__ad_num6_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_SWITCH_MIC_EFFECT,            APP_MSG_NULL,           APP_MSG_NULL,
    APP_MSG_NULL,            APP_MSG_MIC_EFFECT_ON_OFF,           APP_MSG_NULL,
};
const int key_lea_rx__ad_num7_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_VOCAL_REMOVE,            APP_MSG_NULL,           APP_MSG_NULL,
    APP_MSG_NULL,            APP_MSG_NULL,           APP_MSG_NULL,
};
const int key_lea_rx__ad_num8_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_MIC_VOL_UP,            APP_MSG_NULL,           APP_MSG_NULL,
    APP_MSG_NULL,            APP_MSG_NULL,           APP_MSG_NULL,
};
const int key_lea_rx__ad_num9_msg_table[KEY_ACTION_MAX] = {
    APP_MSG_MIC_VOL_DOWN,            APP_MSG_NULL,           APP_MSG_NULL,
    APP_MSG_NULL,            APP_MSG_NULL,           APP_MSG_NULL,
};

const struct key_remap_table lea_rx_mode_key_table[] = {
#if TCFG_ADKEY_ENABLE
    { .key_value = KEY_AD_NUM0, .remap_table = key_lea_rx__ad_num0_msg_table },
    { .key_value = KEY_AD_NUM1, .remap_table = key_lea_rx__ad_num1_msg_table },
    { .key_value = KEY_AD_NUM2, .remap_table = key_lea_rx__ad_num2_msg_table },
    { .key_value = KEY_AD_NUM3, .remap_table = key_lea_rx__ad_num3_msg_table },
    { .key_value = KEY_AD_NUM4, .remap_table = key_lea_rx__ad_num4_msg_table },
    { .key_value = KEY_AD_NUM5, .remap_table = key_lea_rx__ad_num5_msg_table },
    { .key_value = KEY_AD_NUM6, .remap_table = key_lea_rx__ad_num6_msg_table },
    { .key_value = KEY_AD_NUM7, .remap_table = key_lea_rx__ad_num7_msg_table },
    { .key_value = KEY_AD_NUM8, .remap_table = key_lea_rx__ad_num8_msg_table },
    { .key_value = KEY_AD_NUM9, .remap_table = key_lea_rx__ad_num9_msg_table },
#endif
    {.key_value = 0xff}
};
