#ifndef  __EFUSE_H__
#define  __EFUSE_H__

u32 efuse_get_gpadc_vbg_trim();

u32 get_chip_version();

u8 efuse_get_lrc24m_1_ldo25_vs_sign();
u8 efuse_get_lvd_rst_en();
u8 efuse_get_lvd_act();
u8 efuse_get_vddio_lvd_lev();
u8 efuse_get_vio_act();
u8 efuse_get_vddio_lev();
u8 efuse_get_mclr_en();
u8 efuse_get_pin_reset_en();
u8 efuse_get_fast_up();
u8 efuse_get_usb_upgrade_mode();
u8 efuse_get_sfc_fast_boot();
u8 efuse_get_need_flash_reset();
u8 efuse_get_flash_io();
u8 efuse_get_vbg_act();
u8 efuse_get_lvd_bg_trim();
u8 efuse_get_mvbg_lev();
u8 efuse_get_en_wvbg_lev();
u32 efuse_get_audio_vbg_trim();
u8 efuse_get_xosc_pin_mode();
u8 efuse_get_cp_pass();
u8 efuse_get_ft_pass();
u8 efuse_get_wvdd_level_trim();
u8 efuse_get_ecc_verify_dis();
u8 efuse_get_bttx_pwr_trim();
u8 efuse_get_current_trim();
u8 efuse_get_xosc_spin_noffset_trim();
u8 efuse_get_xosc_spin_poffset_trim();
u16 efuse_get_io_pu_200k();
u8 efuse_get_resistance_for_vbg_current_trimming();
u8 efuse_get_efuse_version();
u32 efuse_get_chip_id();
u16 get_chip_id();
u8 efuse_get_key_mode();
u8 efuse_get_ecc_enable();
u8 efuse_get_ecc_code();
u8 efuse_get_tchg_act();
u16 efuse_get_vbat_trim_4p20();
u16 efuse_get_vbat_trim_4p40(void);
u16 efuse_get_charge_cur_trim(void);
u8 efuse_get_ctrim_act();
u8 efuse_get_pll_vco_caps();
u8 efuse_get_btvbg_sysldo11a_level();
u32 efuse_get_lrc_24m_freq();
u32 efuse_get_lrc48m_freq();
u8 efuse_get_lrc24m_1_ldo25_vs_bias();
u8 efuse_get_usb_tx_ldo_trim();

u32 efuse_get_vbat_trim_iovdd_voltage(void);
u16 efuse_get_mvbg_ref(void);

u16 efuse_get_ntc_5k(void);
u16 efuse_get_ntc_10k(void);
u32 efuse_get_ntc_200k(void);


u16 efuse_get_adkey_5k(void);
u16 efuse_get_adkey_10k(void);
u32 efuse_get_adkey_200k(void);

u32 efuse_get_lrc48m_trim_version(void);
s32 efuse_get_lrc48m_btrx_freq(void);
s32 efuse_get_lrc48m_bttx_freq(void);
u32 efuse_get_lrc48m_trim_temp(void);
void get_valid_lrc48m_efu_trim();
void hw_bt_lc80_read_delta_f_k();
void hw_bt_lc80_save_delta_f_k(float lrc48m_freq, u8 mode);
void efuse_trim_info_record(void *p);
void efuse_test();
void efuse_init(void (*handler)(int));




#define      CHIP_VERSION_A     0x00
#define      CHIP_VERSION_B     0x01

#endif  /*EFUSE_H*/
