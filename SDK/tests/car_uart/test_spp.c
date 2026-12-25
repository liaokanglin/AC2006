/*
 * 单独链接产品的 carplay_spp.c 和 carplay_sdp.c。这里模拟 BR67 提供的
 * 接口，从 SDK 注册的函数指针送入事件，在 cp_post 边界核对结果。
 * 业务任务如何消费事件另由 test_carplay.c 覆盖，本组不打开串口。
 */
#include "app_ble_spp_api.h"
#include "carplay.h"
#include "car_trace.h"
#include "carplay_port.h"
#include "carplay_spp.h"
#include <assert.h>
#include <stdio.h>

/* 协议栈的同名弱回调由产品实现。用非对称地址检查是否误翻转字节序。
 * 第二部手机仅最后一个字节不同，地址比较必须覆盖完整六字节。 */
extern u8 user_sdp_uuid_connect_result(u8 flag);
static u8 phone[6] = {1, 0, 3, 4, 5, 6};
static u8 other[6] = {1, 0, 3, 4, 5, 7};
static u8 filter[6], filter_b[6], bytes[1648], handle, handle_b;
static int allocated_b, bound_b;
static unsigned char expected_ch;
static app_spp_recieve_callback_t receive;
static app_spp_state_callback_t state;
static app_spp_send_wakeup_callback_t wake;
/* B 的回调即便与 A 指向同一函数，调用时也必须保留原始句柄。 */
static app_spp_recieve_callback_t receive_b;
static app_spp_state_callback_t state_b;
static app_spp_send_wakeup_callback_t wake_b;

static enum { NONE, INIT, ALLOC, RX, WAKE, STATE, BIND } fail;
static int opened, allocated, bound, in_callback;
static unsigned queries, sent, rejected, drops, posts;
static enum cp_event expected;
static u8 result;

/* 本组只调用通道适配层。库回调持锁期间不允许打印业务状态。 */
void cp_trace(unsigned char mode, const char *event)
{
    assert(!in_callback && mode && event);
}

static void check_hdl(void *hdl)
{
    /* SDK 在内部持锁调用回调，此时重新进入 SPP 接口会造成死锁。 */
    assert(!in_callback && opened && allocated);
    assert(hdl == &handle || (allocated_b && hdl == &handle_b));
}

int app_spp_init(void)
{
    assert(!in_callback && !opened);
    opened = fail != INIT;
    return opened ? 0 : -1;
}

int app_spp_exit(void)
{
    assert(!in_callback && opened && !allocated && !allocated_b);
    opened = 0;
    return 0;
}

void *app_spp_hdl_alloc(u8 id)
{
    if (id == 0x0b) {
        assert(!in_callback && opened && allocated && !allocated_b);
        allocated_b = fail != ALLOC;
        return allocated_b ? &handle_b : NULL;
    }
    assert(!in_callback && opened && !allocated && id == 0x0a);
    allocated = fail != ALLOC;
    return allocated ? &handle : NULL;
}

int app_spp_hdl_free(void *hdl)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        assert(!bound_b);
        allocated_b = 0;
        return 0;
    }
    assert(!bound && !allocated_b); /* 必须先解除地址绑定，再释放句柄。 */
    allocated = 0;
    return 0;
}

int app_spp_recieve_callback_register(void *hdl, app_spp_recieve_callback_t cb)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        receive_b = cb;
    } else {
        receive = cb;
    }
    return fail == RX ? -1 : 0;
}

int app_spp_state_callback_register(void *hdl, app_spp_state_callback_t cb)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        state_b = cb;
    } else {
        state = cb;
    }
    return fail == STATE ? -1 : 0;
}

int app_spp_wakeup_callback_register(void *hdl, app_spp_send_wakeup_callback_t cb)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        wake_b = cb;
    } else {
        wake = cb;
    }
    return fail == WAKE ? -1 : 0;
}

int app_spp_set_filter_remote_addr(void *hdl, u8 *addr)
{
    check_hdl(hdl);
    if (fail == BIND) {
        return -1;
    }
    if (hdl == &handle_b) {
        memcpy(filter_b, addr, sizeof(filter_b));
        bound_b = 1;
        return 0;
    }
    memcpy(filter, addr, sizeof(filter));
    bound = 1;
    return 0;
}

int app_spp_clean_filter_remote_addr(void *hdl)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        bound_b = 0;
        return 0;
    }
    bound = 0;
    return 0;
}

u8 *app_spp_get_hdl_remote_addr(void *hdl)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        return bound_b ? filter_b : NULL;
    }
    return bound ? filter : NULL;
}

