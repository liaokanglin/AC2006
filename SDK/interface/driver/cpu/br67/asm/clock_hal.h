#ifndef  __CLOCK_HAL_H__
#define  __CLOCK_HAL_H__

#include "typedef.h"

/********选择SYSPLL和BTPLL使用的时钟源******/
#define SYSPLL_OSC_BTPLL_OSC      	0	//normal
#define SYSPLL_LRC_BTPLL_LRC48M      	1	//BT省外围流程
#define SYSPLL_LRC48M_BTPLL_LRC48M      	2	//FM+BT省外围
#define SYSPLL_OSC_BTPLL_LRC48M      	3	//debug:内部调试
#define SYS_BTPLL_OSC_FER_OFS      	4	//debug:内部调试
/********************************************/
#define LRC48M_TRIM_DELTA_F		(efuse_get_lrc48m_btrx_freq())
#define LRC48M_CENTER_FREQ      (50000000 + LRC48M_TRIM_DELTA_F)

#define LRC48M_MMD_DY_F         (88.0f)

// #define LRC48M_CENTER_FREQ      (50000000)
// #define LRC48M_CENTER_FREQ      (efuse_get_lrc48m_freq())

enum sys_clock_src {
    SYS_CLOCK_RC16M,
    SYS_CLOCK_PAT_CLK,
    SYS_CLOCK_HSB_PLL_CLK,
    SYS_CLOCK_STD24M,
    SYS_CLOCK_STD48M,
    SYS_CLOCK_PLL96M,
};
void clock_set_sys_clk_src(enum sys_clock_src src);
enum sys_clock_src clock_get_sys_clk_src();

#define PLL_SFC_SRC_MAX     11
enum sfc_clock_src {
    SFC_SRC_RC16M,
    SFC_SRC_PAT_CLK,
    SFC_SRC_SFC_PLL_CLK,
    SFC_SRC_SYS_STD48M,
    SFC_SRC_SYS_PLL96M,
    SFC_SRC_SYS_HSB_CLK,
    SFC_SRC_SYS_PLL_NULL,
    SFC_SRC_SYS_PLL_D1P0,
    SFC_SRC_SYS_PLL_D1P5,
    SFC_SRC_SYS_PLL_D2P5,
    SFC_SRC_SYS_PLL_D3P5,
};
enum sfc_clock_src clock_get_sfc_clk_src();
void clock_set_sfc_clk_src(enum sfc_clock_src src);
u32 clock_get_sfc_clk_div();
void clock_set_sfc_clk_div(u32 div);



enum CLK_OUT_SOURCE0 {
    CLK_OUT_SRC0_NULL = 0,
    CLK_OUT_SRC0_RC_16M,
    CLK_OUT_SRC0_RC_250K,
    CLK_OUT_SRC0_STRC_32K,
    CLK_OUT_SRC0_HSB_CLK,
    CLK_OUT_SRC0_LSB_CLK,
    CLK_OUT_SRC0_STD_12M,
    CLK_OUT_SRC0_STD_24M,
    CLK_OUT_SRC0_STD_48M,
    CLK_OUT_SRC0_PLL_96M,
    CLK_OUT_SRC0_BTOSC_24M,
    CLK_OUT_SRC0_BTOSC_48M,
    CLK_OUT_SRC0_SYS_PLL_D1P0,
    CLK_OUT_SRC0_SYS_PLL_D1P5,
    CLK_OUT_SRC0_SYS_PLL_D2P0,
    CLK_OUT_SRC0_SYS_PLL_D2P5,
    CLK_OUT_SRC0_SYS_PLL_D3P5,
    CLK_OUT_SRC0_WAT_CLK,
    CLK_OUT_SRC0_RING_CLK,
    CLK_OUT_SRC0_P33_DEBUG_CLK,
    CLK_OUT_SRC0_USB_CLK,
    CLK_OUT_SRC0_LRC24M_1,
    CLK_OUT_SRC0_RF_CKO_CLK,
    CLK_OUT_SRC0_PLL_DSMCK,
    CLK_OUT_SRC0_PLL_SYNCK,
    CLK_OUT_SRC0_LRC_24M,
    CLK_OUT_SRC0_LRC48M,
    CLK_OUT_SRC0_MIBIST_CLK,
};

