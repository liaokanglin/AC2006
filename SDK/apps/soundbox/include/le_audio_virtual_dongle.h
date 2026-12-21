#ifndef LE_AUDIO_VIRTUAL_DONGLE_H
#define LE_AUDIO_VIRTUAL_DONGLE_H


void le_audio_dongle_sw_mode();
u8 get_le_audio_dongle_mode(void);
void set_le_audio_dongle_mode(u8 mode);
void virtual_dongle_record_page_devices(void);
extern int get_dongle_sync_d_sample_rate();




#endif

