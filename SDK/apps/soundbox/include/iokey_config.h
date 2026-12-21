#ifndef IOKEY_CONFIG_H
#define IOKEY_CONFIG_H

#include "typedef.h"

struct iokey_info {
    u8 key_value;                   //键值
    u8 key_io;                      //GPIO, 双IO按键时为输出口
    u8 key_io_2;                    //第二个GPIO, 仅双IO按键使用, 为输入口
    u8 detect;                      //0 低电平按下, 1 高电平按下, 2 双IO按键
    u8 long_press_reset_enable;     //长按复位使能
    u8 long_press_reset_time;       //长按复位时间(s)
};

u8 uuid2keyValue(u16 uuid);

#endif
