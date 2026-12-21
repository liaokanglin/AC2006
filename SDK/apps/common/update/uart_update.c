#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".uart_update.data.bss")
#pragma data_seg(".uart_update.data")
#pragma const_seg(".uart_update.text.const")
#pragma code_seg(".uart_update.text")
#endif
#include "typedef.h"
#include "app_config.h"

#if(TCFG_UPDATE_UART_IO_EN) && (!TCFG_UPDATE_UART_ROLE)
#include "update_loader_download.h"
#include "os/os_api.h"
#include "system/task.h"
#include "update.h"
#include "gpio.h"
/* #include "uart_update.h" */
#include "update_interactive_uart.h"
#include "crc.h"
#include "clock.h"
#include "timer.h"


#define UART_DMA_LEN        534 //528 + 6
static volatile u32 update_mutil_offset = 0; //新的ufw格式的偏移补偿（ufw套ufw的形式）

static volatile u32 uart_to_cnt = 0;
static volatile u32 uart_file_offset = 0;
static volatile u16 rx_cnt;  //收数据计数
static void (*uart_update_resume_hdl)(void *priv) = NULL;
static int (*uart_update_sleep_hdl)(void *priv) = NULL;

#define LOG_TAG             "[UART_UPDATE]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

static u32 retry_time = 4;//重试n次
#define PACKET_TIMEOUT      200//ms

//命令
#define CMD_UPDATE_START    0x01
#define CMD_UPDATE_READ     0x02
#define CMD_UPDATE_END      0x03
#define CMD_SEND_UPDATE_LEN 0x04
#define CMD_KEEP_ALIVE      0x05

#define UART_DEFAULT_BAUD   9600
#define MSG_BAUD_TIMEOUT    0x5     //主机静默超时, 通知升级任务复位波特率

//主机静默判定阈值。必须大于主机侧的超时(update_process_run 里
//os_sem_pend(&rx_sem, 800) = 800 tick = 8s): 从机若先退回9600而主机还停在
//500000, 这段窗口里拔插U盘两端波特率对不上, 必然丢一轮。
#define MASTER_OFFLINE_MS       10000
#define CHECK_PERIOD_MS         100     //静默检测/抑制倒计时的节拍
#define MASTER_OFFLINE_TICK     (MASTER_OFFLINE_MS / CHECK_PERIOD_MS)

//init 或升级结束后的重入抑制时长。库把"update"任务真正kill掉是异步的
//(active_update_exit() 里 os_time_dly(10) 空转 >=100ms), 这段窗口库自己的
//task_run 守卫已经失效, 只能由本标志继续挡住, 否则重名 task_create("update")
//会触发 ASSERT 死机。
#define UPDATE_TASK_GUARD_MS    2000
#define UPDATE_TASK_GUARD_TICK  (UPDATE_TASK_GUARD_MS / CHECK_PERIOD_MS)


#define READ_LIT_U16(a)   (*((u8*)(a))  + (*((u8*)(a)+1)<<8))
#define READ_LIT_U32(a)   (*((u8*)(a))  + (*((u8*)(a)+1)<<8) + (*((u8*)(a)+2)<<16) + (*((u8*)(a)+3)<<24))

#define WRITE_LIT_U16(a,src)   {*((u8*)(a)+1) = (u8)(src>>8); *((u8*)(a)+0) = (u8)(src&0xff); }
#define WRITE_LIT_U32(a,src)   {*((u8*)(a)+3) = (u8)((src)>>24);  *((u8*)(a)+2) = (u8)(((src)>>16)&0xff);*((u8*)(a)+1) = (u8)(((src)>>8)&0xff);*((u8*)(a)+0) = (u8)((src)&0xff);}

#define THIS_TASK_NAME "uart_update"

#define THIS_UART_DEV  TCFG_UPDATE_UART_DEV
#define THIS_UART_TX  TCFG_UART_UPDATE_TX_PIN
#define THIS_UART_RX  TCFG_UART_UPDTAE_RX_PIN


