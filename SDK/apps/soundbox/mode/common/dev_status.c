#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".dev_status.data.bss")
#pragma data_seg(".dev_status.data")
#pragma const_seg(".dev_status.text.const")
#pragma code_seg(".dev_status.text")
#endif
#include "app_main.h"
#include "app_default_msg_handler.h"
#include "dev_status.h"
#include "dev_update.h"
#include "dev_manager.h"
#include "usb/usb_common_def.h"
#include "usb/host/usb_host.h"
#include "usb/usb_task.h"
#include "usb/otg.h"
#include "usb_multiplex.h"
#include "undef_func.h"
#include "app_config.h"
#include "wireless_trans.h"
#include "le_audio_common.h"
#include "resource_multiplex.h"
#include "init.h"

#if RCSP_MODE
#include "rcsp.h"
#endif

usb_dev g_usb_id = (usb_dev) - 1;
//*----------------------------------------------------------------------------*/
/**@brief    设备上线预处理
   @param
   			 event：设备事件
   @return
   @note	 根据特殊情景，这里可以处理一些例如io复用处理
*/
/*----------------------------------------------------------------------------*/
static int dev_manager_add_prepare(int *msg)
{
    char *evt_logo = NULL;
    const char *usb_msg = NULL;
    int ret = 0;
    switch (msg[0]) {
    case DRIVER_EVENT_FROM_SD0:
    case DRIVER_EVENT_FROM_SD1:
    case DRIVER_EVENT_FROM_SD2:
        evt_logo = "udisk0";
        break;
    case DEVICE_EVENT_FROM_OTG:
        evt_logo = "sd0";
        break;
    }
    if (evt_logo) {
#if TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT
        if (dev_online(evt_logo)) {
            if (dev_manager_check_by_logo(evt_logo)) {
                if (!strcmp(evt_logo, "udisk0") && (resource_multiplex_is_registered(IO_PORT_DM)) && (!music_player_runing())) { //U盘正处于枚举过程中,告知IO资源被占用，退出枚举
                    src_mux_cbfunc_info io_mux_cbfunc_info = {
                        .cbfunc_arg = (void *)1,
                        .cbfunc_mode = 1,
                        .cbfunc_owner = (int)dev_manager_add_prepare,
                        .cbfunc = mdelay,
                    };
                    resource_multiplex_register_post_cbfunc(IO_PORT_DM, &io_mux_cbfunc_info);
                }
                dev_manager_unmount(evt_logo);
                music_player_set_interrupted_dev(evt_logo);//由于IO复用的其他设备上线干扰，导致的当前播放设备出现播放错误处理需另行处理
            }
        }
#endif
    }
    return ret;
}
//*----------------------------------------------------------------------------*/
/**@brief    设备上线后处理
   @param
   			 event：设备事件
   			 err：设备上线错误码
   @return
   @note	 根据特殊情景，这里可以处理一些例如io复用处理
*/
/*----------------------------------------------------------------------------*/
static int dev_manager_add_after(int *msg, int err)
{
    int ret = 0;
    char *evt_logo = NULL;
    char *evt_ori_logo = NULL;
    switch (msg[0]) {
    case DRIVER_EVENT_FROM_SD0:
    case DRIVER_EVENT_FROM_SD1:
    case DRIVER_EVENT_FROM_SD2:
        //传入0 sd0 1：sd1
        //mult_sd_online_mount_after(!!(msg[0] - DRIVER_EVENT_FROM_SD0), g_usb_id, err);

        evt_logo = "sd0";
        evt_ori_logo = "udisk0";
        break;
#if TCFG_UDISK_ENABLE
    case DEVICE_EVENT_FROM_OTG:
        evt_logo = "udisk0";
        evt_ori_logo = "sd0";
        break;
#endif
    }
    if (!err) {
        if (evt_logo) {
#if TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT
            app_send_message(APP_MSG_MUSIC_MOUNT_PLAY_START, (int)evt_logo);
#endif
        }
    } else {
        if (evt_ori_logo) {
#if TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT
            if (dev_online(evt_ori_logo)) {
                if (dev_manager_check_by_logo(evt_ori_logo)) {
                    ret = dev_manager_mount(evt_ori_logo);
                    if (!ret) {
                        app_send_message(APP_MSG_MUSIC_MOUNT_PLAY_START, (int)evt_ori_logo);
                    }
                }
            }
#endif
        }
    }

    return ret;
}
//*----------------------------------------------------------------------------*/
/**@brief    设备下线预处理
   @param
   			 event：设备事件
   @return
   @note	 根据特殊情景，这里可以处理一些例如io复用处理
*/
/*----------------------------------------------------------------------------*/
static int dev_manager_del_prepare(int *msg)
{
    int ret = 0;
    switch (msg[0]) {
    case DRIVER_EVENT_FROM_SD0:
    case DRIVER_EVENT_FROM_SD1:
    case DRIVER_EVENT_FROM_SD2:
        break;
#if TCFG_UDISK_ENABLE || TCFG_HOST_AUDIO_ENABLE
    case DEVICE_EVENT_FROM_OTG:
        ///host umount
        break;
#endif
    }
    return ret;
}
//*----------------------------------------------------------------------------*/
/**@brief    设备下线后处理
   @param
   			 event：设备事件
   			 err：设备下线错误码
   @return
   @note	 根据特殊情景，这里可以处理一些例如io复用处理
*/
/*----------------------------------------------------------------------------*/
static int dev_manager_del_after(int *msg, int err)
{
    char *evt_logo = NULL;
    int ret = 0;
    switch (msg[0]) {
    case DRIVER_EVENT_FROM_SD0:
    case DRIVER_EVENT_FROM_SD1:
    case DRIVER_EVENT_FROM_SD2:
        evt_logo = "udisk0";
        break;
    case DEVICE_EVENT_FROM_OTG:
        evt_logo = "sd0";
        break;
    }
    if (evt_logo) {
#if TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT
        /* if (dev_online(evt_logo)) { */
        /*     if (dev_manager_check_by_logo(evt_logo)) { */
        /*         dev_manager_mount(evt_logo); */
        /*     } */
        /* } */
#endif
    }
    return ret;
}



