#include "soundbox.h"
#include "app_config.h"
#include "app_main.h"
#include "app_msg.h"
#include "btstack/avctp_user.h"
#include "dual_conn.h"
#include "mic_player.h"
#include "esco_recoder.h"
#include "pc_spk_player.h"
#include "linein_player.h"
#include "file_player.h"
#include "usb/device/hid.h"
#include "linein.h"
#include "esco_player.h"
#include "a2dp_player.h"
#include "app_task.h"
#include "user_cfg.h"
#include "bt_event_func.h"
#include "iis_player.h"
#include "app_music.h"
#include "spdif_player.h"


#define LOG_TAG             "[EMITTER]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_USER_EMITTER_ENABLE

#define  SEARCH_BD_ADDR_LIMITED 0
#define  SEARCH_BD_NAME_LIMITED 1
#define  SEARCH_CUSTOM_LIMITED  2
#define  SEARCH_NULL_LIMITED    3

#if (defined TCFG_SEARCH_LIMITED_MODE)
#define SEARCH_LIMITED_MODE  TCFG_SEARCH_LIMITED_MODE
#else
#define SEARCH_LIMITED_MODE  SEARCH_BD_NAME_LIMITED
#endif

#define EMITTER_UART_NAME  0

#if EMITTER_UART_NAME
struct emitter_handle {
    s32 udev;
    u32 dma_len;
    u8 *uart_rx_buf;
    u8 *uart_dma_buf;
};

#define __this  (&hdl)
static struct emitter_handle hdl;
#endif

struct list_head inquiry_noname_list;
struct inquiry_noname_remote {
    struct list_head entry;
    u8 match;
    s8 rssi;
    u8 addr[6];
    u32 class;
};

typedef struct _EMITTER_INFO {
    volatile u8 role;
    u8 media_source;
    u8 source_record;/*统计当前有多少设备可用*/
    u8 reserve;
} EMITTER_INFO_T;

EMITTER_INFO_T emitter_info = {
    .role = 0/*EMITTER_ROLE_SLAVE*/,
};

u8 restore_remote_device_info_profile(bd_addr_t mac_addr, u8 device_num, u8 id, u8 profile);
void emitter_or_receiver_switch(u8 flag);

static u8 read_name_start = 0;
static u8 search_spp_device = 0;

/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射发起搜索设备
   @param    无
   @return   无
   @note
*/
/*----------------------------------------------------------------------------*/
void bt_search_device(void)
{
    /* if (is_bredr_close() == 1) { */
    /*     ASSERT(0, "bt close should user bt_emitter_start_search_device()"); */
    /* } */
    if (!bt_check_already_initializes()) {
        log_info("bt on init\n");
        return;
    }
    u8 inquiry_length = 20;   // inquiry_length * 1.28s
    bt_cmd_prepare(USER_CTRL_SEARCH_DEVICE, 1, &inquiry_length);
    log_info("bt_search_start\n");
}

/* ***************************************************************************/
/**
 * @brief   ：bt_search_spp_device
 SPP扫描函数
 */
/* ***************************************************************************/
void bt_search_spp_device()
{
    search_spp_device = 1;
    set_start_search_spp_device(1);
    bt_search_device();
}

void bt_search_stop(void)
{
    bt_cmd_prepare(USER_CTRL_INQUIRY_CANCEL, 0, NULL);
    log_info("bt_search_stop\n");
}

void emitter_bt_connect(u8 *mac)
{
    dual_conn_user_bt_connect(mac);
}

void bt_emitter_start_search_device()
{
    if (g_bt_hdl.emitter_or_receiver != BT_EMITTER_EN) {
        return ;
    }
#if !TCFG_BT_DUAL_CONN_ENABLE
    if (bt_get_total_connect_dev() == 1) {
        return ;
    }
#endif
    /* user_send_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL); */
    /* 关闭可发现 */
    bt_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL);
    bt_cmd_prepare(USER_CTRL_WRITE_CONN_DISABLE, 0, NULL);
    bt_cmd_prepare(USER_CTRL_WRITE_SCAN_DISABLE, 0, NULL);
    ////发起扫描
    bt_search_device();
}

