/*
 * 单通道投屏与 HiCar 双通道离线验收。主控只通过 car_app_receive 发送串口帧，手机事件只经过
 * cp_post 和 cp_poll。链接产品的帧解析、命令分发、投屏状态机及 SDP 表。
 * 下面替换 UART、VM、时钟和蓝牙适配层，测试不打开串口，也不操作真实手机。
 */
#include "car_app.h"
#include "car_device.h"
#include "car_frame.h"
#include "car_uart.h"
#include "carplay.h"
#include "ble_stub.h"
#include "carplay_port.h"
#include "car_media.h"
#include "media_stub.h"
#include "carplay_spp.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* 固定字节取自 AC695 的 wifi_cp_aa_interface.c，故意不复用产品 UUID 宏。
 * 本地 SDP 的末字节是 FF，查询手机用 FE，给主控上报的 C0 则是第三个 UUID。 */
static const unsigned char local_uuid[16] = {
    0x00, 0x00, 0x00, 0x00, 0xde, 0xca, 0xfa, 0xde,
    0xde, 0xca, 0xde, 0xaf, 0xde, 0xca, 0xca, 0xff
};
static const unsigned char service_uuid[16] = {
    0xec, 0x88, 0x43, 0x48, 0xcd, 0x41, 0x40, 0xa2,
    0x97, 0x27, 0x57, 0x5d, 0x50, 0xbf, 0x1f, 0xd3
};
/* 两种安卓服务的 SDP、EIR 和主控 C0 均应直接使用量产代码中的正序 UUID。 */
static const unsigned char aa_uuid[16] = {
    0x4d, 0xe1, 0x7a, 0x00, 0x52, 0xcb, 0x11, 0xe6,
    0xbd, 0xf4, 0x08, 0x00, 0x20, 0x0c, 0x9a, 0x66
};
static const unsigned char carlife_uuid[16] = {
    0xa4, 0x5b, 0xc7, 0xe5, 0xbb, 0x50, 0x49, 0x49,
    0x9d, 0xe1, 0xf7, 0x82, 0x99, 0xcf, 0x6d, 0x78
};
static const unsigned char phone[6] = {0x21, 0, 0x43, 0x65, 0x87, 0xa9};
static unsigned char company = 2;
static unsigned int now_ms = 100;
static struct cp_settings saved;
static int locked, scanning, started, bound;
static unsigned int pages, cancels, queries, drops, reads, deletions;

/* 串口记录器先独立检查每一帧的长度和累加和。测试用例再逐个核对命令、
 * 载荷和帧数，防止 C0、CF 等单独上报意外多跟一帧 ACK。 */
static struct {
    unsigned char cmd;
    unsigned short len;
    unsigned char data[CAR_FRAME_MAX_PAYLOAD];
} replies[4];
static unsigned int count;
static int fail_checksum_reply;

/* 联测只替换硬件，验证串口帧经过真实分发、业务处理、回调队列再写回。
 * 独立 Media 组另外覆盖各 SDK 控制码和异常分支。 */
struct bt_mode_var g_bt_hdl = {1, 0};
static unsigned int media_op;
static int irq_off;
void local_irq_disable(void) { assert(!irq_off); irq_off = 1; }
void local_irq_enable(void) { assert(irq_off); irq_off = 0; }
void bt_key_vol_up(void) {}
void bt_key_vol_down(void) {}
unsigned char bt_get_call_status(void) { return 1; }
short app_audio_volume_max_query(int state) { assert(state == AppVol_BT_MUSIC); return 31; }
void app_audio_set_volume(unsigned char state, short value, unsigned char fade)
{
    assert(state == APP_AUDIO_STATE_MUSIC && value == 10 && fade);
}
unsigned int bt_cmd_prepare(USER_CMD_TYPE op, unsigned short len, unsigned char *data)
{
    assert(!locked && !irq_off && (!len || data));
    media_op = op;
    return 0;
}

int car_uart_start(void) { return 0; }
void car_uart_wake(void) {}
int car_uart_send(const unsigned char *f, unsigned short size)
{
    unsigned int sum = 0;
    assert(!locked && count < sizeof(replies) / sizeof(replies[0]));
    assert(size >= 10 && size <= 1536);
    assert(f[0] == 0xac && f[1] == 0x69 && f[4] == 0);
    assert((f[2] | (f[3] << 8)) == size);
    assert((f[6] | (f[7] << 8)) == size - 10);
    for (unsigned int i = 0; i < size - 2u; i++) {
        sum += f[i];
    }
    assert(f[size - 2] == (unsigned char)sum && f[size - 1] == (unsigned char)(sum >> 8));
    /* 模拟校验错误帧只写出一部分。不能补 00、重发或改变丢帧策略。 */
    if (fail_checksum_reply) {
        assert(size == 11 && f[5] == 1 && f[8] == 1);
        fail_checksum_reply = 0;
        return size - 1;
    }
    replies[count].cmd = f[5];
    replies[count].len = size - 10;
    memcpy(replies[count].data, f + 8, size - 10);
    count++;
    return size;
}

/* 本机查询不参与 CarPlay 地址判断。本机地址和手机地址必须不同。 */
static unsigned char local_name[32] = "CAR";
static int fail_write;
int bt_modify_name(unsigned char *name)
{
    assert(!locked && !name[31]);
    if (fail_write) {
        return -1;
    }
    memcpy(local_name, name, 32);
    return 1;
}
unsigned char car_device_read_name(unsigned char *out, unsigned char capacity)
{
    unsigned char n = strlen((const char *)local_name);
    assert(capacity >= n);
    memcpy(out, local_name, n);
    return n;
}
const unsigned char *car_device_mac(void)
{
    static const unsigned char local[6] = {1, 2, 3, 4, 5, 6};
    return local;
}
unsigned char car_device_music_volume(void) { return 12; }
unsigned char car_device_in_bt(void) { return 1; }
unsigned char car_device_connected(void) { return cp_br_connected(); }
unsigned char car_device_sco_connected(void) { return 0; }
unsigned char car_device_call_status(void) { return 1; }
unsigned char car_device_play_status(void) { return 0x2b; }

/* 单线程模拟任务交替运行。队列锁可以保护事件，但不能持锁向 UART、VM
 * 或 SPP 写数据。虚拟时间只有 advance 显式推进时才改变。 */
int cp_port_init(void) { return 0; }
void cp_lock(void) { assert(!locked); locked = 1; }
void cp_unlock(void) { assert(locked); locked = 0; }
void cp_notify(void) { car_uart_wake(); }
/* 诊断输出必须在释放事件锁后进行，不走模拟的业务串口。 */
void cp_trace(unsigned char mode, const char *event)
{
    assert(!locked && mode <= 4 && event && *event);
}
unsigned int cp_now(void) { return now_ms; }
int cp_soft_reset(void) { return 0; }
int cp_load(struct cp_settings *settings)
{
    if (!saved.version) {
        return -1; /* 空白 VM */
    }
    *settings = saved;
    return 0;
}
int cp_save(const struct cp_settings *settings)
{
    assert(!locked);
    saved = *settings;
    return 0;
}
static void check_phone(const unsigned char *addr)
{
    assert(addr && !memcmp(addr, phone, sizeof(phone)));
}
unsigned char cp_company(const unsigned char *addr) { check_phone(addr); return company; }
static unsigned int hid_requests;
void cp_android_hid(const unsigned char *addr)
{
    assert(!locked && company == 1 && cp_selected_mode() != CP_MODE_HICAR);
    check_phone(addr);
    hid_requests++;
}
void cp_read_name(const unsigned char *addr) { check_phone(addr); reads++; }
/* 模拟控制器第一次关扫描时队列已满。要求先补交关闭，再提交开启。 */
static unsigned int scan_calls;
int cp_scan(unsigned char enabled)
{
    assert(!locked);
    ++scan_calls;
    if (scan_calls <= 2) {
        assert(!enabled);
    }
    if (scan_calls == 1) {
        return -1;
    }
    scanning = enabled;
    return 0;
}
static int page_rc;
int cp_page(const unsigned char *addr) { check_phone(addr); pages++; return page_rc; }
void cp_cancel_page(void) { cancels++; }
/* 用一次性故障模拟命令队列满，只有真正提交成功时才累计次数。 */
static int busy_drop, busy_erase;
int cp_drop_br(void)
{
    if (busy_drop) {
        busy_drop = 0;
        return 1;
    }
    drops++;
    return 0;
}
int cp_delete_bonds(void)
{
    if (busy_erase) {
        busy_erase = 0;
        return 1;
    }
    deletions++;
    return 0;
}

/* 只记录已入栈的数据。第二个分片起可模拟协议栈忙，直到用例主动解除。
 * 这样即使重试次数变化，也能检查字节流中有无重复发送或跳过某一段。 */
static unsigned char accepted[2 * CAR_FRAME_MAX_PAYLOAD];
static unsigned int accepted_len, busy_count;
static int busy_after_first;
static int fail_first_tx;
static unsigned int local_closes;

/* A/B 两个测试句柄共用手机地址，分别保存绑定状态和实际发出的字节。
 * 故意让 B 初始化失败一次，以确认只有 A 时不会发布不完整的 HiCar 服务。 */
static unsigned char accepted_b[2 * CAR_FRAME_MAX_PAYLOAD];
static unsigned int accepted_b_len, hicar_queries[2];
static int bound_b, fail_b;
/* 真实的 SDP 命中回调由 test_spp 单测覆盖。这里验证轮询不会在锁内调用。 */
void cp_cancel_fe(void) { assert(!locked); }
void cp_spp_trace_poll(void) { assert(!locked); }
int cp_spp_start(unsigned char ch)
{
    assert(!locked && ch == started && ch < 2);
    if (ch == 1 && fail_b) {
        return -1;
    }
    started++;
    return 0;
}
void cp_spp_stop(void) { assert(!locked); started = bound = bound_b = 0; }
int cp_spp_bind(unsigned char ch, const unsigned char *addr)
{
    assert(!locked && ch < started);
    if (addr) {
        check_phone(addr);
    }
    if (ch == 0) {
        bound = (addr != NULL);
    } else {
        bound_b = (addr != NULL);
    }
    return 0;
}
static unsigned int carlife_queries;
static int sdp_busy;
int cp_spp_connect(unsigned char ch, const unsigned char *addr, unsigned char mode)
{
    /* 模拟库繁忙时也累计尝试次数，从而发现立即重试导致的忙循环。
     * 只允许对当前已发布的服务查询，实际传给 SDK 的参数另见 test_spp.c。 */
    assert(!locked && ch < started && mode == cp_sdp_mode());
    check_phone(addr);
    if (mode == CP_MODE_HICAR) {
        hicar_queries[ch]++;
        return sdp_busy;
    }
    assert(ch == 0 && !bound);
    if (mode == CP_MODE_CARLIFE) {
        assert(!memcmp(cp_report_uuid(mode, ch), carlife_uuid, 16));
        carlife_queries++;
        return sdp_busy ? -1 : 0;
    }
    assert(mode == CP_MODE_CARPLAY && company == 2);
    assert(!memcmp(cp_phone_uuid, local_uuid, 15) && cp_phone_uuid[15] == 0xfe);
    assert(cp_br_connected());
    queries++;
    return sdp_busy;
}
int cp_spp_send(unsigned char ch, const unsigned char *addr, const unsigned char *data, unsigned short len)
{
    assert(!locked && ch < started && data && len && len <= 512);
    check_phone(addr);
    if (ch == 1) {
        assert(bound_b && accepted_b_len + len <= sizeof(accepted_b));
        memcpy(accepted_b + accepted_b_len, data, len);
        accepted_b_len += len;
        return 0;
    }
    assert(bound);
    if (fail_first_tx) {
        return -1;
    }
    if (busy_after_first && accepted_len) {
        busy_count++;
        return 1;
    }
    assert(accepted_len + len <= sizeof(accepted));
    memcpy(accepted + accepted_len, data, len);
    accepted_len += len;
    return 0;
}
void cp_spp_disconnect(unsigned char ch, const unsigned char *addr)
{
    assert(!locked && ch < started);
    local_closes++;
    check_phone(addr);
}

