#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".sdk_board_config.data.bss")
#pragma data_seg(".sdk_board_config.data")
#pragma const_seg(".sdk_board_config.text.const")
#pragma code_seg(".sdk_board_config.text")
#endif
#include "asm/power_interface.h"
#include "gpadc.h"
#include "app_config.h"
#include "app_power_manage.h"
#include "fm_manage.h"
#include "gpio_config.h"
#include "key/adkey.h"
#include "key/iokey.h"
#include "key/irkey.h"
#include "iokey_config.h"
#include "adkey_config.h"
#include "key/key_driver.h"
#include "resource_multiplex.h"

#if TCFG_APP_FM_EMITTER_EN
#include "fm_emitter/fm_emitter_manage.h"
#include "fm_tx_node.h"
#endif

#if TCFG_MULTI_CHIP_CONN_ENABLE
#include "jldtp/jldtp_manager.h"
#endif

#include "sdk_config.c"

#include "../iokey_config.c"
#include "../adkey_config.c"
#include "../irkey_config.c"


#if TCFG_APP_FM_EN
#include "fm_manage.h"

FM_DEV_PLATFORM_DATA_BEGIN(fm_dev_data)
.iic_hdl = 0,
 .iic_delay = 50,
  FM_DEV_PLATFORM_DATA_END();

#endif

#if (defined(TCFG_PSRAM_DEV_ENABLE) && TCFG_PSRAM_DEV_ENABLE)
#include "asm/psram_api.h"
#include "gpio.h"
PSRAM_PLATFORM_DATA_BEGIN(psram_config)
.power_port = TCFG_PSRAM_POWER_PORT,
 .port = TCFG_PSRAM_PORT_SEL,
  .psram_clk_mhz = TCFG_PSRAM_INIT_CLK,
   .data_width = TCFG_PSRAM_MODE,
    PSRAM_PLATFORM_DATA_END()

    void psram_early_init(void)
{
    psram_init(&psram_config);
}

#else
void psram_early_init(void)
{
    return;
}
#endif

void gpio_config_set(const struct gpio_cfg_item *table, int table_size)
{
    for (int i = 0; i < table_size; i++) {
        struct gpio_config config = {
            .pin   = BIT(table[i].gpio % 16),
            .mode  = table[i].mode,
            .hd    = table[i].hd,
        };
        gpio_init(table[i].gpio / 16, &config);
    }
}

int gpio_config_init()
{
#if TCFG_IO_CFG_AT_POWER_ON
    puts("gpio_cfg_at_power_on\n");
    gpio_config_set(g_io_cfg_at_poweron, ARRAY_SIZE(g_io_cfg_at_poweron));
#endif
    return 0;
}

int gpio_config_uninit(u32 *gpio_config)
{
#if TCFG_IO_CFG_AT_POWER_OFF
    for (int i = 0; i < ARRAY_SIZE(g_io_cfg_at_poweroff); i++) {
        PORT_PROTECT(g_io_cfg_at_poweroff[i].gpio);
    }
    gpio_config_set(g_io_cfg_at_poweroff, ARRAY_SIZE(g_io_cfg_at_poweroff));
#endif
    return 0;
}

void board_gpio_config_soft_poweroff(u32 *gpio_config)
{
    int err = 0;
    gpio_config_uninit(gpio_config);

#if TCFG_ADKEY_ENABLE
    const struct adkey_platform_data *adkey_data = get_adkey_platform_data();

    if (adkey_data && adkey_data->enable) {
        if (resource_multiplex_is_registered(adkey_data->adkey_pin)) {
            u32 requester = (u32)adkey_data + 1; //加1是为了和原本的区分开，防止由于相同requester导致申请失败
            err = resource_multiplex_check_request(adkey_data->adkey_pin, requester, WAIT_RESOURCE_FREE, NULL);

            if (adkey_data->extern_up_en) {
                gpio_set_mode(IO_PORT_SPILT(adkey_data->adkey_pin), PORT_INPUT_FLOATING);
            } else {
                gpio_set_mode(IO_PORT_SPILT(adkey_data->adkey_pin), PORT_INPUT_PULLUP_200K);
            }
        }
#if (TCFG_SOFTOFF_VDDIO_STATE == 4)
        gpio_set_mode(IO_PORT_SPILT(adkey_data->adkey_pin), PORT_INPUT_PULLUP_200K);
#endif
        PORT_PROTECT(adkey_data->adkey_pin);
    }

#endif


#if TCFG_IRKEY_ENABLE
    const struct irkey_platform_data *irkey_data = get_irkey_platform_data();
    if (irkey_data && irkey_data->enable) {
        if (resource_multiplex_is_registered(get_irkey_io())) {
            u32 requester = (u32)irkey_data + 1;
            err = resource_multiplex_check_request(get_irkey_io(), requester, WAIT_RESOURCE_FREE, NULL);
            irkey_init();
        }
#if (TCFG_SOFTOFF_VDDIO_STATE == 4)
        gpio_set_mode(IO_PORT_SPILT(get_irkey_io()), PORT_INPUT_PULLUP_200K);
#endif
        PORT_PROTECT(get_irkey_io());
    }

#endif


#if TCFG_IOKEY_ENABLE
    const struct iokey_platform_data *iokey_data = get_iokey_platform_data();
    if (iokey_data && iokey_data->enable) {
        if (resource_multiplex_is_registered(get_iokey_power_io())) {
            u32 requester = (u32)iokey_data + 1;
            err = resource_multiplex_check_request(get_iokey_power_io(), requester, WAIT_RESOURCE_FREE, NULL);
            iokey_init();
        }
        if (iokey_data->long_press_enable) {
#if (TCFG_SOFTOFF_VDDIO_STATE == 4)
            gpio_set_mode(IO_PORT_SPILT(iokey_data->long_press_port), PORT_INPUT_PULLUP_200K);
#endif
            PORT_PROTECT(iokey_data->long_press_port);
        } else {
#if (TCFG_SOFTOFF_VDDIO_STATE == 4)
            gpio_set_mode(IO_PORT_SPILT(get_iokey_power_io()), PORT_INPUT_PULLUP_200K);
#endif
            PORT_PROTECT(get_iokey_power_io());
        }
    }
#endif
    (void)err;
}