int app_spp_disconnect(void *hdl)
{
    check_hdl(hdl);
    if (hdl == &handle_b) {
        assert(bound_b);
        bound_b = 0;
        drops++;
        return 0;
    }
    assert(bound);
    drops++;
    bound = 0;
    return 0;
}

/* 模拟单手机已在线。检查调用 SDK 时和返回后的两个不同时间点。 */
u8 l2cap_debug_enable = 0x12;
static u8 limit = 1, online = 1;
static u8 *current_phone = phone;
static unsigned changes;

u8 bt_get_total_connect_dev(void) { return online; }
u8 *bt_get_current_remote_addr(void) { return current_phone; }
u8 is_1t2_connection(void) { return online == limit; }
void bt_set_user_ctrl_conn_num(u8 num)
{
    assert(num == (limit == 1 ? 2 : 1));
    limit = num;
    changes++;
}

u8 user_rfcomm_uuid_connect(u8 *addr, u8 *uuid, u8 len, u8 id)
{
    /* 固定期望值来自 AC695，以便同时发现误用 FF 或改错产品字节表。 */
    static const u8 fe[16] = {
        0, 0, 0, 0, 0xde, 0xca, 0xfa, 0xde, 0xde, 0xca, 0xde, 0xaf, 0xde, 0xca, 0xca, 0xfe
    };
    static const u8 carlife[16] = {
        0xa4, 0x5b, 0xc7, 0xe5, 0xbb, 0x50, 0x49, 0x49,
        0x9d, 0xe1, 0xf7, 0x82, 0x99, 0xcf, 0x6d, 0x78
    };
    assert(!in_callback && allocated && !memcmp(addr, phone, 6));
    int apple = !allocated_b && queries != 2;
    assert(limit == (apple && online && current_phone == phone ? 2 : 1));
    assert(l2cap_debug_enable == (apple && CAR_TRACE_ENABLED ? 0x92 : 0x12));
    if (allocated_b) {
        /* 直接核对 SDK 的 local_cid、UUID 完整长度和 16 字节字面值。 */
        const u8 hicar[16] = {0, 0, 0xfe, expected_ch ? 0x36 : 0x35, 0, 0, 0x10, 0,
                              0x80, 0, 0, 0x80, 0x5f, 0x9b, 0x34, 0xfb};
        assert(id == 0x0a + expected_ch && len == 16 && !memcmp(uuid, hicar, len));
        queries++;
        return result;
    }
    assert(id == 0x0a);
    /* 前两次是 iAP2 的忙与成功，第三次才是 CarLife。核对实际到库边界的字节。 */
    assert(len == sizeof(fe) && !memcmp(uuid, queries == 2 ? carlife : fe, len));
    queries++;
    return result;
}

u32 bt_cmd_prepare_for_addr(u8 *addr, u32 cmd, u16 len, u8 *data)
{
    assert(!in_callback && allocated);
    if (cmd == 0x8c) {
        /* 拒绝其他手机时只下发该地址和本地通道号，当前绑定必须保留。 */
        assert(!memcmp(addr, other, 6) && len == 1 && data[0] == 0x0a + expected_ch);
        rejected++;
        return 0;
    }
    assert(cmd == 0x85u + expected_ch && !memcmp(addr, phone, 6));
    assert(len == 512 && !memcmp(data, bytes, len));
    sent++;
    return result;
}

void cp_post(enum cp_event type, const u8 *addr, const u8 *data, u16 len)
{
    /* 只有不含本地通道号的 SDP 失败通知允许走通用入口。 */
    assert(type == CP_SDP_MISS);
    cp_post_channel(0, type, addr, data, len);
}

void cp_post_channel(unsigned char ch, enum cp_event type, const u8 *addr, const u8 *data, u16 len)
{
    assert(ch == expected_ch);
    assert(in_callback && allocated && type == expected);
    if (type == CP_SPP_WAKE || type == CP_SDP_MISS) {
        assert(!addr);
    } else {
        assert(addr && !memcmp(addr, phone, 6));
    }
    if (type == CP_SPP_DATA) {
        assert(len == sizeof(bytes) && !memcmp(data, bytes, len));
    } else {
        assert(!data && !len);
    }
    posts++;
}

static void test_start(void)
{
    /* 分别让初始化、分配句柄、三次注册失败。每次必须完整回滚并允许重启。 */
    for (fail = INIT; fail <= STATE; fail++) {
        assert(cp_spp_start(CP_CH_A) < 0 && !opened && !allocated);
        assert(cp_spp_connect(CP_CH_A, phone, CP_MODE_CARPLAY) < 0 && cp_spp_bind(CP_CH_A, phone) < 0);
        cp_spp_stop();
    }
    fail = NONE;
    receive = NULL;
    state = NULL;
    wake = NULL;
    assert(!cp_spp_start(CP_CH_A) && !cp_spp_start(CP_CH_A));
    assert(receive && state && wake && !bound);
}