/* 所有入口都检查前一轮回包已经核对完毕，禁止把多余帧清空后继续测试。 */
static void request(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    unsigned char frame[CAR_FRAME_MAX_SIZE];
    unsigned short size = car_frame_pack(frame, sizeof(frame), cmd, data, len);
    assert(count == 0 && size == len + 10);
    car_app_receive(frame, size);
    cp_poll();
}
static void event(enum cp_event type, const unsigned char *addr,
                  const unsigned char *data, unsigned short len)
{
    assert(count == 0);
    cp_post(type, addr, data, len);
    assert(count == 0 && !locked); /* 蓝牙回调内不等待 UART */
    cp_poll();
}
static void advance(unsigned int ms)
{
    now_ms += ms;
    cp_poll();
    assert(!count && !locked);
}
static void check(unsigned int index, unsigned char cmd, const unsigned char *data,
                  unsigned short len)
{
    assert(index < count && replies[index].cmd == cmd && replies[index].len == len);
    assert(!len || !memcmp(replies[index].data, data, len));
}
static void expect(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    assert(count == 1);
    check(0, cmd, data, len);
    count = 0;
}
static void expect_ok(void) { expect(0, NULL, 0); }
static void expect_then_ok(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    assert(count == 2);
    check(0, cmd, data, len);
    check(1, 0, NULL, 0);
    count = 0;
}

static void test_select_and_discovery(void)
{
    unsigned char eir[39];
    memset(eir, 0x55, sizeof(eir));

    /* 同是 08，帧校验错时连分发都不能进入。校验正确但缺少模式字节时
     * 应由 car_cmd_dispatch 回 01 05。两次失败都不能改变上电默认模式。 */
    unsigned char bad_frame[CAR_FRAME_OVERHEAD + 1];
    unsigned short size = car_frame_pack(bad_frame, sizeof(bad_frame), 0x08,
                                         (unsigned char[]){4}, 1);
    assert(size == sizeof(bad_frame));
    bad_frame[size - 1] ^= 1;
    car_app_receive(bad_frame, size);
    assert(!count);
    request(0x08, NULL, 0);
    expect(0x01, (unsigned char[]){0x05}, 1);
    request(0x08, (unsigned char[]){0}, 1);
    assert(!count);

    /* 模拟海奇先上电。先记下模式和开关，等协议栈 READY 才发布服务。 */
    request(0x08, (unsigned char[]){1}, 1);
    expect_ok();
    request(0x08, (unsigned char[]){1}, 1);
    assert(count == 0);
    request(0x08, (unsigned char[]){0xff}, 1);
    expect(1, (unsigned char[]){2}, 1);
    request(0x08, (unsigned char[]){1}, 1);
    assert(count == 0); /* 不支持的模式不得改变已选的 CarPlay */
    request(0x02, NULL, 0);
    expect_ok();
    assert(!started && !scanning && !add_data_2_eir(eir));
    event(CP_READY, NULL, NULL, 0);
    assert(!scanning && scan_calls == 1);
    advance(9);
    assert(scan_calls == 1);
    advance(1);
    assert(scan_calls == 3);
    assert(!count && started && scanning && saved.opened);

    /* 以相邻字节作边界哨兵，确保 EIR 只追加 37 字节。第二个 UUID 反序，
     * 第一个与 C0 同序。SDP 服务列表和协议描述中的 FF 必须一致。 */
    assert(add_data_2_eir(eir + 1) == 37 && eir[0] == 0x55 && eir[38] == 0x55);
    assert(!memcmp(eir + 1, (unsigned char[]){2, 0x0a, 3, 33, 0x06}, 5));
    assert(!memcmp(eir + 6, service_uuid, 16));
    for (unsigned int i = 0; i < 16; ++i) {
        assert(eir[22 + i] == local_uuid[15 - i]);
    }
    assert(!memcmp(cp_sdp_record + 7, (unsigned char[]){0, 1, 0, 0x11}, 4));
    assert(!memcmp(cp_sdp_record + 18, local_uuid, 16));
    assert(cp_sdp_record[53] == 0x0a);
    assert(!memcmp(cp_sdp_record + 64, local_uuid, 16));
}

static void br_up(unsigned char reconnect)
{
    unsigned int previous_hid = hid_requests;
    event(CP_BR_UP, phone, &reconnect, 1);
    assert(hid_requests == previous_hid + (company == 1 && cp_selected_mode() != CP_MODE_HICAR));
    expect(0x06, (unsigned char[]){1}, 1);
    event(CP_COMPANY, phone, &company, 1);
    assert(!count);
}
static void br_down(void)
{
    event(CP_BR_DOWN, phone, NULL, 0);
    expect(0x06, (unsigned char[]){0}, 1);
}
/* 协议栈回调内的数据只在本次调用有效。模拟原内存复用、两个长包占满、
 * 短通知穿插、重新分配，任何时候都不能在回调中直接写 UART。 */
static void test_reports(void)
{
    unsigned char record[770] = {7};
    unsigned char status[] = {1, 2};
    assert(cp_post_report(0xdb, NULL, 1) < 0);
    assert(cp_post_report(0xd7, record, 771) < 0);
    assert(cp_post_report(0xd7, record, 770) == 0);
    assert(cp_post_report(0xdb, status, 2) == 0);
    status[1] = 0;
    record[0] = 8;
    assert(cp_post_report(0xd9, record, 770) == 0);
    assert(cp_post_report(0xd7, record, 33) < 0);
    assert(!count);
    cp_poll();
    assert(count == 3);
    record[0] = 7;
    check(0, 0xd7, record, 770);
    check(1, 0xdb, (unsigned char[]){1, 2}, 2);
    record[0] = 8;
    check(2, 0xd9, record, 770);
    count = 0;
    assert(!cp_post_report(0xe1, record, 386));
    cp_poll();
    expect(0xe1, record, 386);
    /* 20 条 60 字节的通讯录连续回调不能因两块长包区提前丢帧。 */
    for (unsigned int i = 0; i < 20; i++) {
        record[0] = i;
        assert(!cp_post_report(0xd7, record, 60));
    }
    for (unsigned int i = 0; i < 10; i++) {
        cp_poll();
        assert(count == 2 && replies[0].data[0] == 2*i && replies[1].data[0] == 2*i+1);
        count = 0;
        if (i == 4) {
            /* 尾部不够，重用刚释放的开头。 */
            record[0] = 20;
            assert(!cp_post_report_then_ok(0xd7, record, 386));
        }
    }
    cp_poll();
    expect_then_ok(0xd7, record, 386);
    unsigned char time[8] = {0};
    assert(!cp_post_report(0xef, time, 8));
    cp_poll();
    expect_then_ok(0xef, time, 8);
    time[0] = 1;
    assert(!cp_post_report(0xef, time, 8));
    cp_poll();
    expect(0xef, time, 8);
    assert(!cp_post_report(0xf3, time, 4));
    cp_poll();
    expect_then_ok(0xf3, time, 4);
}

static void test_media_frames(void)
{
    request(0xd2, (unsigned char[]){10}, 1);
    assert(media_op == USER_CTRL_HFP_CALL_SET_VOLUME);
    expect_ok();
    request(0xdd, (unsigned char[]){1}, 1);
    assert(media_op == USER_CTRL_HFP_CALL_ANSWER);
    expect_ok();
    request(0xe0, (unsigned char[]){1}, 1);
    expect_ok();
    request(0xf2, NULL, 0);
    assert(!count && media_op == USER_CTRL_AVCTP_OPID_GET_PLAY_TIME);
    car_media_music(0x10, 125000, NULL, 0);
    car_media_music(0x11, 1000, NULL, 0);
    assert(!count);
    cp_poll();
    expect_then_ok(0xf3, (unsigned char[]){125, 0, 1, 0}, 4);
    request(0xd6, NULL, 0);
    assert(!count && media_op == USER_CTRL_PBAP_READ_ALL);
    car_media_phonebook(255, (const unsigned char *)"close", NULL, NULL);
    assert(!count);
    cp_poll();
    expect_then_ok(0xd7, (unsigned char[]){255,255,5,'c','l','o','s','e',0,0}, 10);
    request(0xe0, (unsigned char[]){0}, 1);
    expect_ok();
}

static void test_local_name(void)
{
    unsigned char full[32];
    unsigned char invalid = 5;
    memset(full, 'A', sizeof(full));
    unsigned int scans = scan_calls;
    request(0xc3, (const unsigned char *)"CAR", 3);
    expect(1, &invalid, 1);
    request(0xc3, full, 32);
    expect(1, &invalid, 1);
    request(0xc3, (unsigned char[]){1, 0, 2}, 3);
    expect(1, &invalid, 1);
    assert(scans == scan_calls);
    request(0xc3, (const unsigned char *)"CARS", 4);
    expect_ok();
    assert(scanning && scan_calls == scans + 2);
    fail_write = 1;
    request(0xc3, full, 31);
    expect(1, &invalid, 1);
    assert(scanning);
    fail_write = 0;
    request(0xc4, NULL, 0);
    expect_then_ok(0xc5, (const unsigned char *)"CARS", 4);
    full[31] = 0;
    request(0xc3, full, 32);
    expect_ok();
    request(0xc4, NULL, 0);
    expect_then_ok(0xc5, full, 31);
    request(0xc3, (const unsigned char *)"CAR", 3);
    expect_ok();
}

