
#include "app_config.h"
#include "typedef.h"
#include "update_loader_download.h"
#include "os/os_api.h"
#include "system/task.h"
#include "update.h"
#include "gpio.h"
#include "clock.h"
#include "timer.h"
#include "utils/fs/fs.h"
#include "crc.h"

#include "update_interactive_uart.h"

#if CONFIG_UPDATE_MUTIL_CPU_UART

#if TCFG_DEV_MANAGER_ENABLE
#include "dev_manager.h"
#endif

#define LOG_TAG             "[UPDATE_INTERACTIVE_UART]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#define RETRY_TIME          4//重试n次
#define PACKET_TIMEOUT      200//ms

#define FILE_READ_UNIT		512 //
#define UART_DEFAULT_BAUD	9600
#define UART_UPDATE_BAUD	(50*10000L)
#define TIME_TICK_UNIT		(10) //unit:ms


typedef struct _uart_updte_ctl_t {
    OS_SEM master_sem;
    OS_SEM rx_sem;
    /* volatile u16 timemax; */
    /* volatile u16 timeout; */
    /* volatile u8 flag; */
    volatile u8 err_code;
    u8 update_sta;
    u8 update_percent;
    u32 update_total_size;
    u32 update_send_size;
    u8 rx_cmd[0x30];
    u16 cmd_len;
    u16 uart_timer_hdl;

    u8 master_ctl;
    u8 master_ctl_flag;
    u32 cur_baudrate;
    /* u8 *slave_name; */
    u8 slave_name_flag;
    u32 update_mutil_offset;
    volatile u8 dev_offline_flag;   //升级源设备(卡/U盘)已下线,待本任务自行关闭fd
} uart_update_ctl_t;

static uart_update_ctl_t uart_update_ctl;
#define __this (&uart_update_ctl)

static volatile u32 uart_file_offset = 0;
static volatile u16 rx_cnt;  //收数据计数
static void *fd = NULL;

////////////////////// 设备下线保护 //////////////////////
// 升级主机从卡/U盘读固件时, 拔卡/拔U盘会使底层文件句柄指向已释放的内存,
// 继续 f_read 会触发 use-after-free 死机(MMU读异常)。
// 每次读之前检查升级源设备是否仍在线, 离线则主动终止升级。
#if TCFG_DEV_MANAGER_ENABLE
static char update_dev_logo[16];   //升级源设备逻辑盘符, 如 sd0/udisk0

// 由升级类型映射出逻辑盘符; 非存储类升级(如UART_UPDATA)返回空串, 不做拦截
static void ufw_update_dev_logo_set_by_type(u32 type)
{
    const char *logo = NULL;
    switch (type) {
    case USB_UPDATA:
        logo = "udisk0";
        break;
    case SD0_UPDATA:
        logo = "sd0";
        break;
    case SD1_UPDATA:
        logo = "sd1";
        break;
    default:
        break;
    }
    update_dev_logo[0] = '\0';
    if (logo) {
        strcpy(update_dev_logo, logo);
    }
}

// 升级源设备是否在线, 离线返回false
static bool ufw_update_dev_online(void)
{
    if (update_dev_logo[0] == '\0') {
        return true; //非存储类升级, 不拦截
    }
    return dev_manager_online_check_by_logo(update_dev_logo, 0) != 0;
}
#else
static void ufw_update_dev_logo_set_by_type(u32 type)
{
    (void)type;
}
static bool ufw_update_dev_online(void)
{
    return true;
}
#endif

#define READ_LIT_U16(a)   (*((u8*)(a))  + (*((u8*)(a)+1)<<8))
#define READ_LIT_U32(a)   (*((u8*)(a))  + (*((u8*)(a)+1)<<8) + (*((u8*)(a)+2)<<16) + (*((u8*)(a)+3)<<24))

#define WRITE_LIT_U16(a,src)   {*((u8*)(a)+1) = (u8)(src>>8); *((u8*)(a)+0) = (u8)(src&0xff); }
#define WRITE_LIT_U32(a,src)   {*((u8*)(a)+3) = (u8)((src)>>24);  *((u8*)(a)+2) = (u8)(((src)>>16)&0xff);*((u8*)(a)+1) = (u8)(((src)>>8)&0xff);*((u8*)(a)+0) = (u8)((src)&0xff);}

#define THIS_TASK_NAME "update_interactive_uart"

#define THIS_UART_DEV  CONFIG_UPDATE_MUTIL_CPU_UART_DEV
#define THIS_UART_TX  CONFIG_UPDATE_MUTIL_CPU_UART_TX_PIN
#define THIS_UART_RX  CONFIG_UPDATE_MUTIL_CPU_UART_RX_PIN

static protocal_frame_t protocal_frame __attribute__((aligned(4)));
static protocal_frame_t tx_frame __attribute__((aligned(4)));   //发送专用帧缓冲,与接收解析缓冲分离
static u32 update_baudrate = UART_DEFAULT_BAUD;             //初始波特率
/* static update_interactive_uart_cfg  update_cfg; */
static void (*uart_update_resume_hdl)(void *priv) = NULL;
static int (*uart_update_sleep_hdl)(void *priv) = NULL;

