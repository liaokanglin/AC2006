/*
 * 第二阶段离线验收。主控只通过 car_app_receive 发送串口帧，手机事件只经过
 * cp_post 和 cp_poll。链接产品的帧解析、命令分发、CarPlay 状态机及 SDP 表。
 * 下面替换 UART、VM、时钟和蓝牙适配层，测试不打开串口，也不操作真实手机。
 */
#include "car_app.h"
#include "car_device.h"
#include "car_frame.h"
#include "car_uart.h"
#include "carplay.h"
#include "carplay_port.h"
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
    replies[count].cmd = f[5];
    replies[count].len = size - 10;
    memcpy(replies[count].data, f + 8, size - 10);
    count++;
    return size;
}

/* 本机查询不参与 CarPlay 地址判断。本机地址和手机地址必须不同。 */
unsigned char car_device_read_name(unsigned char *out, unsigned char capacity)
{
    assert(capacity >= 3);
    memcpy(out, "CAR", 3);
    return 3;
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
void cp_page(const unsigned char *addr) { check_phone(addr); pages++; }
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

int cp_spp_start(void) { assert(!locked); started = 1; return 0; }
void cp_spp_stop(void) { assert(!locked); started = bound = 0; }
int cp_spp_bind(const unsigned char *addr)
{
    assert(!locked && started);
    if (addr) {
        check_phone(addr);
    }
    bound = (addr != NULL);
    return 0;
}
int cp_spp_connect(const unsigned char *addr)
{
    /* 这里验证状态机请求查询的时间、目标地址以及产品定义的手机端 UUID。
     * 真正传入协议栈的参数和空中 SDP 结果需要在实板上继续核对。 */
    assert(!locked && started && company == 2);
    check_phone(addr);
    assert(!memcmp(cp_phone_uuid, local_uuid, 15) && cp_phone_uuid[15] == 0xfe);
    queries++;
    return 0;
}
int cp_spp_send(const unsigned char *addr, const unsigned char *data, unsigned short len)
{
    assert(!locked && started && bound && data && len);
    check_phone(addr);
    if (busy_after_first && accepted_len) {
        busy_count++;
        return 1;
    }
    assert(accepted_len + len <= sizeof(accepted));
    memcpy(accepted + accepted_len, data, len);
    accepted_len += len;
    return 0;
}
void cp_spp_disconnect(const unsigned char *addr) { assert(!locked); check_phone(addr); }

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
    /* 模拟海奇先上电。先记下模式和开关，等协议栈 READY 才发布服务。 */
    request(0x08, (unsigned char[]){1}, 1);
    expect_ok();
    request(0x08, (unsigned char[]){1}, 1);
    assert(count == 0);
    request(0x08, (unsigned char[]){2}, 1);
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
    event(CP_BR_UP, phone, &reconnect, 1);
    expect(0x06, (unsigned char[]){1}, 1);
    event(CP_COMPANY, phone, &company, 1);
    assert(!count);
}
static void br_down(void)
{
    event(CP_BR_DOWN, phone, NULL, 0);
    expect(0x06, (unsigned char[]){0}, 1);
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

static void test_reconnect(unsigned char cmd, unsigned char vendor)
{
    unsigned int previous_pages = pages, previous_queries = queries;
    company = vendor;
    request(cmd, NULL, 0);
    expect_ok();
    assert(pages == previous_pages + 1);
    br_up(1);
    advance(999);
    assert(queries == previous_queries);
    advance(1);
    if (vendor == 2) {
        assert(queries == previous_queries + 1);
        event(CP_SPP_UP, phone, NULL, 0);
        expect(0xc0, service_uuid, 16);
        advance(2000);
        assert(queries == previous_queries + 1);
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
    /* 让 32 位毫秒钟在第一次查询前翻转，分别核验 999 ms 与 1000 ms。
     * SDP 失败只记次数，不能立刻再次连接，也不能延长 60 秒的总预算。 */
    now_ms = UINT_MAX - 499u;
    unsigned int before = queries;
    company = 2;
    request(0xd5, NULL, 0);
    expect_ok();
    br_up(1);
    for (unsigned int s = 1; s < 60; ++s) {
        advance(999);
        assert(queries == before + s - 1);
        advance(1);
        assert(queries == before + s);
        if (s % 2) {
            event(CP_SDP_MISS, NULL, NULL, 0);
            assert(!count && queries == before + s);
        }
    }
    advance(1000);
    event(CP_SDP_MISS, NULL, NULL, 0);
    advance(1000);
    assert(queries == before + 59);
    br_down();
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

static void test_page_schedule(void)
{
    /* 02 读出已存手机，等待 6 秒未连接后取消寻呼，让手机主动连 10 秒。
     * 验证 HCI 明确报告寻呼超时会停止整个循环，保留可发现状态。 */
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
    br_up(0);
    request(0x03, NULL, 0);
    expect_ok();
    request(0x02, NULL, 0);
    expect_ok();
    assert(pages == previous && !scanning);
    br_down();
    assert(pages == previous + 1 && scanning);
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
    assert(!add_data_2_eir(eir));
    request(0x08, (unsigned char[]){1}, 1);
    expect_ok();
    assert(add_data_2_eir(eir) == 37);
    /* 退出申请来自 app_core。由业务任务释放资源，不能在事件回调内同步等待。 */
    assert(cp_stop_pending());
    cp_poll();
    assert(!cp_stop_pending() && !started && !add_data_2_eir(eir));
    assert(!count && !locked);
}

int main(void)
{
    assert(car_app_init() == 0);
    test_select_and_discovery();
    test_incoming();
    test_stream();
    test_late_events();
    test_reconnect(0xcd, 2);
    test_reconnect(0xd5, 2);
    test_reconnect(0xd5, 1);
    test_deadline();
    test_page_schedule();
    test_fast_reopen();
    test_overflow();
    test_shutdown();
    puts("PASS: CarPlay discovery, BR/SPP events, C1/C2, retry, deadline, overflow, shutdown");
    return 0;
}
