# AC2006C 第二阶段验收 · 苹果 CarPlay 蓝牙连接

**用户已在自制板上确认 CarPlay 验证通过。** 首次测试曾遇到 iPhone 搜不到设备，后续工程采用 XOSCI 单脚外接 24 MHz 晶振，调试串口使用 DP。以下保留第二阶段的验收基线，各项异常与边界用例未逐条收到实测结果。

本阶段只开放一部手机、一路 iAP2 RFCOMM。蓝牙模块负责发现、配对、回连、建链通知和串口透传。认证交互、Wi-Fi 切换及投屏会话由主控和手机完成。看到 `C0` 能确认蓝牙通道已建好。第三阶段起的 `08 02` 和 `08 03` 及在线切换行为见 [CarLife 和 Android Auto 验收](CarLife和AndroidAuto连接验收.md)。

## 一、审查入口

兼容基准为工作区内量产 AC695 的生效代码。可先对照 [gx_uart.c](../../../SDK/apps/soundbox/gx_uart.c)、[wifi_cp_aa_interface.c](../../../SDK/apps/common/config/wifi_cp_aa_interface.c)、[bt.c](../../../SDK/apps/soundbox/task_manager/bt/bt.c) 和 [bt_event_fun.c](../../../SDK/apps/soundbox/task_manager/bt/bt_event_fun.c)。旧协议文档可能落后于代码。

| 新工程文件 | 建议检查的内容 |
|---|---|
| [car_config.h](../apps/soundbox/car/car_config.h)、[genFileList.c](../build/genFileList.c) | `TCFG_CARPLAY_ENABLE` 默认跟随车机串口开关，打开 SPP，加入 4 个源文件。设为 0 可回到第一阶段。未开启 SDK 的第三方演示协议 |
| [car_cmd.c](../apps/soundbox/car/car_cmd.c)、[carplay.c](../apps/soundbox/car/carplay.c) | `cp_command` 处理下行，`consume` 处理手机事件，`run_timers` 驱动寻呼和回连，`pump_tx` 处理发送忙 |
| [carplay_sdp.c](../apps/soundbox/car/carplay_sdp.c) | 对照 96 字节服务记录、两个 FF 字段、通道号、37 字节 EIR、发布和撤销逻辑 |
| [carplay_spp.c](../apps/soundbox/car/carplay_spp.c) | 分配本地句柄，注册连接、接收、可发送回调，向 iPhone 查询 FE，按地址发数据，退出时释放句柄 |
| [car_device.c](../apps/soundbox/car/car_device.c)、[carplay_port.c](../apps/soundbox/car/carplay_port.c) | 经典蓝牙和 HCI 事件、蓝牙命令、时钟、VM、互斥量。VM 项 `CFG_CARPLAY_SETTINGS` 使用编号 36，包含版本、开关、自动回连许可和地址 |
| [soundbox.c](../apps/soundbox/mode/bt/soundbox.c)、[bt_event_func.c](../apps/soundbox/mode/bt/bt_event_func.c)、[dual_conn.c](../apps/soundbox/mode/bt/dual_conn.c) | 沿用车载设备类型和简单配对参数，接入读名和退出清理，关闭音箱自动寻呼策略，防止与主控抢占扫描控制 |

## 二、主控可见的行为

命令及载荷按十六进制书写。`00` 表示单独的空载荷成功帧。手机地址保留 SDK 原始 6 字节顺序。USB 下载、升级、音频切换及其他投屏协议本次未接入。

