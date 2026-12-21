#ifndef __P33_SFR__
#define __P33_SFR__

#ifdef PMU_SYSTEM
#define P33_ACCESS(x) (*(volatile u32 *)(0xc000 + x*4))
#else
#define P33_ACCESS(x) (*(volatile u32 *)(0x7c20000 + 0xc000 + x*4))
#endif


//==============================================================================


//............. 0X0000 - 0X000F............         FOR RESET0
#define P3_RST_FLAG                   P33_ACCESS(0x000)
#define P3_RST_CON0                   P33_ACCESS(0x001)
#define P3_RST_CON1                   P33_ACCESS(0x002)
#define P3_RST_CON2                   P33_ACCESS(0x003)
#define P3_RST_CON3                   P33_ACCESS(0x004)
//#define P3_RST_CON4                   P33_ACCESS(0x005)
#define P3_RST_SRC0                   P33_ACCESS(0x006)
#define P3_RST_SRC1                   P33_ACCESS(0x007)

//............. 0X0010 - 0X001F............         FOR RESET1
#define P3_VLVD_CON0                  P33_ACCESS(0x010)
#define P3_VLVD_CON1                  P33_ACCESS(0x011)
#define P3_VLVD_FLT                   P33_ACCESS(0x012)
#define P3_PR_PWR                     P33_ACCESS(0x013)
#define P3_WDT_CON0                   P33_ACCESS(0x014)
#define P3_WDT_CON1                   P33_ACCESS(0x015)

#define P3_PINR_CON                   P33_ACCESS(0x018)
#define P3_PINR_CON1                  P33_ACCESS(0x019)
#define P3_PINR_SAFE                  P33_ACCESS(0x01a)
#define P3_PINR_SAFE1                 P33_ACCESS(0x01b)
#define P3_PINR_PND1                  P33_ACCESS(0x01c)

//............. 0X0020 - 0X002F............         FOR CLOCK0
#define P3_CLK_CON0                   P33_ACCESS(0x020)
#define P3_CLK_CON1                   P33_ACCESS(0x021)
//#define P3_CLK_CON2                   P33_ACCESS(0x022)
//#define P3_CLK_CON3                   P33_ACCESS(0x023)
#define P3_VLD_KEEP                   P33_ACCESS(0x024)

#define P3_LRC_CON0                   P33_ACCESS(0x025)
#define P3_LRC_CON1                   P33_ACCESS(0x026)
#define P3_STRC32K_CON0               P33_ACCESS(0x027)
#define P3_LRC24M_CON0                P33_ACCESS(0x028)
#define P3_LRC24M_CON1                P33_ACCESS(0x029)
#define P3_LRC24M_CON2                P33_ACCESS(0x02a)
#define P3_LRC24M_CON3                P33_ACCESS(0x02b)
#define P3_LRC24M_AUTO0               P33_ACCESS(0x02c)

#define P3_OSL_CON0                   P33_ACCESS(0x02d)
#define P3_OSL_CON1                   P33_ACCESS(0x02e)

//............. 0X0030 - 0X003F............         FOR CLOCK1
//#define P3_LCDC_CON0                  P33_ACCESS(0x030)
//#define P3_LCDC_CON1                  P33_ACCESS(0x031)
//#define P3_LCDC_CON2                  P33_ACCESS(0x032)
//#define P3_LCDC_CON3                  P33_ACCESS(0x033)
//#define P3_LCDC_CON4                  P33_ACCESS(0x034)
//#define P3_LCDC_CON5                  P33_ACCESS(0x035)
//#define P3_LCDC_CON6                  P33_ACCESS(0x036)
//#define P3_LCDC_CON7                  P33_ACCESS(0x037)
//#define P3_LCD_CHG_CON0               P33_ACCESS(0x038)
//#define P3_LCD_CHG_CON1               P33_ACCESS(0x039)
//#define P3_LCD_CHG_CON2               P33_ACCESS(0x03a)
#define P3_LRC24M_1_CON0                P33_ACCESS(0x030)
#define P3_LRC24M_1_CON1                P33_ACCESS(0x031)
#define P3_LRC24M_1_CON2                P33_ACCESS(0x032)
#define P3_LRC24M_1_CON3                P33_ACCESS(0x033)
#define P3_LRC24M_1_CON4                P33_ACCESS(0x034)
#define P3_LRC24M_1_CON5                P33_ACCESS(0x035)
#define P3_LRC24M_1_CON6                P33_ACCESS(0x036)
#define P3_LRC24M_1_AUTO0               P33_ACCESS(0x037)
#define P3_LRC24M_1_LDO_CON0            P33_ACCESS(0x038)

//............. 0X0040 - 0X004F............         FOR ANALOG FLOW
#define P3_ANA_FLOW0                  P33_ACCESS(0x040)
#define P3_ANA_FLOW1                  P33_ACCESS(0x041)
#define P3_ANA_FLOW2                  P33_ACCESS(0x042)
#define P3_ANA_FLOW3                  P33_ACCESS(0x043)
#define P3_ANA_FLOW4                  P33_ACCESS(0x044)
#define P3_ANA_FLOW5                  P33_ACCESS(0x045)

#define P3_ANA_KEEP0                  P33_ACCESS(0x048)
#define P3_ANA_KEEP1                  P33_ACCESS(0x049)
#define P3_ANA_KEEP2                  P33_ACCESS(0x04a)
#define P3_ANA_KEEP3                  P33_ACCESS(0x04b)
#define P3_ANA_KEEP4                  P33_ACCESS(0x04c)
#define P3_ANA_KEEP5                  P33_ACCESS(0x04d)