static protocal_frame_t protocal_frame __attribute__((aligned(4)));
static u8 uart_decode_buf[UART_DMA_LEN] __attribute__((aligned(4))); //接收解析缓冲,中断上下文复用,避免malloc
u32 update_baudrate = 9600;             //软件记录的当前波特率
static u32 cur_baudrate = UART_DEFAULT_BAUD; //已下到硬件的波特率
static u8 update_start = 0;
static volatile u8 update_task_guard = 0; //>0表示抑制再次init, 每CHECK_PERIOD_MS递减
static u16 baud_timeout_timer_hdl = 0;  //主机静默检测定时器
static volatile u16 baud_idle_tick = 0; //距上次收到合法帧的节拍数, 只由定时器回调改写
static volatile u8 baud_frame_rx = 0;   //接收中断置位: 收到过合法帧, 待定时器回调消费
static volatile u8 master_offline = 0;  //主机静默超时, 收到合法帧后清除
/* static uart_update_cfg  update_cfg; */

u32 uart_dev_receive_data(void *buf, u32 relen, u32 addr);

enum {
    SEEK_SET = 0x0,
    SEEK_CUR = 0x1,
    SEEK_END = 0X2,
};

//////////////////////package body ///////////////////
//封装接口，便于替换多种协议

static void uart_package_init(void (*cb)(void *, u32))
{
    update_interactive_uart_hw_init(THIS_UART_DEV, (void *)cb);
}

static void uart_update_set_baud(u32 baudrate)
{
    cur_baudrate = baudrate; //硬件波特率的唯一出口, 静默检测据此判断当前是否高速档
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


static void uart_update_hdl_register(void (*resume_hdl)(void *priv), int (*sleep_hdl)(void *priv))
{
    uart_update_resume_hdl = resume_hdl;
    uart_update_sleep_hdl  = sleep_hdl;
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
    u8 machine_num[16] = {0};
    u32 len = update_get_machine_num((u8 *)machine_num, sizeof(machine_num));
    if (len && (len + 1) <= 16) {
        update_param_ext_fill(p, EXT_MUTIL_UPDATE_NAME, (u8 *)machine_num, len + 1); //多出一个0，便于strlen获取长度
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
        printf("state:%x err:%x\n", ret_code->stu, ret_code->err_code);
    }

    switch (state) {
    case UPDATE_CH_EXIT:
        //升级流程结束。库还要等 app_core 异步把"update"任务kill掉(>=100ms),
        //这段窗口库的task_run守卫已经失效, 由本标志继续挡住重入。
        update_task_guard = UPDATE_TASK_GUARD_TICK;
        if (support_dual_bank_update_en) {
            if ((0 == ret_code->stu) && (0 == ret_code->err_code)) {
                log_info("uart dualbank update succ\n");
                update_result_set(UPDATA_SUCC);
                cpu_reset();
            } else {
                log_info("uart dualbank update fail\n");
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
                uart_update_set_baud(9600);
                update_result_set(UPDATA_DEV_ERR);
                cpu_reset();
            }
        }

        break;

    default:
        break;
    }
}
static void uart_update_callback(void *priv, u8 type, u8 cmd)
{
    /* printf("cmd:%x\n", cmd); */
    /* if (cmd == UPDATE_LOADER_OK) { */
    /*     update_mode_api(type, update_baudrate, update_cfg.tx, update_cfg.rx); */
    /* } else { */
    /*     //失败将波特率设置回初始,并重置变量 */
    /*     rx_cnt = 0; */
    /*     update_baudrate = 9600; */
    /*     uart_file_offset = 0; */
    /*     uart_update_set_baud(update_baudrate); */
    /*     //uart_hw_init(update_cfg, uart_data_decode); */
    /* } */
}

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
        } else {
            protocal_frame.raw_data[rx_cnt++] = ch;
            if (rx_cnt == (protocal_frame.data.length + SYNC_SIZE)) {
                rx_cnt = 0;
                crc = CRC16(protocal_frame.raw_data, protocal_frame.data.length + SYNC_SIZE - 2);
                memcpy(&crc0, &protocal_frame.raw_data[protocal_frame.data.length + SYNC_SIZE - 2], 2);
                if (crc0 == crc) {
                    baud_frame_rx = 1; //收到合法帧, 只置标志; 计数由任务上下文复位, 避免读-改-写竞态
                    master_offline = 0; //主机在线, 解除掉线判定
                    switch (protocal_frame.data.data[0]) {
                    case CMD_UART_UPDATE_START:
                        log_info("CMD_UART_UPDATE_START\n");
                        os_taskq_post_msg(THIS_TASK_NAME, 1, MSG_UART_UPDATE_START_RSP);
                        break;
                    case CMD_UART_UPDATE_READ:
                        log_info("CMD_UART_UPDATE_READ\n");
                        if (uart_update_resume_hdl) {
                            uart_update_resume_hdl(NULL);
                        }
                        break;
                    case CMD_UART_UPDATE_END:
                        log_info("CMD_UART_UPDATE_END\n");
                        break;
                    case CMD_UART_UPDATE_UPDATE_LEN:
                        log_info("CMD_UART_UPDATE_LEN\n");
                        break;
                    case CMD_UART_JEEP_ALIVE:
                        log_info("CMD_UART_KEEP_ALIVE\n");
                        break;
                    case CMD_UART_UPDATE_READY:
                        log_info("CMD_UART_UPDATE_READY\n");
                        update_start  = 1;
                        os_taskq_post_msg(THIS_TASK_NAME, 1, MSG_UART_UPDATE_READY);
                        break;
                    default:
                        log_info("unkown cmd...\n");
                        break;
                    }
                } else {
                    rx_cnt = 0;
                }
            }
        }
    }
}

