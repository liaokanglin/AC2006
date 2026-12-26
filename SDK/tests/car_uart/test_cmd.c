/*
 * 在 PC 上把 UART 发送端替换成内存记录器，设备读数来自下方固定样本。
 * 接收入口、拼帧、验帧、分发和应答使用与 BR67 完全相同的 C 源文件。
 * 不读取真实手机信息，不操作任何串口，也不连接目标板。
 */
#include "car_app.h"
#include "car_cmd.h"
#include "car_device.h"
#include "car_frame.h"
#include "car_uart.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

void test_frame(void);

static unsigned char in_bt = 1;
static unsigned char connected;
static unsigned char name[32] = "AC2006C";
static unsigned char name_len = 7;
static const unsigned char mac[] = {0x05, 0x00, 0x04, 0x03, 0x02, 0x01};
static unsigned char tx[4][CAR_FRAME_MAX_SIZE];
static unsigned short tx_len[4];
static unsigned int tx_count;
static int fail_tx;

int car_uart_start(void) { return 0; }
int car_uart_send(const unsigned char *data, unsigned short len)
{
    /* 记录每个独立回包。失败时也记录尝试次数，以检查是否多发成功帧。 */
    assert(tx_count < 4 && len <= CAR_FRAME_MAX_SIZE);
    memcpy(tx[tx_count], data, len);
    tx_len[tx_count++] = len;
    return fail_tx ? -1 : (int)len;
}

unsigned char car_device_read_name(unsigned char *out, unsigned char capacity)
{
    assert(capacity >= name_len);
    memcpy(out, name, name_len);
    return name_len;
}
const unsigned char *car_device_mac(void) { return mac; }
unsigned char car_device_music_volume(void) { return 15; }
unsigned char car_device_in_bt(void) { return in_bt; }
unsigned char car_device_connected(void) { return connected; }
unsigned char car_device_sco_connected(void) { return 1; }
unsigned char car_device_call_status(void) { return 4; }
unsigned char car_device_play_status(void) { return 0x2f; }

/* 独立解析输出，不调用被测组包函数生成期望值，避免收发同错仍通过。 */
static void check_reply(unsigned int index, unsigned char cmd,
                        const unsigned char *payload, unsigned short len)
{
    unsigned int sum = 0;
    assert(index < tx_count);
    const unsigned char *f = tx[index];
    assert(tx_len[index] == len + 10);
    assert(f[0] == 0xac && f[1] == 0x69);
    assert((f[2] | (f[3] << 8)) == tx_len[index]);
    assert(f[4] == 0 && f[5] == cmd);
    assert((f[6] | (f[7] << 8)) == len);
    if (len) {
        assert(memcmp(f + 8, payload, len) == 0);
    }
    for (unsigned int i = 0; i < len + 8u; i++) {
        sum += f[i];
    }
    assert(f[8 + len] == (unsigned char)sum);
    assert(f[9 + len] == (unsigned char)(sum >> 8));
}

/* 经真实的车机接收入口送一帧。返回值通过记录器检查，不把查询和 ACK 拼成一帧。 */
static void request(unsigned char cmd, const unsigned char *payload, unsigned short len)
{
    unsigned char frame[1536];
    unsigned short size = car_frame_pack(frame, sizeof(frame), cmd, payload, len);
    assert(size == len + 10);
    tx_count = 0;
    car_app_receive(frame, size);
}

static void expect_error(unsigned char reason)
{
    assert(tx_count == 1);
    check_reply(0, 0x01, &reason, 1);
}