//............. 0X0050 - 0X005F............         FOR ANALOG CONTROL0
#define P3_VPWR_CON0                  P33_ACCESS(0x050)
#define P3_VPWR_CON1                  P33_ACCESS(0x051)
#define P3_PSW_CON0                   P33_ACCESS(0x052)
#define P3_PSW_CON1                   P33_ACCESS(0x053)
#define P3_PSW_CON2                   P33_ACCESS(0x054)
#define P3_PMU_ADC0                   P33_ACCESS(0x055)
#define P3_PMU_ADC1                   P33_ACCESS(0x056)
#define P3_PMU_ADC2                   P33_ACCESS(0x057)
#define P3_VBG_CON0                   P33_ACCESS(0x058)
#define P3_VBG_CON1                   P33_ACCESS(0x059)
#define P3_IOV_CON0                   P33_ACCESS(0x05a)
#define P3_IOV_CON1                   P33_ACCESS(0x05b)
#define P3_IOV_CON2                   P33_ACCESS(0x05c)
//#define P3_PAVD_CON0                  P33_ACCESS(0x05c)
#define P3_PVD_CON0                   P33_ACCESS(0x05d)
#define P3_WVD_CON0                   P33_ACCESS(0x05e)
#define P3_AUV_CON0                   P33_ACCESS(0x05f)

//............. 0X0060 - 0X006F............         FOR ANALOG CONTROL1
#define P3_DVD_CON0                   P33_ACCESS(0x060)
#define P3_DVD_CON1                   P33_ACCESS(0x061)
#define P3_DVD2_CON0                  P33_ACCESS(0x062)
#define P3_RVD_CON0                   P33_ACCESS(0x063)
//#define P3_RVD_CON1                   P33_ACCESS(0x063)
#define P3_RVD2_CON0                  P33_ACCESS(0x064)
#define P3_ANA_READ                   P33_ACCESS(0x065)
#define P3_OCP_CON0                   P33_ACCESS(0x066)
#define P3_DRPG_CON0                  P33_ACCESS(0x067)
#define P3_DRPG_CON1                  P33_ACCESS(0x068)
#define P3_SDPG_CON                   P33_ACCESS(0x069)
#define P3_VBAT_TYPE                  P33_ACCESS(0x06a)
#define P3_RTC_ADC0                   P33_ACCESS(0x06b)
#define P3_DCV_CON0                   P33_ACCESS(0x06c)
#define P3_DCV_CON1                   P33_ACCESS(0x06d)
#define P3_DCV_CON2                   P33_ACCESS(0x06e)
#define P3_SEN_CON0                   P33_ACCESS(0x06f)

//............. 0X0070 - 0X007F............         FOR ANALOG CONTROL2
#define P3_CHG_CON0                   P33_ACCESS(0x070)
#define P3_CHG_CON1                   P33_ACCESS(0x071)
#define P3_CHG_CON2                   P33_ACCESS(0x072)
#define P3_CHG_CON3                   P33_ACCESS(0x073)
#define P3_CHG_CON4                   P33_ACCESS(0x074)
#define P3_CHG_CON5                   P33_ACCESS(0x075)
#define P3_ANA_MFIX                   P33_ACCESS(0x076)
#define P3_MFIX_OPT                   P33_ACCESS(0x077)
#define P3_VPWR_BLOCK_CON0            P33_ACCESS(0x078)
#define P3_VQPS_CON                   P33_ACCESS(0x079)
#define P3_SPDIF_CON0                 P33_ACCESS(0x07a)

//............. 0X0080 - 0X008F............         FOR ANALOG CONTROL3
#define P3_LS_CON00                   P33_ACCESS(0x080)
#define P3_LS_CON01                   P33_ACCESS(0x081)
#define P3_LS_CON02                   P33_ACCESS(0x082)
#define P3_LS_CON03                   P33_ACCESS(0x083)
#define P3_LS_CON04                   P33_ACCESS(0x084)
#define P3_LS_CON05                   P33_ACCESS(0x085)
#define P3_LS_CON06                   P33_ACCESS(0x086)
#define P3_LS_CON07                   P33_ACCESS(0x087)
#define P3_LS_CON08                   P33_ACCESS(0x088)
#define P3_LS_CON09                   P33_ACCESS(0x089)
#define P3_LS_CON0A                   P33_ACCESS(0x08a)
#define P3_LS_CON0B                   P33_ACCESS(0x08b)
#define P3_LS_CON0C                   P33_ACCESS(0x08c)
#define P3_LS_CON0D                   P33_ACCESS(0x08d)
#define P3_LS_CON0E                   P33_ACCESS(0x08e)
#define P3_LS_CON0F                   P33_ACCESS(0x08f)

//............. 0X0090 - 0X009F............         FOR ANALOG CONTROL4
#define P3_LS_CON10                   P33_ACCESS(0x090)
#define P3_LS_CON11                   P33_ACCESS(0x091)
#define P3_LS_CON12                   P33_ACCESS(0x092)
#define P3_LS_CON13                   P33_ACCESS(0x093)
#define P3_LS_CON14                   P33_ACCESS(0x094)
#define P3_LS_CON15                   P33_ACCESS(0x095)
#define P3_LS_CON16                   P33_ACCESS(0x096)
#define P3_LS_CON17                   P33_ACCESS(0x097)
#define P3_LS_CON18                   P33_ACCESS(0x098)
#define P3_LS_CON19                   P33_ACCESS(0x099)
#define P3_LS_CON1A                   P33_ACCESS(0x09a)
#define P3_LS_CON1B                   P33_ACCESS(0x09b)
#define P3_LS_CON1C                   P33_ACCESS(0x09c)
#define P3_LS_CON1D                   P33_ACCESS(0x09d)
#define P3_LS_CON1E                   P33_ACCESS(0x09e)
#define P3_LS_CON1F                   P33_ACCESS(0x09f)

