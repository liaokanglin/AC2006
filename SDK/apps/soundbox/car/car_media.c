#include "car_trace.h"

#if TCFG_CARPLAY_ENABLE
#include "car_media.h"
#include "car_app.h"
#include "carplay.h"
#include <string.h>
#ifdef CARPLAY_HOST_TEST
#include "media_stub.h"
#else
#include "system/includes.h"
#include "btstack/avctp_user.h"
#include "app_main.h"
#include "audio_config.h"
#include "bt_key_func.h"
#endif

/* APP、UART 与协议栈任务间只交换短状态。SDK 调用及投递均放在临界区外。
 * 按 BR67 g_bt_hdl.income_phone_num 容量保留原号码（含 +），不打印内容。 */
static unsigned char number_cache[30], number_len;
static volatile unsigned char book_cmd, music_enabled;
static volatile USER_CMD_TYPE time_cmd;
static unsigned short book_index;
static volatile unsigned char clear_track;

static unsigned int text_len(const unsigned char *s, unsigned int limit)
{
    unsigned int n = 0;
    while (s && n < limit && s[n]) {
        n++;
    }
    return n;
}

void car_media_number(const unsigned char *number)
{
    unsigned int n = text_len(number, sizeof(number_cache));
    local_irq_disable();
    memset(number_cache, 0, sizeof(number_cache));
    if (n) {
        memcpy(number_cache, number, n);
    }
    number_len = n;
    local_irq_enable();
    CAR_TRACE("[MEDIA] number cached=%u\n", n != 0);
}

void car_media_disconnect(void)
{
    car_media_number(NULL);
    book_cmd = time_cmd = 0;
    clear_track = 1;
    CAR_TRACE("[MEDIA] reset pending reports\n");
}

static enum car_cmd_result reject(unsigned char reason)
{
    CAR_TRACE("[MEDIA] rejected reason=%u\n", (unsigned)reason);
    car_app_reply(MY_CMD_ERR, &reason, 1);
    return reason == 5 ? CAR_CMD_BAD_ARGUMENT : CAR_CMD_PENDING;
}

static int submit(USER_CMD_TYPE op, const unsigned char *data, unsigned short len)
{
    /* BR67 单连接接口，user_send_cmd_check_param 在返回前复制命令参数。 */
    int rc = (int)bt_cmd_prepare(op, len, (unsigned char *)data);
    CAR_TRACE("[MEDIA] submit op=%02X rc=%d\n", (unsigned)op, rc);
    return rc;
}

/* 6951 的 E2 03/04 同走播放键，通话时该键复用为接听/挂断。
 * BR67 的下一曲按键会拒接来电，故 02 直接提交 NEXT，保持原车机行为。 */
static int music_key(unsigned char key)
{
    switch (key) {
    case 1: return submit(USER_CTRL_AVCTP_OPID_PREV, NULL, 0);
    case 2: return submit(USER_CTRL_AVCTP_OPID_NEXT, NULL, 0);
    case 3:
    case 4:
        switch (bt_get_call_status()) {
        case BT_CALL_INCOMING: return submit(USER_CTRL_HFP_CALL_ANSWER, NULL, 0);
        case BT_CALL_ALERT:
        case BT_CALL_ACTIVE:
        case BT_CALL_OUTGOING: return submit(USER_CTRL_HFP_CALL_HANGUP, NULL, 0);
        default: return submit(USER_CTRL_AVCTP_OPID_PLAY, NULL, 0);
        }
    case 5: bt_key_vol_up(); break;
    case 6: bt_key_vol_down(); break;
    default: return -1;
    }
    CAR_TRACE("[MEDIA] volume key=%u dispatched\n", (unsigned)key);
    return 0;
}

