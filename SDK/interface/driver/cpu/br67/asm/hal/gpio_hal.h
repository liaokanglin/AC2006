
#ifndef __GPIO_HAL_H__
#define __GPIO_HAL_H__

typedef struct {
    __RO __u32 IN;
    __RW __u32 OUT;
    __RW __u32 DIR;
    __RW __u32 DIE;
    __RW __u32 DIEH;
    __RW __u32 PU;
    __RW __u32 PD;
    __RW __u32 HD;
    __RW __u32 SPL;
    __RW __u32 CON; // usb phy only
    __RW __u32 OUT_BSR;
    __RW __u32 DIR_BSR;
    __RW __u32 DIE_BSR;
    __RW __u32 DIEH_BSR;
    __RW __u32 RESERVED0;
    __RW __u32 RESERVED1;
    __RW __u32 RESERVED2;
    __RW __u32 RESERVED3;
    __RW __u32 HDL_BSR;
    __RW __u32 HDH_BSR;
    __RW __u32 SPL_BSR;
    __RW __u32 CON_BSR;   // usb phy only
} JL_PORT_TypeDef, JL_PORT_FLASH_TypeDef;

#endif