//............. 0X00A0 - 0X00AF............         FOR BUCK CIRCUIT0
//#define P3_BUCK1_CON0                 P33_ACCESS(0x0a0)
//#define P3_BUCK1_CON1                 P33_ACCESS(0x0a1)
//#define P3_BUCK1_CON2                 P33_ACCESS(0x0a2)
//#define P3_BUCK1_CON3                 P33_ACCESS(0x0a3)
//#define P3_BUCK1_CON4                 P33_ACCESS(0x0a4)
//#define P3_BUCK1_CON5                 P33_ACCESS(0x0a5)
//#define P3_BUCK1_CON6                 P33_ACCESS(0x0a6)
//#define P3_BUCK1_CON7                 P33_ACCESS(0x0a7)
#define P3_BUCK2_CON0                 P33_ACCESS(0x0a8)
#define P3_BUCK2_CON1                 P33_ACCESS(0x0a9)
#define P3_BUCK2_CON2                 P33_ACCESS(0x0aa)
#define P3_BUCK2_CON3                 P33_ACCESS(0x0ab)
#define P3_BUCK2_CON4                 P33_ACCESS(0x0ac)
#define P3_BUCK2_CON5                 P33_ACCESS(0x0ad)
#define P3_BUCK2_CON6                 P33_ACCESS(0x0ae)
#define P3_BUCK2_CON7                 P33_ACCESS(0x0af)

//............. 0X00B0 - 0X00BF............         FOR BUCK CIRCUIT1
//#define P3_BUCK3_CON0                 P33_ACCESS(0x0b0)
//#define P3_BUCK3_CON1                 P33_ACCESS(0x0b1)
//#define P3_BUCK3_CON2                 P33_ACCESS(0x0b2)
//#define P3_BUCK3_CON3                 P33_ACCESS(0x0b3)
//#define P3_BUCK3_CON4                 P33_ACCESS(0x0b4)
//#define P3_BUCK3_CON5                 P33_ACCESS(0x0b5)
//#define P3_BUCK3_CON6                 P33_ACCESS(0x0b6)
//#define P3_BUCK3_CON7                 P33_ACCESS(0x0b7)
//#define P3_SEG0_DAT0                  P33_ACCESS(0x0b0)
//#define P3_SEG0_DAT1                  P33_ACCESS(0x0b1)
//#define P3_SEG0_DAT2                  P33_ACCESS(0x0b2)
//#define P3_SEG0_DAT3                  P33_ACCESS(0x0b3)
//#define P3_SEG1_DAT0                  P33_ACCESS(0x0b4)
//#define P3_SEG1_DAT1                  P33_ACCESS(0x0b5)
//#define P3_SEG1_DAT2                  P33_ACCESS(0x0b6)
//#define P3_SEG1_DAT3                  P33_ACCESS(0x0b7)
//#define P3_SEG2_DAT0                  P33_ACCESS(0x0b8)
//#define P3_SEG2_DAT1                  P33_ACCESS(0x0b9)
//#define P3_SEG2_DAT2                  P33_ACCESS(0x0ba)
//#define P3_SEG2_DAT3                  P33_ACCESS(0x0bb)
//#define P3_SEG3_DAT0                  P33_ACCESS(0x0bc)
//#define P3_SEG3_DAT1                  P33_ACCESS(0x0bd)
//#define P3_SEG3_DAT2                  P33_ACCESS(0x0be)
//#define P3_SEG3_DAT3                  P33_ACCESS(0x0bf)

//............. 0X00C0 - 0X00CF............         FOR LOW PWR FLOW0
#define P3_IVS_RD                     P33_ACCESS(0x0c0)
#define P3_IVS_SET                    P33_ACCESS(0x0c1)
#define P3_IVS_CLR                    P33_ACCESS(0x0c2)
//#define P3_WKUP_DLY                   P33_ACCESS(0x0c3)
#define P3_PMU_CON0                   P33_ACCESS(0x0c4)
//#define P3_PMU_CON1                   P33_ACCESS(0x0c5)
//#define P3_PMU_CON2                   P33_ACCESS(0x0c6)
//#define P3_PMU_CON3                   P33_ACCESS(0x0c7)
//#define P3_PMU_CON4                   P33_ACCESS(0x0c8)
//#define P3_PMU_CON5                   P33_ACCESS(0x0c9)
#define P3_P11_CPU                    P33_ACCESS(0x0ca)
#define P3_LS_EN0                     P33_ACCESS(0x0cb)
#define P3_LS_EN1                     P33_ACCESS(0x0cc)
#define P3_LS_EN2                     P33_ACCESS(0x0cd)

//............. 0X00D0 - 0X00DF............         FOR LOW PWR FLOW1
#define P3_MLP_CTL0                   P33_ACCESS(0x0d0)
#define P3_MLP_CFG0                   P33_ACCESS(0x0d1)
#define P3_MLP_CFG1                   P33_ACCESS(0x0d2)
#define P3_MLP_CNT0                   P33_ACCESS(0x0d3)
#define P3_MLP_CNT1                   P33_ACCESS(0x0d4)

#define P3_PLP_CTL0                   P33_ACCESS(0x0d8)
#define P3_PLP_CFG0                   P33_ACCESS(0x0d9)
#define P3_PLP_CFG1                   P33_ACCESS(0x0da)
#define P3_PLP_CNT0                   P33_ACCESS(0x0db)
#define P3_PLP_CNT1                   P33_ACCESS(0x0dc)
#define P3_PLP_CNT2                   P33_ACCESS(0x0dd)

//............. 0X00E0 - 0X00EF............         FOR LOW PWR FLOW2
#define P3_WVDD_AUTO0                 P33_ACCESS(0x0e0)
#define P3_WVDD_AUTO1                 P33_ACCESS(0x0e1)
#define P3_PVDD_AUTO0                 P33_ACCESS(0x0e2)
#define P3_PVDD_AUTO1                 P33_ACCESS(0x0e3)

//#define P3_PORTC_PD00                 P33_ACCESS(0x0e8)
//#define P3_PORTC_PD01                 P33_ACCESS(0x0e9)
//#define P3_PORTC_PD10                 P33_ACCESS(0x0ea)
//#define P3_PORTC_PD11                 P33_ACCESS(0x0eb)
//#define P3_PORTD_PD00                 P33_ACCESS(0x0ec)
//#define P3_PORTD_PD01                 P33_ACCESS(0x0ed)
//#define P3_PORTD_PD10                 P33_ACCESS(0x0ee)
//#define P3_PORTD_PD11                 P33_ACCESS(0x0ef)

