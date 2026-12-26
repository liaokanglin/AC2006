#include "car_trace.h"
#include "car_board.h"
#include "car_app.h"
#include <stddef.h>

#if TCFG_CAR_UART_ENABLE

#ifndef CARPLAY_HOST_TEST
#include "system/includes.h"
#include "app_main.h"
#if TCFG_EQ_ENABLE
#include "effects/eq_config.h"
#endif
#if TCFG_APP_FM_EMITTER_EN
#include "fm_emitter/fm_emitter_manage.h"
#endif
#ifdef CAR_BOARD_GPIO_MAP
#include "gpio.h"
#include "gptimer.h"
#endif
#endif

/* 只在 UART 任务里发一帧。失败不重放已经提交的操作，避免再次切模式。 */
static enum car_cmd_result board_reply(enum car_cmd_result result, unsigned char error)
{
    int rc = error ? car_app_reply(MY_CMD_ERR, &error, 1) : car_app_reply(MY_CMD_OK, NULL, 0);
    CAR_TRACE("[BOARD] end result=%u err=%02X tx=%d\n", (unsigned)result, (unsigned)error, rc);
    (void)rc;
    return result;
}

static enum car_cmd_result set_app_mode(unsigned char mode)
{
    if (mode > 3) {
        CAR_TRACE("[BOARD] mode invalid=%u\n", (unsigned)mode);
        return board_reply(CAR_CMD_BAD_ARGUMENT, 0x01);
    }
#if !defined(CARPLAY_HOST_TEST) || defined(CAR_BOARD_HOST_MOCK)
    /* 旧板 04 01 叫 LINEIN，实际是数字音频。模拟 LINEIN 检测会占用 PA5。
     * 00 的入参 0 与关机提示音、等待关机分支不同，不执行关机操作。 */
    int msg[3] = { APP_MSG_GOTO_MODE, APP_MODE_IDLE, 0 };
    switch (mode) {
    case 0:
        break;
#if TCFG_APP_IIS_EN && TCFG_IIS_RX_NODE_ENABLE && TCFG_IIS_NODE_ENABLE
    case 1:
        msg[1] = APP_MODE_IIS;
        break;
#endif
#if TCFG_APP_BT_EN
    case 2:
        msg[1] = APP_MODE_BT;
        break;
#endif
#if TCFG_APP_FM_EN
    case 3:
        msg[1] = APP_MODE_FM;
        break;
#endif
    default:
        CAR_TRACE("[BOARD] mode=%u disabled\n", (unsigned)mode);
        return board_reply(CAR_CMD_PENDING, 0x02);
    }

    /* 使用 app_send_message2 的同一消息格式，直接检查底层入队结果。
     * app_mode_switch_handler 自行判断同模式、退出中和切换条件。ACK 仅表示
     * 系统收到了请求，模式真正进入/退出见 APP_MSG_ENTER_MODE/EXIT_MODE。 */
    int rc = os_taskq_post_type("app_core", MSG_FROM_APP, 3, msg);
    CAR_TRACE("[BOARD] mode=%u target=%d post=%d\n", (unsigned)mode, msg[1], rc);
    if (rc == OS_NO_ERR) {
        return board_reply(CAR_CMD_MATCHED, 0);
    }
#else
    CAR_TRACE("[BOARD] mode skip=no-sdk\n");
#endif
    return board_reply(CAR_CMD_PENDING, 0x02);
}

static enum car_cmd_result set_music_eq(const unsigned char *data, unsigned short len)
{
    unsigned char mode = data[0];
    if (mode > 6 || (mode == 6 && len < 11)) {
        CAR_TRACE("[BOARD] eq invalid mode=%u len=%u\n", (unsigned)mode, (unsigned)len);
        return board_reply(CAR_CMD_BAD_ARGUMENT, 0x05);
    }
#if TCFG_EQ_ENABLE
    if (mode == EQ_MODE_CUSTOM) {
        /* BR67 eq_config.c 的 custom 表连续存放十段。逐段调用
         * eq_mode_set_custom_param 会重复刷新十次，按 6951 先写表再统一更新。 */
        unsigned int sections = eq_get_table_nsection(EQ_MODE_CUSTOM);
        struct eq_seg_info *tab = eq_mode_get_seg(EQ_MODE_CUSTOM, 0);
        if (!tab || sections != 10) {
            CAR_TRACE("[BOARD] eq skip=table sections=%u\n", sections);
            return board_reply(CAR_CMD_PENDING, 0x02);
        }
        for (unsigned int i = 0; i < 10; ++i) {
            int gain = (signed char)data[i + 1];
            tab[i].gain = gain < -12 ? -12 : (gain > 12 ? 12 : gain);
        }
    }
    int rc = eq_mode_set((EQ_MODE)mode);
    CAR_TRACE("[BOARD] eq mode=%u apply=%d\n", (unsigned)mode, rc);
    if (rc == 0) {
        return board_reply(CAR_CMD_MATCHED, 0);
    }
#else
    CAR_TRACE("[BOARD] eq skip=disabled\n");
#endif
    return board_reply(CAR_CMD_PENDING, 0x02);
}