/////////////交互升级的任务/////////////////////////////
#define INTERACTIVE_TASK "up_inter"
static update_mode_info_t *up_inter_p = NULL;
static void (*update_set_addr_cb_hdl)(u32 offset) = NULL;
static u8 update_target = 0; //升级兼容旧ufw结构
static u8 update_interactive_task_en = 0;//是否创建新任务处理
static u8 update_task_started = 0; //从机升级任务已创建, 防止重复init
//////////////////////////////////////////

#define UART_READ_LEN        534 //528 + 6
#define UART_TIMEOUT_MS      100

#define UPDATE_MASTER_WAIT_TIME	(200)
//////////////////////package body ///////////////////
//封装接口，便于替换多种协议

static void update_interactive_uart_package_init(void (*cb)(void *, u32))
{
    update_interactive_uart_hw_init(THIS_UART_DEV, (void *)cb);
}

static void update_interactive_uart_package_set_baud(u32 baudrate)
{
    update_interactive_uart_set_baud(THIS_UART_DEV, baudrate);
}

static u32 update_interactive_uart_package_read(u8 *data, u32 len)
{
    u32 rlen = update_interactive_uart_read_no_timeout(THIS_UART_DEV, data, len);
    return rlen;
}

static u32 update_interactive_uart_package_write(u8 *data, u32 len, u32 timeout_ms)
{
    u32 wlen = update_interactive_uart_write(THIS_UART_DEV, data, len, timeout_ms);
    return wlen;
}

static void update_interactive_uart_package_close(void)
{
    update_interactive_uart_close_deal(THIS_UART_DEV);
}
///////////////////////////////// ///////////////////

//////////////////////common body ///////////////////

static u8 uart_decode_buf[UART_READ_LEN] __attribute__((aligned(4))); //接收解析缓冲,中断上下文复用,避免malloc

static void uart_data_decode(u8 *data_buf, u32 data_len)
{
    u8 *buf = NULL;
    u32 len = 0;
    if (data_buf == NULL || data_len == 0) {
        buf = uart_decode_buf;
        len = update_interactive_uart_package_read(buf, UART_READ_LEN);
    } else {
        buf = data_buf;
        len = data_len;
    }
    /* JL_PORTA->DIR &= ~BIT(4); */
    /* JL_PORTA->OUT |= BIT(4); */

    u16 crc, crc0, i, ch;
    /* printf("decode_len:%d\n", len); */
    /* u32 tmp_len = len; */
    /* if (tmp_len > 16) { */
    /*     tmp_len = 16; */
    /* } */
    /* put_buf(buf, tmp_len); */

    for (i = 0; i < len; i++) {
        ch = buf[i];
__recheck:
        if (rx_cnt == 0) {
            if (ch == SYNC_MARK0) {
                protocal_frame.raw_data[rx_cnt++] = ch;
            }
        } else if (rx_cnt == 1) {
            protocal_frame.raw_data[rx_cnt++] = ch;
            if (ch != SYNC_MARK1) {
                rx_cnt = 0;
                goto __recheck;
            }
        } else if (rx_cnt < 4) {
            protocal_frame.raw_data[rx_cnt++] = ch;
            if (rx_cnt == 4 && protocal_frame.data.length > PROTOCAL_SIZE) {
                rx_cnt = 0;
                goto __recheck; //非法长度,防止raw_data越界,丢弃重同步
            }
        } else if (rx_cnt < (PROTOCAL_SIZE + SYNC_SIZE)) {
            protocal_frame.raw_data[rx_cnt++] = ch;
            if (rx_cnt == (protocal_frame.data.length + SYNC_SIZE)) {
                rx_cnt = 0;
                crc = CRC16(protocal_frame.raw_data, protocal_frame.data.length + SYNC_SIZE - 2);
                memcpy(&crc0, &protocal_frame.raw_data[protocal_frame.data.length + SYNC_SIZE - 2], 2);
                if (crc0 == crc) {
                    if (__this->master_ctl == 0) { //从机
                        switch (protocal_frame.data.data[0]) {
                        case CMD_UART_UPDATE_READ:
                            log_info("SLAVE CMD_UART_UPDATE_READ\n");
                            if (uart_update_resume_hdl) {
                                uart_update_resume_hdl(NULL);
                            }
                            memcpy(__this->rx_cmd, &(protocal_frame.data.data), sizeof(__this->rx_cmd));
                            os_sem_post(&__this->rx_sem);
                            break;
                        }
                    }
                    if (protocal_frame.data.length <= sizeof(__this->rx_cmd)) {
                        memcpy(__this->rx_cmd, &(protocal_frame.data.data), protocal_frame.data.length);
                        os_sem_post(&__this->rx_sem);

                    }
                }
            }
        } else {
            //计数已到帧缓冲边界: 长度字段被改坏或计数失控,丢弃本帧重新同步。
            //必须硬性拦截,否则raw_data会写穿缓冲区,冲进相邻的uart_update_ctl(含rx_sem)
            rx_cnt = 0;
        }
    }
}

