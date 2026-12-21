
#ifndef __EFUSE_HAL_H__
#define __EFUSE_HAL_H__

typedef struct {
    __RW __u32 CON  ;
    __RW __u32 RFC  ;
    __WO __u32 DLOCK;
    __RO __u32 RDAT ;
    __RO __u32 RF   ;
} JL_EFUSE_TypeDef;

#endif