#if (SEARCH_LIMITED_MODE == SEARCH_BD_ADDR_LIMITED)
u8 bd_addr_filt[][6] = {
    {0x8E, 0xA7, 0xCA, 0x0A, 0x5E, 0xC8}, /*S10_H*/
    {0xA7, 0xDD, 0x05, 0xDD, 0x1F, 0x00}, /*ST-001*/
    {0xE9, 0x73, 0x13, 0xC0, 0x1F, 0x00}, /*HBS 730*/
    {0x38, 0x7C, 0x78, 0x1C, 0xFC, 0x02}, /*Bluetooth*/
};
/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射搜索通过地址过滤
   @param    无
   @return   无
   @note
*/
/*----------------------------------------------------------------------------*/
u8 search_bd_addr_filt(u8 *addr)
{
    u8 i;
    log_info("bd_addr:");
    log_info_hexdump(addr, 6);
    for (i = 0; i < (sizeof(bd_addr_filt) / sizeof(bd_addr_filt[0])); i++) {
        if (memcmp(addr, bd_addr_filt[i], 6) == 0) {
            /* printf("bd_addr match:%d\n", i); */
            return TRUE;
        }
    }
    /*log_info("bd_addr not match\n"); */
    return FALSE;
}
#endif

#if (SEARCH_LIMITED_MODE == SEARCH_BD_NAME_LIMITED)
u8 bd_name_filt[20][32] = {
    "JL709_VOL_ADAP",
    "AirPods pro3",
    "JL_689",
    "br52_emitter",
};

u8 bd_spp_name_filt[20][30] = {
    "AC69_BT_SDK",
};
/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射搜索通过名字过滤
   @param    无
   @return   无
   @note
*/
/*----------------------------------------------------------------------------*/
u8 search_bd_name_filt(char *data, u8 len, u32 dev_class, char rssi)
{
    char bd_name[64] = {0};
    u8 i;
    char *targe_name = NULL;

    if ((len > (sizeof(bd_name))) || (len == 0) || !data) {
        //printf("bd_name_len error:%d\n", len);
        return FALSE;
    }

    memset(bd_name, 0, sizeof(bd_name));
    memcpy(bd_name, data, len);
    log_info("name:%s,len:%d,class %x ,rssi %d\n", bd_name, len, dev_class, rssi);
    if (search_spp_device) {
        for (i = 0; i < (sizeof(bd_spp_name_filt) / sizeof(bd_spp_name_filt[0])); i++) {
            if (memcmp(data, bd_spp_name_filt[i], len) == 0) {
                puts("find dev ok\n");
                return TRUE;
            }
        }
    } else {
        for (i = 0; i < (sizeof(bd_name_filt) / sizeof(bd_name_filt[0])); i++) {
            if (memcmp(data, bd_name_filt[i], len) == 0) {
                puts("find dev ok\n");
                return TRUE;
            }
        }
    }
    return FALSE;

}
#endif


/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射搜索结果回调处理
   @param    name : 设备名字
			 name_len: 设备名字长度
			 addr:   设备地址
			 dev_class: 设备类型
			 rssi:   设备信号强度
   @return   无
   @note
 			蓝牙设备搜索结果，可以做名字/地址过滤，也可以保存搜到的所有设备
 			在选择一个进行连接，获取其他你想要的操作。
 			返回TRUE，表示搜到指定的想要的设备，搜索结束，直接连接当前设备
 			返回FALSE，则继续搜索，直到搜索完成或者超时
