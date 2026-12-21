#include "car_config.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#include "carplay_port.h"
#include "carplay_spp.h"
#include "car_app.h"
#include "car_frame.h"
#include <string.h>

/*
 * 本文件只管理 AC695 车机的经典蓝牙及苹果单通道业务。手机和海奇主控
 * 之间的 iAP2 载荷按字节流转交，两端负责上层握手。本模块不解析、改写
 * 或打印认证内容。所有状态迁移和 AC 69 帧发送都发生在 car_uart 任务。
 */
#define CP_IOS                 2
#define CP_VM_VERSION          1
#define CP_PAGE_MS          6000u   /* 每轮主动寻呼的时长 */
#define CP_LISTEN_MS       10000u   /* 取消寻呼后给手机主动连接的时长 */
#define CP_RETRY_MS         1000u   /* 沿用量产机的 1 秒检查周期 */
#define CP_RETRY_LIMIT_MS  60000u   /* 从 BR 回连成功开始计时，禁止无限查 SDP */
#define CP_SEND_MS          3000u   /* 协议栈持续忙时终止本次字节流，禁止跨连接补发 */
#define CP_FRAGMENT          512u
#define CP_TX_WINDOW           3u   /* BR67 扩展通道内部等待链表上限 5，给下层留余量 */
#define CP_RX_SIZE          1648u   /* BR67 对本地扩展通道配置的最大单次回调 */
#define CP_RX_SLOTS            4u
#define CP_EVENTS             24u

/* 事件描述符和大块载荷分开保存。少量状态通知不会占掉整块数据缓冲，
 * 最多缓存四个完整手机数据包。队头在 UART 使用完之前始终归消费者所有。 */
struct cp_message {
    enum cp_event type;
    unsigned char addr[6];
    unsigned char info[32];     /* 手机名或事件的一字节参数，按 len 使用 */
    unsigned short len;
    unsigned char slot;         /* 仅 CP_SPP_DATA 使用 */
};

static struct {
    struct cp_message events[CP_EVENTS];
    unsigned char bytes[CP_RX_SLOTS][CP_RX_SIZE];
    unsigned char head, count;
    unsigned char next_slot, used_slots;
    unsigned char running;      /* 从投递 READY 到释放协议栈资源结束 */
    unsigned char stopping;
    unsigned char overflow;
} inbox;

static volatile unsigned char initialized; /* 发布前先完成互斥量和 VM 初始化 */
static unsigned char lock_ready;
static volatile struct {
    unsigned int overflow, send_errors, vm_errors, start_errors, ignored_c1;
    unsigned int sdp_busy, sdp_misses, scan_errors, control_errors;
} cp_stats; /* 供验收时查看，不占用业务串口 */

/* enabled 为本次上电是否允许经典蓝牙，apple 为 08 的缓存值。
 * 03 只关闭蓝牙，不改变 08 的重复命令语义。opened 只由 02/03 写入 VM。 */
enum page_state { PAGE_IDLE, PAGE_WANTED, PAGE_ACTIVE, PAGE_LISTEN };
static struct {
    struct cp_settings saved;
    unsigned char enabled, apple, ready, server;
    unsigned char br, spp, closing, dropping, drop_pending, erase_pending;
    unsigned int control_failed_at;
    unsigned char scan_off_pending, scan_on_pending;
    unsigned int scan_failed_at;
    unsigned char peer[6], name[32], name_len, name_reported, company;
    enum page_state page;
    unsigned int page_start;
    unsigned char requested, retry;
    unsigned int retry_start, last_try;
} link_state;

/* 两帧的字节环用于吸收手机瞬时反压，入队前检查整帧空间。
 * 每次只移走已被 BR67 接收的片段，剩余部分由唤醒回调或节拍继续发送。 */
static struct {
    unsigned char bytes[CAR_FRAME_MAX_PAYLOAD * 2];
    unsigned short head, count;
    unsigned char pending;          /* 已入栈但尚未收到发送唤醒的分片数 */
    unsigned int progress;
} tx;

static int valid_addr(const unsigned char *addr)
{
    static const unsigned char zero[6] = {0};
    static const unsigned char erased[6] = {255, 255, 255, 255, 255, 255};
    return addr && memcmp(addr, zero, 6) && memcmp(addr, erased, 6);
}