enum car_cmd_result car_media_command(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    int rc = 0;
    unsigned char value = len ? data[0] : 0;
    unsigned char number[sizeof(number_cache)];
    unsigned char n;

    CAR_TRACE("[MEDIA] request cmd=%02X\n", (unsigned)cmd);
    if (cmd != GX_GET_BT_CALLING_PHONE_NUMBER && cmd != GX_SET_BT_MUSIC_TRACK_DETAILS &&
        (!g_bt_hdl.init_ok || g_bt_hdl.exiting)) {
        return reject(2);
    }
    switch (cmd) {
    case MY_SET_VOL: {
        /* 音乐量程取对应音量表，当前前台可能正处在通话。
         * bt_key_func.c 的手机音量上限是 15，不能将较大的音乐档位原样发给 HFP。 */
        int max = app_audio_volume_max_query(AppVol_BT_MUSIC);
        unsigned char hfp = value > 15 ? 15 : value;
        if (max <= 0) {
            return reject(2);
        }
        if (value > max) {
            return reject(5);
        }
        app_audio_set_volume(APP_AUDIO_STATE_MUSIC, value, 1);
        CAR_TRACE("[MEDIA] D2 local set HFP limited=%u\n", (unsigned)(value > 15));
        rc = submit(USER_CTRL_HFP_CALL_SET_VOLUME, &hfp, 1);
        break;
    }
    case GX_SET_BT_CALL_BACK:
        if (len > sizeof(number_cache)) {
            return reject(5);
        }
        rc = submit(USER_CTRL_HFP_DIAL_NUMBER, data, len);
        break;
    case GX_SET_BT_DTMF_SEND:
        /* avctp_user.h 仅允许一个 DTMF 字符。 */
        if (len != 1 || !((value >= '0' && value <= '9') || value == '*' || value == '#' ||
                          (value >= 'A' && value <= 'D'))) {
            return reject(5);
        }
        rc = submit(USER_CTRL_HFP_DTMF_TONES, data, 1);
        break;
    case GX_SET_BT_CALL_STATUS:
        if (value != 1 && value != 2) {
            return reject(5);
        }
        rc = submit(value == 1 ? USER_CTRL_HFP_CALL_ANSWER : USER_CTRL_HFP_CALL_HANGUP, NULL, 0);
        break;
    case GX_GET_BT_CALLING_PHONE_NUMBER:
        local_irq_disable();
        n = number_len;
        memcpy(number, number_cache, n);
        local_irq_enable();
        if (car_app_reply(GX_SEND_BT_CALLING_PHONE_NUMBER, number, n)) {
            CAR_TRACE("[MEDIA] DF send failed\n");
            return CAR_CMD_MATCHED;
        }
        break;
    case GX_SET_BT_CALLING_SCO_STATUS:
        rc = submit(USER_CTRL_SCO_LINK, NULL, 0);
        break;
    case GX_SET_BT_MUSIC_STATUS:
        if (value < 1 || value > 6) {
            return reject(5);
        }
        rc = music_key(value);
        break;
    case GX_SET_BT_MUSIC_TRACK_DETAILS:
        music_enabled = value;
        if (!value) {
            clear_track = 1;
        }
        CAR_TRACE("[MEDIA] metadata=%u\n", (unsigned)value);
        break;
    case GX_GET_BT_MUSIC_PLAYING_TIME:
        rc = submit(USER_CTRL_AVCTP_OPID_GET_PLAY_TIME, NULL, 0);
        return rc ? reject(2) : CAR_CMD_MATCHED;
    case GX_GET_BT_PBAP:
    case GX_GET_BT_PBAP_PART:
        /* vCard 回调没有请求号，同一时间只接收一轮，防止电话本混入通话记录。 */
        if (book_cmd) {
            return reject(2);
        }
        book_index = 0;
        book_cmd = cmd == GX_GET_BT_PBAP ? GX_SEND_BT_PBAP : GX_SEND_BT_PBAP_PART;
        rc = submit(cmd == GX_GET_BT_PBAP ? USER_CTRL_PBAP_READ_ALL : USER_CTRL_PBAP_READ_PART,
                    NULL, 0);
        if (rc) {
            book_cmd = 0;
            return reject(2);
        }
        return CAR_CMD_MATCHED;
    case GX_GET_PHONE_TIME:
        time_cmd = cp_remote_type() == 1 ? USER_CTRL_MAP_READ_TIME : USER_CTRL_HFP_GET_PHONE_DATE_TIME;
        rc = submit(time_cmd, NULL, 0);
        if (rc) {
            time_cmd = 0;
            return reject(2);
        }
        return CAR_CMD_MATCHED;
    default:
        return reject(2);
    }
    if (rc) {
        return reject(2);
    }
    car_app_reply(MY_CMD_OK, NULL, 0);
    return CAR_CMD_MATCHED;
}