//............. 0X00F0 - 0X00FF............         FOR CTMU
//#define P3_LPUART_RXCON0              P33_ACCESS(0x0f0)
//#define P3_LPUART_CHKCON              P33_ACCESS(0x0f1)
//#define P3_LPUART_BAUD_L              P33_ACCESS(0x0f2)
//#define P3_LPUART_BAUD_H              P33_ACCESS(0x0f3)
//#define P3_LPUART_RXCTL0              P33_ACCESS(0x0f4)
//#define P3_LPUART_RXCTL1              P33_ACCESS(0x0f5)
//#define P3_LPUART_RXCTL2              P33_ACCESS(0x0f6)
//#define P3_LPUART_RXADDR0             P33_ACCESS(0x0f7)
//#define P3_LPUART_RXADDR1             P33_ACCESS(0x0f8)
//#define P3_LPUART_RXIDLE0             P33_ACCESS(0x0f9)
//#define P3_LPUART_FFCTL0              P33_ACCESS(0x0fa)
//#define P3_LPUART_FFCTL1              P33_ACCESS(0x0fb)
//#define P3_LPUART_FFCTL2              P33_ACCESS(0x0fc)
//#define P3_LPUART_FFCTL3              P33_ACCESS(0x0fd)
//#define P3_LPCTMU_RES00               P33_ACCESS(0x0f0)
//#define P3_LPCTMU_RES01               P33_ACCESS(0x0f1)
//#define P3_LPCTMU_RES02               P33_ACCESS(0x0f2)
//#define P3_LPCTMU_RES03               P33_ACCESS(0x0f3)
//#define P3_LPCTMU_RES04               P33_ACCESS(0x0f4)
//#define P3_LPCTMU_RES05               P33_ACCESS(0x0f5)
//#define P3_LPCTMU_RES06               P33_ACCESS(0x0f6)
//#define P3_LPCTMU_RES07               P33_ACCESS(0x0f7)
//#define P3_LPCTMU_RES08               P33_ACCESS(0x0f8)
//#define P3_LPCTMU_RES09               P33_ACCESS(0x0f9)
//#define P3_LPCTMU_RES0A               P33_ACCESS(0x0fa)
//#define P3_LPCTMU_RES0B               P33_ACCESS(0x0fb)
//#define P3_LPCTMU_RES0C               P33_ACCESS(0x0fc)
//#define P3_LPCTMU_RES0D               P33_ACCESS(0x0fd)
//#define P3_LPCTMU_RES0E               P33_ACCESS(0x0fe)
//#define P3_LPCTMU_RES0F               P33_ACCESS(0x0ff)
//#define P3_SEG4_DAT0                  P33_ACCESS(0x0f0)
//#define P3_SEG4_DAT1                  P33_ACCESS(0x0f1)
//#define P3_SEG4_DAT2                  P33_ACCESS(0x0f2)
//#define P3_SEG4_DAT3                  P33_ACCESS(0x0f3)
//#define P3_SEG5_DAT0                  P33_ACCESS(0x0f4)
//#define P3_SEG5_DAT1                  P33_ACCESS(0x0f5)
//#define P3_SEG5_DAT2                  P33_ACCESS(0x0f6)
//#define P3_SEG5_DAT3                  P33_ACCESS(0x0f7)
//#define P3_SEG_IO_EN0                 P33_ACCESS(0x0f8)
//#define P3_SEG_IO_EN1                 P33_ACCESS(0x0f9)
//#define P3_SEG_IO_EN2                 P33_ACCESS(0x0fa)
//#define P3_SEG_IO_EN3                 P33_ACCESS(0x0fb)

//............. 0X0100 - 0X010F............         FOR CTMU
//#define P3_LPUART_FFDATA0_L           P33_ACCESS(0x100)
//#define P3_LPUART_FFDATA0_H           P33_ACCESS(0x101)
//#define P3_LPUART_FFDATA1_L           P33_ACCESS(0x102)
//#define P3_LPUART_FFDATA1_H           P33_ACCESS(0x103)
//#define P3_LPUART_FFDATA2_L           P33_ACCESS(0x104)
//#define P3_LPUART_FFDATA2_H           P33_ACCESS(0x105)
//#define P3_LPUART_FFDATA3_L           P33_ACCESS(0x106)
//#define P3_LPUART_FFDATA3_H           P33_ACCESS(0x107)
//#define P3_LPUART_FFDATA4_L           P33_ACCESS(0x108)
//#define P3_LPUART_FFDATA4_H           P33_ACCESS(0x109)
//#define P3_LPUART_FFDATA5_L           P33_ACCESS(0x10a)
//#define P3_LPUART_FFDATA5_H           P33_ACCESS(0x10b)
//#define P3_LPUART_FFDATA6_L           P33_ACCESS(0x10c)
//#define P3_LPUART_FFDATA6_H           P33_ACCESS(0x10d)
//#define P3_LPUART_FFDATA7_L           P33_ACCESS(0x10e)
//#define P3_LPUART_FFDATA7_H           P33_ACCESS(0x10f)
//#define P3_LPCTMU_RES10               P33_ACCESS(0x100)
//#define P3_LPCTMU_RES11               P33_ACCESS(0x101)
//#define P3_LPCTMU_RES12               P33_ACCESS(0x102)
//#define P3_LPCTMU_RES13               P33_ACCESS(0x103)
//#define P3_LPCTMU_RES14               P33_ACCESS(0x104)
//#define P3_LPCTMU_RES15               P33_ACCESS(0x105)
//#define P3_LPCTMU_RES16               P33_ACCESS(0x106)
//#define P3_LPCTMU_RES17               P33_ACCESS(0x107)
//#define P3_LPCTMU_RES18               P33_ACCESS(0x108)
//#define P3_LPCTMU_RES19               P33_ACCESS(0x109)
//#define P3_LPCTMU_RES1A               P33_ACCESS(0x10a)
//#define P3_LPCTMU_RES1B               P33_ACCESS(0x10b)
//#define P3_LPCTMU_RES1C               P33_ACCESS(0x10c)
//#define P3_LPCTMU_RES1D               P33_ACCESS(0x10d)
//#define P3_LPCTMU_RES1E               P33_ACCESS(0x10e)
//#define P3_LPCTMU_RES1F               P33_ACCESS(0x10f)
#define P3_AIWKUP_FLT_EN              P33_ACCESS(0x100)
#define P3_AIWKUP_P_IE                P33_ACCESS(0x101)
#define P3_AIWKUP_N_IE                P33_ACCESS(0x102)
#define P3_AIWKUP_LEVEL               P33_ACCESS(0x103)
#define P3_AIWKUP_P_PND               P33_ACCESS(0x104)
#define P3_AIWKUP_N_PND               P33_ACCESS(0x105)
#define P3_AIWKUP_P_CPND              P33_ACCESS(0x106)
#define P3_AIWKUP_N_CPND              P33_ACCESS(0x107)
#define P3_AIWKUP_CLK_SEL0            P33_ACCESS(0x108)
#define P3_AIWKUP_CLK_SEL1            P33_ACCESS(0x109)
#define P3_AIWKUP_CLK_SEL2            P33_ACCESS(0x10a)
#define P3_AIWKUP_CLK_SEL3            P33_ACCESS(0x10b)
#define P3_AIWKUP_CLK_SEL4            P33_ACCESS(0x10c)
#define P3_AIWKUP_CLK_SEL5            P33_ACCESS(0x10d)
#define P3_AIWKUP_CLK_SEL6            P33_ACCESS(0x10e)
#define P3_AIWKUP_CLK_SEL7            P33_ACCESS(0x10f)

