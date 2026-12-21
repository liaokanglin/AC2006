#ifndef _AUD_VOLUME_MIXER_H_
#define _AUD_VOLUME_MIXER_H_

#include "generic/typedef.h"

// 音量节点名称
static const char *audio_vol_str[] = {
    "Vol_BtmMusic",
    "Vol_BtcCall",
    "Vol_LinMusic",
    "Vol_FileMusic",
    "Vol_FmMusic",
    "Vol_SpdMusic",
    "Vol_IISMusic",
    "Vol_MicMusic",
    "Vol_USBMusic",
    "Vol_SysTone",
    "Vol_SysKTone",
    "VolLRMedia",
    "Vol_SPK_MIC",
    "Vol_SPK_IIS",
    "Vol_DSP_MIC",
    "Vol_DSP_IIS",
    "Vol_WMic0",
    "LEA_Media",
    "NULL",
};

//音量节点名称index，对应audio_vol_str
typedef enum {
    AppVol_BT_MUSIC = 0,
    AppVol_BT_CALL,

    AppVol_LINEIN,
    AppVol_MUSIC,
    AppVol_FM,
    AppVol_SPDIF,
    AppVol_IIS,
    AppVol_MIC,
    AppVol_USB,

    SysVol_TONE,
    SysVol_KEY_TONE,

    Vol_VIRTUAL_SURROUND,	//环绕声

    AppVol_LOUDSPEAKER_IIS,
    AppVol_LOUDSPEAKER_MIC,
    AppVol_DSP_IIS,
    AppVol_DSP_MIC,
    AppVol_WMic,

    AppVol_LEA_MEDIA,

    Vol_NULL,

} audio_vol_index_t;

struct volume_mixer {
    u16(*hw_dvol_max)(void);
};

void audio_volume_mixer_init(struct volume_mixer *param);

/*
*********************************************************************
*                  Audio Volume Get
* Description: 音量获取
* Arguments  : state	要获取音量值的音量状态
* Return	 : 返回指定状态对应得音量值
* Note(s)    : None.
*********************************************************************
*/
s16 app_audio_get_volume(u8 state);

#endif