/* vCard 在蓝牙任务串行回调。最大载荷 2 + 3*(1+255)，静态缓冲避免占用
 * 协议栈任务的小栈。cp_post_report 在返回前复制，不保留 SDK 字符串。 */
void car_media_phonebook(unsigned char type, const unsigned char *name,
                         const unsigned char *number, const unsigned char *date)
{
    static unsigned char record[CP_REPORT_MAX];
    const unsigned char *fields[] = {name, number, date};
    unsigned char cmd = book_cmd;
    unsigned int i, n, size = 2;
    unsigned short index;
    int rc, close;

    if (!cmd) {
        return;
    }
    close = type == 0xff && name && !strcmp((const char *)name, "close");
    index = type == 0xff ? 0xffff : book_index++;
    record[0] = (unsigned char)index;
    record[1] = type;
    for (i = 0; i < 3; i++) {
        n = text_len(fields[i], 255);
        record[size++] = n;
        if (n) {
            memcpy(record + size, fields[i], n);
            size += n;
        }
    }
    /* 序号从 0 起，旧端在序号 20、40…及 close 后追加 00。
     * 同一事件携带应答要求，避免 UART 写失败后仍发送成功。 */
    if (close || (index && index % 20 == 0)) {
        rc = cp_post_report_then_ok(cmd, record, size);
    } else {
        rc = cp_post_report(cmd, record, size);
    }
    if (rc || close) {
        book_cmd = 0;
        if (rc) {
            CAR_TRACE("[MEDIA] book aborted report queue rejected\n");
        }
    }
    if (rc || close || index % 20 == 0) {
        CAR_TRACE("[MEDIA] book=%02X count=%u end=%d post=%d\n",
                  (unsigned)cmd, (unsigned)book_index, close, rc);
    }
}

/* 仅音乐回调写曲目缓存。1/2/3 为标题、歌手、专辑，7 是十进制毫秒串。
 * 6951 的 E1 和 F3 均使用小端秒数，F3 后的 00 由 UART 任务在发送成功后追加。 */
void car_media_music(unsigned char type, unsigned int ms, unsigned char *info, unsigned short len)
{
    static unsigned char field[3][127], sizes[3];
    static unsigned char packet[3 * 128 + 2];
    static unsigned short total;
    static unsigned char have_total;
    unsigned int i, n, size = 0, seconds = ms / 1000;
    int rc;
    if (!music_enabled) {
        return;
    }
    if (clear_track) {
        have_total = clear_track = 0;
        memset(sizes, 0, sizeof(sizes));
    }
    /* BR67 示例标明 10/11，旧版 type=0 则先后给出总时间和当前位置。 */
    if (type == 0 || type == 0x10 || type == 0x11) {
        if (type == 0x10 || (!type && !have_total)) {
            total = seconds;
            have_total = 1;
            return;
        }
        if (!have_total) {
            CAR_TRACE("[MEDIA] progress missing total\n");
            return;
        }
        have_total = 0;
        packet[0] = total;
        packet[1] = total >> 8;
        packet[2] = seconds;
        packet[3] = seconds >> 8;
        rc = cp_post_report(GX_SEND_BT_MUSIC_PLAYING_TIME, packet, 4);
        CAR_TRACE("[MEDIA] F3 post=%d\n", rc);
        (void)rc;
        return;
    }
    if (!info || !len) {
        return;
    }
    if (type >= 1 && type <= 3) {
        i = type - 1;
        n = text_len(info, len < sizeof(field[i]) ? len : sizeof(field[i]));
        if (!i && (n != sizes[0] || memcmp(info, field[0], n))) {
            memset(sizes, 0, sizeof(sizes));
            have_total = 0;
        }
        memcpy(field[i], info, n);
        sizes[i] = n;
    } else if (type == 7) {
        ms = 0;
        for (i = 0; i < len && info[i]; i++) {
            unsigned int digit = info[i] - '0';
            if (digit > 9 || ms > (0xffffffffu - digit) / 10) {
                CAR_TRACE("[MEDIA] invalid duration\n");
                return;
            }
            ms = ms * 10 + digit;
        }
        seconds = ms / 1000;
        for (i = 0; i < 3; i++) {
            packet[size++] = sizes[i];
            memcpy(packet + size, field[i], sizes[i]);
            size += sizes[i];
        }
        packet[size++] = seconds;
        packet[size++] = seconds >> 8;
        rc = cp_post_report(GX_SEND_BT_MUSIC_TRACK_DETAILS, packet, size);
        CAR_TRACE("[MEDIA] E1 post=%d\n", rc);
        (void)rc;
    }
}

