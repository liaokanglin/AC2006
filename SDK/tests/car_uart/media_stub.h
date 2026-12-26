#ifndef CAR_MEDIA_STUB_H
#define CAR_MEDIA_STUB_H

/* 仅替代 BR67 的控制命令、按键及临界区，协议与回调仍编译产品源码。 */
typedef enum {
    USER_CTRL_SCO_LINK = 7,
    USER_CTRL_HFP_CALL_SET_VOLUME = 0x24,
    USER_CTRL_HFP_CALL_ANSWER = 0x26,
    USER_CTRL_HFP_CALL_HANGUP = 0x27,
    USER_CTRL_HFP_DTMF_TONES = 0x2a,
    USER_CTRL_HFP_DIAL_NUMBER = 0x2b,
    USER_CTRL_HFP_GET_PHONE_DATE_TIME = 0x2f,
    USER_CTRL_AVCTP_OPID_PLAY = 0x42,
    USER_CTRL_AVCTP_OPID_NEXT = 0x45,
    USER_CTRL_AVCTP_OPID_PREV = 0x46,
    USER_CTRL_AVCTP_OPID_GET_PLAY_TIME = 0x4b,
    USER_CTRL_PBAP_READ_PART = 0xc1,
    USER_CTRL_PBAP_READ_ALL = 0xc2,
    USER_CTRL_MAP_READ_TIME = 0xe1
} USER_CMD_TYPE;
enum { BT_CALL_INCOMING = 2, BT_CALL_OUTGOING, BT_CALL_ACTIVE, BT_CALL_ALERT = 6 };
enum { AppVol_BT_MUSIC = 0, APP_AUDIO_STATE_MUSIC = 1 };
short app_audio_volume_max_query(int);
struct bt_mode_var { int init_ok, exiting; };
extern struct bt_mode_var g_bt_hdl;
unsigned int bt_cmd_prepare(USER_CMD_TYPE, unsigned short, unsigned char *);
void bt_key_vol_up(void);
void bt_key_vol_down(void);
unsigned char bt_get_call_status(void);
void app_audio_set_volume(unsigned char, short, unsigned char);
void local_irq_disable(void);
void local_irq_enable(void);

#endif