#if TCFG_APP_FM_EMITTER_EN
static enum car_cmd_result set_fm_tx(unsigned char cmd, const unsigned char *data)
{
    /* 管理器没有句柄时 start/stop/set 都是空操作，初始化成功后才会设置频率。
     * 不在命令处理里初始化射频硬件，也不自动开启发射。 */
    unsigned int freq = fm_emitter_manage_get_fre();
    if (!freq) {
        CAR_TRACE("[BOARD] fmtx skip=not-ready\n");
        return board_reply(CAR_CMD_PENDING, 0x02);
    }
    if (cmd == GX_SET_FMTX_ON_OFF) {
        if (data[0]) {
            fm_emitter_manage_start();
        } else {
            fm_emitter_manage_stop();
        }
    } else if (cmd == GX_SET_FMTX_POWER) {
        fm_emitter_manage_set_power(data[0], freq);
    } else {
        /* 频率的范围处理交给 SDK，与 6951 保持相同的低字节在前。 */
        freq = data[0] | ((unsigned int)data[1] << 8);
        fm_emitter_manage_set_fre(freq);
    }
    CAR_TRACE("[BOARD] fmtx submitted cmd=%02X freq=%u\n", (unsigned)cmd, freq);
    return board_reply(CAR_CMD_MATCHED, 0);
}
#endif

#ifdef CAR_BOARD_GPIO_MAP
/* 定版原理图确认后在板级配置中列出允许的映射，不能用旧芯片引脚号直接
 * 操作 BR67。每条为 {协议脚号, BR67脚号, 允许功能位图, 初始输出电平}。
 * 位图按 30 的功能编号，bit0 输入、bit1 输出、bit2 PWM、bit3 模拟输入。
 * 未给出映射的固件不编译表和轮询。仅 UART 任务读写，复位后必须重新登记。 */
static const struct {
    unsigned char id, io, allowed, initial;
} pins[] = CAR_BOARD_GPIO_MAP;

static struct {
    unsigned char configured; /* 0 未登记，其余为功能编号加一 */
    unsigned char previous;   /* 2 表示首次采样，0/1 是上次电平 */
} pin_state[sizeof(pins) / sizeof(pins[0])];

/* 旧板只有一组 PWM。用 SDK 的 TIMERx 自动分配，不指定或抢占定时器。
 * 30 02 只登记，33 00 才按 kHz 初始化。正常执行 33 后不发 ACK。 */
static unsigned int pwm_tid = GPTIMER_ERR_INIT_FAIL;
static unsigned char pwm_io;

static void release_pwm(void)
{
    unsigned int rc = gptimer_deinit(pwm_tid);
    CAR_TRACE("[BOARD] pwm release tid=%u rc=%u\n", pwm_tid, rc);
    (void)rc;
    pwm_tid = GPTIMER_ERR_INIT_FAIL;
}

