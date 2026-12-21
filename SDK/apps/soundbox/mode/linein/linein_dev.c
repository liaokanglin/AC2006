#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".linein_dev.data.bss")
#pragma data_seg(".linein_dev.data")
#pragma const_seg(".linein_dev.text.const")
#pragma code_seg(".linein_dev.text")
#endif

/*************************************************************
  此文件函数主要是linein 插入检测

  支持和sd卡 io复用检测
 **************************************************************/

#include "app_config.h"
#include "system/event.h"
#include "system/init.h"
#include "system/timer.h"
#include "asm/power_interface.h"
#include "gpadc.h"
#include "linein.h"
#include "linein_dev.h"
#include "gpio.h"
#include "asm/sdmmc.h"
#include "app_msg.h"
#include "linein_file.h"
#include "gpio_config.h"
#include "resource_multiplex.h"

#if TCFG_APP_LINEIN_EN

#define LINEIN_STU_HOLD		0
#define LINEIN_STU_ON		1
#define LINEIN_STU_OFF		2

__attribute__((weak))
u32 adc_occupy_run()
{
    return 0;
}
__attribute__((weak))
u32 adc_get_occupy_value()
{
    return 0;
}
__attribute__((weak))
void adc_exit_occupy_mode()
{

}
__attribute__((weak))
void adc_enter_occupy_mode(u32 ch)
{

}
static struct linein_dev_opr linein_dev_hdl = {0};
#define __this 	(&linein_dev_hdl)

/*----------------------------------------------------------------------------*/
/*@brief   获取linein是否在线
  @param
  @return  1:在线 0：不在线
  @note    app通过这个接口判断linein是否在线
 */
/*----------------------------------------------------------------------------*/
u8 linein_is_online(void)
{
#if ((defined TCFG_LINEIN_DETECT_ENABLE) && (TCFG_LINEIN_DETECT_ENABLE == 0))
    return 1;
#else
    return __this->online;
#endif//TCFG_LINEIN_DETECT_ENABLE

}

/*----------------------------------------------------------------------------*/
/*@brief   设置inein是否在线
  @param    1:在线 0：不在线
  @return  null
  @note    检测驱动通过这个接口判断linein是否在线
 */
/*----------------------------------------------------------------------------*/
void linein_set_online(u8 online)
{
    __this->online = !!online;
}

/*----------------------------------------------------------------------------*/
/*@brief   发布设备上下线消息
  @param    上下线消息
 */
/*----------------------------------------------------------------------------*/
void linein_event_notify(u8 arg)
{
    int msg[2];

    msg[0] = (u32)DEVICE_EVENT_FROM_LINEIN;
    if (arg == DEVICE_EVENT_IN) {
        msg[1] = DEVICE_EVENT_IN;
    } else if (arg == DEVICE_EVENT_OUT) {
        msg[1] = DEVICE_EVENT_OUT;
    } else {
        return ;
    }

#if (TCFG_DEV_MANAGER_ENABLE)
    os_taskq_post_type("dev_mg", MSG_FROM_DEVICE, 2, msg);
#else
    os_taskq_post_type("app_core", MSG_FROM_DEVICE, 2, msg);
#endif
}

/*----------------------------------------------------------------------------*/
/*@brief   检测前使能io
  @param    null
  @return  null
  @note    检测驱动检测前使能io ，检测完成后设为高阻 可以节约功耗
  (io检测、sd复用ad检测动态使用，单独ad检测不动态修改)
 */
