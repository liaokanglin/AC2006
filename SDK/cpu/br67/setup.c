#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".setup.data.bss")
#pragma data_seg(".setup.data")
#pragma const_seg(".setup.text.const")
#pragma code_seg(".setup.text")
#endif
#include "cpu/includes.h"
#include "system/includes.h"
#include "cpu/includes.h"
#include "app_config.h"
#include "asm/power_interface.h"
#include "uart.h"
#include "generic/lbuf.h"
#include "btcontroller_modules.h"
#include "clock.h"
#include "app_msg.h"
#include "app_tone.h"
#include "idle.h"

#define LOG_TAG             "[SETUP]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

extern void sys_timer_init(void);
extern void tick_timer_init(void);
extern void vPortSysSleepInit(void);
extern u8 power_reset_source_dump(void);
extern void exception_irq_handler(void);
extern int __crc16_mutex_init();
extern u8 get_cfg_Frequency_offset_tracking();
extern const int user_xosc_pin_mode;


#if 0
___interrupt
void exception_irq_handler(void)
{
    ___trig;

    exception_analyze();

    log_flush();
    while (1);
}
#endif



/*
 * 此函数在cpu0上电后首先被调用,负责初始化cpu内部模块
 *
 * 此函数返回后，操作系统才开始初始化并运行
 *
 */

#if 0
static void early_putchar(char a)
{
    if (a == '\n') {
        UT2_BUF = '\r';
        __asm_csync();
        while ((UT2_CON & BIT(15)) == 0);
    }
    UT2_BUF = a;
    __asm_csync();
    while ((UT2_CON & BIT(15)) == 0);
}

void early_puts(char *s)
{
    do {
        early_putchar(*s);
    } while (*(++s));
}
#endif

void cpu_assert_debug()
{
    asm("[--sp] = {rets}");
#if CONFIG_DEBUG_ENABLE
    log_flush();
    local_irq_disable();
    while (1);
#else
    system_reset(ASSERT_FLAG);
#endif
}
_NOINLINE_
void cpu_assert(char *file, int line, bool condition, char *cond_str)
{
    if (config_asser) {
        if (!(condition)) {
            printf("cpu %d file:%s, line:%d\n", current_cpu_id(), file, line);
            printf("ASSERT-FAILD: %s\n", cond_str);
            cpu_assert_debug();
        }
    } else {
        if (!(condition)) {
            system_reset(ASSERT_FLAG);
        }
    }
}

void timer(void *p)
{
    /* DEBUG_SINGAL_1S(1); */
    extern void task_info_output(int size);
    task_info_output(0);
    mem_stats();
    /* sys_timer_dump_time(); */
    /* printf("cpu %d run", current_cpu_id()); */
    /* DEBUG_SINGAL_1S(0);*/
}

extern void sputchar(char c);
extern void sput_buf(const u8 *buf, int len);
void sput_u32hex(u32 dat);
void *vmem_get_phy_adr(void *vaddr);



__attribute__((weak))
void maskrom_init(void)
{
    return;
}


//==================================================//

extern u32 dcache_ram_bss_begin;
extern u32 dcache_ram_bss_size;
extern u32 dcache_ram_bss_end;

extern u32 dcache_ram_data_addr;
extern u32 dcache_ram_data_begin;
extern u32 dcache_ram_data_size;

extern u32 icache0_ram_data_code_addr;
extern u32 icache0_ram_data_code_begin;
extern u32 icache0_ram_data_code_size;

extern u32 icache1_ram_data_code_addr;
extern u32 icache1_ram_data_code_begin;
extern u32 icache1_ram_data_code_size;

struct lbuff_head *dcache_lbuf = NULL;
struct lbuff_head *icache0_lbuf = NULL;
struct lbuff_head *icache1_lbuf = NULL;

extern void DcuInitial(void);
extern void DcuSetWayNum(unsigned int way);
extern void IcuDisable(void);
extern void IcuInitial(void);

#if TCFG_FREE_ICACHE0_WAY_NUM
u8 icache0_buf[TCFG_FREE_ICACHE0_WAY_NUM * 4 * 1024] SEC(.icache0_pool);
void *get_icache0_lbuf(void)
{
    return icache0_lbuf;
}
#endif

#if TCFG_FREE_ICACHE1_WAY_NUM
u8 icache1_buf[TCFG_FREE_ICACHE1_WAY_NUM * 4 * 1024] SEC(.icache1_pool);
void *get_icache1_lbuf(void)
{
#if (CPU_CORE_NUM > 1)
    return icache1_lbuf;
#else
    return  NULL;
#endif
}
#endif

