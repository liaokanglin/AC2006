#ifndef CAR_CONFIG_H
#define CAR_CONFIG_H

/*
 * 在 app_config.h 读入 JLStudio 的 sdk_config.h 后覆盖车机板参数。
 * 这样重新导出板级配置也不会把 PA6 变回日志输出、把 PA5 变回检测输入。
 * 验收时把 TCFG_CAR_UART_ENABLE 改成 0 并全量重编，即可恢复原 SDK 配置。
 * 显式的编译选项 -DTCFG_CAR_UART_ENABLE=0 也可以用于对照构建。
 */
#ifndef TCFG_CAR_UART_ENABLE
#define TCFG_CAR_UART_ENABLE 1
#endif

/* 第二阶段只开放苹果的单路 RFCOMM 服务。关掉本开关保留第一阶段串口。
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
#endif

#if TCFG_CAR_UART_ENABLE
/* 方向以蓝牙模块为准。旧底板 J1-3 接 TX，J1-2 接 RX。首板定版后在此改脚。 */
#define CAR_UART_TX_PIN  IO_PORTA_05
#define CAR_UART_RX_PIN  IO_PORTA_06
#define CAR_UART_BAUD    2000000u

/*
 * 应用日志走 UART0，业务走 UART1。启动程序读取的是 UTTX 字符串，
 * 所以要同时改数值型 IO 和引导配置，避免刚上电就与主控 TX 对驱。
 * PB3 也能作 SD0 时钟，当前板不启用 SD0。
 */
#undef TCFG_DEBUG_UART_TX_PIN
#define TCFG_DEBUG_UART_TX_PIN IO_PORTB_03
#undef CONFIG_UBOOT_DEBUG_PIN
#define CONFIG_UBOOT_DEBUG_PIN PB03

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
#if TCFG_SD0_ENABLE
#error "Check PB3 clock vs car debug UART before enabling SD0"
#endif
#endif /* TCFG_CAR_UART_ENABLE */

#endif /* CAR_CONFIG_H */
