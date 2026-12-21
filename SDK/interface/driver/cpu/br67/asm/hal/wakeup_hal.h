
#ifndef __WAKEUP_HAL_H__
#define __WAKEUP_HAL_H__

typedef struct {
    __RW __u32 WKUP_SRC;
    __RW __u32 EN;
    __RW __u32 EDGE;
    __WO __u32 CLRPND;
    __RO __u32 PND;
    __RW __u32 EN2;
    __RW __u32 EDGE2;
    __WO __u32 CLRPND2;
    __RO __u32 PND2;
} JL_WAKEUP_TypeDef;

#endif

