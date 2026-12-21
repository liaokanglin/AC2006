
#ifndef __BR67__
#define __BR67__

//===============================================================================//
//
//      sfr define
//
//===============================================================================//

#define hs_base            0x7ce0000
#define ls_base            0x7cd0000
#define as_base            0x7c10000
#define wl_base            0x7c00000

#define __RW               volatile       // read write
#define __RO               volatile const // only read
#define __WO               volatile       // only write

#define __u8               unsigned int   // u8  to u32 special for struct
#define __u16              unsigned int   // u16 to u32 special for struct
#define __u32              unsigned int

#define __s8(x)            char(x); char(reserved_1_##x); char(reserved_2_##x); char(reserved_3_##x)
#define __s16(x)           short(x); short(reserved_1_##x)
#define __s32(x)           int(x)

#define map_adr(grp, adr)     ((64 * grp + adr) * 4)  // grp(0x0-0xff), adr(0x0-0x3f)
#define hs_map_adr(grp, adr)  (hs_base + map_adr(grp, adr))
#define ls_map_adr(grp, adr)  (ls_base + map_adr(grp, adr))
#define as_map_adr(grp, adr)  (as_base + map_adr(grp, adr))

//===============================================================================//
//
//      typedef header file include
//
//===============================================================================//
#include "br67_periph.h"

//===============================================================================//
//
//      high speed sfr address define
//
//===============================================================================//
//.... 0x0000 - 0x00ff .... hemu
#define JL_HEMU         ((JL_HEMU_TypeDef       *)(hs_map_adr(0x00, 0x00)))
//.... 0x0100 - 0x01ff .... hmbist
#define JL_HS_MEMCFG    ((JL_COM_MEMCFG_TypeDef *)(hs_map_adr(0x01, 0x00)))
//.... 0x0200 - 0x02ff .... hsbrst and clkclk
#define JL_HSBRST       ((JL_HSBRST_TypeDef     *)(hs_map_adr(0x02, 0x00)))
#define JL_HSBCLK       ((JL_HSBCLK_TypeDef     *)(hs_map_adr(0x02, 0x01)))
//.... 0x0300 - 0x03ff .... mode
#define JL_MODE         ((JL_MODE_TypeDef       *)(hs_map_adr(0x03, 0x00)))
//.... 0x0400 - 0x04ff .... jibc
typedef struct {
    __RW __u8  ID;
    __RW __u8  STATUS;
    __RW __u8  PASS;
    __RW __u8  TERMINAL;
    __WO __u32 EN ;
    __WO __u32 RADR ;
    __WO __u32 RDAT ;
    __WO __u32 WADR ;
    __WO __u32 WDAT ;
    __WO __u32 INIT ;
} JL_JIBC_TypeDef;
#define JL_JIBC         ((JL_JIBC_TypeDef       *)(hs_map_adr(0x04, 0x00)))
#define JL_SFC          ((JL_SFC_TypeDef        *)(hs_map_adr(0x05, 0x00)))
#define JL_SFCDEC       ((JL_SFCDEC_TypeDef     *)(hs_map_adr(0x05, 0x07)))
#define JL_BOOTMMU      ((JL_BOOTMMU_TypeDef    *)(hs_map_adr(0x05, 0x0e)))