static u32 uart_update_packet_data(u8 cmd, u8 *buf, u32 addr, u16 len)
{
    u32 ret = 0;
    u16 crc;
    u8 *buffer;
    u8 *data_buffer;
    u16 length = len;

    struct file_info *p_file_info;
    data_buffer = malloc(len + sizeof(struct file_info));
    ASSERT(data_buffer);
    switch (cmd) {
    case CMD_UART_UPDATE_READ:
    case CMD_UART_SEND_DATA:
        p_file_info = (struct file_info *)data_buffer;
        p_file_info->cmd = cmd;
        p_file_info->addr = addr;
        p_file_info->len = len;
        memcpy(data_buffer + sizeof(struct file_info), buf, len);
        length = len + sizeof(struct file_info);
        break;
    case CMD_UART_UPDATE_END:
    default:
        memcpy(data_buffer, buf, len);
        length = len;
        break;
    }


    //使用独立的发送缓冲,不能和接收解析共用protocal_frame:
    //发送侧会重写length字段,而接收中断每收一字节都要读length判断帧结束,
    //共用会导致解析途中length被改、rx_cnt失去边界而越界。
    buffer = (u8 *)&tx_frame;
    memset(buffer, 0, sizeof(protocal_frame_t));
    tx_frame.data.mark0 = SYNC_MARK0;
    tx_frame.data.mark1 = SYNC_MARK1;
    tx_frame.data.length = length;
    memcpy((char *)&buffer[4], data_buffer, length);
    crc = CRC16(buffer, length + SYNC_SIZE - 2);
    memcpy(buffer + 4 + length, &crc, 2);

    ret = length + SYNC_SIZE;

    /* r_printf(">>>[test]:send data len = %d: \n", ret); */
    /* u32 tmp_len = ret; */
    /* if (tmp_len > 16) { */
    /*     tmp_len = 16; */
    /* } */
    /* put_buf(buffer, tmp_len); */

    /* JL_PORTA->DIR &= ~BIT(4); */
    /* JL_PORTA->OUT &= ~BIT(4); */

    free(data_buffer);
    return ret;
}

static bool uart_update_cmd(u8 cmd, u8 *buf, u32 len)
{
    u8 pbuf[32] = {0};  //命令帧很短(CMD + 最多16字节参数),用局部缓冲,不碰收发帧缓冲
    //for (u8 i = 0; i < RETRY_TIME; i++)
    {
        if (len + 1 > sizeof(pbuf)) {
            return FALSE;
        }
        pbuf[0] = cmd;
        if (buf) {
            memcpy(pbuf + 1, buf, len);
        }
        /* uart_send_packet(pbuf, len + 1); */
        u32 wlen = uart_update_packet_data(cmd, pbuf, 0, len + 1);
        update_interactive_uart_package_write((u8 *)&tx_frame, wlen, UART_TIMEOUT_MS);
    }
    return TRUE;
}

static void uart_update_set_ctl(u8 type)
{
    if (__this->master_ctl_flag) {
        __this->master_ctl = type; //切换为主从机, 1为主机
        __this->master_ctl_flag = 0;
    }
}

////////////////////////////////////////////////////




//////////////////////master body ///////////////////

static int update_interactive_sleep(void *priv)
{
    //log_info("pend\n");
    return os_sem_pend(&__this->master_sem, UPDATE_MASTER_WAIT_TIME);
}

static void update_interactive_resume(void *priv)
{
    //log_info("post\n");
    os_sem_post(&__this->master_sem);
}

static bool ufw_file_op_init()
{

    u32 ret = 0;
    if (up_inter_p && up_inter_p->p_op_api /* && up_inter_p->p_op_api->ch_init */ && up_inter_p->p_op_api->f_open) {
        /* up_inter_p->p_op_api->ch_init((void *)update_interactive_sleep, (void *)update_interactive_resume); */
        ufw_update_dev_logo_set_by_type(up_inter_p->type); //记录升级源设备盘符, 用于拔插检测
        ret = up_inter_p->p_op_api->f_open();
    }
    return ret;
    /* if (fd) { */
    /*     fclose(fd); */
    /* } */
    /* fd = fopen(update_path, "r"); */
    /* if (!fd) { */
    /*     return false; */
    /* } */
    /* return true; */
}

static u32 ufw_data_seek_api(void *fp, u8 type, u32 offset)
{

    u32 ret = 0;
    //设备已下线(拔卡/拔U盘)则不再定位文件, 防止底层f_seek踩到已释放的内存
    if (!ufw_update_dev_online()) {
        log_error("update dev offline, stop seek\n");
        return (u32) - 1;
    }
    offset += __this->update_mutil_offset;
    if (up_inter_p && up_inter_p->p_op_api && up_inter_p->p_op_api->f_seek) {
        ret = up_inter_p->p_op_api->f_seek(NULL, type, offset);
    }
    return ret;
    /* fseek(fd, offset, type); */
    /* return 0; */
}

static void update_interactive_set_offset_addr(u32 offset)
{
    y_printf(">>>[test]:update interactive  set offset = 0x%x\n", offset);
    __this->update_mutil_offset = offset;
}


static u32 ufw_data_read_api(void *fp, u8 *buff, u32 size)
{
    u32 ret = 0;
    //设备已下线(拔卡/拔U盘)则不再读, 防止底层f_read踩到已释放的内存
    if (!ufw_update_dev_online()) {
        log_error("update dev offline, stop read\n");
        return (u32) - 1;
    }
    if (up_inter_p && up_inter_p->p_op_api && up_inter_p->p_op_api->f_read) {
        ret = up_inter_p->p_op_api->f_read(NULL, buff, size);
    }
    return ret;
    /* return fread(buff, size, 1, fd); */
}

//close the file and release resource
static void ufw_file_op_close(void)
{
    if (up_inter_p && up_inter_p->p_op_api && up_inter_p->p_op_api->f_stop) {
        up_inter_p->p_op_api->f_stop(__this->update_sta);
    }
    /* if (fd) { */
    /*     fclose(fd); */
    /*     fd = NULL; */
    /* } */
}

