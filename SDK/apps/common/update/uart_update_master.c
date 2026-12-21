#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".uart_update_master.data.bss")
#pragma data_seg(".uart_update_master.data")
#pragma const_seg(".uart_update_master.text.const")
#pragma code_seg(".uart_update_master.text")
#endif
#include "app_config.h"
#if(TCFG_UPDATE_UART_IO_EN) && (TCFG_UPDATE_UART_ROLE)
#include "typedef.h"
#include "update_loader_download.h"
#include "os/os_api.h"
#include "system/task.h"
#include "update.h"
#include "gpio.h"
/* #include "uart_update.h" */
#include "update_interactive_uart.h"
#include "clock.h"

#include "timer.h"
#include "utils/fs/fs.h"
#include "crc.h"

#if TCFG_DEV_MANAGER_ENABLE
#include "dev_manager.h"
#endif

#define UART_DMA_LEN        534 //528 + 6

static volatile u32 uart_to_cnt = 0;
static volatile u32 uart_file_offset = 0;
static volatile u16 rx_cnt;  //收数据计数

typedef struct _uart_updte_ctl_t {
    OS_SEM sem;
    OS_SEM rx_sem;
    volatile u16 timemax;
    volatile u16 timeout;
    volatile u8 flag;
    volatile u8 err_code;
    u8 update_sta;
    u8 update_percent;
    u32 update_total_size;
    u32 update_send_size;
    u8 rx_cmd[0x30];
    u16 cmd_len;
    u16 uart_timer_hdl;
    u32 master_cur_baudrate;
    volatile u8 dev_offline_flag;   //升级源设备(卡/U盘)已下线,待本任务自行关闭fd
} uart_update_ctl_t;

static uart_update_ctl_t uart_update_ctl;
#define __this (&uart_update_ctl)

#define LOG_TAG             "[UART_UPDATE]"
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
//命令
#define CMD_UPDATE_START    0x01
#define CMD_UPDATE_READ     0x02
#define CMD_UPDATE_END      0x03
#define CMD_SEND_UPDATE_LEN 0x04
#define CMD_KEEP_ALIVE      0x05


#define READ_LIT_U16(a)   (*((u8*)(a))  + (*((u8*)(a)+1)<<8))
#define READ_LIT_U32(a)   (*((u8*)(a))  + (*((u8*)(a)+1)<<8) + (*((u8*)(a)+2)<<16) + (*((u8*)(a)+3)<<24))

#define WRITE_LIT_U16(a,src)   {*((u8*)(a)+1) = (u8)(src>>8); *((u8*)(a)+0) = (u8)(src&0xff); }
#define WRITE_LIT_U32(a,src)   {*((u8*)(a)+3) = (u8)((src)>>24);  *((u8*)(a)+2) = (u8)(((src)>>16)&0xff);*((u8*)(a)+1) = (u8)(((src)>>8)&0xff);*((u8*)(a)+0) = (u8)((src)&0xff);}

#define THIS_TASK_NAME "uart_update"

#define THIS_UART_DEV  TCFG_UPDATE_UART_DEV
#define THIS_UART_TX  TCFG_UART_UPDATE_TX_PIN
#define THIS_UART_RX  TCFG_UART_UPDTAE_RX_PIN


static protocal_frame_t protocal_frame __attribute__((aligned(4)));
static protocal_frame_t tx_frame __attribute__((aligned(4)));       //发送专用帧缓冲,与接收解析缓冲分离
static u8 uart_decode_buf[UART_DMA_LEN] __attribute__((aligned(4))); //接收解析缓冲,中断上下文复用,避免malloc
u32 update_baudrate = 9600;             //初始波特率
/* static uart_update_cfg  update_cfg; */
void *fd = NULL;

////////////////////// 设备下线保护 //////////////////////
// 升级过程中拔卡/拔U盘后, fd 指向已释放的内存, 继续 fread/fseek 会触发
// use-after-free 死机(MMU读异常)。 这里在每次读之前检查升级源设备是否
// 仍在线, 离线则主动关闭文件并终止升级, 避免读到野指针。
#if TCFG_DEV_MANAGER_ENABLE
static char update_dev_logo[16];   //升级源设备逻辑盘符, 如 sd0/udisk0

// 从升级路径 "storage/udisk0/C/*.UFW" 中解析出逻辑盘符 "udisk0"
static void ufw_update_dev_logo_set(const char *update_path)
{
    const char *p, *e;
    update_dev_logo[0] = '\0';
    if (!update_path) {
        return;
    }
    p = strstr(update_path, "storage/");
    if (!p) {
        return;
    }
    p += sizeof("storage/") - 1;
    e = strchr(p, '/');
    if (!e) {
        e = p + strlen(p);
    }
    if ((e - p) > 0 && (e - p) < (int)sizeof(update_dev_logo)) {
        memcpy(update_dev_logo, p, e - p);
        update_dev_logo[e - p] = '\0';
    }
}