//............. 0X0110 - 0X011F............         FOR PORT WAKE UP
#define P3_WKUP_FLT_EN0               P33_ACCESS(0x110)
#define P3_WKUP_P_IE0                 P33_ACCESS(0x111)
#define P3_WKUP_N_IE0                 P33_ACCESS(0x112)
#define P3_WKUP_LEVEL0                P33_ACCESS(0x113)
#define P3_WKUP_P_CPND0               P33_ACCESS(0x114)
#define P3_WKUP_N_CPND0               P33_ACCESS(0x115)
#define P3_WKUP_P_PND0                P33_ACCESS(0x116)
#define P3_WKUP_N_PND0                P33_ACCESS(0x117)
#define P3_WKUP_FLT_EN1               P33_ACCESS(0x118)
#define P3_WKUP_P_IE1                 P33_ACCESS(0x119)
#define P3_WKUP_N_IE1                 P33_ACCESS(0x11a)
#define P3_WKUP_LEVEL1                P33_ACCESS(0x11b)
#define P3_WKUP_P_CPND1               P33_ACCESS(0x11c)
#define P3_WKUP_N_CPND1               P33_ACCESS(0x11d)
#define P3_WKUP_P_PND1                P33_ACCESS(0x11e)
#define P3_WKUP_N_PND1                P33_ACCESS(0x11f)

//............. 0X0120 - 0X012F............         FOR ANALOG WAKE UP
#define P3_AWKUP_FLT_EN               P33_ACCESS(0x120)
#define P3_AWKUP_P_IE                 P33_ACCESS(0x121)
#define P3_AWKUP_N_IE                 P33_ACCESS(0x122)
#define P3_AWKUP_LEVEL                P33_ACCESS(0x123)
#define P3_AWKUP_P_PND                P33_ACCESS(0x124)
#define P3_AWKUP_N_PND                P33_ACCESS(0x125)
#define P3_AWKUP_P_CPND               P33_ACCESS(0x126)
#define P3_AWKUP_N_CPND               P33_ACCESS(0x127)
#define P3_IWKUP_FLT_EN               P33_ACCESS(0x128)
#define P3_IWKUP_P_IE                 P33_ACCESS(0x129)
#define P3_IWKUP_N_IE                 P33_ACCESS(0x12a)
#define P3_IWKUP_LEVEL                P33_ACCESS(0x12b)
#define P3_IWKUP_P_PND                P33_ACCESS(0x12c)
#define P3_IWKUP_N_PND                P33_ACCESS(0x12d)
#define P3_IWKUP_P_CPND               P33_ACCESS(0x12e)
#define P3_IWKUP_N_CPND               P33_ACCESS(0x12f)

//............. 0X0130 - 0X013F............         FOR WAKE UP CFG0
#define P3_PCNT_FLT                   P33_ACCESS(0x130)
#define P3_PCNT_CON                   P33_ACCESS(0x131)
#define P3_PCNT_SET0                  P33_ACCESS(0x132)
#define P3_PCNT_SET1                  P33_ACCESS(0x133)
#define P3_PCNT_DAT0                  P33_ACCESS(0x134)
#define P3_PCNT_DAT1                  P33_ACCESS(0x135)
#define P3_WKUP_CLK_SEL               P33_ACCESS(0x136)
#define P3_AWKUP_CLK_SEL              P33_ACCESS(0x137)
#define P3_IWKUP_CLK_SEL0             P33_ACCESS(0x138)
#define P3_IWKUP_CLK_SEL1             P33_ACCESS(0x139)
#define P3_IWKUP_CLK_SEL2             P33_ACCESS(0x13a)
#define P3_IWKUP_CLK_SEL3             P33_ACCESS(0x13b)
#define P3_IWKUP_CLK_SEL4             P33_ACCESS(0x13c)
#define P3_IWKUP_CLK_SEL5             P33_ACCESS(0x13d)
#define P3_IWKUP_CLK_SEL6             P33_ACCESS(0x13e)
#define P3_IWKUP_CLK_SEL7             P33_ACCESS(0x13f)

//............. 0X0140 - 0X014F............         FOR WAKE UP CFG1
#define P3_WKUP_SRC0                  P33_ACCESS(0x140)
#define P3_WKUP_SRC1                  P33_ACCESS(0x141)
#define P3_WKUP_SRC2                  P33_ACCESS(0x142)

#define P3_VDET_CON0                  P33_ACCESS(0x144)
#define P3_VDET_CON1                  P33_ACCESS(0x145)
#define P3_VDET_CNT0                  P33_ACCESS(0x146)