*/
/*----------------------------------------------------------------------------*/
u8 emitter_search_result(char *name, u8 name_len, u8 *addr, u32 dev_class, char rssi)
{
    log_info("name:%s,len:%d,class %x ,rssi %d\n", name, name_len, dev_class, rssi);
    if (name == NULL) {
        struct inquiry_noname_remote *iter;
        int found = 0;
        local_irq_disable();
        list_for_each_entry(iter, &inquiry_noname_list, entry) {
            if (memcmp(iter->addr, addr, 6) == 0) {
                found = 1;
                break;
            }
        }
        local_irq_enable();
        if (found) {
            return FALSE;   // 已存在，不再重复添加
        }
        struct inquiry_noname_remote *remote = malloc(sizeof(struct inquiry_noname_remote));
        remote->match  = 0;
        remote->class = dev_class;
        remote->rssi = rssi;
        memcpy(remote->addr, addr, 6);
        local_irq_disable();
        list_add_tail(&remote->entry, &inquiry_noname_list);
        local_irq_enable();
        if (read_name_start == 0) {
            read_name_start = 1;
            bt_cmd_prepare(USER_CTRL_READ_REMOTE_NAME, 6, addr);
        }
        return FALSE;
    }

    /* if (name) { */
    /*     log_info("name:%s,len:%d,class %x ,rssi %d\n", name, name_len, dev_class, rssi); */
    //用于ui显示
    /* return FALSE; */
    /* } */


#if (SEARCH_LIMITED_MODE == SEARCH_BD_NAME_LIMITED)
    return search_bd_name_filt(name, name_len, dev_class, rssi);
#endif

#if (SEARCH_LIMITED_MODE == SEARCH_BD_ADDR_LIMITED)
    return search_bd_addr_filt(addr);
#endif

#if (SEARCH_LIMITED_MODE == SEARCH_CUSTOM_LIMITED)
    /*以下为搜索结果自定义处理*/
    char bt_name[63] = {0};
    u8 len;
    if (name_len == 0) {
        log_info("No_eir\n");
    } else {
        len = (name_len > 63) ? 63 : name_len;
        /* display bd_name */
        memcpy(bt_name, name, len);
        log_info("name:%s,len:%d,class %x ,rssi %d\n", bt_name, name_len, dev_class, rssi);
    }

    /* display bd_addr */
    log_debug_hexdump(addr, 6);

    /* You can connect the specified bd_addr by below api      */
    /* dual_conn_user_bt_connect(addr); */

    return FALSE;
#endif

#if (SEARCH_LIMITED_MODE == SEARCH_NULL_LIMITED)
    /*没有指定限制，则搜到什么就连接什么*/
    return TRUE;
#endif
    return FALSE;
}

void emitter_search_noname(u8 status, u8 *addr, u8 *name)
{
    struct  inquiry_noname_remote *remote, *n;
    if (g_bt_hdl.emitter_or_receiver != BT_EMITTER_EN) {
        return ;
    }

    local_irq_disable();
    if (status) {
        list_for_each_entry_safe(remote, n, &inquiry_noname_list, entry) {
            if (!memcmp(addr, remote->addr, 6)) {
                list_del(&remote->entry);
                free(remote);
            }
        }
        goto __find_next;
    }
    list_for_each_entry_safe(remote, n, &inquiry_noname_list, entry) {
        if (!memcmp(addr, remote->addr, 6)) {
            u8 res = emitter_search_result((char *)name, strlen((const char *)name), addr, remote->class, remote->rssi);
            if (res) {
                read_name_start = 0;
                remote->match = 1;
                bt_cmd_prepare(USER_CTRL_INQUIRY_CANCEL, 0, NULL);
                local_irq_enable();
                return;
            }
            list_del(&remote->entry);
            free(remote);
        }
    }

__find_next:

    read_name_start = 0;
    remote = NULL;
    if (!list_empty(&inquiry_noname_list)) {
        remote =  list_first_entry(&inquiry_noname_list, struct inquiry_noname_remote, entry);
    }

    local_irq_enable();
    if (remote) {
        read_name_start = 1;
        bt_cmd_prepare(USER_CTRL_READ_REMOTE_NAME, 6, remote->addr);
    }
}

#if EMITTER_UART_NAME
#define FRAME_HEADER_1 0x4A
#define FRAME_HEADER_2 0x4C
#define FRAME_HEADER_3 0x2B

int find_name_index(const u8 names[][32], int count, const char *target)
{
    for (int i = 0; i < count; i++) {
        if (strcmp((char *)names[i], target) == 0) {
            return i;
        }
    }
    return -1;
}

