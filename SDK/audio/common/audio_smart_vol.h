#ifndef _AUDIO_SMART_VOL_H_
#define _AUDIO_SMART_VOL_H_

//实时打印当前数据能量值，建议调试时打开
#define SMART_VOL_DEBUG_ENABLE        0

#define SMART_VOL_DVOL_MAX            16384.0f
#define SMART_VOL_DET_FRAME_LEN       4096      //bytes
#define SMART_VOL_DET_DB_THRESHOLD    -60.0f    //能量小于该值不参与计算

struct smart_vol_common_param {
    int is_bypass;
    int lvl;                    //0~100，按照min_dB~max_dB等分
    int mode;                   //模式：0 高动态，1 低动态
    int det_mode;               //能量检测模式：0 peak，1 rms
    int det_time;               //检测时间，若配置不足1帧数据长度，按1帧算
    int fade_time;              //增益切换淡入时间
};

struct smart_vol_mode_param {
    float offset_limit_dB;      //音量偏移上限
    float ignore_limit_dB;      //忽略上限
    float update_limit_dB;      //更新上限
    float threshold_dB;         //能量检测阈值，能量小于该值不参与计算
    float max_dB;               //最大音量
    float min_dB;               //最小音量
};

struct smart_vol_tool_set {
    struct smart_vol_common_param common_param;
    struct smart_vol_mode_param mode_param[2];    //不同模式下的参数配置，0 低动态，1 高动态
};


#endif