static int same_peer(const unsigned char *addr)
{
    return valid_addr(addr) && !memcmp(addr, link_state.peer, 6);
}

static void save_settings(void)
{
    /* 只在内容有变化时写入，避免手机每次重连都擦写 VM。 */
    if (cp_save(&link_state.saved)) {
        cp_stats.vm_errors++;
    }
}

void cp_init(void)
{
    if (initialized) {
        return;
    }
    if (!lock_ready && cp_port_init()) {
        cp_stats.start_errors++;
        return;
    }
    lock_ready = 1;
    if (cp_load(&link_state.saved) || link_state.saved.version != CP_VM_VERSION ||
        link_state.saved.opened > 1 || link_state.saved.auto_connect > 1) {
        memset(&link_state.saved, 0, sizeof(link_state.saved));
        link_state.saved.version = CP_VM_VERSION;
    }
    if (!valid_addr(link_state.saved.mac)) {
        link_state.saved.auto_connect = 0;
    }
    link_state.enabled = link_state.saved.opened && cp_soft_reset();
    initialized = 1;
}

void cp_uart_failed(void)
{
    /* 仅启动阶段调用，此时尚未进入 BT 模式。保留锁供重试初始化使用。 */
    initialized = 0;
}

void cp_post(enum cp_event type, const unsigned char *addr,
             const unsigned char *data, unsigned short len)
{
    struct cp_message *msg;
    if (!initialized) {
        return;
    }
    /* 唤醒也必须按顺序排队。合并多个唤醒会丢失发送窗口额度，越过断开
     * 事件处理还有可能错误释放下一条连接的发送额度。 */
    cp_lock();
    if (inbox.stopping || (!inbox.running && type != CP_READY) ||
        (inbox.running && type == CP_READY)) {
        cp_unlock();
        return;
    }
    if (type == CP_READY) {
        inbox.running = 1;
    }
    /* 即使普通事件塞满，也给 RFCOMM 和 HCI 的断开各保留一个槽位。
     * 已经出现缺口时只继续接收断开事件，防止同一流的后半段混入队列。 */
    if (inbox.count == CP_EVENTS ||
        ((inbox.overflow || inbox.count >= CP_EVENTS - 2) &&
         type != CP_SPP_DOWN && type != CP_BR_DOWN) || (len && !data) ||
        (type == CP_SPP_DATA ? (len > CP_RX_SIZE || inbox.used_slots == CP_RX_SLOTS) :
                               len > sizeof(msg->info))) {
        /* 回调不能阻塞等待串口。字节已不连续时交由消费者断开本次会话，
         * 不让后续载荷越过缺口继续拼接。仍给断开等小事件预留处理机会。 */
        inbox.overflow = 1;
        cp_stats.overflow++;
    } else {
        msg = &inbox.events[(inbox.head + inbox.count) % CP_EVENTS];
        msg->type = type;
        msg->len = len;
        if (addr) {
            memcpy(msg->addr, addr, 6);
        } else {
            memset(msg->addr, 0, 6);
        }
        if (type == CP_SPP_DATA) {
            msg->slot = inbox.next_slot;
            inbox.next_slot = (inbox.next_slot + 1) % CP_RX_SLOTS;
            inbox.used_slots++;
            if (len) {
                memcpy(inbox.bytes[msg->slot], data, len);
            }
        } else if (len) {
            memcpy(msg->info, data, len);
        }
        inbox.count++;
    }
    cp_unlock();
    cp_notify();
}

int cp_stop_pending(void)
{
    int busy;
    if (!initialized) {
        return 0;
    }
    cp_lock();
    busy = inbox.running;
    inbox.stopping = busy;
    cp_unlock();
    if (busy) {
        cp_notify();
    }
    return busy;
}

static void answer_ok(void)
{
    car_app_reply(0, NULL, 0);
}

static void report(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    /* 查询数据与随后的 OK 必须相邻。主动上报 CB 在旧代码里也有 OK。 */
    if (!car_app_reply(cmd, data, len)) {
        answer_ok();
    }
}