#define P3_DBG_CON0                   P33_ACCESS(0x148)
#define P3_DBG_CON1                   P33_ACCESS(0x149)
#define P3_DBG_CON2                   P33_ACCESS(0x14a)
#define P3_FUNC_EN                    P33_ACCESS(0x14b)
#define P3_FUNC_CTL0                  P33_ACCESS(0x14c)
#define P3_FUNC_CTL1                  P33_ACCESS(0x14d)
#define P3_FUNC_CTL2                  P33_ACCESS(0x14e)

//............. 0X0150 - 0X015F............         FOR MEMORY CFG0
#define P3_MNV_PWR0                   P33_ACCESS(0x150)
#define P3_MNV_PWR1                   P33_ACCESS(0x151)
#define P3_MNV_PWR2                   P33_ACCESS(0x152)
#define P3_MNV_PWR3                   P33_ACCESS(0x153)
#define P3_MNV_PWR4                   P33_ACCESS(0x154)
#define P3_MNV_PWR5                   P33_ACCESS(0x155)
#define P3_MNV_PWR6                   P33_ACCESS(0x156)
#define P3_MNV_PWR7                   P33_ACCESS(0x157)
#define P3_MNV_PWR8                   P33_ACCESS(0x158)
#define P3_MNV_PWR9                   P33_ACCESS(0x159)
#define P3_MNV_PWRA                   P33_ACCESS(0x15a)
#define P3_MNV_PWRB                   P33_ACCESS(0x15b)
#define P3_MNV_PWRC                   P33_ACCESS(0x15c)
#define P3_MNV_PWRD                   P33_ACCESS(0x15d)
#define P3_MNV_PWRE                   P33_ACCESS(0x15e)
#define P3_MNV_PWRF                   P33_ACCESS(0x15f)

//............. 0X0160 - 0X016F............         FOR MEMORY CFG1
#define P3_MNV_CFG                    P33_ACCESS(0x160)
#define P3_PNV_CFG                    P33_ACCESS(0x161)
#define P3_MNV_SEL0                   P33_ACCESS(0x162)
#define P3_MNV_SEL1                   P33_ACCESS(0x163)
#define P3_MNV_SEL2                   P33_ACCESS(0x164)
#define P3_MNV_SEL3                   P33_ACCESS(0x165)
#define P3_PNV_SEL0                   P33_ACCESS(0x166)
#define P3_PNV_SEL1                   P33_ACCESS(0x167)

#define P3_PNV_PWR0                   P33_ACCESS(0x168)
#define P3_PNV_PWR1                   P33_ACCESS(0x169)
#define P3_PNV_PWR2                   P33_ACCESS(0x16a)
#define P3_PNV_PWR3                   P33_ACCESS(0x16b)
#define P3_PNV_PWR4                   P33_ACCESS(0x16c)
#define P3_PNV_PWR5                   P33_ACCESS(0x16d)
#define P3_PNV_PWR6                   P33_ACCESS(0x16e)
#define P3_PNV_PWR7                   P33_ACCESS(0x16f)

//............. 0X0170 - 0X017F............         FOR MEMORY CFG2
#define P3_EFUSE_CON0                 P33_ACCESS(0x170)
#define P3_EFUSE_CON1                 P33_ACCESS(0x171)
#define P3_EFUSE_CON2                 P33_ACCESS(0x172)
#define P3_EFUSE_CON3                 P33_ACCESS(0x173)
#define P3_EFUSE_RDAT                 P33_ACCESS(0x174)
#define P3_EFUSE_PU_DAT0              P33_ACCESS(0x175)
#define P3_EFUSE_PU_DAT1              P33_ACCESS(0x176)
#define P3_EFUSE_PU_DAT2              P33_ACCESS(0x177)
#define P3_EFUSE_PU_DAT3              P33_ACCESS(0x178)
#define P3_EFUSE_ANA0                 P33_ACCESS(0x179)

//............. 0X0180 - 0X018F............         FOR SOFT FLAG
#define P3_SFLAG0                     P33_ACCESS(0x180)
#define P3_SFLAG1                     P33_ACCESS(0x181)
#define P3_SFLAG2                     P33_ACCESS(0x182)
#define P3_SFLAG3                     P33_ACCESS(0x183)
#define P3_SFLAG4                     P33_ACCESS(0x184)
#define P3_SFLAG5                     P33_ACCESS(0x185)
#define P3_SFLAG6                     P33_ACCESS(0x186)
#define P3_SFLAG7                     P33_ACCESS(0x187)
#define P3_SFLAG8                     P33_ACCESS(0x188)
#define P3_SFLAG9                     P33_ACCESS(0x189)
#define P3_SFLAGA                     P33_ACCESS(0x18a)
#define P3_SFLAGB                     P33_ACCESS(0x18b)
#define P3_SFLAGC                     P33_ACCESS(0x18c)
#define P3_SFLAGD                     P33_ACCESS(0x18d)
#define P3_SFLAGE                     P33_ACCESS(0x18e)
#define P3_SFLAGF                     P33_ACCESS(0x18f)

//............. 0X0190 - 0X019F............         FOR PORT INPUT SELECT
#define P3_PORT_SEL0                  P33_ACCESS(0x190)
#define P3_PORT_SEL1                  P33_ACCESS(0x191)
#define P3_PORT_SEL2                  P33_ACCESS(0x192)
#define P3_PORT_SEL3                  P33_ACCESS(0x193)
#define P3_PORT_SEL4                  P33_ACCESS(0x194)
#define P3_PORT_SEL5                  P33_ACCESS(0x195)
#define P3_PORT_SEL6                  P33_ACCESS(0x196)
#define P3_PORT_SEL7                  P33_ACCESS(0x197)
#define P3_PORT_SEL8                  P33_ACCESS(0x198)
#define P3_PORT_SEL9                  P33_ACCESS(0x199)
#define P3_PORT_SEL10                 P33_ACCESS(0x19a)
#define P3_PORT_SEL11                 P33_ACCESS(0x19b)
#define P3_PORT_SEL12                 P33_ACCESS(0x19c)
#define P3_PORT_SEL13                 P33_ACCESS(0x19d)
#define P3_PORT_SEL14                 P33_ACCESS(0x19e)
#define P3_PORT_SEL15                 P33_ACCESS(0x19f)

