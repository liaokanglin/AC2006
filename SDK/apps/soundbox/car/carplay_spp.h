#ifndef CARPLAY_SPP_H
#define CARPLAY_SPP_H

/*
 * CarPlay 在 BR67 上只使用一路经典蓝牙 RFCOMM。地址一律为协议栈顺序的
 * 6 字节地址，不能在这里按串口打印顺序反转。以下接口由业务任务串行调用，
 * 蓝牙回调仅投递事件，不能在回调中调用这些接口。
 *
 * 初始化和绑定返回 0 表示本次调用成功，负数表示失败。
 * 启动时蓝牙栈应已就绪，退出时应先释放这里的句柄，再退出蓝牙栈。
 */
int cp_spp_start(void);
void cp_spp_stop(void);

/* 建链后绑定已选手机。处理该手机的断链事件时传 NULL 清除地址过滤。 */
int cp_spp_bind(const unsigned char *addr);

/* 请求查询手机 iAP2 的 SDP 记录。返回负数表示忙或参数无效，返回 0
 * 只表示库未报忙。最终是否连通以 CP_SPP_UP 事件为准。 */
int cp_spp_connect(const unsigned char *addr);

/* 0 表示数据已入栈，1 表示暂时忙且未入栈，负数表示失败。
 * 忙时由业务任务保留当前分片，等唤醒或定时重试，避免吞掉或重发数据。 */
int cp_spp_send(const unsigned char *addr, const unsigned char *data, unsigned short len);

/* 仅请求断开指定手机的 iAP2 通道，其他蓝牙业务及 ACL 连接由上层管理。 */
void cp_spp_disconnect(const unsigned char *addr);

#endif /* CARPLAY_SPP_H */
