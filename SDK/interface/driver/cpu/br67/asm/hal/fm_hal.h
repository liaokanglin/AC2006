
#ifndef __FM_HAL_H__
#define __FM_HAL_H__

typedef struct {
    /* 0 */ __RW __u32 RXSYS_CON0;
    /* 1 */ __RW __u32 RX_AUD_BASE;
    /* 2 */ __RW __u32 RX_CON0;
    /* 3 */ __RW __u32 RX_CON1;
    /* 4 */ __RW __u32 RX_CON2;
    /* 5 */ __RW __u32 RX_CON3;
    /* 6 */ __RW __u32 RX_CON4;
    /* 7 */ __RW __u32 RX_CON5;
    /* 8 */ __RW __u32 RX_CON6;
    /* 9 */ __RW __u32 RX_CON7;
    /* 10*/ __RW __u32 RX_CON8;
    /* 11*/ __RW __u32 RX_CON9;
    /* 12*/ __RW __u32 RX_CON10;
    /* 13*/ __RW __u32 RX_CON11;
    /* 14*/ __RW __u32 RX_CON12;
    /* 15*/ __RW __u32 RX_CON13;
    /* 16*/ __RW __u32 RX_CON14;
    /* 17*/ __RW __u32 RX_CON15;
    /* 18*/ __RW __u32 RX_CON16;
    /* 19*/ __RW __u32 RX_CON17;

    /* 20*/ __RW __u32 TX_CON0;
    /* 21*/ __RW __u32 TX_CON1;
    /* 22*/ __RW __u32 TX_PILOT;
    /* 23*/ __RW __u32 TX_SYN_GAIN;
    /* 24*/ __RW __u32 TX_MUL;
    /* 25*/ __RW __u32 TX_ADR;
    /* 26*/ __RW __u32 TX_LEN;
    /* 27*/ __RW __u32 TX_FREQ;
    /* 28*/ __RW __u32 TX_BASE_ADR;
    /* 29*/ __RW __u32 TX_RDS_ADR;
    /* 30*/ __RW __u32 TX_RDS_CON0;
    /* 31*/ __RW __u32 TX_RDS_CON1;
    /* 32*/ __RW __u32 TX_RDS_MUL;
    /*~43*/ __RO __u32 TX_RESERVE[24 - 13];

} JL_FM_TypeDef;

#endif


