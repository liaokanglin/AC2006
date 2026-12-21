#include "app_config.h"

#if TCFG_CARPLAY_ENABLE

#include "app_ble_spp_api.h"
#include "carplay.h"
#include "carplay_spp.h"

/*
 * BR67 的扩展通道用不同的发送命令。0x0A 对应 ID_A，必须和本地 SDP
 * 记录、句柄分配及主动连接的 local_cid 一致。若将来改动通道，需要同时
 * 核实 SDK 是否注册了新通道，并修改发送命令，不能误发到默认的 SPP。
 */
#if CP_LOCAL_ID != 0x0a
#error "Check the RFCOMM channel and USER_CTRL_SPP_SEND_DATA_ID_A together"
#endif

/* 此接口由本版 btstack_sdk.a 中的 avctp_user 提供，SDK 公共头未声明。
 * local_cid 是本机通道，手机端的 RFCOMM 通道由协议栈根据 UUID 查询。 */
extern u8 user_rfcomm_uuid_connect(u8 *addr, u8 *uuid, u8 uuid_len, u8 local_cid);

/*
 * 只有业务任务创建、使用和释放句柄。蓝牙任务只比较回调携带的句柄，
 * 不解引用此指针。注册完成后才发布，退出时先撤销，避免处理半初始化
 * 或正在销毁的句柄。句柄内的回调列表和地址过滤由 SDK 自己加锁。
 */
static void *volatile spp_hdl;

/*
 * BR67 在持有 SPP 管理锁时调用下列回调。cp_post 在返回前复制地址和
 * 内容，不能保存协议栈指针，也不能在此重新进入 app_spp_* 或等待串口。
 * RFCOMM 是字节流，一次回调可能包含半帧或多帧，完整交给业务任务处理。
 */
static void spp_receive(void *hdl, void *addr, u8 *buf, u16 len)
{
    if (hdl && hdl == spp_hdl && addr && buf && len) {
        cp_post(CP_SPP_DATA, addr, buf, len);
    }
}

static void spp_state(void *hdl, void *addr, u8 state)
{
    if (!hdl || hdl != spp_hdl || !addr) {
        return;
    }
    if (state == SPP_USER_ST_CONNECT) {
        cp_post(CP_SPP_UP, addr, NULL, 0);
    } else if (state == SPP_USER_ST_DISCONN) {
        cp_post(CP_SPP_DOWN, addr, NULL, 0);
    }
}

static void spp_wakeup(void *hdl)
{
    /* SDK 唤醒只携带本地句柄。当前手机由业务任务决定，唤醒本身不确认收包。 */
    if (hdl && hdl == spp_hdl) {
        cp_post(CP_SPP_WAKE, NULL, NULL, 0);
    }
}

/*
 * 覆盖 BR67 协议栈的同名弱回调。flag 为 0 时协议栈已经根据查询结果
 * 调用了 multi_spp_connect_channel，不能重复发起连接或提前上报连通。
 * 查询失败时 SDK 不提供地址，重试周期和截止时间由业务任务管理。
 */
/* 禁止链接期内联，便于离线检查最终使用的回调及上板时下断点。 */
__attribute__((noinline)) u8 user_sdp_uuid_connect_result(u8 flag)
{
    if (flag && spp_hdl) {
        cp_post(CP_SDP_MISS, NULL, NULL, 0);
    }
    return 0;
}

int cp_spp_start(void)
{
    void *hdl;

    if (spp_hdl) {
        return 0;
    }

    /* CarPlay 独占本工程的 SPP 管理器。若其他功能已初始化管理器，
     * 不得擅自释放其资源，也不能把重复初始化视为本模块启动成功。 */
    if (app_spp_init() != 0) {
        return -1;
    }

    /* SDK 按传入的 local_id 分派事件，分配句柄时尚未指定手机。
     * 这里保留未过滤状态，兼容手机主动连接和本机主动连接两条路径。 */
    hdl = app_spp_hdl_alloc(CP_LOCAL_ID);
    if (!hdl) {
        app_spp_exit();
        return -1;
    }

    /* 三项回调都属于此句柄。部分注册失败也要先摘除并释放句柄，
     * 再退出管理器，避免下次启动访问旧回调或泄漏句柄。 */
    if (app_spp_recieve_callback_register(hdl, spp_receive) != 0 ||
        app_spp_wakeup_callback_register(hdl, spp_wakeup) != 0 ||
        app_spp_state_callback_register(hdl, spp_state) != 0) {
        app_spp_hdl_free(hdl);
        app_spp_exit();
        return -1;
    }
    spp_hdl = hdl;
    return 0;
}

