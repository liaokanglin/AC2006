#ifndef _GPIO_HW_H
#define _GPIO_HW_H

#include "typedef.h"
// #include "asm/power/p33/p33_sfr.h"
// #include "asm/power/pmc/pmc_sfr.h"
#ifdef PMC_PORTP
#define  JL_PORTP  PMC_PORTP
#endif
#include "asm/hal/crossbar_def.h"

#define     CONFIG_GPIO_CODE_SECTION  AT(.gpio.text.cache.L2) // soundbox
#define     assert_gpio(a,...)    assert_d(a, __VA_ARGS__)


#define IO_PORTA_00 				(IO_GROUP_NUM * GPIOA_INDEX +  0)//A-A=0
#define IO_PORTA_01 				(IO_GROUP_NUM * GPIOA_INDEX +  1)
#define IO_PORTA_02 				(IO_GROUP_NUM * GPIOA_INDEX +  2)
#define IO_PORTA_03 				(IO_GROUP_NUM * GPIOA_INDEX +  3)
#define IO_PORTA_04 				(IO_GROUP_NUM * GPIOA_INDEX +  4)
#define IO_PORTA_05 				(IO_GROUP_NUM * GPIOA_INDEX +  5)
#define IO_PORTA_06 				(IO_GROUP_NUM * GPIOA_INDEX +  6)
#define IO_PORTA_07 				(IO_GROUP_NUM * GPIOA_INDEX +  7)
#define IO_PORTA_08 				(IO_GROUP_NUM * GPIOA_INDEX +  8)
#define IO_PORTA_09 				(IO_GROUP_NUM * GPIOA_INDEX +  9)
#define IO_PORTA_10 				(IO_GROUP_NUM * GPIOA_INDEX + 10)
#define IO_PORTA_11 				(IO_GROUP_NUM * GPIOA_INDEX + 11)
#define IO_PORTA_12 				(IO_GROUP_NUM * GPIOA_INDEX + 12)
#define IO_PORTA_13 				(IO_GROUP_NUM * GPIOA_INDEX + 13)
#define IO_PORTA_MASK              0x0fff

#define IO_PORTB_00 				(IO_GROUP_NUM * GPIOB_INDEX + 0)//B-A=1
#define IO_PORTB_01 				(IO_GROUP_NUM * GPIOB_INDEX + 1)
#define IO_PORTB_02 				(IO_GROUP_NUM * GPIOB_INDEX + 2)
#define IO_PORTB_03 				(IO_GROUP_NUM * GPIOB_INDEX + 3)
#define IO_PORTB_04 				(IO_GROUP_NUM * GPIOB_INDEX + 4)
#define IO_PORTB_05 				(IO_GROUP_NUM * GPIOB_INDEX + 5)
#define IO_PORTB_06 				(IO_GROUP_NUM * GPIOB_INDEX + 6)
#define IO_PORTB_07 				(IO_GROUP_NUM * GPIOB_INDEX + 7)
#define IO_PORTB_08 				(IO_GROUP_NUM * GPIOB_INDEX + 8)
#define IO_PORTB_09 				(IO_GROUP_NUM * GPIOB_INDEX + 9)
#define IO_PORTB_10 				(IO_GROUP_NUM * GPIOB_INDEX + 10)
#define IO_PORTB_11 				(IO_GROUP_NUM * GPIOB_INDEX + 11)
#define IO_PORTB_12 				(IO_GROUP_NUM * GPIOB_INDEX + 12)
#define IO_PORTB_13 				(IO_GROUP_NUM * GPIOB_INDEX + 13)
#define IO_PORTB_14 				(IO_GROUP_NUM * GPIOB_INDEX + 14)
#define IO_PORTB_MASK              0x007f

#define IO_PORTC_00 				(IO_GROUP_NUM * GPIOC_INDEX + 0)//C-A=2 br29无PC0
#define IO_PORTC_01 				(IO_GROUP_NUM * GPIOC_INDEX + 1)
#define IO_PORTC_02 				(IO_GROUP_NUM * GPIOC_INDEX + 2)
#define IO_PORTC_03 				(IO_GROUP_NUM * GPIOC_INDEX + 3)
#define IO_PORTC_04 				(IO_GROUP_NUM * GPIOC_INDEX + 4)
#define IO_PORTC_05 				(IO_GROUP_NUM * GPIOC_INDEX + 5)
// #define IO_PORTC_06 				(IO_GROUP_NUM * GPIOC_INDEX + 6)
// #define IO_PORTC_07 				(IO_GROUP_NUM * GPIOC_INDEX + 7)
#define IO_PORTC_MASK              0x0000