static void bt_emitter_uart_isr_cb(uart_dev uart_num, enum uart_event event)
{
    s32 rx_len;
    int empty_index = -1;
    char output_str[100] = {0};
    if (event == UART_EVENT_RX_DATA) {
    } else if (event == UART_EVENT_TX_DONE) {
    } else if (event == UART_EVENT_RX_TIMEOUT) {
        rx_len = uart_recv_bytes(__this->udev, __this->uart_rx_buf, __this->dma_len);
        if (rx_len > 0) {
            put_buf(__this->uart_rx_buf, rx_len);
            if (__this->uart_rx_buf[0] != FRAME_HEADER_1 || __this->uart_rx_buf[1] != FRAME_HEADER_2 || __this->uart_rx_buf[2] != FRAME_HEADER_3) {
                return;
            } else {
                int data_len = rx_len - 3;
                memcpy(output_str, &__this->uart_rx_buf[3], data_len);
                int existing_index = find_name_index(bd_name_filt, 3, output_str);
                if (existing_index >= 0) {
                    g_printf("--remote name no match--");
                } else {
                    for (int i = 0; i < 20; i++) {
                        if (strlen((char *)bd_name_filt[i]) == 0) {
                            empty_index = i;
                            break;
                        }
                    }
                }
                if (empty_index >= 0) {
                    strncpy((char *)bd_name_filt[empty_index], output_str, 31);
                    bd_name_filt[empty_index][31] = '\0';
                } else {
                    // 替换最后一项
                    strncpy((char *)bd_name_filt[20], output_str, 31);
                    bd_name_filt[20][31] = '\0';
                }
            }
        }
    }
}
struct uart_config config = {
    .baud_rate = 2000000,
    .tx_pin = IO_PORTA_04,
    .rx_pin = IO_PORTA_05,
};

#endif

void bt_emitter_init()
{
#if EMITTER_UART_NAME
    __this->udev = -1;
    __this->dma_len = 64;
    __this->udev = uart_init(-1, &config);
    if (__this->udev == -1) {
        printf("uart init error");
    } else {
        printf("uart%d init succ", __this->udev);
    }

    __this->uart_rx_buf = malloc(__this->dma_len);
    ASSERT(__this->uart_rx_buf != NULL);
    __this->uart_dma_buf = dma_malloc(__this->dma_len);
    ASSERT(__this->uart_dma_buf != NULL);

    struct uart_dma_config dma = {
        .rx_timeout_thresh = 100,   //接收数据不够frame_size，串口空闲100us就触发中断
        .frame_size = __this->dma_len,   //接收32字节就触发中断
        .event_mask = UART_EVENT_RX_DATA | UART_EVENT_RX_TIMEOUT | UART_EVENT_TX_DONE,
        .irq_callback = bt_emitter_uart_isr_cb,//在中断里面调用
        .rx_cbuffer = __this->uart_dma_buf,   //使用支持dma的内存
        .rx_cbuffer_size = __this->dma_len,
    };

    uart_dma_init(__this->udev, &dma);
#endif

    INIT_LIST_HEAD(&inquiry_noname_list);
    bt_inquiry_result_handle_register(emitter_search_result);
    lmp_set_sniff_establish_by_remote(1);
    emitter_or_receiver_switch(BT_EMITTER_EN);
}


void bt_emitter_exit()
{
#if EMITTER_UART_NAME
    if (__this->uart_rx_buf) {
        free(__this->uart_rx_buf);
        __this->uart_rx_buf = NULL;
    }
    if (__this->uart_dma_buf) {
        dma_free(__this->uart_dma_buf);
        __this->uart_dma_buf = NULL;
    }
#endif
}

void emitter_search_stop_handle(u8 result)
{
    log_info("%s == %d", __func__, result);
    struct  inquiry_noname_remote *remote, *n;
    u8 wait_connect_flag = 1;
    if (!list_empty(&inquiry_noname_list)) {
        bt_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL);
    }
    if (result) {
        list_for_each_entry_safe(remote, n, &inquiry_noname_list, entry) {
            if (remote->match) {
                dual_conn_user_bt_connect(remote->addr);
                wait_connect_flag = 0;
            }
            list_del(&remote->entry);
            free(remote);
        }
    }
    read_name_start = 0;
    if (wait_connect_flag) {
        /* log_info("wait conenct\n"); */
        /* if (bt_get_total_connect_dev() == 2) { */
        /*     write_scan_conn_enable(0, 0); */
        /* } else if (bt_get_total_connect_dev() == 1 && bt_get_connect_status() != BT_STATUS_WAITINT_CONN) { */
        /*     write_scan_conn_enable(0, 1); */
        /* } else { */
        /*     write_scan_conn_enable(1, 1); */
        /* } */
    }
}

void bt_emitter_mic_open()
{
    if (!app_in_mode(APP_MODE_BT)) {
        return;
    }
    if (mic_player_runing()) {   //已打开，幂等返回，避免重复调用 bt_emitter_pp(1) 时重复开流
        return;
    }
    mic_player_open();
}

