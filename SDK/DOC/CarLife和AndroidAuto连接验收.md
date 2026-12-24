# AC2006C 第三阶段 · CarLife 和 Android Auto 蓝牙连接

**代码和离线验收已完成，安卓实板待测。** 用户已确认第二阶段 CarPlay 实板通过。本次复用了同一条 RFCOMM 通道，实板还需回归一次切回苹果的流程。手机与主控负责投屏握手和 Wi-Fi 会话，模块上报 `C0` 表示对应蓝牙数据通道已建立。

## 1. 单板验收

重新编译本次源码后再烧录。离线测试在临时目录链接，未替换原工程的烧录包。调试口用 DP、1000000、8N1。主控业务口用 UART1、2000000、8N1，模块 PA5 发、PA6 收。接海奇主控时抓取双向数据即可，避免另一台发送设备同时驱动 PA6。

单板独立测试时，选择下表中的一种模式，再发开蓝牙帧。每条命令均含帧头、长度和校验。冷启动后第一次选安卓模式回 `00`，相同的 `08` 重发静默。主控已发 `03` 关闭蓝牙时，用 `02` 再打开。

| 方向 | 用途 | 完整帧 |
|---|---|---|
| 主控 → 模块 | 选择 CarLife | `AC 69 0B 00 00 08 01 00 03 2C 01` |
| 主控 → 模块 | 选择 Android Auto | `AC 69 0B 00 00 08 01 00 02 2B 01` |
| 主控 → 模块 | 开蓝牙 | `AC 69 0A 00 00 02 00 00 21 01` |
| 模块 → 主控 | 命令成功 | `AC 69 0A 00 00 00 00 00 1F 01` |
| 模块 → 主控 | 经典蓝牙已连 | `AC 69 0B 00 00 06 01 00 01 28 01` |
| 模块 → 主控 | CarLife 通道已连 | `AC 69 1A 00 00 C0 10 00 A4 5B C7 E5 BB 50 49 49 9D E1 F7 82 99 CF 6D 78 8B 0B` |
| 模块 → 主控 | Android Auto 通道已连 | `AC 69 1A 00 00 C0 10 00 4D E1 7A 00 52 CB 11 E6 BD F4 08 00 20 0C 9A 66 A0 08` |
| 模块 → 主控 | RFCOMM 已断 | `AC 69 0A 00 00 CF 00 00 EE 01` |
| 模块 → 主控 | 经典蓝牙已断 | `AC 69 0B 00 00 06 01 00 00 27 01` |
| 主控 → 模块 | 切回 CarPlay | `AC 69 0B 00 00 08 01 00 01 2A 01` |

### CarLife

1. 发 `08 03` 和 `02`，检查 DP 的 `[CAR] mode=3 SDP ready`。手机配对后确认业务口上报 `06 01`，手机端启用对应的 CarLife 连接功能。
2. 在 RFCOMM 尚未连通时，当前手机的 A2DP 建链会打印 `[CAR] mode=3 A2DP up, retry 1500ms`。约 1.5 秒后首次查手机服务，后续每 1.5 秒重试，收到连接事件后停止。手机也能先发起 RFCOMM，此时可以直接看到 `C0`。
3. 核对 `[CAR] mode=3 SPP up, C0 sent` 和业务口的 CarLife 完整帧。保持经典蓝牙在线，只断开 RFCOMM，确认收到一次 `CF` 和 `[CAR] mode=3 SPP down, retry 1500ms`，重新建链后再次收到 `C0`。整机断开、关蓝牙、切换模式均应停止周期查询。

### Android Auto

1. 发 `08 02` 和 `02`。检查 `[CAR] mode=2 SDP ready` 和经典蓝牙配对。由支持对应连接方式的手机发起 Android Auto 连接。
2. 对照 `[CAR] mode=2 SPP up, C0 sent` 和表中 Android Auto 的 `C0`。只有 `06 01` 时先检查手机是否访问了模块发布的服务。此模式不启动 CarLife 定时器，也不主动查询 iPhone 的 FE。

