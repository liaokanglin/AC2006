#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".audio_setup.data.bss")
#pragma data_seg(".audio_setup.data")
#pragma const_seg(".audio_setup.text.const")
#pragma code_seg(".audio_setup.text")
#endif
/*
 ******************************************************************************************
 *							Audio Setup
 *
 * Discription: 音频模块初始化，配置，调试等
 *
 * Notes:
 ******************************************************************************************
 */
#include "cpu/includes.h"
#include "media/includes.h"
#include "system/includes.h"
#include "app_config.h"
#include "audio_config.h"
#include "sdk_config.h"
#include "audio_adc.h"
#include "asm/audio_common.h"
#include "media/audio_energy_detect.h"
#include "adc_file.h"
#include "linein_file.h"
#include "fm_file.h"
#include "spdif_file.h"
#include "audio_demo/audio_demo.h"
#include "update.h"
#include "user_cfg.h"
#include "gpio_config.h"
#include "media/audio_general.h"
#include "effects/audio_eq.h"
#include "audio_spdif_master.h"
#include "media/audio_iis.h"
#include "reference_time.h"
#include "audio_general_config.h"
#include "media_config.h"

#if (SYS_VOL_TYPE == VOL_TYPE_DIGITAL)
#include "audio_dvol.h"
#endif

#if TCFG_AUDIO_DUT_ENABLE
#include "audio_dut_control.h"
#endif/*TCFG_AUDIO_DUT_ENABLE*/
/*maskrom 初始化接口,仅限rom版本使用*/
int media_rom_init(void);

#if TCFG_SMART_VOICE_ENABLE
#include "smart_voice.h"
#endif

struct audio_dac_hdl dac_hdl;
struct audio_adc_hdl adc_hdl;

typedef struct {
    u8 audio_inited;
    atomic_t ref;
} audio_setup_t;
audio_setup_t audio_setup = {0};
#define __this      (&audio_setup)

struct audio_spdif_hdl spdif_hdl;

struct dac_platform_data dac_data = {
    .performance_mode   = TCFG_DAC_PERFORMANCE_MODE,
    .power_mode         = TCFG_DAC_POWER_MODE,
    .dma_buf_time_ms    = TCFG_AUDIO_DAC_BUFFER_TIME_MS,
    .dcc_level          = 14,
    .bit_width          = DAC_BIT_WIDTH_16,
    .l_ana_gain         = TCFG_AUDIO_L_CHANNEL_GAIN,
    .r_ana_gain         = TCFG_AUDIO_R_CHANNEL_GAIN,
    .dacldo_vcmsel      = TCFG_DAC_POWER_LEVEL,
    .fifo_clks          = 0,
    .dsm_clks           = 2,    //默认12M
    .dsm_mode           = 3,
    .fade_en            = 0,
    .fade_points        = 0,
    .fade_volume        = 0,
    .mute_delay_isel    = 3,
    .mute_delay_time    = 50,
    .filter_type        = AUD_DAC_FILTER_TYPE,
    .src_type           = AUD_DAC_SRC_FILTER_TYPE,
    .fast_on            = 1,
#if (TCFG_DAC_PERFORMANCE_MODE == DAC_MODE_HIGH_PERFORMANCE)
    .pa_isel0           = TCFG_AUDIO_DAC_HP_PA_ISEL0,
    .pa_isel1           = TCFG_AUDIO_DAC_HP_PA_ISEL1,
#else
    .pa_isel0           = TCFG_AUDIO_DAC_LP_PA_ISEL0,
    .pa_isel1           = TCFG_AUDIO_DAC_LP_PA_ISEL1,
#endif
};

