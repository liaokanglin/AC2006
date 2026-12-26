#ifdef CARPLAY_HOST_TEST
#include "car_config.h"
#else
#include <stdint.h>
#include "app_config.h"
#endif
#if TCFG_CARPLAY_ENABLE
#ifdef CARPLAY_HOST_TEST
#include "ble_stub.h"
#else
#include "system/includes.h"
#include "app_power_manage.h"
#include "user_cfg_id.h"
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

#include "car_trace.h"
#define BLE_TRACE(...) CAR_TRACE("[BLE] " __VA_ARGS__)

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

/* AC695 le_trans_data.h 的 6 个输入报告。0x2f 是输出报告，不占输入 ID。
 * 保留原有特征句柄，手机缓存的 Report Reference 才能找到同一条通知。 */
static const unsigned char report_handle[] = {0, 0x27, 0x2b, 0x32, 0x36, 0x3a, 0x3e};
static const unsigned char default_map[] = {
    /* AC695 g_hudi_bluetooth_hid_kbd_mouse_disc，鼠标、键盘、媒体按键。 */
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x01, 0x09, 0x01, 0xA1, 0x00,
    0x05, 0x09, 0x19, 0x01, 0x29, 0x05, 0x15, 0x00, 0x25, 0x01, 0x95, 0x05,
    0x75, 0x01, 0x81, 0x02, 0x95, 0x01, 0x75, 0x03, 0x81, 0x01, 0x05, 0x01,
    0x09, 0x30, 0x09, 0x31, 0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08,
    0x95, 0x03, 0x81, 0x06, 0xC0, 0xC0, 0x05, 0x01, 0x09, 0x06, 0xA1, 0x01,
    0x85, 0x02, 0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00, 0x25, 0x01,
    0x75, 0x01, 0x95, 0x08, 0x81, 0x02, 0x95, 0x01, 0x75, 0x08, 0x81, 0x01,
    0x95, 0x03, 0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x03, 0x91, 0x02,
    0x95, 0x05, 0x75, 0x01, 0x91, 0x01, 0x95, 0x06, 0x75, 0x08, 0x15, 0x00,
    0x26, 0xFF, 0x00, 0x05, 0x07, 0x19, 0x00, 0x2A, 0xFF, 0x00, 0x81, 0x00,
    0xC0, 0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x05, 0x75, 0x10, 0x95,
    0x01, 0x15, 0x00, 0x26, 0x8C, 0x02, 0x19, 0x00, 0x2A, 0x8C, 0x02, 0x81,
    0x00, 0xC0,
};

/* 与 BR67 demo 使用相同的 ATT 表布局。只发布标准服务，不接入 SDK 演示透传。
 * DECL 声明后一个句柄的特征，CCC 是客户端订阅开关，REF 是报告 ID 和方向。 */
#define SERVICE(h, id) 10,0, 2,0, h,0, 0,0x28, id,0x18
#define DECL(h, flags, id) 13,0, 2,0, h,0, 3,0x28, flags,(h)+1,0, id,0x2a
#define DYN(h, flags, id) 8,0, flags,1, h,0, id,0x2a
#define CCC(h) 10,0, 0x0a,1, h,0, 2,0x29, 0,0
#define REF(h, id, dir) 10,0, 2,0, h,0, 8,0x29, id,dir
#define INPUT_REPORT(h,id) DECL((h)-1,0x1a,0x4d), DYN(h,0x1a,0x4d), CCC((h)+1), REF((h)+2,id,1)
static const unsigned char gap_db[] = {
    SERVICE(1,0), DECL(2,2,0), DYN(3,2,0),
    DECL(4,2,1), 10,0, 2,0, 5,0, 1,0x2a, 0xc1,3,  /* HID Keyboard */
    SERVICE(8,1), DECL(9,0x20,5), DYN(10,0x20,5), CCC(11),
    SERVICE(0x0c,0x0a), DECL(0x1d,2,0x50),
    15,0, 2,4, 0x1e,0, 0x50,0x2a, 2,0xac,5,0xad,0x12,0x1b,1, /* 量产 PnP ID */
    SERVICE(0x1f,0x0f), DECL(0x20,0x12,0x19), DYN(0x21,0x12,0x19), CCC(0x22),
    SERVICE(0x23,0x12),
    DECL(0x24,6,0x4e), 9,0, 6,0, 0x25,0, 0x4e,0x2a, 1,
    INPUT_REPORT(0x27,1), INPUT_REPORT(0x2b,2),
    DECL(0x2e,0x0e,0x4d), DYN(0x2f,0x0e,0x4d), REF(0x30,1,2),
    INPUT_REPORT(0x32,3), INPUT_REPORT(0x36,4),
    INPUT_REPORT(0x3a,5), INPUT_REPORT(0x3e,6),
    DECL(0x41,2,0x4b), DYN(0x42,2,0x4b),
    DECL(0x43,0x1a,0x33), DYN(0x44,0x1a,0x33), CCC(0x45),
    DECL(0x46,2,0x4a), 12,0, 2,0, 0x47,0, 0x4a,0x2a, 1,1,0,3,
    DECL(0x48,4,0x4c), DYN(0x49,4,0x4c),
    0,0
};
#undef SERVICE
#undef DECL
#undef DYN
#undef CCC
#undef REF
#undef INPUT_REPORT