static void test_incoming(void)
{
    unsigned char name[] = "Test iPhone";
    br_up(0);
    assert(reads == 1);
    /* 模拟协议栈回调一返回就释放或复用名称缓冲。CB、CA 都应使用原始字节序。 */
    cp_post(CP_NAME, phone, name, sizeof(name) - 1);
    memset(name, 0, sizeof(name));
    cp_poll();
    expect_then_ok(0xcb, phone, 6);
    check_phone(saved.mac);
    request(0xc6, NULL, 0);
    expect_then_ok(0xc7, (const unsigned char *)"Test iPhone", sizeof(name) - 1);
    request(0xca, NULL, 0);
    expect_then_ok(0xcb, phone, 6);
    advance(1100);
    assert(!queries); /* 新配对由手机发起 SPP，不能抢先反向连接 */
    request(0xc1, phone, sizeof(phone));
    expect_ok(); /* AC695 未连通时也应答，数据不能积存到下一会话 */
    event(CP_SPP_UP, phone, NULL, 0);
    expect(0xc0, service_uuid, 16);
    assert(bound && saved.auto_connect && !accepted_len);
}

static void test_stream(void)
{
    unsigned char sample[1648], temporary[1648];
    for (unsigned int i = 0; i < sizeof(sample); i++) {
        sample[i] = (unsigned char)(i * 37 + i / 256);
    }
    sample[0] = 0xac;
    sample[1] = 0x69;
    /* C1 原样送手机，连同步字和 NUL 也属于载荷，无前置通道号。 */
    request(0xc1, sample, 17);
    expect_ok();
    assert(accepted_len == 17 && !memcmp(accepted, sample, 17));
    event(CP_SPP_WAKE, NULL, NULL, 0);

    accepted_len = 0;
    busy_after_first = 1;
    request(0xc1, sample, 1526);
    expect_ok();
    assert(busy_count && accepted_len && accepted_len < 1526);
    /* 在 SPP 忙时用另一帧写满 UART 解析缓冲，检验稍后续发的数据已单独保存。 */
    memset(temporary, 0x55, sizeof(temporary));
    request(0xca, temporary, 1526);
    assert(!count); /* 普通查询超长静默，不能破坏在途的 1526 字节 C1。 */
    request(0x08, temporary, 1025);
    assert(!count && cp_sdp_mode() == CP_MODE_CARPLAY);
    request(0xca, temporary, 1024);
    expect_then_ok(0xcb, phone, 6);
    busy_after_first = 0;
    event(CP_SPP_WAKE, NULL, NULL, 0);
    advance(100);
    assert(accepted_len == 1526 && !memcmp(accepted, sample, 1526));
    event(CP_SPP_WAKE, NULL, NULL, 0);
    event(CP_SPP_WAKE, NULL, NULL, 0);
    assert(!count && accepted_len == 1526);

    /* 两个最大 C1 各为 512、512、502 三片。即使下层 send 一直返回成功，
     * 允许同时在途的也只有三片。没有完成通知时定时轮询不应提交第四片。 */
    accepted_len = 0;
    request(0xc1, sample, 1526);
    expect_ok();
    request(0xc1, sample + 1, 1526);
    expect_ok();
    advance(100);
    assert(accepted_len == 1526 && !memcmp(accepted, sample, 1526));
    for (unsigned int i = 1; i <= 3; ++i) {
        event(CP_SPP_WAKE, NULL, NULL, 0);
        unsigned int n = i == 3 ? 1526 : i * 512;
        assert(accepted_len == 1526 + n && !memcmp(accepted + 1526, sample + 1, n));
    }

    /* 手机一次提交 1648 字节，必须在回调返回前复制，在 UART 上分为两帧。
     * 手动覆盖原始数据，同时核对两个边界，不容许截断、重复、插入通道号或 00。 */
    memcpy(temporary, sample, sizeof(sample));
    cp_post(CP_SPP_DATA, phone, temporary, sizeof(temporary));
    memset(temporary, 0, sizeof(temporary));
    assert(!count);
    cp_poll();
    assert(count == 2);
    check(0, 0xc2, sample, 1526);
    check(1, 0xc2, sample + 1526, 122);
    count = 0;
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    /* 仅 RFCOMM 断开，D0 仍应答经典蓝牙已连接。HCI 断开才切到 03。 */
    request(0xd0, NULL, 0);
    expect(0xd1, (unsigned char[]){2}, 1);
    br_down();
    request(0xd0, NULL, 0);
    expect(0xd1, (unsigned char[]){3}, 1);
}

/* 故障注入只验证诊断路径。首包不可重试时，本地先请求关闭，仍按协议
 * 回 00。直到真正收到 SPP_DOWN 才上报 CF，经典蓝牙继续保持。 */
static void test_first_tx_failure(void)
{
    unsigned int before = local_closes;
    br_up(0);
    event(CP_SPP_UP, phone, NULL, 0);
    expect(0xc0, service_uuid, 16);
    advance(302);
    fail_first_tx = 1;
    request(0xc1, (unsigned char[6]){0}, 6);
    fail_first_tx = 0;
    expect_ok();
    assert(local_closes == before + 1);
    advance(4);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    assert(cp_br_connected());
    br_down();
}

static void test_reconnect(unsigned char cmd, unsigned char vendor)
{
    unsigned int previous_pages = pages, previous_queries = queries;
    company = vendor;
    request(cmd, NULL, 0);
    expect_ok();
    assert(pages == previous_pages + 1);
    assert(queries == previous_queries);
    br_up(1);
    advance(999);
    assert(queries == previous_queries);
    advance(1);
    if (vendor == 2) {
        previous_queries++;
        assert(queries == previous_queries);
        event(CP_SPP_UP, phone, NULL, 0);
        expect(0xc0, service_uuid, 16);
        advance(2000);
        assert(queries == previous_queries);
        event(CP_SPP_DOWN, phone, NULL, 0);
        expect(0xcf, NULL, 0);
    } else {
        advance(2000);
        assert(queries == previous_queries);
    }
    unsigned int previous_drops = drops;
    request(0xcc, NULL, 0);
    expect_ok();
    assert(drops == previous_drops + 1);
    br_down();
    previous_queries = queries;
    advance(2000);
    assert(queries == previous_queries);
}

static void test_deadline(void)
{
    /* SDK 首次拒绝普通寻呼，跨计时翻转后自动重试，重复命令不打断。 */
    now_ms = UINT_MAX - 499u;
    unsigned int before = queries, plain = pages, cancelled = cancels;
    company = 2;
    page_rc = 5;
    request(0xd5, NULL, 0);
    expect_ok();
    advance(9999);
    assert(queries == before && pages == plain + 1 && cancels == cancelled);
    page_rc = 0;
    advance(1);
    request(0x02, NULL, 0);
    expect_ok();
    request(0xd5, NULL, 0);
    expect_ok();
    assert(queries == before && pages == plain + 2 && cancels == cancelled);
    br_up(1);
    event(CP_SDP_MISS, NULL, NULL, 0);
    for (unsigned int sec = 0; sec <= 60; ++sec) {
        advance(1000);
        assert(!count && queries == before + (sec < 59 ? sec + 1 : 59) && pages == plain + 2);
    }
    br_down();
}

/* 重放实机厂商通知与按地址查询不一致的情况。两种先后顺序下，
 * iPhone 都要能被动接入。回连时只发普通寻呼。 */
static void test_company_order(void)
{
    const unsigned char notice = 1, incoming = 0, reconnect = 1;
    const unsigned char old[6] = {9, 8, 7, 6, 5, 4};
    unsigned int before = local_closes, fe = queries;
    company = 2;
    for (int early = 0; early <= 1; ++early) {
        if (early) {
            event(CP_COMPANY, phone, &notice, 1);
        }
        event(CP_BR_UP, phone, &incoming, 1);
        expect(0x06, (unsigned char[]){1}, 1);
        if (!early) {
            advance(37);
            event(CP_COMPANY, phone, &notice, 1);
        }
        /* 已识别苹果后，模拟一次无地址通知和暂时读不到 VM 的情况。 */
        company = 0;
        event(CP_COMPANY, NULL, &notice, 1);
        company = 2;
        event(CP_COMPANY, old, &notice, 1);
        advance(147);
        event(CP_SPP_UP, phone, NULL, 0);
        assert(local_closes == before && bound);
        expect(0xc0, service_uuid, 16);
        event(CP_SPP_DOWN, phone, NULL, 0);
        expect(0xcf, NULL, 0);
        br_down();
    }
    request(0xd5, NULL, 0);
    expect_ok();
    unsigned int previous_hid = hid_requests;
    event(CP_BR_UP, phone, &reconnect, 1);
    assert(hid_requests == previous_hid + (company == 1 && cp_selected_mode() != CP_MODE_HICAR));
    expect(0x06, (unsigned char[]){1}, 1);
    event(CP_COMPANY, phone, &notice, 1);
    advance(1000);
    assert(queries == fe + 1);
    br_down();

    /* 连接初期厂商未知，事件到来时 VM 已更新，应重新读取并正常入连。 */
    company = 0;
    event(CP_BR_UP, phone, &incoming, 1);
    expect(0x06, (unsigned char[]){1}, 1);
    company = 2;
    event(CP_COMPANY, phone, &notice, 1);
    event(CP_SPP_UP, phone, NULL, 0);
    expect(0xc0, service_uuid, 16);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    br_down();

    /* 确保新的连接不会继承苹果判定。非苹果设备不能靠一条事件通过过滤。 */
    company = 1;
    event(CP_BR_UP, phone, &incoming, 1);
    expect(0x06, (unsigned char[]){1}, 1);
    event(CP_COMPANY, phone, (unsigned char[]){2}, 1);
    event(CP_SPP_UP, phone, NULL, 0);
    assert(!count && !bound && local_closes == before + 1);
    br_down();
    company = 2;
}

static void test_late_events(void)
{
    /* 不同地址的旧连接可能迟到，不能更新名字、转发字节或断开当前手机。 */
    static const unsigned char old[6] = {9, 8, 7, 6, 5, 4};
    br_up(0);
    event(CP_SPP_UP, phone, NULL, 0);
    expect(0xc0, service_uuid, 16);
    event(CP_NAME, old, old, sizeof(old));
    event(CP_SPP_DATA, old, old, sizeof(old));
    event(CP_SPP_DOWN, old, NULL, 0);
    event(CP_BR_DOWN, old, NULL, 0);
    assert(!count && bound);
    request(0xd0, NULL, 0);
    expect(0xd1, (unsigned char[]){2}, 1);
    /* 上轮结束时有三个在途分片。断开后额度须重置，新一轮可以直接发送。 */
    accepted_len = 0;
    request(0xc1, phone, sizeof(phone));
    expect_ok();
    assert(accepted_len == sizeof(phone) && !memcmp(accepted, phone, sizeof(phone)));
    /* HCI 先断时先上报 CF，再上报 06 00。补到的 SPP_DOWN 不再重复上报。 */
    event(CP_BR_DOWN, phone, NULL, 0);
    assert(count == 2 && !bound);
    check(0, 0xcf, NULL, 0);
    check(1, 0x06, (unsigned char[]){0}, 1);
    count = 0;
    event(CP_SPP_DOWN, phone, NULL, 0);
    assert(!count);
}