#if TCFG_AUDIO_ADC_ENABLE
struct adc_platform_cfg adc_platform_cfg_table[AUDIO_ADC_MAX_NUM] = {
#if TCFG_ADC0_ENABLE
    [0] = {
        .mic_mode           = TCFG_ADC0_MODE,
        .mic_ain_sel        = TCFG_ADC0_AIN_SEL,
        .mic_bias_sel       = TCFG_ADC0_BIAS_SEL,
        .mic_bias_rsel      = TCFG_ADC0_BIAS_RSEL,
        .power_io           = TCFG_ADC0_POWER_IO,
        .mic_dcc_en         = TCFG_ADC0_DCC_EN,
        .mic_dcc            = TCFG_ADC0_DCC_LEVEL,
        .cclk_en            = TCFG_ADC0_USE_CASE,
    },
#endif
};
struct adc_platform_cfg linein_platform_cfg_table[AUDIO_ADC_MAX_NUM] = {
#if TCFG_LINEIN0_ENABLE
    [0] = {
        .mic_mode           = TCFG_LINEIN0_MODE,
        .mic_ain_sel        = TCFG_LINEIN0_AIN_SEL,
        .mic_dcc_en         = TCFG_LINEIN0_DCC_EN,
        .mic_dcc            = TCFG_LINEIN0_DCC_LEVEL,
        .cclk_en            = 0,
    },
#endif
};
#endif
int get_dac_channel_num(void)
{
    return dac_hdl.channel;
}

static void audio_common_initcall()
{
    audio_common_param_t common_param = {0};
    common_param.vbg_i_trim_value = 8;
    common_param.pmu_vbg_value = 3;
    common_param.audio_vbg_value = 3;

#if ((defined TCFG_CLOCK_SYS_SRC) && (TCFG_CLOCK_SYS_SRC == SYS_CLOCK_INPUT_PLL_RCL))
    common_param.clock_mode = AUDIO_COMMON_CLK_DIG_SINGLE;
#else
    common_param.clock_mode = AUDIO_COMMON_CLK_DIF_XOSC;
#endif

    common_param.vcm_cap_en = TCFG_AUDIO_VCM_CAP_EN;
    common_param.power_level = TCFG_DAC_POWER_LEVEL;
    common_param.dsm_clks = dac_data.dsm_clks;
    audio_common_init(&common_param);
    audio_common_clock_open();
    audio_common_param_t *common = audio_common_get_param();
    int ret;
    audio_ibias_trim_t ibias_trim = {0};
    int vbg_i_info = syscfg_read(CFG_VBG_I_TRIM, (void *)&ibias_trim.ibias_i_trim_value, sizeof(ibias_trim.ibias_i_trim_value));
    if (vbg_i_info != sizeof(ibias_trim.ibias_i_trim_value)) {
        // 校准时需要保持IOVDD = 3.0V
        vddiom_vol_sel(VDDIOM_VOL_30V);
        ret = audio_power_ibias_trim(&ibias_trim);
        // 校准结束还原IOVDD
        vddiom_vol_sel(TCFG_LOWPOWER_VDDIOM_LEVEL);
        if (ret == 0) {
            syscfg_write(CFG_VBG_I_TRIM, (void *)&ibias_trim.ibias_i_trim_value, sizeof(ibias_trim.ibias_i_trim_value));
        }
    }
    common->vbg_i_trim_value = ibias_trim.ibias_i_trim_value;
    printf(">>IBIAS: %d\n", common->vbg_i_trim_value);

    common->pmu_vbg_value = efuse_get_audio_vbg_trim();
    if (common->pmu_vbg_value == 0x7) {
        common->pmu_vbg_value = 3;
        printf("[Warning]audio vbg trim value invalid,default=%d\n", common->pmu_vbg_value);
    }
    if (!common->vcm_cap_en) {
        audio_vbg_trim_t vbg_trim = {0};
        int vbg_info = syscfg_read(CFG_VBG_TRIM, (void *)&vbg_trim, sizeof(audio_vbg_trim_t));
        if (vbg_info != sizeof(audio_vbg_trim_t)) {
            ret = audio_power_vbg_trim(&vbg_trim);
            if (ret == 0) {
                syscfg_write(CFG_VBG_TRIM, (void *)&vbg_trim, sizeof(audio_vbg_trim_t));
            }
        }
        common->audio_vbg_value = vbg_trim.aud_vbg_value;
    } else {
        common->audio_vbg_value = 0;
    }
    printf(">>VBG_TRIM 0: %d, 1: %d\n", common->pmu_vbg_value, common->audio_vbg_value);
}

