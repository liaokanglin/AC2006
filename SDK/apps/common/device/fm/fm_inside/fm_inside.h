#ifndef _FM_INSIDE_H_
#define _FM_INSIDE_H_

#if(TCFG_FM_INSIDE_ENABLE == ENABLE)

#if DAC2IIS_EN
#define FM_DAC_OUT_SAMPLERATE  44100L
#else
#define FM_DAC_OUT_SAMPLERATE  44100L
#endif

/************************************************************
*注意：不要插串口测试搜台数
*************************************************************/

#ifdef CONFIG_CPU_BR27
#define FMSCAN_CNR			5
#define SEEK_CNT_MAX		20 	 //SEEK_CNT_MAX  若假台多，步进1减小此值。若想增加模糊台，步进1增大此值。
#define SEEK_CNT_ZERO_MAX	12 	 //SEEK_CNT_ZERO_MAX  若假台多，步进1减小此值。若想增加模糊台，步进1增大此值
#endif

#ifdef CONFIG_CPU_BR31
/*
假台多优先调整FMSCAN_CNR，以1为步径，越大假台越少。其次调整SEEK_CNT_ZERO_MAX，以5为步径，越小假台越少。最后再调整SEEK_CNT_MAX，越小假台越少。
模糊台少则反过来调整
*/
#define FMSCAN_CNR			1
#define SEEK_CNT_MAX	 20 	 //SEEK_CNT_MAX  若假台多，步进1减小此值。若想增加模糊台，步进1增大此值。
#define SEEK_CNT_ZERO_MAX	85 	 //SEEK_CNT_ZERO_MAX  若假台多，步进5减小此值。若想增加模糊台，步进5增大此值
#else
#define FMSCAN_CNR			1
#define SEEK_CNT_MAX	 20 	 //SEEK_CNT_MAX  若假台多，步进1减小此值。若想增加模糊台，步进1增大此值。
#define SEEK_CNT_ZERO_MAX	85 	 //SEEK_CNT_ZERO_MAX  若假台多，步进5减小此值。若想增加模糊台，步进5增大此值
#endif


u8 fm_inside_init(void *priv);
bool fm_inside_set_fre(void *priv, u16 fre);
bool fm_inside_read_id(void *priv);
u8 fm_inside_powerdown(void *priv);
u8 fm_inside_mute(void *priv, u8 flag);
extern int fm_get_device_en(char *logo);

#endif
#endif // _FM_INSIDE_H_

