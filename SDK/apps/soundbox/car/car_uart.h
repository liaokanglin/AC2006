#ifndef CAR_UART_H
#define CAR_UART_H

/*
 * AC2006C 车机业务串口，仅供使能 TCFG_CAR_UART_ENABLE 的工程使用。
 * UART1 由本模块独占。接收任务调用 car_app_receive()，应用层同步解析、
 * 分发和回包。中断、定时器和蓝牙回调都不能直接调用发送接口。
 */

/*
 * 在系统启动任务中调用，配置 UART1、DMA 和接收任务。成功返回 0。
 * 启动失败返回负值，串口相关故障沿用 uart.h 的错误码。
 * 仅允许启动任务串行调用，已经启动时重复调用返回 0。
 */
int car_uart_start(void);

/* 蓝牙任务只负责唤醒业务任务，实际收发仍由业务任务独占。 */
void car_uart_wake(void);

/*
 * 发送一帧已经组装好的 AC 69 报文，包括帧头、载荷和校验和。
 * data 在调用期间保持有效即可。成功时 DMA 已发送完成，返回 len。
 * 参数无效、串口未就绪、发送不完整或超时均返回负值。
 * 失败时可能已有部分字节发到线上，驱动不会擅自重发整帧。
 */
int car_uart_send(const unsigned char *data, unsigned short len);

/*
 * 验收时可在调试器中观察 car_uart_stats，各项从 0 开始累计，溢出后回绕。
 * 只有 rx_overflows 由串口中断写，其余均由接收任务写。
 * 计数仅用于诊断，不向主控额外发送日志或应答。
 */
struct car_uart_stats {
    unsigned int rx_bytes;          /* 已交给应用层的字节数，包含尚未成帧的数据 */
    unsigned int rx_overflows;      /* SDK 上报的接收溢出次数，无法据此推算丢失字节数 */
    unsigned int rx_errors;         /* 查询接收长度或读取数据失败的次数 */
    unsigned int rx_reset_errors;   /* 请求重置接收 DMA 失败的次数 */
    unsigned int rx_peak;           /* 任务读数前观察到的最大待取字节数 */
    unsigned int tx_bytes;          /* 完整发送成功的字节数 */
    unsigned int tx_errors;         /* 参数、串口状态、短写或超时导致的失败次数 */
};

extern volatile struct car_uart_stats car_uart_stats;

#endif /* CAR_UART_H */