static u32 update_interactive_uart_get_machine_num(u8 *name, u32 name_len)
{
    u32 ret = 0;
    u8 ut_cmd[1];
    ut_cmd[0] = CMD_UART_GET_MACHINE_NUM;
    uart_update_set_ctl(1); //切换为主机
    __this->slave_name_flag = 0;
    if (name_len < 12) { //16 - 4(".ufw")
        goto __exit;
    }

    for (int i = 0; i < 6; i++) {
        log_info("update_interactive_uart_get_machine_num\n");
        u32 wlen = uart_update_packet_data(CMD_UART_GET_MACHINE_NUM, ut_cmd, 0, 1);
        update_interactive_uart_package_write((u8 *)&tx_frame, wlen, UART_TIMEOUT_MS);
        os_time_dly(20); //等待200ms，连续6次尝试获取设备号
        if (__this->slave_name_flag) {
            u8 *buf = &protocal_frame.data.data[1];
            put_buf(&protocal_frame.raw_data[0], 32);
            u32 len = protocal_frame.data.length - 1;
            memcpy(name, buf, len);
            name[len] = '\0';
            r_printf(">>>[test]:name = %s\n", name);
            ret = len;
            break;
        }
    }

__exit:
    y_printf(">>>[test]:ret = %d\n", ret);

    return ret;
}

static bool update_interactive_uart_send_update_ready()
{
    u8 ut_cmd[1];
    ut_cmd[0] = CMD_UART_UPDATE_READY;

    if (ufw_file_op_init()) {
#if(TCFG_UPDATE_UART_IO_EN) && (!TCFG_UPDATE_UART_ROLE)
        uart_update_set_retry_time(1); //设置和上位机读重复次数为1次
#endif
        __this->update_sta = UPDATE_STA_READY;
        /* uart_update_set_ctl(1); //切换为主机 */
        /* uart_send_packet(ut_cmd, sizeof(ut_cmd)); */
        for (int i = 0; i < 3; i++) {
            u32 wlen = uart_update_packet_data(CMD_UART_UPDATE_READY, ut_cmd, 0, 1);
            update_interactive_uart_package_write((u8 *)&tx_frame, wlen, UART_TIMEOUT_MS);
            log_info("uart_update_send_update_ready\n");
            os_time_dly(10); //等待100ms，连续发3次
            if (__this->update_sta == UPDATE_STA_START) {
                break;
            }
        }
        return TRUE;
    }

    return FALSE;
}

static bool update_interactive_uart_get_sta(void)
{
    return (__this->update_sta == UPDATE_STA_READY || __this->update_sta == UPDATE_STA_START) ?  TRUE : FALSE;
}


static void uart_update_err_code_handle(u8 code)
{
    if (code) {
        if (UPDATE_ERR_LOADER_DOWNLOAD_SUCC == code) {
            __this->update_percent = 100;
            __this->update_send_size = 0;
            __this->update_total_size = 0;
            __this->update_sta = UPDATE_STA_LOADER_DOWNLOAD_FINISH;
            log_info("loader dn succ\n");
        } else {
            __this->update_sta = UPDATE_STA_FAIL;
            log_error("update_err:%x\n", code);
        }
    } else {
        __this->update_percent = 100;
        __this->update_sta = UPDATE_STA_SUCC;
        log_info("update all succ\n");
    }
}

////////////////////////////////////////////////////




//////////////////////slave body ///////////////////

static void uart_update_hdl_register(void (*resume_hdl)(void *priv), int (*sleep_hdl)(void *priv))
{
#if 0
    //使用库里面（500）的超时处理
    uart_update_resume_hdl = resume_hdl;
    uart_update_sleep_hdl  = sleep_hdl;
#else
    //使用自己配置的（200）的超时处理
    uart_update_resume_hdl = update_interactive_resume;
    uart_update_sleep_hdl  = update_interactive_sleep;
#endif
}


/*----------------------------------------------------------------------------*/
/**@brief   填充升级结构体私有参数
  @param   p: 升级结构体指针(UPDATA_PARM)
  @return  void
  @note
 */
/*----------------------------------------------------------------------------*/
static void uart_ufw_update_private_param_fill(UPDATA_PARM *p)
{
    UPDATA_UART uart_param = {.control_baud = update_baudrate, .control_io_tx = THIS_UART_TX, .control_io_rx = THIS_UART_RX};
    memcpy(p->parm_priv, &uart_param, sizeof(uart_param));
#if defined(CONFIG_UPDATE_MACHINE_NUM) && CONFIG_UPDATE_MUTIL_CPU_UART
    //TODO 处理B芯片掉电复位问题。需配合OTA文件
    if (!__this->master_ctl) { //从机
        u8 machine_num[16] = {0};
        u32 len = update_get_machine_num((u8 *)machine_num, sizeof(machine_num));
        if (len && (len + 1) <= 16) {
            update_param_ext_fill(p, EXT_MUTIL_UPDATE_NAME, (u8 *)machine_num, len + 1); //多出一个0，便于strlen获取长度
        }
        u32 offset = 0;
        uart_update_cmd(CMD_UART_SET_OFFSET, (u8 *)&offset, sizeof(u32));
    }
#endif
}

