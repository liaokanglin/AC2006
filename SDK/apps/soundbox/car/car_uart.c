#include "app_config.h"

#if TCFG_CAR_UART_ENABLE

#include "system/includes.h"
#include "uart.h"
#include "car_uart.h"
#include "car_frame.h"
#include "car_app.h"
#include "car_board.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#endif

/* 这里已包含 BR67 的 GPIO 定义，才能比较实际引脚编号。在 car_config.h
 * 中直接比较时，尚未定义的 IO 宏可能都被预处理器当作 0。
 * 重新导出板级配置若选中业务口，编译时提示修改，禁止静默改到其他脚。 */
#if TCFG_DEBUG_UART_ENABLE
#if (TCFG_DEBUG_UART_TX_PIN == CAR_UART_TX_PIN) || (TCFG_DEBUG_UART_TX_PIN == CAR_UART_RX_PIN)
#error "UART0 debug TX conflicts with car UART1 on PA5/PA6"
#endif
#if TCFG_SD0_ENABLE && (TCFG_DEBUG_UART_TX_PIN == IO_PORTB_03)
#error "Check PB3 clock vs car debug UART before enabling SD0"
#endif
#endif

/*
 * BR67 使用 UART1 做 DMA 收发，管脚和波特率在 app_config.h 中集中配置。
 * 2 M、8N1 时每字节占 5 us，8 KiB 约能缓存 40.96 ms 的连续数据。
 * 单个完整长帧（1536 字节）发送约需 7.68 ms。预留调度余量，
 * 发送故障时限制等待时间，避免同一个接收任务一直卡在发送接口。
 */
#define CAR_UART_PORT          1
#define CAR_UART_RX_SIZE       8192u
#define CAR_UART_TX_TIMEOUT_MS 30u

static int port = -1;
static OS_SEM rx_ready;
static unsigned char *dma_buffer;
static unsigned char rx_chunk[512]; /* 任务独占的分批读取区，数据只在回调期间有效 */
static unsigned char tx_pending;    /* 上一次发送未确认完成，复用 TX 区前必须检查 */
volatile struct car_uart_stats car_uart_stats;

#if TCFG_CARPLAY_ENABLE
/* 与 UART 中断共用唤醒信号，实际工作量由各自的队列决定。 */
void car_uart_wake(void)
{
    os_sem_post(&rx_ready);
}
#endif

/*
 * 中断只记录数据丢失并通知任务。DMA 环由 SDK 管理，回调中不读环、
 * 不解析帧、不打印，也不等待 TX。计数器只有此处递增，任务侧按快照
 * 判断是否有新的溢出，避免读后清标志时覆盖刚到达的中断。
 */
static void car_uart_irq(uart_dev uart_num, enum uart_event event)
{
    if (event & UART_EVENT_RX_FIFO_OVF) {
        car_uart_stats.rx_overflows++;
    }
    if (event & (UART_EVENT_RX_DATA | UART_EVENT_RX_TIMEOUT | UART_EVENT_RX_FIFO_OVF)) {
        os_sem_post(&rx_ready);
    }
}

/*
 * 数据流发生断点后，清除拼帧器已保存的前半帧，并丢弃不再可靠的 DMA 残留。
 * 重置期间仍可能有新数据到达，所以只确认重置前观察到的溢出次数。
 * SDK 暂时无法重置时退让一个系统节拍后重试，成功前不向命令层交付数据。
 */
static unsigned int car_uart_reset_rx(void)
{
    unsigned int overflows = car_uart_stats.rx_overflows;

    car_app_receive(NULL, 0);
    while (uart_dma_rx_reset(port) != UART_OK) {
        car_uart_stats.rx_reset_errors++;
        os_time_dly(1);
    }
    return overflows;
}

/*
 * 唯一的接收及命令执行任务。每次通知后尽量取空 DMA 环，半帧、粘包和
 * 任意位置分段由应用层解析。持续来数而没有空闲中断时，每个系统节拍
 * （当前为 10 ms）也查一次。信号量只作唤醒提示，计数不代表帧数。
 */
static void car_uart_task(void *priv)
{
    unsigned int handled_overflows = 0;

    for (;;) {
        os_sem_pend(&rx_ready, 1);
        /* 先合并上轮积压的通知，再读取实际长度，避免清掉最后一次读之后的通知。 */
        os_sem_set(&rx_ready, 0);
        for (;;) {
#if TCFG_CARPLAY_ENABLE
            /* 没有串口数据时也要处理手机回调和回连计时。连续接收时每读
             * 512 字节让出一次处理机会，两个方向都不能一直独占任务。 */
            cp_poll();
#endif
#ifdef CAR_BOARD_GPIO_MAP
            car_board_poll();
#endif
            if (handled_overflows != car_uart_stats.rx_overflows) {
                handled_overflows = car_uart_reset_rx();
                break;
            }
            int available = uart_get_recv_len(port);
            if (available == 0) {
                break;
            }
            if (available < 0) {
                car_uart_stats.rx_errors++;
                handled_overflows = car_uart_reset_rx();
                break;
            }
            if ((unsigned int)available > car_uart_stats.rx_peak) {
                car_uart_stats.rx_peak = available;
            }

            /* 只交付实际取出的字节。读取期间若发生溢出，整块作废并重新同步。 */
            int count = uart_recv_bytes(port, rx_chunk, sizeof(rx_chunk));
            if (count < 0) {
                car_uart_stats.rx_errors++;
                handled_overflows = car_uart_reset_rx();
                break;
            }
            if (count == 0) {
                break;
            }
            if (handled_overflows != car_uart_stats.rx_overflows) {
                continue;
            }
            car_uart_stats.rx_bytes += count;
            car_app_receive(rx_chunk, (unsigned short)count);
        }
    }
}