static void test_connect(void)
{
    assert(cp_spp_connect(CP_CH_A, NULL, CP_MODE_CARPLAY) < 0);
    result = 1;
    assert(cp_spp_connect(CP_CH_A, phone, CP_MODE_CARPLAY) == 1);
    assert(limit == 1 && changes == 2 && l2cap_debug_enable == 0x12);
    result = 0;
    assert(!cp_spp_connect(CP_CH_A, phone, CP_MODE_CARPLAY) && queries == 2);
    assert(limit == 1 && changes == 4 && l2cap_debug_enable == 0x12);
    assert(!cp_spp_connect(CP_CH_A, phone, CP_MODE_CARLIFE) && queries == 3);
    /* 普通蓝牙和 Android Auto 都不能进入主动查询命令队列。 */
    assert(cp_spp_connect(CP_CH_A, phone, CP_MODE_ANDROID_AUTO) < 0);
    assert(cp_spp_connect(CP_CH_A, phone, CP_MODE_BT) < 0 && queries == 3);

    /* 地址不同、当前地址不可用或已离线时，不能放宽连接上限。 */
    current_phone = other;
    assert(!cp_spp_connect(CP_CH_A, phone, CP_MODE_CARPLAY));
    current_phone = NULL;
    assert(!cp_spp_connect(CP_CH_A, phone, CP_MODE_CARPLAY));
    current_phone = phone;
    online = 0;
    assert(!cp_spp_connect(CP_CH_A, phone, CP_MODE_CARPLAY));
    online = 1;
    assert(queries == 6 && changes == 4 && limit == 1 && l2cap_debug_enable == 0x12);

    /* SDP 成功不能提前上报连通。错误句柄、空地址和无关状态也应忽略。 */
    in_callback = 1;
    expected = CP_SDP_MISS;
    assert(!user_sdp_uuid_connect_result(1) && posts == 1);
    assert(!user_sdp_uuid_connect_result(0) && posts == 1);
    expected = CP_SPP_UP;
    state(other, phone, 1);
    state(&handle, NULL, 1);
    state(&handle, phone, 3);
    assert(posts == 1);
    state(&handle, phone, 1);
    assert(posts == 2);
    in_callback = 0;

    fail = BIND;
    assert(cp_spp_bind(CP_CH_A, phone) < 0 && cp_spp_send(CP_CH_A, phone, bytes, 512) < 0);
    fail = NONE;
    assert(!cp_spp_bind(CP_CH_A, phone) && !memcmp(filter, phone, 6));
}

static void test_data(void)
{
    /* 按 BR67 返回码 0 到 9 验证。只有内存不足、限速、命令或数据队列满可重试。 */
    static const int statuses[] = {0, -1, 1, -1, 1, -1, 1, 1, -1, -1};
    assert(cp_spp_send(CP_CH_A, other, bytes, 512) < 0 && cp_spp_send(CP_CH_A, NULL, bytes, 512) < 0);
    assert(cp_spp_send(CP_CH_A, phone, NULL, 512) < 0 && cp_spp_send(CP_CH_A, phone, bytes, 0) < 0);
    assert(!sent);
    for (result = 0; result < sizeof(statuses) / sizeof(statuses[0]); result++) {
        assert(cp_spp_send(CP_CH_A, phone, bytes, 512) == statuses[result]);
        assert(sent == result + 1u); /* 单次调用最多提交一次，忙时不在适配层自旋。 */
    }

    in_callback = 1;
    expected = CP_SPP_DATA;
    receive(other, phone, bytes, sizeof(bytes));
    receive(&handle, phone, bytes, 0);
    assert(posts == 2);
    receive(&handle, phone, bytes, sizeof(bytes));
    assert(posts == 3);
    expected = CP_SPP_WAKE;
    wake(other);
    assert(posts == 3);
    wake(&handle);
    assert(posts == 4);
    in_callback = 0;
}

