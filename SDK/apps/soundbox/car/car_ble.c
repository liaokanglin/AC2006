#ifdef CARPLAY_HOST_TEST
#include "car_config.h"
#else
#include "app_config.h"
#endif
#if TCFG_CARPLAY_ENABLE
#ifdef CARPLAY_HOST_TEST
#include "ble_stub.h"
#else
#include "system/includes.h"
#include "btstack/bluetooth.h"
#include "btstack/le/le_common_define.h"
/* 本版 BR67 库导出了队列空闲查询，头文件未声明。返回 1 只表示已取出
 * 命令，不能用它推断手机已经扫到广播或已经弹窗。 */
extern int ble_cmd_handler_is_idle(void);
#endif
#include "car_ble.h"
#include "carplay.h"
#include "carplay_port.h"
#include "car_app.h"
#include "car_device.h"
#include <string.h>

#if TCFG_DEBUG_UART_ENABLE
#define BLE_TRACE(...) printf("[CAR-BLE] " __VA_ARGS__)
#else
#define BLE_TRACE(...) ((void)0)
#endif

/* AC695 的 le_trans_data.c 使用传统可连接广播，三个广播信道，间隔 100 ms。
 * AF 的首字节只选择缓存，不属于空口数据。ADV 和 RSP 各自最多 31 字节。 */
#define ADV_BYTES       31
#define ADV_INTERVAL    160
#define NO_LINK         0xffffu
#define STOP_GUARD_MS   20u
#define EXIT_LIMIT_MS   500u

struct ad_packet {
    unsigned char len;
    unsigned char bytes[ADV_BYTES];
};
struct ad_pair {
    struct ad_packet adv, rsp;
};

/* 三份数据互不借用指针。AF 可以紧跟 B5 到达，B5 也可能先于 BT 初始化。
 * cache 只供 AF 修改，requested 是最近一次 B5 拍下的内容，live 的地址交给
 * SDK 异步命令队列。停播命令被取走且经过保护时间后才允许复用 live。 */
static struct ad_pair cache, requested, live;
static struct {
    unsigned char host_rsp;         /* AF 01 长度为零也表示主控明确指定了响应 */
    unsigned char enabled;          /* 来自海奇的开关，和 BR 开关 02/03 分开 */
    unsigned char restart;          /* 不能把同一批 UART 内的 B6 + B5 抵消 */
    unsigned char submitted;        /* 已向 SDK 提交开播，连接建立后广播自动停止 */
    unsigned char draining;         /* 1 等停播命令出队，2 等控制器处理停播 */
    unsigned char waiting;          /* 队列持续忙时只报一次卡在哪个步骤 */
    unsigned char disconnecting;    /* B6 只对当前 LE 连接发一次断开 */
    unsigned char same_address;     /* 进入 HiCar 时暂借 BR 地址，退出时恢复原值 */
    unsigned char original[6];
    unsigned char restore_failed;   /* 恢复派生地址失败时降低重试和打印频率 */
    unsigned int restore_at;
    unsigned char exiting;
    unsigned int stopped_at, exit_at;
} ble;

/* 单 LE 链路。协议栈回调只写句柄和断开计数，不在回调里排队开播或回复串口。
 * 句柄 0 也是合法值。断开计数可捕获两个轮询之间很快完成的连接和断开。 */
static volatile unsigned short le_handle = NO_LINK;
static volatile unsigned int disconnects;
static unsigned int seen_disconnects;

static void le_event(unsigned char type, unsigned short channel,
                     unsigned char *packet, unsigned short size)
{
    (void)channel;
    if (type != HCI_EVENT_PACKET || size < 6) {
        return;
    }
    if (packet[0] == HCI_EVENT_LE_META && !packet[3] &&
        (packet[2] == HCI_SUBEVENT_LE_CONNECTION_COMPLETE ||
         packet[2] == HCI_SUBEVENT_LE_ENHANCED_CONNECTION_COMPLETE)) {
        le_handle = packet[4] | (packet[5] << 8);
    } else if (packet[0] == HCI_EVENT_DISCONNECTION_COMPLETE && !packet[2] &&
               le_handle == (packet[3] | (packet[4] << 8))) {
        le_handle = NO_LINK;
        ++disconnects;
    }
}