static enum car_cmd_result pwm_command(unsigned int i, const unsigned char *data)
{
    unsigned int io = pins[i].io;
    if (data[1] == 1) {
        if (pwm_tid == GPTIMER_ERR_INIT_FAIL || io != pwm_io) {
            CAR_TRACE("[BOARD] pwm skip=not-started\n");
            return board_reply(CAR_CMD_PENDING, 0x02);
        }
        unsigned int duty = data[2] * 100u;
        unsigned int rc = gptimer_set_pwm_duty(pwm_tid, duty);
        CAR_TRACE("[BOARD] pwm duty=%u rc=%u\n", duty, rc);
        if (rc) {
            return board_reply(CAR_CMD_PENDING, 0x02);
        }
    } else {
        const struct gptimer_config cfg = {
            .pwm.freq = data[2] * 1000u,
            .pwm.duty = 0,
            .pwm.port = io / IO_GROUP_NUM,
            .pwm.pin = BIT(io % IO_GROUP_NUM),
            .mode = GPTIMER_MODE_PWM,
        };
        if (pwm_tid != GPTIMER_ERR_INIT_FAIL) {
            release_pwm();
        }
        pwm_tid = gptimer_init(TIMERx, &cfg);
        CAR_TRACE("[BOARD] pwm init freq=%u tid=%u\n", (unsigned)cfg.pwm.freq, pwm_tid);
        if (pwm_tid == GPTIMER_ERR_INIT_FAIL) {
            return board_reply(CAR_CMD_PENDING, 0x02);
        }
        pin_state[i].configured = 0;
        int rc = gpio_set_mode(IO_PORT_SPILT(io), PORT_OUTPUT_LOW);
        CAR_TRACE("[BOARD] pwm output rc=%d\n", rc);
        if (rc >= 0) {
            rc = gptimer_start(pwm_tid);
            CAR_TRACE("[BOARD] pwm start rc=%d\n", rc);
        }
        if (rc != 0) {
            release_pwm();
            return board_reply(CAR_CMD_PENDING, 0x02);
        }
        pwm_io = io;
        pin_state[i].configured = 3;
    }
    CAR_TRACE("[BOARD] end pwm submitted tid=%u reply=none\n", pwm_tid);
    return CAR_CMD_MATCHED;
}

static enum car_cmd_result gpio_command(unsigned char cmd, const unsigned char *data)
{
    unsigned int i;
    for (i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        if (pins[i].id == data[0]) {
            break;
        }
    }
    if (i == sizeof(pins) / sizeof(pins[0])) {
        CAR_TRACE("[BOARD] gpio skip=unmapped id=%u\n", (unsigned)data[0]);
        return board_reply(CAR_CMD_PENDING, 0x02);
    }

    unsigned int io = pins[i].io;
    if (io == CAR_UART_TX_PIN || io == CAR_UART_RX_PIN || io == IO_PORT_DP || io == IO_PORT_DM ||
#if TCFG_DEBUG_UART_ENABLE
        io == TCFG_DEBUG_UART_TX_PIN ||
#endif
        !gpio_hw_port_pin_judge(IO_PORT_SPILT(io))) {
        CAR_TRACE("[BOARD] gpio skip=reserved id=%u\n", (unsigned)data[0]);
        return board_reply(CAR_CMD_PENDING, 0x02);
    }

    int rc;
    if (cmd == GX_SET_BT_GPO_POL) {
        if (pin_state[i].configured != 2) {
            CAR_TRACE("[BOARD] end gpio skip=not-output reply=none\n");
            return CAR_CMD_MATCHED;
        }
        rc = gpio_write(io, data[1]);
    } else {
        unsigned int function = cmd == GX_SET_BT_PWM_PARAM ? 2 : data[1];
        if (!(pins[i].allowed & BIT(function)) || (function == 1 && pins[i].initial > 1)) {
            CAR_TRACE("[BOARD] gpio skip=direction id=%u\n", (unsigned)data[0]);
            return board_reply(CAR_CMD_PENDING, 0x02);
        }
        if (cmd == GX_SET_BT_PWM_PARAM) {
            return pwm_command(i, data);
        }
        if (function != 2 && pwm_tid != GPTIMER_ERR_INIT_FAIL && pwm_io == io) {
            release_pwm();
        }
        /* 量产 30 03 仅关闭数字输入和上下拉，不主动开始采样。 */
        if (function == 2) {
            CAR_TRACE("[BOARD] pwm register only, wait=33\n");
            rc = 0;
        } else {
            int mode = function == 0 ? PORT_INPUT_FLOATING : PORT_HIGHZ;
            if (function == 1) {
                mode = pins[i].initial ? PORT_OUTPUT_HIGH : PORT_OUTPUT_LOW;
            }
            rc = gpio_set_mode(IO_PORT_SPILT(io), mode);
        }
        pin_state[i].configured = rc < 0 ? 0 : data[1] + 1;
        pin_state[i].previous = 2;
    }
    CAR_TRACE("[BOARD] gpio id=%u op=%u rc=%d\n", (unsigned)data[0], (unsigned)data[1], rc);
    if (rc < 0) {
        return board_reply(CAR_CMD_PENDING, 0x02);
    }
    return board_reply(CAR_CMD_MATCHED, 0);
}

