#ifndef CAR_BOARD_H
#define CAR_BOARD_H

#include "car_cmd.h"

/* 仅供 UART 任务使用。分发器已检查本命令最小长度，返回前完成应答，
 * 05 复位、允许脚未登记输出时的 31、执行成功的 33 保留量产静默行为。04 与投屏服务选择 08 相互独立。 */
enum car_cmd_result car_board_command(unsigned char cmd, const unsigned char *data,
                                      unsigned short len);

#ifdef CAR_BOARD_GPIO_MAP
/* 仅在板厂确认允许使用的引脚后启用。与命令在同一任务访问 GPIO 表。 */
void car_board_poll(void);
#endif
#endif
