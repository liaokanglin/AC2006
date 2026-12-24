#include "car_config.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#include "carplay_port.h"
#include "carplay_spp.h"
#include "car_app.h"
#include "car_ble.h"
#include "car_frame.h"
#include <string.h>

/*
 * 本文件管理 AC695 车机的经典蓝牙及单通道投屏、HiCar 双通道。手机和海奇主控
 * 之间的 RFCOMM 载荷按字节流转交，两端负责上层握手。本模块不解析、改写
 * 或打印认证内容。所有状态迁移和 AC 69 帧发送都发生在 car_uart 任务。
 */
#define CP_IOS                 2
#define CP_VM_VERSION          1
#define CP_PAGE_MS          6000u   /* 每轮主动寻呼的时长 */
#define CP_LISTEN_MS       10000u   /* 取消寻呼后给手机主动连接的时长 */
#define CP_RETRY_MS         1000u   /* 苹果从 BR 回连成功后每秒检查一次 */
#define CP_RETRY_LIMIT_MS  60000u   /* 仅苹果使用 60 秒截止时间 */
#define CARLIFE_RETRY_MS    1500u   /* 对齐 AC695 carlife.c 中的 sys_timer_add */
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
    unsigned char ch;           /* 根据 SDK 句柄得到的通道下标，和缓存槽位无关 */
    unsigned char slot;         /* 仅 CP_SPP_DATA 使用 */
    unsigned char mode;         /* 入队时实际发布的模式，防止旧通道被当作新服务 */
};

static struct {
    struct cp_message events[CP_EVENTS];
    unsigned char bytes[CP_RX_SLOTS][1 + CP_RX_SIZE]; /* 预留 0C 通道前缀 */
    unsigned char head, count;
    unsigned char next_slot, used_slots;
    unsigned char running;      /* 从投递 READY 到释放协议栈资源结束 */
    unsigned char stopping;
    unsigned char overflow;
} inbox;

static volatile unsigned char initialized; /* 发布前先完成互斥量和 VM 初始化 */
static unsigned char lock_ready;
static volatile struct {
    unsigned int overflow, send_errors, vm_errors, start_errors, ignored_data;
    unsigned int sdp_busy, sdp_misses, scan_errors, control_errors;
} cp_stats; /* 供验收时查看，不占用业务串口 */

/* enabled 为本次上电是否允许经典蓝牙，mode 为主控 08 的缓存值。
 * 03 只关闭蓝牙，不改变 08 的重复命令语义。opened 只由 02/03 写入 VM。 */
enum page_state { PAGE_IDLE, PAGE_WANTED, PAGE_ACTIVE, PAGE_LISTEN };
static struct {
    struct cp_settings saved;
    unsigned char enabled, mode, ready, servers; /* 已注册的句柄数，先 A 后 B */
    unsigned char last_ch;  /* 兼容旧 C1 的 gx_iap2_id，不参与 FA、0A、0B、0C 选路 */
    unsigned char br, dropping, drop_pending, erase_pending;
    unsigned int control_failed_at;
    unsigned char scan_off_pending, scan_on_pending;
    unsigned int scan_failed_at;
    unsigned char peer[6], name[32], name_len, name_reported, company;
    enum page_state page;
    unsigned int page_start;
    unsigned char requested, retry;
    unsigned int retry_start, last_try;
} link_state;

/* FE35 和 FE36 可任意顺序建链、收发、断开。每路独立保存两帧数据及发送
 * 进度，不能让另一路的唤醒释放本路额度。同一手机底层共用 SPP 发送链表。 */
static struct cp_stream {
    unsigned char up, closing;
    unsigned char bytes[CAR_FRAME_MAX_PAYLOAD * 2];
    unsigned short head, count;
    unsigned char pending;          /* 已入栈但尚未收到发送唤醒的分片数 */
    unsigned int progress;
} streams[CP_CHANNELS];

static int any_spp(void)
{
    return streams[CP_CH_A].up || streams[CP_CH_B].up;
}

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
    /* 非通道事件没有 A/B 之分。单通道兼容入口仍对应 A。 */
    cp_post_channel(CP_CH_A, type, addr, data, len);
}