#define JL_SPI0         ((JL_SPI_TypeDef        *)(hs_map_adr(0x06, 0x00)))
#define JL_GPCRC        ((JL_GPCRC_TypeDef      *)(hs_map_adr(0x07, 0x00)))
#define JL_SRC          ((JL_SRC_TypeDef        *)(hs_map_adr(0x08, 0x00)))
#define JL_AES          ((JL_AES_TypeDef        *)(hs_map_adr(0x09, 0x00)))
#define JL_FEC          ((JL_FEC_TypeDef        *)(hs_map_adr(0x0a, 0x00)))
//#define JL_DCP          ((JL_DCP_TypeDef        *)(hs_map_adr(0x0b, 0x00)))
#define JL_EQ           ((JL_EQ_TypeDef         *)(hs_map_adr(0x0c, 0x00)))
#define JL_MTAP         ((JL_MTAP_TypeDef       *)(hs_map_adr(0x0d, 0x00)))
#define JL_WLA          ((JL_WLA_TypeDef        *)(hs_map_adr(0x0e, 0x00)))
#define JL_LRC48M_CNT      ((JL_LRC48M_CNT_TypeDef    *)(hs_map_adr(0x0e, 0x43)))
#define JL_TPM          ((JL_TPM_TypeDef        *)(hs_map_adr(0x0e, 0x50)))
//#define JL_TPM          ((JL_TPM_TypeDef        *)(hs_map_adr(0x0f, 0x10)))
#define JL_FIR          ((JL_FIR_TypeDef        *)(hs_map_adr(0x10, 0x00)))
#define JL_SOARCFG      ((JL_SOARCFG_TypeDef    *)(hs_map_adr(0x11, 0x00)))
//#define for sfc_iomc    ((                      *)(hs_map_adr(0x11, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x12, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x13, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x14, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x15, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x16, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x17, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x18, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x18, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x19, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x1a, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x1b, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x1c, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x1d, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x1e, 0x00)))
//#define for hsbprp ???  ((                      *)(hs_map_adr(0x1f, 0x00)))
//#define for VDOCOM      ((                      *)(hs_map_adr(0x20, 0x00)))
//#define for JPG         ((                      *)(hs_map_adr(0x21, 0x00)))
//===============================================================================/
//
//      low speed sfr address define
//
//===============================================================================//
#define JL_LEMU         ((JL_LEMU_TypeDef       *)(ls_map_adr(0x00, 0x00)))
#define JL_PMU          ((JL_PMU_TypeDef        *)(ls_map_adr(0x01, 0x00)))
#define JL_LSBRST       ((JL_LSBRST_TypeDef     *)(ls_map_adr(0x02, 0x00)))
#define JL_LSBCLK       ((JL_LSBCLK_TypeDef     *)(ls_map_adr(0x02, 0x01)))
#define JL_XOSC         ((JL_XOSC_TypeDef       *)(ls_map_adr(0x02, 0x18)))
//#define JL_DPLL         ((JL_DPLL_TypeDef       *)(ls_map_adr(0x02, 0x18)))
#define JL_LRC48M          ((JL_LRC48M_TypeDef        *)(ls_map_adr(0x02, 0x20)))

//#define for efuse       ((                      *)(ls_map_adr(0x03, 0x00)))
#define JL_WWDG         ((JL_WWDG_TypeDef       *)(ls_map_adr(0x04, 0x00)))
#define JL_RAND         ((JL_RAND_TypeDef       *)(ls_map_adr(0x05, 0x00)))

#define JL_UDMA         ((JL_UDMA_TypeDef       *)(ls_map_adr(0x06, 0x00)))

#define JL_TIMER0       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*0)))
#define JL_TIMER1       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*1)))
#define JL_TIMER2       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*2)))
#define JL_TIMER3       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*3)))
#define JL_TIMER4       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*4)))
#define JL_TIMER5       ((JL_GPTIMER_TypeDef    *)(ls_map_adr(0x08, 5*5)))

#define JL_GPCNT0       ((JL_GPCNT_TypeDef      *)(ls_map_adr(0x09, 0x00)))
#define JL_GPCNT1       ((JL_GPCNT_TypeDef      *)(ls_map_adr(0x09, 0x02)))
#define JL_GPCNT2       ((JL_GPCNT_TypeDef      *)(ls_map_adr(0x09, 0x04)))

#define JL_PCNT         ((JL_PCNT_TypeDef       *)(ls_map_adr(0x0a, 0x00)))
#define JL_ADC          ((JL_ADC_TypeDef        *)(ls_map_adr(0x0b, 0x00)))
#define JL_SYSPLL       ((JL_SYSPLL_TypeDef     *)(ls_map_adr(0x0c, 0x00)))
#define JL_WAKEUP       ((JL_WAKEUP_TypeDef     *)(ls_map_adr(0x0d, 0x00)))
#define JL_LS_MEMCFG    ((JL_COM_MEMCFG_TypeDef *)(ls_map_adr(0x0e, 0x00)))
#define JL_WL_UART      ((JL_UART_TypeDef       *)(ls_map_adr(0x0f, 0x00)))
#define JL_IIC0         ((JL_IIC_TypeDef        *)(ls_map_adr(0x10, 0x00)))
#define JL_SPI1         ((JL_SPI_TypeDef        *)(ls_map_adr(0x11, 0x00)))
#define JL_SPI2         ((JL_SPI_TypeDef        *)(ls_map_adr(0x12, 0x00)))
#define JL_UART0        ((JL_UART_TypeDef       *)(ls_map_adr(0x13, 0x00)))
#define JL_UART1        ((JL_UART_TypeDef       *)(ls_map_adr(0x14, 0x00)))
#define JL_UART2        ((JL_UART_TypeDef       *)(ls_map_adr(0x15, 0x00)))
#define JL_TCRM         ((JL_TCRM_TypeDef       *)(ls_map_adr(0x16, 0x00)))
#define JL_ADV_TIMER0   ((JL_ADV_TIMER_TypeDef  *)(ls_map_adr(0x17, 0x00)))
#define JL_PLED         ((JL_PLED_TypeDef       *)(ls_map_adr(0x18, 0x00)))
//#define JL_LEDCK        ((JL_LEDCK_TypeDef      *)(ls_map_adr(0x19, 0x00)))
//#define JL_LEDC0        ((JL_LEDC_TypeDef       *)(ls_map_adr(0x19, 0x01)))
//#define JL_LEDC1        ((JL_LEDC_TypeDef       *)(ls_map_adr(0x19, 0x09)))

