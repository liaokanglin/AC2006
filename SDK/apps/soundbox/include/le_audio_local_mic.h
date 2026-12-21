#ifndef LE_AUDIO_LOCAL_MIC_H
#define LE_AUDIO_LOCAL_MIC_H

extern int get_local_le_audio_status(void);

extern unsigned char is_local_mix_mic_le_audio_runing(void);
extern unsigned char is_local_le_audio_music_runing(void);
extern unsigned char get_local_mic_le_audio_en(void);
extern void set_local_mic_le_audio_en(unsigned char en);

extern void *local_mix_mic_le_audio_open(void *args);
extern int local_mic_tx_le_audio_close(void);


void le_audio_local_mic_switch();

#endif