// 升级源设备是否在线, 离线返回false
static bool ufw_update_dev_online(void)
{
    if (update_dev_logo[0] == '\0') {
        return true; //未能解析盘符时不拦截, 避免影响非存储类升级
    }
    return dev_manager_online_check_by_logo(update_dev_logo, 0) != 0;
}
#else
static void ufw_update_dev_logo_set(const char *update_path)
{
    (void)update_path;
}
static bool ufw_update_dev_online(void)
{
    return true;
}
#endif

u32 uart_dev_receive_data(void *buf, u32 relen, u32 addr);

enum {
    RX_DATA_READY = 0,
    RX_DATA_TIMEOUT,
    RX_DATA_SUCC,
};

//////////////////////package body ///////////////////
//封装接口，便于替换多种协议

static void uart_package_init(void (*cb)(void *, u32))
{
    update_interactive_uart_hw_init(THIS_UART_DEV, (void *)cb);
}

static void uart_update_set_baud(u32 baudrate)
{
    update_interactive_uart_set_baud(THIS_UART_DEV, baudrate);
}

static u32 uart_update_read_no_timeout(u8 *data, u32 len)
{
    u32 rlen = update_interactive_uart_read_no_timeout(THIS_UART_DEV, data, len);
    return rlen;
}

static u32 uart_update_write(u8 *data, u32 len, u32 timeout_ms)
{
    u32 wlen = update_interactive_uart_write(THIS_UART_DEV, data, len, timeout_ms);
    return wlen;
}

static void uart_close_deal(void)
{
    update_interactive_uart_close_deal(THIS_UART_DEV);
}

static void uart_set_dir(u8 mode)
{
    update_interactive_uart_set_dir(THIS_UART_DEV, mode);
}
///////////////////////////////// ///////////////////

