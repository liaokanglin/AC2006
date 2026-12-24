# AC2006C 第四阶段 · HiCar 发现、双通道与海奇 FA 回连

**海奇决定 FE35、FE36 各自的发起时机、顺序、超时与重试。** 蓝牙模块每收到一条有效 `FA` 就向当前已连手机提交一次指定服务的查询。手机也可以主动建立任一路。模块不会根据 BR 回连、A2DP、FE35 首包、握手轮数、SDP 失败或通道断开自动发起另一条连接。

本阶段接入 BLE 发现、经典蓝牙 RFCOMM 回连和双向透传。使用 AC2006C 现有的严格串口校验。代码已做离线验收，手机弹窗和整机连接待实测。

## 先验收手机发现

[华为无线连接流程](https://developer.huawei.com/consumer/cn/doc/HiCar-Guides/wireless-connection-process-0000001052464951/) 和 [BLE 配置说明](https://developer.huawei.com/consumer/cn/doc/HiCar-Guides/config-ble-0000001055654311/) 将 BLE 发现放在经典蓝牙建链之前。海奇负责生成当次发现数据，蓝牙模块负责把它播出去。FE35、FE36 是经典蓝牙的服务，不能用这两个 UUID 拼一个固定包替代海奇的发现数据。

在海奇端进入 HiCar，观察 DP 调试口。选择 `08 04` 后应看到 `[CAR] mode=4 SDP ready`。广播按 AC695 的下列命令顺序控制。表中的参数均为十六进制字节。连续多帧不需要人工插入延时。

| 主控下行 | AC2006C 的处理 | DP 关键字 |
|---|---|---|
| `B6` | 停止上次广播，已有 LE 连接则请求断开。首次进入时可能已经处于关闭状态 | `B6 off requested` |
| `AF 00 + ADV` | 原样缓存完整 ADV，含每个 AD 的长度、类型和值。选择字节 00 不上空口 | `AF 00 len=… ad16=…` |
| 可选 `AF 01 + RSP` | 单独缓存扫描响应。仅发 `AF 01` 表示明确清空。未指定时使用本机名加 `(BLE)` | `AF 01 len=…` |
| `B5` | 使用本轮缓存。等待服务就绪并核对 LE 公开地址与 BR 地址一致，按 AC695 的 ADV_IND、100 ms、37/38/39 三信道提交 | `B5 adv=… rsp=…`、`addr verified same_br=1`、`start queued mode=4 adv=… rsp=…` |

- 有效的 B6、AF、B5 各回一帧 `00`。单发 AF 不刷新空口。已开启时重发 B5 不打断当前连接，换包要先发 B6。B7 的回复只有 `B8 00/01`，表示 LE 未连或已连。仅在广播时读到 `B8 00` 正常。
- `ad16=1` 表示在 AD 结构里找到了类型 0x16，`0` 表示未找到，`-1` 表示字段长度越界。该检查不解析认证内容，不打印原包，也不能判定 Nearby 内容有效。对照海奇实际下发内容和空口数据确认。
- 只见 `SDP ready` 时，先查 UART1 是否收到有效 B6、AF、B5。看到 `empty ADV` 时需发送有数据的 AF 00 再发 B5。`addr mismatch` 会阻止开播。`queue busy` 表示等待重试，`start failed` 表示 SDK 未受理。步骤 1 至 5 分别为地址类型、广播参数、ADV、RSP、开播。
- `start queued` 仅证明命令已提交。用另一台具备 BLE 扫描能力的设备核对广播地址和 ADV 原始字节，需读取 RSP 时开启主动扫描。与 C9 对照地址时先统一工具的显示字节序。再让支持 HiCar 的手机开启蓝牙和 WLAN，靠近车机观察是否出现连接提示。离开 HiCar 时停播并恢复派生地址，DP 正常显示 `same_br=0`。
- 旧版实测文件 `2026-12-23_145858 COM18` 的第 261、1635 行均有 `mode=4 SDP ready`。该版未接通广播命令，日志不能判断海奇是否发过 AF。另有 26 次 `reason 5 5`，其后为 HCI 断开，原因码 0x05 在 [soundbox.h](../apps/soundbox/include/soundbox.h) 中对应认证失败。若有弹窗但配对失败，再查双方配对过程。

### 与 AC695 的边界

每段传统广播数据最多 31 字节。旧板缓存虽有 32 字节，实际发送代码仍检查 31 字节上限。新板对非法类型和超长 AF 直接回 `01 05`，原缓存保持不变。手机发现包始终取自海奇。未移植旧板的默认 HID 广播、软复位自动打开 HID、B2 独立改名及 HID 报告功能。复位或切出 HiCar 后再次进入，需要海奇重新下发发现数据和 B5。

## 1. 海奇端如何控制

1. 发 `08 04` 选择 HiCar，再发 `02` 开蓝牙。重复选择相同模式按 AC695 静默。`02` 在 HiCar 下不会自动寻呼历史手机。有已保存的手机地址时可用 `CD` 或 `D5` 请求经典蓝牙回连。
2. 收到 `06 01` 后，海奇用 `FA 00` 或 `FA 01` 选择一路。参数是**一个二进制字节**。空参数、ASCII 文本或把通道号 `0A`、`0B` 直接填到 FA 都会收到 `01 04`。
3. **用 `0A` 确认通道已经连通。** `00` 仅表示已处理该指令。BR67 同一时刻只有一个主动 SDP 查询入口，建议先等选中服务的 `0A` 或海奇侧超时，再发下一条 FA。量产 AC695 的包装函数在匹配到本地服务后不检查底层查询返回值，因此 BR67 查询口忙时也沿用 `00`，DP 打印 `SDP busy`，本机不会延时重发。
4. 海奇下发 `0B + local_id + 数据`，模块上报 `0C + local_id + 数据`。每帧最多 1525 个业务字节。长上行分为多帧，每帧都带该路的通道号。下发时不足一个通道号加一个数据字节的短帧静默。无效或离线通道不转发、不缓存，正常长度的命令仍回 `00`。
5. 一路断开上报一次空 `CF`，另一路可以继续通信。旧协议的 `CF` 不携带通道号，单凭这一帧无法判断断的是哪一路。两路都在线时若 HCI 先断，模块依次上报两次 `CF` 和一次 `06 00`。HiCar 的 `CC` 保持静默，保留现有连接。`03` 关闭蓝牙并断开。

| 主控下行 | 目标服务 | 本地通道号 | 建链上报载荷 |
|---|---|---|---|
| `FA 00` | FE35 | `0A` | `0A 00 00 FE 35 00 00 10 00 80 00 00 80 5F 9B 34 FB` |
| `FA 01` | FE36 | `0B` | `0B 00 00 FE 36 00 00 10 00 80 00 00 80 5F 9B 34 FB` |

## 2. 联调帧

业务口 UART1 使用 2000000、8N1，模块 PA5 发、PA6 收。DP 使用 1000000、8N1，仅输出调试日志。以下为完整十六进制帧，可用 [ac69_check.py](ac69_check.py) 校验。

| 方向 | 含义 | 完整帧 |
|---|---|---|
| 下行 | 选择 HiCar | `AC 69 0B 00 00 08 01 00 04 2D 01` |
| 下行 | 开蓝牙 | `AC 69 0A 00 00 02 00 00 21 01` |
| 下行 | 关 BLE | `AC 69 0A 00 00 B6 00 00 D5 01` |
| 下行 | 开 BLE，放在海奇当次 AF 之后 | `AC 69 0A 00 00 B5 00 00 D4 01` |
| 下行 | 查询 LE 连接 | `AC 69 0A 00 00 B7 00 00 D6 01` |
| 上行 | LE 尚未连接 | `AC 69 0B 00 00 B8 01 00 00 D9 01` |
| 下行 | 请求 BR 回连 | `AC 69 0A 00 00 D5 00 00 F4 01` |
| 上行 | BR 已连 | `AC 69 0B 00 00 06 01 00 01 28 01` |
| 下行 | 请求 FE35 | `AC 69 0B 00 00 FA 01 00 00 1B 02` |
| 下行 | 请求 FE36 | `AC 69 0B 00 00 FA 01 00 01 1C 02` |
| 上行 | 本地受理 | `AC 69 0A 00 00 00 00 00 1F 01` |
| 上行 | FA 格式错误 | `AC 69 0B 00 00 01 01 00 04 26 01` |
| 上行 | BR 未连或本地服务不可用 | `AC 69 0B 00 00 01 01 00 05 27 01` |
| 上行 | 当前模式不支持 | `AC 69 0B 00 00 01 01 00 06 28 01` |
| 上行 | FE35 已连 | `AC 69 1B 00 00 0A 11 00 0A 00 00 FE 35 00 00 10 00 80 00 00 80 5F 9B 34 FB C1 05` |
| 上行 | FE36 已连 | `AC 69 1B 00 00 0A 11 00 0B 00 00 FE 36 00 00 10 00 80 00 00 80 5F 9B 34 FB C3 05` |
| 上行 | 单路已断 | `AC 69 0A 00 00 CF 00 00 EE 01` |
| 上行 | BR 已断 | `AC 69 0B 00 00 06 01 00 00 27 01` |

## 3. 验收要点

- DP 看到 `[CAR] mode=4 SDP ready` 后，确认能查询到 FE35、FE36。只建立 BR，保持海奇不发 FA，检查没有主动连接日志。手机主动连入时也允许收到 `0A`。
- 先发 `FA 00`，核对 `FA FE35 request` 和 `FE35 up, 0A sent`。保留 FE35 握手，暂停海奇下发第二条指令，确认模块不主动补 FE36。再发 `FA 01`，检查 FE36 上报和两路收发。交换顺序再验证一次。
- 模拟查询失败或等待超时，观察 `SDP miss, wait FA` 或 `SDP busy`。查询失败回调没有明确的地址和通道号，不据此断开已连通道。由海奇单独重新下发对应的 FA。
- 切回 `08 01` 后核对旧通道断开、FE36 隐藏、苹果本地 FF 服务恢复。单通道继续走 `C0/C1/C2`。本次未操作实板或更新烧录包。

## 4. 审查入口

AC695 依据为 [app_main.h](../../../SDK/apps/soundbox/include/app_main.h) 的 `HICAR_HOST_CHANNEL_CONTROL=1`、[gx_uart.c](../../../SDK/apps/soundbox/gx_uart.c) 的 `GX_SET_HICAR_RECONNECT`、[hicar.c](../../../SDK/apps/soundbox/car_app/hicar.c) 的 `hicar_host_channel_connect` 和 [wifi_cp_aa_interface.c](../../../SDK/apps/common/config/wifi_cp_aa_interface.c) 的服务表与上报逻辑。

- [car_ble.c](../apps/soundbox/car/car_ble.c) 实现 B6、AF、B5 和 B7 查询。依据 AC695 的 [gx_uart.c](../../../SDK/apps/soundbox/gx_uart.c)、[my_app_main.c](../../../SDK/apps/soundbox/my_app_main.c)、[bt.c](../../../SDK/apps/soundbox/task_manager/bt/bt.c) 和 [le_trans_data.c](../../../SDK/apps/common/third_party_profile/jieli/trans_data_demo/le_trans_data.c)。离线测试覆盖同批四帧、延迟初始化、31 字节边界、空 RSP、队列忙、地址切换及 LE 断开。
- [carplay.c](../apps/soundbox/car/carplay.c) 中的 `hicar_request` 处理 FA，`channel_up` 根据实际句柄上报。两路发送缓存和完成计数独立，同一手机合计最多三个在途分片。
- [carplay_sdp.c](../apps/soundbox/car/carplay_sdp.c) 管理两条 SDP 记录和 EIR。[carplay_spp.c](../apps/soundbox/car/carplay_spp.c) 分别注册 A、B，用 `ID_A`、`ID_B` 发数据。
- 新 SDK 下运行 `python tests/car_uart/run_tests.py --br67`。[状态机测试](../tests/car_uart/test_carplay.c) 覆盖两种建链顺序、忙、查询失败、掉线、切模式、1648 字节上行分段和交错下行。[SPP 测试](../tests/car_uart/test_spp.c) 核对实际交给 SDK 的 UUID、本地通道、发送命令和回调来源。[构建脚本](../tests/car_uart/run_tests.py) 在临时目录编译链接，核对两条登记项，跳过下载。