#define IO_PORTD_00 				(IO_GROUP_NUM * GPIOD_INDEX + 0)//D-A=3
#define IO_PORTD_01 				(IO_GROUP_NUM * GPIOD_INDEX + 1)
#define IO_PORTD_02 				(IO_GROUP_NUM * GPIOD_INDEX + 2)
#define IO_PORTD_03 				(IO_GROUP_NUM * GPIOD_INDEX + 3)
#define IO_PORTD_MASK              0x0000

#define IO_PORTF_00 				(IO_GROUP_NUM * GPIOF_INDEX + 0)
#define IO_PORTF_01 				(IO_GROUP_NUM * GPIOF_INDEX + 1)
#define IO_PORTF_02 				(IO_GROUP_NUM * GPIOF_INDEX + 2)
#define IO_PORTF_03 				(IO_GROUP_NUM * GPIOF_INDEX + 3)
#define IO_PORTF_04 				(IO_GROUP_NUM * GPIOF_INDEX + 4)
#define IO_PORTF_05 				(IO_GROUP_NUM * GPIOF_INDEX + 5)
#define IO_PORTF_MASK              0x000f

#define IO_PORTP_00 				(IO_GROUP_NUM * GPIOP_INDEX + 0)//pp固定13
#define IO_PORTP_01 				(IO_GROUP_NUM * GPIOP_INDEX + 1)
#define IO_PORTP_02 				(IO_GROUP_NUM * GPIOP_INDEX + 2)
#define IO_PORTP_03 				(IO_GROUP_NUM * GPIOP_INDEX + 3)
#define IO_PORTP_04 				(IO_GROUP_NUM * GPIOP_INDEX + 4)
#define IO_PORTP_05 				(IO_GROUP_NUM * GPIOP_INDEX + 5)
#define IO_PORTP_MASK              0x001f

#define IO_PORT_LDOIN   			IO_PORTP_00
#define IO_PORT_SDPG                IO_PORTP_02

#define IO_MAX_NUM 					(IO_PORTP_04 + 1)

#define IO_PORT_DP                  (IO_GROUP_NUM * GPIOUSB_INDEX + 0)//usb固定14
#define IO_PORT_DM                  (IO_GROUP_NUM * GPIOUSB_INDEX + 1)
#define IO_PORT_USB_MASK            0x03
#define IS_PORT_USB(x)              (x <= IO_PORT_DM)//无usb赋0

//pr
#define IO_PORT_PR_00               (IO_GROUP_NUM * GPIOR_INDEX + 0)//pr固定15
#define IO_PORT_PR_01               (IO_GROUP_NUM * GPIOR_INDEX + 1)
#define IO_PORTR_MASK              0x00


#define IO_PORT_MAX					(IO_PORT_DM + 1)

#define P33_IO_OFFSET               0
#define IO_CHGFL_DET                (IO_PORT_MAX + P33_IO_OFFSET + 0)
#define IO_VBATDT_DET               (IO_PORT_MAX + P33_IO_OFFSET + 1)
#define IO_VBTCH_DET                (IO_PORT_MAX + P33_IO_OFFSET + 2)
#define IO_LDOIN_DET                (IO_PORT_MAX + P33_IO_OFFSET + 3)
#define IO_SPDIF_RX_DET             (IO_PORT_MAX + P33_IO_OFFSET + 4)

#define AUDIO_IO_OFFSET             5
#define IO_PORT_VCOM                (IO_PORT_MAX + AUDIO_IO_OFFSET + 0)
#define IO_PORT_DACL                (IO_PORT_MAX + AUDIO_IO_OFFSET + 1)
#define IO_PORT_DACR                (IO_PORT_MAX + AUDIO_IO_OFFSET + 2)

#define SDC_IO_OFFSET               8
#define IO_PORT_SDC                 (IO_PORT_MAX + SDC_IO_OFFSET + 0)

#define GPIOP33                     (IO_PORT_MAX + P33_IO_OFFSET)

// enum port_op_mode {
//     PORT_SET = 1,
//     PORT_AND,
//     PORT_OR,
//     PORT_XOR,
// };