void audio_dac_alink_dma_shared_init()
{
    if (!audio_da2alink_en) {
        return;
    }
    struct iis_file_cfg cfg = {0};
    int rlen = audio_iis_read_cfg(0, &cfg);
    if (rlen == sizeof(cfg)) {
        if (cfg.hwcfg[1].en && cfg.hwcfg_adv[1].dac_2_alink_en) {
            u8 alink_bit_width = (ALINK0_BIT_WIDTH < 0) ? audio_general_in_dev_bit_width() : ALINK0_BIT_WIDTH;
            alink_bit_width = alink_bit_width ? 1 : 0;
            //仅ch1支持
            dac_data.dac_alink.module_idx = 0;
            dac_data.dac_alink.bit_width = alink_bit_width;
            dac_data.dac_alink.clk_close = 1;
            dac_data.dac_alink.ch_num = 2;
            dac_data.dac_alink.alink_work_mode = IIS_BASE;
            dac_data.dac_alink.clk_mode = ALINK0_CLK_MODE;
            dac_data.dac_alink.irq_points = AUDIO_IIS_IRQ_POINTS;
            dac_data.dac_alink.sr = 0; //每次启动时会读取dac当前采样率，此处不配置
            dac_data.dac_alink.dma_time_ms = TCFG_AUDIO_DAC_BUFFER_TIME_MS;

            u8 cnt = 0;
            for (u8 i = 0; i < ALINK_CH_NUM_MAX; i++) {
                //统计alink使能通道数
                if (cfg.hwcfg[i].en) {
                    cnt++;
                }
            }
            if (cnt > 1) {
                /*
                 * 若使能了2个以上的通道，不支持Alink固定输出所有来自DAC的数据
                 * 请自行调用audio_alink_demo.c中的接口使用
                 */
                printf("dac_alink_dma_shared_en fail, alink_ch_num %d > 1\n", cnt);
            } else {
                dac_data.dac_alink_dma_shared_en = 1;
            }
        }
    }
    printf("dac_alink_dma_shared: %d\n", dac_data.dac_alink_dma_shared_en);
}
void audio_dac_initcall(void)
{
    printf("audio_dac_initcall\n");

#if (SYS_VOL_TYPE == VOL_TYPE_DIGITAL)
    audio_digital_vol_init(NULL, 0);
#endif

    audio_dac_alink_dma_shared_init();
    dac_data.max_sample_rate    = AUDIO_DAC_MAX_SAMPLE_RATE;
    dac_data.bit_width = audio_general_out_dev_bit_width();
    audio_dac_init(&dac_hdl, &dac_data);

#if defined(CONFIG_SOUNDBOX_CASE_ENABLE)
    dac_hdl.ng.threshold = 3;
#endif

    audio_common_audio_init((void *)(adc_hdl.mic_param), (void *)(dac_hdl.pd));

#if defined(TCFG_AUDIO_DAC_24BIT_MODE) && TCFG_AUDIO_DAC_24BIT_MODE
    audio_dac_set_bit_mode(&dac_hdl, 1);
#endif

    audio_dac_set_analog_vol(&dac_hdl, 0);

#if AUD_DAC_TRIM_ENABLE
    struct audio_dac_trim dac_trim = {0};
    int len = syscfg_read(CFG_DAC_TRIM_INFO, (void *)&dac_trim, sizeof(dac_trim));
    if (len != sizeof(struct audio_dac_trim)) {
        int trim_limit = 700;
        struct trim_init_param_t trim_init = {0};
        trim_init.precision = 1; //DAC trim的收敛精度(-precision, +precision)
        trim_init.trim_speed = 0.5f; //DAC trim的收敛速度(不建议修改)
        int ret = audio_dac_do_trim(&dac_hdl, &dac_trim, &trim_init);
        if ((ret == 0) && (__builtin_abs(dac_trim.left) < trim_limit) && (__builtin_abs(dac_trim.right) < trim_limit)) {
            puts("DAC_trim_verify:Succ");
            syscfg_write(CFG_DAC_TRIM_INFO, (void *)&dac_trim, sizeof(struct audio_dac_trim));
        } else {
            puts("[Error]DAC_trim_verify:Error!!!");
            dac_trim.left = 0;
            dac_trim.right = 0;
        }
        audio_dac_close(&dac_hdl);
    }

    audio_dac_set_trim_value(&dac_hdl, &dac_trim);
    printf(">>DAC_TRIM L: %d, R: %d\n", dac_trim.left, dac_trim.right);
#endif
    audio_dac_set_fade_handler(&dac_hdl, NULL, audio_fade_in_fade_out);

    /*硬件SRC模块滤波器buffer设置，可根据最大使用数量设置整体buffer*/
    /* audio_src_base_filt_init(audio_src_hw_filt, sizeof(audio_src_hw_filt)); */
}

