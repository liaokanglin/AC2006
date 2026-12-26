#ifndef CAR_BLE_H
#define CAR_BLE_H

#include "car_cmd.h"

/* 海奇用 B6、AF、B5 独立控制 BLE。所有接口都在 car_uart 任务调用，
 * 经典蓝牙的 FA 00/01 只负责 RFCOMM，不能隐式打开或改写广播。 */
enum car_cmd_result car_ble_command(unsigned char cmd, const unsigned char *data,
                                    unsigned short len);
/* BT 就绪后在车机任务推进广播和断链，并报告 B8 连接变化、开机 B0 应答。 */
void car_ble_poll(unsigned char mode);
void car_ble_leave_hicar(void);
/* BT 退出阶段反复调用，返回 1 表示还在等待下层停播或断开。 */
int car_ble_stopping(void);

#endif /* CAR_BLE_H */