/*----------------------------------------------------------------------------*/
static void linein_io_start(void)
{
    /* printf("<<<linein_io_start\n"); */
    struct linein_dev_data *linein_dev = (struct linein_dev_data *)__this->dev;
    /* if (__this->init) { */
    /*     return ; */
    /* } */
    /* __this->init = 1; */

    if (linein_dev->source_port < IO_PORT_MAX) {
        gpio_disable_function(IO_PORT_SPILT(linein_dev->source_port), PORT_FUNC_NULL);
        gpio_set_mode(IO_PORT_SPILT(linein_dev->source_port), PORT_OUTPUT_HIGH);
        udelay(30); // 为了IO驱动拉取稳定高电平
    }

    gpio_disable_function(IO_PORT_SPILT(linein_dev->port), PORT_FUNC_NULL);
    if (linein_dev->down) {
        gpio_set_mode(IO_PORT_SPILT(linein_dev->port), PORT_INPUT_PULLDOWN_10K);
    } else if (linein_dev->up) {
        gpio_set_mode(IO_PORT_SPILT(linein_dev->port), PORT_INPUT_PULLUP_10K);
    } else {
        gpio_set_mode(IO_PORT_SPILT(linein_dev->port), PORT_INPUT_FLOATING);
    }
    if (linein_dev->ad_channel == (u32)NO_CONFIG_PORT) {
    } else {
        gpio_set_function(IO_PORT_SPILT(linein_dev->port), PORT_FUNC_GPADC);
    }
}

/*----------------------------------------------------------------------------*/
/*@brief   检测完成关闭使能io
  @param    null
  @return  null
  @note    检测驱动检测前使能io ，检测完成后设为高阻 可以节约功耗
  (io检测、sd复用ad检测动态使用，单独ad检测不动态修改)
 */
/*----------------------------------------------------------------------------*/
static void linein_io_stop(void)
{
    /* printf("<<<linein_io_stop\n"); */
    struct linein_dev_data *linein_dev = (struct linein_dev_data *)__this->dev;
    /* if (!__this->init) { */
    /*     return ; */
    /* } */
    /* __this->init = 0; */
    gpio_set_mode(IO_PORT_SPILT(linein_dev->port), PORT_HIGHZ);
    gpio_set_drive_strength(linein_dev->port / 16, BIT(linein_dev->port % 16), PORT_DRIVE_STRENGT_2p4mA);

    if (linein_dev->source_port < IO_PORT_MAX) {
        gpio_set_mode(IO_PORT_SPILT(linein_dev->source_port), PORT_HIGHZ);
    }
}

/*----------------------------------------------------------------------------*/
/*@brief   检测是否在线
  @param    驱动句柄
  @return    1:有设备插入 0：没有设备插入
  @note    检测驱动检测前使能io ，检测完成后设为高阻 可以节约功耗
  (io检测、sd复用ad检测动态使用，单独ad检测不动态修改)
 */
/*----------------------------------------------------------------------------*/
static int linein_sample_detect(void *arg)
{
    struct linein_dev_data *linein_dev = (struct linein_dev_data *)arg;
    u8 cur_stu;

    if (linein_dev->ad_channel == (u32)NO_CONFIG_PORT) {
        linein_io_start();
        cur_stu = gpio_read(linein_dev->port) ? false : true;
        linein_io_stop();
        if (!linein_dev->up) {
            cur_stu	= !cur_stu;
        }
    } else {
        cur_stu = adc_get_voltage(linein_dev->ad_channel) > linein_dev->ad_vol * 10 ? false : true;
        /* printf("<%d> <%d> \n", adc_get_voltage(linein_dev->ad_channel), cur_stu); */
    }
    /* putchar('A' + cur_stu); */
    return cur_stu;
}

/*----------------------------------------------------------------------------*/
/*@brief   sd cmd 复用检测是否在线
  @param    驱动句柄
  @return    1:有设备插入 0：没有设备插入
  @note    检测驱动检测前使能io ，检测完成后设为高阻 可以节约功耗
  (io检测、sd复用ad检测动态使用，单独ad检测不动态修改)
 */