void uart_data_decode(u8 *data_buf, u32 data_len)
{
    u8 *buf = NULL;
    u32 len = 0;
    if (data_buf == NULL || data_len == 0) {
        buf = uart_decode_buf;
        len = uart_update_read_no_timeout(buf, UART_DMA_LEN);
    } else {
        buf = data_buf;
        len = data_len;
    }

    u16 crc, crc0, i, ch;
    /* printf("decode_len:%d\n", len); */
    /* put_buf(buf, len); */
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
                    __this->timemax = 0;
                    if (protocal_frame.data.length <= sizeof(__this->rx_cmd)) {
                        memcpy(__this->rx_cmd, &(protocal_frame.data.data), protocal_frame.data.length);
                        __this->flag = RX_DATA_SUCC;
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

static bool uart_send_packet(u8 *buf, u16 length)
{
    bool ret = true;
    u16 crc;
    u8 *buffer;

    //使用独立的发送缓冲,不能和接收解析共用protocal_frame:
    //发送侧会重写length字段,而接收中断每收一字节都要读length判断帧结束,
    //共用会导致解析途中length被改、rx_cnt失去边界而越界。
    buffer = (u8 *)&tx_frame;
    tx_frame.data.mark0 = SYNC_MARK0;
    tx_frame.data.mark1 = SYNC_MARK1;
    tx_frame.data.length = length;
    memcpy((char *)&buffer[4], buf, length);
    crc = CRC16(buffer, length + SYNC_SIZE - 2);
    memcpy(buffer + 4 + length, &crc, 2);
    uart_set_dir(0);//设为输出
    uart_update_write((u8 *)&tx_frame, length + SYNC_SIZE, 100);
    uart_set_dir(1);
    return ret;
}

//read file by file operation handle
u32 ufw_data_read_api(u8 *buff, u32 addr, u32 size)
{
    //To do...
    if (fd == NULL) {
        return 0;
    }
    //设备已下线(拔卡/拔U盘)则不再读, 防止fread踩到已释放的内存
    if (!ufw_update_dev_online()) {
        log_error("update dev offline, stop read\n");
        return 0;
    }
    fseek(fd, addr,  SEEK_SET);
    return fread(buff, size, 1, fd);
}

//open file and get file operation handle
bool ufw_file_op_init(char *update_path)
{
    if (fd) {
        fclose(fd);
    }
    ufw_update_dev_logo_set(update_path); //记录升级源设备盘符, 用于拔插检测
    //To do
    fd = fopen(update_path, "r");
    if (!fd) {
        return false;
    }
    return true;
}

//close the file and release resource
void ufw_file_op_close(void)
{
    if (fd) {
        fclose(fd);
        fd = NULL;
    }
    //To do
}

static u32 update_data_read_from_file(void *p, u32 addr, u32 len)
{
    u8 *buffer;
    struct file_info *p_file_info;
    u32 read_len = 0;

    if (len > FILE_READ_UNIT) {
        return (u32) - 1;
    }

    buffer = malloc(len + sizeof(struct file_info));
    if (buffer) {
        p_file_info = (struct file_info *)buffer;
        p_file_info->cmd = CMD_UART_UPDATE_READ;
        p_file_info->addr = addr;
        p_file_info->len = len;
        read_len = ufw_data_read_api(buffer + sizeof(struct file_info), addr, len);
    } else {
        return (u32) - 2;
    }

    if (read_len > 0) {
        uart_send_packet(buffer, len + sizeof(struct file_info));
    } else if (__this->update_sta != UPDATE_STA_FAIL) {
        //读取失败(设备已被拔出), 关闭文件句柄并终止升级, 避免继续用野指针
        log_error("read file fail, dev offline, stop update\n");
        ufw_file_op_close();
        __this->update_sta = UPDATE_STA_FAIL;
        update_baudrate = UART_DEFAULT_BAUD;
        uart_update_set_baud(update_baudrate);
        __this->master_cur_baudrate = update_baudrate;
    }

    if (buffer) {
        free(buffer);
    }

    return read_len;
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


static int uart_update_wait_rev_data(timeout)
{
    u32 err;
    __this->flag = RX_DATA_READY;
    __this->timeout = 0;
    __this->timemax = (timeout + 1) / TIME_TICK_UNIT;

    err = os_sem_pend(&__this->rx_sem, 2000);

    if (OS_NO_ERR != err) {
        log_info("wait tm out\n");
    }

    __this->timemax = __this->timeout = 0;

    if (__this->flag == RX_DATA_SUCC) {
        return TRUE;
    }

    return FALSE;
}

int uart_update_api_write_then_read(u8 *buf, u8 length, u8 timeout)
{
    int ret = FALSE;

    uart_send_packet(buf, length);
    if (timeout) {
        ret = uart_update_wait_rev_data(timeout);
    }

    return ret;
}

bool uart_update_send_update_ready(char *file_update_path)
{
    u8 ut_cmd[1];
    ut_cmd[0] = CMD_UART_UPDATE_READY;

    if (ufw_file_op_init(file_update_path)) {
        __this->update_sta = UPDATE_STA_READY;
        uart_send_packet(ut_cmd, sizeof(ut_cmd));
        log_info("uart_update_send_update_ready\n");
        return TRUE;
    }

    return FALSE;
}

bool get_uart_update_sta(void)
{
    return (__this->update_sta == UPDATE_STA_READY || __this->update_sta == UPDATE_STA_START) ?  TRUE : FALSE;
}

static void update_process_run(void)
{
    u16 timeout = 0;
    update_baudrate = UART_DEFAULT_BAUD;
    uart_update_set_baud(update_baudrate);

    __this->update_total_size = 0;
    __this->update_percent = 0;
    __this->update_send_size = 0;

    u8 *pbuf = (u8 *)&__this->rx_cmd;
    while (1) {
        //升级源设备(卡/U盘)已下线: 由本任务(持有fd)安全关闭文件并终止升级。
        //不能在dev_mg任务里关, 否则与本任务的fread并发导致use-after-free。
        if (__this->dev_offline_flag) {
            __this->dev_offline_flag = 0;
            log_error("dev offline, close update file\n");
            ufw_file_op_close();
            __this->update_sta = UPDATE_STA_FAIL;
            update_baudrate = UART_DEFAULT_BAUD;
            if (__this->master_cur_baudrate != update_baudrate) {
                uart_update_set_baud(update_baudrate);
                __this->master_cur_baudrate = update_baudrate;
            }
        }

        if (OS_NO_ERR != os_sem_pend(&__this->rx_sem, timeout)) {
            log_info("uart_timeout\n");
            __this->update_sta = UPDATE_STA_TIMEOUT;
            update_baudrate = 9600;
            if (__this->master_cur_baudrate != update_baudrate) {
                uart_update_set_baud(update_baudrate);
                __this->master_cur_baudrate = update_baudrate;
            }
            continue;
        }

        //os_time_dly(1);

        switch (pbuf[0]) {
        case CMD_UPDATE_START:
            if (__this->update_sta == UPDATE_STA_READY || __this->update_sta == UPDATE_STA_START || ((__this->update_sta == UPDATE_STA_TIMEOUT) && ufw_update_dev_online())) {
                log_info("CMD_UPDATE_START\n");
                timeout = 800;
                __this->update_sta = UPDATE_STA_START;
                update_baudrate = UART_UPDATE_BAUD;
                WRITE_LIT_U32(pbuf + 1, update_baudrate);
                uart_send_packet(pbuf, 1 + sizeof(u32));
                log_info("use baud:%x\n", update_baudrate);
                if (__this->master_cur_baudrate != update_baudrate) {
                    uart_update_set_baud(update_baudrate);
                    __this->master_cur_baudrate = update_baudrate;
                }
            }
            break;

        case CMD_UPDATE_READ: {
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
            log_info("CMD_UPDATE_READ\n");
            update_data_read_from_file(NULL, addr, len);
        }
        break;

        case CMD_UPDATE_END:
            log_info("CMD_UPDATE_END\n");
            uart_update_err_code_handle(pbuf[1]);
            uart_send_packet(pbuf, 1);
            ufw_file_op_close();
            break;

        case CMD_SEND_UPDATE_LEN:
            __this->update_total_size = READ_LIT_U32(&pbuf[1]);
            __this->update_percent = 0;
            __this->update_send_size = 0;
            log_info("update_total_size:%x\n", __this->update_total_size);
            uart_send_packet(pbuf, 1);
            break;

        case CMD_KEEP_ALIVE:
            uart_send_packet(pbuf, 1);
            break;

        }
    }
}

static void uart_timeout_handler(void *priv)
{
    if (__this->timemax) {
        __this->timeout++;
        if (__this->timeout > __this->timemax) {
            __this->timemax = 0;
            __this->flag = RX_DATA_TIMEOUT;
            os_sem_post(&__this->rx_sem);
        }
    }
}

static void update_loader_download_task(void *p)
{
    log_info("create %s task\n", THIS_TASK_NAME);

    while (1) {
        update_process_run();
    }
}

void uart_update_init()
{
    if (!CONFIG_UPDATE_ENABLE) {
        printf(">>>%s update none\n", __func__);
        return;
    }

    //信号量必须在使能UART之前准备好!
    //task_create()不保证任务立即运行, 而uart_package_init()是同步立即使能UART的。
    //若顺序反了, 使能后到任务创建信号量之间收到数据, 中断里的os_sem_post()
    //会操作未创建的信号量, 导致OS致命错误(OSSemPost OSEventType ERR)。
    os_sem_create(&__this->sem, 0);
    os_sem_create(&__this->rx_sem, 0);
    __this->master_cur_baudrate = 9600;

    task_create(update_loader_download_task, NULL, THIS_TASK_NAME);
    uart_package_init((void *)uart_data_decode);
}

void uart_update_exit(void)
{
    log_info("uart update exit\n");

    if (__this->uart_timer_hdl) {
        sys_timer_del(__this->uart_timer_hdl);
    }

    os_sem_del(&__this->sem, 0);
    os_sem_del(&__this->rx_sem, 0);

    ufw_file_op_close();

    uart_close_deal();

    task_kill(THIS_TASK_NAME);
}

/*----------------------------------------------------------------------------*/
/**@brief   升级源设备(卡/U盘)下线时, 通知升级任务终止升级
  @param   logo: 下线的设备逻辑盘符, 如 sd0/udisk0; 为NULL时只判断升级是否在进行
  @note    本函数运行在dev_mg任务上下文, 而fd属于uart_update任务!
           升级任务此刻可能正阻塞在fread(fd)上, 若在这里fclose(fd), 会与
           升级任务的读写并发, 造成FILE/imount被提前释放(use-after-free)。
           因此这里只置标志和状态, 真正的ufw_file_op_close()由持有fd的
           升级任务在update_process_run()里自行完成。
           状态机置为FAIL后, get_uart_update_sta()返回false, 上层dev_update
           的等待循环即可退出, 从而让设备正常卸载。
 */
/*----------------------------------------------------------------------------*/
void uart_update_dev_offline(const char *logo)
{
#if TCFG_DEV_MANAGER_ENABLE
    if (update_dev_logo[0] && logo) {
        if (strcmp(update_dev_logo, logo) != 0) {
            return; //下线的不是本次升级源设备
        }
    }
#endif
    //只置标志(单字节写), 由升级任务自己关闭fd, 避免跨任务关闭引起并发释放
    if (fd != NULL) {
        __this->dev_offline_flag = 1;
    }
    if (__this->update_sta == UPDATE_STA_READY || __this->update_sta == UPDATE_STA_START) {
        log_error("update dev offline, abort update\n");
        __this->update_sta = UPDATE_STA_FAIL;
    }
}

static void clock_critical_enter(void)
{

}

static void clock_critical_exit(void)
{
    uart_update_set_baud(update_baudrate);
}
CLOCK_CRITICAL_HANDLE_REG(uart_update, clock_critical_enter, clock_critical_exit)







#endif
