#include "car_cmd.h"
#include "car_app.h"
#include "car_device.h"
#include "car_frame.h"
#include "car_config.h"
#if TCFG_CARPLAY_ENABLE
#include "carplay.h"
#endif
#include <string.h>

/*
 * 命令号、参数位置及应答顺序按 AC695 的 gx_uart.c 生效分支整理。
 * 下表含 gx_uart_event_handler 的 64 个 case 和提前处理的 B1。
 * 长度指载荷，不含 8 字节帧头和 2 字节校验。min 为读取参数所需的最小值，
 * 不读取参数的查询仍允许主控带附加字节，保持旧代码的兼容性。
 */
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
    {0x02, 0, ANY_MODE}, /* 打开经典蓝牙，涉及投屏服务和 VM */
    {0x03, 0, ANY_MODE}, /* 关经典蓝牙 */
    {0x04, 1, ANY_MODE}, /* 切换音频任务，01 为数字 IIS */
    {0x05, 0, ANY_MODE}, /* 复位 */
    {0x07, 1, ANY_MODE}, /* 配对标志 */
    {0x08, 1, ANY_MODE}, /* 选择 RFCOMM 服务，与 04 分开 */
    {0x09, 0, ANY_MODE}, /* UART 升级交接 */
    {0x0b, TCFG_CARPLAY_ENABLE ? 0 : 1, ANY_MODE}, /* 接入投屏后由 cp_command 处理短帧静默 */
    {0x30, 2, ANY_MODE}, /* 设置 GPIO 功能 */
    {0x31, 2, ANY_MODE}, /* 写 GPIO */
    {0x33, 3, ANY_MODE}, /* PWM 引脚、参数类型、值 */
    {0xa4, 0, ANY_MODE}, /* 查询固件版本 */
    {0xaf, 1, ANY_MODE}, /* 广播数据，首字节指定 ADV 或 RSP */
    {0xb0, 0, ANY_MODE}, /* HID 描述符 */
    {0xb1, 1, ANY_MODE}, /* HID 数据，首字节为 Report ID */
    {0xb2, 1, ANY_MODE}, /* 修改 BLE 名称 */
    {0xb3, 0, ANY_MODE}, /* 读取 BLE 名称 */
    {0xb5, 0, ANY_MODE}, /* 开 BLE */
    {0xb6, 0, ANY_MODE}, /* 关 BLE */
    {0xb7, 0, ANY_MODE}, /* 查询 BLE 连接状态 */
    {0xb9, 0, ANY_MODE}, /* 旧代码保留的空分支 */
    {0xbb, 0, ANY_MODE}, /* 旧代码保留的空分支 */
    {0xbc, 0, ANY_MODE}, /* 清除 BLE 配对 */
    {0xbd, 0, ANY_MODE}, /* 读取电量 */
    {0xbf, 0, ANY_MODE}, /* 断开 BLE */
    {0xc1, 0, ANY_MODE}, /* 单通道透传，载荷不含通道号 */
    {0xc3, 1, ANY_MODE}, /* 设置经典蓝牙名 */
    {0xc4, 0, ANY_MODE}, /* 读取经典蓝牙名 */
    {0xc6, 0, ANY_MODE}, /* 手机名称 */
    {0xc8, 0, ANY_MODE}, /* 本机地址 */
    {0xca, 0, ANY_MODE}, /* 手机地址 */
    {0xcc, 0, ANY_MODE}, /* 断开手机，HiCar 下仅停止回连 */
    {0xcd, 0, ANY_MODE}, /* 按已存地址回连 */
    {0xce, 0, ANY_MODE}, /* 清除手机记录 */
    {0xd0, 0, ANY_MODE}, /* 经典蓝牙连接状态 */
    {0xd2, 1, ANY_MODE}, /* 设置音乐、通话音量 */
    {0xd3, 0, ANY_MODE}, /* 读取音乐音量 */
    {0xd5, 0, ANY_MODE}, /* 主控请求投屏回连 */
    {0xd6, 0, BT_ONLY},  /* 全部电话簿 */
    {0xd8, 0, BT_ONLY},  /* 部分电话簿 */
    {0xda, 0, BT_ONLY},  /* 通话状态 */
    {0xdc, 1, BT_ONLY},  /* 拨号 */
    {0xdd, 1, BT_ONLY},  /* 接听或挂断 */
    {0xde, 0, BT_ONLY},  /* 当前号码 */
    {0xe0, 1, BT_ONLY},  /* 曲目信息开关 */
    {0xe2, 1, BT_ONLY},  /* 播放控制 */
    {0xe3, 1, ANY_MODE}, /* FM 发射开关 */
    {0xe4, 1, ANY_MODE}, /* FM 发射功率 */
    {0xe5, 2, ANY_MODE}, /* FM 发射频率，小端 16 位 */
    {0xe6, 0, FM_ONLY},  /* FM 接收开关 */
    {0xe7, 0, FM_ONLY},  /* FM 自动搜台 */
    {0xe8, 0, FM_ONLY},  /* FM 搜台范围 */
    {0xea, 1, FM_ONLY},  /* FM 接收声道 */
    {0xeb, 0, FM_ONLY},  /* FM 搜台强度 */
    {0xec, 1, ANY_MODE}, /* EQ，模式 06 另有 10 个增益值 */
    {0xed, 1, BT_ONLY},  /* DTMF */
    {0xee, 0, BT_ONLY},  /* 查询手机时间 */
    {0xf0, 0, BT_ONLY},  /* A2DP 状态 */
    {0xf2, 0, BT_ONLY},  /* 音乐播放时间 */
    {0xf4, 0, BT_ONLY},  /* 切换 SCO */
    {0xf5, 0, BT_ONLY},  /* 查询 SCO */
    {0xf7, 4, ANY_MODE}, /* PIN 固定 4 字节 */
    {0xf8, 0, ANY_MODE}, /* 读取 PIN */
    {0xfa, 0, ANY_MODE}, /* 长度和选择字节由 cp_command 严格校验，空 FA 也须回 01 04 */
    {0xfb, 0, ANY_MODE}, /* 旧代码保留的空分支 */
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
    car_app_reply(0x01, &reason, 1);
    return result;
}

