#ifndef  __GPADC_HW_H__
#define  __GPADC_HW_H__
//br29
#include "gpadc_hw_v10.h"
#include "generic/typedef.h"
#include "gpio.h"
#include "clock.h"
#include "asm/power_interface.h"

#define ADC_CH_MASK_TYPE_SEL	0xffff0000
#define ADC_CH_MASK_CH_SEL	    0x000000ff
#define ADC_CH_MASK_PMU_VBG_CH_SEL   0x0000ff00
#define ADC_CH_MASK_PMU_PADC_CH_SEL  0x0000ff00

#define ADC_CH_TYPE_AUDIO  	(0x0<<16)
#define ADC_CH_TYPE_BT  	(0x1<<16)
#define ADC_CH_TYPE_FM  	(0x2<<16)
#define ADC_CH_TYPE_LRC24M_1    	(0x3<<16)
#define ADC_CH_TYPE_PMU    	(0x4<<16)
#define ADC_CH_TYPE_VPP    	(0x5<<16)
#define ADC_CH_TYPE_STRC32K (0x6<<16)
#define ADC_CH_TYPE_LRC48M_HV 	(0x7<<16)
#define ADC_CH_TYPE_LRC48M_LV 	(0x8<<16)
#define ADC_CH_TYPE_SYSPLL 	(0x9<<16)
#define ADC_CH_TYPE_XOSC 	(0xa<<16)
#define ADC_CH_TYPE_WAT 	(0xc<<16)
#define ADC_CH_TYPE_LRC    	(0xd<<16)
#define ADC_CH_TYPE_IO		(0x10<<16)

#define ADC_CH_BT_         (ADC_CH_TYPE_BT  	 | 0x0)
#define ADC_CH_FM_         (ADC_CH_TYPE_FM  	 | 0x0)
#define ADC_CH_LRC24M_1_        (ADC_CH_TYPE_LRC24M_1     | 0x0)
#define ADC_CH_VPP_        (ADC_CH_TYPE_VPP     | 0x0)
#define ADC_CH_STRC32K_    (ADC_CH_TYPE_STRC32K | 0x0)
#define ADC_CH_SYSPLL_     (ADC_CH_TYPE_SYSPLL  | 0x0)
#define ADC_CH_XOSC_       (ADC_CH_TYPE_XOSC 	 | 0x0)
#define ADC_CH_WAT_        (ADC_CH_TYPE_WAT 	 | 0x0)

#define ADC_CH_AUDIO_MIC_LDO              (ADC_CH_TYPE_AUDIO | 0x0)
#define ADC_CH_AUDIO_MIC_BIAS0            (ADC_CH_TYPE_AUDIO | 0x1)
#define ADC_CH_AUDIO_MIC_BIAS1            (ADC_CH_TYPE_AUDIO | 0x2)
#define ADC_CH_AUDIO_MIC_QTVDD0           (ADC_CH_TYPE_AUDIO | 0x3)
#define ADC_CH_AUDIO_MIC_QTVDD1           (ADC_CH_TYPE_AUDIO | 0x4)
#define ADC_CH_AUDIO_MIC_QTREF0           (ADC_CH_TYPE_AUDIO | 0x5)
#define ADC_CH_AUDIO_MIC_QTREF1           (ADC_CH_TYPE_AUDIO | 0x6)
#define ADC_CH_AUDIO_MIC_ADCVDD0          (ADC_CH_TYPE_AUDIO | 0x7)
#define ADC_CH_AUDIO_MIC_ADCVDD1          (ADC_CH_TYPE_AUDIO | 0x8)
#define ADC_CH_AUDIO_MIC_ADC0_BUF0_OUT    (ADC_CH_TYPE_AUDIO | 0x9)
#define ADC_CH_AUDIO_MIC_ADC0_BUF1_OUT    (ADC_CH_TYPE_AUDIO | 0xa)
#define ADC_CH_AUDIO_MIC_ADC1_BUF0_OUT    (ADC_CH_TYPE_AUDIO | 0xb)
#define ADC_CH_AUDIO_MIC_ADC1_BUF1_OUT    (ADC_CH_TYPE_AUDIO | 0xc)
#define ADC_CH_AUDIO_MIC_AIN_A0           (ADC_CH_TYPE_AUDIO | 0xd)
#define ADC_CH_AUDIO_MIC_AIN_B0           (ADC_CH_TYPE_AUDIO | 0xe)
#define ADC_CH_AUDIO_DACVCM               (ADC_CH_TYPE_AUDIO | 0xf)
#define ADC_CH_AUDIO_FIFOVDD              (ADC_CH_TYPE_AUDIO | 0x10)
#define ADC_CH_AUDIO_DACVDD               (ADC_CH_TYPE_AUDIO | 0x11)
#define ADC_CH_AUDIO_HPVDD                (ADC_CH_TYPE_AUDIO | 0x12)
#define ADC_CH_AUDIO_RDACFL               (ADC_CH_TYPE_AUDIO | 0x13)
#define ADC_CH_AUDIO_RDACFR               (ADC_CH_TYPE_AUDIO | 0x14)
#define ADC_CH_AUDIO_RDACRL               (ADC_CH_TYPE_AUDIO | 0x15)
#define ADC_CH_AUDIO_DACFL                (ADC_CH_TYPE_AUDIO | 0x16)
#define ADC_CH_AUDIO_DACFR                (ADC_CH_TYPE_AUDIO | 0x17)
#define ADC_CH_AUDIO_DACRL                (ADC_CH_TYPE_AUDIO | 0x18)
#define ADC_CH_AUDIO_AMUXFL               (ADC_CH_TYPE_AUDIO | 0x19)
#define ADC_CH_AUDIO_AMUXFR               (ADC_CH_TYPE_AUDIO | 0x1a)
#define ADC_CH_AUDIO_AMUXRL               (ADC_CH_TYPE_AUDIO | 0x1b)
#define ADC_CH_AUDIO_VBGVDD               (ADC_CH_TYPE_AUDIO | 0x1c)
#define ADC_CH_AUDIO_VCMBUF               (ADC_CH_TYPE_AUDIO | 0x1d)
#define ADC_CH_AUDIO_IRP10U               (ADC_CH_TYPE_AUDIO | 0x1e)

