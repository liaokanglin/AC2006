#ifndef CARPLAY_H
#define CARPLAY_H

#include "car_cmd.h"

/*
 * 模式值直接对齐 AC695 的 ConnectionMode_t 和海奇 08 命令。前三种投屏
 * 共用本地通道 0x0A，HiCar 同时发布两条服务。模式值不参与通道号换算。
 */
enum cp_mode {
    CP_MODE_BT = 0,           /* 普通蓝牙，发布 1101 串口 */
    CP_MODE_CARPLAY = 1,
    CP_MODE_ANDROID_AUTO = 2,
    CP_MODE_CARLIFE = 3,
    CP_MODE_HICAR = 4,
    CP_MODE_CARLINK = 5,      /* 6951 枚举已定义，实际沿用普通串口 */
    CP_SDP_HIDDEN = 0xff      /* 内部状态，不能从 08 下发 */
};
/* ch 是程序内部通道下标。海奇 FA 的 00/01 分别选择 A/B，0A、0B、0C
 * 的载荷使用真实本地通道号 0x0A/0x0B。远端 RFCOMM 通道号由 SDK 查询。 */
enum cp_channel { CP_CH_A, CP_CH_B, CP_CHANNELS };
#define CP_LOCAL_ID   0x0a
#define CP_LOCAL_ID_B 0x0b
static inline unsigned char cp_local_id(unsigned char ch)
{
    return ch == CP_CH_A ? CP_LOCAL_ID : (ch == CP_CH_B ? CP_LOCAL_ID_B : 0);
}
extern const unsigned char cp_local_uuid[16];   /* 本地 SDP 服务，末字节 FF */
extern const unsigned char cp_phone_uuid[16];   /* 向手机主动查询，末字节 FE */
extern const unsigned char cp_service_uuid[16]; /* C0 上报 CarPlay UUID */
/* 按模式和实际句柄选择上报 UUID。单通道模式没有 B 通道，返回 NULL。 */
const unsigned char *cp_report_uuid(unsigned char mode, unsigned char ch);
extern unsigned char cp_sdp_record[96]; /* 由 carplay_sdp.c 独占更新两个 UUID 字段 */
extern const unsigned char cp_sdp_record_b[96]; /* FE36 独占，只有 HiCar 可见 */
unsigned char add_data_2_eir(unsigned char *eir);
void cp_sdp_install(void);
void cp_sdp_publish(unsigned char mode);
unsigned char cp_sdp_mode(void);
void cp_sdp_uninstall(void);

/* 事件从 SDK 的 app_core 或 btstack 任务投递。回调返回前必须复制数据，
 * 不能持有 SDK 的临时指针，也不能在持有 SPP 内部锁时调用发送接口。 */
enum cp_event {
    CP_READY,       /* 经典蓝牙初始化完成 */
    CP_BR_UP,       /* 地址及一字节回连标志，来自 BT_STATUS_RECONN_OR_CONN */
    CP_BR_DOWN,     /* HCI 链路断开 */
    CP_A2DP_UP,     /* 同一手机的 A2DP 信令通道建立，触发 CarLife 周期建链 */
    CP_PAGE_TIMEOUT,
    CP_COMPANY,     /* 手机厂商，02 为苹果 */
    CP_NAME,        /* 远端名称回调，读名失败时长度为 0 */
    CP_SPP_UP,
    CP_SPP_DOWN,
    CP_SPP_DATA,
    CP_SPP_WAKE,
    CP_UART_REPORT, /* 来自电话和媒体回调的异步上报，只能通过 cp_post_report 入队 */
    CP_SDP_MISS
};

/* 在创建业务任务之前、启动蓝牙协议栈之前调用。串口创建失败须撤销接收。 */
void cp_init(void);
void cp_uart_failed(void);
void cp_post(enum cp_event type, const unsigned char *addr,
             const unsigned char *data, unsigned short len);
/* 在任务回调返回前复制数据，返回 0 表示入队，-1 表示未接收。 */
#define CP_REPORT_MAX 770u
int cp_post_report(unsigned char cmd, const unsigned char *data, unsigned short len);
/* 数据与 00 必须相邻，写失败不补成功。 */
int cp_post_report_then_ok(unsigned char cmd, const unsigned char *data, unsigned short len);
/* 仅 UART 任务读取当前厂商，用于选择手机时间查询接口。 */
unsigned char cp_remote_type(void);
/* SPP 状态、数据和发送额度都必须携带来源句柄，不能靠最近一次 FA 推断。 */
void cp_post_channel(unsigned char ch, enum cp_event type, const unsigned char *addr,
                     const unsigned char *data, unsigned short len);
/* 仅业务串口任务调用。定期排空事件、驱动寻呼和发送，命令与回调不并发改状态。 */
void cp_poll(void);
/* D0 与 06 按同一份已核对手机地址的 BR 状态作答，仅在 UART 任务读取。 */
unsigned char cp_br_connected(void);
/* 仅供车机 UART 任务读取 08 选定的模式，和手机当前可见的 SDP 服务分开。 */
unsigned char cp_selected_mode(void);
enum car_cmd_result cp_command(unsigned char cmd, const unsigned char *data, unsigned short len);

/* 蓝牙退出前由 app_core 请求释放句柄。返回非零表示 UART 任务还在处理。
 * 调用方在已有的退出定时器下一轮检查，不在协议栈回调内等待。 */
int cp_stop_pending(void);

#endif /* CARPLAY_H */