void cp_post_channel(unsigned char ch, enum cp_event type, const unsigned char *addr,
                     const unsigned char *data, unsigned short len)
{
    struct cp_message *msg;
    if (!initialized || ch >= CP_CHANNELS) {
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
    /* 即使普通事件塞满，也给两路 RFCOMM 和 HCI 的断开各保留一个槽位。
     * 已经出现缺口时只继续接收断开事件，防止同一流的后半段混入队列。 */
    if (inbox.count == CP_EVENTS ||
        ((inbox.overflow || inbox.count >= CP_EVENTS - CP_CHANNELS - 1) &&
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
        msg->ch = ch;
        msg->mode = cp_sdp_mode();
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
                memcpy(inbox.bytes[msg->slot] + 1, data, len);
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
    car_app_reply(MY_CMD_OK, NULL, 0);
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
    car_app_reply(MY_CMD_ERR, &reason, 1);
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

/* HiCar 需要 A、B 两个句柄，其余模式只用 A。READY 之前收到的命令只更新选择。
 * 切换期间先撤销发布，等旧 BR_DOWN 后才公布新服务，防止手机查到
 * 新 UUID 却还在用上一条会话的通道。重复 02 不需要重新分配句柄。 */
static int apply_service(void)
{
    if (!link_state.ready) {
        return 0;
    }
    set_scan(0);
    if (!link_state.enabled) {
        cp_sdp_publish(CP_MODE_BT);
        return 0;
    }
    /* B 分配失败时不发布不完整的双通道服务。保留已创建的 A 供下次重试，
     * 退出 HiCar 后 B 的 SDP 被过滤，额外的 B 入连在 channel_up 中拒绝。 */
    unsigned char required = link_state.mode == CP_MODE_HICAR ? 2 :
                             link_state.mode == CP_MODE_BT ? 0 : 1;
    while (link_state.servers < required) {
        if (cp_spp_start(link_state.servers)) {
            /* 若海奇已在 CP_READY 前给出 B5，退回普通模式时也要撤销本轮
             * 发现请求，否则 FE36 分配失败后可能用派生地址发送 HiCar 包。 */
            if (link_state.mode == CP_MODE_HICAR) {
                car_ble_leave_hicar();
            }
            cp_sdp_publish(CP_MODE_BT);
            cp_stats.start_errors++;
            return -1;
        }
        link_state.servers++;
    }
    if (link_state.dropping ||
        ((link_state.br || any_spp()) && cp_sdp_mode() != link_state.mode)) {
        /* 即使断开命令提交失败，也不能在旧手机仍在线时改写 SDP。
         * 保留主控的选择，等实际断开事件到达后由 br_down 恢复服务。 */
        cp_sdp_publish(CP_MODE_BT);
        return 0;
    }
    cp_sdp_publish(link_state.mode);
    if (!link_state.br && !any_spp()) {
        set_scan(1);
    }
    return 0;
}

/* 只停止指定通道的转发。另一条连接的缓冲与唤醒额度完全保留。
 * 主控切模式或关机时由 disconnect_phone 遍历所有已连通道。 */
static void close_channel(unsigned char ch)
{
    struct cp_stream *stream = &streams[ch];
    stream->count = 0;
    if (stream->up && !stream->closing) {
        stream->closing = 1;
        cp_spp_disconnect(ch, link_state.peer);
    }
}

static void channel_down(unsigned char ch)
{
    struct cp_stream *stream = &streams[ch];
    stream->count = 0;
    stream->pending = 0;
    stream->closing = 0;
    if (stream->up) {
        stream->up = 0;
        link_state.last_ch = CP_CHANNELS; /* 旧版任一通道断开就清除 gx_iap2_id */
        cp_spp_bind(ch, NULL);
        /* AC695 每路断开各发一帧空 CF。不能给 CF 追加通道号或当作 BR 断开。 */
        car_app_reply(MY_BT_DISCONNECT, NULL, 0);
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
    for (unsigned char ch = 0; ch < CP_CHANNELS; ++ch) {
        close_channel(ch);
    }
    if (link_state.ready) {
        link_state.dropping = link_state.br || any_spp();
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
    if (!link_state.dropping && (link_state.br || any_spp())) {
        return;
    }
    cancel_page();
    cancel_retry();
    if (valid_addr(link_state.saved.mac)) {
        link_state.requested = reconnect;
        link_state.page = PAGE_WANTED;
    }
}

/* AC695 的 carlife_conn_start 由 A2DP 建链或 RFCOMM 单独掉线调用。
 * 只对当前 BR 地址启动一轮，重复的 A2DP 通知不能把首查时间往后推。
 * SPP 已连通、主控关机或主动拆链时到达的旧事件都不应重新启动。 */
static void start_carlife_retry(const struct cp_message *msg)
{
    if (link_state.mode != CP_MODE_CARLIFE || msg->mode != CP_MODE_CARLIFE ||
        cp_sdp_mode() != CP_MODE_CARLIFE || !link_state.enabled ||
        !link_state.br || !same_peer(msg->addr) || any_spp() || link_state.retry ||
        link_state.dropping || link_state.drop_pending || link_state.erase_pending) {
        return;
    }
    link_state.retry = 1;
    link_state.last_try = cp_now();
    cp_trace(link_state.mode, msg->type == CP_A2DP_UP ?
             "A2DP up, retry 1500ms" : "SPP down, retry 1500ms");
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

    if (!link_state.retry || !link_state.br || any_spp() || !link_state.servers) {
        return;
    }
    if (link_state.mode == CP_MODE_CARLIFE) {
        /* 旧版 CarLife 首配和回连走同一个周期，不依赖厂商值、自动回连
         * 许可或苹果的 60 秒窗口。查不到服务和栈忙都等下一个 1.5 秒。
         * 任务延迟时只补一次查询，避免连续挤占协议栈命令队列。 */
        if (now - link_state.last_try >= CARLIFE_RETRY_MS) {
            link_state.last_try = now;
            if (cp_spp_connect(CP_CH_A, link_state.peer, link_state.mode)) {
                cp_stats.sdp_busy++;
            }
        }
        return;
    }
    /* Android Auto 由手机访问本地服务，不能复用苹果的 FE 反连。 */
    if (link_state.mode != CP_MODE_CARPLAY) {
        return;
    }
    if (now - link_state.retry_start >= CP_RETRY_LIMIT_MS) {
        cancel_retry();
        return;
    }
    if (now - link_state.last_try < CP_RETRY_MS) {
        return;
    }
    link_state.last_try = now;
    if (!link_state.company) {
        link_state.company = cp_company(link_state.peer);
    }
    /* 量产代码每秒尝试一次。BR67 在 SDP 主通道忙或上一条 UUID 尚未
     * 处理完时自行拒绝重复提交。返回 0 也不能作为上报 C0 的依据。 */
    if (link_state.company == CP_IOS && cp_spp_connect(CP_CH_A, link_state.peer, link_state.mode)) {
        cp_stats.sdp_busy++;
    }
}

/* BR67 同地址两路共用一条等待链表，合计限制在三个在途分片。HiCar 每路
 * 最多先占两个，给另一路保留发送机会。每个完成事件只释放来源通道的额度。 */
static void pump_channel(unsigned char ch)
{
    struct cp_stream *tx = &streams[ch];
    while (tx->count && tx->up && !tx->closing) {
        unsigned short n = sizeof(tx->bytes) - tx->head;
        int result;
        if (streams[CP_CH_A].pending + streams[CP_CH_B].pending >= CP_TX_WINDOW ||
            (link_state.mode == CP_MODE_HICAR && tx->pending >= 2)) {
            if (cp_now() - tx->progress >= CP_SEND_MS) {
                cp_stats.send_errors++;
                close_channel(ch);
            }
            return;
        }
        if (n > tx->count) {
            n = tx->count;
        }
        if (n > CP_FRAGMENT) {
            n = CP_FRAGMENT;
        }
        result = cp_spp_send(ch, link_state.peer, tx->bytes + tx->head, n);
        if (result == 1 && cp_now() - tx->progress < CP_SEND_MS) {
            return;
        }
        if (result) {
            cp_stats.send_errors++;
            close_channel(ch);
            return;
        }
        tx->head = (tx->head + n) % sizeof(tx->bytes);
        tx->count -= n;
        tx->pending++;
        tx->progress = cp_now();
    }
}

static void send_phone(unsigned char ch, const unsigned char *data, unsigned short len)
{
    struct cp_stream *tx = &streams[ch];
    unsigned short tail, n;
    if (!tx->up || tx->closing || !len) {
        /* C1 和 0B 的 00 只确认命令。离线数据不能缓存到下一次建链。 */
        cp_stats.ignored_data++;
        return;
    }
    if (len > sizeof(tx->bytes) - tx->count) {
        /* 空间不足时整帧拒收，关闭已失去连续性的这一路，断开后再发 CF。 */
        cp_stats.send_errors++;
        close_channel(ch);
        return;
    }
    if (!tx->count) {
        tx->head = 0;
        tx->progress = cp_now();
    }
    tail = (tx->head + tx->count) % sizeof(tx->bytes);
    n = sizeof(tx->bytes) - tail;
    if (n > len) {
        n = len;
    }
    memcpy(tx->bytes + tail, data, n);
    if (n < len) {
        memcpy(tx->bytes, data + n, len - n);
    }
    tx->count += len;
    pump_channel(ch);
}

static void receive_phone(const struct cp_message *msg)
{
    unsigned short offset = 0;
    unsigned char prefix = msg->mode == CP_MODE_HICAR;
    unsigned char *bytes = inbox.bytes[msg->slot] + 1;
    /* 0C 每一帧都要携带真实本地通道号，因此每帧最多 1525 字节手机数据。
     * 首段使用预留的一个字节。下一段复用上一段已同步发完的最后一个字节，
     * 不占用任务栈的大数组。单通道 C2 仍然不带前缀，最多 1526 字节。 */
    while (offset < msg->len) {
        unsigned short n = msg->len - offset;
        unsigned char *payload = bytes + offset - prefix;
        if (n > CAR_FRAME_MAX_PAYLOAD - prefix) {
            n = CAR_FRAME_MAX_PAYLOAD - prefix;
        }
        if (prefix) {
            payload[0] = cp_local_id(msg->ch);
        }
        if (car_app_reply(prefix ? MY_IAP_SEND_DATA_NEW : MY_IAP_SEND_DATA, payload, n + prefix)) {
            cp_stats.send_errors++;
            close_channel(msg->ch);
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
        (any_spp() && !same_peer(msg->addr))) {
        return;
    }
    /* BR_UP 已排队但主控先切了服务时，拒绝刚才在旧服务下进来的手机。
     * 普通蓝牙未发布投屏 UUID，允许上电阶段 02 先于 08 完成寻呼。 */
    if (!link_state.enabled || link_state.dropping || link_state.drop_pending ||
        link_state.erase_pending || (msg->mode != CP_MODE_BT && msg->mode != link_state.mode)) {
        link_state.drop_pending = 1;
        flush_control();
        return;
    }
    link_state.br = 1;
    memcpy(link_state.peer, msg->addr, 6);
    link_state.page = PAGE_IDLE; /* 已成功，不能再投递取消命令打断新连接 */
    set_scan(0);
    car_app_reply(MY_BT_CONN_STATUS, &up, 1);
    if (link_state.mode == CP_MODE_CARPLAY && msg->len && msg->info[0] &&
        link_state.requested && !any_spp() &&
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
    for (unsigned char ch = 0; ch < CP_CHANNELS; ++ch) {
        channel_down(ch);
    }
    cancel_retry();
    link_state.requested = next;
    link_state.drop_pending = 0;
    link_state.dropping = 0;
    link_state.company = 0;
    link_state.name_len = link_state.name_reported = 0;
    memset(link_state.peer, 0, 6);
    if (link_state.br) {
        link_state.br = 0;
        car_app_reply(MY_BT_CONN_STATUS, &down, 1);
    }
    if (link_state.enabled && link_state.ready) {
        /* 08 切换后可能紧跟另一次 08，只发布现在选中的最后一种服务。 */
        cp_sdp_publish(link_state.mode);
        set_scan(1);
    }
}

static void channel_up(const struct cp_message *msg)
{
    const unsigned char *addr = msg->addr;
    unsigned char ch = msg->ch;
    const unsigned char *uuid = cp_report_uuid(msg->mode, ch);
    if (!valid_addr(addr)) {
        return;
    }
    if (streams[ch].up && same_peer(addr)) {
        return;
    }
    /* 通道 0x0A 本身不能区分投屏模式。必须核对事件入队时的发布状态。
     * 只在苹果模式沿用已验证的 iOS 厂商过滤，安卓设备厂商值并不统一。 */
    if (!link_state.enabled || !uuid || msg->mode != link_state.mode || ch >= link_state.servers ||
        link_state.dropping || link_state.drop_pending || link_state.erase_pending ||
        ((link_state.br || any_spp()) && !same_peer(addr)) ||
        (link_state.mode == CP_MODE_CARPLAY && link_state.company &&
         link_state.company != CP_IOS) || cp_spp_bind(ch, addr)) {
        cp_spp_disconnect(ch, addr);
        return;
    }
    /* 两个任务投递事件，允许 RFCOMM 的通知比 BR 通知先到。此处锁定
     * 同一手机，迟到的同址 BR_UP 不得重启查询或再次发送 C0。 */
    memcpy(link_state.peer, addr, 6);
    streams[ch].up = 1;
    link_state.last_ch = ch;
    link_state.page = PAGE_IDLE;
    cancel_retry();
    remember_peer(addr, 1);
    /* 仅实际 SPP_UP 才上报。手机主动入连、海奇先连 FE36 等情况都从
     * 回调句柄映射服务，绝不使用最近一次 FA 的参数来猜测上报内容。 */
    if (msg->mode == CP_MODE_HICAR) {
        unsigned char report_data[17];
        report_data[0] = cp_local_id(ch);
        memcpy(report_data + 1, uuid, 16);
        if (car_app_reply(MY_IAP_CONNECT_SUCCESS_NEW, report_data, sizeof(report_data))) {
            cp_stats.send_errors++;
            close_channel(ch);
        } else {
            cp_trace(link_state.mode, ch == CP_CH_A ? "FE35 up, 0A sent" : "FE36 up, 0A sent");
        }
    } else if (car_app_reply(MY_IAP_CONNECT_SUCCESS, uuid, sizeof(cp_service_uuid))) {
        cp_stats.send_errors++;
        close_channel(ch);
    } else {
        cp_trace(link_state.mode, "SPP up, C0 sent");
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
            link_state.mode = CP_MODE_BT;
            cancel_page();
            cancel_retry();
        }
        break;
    case CP_BR_UP:
        br_up(msg);
        break;
    case CP_A2DP_UP:
        start_carlife_retry(msg);
        break;
    case CP_BR_DOWN:
        if ((link_state.br || any_spp() || link_state.dropping) &&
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
                report(MY_SEND_PHONE_MAC, msg->addr, 6);
                link_state.name_reported = 1;
            }
        }
        break;
    case CP_SPP_UP:
        channel_up(msg);
        break;
    case CP_SPP_DOWN:
        if (streams[msg->ch].up && same_peer(msg->addr)) {
            channel_down(msg->ch);
            /* 这里是单独的 RFCOMM 断开。HCI 断开的兜底路径只清理，不补连。 */
            start_carlife_retry(msg);
            if (!link_state.br && !any_spp() && !link_state.dropping) {
                memset(link_state.peer, 0, 6);
            }
        }
        break;
    case CP_SPP_DATA:
        if (streams[msg->ch].up && !streams[msg->ch].closing &&
            msg->mode == link_state.mode && same_peer(msg->addr)) {
            receive_phone(msg);
        }
        break;
    case CP_SDP_MISS:
        /* 失败回调没有地址和通道号。即使最近下发的是 FA 01，也不能据此
         * 推断就是 FE36 的失败，更不能在这里替海奇重新提交或切换通道。 */
        cp_stats.sdp_misses++;
        if (msg->mode == CP_MODE_HICAR && link_state.mode == CP_MODE_HICAR) {
            cp_trace(CP_MODE_HICAR, "SDP miss, wait FA");
        }
        break;
    case CP_SPP_WAKE:
        if (streams[msg->ch].up && streams[msg->ch].pending) {
            streams[msg->ch].pending--;
            streams[msg->ch].progress = cp_now();
        }
        break;
    }
}

/* 退出由 UART 任务独占执行。先撤服务、释放 SPP，再通知 app_core
 * 可以退出蓝牙协议栈。重新进入 BT 时按当前主控选择重新发布服务。 */
static void stop_stack(void)
{
    /* 必须在协议栈仍接收命令时停广播。等待期间让出 UART 任务，不阻塞 app_core。 */
    if (link_state.ready && car_ble_stopping()) {
        return;
    }
    cancel_retry();
    cancel_page();
    if (link_state.ready) {
        set_scan(0);
        cp_sdp_uninstall();
        link_state.ready = 0;
        br_down();
        if (link_state.servers) {
            cp_spp_stop();
            link_state.servers = 0;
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
    if (link_state.ready) {
        car_ble_poll(link_state.mode);
    }
    for (unsigned char ch = 0; ch < CP_CHANNELS; ++ch) {
        pump_channel(ch);
    }
}

unsigned char cp_br_connected(void)
{
    /* 不读未经匹配的 HCI 事件，也不把仅 RFCOMM 断开当作整机断开。 */
    return link_state.br;
}

/* 对齐 AC695 gx_uart.c 中 HICAR_HOST_CHANNEL_CONTROL=1 的分支。
 * FA 的选择字节不是串口通道号。只向当前已连的手机提交一次指定的服务查询，
 * 不依赖两条通道的先后顺序，不保存待补连目标，也不启动任何回连定时器。 */
static enum car_cmd_result hicar_request(const unsigned char *data, unsigned short len)
{
    unsigned char reason;
    unsigned char ch;
    int result;
    if (len != 1 || !data || data[0] > 1) {
        reason = 0x04;
        car_app_reply(MY_CMD_ERR, &reason, 1);
        return CAR_CMD_BAD_ARGUMENT;
    }
    if (link_state.mode != CP_MODE_HICAR) {
        reason = 0x06;
        car_app_reply(MY_CMD_ERR, &reason, 1);
        return CAR_CMD_WRONG_MODE;
    }
    ch = data[0] == 0 ? CP_CH_A : CP_CH_B;
    if (!link_state.enabled || !link_state.ready || !link_state.br ||
        link_state.dropping || link_state.drop_pending || link_state.erase_pending ||
        cp_sdp_mode() != CP_MODE_HICAR || ch >= link_state.servers ||
        !valid_addr(link_state.peer) || streams[ch].closing) {
        result = -1;
    } else {
        result = cp_spp_connect(ch, link_state.peer, CP_MODE_HICAR);
    }
    if (result < 0) {
        /* 本地缺少有效链路或服务。不能用 VM 中的历史地址替代当前 BR 手机。 */
        reason = 0x05;
        car_app_reply(MY_CMD_ERR, &reason, 1);
        return CAR_CMD_MATCHED;
    }
    /* AC695 的 RFCOMM_IF_connect 找到注册项并调用 SDK 后即返回成功。
     * BR67 只有一个主动查询入口，忙时按旧串口行为仍回 00，只记录诊断，
     * 绝不排队代海奇补发。海奇以 0A 为连通依据，超时后自行决定是否再发 FA。 */
    answer_ok();
    if (result) {
        cp_stats.sdp_busy++;
        cp_trace(CP_MODE_HICAR, ch == CP_CH_A ? "FA FE35 SDP busy" : "FA FE36 SDP busy");
    } else {
        cp_trace(CP_MODE_HICAR, ch == CP_CH_A ? "FA FE35 request" : "FA FE36 request");
    }
    return CAR_CMD_MATCHED;
}

enum car_cmd_result cp_command(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    if (!initialized) {
        return unavailable();
    }
    switch (cmd) {
    case GX_SET_BLE_ADV_DATA:
    case GX_SET_HID_RADIO_FREQ_START:
    case GX_SET_HID_RADIO_FREQ_STOP:
    case GX_GET_HID_DEVICE_STATUS:
        return car_ble_command(cmd, data, len);
    case GX_BT_SET_RFCOMUUID_CONN:
        /* 上层已检查至少一个参数。重复 08 按 AC695 静默，不能中断现有连接。 */
        if (data[0] > CP_MODE_HICAR) {
            return unavailable();
        }
        if (data[0] == link_state.mode) {
            return CAR_CMD_MATCHED;
        }
        /* 量产 carplay_bluetooth_init 切换时断开旧手机。先停止旧模式的
         * 回连与转发，避免旧 C1 / C2 混到新会话。已有断开请求时只改目标，
         * 没有手机时保留主控提前发来的 02 寻呼，避免丢失启动阶段回连。 */
        if (link_state.br || any_spp()) {
            if (!link_state.dropping) {
                disconnect_phone();
            }
        } else if (link_state.mode != CP_MODE_BT || data[0] == CP_MODE_HICAR) {
            /* HiCar 的 02 不自动寻呼，切入时也取消提前收到的普通模式寻呼。 */
            cancel_retry();
            cancel_page();
        }
        /* 旧会话的 Nearby 包只能在 HiCar 下发送。即使同一批 UART 数据中
         * 紧跟新模式的 AF / B5，也先撤销旧的开播请求，再按帧序处理新请求。 */
        if (link_state.mode == CP_MODE_HICAR) {
            car_ble_leave_hicar();
        }
        link_state.mode = data[0];
        link_state.enabled = 1;
        if (apply_service()) {
            link_state.mode = CP_MODE_BT;
            return unavailable();
        }
        break;
    case MY_TURN_ON_BT:
        link_state.enabled = 1;
        if (apply_service()) {
            return unavailable();
        }
        if (!link_state.saved.opened) {
            link_state.saved.opened = 1;
            save_settings();
        }
        /* HiCar 的 02 只开蓝牙。CD/D5 可以单独请求 BR 寻呼，连接成功后
         * 等待海奇发 FA，不能沿用苹果和 CarLife 的主动查询策略。 */
        if (link_state.mode != CP_MODE_HICAR) {
            request_page(link_state.saved.auto_connect);
        }
        break;
    case MY_TURN_OFF_BT:
        link_state.enabled = 0;
        disconnect_phone();
        apply_service();
        if (link_state.saved.opened) {
            link_state.saved.opened = 0;
            save_settings();
        }
        break;
    case GX_SET_HICAR_RECONNECT:
        return hicar_request(data, len);
    case MY_IAP_GET_DATA_NEW:
        /* 量产 hicar_uart_payload_valid 要求帧长至少 12，即一个 local_id
         * 加至少一个数据字节。短帧静默。正常帧只剥掉通道号，不检查业务内容。 */
        if (len < 2) {
            return CAR_CMD_BAD_ARGUMENT;
        }
        if (data[0] == CP_LOCAL_ID || data[0] == CP_LOCAL_ID_B) {
            send_phone(data[0] == CP_LOCAL_ID ? CP_CH_A : CP_CH_B, data + 1, len - 1);
        }
        /* 与旧板相同，未知通道和离线通道不透传，完整命令仍回 00。 */
        break;
    case MY_IAP_GET_DATA:
        /* C1 保留旧实现的最近连接通道语义，不剥首字节。HiCar 正常用 0B。 */
        if (link_state.last_ch < CP_CHANNELS) {
            send_phone(link_state.last_ch, data, len);
        }
        break;
    case MY_GET_PHONE_NAME:
        report(MY_SEND_PHONE_NAME, link_state.name, link_state.name_len);
        return CAR_CMD_MATCHED;
    case MY_GET_PHONE_MAC:
        report(MY_SEND_PHONE_MAC, link_state.peer, 6);
        return CAR_CMD_MATCHED;
    case MY_DISCONNECT_PHONE:
        if (link_state.mode == CP_MODE_HICAR) {
            /* 旧机只撤销本地补连任务，静默且不断 HCI。海奇控制版没有这种任务。 */
            return CAR_CMD_MATCHED;
        }
        disconnect_phone();
        break;
    case MY_RECONNECT_PHONE:
    case MY_CARPLAY_RECONN:
        /* 显式回连不依赖自动回连许可，仍需有效 MAC 和栈的回连标志。 */
        if (link_state.enabled) {
            request_page(1);
        }
        break;
    case MY_DELETE_PHONE:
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