#define ADC_CH_PMU_WBG04  	       (ADC_CH_TYPE_PMU | (0x0<<8) | 0x0)//WBG04
#define ADC_CH_PMU_MBG08  	       (ADC_CH_TYPE_PMU | (0x1<<8) | 0x0)//MBG08
#define ADC_CH_PMU_LVDBG  	       (ADC_CH_TYPE_PMU | (0x2<<8) | 0x0)//LVDVBG
#define ADC_CH_PMU_MVBG  	       (ADC_CH_TYPE_PMU | (0x3<<8) | 0x0)//MVBG
#define ADC_CH_PMU_VREF_CHG	       (ADC_CH_TYPE_PMU | 0x1)
#define ADC_CH_PMU_PROGI	       (ADC_CH_TYPE_PMU | 0x2)
#define ADC_CH_PMU_IREF_MBG	       (ADC_CH_TYPE_PMU | 0x3)
#define ADC_CH_PMU_VTEMP	       (ADC_CH_TYPE_PMU | 0x4)
#define ADC_CH_PMU_VPWR_4 	       (ADC_CH_TYPE_PMU | 0x5) //1/4vpwr
#define ADC_CH_PMU_VBAT_4 	       (ADC_CH_TYPE_PMU | 0x6)  //1/4vbat
#define ADC_CH_PMU_VBAT_2	       (ADC_CH_TYPE_PMU | 0x7)  //1/2vbat
#define ADC_CH_PMU_IREF_WBG	       (ADC_CH_TYPE_PMU | 0x8)
#define ADC_CH_PMU_VP17_VMAX  	   (ADC_CH_TYPE_PMU | 0x9)
#define ADC_CH_PMU_DCVDD	       (ADC_CH_TYPE_PMU | 0xa)
#define ADC_CH_PMU_DVDD		       (ADC_CH_TYPE_PMU | 0xb)
#define ADC_CH_PMU_WVDD  	       (ADC_CH_TYPE_PMU | 0xc)
#define ADC_CH_PMU_VP17_VIN  	   (ADC_CH_TYPE_PMU | 0xd)
#define ADC_CH_PMU_DVD_PORB_11V    (ADC_CH_TYPE_PMU | 0xe)
#define ADC_CH_PMU_VIN_4 	       (ADC_CH_TYPE_PMU | 0xf) //1/4vpwr
#define ADC_CH_PMU_CS_OUT 	       (ADC_CH_TYPE_PMU | 0x10)
#define ADC_CH_PMU_AUVDD 	       (ADC_CH_TYPE_PMU | 0x11)
#define ADC_CH_PMU_PADC0           (ADC_CH_TYPE_PMU | (0x0<<8) | 0x12) //PADC0
#define ADC_CH_PMU_PADC1           (ADC_CH_TYPE_PMU | (0x1<<8) | 0x12) //PADC1
#define ADC_CH_PMU_PADC2           (ADC_CH_TYPE_PMU | (0x2<<8) | 0x12) //PADC2

