#ifndef _AUDIO_PLATFORM_CONFIG_H_
#define _AUDIO_PLATFORM_CONFIG_H_

#include "audio_def.h"

/*
 *******************************************************************
 *						Audio CPU Definitions
 *
 *Note(s):
 *		 Only macro definitions can be defined here.
 *******************************************************************
 */
//FFT版本配置
#define HW_FFT_VERSION					FFT_V3

//SYNC配置
#define HW_SYNC_MSG_ENABLE	   			1

#ifdef DAC_FILTER_MP
//DAC滤波器配置
#define AUDIO_DAC_FILTER_TYPE			DAC_FILTER_MP
#endif

//ALINK和AD/DA采样率一致性配置
#define ALINK_ADDA_SR_IDENTICAL_ENABLE	1

#endif

