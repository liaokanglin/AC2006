#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "car_media.h"
#include "carplay.h"
#include "media_stub.h"

struct bt_mode_var g_bt_hdl = {1, 0};
static unsigned int op, rc, count, volume, call, remote, locked, busy;
static unsigned char frame[3][CP_REPORT_MAX], id[3], param[30];
static unsigned short size[3], param_len;

void local_irq_disable(void) { assert(!locked); locked = 1; }
void local_irq_enable(void) { assert(locked); locked = 0; }
void bt_key_vol_up(void) { volume++; }
void bt_key_vol_down(void) { volume--; }
unsigned char bt_get_call_status(void) { return call; }
unsigned char cp_remote_type(void) { return remote; }
short app_audio_volume_max_query(int state) { assert(state == AppVol_BT_MUSIC); return 31; }
void app_audio_set_volume(unsigned char state, short value, unsigned char fade)
{
    assert(state == APP_AUDIO_STATE_MUSIC && fade == 1);
    volume = value;
}

unsigned int bt_cmd_prepare(USER_CMD_TYPE cmd, unsigned short len, unsigned char *data)
{
    assert(!locked && len <= sizeof(param));
    op = cmd;
    param_len = len;
    if (len) {
        memcpy(param, data, len);
    }
    return rc;
}

int car_app_reply(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    assert(!locked && count < 3 && len <= CP_REPORT_MAX);
    id[count] = cmd;
    size[count] = len;
    if (len) {
        memcpy(frame[count], data, len);
    }
    count++;
    return 0;
}

int cp_post_report(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    return busy ? -1 : car_app_reply(cmd, data, len);
}

int cp_post_report_then_ok(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    int result = cp_post_report(cmd, data, len);
    return result ? result : car_app_reply(0, NULL, 0);
}

static void expect(unsigned int cmd, unsigned int n, const void *data, unsigned int len)
{
    assert(count > n && id[n] == cmd && size[n] == len);
    assert(!len || !memcmp(frame[n], data, len));
}

#define SEND(cmd, data, len) do { count = 0; op = 0; \
    car_media_command(cmd, (const unsigned char *)(data), len); } while (0)
#define OK() do { assert(count == 1); expect(0, 0, NULL, 0); } while (0)

static void test_phone(void)
{
    SEND(0xd2, "\xff", 1);
    assert(!volume && !op);
    expect(1, 0, "\5", 1);
    SEND(0xd2, "\x1f", 1);
    assert(volume == 31 && op == 0x24 && *param == 15);
    OK();
    SEND(0xd2, "\x0a", 1);
    assert(volume == 10 && op == 0x24 && param_len == 1 && *param == 10);
    OK();
    SEND(0xdc, "+123", 4);
    assert(op == 0x2b && param_len == 4 && !memcmp(param, "+123", 4));
    OK();
    SEND(0xdd, "\1", 1);
    assert(op == 0x26);
    OK();
    SEND(0xdd, "\2", 1);
    assert(op == 0x27);
    OK();
    SEND(0xdd, "\3", 1);
    expect(1, 0, "\5", 1);
    SEND(0xed, "#", 1);
    assert(op == 0x2a && param_len == 1 && *param == '#');
    OK();
    SEND(0xed, "12", 2);
    assert(!op);
    expect(1, 0, "\5", 1);
    SEND(0xf4, NULL, 0);
    assert(op == 7);
    OK();
    rc = 1;
    SEND(0xf4, NULL, 0);
    expect(1, 0, "\2", 1);
    rc = 0;
    car_media_number((const unsigned char *)"+123");
    SEND(0xde, NULL, 0);
    expect(0xdf, 0, "+123", 4);
    expect(0, 1, NULL, 0);
    car_media_disconnect();
    SEND(0xde, NULL, 0);
    expect(0xdf, 0, NULL, 0);
    expect(0, 1, NULL, 0);
}

static void test_book(void)
{
    unsigned char long_field[256];
    unsigned int i;
    SEND(0xd6, NULL, 0);
    assert(!count && op == 0xc2);
    for (i = 0; i <= 20; i++) {
        count = 0;
        car_media_phonebook(1, (const unsigned char *)"A", (const unsigned char *)"5", NULL);
        assert(count == 1 + (i == 20) && id[0] == 0xd7 && size[0] == 7);
        assert(frame[0][0] == i && !memcmp(frame[0] + 1, "\1\1A\1" "5\0", 6));
    }
    expect(0, 1, NULL, 0);
    count = 0;
    car_media_phonebook(255, (const unsigned char *)"close", NULL, NULL);
    expect(0xd7, 0, "\xff\xff\5close\0\0", 10);
    expect(0, 1, NULL, 0);
    SEND(0xd8, NULL, 0);
    assert(!count && op == 0xc1);
    memset(long_field, 'X', sizeof(long_field));
    car_media_phonebook(2, long_field, long_field, long_field);
    assert(count == 1 && id[0] == 0xd9 && size[0] == 770);
    count = 0;
    busy = 1;
    car_media_phonebook(1, NULL, NULL, NULL);
    busy = 0;
    car_media_phonebook(255, (const unsigned char *)"close", NULL, NULL);
    assert(!count);
}

static void test_music(void)
{
    SEND(0xe2, "\1", 1);
    assert(op == 0x46);
    OK();
    SEND(0xe2, "\2", 1);
    assert(op == 0x45);
    OK();
    SEND(0xe2, "\4", 1);
    assert(op == 0x42);
    OK();
    call = BT_CALL_INCOMING;
    SEND(0xe2, "\3", 1);
    assert(op == 0x26);
    OK();
    SEND(0xe2, "\5", 1);
    assert(volume == 11);
    OK();
    SEND(0xe2, "\6", 1);
    assert(volume == 10);
    OK();
    count = 0;
    car_media_music(7, 0, (unsigned char *)"300000", 6);
    assert(!count);
    SEND(0xe0, "\1", 1);
    OK();
    count = 0;
    car_media_music(1, 0, (unsigned char *)"abc", 2);
    car_media_music(2, 0, (unsigned char *)"A", 1);
    car_media_music(7, 0, (unsigned char *)"300999", 6);
    expect(0xe1, 0, "\2ab\1A\0\x2c\1", 8);
    SEND(0xf2, NULL, 0);
    assert(!count && op == 0x4b);
    car_media_music(0x10, 300999, NULL, 0);
    assert(!count);
    car_media_music(0x11, 0, NULL, 0);
    expect(0xf3, 0, "\x2c\1\0\0", 4);
    car_media_music(0, 5000, NULL, 0);
    car_media_music(0, 1000, NULL, 0);
    expect(0xf3, 1, "\5\0\1\0", 4);
}

static void test_clock(void)
{
    const unsigned char expected[] = {0, 0xea, 7, 1, 20, 14, 8, 56};
    remote = 1;
    SEND(0xee, NULL, 0);
    assert(!count && op == 0xe1);
    car_media_map_time("20260120T140856+0800", 0);
    expect(0xef, 0, expected, 8);
    SEND(0xee, NULL, 0);
    car_media_map_time(NULL, 1);
    assert(!count && op == 0x2f);
    car_media_hfp_time((const unsigned char *)"26/01/20, 14:08:56", 18);
    expect(0xef, 0, expected, 8);
    remote = 2;
    SEND(0xee, NULL, 0);
    assert(!count && op == 0x2f);
    car_media_hfp_time((const unsigned char *)"26", 2);
    assert(!count);
}

int main(void)
{
    test_phone();
    test_book();
    test_music();
    test_clock();
    puts("PASS media commands and asynchronous reports");
    return 0;
}
