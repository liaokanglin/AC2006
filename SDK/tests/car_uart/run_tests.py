"""AC2006C 车机串口离线验收。默认只在 PC 运行 C 测试，--br67 另做一次隔离构建。

使用 Python 3.9 及以上版本。既不打开串口，也不运行下载脚本。
示例
    python tests/car_uart/run_tests.py
    python tests/car_uart/run_tests.py --trace
    python tests/car_uart/run_tests.py --br67
    python tests/car_uart/run_tests.py --cc C:/path/to/gcc.exe
"""

import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


TESTS = Path(__file__).resolve().parent
SDK = TESTS.parents[1]
CAR = SDK / "apps/soundbox/car"


def check_trace(lines):
    """车机命令在同一任务串行处理，每条开始之后必须先看到同命令的结束。"""
    active = None
    completed = 0
    for line in lines:
        if line.startswith("[CAR][BEGIN]"):
            cmd = re.search(r"cmd=0x([0-9A-F]{2})", line)
            if active or not cmd or cmd[1] in ("0B", "C1", "B1"):
                raise SystemExit(f"命令跟踪入口异常，上一条为 {active}，当前为 {line}")
            active = cmd[1]
        elif line.startswith("[CAR][END]"):
            if not active or f"cmd=0x{active} " not in line:
                raise SystemExit(f"命令跟踪结束不匹配，期望 {active}，当前为 {line}")
            active = None
            completed += 1
    if active or not completed:
        raise SystemExit("命令跟踪缺少完整的开始和结束记录。")
    print(f"PASS: {completed} 条命令的开始和结束逐条匹配")


def run_host(folder, cc, show_trace):
    """使用本机 GCC 编译产品源码。只替换硬件层，运行时的断言必须保留。"""
    compiler = shutil.which(cc or "gcc")
    if not compiler and not cc:
        # 本项目开发机的 GUI Guider 附带 MinGW。其他机器可通过 --cc 指定。
        compiler = shutil.which("C:/NXP/GUIGuider-2.0.1/resources/assets/mingw64/bin/gcc.exe")
    if not compiler:
        raise SystemExit("找不到本机 GCC，请用 --cc 指定可执行文件路径。")

    env = os.environ.copy()
    env["PATH"] = str(Path(compiler).parent) + os.pathsep + env["PATH"]
    output = folder / ("test_car.exe" if os.name == "nt" else "test_car")
    sources = [CAR / f for f in ("car_frame.c", "car_app.c", "car_cmd.c", "car_board.c")]
    # 第一组保留第一阶段尚未开放 08/02 时的回归用例。第二组走量产帧入口，
    # 使用真实的状态机及 SDP/EIR 字节表，模拟底层蓝牙回调、VM、时钟和 UART。
    # 第三组单独验证 SPP 适配层，使用 SDK 头文件替身检查实际传给库的参数。
    groups = [
        ("UART", ["-DCARPLAY_HOST_TEST", "-DTCFG_CARPLAY_ENABLE=0", *sources,
                  TESTS / "test_frame.c", TESTS / "test_cmd.c"]),
        ("CarPlay/Android Auto/CarLife/HiCar", ["-DCARPLAY_HOST_TEST", *sources, CAR / "carplay.c", CAR / "carplay_sdp.c",
                     "-I", TESTS, CAR / "car_ble.c", CAR / "car_media.c",
                     TESTS / "test_carplay.c"]),
        ("Board", ["-DCARPLAY_HOST_TEST", TESTS / "test_board.c"]),
        ("Media", ["-DCARPLAY_HOST_TEST", "-I", TESTS, CAR / "car_media.c", TESTS / "test_media.c"]),
        ("SPP", ["-DCARPLAY_HOST_TEST", "-I", TESTS / "spp_stub", CAR / "carplay_spp.c",
                 CAR / "carplay_sdp.c", TESTS / "test_spp.c"]),
    ]
    # 两种优化级别都运行，避免只在调试构建中通过。-Werror 使新警告直接报错。
    for opt in ("-O0", "-O2"):
        for label, extra in groups:
            print(f"PC {label} {opt}", flush=True)
            subprocess.run(
                [compiler, "-std=c99", "-Wall", "-Wextra", "-Werror", opt,
                 *extra, "-I", CAR, "-o", output],
                cwd=folder, env=env, check=True,
            )
            # 平时只显示验收结果和原有诊断。指定 --trace 或测试失败时保留完整输出。
            result = subprocess.run([output], cwd=folder, env=env, stdout=subprocess.PIPE, timeout=30)
            lines = result.stdout.decode("utf-8", errors="replace").splitlines()
            for line in lines:
                if show_trace or result.returncode or not line.startswith("[CAR]["):
                    print(line)
            result.check_returncode()
            # 仅 UART 与四种投屏联测经过真实车机命令入口。
            if label not in ("SPP", "Board", "Media") and (show_trace or any(line.startswith("[CAR][") for line in lines)):
                check_trace(lines)


