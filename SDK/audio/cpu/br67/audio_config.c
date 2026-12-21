#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".audio_config.data.bss")
#pragma data_seg(".audio_config.data")
#pragma const_seg(".audio_config.text.const")
#pragma code_seg(".audio_config.text")
#endif
/*
 ******************************************************************************************
 *							Audio Config
 *
 * Discription: 音频模块与芯片系列相关配置
 *
 * Notes:
 ******************************************************************************************
 */
#include "cpu/includes.h"
#include "media/includes.h"
#include "system/includes.h"
#include "audio_config.h"
#include "sdk_config.h"

/*
 *******************************************************************
 *						Audio Codec Config
 *******************************************************************
 */
const int config_audio_dac_mix_enable = 1;

//***********************
//*		AAC Codec       *
//***********************
#ifdef AAC_DEC_IN_MASK
const int AAC_DEC_MP4A_LATM_ANALYSIS = 0;
const int AAC_DEC_LIB_SUPPORT_24BIT_OUTPUT = 0;
#else
const int AAC_DEC_MP4A_LATM_ANALYSIS = 1;
const int AAC_DEC_LIB_SUPPORT_24BIT_OUTPUT = 1;
#endif

#ifdef MP3_DEC_IN_MASK
const int MP3_DEC_LIB_SUPPORT_24BIT_OUTPUT = 0;
#else
const int MP3_DEC_LIB_SUPPORT_24BIT_OUTPUT = 1;
#endif

#ifdef WTS_DEC_IN_MASK
const int WTS_DEC_LIB_SUPPORT_24BIT_OUTPUT = 0;
#else
const int WTS_DEC_LIB_SUPPORT_24BIT_OUTPUT = 1;
#endif

//***********************
//*		Audio Params    *
//***********************
void audio_adc_param_fill(struct mic_open_param *mic_param, struct adc_platform_cfg *platform_cfg)
{
    mic_param->mic_mode      = platform_cfg->mic_mode;
    mic_param->mic_ain_sel   = platform_cfg->mic_ain_sel;
    mic_param->mic_bias_sel  = platform_cfg->mic_bias_sel;
    mic_param->mic_bias_rsel = platform_cfg->mic_bias_rsel;
    mic_param->mic_dcc       = platform_cfg->mic_dcc;
    mic_param->mic_dcc_en    = platform_cfg->mic_dcc_en;
    mic_param->cclk_en       = platform_cfg->cclk_en;
}

void audio_linein_param_fill(struct linein_open_param *linein_param, const struct adc_platform_cfg *platform_cfg)
{
    linein_param->linein_mode    = platform_cfg->mic_mode;
    linein_param->linein_ain_sel = platform_cfg->mic_ain_sel;
    linein_param->linein_dcc     = platform_cfg->mic_dcc;
    linein_param->linein_dcc_en  = platform_cfg->mic_dcc_en;
    linein_param->cclk_en        = platform_cfg->cclk_en;
}

const u16 audio_dac_digital_volume_0dB_tab[3] = {
    16959,      // 单端输出 0.3dB
    16959,      // 差分输出 0.3dB
    14384,      // VCMO输出 -1.3dB
};

u16 dac_dvol_max_query(void)
{
    u16 DAC_0dB = audio_dac_digital_volume_0dB_tab[TCFG_AUDIO_DAC_MODE];
    //printf("dac_dvol_max_query:%d",DAC_0dB);
    return DAC_0dB;
}

//***********************
//*		Sync Msg    *
//***********************
const int config_sync_msg_latch_type = 1;    //锁存方式控制 0：同步锁存，1：异步锁存
const int config_sync_msg_latch_en = 0;//播放同步使用硬件锁存 0:关闭 1：使能

//***********************
//*		Maskrom Config  *
//***********************
const int const_jlstream_wakeup_timeout_max = 20;

//jlstream maskrom nego debug
const int const_jlstream_nego_debug_en = TCFG_DEBUG_UART_ENABLE;