/*----------------------------------------------------------------------------*/
/**@brief   固件升级校验流程完成, cpu reset跳转升级新的固件
  @param   type: 升级类型
  @return  void
  @note
 */
/*----------------------------------------------------------------------------*/
static void uart_ufw_update_before_jump_handle(int type)
{
    memcpy((char *)BOOT_STATUS_ADDR, "SDKJUMP", sizeof("SDKJUMP")); //用于LOADER判断是否是出现中途断电
    printf("soft reset to update >>>");
    cpu_reset(); //复位让主控进入升级内置flash
}

static void uart_update_state_cbk(int type, u32 state, void *priv)
{
    update_ret_code_t *ret_code = (update_ret_code_t *)priv;

    if (ret_code) {
        log_info("state:%x err:%x\n", ret_code->stu, ret_code->err_code);
    }

    switch (state) {
    case UPDATE_CH_EXIT:
        update_task_started = 0; //本次升级流程结束, 允许下一轮重新握手
        if (support_dual_bank_update_en) {
            if ((0 == ret_code->stu) && (0 == ret_code->err_code)) {
                log_info("update interactive uart dualbank succ\n");
                update_result_set(UPDATA_SUCC);
                cpu_reset();
            } else {
                log_info("update interactive uart dualbank fail\n");
                update_result_set(UPDATA_DEV_ERR);
            }
        } else {
            if ((0 == ret_code->stu) && (0 == ret_code->err_code)) {
                //update_mode_api(BT_UPDATA);
                update_mode_api_v2(UART_UPDATA,
                                   uart_ufw_update_private_param_fill,
                                   uart_ufw_update_before_jump_handle);
            } else {
                log_info("update fail, cpu reset!!!\n");
                rx_cnt = 0;
                update_interactive_uart_package_set_baud(UART_DEFAULT_BAUD);
                update_result_set(UPDATA_DEV_ERR);
                cpu_reset();
            }
        }

        break;

    default:
        break;
    }
}

static u32 uart_dev_receive_data(void *buf, u32 relen, u32 addr)
{
    u8 i;
    struct file_info file_cmd;
    u8 *data_buf = malloc(UART_READ_LEN);
    ASSERT(data_buf);
    u32 len = 0;
    u32 rlen = -1;
    for (i = 0; i < RETRY_TIME; i++) {
        if (i > 0) {
            putchar('r');
        }
        file_cmd.cmd = CMD_UART_UPDATE_READ;
        file_cmd.addr = addr;
        file_cmd.len = relen;
        /* uart_send_packet((u8 *)&file_cmd, sizeof(file_cmd)); */
        u32 wlen = uart_update_packet_data(0, (u8 *)&file_cmd, 0, sizeof(file_cmd));
        update_interactive_uart_package_write((u8 *)&tx_frame, wlen, UART_TIMEOUT_MS);
        if (uart_update_sleep_hdl) {
            if (uart_update_sleep_hdl(NULL) == OS_TIMEOUT) {
                printf("uart_sleep\n");
                continue;
            }
        }
        memcpy(&file_cmd, protocal_frame.data.data, sizeof(file_cmd));
        if ((file_cmd.cmd != CMD_UART_UPDATE_READ) || (file_cmd.addr != addr) || (file_cmd.len != relen)) {
            continue;
        }
        memcpy(buf, &protocal_frame.data.data[sizeof(file_cmd)], protocal_frame.data.length - sizeof(file_cmd));
        rlen = (protocal_frame.data.length - sizeof(file_cmd));
        goto __exit;
    }
    putchar('R');
    uart_dump();
__exit:
    if (data_buf) {
        free(data_buf);
        data_buf = NULL;
    }
    return rlen;
}


static u16 uart_f_open(void)
{
    return 1;
}

static u16 uart_f_read(void *handle, u8 *buf, u16 relen)
{
    u32 len;
    printf("%s\n", __func__);
    len = uart_dev_receive_data(buf, relen, uart_file_offset);
    if (len == -1) {
        log_info("uart_f_read err\n");
        return -1;
    }
    uart_file_offset += len;
    return len;
}

static int uart_f_seek(void *fp, u8 type, u32 offset)
{
    if (type == SEEK_SET) {
        offset += __this->update_mutil_offset;
        uart_file_offset = offset;
    } else if (type == SEEK_CUR) {
        uart_file_offset += offset;
    }
    return 0;//FR_OK;
}

static u16 uart_f_stop(u8 err)
{
    uart_update_cmd(CMD_UART_UPDATE_END, &err, 1);
    update_baudrate = UART_DEFAULT_BAUD;             //把波特率设置回9600
    return 0;
}

const update_op_api_t update_interactive_uart_ch_op = {
    .ch_init = uart_update_hdl_register,
    .f_open  = uart_f_open,
    .f_read  = uart_f_read,
    .f_seek  = uart_f_seek,
    .f_stop  = uart_f_stop,
};

////////////////////////////////////////////////////

///////////////////////update task/////////////////////////////

