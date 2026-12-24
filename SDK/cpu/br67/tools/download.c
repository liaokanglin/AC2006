// *INDENT-OFF*
#include "app_config.h"

#ifdef __SHELL__

##!/bin/sh

${OBJDUMP} -D -address-mask=0xfffffff -print-imm-hex -print-dbg -mcpu=r3 $1.elf > $1.lst
${OBJCOPY} -O binary -j .text $1.elf text.bin
${OBJCOPY} -O binary -j .data  $1.elf data.bin
${OBJCOPY} -O binary -j .data_code $1.elf data_code.bin
${OBJCOPY} -O binary -j .data_code_z $1.elf data_code_z.bin
${OBJCOPY} -O binary -j .overlay_aec $1.elf aec.bin
${OBJCOPY} -O binary -j .overlay_aac $1.elf aac.bin
${OBJCOPY} -O binary -j .ps_ram_data_code $1.elf ps_ram_data_code.bin
/* ${OBJCOPY} -O binary -j .dcache_ram_data $1.elf d_ram_data.bin */
${OBJCOPY} -O binary -j .icache0_ram_data_code $1.elf i0_ram_data_code.bin
#if (CPU_CORE_NUM > 1)
${OBJCOPY} -O binary -j .icache1_ram_data_code $1.elf i1_ram_data_code.bin
#endif

#ifdef CONFIG_LZMA_COMPRESS_ENABLE
compress_tool=./lzma_enc
#else
compress_tool=lz4_packet
#endif

$compress_tool -dict text.bin -input data_code_z.bin 0 aec.bin 0 aac.bin 0 -o compress.bin

${OBJDUMP} -section-headers -address-mask=0xfffffff $1.elf > segment_list.txt
${OBJSIZEDUMP} -lite -skip-zero -enable-dbg-info $1.elf | sort -k 1 >  symbol_tbl.txt

/opt/utils/report_segment_usage --sdk_path ${ROOT} --tbl_file symbol_tbl.txt --seg_file segment_list.txt  --map_file $1.map --module_depth "{\"apps\":1,\"lib\":2,\"[lib]\":2}"

#if (CPU_CORE_NUM > 1)
cat text.bin data.bin data_code.bin compress.bin ps_ram_data_code.bin d_ram_data.bin i0_ram_data_code.bin i1_ram_data_code.bin > app.bin
#else
cat text.bin data.bin data_code.bin compress.bin ps_ram_data_code.bin /* d_ram_data.bin */ i0_ram_data_code.bin > app.bin
#endif
cat segment_list.txt


/opt/utils/strip-ini -i isd_config.ini -o isd_config.ini

files="app.bin br67loader.* uboot* isd_config.ini ota*.bin flash_params_v3.bin"
/* files="app.bin uboot* ota*.bin" */


host-client -project ${NICKNAME}$2 -f ${files} $1.elf

#else

@echo off
Setlocal enabledelayedexpansion
@echo ********************************************************************************
@echo           SDK BR67
@echo ********************************************************************************
@echo %date%


cd /d %~dp0

#if TCFG_TONE_EN_ENABLE
set TONE_EN_ENABLE=1
#else
set TONE_EN_ENABLE=0
#endif

#if TCFG_TONE_ZH_ENABLE
set TONE_ZH_ENABLE=1
#else
set TONE_ZH_ENABLE=0
#endif

#if (TCFG_UI_ENABLE &&(TCFG_LCD_OLED_ENABLE||TCFG_SPI_LCD_ENABLE))
set LCD_SOURCE_ENABLE=1
#else
set LCD_SOURCE_ENABLE=0
#endif



if not %KEY_FILE_PATH%A==A set KEY_FILE=-key %KEY_FILE_PATH%

if %PROJ_DOWNLOAD_PATH%A==A set PROJ_DOWNLOAD_PATH=..\..\..\..\..\output
copy %PROJ_DOWNLOAD_PATH%\*.bin .
if exist %PROJ_DOWNLOAD_PATH%\tone_en.cfg copy %PROJ_DOWNLOAD_PATH%\tone_en.cfg .
if exist %PROJ_DOWNLOAD_PATH%\tone_zh.cfg copy %PROJ_DOWNLOAD_PATH%\tone_zh.cfg .

set TONE_FILES=
if %TONE_EN_ENABLE%A==1A set TONE_FILES=-tone tone_en.cfg
if %TONE_ZH_ENABLE%A==1A (
    if "!TONE_FILES!"=="" ( set TONE_FILES=-tone tone_zh.cfg ) else ( set TONE_FILES=!TONE_FILES! tone_zh.cfg )
)