/* 保留 AC695 的 ADV_IND。若手机实际建立 LE 链路，只开放 GAP 设备名读取，
 * 不开放写入或透传服务。HiCar 的 FE35/FE36 始终通过经典蓝牙 SDP 发布。 */
static const unsigned char gap_db[] = {
    /* 主服务 1800，特征声明 READ，动态读取值 2A00，最后两字节为表尾。 */
    10, 0, 2, 0, 1, 0, 0, 0x28, 0, 0x18,
    13, 0, 2, 0, 2, 0, 3, 0x28, 2, 3, 0, 0, 0x2a,
     8, 0, 2, 1, 3, 0, 0, 0x2a,
     0, 0
};

/* 旧板未收到 AF 01 时，扫描响应为完整本地名加 (BLE)。本阶段尚未接入
 * 独立的 B2 改名，使用本机配置名。给 AD 长度、类型及后缀留出空间。
 * 海奇发过 AF 01 后始终以其原始数据为准，包括明确要求的空响应。 */
static unsigned char gap_name(unsigned char *out)
{
    static const unsigned char suffix[] = "(BLE)";
    unsigned char n = car_device_read_name(out, ADV_BYTES - 2 - (sizeof(suffix) - 1));
    memcpy(out + n, suffix, sizeof(suffix) - 1);
    return n + sizeof(suffix) - 1;
}

static unsigned short read_gap(unsigned short conn, unsigned short attr,
                               unsigned short offset, unsigned char *out, unsigned short capacity)
{
    unsigned char name[32];
    (void)conn;
    if (attr != 3) {
        return 0;
    }
    unsigned short n = gap_name(name);
    if (!out) {
        return n; /* ATT 首次询问总长度，后续可能分片读取。 */
    }
    if (offset >= n) {
        return 0;
    }
    n -= offset;
    if (n > capacity) {
        n = capacity;
    }
    memcpy(out, name + offset, n);
    return n;
}

/* 覆盖 BR67 btstack 中的弱入口，仅初始化服务，严禁上电自行启动广播。 */
void ble_profile_init(void)
{
    le_handle = NO_LINK;
    le_device_db_init();
    att_server_init(gap_db, read_gap, NULL);
    hci_event_callback_set(le_event);
}

/* 仅诊断 AD 结构。返回 1 表示含 Service Data，0 表示未见，-1 表示长度
 * 越界。类型 16 本身不能证明 Nearby 内容正确，海奇的原始字节一律不改。 */
#if TCFG_DEBUG_UART_ENABLE
static int has_service_data(const struct ad_packet *p)
{
    int found = 0;
    for (unsigned int i = 0; i < p->len; ) {
        unsigned int size = p->bytes[i++];
        if (!size) {
            break;
        }
        if (size > p->len - i) {
            return -1;
        }
        if (p->bytes[i] == 0x16) {
            found = 1;
        }
        i += size;
    }
    return found;
}
#endif