### 透传与在线切换

- 收到对应的 `C0` 后再开始握手。核对 `C1` 下发、`C2` 上报的字节流，首字节也属于载荷。两者均不额外携带通道号。`C1` 的 `00` 只确认模块处理了命令，未建链时的载荷会丢弃。
- 已建链时切换模式，先停止旧通道转发。旧会话应分别收到一次 `CF` 和 `06 00`。待旧手机断开后检查新模式的 `SDP ready`，连续切换时以最后一次选择为准。回到 `08 01` 后按[苹果验收流程](苹果CarPlay连接验收.md)核对 iPhone 首配、回连及投屏。
- 若只有经典蓝牙连通，记录两路串口从启动到建链尝试的日志。调试器中 `cp_stats.sdp_busy` 统计库拒绝的主动查询，`sdp_misses` 统计服务未找到的回调，`scan_errors` 和 `control_errors` 分别记录扫描及控制命令错误。DP 不输出投屏数据。

## 2. 代码审查入口

| 量产 AC695 实现 | AC2006C 对应位置与检查项 |
|---|---|
| [gx_uart.c](../../../SDK/apps/soundbox/gx_uart.c)、[app_main.h](../../../SDK/apps/soundbox/include/app_main.h) | [carplay.h](../apps/soundbox/car/carplay.h)、[carplay.c](../apps/soundbox/car/carplay.c) 的 `cp_command` 处理模式缓存、静默重复、旧连接清理及开关机。沿用 `TCFG_CARPLAY_ENABLE` 作为单通道投屏总开关 |
| [wifi_cp_aa_interface.c](../../../SDK/apps/common/config/wifi_cp_aa_interface.c) | [carplay_sdp.c](../apps/soundbox/car/carplay_sdp.c) 保持记录句柄 `0x10011` 和通道 `0x0A`，同步更新偏移 18 和 64 的 UUID。两种安卓模式 EIR 各追加 21 字节，含一个正序 UUID。苹果仍追加 37 字节 |
| [bt.c](../../../SDK/apps/soundbox/task_manager/bt/bt.c)、[carlife.c](../../../SDK/apps/soundbox/car_app/carlife.c) | [car_device.c](../apps/soundbox/car/car_device.c) 投递 A2DP 事件。[carplay.c](../apps/soundbox/car/carplay.c) 的 `start_carlife_retry`、`run_timers` 检查地址、时序和停止条件。[carplay_spp.c](../apps/soundbox/car/carplay_spp.c) 只允许主动查询苹果 FE 和 CarLife，旧代码 Android 分支只复制了 Android Auto UUID |

本次保留第二阶段 `08 00` 退出投屏的行为，AC695 普通模式的标准串口 1101 尚未开放。第四阶段起 `08 04` 选择 [HiCar 双通道](HiCar双通道回连验收.md)，海奇用 FA 指定服务。HID 按键、音频路由及通话不属于本次单通道验收。

## 3. 离线复测

在新 SDK 目录执行 `python tests/car_uart/run_tests.py --br67`。脚本只运行 PC 用例和隔离编译，跳过下载和烧录。

- [状态机测试](../tests/car_uart/test_carplay.c) 和 [SPP 接口测试](../tests/car_uart/test_spp.c) 在 GCC 的 `-O0`、`-O2` 下均通过。覆盖 UUID 字节顺序、1.5 秒边界、计时翻转、超过 60 秒、库忙、断线、旧事件、快速切换、先发命令后初始化和苹果回归。
- [构建脚本](../tests/car_uart/run_tests.py) 完成 213 个目标文件的编译链接。检查两种安卓 UUID、可写 SDP 记录、A2DP 与投屏服务登记项、DP 日志及 XOSCI 单脚 24 MHz 晶振配置。空中发现、实际手机建链和完整投屏需要实板核对。