static bool uart_send_packet(u8 *buf, u16 length)
{
    bool ret = TRUE;
    u16 crc;
    u8 *buffer;

    buffer = (u8 *)&protocal_frame;
    protocal_frame.data.mark0 = SYNC_MARK0;
    protocal_frame.data.mark1 = SYNC_MARK1;
    protocal_frame.data.length = length;
    memcpy((char *)&buffer[4], buf, length);
    crc = CRC16(buffer, length + SYNC_SIZE - 2);
    memcpy(buffer + 4 + length, &crc, 2);
    uart_set_dir(0);//设为输出
    put_buf((u8 *)&protocal_frame, length + SYNC_SIZE);
    uart_update_write((u8 *)&protocal_frame, length + SYNC_SIZE, 100);
    uart_set_dir(1);
    return ret;
}

void uart_update_set_retry_time(u32 time)
{
    retry_time = time;
}

u32 uart_dev_receive_data(void *buf, u32 relen, u32 addr)
{
    u8 i;
    struct file_info file_cmd;
    for (i = 0; i < retry_time; i++) {
        if (master_offline) {
            //主机已静默超时, 再重试也只是白等(每轮5s), 直接报错让升级流程尽快退出
            putchar('R');
            return -1;
        }
        if (i > 0) {
            putchar('r');
        }
        file_cmd.cmd = CMD_UPDATE_READ;
        file_cmd.addr = addr;
        file_cmd.len = relen;
        uart_send_packet((u8 *)&file_cmd, sizeof(file_cmd));
        if (uart_update_sleep_hdl) {
            if (uart_update_sleep_hdl(NULL) == OS_TIMEOUT) {
                printf("uart_sleep\n");
                continue;
            }
        }
        memcpy(&file_cmd, protocal_frame.data.data, sizeof(file_cmd));
        if ((file_cmd.cmd != CMD_UPDATE_READ) || (file_cmd.addr != addr) || (file_cmd.len != relen)) {
            continue;
        }
        memcpy(buf, &protocal_frame.data.data[sizeof(file_cmd)], protocal_frame.data.length - sizeof(file_cmd));
        return (protocal_frame.data.length - sizeof(file_cmd));
    }
    putchar('R');
    return -1;
}

bool uart_update_cmd(u8 cmd, u8 *buf, u32 len)
{
    u8 *pbuf, i;
    //for (i = 0; i < RETRY_TIME; i++)
    {
        pbuf = protocal_frame.data.data;
        pbuf[0] = cmd;
        if (buf) {
            memcpy(pbuf + 1, buf, len);
        }
        uart_send_packet(pbuf, len + 1);
    }
    return TRUE;
}