enum car_cmd_result car_ble_command(unsigned char cmd, const unsigned char *data,
                                    unsigned short len)
{
    if (cmd == GX_SET_BLE_ADV_DATA) {
        if (!len || data[0] > 1 || len > ADV_BYTES + 1) {
            /* 旧板的缓存多留一字节。真实传统广播装不下 32 字节，拒绝整帧，
             * 保留上一份有效数据，避免截断长度字段后手机无法解析。 */
            unsigned char reason = 5;
            BLE_TRACE("AF rejected len=%u\n", (unsigned int)len);
            car_app_reply(MY_CMD_ERR, &reason, 1);
            return CAR_CMD_BAD_ARGUMENT;
        }
        struct ad_packet *p = data[0] ? &cache.rsp : &cache.adv;
        if (data[0]) {
            ble.host_rsp = 1;
        }
        p->len = len - 1;
        memcpy(p->bytes, data + 1, p->len); /* AF 01 无后续字节时清空旧扫描响应 */
        BLE_TRACE("AF %02x len=%u ad16=%d\n", data[0], p->len, has_service_data(p));
    } else if (cmd == GX_GET_HID_DEVICE_STATUS) {
        /* B8 只报告 LE 是否连接。正在广播但无人连接时，正确值仍是 00。 */
        unsigned char connected = le_handle != NO_LINK;
        car_app_reply(GX_SEND_HID_STATUS, &connected, 1);
        return CAR_CMD_MATCHED;
    } else if (cmd == GX_SET_HID_RADIO_FREQ_STOP) {
        ble.enabled = 0;
        ble.restart = 1;
        BLE_TRACE("B6 off requested\n");
    } else if (cmd == GX_SET_HID_RADIO_FREQ_START && ble.enabled) {
        /* AC695 的 set_adv_enable 在已广播或已连接时直接返回。不能因海奇
         * 重发 B5 而踢掉已连接的手机，换包仍要以 B6 开始。 */
        BLE_TRACE("B5 already enabled\n");
    } else if (cmd == GX_SET_HID_RADIO_FREQ_START) {
        requested = cache;
        if (!ble.host_rsp) {
            unsigned char n = gap_name(requested.rsp.bytes + 2);
            requested.rsp.bytes[0] = n + 1;
            requested.rsp.bytes[1] = 0x09;
            requested.rsp.len = n + 2;
        }
        ble.enabled = requested.adv.len != 0;
        ble.restart = 1;
        BLE_TRACE("B5 adv=%u rsp=%u\n", requested.adv.len, requested.rsp.len);
        if (!ble.enabled) {
            /* 不把默认 HID 数据冒充海奇的发现包。AF 仅写缓存，补齐后需再发 B5。 */
            BLE_TRACE("empty ADV, need AF 00 then B5\n");
        }
    }
    car_app_reply(MY_CMD_OK, NULL, 0); /* 与 AC695 一样，00 确认命令已接收 */
    return CAR_CMD_MATCHED;
}

void car_ble_leave_hicar(void)
{
    /* 切走后不能把本次 HiCar 发现包用派生地址重新发出。新会话由海奇重新下发。 */
    ble.enabled = 0;
    ble.restart = 1;
    ble.host_rsp = 0;
    memset(&cache, 0, sizeof(cache));
}

/* 只能在广播已停、LE 已断时调用。地址沿用 C9 的 SDK 字节顺序，不作倒序。
 * 先保存启动时设置的派生地址，避免退出 HiCar 后影响其他模式。 */
static int switch_address(unsigned char hicar)
{
    unsigned char current[6], target[6];
    if (le_controller_get_mac(current)) {
        return -1;
    }
    if (hicar && !ble.same_address) {
        memcpy(ble.original, current, 6);
    }
    memcpy(target, hicar ? car_device_mac() : ble.original, 6);
    if (memcmp(current, target, 6) && le_controller_set_mac(target)) {
        return -1;
    }
    /* 切入后若回读异常，仍需保留原地址供恢复。只有确认恢复成功才能清标志。 */
    if (hicar) {
        ble.same_address = 1;
    }
    if (le_controller_get_mac(current) || memcmp(current, target, 6)) {
        return -1;
    }
    ble.same_address = hicar;
    ble.restore_failed = 0;
    BLE_TRACE("addr verified same_br=%u\n", !memcmp(current, car_device_mac(), 6));
    return 0;
}

/* 每一步都检查 SDK 返回值。队列忙时保留当前步骤，下一轮只重试未入队
 * 的命令，不能在设置数据失败后继续启用旧广播。地址类型 0 代表公开地址。 */
enum start_step { BLE_STEP_OFF, BLE_STEP_PUBLIC_ADDR, BLE_STEP_PARAM, BLE_STEP_ADV, BLE_STEP_RSP, BLE_STEP_ENABLE };
static enum start_step step;

static int submit_step(void)
{
    switch (step) {
    case BLE_STEP_PUBLIC_ADDR: return ble_op_set_own_address_type(0);
    case BLE_STEP_PARAM:       return ble_op_set_adv_param(ADV_INTERVAL, ADV_IND, ADV_CHANNEL_ALL);
    case BLE_STEP_ADV:         return ble_op_set_adv_data(live.adv.len, live.adv.bytes);
    case BLE_STEP_RSP:         return ble_op_set_rsp_data(live.rsp.len, live.rsp.bytes);
    case BLE_STEP_ENABLE:      return ble_op_adv_enable(1);
    default:                  return -1;
    }
}

/* 停止和重新配置分轮处理。B6 后即使 AF/B5 已经收齐，也必须先处理旧链路，
 * 并让 SDK 取完引用 live 的旧命令，禁止在串口任务里延时阻塞。 */
