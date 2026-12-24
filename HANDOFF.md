# AC2006C 车机蓝牙模块移植交接

交接快照取自本地 Windows 工作区，核对日期为 2026-12-24（UTC+8）。本文件放在目标仓库根目录，以下新工程路径均相对此根目录。旧工程的路径相对另一个仓库的根目录。开发者可以从第 1 节确认基线，第 3 节确认验证程度，第 7 节开始复验。

**接手时先保留现状。** 用户已确认早期 CarPlay 实板通过，后来确认 HiCar 能连上。最后一次功能指令是撤销“HiCar 只保留媒体音频”。撤销已完成。当前代码允许正常 HFP 通话和 A2DP 媒体连接。不要重新引入 HFP 过滤、主动补连媒体、延时断开 HFP 等逻辑。HiCar 的 FE35 和 FE36 主动回连一直由上位主控分别指定。

## 1. 仓库、目录和云端可复现性

### 1.1 经核实的基线

| 项目 | 量产参考工程 | 目标工程 |
|---|---|---|
| 本地位置（以桌面为起点） | `AC2006/SDK/` | `AC2006/BREBIKE/`，编译目录为其下的 `SDK/` |
| origin 拉取与推送地址 | https://github.com/liaokanglin/6951ebike.git | https://github.com/liaokanglin/AC2006.git |
| 当前分支、上游 | `master` 跟踪 `origin/master` | `master` 跟踪 `origin/master` |
| 本地 HEAD、上游跟踪引用、GitHub master | `c9e9adcb090b89ef22583baa0ec0e2add8c615f7` | `a6650c6e290e58377d481862076e9b51369abbab` |
| 领先 / 落后 | 0 / 0 | 0 / 0 |
| 创建本文件前的状态 | 暂存 0，已跟踪修改 0，未跟踪 1042 | 暂存 0，已跟踪修改 5，未跟踪 3 |

**本地 AC2006 的 remote 正确。** 已分别核对仓库根目录、origin 的 fetch/push URL、本地分支和 `git ls-remote --symref origin HEAD refs/heads/master`。两个远端默认分支均为 master。新库的远端头与包含车机源码、BLE、双通道、测试和验收文档的本地提交一致。以前在旧 SDK 目录看到的 `6c7405f` 落后一个提交是历史状态。早期移植方案中的旧提交号、硬件建议和容量试编结果也是历史快照。

**本文件按要求只保存在本地。** 新聊天不会仅靠克隆仓库取得本文件，需将 HANDOFF.md 单独附给新聊天。云端优先选择 AC2006 仓库。若有权限同时检出参考库，可复用以下相对结构，使现有文档引用的旧源码路径生效。

```text
工作目录/
  SDK/                 旧 6951ebike 仓库，直接有 apps/、cpu/br23/
  BREBIKE/             新 AC2006 仓库，有 project.jlproj 和 src/
    HANDOFF.md
    SDK/               真正的目标 SDK，有 apps/soundbox/car/、cpu/br67/
```

云端可用 `git rev-parse --show-toplevel`、`git branch -vv`、`git rev-parse HEAD`、`git status --short --branch` 复核。若云端目录名或分支不同，以相应仓库及提交内容识别。没有旧库时，先查新库内的基线和测试，不能声称已核对旧版实现。不要把两个同名 SDK 目录覆盖到一起。

### 1.2 本地独有内容和同步优先级

