#ifndef CAR_DEVICE_H
#define CAR_DEVICE_H

/*
 * 车机命令层只通过这里取得设备信息。固件链接 BR67 适配实现，
 * PC 验收时用固定的测试数据替代硬件，仍使用同一份命令分发和帧解析。
 * 地址、名称是 SDK 持有的只读缓冲区，命令层只在当前查询内使用。
 */
unsigned char car_device_read_name(unsigned char *out, unsigned char capacity);
const unsigned char *car_device_mac(void);
unsigned char car_device_music_volume(void);
unsigned char car_device_in_bt(void);          /* 旧 APP_BT_TASK 对应前台蓝牙模式 */
unsigned char car_device_connected(void);      /* 经典蓝牙连接，不是 BLE 或 RFCOMM */
unsigned char car_device_sco_connected(void);  /* 语音通道状态，不等同于通话状态 */
unsigned char car_device_call_status(void);    /* 旧 DB 线上的 01 至 04 */
unsigned char car_device_play_status(void);    /* 旧 F1 线上的 2A 至 2F */

#endif /* CAR_DEVICE_H */