void car_board_poll(void)
{
    /* 沿用 6951 的 100 ms 采样间隔。复用 UART 任务，防止在定时回调里
     * 共用发送缓冲。只记录变化和第一次失败，不为每次轮询打印。 */
    static unsigned int last;
    unsigned int now = sys_timer_get_ms();
    if (now - last < 100u) {
        return;
    }
    last = now;
    for (unsigned int i = 0; i < sizeof(pins) / sizeof(pins[0]); ++i) {
        if (pin_state[i].configured != 1) {
            continue;
        }
        int value = gpio_read(pins[i].io);
        if (value != 0 && value != 1) {
            if (pin_state[i].previous != 3) {
                CAR_TRACE("[BOARD] gpio read id=%u rc=%d\n", (unsigned)pins[i].id, value);
                pin_state[i].previous = 3;
            }
            continue;
        }
        if (pin_state[i].previous != value) {
            unsigned char report[] = { pins[i].id, (unsigned char)value };
            int rc = car_app_reply(GX_SEND_BT_GPI_STAT, report, sizeof(report));
            pin_state[i].previous = value;
            CAR_TRACE("[BOARD] gpio change id=%u value=%d tx=%d\n", (unsigned)report[0], value, rc);
            (void)rc;
        }
    }
}
#endif

enum car_cmd_result car_board_command(unsigned char cmd, const unsigned char *data,
                                      unsigned short len)
{
    CAR_TRACE("[BOARD] begin cmd=%02X len=%u\n", (unsigned)cmd, (unsigned)len);
    switch (cmd) {
    case MY_SET_BT_MODE:
        return set_app_mode(data[0]);
    case MY_SET_BT_RESET:
        /* 05 在旧板直接复位，无 ACK。P33 软复位由 cp_soft_reset() 识别。 */
#if !defined(CARPLAY_HOST_TEST) || defined(CAR_BOARD_HOST_MOCK)
        CAR_TRACE("[BOARD] end reset=p33 reply=none\n");
        cpu_reset();
        return CAR_CMD_MATCHED;
#else
        CAR_TRACE("[BOARD] reset skip=no-sdk\n");
        break;
#endif
    case MY_BT_SET_PIN_PAIR:
        /* BR67 链接脚本有 bt_set_simple_pair_flag，但无公开原型和参数语义。
         * 不把 F7 临时 PIN 或 TWS 配对码当作 SSP 开关，不改 VM 或重启。 */
        CAR_TRACE("[BOARD] pair skip=no-ssp-switch\n");
        break;
    case GX_SET_UART_UPDATE:
        /* 本板业务口独占 UART1。没有已验证的 DMA 释放和升级接管路径时，
         * 禁止提前回复成功或删除当前任务。 */
        CAR_TRACE("[BOARD] update skip=uart1-in-use\n");
        break;
    case GX_SET_BT_PIN_FUNCTION:
    case GX_SET_BT_GPO_POL:
        if (data[1] > (cmd == GX_SET_BT_PIN_FUNCTION ? 3u : 1u)) {
            CAR_TRACE("[BOARD] gpio bad-arg\n");
            return board_reply(CAR_CMD_BAD_ARGUMENT, 0x05);
        }
#ifdef CAR_BOARD_GPIO_MAP
        return gpio_command(cmd, data);
#else
        CAR_TRACE("[BOARD] gpio skip=no-map\n");
#endif
        break;
    case GX_SET_BT_PWM_PARAM:
        /* 33 第二字节是操作类型，不能照搬旧赋值条件。 */
        if (data[1] > 1 || (data[1] == 0 && data[2] == 0) || (data[1] == 1 && data[2] > 100)) {
            CAR_TRACE("[BOARD] pwm bad-arg\n");
            return board_reply(CAR_CMD_BAD_ARGUMENT, 0x05);
        }
#ifdef CAR_BOARD_GPIO_MAP
        return gpio_command(cmd, data);
#else
        CAR_TRACE("[BOARD] pwm skip=no-map\n");
        break;
#endif
    case GX_SET_FMTX_ON_OFF:
    case GX_SET_FMTX_POWER:
    case GX_SET_BT_FMTX_FREQUENCY:
#if TCFG_APP_FM_EMITTER_EN
        return set_fm_tx(cmd, data);
#else
        CAR_TRACE("[BOARD] fmtx skip=disabled\n");
        break;
#endif
    case GX_SET_BT_FMRX_DAC_EQ_MODE:
        return set_music_eq(data, len);
    default:
        CAR_TRACE("[BOARD] unknown\n");
        return board_reply(CAR_CMD_UNKNOWN, 0x02);
    }
    return board_reply(CAR_CMD_PENDING, 0x02);
}

#endif /* TCFG_CAR_UART_ENABLE */