/* 重放 COM18 的开机 0x20，分别验证 BR 建链后识别出苹果和仍未命中缓存。
 * 两种情况都应只发一次普通寻呼，等待实际 SPP_UP 后才上报 C0。 */
static void test_br_company_cache_miss(unsigned char after_br)
{
    unsigned int before = queries, plain = pages;
    company = 0x20;
    request(0x02, NULL, 0);
    expect_ok();
    assert(queries == before && pages == plain + 1);
    company = after_br;
    br_up(1);
    request(0xd5, NULL, 0);
    expect_ok();
    advance(5000);
    assert(!count && queries == before + (after_br == 2) && pages == plain + 1);
    event(CP_SPP_UP, phone, NULL, 0);
    expect(0xc0, service_uuid, 16);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    br_down();
}

static void test_early_disconnect(void)
{
    /* 重放 0x13 早断。先排除别的手机，再验证 D5 立即恢复、无需取消旧寻呼。
     * 第二次断开没有 D5，监听 10 秒后自动重试。 */
    unsigned int before = queries, plain = pages, cancelled = cancels;
    const unsigned char reason = 0x13, other[6] = {9, 8, 7, 6, 5, 4};
    company = 0x20;
    request(0x02, NULL, 0);
    expect_ok();
    advance(4600);
    event(CP_BR_DOWN, other, &reason, 1);
    request(0x02, NULL, 0);
    expect_ok();
    assert(pages == plain + 1 && cancels == cancelled);
    event(CP_BR_DOWN, phone, &reason, 1);
    assert(!count && scanning && !cp_br_connected());
    advance(1330);
    request(0xd5, NULL, 0);
    expect_ok();
    assert(pages == plain + 2 && cancels == cancelled);
    event(CP_BR_DOWN, phone, &reason, 1);
    advance(9999);
    assert(!count && pages == plain + 2);
    advance(1);
    assert(pages == plain + 3 && queries == before && cancels == cancelled);
    company = 2;
    br_up(1);
    event(CP_A2DP_UP, phone, NULL, 0);
    assert(!count && cp_br_connected());
    br_down();
}

static void test_page_schedule(void)
{
    /* 02 读出已存手机，等待 6 秒未连接后取消寻呼，让手机主动连 10 秒。
     * 验证 HCI 明确报告寻呼超时会停止整个循环，保留可发现状态。 */
    company = 1; /* 非苹果手机保留普通寻呼 */
    unsigned int before = pages, previous = cancels;
    request(0x02, NULL, 0);
    expect_ok();
    assert(scanning && pages == before + 1);
    advance(5999);
    assert(cancels == previous);
    advance(1);
    assert(cancels == previous + 1 && scanning);
    advance(9999);
    assert(pages == before + 1);
    advance(1);
    assert(pages == before + 2);
    event(CP_PAGE_TIMEOUT, phone, NULL, 0);
    advance(20000);
    advance(20000);
    assert(scanning && pages == before + 2);
}

static void test_fast_reopen(void)
{
    /* 旧 BR 尚未断开时主控紧接着发 02。不能对仍在线的手机重复寻呼，
     * 也不能因为随后收到旧的 DOWN，丢掉新一轮主动回连许可。 */
    unsigned int previous = pages, before = queries;
    company = 2;
    br_up(0);
    request(0x03, NULL, 0);
    expect_ok();
    request(0x02, NULL, 0);
    expect_ok();
    assert(pages == previous && !scanning);
    br_down();
    assert(pages == previous + 1 && queries == before && scanning);
    br_up(1);
    advance(1000);
    assert(queries == before + 1);
    br_down();
}

static void test_overflow(void)
{
    unsigned int previous = drops;
    /* 模拟 BR 已就绪但 UART 尚未来得及处理 SPP_UP。连续送 5 个数据包，
     * 前四个已缓存应按序转发，第五个超过容量，不能跨过它继续透传。 */
    br_up(0);
    cp_post(CP_SPP_UP, phone, NULL, 0);
    for (unsigned char i = 0; i < 5; ++i) {
        cp_post(CP_SPP_DATA, phone, &i, 1);
    }
    cp_poll();
    assert(count == 3);
    check(0, 0xc0, service_uuid, 16);
    check(1, 0xc2, (unsigned char[]){0}, 1);
    check(2, 0xc2, (unsigned char[]){1}, 1);
    count = 0;
    cp_poll();
    assert(count == 2 && drops == previous + 1);
    check(0, 0xc2, (unsigned char[]){2}, 1);
    check(1, 0xc2, (unsigned char[]){3}, 1);
    count = 0;
    event(CP_SPP_DATA, phone, phone, 6);
    assert(!count);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    br_down();
}

/* 每次切换都从真实串口分发入口进入。模式与回复取自量产代码的字面值，
 * 这样即使产品枚举被误改，测试也能发现主控选错服务。 */
static void select_mode(unsigned char mode)
{
    request(0x08, &mode, 1);
    expect_ok();
}

static void check_android_service(const unsigned char *uuid)
{
    unsigned char eir[39];
    memset(eir, 0x55, sizeof(eir));
    assert(scanning && started);
    assert(add_data_2_eir(eir + 1) == 21);
    assert(eir[0] == 0x55 && eir[22] == 0x55);
    assert(!memcmp(eir + 1, (unsigned char[]){2, 0x0a, 3, 17, 6}, 5));
    assert(!memcmp(eir + 6, uuid, 16));
    /* 记录句柄、通道和两个嵌入字段同时检查，不能只切换广播中的 UUID。 */
    assert(!memcmp(cp_sdp_record + 7, (unsigned char[]){0, 1, 0, 0x11}, 4));
    assert(cp_sdp_record[53] == 0x0a && !memcmp(cp_sdp_record + 18, uuid, 16));
    assert(!memcmp(cp_sdp_record + 64, uuid, 16));
}

static void check_single_stream(const unsigned char *uuid)
{
    /* 仅真实 SPP_UP 触发一次 C0。首字节刻意取 0x0A，避免误走双通道解包。 */
    static const unsigned char sample[] = {0x0a, 0x00, 0xac, 0x69, 0xff};
    event(CP_SPP_UP, phone, NULL, 0);
    expect(0xc0, uuid, 16);
    event(CP_SPP_UP, phone, NULL, 0);
    assert(!count && bound);
    accepted_len = 0;
    request(0xc1, sample, sizeof(sample));
    expect_ok();
    assert(accepted_len == sizeof(sample) && !memcmp(accepted, sample, sizeof(sample)));
    event(CP_SPP_WAKE, NULL, NULL, 0);
    event(CP_SPP_DATA, phone, sample, sizeof(sample));
    expect(0xc2, sample, sizeof(sample));
}

static void test_android_auto(void)
{
    unsigned int before = queries, previous = drops;
    select_mode(2);
    check_android_service(aa_uuid);
    /* 模拟 BR67 尚未初始化、限速、连接已满和队列满。均不能在 6 秒
     * 后发出取消未入队请求的命令，下一条 02 可以提前重新申请。 */
    unsigned int cancelled = cancels;
    const int errors[] = {1, 4, 5, 6};
    for (unsigned int i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i) {
        page_rc = errors[i];
        request(0x02, NULL, 0);
        expect_ok();
        advance(6000);
        assert(scanning && cancels == cancelled);
    }
    page_rc = 0;
    /* Android Auto 即便有上次保存的地址、回连标志和 A2DP，仍等手机入连。
     * 先用苹果厂商值验证不会启动 FE 查询，再模拟实际安卓设备的厂商通知。 */
    company = 2;
    request(0x02, NULL, 0);
    expect_ok();
    br_up(1);
    event(CP_A2DP_UP, phone, NULL, 0);
    advance(1000);
    advance(1500);
    company = 3;
    event(CP_COMPANY, phone, &company, 1);
    check_single_stream(aa_uuid);
    request(0x08, (unsigned char[]){2}, 1);
    assert(!count && bound && drops == previous);
    request(0x08, (unsigned char[]){0xff}, 1);
    expect(1, (unsigned char[]){2}, 1);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    advance(65000);
    assert(!carlife_queries && queries == before && drops == previous);
    br_down();
}

static void test_carlife(void)
{
    static const unsigned char other[6] = {0x21, 0, 0x43, 0x65, 0x87, 0xaa};
    select_mode(3);
    check_android_service(carlife_uuid);
    company = 1;
    br_up(0);
    event(CP_A2DP_UP, other, NULL, 0);
    advance(3000);
    assert(!carlife_queries); /* BR 建链或别的手机的 A2DP 均不能启动查询。 */
    now_ms = UINT_MAX - 750u;
    event(CP_A2DP_UP, phone, NULL, 0);
    advance(1000);
    event(CP_A2DP_UP, phone, NULL, 0);
    request(0x08, (unsigned char[]){3}, 1);
    advance(499);
    assert(!carlife_queries);
    sdp_busy = 1;
    advance(1);
    assert(carlife_queries == 1);
    sdp_busy = 0;
    advance(1499);
    assert(carlife_queries == 1);
    advance(1);
    event(CP_SDP_MISS, NULL, NULL, 0);
    assert(carlife_queries == 2 && !count);
    /* 保持 1.5 秒的周期超过一分钟，验证不会套用苹果的 60 秒截止时间。 */
    for (unsigned int n = 3; n <= 42; ++n) {
        advance(1500);
        assert(carlife_queries == n);
    }
    check_single_stream(carlife_uuid);
    event(CP_A2DP_UP, phone, NULL, 0);
    advance(3000);
    assert(carlife_queries == 42);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    advance(1499);
    assert(carlife_queries == 42 && cp_br_connected());
    advance(1);
    assert(carlife_queries == 43);
    br_down();
    event(CP_SDP_MISS, NULL, NULL, 0);
    advance(3000);
    assert(carlife_queries == 43);
}

