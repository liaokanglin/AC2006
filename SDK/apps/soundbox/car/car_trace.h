#ifndef CAR_TRACE_H
#define CAR_TRACE_H

/* 实机先读板级配置，再由 car_config.h 覆盖车机参数。PC 只用标准输出，
 * 这样可以拿相同的命令序列核对打印顺序，不需要连接串口。 */
#ifdef CARPLAY_HOST_TEST
#include "car_config.h"
#include <stdio.h>
#else
#include <stdint.h>  /* app_config.h 间接包含的蓝牙头文件用到 uint8_t 等类型 */
#include "app_config.h"
#include "generic/printf.h"
#endif

/* 仅在初始化和车机任务上下文打印。禁止在中断、持锁区和数据透传循环里打印，
 * 也不要把地址、名称、PIN 或透传载荷交给日志。关闭时连参数也不求值。 */
#if TCFG_CAR_CMD_TRACE && (defined(CARPLAY_HOST_TEST) || TCFG_DEBUG_UART_ENABLE)
#define CAR_TRACE_ENABLED 1
#define CAR_TRACE(...) do { printf("[CAR]" __VA_ARGS__); } while (0)
#else
#define CAR_TRACE_ENABLED 0
#define CAR_TRACE(...) ((void)0)
#endif

/* 部分串口工具会过滤中文，苹果专项日志统一用 ASCII，搜索 [CP] 即可。
 * 仍由 TCFG_CAR_CMD_TRACE 和板级调试开关控制，绝不输出地址或认证内容。 */
#define CP_LOG(...) CAR_TRACE("[CP] " __VA_ARGS__)

#endif /* CAR_TRACE_H */