| 事件或命令 | 模块行为和应答 |
|---|---|
| 首次 `08 01` | 选择 CarPlay，发布本地 iAP2，允许发现和连接，回 `00`。栈还未就绪时先保存选择，在 `BT_STATUS_INIT_OK` 后应用 |
| 重复选择同一模式 | 沿用旧代码的静默处理。冷启动的 `08 00` 也无应答。切回 `08 00` 时撤销苹果服务，不开放其他透传服务。尚未接入的模式返回 `01 02`，不会改动当前选择 |
| `02`、`03` | 回 `00`，保存经典蓝牙开关。开启后有有效地址即尝试寻呼。关闭后停止回连、撤销发布、禁扫描并请求断开。保留模式缓存，再开用 `02` |
| BR 建链 | `BT_STATUS_RECONN_OR_CONN` 上报 `06 01`。远端名称回调上报 `CB + 地址` 和 `00`。读名失败时仍上报地址 |
| `C6`、`CA`、`D0` | 分别返回 `C7 + 名称 → 00`、`CB + 地址 → 00`、`D1 02` 已连或 `D1 03` 已断。D1 后无成功帧 |
| RFCOMM 建链 | 本地通道 `0A` 的连接回调通过地址检查后，发送 `C0 + 16 字节 CarPlay UUID`。仅配对成功或 SDP 查询成功时不发 C0 |
| `C1` | 全部载荷下发手机，不剥首字节。按量产代码回 `00`，即使通道尚未连通也会应答。主控应在 C0 后发数据，未建链时的数据不会留给下一次连接 |
| 手机发数据 | 上报 `C2 + 原始字节`，无通道前缀。单次 1648 字节回调分成 1526 和 122 字节两个载荷，主控按顺序接续字节流 |
| 断开 | RFCOMM 断开上报空 `CF`，此时 BR 可能仍在。HCI 断开另发 `06 00`。若 HCI 先到，先结束已报告的通道并发 CF，迟到的通道断开不会重复上报 |
| `CC`、`CD`、`D5`、`CE` | 分别请求断开、按地址回连、主控请求投屏回连、断开并清配对与回连地址，均回 `00` |

### 三种 UUID 的方向

- 本机接收入连的 SDP 记录使用 `00000000-DECA-FADE-DECA-DEAFDECACAFF`，记录句柄 `0x00010011`，通道 `0x0A`。
- 主动查询 iPhone 使用 `00000000-DECA-FADE-DECA-DEAFDECACAFE`。远端 RFCOMM 通道从查询结果取得。
- 主控收到的 C0 使用 `EC884348-CD41-40A2-9727-575D50BF1FD3`。经典蓝牙 EIR 先放这个 UUID，再放反序的本地 FF。

### 回连条件与保护

1. 冷启动等待主控选模式。软件复位可以恢复已保存的蓝牙开关，投屏选择仍由主控发出。首次配对等待 iPhone 主动连入。
2. `02` 只在保存过通道成功标志时允许后续主动查 FE。`CD` 和 `D5` 显式请求回连。按地址寻呼 6 秒，取消后等待 10 秒再尝试。收到寻呼超时事件则停止该轮回连，保留被发现能力。
3. BR 回连标志非零、目标地址匹配、已选苹果且厂商识别为 iOS 时，每秒尝试一次 FE 查询。60 秒到期停止。收到通道成功、断开或关闭指令也会停止。SDK 自行判断 SDP 忙。
4. 不复用旧代码传空指针模拟 HCI 超时的做法。拒绝全零、全 FF 地址。新手机不继承上一部的自动回连许可。清配对同时清车机 VM 的地址。
5. 蓝牙回调只复制并投递事件。UART 任务串行处理，按顺序发 C0、C2、CF。手机方向每片最多 512 字节，同时最多 3 片等待发送回调，未入栈的部分才重试。接收缓冲有 4 个 1648 字节槽位。缓存溢出或持续忙且仍有待发数据超过 3 秒时终止该条流，避免交付缺失中段的内容。可在调试器查看 `cp_stats` 和 `car_uart_stats`。
6. BR67 的 UUID 查询和 SDP 过滤注册使用了当前库中可链接但公共头文件未声明的接口。升级 SDK 后要重新核对签名、过滤极性、回调和链接段。
7. `03` 后紧接 `02` 时，若 HCI 还没有断开，先保存回连请求，等旧连接断开再寻呼。`CE` 遇到蓝牙命令队列暂满时按断开、删除的顺序重试。主控收到的 `00` 表示模块已处理命令，实际断开要看 `06 00`。永久性错误可查 `cp_stats.control_errors`，VM 写失败可查 `cp_stats.vm_errors`。

## 三、离线复测

在 `BREBIKE/SDK` 目录执行下列 PowerShell 命令。去掉 `--br67` 只运行 PC 测试。

```powershell
& "$HOME/.cache/codex-runtimes/codex-primary-runtime/dependencies/python/python.exe" tests/car_uart/run_tests.py --br67
```