int car_uart_send(const unsigned char *data, unsigned short len)
{
    int result;

    if (port < 0 || !dma_buffer) {
        car_uart_stats.tx_errors++;
        return UART_ERROR_CLOSE;
    }
    if (!data || len < CAR_FRAME_OVERHEAD || len > CAR_FRAME_MAX_SIZE) {
        car_uart_stats.tx_errors++;
        return -1;
    }

    /* 超时返回不保证 DMA 已停止。忙时保留旧内容，不覆盖正在读取的内存。 */
    if (tx_pending) {
        result = uart_is_send_complete(port);
        if (result != 1) {
            car_uart_stats.tx_errors++;
            return result < 0 ? result : UART_ERROR_BUSY;
        }
    }

    /* 同一任务独占 TX 区，拷贝后可安全发送来自栈、常量区或普通 RAM 的帧。 */
    unsigned char *tx = dma_buffer + CAR_UART_RX_SIZE;
    memcpy(tx, data, len);
    result = uart_send_blocking(port, tx, len, CAR_UART_TX_TIMEOUT_MS);
    tx_pending = (result != len);
    if (tx_pending) {
        car_uart_stats.tx_errors++;
        return result < 0 ? result : UART_ERROR_TIMEOUT;
    }
    car_uart_stats.tx_bytes += len;
    return result;
}

int car_uart_start(void)
{
    const struct uart_config config = {
        .baud_rate = CAR_UART_BAUD,
        .tx_pin = CAR_UART_TX_PIN,
        .rx_pin = CAR_UART_RX_PIN,
        .parity = UART_PARITY_DISABLE,
        .tx_wait_mutex = 1,
    };
    int result;

    if (port >= 0) {
        return 0;
    }
    /* 上次回滚时若硬件未能关闭，保留其 DMA 内存和信号量，禁止再次占用。 */
    if (dma_buffer) {
        return UART_ERROR_BUSY;
    }
    if (os_sem_create(&rx_ready, 0) != OS_NO_ERR) {
        return UART_ERROR_OS_CREATE;
    }
    /* 一次分配两个互不重叠的 DMA 区。前 8 KiB 为 RX 环，后面是一整帧 TX。
     * 两个起始地址均保持 4 字节对齐，正常运行期间不进行逐包堆分配。 */
    dma_buffer = dma_malloc(CAR_UART_RX_SIZE + CAR_FRAME_MAX_SIZE);
    if (!dma_buffer) {
        result = UART_ERROR_MALLOC;
        goto fail_sem;
    }

    result = uart_init(CAR_UART_PORT, &config);
    if (result < 0) {
        goto fail_buffer;
    }
    port = result;
    if (uart_dma_check(port) != 1) {
        result = UART_ERROR_CONTEXT;
        goto fail_port;
    }

    /* SDK 要求有 DMA 时 frame_size 等于接收环容量。空闲阈值取 3 字节时间，
     * 用来及时唤醒短命令处理。帧边界仍由 AC 69 帧头和长度确定。 */
    const struct uart_dma_config dma = {
        .rx_timeout_thresh = 3u * 10000000u / CAR_UART_BAUD,
        .frame_size = CAR_UART_RX_SIZE,
        .rx_cbuffer_size = CAR_UART_RX_SIZE,
        .rx_cbuffer = dma_buffer,
        .irq_priority = 3,
        .irq_callback = car_uart_irq,
        .event_mask = UART_EVENT_RX_DATA | UART_EVENT_RX_TIMEOUT |
                      UART_EVENT_RX_FIFO_OVF | UART_EVENT_TX_DONE,
    };
    result = uart_dma_init(port, &dma);
    if (result < 0) {
        goto fail_port;
    }
    /* 此时可能已经收到首包，先前建立的信号量会保留通知。栈单位为 u32，
     * 1024 字即 4 KiB，使用信号量等待，无需系统消息队列或 task_info_table。 */
    if (os_task_create(car_uart_task, NULL, 3, 1024, 0, "car_uart") != OS_NO_ERR) {
        result = UART_ERROR_OS_CREATE;
        goto fail_port;
    }
    return 0;

fail_port:
    /* 必须先停中断和 DMA，再释放它们仍可能访问的内存。关闭实际打开的端口。 */
    if (uart_deinit(port) < 0) {
        port = -1;
        return UART_ERROR_BUSY;
    }
    port = -1;
fail_buffer:
    dma_free(dma_buffer);
    dma_buffer = NULL;
fail_sem:
    os_sem_del(&rx_ready, OS_DEL_NO_PEND);
    return result;
}

#endif /* TCFG_CAR_UART_ENABLE */
