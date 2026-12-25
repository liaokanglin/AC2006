#include "car_trace.h"

#if TCFG_CARPLAY_ENABLE

#ifndef CARPLAY_HOST_TEST
#include "btstack/avctp_user.h"
#endif
#include "app_ble_spp_api.h"
#include "carplay.h"
#include "carplay_spp.h"

/*
 * BR67 的扩展通道用不同的发送命令。0x0A/0x0B 对应 ID_A/ID_B，必须和 SDP
 * 记录、句柄分配及主动连接的 local_cid 一致。若将来改动通道，需要同时
 * 核实 SDK 是否注册了新通道，并修改发送命令，不能误发到默认的 SPP。
 */
#if CP_LOCAL_ID != 0x0a || CP_LOCAL_ID_B != 0x0b
#error "Check the RFCOMM channels and USER_CTRL_SPP_SEND_DATA_ID_A/B together"
#endif

/* 此接口由本版 btstack_sdk.a 中的 avctp_user 提供，SDK 公共头未声明。
 * local_cid 是本机通道，手机端的 RFCOMM 通道由协议栈根据 UUID 查询。 */
extern u8 user_rfcomm_uuid_connect(u8 *addr, u8 *uuid, u8 uuid_len, u8 local_cid);

/*
 * 只有业务任务创建、使用和释放句柄。蓝牙任务只比较回调携带的句柄，
 * 不解引用此指针。注册完成后才发布，退出时先撤销，避免处理半初始化
 * 或正在销毁的句柄。句柄内的回调列表和地址过滤由 SDK 自己加锁。
 */
static void *volatile handles[CP_CHANNELS];

/* 同一手机地址可以同时绑定 A 和 B。回调参数中的句柄才是通道的依据，
 * 未注册、已释放或无关的句柄都返回无效下标，由回调直接丢弃。 */
static unsigned char channel_of(void *hdl)
{
    if (hdl) {
        for (unsigned char ch = 0; ch < CP_CHANNELS; ++ch) {
            if (hdl == handles[ch]) {
                return ch;
            }
        }
    }
    return CP_CHANNELS;
}

/*
 * BR67 在持有 SPP 管理锁时调用下列回调。cp_post_channel 在返回前复制地址和
 * 内容，不能保存协议栈指针，也不能在此重新进入 app_spp_* 或等待串口。
 * RFCOMM 是字节流，一次回调可能包含半帧或多帧，完整交给业务任务处理。
 */
static void spp_receive(void *hdl, void *addr, u8 *buf, u16 len)
{
    unsigned char ch = channel_of(hdl);
    if (ch < CP_CHANNELS && addr && buf && len) {
        cp_post_channel(ch, CP_SPP_DATA, addr, buf, len);
    }
}

static void spp_state(void *hdl, void *addr, u8 state)
{
    unsigned char ch = channel_of(hdl);
    if (ch == CP_CHANNELS || !addr) {
        return;
    }
    if (state == SPP_USER_ST_CONNECT) {
        cp_post_channel(ch, CP_SPP_UP, addr, NULL, 0);
    } else if (state == SPP_USER_ST_DISCONN) {
        cp_post_channel(ch, CP_SPP_DOWN, addr, NULL, 0);
    }
}

static void spp_wakeup(void *hdl)
{
    /* SDK 唤醒只携带本地句柄。当前手机由业务任务决定，唤醒本身不确认收包。 */
    unsigned char ch = channel_of(hdl);
    if (ch < CP_CHANNELS) {
        cp_post_channel(ch, CP_SPP_WAKE, NULL, NULL, 0);
    }
}

/*
 * 覆盖 BR67 协议栈的同名弱回调。flag 为 0 时协议栈已经根据查询结果
 * 调用了 multi_spp_connect_channel，不能重复发起连接或提前上报连通。
 * 查询失败时 SDK 不提供地址，重试周期和截止时间由业务任务管理。
 */
