#ifndef CAR_MEDIA_H
#define CAR_MEDIA_H

#include "car_cmd.h"

/* 由 car_cmd 完成模式、帧长及最小参数检查。回调仅在蓝牙或应用任务调用。 */
enum car_cmd_result car_media_command(unsigned char cmd, const unsigned char *data, unsigned short len);
void car_media_disconnect(void);
void car_media_number(const unsigned char *number);
void car_media_music(unsigned char type, unsigned int ms, unsigned char *info, unsigned short len);
void car_media_phonebook(unsigned char type, const unsigned char *name,
                         const unsigned char *number, const unsigned char *date);
void car_media_hfp_time(const unsigned char *data, unsigned short len);
void car_media_map_time(const char *data, int status);

#endif
