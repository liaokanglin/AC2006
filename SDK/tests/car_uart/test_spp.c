/*
 * 单独链接产品的 carplay_spp.c 和 carplay_sdp.c。这里模拟 BR67 提供的
 * 接口，从 SDK 注册的函数指针送入事件，在 cp_post 边界核对结果。
 * 业务任务如何消费事件另由 test_carplay.c 覆盖，本组不打开串口。
 */
#include "app_ble_spp_api.h"
#include "carplay.h"
#include "carplay_spp.h"
#include <assert.h>
#include <stdio.h>

/* 协议栈的同名弱回调由产品实现。用非对称地址检查是否误翻转字节序。
 * 第二部手机仅最后一个字节不同，地址比较必须覆盖完整六字节。 */
extern u8 user_sdp_uuid_connect_result(u8 flag);
static u8 phone[6] = {1, 0, 3, 4, 5, 6};
static u8 other[6] = {1, 0, 3, 4, 5, 7};
static u8 filter[6], bytes[1648], handle;
static app_spp_recieve_callback_t receive;
static app_spp_state_callback_t state;
static app_spp_send_wakeup_callback_t wake;

static enum { NONE, INIT, ALLOC, RX, WAKE, STATE, BIND } fail;
static int opened, allocated, bound, in_callback;
static unsigned queries, sent, rejected, drops, posts;
static enum cp_event expected;
static u8 result;

static void check_hdl(void *hdl)
{
    /* SDK 在内部持锁调用回调，此时重新进入 SPP 接口会造成死锁。 */
    assert(!in_callback && opened && allocated && hdl == &handle);
}

int app_spp_init(void)
{
    assert(!in_callback && !opened);
    opened = fail != INIT;
    return opened ? 0 : -1;
}

int app_spp_exit(void)
{
    assert(!in_callback && opened && !allocated);
    opened = 0;
    return 0;
}

void *app_spp_hdl_alloc(u8 id)
{
    assert(!in_callback && opened && !allocated && id == 0x0a);
    allocated = fail != ALLOC;
    return allocated ? &handle : NULL;
}

int app_spp_hdl_free(void *hdl)
{
    check_hdl(hdl);
    assert(!bound); /* 必须先解除地址绑定，再释放句柄。 */
    allocated = 0;
    return 0;
}

int app_spp_recieve_callback_register(void *hdl, app_spp_recieve_callback_t cb)
{
    check_hdl(hdl);
    receive = cb;
    return fail == RX ? -1 : 0;
}

int app_spp_state_callback_register(void *hdl, app_spp_state_callback_t cb)
{
    check_hdl(hdl);
    state = cb;
    return fail == STATE ? -1 : 0;
}

int app_spp_wakeup_callback_register(void *hdl, app_spp_send_wakeup_callback_t cb)
{
    check_hdl(hdl);
    wake = cb;
    return fail == WAKE ? -1 : 0;
}

int app_spp_set_filter_remote_addr(void *hdl, u8 *addr)
{
    check_hdl(hdl);
    if (fail == BIND) {
        return -1;
    }
    memcpy(filter, addr, sizeof(filter));
    bound = 1;
    return 0;
}

int app_spp_clean_filter_remote_addr(void *hdl)
{
    check_hdl(hdl);
    bound = 0;
    return 0;
}

u8 *app_spp_get_hdl_remote_addr(void *hdl)
{
    check_hdl(hdl);
    return bound ? filter : NULL;
}

int app_spp_disconnect(void *hdl)
{
    check_hdl(hdl);
    assert(bound);
    drops++;
    bound = 0;
    return 0;
}

u8 user_rfcomm_uuid_connect(u8 *addr, u8 *uuid, u8 len, u8 id)
{
    /* 固定期望值来自 AC695，以便同时发现误用 FF 或改错产品字节表。 */
    static const u8 fe[16] = {
        0, 0, 0, 0, 0xde, 0xca, 0xfa, 0xde, 0xde, 0xca, 0xde, 0xaf, 0xde, 0xca, 0xca, 0xfe
    };
    assert(!in_callback && allocated && id == 0x0a && !memcmp(addr, phone, 6));
    assert(len == sizeof(fe) && !memcmp(uuid, fe, len));
    queries++;
    return result;
}

u32 bt_cmd_prepare_for_addr(u8 *addr, u32 cmd, u16 len, u8 *data)
{
    assert(!in_callback && allocated);
    if (cmd == 0x8c) {
        /* 拒绝其他手机时只下发该地址和本地通道号，当前绑定必须保留。 */
        assert(!memcmp(addr, other, 6) && len == 1 && data[0] == 0x0a);
        rejected++;
        return 0;
    }
    assert(cmd == 0x85 && !memcmp(addr, phone, 6));
    assert(len == 512 && !memcmp(data, bytes, len));
    sent++;
    return result;
}

void cp_post(enum cp_event type, const u8 *addr, const u8 *data, u16 len)
{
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
        assert(cp_spp_start() < 0 && !opened && !allocated);
        assert(cp_spp_connect(phone) < 0 && cp_spp_bind(phone) < 0);
        cp_spp_stop();
    }
    fail = NONE;
    receive = NULL;
    state = NULL;
    wake = NULL;
    assert(!cp_spp_start() && !cp_spp_start());
    assert(receive && state && wake && !bound);
}

static void test_connect(void)
{
    assert(cp_spp_connect(NULL) < 0);
    result = 1;
    assert(cp_spp_connect(phone) < 0);
    result = 0;
    assert(!cp_spp_connect(phone) && queries == 2);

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
    assert(cp_spp_bind(phone) < 0 && cp_spp_send(phone, bytes, 512) < 0);
    fail = NONE;
    assert(!cp_spp_bind(phone) && !memcmp(filter, phone, 6));
}

static void test_data(void)
{
    /* 按 BR67 返回码 0 到 9 验证。只有内存不足、限速、命令或数据队列满可重试。 */
    static const int statuses[] = {0, -1, 1, -1, 1, -1, 1, 1, -1, -1};
    assert(cp_spp_send(other, bytes, 512) < 0 && cp_spp_send(NULL, bytes, 512) < 0);
    assert(cp_spp_send(phone, NULL, 512) < 0 && cp_spp_send(phone, bytes, 0) < 0);
    assert(!sent);
    for (result = 0; result < sizeof(statuses) / sizeof(statuses[0]); result++) {
        assert(cp_spp_send(phone, bytes, 512) == statuses[result]);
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
    cp_spp_disconnect(other);
    assert(rejected == 1 && bound && !drops);
    cp_spp_disconnect(phone);
    assert(!bound && drops == 1);
    in_callback = 1;
    expected = CP_SPP_DOWN;
    state(&handle, phone, 2);
    assert(posts == 5);
    in_callback = 0;

    /* 模拟业务任务延迟绑定后收到断开，再显式清过滤。退出后重放旧回调，
     * 即使句柄数值与之前相同也不得投递。最后覆盖带连接直接退出。 */
    assert(!cp_spp_bind(phone) && !cp_spp_bind(NULL) && !bound);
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
    assert(!cp_spp_start() && !cp_spp_bind(phone));
    cp_spp_stop();
    assert(drops == 2 && !bound && !allocated && !opened);
}

int main(void)
{
    for (unsigned i = 0; i < sizeof(bytes); ++i) {
        bytes[i] = (u8)i;
    }
    test_start();
    test_connect();
    test_data();
    test_stop();
    puts("PASS: BR67 SPP callbacks, FE, channel A, flow control, address filter, cleanup");
    return 0;
}