// #define GPIO_PX_PU_REG_NUM 2
// #define GPIO_PX_PD_REG_NUM 2
// #define GPIO_PX_HD_REG_NUM 2
// #define GPIO_PX_DIEH_REG_NUM 1
// #define GPIO_PX_SPL_REG_NUM  1
// #define GPIO_PX_BSR_REG_NUM  1
// #define GPIO_PX_HVT_REG_NUM 1
// #define GPIO_PX_DDR_REG_NUM 0
// #define GPIO_PX_PMC_REG_NUM 0

// #define GPIO_USB_PU_REG_NUM 2
// #define GPIO_USB_PD_REG_NUM 2
// #define GPIO_USB_HD_REG_NUM 0
// #define GPIO_USB_NEW_HD_EN  1 //new hd(portusb_con:bit5,sh59/br3331)
// #define GPIO_USB_DIEH_REG_NUM 1
// #define GPIO_USB_SPL_REG_NUM  1
// #define GPIO_USB_BSR_REG_NUM  1
// #define GPIO_USB_HVT_REG_NUM 0
// #define GPIO_USB_DDR_REG_NUM 0
// #define GPIO_USB_PMC_REG_NUM 0

// #define GPIO_PU_REG_NUM 2 //max_num
// #define GPIO_PD_REG_NUM 2 //max_num
// #define GPIO_HD_REG_NUM 2 //max_num
#define GPIO_PX_HVT_REG_NUM 1
#define GPIO_PX_DDR_REG_NUM 0
#define GPIO_PX_PMC_REG_NUM 0
#define GPIO_NEW_PUPDHD_EN 1 //new pu pd hd(需usb,pr,px都支持新上下拉,sh59)


#define PORT_INPUT_PULLUP_10K  PORT_INPUT_PULLUP_LEVEL2
#define PORT_INPUT_PULLUP_100K PORT_INPUT_PULLUP_10K   // no 100k
#define PORT_INPUT_PULLUP_1M   PORT_INPUT_PULLUP_200K  // no 1M
#define PORT_INPUT_PULLUP_200K PORT_INPUT_PULLUP_LEVEL3
#define PORT_INPUT_PULLUP_5K   PORT_INPUT_PULLUP_LEVEL1

#define PORT_INPUT_PULLDOWN_10K  PORT_INPUT_PULLDOWN_LEVEL2
#define PORT_INPUT_PULLDOWN_100K PORT_INPUT_PULLDOWN_10K    // no 100k
#define PORT_INPUT_PULLDOWN_1M   PORT_INPUT_PULLDOWN_200K   // no 1M
#define PORT_INPUT_PULLDOWN_200K PORT_INPUT_PULLDOWN_LEVEL3
#define PORT_INPUT_PULLDOWN_5K   PORT_INPUT_PULLDOWN_LEVEL1


#define  INPUT_GP_ICH_MAX  4
#define  INPUT_GP_ICH_BIT_WIDTH 5
#define  OUTPUT_GP_OCH_MAX 8
#define  OUTPUT_GP_OCH_BIT_WIDTH 8
#define  OUTPUT_GP_OCH_REG_ADDR ((u32 *)(&(JL_IOMC->OCH_IOMC0)))
#define  INPUT_GP_ICH_REG_ADDR  ((u32 *)(&(JL_IOMC->ICH_IOMC0)))
#define  INPUT_GP_ICH_SIGNAL_NUM (32/INPUT_GP_ICH_BIT_WIDTH)
#define  OUTPUT_GP_OCH_SIGNAL_NUM (32/OUTPUT_GP_OCH_BIT_WIDTH)