#if TCFG_APP_FM_EMITTER_EN
static void fm_tx_handler(s16 *buf, u32 len)
{
    if (audio_fm_tx_is_working()) {
        fm_tx_tx_handler(buf, len);
    } else {
        memset((u8 *)buf, 0, len);
    }
}

#endif
void board_init()
{
    board_power_init();

#if ((defined TCFG_IIS_NODE_ENABLE) && (TCFG_IIS_NODE_ENABLE == 1))
    clk_set_api("pll1", 240000000);
#endif

#if TCFG_UPDATE_UART_IO_EN
    {
#include "uart_update.h"
        uart_update_cfg  update_cfg = {
            .rx = IO_PORTA_02,
            .tx = IO_PORTA_03,
        };
        uart_update_init(&update_cfg);
    }
#endif

#if CONFIG_UPDATE_MUTIL_CPU_UART
    {
#include "update_interactive_uart.h"
        update_interactive_uart_cfg  update_interactive_cfg = {
            .rx = CONFIG_UPDATE_MUTIL_CPU_UART_TX_PIN,
            .tx = CONFIG_UPDATE_MUTIL_CPU_UART_RX_PIN,
        };
        y_printf(">>>[test]:new uart update\n");
        update_interactive_uart_init(&update_interactive_cfg);
    }
#endif

    gpadc_init();

#if TCFG_BATTERY_CURVE_ENABLE && TCFG_SYS_LVD_EN
    vbat_curve_init(g_battery_curve_table, ARRAY_SIZE(g_battery_curve_table));
#endif

#if (CONFIG_CPU_BR27 || CONFIG_CPU_BR29)
    extern void bt_wl_sync_clk_en(void);
    bt_wl_sync_clk_en();
#endif

#if TCFG_APP_FM_EN
    y_printf(">> Func:%s, Line:%d, call: fm_dev_init Func!\n", __func__, __LINE__);
    fm_dev_init((void *)(&fm_dev_data));
#endif

#if TCFG_MULTI_CHIP_CONN_ENABLE
    jldtp_manager_init(chip_conn_configs, ARRAY_SIZE(chip_conn_configs));
#endif

#if TCFG_APP_FM_EMITTER_EN
    fm_emitter_manage_init(0, fm_tx_handler);
    fm_emitter_manage_start();
#endif
}

struct multi_gpio_cfg_item {
    u8 len;
    u16 uuid[4];
} __attribute__((packed));

static int resource_multiplex_config(void)
{
#if 0
    u32 mux_io[2];
    mux_io[0] = IO_PORTB_01;
    mux_io[1] = IO_PORTC_03;
    resource_multiplex_register(2, mux_io);

    mux_io[0] = IO_PORTC_04;
    resource_multiplex_register(1, mux_io);

    mux_io[0] = IO_PORTC_05;
    resource_multiplex_register(1, mux_io);

    mux_io[0] = IO_PORT_DM;
    resource_multiplex_register(1, mux_io);
#else
    u32 mux_io[4];
    struct multi_gpio_cfg_item item;
    u8 *ptr = (u8 *) &item;
    u8 item_len = 0;
    int len = 0;
    u16 total_len = 0;
    len = syscfg_read_item(CFG_ID_MULTIPLEX_IO_CFG, 0, &item_len, 1);
    while (len && item_len) {
        for (u8 j = 0; j < (1 + item_len); j++) {
            syscfg_read_item(CFG_ID_MULTIPLEX_IO_CFG, total_len, ptr + j, 1);
            total_len++;
        }
        u8 port_num = item.len / 2;
        for (u8 port_cnt = 0; port_cnt < port_num; port_cnt++) {
            mux_io[port_cnt] = uuid2gpio(item.uuid[port_cnt]);
            /* printf("\n gpio:%x \n",mux_io[port_cnt]);  */
        }
        resource_multiplex_register(port_num, mux_io);
        item_len = 0;
        len = syscfg_read_item(CFG_ID_MULTIPLEX_IO_CFG, total_len, &item_len, 1);
        if (item_len > 8) { //限制一组最多4个IO
            item_len = 0;
        }
    }
#endif
    return 0;
}
early_initcall(resource_multiplex_config);