enum CLK_OUT_SOURCE1 {
    CLK_OUT_SRC1_NULL = 0,
    CLK_OUT_SRC1_RC_16M,
    CLK_OUT_SRC1_RC_250K,
    CLK_OUT_SRC1_STRC_32K,
    CLK_OUT_SRC1_HSB_CLK,
    CLK_OUT_SRC1_LSB_CLK,
    CLK_OUT_SRC1_STD_12M,
    CLK_OUT_SRC1_STD_24M,
    CLK_OUT_SRC1_STD_48M,
    CLK_OUT_SRC1_PLL_96M,
    CLK_OUT_SRC1_BTOSC_24M,
    CLK_OUT_SRC1_BTOSC_48M,
    CLK_OUT_SRC1_SYS_PLL_D1P0,
    CLK_OUT_SRC1_SYS_PLL_D1P5,
    CLK_OUT_SRC1_SYS_PLL_D2P0,
    CLK_OUT_SRC1_SYS_PLL_D2P5,
    CLK_OUT_SRC1_SYS_PLL_D3P5,
    CLK_OUT_SRC1_WAT_CLK,
    CLK_OUT_SRC1_RING_CLK,
    CLK_OUT_SRC1_P33_DEBUG_CLK,
    CLK_OUT_SRC1_USB_CLK,
    CLK_OUT_SRC1_LRC24M_1_24M,
    CLK_OUT_SRC1_RF_CKO_CLK,
    CLK_OUT_SRC1_PLL_DSMCK,
    CLK_OUT_SRC1_PLL_SYNCK,
    CLK_OUT_SRC1_LRC_24M,
    CLK_OUT_SRC1_LRC48M,
    CLK_OUT_SRC1_MIBIST_CLK,
};
void clk_out0(u8 gpio, enum CLK_OUT_SOURCE0 clk);
void clk_out1(u8 gpio, enum CLK_OUT_SOURCE0 clk);
void clk_out2(u8 gpio, enum CLK_OUT_SOURCE1 clk, u8 div);

void clk_out0_close(u8 gpio);
void clk_out1_close(u8 gpio);
void clk_out2_close(u8 gpio);



enum CLK_OUT_SOURCE {
    //ch0,ch1.  no div
    CLK_OUT_NULL = 0x0100,
    CLK_OUT_RTC_OSC,
    CLK_OUT_LRC_CLK,
    CLK_OUT_STD_12M,
    CLK_OUT_STD_24M,
    CLK_OUT_STD_48M,
    CLK_OUT_BTOSC_24M,
    CLK_OUT_BTOSC_48M,
    CLK_OUT_HSB_CLK,
    CLK_OUT_LSB_CLK,
    CLK_OUT_PLL_96M,
    CLK_OUT_RC_250K,
    CLK_OUT_RC_16M,
    CLK_OUT_XOSC_FSCK,
    CLK_OUT_ALNK0_CLK,
    CLK_OUT_RF_CKO_CLK,
    CLK_OUT_USB_CLK,

    //ch2.  div:0~63(div1~div64)
    CLK_OUT_NULL_DIV = 0x0400,
    CLK_OUT_SYS_PLL_D3P5_DIV = 0x0405,
    CLK_OUT_SYS_PLL_D2P5_DIV,
    CLK_OUT_SYS_PLL_D2P0_DIV,
    CLK_OUT_SYS_PLL_D1P5_DIV,
    CLK_OUT_SYS_PLL_D1P0_DIV,
};

#define CLK_OUT_CH_MASK             0x00000005

#define CLK_OUT_CH0_SEL(clk)        (0)
#define CLK_OUT_CH0_GET_CLK()       (0)
#define CLK_OUT_CH0_DIV(div)        //no div
#define CLK_OUT_CH0_EN(en)         //no en
#define CLK_OUT0_FIXED_IO_EN(en)   //no en
#define IS_CLK_OUT0_FIXED_IO()     (0)//no fix

#define CLK_OUT_CH1_SEL(clk)        (0)
#define CLK_OUT_CH1_GET_CLK()       (0)
#define CLK_OUT_CH1_DIV(div)        //no div
#define CLK_OUT_CH1_EN(en)         //no en
#define CLK_OUT1_FIXED_IO_EN(en)   //no en
#define IS_CLK_OUT1_FIXED_IO()     (0)//no fix