struct audio_adc_private_param adc_private_param = {
    .performance_mode = TCFG_ADC_PERFORMANCE_MODE,
    .mic_ldo_vsel   = TCFG_AUDIO_MIC_LDO_VSEL,
    .filter_type    = AUD_ADC_FILTER_TYPE,
};

#if defined(TCFG_AUDIO_DAC_IO_ENABLE) && TCFG_AUDIO_DAC_IO_ENABLE
static void audio_dac_io_initcall()
{
    struct audio_dac_io_param param = {0};
    param.state[0] = 0;                 //FL声道初始电平状态
    param.state[1] = 0;                 //FR声道初始电平状态
    param.irq_points = 256;
    param.channel = BIT(0) | BIT(1);    //使能两声道
    //此外IOVDD配置也会影响DAC输出电平
    audio_dac_io_init(&param);
}
#endif

void audio_input_initcall(void)
{
    printf("audio_input_initcall\n");

    u16 dvol_441k = (u16)(50 * eq_db2mag(TCFG_ADC0_DIGITAL_GAIN));
    u16 dvol_48k  = (u16)(35 * eq_db2mag(TCFG_ADC0_DIGITAL_GAIN));
    adc_private_param.dvol_441k = (dvol_441k >= AUDIO_ADC_DVOL_LIMIT) ? AUDIO_ADC_DVOL_LIMIT : dvol_441k;
    adc_private_param.dvol_48k = (dvol_48k >= AUDIO_ADC_DVOL_LIMIT) ? AUDIO_ADC_DVOL_LIMIT : dvol_48k;
    adc_private_param.pga_gain = 2;
    adc_private_param.micbiasa_only_mode = 0;
    audio_adc_init(&adc_hdl, &adc_private_param);
    adc_hdl.bit_width = 0;

#if TCFG_SUPPORT_MIC_CAPLESS
    adc_hdl.capless_trim.bias_rsel0 = TCFG_ADC0_BIAS_RSEL;
    adc_hdl.capless_param.trigger_threshold = 50; //电压差校准触发阈值(单位:mV)
    adc_hdl.capless_param.mic_online_detect = 0;   //是否使能省电容mic的检测在线功能
    adc_hdl.capless_param.mic_online_threshold = 10; //检测省电容mic两次校准电压小于多少mv就认为是不在线
    /*
     * 以下两个delay需要根据
     * const_mic_capless_open_delay_debug、const_mic_capless_trim_delay_debug 的结果配置
     */
    adc_hdl.capless_param.open_delay_ms = 200; //adc上电等待稳定延时
    adc_hdl.capless_param.trim_delay_ms = 100; //偏置调整等待稳定延时
    int ret = 0;
#if (TCFG_ADC0_ENABLE && (TCFG_ADC0_MODE == AUDIO_MIC_CAPLESS_MODE))
    adc_hdl.capless_param.mic_trim_ch |= AUDIO_ADC_MIC_0;
    adc_hdl.capless_param.mic_trim_ain[0] = TCFG_ADC0_AIN_SEL;
    adc_hdl.capless_param.mic_trim_bias[0] = TCFG_ADC0_BIAS_SEL;
#endif
#if (TCFG_MC_BIAS_AUTO_ADJUST == MC_BIAS_ADJUST_ONE)
    int len = syscfg_read(CFG_MC_BIAS, &adc_hdl.capless_trim, sizeof(struct mic_capless_trim_result));
    if (len != sizeof(struct mic_capless_trim_result)) {
        ret = audio_mic_bias_adjust(&adc_hdl.capless_trim, &adc_hdl.capless_param);
        if (ret == 0) {
            syscfg_write(CFG_MC_BIAS, &adc_hdl.capless_trim, sizeof(struct mic_capless_trim_result));
        }
    }
#elif (TCFG_MC_BIAS_AUTO_ADJUST == MC_BIAS_ADJUST_ALWAYS)
    ret = audio_mic_bias_adjust(&adc_hdl.capless_trim, &adc_hdl.capless_param);
    if (ret == 0) {
        syscfg_write(CFG_MC_BIAS, &adc_hdl.capless_trim, sizeof(struct mic_capless_trim_result));
    }
#endif
    adc_platform_cfg_table[0].mic_bias_rsel = adc_hdl.capless_trim.bias_rsel0;
    printf("BIAS_RSEL: %d\n", adc_hdl.capless_trim.bias_rsel0);
#endif

    /*
     * 放到 trim 之后再初始化 ESCO ADC 配置:
     * audio_adc_file_init() 会把 adc_platform_cfg_table 拷贝到 esco_adc_f,
     * 这样通话/ESCO 拿到的就是 trim 后的 RSEL.
     */
    audio_adc_file_init();

#if TCFG_AUDIO_LINEIN_ENABLE
    audio_linein_file_init(linein_platform_cfg_table);
#endif/*TCFG_AUDIO_LINEIN_ENABLE*/

#if TCFG_AUDIO_FM_ENABLE
    audio_fm_file_init();
#endif

#if TCFG_SPDIF_ENABLE
    audio_spdif_file_init();
#endif
}