void bt_emitter_mic_close()
{
    if (!app_in_mode(APP_MODE_BT)) {
        return;
    }
    if (!mic_player_runing()) {   //未打开，幂等返回
        return;
    }
    mic_player_close();
}

void emitter_media_close()
{
    u8 app = app_get_curr_task();

    switch (app) {
    case APP_MUSIC_TASK:
#if TCFG_APP_MUSIC_EN
        if (music_player_runing()) {
            music_player_stop(music_hdl.player_hd, 0);
        }
#endif
        break;
    case APP_LINEIN_TASK:
#if TCFG_APP_LINEIN_EN
        if (linein_player_runing()) {
            linein_player_close();
        }
#endif
        break;
    case APP_PC_TASK:
#if TCFG_APP_PC_EN
        if (pc_spk_player_runing()) {
            //关闭本地播放
            pc_spk_player_close();
        }
#endif
        break;
    case APP_IIS_TASK:
#if TCFG_APP_IIS_EN
        if (iis_player_runing()) {
            //关闭本地播放
            iis_player_close();
        }
#endif
        break;
    case APP_SPDIF_TASK:
#if TCFG_APP_SPDIF_EN
        if (spdif_player_runing()) {
            //关闭本地播放
            spdif_player_close();
        }
#endif
        break;
    default :
        break;
    }

}
u8 bt_emitter_stu_set(u8 *addr, u8 pp)
{
    log_info("total con dev:%d ", bt_get_total_connect_dev());
    if (pp && (bt_get_total_connect_dev() == 0) && !(bt_emitter_get_curr_channel_state() & A2DP_SRC_CH)) {
        pp = 0;
    }
    if (pp) {
        //开音频编码
        app_var.a2dp_source_open_flag = 1;
        bt_emitter_cmd_prepare(USER_CTRL_AVCTP_OPID_SEND_VOL, 0, NULL);
        bt_emitter_mic_open();
    } else {
        //关音频编码
        app_var.a2dp_source_open_flag = 0;
        bt_emitter_mic_close();
    }
    bt_emitter_send_media_toggle(NULL, pp);
    return pp;
}

u8 bt_emitter_pp(u8 pp)
{
    return bt_emitter_stu_set(NULL, pp);
}

void bt_a2dp_source_media_open_notify(u8 *addr)
{
    bt_emitter_pp(1); //media_open 之后直接进行A2DP START
}

void emitter_esco_open()
{
#if TCFG_SUPPORT_DUAL_A2DP_SOURCE
    if (app_var.a2dp_source_open_flag) {
        bt_emitter_pp(0);
    }
#endif
    bt_emitter_cmd_prepare(USER_CTRL_HFP_CALL_LAST_NO, 0, NULL);
    bt_emitter_cmd_prepare(USER_CTRL_HFP_CALL_ANSWER, 0, NULL);
}

void emitter_esco_hangup()
{
    bt_emitter_cmd_prepare(USER_CTRL_HFP_CALL_HANGUP, 0, NULL);
#if TCFG_SUPPORT_DUAL_A2DP_SOURCE
    if (!app_var.a2dp_source_open_flag) {
        bt_emitter_pp(1);
    }
#endif
}


/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射接收设备同步音量
   @param    source: 高级音频角色  1：source  0：sink
  			 en:关闭source
   @return   无
   @note
*/
/*----------------------------------------------------------------------------*/
void emitter_media_source(u8 *addr, u8 source, u8 en)
{
    if (en) {
        /*关闭当前的source通道*/
        //emitter_media_source_close(emitter_info.media_source);
        if ((true != app_in_mode(APP_MUSIC_TASK))) {
            /* app_task_switch_to(APP_MUSIC_TASK); */   //添加了蓝牙模式下发射MIC数据控制，不需要再跳转到music
        }

        if (music_file_get_player_status(get_music_file_player()) != FILE_PLAYER_START) {
            music_file_player_pp(get_music_file_player());
        }

        emitter_info.source_record |= source;
        /* if (emitter_info.media_source == source) { */
        /*     return; */
        /* } */
        emitter_info.media_source = source;
        bt_emitter_send_media_toggle(addr, 1);
    } else {
#if TCFG_SUPPORT_DUAL_A2DP_SOURCE
        if (bt_get_total_connect_dev()) {
            bt_emitter_send_media_toggle(addr, 0);
        } else {
            emitter_media_close();
            emitter_info.source_record &= ~source;
            if (emitter_info.media_source == source) {
                emitter_info.media_source = 0/*EMITTER_SOURCE_NULL*/;
                bt_emitter_send_media_toggle(addr, 0);
                //emitter_media_source_next();
            }
        }
#else
        emitter_media_close();
        emitter_info.source_record &= ~source;
        if (emitter_info.media_source == source) {
            emitter_info.media_source = 0/*EMITTER_SOURCE_NULL*/;
            bt_emitter_send_media_toggle(addr, 0);
            //emitter_media_source_next();
        }
#endif
    }
    log_info("current source: %x-%x\n", source, emitter_info.source_record);
}