#define ADC_CH_IO_PA5  	(ADC_CH_TYPE_IO | 0x0)
#define ADC_CH_IO_PA6   (ADC_CH_TYPE_IO | 0x1)
#define ADC_CH_IO_PA7   (ADC_CH_TYPE_IO | 0x2)
#define ADC_CH_IO_PA8   (ADC_CH_TYPE_IO | 0x3)
#define ADC_CH_IO_PA9   (ADC_CH_TYPE_IO | 0x4)
#define ADC_CH_IO_PA10  (ADC_CH_TYPE_IO | 0x5)
#define ADC_CH_IO_PA11  (ADC_CH_TYPE_IO | 0x6)

#define ADC_CH_IO_PB4   (ADC_CH_TYPE_IO | 0x9)
#define ADC_CH_IO_PB5   (ADC_CH_TYPE_IO | 0xa)
#define ADC_CH_IO_PB6   (ADC_CH_TYPE_IO | 0xb)

#define ADC_CH_IO_PP2   (ADC_CH_TYPE_IO | 0xd)
#define ADC_CH_IO_DP   	(ADC_CH_TYPE_IO | 0xe)
#define ADC_CH_IO_DM   	(ADC_CH_TYPE_IO | 0xf)

enum AD_CH {

    AD_CH_BT = ADC_CH_BT_,
    AD_CH_FM = ADC_CH_FM_,
    AD_CH_LRC24M_1 = ADC_CH_LRC24M_1_,
    AD_CH_VPP = ADC_CH_VPP_,
    AD_CH_STRC32K = ADC_CH_STRC32K_,
    AD_CH_SYSPLL = ADC_CH_SYSPLL_,
    AD_CH_XOSC = ADC_CH_XOSC_,
    AD_CH_WAT = ADC_CH_WAT_,

    AD_CH_AUDIO_MIC_LDO = ADC_CH_AUDIO_MIC_LDO,
    AD_CH_AUDIO_MIC_BIAS0,
    AD_CH_AUDIO_MIC_BIAS1,
    AD_CH_AUDIO_MIC_QTVDD0,
    AD_CH_AUDIO_MIC_QTVDD1,
    AD_CH_AUDIO_MIC_QTREF0,
    AD_CH_AUDIO_MIC_QTREF1,
    AD_CH_AUDIO_MIC_ADCVDD0,
    AD_CH_AUDIO_MIC_ADCVDD1,
    AD_CH_AUDIO_MIC_ADC0_BUF0_OUT,
    AD_CH_AUDIO_MIC_ADC0_BUF1_OUT,
    AD_CH_AUDIO_MIC_ADC1_BUF0_OUT,
    AD_CH_AUDIO_MIC_ADC1_BUF1_OUT,
    AD_CH_AUDIO_MIC_AIN_A0,
    AD_CH_AUDIO_MIC_AIN_B0,
    AD_CH_AUDIO_DACVCM,
    AD_CH_AUDIO_FIFOVDD,
    AD_CH_AUDIO_DACVDD,
    AD_CH_AUDIO_HPVDD,
    AD_CH_AUDIO_RDACFL,
    AD_CH_AUDIO_RDACFR,
    AD_CH_AUDIO_RDACRL,
    AD_CH_AUDIO_DACFL,
    AD_CH_AUDIO_DACFR,
    AD_CH_AUDIO_DACRL,
    AD_CH_AUDIO_AMUXFL,
    AD_CH_AUDIO_AMUXFR,
    AD_CH_AUDIO_AMUXRL,
    AD_CH_AUDIO_VBGVDD,
    AD_CH_AUDIO_VCMBUF,
    AD_CH_AUDIO_IRP10U,

    AD_CH_PMU_WBG04 = ADC_CH_PMU_WBG04,
    AD_CH_PMU_MBG08 = ADC_CH_PMU_MBG08,
    AD_CH_PMU_LVDBG = ADC_CH_PMU_LVDBG,
    AD_CH_PMU_MVBG08 = ADC_CH_PMU_MVBG,

