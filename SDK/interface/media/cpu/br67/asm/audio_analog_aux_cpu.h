#ifndef AUDIO_ANALOG_AUX_CPU_H
#define AUDIO_ANALOG_AUX_CPU_H

#define AUDIO_AUX_GAIN_MAX        31

struct audio_aux_hdl {
    u8 ch;              //AUX通道(AUDIO_AUX_CH_X)
    u8 aux0_port;       //AUX0输入口(AUDIO_AUX_AIN_X)
    u8 aux1_port;       //AUX1输入口(AUDIO_AUX_AIN_X)
};

#endif