static enum car_cmd_result unavailable(void)
{
    const unsigned char reason = 2;
    car_app_reply(1, &reason, 1);
    return CAR_CMD_PENDING;
}

static void cancel_retry(void)
{
    link_state.requested = 0;
    link_state.retry = 0;
}

static void cancel_page(void)
{
    if (link_state.ready && link_state.page == PAGE_ACTIVE) {
        cp_cancel_page();
    }
    link_state.page = PAGE_IDLE;
}

/* 控制器在从关闭到开启扫描时重新组装 EIR。若命令队列忙，必须先补交
 * 关闭再开启，直接重试开启可能继续广播之前的内容。03 或连接成功时
 * 用新的关闭目标覆盖尚未执行的开启，防止蓝牙已经关掉又被重试打开。 */
static void flush_scan(void)
{
    if (link_state.scan_off_pending) {
        if (cp_scan(0)) {
            cp_stats.scan_errors++;
            link_state.scan_failed_at = cp_now();
            return;
        }
        link_state.scan_off_pending = 0;
    }
    if (link_state.scan_on_pending) {
        if (cp_scan(1)) {
            cp_stats.scan_errors++;
            link_state.scan_failed_at = cp_now();
            return;
        }
        link_state.scan_on_pending = 0;
    }
}

static void set_scan(unsigned char enabled)
{
    link_state.scan_on_pending = enabled;
    if (!enabled) {
        link_state.scan_off_pending = 1;
    } else if (link_state.scan_off_pending) {
        return;
    }
    flush_scan();
}

/* 旧板只在 08 选择 CarPlay 时公布 FF 服务。READY 之前收到的命令保存在
 * 状态中，栈就绪后再按最终选择安装服务，避免先广播错误的 UUID。 */
static int apply_service(void)
{
    if (!link_state.ready) {
        return 0;
    }
    set_scan(0);
    cp_sdp_publish(0);
    if (!link_state.enabled) {
        return 0;
    }
    if (link_state.apple && !link_state.server) {
        if (cp_spp_start()) {
            cp_stats.start_errors++;
            return -1;
        }
        link_state.server = 1;
    }
    cp_sdp_publish(link_state.apple);
    if (!link_state.br && !link_state.spp && !link_state.dropping) {
        set_scan(1);
    }
    return 0;
}

/* 真正断链的 CF 只在消费通道断开或底层 HCI 断开时发一次。发起断开
 * 之后先禁止转发，避免 03、CC、CE 之后仍把上次会话数据送到手机。 */
static void close_channel(void)
{
    tx.count = 0;
    if (link_state.spp && !link_state.closing) {
        link_state.closing = 1;
        cp_spp_disconnect(link_state.peer);
    }
}

static void channel_down(void)
{
    tx.count = 0;
    tx.pending = 0;
    link_state.closing = 0;
    if (link_state.spp) {
        link_state.spp = 0;
        cp_spp_bind(NULL);
        car_app_reply(0xcf, NULL, 0);
    }
}

/* 断开请求和 CE 删除配对都需要进入 SDK 命令队列。按这个顺序提交，
 * 临时繁忙时等待下个节拍，期间禁止启动新的寻呼。已经入队的请求不重发。 */
static void flush_control(void)
{
    int result;
    if (link_state.drop_pending) {
        result = cp_drop_br();
        if (result == 1) {
            link_state.control_failed_at = cp_now();
            return;
        }
        link_state.drop_pending = 0;
        if (result < 0) {
            cp_stats.control_errors++;
            link_state.dropping = 0;
        }
    }
    if (link_state.erase_pending) {
        result = cp_delete_bonds();
        if (result == 1) {
            link_state.control_failed_at = cp_now();
            return;
        }
        link_state.erase_pending = 0;
        if (result < 0) {
            cp_stats.control_errors++;
        }
    }
}

static void disconnect_phone(void)
{
    cancel_retry();
    cancel_page();
    close_channel();
    if (link_state.ready) {
        link_state.dropping = link_state.br || link_state.spp;
        link_state.drop_pending = 1;
        flush_control();
    }
}

/* BR 寻呼和 iAP2 的 SDP 查询是两个阶段。只有厂商为苹果、栈判定为回连
 * 并且主控要求回连时，才主动查询 FE。首次配对只等手机访问本地 FF。 */