/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射 提供按键切换发射器或者是音箱功能
   @param    1:发射    0：接收
   @return   无
   @note
*/
/*----------------------------------------------------------------------------*/
void emitter_or_receiver_switch(u8 flag)
{
    /* log_info("===emitter_or_receiver_switch %d %x\n", flag, hci_standard_connect_check()); */
    /*如果上一次操作记录跟传进来的参数一致，则不操作*/
    if (g_bt_hdl.emitter_or_receiver == flag) {
        return ;
    }
    while (hci_standard_connect_check() == 0x80) {
        //wait profile connect ok;
        if (g_bt_hdl.emitter_or_receiver == BT_EMITTER_EN) {   ///蓝牙发射器
            r_printf("emitter cur_ch:0x%x", bt_emitter_get_connect_status());
            if (bt_emitter_get_connect_status()) {
                break;
            }
        } else {
            r_printf("cur_ch:0x%x", bt_get_connect_status());
            if (bt_get_connect_status()) {
                break;
            }
        }
        os_time_dly(10);
    }

    ////断开链接
    if ((bt_get_connect_status() != 0) || (bt_emitter_get_connect_status() != 0)) {
        bt_cmd_prepare(USER_CTRL_POWER_OFF, 0, NULL);
    } else {
        if (hci_standard_connect_check()) {
            bt_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL);
            bt_cmd_prepare(USER_CTRL_CONNECTION_CANCEL, 0, NULL);
        }
    }
    /* if there are some connected channel ,then disconnect*/
    while (hci_standard_connect_check() != 0) {
        //wait disconnect;
        os_time_dly(10);
    }

    g_printf("===wait to switch to mode %d\n", flag);
    g_bt_hdl.emitter_or_receiver = flag;
    os_taskq_del_type("app_core", Q_EVENT | SYS_BT_EVENT);
    if (a2dp_player_runing()) {
        a2dp_player_close(get_g_play_addr());
    }
    if (esco_player_runing()) {
        esco_player_close();
    }
    if (flag == BT_EMITTER_EN) {   ///蓝牙发射器
        bredr_bulk_change(0);
        ////关闭可发现可链接
        bt_cmd_prepare(USER_CTRL_WRITE_SCAN_DISABLE, 0, NULL);
        bt_cmd_prepare(USER_CTRL_WRITE_CONN_DISABLE, 0, NULL);
        ////切换样机状态
        bt_change_hci_class_type(BD_CLASS_SMART_PHONE);
        lmp_hci_write_class_of_device(BD_CLASS_SMART_PHONE);
        bt_emitter_set_enable_flag(1);
        lmp_hci_write_local_address(bt_get_mac_addr());
        get_remote_device_info_from_vm();   //切换角色重新读取VM
        bt_a2dp_source_init(NULL, 0, 1);
#if (1)
        bt_hfp_ag_buf_init(NULL, 0, 1);
#endif
#if TCFG_VIRTUAL_FAST_CONNECT_FOR_EMITTER
        bt_virtual_fast_connect_poweron(BT_EMITTER_EN);
#else
        ////开启搜索设备

        if (bt_get_current_poweron_memory_search_index(NULL)) {
            bt_init_ok_search_index();
            printf("===emmiter connect from vm:");
            put_buf(g_bt_hdl.auto_connection_addr, 6);
            bt_cmd_prepare(USER_CTRL_START_CONNEC_VIA_ADDR, 6, g_bt_hdl.auto_connection_addr);
        } else {
            /* bt_search_device(); */
            bt_cmd_prepare(USER_CTRL_WRITE_SCAN_DISABLE, 0, NULL);
            bt_cmd_prepare(USER_CTRL_WRITE_CONN_ENABLE, 0, NULL);
        }
        /* if (connect_last_device_from_vm()) { */
        /*     log_info("start connect device vm addr\n"); */
        /* } else { */
        /*     bt_search_device(); */
        /* } */
#endif
    } else if (flag == BT_RECEIVER_EN) {  ///蓝牙接收
        bredr_bulk_change(1);
        ////切换样机状态
        bt_emitter_set_enable_flag(0);
        bt_change_hci_class_type(BD_CLASS_WEARABLE_HEADSET);
        lmp_hci_write_class_of_device(BD_CLASS_WEARABLE_HEADSET);
        u8 receiver_mac_addr[6];
        memcpy(receiver_mac_addr, bt_get_mac_addr(), 6);
        receiver_mac_addr[0] += 1;
        lmp_hci_write_local_address(receiver_mac_addr);
        get_remote_device_info_from_vm();   //切换角色重新读取VM
        emitter_media_source(NULL, 1, 0);
        hci_cancel_inquiry();
        bt_a2dp_source_init(NULL, 0, 0);
#if (1)
        bt_hfp_ag_buf_init(NULL, 0, 0);
#endif
        ////开启可发现可链接
        /*if (connect_last_device_from_vm()) {
            log_info("start connect vm addr phone \n");
        } else {
            bt_cmd_prepare(USER_CTRL_WRITE_SCAN_ENABLE, 0, NULL);
            bt_cmd_prepare(USER_CTRL_WRITE_CONN_ENABLE, 0, NULL);
        }*/
        bt_cmd_prepare(USER_CTRL_WRITE_SCAN_ENABLE, 0, NULL);
        bt_cmd_prepare(USER_CTRL_WRITE_CONN_ENABLE, 0, NULL);
    }
}

