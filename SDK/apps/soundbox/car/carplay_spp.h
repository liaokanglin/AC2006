#ifndef CARPLAY_SPP_H
#define CARPLAY_SPP_H

/*
 * 单通道投屏用 A，HiCar 同时用 A/B。ch 一律传 CP_CH_A 或 CP_CH_B。
 * 地址一律为协议栈顺序的
 * 6 字节地址，不能在这里按串口打印顺序反转。以下接口由业务任务串行调用，
 * 蓝牙回调仅投递事件，不能在回调中调用这些接口。
 *
 * 初始化和绑定返回 0 表示本次调用成功，负数表示失败。
 * 启动时蓝牙栈应已就绪，退出时应先释放这里的句柄，再退出蓝牙栈。
 */
/* 先启动共用的 A，进入 HiCar 时再注册 B。重复调用不替换活动句柄。 */
int cp_spp_start(unsigned char ch);
void cp_spp_stop(void);
/* 使已排队但尚未执行的苹果查询失效，不改动栈内正在使用的 UUID。 */
void cp_cancel_fe(void);

/* 仅开启诊断时从车机任务调用，读取成功回调计数，失败仍走 CP_SDP_MISS。 */
void cp_spp_trace_poll(void);

/* 建链后绑定已选手机。处理该手机的断链事件时传 NULL 清除地址过滤。 */
int cp_spp_bind(unsigned char ch, const unsigned char *addr);

/* iPhone FE、CarLife 走各自的定时策略。HiCar 只能由 FA 调用一次。
 * 负数为本地无效，1 为暂忙，苹果返回 0 仅表示已投递蓝牙任务。最终以 CP_SPP_UP 为准。 */
int cp_spp_connect(unsigned char ch, const unsigned char *addr, unsigned char mode);

/* 0 表示数据已入栈，1 表示暂时忙且未入栈，负数表示失败。
 * 忙时由业务任务保留当前分片，等唤醒或定时重试，避免吞掉或重发数据。 */
int cp_spp_send(unsigned char ch, const unsigned char *addr, const unsigned char *data, unsigned short len);

/* 仅请求断开指定手机的 RFCOMM 通道，其他蓝牙业务及 ACL 连接由上层管理。 */
void cp_spp_disconnect(unsigned char ch, const unsigned char *addr);

#endif /* CARPLAY_SPP_H */