def check_linked_carplay(compiler_bin, elf):
    """验收最终 ELF 中的回调与 SDP 登记，避免只编译文件但没有真正接入协议栈。"""
    raw = subprocess.check_output([compiler_bin / "llvm-nm.exe", elf])
    # 精确匹配符号，排除同名日志、未定义符号及库中仍为弱定义的占位函数。
    # 本项目用 LTO，强实现可能变成本地代码符号 t。
    symbols = {}
    for line in raw.decode("utf-8", errors="replace").splitlines():
        match = re.fullmatch(r"([0-9a-fA-F]+)\s+([TtRrDd])\s+(\S+)", line)
        if match:
            symbols[match[3]] = int(match[1], 16)
    required = ("car_bt_stack_msg", "car_bt_hci_msg", "car_uart_task", "cp_post",
                "cp_sdp_filter", "cp_sdp_record", "cp_sdp_record_item", "a2dp_sdp_record_item",
                "android_auto_uuid", "carlife_uuid", "hicar_fe35_uuid", "hicar_fe36_uuid",
                "cp_sdp_record_b", "cp_sdp_record_item_b", "pbap_sdp_record_item", "map_sdp_record_item",
                "car_media_music", "write_hid", "pairing_event", "le_event", "read_gap", "gap_db",
                "sdp_record_item_begin", "sdp_record_item_end", "add_data_2_eir",
                "user_sdp_uuid_connect_result", "spp_receive", "spp_state", "spp_wakeup")
    for name in required:
        if name not in symbols:
            raise SystemExit(f"最终 ELF 缺少有效实现或登记项 {name}")

    # 只读统计当前板下载模板拼接的常驻段，避免把含调试信息的 ELF 文件大小
    # 当成 Flash 占用。压缩段、资源和保留区还需在最终生成烧录包时核对。
    sections = subprocess.check_output([compiler_bin / "llvm-objdump.exe", "-h", elf], text=True)
    sizes = {name: int(n, 16) for name, n in re.findall(r"^\s*\d+\s+(\.\S+)\s+([\da-fA-F]+)", sections, re.M)}
    fixed = sum(sizes.get(name, 0) for name in (".text", ".data", ".data_code",
                                               ".ps_ram_data_code", ".icache0_ram_data_code"))
    print(f"BR67 常驻段合计 {fixed} 字节，未计压缩包、资源与保留区。")

    # 目标为 32 位。每条记录占位指针、句柄、SDP 指针各 4 字节，必须按条目对齐。
    # HiCar 双通道必须具有两个独立登记项，CarLife 则依赖 A2DP 建链事件。
    # 五个条目均应保留在最终 ELF 中，且不能别名到同一位置。
    begin, end = symbols["sdp_record_item_begin"], symbols["sdp_record_item_end"]
    records = ("cp_sdp_record_item", "cp_sdp_record_item_b", "a2dp_sdp_record_item",
               "pbap_sdp_record_item", "map_sdp_record_item")
    if len({symbols[name] for name in records}) != len(records):
        raise SystemExit("电话簿、时间、音频或投屏的 SDP 登记项地址重复。")
    for name in records:
        item = symbols[name]
        if not (begin <= item and item + 12 <= end and (item - begin) % 12 == 0):
            raise SystemExit(f"{name} 未落在协议栈遍历的 SDP 记录段内。")
    # BR67 的只读记录位于 Flash 代码段。新版必须保留一份可写的 SDP 模板，
    # 否则主控切换模式时无法在原句柄中替换两处 UUID。
    if not re.search(rb"^[0-9a-fA-F]+\s+[Dd]\s+cp_sdp_record\r?$", raw, re.M):
        raise SystemExit("投屏 SDP 记录未链接到可写数据段。")
    print(f"PASS: CarPlay/AA/CarLife/HiCar UUIDs, writable SDP A, A2DP and SPP A/B items in [{begin:#x}, {end:#x})")