#define CLK_OUT_CH2_SEL(clk)        (0)
#define CLK_OUT_CH2_GET_CLK()       (0)
#define CLK_OUT_CH2_DIV(div)        (0)
#define CLK_OUT_CH2_EN(en)         //no en
#define CLK_OUT2_FIXED_IO_EN(en)   //no en
#define IS_CLK_OUT2_FIXED_IO()     (0)//no fix

#define CLK_OUT_CH3_SEL(clk)        //no ch3
#define CLK_OUT_CH3_GET_CLK()       (0)//no ch3
#define CLK_OUT_CH3_DIV(div)        //no div
#define CLK_OUT_CH3_EN(en)         //no en
#define CLK_OUT3_FIXED_IO_EN(en)   //no en
#define IS_CLK_OUT3_FIXED_IO()     (0)//no fix

#define CLK_OUT_CH4_SEL(clk)        //no ch4
#define CLK_OUT_CH4_GET_CLK()       (0)//no ch4
#define CLK_OUT_CH4_DIV(div)        //no div
#define CLK_OUT_CH4_EN(en)         //no en
#define CLK_OUT4_FIXED_IO_EN(en)   //no en
#define IS_CLK_OUT4_FIXED_IO()     (0)//no fix

u32 clk_out_fixed_io_check(u32 gpio);

u32 clk_change_pll_target_freq(u32 pll_target_freq);
void clk_change_pll_ref(u32 pll_ref, u32 ref_frequency);

//for bt
void clk_set_osc_cap(u8 sel_l, u8 sel_r);
u32 clk_get_osc_cap();
u32 get_btosc_info_for_update(void *info);

void xosc_common_init(void(*udly)(u32));
void xosc_set_sys_cfg(u32 sys_hcs, u32 sys_cls, u32 sys_crs);
void xosc_get_sys_cfg(u32 *sys_hcs, u32 *sys_cls, u32 *sys_crs);
void xosc_set_cap_fine(u32 clsf, u32 crsf);
void xosc_get_cap_fine(u32 *clsf, u32 *crsf);
void xosc_set_cap(u32 sel_l, u32 sel_r);
void xosc_get_cap(u32 *sel_l, u32 *sel_r);
void xosc_hcs_trim_disable(void);
void xosc_close(void);
u32 xosc_get_ldo_level(void);
u32 xosc_get_ldo15_level(void);

void xosc32k_change_cfg(u32 is_level, u32 hd_level);
void xosc32k_hw_init(u32 is_level, u32 hd_level);
void xosc32k_set_trim_start_level(u32 start_level, u32 level_gap);
u32 xosc32k_is_working(void);
int xosc32k_init(void);
void xosc32k_close(void);

void lrc24m_1_hw_init(void);
void lrc24m_1_hw_open(u8 open_en);
void lrc24m_1_init(void);
void lp_soff_use_lrc24m_1(void);
void lp_pdown_use_lrc24m_1(void);

void lrc48m_init(void);
void lrc48m_enable(void(*udly)(u32));
void lrc48m_disable(void);


#define CLK_INDEPENDENT_CTL_DCVDD
void clk_set_vdc_lowest_voltage(u32 vdc_level);
void clk_vdc_mode_init(u32 mode, u32 vdc_level);

void clk_set_dcvdd_audio_ctl(u32 max_level, u32 min_level);


void clock_enter_sleep_prepare();
void clock_exit_sleep_post();

void clock_set_dvdd_adj(u32 adj);

#define BT_CLOCK_IN(x)          //SFR(JL_CLOCK->CLK_CON1,  14,  2,  x)
//for MACRO - BT_CLOCK_IN
enum {
    BT_CLOCK_IN_PLL48M = 0,
    BT_CLOCK_IN_HSB,
    BT_CLOCK_IN_LSB,
    BT_CLOCK_IN_DISABLE,
};

void ram_config(u32 level);
void ram_config_refresh(void);


enum lsb_clock_src {
    LSB_CLOCK_RC16M,
    LSB_CLOCK_PAT_CLK,
    LSB_CLOCK_LSB_PLL_CLK,
    LSB_CLOCK_STD24M,
    LSB_CLOCK_STD48M,
    LSB_CLOCK_STD12M,
    LSB_CLOCK_HSB_CLK,
    LSB_CLOCK_NEGATIVE_PAT_CLK,
};
void clock_set_lsb_clk_src(enum lsb_clock_src src);
enum lsb_clock_src clock_get_lsb_clk_src();

#endif  /*CLOCK_HAL_H*/
