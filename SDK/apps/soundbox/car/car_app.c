#include "car_trace.h"
#include "car_app.h"
#include "car_frame.h"
#include "car_cmd.h"
#include "car_uart.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#endif
#include <stddef.h>

/*
 * 接收任务是下列缓冲区的唯一使用者。帧体直接传给命令层，不再像旧工程那样
 * 放进 1024 字节栈数组或逐包 malloc。TX 和 RX 必须独立，因为命令可以在
 * 读取 RX 参数期间连续返回数据帧和 OK，RX 里还可能紧跟下一条命令。
 */
static struct car_frame_parser parser;
static unsigned char reply_frame[CAR_FRAME_MAX_SIZE];

/* 调试器可读的累计值。帧本身损坏时不会进入命令层，另看 parser 的计数。 */
static volatile struct {
    unsigned int matched;
    unsigned int bad_argument;
    unsigned int wrong_mode;
    unsigned int pending;
    unsigned int unknown;
    unsigned int interrupted;
    unsigned int reply_errors;
    unsigned char last_cmd;
} car_cmd_stats;

#if CAR_TRACE_ENABLED
/* 从 car_on_frame 进来，到 car_cmd_dispatch 返回为止，只有车机任务会发应答。
 * NULL 表示当前没有跟踪命令，后来的蓝牙主动上报不能算成上一条命令的回包。 */
static const char *trace_reply;
static const char *const trace_result[] = {
    [CAR_CMD_MATCHED]      = "已处理",
    [CAR_CMD_BAD_ARGUMENT] = "参数错误",
    [CAR_CMD_WRONG_MODE]   = "模式不符",
    [CAR_CMD_PENDING]      = "暂不可用",
    [CAR_CMD_UNKNOWN]      = "未知命令",
};
#endif

#if TCFG_CARPLAY_ENABLE
/* 对齐 6951 gx_uart.c 的 process_queue。只看主控已选模式，不能用坏帧
 * 的命令号或通道号判断。03 关闭蓝牙和等待 READY 时，08 的选择仍保留。 */
static int car_on_bad_checksum(unsigned short size, unsigned short payload_len)
{
    const unsigned char reason = 0x01; /* ACK_ERR_CHECKSUM */
    if (cp_selected_mode() != CP_MODE_HICAR) {
        return 0; /* 其他模式不报错，沿用逐字节找头。 */
    }

    /* 先回 01 01。即使写失败也不补发、不回 00，更不能因此放行坏载荷。
     * 两个长度一致才整帧跳过，防止把载荷中的 AC 69 误当成新命令。 */
    int drop_frame = payload_len == size - CAR_FRAME_OVERHEAD;
    int rc = car_app_reply(MY_CMD_ERR, &reason, 1);
    (void)rc;
#if CAR_TRACE_ENABLED
    /* 连续坏帧打印首条和累计 64 的倍数，不限制实际错误应答。 */
    static unsigned int last_good = ~0u;
    if (last_good != parser.frames_ok || parser.bad_checksums % 64u == 0) {
        last_good = parser.frames_ok;
        CAR_TRACE("[RX] BAD_SUM mode=4 len=%u payload=%u match=%d ack=01/01 rc=%d skip=%u total=%u\n",
                  (unsigned)size, (unsigned)payload_len, drop_frame, rc,
                  drop_frame ? (unsigned)size : 1u, parser.bad_checksums);
    }
#endif
    return drop_frame;
}
#endif

int car_app_init(void)
{
    /* 静态对象上电清零。重复调用不清空正在接收的数据，驱动会检查是否已打开。 */
    CAR_TRACE("[启动] car_app_init TCFG_CARPLAY_ENABLE=%u\n", (unsigned int)TCFG_CARPLAY_ENABLE);
#if TCFG_CARPLAY_ENABLE
    /* 先建队列再启动任务，避免上电首帧早于初始化。此时主任务尚未启动蓝牙。
     * UART 失败时拒收后续蓝牙事件，不能唤醒已回收的信号量。 */
    int result;
    /* 启动任务前绑定一次，重复初始化时不改运行中解析器的回调。 */
    if (!parser.on_bad_checksum) {
        parser.on_bad_checksum = car_on_bad_checksum;
    }
    cp_init();
    result = car_uart_start();
    if (result < 0) {
        cp_uart_failed();
    }
    return result;
#else
    return car_uart_start();
#endif
}

