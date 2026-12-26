#include "car_trace.h"
#include "car_cmd.h"
#include "car_app.h"
#include "car_device.h"
#include "car_board.h"
#include "car_frame.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#include "car_ble.h"
#include "car_media.h"
#endif
#include <string.h>

/*
 * 命令号、参数位置及应答顺序按 AC695 的 gx_uart.c 生效分支整理。
 * 下表含 gx_uart_event_handler 的 64 个 case 和提前处理的 B1。
 * 长度指载荷，不含 8 字节帧头和 2 字节校验。min 为读取参数所需的最小值，
 * 不读取参数的查询仍允许主控带附加字节，保持旧代码的兼容性。
 */
#define UART_CMD_DATA_CAPACITY 1024u

enum car_mode_limit {
    ANY_MODE,
    BT_ONLY,    /* 旧 APP_BT_TASK，不能以手机在线代替前台模式判断 */
    FM_ONLY     /* AC695 的 FM 接收任务未启用，正常返回 01 06 */
};

struct cmd_rule {
    unsigned char cmd;
    unsigned char minimum;
    unsigned char mode;
};

static const struct cmd_rule rules[] = {
    {MY_TURN_ON_BT,                  0, ANY_MODE},
    {MY_TURN_OFF_BT,                 0, ANY_MODE},
    {MY_SET_BT_MODE,                 1, ANY_MODE},
    {MY_SET_BT_RESET,                0, ANY_MODE},
    {MY_BT_SET_PIN_PAIR,             1, ANY_MODE},
    {GX_BT_SET_RFCOMUUID_CONN,       1, ANY_MODE},
    {GX_SET_UART_UPDATE,             0, ANY_MODE},
    {MY_IAP_GET_DATA_NEW,            TCFG_CARPLAY_ENABLE ? 0 : 1, ANY_MODE}, /* 启用投屏时由 cp_command 对短帧静默处理 */
    {GX_SET_BT_PIN_FUNCTION,         2, ANY_MODE},
    {GX_SET_BT_GPO_POL,              2, ANY_MODE},
    {GX_SET_BT_PWM_PARAM,            3, ANY_MODE},
    {MY_ASK_VERSION,                 0, ANY_MODE},
    {GX_SET_BLE_ADV_DATA,            1, ANY_MODE},
    {GX_SET_HID_DESCRIPTOR,          0, ANY_MODE},
    {GX_SET_HID_MESSAGE,             1, ANY_MODE},
    {GX_SET_HID_DEVICE_NAME,         1, ANY_MODE},
    {GX_GET_HID_DEVICE_NAME,         0, ANY_MODE},
    {GX_SET_HID_RADIO_FREQ_START,    0, ANY_MODE},
    {GX_SET_HID_RADIO_FREQ_STOP,     0, ANY_MODE},
    {GX_GET_HID_DEVICE_STATUS,       0, ANY_MODE},
    {GX_GET_HID_FW_VERSION,          0, ANY_MODE},
    {GX_SET_HID_FACTORY_SETTINGS,    0, ANY_MODE},
    {GX_SET_HID_DELETE_DEVICE,       0, ANY_MODE},
    {GX_GET_HID_BATTERY_LEVEL,       0, ANY_MODE},
    {GX_SET_HID_DEVICE_DISCONNECT,   0, ANY_MODE},
    {MY_IAP_GET_DATA,                0, ANY_MODE},
    {MY_SET_BT_NAME,                 1, ANY_MODE},
    {MY_GET_BT_NAME,                 0, ANY_MODE},
    {MY_GET_PHONE_NAME,              0, ANY_MODE},
    {MY_GET_BT_MAC,                  0, ANY_MODE},
    {MY_GET_PHONE_MAC,               0, ANY_MODE},
    {MY_DISCONNECT_PHONE,            0, ANY_MODE},
    {MY_RECONNECT_PHONE,             0, ANY_MODE},
    {MY_DELETE_PHONE,                0, ANY_MODE},
    {MY_GET_BT_STATE,                0, ANY_MODE},
    {MY_SET_VOL,                     1, ANY_MODE},
    {MY_GET_VOL,                     0, ANY_MODE},
    {MY_CARPLAY_RECONN,              0, ANY_MODE},
    {GX_GET_BT_PBAP,                 0, BT_ONLY},
    {GX_GET_BT_PBAP_PART,            0, BT_ONLY},
    {GX_GET_BT_CALL_STATUS,          0, BT_ONLY},
    {GX_SET_BT_CALL_BACK,            1, BT_ONLY},
    {GX_SET_BT_CALL_STATUS,          1, BT_ONLY},
    {GX_GET_BT_CALLING_PHONE_NUMBER, 0, BT_ONLY},
    {GX_SET_BT_MUSIC_TRACK_DETAILS,  1, BT_ONLY},
    {GX_SET_BT_MUSIC_STATUS,         1, BT_ONLY},
    {GX_SET_FMTX_ON_OFF,             1, ANY_MODE},
    {GX_SET_FMTX_POWER,              1, ANY_MODE},
    {GX_SET_BT_FMTX_FREQUENCY,       2, ANY_MODE},
    {GX_SET_FMRX_ON_OFF,             0, FM_ONLY},
    {GX_SET_FMRX_AUTO_SEARCH,        0, FM_ONLY},
    {GX_SET_FMRX_SEARCH_RANGE,       0, FM_ONLY},
    {GX_SET_BT_FMRX_DAC_OUTPUT_LR,   1, FM_ONLY},
    {GX_SET_BT_FMRX_Search_Power,    0, FM_ONLY},
    {GX_SET_BT_FMRX_DAC_EQ_MODE,     1, ANY_MODE},
    {GX_SET_BT_DTMF_SEND,            1, BT_ONLY},
    {GX_GET_PHONE_TIME,              0, BT_ONLY},
    {GX_GET_A2DP_PLAYING_STATUS,     0, BT_ONLY},
    {GX_GET_BT_MUSIC_PLAYING_TIME,   0, BT_ONLY},
    {GX_SET_BT_CALLING_SCO_STATUS,   0, BT_ONLY},
    {GX_GET_BT_CALLING_SCO_STATUS,   0, BT_ONLY},
    {GX_SET_BT_CONN_PINCODE,         4, ANY_MODE},
    {GX_GET_BT_CONN_PINCODE,         0, ANY_MODE},
    {GX_SET_HICAR_RECONNECT,         0, ANY_MODE}, /* 空 FA 也要交给 cp_command 回 01 04 */
    {GX_SET_BT_HFP_ENABLE,           0, ANY_MODE},
};

