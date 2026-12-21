#include "sdk_config.h"
#include "PA_controller_demo.h"
#include "generic/typedef.h"
#include "app_main.h"
#include "gpio.h"
#include "timer.h"
#include "tone_player.h"
#include "app_le_connected.h"
#include "app_le_broadcast.h"
#include "audio_config_def.h"
#include "audio_config.h"
#include "fm_api.h"
#include "linein.h"

#if TCFG_PA_CONTROL_EN

#if TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_IO
#define AB_D_CONTROL_PORT		    TCFG_PA_D2AB_CONTROL_PORT
#define AB_UMUTE()             gpio_set_mode(IO_PORT_SPILT(TCFG_PA_MUTE_IO), PORT_INPUT_PULLUP_10K)
#define D_UMUTE()             gpio_set_mode(IO_PORT_SPILT(TCFG_PA_MUTE_IO), PORT_OUTPUT_HIGH)
#elif TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_PWM
#define PWM_TO_AB_DELAY_TIME        TCFG_PWM_TO_AB_DELAY_TIME//110// 25
#define IO_HIGH()               gpio_set_mode(IO_PORT_SPILT(TCFG_PA_MUTE_IO), PORT_OUTPUT_HIGH)
#define IO_LOW()                gpio_set_mode(IO_PORT_SPILT(TCFG_PA_MUTE_IO), PORT_OUTPUT_LOW)
#endif

#define 	USER_ON				1
#define 	USER_OFF			0

#define AB_D_MUTE()              gpio_set_mode(IO_PORT_SPILT(TCFG_PA_MUTE_IO), PORT_OUTPUT_LOW)


static int user_scan_PA_timer = 0;
static int mute_change_flag = FALSE;
static u8 user_scan_PA_stop = 0;

void pa_mute(void)
{
    AB_D_MUTE();
#if TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_PWM
    mute_change_flag = FALSE;
#endif
}
void pa_umute(void)
{
#if TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_IO
    if (app_get_current_mode()->name == APP_MODE_FM) {
        AB_UMUTE();
    } else {
        D_UMUTE();
    }
#elif TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_PWM
    if (mute_change_flag == TRUE) { //防止重复发送脉冲导致判断出错
        return;
    }
    if (app_get_current_mode()->name == APP_MODE_FM) { //以LTK5313为例

        local_irq_disable();
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();


        local_irq_enable();
    } else {

        local_irq_disable();

        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();
        udelay(10);

        IO_LOW();
        udelay(10);
        IO_HIGH();

        local_irq_enable();
    }
    mute_change_flag = TRUE;
#endif
}

static void fm_PA_D2AB_umute_deal(void *priv)
{
    pa_umute();
    user_PA_scan_enable();
}

void fm_PA_D2AB(void)
{
#if TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_IO
    AB_UMUTE();
#elif TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_PWM
    user_PA_scan_disable();
    pa_mute();
    sys_timeout_add(NULL, fm_PA_D2AB_umute_deal, PWM_TO_AB_DELAY_TIME);
#endif
}

void fm_PA_AB2D(void)
{
#if TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_IO
    D_UMUTE();
#elif TCFG_D2AB_CONTROL_TYPE == D2AB_CONTROL_PWM

    user_PA_scan_disable();
    pa_mute();
    sys_timeout_add(NULL, fm_PA_D2AB_umute_deal, PWM_TO_AB_DELAY_TIME);

#endif
}

AT(.volatile_ram_code)
static void juda_mute_con_deal(void *priv)
{
    u8 cur_mute_sta = USER_ON;
    static u8 pre_mute_sta = USER_ON;

    if (user_scan_PA_stop && user_scan_PA_timer) {
        sys_hi_timer_del(user_scan_PA_timer);
        user_scan_PA_timer = 0;
        return;
    }

    if (app_get_current_mode()->name == APP_MODE_FM) {
#if TCFG_APP_FM_EN
        if (fm_get_fm_dev_mute()) {
            cur_mute_sta = USER_ON;
        } else
#endif
        {
            cur_mute_sta = USER_OFF;
        }
    } else if (tone_player_runing()) {
        cur_mute_sta = USER_OFF;
#if (LEA_CIG_CENTRAL_EN || LEA_CIG_PERIPHERAL_EN)
    } else if (get_connected_cis_num()) {
        cur_mute_sta = USER_OFF;
#elif (LEA_BIG_CTRLER_TX_EN || LEA_BIG_CTRLER_RX_EN)
    } else if (get_bis_connected_num()) {
        cur_mute_sta = USER_OFF;
#endif
    } else if (!app_audio_get_volume(APP_AUDIO_STATE_MUSIC)) {
        cur_mute_sta = USER_ON;
    } else if (app_get_current_mode()->name == APP_MODE_IDLE) {
        cur_mute_sta = USER_ON;
    } else if (app_get_current_mode()->name == APP_MODE_BT) {
        if (bt_get_call_status() != BT_CALL_HANGUP || bt_a2dp_get_status() == BT_MUSIC_STATUS_STARTING) {
            cur_mute_sta = USER_OFF;
        } else {
            cur_mute_sta = USER_ON;
        }
    } else if (app_get_current_mode()->name == APP_MODE_MUSIC) {
#if ((TCFG_UDISK_ENABLE) || (TCFG_SD0_ENABLE) || (TCFG_SD1_ENABLE))
        if (music_file_get_player_status(get_music_file_player()) != FILE_PLAYER_START) {
            cur_mute_sta = USER_ON;
        } else {
            cur_mute_sta = USER_OFF;
        }
#endif
    } else if (app_get_current_mode()->name == APP_MODE_LINEIN) {
#if TCFG_APP_LINEIN_EN
        extern u8 linein_get_status(void);
        if (!linein_get_status()) {
            cur_mute_sta = USER_ON;
        } else
#endif
        {
            cur_mute_sta = USER_OFF;
        }
    } else {
        cur_mute_sta = USER_ON;
    }
    if (pre_mute_sta == cur_mute_sta) {
        if (cur_mute_sta) {
            putchar('M');
        }
        return;
    }
    if (cur_mute_sta) {
        pa_mute();
    } else {
        pa_umute();
    }
    pre_mute_sta = cur_mute_sta;
}

void user_PA_scan_enable(void)
{
    pa_umute();
    user_scan_PA_stop = 0;
    user_scan_PA_timer = sys_hi_timer_add(NULL, juda_mute_con_deal, 10);
}


void user_PA_scan_disable(void)
{
    pa_mute();
    user_scan_PA_stop = 1;
}

#endif