#if TCFG_FREE_DCACHE_WAY_NUM
u8 dcache_buf[TCFG_FREE_DCACHE_WAY_NUM * 4 * 1024] SEC(.dcache_pool);
void *get_dcache_lbuf(void)
{
#if 0
    return dcache_lbuf;
#else
    return NULL;  // br67无dcache
#endif
}
#endif

__attribute__((weak))
AT(.volatile_ram_code)
void cache_ram_init(void)
{
    if (current_cpu_id() == 0) {
#if 0  // br67无dcache
        DcuInitial();

#if TCFG_FREE_DCACHE_WAY_NUM
        volatile u8 dcache_way = 4 -  TCFG_FREE_DCACHE_WAY_NUM;
        if (dcache_way != 4) {
            // 空出way当ram用
            DcuSetWayNum(dcache_way);

            memset((u8 *)(&dcache_ram_bss_begin), 0, (u32)&dcache_ram_bss_size);
            memcpy((u8 *)&dcache_ram_data_addr, (u8 *)&dcache_ram_data_begin, (u32)&dcache_ram_data_size);

            dcache_lbuf = lbuf_init(dcache_buf, sizeof(dcache_buf), 4, 0);
        }
#endif
#endif

#if TCFG_FREE_ICACHE0_WAY_NUM
        // 用 volatile 避免被优化而导致出错
        volatile u8 icache0_way = 4 - TCFG_FREE_ICACHE0_WAY_NUM;
        if (icache0_way != 4) {
            IcuDisable();
            IcuInitial();
            // 空出way当ram用
            IcuSetWayNum(icache0_way);
            memcpy((u8 *)&icache0_ram_data_code_addr, (u8 *)&icache0_ram_data_code_begin, (u32)&icache0_ram_data_code_size);

            icache0_lbuf = lbuf_init(icache0_buf, sizeof(icache0_buf), 4, 0);
        }
#endif
    }
#if (CPU_CORE_NUM > 1)
    if ((current_cpu_id() == 1) {
    IcuDisable();
        IcuInitial();
#if TCFG_FREE_ICACHE1_WAY_NUM
        // 用 volatile 避免被优化而导致出错
        volatile u8 icache1_way = 4 - TCFG_FREE_ICACHE1_WAY_NUM;
        if (icache1_way != 4) {
            // 空出way当ram用
            IcuSetWayNum(icache1_way);
            memcpy((u8 *)&icache1_ram_data_code_addr, (u8 *)&icache1_ram_data_code_begin, (u32)&icache1_ram_data_code_size);

            icache1_lbuf = lbuf_init(icache1_buf, sizeof(icache1_buf), 4, 0);
        }
#endif
    }
#endif
}

void memory_init(void);

extern int ISR_BASE;
AT(.volatile_ram_code)
void *ota_jump_mode_param_prepare(u32 spi_port)
{
    struct boot_soft_flag_t *boot_soft_flag = (struct boot_soft_flag_t *)&ISR_BASE;
    /* memset((u8 *)boot_soft_flag, 0x0, sizeof(struct boot_soft_flag_t)); */
    /* boot_soft_flag->flag4.fast_boot_ctrl.flash_spi_baud = 1; */
    /* #<{(| boot_soft_flag.flag0.boot_ctrl.flash_port = spi_port; |)}># */
    /* boot_soft_flag->flag0.boot_ctrl.flash_port = (JL_IOMAP->CON0 & BIT(16) ? 1 : 0) + 1; */
    return (void *)boot_soft_flag;
}

__attribute__((weak))
void app_main()
{
    while (1) {
        asm("idle");
    }
}

#ifdef  CONFIG_BR67_FPGA_VERIFY
void exec_delay()
{
    volatile u32  cnt = 1000;
    while (cnt--) {
        asm("nop");
    }
}

void io_toggle()
{
    JL_PORTA->OUT &= ~BIT(1);
    JL_PORTA->DIR &= ~BIT(1);

    while (1) {
        JL_PORTA->OUT ^=  BIT(1);
    }
}
#endif //#ifndef  CONFIG_BR67_FPGA_VERIFY

//clock cfg
#if ((defined TCFG_CLOCK_SYS_SRC) && (TCFG_CLOCK_SYS_SRC == SYS_CLOCK_INPUT_PLL_RCL))
#if ((TCFG_APP_FM_EN == 1) && (TCFG_FM_INSIDE_ENABLE == 1))
u8 efuse_Frequency_offset_tracking =   SYSPLL_LRC48M_BTPLL_LRC48M;
#else
u8 efuse_Frequency_offset_tracking = SYSPLL_LRC_BTPLL_LRC48M;
#endif
#else
u8 efuse_Frequency_offset_tracking = SYSPLL_OSC_BTPLL_OSC;
#endif
u8 get_cfg_Frequency_offset_tracking()
{
    return efuse_Frequency_offset_tracking;
}

void sfc_dtr_enable(u8 data_width)
{
    struct read_mode_t dtr_cfg = {0};
    dtr_cfg.dtr_en = 1;//norflash_dtr_en;
    dtr_cfg.indly = 3;
    dtr_cfg.dummy = 0xf;
    dtr_cfg.read_mode = 1;//spi_pdata.mode;
    log_debug("dtr_en: %x dummy: %x indly: %x read_mode: %x\n",
              dtr_cfg.dtr_en, dtr_cfg.dummy, dtr_cfg.indly, dtr_cfg.read_mode);
    tzflash_sfc_reinit(data_width, dtr_cfg.value);
}
#define     USB_PHY_ON()\
	do{\
		JL_PORTUSB->CON |= BIT(2);\
    	udelay(50);\
		JL_PORTUSB->CON |= BIT(0);\
	}while(0)

#if (TCFG_CLOCK_SYS_SRC == SYS_CLOCK_INPUT_PLL_RCL)
static void testbox_trim_process(void)
{
    u8 tone_play_cnt = 3;
    while (tone_play_cnt --) {
        play_tone_file(get_tone_files()->normal);
    }
    power_off_instantly();
}

static int trim_info_msg_handler(int *msg)
{
    if (msg[0] == APP_MSG_TRIM_INFO_PROCESS) {
        g_printf("APP_MSG_TRIM_INFO_PROCESS:%d\n", msg[1]);
        efuse_trim_info_record(NULL);
        if (msg[1] == 1) { //测试盒校准
            testbox_trim_process();
        }
    }
    return 0;
}

APP_MSG_HANDLER(trim_info_msg_handler_stub) = {
    .owner      = 0xff,
    .from       = MSG_FROM_APP,
    .handler    = trim_info_msg_handler,
};
#endif

static void trim_info_notify(int mode)
{
    app_send_message(APP_MSG_TRIM_INFO_PROCESS, mode);
}

void setup_arch()
{
    q32DSP(core_num())->PMU_CON1 &= ~BIT(8); //open bpu

#if (defined TCFG_GLOBAL_LONG_RESET_ENABLE && TCFG_GLOBAL_LONG_RESET_ENABLE)
#if TCFG_GLOBAL_LONG_RESET_INSIDE_PULL_UP_DOWN
    gpio_longpress_pin0_reset_config(TCFG_GLOBAL_LONG_RESET_PORT, TCFG_GLOBAL_LONG_RESET_LEVEL, TCFG_GLOBAL_LONG_RESET_TIME, 1, \
                                     TCFG_GLOBAL_LONG_RESET_LEVEL ? PORT_INPUT_PULLDOWN_LEVEL1 : PORT_INPUT_PULLUP_LEVEL1, 0);
#else
    gpio_longpress_pin0_reset_config(TCFG_GLOBAL_LONG_RESET_PORT, TCFG_GLOBAL_LONG_RESET_LEVEL, TCFG_GLOBAL_LONG_RESET_TIME, 1, 0, 0);
#endif
#else
    gpio_longpress_pin0_reset_config(IO_PORTB_01, 0, 0, 1, 1, 0);
#endif

    //关闭所有timer的ie使能
    bit_clr_ie(IRQ_TIME0_IDX);
    bit_clr_ie(IRQ_TIME1_IDX);
    bit_clr_ie(IRQ_TIME2_IDX);
    bit_clr_ie(IRQ_TIME3_IDX);

    /* bit_clr_ie(IRQ_TIME4_IDX); */
    /* bit_clr_ie(IRQ_TIME5_IDX); */

    memory_init();

#if CONFIG_DEBUG_ENABLE || CONFIG_DEBUG_LITE_ENABLE
    void debug_uart_init();
    debug_uart_init();

#if CONFIG_DEBUG_ENABLE
    log_early_init(1024);
#endif
#endif

    wdt_init(WDT_8S);
    /* wdt_close(); */

    sdfile_init();

    votp_cfg_addr_patch();

    efuse_init(trim_info_notify);
    if (const_bt_lc80_mode) {
        if (get_cfg_Frequency_offset_tracking()) {
            //从otp读取lrc48m trim数据
            get_valid_lrc48m_efu_trim();
            bt_syspll_api_register(usb_auto_trim_is_working, usb_auto_trim_set_update);
        }
    }

#ifdef CONFIG_FS_SDFILE_IN_ROM
    tzflash_init();
#endif
    syscfg_tools_init();

#if (TCFG_CLOCK_SYS_SRC == SYS_CLOCK_INPUT_BT_OSC) && (defined TCFG_CLOCK_XOSC0PIN_OUTPUT_LOW && TCFG_CLOCK_XOSC0PIN_OUTPUT_LOW == 1)
    if (user_xosc_pin_mode) {
        gpio_set_mode(PORTA, PORT_PIN_11, PORT_OUTPUT_LOW);
    }
#endif

    clk_voltage_init(TCFG_CLOCK_MODE, DVDD_VOL_SEL_120V);
    //初始化时钟
    if ((get_cfg_Frequency_offset_tracking() == SYSPLL_OSC_BTPLL_OSC) ||
        (get_cfg_Frequency_offset_tracking() == SYS_BTPLL_OSC_FER_OFS)
       ) {
        clk_early_init(PLL_REF_XOSC_DIFF, TCFG_CLOCK_OSC_HZ, 768 * MHz);

    } else if (get_cfg_Frequency_offset_tracking() == SYSPLL_LRC48M_BTPLL_LRC48M) {
        clk_early_init(PLL_REF_LRC48M, LRC48M_CENTER_FREQ, 768 * MHz);

    } else if (get_cfg_Frequency_offset_tracking() == SYSPLL_LRC_BTPLL_LRC48M) {
        clk_early_init(PLL_REF_LRC24M, efuse_get_lrc_24m_freq(), 768 * MHz);
        lrc48m_init();

    } else if (get_cfg_Frequency_offset_tracking() == SYSPLL_OSC_BTPLL_LRC48M) {
        clk_early_init(PLL_REF_XOSC_DIFF, TCFG_CLOCK_OSC_HZ, 768 * MHz);
        lrc48m_init();
    }

    USB_PHY_ON();//usb 打开之前，dp，dm不能做输出，只能输入
    os_init();

    tick_timer_init();

#if TCFG_FIX_CLOCK_FREQ
    clk_set_api("sys", TCFG_FIX_CLOCK_FREQ);    //上电设置固定系统时钟
#endif
    //上电初始所有io
    /* port_init(); */
    /* port_hd_init(1); */

    log_i("\n~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~");
    log_i("         setup_arch            ");
    log_i("~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~\n");

#if TCFG_CAR_UART_ENABLE && CONFIG_DEBUG_ENABLE
    /* 自制 AC2006C 板的 24 MHz 晶振接 XOSCI，另一端接地。这里打印
     * 初始化时选择的 PLL 路径和控制器配置，便于区分新旧固件。正常应为
     * pll_mode=0、lc80=0、xosc_pin=1。osc_hz 为配置值，不代表实测频率。
     * 低功耗时钟 OSC_TYPE_LRC 与蓝牙参考时钟独立，不要据此误改低功耗配置。 */
    printf("[CAR] clock pll_mode=%u lc80=%d xosc_pin=%d osc_hz=%u\n",
           (unsigned)get_cfg_Frequency_offset_tracking(), const_bt_lc80_mode,
           user_xosc_pin_mode, (unsigned)TCFG_CLOCK_OSC_HZ);
#endif

#if CONFIG_FLASH_DTR_EN
    /* sfc_dtr_enable(2); */
    /* clk_set_api("sfc", 64000000); */
#endif

    clock_dump();

    power_early_flowing();

    //Register debugger interrupt
    /* request_irq(0, 2, exception_irq_handler, 0); */
    request_irq(1, 2, exception_irq_handler, 0);

#ifdef CONFIG_CODE_MOVABLE_ENABLE
    code_movable_init();
#endif

    sys_timer_init();

    debug_init();

    __crc16_mutex_init();

    /* sys_timer_add(NULL, timer, 5 * 1000); */


    app_main();
}

