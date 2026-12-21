#include "system/includes.h"
#include "cpu/includes.h"
#include "app_config.h"

#ifdef IO_PORT_SDPG

#include "asm/sdmmc.h"


static int sdpg_power_level = 0xff;

/**
 * @param power_level 驱动等级, sdio_operat_enum
 */

void sdpg_config(int power_level)
{
    if (power_level == sdpg_power_level) {
        return;
    }

    sdpg_power_level = power_level;

#ifdef TCFG_SDPG_TIEUP_PORT
    gpio_set_mode(IO_PORT_SPILT(TCFG_SDPG_TIEUP_PORT), PORT_HIGHZ);
#endif
    if (power_level == SDPG_IO_HI_Z) {                  //断电，IO设高阻
        gpio_set_mode(IO_PORT_SPILT(IO_PORT_SDPG), PORT_OUTPUT_LOW);
        gpio_set_drive_strength(IO_PORT_SPILT(IO_PORT_SDPG), PORT_DRIVE_STRENGT_2p4mA);
        gpio_set_mode(IO_PORT_SPILT(IO_PORT_SDPG), PORT_HIGHZ);

    } else if (power_level <= SDPG_IO_OUTPUT_H_HD_HD0_SDPG_JL) {           //供电，IO_HD常开
        if (gpio_get_drive_strength(IO_PORT_SPILT(IO_PORT_SDPG))) {
            return;
        }
        JL_IOMC->SDPG_CON |=  BIT(0);
        gpio_set_drive_strength(IO_PORT_SPILT(IO_PORT_SDPG), PORT_DRIVE_STRENGT_64p0mA);
        gpio_set_mode(IO_PORT_SPILT(IO_PORT_SDPG), PORT_OUTPUT_HIGH);
        mdelay(4);
        JL_IOMC->SDPG_CON &= ~BIT(0);
    } else {                            //断电，IO输出0
        gpio_set_mode(IO_PORT_SPILT(IO_PORT_SDPG), PORT_OUTPUT_LOW);
        gpio_set_drive_strength(IO_PORT_SPILT(IO_PORT_SDPG), PORT_DRIVE_STRENGT_2p4mA);
        gpio_set_mode(IO_PORT_SPILT(IO_PORT_SDPG), PORT_HIGHZ);
#ifdef TCFG_SDPG_TIEUP_PORT
        gpio_set_mode(IO_PORT_SPILT(TCFG_SDPG_TIEUP_PORT), PORT_INPUT_PULLDOWN_LEVEL1);
        u32 cnt = 0;
        while (1) {
            if (0 == gpio_read(TCFG_SDPG_TIEUP_PORT)) {
                break;
            }
            udelay(100);
            cnt ++;
            if (cnt > 100) {
                break;
            }
        }
        gpio_set_mode(IO_PORT_SPILT(TCFG_SDPG_TIEUP_PORT), PORT_OUTPUT_LOW);
#endif
    }
}

/**
 * @return power_level驱动等级, 0:高阻，1~4:输出高逐级增强，>=5:则输出低
 */
int get_sdpg_status(void)
{
    if (sdpg_power_level == 0xff) {
        return SDPG_IO_HI_Z;
    }
    return sdpg_power_level;
}

static void sdpg_close_pre_softoff_cbfunc(void)
{
    int sdpg_state = get_sdpg_status();
    if (sdpg_state == SDPG_IO_HI_Z) {
        return;
    }
    sdpg_config(SDPG_IO_HI_Z);
}
platform_uninitcall(sdpg_close_pre_softoff_cbfunc);

#if TCFG_SDPG_ALWAYS_ENABLE

static int sdpg_early_open(void)
{
    sdpg_config(SDPG_IO_OUTPUT_H);
    os_time_dly(1);
    sdpg_config(SDPG_IO_OUTPUT_H_HD_HD0);
    os_time_dly(1);
    sdpg_config(SDPG_IO_OUTPUT_H_HD_HD0_SDPG_USER);
    return 0;
}
early_initcall(sdpg_early_open);

#endif

#endif

