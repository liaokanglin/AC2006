"""AC2006C 车机串口离线验收。默认只在 PC 运行 C 测试，--br67 另做一次隔离构建。

使用 Python 3.9 及以上版本。既不打开串口，也不运行下载脚本。
示例
    python tests/car_uart/run_tests.py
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


def run_host(folder, cc):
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
    sources = [CAR / f for f in ("car_frame.c", "car_app.c", "car_cmd.c")]
    # 第一组保留第一阶段尚未开放 08/02 时的回归用例。第二组走量产帧入口，
    # 使用真实的状态机及 SDP/EIR 字节表，模拟底层蓝牙回调、VM、时钟和 UART。
    # 第三组单独验证 SPP 适配层，使用 SDK 头文件替身检查实际传给库的参数。
    groups = [
        ("UART", ["-DTCFG_CARPLAY_ENABLE=0", *sources, TESTS / "test_frame.c", TESTS / "test_cmd.c"]),
        ("CarPlay", ["-DCARPLAY_HOST_TEST", *sources, CAR / "carplay.c", CAR / "carplay_sdp.c",
                     TESTS / "test_carplay.c"]),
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
            subprocess.run([output], cwd=folder, env=env, check=True, timeout=30)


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
                "cp_sdp_filter", "cp_sdp_record", "cp_sdp_record_item",
                "sdp_record_item_begin", "sdp_record_item_end", "add_data_2_eir",
                "user_sdp_uuid_connect_result", "spp_receive", "spp_state", "spp_wakeup")
    for name in required:
        if name not in symbols:
            raise SystemExit(f"最终 ELF 缺少有效实现或登记项 {name}")

    # 目标为 32 位。每条记录占位指针、句柄、SDP 指针各 4 字节，必须按条目对齐。
    begin, item, end = (symbols[name] for name in
                        ("sdp_record_item_begin", "cp_sdp_record_item", "sdp_record_item_end"))
    if not (begin <= item and item + 12 <= end and (item - begin) % 12 == 0):
        raise SystemExit("苹果服务登记项未落在协议栈遍历的 SDP 记录段内。")
    print(f"PASS: CarPlay callbacks, SDP item {item:#x} in [{begin:#x}, {end:#x})")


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
    config = (tools / "isd_config.ini").read_text(encoding="utf-8")
    if not re.search(r"^\s*UTTX\s*=\s*PB03\s*;", config, re.M):
        raise SystemExit("检查 UTTX，当前车机板要求启动日志使用 PB03。")
    print(f"PASS: BR67, {len(objects.split())} objects, UTTX=PB03, no download")


def main():
    options = argparse.ArgumentParser(description=__doc__)
    options.add_argument("--cc", help="PC 端 GCC 的路径")
    options.add_argument("--br67", action="store_true", help="同时检查 BR67 全量构建")
    args = options.parse_args()
    # 任何测试失败均返回非零退出码。退出时清理本次临时文件，保留用户的原构建产物。
    with tempfile.TemporaryDirectory(prefix="ac2006_car_") as temp:
        run_host(Path(temp), args.cc)
        if args.br67:
            run_br67(Path(temp))


if __name__ == "__main__":
    main()