#if CAR_TRACE_ENABLED
/* SDK 回调可能持锁，只由回调递增计数。车机任务读取快照后再打印，
 * 不向业务队列追加调试事件。查询命中与 RFCOMM 真正连上要分开看。 */
static volatile unsigned int apple_sdp_hits;
void cp_spp_trace_poll(void)
{
    static unsigned int reported;
    unsigned int hits = apple_sdp_hits;
    if (reported != hits) {
        reported = hits;
        CP_LOG("SDP hit flag=0 total=%u, check SPP_UP\n", hits);
    }
}
#endif

/* 禁止链接期内联，便于离线检查最终使用的回调及上板时下断点。 */
__attribute__((noinline)) u8 user_sdp_uuid_connect_result(u8 flag)
{
#if CAR_TRACE_ENABLED
    if (!flag && handles[CP_CH_A] && cp_sdp_mode() == CP_MODE_CARPLAY) {
        apple_sdp_hits++;
    }
#endif
    if (flag && handles[CP_CH_A]) {
        cp_post(CP_SDP_MISS, NULL, NULL, 0);
    }
    return 0;
}

int cp_spp_start(unsigned char ch)
{
    void *hdl;
    if (ch >= CP_CHANNELS || (ch == CP_CH_B && !handles[CP_CH_A])) {
        return -1;
    }
    if (handles[ch]) {
        return 0;
    }
    /* 管理器只初始化一次，A 始终先创建。B 仅在主控首次选择 HiCar 时分配，
     * 若第二路注册失败，只回滚 B，不能释放已在处理旧连接断开回调的 A。 */
    if (ch == CP_CH_A && app_spp_init() != 0) {
        return -1;
    }
    hdl = app_spp_hdl_alloc(cp_local_id(ch));
    if (!hdl || app_spp_recieve_callback_register(hdl, spp_receive) != 0 ||
        app_spp_wakeup_callback_register(hdl, spp_wakeup) != 0 ||
        app_spp_state_callback_register(hdl, spp_state) != 0) {
        if (hdl) {
            app_spp_hdl_free(hdl);
        }
        if (ch == CP_CH_A) {
            app_spp_exit();
        }
        return -1;
    }
    handles[ch] = hdl;
    return 0;
}

void cp_spp_stop(void)
{
    if (!handles[CP_CH_A]) {
        return;
    }
    /* 退出时先撤销句柄的可见性，按 B、A 顺序释放，最后统一退出管理器。
     * 先断开仍有绑定的通道，避免 SDK 的释放路径持锁再调用断开接口。 */
    for (int ch = CP_CHANNELS - 1; ch >= 0; --ch) {
        void *hdl = handles[ch];
        handles[ch] = NULL;
        if (hdl) {
            if (app_spp_get_hdl_remote_addr(hdl)) {
                app_spp_disconnect(hdl);
            }
            app_spp_hdl_free(hdl);
        }
    }
    app_spp_exit();
}

#if CAR_TRACE_ENABLED
/* 车机任务独占。每次重新绑定时重置，只打首个发送结果和后续状态变化。
 * 同一分片在协议栈忙时可能每个节拍重试，不能每次都打印。 */
static unsigned char tx_seen;
static u32 last_tx_result;
#endif

int cp_spp_bind(unsigned char ch, const unsigned char *addr)
{
    u8 remote[6];

    if (ch >= CP_CHANNELS || !handles[ch]) {
        return -1;
    }
    if (!addr) {
        /* 正常断开时 SDK 已清过滤位。若连接和断开回调都早于业务任务，
         * 延后处理的连接事件可能再次设置旧地址，断开时需允许显式清理。 */
        return app_spp_clean_filter_remote_addr(handles[ch]);
    }

    /* 只有业务任务验过地址后才绑定。SDK 立即复制地址，不持有 remote。 */
    memcpy(remote, addr, sizeof(remote));
    int result = app_spp_set_filter_remote_addr(handles[ch], remote);
#if CAR_TRACE_ENABLED
    if (cp_sdp_mode() == CP_MODE_CARPLAY) {
        tx_seen = 0;
        CP_LOG("BIND local=0x%02X rc=%d\n", (unsigned)cp_local_id(ch), result);
    }
#endif
    return result;
}