enum OUTPUT_CH_SIGNAL {
    OCH_TIMER0_PWM,
    OCH_TIMER1_PWM,
    OCH_TIMER2_PWM,
    OCH_TIMER3_PWM,
    OCH_TIMER4_PWM,
    OCH_TIMER5_PWM,
    OCH_UART1_RTS,
    OCH_CLOCK_OUT0,
    OCH_CLOCK_OUT1,
    OCH_GP_ICH0,
    OCH_GP_ICH1,
    OCH_WL_AMPE,
    OCH_WL_LNAE,
    OCH_WLC_INT_ACTIVE,
    OCH_WLC_INT_STATUS,
    OCH_WLC_INT_FREQ,
    OCH_USB_DBG_OUT,
    OCH_SPI1_CSO,
    OCH_SPI2_CSO,
    OCH_P33_SIG_DBG0,
    OCH_P33_SIG_DBG1,
    OCH_P11_DBG_OUT,
    OCH_WL_DBG_PORT0,
    OCH_WL_DBG_PORT1,
    OCH_WL_DBG_PORT2,
    OCH_WL_DBG_PORT3,
    OCH_WL_DBG_PORT4,
    OCH_WL_DBG_PORT5,
    OCH_WL_DBG_PORT6,
    OCH_WL_DBG_PORT7,
    OCH_ASS_DBG_CLKO,
    OCH_ASS_DBG_DATO0,
    OCH_ASS_DBG_DATO1,
    OCH_ASS_DBG_DATO2,
    OCH_ASS_DBG_DATO3,
    OCH_ASS_DBG_DATO4,
    OCH_ASS_DIMC_CLK,
    OCH_DT_TX_P_OCH,
    OCH_DT_TX_N_OCH,
    // OCH_NFC_TDAT,
};

enum INPUT_CH_TYPE {
    ICH_TYPE_GP_ICH = 0,
    ICH_TYPE_TIME2_PWM = 4,
    ICH_TYPE_TIME3_PWM,
    ICH_TYPE_MAX,
};

enum INPUT_CH_SIGNAL {
    //ICH_CON0
    ICH_TIMER0_CIN = 0,//5
    ICH_TIMER1_CIN,
    ICH_TIMER2_CIN,
    ICH_TIMER3_CIN,
    ICH_TIMER4_CIN,
    ICH_TIMER5_CIN,

    //ICH_CON1
    ICH_TIMER0_CAPTURE,
    ICH_TIMER1_CAPTURE,
    ICH_TIMER2_CAPTURE,
    ICH_TIMER3_CAPTURE,
    ICH_TIMER4_CAPTURE,
    ICH_TIMER5_CAPTURE,

    //ICH_CON2
    ICH_PRPTMR_ICX_IN1,
    ICH_PRPTMR_ICX_IN2,
    ICH_PRPTMR_ICX_IN3,
    ICH_PRPTMR_ICX_IN4,
    ICH_PRPTMR_ERT_IN,
    ICH_PRPTMR_BRK_IN1,

    //ICH_CON3
    ICH_PRPTMR_BRK_IN2,
    ICH_UART1_CTS,
    ICH_WLC_EXT_ACT,
    ICH_CAP,
    ICH_CLK_MUX,
    ICH_EXT_CLK,

    //ICH_CON4
    ICH_SPI1_CS,
    ICH_SPI2_CS,
    ICH_ASS_DMIC_IDAT0,
    ICH_ASS_DMIC_IDAT1,
    ICH_RESERVE0,
    ICH_RESERVE1,

    // ICH_RESERVE2,
    // ICH_RESERVE3,
    // ICH_RESERVE4,
    // ICH_RESERVE5,
    // ICH_RESERVE6,
};