//*----------------------------------------------------------------------------*/
/**@brief    设备事件响应处理
   @param
   			 event：设备事件
   @return
   @note	 设备上线和下线会动态添加到设备管理链表中，
   			 通过dev_manager系列接口可以进行设备操作，例如：例如查找、检查在线等
*/
/*----------------------------------------------------------------------------*/
int dev_status_event_filter(int *msg)
{
    int ret = true;
    int err = 0;
    char *add = NULL;
    char *del = NULL;
    static u32 sdx_mount_err_cnt = 0;
    switch (msg[0]) {
    case DRIVER_EVENT_FROM_SD0:
    case DRIVER_EVENT_FROM_SD1:
    case DRIVER_EVENT_FROM_SD2:
        printf("DEVICE_EVENT_FROM_SD%d\n", msg[0] - DRIVER_EVENT_FROM_SD0);
#if TCFG_USB_SLAVE_ENABLE
        if (usb_otg_online(0) == OTG_STATE_SLAVE_MODE ||
            usb_otg_online(0) == OTG_STATE_SLAVE_WAIT_CONFIRMATION) {
            if (resource_multiplex_is_registered(IO_PORT_DM)) {
                //复用情况下，usb在线需要拦截SD卡上下线消息
                //不管软件有没有打开usb，只要usb线还连着，都会扯住SD卡，以致
                //SD卡都会失败，拔掉线才允许响应SD卡上下线事件
                ret = false;
                break;
            }
        }
#endif
        if (msg[1] == DEVICE_EVENT_IN) {
            ///上线处理, 设备管理挂载
            printf("DEVICE_EVENT_IN\n");
            add = (char *)msg[2];
        } else {
            ///下线处理,设备管理卸载
            printf("DEVICE_EVENT_OUT\n");
            del = (char *)msg[2];
        }
        break;
#if TCFG_UDISK_ENABLE
    case DEVICE_EVENT_FROM_OTG:
        char *usb_msg = (char *)msg[2];
        printf("DEVICE_EVENT_FROM_OTG %s\n", usb_msg);
        g_usb_id = usb_msg[2] - '0';
        if (usb_msg[0] == 'h') {
            ///是host, 准备挂载设备, usb host mount/umout
            if (msg[1] == DEVICE_EVENT_IN) {
                ///加入到设备管理列表
                printf("DEVICE_EVENT_IN\n");
                add = "udisk0";
            } else {
                printf("DEVICE_EVENT_OUT\n");
                del = "udisk0";
            }
        }
        break;
#endif
    default:
        ret = false;
        break;
    }

#if TCFG_DEV_MANAGER_ENABLE
    ////dev manager add/del操作
    if (add) {
        err = dev_manager_add_prepare(msg);
        if (!err) {
            err = dev_manager_add(add);
#if TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT
            //修复复用问题：复用的情况下，拔下U盘后快速插上SD卡，此时小机音乐模式是暂停状态，拔下SD卡后还是处于音乐模式. 原因如下：
            //复用的情况下，拔下U盘会先推一个下线的消息，但是消息还没执行时又插上了SD卡，又推了一个SD卡online消息；
            //应用层先响应U盘offline消息：卸载U盘文件系统，再dev_online("sd0")判断是否要重新挂载SD卡文件系统，dev_online成功挂载返回1。
            //然后应用层再响应SD卡上线的消息，挂载文件系统，但此前挂载了一次，所以这次的dev_manager_add 就返回了DEV_MANAGER_ADD_IN_LIST_AREADY.
            //这里需要将这个值再赋值为成功也就是 0，才能推APP_MSG_MUSIC_MOUNT_PLAY_START消息通知music模式.
            if (err == DEV_MANAGER_ADD_IN_LIST_AREADY) {
                printf("dev_manager_add err:%d, %s, %d, set err = 0\n", err, __func__, __LINE__);
                err = 0;
            }
#endif
            if (!err) {
                sdx_mount_err_cnt = 0;
                //如果是u盘和SD卡复用，  保证usb枚举的时候解码是停止的
#if (TCFG_APP_MUSIC_EN && TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT == 0)
                music_task_dev_online_start(add);
#endif
#if (TCFG_DEV_UPDATE_IF_NOFILE_ENABLE == 0 && TCFG_UPDATE_STORAGE_DEV_EN)
                if (app_in_mode(APP_MODE_PC) == false) {
                    ///检查设备升级
                    dev_update_check(add);
                }
#endif/* TCFG_DEV_UPDATE_IF_NOFILE_ENABLE*/
            } else {
#if (defined(TCFG_SD_ALWAY_ONLINE_ENABLE) && (TCFG_SD_ALWAY_ONLINE_ENABLE == DISABLE))
                sdx_mount_err_cnt++;
                if (sdx_mount_err_cnt < 3) {         // 挂载失败会重试 3 次。由于重新挂载的问题，SD IN/OUT 的消息不成对
                    if (((!strncmp(add, "sd0", strlen("sd0"))) || (!strncmp(add, "sd1", strlen("sd1"))))) {
                        dev_manager_del(add); // 添加设备失败，删除
                        sd_dev_ops.ioctl(NULL, IOCTL_RESET_DET_STATUS, (u32)event->arg - DRIVER_EVENT_FROM_SD0);   // 复位 sd 的检测状态
                        printf("mount sd err, try mount again %d \n", sdx_mount_err_cnt);
                    }
                }
#endif
                ret = false;
            }
        } else {
            ret = false;
        }
        dev_manager_add_after(msg, err);
    }
    if (del) {
        dev_manager_del_prepare(msg);
#if TCFG_APP_MUSIC_EN
        if (!strcmp(music_player_get_interrupted_dev(), del)) {
            music_player_set_interrupted_dev(NULL);
        }
#endif
#if (TCFG_UPDATE_UART_IO_EN) && (TCFG_UPDATE_UART_ROLE)
        //升级主机(普通IO串口升级)正在从该设备(卡/U盘)读固件时, 设备被拔出,
        //需先主动终止升级关闭文件句柄, 避免升级任务fread踩到已释放的内存
        extern void uart_update_dev_offline(const char *logo);
        uart_update_dev_offline(del);
#elif CONFIG_UPDATE_MUTIL_CPU_UART
        //多芯片交互升级, 主机从存储设备读固件时的设备下线保护
        extern void update_interactive_uart_dev_offline(const char *logo);
        update_interactive_uart_dev_offline(del);
#endif
        dev_manager_del(del);
        dev_manager_del_after(msg, 0);

#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN)) || \
        (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_UNICAST_SOURCE_EN | LE_AUDIO_UNICAST_SINK_EN)) || \
        (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)) || \
        (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
        if (get_le_audio_curr_role() == LE_AUDIO_ROLE_AS_TRANSMITTER) {
            //接收状态时解码已经关闭，需要在这里发退出命令
            if (dev_manager_get_total(1) == 0 && app_in_mode(APP_MODE_MUSIC)) {        //这里防止没有设备在线了,还不退出音乐模式
                app_send_message(APP_MSG_GOTO_NEXT_MODE, 0);
            }
        }
#endif

    }