/* BR67 的 avctp_user 用此函数判断连接数是否已满。它和调试字节均由
 * 当前 btstack_sdk.a 导出，升级库时需复核。 */
extern u8 is_1t2_connection(void);
#if CAR_TRACE_ENABLED
extern u8 l2cap_debug_enable;
#endif

static u8 submit_carplay_fe(u8 *remote, u8 *uuid, u8 local)
{
    u8 count = bt_get_total_connect_dev();
    u8 full = is_1t2_connection();
    u8 adjust = 0;

#if !TCFG_BT_DUAL_CONN_ENABLE
    /* 单机版在 soundbox.c 中固定设置为 1。已有经典蓝牙连接时，给同一
     * 手机补建 SPP 也会经过连接数检查。仅为这一次同步提交临时调整，
     * 不改变控制器连接数、自动回连台数或可发现设置。 */
    if (count == 1 && full) {
        const u8 *current = bt_get_current_remote_addr();
        adjust = current && !memcmp(current, remote, 6);
    }
#endif
    CP_LOG("FE begin count=%u full=%u adjust=%u\n",
           (unsigned)count, (unsigned)full, (unsigned)adjust);
#if CAR_TRACE_ENABLED
    /* SDK 会吞掉 bt_cmd_prepare 的错误，打开位 7 才会打印 cmd error。
     * 只在本次调用期间打开，结束后保留原有的调试配置。 */
    u8 debug = l2cap_debug_enable;
    l2cap_debug_enable = debug | 0x80;
#endif
    /* 上限是协议栈全局值。这里不等待回调、不打印、不提前返回。 */
    if (adjust) {
        bt_set_user_ctrl_conn_num(2);
    }
#if CAR_TRACE_ENABLED
    u8 submit_full = is_1t2_connection();
#endif
    u8 result = user_rfcomm_uuid_connect(remote, uuid, sizeof(cp_phone_uuid), local);
    if (adjust) {
        bt_set_user_ctrl_conn_num(1);
    }
#if CAR_TRACE_ENABLED
    l2cap_debug_enable = debug;
    CP_LOG("FE submit local=0x%02X sdk=%u submit_full=%u after_full=%u\n",
           (unsigned)local, (unsigned)result, (unsigned)submit_full,
           (unsigned)is_1t2_connection());
#endif
    return result;
}

int cp_spp_connect(unsigned char ch, const unsigned char *addr, unsigned char mode)
{
    u8 remote[6];
    u8 uuid[sizeof(cp_phone_uuid)];

    if (ch >= CP_CHANNELS || !handles[ch] || !addr) {
        return -1;
    }

    /* 旧板 iAP2 的本地 FF 对应手机 FE，CarLife 两侧则使用同一个 UUID。
     * 旧板 Android Auto 分支只填充临时数组，没有调用 RFCOMM_IF_connect。
     * 在协议栈入口再限制一次，防止将来新增模式时误发主动查询。 */
    const unsigned char *service = cp_report_uuid(mode, ch);
    if (!service) {
        return -1;
    }
    if (mode == CP_MODE_CARPLAY) {
        memcpy(uuid, cp_phone_uuid, sizeof(uuid));
    } else if (mode == CP_MODE_CARLIFE || mode == CP_MODE_HICAR) {
        /* HiCar 本地与远端 UUID 相同。通道和 UUID 由同一个 ch 选择。 */
        memcpy(uuid, service, sizeof(uuid));
    } else {
        return -1;
    }
    /* SDK 在本次调用中复制 UUID，寻呼地址由命令队列复制。返回 0 也可能
     * 是内部命令提交失败，必须等待建链事件，由业务任务控制重试和超时。 */
    memcpy(remote, addr, sizeof(remote));
    if (mode == CP_MODE_CARPLAY) {
        return submit_carplay_fe(remote, uuid, cp_local_id(ch)) ? 1 : 0;
    }
    u8 result = user_rfcomm_uuid_connect(remote, uuid, sizeof(uuid), cp_local_id(ch));
    return result ? 1 : 0;
}

