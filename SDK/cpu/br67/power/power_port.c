#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".power_port.data.bss")
#pragma data_seg(".power_port.data")
#pragma const_seg(".power_port.text.const")
#pragma code_seg(".power_port.text")
#endif
#include "asm/power_interface.h"
#include "iokey.h"
#include "irkey.h"
#include "adkey.h"
#include "app_config.h"

__attribute__((weak))
void board_gpio_config_soft_poweroff(u32 *gpio_config)
{

}

void gpio_config_soft_poweroff(void)
{
    PORT_TABLE(g);

    board_gpio_config_soft_poweroff(gpio_config);

    p33_io_wakeup_gpio_config_soff(gpio_config);

    port_init((u32)gpio_config);
}