#endif
#if (RCSP_MODE && RCSP_DEVICE_STATUS_ENABLE && TCFG_DEV_MANAGER_ENABLE)
    rcsp_device_status_update(COMMON_FUNCTION, BIT(RCSP_DEVICE_STATUS_ATTR_TYPE_DEV_INFO));
#endif
    return ret;
}

static void __close_device_before_usbd_enter()
{
    char *evt_logo = "sd0";
    if (dev_online(evt_logo)) {
#if TCFG_DEV_MANAGER_ENABLE
        if (dev_manager_check_by_logo(evt_logo)) {
            dev_manager_del(evt_logo);
        }
#endif
    }
}

static void __open_device_after_usbd_exit()
{
    u32 state = usb_otg_online(0);
    char *evt_logo = "sd0";

    if (state != OTG_STATE_SLAVE_MODE && state != OTG_STATE_SLAVE_WAIT_CONFIRMATION) {
        if (dev_online(evt_logo)) {
#if TCFG_DEV_MANAGER_ENABLE
            if (!dev_manager_check_by_logo(evt_logo)) {
                dev_manager_add(evt_logo);
            }
#endif
        }
    }
}

#if TCFG_USB_HOST_ENABLE || TCFG_PC_ENABLE
static int dev_manager_usbd_multiplex_handler()
{
    struct pc_multiplex_callback cb = {0};
    if (resource_multiplex_is_registered(IO_PORT_DM)) {
        cb.close_other_device = __close_device_before_usbd_enter;
        cb.open_other_device = __open_device_after_usbd_exit;
        pc_multiplex_register_callback(&cb);
    }
    return 0;
}
late_initcall(dev_manager_usbd_multiplex_handler);
#endif