static void test_switch_online(void)
{
    unsigned char eir[37];
    unsigned int before = carlife_queries, previous = drops;
    /* CarLife 也允许手机先发起连接。真实 HCI 尚未断开时连续切两次模式，
     * 只请求一次断开，不提前广播，旧 C2 和新的 C1 均不得越过切换边界。 */
    br_up(0);
    check_single_stream(carlife_uuid);
    busy_drop = 1;
    select_mode(1);
    assert(!scanning && !add_data_2_eir(eir) && drops == previous);
    select_mode(2);
    advance(10);
    assert(!scanning && !add_data_2_eir(eir) && drops == previous + 1);
    event(CP_SPP_DATA, phone, phone, 6);
    accepted_len = 0;
    request(0xc1, phone, 6);
    expect_ok();
    assert(!accepted_len);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    event(CP_SPP_UP, phone, NULL, 0);
    assert(!count && !bound);
    br_down();
    check_android_service(aa_uuid);
    advance(3000);
    assert(carlife_queries == before);

    /* 反向验证正在等待查询的 CarLife 切到苹果。HCI 断开后恢复 FF 服务，
     * 读到的 EIR、主动连接和 C0 均应回到第二阶段的苹果行为。 */
    select_mode(3);
    br_up(0);
    event(CP_A2DP_UP, phone, NULL, 0);
    advance(1499);
    select_mode(1);
    advance(1500);
    assert(carlife_queries == before && !add_data_2_eir(eir));
    br_down();
    assert(scanning && add_data_2_eir(eir) == 37 && !memcmp(eir + 5, service_uuid, 16));
    assert(!memcmp(cp_sdp_record + 18, local_uuid, 16));
    assert(!memcmp(cp_sdp_record + 64, local_uuid, 16));
    test_reconnect(0xcd, 2);
}

static void test_queued_old_link(void)
{
    unsigned int previous = drops, before = carlife_queries;
    /* 旧苹果事件已入队，但 UART 正在处理下一条 08，先切完 CarLife 才轮到
     * 消费旧队列。即便同一地址和通道，也不能给海奇误报 06 01 或 CarLife C0。 */
    cp_post(CP_BR_UP, phone, (unsigned char[]){0}, 1);
    cp_post(CP_SPP_UP, phone, NULL, 0);
    cp_post(CP_SPP_DATA, phone, phone, 6);
    select_mode(3);
    assert(!cp_br_connected() && !bound && drops == previous + 1);
    event(CP_BR_DOWN, phone, NULL, 0);
    check_android_service(carlife_uuid);

    /* 真正的新连接能正常计时。03 关闭后同值 08 仍保持静默，必须发 02。
     * 关闭阶段补到的 A2DP 与 SDP 失败都不能使旧查询复活。 */
    br_up(0);
    event(CP_A2DP_UP, phone, NULL, 0);
    advance(1499);
    request(0x03, NULL, 0);
    expect_ok();
    event(CP_A2DP_UP, phone, NULL, 0);
    event(CP_SDP_MISS, NULL, NULL, 0);
    br_down();
    request(0x08, (unsigned char[]){3}, 1);
    advance(3000);
    assert(carlife_queries == before && !scanning && cp_sdp_mode() == CP_SDP_HIDDEN);
    request(0x02, NULL, 0);
    expect_ok();
    check_android_service(carlife_uuid);
    select_mode(1);
}

/* HiCar 的固定期望逐字节取自 AC695。服务顺序与实际建链顺序是两回事。 */
static const unsigned char fe35[16] = {
    0, 0, 0xfe, 0x35, 0, 0, 0x10, 0, 0x80, 0, 0, 0x80, 0x5f, 0x9b, 0x34, 0xfb
};
static const unsigned char fe36[16] = {
    0, 0, 0xfe, 0x36, 0, 0, 0x10, 0, 0x80, 0, 0, 0x80, 0x5f, 0x9b, 0x34, 0xfb
};

static void check_hicar_service(void)
{
    unsigned char eir[39];
    memset(eir, 0x55, sizeof(eir));
    assert(scanning && started == 2 && cp_sdp_mode() == 4);
    assert(add_data_2_eir(eir + 1) == 37 && eir[0] == 0x55 && eir[38] == 0x55);
    assert(!memcmp(eir + 1, (unsigned char[]){2, 0x0a, 3, 33, 6}, 5));
    assert(!memcmp(eir + 6, fe35, 16) && !memcmp(eir + 22, fe36, 16));
    /* 两路 SDP 的句柄、local_id、服务类别和描述必须各自匹配。 */
    for (unsigned int i = 0; i < 2; ++i) {
        const unsigned char *record = i ? cp_sdp_record_b : cp_sdp_record;
        const unsigned char *uuid = i ? fe36 : fe35;
        assert(record[10] == 0x11 + i && record[53] == 0x0a + i);
        assert(!memcmp(record + 18, uuid, 16) && !memcmp(record + 64, uuid, 16));
    }
}

static void hicar_event(unsigned char ch, enum cp_event type, const unsigned char *data,
                        unsigned short len)
{
    assert(!count);
    cp_post_channel(ch, type, type == CP_SPP_WAKE ? NULL : phone, data, len);
    assert(!count && !locked);
    cp_poll();
}

static void hicar_up(unsigned char ch)
{
    unsigned char report[17];
    report[0] = ch ? 0x0b : 0x0a;
    memcpy(report + 1, ch ? fe36 : fe35, 16);
    hicar_event(ch, CP_SPP_UP, NULL, 0);
    expect(0x0a, report, sizeof(report));
}

static void test_hicar_control(void)
{
    unsigned char invalid[] = {0, 1};
    unsigned char frame[16];
    unsigned int before = pages, apple = queries, life = carlife_queries;
    /* 空 FA、多字节、选择值错误都优先回格式错误。合法参数才检查模式和 BR。 */
    request(0xfa, NULL, 0);
    expect(1, (unsigned char[]){4}, 1);
    request(0xfa, invalid, sizeof(invalid));
    expect(1, (unsigned char[]){4}, 1);
    request(0xfa, (unsigned char[]){0x0a}, 1);
    expect(1, (unsigned char[]){4}, 1);
    request(0xfa, (unsigned char[]){1}, 1);
    expect(1, (unsigned char[]){6}, 1);

    fail_b = 1;
    request(0x08, (unsigned char[]){4}, 1);
    expect(1, (unsigned char[]){2}, 1);
    assert(cp_sdp_mode() == CP_SDP_HIDDEN && !scanning && started == 1);
    fail_b = 0;
    select_mode(4);
    check_hicar_service();
    request(0x08, (unsigned char[]){4}, 1);
    assert(!count);
    request(0xfa, (unsigned char[]){0}, 1);
    expect(1, (unsigned char[]){5}, 1);
    /* 已保存有效地址时 02 仍不主动寻呼，D5 只寻呼 BR，不代发两路 SDP。 */
    request(0x02, NULL, 0);
    expect_ok();
    assert(pages == before);
    request(0xd5, NULL, 0);
    expect_ok();
    assert(pages == before + 1);
    br_up(1);
    event(CP_A2DP_UP, phone, NULL, 0);
    advance(1500);
    advance(6000);
    advance(61000);
    assert(!hicar_queries[0] && !hicar_queries[1] && queries == apple && carlife_queries == life);

    /* 校验损坏的帧绝不能当作通道控制指令，格式正确后才发起一次真实请求。 */
    unsigned short size = car_frame_pack(frame, sizeof(frame), 0xfa, invalid, 1);
    frame[size - 1] ^= 1;
    car_app_receive(frame, size);
    cp_poll();
    expect(0x01, (unsigned char[]){0x01}, 1);
    assert(!hicar_queries[0] && !hicar_queries[1]);
    request(0xfa, (unsigned char[]){0}, 1);
    expect_ok();
    assert(hicar_queries[0] == 1 && !hicar_queries[1] && !bound);
    event(CP_SDP_MISS, NULL, NULL, 0);
    advance(10000);
    assert(hicar_queries[0] == 1 && !hicar_queries[1]);

    /* 海奇可以先建 FE36。SDK 忙时按量产包装函数回 OK，模块不会缓存该请求。
     * 再次 FA 必须由海奇下发，之后即使先来了手机主动的 FE35 也应按句柄上报。 */
    sdp_busy = 1;
    request(0xfa, (unsigned char[]){1}, 1);
    expect_ok();
    sdp_busy = 0;
    advance(5000);
    assert(hicar_queries[1] == 1 && !bound && !bound_b);
    request(0xfa, (unsigned char[]){1}, 1);
    expect_ok();
    hicar_up(1);
    assert(!bound && bound_b && hicar_queries[1] == 2);
    request(0xfa, (unsigned char[]){0}, 1);
    expect_ok();
    assert(hicar_queries[0] == 2 && bound_b && !bound);
    hicar_up(0);
    hicar_event(0, CP_SPP_UP, NULL, 0);
    assert(!count && bound && bound_b);
    unsigned int previous = drops;
    request(0xcc, NULL, 0);
    assert(!count && bound && bound_b && drops == previous && cp_br_connected());
}

static void test_hicar_streams(void)
{
    unsigned char frame[1526], sample[1648], part[1526];
    for (unsigned int i = 0; i < sizeof(sample); ++i) {
        sample[i] = (unsigned char)(i * 31 + i / 256);
    }
    /* 交错发送两个最大 0B，分别去掉首字节。A 占两片、B 先占一片。
     * 只有对应通道的 WAKE 能释放它的分片，任一方向都不得跨通道补发。 */
    accepted_len = accepted_b_len = 0;
    frame[0] = 0x0a;
    memcpy(frame + 1, sample, 1525);
    request(0x0b, frame, sizeof(frame));
    expect_ok();
    frame[0] = 0x0b;
    memcpy(frame + 1, sample + 1, 1525);
    request(0x0b, frame, sizeof(frame));
    expect_ok();
    assert(accepted_len == 1024 && accepted_b_len == 512);
    hicar_event(1, CP_SPP_WAKE, NULL, 0);
    assert(accepted_len == 1024 && accepted_b_len == 1024);
    hicar_event(0, CP_SPP_WAKE, NULL, 0);
    assert(accepted_len == 1525 && accepted_b_len == 1024);
    hicar_event(0, CP_SPP_WAKE, NULL, 0);
    assert(accepted_b_len == 1525);
    assert(!memcmp(accepted, sample, 1525) && !memcmp(accepted_b, sample + 1, 1525));
    hicar_event(0, CP_SPP_WAKE, NULL, 0);
    hicar_event(1, CP_SPP_WAKE, NULL, 0);
    hicar_event(1, CP_SPP_WAKE, NULL, 0);
    request(0x0b, (unsigned char[]){0x0a}, 1);
    assert(!count);
    request(0x0b, (unsigned char[]){0, 0x66}, 2);
    expect_ok();
    assert(accepted_len == 1525 && accepted_b_len == 1525);

    /* 手机上行 1648 字节，检查两段前缀、复制边界和没有额外的 OK。 */
    for (unsigned char ch = 0; ch < 2; ++ch) {
        hicar_event(ch, CP_SPP_DATA, sample, sizeof(sample));
        assert(count == 2);
        part[0] = 0x0a + ch;
        memcpy(part + 1, sample, 1525);
        check(0, 0x0c, part, 1526);
        memcpy(part + 1, sample + 1525, 123);
        check(1, 0x0c, part, 124);
        count = 0;
    }
    advance(10000);
    assert(hicar_queries[0] == 2 && hicar_queries[1] == 2);
}