#define JL_SD0         ((JL_SD_TypeDef        *)(ls_map_adr(0x1a, 0x00)))
#define JL_QDEC0        ((JL_QDEC_TypeDef       *)(ls_map_adr(0x1b, 0x00)))
#define JL_FM           ((JL_FM_TypeDef         *)(ls_map_adr(0x1c, 0x00)))
#define JL_SPDIF        ((JL_SPDIF_TypeDef      *)(ls_map_adr(0x1d, 0x00)))
//#define JL_NFC          ((JL_NFC_TypeDef        *)(ls_map_adr(0x1e, 0x00)))
#define JL_USB_SIE      ((JL_USB_SIE_TypeDef    *)(ls_map_adr(0x20, 0x00)))
#define JL_USB_EP0      ((JL_USB_EP0_TypeDef    *)(ls_map_adr(0x20, 0x10)))
#define JL_USB_EP1      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x21, 0x10)))
#define JL_USB_EP2      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x22, 0x10)))
#define JL_USB_EP3      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x23, 0x10)))
#define JL_USB_EP4      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x24, 0x10)))
#define JL_USB_EP5      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x25, 0x10)))
#define JL_USB_EP6      ((JL_USB_EP_TypeDef     *)(ls_map_adr(0x26, 0x10)))
//#define JL_USB_VHUB_F1_EP0 ((JL_USB_EP0_TypeDef *)(ls_map_adr(0x21, 0x30)))
//#define JL_USB_VHUB_F2_EP0 ((JL_USB_EP0_TypeDef *)(ls_map_adr(0x22, 0x30)))
//#define JL_USB_VHUB_ALTSIE ((JL_USB_SIE_TypeDef *)(ls_map_adr(0x21, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x27, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x28, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x29, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x2a, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x2b, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x2c, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x2d, 0x00)))
//#define for crossbar    (( !!! don't use !!!     )(ls_map_adr(0x2e, 0x00)))
#define JL_IOMC         ((JL_IOMC_TypeDef       *)(ls_map_adr(0x2f, 0x00)))
#define JL_PORTA        ((JL_PORT_TypeDef       *)(ls_map_adr(0x30, 0x00)))
#define JL_PORTB        ((JL_PORT_TypeDef       *)(ls_map_adr(0x31, 0x00)))
// #define JL_PORTC        ((JL_PORT_TypeDef       *)(ls_map_adr(0x32, 0x00)))
//#define JL_PORTD        ((JL_PORT_TypeDef       *)(ls_map_adr(0x33, 0x00)))
//#define JL_PORTE        ((JL_PORT_TypeDef       *)(ls_map_adr(0x34, 0x00)))
#define JL_PORTF        ((JL_PORT_TypeDef       *)(ls_map_adr(0x35, 0x00)))
//#define for portg       ((                      *)(ls_map_adr(0x36, 0x00)))
//#define for porth       ((                      *)(ls_map_adr(0x37, 0x00)))
//#define for port?       ((                      *)(ls_map_adr(0x38, 0x00)))
//#define for port?       ((                      *)(ls_map_adr(0x39, 0x00)))
//#define for port?       ((                      *)(ls_map_adr(0x3a, 0x00)))
//#define for port?       ((                      *)(ls_map_adr(0x3b, 0x00)))
//#define JL_PORTR        ((JL_PORT_TypeDef       *)(ls_map_adr(0x3c, 0x00)))
#define JL_PORTP        ((JL_PORT_TypeDef       *)(ls_map_adr(0x3d, 0x00)))
#define JL_PORTUSB      ((JL_PORT_TypeDef       *)(ls_map_adr(0x3e, 0x00)))
#define JL_USB          ((JL_USB_TypeDef        *)(ls_map_adr(0x3f, 0x00)))

#define JL_UART1_DT     ((JL_UART_DT_TypeDef    *)(ls_map_adr(0x40, 0x00)))