static void uart_update_set_offset_addr(u32 offset)
{
    y_printf(">>>[test]: set offset = 0x%x\n", offset);
    update_mutil_offset = offset;
    uart_file_offset = update_mutil_offset;
}


extern const update_op_api_t uart_ch_update_op;
void uart_update_recv(u8 cmd, u8 *buf, u32 len)
{
    u32 baudrate = 9600;
    switch (cmd) {
    case CMD_UPDATE_START:
        memcpy(&baudrate, buf, 4);
        g_printf("CMD_UPDATE_START:%d\n", baudrate);
        if (update_baudrate != baudrate) {
            update_baudrate = baudrate;
            uart_update_set_baud(baudrate);
            uart_update_cmd(CMD_UPDATE_START, (u8 *)&update_baudrate, 4);
        } else if (!update_task_guard) {
            //主机每收到一个START就回一个START, 从机每收到一个READY就发一个START,
            //两边都没有次数限制; 若不加拦, 短时间内的第二次START会再进一次
            //app_active_update_task_init()。升级库的重入守卫靠的是任务体里才置位的
            //task_run, task_create()返回后到新任务真正跑起来之间守卫是失效的,
            //此时会重名创建"update"任务, 触发ASSERT死机。
            update_task_guard = UPDATE_TASK_GUARD_TICK;
            update_mode_info_t info = {
                .type = UART_UPDATA,
                .state_cbk =  uart_update_state_cbk,
                .p_op_api = &uart_ch_update_op,
                .task_en = 1,
            };
#if CONFIG_UPDATE_MUTIL_CPU_UART
            update_interactive_task_start(&info, uart_update_set_offset_addr, 0);
#else
            app_active_update_task_init(&info);
#endif
        }
        break;

    case CMD_UPDATE_END:
        break;

    case CMD_SEND_UPDATE_LEN:
        break;

    default:
        break;
    }
}


bool uart_send_update_len(u32 update_len)
{
    u8 cmd[4];
    WRITE_LIT_U32(&cmd[0], update_len);
    return uart_update_cmd(CMD_SEND_UPDATE_LEN, cmd, 4);
}

bool get_uart_update_sta(void)
{
    return update_start;
}



u16 uart_f_open(void)
{
    return 1;
}

u16 uart_f_read(void *handle, u8 *buf, u16 relen)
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

int uart_f_seek(void *fp, u8 type, u32 offset)
{
    if (type == SEEK_SET) {
        offset += update_mutil_offset;
        uart_file_offset = offset;
    } else if (type == SEEK_CUR) {
        uart_file_offset += offset;
    }
    return 0;//FR_OK;
}

u16 uart_f_stop(u8 err)
{
    uart_update_cmd(CMD_UPDATE_END, &err, 1);
    update_baudrate = 9600;             //把波特率设置回9600
    //这里不能顺手改硬件波特率: 主机此时多半还停在500000(它的超时是8s),
    //从机先退回9600会让两端对不上。硬件的复位统一交给静默检测(>主机超时)处理。
    return 0;
}



const update_op_api_t uart_ch_update_op = {
    .ch_init = uart_update_hdl_register,
    .f_open  = uart_f_open,
    .f_read  = uart_f_read,
    .f_seek  = uart_f_seek,
    .f_stop  = uart_f_stop,
};

/*----------------------------------------------------------------------------*/
/**@brief   主机静默检测 + 重入抑制倒计时
  @param   priv: 未使用
  @note    从机跟随主机切换到高速波特率后, 若主机中途异常退出或拔掉升级源设备,
           从机会一直停留在高速波特率上; 主机之后重新按9600发起握手, 双方波特率
           对不上, 从机再也进不了升级流程(app_active_update_task_init)。
           这里累计收不到合法帧的节拍数, 超时后通知升级任务把波特率退回9600,
           并唤醒正卡在等待应答的升级任务, 让它尽快退出。
           阈值必须大于主机自己的超时(8s), 否则从机先退回9600会造成新的不一致窗口。
 */