static void update_process_run(void)
{
    update_baudrate = UART_DEFAULT_BAUD;
    update_interactive_uart_package_set_baud(update_baudrate);

    __this->update_total_size = 0;
    __this->update_percent = 0;
    __this->update_send_size = 0;

    u8 *pbuf = (u8 *)&__this->rx_cmd;
    while (1) {
        //升级源设备(卡/U盘)已下线: 由本任务(持有fd)安全关闭文件并终止升级。
        //不能在dev_mg任务里关, 否则与本任务的f_read/f_seek并发导致use-after-free。
        if (__this->dev_offline_flag) {
            __this->dev_offline_flag = 0;
            log_error("dev offline, close update file\n");
            ufw_file_op_close();
            __this->update_sta = UPDATE_STA_FAIL;
            update_baudrate = UART_DEFAULT_BAUD;
            if (__this->cur_baudrate != update_baudrate) {
                update_interactive_uart_package_set_baud(update_baudrate);
                __this->cur_baudrate = update_baudrate;
            }
        }

        if (OS_NO_ERR != os_sem_pend(&__this->rx_sem, 600)) {
            log_info("uart_timeout\n");
            __this->update_sta = UPDATE_STA_TIMEOUT;
            update_baudrate = UART_DEFAULT_BAUD;
            if (__this->cur_baudrate != update_baudrate) {
                update_interactive_uart_package_set_baud(update_baudrate);
                __this->cur_baudrate = update_baudrate;
            }
            continue;
        }

        //os_time_dly(1);

        switch (pbuf[0]) {
        case CMD_UART_GET_MACHINE_NUM:
            if (__this->master_ctl == 0) { //从机
                log_info("SLAVE CMD_UART_GET_MACHINE_NUM");
                u8 machine_num[16] = {0};
                u32 len = update_get_machine_num((u8 *)machine_num, sizeof(machine_num));
                uart_update_cmd(pbuf[0], (u8 *)machine_num, len);
            } else {
                log_info("MASTER CMD_UART_GET_MACHINE_NUM");
                __this->slave_name_flag = 1;
            }
            break;

        case CMD_UART_SET_OFFSET:
            log_info("CMD_UART_SET_OFFSET");
            if (__this->master_ctl) { //主机
                u32 offset = 0;
                u8 *buf = &protocal_frame.data.data[1];
                memcpy(&offset, buf, 4);
                r_printf(">>>[test]:update interactive offset = 0x%x\n", offset);
                update_interactive_set_offset_addr(offset);
            }
            break;

        case CMD_UART_UPDATE_READY:
            if (__this->master_ctl == 0) { //从机
                uart_update_cmd(CMD_UART_UPDATE_START, NULL, 0);
                __this->master_ctl_flag = 0; //收到获取machine_num 或者ready表示自己是从机，关闭设置开关
            }
            break;

        case CMD_UART_UPDATE_START:
            if (__this->master_ctl) { //主机
                if (__this->update_sta == UPDATE_STA_READY || __this->update_sta == UPDATE_STA_START || ((__this->update_sta == UPDATE_STA_TIMEOUT) && ufw_update_dev_online())) {
                    log_info("MASTER CMD_UART_UPDATE_START\n");
                    __this->update_sta = UPDATE_STA_START;
                    update_baudrate = UART_UPDATE_BAUD;
                    WRITE_LIT_U32(pbuf + 1, update_baudrate);
                    /* uart_send_packet(pbuf, 1 + sizeof(u32)); */
                    uart_update_cmd(pbuf[0], (u8 *)&pbuf[1], sizeof(u32));
                    log_info("use baud:%x\n", update_baudrate);
                    if (__this->cur_baudrate != update_baudrate) {
                        update_interactive_uart_package_set_baud(update_baudrate);
                        __this->cur_baudrate = update_baudrate;
                    }
                }
            } else {
                log_info("SLAVE MSG_UART_UPDATE_START_RSP\n");
                //从机收到START_RSP 进行波特率设置设置
                /* uart_update_recv(protocal_frame.data.data[0], &protocal_frame.data.data[1], protocal_frame.data.length - 1); */
                u32 baudrate = 9600;
                u8 *buf = &protocal_frame.data.data[1];
                u32 len = protocal_frame.data.length - 1;
                memcpy(&baudrate, buf, 4);
                g_printf("CMD_UPDATE_START:%d\n", baudrate);
                if (update_baudrate != baudrate) {
                    update_baudrate = baudrate;
                    update_interactive_uart_package_set_baud(baudrate);
                    __this->cur_baudrate = update_baudrate;
                    uart_update_cmd(CMD_UART_UPDATE_START, (u8 *)&update_baudrate, 4);
                } else if (!update_task_started) {
                    //主机每收到一个START就回一个START, 从机每收到一个READY就发一个
                    //START, 两边都没有次数限制; 若不加拦, 短时间内的第二次START会再进
                    //一次app_active_update_task_init()。升级库的重入守卫靠的是任务体里
                    //才置位的task_run, task_create()返回后到新任务真正跑起来之间
                    //(实测24~87ms)守卫是失效的, 此时会重名创建"update"任务,
                    //触发ASSERT死机。
                    update_task_started = 1;
                    update_mode_info_t info = {
                        .type = UART_UPDATA,
                        .state_cbk = uart_update_state_cbk,
                        .p_op_api = &update_interactive_uart_ch_op,
                        .task_en = 1,
                    };
                    app_active_update_task_init(&info);
                }
            }
            break;

        case CMD_UART_UPDATE_READ: {
            if (__this->master_ctl) { //主机
                u32 addr = READ_LIT_U32(&pbuf[1]);
                u32 len = READ_LIT_U32(&pbuf[1 + sizeof(u32)]);
                if (__this->update_total_size) {
                    __this->update_send_size += len;
                    __this->update_percent = (__this->update_send_size * 100) / __this->update_total_size;
                    if (__this->update_percent >= 99) {
                        __this->update_percent = 99;
                    }
                    log_info("send data process:%x\n", __this->update_percent);
                }
                log_info("MASTER CMD_UART_UPDATE_READ\n");
                /* update_data_read_from_file(NULL, addr, len); */
                u8 *rbuf = malloc(len);
                ASSERT(rbuf);
                ufw_data_seek_api(NULL, SEEK_SET, addr);
                u16 rlen = ufw_data_read_api(NULL, rbuf, len);
                if ((rlen != (u16) - 1) && (rlen != (u16) - 2)) {
                    u32 wlen = uart_update_packet_data(CMD_UART_UPDATE_READ, rbuf, addr, rlen);
                    update_interactive_uart_package_write((u8 *)&tx_frame, wlen, UART_TIMEOUT_MS);
                }
                if (rbuf) {
                    free(rbuf);
                    rbuf = NULL;
                }
                //读失败(设备被拔出), 关闭文件句柄并终止升级, 避免继续用野指针
                if ((rlen == 0 || rlen == (u16) - 1 || rlen == (u16) - 2) && (__this->update_sta != UPDATE_STA_FAIL)) {
                    log_error("read file fail, dev offline, stop update\n");
                    ufw_file_op_close();
                    __this->update_sta = UPDATE_STA_FAIL;
                    update_baudrate = UART_DEFAULT_BAUD;
                    update_interactive_uart_package_set_baud(update_baudrate);
                    __this->cur_baudrate = update_baudrate;
                }
            }
        }
        break;

        case CMD_UART_UPDATE_END:
            log_info("CMD_UPDATE_END\n");
            if (__this->master_ctl) { //主机
                uart_update_err_code_handle(pbuf[1]);
                /* uart_send_packet(pbuf, 1); */
                uart_update_cmd(pbuf[0], NULL, 0);
            }
            break;

        case CMD_UART_UPDATE_UPDATE_LEN:
            if (__this->master_ctl) { //主机
                __this->update_total_size = READ_LIT_U32(&pbuf[1]);
                __this->update_percent = 0;
                __this->update_send_size = 0;
                log_info("update_total_size:%x\n", __this->update_total_size);
                /* uart_send_packet(pbuf, 1); */
                uart_update_cmd(pbuf[0], NULL, 0);
            }
            break;

        case CMD_UART_JEEP_ALIVE:
            if (__this->master_ctl) { //主机
                /* uart_send_packet(pbuf, 1); */
                uart_update_cmd(pbuf[0], NULL, 0);
            }
            break;
        }
    }
}