//===============================================================================//
//
//  ass sfr address define
//
//===============================================================================//
#define JL_ASS_MEMCFG   ((JL_COM_MEMCFG_TypeDef *)(as_map_adr(0x00, 0x00)))
#define JL_AUD          ((JL_AUD_TypeDef        *)(as_map_adr(0x01, 0x00)))
#define JL_AUDDAC       ((JL_AUDDAC_TypeDef     *)(as_map_adr(0x02, 0x00)))
#define JL_AUDADC       ((JL_AUDADC_TypeDef     *)(as_map_adr(0x03, 0x00)))
//#define JL_AD2DA                                .... 0x0400 - 0x04ff ....
//#define JL_ANC                                  .... 0x0500 - 0x05ff ....
#define JL_ALNK0        ((JL_ALNK_TypeDef       *)(as_map_adr(0x06, 0x00)))
//#define JL_???                                  .... 0x0700 - 0x07ff ....
#define JL_PLNK         ((JL_PLNK_TypeDef       *)(as_map_adr(0x08, 0x00)))
//#define JL_ANC_CORE                             .... 0x0900 - 0x09ff ....
#define JL_ADDA         ((JL_ADDA_TypeDef       *)(as_map_adr(0x10, 0x00)))
//#define JL_APA                                  .... 0x1100 - 0x11ff ....
//#define JL_HADC                                 .... 0x1200 - 0x12ff ....

#define JL_SBC          ((JL_SBC_TypeDef        *)(as_map_adr(0x20, 0x00)))
#define JL_SBCRAM       ((JL_SBCRAM_TypeDef     *)(as_map_adr(0x21, 0x00)))

#define JL_AEMU         ((JL_AEMU_TypeDef       *)(as_map_adr(0x31, 0x00)))

//===============================================================================//
//
//  wl_top
//
//===============================================================================//
#define JL_WL_MEMCFG_BASE          (wl_base + map_adr(0x00, 0x00))
#define JL_WL_MEMCFG               ((JL_COM_MEMCFG_TypeDef*)JL_WL_MEMCFG_BASE)

typedef struct {
    __RW __u32 CON0;
} JL_WL_AUD_TypeDef;

#define JL_WL_AUD_BASE             (wl_base + map_adr(0x01, 0x00))
#define JL_WL_AUD                  ((JL_WL_AUD_TypeDef *)JL_WL_AUD_BASE)

typedef struct {
    __RW __u32 CON0;
    __RW __u32 CON3;
    __RW __u32 LOFC_CON;
    __RW __u32 LOFC_RES;
    __RW __u32 DBG_CON;
} JL_WL_TypeDef;

#define JL_WL_BASE                 (wl_base + map_adr(0x01, 0x01))
#define JL_WL                      ((JL_WL_TypeDef     *)JL_WL_BASE)

//............. 0x0200 - 0x05ff............
//Note: BT CORE define in bt_sfr.h

//............. 0x0600 - 0x09ff............
//Note: BT EDR define in jlbt_bredr.h

//............. 0x0a00 - 0x0dff............
//Note: BT BLE define in bt_ble.h

//............. 0x0e00 - 0x0eff............
typedef struct {
    __RW __u32 CON;
    __RW __u32 DABUF;
    __RO __u32 DASPACE;
    __RO __u32 OFFEND;
    __RO __u32 OFFSUM;
    __RO __u32 PCMNUM;
    __RO __u32 BTTIME;
    __WO __u32 CON1  ;
    __RW __u32 CON2  ;
    __WO __u32 BT_OFFSET;
    __WO __u32 MIN_SLOT;
    __RW __u32 OUTSR;
    __WO __u32 INSR;
    __RW __u32 CON3  ;
} JL_SYNC_TypeDef;

#define JL_SYNC_BASE               (wl_base + map_adr(0x0e, 0x00))
#define JL_SYNC                    ((JL_SYNC_TypeDef *)JL_SYNC_BASE)

typedef struct {
    __RW __u32 CON0;
    __RO __u32 TIMEBASE_CNT;
    __RO __u32 SUBTIMEBASE_CNT;
    __RO __u32 CLKNCNT;
    __RO __u32 FINECNT;
    __RO __u32 MICROSECCNT;
    __RO __u32 AUDIO_NUM;
} JL_SYNC_MSGWB_TypeDef;

#define JL_SYNC_MSGWB_BASE                 (wl_base + map_adr(0x0f, 0x00))
#define JL_SYNC_MSGWB                      ((JL_SYNC_MSGWB_TypeDef     *)JL_SYNC_MSGWB_BASE)


#define JL_WEMU_BASE                (wl_base + map_adr(0x10, 0x00))
#define JL_WEMU                     ((JL_WEMU_TypeDef    *)JL_WEMU_BASE)


#endif

