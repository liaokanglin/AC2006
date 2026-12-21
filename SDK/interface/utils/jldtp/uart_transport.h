#ifndef UART_TRANSPORT_H
#define UART_TRANSPORT_H


#include "jldtp/jldtp.h"


typedef struct {
    u32 tx_pin;					// 发送脚
    u32 rx_pin;					// 接收脚
    u32 baud_rate;				// 波特率
    u16 mtu_size;				// 单次最大传输字节数，配置过小会分包发送
    u8  irq_priority;			// 中断优先级
} jldtp_uart_config_t;

extern const jldtp_transport_t jldtp_uart_transport;

// 外部设置串口id的接口
void transport_uart_id_set(int uart_id);

/**
 * @brief 获取UART传输层接口并填充jldtp配置（full_duplex/max_trans_time）
 * @param dtp_cfg     jldtp配置（输入公共字段，输出full_duplex/max_trans_time）
 * @param periph_cfg  UART外设配置（jldtp_uart_config_t指针，输出mtu_size/irq_priority）
 * @param jldtp_role  JLDTP_MASTER / JLDTP_SLAVE
 * @return UART传输层接口指针
 */
const jldtp_transport_t *jldtp_uart_transport_get(jldtp_config_t *dtp_cfg,
        void *periph_cfg, u8 jldtp_role);

#endif

