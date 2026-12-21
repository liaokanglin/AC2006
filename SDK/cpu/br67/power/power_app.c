#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".power_app.data.bss")
#pragma data_seg(".power_app.data")
#pragma const_seg(".power_app.text.const")
#pragma code_seg(".power_app.text")
#endif
#include "asm/power_interface.h"
#include "init.h"
#include "app_config.h"
#include "cpu/includes.h"
#include "gpio_config.h"
#include "update/update.h"
#include "movable.h"

//-------------------------------------------------------------------
/*config
 */
#define CONFIG_UART_DEBUG_ENABLE	CONFIG_DEBUG_ENABLE
#ifdef TCFG_DEBUG_UART_TX_PIN
#define CONFIG_UART_DEBUG_PORT		TCFG_DEBUG_UART_TX_PIN
#else
#define CONFIG_UART_DEBUG_PORT		-1
#endif

#define DO_PLATFORM_UNINITCALL()	do_platform_uninitcall()


/*-----------------------------------------------------------------------
 *进入、退出低功耗函数回调状态，函数单核操作、关中断，请勿做耗时操作
 *
 */
static u32 usb_io_con = 0;
void sleep_enter_callback(u8 step)
{
    /* 此函数禁止添加打印 */
    putchar('<');

    //USB IO打印引脚特殊处理
#if (CONFIG_UART_DEBUG_ENABLE && ((CONFIG_UART_DEBUG_PORT == IO_PORT_DP) || (CONFIG_UART_DEBUG_PORT == IO_PORT_DM)))
    usb_io_con = JL_PORTUSB->DIR;
#endif

    gpio_close(PORTUSB, 0xffff);
}

void sleep_exit_callback(u32 usec)
{
    //USB IO打印引脚特殊处理
#if (CONFIG_UART_DEBUG_ENABLE && ((CONFIG_UART_DEBUG_PORT == IO_PORT_DP) || (CONFIG_UART_DEBUG_PORT == IO_PORT_DM)))
    JL_PORTUSB->DIR = usb_io_con;
#endif

    putchar('>');

}

//maskrom 使用到的io
static void __mask_io_cfg()
{
    struct app_soft_flag_t app_soft_flag = {0};

    mask_softflag_config(&app_soft_flag);

}

void gpio_config_soft_poweroff(void);
void board_set_soft_poweroff()
{
    printf("%s, app", __FUNCTION__);
    __mask_io_cfg();

    gpio_config_soft_poweroff();
}

static u8 *power_driver_code_run_addr = NULL;
extern u32 __power_driver_movable_slot_start[];
extern u32 __power_driver_movable_slot_end[];
extern u8  __power_driver_movable_region_start[];
extern u8  __power_driver_movable_region_end[];

u8 power_soff_callback()
{
#if (defined CONFIG_POWER_OFF_RAM_MOVABLE) && CONFIG_POWER_OFF_RAM_MOVABLE
    int code_size = __power_driver_movable_region_end - __power_driver_movable_region_start;
    printf("power_driver code size %d\n", code_size);
    //mem_stats();
    if (code_size && !power_driver_code_run_addr) {
        power_driver_code_run_addr = phy_malloc(code_size);
    }
    local_irq_disable();
    if (power_driver_code_run_addr) {
        //printf("power_driver_code_run_addr: %x\n", (unsigned int)power_driver_code_run_addr);
        code_movable_load(__power_driver_movable_region_start, code_size, power_driver_code_run_addr, __power_driver_movable_slot_start, __power_driver_movable_slot_end);
    }
    local_irq_enable();
#endif
    DO_PLATFORM_UNINITCALL();

    return 0;
}

void power_early_flowing()
{
    /* lowpower_init(); */

    PORT_TABLE(g);

#if defined(CONFIG_UPDATE_JUMP_TO_MASK) && CONFIG_UPDATE_JUMP_TO_MASK
    u16 update_result = update_flag_get();
    if (update_result != UPDATA_NON && update_result != 0) {
        latch_io_set_protect(gpio_config, STRCHANGE(CONFIG_SD_LATCH_IO));
    }
#endif

    /* init_boot_rom(); */

    printf("get_boot_rom(): %d", get_boot_rom());

    // 默认关闭长按复位0，由key_driver配置
    /* gpio_longpress_pin0_reset_config(IO_PORTB_01, 0, 2, 1, 1); */

#if TCFG_CHARGE_ENABLE
    //长按复位1默认配置8s，写保护
    gpio_longpress_pin1_reset_config(IO_LDOIN_DET, 1, 8, 1);
#else
    gpio_longpress_pin1_reset_config(IO_LDOIN_DET, 0, 0, 0);
#endif

#if (defined TCFG_SHORT_PRESS_RESET_EN) && TCFG_SHORT_PRESS_RESET_EN
    PORT_PROTECT(IO_PORTB_02);
#endif

#if (defined TCFG_GLOBAL_LONG_RESET_ENABLE && TCFG_GLOBAL_LONG_RESET_ENABLE)
    PORT_PROTECT(TCFG_GLOBAL_LONG_RESET_PORT);
#endif

#if CONFIG_UART_DEBUG_ENABLE
    PORT_PROTECT(CONFIG_UART_DEBUG_PORT);
#endif

    power_early_init((u32)gpio_config);
}

//early_initcall(_power_early_init);

static int power_later_flowing()
{
    pmu_trim(0, 0);

    power_later_init(0);

    return 0;
}

late_initcall(power_later_flowing);