/* 只有特定查询需要在数据帧之后再跟一帧 00。两帧按序在同一任务发出。 */
static void reply_then_ok(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    if (car_app_reply(cmd, data, len) == 0) {
        car_app_reply(0x00, NULL, 0);
    }
}

enum car_cmd_result car_cmd_dispatch(unsigned char cmd, const unsigned char *data,
                                     unsigned short len)
{
    unsigned char answer[32];
    unsigned char n;
    unsigned int i;
    const struct cmd_rule *rule = NULL;

    /* 表内仅 65 项，按命令号递增。先识别命令，再检查模式，最后才能读载荷。 */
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
    if ((len && !data) || len < rule->minimum || len > CAR_FRAME_MAX_PAYLOAD) {
        return reject(CAR_CMD_BAD_ARGUMENT, 0x05);
    }

    switch (cmd) {
#if TCFG_CARPLAY_ENABLE
    /* 先经过上方长度检查，尤其是 08 必须带模式字节。连接命令及数据
     * 在同一任务处理，保证 C1 不会与通道切换或 UART 回包并发。 */
    case 0x02:
    case 0x03:
    case 0x08:
    case 0x0b:
    case 0xaf: /* 海奇写 BLE 广播或扫描响应，B5 才把缓存交给控制器 */
    case 0xb5:
    case 0xb6:
    case 0xb7:
    case 0xfa:
    case 0xc1:
    case 0xc6:
    case 0xca:
    case 0xcc:
    case 0xcd:
    case 0xce:
    case 0xd5:
        return cp_command(cmd, data, len);
#else
    case 0x08:
        /*
         * AC695 的 SET_RFCOMUUID_CONN 上电初值为 0，收到相同值直接退出。
         * 当前尚无服务注册成功的路径，缓存保持初值。未接入的请求不得更改
         * 缓存，否则主控第二次重试同一投屏模式时就会被当成重复设置吞掉。
         * 接入 RFCOMM 后在这里比较实际注册成功的模式，不能只记最后收到的值。
         */
        if (data[0] != 0) {
            return reject(CAR_CMD_PENDING, 0x02);
        }
        break;
#endif
    case 0xa4:
        reply_then_ok(0xa5, version, sizeof(version) - 1);
        break;
    case 0xc4:
        n = car_device_read_name(answer, sizeof(answer));
        reply_then_ok(0xc5, answer, n);
        break;
    case 0xc8:
        reply_then_ok(0xc9, car_device_mac(), 6);
        break;
    case 0xd0:
        /* D1 的“已连/未连”为 02/03，与异步 06 的 01/00 不同。 */
        answer[0] = car_device_connected() ? 0x02 : 0x03;
        car_app_reply(0xd1, answer, 1);
        break;
    case 0xd3:
        answer[0] = car_device_music_volume();
        car_app_reply(0xd4, answer, 1);
        break;
    case 0xda:
        answer[0] = 0x00; /* 查询标志。异步通话变化使用 01 */
        answer[1] = car_device_call_status();
        reply_then_ok(0xdb, answer, 2);
        break;
    case 0xf0:
        answer[0] = 0x00;
        answer[1] = car_device_play_status();
        car_app_reply(0xf1, answer, 2);
        break;
    case 0xf5:
        answer[0] = 0x01; /* AC695 查询 SCO 时也用 01，不要改成 F0 的 00 */
        answer[1] = car_device_sco_connected();
        car_app_reply(0xf6, answer, 2);
        break;
    case 0xf7:
        if (len != 4) {
            return reject(CAR_CMD_BAD_ARGUMENT, 0x05);
        }
        /* 只替换前 4 字节，保留末尾的 NUL。成功无应答，复位不保留。 */
        memcpy(pin_code, data, 4);
        break;
    case 0xf8:
        car_app_reply(0xf9, (const unsigned char *)pin_code, 4);
        break;
    case 0xb9:
    case 0xbb:
    case 0xfb:
        /* 旧固件明确留空，不能落入未知命令应答。 */
        break;
    default:
        /* 进入尚未接入的业务前，先挡住可能越界的参数。长 C1/0B 最多可用
         * 整个协议载荷，不能沿用旧工程的 1024 字节临时数组上限。 */
        if (cmd == 0x04 && data[0] > 3) {
            return reject(CAR_CMD_BAD_ARGUMENT, 0x01);
        }
        if ((cmd == 0xec && data[0] == 6 && len < 11) ||
            (cmd == 0xaf && len > 33) || (cmd == 0xb0 && len > 512) ||
            (cmd == 0xb1 && len > 256) ||
            ((cmd == 0xb2 || cmd == 0xc3) && len > 32)) {
            return reject(CAR_CMD_BAD_ARGUMENT, 0x05);
        }
        return reject(CAR_CMD_PENDING, 0x02);
    }
    return CAR_CMD_MATCHED;
}