| 范围 | 核对结果 | 接手动作 |
|---|---|---|
| 新库 `src/电源配置.json` | **关键未同步配置**。HEAD 中系统时钟源默认值为 `SYS_CLOCK_INPUT_PLL_RCL`，本地改为 `SYS_CLOCK_INPUT_BT_OSC`。已提交的 `SDK/apps/soundbox/board/br67/sdk_config.h` 已经选择后者和 24000000 Hz | 云端直接检查已提交 SDK。重新生成工程前，先让 JLStudio 电源配置与实板一致，避免重新导出覆盖正确时钟。经授权后才同步此项，并复查生成差异 |
| 新库 `project.jlproj` | 差异仅为 `update_time` | 无需为复现移植代码迁移时间戳 |
| 新库 `cache/.editSetting` 和 `cache/backup/cache/editSetting/` | 前者有本地修改，后者有两份未跟踪编辑器备份 | 不作为编译输入，不覆盖开发者的本地设置 |
| 新库 `output/jl_isd.fw`、`output/update.ufw` | 两个已跟踪二进制与 HEAD 不同，无法从文件时间或大小确定对应源码和烧录记录 | 不当作本次撤销后的已验收固件，不打包交给云端 |
| 新库 SDK 工具目录 | 另有一份未跟踪的本地受控凭据文件 | 不复制、不读取内容、不纳入版本库。需要签名或授权下载时留在受控本机处理 |
| 旧库 `DOC/` | 未跟踪 4 项，包括 AC6951 底板 PCB、AC6951C 手册 V1.6、CarPlay 与通话优化记录、RAM 开销记录 | 代码对照不依赖这些文件。硬件复核或专项排查时只通过获准渠道取得脱敏资料。新库已跟踪 AC2006C 手册 V1.0 |
| 旧库 `cpu/br23/tools/download/standard/`、`objs/` | 13 份 fw、16 份 ufw、1 份工具状态 Lua 文件，另有 504 个 .o 和 504 个 .d | 不作为新项目源码依赖，不向云端转移量产包和编译缓存 |
| 本地串口日志 | 三份 COM18 日志位于仓库外，本文只列时间标识、事件和统计 | 不上传含设备地址、认证数据、配对码或客户标识的原始日志 |

目标库 `SDK/` 内没有已跟踪源码修改。车机目录、测试脚本、相关构建清单和六份说明文档均已跟踪。未发现移植必需的未跟踪 C/H 文件。无未推送提交不等于所有本地配置都已同步。不要用批量暂存、清理、重置或重新导出工程来消除这些差异。

## 2. 目标、硬件与 SDK 差异

量产模块承担手机发现、配对、经典蓝牙服务、车机串口协议、投屏控制数据转发及音频。迁移目标是在 AC2006C 上保持主控现有命令、时序、通道、应答和静默行为。手机及上位主控负责上层投屏握手、鉴权和 Wi-Fi 会话。模块上报 `C0` 或 `0A`，只能证明相应蓝牙通道已经建立。

**兼容判断按旧量产工程 Release 实际启用的代码执行。** 旧协议文本可能滞后。先查旧工程入口、条件编译和回调，再与现有测试比对。用户明确改变的策略优先，尤其是 HiCar 主控选通道。此后新增或修改代码必须加详细中文注释，写清调用上下文、长度、状态转移、异常和兼容原因。

| 项目 | AC6951C | AC2006C |
|---|---|---|
| 工程和平台 | AC695N，BR23，`AC695N_soundbox.cbp` | AC200N soundbox，BR67，pi32v2/r3v2，`SDK/AC200N_soundbar.cbp` 和 `SDK/Makefile` |
| 封装和硬件 | LQFP48，7 × 7 mm，已有量产底板 | QFN32，4 × 4 mm，自制板已实测。原理图初期未定版，本次未见最终新板原理图。不得直接按旧芯片脚号布线 |
| Flash 配置 | 1 MiB | 512 KiB，`CONFIG_FLASH_SIZE=524288`。仍须按实际料号及完整资源包验收 |
| 应用与串口 | `gx_uart.c`、旧任务和 UART 接口 | 保留新 SDK 的启动、系统、驱动和音频框架。UART DMA、车机任务、异步事件队列和独立适配层 |
| 蓝牙 | 原有 RFCOMM 和 BLE 自定义实现 | BR67 按句柄注册 SPP，SDP 过滤器、EIR、BLE 命令队列及控制器角色需要配套配置。不要整套复制旧头文件或开启通用透传演示 |
| 持久化 | 旧板自定义 VM 编号 | 新版 `CFG_CARPLAY_SETTINGS=36`，按版本读写开关、自动回连许可和地址。禁止整块搬运旧 VM |