static void test_hicar_disconnect(void)
{
    /* 断开 FE36 后 FE35 仍在线，模拟两轮握手和旧版的 150/500/2000 ms
     * 触发点。没有新 FA 就不能补连，FE36 的离线数据也不能发往 FE35。 */
    hicar_event(1, CP_SPP_DOWN, NULL, 0);
    expect(0xcf, NULL, 0);
    assert(bound && !bound_b && cp_br_connected());
    accepted_len = accepted_b_len = 0;
    request(0x0b, (unsigned char[]){0x0b, 0x44}, 2);
    expect_ok();
    for (unsigned int i = 0; i < 2; ++i) {
        request(0x0b, (unsigned char[]){0x0a, 0x66}, 2);
        expect_ok();
        hicar_event(0, CP_SPP_WAKE, NULL, 0);
        hicar_event(0, CP_SPP_DATA, phone, 1);
        expect(0x0c, (unsigned char[]){0x0a, 0x21}, 2);
        advance(150);
        advance(500);
        advance(2000);
    }
    assert(accepted_len == 2 && accepted[0] == 0x66 && !accepted_b_len);
    assert(hicar_queries[0] == 2 && hicar_queries[1] == 2);
    /* 手机主动接入保留，随后只断 A。即使 B 先连过，A 也不自动回连。 */
    hicar_up(1);
    hicar_event(0, CP_SPP_DOWN, NULL, 0);
    expect(0xcf, NULL, 0);
    assert(bound_b && !bound);
    advance(6000);
    request(0x0b, (unsigned char[]){0x0b, 0x55}, 2);
    expect_ok();
    assert(accepted_b_len == 1 && accepted_b[0] == 0x55);
    hicar_up(0);
    /* HCI 断开先到，补两次 CF，再上报 06 00，迟到的 DOWN 均不重复上报。 */
    event(CP_BR_DOWN, phone, NULL, 0);
    assert(count == 3 && !bound && !bound_b);
    check(0, 0xcf, NULL, 0);
    check(1, 0xcf, NULL, 0);
    check(2, 0x06, (unsigned char[]){0}, 1);
    count = 0;
    hicar_event(0, CP_SPP_DOWN, NULL, 0);
    hicar_event(1, CP_SPP_DOWN, NULL, 0);
    advance(60000);
    assert(hicar_queries[0] == 2 && hicar_queries[1] == 2);

    /* 切到苹果后 SDK 仍有 B 句柄，但它没有可用服务，禁止错报 C0。 */
    select_mode(1);
    hicar_event(1, CP_SPP_UP, NULL, 0);
    assert(!count && !bound_b && !cp_report_uuid(1, 1));
    assert(!memcmp(cp_sdp_record + 18, local_uuid, 16));
    test_reconnect(0xcd, 2);
}

static void test_hicar_host_order(void)
{
    unsigned int previous = pages;
    /* 海奇常用顺序。先 CD 恢复 BR，等 FA 00 后建 FE35，收到首包也不自动
     * 查询 FE36。只有下一条 FA 01 能启动 B 的查询，原有 A 仍然可用。 */
    select_mode(4);
    request(0xcd, NULL, 0);
    expect_ok();
    assert(pages == previous + 1);
    br_up(1);
    advance(6000);
    assert(hicar_queries[0] == 2 && hicar_queries[1] == 2);
    request(0xfa, (unsigned char[]){0}, 1);
    expect_ok();
    assert(hicar_queries[0] == 3);
    hicar_up(0);
    hicar_event(0, CP_SPP_DATA, phone, 1);
    expect(0x0c, (unsigned char[]){0x0a, 0x21}, 2);
    advance(60000);
    assert(hicar_queries[1] == 2);
    request(0xfa, (unsigned char[]){1}, 1);
    expect_ok();
    assert(hicar_queries[1] == 3 && bound && !bound_b);
    event(CP_SDP_MISS, NULL, NULL, 0);
    advance(10000);
    assert(hicar_queries[1] == 3 && bound);
    request(0xfa, (unsigned char[]){1}, 1);
    expect_ok();
    hicar_up(1);
    assert(hicar_queries[1] == 4 && bound && bound_b);

    /* 在两路仍在线时切走。到达旧 HCI 断开事件之前禁止发布新服务，
     * 拒绝旧 FA，不允许数据或发送完成通知透到下一条会话。 */
    select_mode(1);
    assert(cp_sdp_mode() == CP_SDP_HIDDEN && !scanning);
    request(0xfa, (unsigned char[]){0}, 1);
    expect(1, (unsigned char[]){6}, 1);
    hicar_event(1, CP_SPP_DATA, phone, 6);
    hicar_event(0, CP_SPP_WAKE, NULL, 0);
    hicar_event(0, CP_SPP_DOWN, NULL, 0);
    expect(0xcf, NULL, 0);
    hicar_event(1, CP_SPP_DOWN, NULL, 0);
    expect(0xcf, NULL, 0);
    br_down();
    assert(cp_sdp_mode() == 1 && scanning && !bound && !bound_b);
    assert(hicar_queries[0] == 3 && hicar_queries[1] == 4);
}

static void test_shutdown(void)
{
    unsigned char eir[37];
    unsigned int before = pages;
    unsigned int previous = drops;
    busy_drop = busy_erase = 1;
    request(0xce, NULL, 0);
    expect_ok();
    assert(drops == previous && deletions == 0);
    advance(10);
    assert(drops == previous + 1 && deletions == 0);
    advance(10);
    assert(deletions == 1 && !saved.auto_connect);
    assert(!memcmp(saved.mac, (unsigned char[6]){0}, 6));
    request(0x03, NULL, 0);
    expect_ok();
    assert(!saved.opened && !scanning && !add_data_2_eir(eir));
    request(0x02, NULL, 0);
    expect_ok();
    assert(saved.opened && scanning && add_data_2_eir(eir) == 37);
    assert(pages == before); /* 清除记录后，不能再尝试全零地址或旧手机。 */
    request(0x08, (unsigned char[]){0}, 1);
    expect_ok();
    /* 普通串口没有投屏 UUID 列表，只有 EIR 功率和 SDP 的 1101。 */
    const unsigned char serial_uuid[] = {0,0,0x11,1,0,0,0x10,0,0x80,0,0,0x80,0x5f,0x9b,0x34,0xfb};
    assert(add_data_2_eir(eir) == 3 && !memcmp(eir, (unsigned char[]){2,10,3}, 3));
    assert(!memcmp(cp_sdp_record + 18, serial_uuid, 16));
    assert(!memcmp(cp_sdp_record + 64, serial_uuid, 16));
    request(0x08, (unsigned char[]){5}, 1);
    expect_ok();
    assert(cp_sdp_mode() == CP_MODE_BT && cp_selected_mode() == CP_MODE_BT);
    request(0x08, (unsigned char[]){0}, 1);
    assert(!count);
    br_up(0);
    check_single_stream(serial_uuid);
    event(CP_SPP_DOWN, phone, NULL, 0);
    expect(0xcf, NULL, 0);
    br_down();
    request(0x08, (unsigned char[]){1}, 1);
    expect_ok();
    assert(add_data_2_eir(eir) == 37);
    /* 退出申请来自 app_core。由业务任务释放资源，不能在事件回调内同步等待。 */
    assert(cp_stop_pending());
    cp_poll();
    assert(!cp_stop_pending() && !started && !add_data_2_eir(eir));
    assert(!count && !locked);
}

/* P-001 对照 6951 gx_uart.c 的 process_queue。外层 0B 的数据里恰好有
 * 完整的 A4，后面另接 B7。逐个核对回复才能区分整帧丢弃和逐字节找头。 */
static void test_hicar_checksum(void)
{
    const unsigned char bad[] = {
        0xac, 0x69, 21, 0, 0, 0x0b, 11, 0, 0x0a,
        0xac, 0x69, 10, 0, 0, 0xa4, 0, 0, 0xc3, 1,
        0xd1, 2, /* 正确尾和为 D1 03 */
        0xac, 0x69, 10, 0, 0, 0xb7, 0, 0, 0xd6, 1
    };
    unsigned char burst[11 + sizeof(bad)];
    unsigned char *frame = burst + 11;
    const unsigned char error = 1, offline = 0;

    /* 同一批先收到 08 04，尚未 READY 也应按刚选的模式检查下一帧。 */
    assert(!count && cp_sdp_mode() == CP_SDP_HIDDEN);
    assert(car_frame_pack(burst, 11, 0x08, (unsigned char[]){4}, 1) == 11);
    memcpy(frame, bad, sizeof(bad));
    car_app_receive(burst, sizeof(burst));
    assert(count == 3);
    check(0, 0, NULL, 0);
    check(1, 1, &error, 1);
    check(2, 0xb8, &offline, 1);
    count = 0;

    /* 半帧不报错。收齐后只回一次错误，不执行内嵌查询，B7 照常处理。 */
    for (unsigned int split = 1; split < 21; ++split) {
        car_app_receive(frame, split);
        assert(!count);
        car_app_receive(frame + split, sizeof(bad) - split);
        assert(count == 2);
        check(0, 1, &error, 1);
        check(1, 0xb8, &offline, 1);
        count = 0;
    }
    fail_checksum_reply = 1;
    car_app_receive(frame, sizeof(bad));
    assert(!fail_checksum_reply);
    expect(0xb8, &offline, 1);

    /* 两长度冲突且校验错，报错后逐字节找回 A4，再处理 B7。 */
    frame[6] = 10;
    car_app_receive(frame, sizeof(bad));
    assert(count == 4);
    check(0, 1, &error, 1);
    assert(replies[1].cmd == 0xa5 && replies[1].len);
    check(2, 0, NULL, 0);
    check(3, 0xb8, &offline, 1);
    count = 0;

    /* 仅长度冲突、校验正确：静默丢整帧。合法外层：只回 0B 的 OK。 */
    frame[19] = 0xd0;
    frame[20] = 3;
    car_app_receive(frame, sizeof(bad));
    expect(0xb8, &offline, 1);
    frame[6] = 11;
    frame[19] = 0xd1;
    car_app_receive(frame, sizeof(bad));
    assert(count == 2);
    check(0, 0, NULL, 0);
    check(1, 0xb8, &offline, 1);
    count = 0;

    /* 03 保留 08 选择。连续两个坏帧各报一次，限频只能影响日志。 */
    request(0x03, NULL, 0);
    expect_ok();
    memcpy(frame, bad, sizeof(bad));
    car_app_receive(frame, 21);
    car_app_receive(frame, 21);
    assert(count == 2);
    check(0, 1, &error, 1);
    check(1, 1, &error, 1);
    count = 0;

    /* 同批切回 CarPlay，坏校验不回错误，仍从载荷中找回 A4。 */
    assert(car_frame_pack(burst, 11, 0x08, (unsigned char[]){1}, 1) == 11);
    memcpy(frame, bad, sizeof(bad));
    car_app_receive(burst, sizeof(burst));
    assert(count == 4);
    check(0, 0, NULL, 0);
    assert(replies[1].cmd == 0xa5 && replies[1].len);
    check(2, 0, NULL, 0);
    check(3, 0xb8, &offline, 1);
    count = 0;
    puts("PASS: P-001 HiCar checksum, split, nested A4, B7, short write and mode switch");
}

