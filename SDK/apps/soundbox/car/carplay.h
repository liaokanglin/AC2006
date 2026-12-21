#ifndef CARPLAY_H
#define CARPLAY_H

#include "car_cmd.h"

/*
 * 当前只接 iPhone 的一条 iAP2 RFCOMM 字节流。0x0A 是模块注册的通道，
 * 远端通道由手机的 SDP 查询结果决定，不是主控 C1/C2 载荷的一部分。
 */
#define CP_LOCAL_ID 0x0a
extern const unsigned char cp_local_uuid[16];   /* 本地 SDP 服务，末字节 FF */
extern const unsigned char cp_phone_uuid[16];   /* 向手机主动查询，末字节 FE */
extern const unsigned char cp_service_uuid[16]; /* C0 上报 CarPlay UUID */
extern const unsigned char cp_sdp_record[96];
unsigned char add_data_2_eir(unsigned char *eir);
void cp_sdp_install(void);
void cp_sdp_publish(unsigned char enabled);
void cp_sdp_uninstall(void);

/* 事件从 SDK 的 app_core 或 btstack 任务投递。回调返回前必须复制数据，
 * 不能持有 SDK 的临时指针，也不能在持有 SPP 内部锁时调用发送接口。 */
enum cp_event {
    CP_READY,       /* 经典蓝牙初始化完成 */
    CP_BR_UP,       /* 地址及一字节回连标志，来自 BT_STATUS_RECONN_OR_CONN */
    CP_BR_DOWN,     /* HCI 链路断开 */
    CP_PAGE_TIMEOUT,
    CP_COMPANY,     /* 手机厂商，02 为苹果 */
    CP_NAME,        /* 远端名称回调，读名失败时长度为 0 */
    CP_SPP_UP,
    CP_SPP_DOWN,
    CP_SPP_DATA,
    CP_SPP_WAKE,
    CP_SDP_MISS
};

/* 在创建业务任务之前、启动蓝牙协议栈之前调用。串口创建失败须撤销接收。 */
void cp_init(void);
void cp_uart_failed(void);
void cp_post(enum cp_event type, const unsigned char *addr,
             const unsigned char *data, unsigned short len);
/* 仅业务串口任务调用。定期排空事件、驱动寻呼和发送，命令与回调不并发改状态。 */
void cp_poll(void);
/* D0 与 06 按同一份已核对手机地址的 BR 状态作答，仅在 UART 任务读取。 */
unsigned char cp_br_connected(void);
enum car_cmd_result cp_command(unsigned char cmd, const unsigned char *data, unsigned short len);

/* 蓝牙退出前由 app_core 请求释放句柄。返回非零表示 UART 任务还在处理。
 * 调用方在已有的退出定时器下一轮检查，不在协议栈回调内等待。 */
int cp_stop_pending(void);

#endif /* CARPLAY_H */
