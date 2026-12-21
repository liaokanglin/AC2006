#include "car_app.h"
#include "car_frame.h"
#include "car_cmd.h"
#include "car_uart.h"
#include "car_config.h"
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

/* 只在调试器观察，不向业务串口混入诊断字符串。区分命令未接入和帧本身损坏。 */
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

int car_app_init(void)
{
    /* 静态对象上电清零。重复调用不清空正在接收的数据，驱动会检查是否已打开。 */
#if TCFG_CARPLAY_ENABLE
    /* 先建队列再启动任务，避免上电首帧早于初始化。此时主任务尚未启动蓝牙。
     * UART 失败时拒收后续蓝牙事件，不能唤醒已回收的信号量。 */
    int result;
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
        return -1;
    }
    return 0;
}

/* car_frame_feed 同步回调。分发结束后解析器可以立即移动或覆盖 payload。 */
static void car_on_frame(unsigned char cmd, const unsigned char *payload, unsigned short len)
{
    car_cmd_stats.last_cmd = cmd;
    switch (car_cmd_dispatch(cmd, payload, len)) {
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
        /* DMA 已丢字节，不能把旧半包与新数据拼在一起。统计值保留，方便排查。 */
        parser.used = 0;
        car_cmd_stats.interrupted++;
        return;
    }
    car_frame_feed(&parser, data, len, car_on_frame);
}