void cp_spp_stop(void)
{
    void *hdl = spp_hdl;

    if (!hdl) {
        return;
    }
    spp_hdl = NULL;

    /* 已绑定时先发断开命令并清除过滤位。这样 hdl_free 在持有 SDK
     * 管理锁时无需再嵌套调用断开接口。app_spp_exit 会清空管理器，
     * 所有句柄都应在此之前释放。 */
    if (app_spp_get_hdl_remote_addr(hdl)) {
        app_spp_disconnect(hdl);
    }
    app_spp_hdl_free(hdl);
    app_spp_exit();
}

int cp_spp_bind(const unsigned char *addr)
{
    u8 remote[6];

    if (!spp_hdl) {
        return -1;
    }
    if (!addr) {
        /* 正常断开时 SDK 已清过滤位。若连接和断开回调都早于业务任务，
         * 延后处理的连接事件可能再次设置旧地址，断开时需允许显式清理。 */
        return app_spp_clean_filter_remote_addr(spp_hdl);
    }

    /* 只有业务任务验过地址后才绑定。SDK 立即复制地址，不持有 remote。 */
    memcpy(remote, addr, sizeof(remote));
    return app_spp_set_filter_remote_addr(spp_hdl, remote);
}

int cp_spp_connect(const unsigned char *addr)
{
    u8 remote[6];
    u8 uuid[sizeof(cp_phone_uuid)];

    if (!spp_hdl || !addr) {
        return -1;
    }

    /* 主动查询手机提供的 FE 服务，本地对外公布的 FF 服务不能用于此处。
     * SDK 在本次调用中复制 UUID，寻呼地址由命令队列复制。返回 0 也可能
     * 是内部命令提交失败，必须等待建链事件，由业务任务控制重试和超时。 */
    memcpy(remote, addr, sizeof(remote));
    memcpy(uuid, cp_phone_uuid, sizeof(uuid));
    return user_rfcomm_uuid_connect(remote, uuid, sizeof(uuid), CP_LOCAL_ID) ? -1 : 0;
}

int cp_spp_send(const unsigned char *addr, const unsigned char *data, unsigned short len)
{
    const u8 *bound;
    u32 result;

    if (!spp_hdl || !addr || !data || !len) {
        return -1;
    }
    /* 断链回调可能已到协议栈，业务任务尚未消费。拒绝对已失效的绑定或
     * 另一部手机发送，防止旧会话残留数据进入新连接。 */
    bound = app_spp_get_hdl_remote_addr(spp_hdl);
    if (!bound || memcmp(bound, addr, 6) != 0) {
        return -1;
    }

    /* 直接使用 BR67 按地址发送的扩展通道命令，避免在本版 app_spp_data_send
     * 的扩展通道分支重复释放管理锁。SDK 的参数类型没有 const，但入队时
     * 会复制地址及载荷。返回成功只代表已入队，不能把同一分片再次排队。 */
    result = bt_cmd_prepare_for_addr((u8 *)addr, USER_CTRL_SPP_SEND_DATA_ID_A,
                                     len, (u8 *)data);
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

void cp_spp_disconnect(const unsigned char *addr)
{
    const u8 *bound;
    u8 local_id = CP_LOCAL_ID;

    if (!spp_hdl || !addr) {
        return;
    }
    bound = app_spp_get_hdl_remote_addr(spp_hdl);
    if (bound && memcmp(bound, addr, 6) == 0) {
        /* 对当前手机，SDK 在提交断开命令的同时会清除地址过滤。 */
        app_spp_disconnect(spp_hdl);
    } else {
        /* 拒绝未获业务层接纳的连接时，不能借用或更改已绑定手机的地址。
         * BR67 扩展通道的断开参数只有 1 字节本地通道号。 */
        bt_cmd_prepare_for_addr((u8 *)addr, USER_CTRL_SPP_DISCONNECT_UPDATE,
                                sizeof(local_id), &local_id);
    }
}

#endif /* TCFG_CARPLAY_ENABLE */