/*----------------------------------------------------------------------------*/
void linein_sample_mult(void *arg)
{
    struct linein_dev_data *linein_dev = (struct linein_dev_data *)arg;
    linein_io_start();
    if (linein_dev->ad_channel == (u32)NO_CONFIG_PORT) {
        __this->dect_io_stu = gpio_read(linein_dev->port) ? false : true;
    } else {
        u16 ad_value = adc_get_value_blocking(linein_dev->ad_channel);
        printf("linein ad: %d ", ad_value);

        // 1. 异常低值过滤（TF卡插入过程的极端值）
        if ((linein_dev->ad_vol > 100) && (ad_value < (linein_dev->ad_vol - 100))) {
            // 异常值：保持 dect_io_stu，清零双方计数（防突变回异常后再突变）
            __this->insert_confirm_cnt = 0;
            __this->remove_confirm_cnt = 0;
            return;
        }

        if (ad_value <= linein_dev->ad_vol) {
            // 当前在阈值下（可能插入）

            if (__this->remove_confirm_cnt > 0) {
                // 之前在确认拔出，现在突然低于阈值 → 干扰/突变
                // 清零拔出计数，但保留插入计数继续累加（如果已在确认中）
                __this->remove_confirm_cnt = 0;
            }

            if (__this->insert_confirm_cnt < LINEIN_DETECT_CNT) {
                __this->insert_confirm_cnt++;
                return;  // 未确认，保持状态
            }

            // 连续确认达阈值
            __this->dect_io_stu = true;
            __this->remove_confirm_cnt = 0;  // 为下次拔出准备

        } else {
            // 当前在阈值上（可能拔出）

            if (__this->insert_confirm_cnt > 0) {
                // 之前在确认插入，现在突然高于阈值 → 干扰/突变
                __this->insert_confirm_cnt = 0;
            }

            if (__this->remove_confirm_cnt < LINEIN_DETECT_CNT) {
                __this->remove_confirm_cnt++;
                return;  // 未确认，保持状态
            }

            // 连续确认达阈值
            __this->dect_io_stu = false;
            __this->insert_confirm_cnt = 0;  // 为下次插入准备
        }
    }
}

/*----------------------------------------------------------------------------*/
/*@brief   注册的定时器回调检测函数
  @param    驱动句柄
  @return    null
  @note    定时进行检测
 */
/*----------------------------------------------------------------------------*/
static void linein_detect(void *arg)
{
    int cur_stu;
    extern u8 bt_trim_status_get();
    if (bt_trim_status_get()) {
        sys_timer_modify(__this->timer, 50);//bt trim 延后检测
        return;
    }

    if ((__this->dect_io_mux) || (__this->source_io_mux)) {
        src_mux_cbfunc_info cbfunc_info;
        cbfunc_info.cbfunc_mode = 1;//只执行1次
        cbfunc_info.cbfunc_owner = (u32)__this;
        cbfunc_info.cbfunc = (void *)linein_sample_mult;
        cbfunc_info.cbfunc_arg = arg;
        u32 requester = (u32)__this;
        int err = resource_multiplex_check_request(__this->dev->port, requester, FORGO_WHEN_RESOURCE_BUSY, NULL);
        if (err) {
            if (!__this->source_io_mux) {
                resource_multiplex_register_post_cbfunc(__this->dev->port, &cbfunc_info);
            }
        } else {
            if (__this->source_io_mux) {
                err = resource_multiplex_check_request(__this->dev->source_port, requester, FORGO_WHEN_RESOURCE_BUSY, NULL);
                if (err == 0) {
                    linein_sample_mult(arg);
                    resource_multiplex_free(__this->dev->source_port, requester);
                }
            } else {
                linein_sample_mult(arg);
            }
            resource_multiplex_free(__this->dev->port, requester);
        }
        cur_stu = __this->dect_io_stu;
    } else {
        cur_stu = linein_sample_detect(arg);
    }

    if (cur_stu != __this->stu) {
        __this->stu = cur_stu;
        __this->cnt = 0;
        sys_timer_modify(__this->timer, 33);
    } else {
        __this->cnt ++;
    }

    if (__this->cnt < LINEIN_DETECT_CNT) {//滤波计算
        return;
    } else if (__this->cnt == LINEIN_DETECT_CNT) {
        sys_timer_modify(__this->timer, 355);
    } else {
        __this->cnt = LINEIN_DETECT_CNT;
    }

    /* putchar(cur_stu); */

    if ((linein_is_online()) && (!__this->stu)) {
        linein_set_online(false);
        linein_event_notify(DEVICE_EVENT_OUT);//发布下线消息
    } else if ((!linein_is_online()) && (__this->stu)) {
        linein_set_online(true);
        linein_event_notify(DEVICE_EVENT_IN);//发布上线消息
    }
    return;
}