static void test_queries(void)
{
    /* AC695 固定样例。先送 7 字节，再送校验在内的后 3 字节。 */
    const unsigned char a4[] = {0xac, 0x69, 10, 0, 0, 0xa4, 0, 0, 0xc3, 1};
    tx_count = 0;
    car_app_receive(a4, 7);
    assert(tx_count == 0);
    car_app_receive(a4 + 7, 3);
    assert(tx_count == 2 && tx_len[0] == 37);
    assert(memcmp(tx[0] + 8, "695Car-", 7) == 0);
    assert(tx[0][8 + 21] == ':' && tx[0][8 + 24] == ':');
    check_reply(0, 0xa5, tx[0] + 8, 27);
    check_reply(1, 0, NULL, 0);

    request(0xc4, NULL, 0);
    assert(tx_count == 2);
    check_reply(0, 0xc5, name, name_len);
    check_reply(1, 0, NULL, 0);
    /* 名称占满配置区且没有终止符时，不允许多读一个字节。 */
    memset(name, 'X', sizeof(name));
    name_len = sizeof(name);
    request(0xc4, NULL, 0);
    check_reply(0, 0xc5, name, name_len);

    request(0xc8, NULL, 0);
    assert(tx_count == 2);
    check_reply(0, 0xc9, mac, 6);
    check_reply(1, 0, NULL, 0);
    fail_tx = 1;
    request(0xc8, NULL, 0);
    assert(tx_count == 1 && tx[0][5] == 0xc9);
    fail_tx = 0;

    /* 两个查询合并成同一次读取，D1 和 D4 都不能多出一帧 00。 */
    unsigned char data[20];
    assert(car_frame_pack(data, 10, 0xd0, NULL, 0) == 10);
    assert(car_frame_pack(data + 10, 10, 0xd3, NULL, 0) == 10);
    tx_count = 0;
    car_app_receive(data, sizeof(data));
    assert(tx_count == 2);
    check_reply(0, 0xd1, (unsigned char[]){3}, 1);
    check_reply(1, 0xd4, (unsigned char[]){15}, 1);

    connected = 1;
    request(0xd0, NULL, 0);
    assert(tx_count == 1);
    check_reply(0, 0xd1, (unsigned char[]){2}, 1);

    request(0xda, NULL, 0);
    assert(tx_count == 2);
    check_reply(0, 0xdb, (unsigned char[]){0, 4}, 2);
    check_reply(1, 0, NULL, 0);
    request(0xf0, NULL, 0);
    assert(tx_count == 1);
    check_reply(0, 0xf1, (unsigned char[]){0, 0x2f}, 2);
    request(0xf5, NULL, 0);
    assert(tx_count == 1);
    check_reply(0, 0xf6, (unsigned char[]){1, 1}, 2);

    /* DMA 溢出后收到旧帧的剩余部分，绝不能跨越断点拼出有效命令。 */
    tx_count = 0;
    car_app_receive(a4, 5);
    car_app_receive(NULL, 0);
    car_app_receive(a4 + 5, 5);
    assert(tx_count == 0);
    car_app_receive(a4, sizeof(a4));
    assert(tx_count == 2);
}