static void request_page(unsigned char reconnect)
{
    /* 主控重复开蓝牙时保留当前 iAP2 回连。若刚发了 03 或 CC，旧手机
     * 仍在断开，先登记新请求，等 HCI 确认断开后再寻呼。 */
    if (!link_state.dropping && (link_state.br || link_state.spp)) {
        return;
    }
    cancel_page();
    cancel_retry();
    if (valid_addr(link_state.saved.mac)) {
        link_state.requested = reconnect;
        link_state.page = PAGE_WANTED;
    }
}

static void run_timers(void)
{
    unsigned int now = cp_now();
    /* 关闭命令也可能入队失败，必须在检查 enabled 之前重试。 */
    if (link_state.ready && (link_state.scan_off_pending || link_state.scan_on_pending) &&
        now - link_state.scan_failed_at >= 10u) {
        flush_scan();
    }
    if (link_state.ready && (link_state.drop_pending || link_state.erase_pending) &&
        now - link_state.control_failed_at >= 10u) {
        flush_control();
    }
    if (!link_state.ready || !link_state.enabled || link_state.dropping ||
        link_state.drop_pending || link_state.erase_pending) {
        return;
    }
    /* 使用无符号时间差，毫秒计数翻转前后仍可判断短间隔。 */
    if (link_state.page == PAGE_ACTIVE && now - link_state.page_start >= CP_PAGE_MS) {
        cp_cancel_page();
        set_scan(1);
        link_state.page_start = now;
        link_state.page = PAGE_LISTEN;
    } else if (link_state.page == PAGE_WANTED ||
               (link_state.page == PAGE_LISTEN && now - link_state.page_start >= CP_LISTEN_MS)) {
        cp_page(link_state.saved.mac);
        link_state.page_start = now;
        link_state.page = PAGE_ACTIVE;
    }

    if (!link_state.retry || !link_state.br || link_state.spp) {
        return;
    }
    if (now - link_state.retry_start >= CP_RETRY_LIMIT_MS) {
        cancel_retry();
        return;
    }
    if (!link_state.apple || !link_state.server ||
        now - link_state.last_try < CP_RETRY_MS) {
        return;
    }
    link_state.last_try = now;
    if (!link_state.company) {
        link_state.company = cp_company(link_state.peer);
    }
    /* 量产代码每秒尝试一次。BR67 在 SDP 主通道忙或上一条 UUID 尚未
     * 处理完时自行拒绝重复提交。返回 0 也不能作为上报 C0 的依据。 */
    if (link_state.company == CP_IOS && cp_spp_connect(link_state.peer)) {
        cp_stats.sdp_busy++;
    }
}

static void pump_tx(void)
{
    while (tx.count && link_state.spp && !link_state.closing) {
        unsigned short n = sizeof(tx.bytes) - tx.head;
        int result;
        /* bt_cmd_prepare 入队成功后，数据还要经过容量更小的 SPP 链表。
         * 每次发送完成回调释放一个名额，不靠反复试发探测已满的下层链表。 */
        if (tx.pending >= CP_TX_WINDOW) {
            if (cp_now() - tx.progress >= CP_SEND_MS) {
                cp_stats.send_errors++;
                close_channel();
            }
            return;
        }
        if (n > tx.count) {
            n = tx.count;
        }
        if (n > CP_FRAGMENT) {
            n = CP_FRAGMENT;
        }
        result = cp_spp_send(link_state.peer, tx.bytes + tx.head, n);
        if (result == 1 && cp_now() - tx.progress < CP_SEND_MS) {
            return;
        }
        if (result) {
            cp_stats.send_errors++;
            close_channel();
            return;
        }
        tx.head = (tx.head + n) % sizeof(tx.bytes);
        tx.count -= n;
        tx.pending++;
        tx.progress = cp_now();
    }
}