void linein_detect_timer_add()
{
    if (!__this || !(__this->dev)) {
        return;
    }
    if (__this->timer == 0) {
        __this->timer = sys_timer_add(__this->dev, linein_detect, 500);
    }
}
void linein_detect_timer_del()
{
    if (__this && __this->timer) {
        sys_timer_del(__this->timer);
        __this->timer = 0;
    }
}

static int linein_driver_init(const struct dev_node *node,  void *arg)
{
    struct linein_dev_data *linein_dev = (struct linein_dev_data *)arg;
    if (!linein_dev->enable) {
        linein_set_online(true);
        return 0;
    }
#if TCFG_LINEIN_DETECT_ENABLE == 0
    linein_set_online(true);//没有配置detcct 默认在线
    return 0;
#else
    linein_dev->port    =  TCFG_LINEIN_DETECT_IO;
#ifdef TCFG_LINEIN_DETECT_COM_IO
    linein_dev->source_port    =  TCFG_LINEIN_DETECT_COM_IO;
#else
    linein_dev->source_port    =  NO_CONFIG_PORT;
#endif
    linein_dev->up      =  TCFG_LINEIN_DETECT_PULL_UP_ENABLE;
    linein_dev->down    =  TCFG_LINEIN_DETECT_PULL_DOWN_ENABLE;
#if TCFG_LINEIN_AD_DETECT_ENABLE
    linein_dev->ad_channel = adc_io2ch(linein_dev->port);
    linein_dev->ad_vol = (TCFG_LINEIN_AD_DETECT_VALUE  * 1000 / 330) * 1023 / 1000;
#endif

    if (linein_dev->port == (u8)NO_CONFIG_PORT) {
        linein_set_online(true);//配置的io 不在范围 ，默认在线
        return 0;
    }
    linein_set_online(false);

    __this->source_io_mux = 0;
    if (linein_dev->source_port < IO_PORT_MAX) {
        __this->source_io_mux = resource_multiplex_is_registered(linein_dev->source_port);
    }

    __this->dect_io_mux = resource_multiplex_is_registered(linein_dev->port);
    if ((__this->dect_io_mux) || (__this->source_io_mux)) {
    } else {
        if (linein_dev->ad_channel != (u32)NO_CONFIG_PORT) {
            linein_io_start();//初始化io
            adc_add_sample_ch(linein_dev->ad_channel);
        }
    }

    __this->insert_confirm_cnt = 0;
    __this->remove_confirm_cnt = 0;

    __this->dev = linein_dev;
    __this->timer = sys_timer_add(arg, linein_detect, 500);
#endif
    return 0;
}

const struct device_operations linein_dev_ops = {
    .init = linein_driver_init,
};

/*----------------------------------------------------------------------------*/
/*@brief   注册的定功耗检测函数
  @param
  @return    null
  @note   用于防止检测一次未完成进入了低功耗
 */
/*----------------------------------------------------------------------------*/
static u8 linein_dev_idle_query(void)
{
    return !__this->active;
}

REGISTER_LP_TARGET(linein_dev_lp_target) = {
    .name = "linein_dev",
    .is_idle = linein_dev_idle_query,
};

#endif