static void test_errors_and_silence(void)
{
    unsigned char payload[1526] = {0x0a};
    const unsigned char silent[] = {0xb9, 0xbb, 0xfb};
    const unsigned char bt_only[] = {
        0xd6, 0xd8, 0xda, 0xdc, 0xdd, 0xde, 0xe0, 0xe2, 0xed, 0xee, 0xf0, 0xf2, 0xf4, 0xf5
    };

    /* 成功设置 PIN 没有应答，F8 返回四个原始字节，异常长度不得影响原值。 */
    request(0xf8, NULL, 0);
    check_reply(0, 0xf9, (const unsigned char *)"0000", 4);
    request(0xf7, (const unsigned char *)"8765", 4);
    assert(tx_count == 0 && !strcmp(car_app_pin_code(), "8765"));
    request(0xf7, payload, 3);
    expect_error(5);
    request(0xf7, payload, 5);
    expect_error(5);
    request(0xf8, NULL, 0);
    assert(tx_count == 1);
    check_reply(0, 0xf9, (const unsigned char *)"8765", 4);
    for (unsigned int i = 0; i < sizeof(silent); ++i) {
        request(silent[i], NULL, 0);
        assert(tx_count == 0);
    }

    in_bt = 0;
    for (unsigned int i = 0; i < sizeof(bt_only); ++i) {
        request(bt_only[i], NULL, 0);
        expect_error(6);
    }
    in_bt = 1;
    request(0xe7, NULL, 0);
    expect_error(6);
    request(0x34, NULL, 0);
    expect_error(2);
    /* 出厂板没有 GPIO 映射，不能落入相邻命令或误操作串口和未接线的引脚。 */
    request(0x30, (unsigned char[]){5, 2}, 2);
    expect_error(2);
    request(0x31, (unsigned char[]){6, 0}, 2);
    expect_error(2);
    request(0x33, (unsigned char[]){5, 1, 50}, 3);
    expect_error(2);
    request(0x07, (unsigned char[]){1}, 1);
    expect_error(2);
    request(0x09, NULL, 0);
    expect_error(2);
    request(0x04, payload, 1);
    expect_error(1);
    request(0xb1, NULL, 0);
    expect_error(5);
    request(0xb0, payload, 513);
    expect_error(5);
    request(0xec, (unsigned char[]){6}, 1);
    expect_error(5);

    /* 6951 普通命令只收 1024 字节，超长不执行也不回包，B1 独立限长。 */
    request(0xa4, payload, 1024);
    assert(tx_count == 2 && tx[0][5] == 0xa5);
    request(0xa4, payload, 1025);
    assert(!tx_count);
    request(0xa4, payload, 1526);
    assert(!tx_count);
    request(0xb1, payload, 1025);
    expect_error(5);
    in_bt = 0;
    request(0xda, payload, 1025);
    assert(!tx_count);
    in_bt = 1;

    /* 未接入的投屏业务不可返回成功。大帧通过分发层后还应能处理下个查询。 */
    /* 08 的初始模式 00 重复设置应静默，失败的 04 请求不应污染缓存。 */
    request(0x08, (unsigned char[]){0}, 1);
    assert(tx_count == 0);
    for (unsigned int i = 0; i < 2; ++i) {
        request(0x08, (unsigned char[]){4}, 1);
        expect_error(2);
    }
    request(0x08, (unsigned char[]){0}, 1);
    assert(tx_count == 0);
    request(0x0b, NULL, 0);
    expect_error(5);
    request(0x0b, payload, 1046);
    expect_error(2);
    request(0xc1, payload, sizeof(payload));
    expect_error(2);
    request(0xd0, NULL, 0);
    check_reply(0, 0xd1, (unsigned char[]){2}, 1);
}

/* 旧 Release 分发的完整命令集合。遍历 256 个编号，防止把上报帧误当下行。 */
static void test_command_set(void)
{
    static const unsigned char commands[] = {
        0x02,0x03,0x04,0x05,0x07,0x08,0x09,0x0b,0x30,0x31,0x33,0xa4,0xaf,
        0xb0,0xb1,0xb2,0xb3,0xb5,0xb6,0xb7,0xb9,0xbb,0xbc,0xbd,0xbf,
        0xc1,0xc3,0xc4,0xc6,0xc8,0xca,0xcc,0xcd,0xce,0xd0,0xd2,0xd3,0xd5,
        0xd6,0xd8,0xda,0xdc,0xdd,0xde,0xe0,0xe2,0xe3,0xe4,0xe5,0xe6,0xe7,
        0xe8,0xea,0xeb,0xec,0xed,0xee,0xf0,0xf2,0xf4,0xf5,0xf7,0xf8,0xfa,0xfb
    };
    assert(sizeof(commands) == 65);
    for (unsigned int id = 0; id < 256; ++id) {
        int known = memchr(commands, (int)id, sizeof(commands)) != NULL;
        tx_count = 0;
        enum car_cmd_result r = car_cmd_dispatch((unsigned char)id, NULL, 0);
        assert(known == (r != CAR_CMD_UNKNOWN));
        if (!known) {
            expect_error(2);
        }
    }
}

int main(void)
{
    assert(car_app_init() == 0);
    test_frame();
    test_queries();
    test_errors_and_silence();
    test_command_set();
    puts("PASS: 1527 payload sizes, 256 command IDs, 65 known commands, replies and recovery");
    return 0;
}