static void send_phone(const unsigned char *data, unsigned short len)
{
    unsigned short tail, n;
    if (!link_state.spp || link_state.closing || !len) {
        /* 旧固件的 C1 即使尚未建链也回 00。这种帧绝不能缓存到下次建链。 */
        cp_stats.ignored_c1++;
        return;
    }
    if (len > sizeof(tx.bytes) - tx.count) {
        /* 容量不足时整帧拒收，断开这条已经不连续的流。与 AC695 一样，
         * C1 的 00 仅确认串口命令，真正断链由后续 CF 通知主控。 */
        cp_stats.send_errors++;
        close_channel();
        return;
    }
    if (!tx.count) {
        tx.head = 0;
        tx.progress = cp_now();
    }
    tail = (tx.head + tx.count) % sizeof(tx.bytes);
    n = sizeof(tx.bytes) - tail;
    if (n > len) {
        n = len;
    }
    memcpy(tx.bytes + tail, data, n);
    if (n < len) {
        memcpy(tx.bytes, data + n, len - n);
    }
    tx.count += len;
    pump_tx();
}

static void receive_phone(const struct cp_message *msg)
{
    unsigned short offset = 0;
    /* C2 无通道前缀。最大 1648 字节拆成 1526 和 122 两帧，手机字节
     * 顺序不变。UART 短写后不重发可能已发出的前缀，终止已破损的流。 */
    while (offset < msg->len) {
        unsigned short n = msg->len - offset;
        if (n > CAR_FRAME_MAX_PAYLOAD) {
            n = CAR_FRAME_MAX_PAYLOAD;
        }
        if (car_app_reply(0xc2, inbox.bytes[msg->slot] + offset, n)) {
            cp_stats.send_errors++;
            close_channel();
            return;
        }
        offset += n;
    }
}

static void remember_peer(const unsigned char *addr, unsigned char connected)
{
    int changed = memcmp(link_state.saved.mac, addr, 6) != 0;
    /* 新地址不能继承上一部手机的回连许可。只在实际 RFCOMM 连通后置位。 */
    if (changed || (connected && !link_state.saved.auto_connect)) {
        memcpy(link_state.saved.mac, addr, 6);
        link_state.saved.auto_connect = connected;
        save_settings();
    }
}

static void br_up(const struct cp_message *msg)
{
    unsigned char up = 1;
    if (!valid_addr(msg->addr) || link_state.br ||
        (link_state.spp && !same_peer(msg->addr))) {
        return;
    }
    if (!link_state.enabled || link_state.dropping || link_state.drop_pending ||
        link_state.erase_pending) {
        link_state.drop_pending = 1;
        flush_control();
        return;
    }
    link_state.br = 1;
    memcpy(link_state.peer, msg->addr, 6);
    link_state.page = PAGE_IDLE; /* 已成功，不能再投递取消命令打断新连接 */
    set_scan(0);
    car_app_reply(0x06, &up, 1);
    if (msg->len && msg->info[0] && link_state.requested && !link_state.spp &&
        !memcmp(link_state.saved.mac, msg->addr, 6)) {
        link_state.retry = 1;
        link_state.retry_start = link_state.last_try = cp_now();
    }
    link_state.requested = 0;
    link_state.company = cp_company(msg->addr);
    remember_peer(msg->addr, 0);
    cp_read_name(msg->addr);
}

static void br_down(void)
{
    unsigned char down = 0;
    /* 03 紧跟 02、CC 紧跟 CD 时，后一个命令可能比断开回调更早到达。
     * 清除旧连接的定时器，但保留专门等候本次断开完成的新请求。 */
    unsigned char next = link_state.page == PAGE_WANTED && link_state.requested;
    /* HCI 先断时通道也已失效。若随后再来 SPP_DOWN，不重复发 CF。 */
    channel_down();
    cancel_retry();
    link_state.requested = next;
    link_state.drop_pending = 0;
    link_state.dropping = 0;
    link_state.company = 0;
    link_state.name_len = link_state.name_reported = 0;
    memset(link_state.peer, 0, 6);
    if (link_state.br) {
        link_state.br = 0;
        car_app_reply(0x06, &down, 1);
    }
    if (link_state.enabled && link_state.ready) {
        set_scan(1);
    }
}

