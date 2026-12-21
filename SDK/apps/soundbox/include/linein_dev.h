#ifndef _LINEIN_DEV_H_
#define _LINEIN_DEV_H_

#include "typedef.h"
#include "device/device.h"
#include "sdk_config.h"

#define LINEIN_DETECT_CNT   3//滤波计算

struct linein_dev_opr {
    struct linein_dev_data *dev;
    u16 timer;//定时器句柄
    u8 cnt;//滤波计算
    u8 stu;//当前状态
    u8 insert_confirm_cnt;
    u8 remove_confirm_cnt;
    u8 online: 1; //是否在线
    u8 active: 1; //进入sniff的判断标志
    u8 init: 1; //初始化完成标志
    u8 source_io_mux : 1;
    u8 dect_io_mux : 1;
    u8 dect_io_stu : 1;
    u8 res : 2;
};

struct linein_dev_data {
    u8 enable;
    u8 port;
    u8 source_port;
    u8 up : 1;
    u8 down : 1;
    u32 ad_channel;
    u16 ad_vol;
};

u8 linein_is_online(void);
void linein_set_online(u8 online);
void linein_detect_timer_add();
void linein_detect_timer_del();

extern const struct device_operations linein_dev_ops;

#endif
