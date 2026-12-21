#ifndef __FM_INSIDE_API_H_
#define __FM_INSIDE_API_H_
#include "typedef.h"

enum {
    SET_FM_INSIDE_SCAN_ARG1,
    SET_FM_INSIDE_SCAN_ARG2,
    SET_FM_INSIDE_PRINTF,
    SET_FM_INSIDE_SYS_CLK,
};
void fm_inside_io_ctrl(int ctrl, ...);
void fm_inside_default_config(void);
void fm_inside_on(void);
void fm_inside_off(void);
u8   fm_inside_freq_set(u32 freq);
u8   fm_inside_freq_set_quick(u32 freq);
void fm_inside_int_set(u8 mute);
u16  fm_inside_id_read(void);
void fm_inside_mem_init(void);
void fm_inside_start(void);
void fm_inside_pause(void);
float fm_inside_cnr_read(void);
float fm_inside_rssi_read(void);
u32 fm_inside_agc_trim(u8 gain_sel);
void fm_inside_agc_en_set(u8 enable);
u32 fm_inside_agc_en_get();
void fm_inside_mute_set(u8 mute);
u8 fm_inside_set_scan_status(u8 status);
void fm_inside_get_scan_quality(s16 *rssi, s16 *cnr);
//more inside fm api function, see file fm_inside_api.h

//Following function Call is valid Only after fm_inside_on();
void fm_inside_set_stereo(u8 set);  //set[0,127], 0 mono, 127 stereo.

void fm_station_info_reset(void);
s16 lc_fm_ofs_cal_api();
void set_fm_lc_nor_en(u8 en);
u32 get_rf_fm_lrc48m_hz(void);
u16 get_station_info_cnt();
u32 get_station_info_freq(u16 cnt);
#endif