static void channel_up(const unsigned char *addr)
{
    if (!valid_addr(addr)) {
        return;
    }
    if (link_state.spp && same_peer(addr)) {
        return;
    }
    if (!link_state.enabled || !link_state.apple || !link_state.server ||
        link_state.dropping || link_state.drop_pending || link_state.erase_pending ||
        link_state.spp || (link_state.br && !same_peer(addr)) ||
        (link_state.company && link_state.company != CP_IOS) || cp_spp_bind(addr)) {
        cp_spp_disconnect(addr);
        return;
    }
    /* 两个任务投递事件，允许 RFCOMM 的通知比 BR 通知先到。此处锁定
     * 同一手机，迟到的同址 BR_UP 不得重启查询或再次发送 C0。 */
    memcpy(link_state.peer, addr, 6);
    link_state.spp = 1;
    link_state.page = PAGE_IDLE;
    cancel_retry();
    remember_peer(addr, 1);
    if (car_app_reply(0xc0, cp_service_uuid, sizeof(cp_service_uuid))) {
        cp_stats.send_errors++;
        close_channel();
    }
}

static void consume(const struct cp_message *msg)
{
    switch (msg->type) {
    case CP_READY:
        link_state.ready = 1;
        cp_sdp_install();
        flush_control();
        if (apply_service()) {
            /* 提前收到 08 后若栈资源不足，让主控重发相同选择仍能重试。 */
            link_state.apple = 0;
            cancel_page();
            cancel_retry();
        }
        break;
    case CP_BR_UP:
        br_up(msg);
        break;
    case CP_BR_DOWN:
        if ((link_state.br || link_state.spp || link_state.dropping) &&
            (!valid_addr(msg->addr) || same_peer(msg->addr))) {
            br_down();
        }
        break;
    case CP_PAGE_TIMEOUT:
        if (link_state.page != PAGE_IDLE &&
            (!valid_addr(msg->addr) || !memcmp(link_state.saved.mac, msg->addr, 6))) {
            cancel_page();
            cancel_retry();
            set_scan(link_state.enabled);
        }
        break;
    case CP_COMPANY:
        if (link_state.br && msg->len && (!valid_addr(msg->addr) || same_peer(msg->addr))) {
            link_state.company = msg->info[0];
        }
        break;
    case CP_NAME:
        if (link_state.br && !link_state.dropping && same_peer(msg->addr)) {
            link_state.name_len = (unsigned char)msg->len;
            memcpy(link_state.name, msg->info, msg->len);
            /* SDK 主动读名和显式读名可能同时完成。相同连接只上报一次地址。 */
            if (!link_state.name_reported) {
                report(0xcb, msg->addr, 6);
                link_state.name_reported = 1;
            }
        }
        break;
    case CP_SPP_UP:
        channel_up(msg->addr);
        break;
    case CP_SPP_DOWN:
        if (link_state.spp && same_peer(msg->addr)) {
            channel_down();
            if (!link_state.br && !link_state.dropping) {
                memset(link_state.peer, 0, 6);
            }
        }
        break;
    case CP_SPP_DATA:
        if (link_state.spp && !link_state.closing && same_peer(msg->addr)) {
            receive_phone(msg);
        }
        break;
    case CP_SDP_MISS:
        /* 失败回调无地址，仅统计。重试由原来的周期驱动，不能在此重新
         * 创建回连请求，以免上次连接的迟到回调影响当前手机。 */
        cp_stats.sdp_misses++;
        break;
    case CP_SPP_WAKE:
        if (link_state.spp && tx.pending) {
            tx.pending--;
            tx.progress = cp_now();
        }
        break;
    }
}

/* 退出由 UART 任务独占执行。先撤服务、释放 SPP，再通知 app_core
 * 可以退出蓝牙协议栈。重新进入 BT 时按当前主控选择重新发布服务。 */
static void stop_stack(void)
{
    cancel_retry();
    cancel_page();
    if (link_state.ready) {
        set_scan(0);
        cp_sdp_uninstall();
        link_state.ready = 0;
        br_down();
        if (link_state.server) {
            cp_spp_stop();
            link_state.server = 0;
        }
    }
    cp_lock();
    inbox.count = inbox.head = 0;
    inbox.used_slots = inbox.next_slot = 0;
    inbox.overflow = inbox.running = inbox.stopping = 0;
    cp_unlock();
}