static void wl_audio_clk_on(void)
{
    //aud clk
    SFR(JL_LSBCLK->PRP_CON2, 0, 3, 1); //ass_clk=?，0:0 l:std 48m 2:lsb clk 3:pat clk
    SFR(JL_LSBCLK->PRP_CON2, 4, 1, 1); // ass reg rsth

    //bt clk
#if TCFG_APP_FM_EMITTER_EN && TCFG_FM_EMITTER_INSIDE_ENABLE
    SFR(JL_LSBCLK->PRP_CON3, 0, 3, 2); //wl_clk 选择 pat_clk
#else
    SFR(JL_LSBCLK->PRP_CON3, 0, 3, 0);
#endif
    SFR(JL_LSBCLK->PRP_CON3, 8, 1, 1);
    // ... audio clk enable ...
    SFR(JL_AUD->AUD_CON0,  0,  1,  1);      // aud_rsten
    udelay(100);
    SFR(JL_WL_AUD->CON0, 0, 1, 1); //wl_adu_clken
}

#ifdef BT_DUT_DAC_INTERFERE
static void write_dac(void *p)
{
    printf("audio_dac_demo_open\n");
    audio_dac_demo_open();
}
#endif

void audio_interfere_bt_dut(void)
{
#ifdef BT_DUT_ADC_INTERFERE
    printf("audio_adc_mic_demo_open\n");
    audio_adc_mic_demo_open(0b0001, 3, 44100, 0);
#endif

#ifdef BT_DUT_DAC_INTERFERE
    os_task_create(write_dac, NULL, 7, 128, 128, "dac_test_task");
#endif
}