void bt_emitter_stop_search_device()
{
    bt_cmd_prepare(USER_CTRL_INQUIRY_CANCEL, 0, NULL);
}

void bt_emitter_receiver_sw()
{
    if (g_bt_hdl.emitter_or_receiver != BT_EMITTER_EN) {
        g_printf("%s to EMITTER\n", __func__);
        user_disconn_for_poweroff();
        emitter_or_receiver_switch(BT_EMITTER_EN);
    } else {
        bt_emitter_pp(0);
        bt_emitter_stop_search_device();
        bt_cmd_prepare(USER_CTRL_PAGE_CANCEL, 0, NULL);
        bt_cmd_prepare(USER_CTRL_POWER_OFF, 0, NULL);
        g_printf("%s to RECEIVER\n", __func__);
        emitter_or_receiver_switch(BT_RECEIVER_EN);
    }
}

void bt_emitter_dev_search()
{
    bt_emitter_start_search_device();
}

void bt_emitter_media_open()
{
    bt_emitter_pp(1);
}

void bt_emitter_media_close()
{
    bt_emitter_pp(0);
}


/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射接收到设备按键消息
   @param    cmd:按键命令
   @return   无
   @note
 			发射器收到接收器发过来的控制命令处理
 			根据实际需求可以在收到控制命令之后做相应的处理
 			蓝牙库里面定义的是weak函数，直接再定义一个同名可获取信息
*/
/*----------------------------------------------------------------------------*/
void emitter_rx_avctp_opid_deal(u8 cmd, u8 id) //属于库的弱函数重写
{
    log_debug("avctp_rx_cmd:%x\n", cmd);


    switch (cmd) {
    case AVCTP_OPID_NEXT:
        log_info("AVCTP_OPID_NEXT\n");
        app_send_message(APP_MSG_MUSIC_NEXT, 0);
        break;
    case AVCTP_OPID_PREV:
        log_info("AVCTP_OPID_PREV\n");
        app_send_message(APP_MSG_MUSIC_PREV, 0);
        break;
    case AVCTP_OPID_PAUSE:
    case AVCTP_OPID_STOP:
        log_info("AVCTP_OPID_PAUSE\n");
        app_send_message(APP_MSG_BT_EMITTER_PAUSE, 0);
        break;
    case AVCTP_OPID_PLAY:
        log_info("AVCTP_OPID_PP\n");
        app_send_message(APP_MSG_BT_EMITTER_PLAY, 0);
        break;
    case AVCTP_OPID_VOLUME_UP:
        log_info("AVCTP_OPID_VOLUME_UP\n");
        app_send_message(APP_MSG_VOL_UP, 0);
        break;
    case AVCTP_OPID_VOLUME_DOWN:
        log_info("AVCTP_OPID_VOLUME_DOWN\n");
        app_send_message(APP_MSG_VOL_DOWN, 0);
        break;
    default:
        break;
    }
    return ;
}

