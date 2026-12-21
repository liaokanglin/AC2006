#ifndef __P33_ACCESS_H__
#define __P33_ACCESS_H__

//
//
//					for p33 access
//
//
//
/**************************************************************/

#include "asm/power_interface.h"
//ROM

#define p33_cs_h(addr)            JL_PMU->SPI_CON  |= BIT(0)
#define p33_cs_l                  JL_PMU->SPI_CON  &= ~BIT(0)
/* #else */
/* #define p33_cs_h(addr)            (0) */
/* #define p33_cs_l                  (0) */
/* #endif */

#define P33_OR              0b001
#define P33_AND             0b010
#define P33_XOR             0b011

u8 p33_buf(u8 buf);


#define p33_xor_1byte(addr, data0)      (*((volatile u8 *)&addr + 0x300*8)  = data0);   asm volatile ("csync")
#define p33_or_1byte(addr, data0)       (*((volatile u8 *)&addr + 0x200*8)  = data0);   asm volatile ("csync")
#define p33_and_1byte(addr, data0)      (*((volatile u8 *)&addr + 0x100*8)  = data0);   asm volatile ("csync")
#define p33_tx_1byte(addr, data0)       (*((volatile u8 *)&addr )           = data0);   asm volatile ("csync")
#define p33_rx_1byte(addr)               *((volatile u8 *)&addr )
#define P33_CON_SET(sfr, start, len, data)  (sfr = (sfr & ~((~(0xffffffff << (len))) << (start))) | \
	 (((data) & (~(0xffffffff << (len)))) << (start)))
#define P33_CON_GET(sfr)    (sfr)



#define p33_fast_access(reg, data, en)           \
{ 												 \
    if (en) {                                    \
		p33_or_1byte(reg, (u8)(data));           \
    } else {                                     \
		p33_and_1byte(reg,(u8)~(data));          \
    }                                            \
}

/* #else */

/* #define p33_xor_1byte(addr, data0)          (0) */
/* #define p33_or_1byte(addr, data0)           (0) */
/* #define p33_and_1byte(addr, data0)          (0) */
/* #define p33_tx_1byte(addr, data0)           (0) */
/* #define p33_rx_1byte(addr)                  (0) */
/* #define P33_CON_SET(sfr, start, len, data)  (0) */
/* #define P33_CON_GET(sfr)                    (0) */



/* #define p33_fast_access(reg, data, en)       (0) */



#endif
