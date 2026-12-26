#ifndef CAR_CMD_H
#define CAR_CMD_H

/*
 * AC 69 帧的 CMD 字段，沿用 AC695 apps/soundbox/include/app_main.h 的 Hccast_cmd 名称。
 * 每项显式赋值，便于对照抓包，也避免增删命令导致后续编号偏移。
 * 注释按模块视角描述，下行为主控发往模块，上行为模块发往主控。
 * 枚举只定义命令号，是否支持和最小载荷长度仍由 car_cmd.c 的规则及分支决定。
 */
enum car_cmd_id {
    /* 通用应答、蓝牙控制及 HiCar 双通道 */
    MY_CMD_OK                      = 0x00, /* 指令受理成功 */
    MY_CMD_ERR                     = 0x01, /* 指令错误，载荷为原因码 */
    MY_TURN_ON_BT                  = 0x02, /* 开启经典蓝牙 */
    MY_TURN_OFF_BT                 = 0x03, /* 关闭经典蓝牙并断开连接 */
    MY_SET_BT_MODE                 = 0x04, /* 切换音频任务，01 为数字 IIS */
    MY_SET_BT_RESET                = 0x05, /* 复位 */
    MY_BT_CONN_STATUS              = 0x06, /* 主动上报经典蓝牙连接变化 */
    MY_BT_SET_PIN_PAIR             = 0x07, /* 配对标志 */
    GX_BT_SET_RFCOMUUID_CONN       = 0x08, /* 选择投屏模式，发布对应 RFCOMM 服务 */
    GX_SET_UART_UPDATE             = 0x09, /* UART 升级交接 */
    MY_IAP_CONNECT_SUCCESS_NEW     = 0x0A, /* 上报 HiCar 通道建立，附通道号和 UUID */
    MY_IAP_GET_DATA_NEW            = 0x0B, /* HiCar 下行透传，首字节为通道号 */
    MY_IAP_SEND_DATA_NEW           = 0x0C, /* HiCar 上行透传，首字节为通道号 */

    /* GPIO 与 PWM */
    GX_SET_BT_PIN_FUNCTION         = 0x30, /* 设置 GPIO 功能 */
    GX_SET_BT_GPO_POL              = 0x31, /* 写 GPIO */
    GX_SEND_BT_GPI_STAT            = 0x32, /* 上报/发送蓝牙 GPI (通用输入) 状态 */
    GX_SET_BT_PWM_PARAM            = 0x33, /* PWM 引脚、参数类型、值 */

    /* 版本、BLE 与 HID */
    MY_ASK_VERSION                 = 0xA4, /* 查询固件版本 */
    MY_ANSWER_VERSION              = 0xA5, /* 返回固件版本 */
    GX_SET_BLE_ADV_DATA            = 0xAF, /* 缓存 BLE 广播数据或扫描响应 */
    GX_SET_HID_DESCRIPTOR          = 0xB0, /* HID 描述符 */
    GX_SET_HID_MESSAGE             = 0xB1, /* HID 数据，首字节为 Report ID */
    GX_SET_HID_DEVICE_NAME         = 0xB2, /* 修改 BLE 名称 */
    GX_GET_HID_DEVICE_NAME         = 0xB3, /* 读取 BLE 名称 */
    GX_SEND_HID_DEVICE_NAME        = 0xB4, /* 上报/发送 HID 设备名称 */
    GX_SET_HID_RADIO_FREQ_START    = 0xB5, /* 使用已缓存的数据开启 BLE 广播 */
    GX_SET_HID_RADIO_FREQ_STOP     = 0xB6, /* 停止 BLE 广播，有 LE 连接时请求断开 */
    GX_GET_HID_DEVICE_STATUS       = 0xB7, /* 查询 BLE 连接状态 */
    GX_SEND_HID_STATUS             = 0xB8, /* 返回 BLE 连接状态 */
    GX_GET_HID_FW_VERSION          = 0xB9, /* 查询 HID 版本，当前静默 */
    GX_SEND_HID_FW_VERSION         = 0xBA, /* 上报/发送 HID 固件版本 */
    GX_SET_HID_FACTORY_SETTINGS    = 0xBB, /* 恢复 HID 出厂设置，当前静默 */
    GX_SET_HID_DELETE_DEVICE       = 0xBC, /* 清除 BLE 配对 */
    GX_GET_HID_BATTERY_LEVEL       = 0xBD, /* 读取电量 */
    GX_SEND_HID_BATTERY_LEVEL      = 0xBE, /* 上报/发送 HID 设备电量 */
    GX_SET_HID_DEVICE_DISCONNECT   = 0xBF, /* 断开 BLE */

