
#ifndef __VDO_HAL_H__
#define __VDO_HAL_H__

typedef struct {
    __RW __u32 GPU_CON;
    __RW __u32 JPG_CON;
    __RW __u32 DBI_CON;
} JL_VDOCOM_TypeDef;

typedef struct {
    __RO __u32 PND_CON      ;
    __WO __u32 PND_CLR      ;
    __RW __u32 PND_IE       ;
    __RO __u32 RESERVED_03  ;
    __RW __u32 STA_CON      ;
    __RW __u32 OUT_FMT      ;
    __RW __u32 WIN_X        ;
    __RW __u32 WIN_Y        ;
    __RW __u32 OUT_STRIDE   ;
    __RW __u32 WIN_BASE     ;
    __RW __u32 NXT_LAYER_CNT;
    __RO __u32 CUR_LAYER_CNT;
    __RW __u32 NXT_INST_ADR ;
    __RO __u32 CUR_INST_ADR ;
    __RW __u32 CKEY_RGB     ;
    __RW __u32 TESS_TCNT    ;
    __RW __u32 RAST_TCNT    ;
    __RW __u32 FRAG_TCNT    ;
    __RW __u32 VTX_CON0     ;
    __RW __u32 VTX_CON1     ;
    __RW __u32 EBUF_BASE    ;
    __RW __u32 CBUF_BASE    ;
    __RW __u32 GBT_CON      ;
    __RW __u32 GBT_FW_M00   ;
    __RW __u32 GBT_FW_M01   ;
    __RW __u32 GBT_FW_M02   ;
    __RW __u32 GBT_FW_M10   ;
    __RW __u32 GBT_FW_M11   ;
    __RW __u32 GBT_FW_M12   ;
    __RW __u32 GBT_FW_M20   ;
    __RW __u32 GBT_FW_M21   ;
    __RW __u32 GBT_FW_M22   ;
    __RW __u32 GBT_BW_M00   ;
    __RW __u32 GBT_BW_M01   ;
    __RW __u32 GBT_BW_M02   ;
    __RW __u32 GBT_BW_M10   ;
    __RW __u32 GBT_BW_M11   ;
    __RW __u32 GBT_BW_M12   ;
    __RW __u32 GBT_BW_M20   ;
    __RW __u32 GBT_BW_M21   ;
    __RW __u32 GBT_BW_M22   ;
    __RW __u32 SPH_CON      ;
    __RW __u32 SPH_INFO     ;
    __RW __u32 SPH_RD_ADR   ;
    __RW __u32 SPH_WR_ADR   ;
    __RW __u32 SPH_M00      ;
    __RW __u32 SPH_M01      ;
    __RW __u32 SPH_M02      ;
    __RW __u32 SPH_M03      ;
    __RW __u32 SPH_M10      ;
    __RW __u32 SPH_M11      ;
    __RW __u32 SPH_M12      ;
    __RW __u32 SPH_M13      ;
    __RW __u32 SPH_M20      ;
    __RW __u32 SPH_M21      ;
    __RW __u32 SPH_M22      ;
    __RW __u32 SPH_M23      ;
} JL_GPU2D_TypeDef;

typedef struct {
    __RW __u32 CON0        ;
    __RW __u32 CON1        ;
    __WO __u32 YDCVAL      ;
    __WO __u32 UDCVAL      ;
    __WO __u32 VDCVAL      ;
    __WO __u32 YPTR        ;
    __WO __u32 UPTR        ;
    __WO __u32 VPTR        ;
    __WO __u32 BADDR       ;
    __RW __u32 BCNT        ;
    __RW __u32 MCUCNT      ;
    __WO __u32 YUVLINE     ;
    __WO __u32 HUFFTBL_BASE;
    __WO __u32 CFGRAM_ADR  ;
    __WO __u32 CFGRAM_VAL  ;
} JL_JPG_TypeDef;

#endif