enum gpio_function {
    PORT_FUNC_NULL,    //null
//uart
    PORT_FUNC_UART0_TX, //out
    PORT_FUNC_UART0_RX,//in
    PORT_FUNC_UART1_TX, //out
    PORT_FUNC_UART1_RX,//in
    PORT_FUNC_UART1_RTS,//out
    PORT_FUNC_UART1_CTS,//in
    PORT_FUNC_UART2_TX, //out  //////////////////
    PORT_FUNC_UART2_RX,//in
//spi
    // PORT_FUNC_SPI0_CLK,
    // PORT_FUNC_SPI0_DA0,
    // PORT_FUNC_SPI0_DA1,
    // PORT_FUNC_SPI0_DA2,
    // PORT_FUNC_SPI0_DA3,
    PORT_FUNC_SPI1_CLK,
    PORT_FUNC_SPI1_DA0,
    PORT_FUNC_SPI1_DA1,
    PORT_FUNC_SPI1_DA2,
    PORT_FUNC_SPI1_DA3,
    PORT_FUNC_SPI2_CLK,
    PORT_FUNC_SPI2_DA0,
    PORT_FUNC_SPI2_DA1,
    // PORT_FUNC_SPI2_DA2,
    // PORT_FUNC_SPI2_DA3,

//iic
    PORT_FUNC_IIC_SCL,
    PORT_FUNC_IIC_SDA,

//sd
    PORT_FUNC_SD0_CLK,//out
    PORT_FUNC_SD0_CMD,
    PORT_FUNC_SD0_DA0,
    PORT_FUNC_SD0_DA1,
    PORT_FUNC_SD0_DA2,  //////////////////
    PORT_FUNC_SD0_DA3,
    // PORT_FUNC_SD1_CLK,//out
    // PORT_FUNC_SD1_CMD,
    // PORT_FUNC_SD1_DA0,
    // PORT_FUNC_SD1_DA1,
    // PORT_FUNC_SD1_DA2,
    // PORT_FUNC_SD1_DA3,

//timer
    PORT_FUNC_TIMER0_PWM,
    PORT_FUNC_TIMER1_PWM,
    PORT_FUNC_TIMER2_PWM,
    PORT_FUNC_TIMER3_PWM,
    PORT_FUNC_TIMER4_PWM,
    PORT_FUNC_TIMER5_PWM,
    PORT_FUNC_TIMER0_CAPTURE, /////////////////////
    PORT_FUNC_TIMER1_CAPTURE,
    PORT_FUNC_TIMER2_CAPTURE,
    PORT_FUNC_TIMER3_CAPTURE,
    PORT_FUNC_TIMER4_CAPTURE,
    PORT_FUNC_TIMER5_CAPTURE,
    PORT_FUNC_TIMER0_CIN,
    PORT_FUNC_TIMER1_CIN,
    PORT_FUNC_TIMER2_CIN,
    PORT_FUNC_TIMER3_CIN,
    PORT_FUNC_TIMER4_CIN,
    PORT_FUNC_TIMER5_CIN,

//prptmr,advtmr
    PORT_FUNC_TMR0_OC1P,
    PORT_FUNC_TMR0_OC2P,
    // PORT_FUNC_TMR0_OC3P,
    // PORT_FUNC_TMR0_OC4P,
    PORT_FUNC_TMR0_OC1N,
    PORT_FUNC_TMR0_OC2N,
    // PORT_FUNC_TMR0_OC3N,
    // PORT_FUNC_TMR0_OC4N,
    PORT_FUNC_TMR0_IC1,
    PORT_FUNC_TMR0_IC2,
    PORT_FUNC_TMR0_IC3,
    PORT_FUNC_TMR0_IC4,
    PORT_FUNC_TMR0_ETR_IN,
    PORT_FUNC_TMR0_BRK_IN1,
    PORT_FUNC_TMR0_BRK_IN2,


//mcpwm
    // PORT_FUNC_MCPWM0_H,
    // PORT_FUNC_MCPWM0_L,
    // PORT_FUNC_MCPWM1_H,
    // PORT_FUNC_MCPWM1_L,
    // PORT_FUNC_MCPWM2_H,
    // PORT_FUNC_MCPWM2_L,
    // PORT_FUNC_MCPWM3_H,
    // PORT_FUNC_MCPWM3_L,
    // PORT_FUNC_MCPWM4_H,
    // PORT_FUNC_MCPWM4_L,
    // PORT_FUNC_MCPWM5_H,
    // PORT_FUNC_MCPWM5_L,
    // PORT_FUNC_MCPWM0_FP,//无
    // PORT_FUNC_MCPWM1_FP,
    // PORT_FUNC_MCPWM2_FP,
    // PORT_FUNC_MCPWM3_FP,
    // PORT_FUNC_MCPWM4_FP,
    // PORT_FUNC_MCPWM5_FP,

//clk_out
    PORT_FUNC_OCH_CLOCK_OUT0,//fixed io
    PORT_FUNC_OCH_CLOCK_OUT1,
    // PORT_FUNC_OCH_CLOCK_OUT2,
//other
    PORT_FUNC_CAP,
    PORT_FUNC_CLK_MUX,
    PORT_FUNC_GPADC,    //in
    PORT_FUNC_PWM_LED,
    PORT_FUNC_IRFLT_0, //实际只有1个IRFLT
    // PORT_FUNC_IRFLT_1,
    // PORT_FUNC_IRFLT_2,
    // PORT_FUNC_IRFLT_3,
//plnk
    // PORT_FUNC_PLNK_SCLK,//out
    // PORT_FUNC_PLNK_DAT0,//in
    // PORT_FUNC_PLNK_DAT1,//in
//alnk

//ledc
    // PORT_FUNC_LEDC0_OUT,
    // PORT_FUNC_LEDC1_OUT,
    // PORT_FUNC_LEDC2_OUT,
    PORT_FUNC_PWM_LED_OE0,
    PORT_FUNC_PWM_LED_OE1,

//rdec
    // PORT_FUNC_RDEC0_PORT0,
    // PORT_FUNC_RDEC0_PORT1,
    // PORT_FUNC_RDEC1_PORT0,
    // PORT_FUNC_RDEC1_PORT1,
    // PORT_FUNC_RDEC2_PORT0,
    // PORT_FUNC_RDEC2_PORT1,

//qdec
    PORT_FUNC_RDEC0_PORTA,
    PORT_FUNC_RDEC0_PORTB,

//chain
};