    /* 单通道投屏和手机管理 */
    MY_IAP_CONNECT_SUCCESS         = 0xC0, /* 上报单通道连接成功及 UUID */
    MY_IAP_GET_DATA                = 0xC1, /* 单通道下行透传，不带通道号 */
    MY_IAP_SEND_DATA               = 0xC2, /* 单通道上行透传，不带通道号 */
    MY_SET_BT_NAME                 = 0xC3, /* 设置经典蓝牙名 */
    MY_GET_BT_NAME                 = 0xC4, /* 读取经典蓝牙名 */
    MY_SEND_BT_NAME                = 0xC5, /* 返回本机蓝牙名称 */
    MY_GET_PHONE_NAME              = 0xC6, /* 查询已连接手机的名称 */
    MY_SEND_PHONE_NAME             = 0xC7, /* 返回手机名称 */
    MY_GET_BT_MAC                  = 0xC8, /* 本机地址 */
    MY_SEND_BT_MAC                 = 0xC9, /* 返回本机蓝牙地址 */
    MY_GET_PHONE_MAC               = 0xCA, /* 查询已连接手机的蓝牙地址 */
    MY_SEND_PHONE_MAC              = 0xCB, /* 上报手机蓝牙地址 */
    MY_DISCONNECT_PHONE            = 0xCC, /* 请求断开手机，HiCar 模式下静默且不断链 */
    MY_RECONNECT_PHONE             = 0xCD, /* 按已保存的手机地址回连 */
    MY_DELETE_PHONE                = 0xCE, /* 清除全部蓝牙配对记录和回连地址 */
    MY_BT_DISCONNECT               = 0xCF, /* 上报 RFCOMM 通道断开，不带通道号 */

    /* 连接状态、音量、电话簿与通话 */
    MY_GET_BT_STATE                = 0xD0, /* 经典蓝牙连接状态 */
    MY_BT_STATE                    = 0xD1, /* 返回经典蓝牙连接状态 */
    MY_SET_VOL                     = 0xD2, /* 设置音乐、通话音量 */
    MY_GET_VOL                     = 0xD3, /* 读取音乐音量 */
    MY_SEND_VOL                    = 0xD4, /* 返回音乐音量 */
    MY_CARPLAY_RECONN              = 0xD5, /* 主控请求经典蓝牙回连，HiCar 也使用此命令 */
    GX_GET_BT_PBAP                 = 0xD6, /* 全部电话簿 */
    GX_SEND_BT_PBAP                = 0xD7, /* 发送/上报电话本数据 */
    GX_GET_BT_PBAP_PART            = 0xD8, /* 部分电话簿 */
    GX_SEND_BT_PBAP_PART           = 0xD9, /* 发送/上报通话记录数据 */
    GX_GET_BT_CALL_STATUS          = 0xDA, /* 通话状态 */
    GX_SEND_BT_CALL_STATUS         = 0xDB, /* 返回通话状态 */
    GX_SET_BT_CALL_BACK            = 0xDC, /* 拨号 */
    GX_SET_BT_CALL_STATUS          = 0xDD, /* 接听或挂断 */
    GX_GET_BT_CALLING_PHONE_NUMBER = 0xDE, /* 当前号码 */
    GX_SEND_BT_CALLING_PHONE_NUMBER= 0xDF, /* 上报当前通话电话号码 */