/*audio初始化过程不进入低功耗*/
static u8 audio_init_complete(void)
{
    if (!__this->audio_inited) {
        return 0;
    }
    return 1;
}
REGISTER_LP_TARGET(audio_init_lp_target) = {
    .name = "audio_dec_init",
    .is_idle = audio_init_complete,
};

/*audio模块初始化*/
static int audio_init()
{
    puts("audio_init\n");
    struct volume_mixer vol_mixer = {
        .hw_dvol_max = dac_dvol_max_query,
    };
    audio_volume_mixer_init(&vol_mixer);
#if (TCFG_DAC_NODE_ENABLE || TCFG_AUDIO_DAC_IO_ENABLE || TCFG_AUDIO_ADC_ENABLE)
    audio_common_initcall();
#endif
    wl_audio_clk_on();

    media_rom_init();
    audio_general_init();

    audio_input_initcall();
#if TCFG_DAC_NODE_ENABLE
    audio_dac_initcall();
#elif (defined(TCFG_AUDIO_DAC_IO_ENABLE) && TCFG_AUDIO_DAC_IO_ENABLE)
    audio_dac_io_initcall();
#endif
#if (defined(TCFG_AUDIO_DAC_POWER_ON_AT_SETUP) && TCFG_AUDIO_DAC_POWER_ON_AT_SETUP && TCFG_DAC_NODE_ENABLE)
    audio_dac_try_power_on(&dac_hdl);
#endif

#ifndef AUDIO_SPDIF_TX_IO
#define AUDIO_SPDIF_TX_IO    IO_PORTA_09   //SPDIF TX IO
#endif
#if TCFG_SPDIF_MASTER_NODE_ENABLE
    SPDIF_MASTER_PARM	spdif_master_cfg;
    spdif_master_cfg.tx_io = AUDIO_SPDIF_TX_IO;
    spdif_master_cfg.bit_width = audio_general_out_dev_bit_width();
    spdif_master_out_init(&spdif_hdl, &spdif_master_cfg);
#endif

#if TCFG_AUDIO_DUT_ENABLE
    audio_dut_init();
#endif /*TCFG_AUDIO_DUT_ENABLE*/

#if TCFG_EQ_ENABLE
    audio_eq_lib_init(AUDIO_EQ_MAX_SECTION);
#endif

    if (config_sync_msg_latch_en) {
        sync_msg_init(SYNC_MSG_NETWORK_EDR);

    }

    audio_interfere_bt_dut();

#if TCFG_SMART_VOICE_ENABLE
    audio_smart_voice_detect_init(NULL);
#endif /* #if TCFG_SMART_VOICE_ENABLE */

    audio_local_time_init();
    __this->audio_inited = 1;
    puts("audio_init succ\n");
    return 0;
}
platform_initcall(audio_init);

static void audio_uninit()
{
#if TCFG_DAC_NODE_ENABLE
    audio_dac_close(&dac_hdl);
#endif
}
platform_uninitcall(audio_uninit);

/*关闭audio相关模块使能*/
void audio_disable_all(void)
{
    //DAC:DACEN
    /* JL_AUDIO->DAC_CON &= ~BIT(4); */
    //ADC:ADCEN
    JL_AUDADC->ADC_CON0 &= ~BIT(4);
    //EQ:
    /* JL_EQ->CON0 &= ~BIT(1); */
    //FFT:
    /* JL_FFT->CON = BIT(1);//置1强制关闭模块，不管是否已经运算完成 */
#if TCFG_DAC_NODE_ENABLE
    audio_dac_close(&dac_hdl);
#endif
}

REGISTER_UPDATE_TARGET(audio_update_target) = {
    .name = "audio",
    .driver_close = audio_disable_all,
};

//BR29:定义空函数防止编译错误
void mic_capless_trim_init(int update)
{
    printf("%s\n", __func__);
}