实测板由用户确认，24 MHz 外部晶振一端接 XOSCI，另一端接地。保留 `SYS_CLOCK_INPUT_BT_OSC`、单脚模式和现有低功耗配置。DP 为 UART0 调试 TX，应用与 UBOOT 均为 1000000、8N1。业务 UART1 为 2000000、8N1，模块 PA5 发、PA6 收。板级覆盖在 `SDK/apps/soundbox/include/app_config.h` 引入 `car/car_config.h`。该文件覆盖 SPP 使能，关闭冲突的模拟 LINEIN 检测、按键及部分音箱功能。面板或生成头中单看 SPP=0 会误判。禁止同时使用 UART1 的升级、测试盒等功能。

## 3. 编译、烧录和实测证据

| 项目 | 代码和离线验证 | 已知实机证据 | 未证明的部分 |
|---|---|---|---|
| DP、时钟和 UART1 | 已有编译参数检查、帧和命令测试 | 用户提供的实机日志有业务口 ready、时钟、模式和后续主控命令 | 所有波特率边界、长时间双向满载、射频和晶振电气指标 |
| CarPlay | 模式 1、UUID、被动首连、主动回连和透传已有回归测试 | 用户明确反馈早期版本 CarPlay 验证 OK | 最新基线重新烧录后的复测、完整异常矩阵和量产稳定性 |
| Android Auto、CarLife | 模式 2、3 已接入，有独立的 PC 测试和 BR67 链接记录 | 未收到对应手机的实测通过确认 | 真机初连、回连、模式切换、完整投屏和音频 |
| HiCar | BLE、双路 RFCOMM、FA 选择和数据通路已实现并离线验证 | 用户报告已连上，16:03 日志有真实 AF、地址校验、FE35 和 FE36 建链，之后出现多次断开和重连 | 单凭 DP 无法判断每次由谁发起、FA 顺序、空口完整载荷、弹窗成功率及长时间双向透传 |
| HiCar 只保留媒体音频 | 临时版本曾通过编译和模拟测试。用户认为有问题，已按要求全部撤销 | 没有足以确认该临时版本刷入情况或失败根因的记录 | 不作为当前需求，不假设故障已定位 |
| 当前撤销后版本 | 最近一次撤销后 PC 两种优化级别通过，BR67 隔离编译链接通过，214 个目标文件，常驻段 424148 字节 | **未确认该版本已烧录或整机验证** | 当前 HEAD 和本地 output 不能据此标为量产通过 |

实机日志能证明相应阶段固件曾在板上运行。没有可核对的“提交号 → 包哈希 → 下载成功记录 → 测试结果”完整链条。历史离线构建禁用了下载，未替换实机固件。生成本交接文件时只作只读核查，没有重新编译、打包、烧录或操作串口。上述编译记录按历史测试归档，不能据此断言后来提交的每个文件都再次通过构建。

## 4. 源码定位和关键接口

目标车机代码集中在 [SDK/apps/soundbox/car/](SDK/apps/soundbox/car/)。下表省略该目录前缀。