    AD_CH_PMU_VREF_CHG = ADC_CH_PMU_VREF_CHG,
    AD_CH_PMU_PROGI,
    AD_CH_PMU_IREF_MBG,
    AD_CH_PMU_VTEMP,
    AD_CH_PMU_VPWR_4,
    AD_CH_PMU_VBAT_4,
    AD_CH_PMU_VBAT_2,
    AD_CH_PMU_IREF_WBG,
    AD_CH_PMU_VP17_VMAX,
    AD_CH_PMU_DCVDD,
    AD_CH_PMU_DVDD,
    AD_CH_PMU_WVDD,
    AD_CH_PMU_VP17_VIN,
    AD_CH_PMU_DVD_PORB_11V,
    AD_CH_PMU_VIN_4,
    AD_CH_PMU_CS_OUT,
    AD_CH_PMU_AUVDD,
    AD_CH_IO_PB1 = ADC_CH_PMU_PADC0,
    AD_CH_IO_PB0 = ADC_CH_PMU_PADC1,
    AD_CH_IO_PB3 = ADC_CH_PMU_PADC2,

    AD_CH_IO_PA5 = ADC_CH_IO_PA5,
    AD_CH_IO_PA6,
    AD_CH_IO_PA7,
    AD_CH_IO_PA8,
    AD_CH_IO_PA9,
    AD_CH_IO_PA10,
    AD_CH_IO_PA11,

    AD_CH_IO_PB4 = ADC_CH_IO_PB4,
    AD_CH_IO_PB5,
    AD_CH_IO_PB6,

    AD_CH_IO_PP2 = ADC_CH_IO_PP2,
    AD_CH_IO_DP,
    AD_CH_IO_DM,

    AD_CH_IOVDD = ADC_CH_TYPE_IO | 0xffff,
};


#define     ADC_VBG_CENTER        800
#define     ADC_VBG_TRIM_STEP     0
#define     ADC_VBG_DATA_WIDTH    0
#define     ADC_EXTERN_VOLTAGE_TRIM_EN  0

//防编译报错
extern const u8 gpadc_battery_mode;
extern const u32 gpadc_ch_power;
extern const u8 gpadc_ch_power_div;
extern const u8 gpadc_power_supply_mode;
#define AD_CH_PMU_VBG   AD_CH_PMU_MBG08
#define AD_CH_LDOREF    AD_CH_PMU_VBG
#define AD_CH_PMU_VPWR   AD_CH_PMU_VPWR_4
#define AD_CH_PMU_VBAT  gpadc_ch_power
#define AD_CH_PMU_VBAT_DIV  gpadc_ch_power_div


#define ADC_PMU_PADC_TEST_SEL(x)    P33_CON_SET(P3_PMU_ADC2, 0, 2, x)
#define ADC_PMU_CHANNEL_ADC(x)      P33_CON_SET(P3_PMU_ADC1, 0, 5, x)//PMU_TEST_S3-0
#define ADC_PMU_VBG_TEST_SEL(x)     P33_CON_SET(P3_PMU_ADC0, 4, 2, x)
#define ADC_PMU_VBG_TEST_EN(x)      P33_CON_SET(P3_PMU_ADC0, 3, 1, x)
#define ADC_PMU_VBG_BUFFER_EN(x)    P33_CON_SET(P3_PMU_ADC0, 2, 1, x)
#define ADC_PMU_DET_OE(x)           P33_CON_SET(P3_PMU_ADC0, 1, 1, x)
#define ADC_PMU_TOADC_EN(x)         P33_CON_SET(P3_PMU_ADC0, 0, 1, x)
#define ADC_PMU_CH_CLOSE()  {   ADC_PMU_DET_OE(0);\
                                ADC_PMU_TOADC_EN(0);\
                                ADC_PMU_VBG_TEST_EN(0);\
                            }


//ADC_CON寄存器差异部分
// #define GPADC_CON_RESERVED  24 //bit24~bit31
#define GPADC_CON_ADC_MUX_SEL   21
#define GPADC_CON_ADC_MUX_SEL_  3
#define GPADC_CON_ADC_ASEL      24
#define GPADC_CON_ADC_ASEL_     4
#define GPADC_CON_ADC_ISEL      16

#endif  /*GPADC_HW_H*/