def read_object_ir(work, compiler_bin, source):
    """读取本次 BR67 构建的 LTO 目标文件，避免只验证某个头文件的原始值。"""
    obj = work / "objs" / (source + ".o")
    return subprocess.check_output(
        [compiler_bin / "clang.exe", "-target", "pi32v2", "-mcpu=r3v2",
         "-S", "-emit-llvm", "-x", "ir", obj, "-o", "-"]
    ).decode("utf-8", errors="replace")


def check_car_clock(work, compiler_bin):
    """自制板使用 XOSCI 单脚 24 MHz 晶振，检查启动、系统 PLL 和蓝牙三处选择。"""
    config = (work / "cpu/br67/tools/isd_config.ini").read_text(encoding="utf-8")
    if not re.search(r"^\s*XOSC_PIN_MODE\s*=\s*1\s*;", config, re.M):
        raise SystemExit("启动配置缺少 XOSC_PIN_MODE=1，请核对 JLStudio 的外部单脚晶振设置。")
    # 片内时钟版本也定义了 24000000。必须同时核对 PLL 选择值、驱动及
    # 蓝牙控制器最终编译的常量。低功耗用的独立 LRC 不属于这项检查。
    setup = read_object_ir(work, compiler_bin, "cpu/br67/setup.c")
    driver = read_object_ir(work, compiler_bin, "apps/soundbox/log_config/lib_driver_config.c")
    bt = read_object_ir(work, compiler_bin, "apps/soundbox/log_config/lib_btctrler_config.c")
    for ir, symbol, value in ((setup, "efuse_Frequency_offset_tracking", 0),
                              (driver, "user_xosc_pin_mode", 1),
                              (driver, "clock_sys_src_use_lrc_hw", 0),
                              (bt, "const_bt_lc80_mode", 0)):
        if not re.search(rf"^@{symbol} = .*?(?:global|constant) i(?:8|32) {value}\b", ir, re.M):
            raise SystemExit(f"外部晶振配置不符，预期 {symbol}={value}")
    if not re.search(r"@clk_early_init\(i8 zeroext 1, i32 24000000,", setup):
        raise SystemExit("系统启动代码没有使用 24 MHz 外部晶振参数。")
    print("PASS: BR67 XOSCI 24 MHz, XOSC_PIN_MODE=1, SYSPLL/BTPLL OSC, LC80=0")


def check_ble_config(work, compiler_bin):
    """只检查编译进目标文件的值，防止界面配置覆盖车机所需的广播角色。"""
    for source, flags in (
        ("apps/common/config/bt_profile_config.c", {"config_stack_modules": 5}),
        ("apps/soundbox/log_config/lib_btctrler_config.c", {"config_btctler_le_roles": 6, "config_btctler_modules": 3}),
        ("apps/soundbox/log_config/lib_btstack_config.c",
         {"config_le_hci_connection_num": 1, "config_le_gatt_server_num": 1, "config_le_sm_support_enable": 1}),
    ):
        ir = read_object_ir(work, compiler_bin, source)
        for symbol, value in flags.items():
            if not re.search(rf"^@{symbol} = .*?(?:global|constant) i32 {value}\b", ir, re.M):
                raise SystemExit(f"BLE 配置不符，预期 {symbol}={value}")
    print("PASS: BR67 CLASSIC + LE, ADV_IND, one LE connection, SMP and GATT server")