static void test_android_before_ready(void)
{
    /* 退出后重新进蓝牙模式，模拟主控在栈前连发 08 02、08 03。
     * 只允许发布最后一个选择，并验证上电首选安卓也能创建 SPP 句柄。 */
    select_mode(2);
    select_mode(3);
    assert(!started && cp_sdp_mode() == CP_SDP_HIDDEN);
    event(CP_READY, NULL, NULL, 0);
    check_android_service(carlife_uuid);
    assert(cp_stop_pending());
    cp_poll();
    assert(!started && cp_sdp_mode() == CP_SDP_HIDDEN);
    select_mode(2);
    event(CP_READY, NULL, NULL, 0);
    check_android_service(aa_uuid);
    assert(cp_stop_pending());
    cp_poll();
    assert(!started && cp_sdp_mode() == CP_SDP_HIDDEN && !count && !locked);
}


/* 下层模拟器保留 SDK 收到的指针，不预先复制数据。这样能识别 live 被
 * 提前复用的问题。phase 逐步断言公开地址、参数、两段载荷和使能顺序。 */
static test_hci_cb ble_callback;
static test_read_cb gap_read;
static const unsigned char original_mac[] = {9, 8, 7, 6, 5, 4};
static unsigned char ble_mac[6], *adv_ptr, *rsp_ptr;
static int phase, adv_len, rsp_len, busy_param, busy_off, queue_busy, fail_addr;
static unsigned int starts, stops, le_drops;
void le_device_db_init(void) {}
void hci_event_callback_set(test_hci_cb handler) { ble_callback = handler; }
static test_write_cb gap_write;
static test_hci_cb sm_cb, att_cb;
static unsigned char ccc[0x46], vm[4][512];
static unsigned short vm_len[4];
static unsigned int clear_calls, reports, last_attr, last_len, mtu_payload;
static int fail_vm;

int syscfg_read(unsigned short id, void *dst, unsigned short len)
{
    assert(!locked && id >= 37 && id <= 40);
    unsigned int i = id - 37;
    assert(len >= vm_len[i]);
    memcpy(dst, vm[i], vm_len[i]);
    return vm_len[i];
}
int syscfg_write(unsigned short id, const void *src, unsigned short len)
{
    assert(!locked && id >= 37 && id <= 40 && len <= 512);
    if (fail_vm) {
        return -1;
    }
    memcpy(vm[id - 37], src, len);
    vm_len[id - 37] = len;
    return len;
}
unsigned char get_vbat_percent(void) { return 67; }
static unsigned int accepts;
int ble_list_pair_accept(unsigned char enable)
{
    assert(!locked && enable && clear_calls == accepts + 1);
    accepts++;
    return 1;
}
int ble_list_clear_all(void) { assert(!locked); ++clear_calls; return 1; }
void sm_init(void) {}
void sm_set_io_capabilities(int io) { assert(io == 3); }
void sm_set_authentication_requirements(int auth) { assert(auth == 1); }
void sm_set_encryption_key_size_range(int min, int max) { assert(min == 7 && max == 16); }
void sm_event_callback_set(test_hci_cb cb) { sm_cb = cb; }
void sm_just_works_confirm(unsigned short handle) { assert(!handle); }
void att_server_register_packet_handler(test_hci_cb cb) { att_cb = cb; }
unsigned short ble_vendor_set_default_att_mtu(unsigned short mtu) { return mtu; }
int ble_op_att_send_init(unsigned short handle, unsigned char *ram, int size, int mtu)
{
    assert(!handle && ((!ram && !size && !mtu) || (ram && mtu == 200 && size >= 388)));
    memset(ccc, 0, sizeof(ccc));
    return 0;
}
int ble_op_att_set_send_mtu(unsigned short len) { mtu_payload = len; return 0; }
unsigned short att_get_ccc_config(unsigned short attr) { assert(attr < sizeof(ccc)); return ccc[attr]; }
void att_set_ccc_config(unsigned short attr, unsigned short cfg)
{
    assert(attr < sizeof(ccc));
    ccc[attr] = cfg;
}
int ble_op_att_send_data(unsigned short attr, unsigned char *data, unsigned short len, int type)
{
    assert(!locked && ccc[attr + 1] && type == 0 && (!len || data[0] == 0xab));
    ++reports;
    last_attr = attr;
    last_len = len;
    return 0;
}
void att_server_init(const unsigned char *db, test_read_cb read, test_write_cb write)
{
    assert(db && read && write);
    /* 直接沿 ATT 条目长度遍历，确认六个输入引用与一个输出引用均在表中。 */
    int inputs = 0, outputs = 0;
    for (; db[0]; db += db[0]) {
        assert(db[0] >= 8 && db[1] == 0);
        if (db[6] == 8 && db[7] == 0x29) {
            if (db[9] == 1) {
                assert(db[8] == ++inputs);
            } else {
                ++outputs;
            }
        }
    }
    assert(inputs == 6 && outputs == 1);
    gap_read = read;
    gap_write = write;
}
int le_controller_get_mac(void *addr)
{
    memcpy(addr, ble_mac, 6);
    return 0;
}
int le_controller_set_mac(void *addr)
{
    assert(!locked && phase == 0 && !queue_busy);
    if (!fail_addr) {
        memcpy(ble_mac, addr, 6);
    }
    return 0; /* 模拟设置接口成功但控制器未换地址，要求读回验证。 */
}
int ble_cmd_handler_is_idle(void) { return !queue_busy; }
int ble_op_set_own_address_type(int type)
{
    assert(!locked && !phase && type == 0);
    phase = 1;
    return 0;
}
int ble_op_set_adv_param(int interval, int type, int channels)
{
    assert(phase == 1 && interval == 160 && type == 0 && channels == 7);
    if (busy_param) {
        return BLE_CMD_RET_BUSY;
    }
    phase = 2;
    return 0;
}
int ble_op_set_adv_data(int len, unsigned char *bytes)
{
    assert(phase == 2 && len > 0 && len <= 31);
    adv_ptr = bytes;
    adv_len = len;
    phase = 3;
    return 0;
}
int ble_op_set_rsp_data(int len, unsigned char *bytes)
{
    assert(phase == 3 && len >= 0 && len <= 31);
    rsp_ptr = bytes;
    rsp_len = len;
    phase = 4;
    return 0;
}
int ble_op_adv_enable(int enabled)
{
    if (enabled) {
        assert(phase == 4);
        phase = 5;
        ++starts;
    } else {
        if (busy_off) {
            return BLE_CMD_RET_BUSY;
        }
        phase = 0;
        ++stops;
    }
    return 0;
}
int ble_op_disconnect(unsigned short handle)
{
    assert(handle == 0);
    ++le_drops;
    return 0;
}