| 文件 | 接口和职责 | 维护注意事项 |
|---|---|---|
| `car_config.h` | `TCFG_CAR_UART_ENABLE`、`TCFG_CARPLAY_ENABLE`、引脚、速率和冲突检查 | 后一个开关实际管理四种投屏模式和 BLE。单独关闭它可回归第一阶段串口 |
| `car_app.c` | `car_app_init`、`car_app_receive`、`car_on_frame`、`car_app_reply` | `SDK/apps/soundbox/app_main.c` 配置加载后调用。先 `cp_init` 再启动串口，失败走 `cp_uart_failed`。注意回包错误统计 |
| `car_uart.c` | `car_uart_start`、`car_uart_irq`、`car_uart_task`、`car_uart_send` | 8 KiB DMA 接收，512 字节分批读，中断只唤醒。溢出丢弃残帧。TX 缓冲未完成不能复用，任务空闲也要周期执行 `cp_poll` |
| `car_frame.c`、`car_cmd.c` | `car_frame_feed`、`parse_available`、`car_frame_pack`、`car_cmd_dispatch` | 帧解析、校验、重同步和命令长度检查。65 个已识别命令包含尚未实现、静默和条件分支 |
| `car_device.c` | `car_stack_event`、`car_hci_event`、本机地址、名称及媒体、通话、SCO 状态 | 对接 `BT_STATUS_INIT_OK`、`BT_STATUS_RECONN_OR_CONN`、A2DP、HCI 断开和寻呼超时。单路 RFCOMM 断开不能代替 BR 断开 |
| `carplay.c/.h` | `cp_command`、`cp_post`、`cp_post_channel`、`cp_poll`、`apply_service`、`consume`、`run_timers`、`br_up/down`、`channel_up/down`、`hicar_request`、`pump_channel` | 串口任务串行驱动状态。回调复制临时数据并保留模式、地址和句柄来源。锁内不发 UART、不调用 SPP。切换时先停旧链路，等断开再发布新模式 |
| `carplay_port.c/.h` | `cp_now`、`cp_lock/unlock`、`cp_scan`、`cp_page`、`cp_cancel_page`、`cp_load/save`、`cp_trace` | BR67 时间、同步、控制命令、VM 和 DP 日志。VM 定义位于 `SDK/apps/soundbox/include/user_cfg_id.h` |
| `carplay_sdp.c` | `cp_sdp_install/publish/mode/uninstall`、`cp_sdp_filter`、`cp_report_uuid`、`add_data_2_eir` | 记录 A 在 RAM 中改写两个 UUID 字段，记录 B 仅模式 4 可见。过滤器 1 放行、0 隐藏，其他服务交还 SDK。切勿把 A 放进只读段 |
| `carplay_spp.c` | `cp_spp_start/bind/connect/send/disconnect/stop`、`spp_receive/state/wakeup`、`user_sdp_uuid_connect_result` | `app_spp_init`、`app_spp_hdl_alloc`、`user_rfcomm_uuid_connect`。按 ID_A/B 与真实句柄区分数据和发送额度。入队或 SDP 查询成功均不等同通道建立 |
| `car_ble.c/.h` | `ble_profile_init`、`car_ble_command`、`car_ble_poll`、`switch_address`、`submit_step`、`car_ble_leave_hicar`、`car_ble_stopping` | 缓存、B5 快照和 SDK 使用中的数据各自独立。停播队列排空后留 20 ms 保护时间。开播异步，任务不可阻塞。仅有基础 GAP 读名功能 |

其他必要入口均相对 `SDK/`。

- `apps/soundbox/mode/bt/soundbox.c` 设置 BLE 初始地址，退出时通过 `cp_stop_pending` 协调业务任务释放资源。通话和媒体仍走 SDK 原有处理。
- `apps/common/config/bt_profile_config.c`、`apps/soundbox/log_config/lib_btctrler_config.c`、`lib_btstack_config.c` 共同决定蓝牙能力。核对 CLASSIC + LE 栈值 5、控制器模块 3、LE 广播和从机角色 6、LE 连接数及 GATT 服务端数各 1。只打开 BLE 宏不足以使广播命令生效。
- `apps/soundbox/board/br67/sdk_config.h`、`cpu/br67/setup.c`、`apps/soundbox/log_config/lib_driver_config.c`、`apps/common/debug/debug_uart_config.c` 核对时钟和调试口。修改生成配置时要同时检查工程根目录的 `src/`。
- 新增 C 文件时同步检查 `build/genFileList.c`、`AC200N_soundbar.cbp` 和 `tests/car_uart/run_tests.py`。链接器登记段、闭源库和 ROM 回调存在版本依赖，换 SDK 后需重新验证原型、过滤极性与句柄语义。

旧库优先比对 `apps/soundbox/gx_uart.c`、`include/app_main.h`（在 soundbox 下）、`my_app_main.c`、`car_app/{carplay,android_auto,carlife,hicar}.c`、`task_manager/bt/bt.c`、`apps/common/config/wifi_cp_aa_interface.c` 和 `apps/common/third_party_profile/jieli/trans_data_demo/le_trans_data.c`。以实际代码开关和调用路径判定，尤其要分辨注释掉的 HFP 设置、默认 HID 数据与有效 HiCar 广播。

## 5. 车机接口速查

### 5.1 UART 帧和经典蓝牙