| 项目 | 本次结果 |
|---|---|
| [第一阶段回归](../tests/car_uart/test_cmd.c) | 关闭苹果功能，GCC 的 `-O0`、`-O2` 均通过。覆盖 1527 种载荷长度、256 个命令值、65 个已知命令 |
| [连接与透传](../tests/car_uart/test_carplay.c) | 两种优化均通过。含主控先于协议栈启动、扫描忙重试、首配、回连、时钟翻转、长包分片、接收溢出、过期地址、断链顺序、快速关开、清记录忙重试和退出 |
| [SPP 适配](../tests/car_uart/test_spp.c) | 两种优化均通过。用模拟 SDK 检查 FE、通道 A、回调、初始化失败回滚、地址过滤和发送错误码 |
| [BR67 隔离构建](../tests/car_uart/run_tests.py) | 默认配置 213 个链接对象，确认 SDP 登记项位于遍历范围、连接和收发回调存在。当前引导日志 `UTTX=USBDP`、`UTBD=1000000`，UART0 目标文件中的 TX 为 DP、速率 1000000。接线见[串口验收](车机串口第一阶段验收.md)。另在临时副本关闭苹果功能，209 个链接对象通过，保留车机串口 |

隔离构建仅在临时副本编译链接，已禁用下载后处理。没有打开 COM 口、烧录或生成量产升级包。原输出目录中的固件不代表本次代码。不要用普通 `make` 代替离线脚本，原工程的后处理会调用下载流程。

## 四、实板打印与复测

12 月 23 日 COM18 首次日志中，第 92 行 UART1 就绪，第 141 行出现 `LC_MODE:1`，第 194 行蓝牙栈初始化完成。第 200、236、267、292 行均有 `inquiry_scan: Car_L`，随后出现 `page_scan_enable`。控制器已走到扫描流程，空中是否成功响应手机查询仍待验证。`trx rpcnt invalid` 出自 LRC48M 计数校准中断，日志中 TX 计数为零，仅凭该行无法断定射频硬件损坏。

自制板的 24 MHz 晶振一端接 XOSCI，另一端接地。JLStudio 的[电源配置](../../src/电源配置.json)和 [sdk_config.h](../apps/soundbox/board/br67/sdk_config.h) 均选择外部单脚晶振。低功耗振荡器保持原设置。重新导出时确认系统时钟源仍为 `SYS_CLOCK_INPUT_BT_OSC`。全量构建并重新烧录后，在 DP 口用 1000000、8N1 检查开机行 `[CAR] clock pll_mode=0 lc80=0 xosc_pin=1 osc_hz=24000000`。这是固件配置值，无法代替实测晶振起振和射频频偏。

保持原主控开蓝牙流程。单板独立测试时，冷启动后由 UART1（PA5 发、PA6 收，2 M、8N1）按下表先发 `08 01`，再发 `02`。DP 仅输出日志。确认有扫描打印后，在 iPhone 的系统蓝牙设置搜索 `Car_L`。若仍搜不到，可用另一台支持经典蓝牙的手机交叉测试，再核查 XOSCI 晶振、BTRF 匹配与天线。

1. 对照下表抓取主控和蓝牙模块两个方向的帧，确认 iPhone 能发现设备、完成配对并访问 FF 服务。若只有 `06 01`，先查 SDP 和 RFCOMM，不要把经典蓝牙已连当作投屏已连。
2. 收到 C0 后记录双向字节数、分片边界和发送唤醒，核对主控 iAP2 握手、认证及后续 Wi-Fi 切换。持续收发时检查 UART 溢出、堆余量和错误计数。
3. 测试手机主动断开、主控关闭再开启、已配对回连、清记录后重新配对，确认无重复 C0、CF 和旧连接数据。实测 iPhone 的厂商事件与 BR 回连标志时序。

| 方向与含义 | 完整 AC 69 帧示例 |
|---|---|
| 主控选择苹果 | `AC 69 0B 00 00 08 01 00 01 2A 01` |
| 主控开蓝牙 | `AC 69 0A 00 00 02 00 00 21 01` |
| 模块成功应答 | `AC 69 0A 00 00 00 00 00 1F 01` |
| 模块上报 BR 已连 | `AC 69 0B 00 00 06 01 00 01 28 01` |
| 模块上报苹果通道已连 | `AC 69 1A 00 00 C0 10 00 EC 88 43 48 CD 41 40 A2 97 27 57 5D 50 BF 1F D3 61 09` |
| 模块上报 RFCOMM 已断 | `AC 69 0A 00 00 CF 00 00 EE 01` |
| 模块上报 BR 已断 | `AC 69 0B 00 00 06 01 00 00 27 01` |