/**************************************************/
#define __struct(x) (x##_TypeDef *)
#define _struct(x) __struct(x)


#ifdef JL_PORTA
#define GPIOA                       (IO_GROUP_NUM * GPIOA_INDEX)
#endif
#ifdef JL_PORTB
#define GPIOB                       (IO_GROUP_NUM * GPIOB_INDEX)
#endif
#ifdef JL_PORTC
#define GPIOC                       (IO_GROUP_NUM * GPIOC_INDEX)
#endif
#ifdef JL_PORTD
#define GPIOD                       (IO_GROUP_NUM * GPIOD_INDEX)
#endif
#ifdef JL_PORTE
#define GPIOE                       (IO_GROUP_NUM * GPIOE_INDEX)
#endif
#ifdef JL_PORTF
#define GPIOF                       (IO_GROUP_NUM * GPIOF_INDEX) //pmc io
#endif
#ifdef JL_PORTG
#define GPIOG                       (IO_GROUP_NUM * GPIOG_INDEX)
#endif
#ifdef JL_PORTH
#define GPIOH                       (IO_GROUP_NUM * GPIOH_INDEX)
#endif
#ifdef JL_PORTI
#define GPIOI                       (IO_GROUP_NUM * GPIOI_INDEX)
#endif
#ifdef JL_PORTJ
#define GPIOJ                       (IO_GROUP_NUM * GPIOJ_INDEX)
#endif
#ifdef JL_PORTK
#define GPIOK                       (IO_GROUP_NUM * GPIOK_INDEX)
#endif
#ifdef JL_PORTL
#define GPIOL                       (IO_GROUP_NUM * GPIOL_INDEX)
#endif
#ifdef JL_PORTM
#define GPIOM                       (IO_GROUP_NUM * GPIOM_INDEX)
#endif

#ifdef JL_PORTP
#define GPIOP                       (IO_GROUP_NUM * GPIOP_INDEX) //pmc io
#endif
#ifdef JL_PORTUSB
#define GPIOUSB                     (IO_GROUP_NUM * GPIOUSB_INDEX)
#endif
#ifdef JL_PORTR
#define GPIOR                       (IO_GROUP_NUM * GPIOR_INDEX) //br35 no pr
#endif

enum gpio_port {
#ifdef GPIOA
    PORTA = 0,
#endif
#ifdef GPIOB
    PORTB = 1,
#endif
#ifdef GPIOC
    PORTC = 2,
#endif
#ifdef GPIOD
    PORTD = 3,
#endif
#ifdef GPIOE
    PORTE = 4,
#endif
#ifdef GPIOF
    PORTF = 5,
#endif
#ifdef GPIOG
    PORTG = 6,
#endif
#ifdef GPIOH
    PORTH = 7,
#endif
#ifdef GPIOI
    PORTI = 8,
#endif
#ifdef GPIOJ
    PORTJ = 9,
#endif
#ifdef GPIOK
    PORTK = 10,
#endif
#ifdef GPIOL
    PORTL = 11,
#endif
#ifdef GPIOM
    PORTM = 12,
#endif
#ifdef GPIOP
    PORTP = 13, // PMC_PORTP
#endif
#ifdef GPIOUSB
    PORTUSB = 14,
#endif
#ifdef GPIOR
    PORTR = 15,
#endif
};

#ifdef GPIOR
#define JL_PORTR ((struct port_pr_reg *)R3_PR_IO_P)
#endif
#ifdef GPIOUSB
// #define __PORTPU ((struct usb_reg *)JL_PORTUSB)
#endif

