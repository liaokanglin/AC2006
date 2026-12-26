#ifndef CAR_CONFIG_H
#define CAR_CONFIG_H

/*
 * 在 app_config.h 读入 JLStudio 的 sdk_config.h 后覆盖车机板参数。
 * PA5 的检测功能在此关闭。日志引脚由板级配置决定，和业务串口的冲突
 * 在 car_uart.c 读入实际 GPIO 编号后检查，避免配置界面和实机输出不一致。
 * 验收时把 TCFG_CAR_UART_ENABLE 改成 0 并全量重编，即可恢复原 SDK 配置。
 * 显式的编译选项 -DTCFG_CAR_UART_ENABLE=0 也可以用于对照构建。
 */
#ifndef TCFG_CAR_UART_ENABLE
#define TCFG_CAR_UART_ENABLE 1
#endif

/* 车机命令跟踪。1 在 DP 调试口看收帧、分发、回包和异步事件，0 编译掉这组打印。
 * 只影响调试输出，业务 UART1 始终使用 AC 69 协议。板级调试口关闭时也不打印。 */
#ifndef TCFG_CAR_CMD_TRACE
#define TCFG_CAR_CMD_TRACE 1
#endif

/* 沿用第二阶段开关名称。CarPlay、Android Auto、CarLife 共用单路 RFCOMM，
 * HiCar 独占 A/B 双通道，海奇分别用 FA 00 和 FA 01 触发。08 互斥选择模式。
 * 关掉本开关保留第一阶段串口。
 * SPP 仅提供协议栈能力，不启用 JL 的通用透传演示或第三方协议管理器。 */
#ifndef TCFG_CARPLAY_ENABLE
#define TCFG_CARPLAY_ENABLE TCFG_CAR_UART_ENABLE
#endif
#if TCFG_CARPLAY_ENABLE
#if !TCFG_CAR_UART_ENABLE
#error "CarPlay requires the car UART task"
#endif
#undef TCFG_BT_SUPPORT_SPP
#define TCFG_BT_SUPPORT_SPP 1
/* D6/D8 电话簿、EE 手机时间和 E0/F2 曲目信息需要对应的协议栈能力。
 * 仅车机业务编译时打开，不改变串口单独测试和原厂配置。 */
#undef TCFG_BT_SUPPORT_PBAP
#define TCFG_BT_SUPPORT_PBAP 1
#undef TCFG_BT_SUPPORT_MAP
#define TCFG_BT_SUPPORT_MAP 1
#undef TCFG_BT_MUSIC_INFO_ENABLE
#define TCFG_BT_MUSIC_INFO_ENABLE 1
#endif

#if TCFG_CAR_UART_ENABLE
/* 方向以蓝牙模块为准。旧底板 J1-3 接 TX，J1-2 接 RX。首板定版后在此改脚。 */
#define CAR_UART_TX_PIN  IO_PORTA_05
#define CAR_UART_RX_PIN  IO_PORTA_06
#define CAR_UART_BAUD    2000000u

/*
 * 调试 UART0 沿用 JLStudio 板级配置中的 TCFG_DEBUG_UART_TX_PIN，
 * UBOOT 也沿用 CONFIG_UBOOT_DEBUG_PIN。当前两处分别是 IO_PORT_DP
 * 和 USBDP，均表示 USB D+。不要在此重新定义引脚，否则会盖掉板级选择。
 * isd_config_rule.c 默认把启动波特率设成 2 M。未单独指定启动波特率时，
 * 让它跟随应用日志的 1 M，串口助手不用在启动中途切速。业务 UART1 独立。
 */
#if TCFG_DEBUG_UART_ENABLE && !defined(CONFIG_UBOOT_DEBUG_BAUD_RATE)
#define CONFIG_UBOOT_DEBUG_BAUD_RATE TCFG_DEBUG_UART_BAUDRATE
#endif

/* 关闭模拟 LINEIN 和插入检测，避免 PA5 被重新配置为带上拉的 GPIO。
 * AC695 的 04 01 实际走数字 I²S，后续接独立音频模式。 */
#undef TCFG_LINEIN_DETECT_ENABLE
#define TCFG_LINEIN_DETECT_ENABLE 0
#undef TCFG_APP_LINEIN_EN
#define TCFG_APP_LINEIN_EN 0

/*
 * 对齐旧板的前台模式。原音箱工程会检测 U 盘、模拟按键并可能切出 BT。
 * 车机用串口接收指令，关闭这些入口，同时给 512 KiB 配置留出资源空间。
 * 此处 FM 是接收模式，不影响后续 FM 发射。USB 引导下载仍由 isd 配置控制。
 */
#undef TCFG_APP_MUSIC_EN
#define TCFG_APP_MUSIC_EN 0
#undef TCFG_APP_FM_EN
#define TCFG_APP_FM_EN 0
#undef TCFG_ADKEY_ENABLE
#define TCFG_ADKEY_ENABLE 0
#undef TCFG_USB_HOST_ENABLE
#define TCFG_USB_HOST_ENABLE 0
#undef TCFG_UDISK_ENABLE
#define TCFG_UDISK_ENABLE 0

/* UART1 暂时由业务独占。等 09 的升级交接完成后，再开放同一端口升级。 */
#if TCFG_UPDATE_UART_IO_EN || CONFIG_UPDATE_MUTIL_CPU_UART || TCFG_TEST_BOX_ENABLE || TCFG_CHARGESTORE_ENABLE
#error "Car UART1 conflicts with update, test box or charge store"
#endif
#endif /* TCFG_CAR_UART_ENABLE */

#endif /* CAR_CONFIG_H */