static void test_ble_discovery(void)
{
    /* 这些是测试字节，只校验透传，不代表能让手机弹窗的真实 Nearby 包。 */
    unsigned char adv[] = {0, 2, 1, 6, 4, 0x16, 1, 0, 2};
    unsigned char rsp[] = {1, 4, 9, 'C', 'A', 'R'};
    unsigned char full[33] = {0, 30, 0x16};
    unsigned char name[4], burst[128];
    unsigned char connect[] = {0x3e, 4, 10, 0, 0, 0};
    unsigned char down[] = {5, 4, 0, 0, 0, 0x13};
    unsigned int before = hicar_queries[0] + hicar_queries[1];
    memcpy(ble_mac, original_mac, 6);
    /* 先验证第二路服务分配失败，绝不能在回退普通蓝牙时误发发现包。 */
    select_mode(4);
    request(0xaf, adv, sizeof(adv));
    expect_ok();
    request(0xb5, NULL, 0);
    expect_ok();
    fail_b = 1;
    event(CP_READY, NULL, NULL, 0);
    assert(!phase && !starts && cp_sdp_mode() == CP_SDP_HIDDEN);
    fail_b = 0;
    assert(cp_stop_pending());
    cp_poll();
    assert(!started && !cp_stop_pending());
    select_mode(4);
    request(0xb6, NULL, 0);
    expect_ok();
    request(0xaf, adv, sizeof(adv));
    expect_ok();
    request(0xaf, rsp, sizeof(rsp));
    expect_ok();
    request(0xb5, NULL, 0);
    expect_ok();
    /* 先于 CP_READY 的广播命令不得丢失。后续 AF 不能修改 B5 的快照。 */
    request(0xaf, full, 32);
    expect_ok();
    assert(!phase && !starts);
    ble_profile_init();
    assert(ble_callback && gap_read(0, 3, 0, NULL, 0) == 20);
    assert(gap_read(0, 3, 1, name, 2) == 2 && !memcmp(name, "l_", 2));
    busy_param = 1;
    event(CP_READY, NULL, NULL, 0);
    assert(phase == 1 && !starts && !memcmp(ble_mac, car_device_mac(), 6));
    busy_param = 0;
    advance(10);
    assert(phase == 5 && starts == 1);
    assert(adv_len == 8 && !memcmp(adv_ptr, adv + 1, 8));
    assert(rsp_len == 5 && !memcmp(rsp_ptr, rsp + 1, 5));
    request(0xb7, NULL, 0);
    expect(0xb8, (unsigned char[]){0}, 1);

    /* 同一轮 DMA 收到四帧。即使停止入队失败一次，旧指针也必须保持
     * 有效。AF 01 只有类型字节时，下一轮不得沿用旧扫描响应。 */
    unsigned short n = car_frame_pack(burst, sizeof(burst), 0xb6, NULL, 0);
    n += car_frame_pack(burst + n, sizeof(burst) - n, 0xaf, full, 32);
    n += car_frame_pack(burst + n, sizeof(burst) - n, 0xaf, rsp, 1);
    n += car_frame_pack(burst + n, sizeof(burst) - n, 0xb5, NULL, 0);
    busy_off = 1;
    car_app_receive(burst, n);
    assert(count == 4);
    for (unsigned int i = 0; i < count; i++) {
        check(i, 0, NULL, 0);
    }
    count = 0;
    advance(10);
    assert(!stops && starts == 1);
    busy_off = 0;
    queue_busy = 1;
    advance(10);
    advance(30);
    assert(stops == 1 && starts == 1 && !memcmp(adv_ptr, adv + 1, 8));
    assert(!memcmp(rsp_ptr, rsp + 1, 5));
    queue_busy = 0;
    advance(10);
    assert(!phase && starts == 1); /* 出队后仍需等停播保护时间 */
    advance(20);
    assert(starts == 2 && phase == 5 && adv_len == 31 && !rsp_len);
    assert(!memcmp(adv_ptr, full + 1, 31));

    /* 非法类型、超长、空 AF 三者都不应破坏上次有效数据。 */
    request(0xaf, (unsigned char[]){2, 1}, 2);
    expect(1, (unsigned char[]){5}, 1);
    request(0xaf, full, 33);
    expect(1, (unsigned char[]){5}, 1);
    request(0xaf, NULL, 0);
    expect(1, (unsigned char[]){5}, 1);
    assert(!memcmp(adv_ptr, full + 1, 31) && starts == 2);

    /* 连接句柄可以为零。B6 断开已有 LE 链路且不重开，B8 不带额外 ACK。 */
    phase = 0;
    ble_callback(4, 0, connect, sizeof(connect));
    assert(!count);
    cp_poll();
    expect(0xb8, (unsigned char[]){1}, 1);
    request(0xb7, NULL, 0);
    expect(0xb8, (unsigned char[]){1}, 1);
    request(0xb5, NULL, 0);
    expect_ok();
    assert(!le_drops && starts == 2);
    request(0xb6, NULL, 0);
    expect_ok();
    advance(10);
    assert(le_drops == 1);
    ble_callback(4, 0, down, sizeof(down));
    assert(!count);
    cp_poll();
    expect(0xb8, (unsigned char[]){0}, 1);
    advance(30);
    request(0xb7, NULL, 0);
    expect(0xb8, (unsigned char[]){0}, 1);
    assert(!phase && starts == 2);
    request(0xb5, NULL, 0);
    expect_ok();
    assert(starts == 3 && adv_len == 31 && !memcmp(adv_ptr, full + 1, 31));
    select_mode(1);
    fail_addr = 1;
    advance(20);
    assert(!phase && !memcmp(ble_mac, car_device_mac(), 6));
    fail_addr = 0;
    advance(100);
    assert(!phase && stops == 2 && !memcmp(ble_mac, original_mac, 6));

    /* 旧会话发现包不得跨模式复用。读回地址不符时阻止开播，修复后 B5 可重试。 */
    select_mode(4);
    request(0xb5, NULL, 0);
    expect_ok();
    assert(!phase);
    request(0xaf, adv, sizeof(adv));
    expect_ok();
    fail_addr = 1;
    request(0xb5, NULL, 0);
    expect_ok();
    assert(!phase && starts == 3);
    fail_addr = 0;
    request(0xb5, NULL, 0);
    expect_ok();
    assert(starts == 4 && phase == 5);
    /* 未收到 AF 01 时生成默认扫描响应，切模式后不能继承上一次的空响应。 */
    assert(rsp_len == 22 && rsp_ptr[0] == 21 && rsp_ptr[1] == 9);
    assert(!memcmp(rsp_ptr + 2, "jl_soundbox_ble(BLE)", 20));
    /* 模拟桌面重新进入 HiCar 时快速关开经典蓝牙，尚未停稳不能抢先开播。
     * B6 没有发出，故 SDP 恢复后继续使用之前 B5 对应的发现包。 */
    request(0x03, NULL, 0);
    expect_ok();
    request(0x02, NULL, 0);
    expect_ok();
    assert(starts == 4 && !phase);
    advance(20);
    assert(starts == 5 && phase == 5 && !memcmp(adv_ptr, adv + 1, 8));
    assert(cp_stop_pending());
    cp_poll();
    assert(cp_stop_pending());
    advance(20);
    assert(!cp_stop_pending() && !phase && !started && !memcmp(ble_mac, original_mac, 6));
    assert(before == hicar_queries[0] + hicar_queries[1]);
}

static void test_ble_hid(void)
{
    unsigned char map[513] = {5, 1, 9, 2}, out[32], report[257] = {5, 0xab, 0xcd};
    unsigned char up[] = {0x3e, 4, 1, 0, 0, 0}, down[] = {5, 4, 0, 0, 0, 0x13};
    unsigned char encrypt[] = {8, 4, 0, 0, 0, 1}, pair[] = {0xd0, 2, 0, 0};
    unsigned char mtu[] = {0xb5, 4, 0, 0, 100, 0};
    unsigned int old_deletes = deletions, old_drops = le_drops;
    select_mode(1);
    ble_profile_init();
    event(CP_READY, NULL, NULL, 0);
    assert(gap_read(0, 0x42, 0, NULL, 0) == 146);
    request(0xbd, NULL, 0);
    expect_then_ok(0xbe, (unsigned char[]){67}, 1);
    assert(gap_read(0, 0x21, 0, out, 1) == 1 && out[0] == 67);
    request(0xb2, (unsigned char[]){1, 0, 2}, 3);
    expect(1, (unsigned char[]){5}, 1);
    request(0xb2, (unsigned char *)"PAD\0", 5);
    expect_ok();
    fail_vm = 1;
    request(0xb2, (unsigned char *)"PAD", 3);
    expect_ok();
    request(0xb2, (unsigned char *)"FAIL", 4);
    expect(1, (unsigned char[]){5}, 1);
    fail_vm = 0;
    request(0xb3, NULL, 0);
    expect_then_ok(0xb4, (unsigned char *)"PAD", 3);
    assert(gap_read(0, 3, 0, out, 32) == 8 && !memcmp(out, "PAD(BLE)", 8));
    request(0xb0, map, 513);
    expect(1, (unsigned char[]){5}, 1);
    map[511] = 0xc0;
    request(0xb0, map, 512);
    assert(!count && vm_len[0] == 512 && vm[2][0] == 1 && clear_calls == 1);
    assert(gap_read(0, 0x42, 511, out, 32) == 1 && out[0] == 0xc0);
    assert(!gap_read(0, 0x42, 512, out, 32));
    request(0xb0, map, 512);
    expect_ok();
    request(0xb1, report, 257);
    expect(1, (unsigned char[]){5}, 1);
    request(0xb1, (unsigned char[]){7}, 1);
    expect(1, (unsigned char[]){5}, 1);
    request(0xb1, report, 256);
    expect_ok();
    assert(!reports);
    request(0xb5, NULL, 0);
    expect_ok();
    assert(phase == 5 && vm[3][0] && adv_len == 11 && adv_ptr[5] == 0x12);
    request(0xb2, (unsigned char *)"HID", 3);
    expect_ok();
    advance(20);
    assert(phase == 5 && rsp_len == 10 && !memcmp(rsp_ptr + 2, "HID(BLE)", 8));

    /* 初次配对需订阅；重连加密后恢复报告。ID 5 对应 0x3a，通知中不带 ID。 */
    phase = 0;
    ble_callback(4, 0, up, sizeof(up));
    cp_poll();
    expect(0xb8, (unsigned char[]){1}, 1);
    sm_cb(4, 0, pair, sizeof(pair));
    ble_callback(4, 0, encrypt, sizeof(encrypt));
    att_cb(4, 0, mtu, sizeof(mtu));
    assert(mtu_payload == 97);
    request(0xb1, report, 3);
    expect_ok();
    assert(!reports);
    assert(gap_write(0, 0x3b, 0, 0, (unsigned char[]){1}, 1));
    assert(!gap_write(0, 0x3b, 0, 0, (unsigned char[]){1, 0}, 2));
    request(0xb1, report, 3);
    expect_ok();
    assert(reports == 1 && last_attr == 0x3a && last_len == 2);
    request(0xbf, NULL, 0);
    expect_ok();
    assert(le_drops == old_drops + 1 && clear_calls == 1);
    ble_callback(4, 0, down, sizeof(down));
    cp_poll();
    expect(0xb8, (unsigned char[]){0}, 1);
    assert(phase == 5);
    phase = 0;
    ble_callback(4, 0, up, sizeof(up));
    ble_callback(4, 0, encrypt, sizeof(encrypt));
    cp_poll();
    expect(0xb8, (unsigned char[]){1}, 1);
    request(0xb1, report, 3);
    expect_ok();
    assert(reports == 2);
    request(0xbc, NULL, 0);
    expect_ok();
    assert(le_drops == old_drops + 2 && clear_calls == 2 && accepts == 2 && deletions == old_deletes);
    ble_callback(4, 0, down, sizeof(down));
    cp_poll();
    expect(0xb8, (unsigned char[]){0}, 1);
    request(0xb6, NULL, 0);
    expect_ok();
    advance(20);
    assert(!phase && !vm[3][0]);
    /* HID 正在广播时直接进入 HiCar，不能在 BR 地址继续发键盘广播。 */
    request(0xb5, NULL, 0);
    expect_ok();
    assert(phase == 5);
    unsigned int before = starts;
    select_mode(4);
    advance(20);
    assert(!phase && starts == before && !memcmp(ble_mac, original_mac, 6));
    puts("PASS: BLE HID B0/B1/B2/B3/B4, CCC, MTU, BC/BD/BE/BF, B8 events");
}

int main(void)
{
    assert(car_app_init() == 0);
    test_select_and_discovery();
    test_reports();
    test_local_name();
    test_media_frames();
    test_incoming();
    test_stream();
    test_first_tx_failure();
    test_company_order();
    test_late_events();
    test_reconnect(0xcd, 2);
    test_reconnect(0xd5, 2);
    test_reconnect(0xd5, 1);
    test_deadline();
    test_br_company_cache_miss(2);
    test_br_company_cache_miss(0x20);
    test_early_disconnect();
    test_page_schedule();
    test_fast_reopen();
    test_overflow();
    test_android_auto();
    test_carlife();
    test_switch_online();
    test_queued_old_link();
    test_hicar_control();
    test_hicar_streams();
    test_hicar_disconnect();
    test_hicar_host_order();
    test_shutdown();
    test_hicar_checksum();
    test_android_before_ready();
    test_ble_discovery();
    test_ble_hid();
    puts("PASS: B6/AF/B5, raw ADV/RSP, public address, B7/B8, burst, busy and shutdown");
    puts("PASS: CarPlay, Android Auto, CarLife, HiCar FA 00/01, FE35/FE36, 0A/0B/0C/CF, switching");
    return 0;
}