//............. 0X01A0 - 0X01AF............         FOR ANALOG CFG
#define P3_LRC48M_CON0                P33_ACCESS(0x1a0)
#define P3_XOSC_CON0                  P33_ACCESS(0x1a1)
#define P3_BTLDO_CON0                 P33_ACCESS(0x1a2)
#define P3_BTLDO_CON1                 P33_ACCESS(0x1a3)
#define P3_BTLDO_CON2                 P33_ACCESS(0x1a4)
#define P3_BTLDO_CON3                 P33_ACCESS(0x1a5)
#define P3_BTLDO_CON4                 P33_ACCESS(0x1a6)
#define P3_FMLDO_CON0                 P33_ACCESS(0x1a7)
#define P3_BTSEL_CON0                 P33_ACCESS(0x1a8)
#define P3_CTMSEL_CON0                P33_ACCESS(0x1a9)

#define P3_NFC_CON0                   P33_ACCESS(0x1ac)
#define P3_NFC_CON1                   P33_ACCESS(0x1ad)
#define P3_NFC_CON2                   P33_ACCESS(0x1ae)
#define P3_NFC_CON3                   P33_ACCESS(0x1af)

//............. 0X01B0 - 0X01BF............         FOR P33 LP TIMER CFG0
#define P3_LP_RSC00                   P33_ACCESS(0x1b0)
#define P3_LP_RSC01                   P33_ACCESS(0x1b1)
#define P3_LP_RSC02                   P33_ACCESS(0x1b2)
#define P3_LP_RSC03                   P33_ACCESS(0x1b3)
#define P3_LP_RSC04                   P33_ACCESS(0x1b4)
#define P3_LP_RSC05                   P33_ACCESS(0x1b5)
#define P3_LP_PRD00                   P33_ACCESS(0x1b6)
#define P3_LP_PRD01                   P33_ACCESS(0x1b7)
#define P3_LP_PRD02                   P33_ACCESS(0x1b8)
#define P3_LP_PRD03                   P33_ACCESS(0x1b9)
#define P3_LP_PRD04                   P33_ACCESS(0x1ba)
#define P3_LP_PRD05                   P33_ACCESS(0x1bb)
#define P3_LP_TMR0_CLK                P33_ACCESS(0x1bc)
#define P3_LP_TMR0_CON                P33_ACCESS(0x1bd)
#define P3_LP_TMR0_CFG                P33_ACCESS(0x1be)

//............. 0X01C0 - 0X01CF............         FOR P33 LP TIMER CFG1
#define P3_LP_RSC10                   P33_ACCESS(0x1c0)
#define P3_LP_RSC11                   P33_ACCESS(0x1c1)
#define P3_LP_RSC12                   P33_ACCESS(0x1c2)
#define P3_LP_RSC13                   P33_ACCESS(0x1c3)
#define P3_LP_RSC14                   P33_ACCESS(0x1c4)
#define P3_LP_RSC15                   P33_ACCESS(0x1c5)
#define P3_LP_PRD10                   P33_ACCESS(0x1c6)
#define P3_LP_PRD11                   P33_ACCESS(0x1c7)
#define P3_LP_PRD12                   P33_ACCESS(0x1c8)
#define P3_LP_PRD13                   P33_ACCESS(0x1c9)
#define P3_LP_PRD14                   P33_ACCESS(0x1ca)
#define P3_LP_PRD15                   P33_ACCESS(0x1cb)
#define P3_LP_TMR1_CLK                P33_ACCESS(0x1cc)
#define P3_LP_TMR1_CON                P33_ACCESS(0x1cd)
#define P3_LP_TMR1_CFG                P33_ACCESS(0x1ce)

//............. 0X01D0 - 0X01DF............         FOR P33 LP TIMER CFG2
#define P3_LP_CNT0                    P33_ACCESS(0x1d0)
#define P3_LP_CNT1                    P33_ACCESS(0x1d1)
#define P3_LP_CNT2                    P33_ACCESS(0x1d2)
#define P3_LP_CNT3                    P33_ACCESS(0x1d3)
#define P3_LP_CNT4                    P33_ACCESS(0x1d4)
#define P3_LP_CNT5                    P33_ACCESS(0x1d5)
#define P3_LP_CNTRD0                  P33_ACCESS(0x1d6)

//#define P3_RES_LIMH0                  P33_ACCESS(0x1d8)
//#define P3_RES_LIMH1                  P33_ACCESS(0x1d9)
//#define P3_RES_LIML0                  P33_ACCESS(0x1da)
//#define P3_RES_LIML1                  P33_ACCESS(0x1db)

//............. 0X01E0 - 0X01EF............         FOR LPCTMU
//  #define P3_LPCTMU_CON0                P33_ACCESS(0x1e0)
//  #define P3_LPCTMU_CON1                P33_ACCESS(0x1e1)
//  #define P3_LPCTMU_CON2                P33_ACCESS(0x1e2)
//  #define P3_LPCTMU_CON3                P33_ACCESS(0x1e3)
//  #define P3_LPCTMU_CON4                P33_ACCESS(0x1e4)
//  #define P3_LPCTMU_CON5                P33_ACCESS(0x1e5)
//  #define P3_LPCTMU_CON6                P33_ACCESS(0x1e6)
//  #define P3_LPCTMU_CON7                P33_ACCESS(0x1e7)
//  #define P3_LPCTMU_CON8                P33_ACCESS(0x1e8)
//  #define P3_LPCTMU_CON9                P33_ACCESS(0x1e9)
//  #define P3_LPCTMU_CONA                P33_ACCESS(0x1ea)
//  #define P3_LPCTMU_CONB                P33_ACCESS(0x1eb)
//  #define P3_LPCTMU_RES_POS             P33_ACCESS(0x1ec)
//  #define P3_LPCTMU_L2_RES_POS          P33_ACCESS(0x1ed)

