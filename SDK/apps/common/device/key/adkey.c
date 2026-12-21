#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".adkey.data.bss")
#pragma data_seg(".adkey.data")
#pragma const_seg(".adkey.text.const")
#pragma code_seg(".adkey.text")
#endif
#include "key_driver.h"
#include "adkey.h"
#include "gpio.h"
#include "app_config.h"
#include "asm/power_interface.h"
#include "power/power_manage.h"
#include "system/init.h"

#include "linein_dev.h"
#include "resource_multiplex.h"

#if TCFG_ADKEY_ENABLE

static const struct adkey_platform_data *__this = NULL;
static u32 adkey_io_mux;
static u32 adkey_scan_timer;
static u32 adkey_mux_ad_val;
extern const u8 adc_data_res;

//按键驱动扫描参数列表
struct key_driver_para adkey_scan_param = {
    .last_key 		  = NO_KEY,  		//上一次get_value按键值, 初始化为NO_KEY;
    .key_type		  = KEY_DRIVER_TYPE_AD,
    .filter_time  	  = 4,				//按键消抖延时;
    .long_time 		  = 75,  			//按键判定长按数量
    .hold_time 		  = (75 + 15),  	//按键判定HOLD数量
    .click_delay_time = 20,				//按键被抬起后等待连击延时数量
    .scan_time 	  	  = 10,				//按键扫描频率, 单位: ms
};



static void adkey_ch_sample(void *priv)
{
    gpio_disable_function(IO_PORT_SPILT(__this->adkey_pin), PORT_FUNC_NULL);
    if (__this->extern_up_en) {
        gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_FLOATING);
    } else {
        gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_OUTPUT_HIGH);
        udelay(10);
        if (adkey_io_mux && __this->pull_up_value != 2000) {
            y_printf("[warm]%s : In cases of ADKEY signal multiplexing, it is recommended to adopt a 200 kΩ pull-up resistor.", __func__);
        }

        switch (__this->pull_up_value) {
        case 50:
            gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_PULLUP_5K);
            break;
        case 100:
            gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_PULLUP_10K);
            break;
        case 2000:
            gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_PULLUP_200K);
            break;
        default:
            r_printf("[error]%s : please check this configuration!!!", __func__);
            break;
        }
    }
    gpio_set_function(IO_PORT_SPILT(__this->adkey_pin), PORT_FUNC_GPADC);
    adkey_mux_ad_val = adc_get_value_blocking(__this->ad_channel);
    //printf("adkey ad: %d", adkey_mux_ad_val);
}

static void adkey_scan_request(void *priv)
{
    src_mux_cbfunc_info cbfunc_info;
    cbfunc_info.cbfunc_mode = 1;//只执行1次
    cbfunc_info.cbfunc_owner = (u32)__this;
    cbfunc_info.cbfunc = (void *)adkey_ch_sample;
    cbfunc_info.cbfunc_arg = NULL;
    u32 requester = (u32)__this;
    int err = resource_multiplex_check_request(__this->adkey_pin, requester, FORGO_WHEN_RESOURCE_BUSY, NULL);
    if (err) {
        resource_multiplex_register_post_cbfunc(__this->adkey_pin, &cbfunc_info);
        return;
    }
    adkey_ch_sample(NULL);
    resource_multiplex_free(__this->adkey_pin, requester);
}

AT(.adkey.text.cache.L2)
u8 ad_get_key_index(void)
{
    u8 i;
    u16 ad_data;

    if (!__this->enable) {
        return 0xff;
    }

    if (adkey_io_mux) {
        ad_data = adkey_mux_ad_val;
    } else {
        /* ad_data = adc_get_voltage(__this->ad_channel); */
        ad_data = adc_get_value_blocking(__this->ad_channel);
    }

    for (i = 0; i < CONFIG_ADKEY_MAX_NUM; i++) {
        if ((ad_data <= __this->ad_value[i]) && (__this->ad_value[i] < (BIT(adc_data_res) - 1))) {
            return i;
        }
    }
    return 0xff;
}

AT(.adkey.text.cache.L2)
u8 ad_get_key_value(void)
{
    u8 i;
    u16 ad_data;

    if (!__this->enable) {
        return NO_KEY;
    }

    if (adkey_io_mux) {
        ad_data = adkey_mux_ad_val;
    } else {
        /* ad_data = adc_get_voltage(__this->ad_channel); */
        ad_data = adc_get_value(__this->ad_channel);
    }
    // printf("ad_value = %d\n",ad_data);
    for (i = 0; i < CONFIG_ADKEY_MAX_NUM; i++) {
        if ((ad_data <= __this->ad_value[i]) && (__this->ad_value[i] < (BIT(adc_data_res) - 1))) {
            // printf("ad_value = %d\n", __this->key_value[i]);
            return __this->key_value[i];
        }
    }
    return NO_KEY;
}

__attribute__((weak))
const struct adkey_platform_data *get_adkey_platform_data()
{
    return NULL;
}

int adkey_init(void)
{
    __this = get_adkey_platform_data();

    if (!__this) {
        return -EINVAL;
    }

    if (!__this->enable) {
        return KEY_NOT_SUPPORT;
    }

    adkey_io_mux = resource_multiplex_is_registered(__this->adkey_pin);
    if (adkey_io_mux) {
        adkey_scan_timer = sys_s_hi_timer_add(NULL, adkey_scan_request, 13);
    } else {
        adc_add_sample_ch(__this->ad_channel);          //注意：初始化AD_KEY之前，先初始化ADC
        if (__this->extern_up_en) {
            gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_FLOATING);
        } else {
            if (adkey_io_mux && __this->pull_up_value != 2000) {
                y_printf("[warm]%s : In cases of ADKEY signal multiplexing, it is recommended to adopt a 200 kΩ pull-up resistor.", __func__);
            }

            switch (__this->pull_up_value) {
            case 50:
                gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_PULLUP_5K);
                break;
            case 100:
                gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_PULLUP_10K);
                break;
            case 2000:
                gpio_set_mode(IO_PORT_SPILT(__this->adkey_pin), PORT_INPUT_PULLUP_200K);
                break;
            default:
                // 保留原值或做错误处理
                r_printf("[error]%s : please check this configuration!!!", __func__);
                ASSERT(0);
                break;
            }
        }
        gpio_set_function(IO_PORT_SPILT(__this->adkey_pin), PORT_FUNC_GPADC);
    }

    if (__this->long_press_enable) {
        gpio_longpress_pin0_reset_config(__this->adkey_pin, 0, __this->long_press_time,  1,  PORT_KEEP_STATE, 0);
    }

    return 0;
}

REGISTER_KEY_OPS(adkey) = {
    .idle_query_en    = 1,
    .param            = &adkey_scan_param,
    .get_value        = ad_get_key_value,
    .key_init         = adkey_init,
};

static u8 adkey_sleep_enter(void)
{
    //进入低功耗打开唤醒
    p33_io_wakeup_enable(__this->adkey_pin, 1);
    return 0;
}

static u8 adkey_sleep_exit(void)
{
    //退出低功耗打开唤醒
    p33_io_wakeup_enable(__this->adkey_pin, 0);
    return 0;
}

SLEEP_TARGET_REGISTER(adkey_pdown_tag) = {
    .name = "adkey",
    .enter = adkey_sleep_enter,
    .exit = adkey_sleep_exit,
};

static void adkey_soff_enter(void)
{
    //软关机前打开唤醒使能
    p33_io_wakeup_enable(__this->adkey_pin, 1);
}

platform_uninitcall(adkey_soff_enter);
#endif  /* #if TCFG_ADKEY_ENABLE */