void cp_poll(void)
{
    unsigned int processed = 0;
    unsigned int packets = 0;
    if (!initialized) {
        return;
    }
    for (;;) {
        const struct cp_message *msg;
        cp_lock();
        if (inbox.stopping) {
            cp_unlock();
            stop_stack();
            return;
        }
        if (inbox.overflow && !inbox.count) {
            /* 先消费溢出之前已经排队的状态，尤其是尚未处理的 SPP_UP。
             * 此时才能判断应断开哪个通道，避免首批数据丢包后继续透传。 */
            inbox.overflow = 0;
            cp_unlock();
            disconnect_phone();
            return;
        }
        if (!inbox.count) {
            cp_unlock();
            break;
        }
        /* 连续大包时每轮最多约 17 ms 的正常 UART 发送时间，留出读取
         * 8 KiB DMA 接收环的机会。主动唤醒，防止已入队数据等下一个节拍。 */
        if (processed == CP_EVENTS || packets == 2) {
            cp_unlock();
            cp_notify();
            return;
        }
        msg = &inbox.events[inbox.head];
        cp_unlock();
        /* 队头仍计入 count，生产者绝不会复用它和对应数据槽。
         * 不持锁调用 SDK 和 UART，禁止与协议栈的 SPP 锁交叉等待。 */
        consume(msg);
        cp_lock();
        if (msg->type == CP_SPP_DATA) {
            inbox.used_slots--;
            packets++;
        }
        inbox.head = (inbox.head + 1) % CP_EVENTS;
        inbox.count--;
        cp_unlock();
        processed++;
    }
    run_timers();
    pump_tx();
}

unsigned char cp_br_connected(void)
{
    /* 不读未经匹配的 HCI 事件，也不把仅 RFCOMM 断开当作整机断开。 */
    return link_state.br;
}

enum car_cmd_result cp_command(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    if (!initialized) {
        return unavailable();
    }
    switch (cmd) {
    case 0x08:
        /* 上层已检查至少一个参数。仅实现普通模式退出投屏和 01 苹果模式。
         * 其他模式保留第一阶段的未接入应答，不修改已选择的服务。 */
        if (data[0] > 1) {
            return unavailable();
        }
        if (data[0] == link_state.apple) {
            return CAR_CMD_MATCHED;
        }
        link_state.apple = data[0];
        link_state.enabled = 1;
        if (!link_state.apple) {
            cancel_retry();
            close_channel();
        }
        if (apply_service()) {
            link_state.apple = 0;
            return unavailable();
        }
        break;
    case 0x02:
        link_state.enabled = 1;
        if (apply_service()) {
            return unavailable();
        }
        if (!link_state.saved.opened) {
            link_state.saved.opened = 1;
            save_settings();
        }
        /* 量产 02 总是尝试按已存地址寻呼，回连许可只控制后续主动查 FE。 */
        request_page(link_state.saved.auto_connect);
        break;
    case 0x03:
        link_state.enabled = 0;
        disconnect_phone();
        apply_service();
        if (link_state.saved.opened) {
            link_state.saved.opened = 0;
            save_settings();
        }
        break;
    case 0xc1:
        /* 单通道发送不剥掉首字节。00 仅确认模块处理了此命令。 */
        send_phone(data, len);
        break;
    case 0xc6:
        report(0xc7, link_state.name, link_state.name_len);
        return CAR_CMD_MATCHED;
    case 0xca:
        report(0xcb, link_state.peer, 6);
        return CAR_CMD_MATCHED;
    case 0xcc:
        disconnect_phone();
        break;
    case 0xcd:
    case 0xd5:
        /* 显式回连不依赖自动回连许可，仍需有效 MAC 和栈的回连标志。 */
        if (link_state.enabled) {
            request_page(1);
        }
        break;
    case 0xce:
        /* 如果蓝牙未初始化，清除请求保留到 CP_READY 后执行。 */
        link_state.erase_pending = 1;
        disconnect_phone();
        memset(link_state.saved.mac, 0, 6);
        link_state.saved.auto_connect = 0;
        save_settings();
        break;
    default:
        return unavailable();
    }
    run_timers();
    answer_ok();
    return CAR_CMD_MATCHED;
}
#endif /* TCFG_CARPLAY_ENABLE */
