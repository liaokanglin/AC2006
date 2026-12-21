#ifndef __IIC_HW_H__
#define __IIC_HW_H__

#define MAX_HW_IIC_NUM                  1
// #define P11_HW_IIC_NUM                  0 //p11 iic使能,及锁使能
#define     JL_IICX_TAB_LIST   JL_IIC0, \

#define     IICX_IRQ_IDX_TAB_LIST   IRQ_IIC0_IDX, \

#define     IICX_ISR_FUNC_TAB_LIST  hw_iic_isr0, \


#define     IICX_SCL_FUNC_TAB_LIST  PORT_FUNC_IIC_SCL, \

#define     IICX_SDA_FUNC_TAB_LIST  PORT_FUNC_IIC_SDA, \

enum {
    HW_IIC_0,
    // HW_IIC_1,
#if defined(P11_HW_IIC_NUM)&&P11_HW_IIC_NUM
    HW_P11_IIC_0,//p11 init,pb
#endif

};

#endif