static unsigned int decimal_pair(const unsigned char *p)
{
    if (p[0] < '0' || p[0] > '9' || p[1] < '0' || p[1] > '9') {
        return 255;
    }
    return (p[0] - '0') * 10 + p[1] - '0';
}

/* EF 沿用 6951 pack(1) 的 8 字节布局。EE 查询标志为 0，不发送时区后缀。 */
static void report_time(const unsigned char *s, int map)
{
    unsigned int year = decimal_pair(s + (map ? 2 : 0));
    unsigned int century = map ? decimal_pair(s) : (year >= 70 ? 19 : 20);
    unsigned char date[8] = {0, 0, 0, decimal_pair(s + (map ? 4 : 3)), decimal_pair(s + 6),
                             decimal_pair(s + (map ? 9 : 10)), decimal_pair(s + (map ? 11 : 13)),
                             decimal_pair(s + (map ? 13 : 16))};
    int rc;
    if (year > 99 || century > 99 || !date[3] || date[3] > 12 || !date[4] || date[4] > 31 ||
        date[5] > 23 || date[6] > 59 || date[7] > 59) {
        CAR_TRACE("[MEDIA] invalid date\n");
        return;
    }
    year += century * 100;
    date[1] = year;
    date[2] = year >> 8;
    rc = cp_post_report(GX_SEND_PHONE_TIME, date, sizeof(date));
    CAR_TRACE("[MEDIA] EF map=%d post=%d\n", map, rc);
    (void)rc;
}

void car_media_hfp_time(const unsigned char *s, unsigned short len)
{
    if (time_cmd != USER_CTRL_HFP_GET_PHONE_DATE_TIME) {
        CAR_TRACE("[MEDIA] skip unsolicited HFP time\n");
        return;
    }
    time_cmd = 0;
    if (!s || len < 18 || s[2] != '/' || s[5] != '/' || s[8] != ',' ||
        s[9] != ' ' || s[12] != ':' || s[15] != ':') {
        CAR_TRACE("[MEDIA] invalid HFP time\n");
        return;
    }
    report_time(s, 0);
}

void car_media_map_time(const char *data, int status)
{
    const unsigned char *s = (const unsigned char *)data;
    if (time_cmd != USER_CTRL_MAP_READ_TIME) {
        CAR_TRACE("[MEDIA] skip unsolicited MAP time\n");
        return;
    }
    time_cmd = 0;
    if (status) {
        CAR_TRACE("[MEDIA] MAP status=%d request HFP\n", status);
        time_cmd = USER_CTRL_HFP_GET_PHONE_DATE_TIME;
        if (submit(time_cmd, NULL, 0)) {
            time_cmd = 0;
        }
    } else if (text_len(s, 15) == 15 && s[8] == 'T') {
        report_time(s, 1);
    } else {
        CAR_TRACE("[MEDIA] invalid MAP time\n");
    }
}
#endif