    /* 媒体、FM、EQ 与时间 */
    GX_SET_BT_MUSIC_TRACK_DETAILS  = 0xE0, /* 曲目信息开关 */
    GX_SEND_BT_MUSIC_TRACK_DETAILS = 0xE1, /* 上报蓝牙音乐曲目详情信息 */
    GX_SET_BT_MUSIC_STATUS         = 0xE2, /* 播放控制 */
    GX_SET_FMTX_ON_OFF             = 0xE3, /* FM 发射开关 */
    GX_SET_FMTX_POWER              = 0xE4, /* FM 发射功率 */
    GX_SET_BT_FMTX_FREQUENCY       = 0xE5, /* FM 发射频率，小端 16 位 */
    GX_SET_FMRX_ON_OFF             = 0xE6, /* FM 接收开关 */
    GX_SET_FMRX_AUTO_SEARCH        = 0xE7, /* FM 自动搜台 */
    GX_SET_FMRX_SEARCH_RANGE       = 0xE8, /* FM 搜台范围 */
    GX_SEND_FMRX_PLAYING_FREQUENCY = 0xE9, /* 上报当前播放的 FM 频率 */
    GX_SET_BT_FMRX_DAC_OUTPUT_LR   = 0xEA, /* FM 接收声道 */
    GX_SET_BT_FMRX_Search_Power    = 0xEB, /* FM 搜台强度 */
    GX_SET_BT_FMRX_DAC_EQ_MODE     = 0xEC, /* EQ，模式 06 另有 10 个增益值 */
    GX_SET_BT_DTMF_SEND            = 0xED, /* DTMF */
    GX_GET_PHONE_TIME              = 0xEE, /* 查询手机时间 */
    GX_SEND_PHONE_TIME             = 0xEF, /* 上报/同步手机系统时间 */

    /* 播放状态、语音、配对与 HiCar 回连 */
    GX_GET_A2DP_PLAYING_STATUS     = 0xF0, /* A2DP 状态 */
    GX_SEND_A2DP_PLAYING_STATUS    = 0xF1, /* 返回 A2DP 播放状态 */
    GX_GET_BT_MUSIC_PLAYING_TIME   = 0xF2, /* 音乐播放时间 */
    GX_SEND_BT_MUSIC_PLAYING_TIME  = 0xF3, /* 上报当前蓝牙音乐播放进度/时间 */
    GX_SET_BT_CALLING_SCO_STATUS   = 0xF4, /* 切换 SCO */
    GX_GET_BT_CALLING_SCO_STATUS   = 0xF5, /* 查询 SCO */
    GX_SEND_BT_CALLING_SCO_STATUS  = 0xF6, /* 返回 SCO 连接状态 */
    GX_SET_BT_CONN_PINCODE         = 0xF7, /* PIN 固定 4 字节 */
    GX_GET_BT_CONN_PINCODE         = 0xF8, /* 读取 PIN */
    GX_SEND_BT_CONN_PINCODE        = 0xF9, /* 返回配对 PIN */
    GX_SET_HICAR_RECONNECT         = 0xFA, /* HiCar 指定回连通道，00 选 FE35，01 选 FE36 */
    GX_SET_BT_HFP_ENABLE           = 0xFB, /* HFP 开关，当前静默 */
};

/*
 * 分发结果只用于本地验收和故障统计，不是串口协议中的命令号。
 * MATCHED 包括旧工程明确要求不回包的分支。TX 故障由 UART 层单独统计，
 * 不因发送失败再执行一遍有副作用的命令。
 */
enum car_cmd_result {
    CAR_CMD_MATCHED,
    CAR_CMD_BAD_ARGUMENT,
    CAR_CMD_WRONG_MODE,
    CAR_CMD_PENDING,     /* 已识别旧命令，依赖的业务还没有移植 */
    CAR_CMD_UNKNOWN      /* AC695 的有效分发代码里也没有此命令 */
};

/* 参数只在当前帧回调中有效。调用前已检查帧长和校验，这里检查命令自己的参数。 */
enum car_cmd_result car_cmd_dispatch(unsigned char cmd, const unsigned char *data,
                                     unsigned short len);

#endif /* CAR_CMD_H */