def check_debug_uart(work, compiler_bin):
    """分别检查 UBOOT 的下载配置和实际参与链接的 UART0 初始化参数。"""
    config = (work / "cpu/br67/tools/isd_config.ini").read_text(encoding="utf-8")
    for key, expected in (("UTTX", "USBDP"), ("UTBD", "1000000")):
        if not re.search(rf"^\s*{key}\s*=\s*{expected}\s*;", config, re.M):
            raise SystemExit(f"UBOOT 日志配置不符，应为 {key}={expected}")

    # BR67 使用 -flto，目标文件保留了传入 uart_init 的常量结构体。
    # 直接核对编译后的值，能发现 sdk_config.h 被后续头文件覆盖的问题。
    # gpio.h 与 gpio_hw.h 中 GPIOUSB_INDEX=14，每组 16 脚，DP 为第 0 脚。
    ir = read_object_ir(work, compiler_bin, "apps/common/debug/debug_uart_config.c")
    settings = re.search(r"@debug_uart_init\.debug_uart_config\s*=.*?%struct\.uart_config"
                         r"\s*\{\s*i32 (\d+), i16 (-?\d+), i16 (-?\d+),", ir)
    if not settings or not re.search(r"@uart_init\(i32 0,.*@debug_uart_init\.debug_uart_config", ir):
        raise SystemExit("未找到 UART0 的初始化参数，请检查调试开关或当前工具链输出。")
    baud, tx, rx = map(int, settings.groups())
    if (baud, tx, rx) != (1000000, 14 * 16, -1):
        raise SystemExit(f"UART0 实际配置不符，波特率 {baud}，TX {tx}，RX {rx}")
    print(f"PASS: UBOOT USBDP and UART0 DP (TX={tx}, RX={rx}), {baud} baud")


def run_br67(folder):
    """在独立副本调用原工程 Makefile，验证车机文件清单、真实链接及启动日志引脚。"""
    utils = SDK / "tools/utils"
    compiler_bin = Path("C:/JL/pi32/bin")
    if os.name != "nt" or not (compiler_bin / "clang.exe").is_file():
        raise SystemExit("--br67 需要 Windows 和工程 Makefile 指定的 C:/JL/pi32 工具链。")

    # 只放编译输入。排除旧产物以及下载、擦除和烧录程序，避免触碰设备或原工程。
    work = folder / "sdk"
    ignore = shutil.ignore_patterns(".git", "*.elf*", "*.bc", "*.fw", "*.ufw", "*.o",
                                    "*.lst", "*.map", "*.exe", "*.dll", "*.bat", "*.bin")
    for directory in ("apps", "audio", "interface", "build", "cpu"):
        shutil.copytree(SDK / directory, work / directory, ignore=ignore)
    shutil.copyfile(SDK / "Makefile", work / "Makefile")
    (work / "tools/utils").mkdir(parents=True)
    for filename in ("fixbat.exe", "true.exe"):
        shutil.copyfile(utils / filename, work / "tools/utils" / filename)

    # 正常 make 在链接后会执行 download.bat。隔离构建只保留生成配置和链接，
    # 用无操作命令替代后处理，同时把下载脚本模板替换为空模板作为第二道保护。
    tools = work / "cpu/br67/tools"
    (tools / "download.c").write_text("@echo off\n", encoding="ascii")
    env = os.environ.copy()
    env["PATH"] = os.pathsep.join((str(utils), str(compiler_bin), env["PATH"]))
    print("BR67 正在临时目录全量编译和链接，不下载固件……", flush=True)
    result = subprocess.run(
        [utils / "make.exe", "RUN_POST_SCRIPT=tools/utils/true.exe"],
        env=env, cwd=work, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
    )
    log = result.stdout.decode("utf-8", errors="replace")
    if result.returncode or "warning:" in log:
        print(log)
        raise SystemExit("BR67 编译或链接出现错误或警告。")

    # 既检查目标代码，也检查链接后的消息注册。仅有源文件存在不能证明已经接入固件。
    objects = (tools / "sdk.elf.objs.txt").read_text(encoding="utf-8")
    for source in CAR.glob("*.c"):
        if f"/car/{source.name}.o" not in objects:
            raise SystemExit(f"链接输入中缺少 {source.name}")
    check_linked_carplay(compiler_bin, tools / "sdk.elf")
    check_ble_config(work, compiler_bin)
    check_debug_uart(work, compiler_bin)
    check_car_clock(work, compiler_bin)
    print(f"PASS: BR67, {len(objects.split())} objects, no download")


def main():
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("--cc", help="PC 端 GCC 的路径")
    options.add_argument("--trace", action="store_true", help="显示 PC 模拟的车机命令跟踪")
    options.add_argument("--br67", action="store_true", help="同时检查 BR67 全量构建")
    args = options.parse_args()
    # 任何测试失败均返回非零退出码。退出时清理本次临时文件，保留用户的原构建产物。
    with tempfile.TemporaryDirectory(prefix="ac2006_car_") as temp:
        run_host(Path(temp), args.cc, args.trace)
        if args.br67:
            run_br67(Path(temp))


if __name__ == "__main__":
    main()