static unsigned char hid_map[512], ble_name[32];
static unsigned short map_len;
static unsigned char loaded, boot_ack, clear_pending;
static const struct ad_packet hid_adv = {
    11, {2,1,6, 3,3,0x12,0x18, 3,0x19,0xc1,3} /* 6951 默认 1812、键盘外观 */
};
static volatile unsigned short le_handle = NO_LINK;
static volatile unsigned int le_changes;
static unsigned int seen_changes;
static volatile int att_result;
static unsigned char first_pair;
#if CAR_TRACE_ENABLED
/* 仅记录最近一次断开原因和 MTU 提交结果，由任务汇总，不在栈内写串口。 */
static volatile unsigned char down_reason;
static volatile unsigned short negotiated_mtu;
static volatile int mtu_result;
#endif

/* B3 只回名称原文。ATT 与默认扫描响应才追加 (BLE)，主控 AF 01 永远优先。 */
static unsigned char local_name(unsigned char *out, unsigned char max)
{
    unsigned char n = 0;
    while (n < max && ble_name[n]) {
        out[n] = ble_name[n];
        n++;
    }
    return n;
}

static unsigned char gap_name(unsigned char *out)
{
    static const unsigned char suffix[] = "(BLE)";
    unsigned char n = local_name(out, ADV_BYTES - 2 - (sizeof(suffix) - 1));
    memcpy(out + n, suffix, sizeof(suffix) - 1);
    return n + sizeof(suffix) - 1;
}

static void default_rsp(void)
{
    unsigned char n = gap_name(requested.rsp.bytes + 2);
    requested.rsp.bytes[0] = n + 1;
    requested.rsp.bytes[1] = 0x09;
    requested.rsp.len = n + 2;
}

/* 只在车机任务读写 VM。直接用 syscfg_read 的返回长度，避免另存长度后断电不一致。
 * 6951 的 B0 变更不立即复位，开机标志仅首次读取，在栈就绪后的任务里回 00。 */
static void load_hid(void)
{
    if (loaded) {
        return;
    }
    int n = syscfg_read(CFG_CAR_HID_MAP, hid_map, sizeof(hid_map));
    map_len = n > 0 && n <= (int)sizeof(hid_map) ? n : 0;
    int name = syscfg_read(CFG_CAR_BLE_NAME, ble_name, sizeof(ble_name));
    if (name < 2 || name > (int)sizeof(ble_name) || ble_name[name - 1]) {
        /* 6951 user_cfg_new.c 的出厂 BLE 名，与经典蓝牙改名相互独立。 */
        memcpy(ble_name, "jl_soundbox_ble", sizeof("jl_soundbox_ble"));
    }
    unsigned char flag = 0;
    boot_ack = map_len && syscfg_read(CFG_CAR_HID_RESET, &flag, 1) == 1 && flag == 1;
    if (cp_soft_reset() && cp_selected_mode() != CP_MODE_HICAR &&
        syscfg_read(CFG_CAR_BLE_OPEN, &flag, 1) == 1 && flag == 1) {
        requested.adv.len = 0;
        default_rsp();
        ble.enabled = 1;
        BLE_TRACE("soft reset restore HID ADV\n");
    }
    loaded = 1;
    BLE_TRACE("load map=%d name=%d boot_ack=%u\n", n, name, boot_ack);
}