static void update_interactive_uart_task(void *p)
{
    log_info("create %s task\n", THIS_TASK_NAME);

    while (1) {
        update_process_run();
    }
}

void update_interactive_uart_init()
{
    if (!CONFIG_UPDATE_ENABLE) {
        printf(">>>%s update none\n", __func__);
        return;
    }

    //信号量和状态必须在使能UART之前准备好!
    //task_create()只是把任务挂到调度器, 不保证立即运行; 而uart_package_init()
    //是同步立即使能UART+DMA+中断的。若先使能UART, 在这段窗口(实测24~87ms)内
    //收到任何数据, 中断里的os_sem_post(&rx_sem)会操作一个还没创建的信号量,
    //OS报"OSSemPost OSEventType ERR"后进入致命死循环, 看门狗超时复位。
    os_sem_create(&__this->master_sem, 0);
    os_sem_create(&__this->rx_sem, 0);
    __this->master_ctl = 0;
    __this->master_ctl_flag = 1; //初始化打开可以设置的开关
    __this->cur_baudrate = UART_DEFAULT_BAUD;
    if (CONFIG_UPDATE_MUTIL_CPU_MASTER) {
        __this->master_ctl = 1;
        __this->master_ctl_flag = 0; //初始化打开可以设置的开关
    }
    __this->update_mutil_offset = 0;

    task_create(update_interactive_uart_task, NULL, THIS_TASK_NAME);
    update_interactive_uart_package_init((void *)uart_data_decode);
}

void update_interactive_uart_exit(void)
{
    log_info("uart update exit\n");

    if (__this->uart_timer_hdl) {
        sys_timer_del(__this->uart_timer_hdl);
    }

    /* os_sem_del(&__this->sem, 0); */
    os_sem_del(&__this->rx_sem, 0);

    ufw_file_op_close();

    update_interactive_uart_package_close();

    task_kill(THIS_TASK_NAME);
}

/*----------------------------------------------------------------------------*/
/**@brief   升级源设备(卡/U盘)下线时, 通知升级任务终止升级
  @param   logo: 下线的设备逻辑盘符, 如 sd0/udisk0; 为NULL时只判断升级是否在进行
  @note    本函数运行在dev_mg任务上下文, 而底层文件句柄属于update_interactive_uart
           任务! 该任务此刻可能正阻塞在f_read/f_seek上, 若在这里ufw_file_op_close(),
           会与升级任务的文件操作并发, 造成底层FILE/imount被提前释放(use-after-free)。
           因此这里只置标志和状态, 真正的ufw_file_op_close()由持有句柄的
           升级任务在update_process_run()里自行完成。
           状态机置为FAIL后, update_interactive_uart_get_sta()返回false,
           上层 update_interactive_task 的等待循环即可退出, 让设备正常卸载。
 */