if %LCD_SOURCE_ENABLE%A==1A (
    set LCD_SOURCE_FILES=%LCD_SOURCE_FILES% font JL
)

if %FORMAT_VM_ENABLE%A==1A set FORMAT=-format vm
if %FORMAT_ALL_ENABLE%A==1A set FORMAT=-format all


set OBJDUMP=C:\JL\pi32\bin\llvm-objdump.exe
set OBJCOPY=C:\JL\pi32\bin\llvm-objcopy.exe
set ELFFILE=sdk.elf
#ifdef CONFIG_LZMA_COMPRESS_ENABLE
set compress_tool=.\lzma_enc.exe
#else
set compress_tool=.\lz4_packet.exe
#endif

REM %OBJDUMP% -D -address-mask=0x7ffffff -print-imm-hex -mcpu=r3 -print-dbg sdk.elf > sdk.lst
%OBJCOPY% -O binary -j .text %ELFFILE% text.bin
%OBJCOPY% -O binary -j .data %ELFFILE% data.bin
%OBJCOPY% -O binary -j .data_code %ELFFILE% data_code.bin
%OBJCOPY% -O binary -j .data_code_z %ELFFILE% data_code_z.bin
%OBJCOPY% -O binary -j .overlay_aec %ELFFILE% aec.bin
%OBJCOPY% -O binary -j .overlay_aac %ELFFILE% aac.bin
%OBJCOPY% -O binary -j .ps_ram_data_code %ELFFILE% ps_ram_data_code.bin
/* %OBJCOPY% -O binary -j .dcache_ram_data %ELFFILE%  d_ram_data.bin */
%OBJCOPY% -O binary -j .icache0_ram_data_code %ELFFILE%  i0_ram_data_code.bin
#if (CPU_CORE_NUM > 1)
%OBJCOPY% -O binary -j .icache1_ram_data_code %ELFFILE%  i1_ram_data_code.bin
#endif


%compress_tool% -dict text.bin -input data_code_z.bin 0 aec.bin 0 aac.bin 0 -o compress.bin

%OBJDUMP% -section-headers -address-mask=0x7ffffff %ELFFILE%
REM %OBJDUMP% -t %ELFFILE% >  symbol_tbl.txt

#if (CPU_CORE_NUM > 1)
copy /b text.bin + data.bin + data_code.bin + compress.bin + ps_ram_data_code.bin + d_ram_data.bin + i0_ram_data_code.bin + i1_ram_data_code.bin app.bin
del text.bin data.bin data_code.bin data_code_z.bin compress.bin ps_ram_data_code.bin d_ram_data.bin i0_ram_data_code.bin i1_ram_data_code.bin
#else
copy /b text.bin + data.bin + data_code.bin + compress.bin + ps_ram_data_code.bin /* + d_ram_data.bin */ + i0_ram_data_code.bin app.bin
del text.bin data.bin data_code.bin data_code_z.bin compress.bin ps_ram_data_code.bin /* d_ram_data.bin */ i0_ram_data_code.bin
#endif




isd_download.exe -tonorflash -dev br67 -div8 -wait 300 -uboot uboot.boot -app app.bin %TONE_FILES% -res cfg_tool.bin stream.bin %LCD_SOURCE_FILES% %KEY_FILE% %FORMAT% -output-fw jl_isd.fw -output-ufw update.ufw -flash-params flash_params_v3.bin -format all
::-uboot_compress
::-format all


@rem 删除临时文件-format all
if exist *.mp3 del *.mp3
if exist *.PIX del *.PIX
if exist *.TAB del *.TAB
if exist *.res del *.res
if exist *.sty del *.sty

copy update.ufw %PROJ_DOWNLOAD_PATH%
copy jl_isd.bin %PROJ_DOWNLOAD_PATH%
copy jl_isd.fw %PROJ_DOWNLOAD_PATH%



del text.bin ps_ram_data_code.bin aac.bin aec.bin data_code.bin data.bin text.bin
@REM 生成配置文件升级文件
::ufw_maker.exe -chip AC800X %ADD_KEY% -output config.ufw -res bt_cfg.cfg

::IF EXIST jl_693x.bin del jl_693x.bin


@rem 常用命令说明
@rem -format vm        //擦除VM 区域
@rem -format cfg       //擦除BT CFG 区域
@rem -format 0x3f0-2   //表示从第 0x3f0 个 sector 开始连续擦除 2 个 sector(第一个参数为16进制或10进制都可，第二个参数必须是10进制)

ping /n 2 127.1>null
IF EXIST null del null

#endif