static int is_ccc(unsigned short attr)
{
    for (unsigned int i = 1; i < sizeof(report_handle); i++) {
        if (attr == report_handle[i] + 1) {
            return 1;
        }
    }
    return attr == 0x0b || attr == 0x22 || attr == 0x45;
}

/* 长读第一次 out 为空，后续按实际偏移分片。锁仅保护与 UART 共用的名称和报告。 */
static unsigned short read_gap(unsigned short conn, unsigned short attr,
                               unsigned short offset, unsigned char *out, unsigned short capacity)
{
    unsigned char buf[32];
    const unsigned char *value = buf;
    unsigned short n;
    (void)conn;
    if (attr == 3 || attr == 0x42) {
        cp_lock();
        if (attr == 3) {
            n = gap_name(buf);
        } else {
            value = map_len ? hid_map : default_map;
            n = map_len ? map_len : sizeof(default_map);
        }
    } else if (attr == 0x21) {
        buf[0] = get_vbat_percent();
        n = 1;
    } else if (is_ccc(attr)) {
        buf[0] = att_get_ccc_config(attr);
        buf[1] = 0;
        n = 2;
    } else {
        return 0;
    }
    if (out) {
        n = offset < n ? n - offset : 0;
        if (n > capacity) {
            n = capacity;
        }
        if (n) {
            memcpy(out, value + offset, n);
        }
    }
    if (attr == 3 || attr == 0x42) {
        cp_unlock();
    }
    return n;
}

static int write_hid(unsigned short conn, unsigned short attr, unsigned short transaction,
                     unsigned short offset, unsigned char *data, unsigned short len)
{
    if (!is_ccc(attr)) {
        return 0; /* 量产输出报告及控制点无本地业务。 */
    }
    if (conn != le_handle || offset || transaction) {
        return 0x07; /* ATT Invalid Offset */
    }
    if (!data || len != 2 || data[1] || (data[0] && data[0] != (attr == 0x0b ? 2 : 1))) {
        return 0x0d; /* ATT Invalid Attribute Value Length */
    }
    att_set_ccc_config(attr, data[0]);
    return 0;
}

static void pairing_event(unsigned char type, unsigned short channel,
                          unsigned char *packet, unsigned short size)
{
    (void)channel;
    if (type == HCI_EVENT_PACKET && size >= 4 && packet[0] == SM_EVENT_JUST_WORKS_REQUEST) {
        first_pair = 1;
        sm_just_works_confirm(packet[2] | (packet[3] << 8));
    }
}

/* 参考 BR67 le_trans_data.c 的 ATT 发送缓冲区和初始化次序，静态区须 4 字节对齐。
 * 回调中不写串口。单连接的建立和断开严格交替，计数保留两次轮询之间的快速变化。 */
#define HID_MTU 200
static unsigned char att_ram[ATT_CTRL_BLOCK_SIZE + HID_MTU + 512] __attribute__((aligned(4)));
static void le_event(unsigned char type, unsigned short channel,
                     unsigned char *packet, unsigned short size)
{
    (void)channel;
    if (type != HCI_EVENT_PACKET || size < 6) {
        return;
    }
    if (packet[0] == HCI_EVENT_LE_META && !packet[3] && le_handle == NO_LINK &&
        (packet[2] == HCI_SUBEVENT_LE_CONNECTION_COMPLETE ||
         packet[2] == HCI_SUBEVENT_LE_ENHANCED_CONNECTION_COMPLETE)) {
        unsigned short handle = packet[4] | (packet[5] << 8);
        first_pair = 0;
        att_result = ble_op_att_send_init(handle, att_ram, sizeof(att_ram), HID_MTU);
        le_handle = handle;
        ++le_changes;
    } else if (packet[0] == HCI_EVENT_DISCONNECTION_COMPLETE && !packet[2] &&
               le_handle == (packet[3] | (packet[4] << 8))) {
#if CAR_TRACE_ENABLED
        down_reason = packet[5];
#endif
        le_handle = NO_LINK;
        att_result = ble_op_att_send_init(0, NULL, 0, 0);
        ++le_changes;
    } else if (packet[0] == HCI_EVENT_ENCRYPTION_CHANGE && !packet[2] && packet[5] &&
               !first_pair && le_handle == (packet[3] | (packet[4] << 8))) {
        /* 旧板仅在已配对手机恢复加密后重新启用报告，首次连接须由客户端订阅。 */
        for (unsigned int i = 1; i < sizeof(report_handle); i++) {
            att_set_ccc_config(report_handle[i] + 1, ATT_OP_NOTIFY);
        }
        att_set_ccc_config(0x22, ATT_OP_NOTIFY);
        att_set_ccc_config(0x45, ATT_OP_NOTIFY);
    } else if (packet[0] == ATT_EVENT_MTU_EXCHANGE_COMPLETE &&
               le_handle == (packet[2] | (packet[3] << 8))) {
        unsigned short mtu = packet[4] | (packet[5] << 8);
        if (mtu >= 23 && mtu <= HID_MTU) {
            int rc = ble_op_att_set_send_mtu(mtu - 3);
#if CAR_TRACE_ENABLED
            mtu_result = rc;
            negotiated_mtu = mtu;
#endif
            (void)rc;
        }
    }
}