int car_app_reply(unsigned char cmd, const unsigned char *payload, unsigned short len)
{
    unsigned short size = car_frame_pack(reply_frame, sizeof(reply_frame), cmd, payload, len);

    /* 组包失败或发送不完整时禁止继续追加本次查询的成功帧。 */
    if (!size || car_uart_send(reply_frame, size) != size) {
        car_cmd_stats.reply_errors++;
#if CAR_TRACE_ENABLED
        if (trace_reply) {
            trace_reply = "发送失败";
        }
        CAR_TRACE("[发送失败] cmd=0x%02X len=%u\n", (unsigned int)cmd, (unsigned int)len);
#endif
        return -1;
    }
#if CAR_TRACE_ENABLED
    /* 发送完成后才记回包。只解读固定的错误码，查询结果只记命令号和长度。 */
    if (trace_reply) {
        if (cmd == MY_CMD_ERR && len == 1) {
            trace_reply = "已回错误帧";
            CAR_TRACE("[回包] 0x01 原因=0x%02X\n", (unsigned int)payload[0]);
        } else if (cmd == MY_CMD_OK) {
            trace_reply = "已回0x00";
        } else {
            trace_reply = "已回数据";
            CAR_TRACE("[回包] cmd=0x%02X len=%u\n", (unsigned int)cmd, (unsigned int)len);
        }
    }
#endif
    return 0;
}

/* car_uart_task 读 UART1 → car_app_receive 调用 car_frame_feed → 校验通过才到这里。
 * car_cmd_dispatch 在本任务同步处理，返回后解析器就能移动或覆盖 payload。
 * “结束”只表示本条串口命令处理完，稍后的蓝牙连接结果要看“事件”。 */
static void car_on_frame(unsigned char cmd, const unsigned char *payload, unsigned short len)
{
    enum car_cmd_result result;
#if CAR_TRACE_ENABLED
    /* 透传和 HID 报告可能连续到达，省略逐帧打印，继续按原协议处理和回包。 */
    if (cmd != MY_IAP_GET_DATA_NEW && cmd != MY_IAP_GET_DATA && cmd != GX_SET_HID_MESSAGE) {
        trace_reply = "无回包";
        CAR_TRACE("[开始] car_on_frame cmd=0x%02X len=%u\n", (unsigned int)cmd, (unsigned int)len);
    }
#endif
    car_cmd_stats.last_cmd = cmd;
    result = car_cmd_dispatch(cmd, payload, len);
#if CAR_TRACE_ENABLED
    if (trace_reply) {
        CAR_TRACE("[结束] cmd=0x%02X %s %s\n", (unsigned int)cmd, trace_result[result], trace_reply);
        trace_reply = NULL;
    }
#endif
    switch (result) {
    case CAR_CMD_MATCHED:
        car_cmd_stats.matched++;
        break;
    case CAR_CMD_BAD_ARGUMENT:
        car_cmd_stats.bad_argument++;
        break;
    case CAR_CMD_WRONG_MODE:
        car_cmd_stats.wrong_mode++;
        break;
    case CAR_CMD_PENDING:
        car_cmd_stats.pending++;
        break;
    case CAR_CMD_UNKNOWN:
        car_cmd_stats.unknown++;
        break;
    }
}

void car_app_receive(const unsigned char *data, unsigned short len)
{
    if (data == NULL && len == 0) {
        /* DMA 溢出或读取出错，不能把旧半包与新数据拼在一起。 */
        CAR_TRACE("[接收] UART1 溢出或读错，丢弃半帧 %u 字节\n", (unsigned int)parser.used);
        parser.used = 0;
        car_cmd_stats.interrupted++;
        return;
    }
#if CAR_TRACE_ENABLED
    /* 拼帧可能跨多次读取。首批数据到达时只打一次，方便区分没收到和没解出帧。 */
    static unsigned char received;
    static unsigned char warned;
    unsigned int skipped = parser.resync_bytes;
    unsigned int bad_payloads = parser.bad_payload_lengths;
    unsigned int frames = parser.frames_ok;
    if (!received && data && len) {
        received = 1;
        CAR_TRACE("[接收] car_app_receive UART1 首批 %u 字节\n", (unsigned int)len);
    }
#endif
    car_frame_feed(&parser, data, len, car_on_frame);
#if CAR_TRACE_ENABLED
    /* 长度越界或需逐字节恢复时统计失步，HiCar 整帧丢弃由 BAD_SUM 单独记录。
     * 连续失步只提示一次，收到好帧后才允许再提示，避免噪声占满调试口。 */
    if (!warned && (skipped != parser.resync_bytes || bad_payloads != parser.bad_payload_lengths)) {
        warned = 1;
        CAR_TRACE("[接收] 异常累计 整帧长度错=%u 校验错=%u 载荷长度错=%u 跳过字节=%u\n",
                  parser.bad_lengths, parser.bad_checksums, parser.bad_payload_lengths, parser.resync_bytes);
    }
    if (frames != parser.frames_ok) {
        warned = 0;
    }
#endif
}
