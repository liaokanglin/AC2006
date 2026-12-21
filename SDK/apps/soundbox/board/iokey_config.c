#include "app_config.h"
#include "utils/syscfg_id.h"
#include "gpio_config.h"
#include "key/iokey.h"
#include "key_driver.h"
#include "iokey_config.h"

#if TCFG_IOKEY_ENABLE

static struct iokey_port iokey_ports[CONFIG_IOKEY_MAX_NUM];
static struct iokey_platform_data platform_data;

/*
 * 双IO按键的输入接口与另一组双IO按键的输出接口重叠, 且本组输出接口还被单IO按键复用时,
 * 扫描过程中该接口会被驱动成输出而干扰单IO按键的判断, 需要记下这个重叠的单IO按键下标,
 * 以便扫描结束后把它还原成输入拉高。返回 0xff 表示无需还原。
 */
static u8 iokey_find_reset_port(int i)
{
    int j, x;

    if (iokey_ports[i].connect_way != DOUBLE_PORT_TO_IO) {
        return 0xff;
    }

    for (j = i + 1; j < platform_data.num; j++) {
        if (iokey_ports[j].connect_way != DOUBLE_PORT_TO_IO) {
            continue;
        }
        if (iokey_ports[i].key_type.two_io.in_port != iokey_ports[j].key_type.two_io.out_port) {
            continue;
        }
        for (x = 0; x < platform_data.num; x++) {
            if (iokey_ports[x].connect_way == DOUBLE_PORT_TO_IO) {
                continue;
            }
            if (iokey_ports[i].key_type.two_io.out_port == iokey_ports[x].key_type.one_io.port) {
                return (u8)x;
            }
        }
    }

    return 0xff;
}

const struct iokey_platform_data *get_iokey_platform_data()
{
    const struct iokey_info *info = g_iokey_info;

    if (platform_data.enable) {
        return &platform_data;
    }

    platform_data.num       = ARRAY_SIZE(g_iokey_info);
    platform_data.port      = iokey_ports;
    platform_data.enable    = 1;

    for (int i = 0; i < platform_data.num; i++) {
        if (info[i].detect == 2) {
            iokey_ports[i].connect_way = DOUBLE_PORT_TO_IO;
        } else if (info[i].detect == 0) {
            iokey_ports[i].connect_way = ONE_PORT_TO_LOW;
        } else {
            iokey_ports[i].connect_way = ONE_PORT_TO_HIGH;
        }
        if (iokey_ports[i].connect_way == DOUBLE_PORT_TO_IO) {
            iokey_ports[i].key_type.two_io.out_port = info[i].key_io;
            iokey_ports[i].key_type.two_io.in_port  = info[i].key_io_2;
        } else {
            iokey_ports[i].key_type.one_io.port = info[i].key_io;
        }
        iokey_ports[i].key_value = info[i].key_value;
        if (info[i].long_press_reset_enable) {
            platform_data.long_press_enable = 1;
            platform_data.long_press_time = info[i].long_press_reset_time;
            platform_data.long_press_port = info[i].key_io;
            platform_data.long_press_level = (info[i].detect == 0) ? 0 : 1;
        }
        if (iokey_ports[i].connect_way != DOUBLE_PORT_TO_IO) {
            printf("iokey:%d,prot:%d,value:%d,c_way:%d long_press_en:%d time:%ds\n", i,
                   iokey_ports[i].key_type.one_io.port,
                   iokey_ports[i].key_value,
                   iokey_ports[i].connect_way,
                   info[i].long_press_reset_enable,
                   info[i].long_press_reset_time);
        } else {
            printf("iokey:%d,in:%d,out:%d,value:%d,c_way:%d long_press_en:%d time:%ds\n", i,
                   iokey_ports[i].key_type.two_io.in_port,
                   iokey_ports[i].key_type.two_io.out_port,
                   iokey_ports[i].key_value,
                   iokey_ports[i].connect_way,
                   info[i].long_press_reset_enable,
                   info[i].long_press_reset_time);
        }
    }

    for (int i = 0; i < platform_data.num; i++) {
        platform_data.two_io_need_reset_port[i] = iokey_find_reset_port(i);
    }

    return &platform_data;
}

bool is_iokey_press_down()
{
#if TCFG_IOKEY_ENABLE
    int value = 0;
    u8  power_key_num = 0; // 默认设置第0个按键为唤醒键，其他请自行更换
    if (platform_data.enable == 0) {
        return false;
    }

    value = gpio_read(iokey_ports[power_key_num].key_type.one_io.port);
    if (iokey_ports[power_key_num].connect_way == ONE_PORT_TO_LOW) {
        return value == 0 ? true : false;
    }
    return value == 1 ? true : false;
#endif
    return false;
}

int get_iokey_power_io()
{
#if TCFG_IOKEY_ENABLE
    if (platform_data.enable) {
        return iokey_ports[0].key_type.one_io.port;
    }
#endif
    return -1;
}

#endif