static int stop_pending(void)
{
    unsigned short handle = le_handle;
    if (handle != NO_LINK) {
        if (!ble.disconnecting && !ble_op_disconnect(handle)) {
            ble.disconnecting = 1;
        }
        return 1;
    }
    if ((ble.submitted || step != BLE_STEP_OFF) && !ble.draining) {
        int ret = ble_op_adv_enable(0);
        if (ret) {
            return 1;
        }
        ble.submitted = 0;
        step = BLE_STEP_OFF;
        ble.draining = 1;
        ble.waiting = 0;
        BLE_TRACE("stop queued\n");
    }
    if (ble.draining) {
        /* 如果栈长时间忙，不能把排队等待算作控制器的停播保护时间。 */
        if (!ble_cmd_handler_is_idle()) {
            return 1;
        }
        if (ble.draining == 1) {
            ble.stopped_at = cp_now();
            ble.draining = 2;
        }
        if (cp_now() - ble.stopped_at < STOP_GUARD_MS) {
            return 1;
        }
        ble.draining = 0;
    }
    ble.restart = 0;
    return 0;
}

void car_ble_poll(unsigned char mode)
{
    unsigned char hicar = mode == CP_MODE_HICAR;
    unsigned char allowed = ble.enabled && (!hicar || cp_sdp_mode() == CP_MODE_HICAR);
    if (seen_disconnects != disconnects) {
        seen_disconnects = disconnects;
        ble.disconnecting = 0;
        ble.submitted = 0; /* ADV_IND 在连接建立后自动停播。仅 B5 仍有效时恢复。 */
    }
    /* 经典蓝牙 03 后马上 02 可能使 SDP 很快恢复。停播尚未完成时仍然
     * 走完原来的等待流程，禁止提前覆盖 SDK 正在读取的 live 缓冲区。 */
    if (ble.restart || ble.draining || ble.disconnecting || !allowed || ble.same_address != hicar) {
        if (stop_pending()) {
            return;
        }
        if (!hicar && ble.same_address) {
            if (ble.restore_failed && cp_now() - ble.restore_at < 100u) {
                return;
            }
            if (switch_address(0)) {
                if (!ble.restore_failed) {
                    BLE_TRACE("restore addr failed\n");
                }
                ble.restore_failed = 1;
                ble.restore_at = cp_now();
                return;
            }
        }
    }
    if (!allowed || ble.submitted || le_handle != NO_LINK) {
        return;
    }
    if (step == BLE_STEP_OFF) {
        if (hicar && switch_address(1)) {
            ble.enabled = 0;
            BLE_TRACE("addr mismatch, ADV blocked\n");
            return;
        }
        live = requested;
        step = BLE_STEP_PUBLIC_ADDR;
    }
    while (step != BLE_STEP_OFF) {
        int ret = submit_step();
        if (ret == BLE_CMD_RET_BUSY || ret == BLE_BUFFER_FULL) {
            if (!ble.waiting) {
                BLE_TRACE("queue busy step=%u ret=%d\n", (unsigned int)step, ret);
                ble.waiting = 1;
            }
            return;
        }
        ble.waiting = 0;
        if (ret) {
            BLE_TRACE("start failed step=%u ret=%d\n", (unsigned int)step, ret);
            ble.enabled = 0;
            return;
        }
        if (step == BLE_STEP_ENABLE) {
            ble.submitted = 1;
            step = BLE_STEP_OFF;
            BLE_TRACE("start queued mode=%u adv=%u rsp=%u\n", mode, live.adv.len, live.rsp.len);
        } else {
            ++step;
        }
    }
}

int car_ble_stopping(void)
{
    if (!ble.exiting) {
        ble.exiting = 1;
        ble.exit_at = cp_now();
        car_ble_leave_hicar();
    }
    car_ble_poll(CP_MODE_BT);
    if (ble.restart || ble.same_address) {
        if (cp_now() - ble.exit_at < EXIT_LIMIT_MS) {
            return 1;
        }
        BLE_TRACE("stop timeout, stack exiting\n");
    }
    /* 协议栈随后销毁。下次 CP_READY 必须等待新的海奇指令。 */
    memset(&ble, 0, sizeof(ble));
    step = BLE_STEP_OFF;
    le_handle = NO_LINK;
    return 0;
}
#endif /* TCFG_CARPLAY_ENABLE */