#define __toggle_port(x,y) JL_PORT##x->OUT ^= y;
#define _toggle_port(port,pin) __toggle_port(port,pin)

//log:
#define GPIO_NO_SUPPORT_FUN "------"
#if defined(GPIO_NEW_PUPDHD_EN) && GPIO_NEW_PUPDHD_EN
#if GPIO_PX_PMC_REG_NUM
#define GPIO_LOG_ITEM "port   :in      out     dir     die     dieh    pu          pd          hd          spl     sel"
#define GPIO_LOG_FORMAT "0x%04x  0x%04x  0x%04x  0x%04x  0x%04x  0x%08x  0x%08x  0x%08x  0x%04x  0x%04x"
#define GPIO_LOG_PORT(x,y) JL_PORT##x->IN&y,JL_PORT##x->OUT&y,JL_PORT##x->DIR&y,JL_PORT##x->DIE&y,JL_PORT##x->DIEH&y,JL_PORT##x->PU&0xffffffff,JL_PORT##x->PD&0xffffffff,JL_PORT##x->HD&0xffffffff,JL_PORT##x->SPL&y,JL_PORT##x->SEL&y
#else
#define GPIO_LOG_ITEM "port   :in      out     dir     die     dieh    pu          pd          hd          spl"
#define GPIO_LOG_FORMAT "0x%04x  0x%04x  0x%04x  0x%04x  0x%04x  0x%08x  0x%08x  0x%08x  0x%04x"
#define GPIO_LOG_PORT(x,y) JL_PORT##x->IN&y,JL_PORT##x->OUT&y,JL_PORT##x->DIR&y,JL_PORT##x->DIE&y,JL_PORT##x->DIEH&y,JL_PORT##x->PU&0xffffffff,JL_PORT##x->PD&0xffffffff,JL_PORT##x->HD&0xffffffff,JL_PORT##x->SPL&y
#endif
#else
#define GPIO_LOG_ITEM "port   :in      out     dir     die     dieh    pu0   ,pu1     pd0   ,pd1     hd0   ,hd1     spl"
#define GPIO_LOG_FORMAT "0x%04x  0x%04x  0x%04x  0x%04x  0x%04x  0x%04x,0x%04x  0x%04x,0x%04x  0x%04x,0x%04x  0x%04x"
#define GPIO_LOG_PORT(x,y) JL_PORT##x->IN&y,JL_PORT##x->OUT&y,JL_PORT##x->DIR&y,JL_PORT##x->DIE&y,JL_PORT##x->DIEH&y,JL_PORT##x->PU0&y,JL_PORT##x->PU1&y,JL_PORT##x->PD0&y,JL_PORT##x->PD1&y,JL_PORT##x->HD0&y,JL_PORT##x->HD1&y,JL_PORT##x->SPL&y
#endif
#ifdef GPIOR
#define GPIO_LOG_FORMAT_R "0x%04x  0x%04x  0x%04x  0x%04x  %s  0x%04x,0x%04x  0x%04x,0x%04x  0x%04x,0x%04x  %s"
#define GPIO_LOG_PORTR R3_PR_IN,R3_PR_OUT,R3_PR_DIR,R3_PR_DIE,GPIO_NO_SUPPORT_FUN,R3_PR_PU0,R3_PR_PU1,R3_PR_PD0,R3_PR_PD1,R3_PR_HD0,R3_PR_HD1,GPIO_NO_SUPPORT_FUN
#endif
#ifdef GPIOUSB
#if defined(GPIO_NEW_PUPDHD_EN) && GPIO_NEW_PUPDHD_EN
#else
#define __portx(x,y) JL_PORTUSB->y
#define _portx(x,y)  __portx(x,y)
#define GPIO_LOG_FORMAT_U "0x%04x  0x%04x  0x%04x  0x%04x  0x%04x  0x%04x,%s  0x%04x,%s  %s,%s  0x%04x"
#define GPIO_LOG_PORTU _portx(PU,IN),_portx(PU,OUT),_portx(PU,DIR),_portx(PU,DIE),_portx(PU,DIEH),_portx(PU,PU0),GPIO_NO_SUPPORT_FUN,_portx(PU,PD0),GPIO_NO_SUPPORT_FUN,GPIO_NO_SUPPORT_FUN,GPIO_NO_SUPPORT_FUN,_portx(PU,SPL)
#endif
#endif