下文命令均为十六进制字节。帧为 `AC 69 | 总长 LE16 | ID | CMD | 载荷长 LE16 | 载荷 | 累加和 LE16`，前面全部字节累加取低 16 位，模块发送 ID 为 0。整帧至多 1536 字节，载荷至多 1526 字节。保留严格校验，不恢复旧调试用坏帧透传。成功、错误、数据回复和静默逐命令处理。

- 最小无副作用查询 `AC 69 0A 00 00 A4 00 00 C3 01`。预期 A5 版本帧后跟 `AC 69 0A 00 00 00 00 00 1F 01`。旧兼容版本串带编译日期，不能唯一标识提交。
- C4/C5 为本机名称，C8/C9 为本机地址，C6/C7 为远端名称，CA/CB 为远端地址。D0 查询返回 D1 的 02/03，异步 06 使用 01/00。D3、DA、F0、F5 查询音量、通话、播放、SCO。F7/F8 的临时配对参数仅保存在 RAM，不记录值。
- `08 xx` 选择服务，重复相同模式静默。00 撤销投屏服务，01 CarPlay，02 Android Auto，03 CarLife，04 HiCar。独立命令 `02` 开经典蓝牙，`03` 关闭并断开。不要把模式参数和独立命令混用。
- CD、D5 显式寻呼已保存地址。一般寻呼 6 秒，取消后监听 10 秒，超时事件终止本轮。HiCar 的 02 不自动寻呼，CC 静默且不断 HCI，其他模式 CC 请求断开。CE 涉及清配对和回连记录，未经明确授权不可用于排障。

### 5.2 单通道投屏

三种模式共用 A 通道，本地号 0x0A。等 `C0 + 16 字节 UUID` 后再发 C1，下行 C1、上行 C2 不带通道前缀。未连时下行可能已回 00 但载荷被丢弃。CF 表示通道关闭。用完整字节流核对，不依赖上、下行分片边界一致。

| 模式 | 服务和触发条件 |
|---|---|
| CarPlay | 本地 SDP `00000000-DECA-FADE-DECA-DEAFDECACAFF`，主动查询手机末尾 FE，C0 上报 `EC884348-CD41-40A2-9727-575D50BF1FD3`。首配等待手机。回连需匹配当前手机、BR 回连标志、回连许可或主控请求及 iOS 识别，每秒尝试一次，最多 60 秒 |
| Android Auto | `4DE17A00-52CB-11E6-BDF4-0800200C9A66`。发布服务等待手机主动接入。旧代码只准备数组，没有发起主动连接，禁止套用 CarLife 定时器 |
| CarLife | `A45BC7E5-BB50-4949-9DE1-F78299CF6D78`。同一手机 A2DP 建链或 BR 在线时单独掉 SPP 后，每 1500 ms 查一次服务。也接受手机先连。成功、断链、关闭或换模式停止 |

### 5.3 HiCar 的发现与回连分开验证

1. 进入 `08 04`，确认 `[CAR] mode=4 SDP ready`。这行只证明服务已发布。主控发 `B6 → AF 00 + ADV → 可选 AF 01 + RSP → B5`。B6 停止，AF 只缓存，B5 开启。连续帧也要先完成停播。重复 B5 不踢掉已有 LE 连接。
2. 每段传统广播至多 31 字节，选择字节不发到空口。非法类型或超长回 `01 05`。旧板为 32 字节缓存，实际发送也有 31 字节上限。AF 01 只有选择字节时清空响应。未指定响应时取本机名加 `(BLE)`。无 ADV 时等待有效 AF 00 后重发 B5，不生成伪造发现包。
3. 当前实现使用公开地址，HiCar 广播用本机 BR 固定地址，退出恢复派生地址。广播为 ADV_IND、100 ms、37/38/39 三信道。主控提供类型 0x16 的发现数据。检查 `ad16=1`、`same_br=1`、`start queued mode=4`。这些分别是结构检查、控制器地址读回和命令提交结果，空口要另测。B7 只回 B8 的 LE 连接状态，广播中未连接时 00 正常。复位或退出 HiCar 后重新下发广播数据。
4. BR 已连后由主控决定 `FA 00` 查 FE35（A，0x0A）或 `FA 01` 查 FE36（B，0x0B）。每条只尝试指定一路。允许手机主动连入，允许任一路先连。不能根据首包、A2DP、BR 回连、另一通道断开或 SDP 失败自动补连。BR67 同时只有一个主动查询入口，忙时也可能回 00，由主控决定重试。
5. FA 参数必须为单个二进制 00 或 01，格式错误回 01 04，模式不符回 01 06，无有效链路或服务回 01 05。以 `0A + 本地通道号 + UUID` 确认建链。下行 0B、上行 0C 都带首字节通道号，业务载荷每帧至多 1525 字节。空 CF 不带通道号，单路断开不影响另一路。配合 DP 日志判断实际句柄。