static void test_stop(void)
{
    cp_spp_disconnect(CP_CH_A, other);
    assert(rejected == 1 && bound && !drops);
    cp_spp_disconnect(CP_CH_A, phone);
    assert(!bound && drops == 1);
    in_callback = 1;
    expected = CP_SPP_DOWN;
    state(&handle, phone, 2);
    assert(posts == 5);
    in_callback = 0;

    /* 模拟业务任务延迟绑定后收到断开，再显式清过滤。退出后重放旧回调，
     * 即使句柄数值与之前相同也不得投递。最后覆盖带连接直接退出。 */
    assert(!cp_spp_bind(CP_CH_A, phone) && !cp_spp_bind(CP_CH_A, NULL) && !bound);
    cp_spp_stop();
    cp_spp_stop();
    assert(!opened && !allocated);
    in_callback = 1;
    state(&handle, phone, 2);
    receive(&handle, phone, bytes, sizeof(bytes));
    wake(&handle);
    user_sdp_uuid_connect_result(1);
    assert(posts == 5);
    in_callback = 0;
    assert(!cp_spp_start(CP_CH_A) && !cp_spp_bind(CP_CH_A, phone));
    cp_spp_stop();
    assert(drops == 2 && !bound && !allocated && !opened);
}

static void test_hicar_handles(void)
{
    /* 两个本地服务按 A、B 注册。单独让 B 每个步骤出错，已存在的 A 不得消失。 */
    result = 0;
    assert(cp_spp_start(CP_CH_B) < 0);
    assert(!cp_spp_start(CP_CH_A));
    for (fail = ALLOC; fail <= STATE; ++fail) {
        assert(cp_spp_start(CP_CH_B) < 0 && opened && allocated && !allocated_b);
    }
    fail = NONE;
    assert(!cp_spp_start(CP_CH_B) && !cp_spp_start(CP_CH_B));
    assert(allocated_b && receive_b && state_b && wake_b);
    assert(cp_spp_connect(CP_CH_B, phone, CP_MODE_CARPLAY) < 0);
    assert(cp_spp_connect(CP_CH_B, phone, CP_MODE_CARLIFE) < 0);
    assert(cp_spp_bind(CP_CHANNELS, phone) < 0);
    /* 故意先请求 B，再请求 A。回调先到 B 时不能被最近一次查询覆盖。 */
    expected_ch = 1;
    assert(!cp_spp_connect(CP_CH_B, phone, CP_MODE_HICAR));
    expected_ch = 0;
    assert(!cp_spp_connect(CP_CH_A, phone, CP_MODE_HICAR) && queries == 8);
    assert(changes == 4 && limit == 1 && l2cap_debug_enable == 0x12);
    unsigned previous = posts;
    for (int ch = 1; ch >= 0; --ch) {
        void *hdl = ch ? &handle_b : &handle;
        expected_ch = (u8)ch;
        expected = CP_SPP_UP;
        in_callback = 1;
        (ch ? state_b : state)(hdl, phone, 1);
        in_callback = 0;
        assert(!cp_spp_bind(ch, phone));
        assert(!cp_spp_send(ch, phone, bytes, 512));
        in_callback = 1;
        expected = CP_SPP_DATA;
        (ch ? receive_b : receive)(hdl, phone, bytes, sizeof(bytes));
        expected = CP_SPP_WAKE;
        (ch ? wake_b : wake)(hdl);
        in_callback = 0;
    }
    assert(posts == previous + 6 && bound && bound_b);
    expected_ch = 1;
    cp_spp_disconnect(CP_CH_B, other);
    assert(bound && bound_b && rejected == 2);
    cp_spp_disconnect(CP_CH_B, phone);
    assert(!bound_b && bound);
    in_callback = 1;
    expected = CP_SPP_DOWN;
    state_b(&handle_b, phone, 2);
    in_callback = 0;
    expected_ch = 0;
    assert(!cp_spp_send(CP_CH_A, phone, bytes, 512));
    cp_spp_stop();
    assert(!opened && !allocated && !allocated_b && !bound && !bound_b);
    in_callback = 1;
    state_b(&handle_b, phone, 1);
    wake_b(&handle_b);
    in_callback = 0;
    assert(posts == previous + 7);
}

int main(void)
{
    for (unsigned i = 0; i < sizeof(bytes); ++i) {
        bytes[i] = (u8)i;
    }
    test_start();
    /* 让适配层按实际发布的 CarPlay 模式记录 SDK 返回码和查询命中。 */
    cp_sdp_publish(CP_MODE_CARPLAY);
    test_connect();
#if CAR_TRACE_ENABLED
    cp_spp_trace_poll();
    cp_spp_trace_poll(); /* 同一命中只能打印一次 */
#endif
    test_data();
    test_stop();
    cp_sdp_publish(CP_MODE_HICAR);
    test_hicar_handles();
    puts("PASS: BR67 SPP callbacks, FE/CarLife UUID, passive AA, HiCar A/B, flow control, cleanup");
    return 0;
}