void ble_profile_init(void)
{
    le_handle = NO_LINK;
    le_changes = seen_changes = 0;
    le_device_db_init();
    sm_init();
    sm_set_io_capabilities(IO_CAPABILITY_NO_INPUT_NO_OUTPUT);
    sm_set_authentication_requirements(SM_AUTHREQ_BONDING);
    sm_set_encryption_key_size_range(7, 16);
    sm_event_callback_set(pairing_event);
    att_server_init(gap_db, read_gap, write_hid);
    att_server_register_packet_handler(le_event);
    hci_event_callback_set(le_event);
    unsigned short mtu = ble_vendor_set_default_att_mtu(HID_MTU);
    BLE_TRACE("profile ready mtu_rc=%u\n", (unsigned)mtu);
    (void)mtu;
}

/* 仅诊断 AD 结构。返回 1 表示含 Service Data，0 表示未见，-1 表示长度
 * 越界。类型 16 本身不能证明 Nearby 内容正确，海奇的原始字节一律不改。 */
#if CAR_TRACE_ENABLED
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

/* 仅删除 LE 设备表。BC/B0 可先于 BT 初始化，等车机任务观察到 READY 后执行。 */
static void clear_bonds(void)
{
    int ok = ble_list_clear_all();
    /* 6951 ble_list_smp_pair_set(4) 清表后允许新手机配对，该开关由 VM 保存。 */
    int accept = ble_list_pair_accept(1);
    clear_pending = 0;
    BLE_TRACE("clear LE bonds ok=%d accept=%d\n", ok, accept);
    (void)ok;
    (void)accept;
}

/* 连接已建立时，先执行删除并请求断开，再向主控回复。没有连接时不打断广播。 */
static int stop_pending(void);
static void disconnect_hid(unsigned char unpair)
{
    if (unpair) {
        clear_pending = 1;
        if (le_handle != NO_LINK) {
            clear_bonds();
        }
    }
    if (le_handle != NO_LINK) {
        ble.restart = 1;
        stop_pending();
    }
}

static int set_ble_name(const unsigned char *data, unsigned short len)
{
    unsigned char value[sizeof(ble_name)] = {0};
    if (len > sizeof(value)) {
        return -1;
    }
    while (len && !data[len - 1]) {
        --len;
    }
    if (!len || len >= sizeof(value) || memchr(data, 0, len)) {
        return -1;
    }
    memcpy(value, data, len);
    if (!memcmp(ble_name, value, len + 1)) {
        BLE_TRACE("B2 unchanged\n");
        return 0;
    }
    int n = syscfg_write(CFG_CAR_BLE_NAME, value, len + 1);
    BLE_TRACE("B2 len=%u vm=%d host_rsp=%u\n", len, n, ble.host_rsp);
    if (n != len + 1) {
        return -1;
    }
    cp_lock();
    memcpy(ble_name, value, sizeof(value));
    cp_unlock();
    if (!ble.host_rsp) {
        default_rsp();
        if (ble.enabled && le_handle == NO_LINK) {
            ble.restart = 1;
        }
    }
    return 0;
}