#define P3_LP_RSC20                   P33_ACCESS(0x1e0)
#define P3_LP_RSC21                   P33_ACCESS(0x1e1)
#define P3_LP_RSC22                   P33_ACCESS(0x1e2)
#define P3_LP_RSC23                   P33_ACCESS(0x1e3)
#define P3_LP_RSC24                   P33_ACCESS(0x1e4)
#define P3_LP_RSC25                   P33_ACCESS(0x1e5)
#define P3_LP_PRD20                   P33_ACCESS(0x1e6)
#define P3_LP_PRD21                   P33_ACCESS(0x1e7)
#define P3_LP_PRD22                   P33_ACCESS(0x1e8)
#define P3_LP_PRD23                   P33_ACCESS(0x1e9)
#define P3_LP_PRD24                   P33_ACCESS(0x1ea)
#define P3_LP_PRD25                   P33_ACCESS(0x1eb)
#define P3_LP_TMR2_CLK                P33_ACCESS(0x1ec)
#define P3_LP_TMR2_CON                P33_ACCESS(0x1ed)
#define P3_LP_TMR2_CFG                P33_ACCESS(0x1ee)
#define P3_KEY_CON0                   P33_ACCESS(0x1ef)

//............. 0X01F0 - 0X01FF............         FOR RESERVED
#define P3_KEY0                       P33_ACCESS(0x1f0)
#define P3_KEY1                       P33_ACCESS(0x1f1)
#define P3_KEY2                       P33_ACCESS(0x1f2)
#define P3_KEY3                       P33_ACCESS(0x1f3)
#define P3_KEY4                       P33_ACCESS(0x1f4)
#define P3_KEY5                       P33_ACCESS(0x1f5)
#define P3_KEY6                       P33_ACCESS(0x1f6)
#define P3_KEY7                       P33_ACCESS(0x1f7)
#define P3_KEY8                       P33_ACCESS(0x1f8)
#define P3_KEY9                       P33_ACCESS(0x1f9)
#define P3_KEYA                       P33_ACCESS(0x1fa)
#define P3_KEYB                       P33_ACCESS(0x1fb)
#define P3_KEYC                       P33_ACCESS(0x1fc)
#define P3_KEYD                       P33_ACCESS(0x1fd)
#define P3_KEYE                       P33_ACCESS(0x1fe)
#define P3_KEYF                       P33_ACCESS(0x1ff)

//======================================================
//SFR RENAME
//======================================================
//............. LSE SFR ............
#define P3_LS_IO_USR                  P3_LS_CON00
#define P3_LS_IO_ROM                  P3_LS_CON01
#define P3_LS_IO_PINR                 P3_LS_CON02
#define P3_LS_IO_USR_P3V              P3_LS_CON03
#define P3_LS_IO_ROM_P3V              P3_LS_CON04
#define P3_LS_USB                     P3_LS_CON05
#define P3_LS_PLL                     P3_LS_CON06
#define P3_LS_XOSC                    P3_LS_CON07
#define P3_LS_WAT                     P3_LS_CON08
#define P3_LS_ADC                     P3_LS_CON09
#define P3_LS_AUDIO                   P3_LS_CON0A
#define P3_LS_LRC48M                  P3_LS_CON0B
#define P3_LS_BTLDO                   P3_LS_CON0C
#define P3_LS_BTADC                   P3_LS_CON0D
#define P3_LS_BTPA                    P3_LS_CON0E
#define P3_LS_FM                      P3_LS_CON0F
//............. LPCTMU SFR ............
//#define P3_LPCTMU_CON                 P3_LPCTMU_CON0
//#define P3_LPCTMU_PPRD                P3_LPCTMU_CON3
//#define P3_LPCTMU_DPRD0               P3_LPCTMU_CON4
//#define P3_LPCTMU_DPRD1               P3_LPCTMU_CON5
//#define P3_LPCTMU_WCON                P3_LPCTMU_CON7
//#define P3_LPCTMU_PND                 P3_LPCTMU_CON8
//#define P3_LPCTMU_WKUP                P3_LPCTMU_CON9
//
//#define P3_LPCTMU_RES0L               P3_LPCTMU_RES00
//#define P3_LPCTMU_RES0H               P3_LPCTMU_RES01
//#define P3_LPCTMU_RES1L               P3_LPCTMU_RES02
//#define P3_LPCTMU_RES1H               P3_LPCTMU_RES03
//#define P3_LPCTMU_RES2L               P3_LPCTMU_RES04
//#define P3_LPCTMU_RES2H               P3_LPCTMU_RES05
//#define P3_LPCTMU_RES3L               P3_LPCTMU_RES06
//#define P3_LPCTMU_RES3H               P3_LPCTMU_RES07
//#define P3_LPCTMU_RES4L               P3_LPCTMU_RES08
//#define P3_LPCTMU_RES4H               P3_LPCTMU_RES09
//
//#define P3_LPCTMU_L2_RES0L            P3_LPCTMU_RES0A
//#define P3_LPCTMU_L2_RES0H            P3_LPCTMU_RES0B
//#define P3_LPCTMU_L2_RES1L            P3_LPCTMU_RES0C
//#define P3_LPCTMU_L2_RES1H            P3_LPCTMU_RES0D
//#define P3_LPCTMU_L2_RES2L            P3_LPCTMU_RES0E
//#define P3_LPCTMU_L2_RES2H            P3_LPCTMU_RES0F
//#define P3_LPCTMU_L2_RES3L            P3_LPCTMU_RES10
//#define P3_LPCTMU_L2_RES3H            P3_LPCTMU_RES11
//#define P3_LPCTMU_L2_RES4L            P3_LPCTMU_RES12
//#define P3_LPCTMU_L2_RES4H            P3_LPCTMU_RES13
//
//#define P3_LPCTMU_ANA0                P3_LPCTMU_CON6
//#define P3_LPCTMU_ANA1                P3_LPCTMU_CON1
//#define P3_LPCTMU_ANA2                P3_LPCTMU_CON2




#endif