/* 仍用旧主控认识的版本前缀。日期和时间来自本文件的实际编译时刻。 */
static const unsigned char version[] = "695Car-" __DATE__ " " __TIME__;
static char pin_code[5] = "0000";

const char *car_app_pin_code(void)
{
    return pin_code;
}

/* 未知命令与已识别但业务尚未接入的命令在线上都用旧的“未处理”错误。
 * 内部结果分开统计，不给 08、02 或长数据透传伪造建链成功应答。 */
static enum car_cmd_result reject(enum car_cmd_result result, unsigned char reason)
{
    car_app_reply(MY_CMD_ERR, &reason, 1);
    return result;
}

/* 只有特定查询需要在数据帧之后再跟一帧 00。两帧按序在同一任务发出。 */
static void reply_then_ok(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    if (car_app_reply(cmd, data, len) == 0) {
        car_app_reply(MY_CMD_OK, NULL, 0);
    }
}

enum car_cmd_result car_cmd_dispatch(unsigned char cmd, const unsigned char *data,
                                     unsigned short len)
{
    unsigned char answer[32];
    unsigned char n;
    unsigned int i;
    const struct cmd_rule *rule = NULL;

    /* 6951 在进入命令 switch 前就静默释放超长的普通命令，不改变设备状态。
     * B1 在旧机单独处理，仍按 HID 自己的上限检查。0B 与已验收的 C1 保留
     * 完整透传能力。这里不缩小 UART 帧缓冲，也不截断任何一帧。 */
    if (len > UART_CMD_DATA_CAPACITY && cmd != MY_IAP_GET_DATA_NEW &&
        cmd != MY_IAP_GET_DATA && cmd != GX_SET_HID_MESSAGE) {
        CAR_TRACE("[RX] DROP_LONG cmd=0x%02X len=%u max=%u reply=none\n",
                  (unsigned)cmd, (unsigned)len, UART_CMD_DATA_CAPACITY);
        return CAR_CMD_BAD_ARGUMENT;
    }

    /* 第一步，按命令号找规则。这里的 BT_ONLY 指音箱前台任务，和 08 选择的
     * 投屏模式是两件事。08 是 ANY_MODE，哪怕手机还没连接也能切换。 */
    for (i = 0; i < sizeof(rules) / sizeof(rules[0]); ++i) {
        if (rules[i].cmd == cmd) {
            rule = &rules[i];
            break;
        }
    }
    if (!rule) {
        return reject(CAR_CMD_UNKNOWN, 0x02);
    }
    if (rule->mode == FM_ONLY || (rule->mode == BT_ONLY && !car_device_in_bt())) {
        return reject(CAR_CMD_WRONG_MODE, 0x06);
    }
    /* 第二步，先检查载荷长度，再读参数。08 至少要有 1 字节，缺少模式时
     * 在这里直接回 01 05，下面的 switch 和 cp_command 都不会执行。 */
    if ((len && !data) || len < rule->minimum || len > CAR_FRAME_MAX_PAYLOAD) {
        CAR_TRACE("[REJECT] cmd=0x%02X min=%u\n",
                  (unsigned int)cmd, (unsigned int)rule->minimum);
        return reject(CAR_CMD_BAD_ARGUMENT, 0x05);
    }

    /* 第三步，按命令分发。TCFG_CARPLAY_ENABLE 是编译开关，上电打印可核对。
     * 设为 1 时四种投屏都走 carplay.c，运行时由 08 后面的模式字节选择。 */
    switch (cmd) {
    case MY_SET_BT_MODE:                 /* 04 前台音频模式，不切换 08 投屏服务 */
    case MY_SET_BT_RESET:                /* 05 直接软件复位，不发 ACK */
    case MY_BT_SET_PIN_PAIR:             /* 07 配对策略，与临时 PIN 分开 */
    case GX_SET_UART_UPDATE:             /* 09 业务串口移交升级 */
    case GX_SET_BT_PIN_FUNCTION:         /* 30 配置授权引脚 */
    case GX_SET_BT_GPO_POL:              /* 31 输出电平 */
    case GX_SET_BT_PWM_PARAM:            /* 33 PWM 频率或占空比 */
    case GX_SET_FMTX_ON_OFF:             /* E3 发射启停 */
    case GX_SET_FMTX_POWER:              /* E4 发射功率 */
    case GX_SET_BT_FMTX_FREQUENCY:       /* E5 小端频率 */
    case GX_SET_BT_FMRX_DAC_EQ_MODE:     /* EC 音效预设或十段自定义增益 */
        return car_board_command(cmd, data, len);
#if TCFG_CARPLAY_ENABLE
    case MY_SET_VOL:                     /* 0xD2 设置音乐、通话音量 */
    case GX_GET_BT_PBAP:                 /* 0xD6 全部电话簿 */
    case GX_GET_BT_PBAP_PART:            /* 0xD8 部分电话簿 */
    case GX_SET_BT_CALL_BACK:            /* 0xDC 拨号 */
    case GX_SET_BT_CALL_STATUS:          /* 0xDD 接听或挂断 */
    case GX_GET_BT_CALLING_PHONE_NUMBER: /* 0xDE 当前号码 */
    case GX_SET_BT_DTMF_SEND:            /* 0xED DTMF */
    case GX_SET_BT_CALLING_SCO_STATUS:   /* 0xF4 切换 SCO */
    case GX_SET_BT_MUSIC_STATUS:         /* 0xE2 播放控制 */
    case GX_SET_BT_MUSIC_TRACK_DETAILS:  /* 0xE0 曲目信息开关 */
    case GX_GET_BT_MUSIC_PLAYING_TIME:   /* 0xF2 音乐播放时间 */
    case GX_GET_PHONE_TIME:              /* 0xEE 查询手机时间 */
        return car_media_command(cmd, data, len);
    case GX_SET_HID_DESCRIPTOR:         /* B0 修改 HID 报告描述符 */
    case GX_SET_HID_MESSAGE:            /* B1 首字节为 Report ID */
    case GX_SET_HID_DEVICE_NAME:        /* B2 独立 BLE 名称 */
    case GX_GET_HID_DEVICE_NAME:        /* B3 返回 B4 后回 00 */
    case GX_SET_HID_DELETE_DEVICE:      /* BC 清 BLE 配对，保留经典蓝牙配对 */
    case GX_GET_HID_BATTERY_LEVEL:      /* BD 返回 BE 后回 00 */
    case GX_SET_HID_DEVICE_DISCONNECT: /* BF 仅断 BLE */
        return car_ble_command(cmd, data, len);
    case GX_BT_SET_RFCOMUUID_CONN:       /* 0x08 选择投屏模式，发布对应 RFCOMM 服务 */
        /* 调试 08 在这里下断点，跟进 cp_command 的同名 case 看模式切换。 */
        CAR_TRACE("[CMD] 08 -> cp_command\n");
        return cp_command(cmd, data, len);

    /* 以下命令共用最后一行 return。连接控制和透传在同一任务中按帧序执行。 */
    case MY_TURN_ON_BT:                  /* 0x02 开启经典蓝牙 */
    case MY_TURN_OFF_BT:                 /* 0x03 关闭经典蓝牙并断开连接 */
    case MY_IAP_GET_DATA_NEW:            /* 0x0B HiCar 下行透传，首字节为通道号 */
    case GX_SET_BLE_ADV_DATA:            /* 0xAF 缓存 BLE 广播数据或扫描响应 */
    case GX_SET_HID_RADIO_FREQ_START:    /* 0xB5 使用已缓存的数据开启 BLE 广播 */
    case GX_SET_HID_RADIO_FREQ_STOP:     /* 0xB6 停止 BLE 广播，有 LE 连接时请求断开 */
    case GX_GET_HID_DEVICE_STATUS:       /* 0xB7 查询 BLE 连接状态 */
    case GX_SET_HICAR_RECONNECT:         /* 0xFA HiCar 指定回连通道，00 选 FE35，01 选 FE36 */
    case MY_IAP_GET_DATA:                /* 0xC1 单通道下行透传，不带通道号 */
    case MY_SET_BT_NAME:                 /* 0xC3 更新经典蓝牙名称 */
    case MY_GET_PHONE_NAME:              /* 0xC6 查询已连接手机的名称 */
    case MY_GET_PHONE_MAC:               /* 0xCA 查询已连接手机的蓝牙地址 */
    case MY_DISCONNECT_PHONE:            /* 0xCC 请求断开手机，HiCar 模式下静默且不断链 */
    case MY_RECONNECT_PHONE:             /* 0xCD 按已保存的手机地址回连 */
    case MY_DELETE_PHONE:                /* 0xCE 清除全部蓝牙配对记录和回连地址 */
    case MY_CARPLAY_RECONN:              /* 0xD5 主控请求经典蓝牙回连，HiCar 也使用此命令 */
        return cp_command(cmd, data, len);
#else
    case GX_BT_SET_RFCOMUUID_CONN:       /* 0x08 仅在编译时关闭投屏的版本中生效 */
        /* 这个版本没有 cp_command。上电只支持普通蓝牙，08 00 按重复命令静默，
         * 其他值每次都回 01 02，不能缓存未执行的模式。 */
        CAR_TRACE("[CMD] 08 disabled mode=%u\n", (unsigned int)data[0]);
        if (data[0] != 0) {
            return reject(CAR_CMD_PENDING, 0x02);
        }
        break;
#endif
    case MY_ASK_VERSION:                 /* 0xA4 查询固件版本 */
        reply_then_ok(MY_ANSWER_VERSION, version, sizeof(version) - 1);
        break;
    case MY_GET_BT_NAME:                 /* 0xC4 读取经典蓝牙名 */
        n = car_device_read_name(answer, sizeof(answer));
        reply_then_ok(MY_SEND_BT_NAME, answer, n);
        break;
    case MY_GET_BT_MAC:                  /* 0xC8 本机地址 */
        reply_then_ok(MY_SEND_BT_MAC, car_device_mac(), 6);
        break;
    case MY_GET_BT_STATE:                /* 0xD0 经典蓝牙连接状态 */
        /* D1 的“已连/未连”为 02/03，与异步 06 的 01/00 不同。 */
        answer[0] = car_device_connected() ? 0x02 : 0x03;
        car_app_reply(MY_BT_STATE, answer, 1);
        break;
    case MY_GET_VOL:                     /* 0xD3 读取音乐音量 */
        answer[0] = car_device_music_volume();
        car_app_reply(MY_SEND_VOL, answer, 1);
        break;
    case GX_GET_BT_CALL_STATUS:          /* 0xDA 通话状态 */
        answer[0] = 0x00; /* 查询标志。异步通话变化使用 01 */
        answer[1] = car_device_call_status();
        reply_then_ok(GX_SEND_BT_CALL_STATUS, answer, 2);
        break;
    case GX_GET_A2DP_PLAYING_STATUS:     /* 0xF0 A2DP 状态 */
        answer[0] = 0x00;
        answer[1] = car_device_play_status();
        car_app_reply(GX_SEND_A2DP_PLAYING_STATUS, answer, 2);
        break;
    case GX_GET_BT_CALLING_SCO_STATUS:   /* 0xF5 查询 SCO */
        answer[0] = 0x01; /* AC695 查询 SCO 时也用 01，不要改成 F0 的 00 */
        answer[1] = car_device_sco_connected();
        car_app_reply(GX_SEND_BT_CALLING_SCO_STATUS, answer, 2);
        break;
    case GX_SET_BT_CONN_PINCODE:         /* 0xF7 PIN 固定 4 字节 */
        if (len != 4) {
            return reject(CAR_CMD_BAD_ARGUMENT, 0x05);
        }
        /* 只替换前 4 字节，保留末尾的 NUL。成功无应答，复位不保留。 */
        memcpy(pin_code, data, 4);
        break;
    case GX_GET_BT_CONN_PINCODE:         /* 0xF8 读取 PIN */
        car_app_reply(GX_SEND_BT_CONN_PINCODE, (const unsigned char *)pin_code, 4);
        break;
    case GX_GET_HID_FW_VERSION:          /* 0xB9 查询 HID 版本，当前静默 */
    case GX_SET_HID_FACTORY_SETTINGS:    /* 0xBB 恢复 HID 出厂设置，当前静默 */
    case GX_SET_BT_HFP_ENABLE:           /* 0xFB HFP 开关，当前静默 */
        /* 旧固件明确留空，不能落入未知命令应答。 */
        break;
    default:
        /* 进入尚未接入的业务前，先挡住可能越界的参数。长 C1/0B 最多可用
         * 整个协议载荷，不能沿用旧工程的 1024 字节临时数组上限。 */
        if ((cmd == GX_SET_BLE_ADV_DATA && len > 33) ||
            (cmd == GX_SET_HID_DESCRIPTOR && len > 512) ||
            (cmd == GX_SET_HID_MESSAGE && len > 256) ||
            ((cmd == GX_SET_HID_DEVICE_NAME || cmd == MY_SET_BT_NAME) && len > 32)) {
            return reject(CAR_CMD_BAD_ARGUMENT, 0x05);
        }
        return reject(CAR_CMD_PENDING, 0x02);
    }
    return CAR_CMD_MATCHED;
}