/*----------------------------------------------------------------------------*/
/**@brief    蓝牙发射接收设备同步音量
   @param    vol:接收到设备同步音量
   @return   无
   @note
*/
/*----------------------------------------------------------------------------*/
void emitter_rx_vol_change(u8 vol) //属于库的弱函数重写
{
    log_info("vol_change:%d \n", vol);
}

////回链手机
u8 connect_last_source_device_from_vm()
{
    u8 mac_addr[6];
    u8 flag = 0;
    flag = restore_remote_device_info_profile((u8 *)&mac_addr, 1, get_remote_dev_info_index(), REMOTE_SOURCE);
    if (flag) {
        //connect last conn
        printf("last source device addr from vm:");
        put_buf(mac_addr, 6);
        dual_conn_user_bt_connect(mac_addr);
    }
    return flag;
}

static int bt_emitter_btstack_event_handler(int *msg)
{
    struct bt_event *bt = (struct bt_event *)msg;
    log_info("-----------bt_btstack_event_handler reason %x %x", bt->event, bt->value);
    u8 remote_addr[6] = {0};

    switch (bt->event) {
    case BT_STATUS_INIT_OK:
        log_info(" BT_STATUS_INIT_OK \n");
        bt_emitter_init();
        break;
    case BT_STATUS_CONN_A2DP_CH:
        log_info("BT_STATUS_CONN_A2DP_CH:0x%x \n", bt->value);
        memcpy(remote_addr, bt->args, 6);
        if (bt->value & A2DP_SRC_CH) {
#if TCFG_SUPPORT_DUAL_A2DP_SOURCE
            if (bt_get_total_connect_dev() == 2) {
                bt_emitter_send_media_toggle(remote_addr, 1);
            } else {
                bt_emitter_pp(1);
            }
#endif
        }
        break;
    }
    return 0;
}
APP_MSG_HANDLER(emitter_stack_msg_entry) = {
    .owner      = 0xff,
    .from       = MSG_FROM_BT_STACK,
    .handler    = bt_emitter_btstack_event_handler,
};

static int bt_emitter_hci_event_handler(struct bt_event *bt)
{
    //对应原来的蓝牙连接上断开处理函数  ,bt->value=reason
    log_info("-----------bt_hci_event_handler reason %x %x", bt->event, bt->value);
    switch (bt->event) {
    case HCI_EVENT_INQUIRY_COMPLETE:
        log_info(" HCI_EVENT_INQUIRY_COMPLETE \n");
        emitter_search_stop_handle(bt->value);
        break;
    case HCI_EVENT_CONNECTION_COMPLETE:
        break;
    case HCI_EVENT_DISCONNECTION_COMPLETE:
        break;
    }
    return 0;
}

static int bt_emitter_hci_msg_handler(int *msg)
{
    struct bt_event *event = (struct bt_event *)msg;
    bt_emitter_hci_event_handler(event);
    return 0;
}

APP_MSG_HANDLER(emitter_hci_msg_handler) = {
    .owner      = 0xff,
    .from       = MSG_FROM_BT_HCI,
    .handler    = bt_emitter_hci_msg_handler,
};

static int bt_emitter_app_msg_handler(int *msg)
{
    switch (msg[0]) {
    case APP_MSG_BT_EMITTER_PLAY:
        bt_emitter_pp(1);
        break;
    case APP_MSG_BT_EMITTER_PAUSE:
        bt_emitter_pp(0);
        break;
    default:
        break;
    }
    return 0;
}
APP_MSG_HANDLER(bt_emitter_app_msg_entry) = {
    .owner      = 0xff,
    .from       = MSG_FROM_APP,
    .handler    = bt_emitter_app_msg_handler,
};

#endif