/*----------------------------------------------------------------------------*/
static void uart_update_baud_timeout_handler(void *priv)
{
    if (update_task_guard) {
        //递减是读-改-写: 升级库任务(UPDATE_CH_EXIT)和接收任务(uart_update_recv)
        //都可能同时把守卫重设为满值, 不加保护会"读旧值 -> 对方存满值 -> 写回旧值-1",
        //把 2s 的守卫缩到几百 ms, 正好漏掉它要挡的重入窗口。
        CPU_CRITICAL_ENTER();
        update_task_guard--;
        CPU_CRITICAL_EXIT();
    }

    if (baud_frame_rx) {
        //接收中断收到过合法帧: 在此消费标志并清零计数。
        //计数只由本上下文改写, 避免与中断清零构成读-改-写竞态而误判超时。
        baud_frame_rx = 0;
        baud_idle_tick = 0;
        return;
    }
    if (cur_baudrate == UART_DEFAULT_BAUD) {
        baud_idle_tick = 0; //已是默认波特率, 无需检测
        return;
    }
    if (baud_idle_tick < MASTER_OFFLINE_TICK) {
        baud_idle_tick++;
    }
    if (baud_idle_tick >= MASTER_OFFLINE_TICK) {
        if (!master_offline) {
            master_offline = 1; //判定主机掉线, 让升级任务不再白等重试
            if (uart_update_resume_hdl) {
                uart_update_resume_hdl(NULL); //唤醒卡在等应答的升级任务, 让它尽快退出
            }
        }
        //不在这里"已上报就早退": 计数若被交错写坏成大于门限, 早退会让它永远不再上报。
        //重复上报由升级任务幂等处理, 且它把波特率退回默认后这里自然停止。
        os_taskq_post_msg(THIS_TASK_NAME, 1, MSG_BAUD_TIMEOUT);
    }
}

static void update_loader_download_task(void *p)
{
    int ret;
    int msg[8];
    /*const uart_bus_t *uart_bus;*/
    u32 uart_rxcnt = 0;

    while (1) {
        ret = os_taskq_pend("taskq", msg, ARRAY_SIZE(msg));
        if (ret != OS_TASKQ) {
            continue;
        }
        if (msg[0] != Q_MSG) {
            continue;
        }
        switch (msg[1]) {
        case MSG_UART_UPDATE_READY:
            uart_update_cmd(CMD_UPDATE_START, NULL, 0);
            break;

        case MSG_UART_UPDATE_START_RSP:         //收到START_RSP 进行波特率设置设置
            log_info("MSG_UART_UPDATE_START_RSP\n");
            uart_update_recv(protocal_frame.data.data[0], &protocal_frame.data.data[1], protocal_frame.data.length - 1);
            break;

        case MSG_UART_UPDATE_READ_RSP:
            log_info("MSG_UART_UPDATE_READ_RSP\n");
            break;

        case MSG_BAUD_TIMEOUT:
            //长时间收不到合法帧, 主机可能已异常退出: 退回默认波特率等待重新握手。
            //期间若又收到过合法帧(中断置了标志), 则不复位, 交给定时器去清计数。
            if (baud_frame_rx) {
                baud_frame_rx = 0;
                break;
            }
            if (baud_idle_tick >= MASTER_OFFLINE_TICK) {
                update_baudrate = UART_DEFAULT_BAUD;
                if (cur_baudrate != UART_DEFAULT_BAUD) {
                    uart_update_set_baud(UART_DEFAULT_BAUD);
                    log_error("master offline, baud back to %d\n", UART_DEFAULT_BAUD);
                }
            }
            break;

        default:
            log_info("unkown msg..............\n");
            break;
        }
    }
}

void uart_update_init()
{
    if (!CONFIG_UPDATE_ENABLE) {
        printf(">>>%s update none\n", __func__);
        return;
    }
    //主机静默检测: 从机切到高速波特率后主机若异常/拔出升级源设备,
    //由它把硬件波特率退回9600, 并唤醒卡住的升级任务让它尽快退出
    if (!baud_timeout_timer_hdl) {
        baud_timeout_timer_hdl = sys_timer_add(NULL, uart_update_baud_timeout_handler, CHECK_PERIOD_MS);
    }
    task_create(update_loader_download_task, NULL, THIS_TASK_NAME);
    uart_package_init((void *)uart_data_decode);
    printf(">>>%s successful\n", __func__);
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