参考用户给出的[无线连接流程](https://developer.huawei.com/consumer/cn/doc/HiCar-Guides/wireless-connection-process-0000001052464951/)和[BLE 配置](https://developer.huawei.com/consumer/cn/doc/HiCar-Guides/config-ble-0000001055654311/)。本项目采用同地址发现方案。不要把地址一致理解为蓝牙名称必须相同。

## 6. 实机问题、尝试及结论

下列时间均取自 2026-12-23 的 COM18 调试记录。COM18 只是当时连接 DP 的端口，不是业务串口。使用开机相对时间定位，串口助手的墙钟时间可能因缓存而滞后。

| 记录 | 现象和证据 | 已做处理及仍需区分的问题 |
|---|---|---|
| 早期 DP 无输出 | 用户把调试 TX 改到 DP 后曾无输出 | 将应用和 UBOOT 的引脚、波特率统一，核查生成的 isd 配置与 UART 初始化参数。后续有实机打印。不要把 DP 的 1 M 和业务口的 2 M 混用 |
| `095601` | 自制板上 iPhone 系统蓝牙搜索不到模块。能看到 UART1 启动、经典扫描打印 | 当时曾选片内时钟，按用户确认的接法修正外部 24 MHz 单脚晶振。用户随后确认 CarPlay OK。没有独立频偏测量，不能把此前现象归为唯一硬件原因 |
| `145858` | 主控进入 HiCar，手机无连接弹窗。原日志第 261、1635 行为 `mode=4 SDP ready`，两次启动均有外部时钟打印 | 当时仅有经典 SDP，缺少 BLE 控制和广播角色。后来接入 B6、AF、B5、地址切换和完整 LE 栈。旧 DP 日志不能证明主控当时是否已发 AF |
| 同一份 `145858` | 26 次 `reason 5 5`。例如第 354 行附近发生用户确认请求后 HCI 断开，后一个 05 对应 `ERROR_CODE_AUTHENTICATION_FAILURE` | 与 BLE 发现分开诊断。没有证据确定手机拒绝、密钥状态或主控时序是哪一种原因。未放宽认证、未清除配对、未改变原有寻呼策略 |
| `160337` 前半段 | 早期多次 B5 报空 ADV。约 11.53 秒收到 `AF 00 len=20 ad16=1`，随后地址相同、开播入队。17.380 秒 FE35 建立，17.792 秒 FE36 建立。全日志 FE35 建立 5 次、FE36 建立 2 次 | 已证实主控能发有效长度的 AF，模块能建立两路。其间多次掉线、重连，不能将每次 FE35 都解释为成功投屏或自动回连。空包现象要按各轮 B6、AF、B5 顺序核实 |
| `160337` 后半段 | 76.421 秒 HCI 断开，之后重新建立经典连接。90.061 秒 HFP 已连，94.181 秒 A2DP 已连，96.328 秒 A2DP 断开 | HFP 服务已连不等于已经建立 SCO 语音。A2DP 断开原因未知。不要把最后这段视为先前两路 RFCOMM 一直在线的同一会话 |

**已经撤销的尝试。** 曾只在 HiCar 隐藏 HFP SDP，拦截音箱 HFP 重连，并对缓存服务直接接入的手机按地址补连 A2DP，再单独断开 HFP。临时策略对已有投屏通道和仅有 HFP 的等待上限分别为 1.5 秒和 5 秒。用户要求删除后，连同事件、等待逻辑、适配接口、专项测试和说明一起撤销。当前 `cp_sdp_filter` 只特殊处理投屏 A/B 记录，其余交给原 SDK。保留 `CP_A2DP_UP` 是为了 CarLife，不能一并删掉。旧 AC695 部分 HFP 禁止入连赋值也已注释。不要按旧文档猜测“仅媒体”仍是验收要求。

## 7. 构建、烧录与验证操作

### 7.1 默认授权范围为离线

历史要求为先写代码、离线验收，不操作实板。除非用户之后明确授权，不打开串口，不调用下载器，不操作配对库，不改写 VM，不提交或推送。当前交接任务只生成本文件。以下为后续复验指引。

从目标仓库根目录进入 `SDK`。PC 测试需要 Python 3.9+ 和 GCC，使用临时目录。下列命令独立执行，Windows 可将 `python` 换为已安装解释器路径，Linux 可用 `python3`。

```sh
cd SDK
python DOC/ac69_check.py selftest
python DOC/ac69_check.py pack 08 04
python tests/car_uart/run_tests.py
```

- 无默认 GCC 时用 `python tests/car_uart/run_tests.py --cc <gcc路径>`。脚本以 C99、警告视为错误、-O0 和 -O2 运行。保留断言。云端 Linux 未在这次交接中实跑，遇到宿主机差异先核对工具和路径。
- `test_frame.c`、`test_cmd.c` 覆盖 0 至 1526 载荷、拆粘包、异常恢复、256 个命令编号和第一阶段命令。第一组关闭投屏功能。第二组 `test_carplay.c` 走真实解帧、分发、SDP 和 BLE 状态机，模拟时间、蓝牙、VM 与 UART。第三组 `test_spp.c` 用桩检查实际 SDK 参数、双路回调和流控。测试故意模拟地址恢复失败，单条故障打印要结合最终断言和退出码判断。
- `python DOC/ac69_check.py scan <脱敏的单方向原始二进制文件>` 用于业务串口抓包。不能直接把 DP 文本日志当作 AC 69 二进制流。仅报告结构，不证明手机收到了数据。

**Windows BR67 全量离线验收**在相同的 SDK 目录执行。

```powershell
python tests/car_uart/run_tests.py --br67
```

需要本地 JL 工具链 `C:/JL/pi32/bin`、对应 pi32v2 头文件和库、SDK 的 `tools/utils/` 工具。脚本先做 PC 测试，再临时复制构建输入、排除旧固件和下载程序，把下载模板清空并将 RUN_POST_SCRIPT 替换为无操作工具。检查 `sdk.elf.objs.txt`、ELF 符号和 SDP 段、可写记录、BLE 角色、DP 引脚与速率、晶振和链接结果。临时目录随后清理，**不会生成可供用户直接烧录的新包**。现有脚本的 --br67 仅支持 Windows。云端缺少专用工具链时只报告实际完成的测试。

常驻段 424148 字节为撤销后历史结果，仅是指定段长度合计。压缩段、引导、资源、对齐、VM、BTIF、调试和升级保留区仍需另算。不能用 512 KiB 减常驻段得到可用空间，也不能用 ELF 或 ufw 总文件长度替代分区检查。

### 7.2 仅供已获实板授权的本机人员使用

1. 确认板型、晶振、电源、授权下载工具、待刷设备与回退包。保存当前工作区差异，记录源码提交、生成配置、构建时间和目标板。先完成上面的隔离构建。勿随意格式化、擦除 VM 或覆盖唯一地址。
2. 核对 JLStudio 的 `project.jlproj`、电源配置和 `SDK/apps/soundbox/board/br67/sdk_config.h`。必要时在独立工作副本导出并检查差异。确认 `TCFG_CLOCK_SYS_SRC`、`TCFG_CLOCK_OSC_HZ` 和 DP 设置没有被覆盖。
3. 使用工程既有的 BR67 下载硬件与本地授权环境。DP 与 USB 数据线有复用，下载时移除冲突的调试接线。核对 `SDK/cpu/br67/tools/isd_config.ini` 和下载配置。明确要刷板后，才在已配置工具链和 SDK 工具 PATH 的 Windows 环境下从 `SDK` 执行正常构建下载流程，例如 `.\tools\utils\make.exe`。**默认 make 会运行下载后处理**。不要在云端试跑默认 make、make clean 或 download.bat。
4. `SDK/Makefile` 的 POST_SCRIPT 指向 `cpu/br67/tools/download.bat`，模板为 `download.c`。它会拼接 app.bin、调用厂商下载程序并复制输出。根 SDK 的 `download.bat` 也会转调该脚本，单独运行可能沿用旧产物。确认完整打包、分区和下载均成功后再记录新包哈希。不得将签名材料或未脱敏产物放进交接文件。
5. 下载完成后断开 USB 数据连接，DP 接电平匹配的 TTL 接收端并共地，适配器发端悬空。先开 1 M、8N1、无流控接收再复位。期望看到 `[CAR] clock pll_mode=0 lc80=0 xosc_pin=1 osc_hz=24000000` 和 `[CAR] UART1 ready, baud=2000000`。前者是配置读数，不能证明实际起振质量。
6. 主控在位时只被动抓取 UART1 双向信号，避免第二个 TX 并接。单板独立验证时确认端口归属、方向和电平后再交叉接 PA5/PA6。先查 A4，随后按模式测试。记录每轮启动、服务发布、BR、RFCOMM、音频和断开的时间关系，禁止记录明文凭据、完整设备地址、认证数据和透传正文。

## 8. 下一步建议及验收标准

1. **先复现已撤销后的基线。** 确认远端提交、时钟配置差异和本机已刷版本。新工程重新跑 --br67。获实板授权后用可追溯固件验证 DP、A4、四种模式切换。不要以现存 output 或上次临时版本替代。
2. **定位 HiCar 重连和媒体断开。** 分别验证首次配对和已有配对的手机，取同一时间轴的主控指令方向、模块回复、DP 事件和手机界面。区分 B5 空广播、配对失败 0x05、HCI 断开、单路 CF 和 A2DP 单独断开。记录触发方与原因码。未获新需求前保留通话服务。
3. **确认发现和双通道。** 检查真实空口地址与 C9 的字节序，逐字节对照 AF 载荷，实测靠近弹窗。验证 FA 00/01 两种顺序、只连一路、SDK 忙后主控重试、掉一路保留另一路、长包分段和退出 HiCar 地址恢复。确认无模块自行补连 FE36。
4. **补齐跨手机实测。** 测 Android Auto 被动建链、CarLife 1.5 秒回连、切回苹果后本地 FF 和主动 FE、C0/C1/C2、关闭重开和历史手机回连。分别记录 BR、SPP、Wi-Fi 和完整投屏结果。
5. **后续范围另行排期。** 旧工程 04 数字音频与 I²S 双向链路、麦克风回传、完整电话与媒体控制、PBAP/MAP、BLE HID 和独立改名、软复位恢复 BLE、09 UART 升级交接、FM 发射及产品外围尚不能按全量移植通过处理。音频先验证外部时钟、16 位有效数据、每帧 64 BCLK、左右声道和上下行，再做后台和来电恢复。最终核对定版原理图、Flash 布局、运行堆栈、长期回连和双通道压力测试。

### 配套资料

- [早期移植方案与硬件差异](SDK/DOC/AC6951C到AC2006C车机蓝牙移植方案.md) 和 [AC695 串口行为基线](SDK/DOC/AC695串口行为基线.md)
- [串口第一阶段](SDK/DOC/车机串口第一阶段验收.md) 和 [苹果 CarPlay](SDK/DOC/苹果CarPlay连接验收.md)
- [CarLife 与 Android Auto](SDK/DOC/CarLife和AndroidAuto连接验收.md) 和 [HiCar 双通道与 BLE](SDK/DOC/HiCar双通道回连验收.md)
- [离线验收脚本](SDK/tests/car_uart/run_tests.py)、[帧检查工具](SDK/DOC/ac69_check.py)、[目标 Makefile](SDK/Makefile)

每份资料都有阶段性假设。遇到不一致，先检查目标提交、旧版有效源码和用户最后确认的指令，再把新发现与既有实测结论分开记录。
