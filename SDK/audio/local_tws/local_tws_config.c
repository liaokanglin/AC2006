#include "system/includes.h"
#include "app_config.h"
#include "sdk_config.h"
#include "audio_base.h"
#include "local_tws_config.h"



#if TCFG_LOCAL_TWS_ENABLE

int local_tws_get_sbc_enc_fmt(sbc_t *sbc_param, u32 sample_rate)
{
    if (!sbc_param) {
        return -1;
    }
    switch (sample_rate) {
    case 48000:
        sbc_param->frequency = SBC_FREQ_48000;
        break;
    case 32000:
        sbc_param->frequency = SBC_FREQ_32000;
        break;
    default:
        sbc_param->frequency = SBC_FREQ_44100;
        break;
    }
    sbc_param->blocks = SBC_BLK_16;
    sbc_param->subbands = SBC_SB_8;
    sbc_param->mode = SBC_MODE_STEREO;
    sbc_param->allocation = 0;
    sbc_param->endian = SBC_LE;
#ifdef LOCAL_TWS_CODEC_BITPOOL
    sbc_param->bitpool = LOCAL_TWS_CODEC_BITPOOL;
#else
    sbc_param->bitpool = 53;
#endif
    return 0;
}



int local_tws_get_enc_fmt(struct stream_enc_fmt *fmt)
{
    if (!fmt) {
        return -1;
    }
    fmt->channel = LOCAL_TWS_CODEC_CHANNEL;
    fmt->bit_width = LOCAL_TWS_CODEC_BIT_WIDTH;
    fmt->frame_dms = LOCAL_TWS_CODEC_FRAME_LEN;
    fmt->sample_rate = LOCAL_TWS_CODEC_SAMPLERATE;
    fmt->bit_rate = LOCAL_TWS_CODEC_BIT_RATE;
    fmt->coding_type = LOCAL_TWS_CODEC_TYPE;

    if (fmt->coding_type == AUDIO_CODING_SBC) {
        sbc_t sbc_param = {0};
        local_tws_get_sbc_enc_fmt(&sbc_param, fmt->sample_rate);
#if defined(CONFIG_CPU_BR31) || defined(CONFIG_CPU_BR67)
        fmt->bit_rate = ((sbc_param.bitpool) | (sbc_param.mode << 8) | (sbc_param.blocks << 10) | (sbc_param.subbands << 12) | (sbc_param.allocation << 14) | (sbc_param.endian << 16));
#else
        fmt->bit_rate = ((sbc_param.bitpool) | (sbc_param.mode << 8) | (sbc_param.blocks << 16) | (sbc_param.subbands << 20) | (sbc_param.allocation << 24) | (sbc_param.endian << 28));
#endif
    }
    return 0;
}



#endif