/*----------------------------------------------------------------------------*/
void update_interactive_uart_dev_offline(const char *logo)
{
#if TCFG_DEV_MANAGER_ENABLE
    if (update_dev_logo[0] == '\0') {
        return; //本次不是从存储设备(卡/U盘)读固件(如UART_UPDATA), 无句柄需要处理
    }
    if (logo && strcmp(update_dev_logo, logo) != 0) {
        return; //下线的不是本次升级源设备
    }
    //只置标志(单字节写), 由升级任务自己关闭文件, 避免跨任务关闭引起并发释放
    __this->dev_offline_flag = 1;
    if (__this->update_sta == UPDATE_STA_READY || __this->update_sta == UPDATE_STA_START) {
        log_error("update dev offline, abort update\n");
        __this->update_sta = UPDATE_STA_FAIL;
    }
#endif
}
////////////////////////////////////////////////////

///////////////////uart_interactive_task/////////////////////////////
/////////////////交互升级任务/////////////////////////////////

u32 update_interactive_task_kill(void)
{
    u32 ret = os_task_del(INTERACTIVE_TASK);
    if (ret) {
        log_i("kill task %s: ret=%d\n", INTERACTIVE_TASK, ret);
    }

    return ret;
}

static void update_interactive_task_kill_ucos(void)
{
    int argv[3];
    argv[0] = (int)update_interactive_task_kill;
    argv[1] = 1;
    argv[2] = 0;
    os_taskq_post_type("app_core", Q_CALLBACK, 3, argv);

    while (1) {
        os_time_dly(10);
    }
}

static mutil_ufw_info *update_choose_info(mutil_ufw_info *info, u32 cnt, u8 *name, u32 name_len)
{
    mutil_ufw_info *p = NULL;
    if (info && name_len) {
        for (int i = 0; i < cnt; i++) {
            printf(">>>[test]:i = %d, name = %s, info_name = %s\n", i, name, info[i].name);
            if (memcmp((const void *)name, (const void *)info[i].name, name_len) == 0) {
                p = &info[i];
                break;
            }
        }
    }
    return p;
}



static void update_interactive_task(void *ptr)
{
    printf("\n >>>[test]:func = %s,line= %d\n", __FUNCTION__, __LINE__);
    update_target = 0;
    mutil_ufw_info *ufw_info = NULL;
    r_printf(">>>[test]:check ufw first\n");
    int cnt = update_target_check((void *)up_inter_p->p_op_api, (void *)ufw_info);
    if (cnt > 0) {
        //多芯片升级ufw结构
        ufw_info = (mutil_ufw_info *)malloc(cnt * sizeof(mutil_ufw_info));
        ASSERT(ufw_info);
        printf(">>>[test]:check ufw second\n");
        cnt = update_target_check((void *)up_inter_p->p_op_api, (void *)ufw_info);
    } else {
        update_target = 0x1; //原始的单ufw结构
    }
    u32 len = 0;
    mutil_ufw_info *p = NULL;

    //主动升级升级从机
    u8 slave_name[16] = {0};
    len = update_interactive_uart_get_machine_num(slave_name, sizeof(slave_name));
    p = update_choose_info(ufw_info, cnt, slave_name, len);
    if (p) {
        update_interactive_set_offset_addr(p->ufw_addr);//协议中设置偏移
        update_interactive_uart_send_update_ready();
        while (update_interactive_uart_get_sta()) {
            os_time_dly(10);
        }
    }

    u8 machine_num[16] = {0};
    len = update_get_machine_num((u8 *)machine_num, sizeof(machine_num));
    p = update_choose_info(ufw_info, cnt, machine_num, len);
    if (update_target  == 1 || p) {
        y_printf("\n >>>[test]:func = %s,line= %d\n", __FUNCTION__, __LINE__);
        /* while(1); */
        if (p) {
            update_set_addr_cb_hdl(p->ufw_addr);
        } else {
            update_set_addr_cb_hdl(0);
        }

#if(TCFG_UPDATE_UART_IO_EN) && (!TCFG_UPDATE_UART_ROLE)
        uart_update_set_retry_time(4); //设置回4次
#endif

        app_active_update_task_init(up_inter_p);
    }

    if (ufw_info) {
        free(ufw_info);
        ufw_info = NULL;
    }
    if (up_inter_p) {
        free(up_inter_p);
        up_inter_p = NULL;
    }

    if (update_interactive_task_en) {
#ifdef CONFIG_UCOS_ENABLE
        update_interactive_task_kill_ucos();
#else
        update_interactive_task_kill();
#endif
    }
}

int update_interactive_task_start(void *p, void (*update_set_addr_hdl)(u32), u8 task_en)
{
    int ret = 0;
    update_interactive_task_en = task_en;
    up_inter_p = malloc(sizeof(update_mode_info_t));
    memcpy(up_inter_p, p, sizeof(update_mode_info_t));
    update_set_addr_cb_hdl = update_set_addr_hdl;
    if (!up_inter_p || !up_inter_p->p_op_api || !update_set_addr_cb_hdl) {
        ret = -1;
        goto __exit;
    }
    if (task_en) {
        ret = os_task_create(update_interactive_task, NULL, 3, 1024, 512, (s8 *)INTERACTIVE_TASK);
    } else {
        update_interactive_task(NULL);
    }
__exit:
    return ret;
}


////////////////////////////////////////////////////
#endif