int cp_spp_send(unsigned char ch, const unsigned char *addr, const unsigned char *data, unsigned short len)
{
    const u8 *bound;
    u32 result;

    if (ch >= CP_CHANNELS || !handles[ch] || !addr || !data || !len) {
        if (cp_sdp_mode() == CP_MODE_CARPLAY) {
            CP_LOG("TX invalid ch=%u len=%u\n", (unsigned)ch, (unsigned)len);
        }
        return -1;
    }
    /* 断链回调可能已到协议栈，业务任务尚未消费。拒绝对已失效的绑定或
     * 另一部手机发送，防止旧会话残留数据进入新连接。 */
    bound = app_spp_get_hdl_remote_addr(handles[ch]);
    if (!bound || memcmp(bound, addr, 6) != 0) {
        if (cp_sdp_mode() == CP_MODE_CARPLAY) {
            CP_LOG("TX binding=%s\n", bound ? "peer_mismatch" : "missing");
        }
        return -1;
    }

    /* 直接使用 BR67 按地址发送的扩展通道命令，避免在本版 app_spp_data_send
     * 的扩展通道分支重复释放管理锁。SDK 的参数类型没有 const，但入队时
     * 会复制地址及载荷。返回成功只代表已入队，不能把同一分片再次排队。 */
    result = bt_cmd_prepare_for_addr((u8 *)addr,
                                     ch == CP_CH_A ? USER_CTRL_SPP_SEND_DATA_ID_A :
                                                     USER_CTRL_SPP_SEND_DATA_ID_B,
                                     len, (u8 *)data);
#if CAR_TRACE_ENABLED
    if (cp_sdp_mode() == CP_MODE_CARPLAY && (!tx_seen || last_tx_result != result)) {
        CP_LOG("TX local=0x%02X len=%u sdk=%u\n", (unsigned)cp_local_id(ch),
               (unsigned)len, (unsigned)result);
        last_tx_result = result;
        tx_seen = 1;
    }
#endif
    switch (result) {
    case CMD_PREPARE_ERR_CODE_OK:
        return 0;
    case CMD_PREPARE_ERR_CODE_NO_MALLOC:
    case CMD_PREPARE_ERR_CODE_TOO_FAST:
    case CMD_PREPARE_ERR_CODE_CMD_MAX_NUM:
    case CMD_PREPARE_ERR_CODE_DATA_MAX_NUM:
        /* 这些返回值表示资源紧张或限流，当前数据尚未进入协议栈。 */
        return 1;
    default:
        return -1;
    }
}

void cp_spp_disconnect(unsigned char ch, const unsigned char *addr)
{
    const u8 *bound;
    u8 local_id = cp_local_id(ch);

    if (ch >= CP_CHANNELS || !handles[ch] || !addr) {
        return;
    }
    bound = app_spp_get_hdl_remote_addr(handles[ch]);
    if (bound && memcmp(bound, addr, 6) == 0) {
        /* 对当前手机，SDK 在提交断开命令的同时会清除地址过滤。 */
        app_spp_disconnect(handles[ch]);
    } else {
        /* 拒绝未获业务层接纳的连接时，不能借用或更改已绑定手机的地址。
         * BR67 扩展通道的断开参数只有 1 字节本地通道号。 */
        bt_cmd_prepare_for_addr((u8 *)addr, USER_CTRL_SPP_DISCONNECT_UPDATE,
                                sizeof(local_id), &local_id);
    }
}

#endif /* TCFG_CARPLAY_ENABLE */