/*************************function*************************/
/**
 * @brief usb_iomode
 *
 * @param enable 1，使能；0，关闭
 */
void usb_iomode(const u32 enable);

/**************************************************************/
/*********************multi pin interface***************************/
//多io同一模式
/**
 * @brief port_set_direction
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1
 * @param value 1，输入；0，输出
 *
 * @return <0 :error
 */
int gpio_hw_set_direction(const enum gpio_port port, u32 pin, const u32 value);
/**
 * @brief port_direction_input
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1
 *
 * @return <0 :error
 */
int gpio_hw_direction_input(const enum gpio_port port, u32 pin);
/**
 * @brief port_direction_output/port_write_port/port_set_output_value
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1
 * @param value 1，输出1；0，输出0
 * @return <0 :error
 */
int gpio_hw_direction_output(const enum gpio_port port, u32 pin, const int value);/////////
int gpio_hw_write_port(const enum gpio_port port, u32 pin, const u32 value);
int gpio_hw_set_output_value(const enum gpio_port port, u32 pin, const u32 value);
/**
 * @brief port_set_pull_up/port_set_pull_down/port_set_hd/
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1
 * @param value 参考枚举gpio_pullup_mode/gpio_pulldown_mode/gpio_drive_strength
 * @return <0 :error
 */
int gpio_hw_set_pull_up(const enum gpio_port port, u32 pin, const enum gpio_pullup_mode value);
int gpio_hw_set_pull_down(const enum gpio_port port, u32 pin, const enum gpio_pulldown_mode value);//portabcdpr:pd0,pd1,usb:pd0
int gpio_hw_set_drive_strength(const enum gpio_port port, u32 pin, const enum gpio_drive_strength value);
/**
 * @brief port_set_die/port_set_dieh
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1
 * @param value 1，设置1；0，设置0
 * @return <0 :error
 */
int gpio_hw_set_die(const enum gpio_port port, u32 pin, const int value);
int gpio_hw_set_dieh(const enum gpio_port port, u32 pin, const u32 value);

//开漏输出
int gpio_hw_set_spl(const enum gpio_port port, u32 pin, const u32 value);
//hvt必须开下拉100k
int gpio_hw_set_hvt(const enum gpio_port port, u32 pin, const u32 value);//输入io1/2分压到adc(仅HVT类型io有效,其他io无效,影响功耗)
int gpio_hw_set_ddr(const enum gpio_port port, u32 pin, const u32 value);//VD18电源域使能(仅DDR类型io有效,其他io无效,影响功耗)
int gpio_hw_set_pmc(const enum gpio_port port, u32 pin, const u32 value);//MSYS控制pmc-io(仅PMC类型io有效,其他io无效)

/**
 * @brief gpio_hw_read_port/gpio_hw_read_out_level/gpio_hw_read_drive_strength
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1
 *
 * @return <0 :error ；other：ok
 */
int gpio_hw_read_port(const enum gpio_port port, u32 pin);
int gpio_hw_read_out_level(const enum gpio_port port, u32 pin);
u32 gpio_hw_read_drive_strength(const enum gpio_port port, u32 pin);


//将某个输入io的信号转到其他io输出:(两个io需要支持crossbar)
//需要输入通道0或1，不能被占用; 占用1个输出通道ochx输出到其他io
void gpio_set_inputio2other_io_out(u32 input_io, u32 out_io);

u32 get_sfc_port(void);

/**
 * @brief:同组多个io配置不同状态接口
 *
 * @param port 参考枚举gpio_port：PORTA，PORTB
 * @param pin 参考宏：PORT_PIN_0，PORT_PIN_1,可以多个io或|
 * @param value：对应pin的bit有效
 * @param op：参考枚举port_op_mode ：PORT_SET，PORT_AND,,,
 *
 * @return <0 :error ；other：ok
 */
// int gpio_hw_op_dir(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_out(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_die(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_dieh(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// #if defined(GPIO_NEW_PUPDHD_EN) && GPIO_NEW_PUPDHD_EN
// int gpio_hw_op_pu(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_pd(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// #else
// int gpio_hw_op_pu0(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_pu1(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_pd0(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// int gpio_hw_op_pd1(const enum gpio_port port, u32 pin, u32 value, const enum port_op_mode op);
// #endif

#endif //_GPIO_HW_H