/* B1 的 00 表示串口已受理。与旧板一致，未订阅或发送缓冲满均不重发。 */
static void send_report(unsigned char id, const unsigned char *data, unsigned short len)
{
    unsigned short attr = report_handle[id];
    int rc = -1;
    if (le_handle != NO_LINK && !att_result && att_get_ccc_config(attr + 1)) {
        rc = ble_op_att_send_data(attr, (unsigned char *)data, len, ATT_OP_AUTO_READ_CCC);
    }
#if CAR_TRACE_ENABLED
    static unsigned int total;
    static int prev;
    if (!(total++ % 64u) || prev != rc) {
        BLE_TRACE("B1 id=%u len=%u link=%u att=%d submit=%d total=%u\n",
                  id, len, le_handle != NO_LINK, att_result, rc, total);
        prev = rc;
    }
#endif
    (void)rc;
}

enum car_cmd_result car_ble_command(unsigned char cmd, const unsigned char *data,
                                    unsigned short len)
{
    unsigned char value[sizeof(ble_name)];
    load_hid();
    switch (cmd) {
    case GX_SET_HID_DESCRIPTOR:
        if (len > sizeof(hid_map)) {
            goto invalid;
        }
        /* 旧板对零长度直接回复相同。非空时同时比较长度，防止缩短后残留旧尾部。 */
        if (!len || (len == map_len && !memcmp(hid_map, data, len))) {
            BLE_TRACE("B0 unchanged len=%u\n", len);
            break;
        }
        int written = syscfg_write(CFG_CAR_HID_MAP, data, len);
        BLE_TRACE("B0 len=%u vm=%d\n", len, written);
        if (written != len) {
            goto invalid;
        }
        value[0] = 1;
        written = syscfg_write(CFG_CAR_HID_RESET, value, 1);
        BLE_TRACE("B0 boot flag vm=%d\n", written);
        if (written != 1) {
            goto invalid;
        }
        cp_lock();
        memcpy(hid_map, data, len);
        map_len = len;
        cp_unlock();
        /* 变化时清配对、断开，不主动复位。下次开机回 00。 */
        disconnect_hid(1);
        return CAR_CMD_MATCHED;
    case GX_SET_HID_MESSAGE:
        if (!len || len > 256 || !data[0] || data[0] >= sizeof(report_handle)) {
            goto invalid;
        }
        send_report(data[0], data + 1, len - 1);
        break;
    case GX_SET_HID_DEVICE_NAME:
        if (set_ble_name(data, len)) {
            goto invalid;
        }
        break;
    case GX_GET_HID_DEVICE_NAME:
        len = local_name(value, sizeof(value));
        BLE_TRACE("B3 reply B4 len=%u\n", len);
        if (car_app_reply(GX_SEND_HID_DEVICE_NAME, value, len)) {
            return CAR_CMD_MATCHED;
        }
        break;
    case GX_SET_HID_DELETE_DEVICE:
        BLE_TRACE("BC clear requested\n");
        disconnect_hid(1);
        break;
    case GX_GET_HID_BATTERY_LEVEL:
        value[0] = get_vbat_percent();
        BLE_TRACE("BD reply BE level=%u\n", value[0]);
        if (car_app_reply(GX_SEND_HID_BATTERY_LEVEL, value, 1)) {
            return CAR_CMD_MATCHED;
        }
        break;
    case GX_SET_HID_DEVICE_DISCONNECT:
        BLE_TRACE("BF link=%u\n", le_handle != NO_LINK);
        disconnect_hid(0);
        break;
    case GX_SET_BLE_ADV_DATA:
        if (!len || data[0] > 1 || len > ADV_BYTES + 1) {
            goto invalid;
        }
        struct ad_packet *p = data[0] ? &cache.rsp : &cache.adv;
        if (data[0]) {
            ble.host_rsp = 1;
        }
        p->len = len - 1;
        memcpy(p->bytes, data + 1, p->len);
        BLE_TRACE("AF %02x len=%u ad16=%d\n", data[0], p->len, has_service_data(p));
        break;
    case GX_GET_HID_DEVICE_STATUS:
        value[0] = le_handle != NO_LINK;
        BLE_TRACE("B7 reply B8 link=%u\n", value[0]);
        car_app_reply(GX_SEND_HID_STATUS, value, 1);
        return CAR_CMD_MATCHED;
    case GX_SET_HID_RADIO_FREQ_STOP:
    case GX_SET_HID_RADIO_FREQ_START:
        value[0] = cmd == GX_SET_HID_RADIO_FREQ_START;
        int rc = syscfg_write(CFG_CAR_BLE_OPEN, value, 1);
        BLE_TRACE("power=%u vm=%d active=%u\n", value[0], rc, ble.enabled);
        (void)rc;
        if (!value[0]) {
            ble.enabled = 0;
            ble.restart = 1;
        } else if (!ble.enabled || (cp_selected_mode() == CP_MODE_HICAR && !requested.adv.len)) {
            /* 即便 08、AF、B5 在同一批 UART 到达，也不能沿用普通 HID 的开播请求。 */
            requested = cache;
            if (!ble.host_rsp) {
                default_rsp();
            }
            ble.enabled = requested.adv.len != 0 || cp_selected_mode() != CP_MODE_HICAR;
            ble.restart = 1;
            BLE_TRACE("B5 adv=%u rsp=%u wait_af=%u\n",
                      requested.adv.len, requested.rsp.len, !ble.enabled);
        }
        break;
    default:
        goto invalid;
    }
    car_app_reply(MY_CMD_OK, NULL, 0);
    return CAR_CMD_MATCHED;

invalid:
    BLE_TRACE("reject cmd=%02X len=%u\n", cmd, len);
    value[0] = 5;
    car_app_reply(MY_CMD_ERR, value, 1);
    return CAR_CMD_BAD_ARGUMENT;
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
        if (!ble.disconnecting) {
            int rc = ble_op_disconnect(handle);
            if (!ble.waiting || !rc) {
                BLE_TRACE("disconnect submit=%d\n", rc);
            }
            ble.waiting = rc != 0;
            ble.disconnecting = !rc;
        }
        return 1;
    }
    if ((ble.submitted || step != BLE_STEP_OFF) && !ble.draining) {
        int ret = ble_op_adv_enable(0);
        if (ret) {
            if (!ble.waiting) {
                BLE_TRACE("stop submit=%d\n", ret);
            }
            ble.waiting = 1;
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
    load_hid();
    if (boot_ack) {
        boot_ack = 0;
        int tx = car_app_reply(MY_CMD_OK, NULL, 0);
        int n = syscfg_write(CFG_CAR_HID_RESET, &boot_ack, 1);
        BLE_TRACE("B0 boot ack=%d clear=%d\n", tx, n);
        (void)tx;
        (void)n;
    }
    if (clear_pending) {
        clear_bonds();
        disconnect_hid(0);
    }
#if CAR_TRACE_ENABLED
    if (negotiated_mtu) {
        BLE_TRACE("ATT mtu=%u submit=%d\n", negotiated_mtu, mtu_result);
        negotiated_mtu = 0;
    }
#endif
    unsigned char hicar = mode == CP_MODE_HICAR;
    /* 软复位可能先恢复默认 HID 广播，之后才收到 08 04。此时停旧广播，
     * 等主控提供 AF 00 并发 B5，禁止用经典地址发默认键盘数据。 */
    if (hicar && ble.enabled && !requested.adv.len) {
        ble.enabled = 0;
        ble.restart = 1;
        BLE_TRACE("stop HID, wait HiCar AF/B5\n");
    }
    unsigned char allowed = ble.enabled && (!hicar || cp_sdp_mode() == CP_MODE_HICAR);
    unsigned int changes = le_changes;
    while (seen_changes != changes) {
        unsigned char connected = ++seen_changes & 1;
        if (!connected) {
            ble.disconnecting = 0;
            ble.submitted = 0; /* ADV_IND 在建立连接时已自动停播。 */
        }
        int tx = car_app_reply(GX_SEND_HID_STATUS, &connected, 1);
        BLE_TRACE("event B8 link=%u reason=%u att=%d tx=%d\n",
                  connected, connected ? 0 : down_reason, att_result, tx);
        (void)tx;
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
        if (!hicar && !live.adv.len) {
            live.adv = hid_adv;
        }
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
