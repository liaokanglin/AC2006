/**
* 注意点：
* 0.此文件变化，在工具端会自动同步修改到工具配置中
* 1.功能块通过【---------xxx------】和 【#endif // xxx 】，是工具识别的关键位置，请勿随意改动
* 2.目前工具暂不支持非文件已有的C语言语法，此文件应使用文件内已有的语法增加业务所需的代码，避免产生不必要的bug
* 3.修改该文件出现工具同步异常或者导出异常时，请先检查文件内语法是否正常
* 4.【4.12.0】后创建的项目，导出时会使用覆盖式导出，旧项目继续使用增量导出
* 5.覆盖式导出方式，sdk_config.h 文件末尾的增加用户自定义块，导出时会保留该块内容，用户可在此块内增加自定义代码
**/

#ifndef SDK_CONFIG_H
#define SDK_CONFIG_H

#include "jlstream_node_cfg.h"

// ------------JLStudio Auto generate------------
#define PROJECT_CONFIG_NAME                       ""               // 默认配置为空，非默认配置为配置名称
// ------------JLStudio Auto generate------------

// ------------板级配置------------
#define TCFG_DEBUG_UART_ENABLE                    1                // 调试串口
#if TCFG_DEBUG_UART_ENABLE
#define TCFG_DEBUG_UART_TX_PIN                    IO_PORT_DP       // 输出IO
#define TCFG_DEBUG_UART_BAUDRATE                  1000000          // 波特率
#define TCFG_EXCEPTION_LOG_ENABLE                 2                // 打印控制
#define TCFG_EXCEPTION_RESET_ENABLE               1                // 异常自动复位
#define CONFIG_UBOOT_DEBUG_PIN                    USBDP            // UBOOT打印
#endif // TCFG_DEBUG_UART_ENABLE

#define TCFG_CFG_TOOL_ENABLE                      0                // FW编辑、在线调音
#if TCFG_CFG_TOOL_ENABLE
#define TCFG_ONLINE_TX_PORT                       IO_PORT_DP       // 串口引脚TX
#define TCFG_ONLINE_RX_PORT                       IO_PORT_DM       // 串口引脚RX
#define TCFG_COMM_TYPE                            TCFG_USB_COMM    // 通信方式
#define TCFG_TUNING_WITH_DUAL_DEVICE_ENBALE       0                // 双设备调音
#endif // TCFG_CFG_TOOL_ENABLE

#define CONFIG_SPI_DATA_WIDTH                     2                // flash通信
#define CONFIG_SPI_MODE                           0                // flash模式
#define CONFIG_FLASH_SIZE                         524288           // flash容量
#define TCFG_VM_SIZE                              32               // VM大小（K）

#define TCFG_NORFLASH_DEV_ENABLE                  0                // 外置flash配置
#if TCFG_NORFLASH_DEV_ENABLE
#define TCFG_FLASH_DEV_FLASH_READ_WIDTH           0                // flash线宽
#define TCFG_FLASH_DEV_SPI_HW_NUM                 1                // 支持flash的硬件SPI
#define TCFG_FLASH_DEV_SPI_CS_PORT                NO_CONFIG_PORT   // CS片选IO
#endif // TCFG_NORFLASH_DEV_ENABLE

#define TCFG_PWMLED_ENABLE                        0                // LED配置
#if TCFG_PWMLED_ENABLE
#define TCFG_LED_LAYOUT                           ONE_IO_TWO_LED   // 连接选择
#define TCFG_LED_COM_POLE_GPIO                    NO_CONFIG_PORT   // COM_POLE_IO
#define TCFG_LED_RED_ENABLE                       1                // 红灯(Red)
#define TCFG_LED_RED_GPIO                         IO_PORTB_00      // IO
#define TCFG_LED_RED_LOGIC                        BRIGHT_BY_HIGH   // 下拉选择
#define TCFG_LED_BLUE_ENABLE                      1                // 蓝灯(Blue)
#define TCFG_LED_BLUE_GPIO                        IO_PORTB_00      // IO
#define TCFG_LED_BLUE_LOGIC                       BRIGHT_BY_LOW    // 下拉选择
#endif // TCFG_PWMLED_ENABLE

#define TCFG_SDPG_ALWAYS_ENABLE                   0                // SDPG一直打开
#define TCFG_SDPG_TIEUP_PORT                      IO_PORTB_04      // SDPG合绑口
#define TCFG_KEEP_CARD_AT_ACTIVE_STATUS           0                // 保持卡活跃状态
#define TCFG_SD0_ENABLE                           0                // SD0使能
#define TCFG_SD0_DAT_MODE                         1                // 线数设置
#define TCFG_SD0_DET_MODE                         SD_CMD_DECT      // 检测方式
#define TCFG_SD0_CLK                              12000000         // SD时钟频率
#define TCFG_SD0_DET_IO                           NO_CONFIG_PORT   // 检测IO
#define TCFG_SD0_DET_IO_LEVEL                     0                // IO检测方式
#define TCFG_SD0_DET_LESS_AD                      1000             // AD检测的阈值
#define TCFG_SD0_POWER_SEL                        SD_PWR_SDPG      // SD卡电源
#define TCFG_SD0_PORT_CMD                         IO_PORTB_02      // SD_PORT_CMD
#define TCFG_SD0_PORT_CLK                         IO_PORTB_03      // SD_PORT_CLK
#define TCFG_SD0_PORT_DA0                         IO_PORTB_00      // SD_PORT_DATA0
#define TCFG_SD0_PORT_DA1                         NO_CONFIG_PORT   // SD_PORT_DATA1
#define TCFG_SD0_PORT_DA2                         NO_CONFIG_PORT   // SD_PORT_DATA2
#define TCFG_SD0_PORT_DA3                         NO_CONFIG_PORT   // SD_PORT_DATA3
#define TCFG_SD1_ENABLE                           0                // SD1使能
#define TCFG_SD1_DAT_MODE                         1                // 线数设置
#define TCFG_SD1_DET_MODE                         SD_CMD_DECT      // 检测方式
#define TCFG_SD1_CLK                              12000000         // SD时钟频率
#define TCFG_SD1_DET_IO                           NO_CONFIG_PORT   // 检测IO
#define TCFG_SD1_DET_IO_LEVEL                     0                // IO检测方式
#define TCFG_SD1_DET_LESS_AD                      1000             // AD检测的阈值
#define TCFG_SD1_POWER_SEL                        SD_PWR_SDPG      // SD卡电源
#define TCFG_SD1_PORT_CMD                         NO_CONFIG_PORT   // SD_PORT_CMD
#define TCFG_SD1_PORT_CLK                         NO_CONFIG_PORT   // SD_PORT_CLK
#define TCFG_SD1_PORT_DA0                         NO_CONFIG_PORT   // SD_PORT_DATA0
#define TCFG_SD1_PORT_DA1                         NO_CONFIG_PORT   // SD_PORT_DATA1
#define TCFG_SD1_PORT_DA2                         NO_CONFIG_PORT   // SD_PORT_DATA2
#define TCFG_SD1_PORT_DA3                         NO_CONFIG_PORT   // SD_PORT_DATA3
#define FUSB_MODE                                 1                // USB工作模式
#define TCFG_USB_HOST_ENABLE                      1                // USB主机总开关
#define USB_H_MALLOC_ENABLE                       1                // 主机使用malloc
#define TCFG_USB_HOST_MOUNT_RESET                 40               // usb reset时间
#define TCFG_USB_HOST_MOUNT_TIMEOUT               50               // 握手超时时间
#define TCFG_USB_HOST_MOUNT_RETRY                 3                // 枚举失败重试次数
#define TCFG_UDISK_ENABLE                         1                // U盘使能
#define TCFG_USB_SLAVE_ENABLE                     1                // USB从机总开关
#define USB_MALLOC_ENABLE                         1                // 从机使用malloc
#define TCFG_USB_VID                              0x3654           // USB_VID
#define TCFG_USB_PID                              0x1234           // USB_PID
#define TCFG_USB_ISERIALNUMBER                    0                // 序列号使能
#define TCFG_USB_MANUFACTURER_DESC                "Jieli Technology Co.,LTD" // 厂商描述符
#define TCFG_USB_PRODUCT_DESC                     "USB Audio"      // 产品描述符
#define TCFG_USB_SPEAKER_DESC                     "Jieli usb audio" // 声卡名字
#define TCFG_USB_SLAVE_MSD_ENABLE                 1                // 读卡器使能
#define TCFG_USB_SLAVE_HID_ENABLE                 1                // HID使能
#define MSD_BLOCK_NUM                             1                // MSD缓存块数
#define USB_MSD_BULK_DEV_USB_ASYNC                1                // MSD读写方式
#define USB_AUDIO_VERSION                         USB_AUDIO_VERSION_1_0 // UAC协议版本
#define TCFG_USB_APPLE_DOCK_EN                    0                // 苹果IAP使能
#define TCFG_USB_SLAVE_AUDIO_SPK_ENABLE           1                // USB扬声器使能
#define SPK_AUDIO_RATE_NUM                        1                // SPK采样率列表
#define SPK_AUDIO_RES                             16               // SPK位宽1
#define SPK_AUDIO_RES_2                           0                // SPK位宽2
#define TCFG_USB_SLAVE_AUDIO_MIC_ENABLE           1                // USB麦克风使能
#define MIC_AUDIO_RATE_NUM                        1                // MIC采样率列表
#define MIC_AUDIO_RES                             16               // MIC位宽1
#define MIC_AUDIO_RES_2                           0                // MIC位宽2
#define TCFG_SW_I2C0_CLK_PORT                     NO_CONFIG_PORT   // 软件iic CLK脚
#define TCFG_SW_I2C0_DAT_PORT                     NO_CONFIG_PORT   // 软件iic DATA脚
#define TCFG_SW_I2C0_DELAY_CNT                    50               // iic 延时
#define TCFG_HW_I2C0_CLK_PORT                     NO_CONFIG_PORT   // 硬件iic CLK脚
#define TCFG_HW_I2C0_DAT_PORT                     NO_CONFIG_PORT   // 硬件iic DATA脚
#define TCFG_HW_I2C0_CLK                          100000           // 硬件iic波特率

#define TCFG_HW_SPI1_ENABLE                       0                // 硬件SPI1
#if TCFG_HW_SPI1_ENABLE
#define TCFG_HW_SPI1_PORT_CLK                     NO_CONFIG_PORT   // SPI1 CLK脚
#define TCFG_HW_SPI1_PORT_DO                      NO_CONFIG_PORT   // SPI1  DO脚
#define TCFG_HW_SPI1_PORT_DI                      NO_CONFIG_PORT   // SPI1  DI脚
#define TCFG_HW_SPI1_MODE                         SPI_MODE_BIDIR_1BIT // SPI1 模式
#define TCFG_HW_SPI1_ROLE                         SPI_ROLE_MASTER  // SPI1  ROLE
#define TCFG_HW_SPI1_BAUD                         24000000         // SPI1  时钟
#endif // TCFG_HW_SPI1_ENABLE

#define TCFG_HW_SPI2_ENABLE                       0                // 硬件SPI2
#if TCFG_HW_SPI2_ENABLE
#define TCFG_HW_SPI2_PORT_CLK                     NO_CONFIG_PORT   // SPI2 CLK脚
#define TCFG_HW_SPI2_PORT_DO                      NO_CONFIG_PORT   // SPI2  DO脚
#define TCFG_HW_SPI2_PORT_DI                      NO_CONFIG_PORT   // SPI2  DI脚
#define TCFG_HW_SPI2_MODE                         SPI_MODE_BIDIR_1BIT // SPI2 模式
#define TCFG_HW_SPI2_ROLE                         SPI_ROLE_MASTER  // SPI2  ROLE
#define TCFG_HW_SPI2_BAUD                         24000000         // SPI2  时钟
#endif // TCFG_HW_SPI2_ENABLE

#define TCFG_FM_INSIDE_ENABLE                     1                // 内置FM配置
#if TCFG_FM_INSIDE_ENABLE
#define TCFG_FM_INSIDE_AGC_ENABLE                 1                // 内置FM_AGC使能
#define TCFG_FM_INSIDE_AGC_LEVEL                  14               // 内置FM_AGC初值
#define TCFG_FM_INSIDE_STEREO_ENABLE              0                // 内置FM立体声使能
#define TCFG_FM_INSIDE_CLASS_D_AGC_TARGET_ENABLE  0                // D类功放AGC_TARGET值使能
#endif // TCFG_FM_INSIDE_ENABLE

#define TCFG_FM_OUTSIDE_ENABLE                    0                // 外置FM配置
#if TCFG_FM_OUTSIDE_ENABLE
#define TCFG_FM_RDA5807_ENABLE                    0                // FM_RDA5807
#define TCFG_FM_BK1080_ENABLE                     0                // FM_BK1080
#define TCFG_FM_QN8035_ENABLE                     0                // FM_QN8035
#endif // TCFG_FM_OUTSIDE_ENABLE

#define TCFG_LINEIN_DETECT_ENABLE                 1                // LINEIN检测配置
#if TCFG_LINEIN_DETECT_ENABLE
#define TCFG_LINEIN_DETECT_IO                     IO_PORTA_05      // 检测IO选择
#define TCFG_LINEIN_DETECT_PULL_UP_ENABLE         1                // 检测IO上拉使能
#define TCFG_LINEIN_DETECT_PULL_DOWN_ENABLE       0                // 检测IO下拉使能
#define TCFG_LINEIN_AD_DETECT_ENABLE              0                // 使能AD检测
#define TCFG_LINEIN_AD_DETECT_VALUE               0                // AD检测时阈值
#define TCFG_LINEIN_DETECT_COM_IO                 NO_CONFIG_PORT   // com_pole
#endif // TCFG_LINEIN_DETECT_ENABLE

#define TCFG_IO_CFG_AT_POWER_ON                   0                // 开机时IO配置

#define TCFG_IO_CFG_AT_POWER_OFF                  0                // 关机时IO配置

#define TCFG_CHARGESTORE_PORT                     IO_PORT_LDOIN    // 通信IO
#define CONFIG_UART_UPDATE_PIN                    PP00             // INI配置（工具自动生成）

#define TCFG_MULTI_CHIP_CONN_ENABLE               0                // 多芯片连接

#define TCFG_FREE_ICACHE0_WAY_NUM                 0                // icache0作为普通ram使用个数
// ------------板级配置------------

// ------------功能配置------------
#define TCFG_APP_BT_EN                            1                // 蓝牙模式
#define TCFG_APP_MUSIC_EN                         1                // 音乐模式
#define TCFG_APP_LINEIN_EN                        1                // LINEIN模式
#define TCFG_APP_FM_EN                            1                // FM模式
#define TCFG_APP_PC_EN                            0                // PC模式
#define TCFG_APP_IIS_EN                           0                // IIS模式
#define TCFG_APP_RECORD_EN                        0                // 录音模式
#define TCFG_APP_RTC_EN                           0                // RTC模式
#define TCFG_DEV_MANAGER_ALONE_DEVICE_LIMIT       0                // 使能开关
#define TCFG_MIC_EFFECT_ENABLE                    0                // 混响使能
#define TCFG_MIX_RECORD_ENABLE                    0                // 混合录音使能
#define TCFG_NOR_REC                              0                // 外置norflash录音
#define TCFG_NOR_REC_START_ADDR                   2*1024*1024      // 外置flash录音起始地址
#define TCFG_NOR_REC_SIZE                         2*1024*1024      // 外置flash录音区域大小
#define FLASH_INSIDE_REC_ENABLE                   0                // 内置flash录音
#define TCFG_INSIDE_FLASH_REC_LEN                 512*1024         // 内置flash录音区域大小
#define TCFG_RECORD_AUDIO_REPLAY_EN               0                // 录音循环回放

#define TCFG_PA_CONTROL_EN                        0                // 功放控制
#if TCFG_PA_CONTROL_EN
#define TCFG_PA_MUTE_IO                           NO_CONFIG_PORT   // mute脚
#define TCFG_D2AB_CONTROL_TYPE                    1                // AB/D类控制类型
#define TCFG_PA_D2AB_CONTROL_PORT                 NO_CONFIG_PORT   // AB/D类控制
#define TCFG_PWM_TO_AB_DELAY_TIME                 110              // PWM控制延时
#endif // TCFG_PA_CONTROL_EN

#define TCFG_APP_FM_EMITTER_EN                    0                // FM发射器功能
#if TCFG_APP_FM_EMITTER_EN
#define TCFG_FM_EMITTER_AUDIO_CHANNEL             1                // 发射声道数
#define TCFG_FM_EMITTER_IO                        IO_PORTB_04      // 发射IO选择
#define TCFG_FM_EMITTER_POWER_LEVEL               3                // 发射IO功率挡位选择
#define TCFG_FM_EMITTER_TX_MUL                    114              // 调制频偏系数
#define TCFG_FM_EMITTER_INSIDE_ENABLE             1                // 内置FM发射
#define TCFG_FM_EMITTER_AC3433_ENABLE             0                // 外置ac3433
#define TCFG_FM_EMITTER_QN8007_ENABLE             0                // 外置qn8007
#define TCFG_FM_EMITTER_QN8027_ENABLE             0                // 外置qn8027
#endif // TCFG_APP_FM_EMITTER_EN

#define TCFG_NOR_FS                               0                // NOR_RES
#define TCFG_NOR_RES_START_ADDR                   0                // 资源起始
#define TCFG_NOR_RES_SIZE                         2*1024*1024      // 资源大小
#define TCFG_NOR_FAT                              0                // 挂载fatfs文件系统使能
#define TCFG_NOR_FAT_START_ADDR                   4*1024*1024      // FAT起始
#define TCFG_NOR_FAT_SIZE                         2*1024*1024      // FAT大小
#define TCFG_DEC_ID3_V2_ENABLE                    0                // ID3_V2
#define TCFG_DEC_ID3_V1_ENABLE                    0                // ID3_V1
#define FILE_DEC_REPEAT_EN                        0                // 无缝循环播放
#define FILE_DEC_DEST_PLAY                        0                // 指定时间播放
#define FILE_DEC_AB_REPEAT_EN                     0                // AB点复读
#define TCFG_DEC_DECRYPT_ENABLE                   0                // 加密文件播
#define TCFG_DEC_DECRYPT_KEY                      0x12345678       // 加密KEY
#define MUSIC_PLAYER_CYCLE_ALL_DEV_EN             1                // 循环播放模式是否循环所有设备
#define MUSIC_PLAYER_PLAY_FOLDER_PREV_FIRST_FILE_EN 0                // 切换文件夹播放时从第一首歌开始
#define TCFG_MUSIC_DEVICE_READ_ERR_RETRY          0                // 使能开关
#define TWFG_APP_POWERON_IGNORE_DEV               4000             // 设备忽略时间（单位：ms）
#define TCFG_FIX_CLOCK_FREQ                       256000000        // 固定时钟频率
// ------------功能配置------------

// ------------按键配置------------
#define TCFG_LONG_PRESS_RESET_ENABLE              0                // 非按键长按复位配置
#if TCFG_LONG_PRESS_RESET_ENABLE
#define TCFG_LONG_PRESS_RESET_PORT                IO_PORTB_01      // 复位IO
#define TCFG_LONG_PRESS_RESET_TIME                8                // 复位时间
#define TCFG_LONG_PRESS_RESET_LEVEL               0                // 复位电平
#define TCFG_LONG_PRESS_RESET_INSIDE_PULL_UP_DOWN 0                // 使用IO内置上下拉
#endif // TCFG_LONG_PRESS_RESET_ENABLE

#define TCFG_IOKEY_ENABLE                         0                // IO按键配置

#define TCFG_ADKEY_ENABLE                         1                // AD按键配置

#define TCFG_IRKEY_ENABLE                         0                // IR按键配置

#define TCFG_GLOBAL_LONG_RESET_ENABLE             0                // 全局长按复位配置
#define TCFG_GLOBAL_LONG_RESET_PORT               IO_PORTB_01      // 长按复位IO
#define TCFG_GLOBAL_LONG_RESET_LEVEL              0                // 长按复位电平
#define TCFG_GLOBAL_LONG_RESET_TIME               8                // 长按复位时间
#define TCFG_GLOBAL_LONG_RESET_INSIDE_PULL_UP_DOWN 0                // 使用IO内置上下拉
#define TCFG_GLOBAL_LONG_RESET_IS_DEFAULT_IO      0                // 长按复位IO为默认IO
// ------------按键配置------------

// ------------电源配置------------
#define TCFG_CLOCK_SYS_SRC                        SYS_CLOCK_INPUT_PLL_RCL // 系统时钟源选择
#define TCFG_CLOCK_XOSC0PIN_OUTPUT_LOW            0                // PA11脚输出低电平
#define TCFG_LOWPOWER_OSC_TYPE                    OSC_TYPE_LRC     // 低功耗时钟源
#define TCFG_CLOCK_OSC_HZ                         24000000         // 晶振频率
#define TCFG_CLOCK_MODE                           CLOCK_MODE_ADAPTIVE // 时钟模式
#define TCFG_LOWPOWER_POWER_SEL                   PWR_LDO15        // 电源模式
#define TCFG_LOWPOWER_VDDIOM_LEVEL                VDDIOM_VOL_34V   // IOVDD
#define TCFG_LOWPOWER_VDDIOW_LEVEL                VDDIOM_VOL_26V   // 弱IOVDD
#define CONFIG_LVD_LEVEL                          2.5v             // LVD档位
#define TCFG_SOFTOFF_VDDIO_STATE                  1                // 软关机IOVDD状态
#define TCFG_LOWPOWER_LOWPOWER_SEL                0                // 低功耗模式
#define TCFG_AUTO_POWERON_ENABLE                  1                // 上电自动开机
#define TCFG_SHORT_PRESS_RESET_EN                 0                // 短按复位
#define TCFG_IOVDD_LEVEL_INI_CFG                  3.4v             // INI配置IOVDD档位

#define TCFG_SYS_LVD_EN                           0                // 电池电量检测
#if TCFG_SYS_LVD_EN
#define TCFG_VBAT_CH                              ADC_CH_PMU_VBAT_4 // 采集通道
#define TCFG_POWER_WARN_VOLTAGE                   3700             // 低电电压(mV)
#define TCFG_POWER_OFF_VOLTAGE                    3600             // 关机电压(mV)
#define TCFG_BAT_EX_ADJUST_ENABLE                 0                // 使用外部输入方式校准
#define TCFG_BAT_EXT_DIV                          4                // 分压系数
#endif // TCFG_SYS_LVD_EN

#define TCFG_CHARGE_ENABLE                        0                // 充电配置
#if TCFG_CHARGE_ENABLE
#define TCFG_CHARGE_TRICKLE_MA                    CHARGE_mA_20     // 涓流电流
#define TCFG_CHARGE_MA                            CHARGE_mA_200    // 恒流电流
#define TCFG_CHARGE_FULL_MA                       20               // 截止电流（mA）
#define TCFG_CHARGE_FULL_V                        CHARGE_FULL_V_4200 // 截止电压
#define TCFG_CHARGE_POWERON_ENABLE                0                // 开机充电
#define TCFG_CHARGE_OFF_POWERON_EN                1                // 拔出开机
#define TCFG_RECHARGE_ENABLE                      0                // 复充使能
#define TCFG_RECHARGE_VOLTAGE                     4000             // 复充电压(mV）
#define TCFG_LDOIN_PULLDOWN_EN                    1                // 下拉电阻开关
#define TCFG_LDOIN_PULLDOWN_LEV                   3                // 下拉电阻档位
#define TCFG_LDOIN_PULLDOWN_KEEP                  0                // 下拉电阻保持开关
#define TCFG_CHARGE_NVDC_EN                       1                // NVDC架构使能
#define TCFG_LDOIN_ON_FILTER_TIME                 100              // 入舱滤波时间(ms)
#define TCFG_LDOIN_OFF_FILTER_TIME                200              // 出舱滤波时间(ms)
#define TCFG_LDOIN_KEEP_FILTER_TIME               440              // 维持电压滤波时间(ms)
#endif // TCFG_CHARGE_ENABLE

#define TCFG_BATTERY_CURVE_ENABLE                 0                // 电池曲线配置

// ------------电源配置------------

// ------------UI配置------------
#define TCFG_UI_ENABLE                            0                // UI配置
#if TCFG_UI_ENABLE
#define CONFIG_UI_STYLE                           STYLE_JL_LED7    // UI类型
#define TCFG_LRC_LYRICS_ENABLE                    0                // 歌词获取
#define LRC_ENABLE_SAVE_LABEL_TO_FLASH            0                // 保存歌词时间标签到flash
#define TCFG_LED7_RUN_RAM                         1                // LED屏驱动跑RAM
#define TCFG_UI_LED7_ENABLE                       1                // LED7脚数码管屏
#define TCFG_LED7_USE_UDMA_ENABLE                 0                // LED7使用硬件模块
#define TCFG_LED7_GPIO_PORT                       JL_PORTB         // 硬件模块使用端口
#define LED_LYRICS_ENABLE                         0                // LED灯板使能
#define TCFG_LED_BOOT_ANIMATION                   0                // 开机动画
#define UI_LED_LRC_DECODE_FONT                    0                // 本地歌词解析
#define MUTIL_CPU_UART_UPDATE_ENABLE              0                // 串口通信使能
#define AD10X_WITHOUT_FLASH                       0                // AD10X不带flash
#define LED_LYRICS_SH50_CHECK_ONLINE              0                // 定时检测AD10X是否在线
#define UART_UPDATE_TX_PORT                       IO_PORTA_03      // 串口通信TX引脚
#define UART_UPDATE_RX_PORT                       IO_PORTA_03      // 串口通信RX引脚
#define TCFG_TFT_LCD_DEV_SPI_HW_NUM               1                // LCD SPI口选择
#define TCFG_LCD_OLED_ENABLE                      0                // OLED屏使能
#define TCFG_OLED_SPI_SSD1306_ENABLE              0                // SSD1306
#define TCFG_LED7_PIN0                            IO_PORTB_05      // LED引脚0
#define TCFG_LED7_PIN1                            IO_PORTB_06      // LED引脚1
#define TCFG_LED7_PIN2                            IO_PORTA_07      // LED引脚2
#define TCFG_LED7_PIN3                            IO_PORTA_08      // LED引脚3
#define TCFG_LED7_PIN4                            IO_PORTA_09      // LED引脚4
#define TCFG_LED7_PIN5                            IO_PORTA_10      // LED引脚5
#define TCFG_LED7_PIN6                            IO_PORTA_11      // LED引脚6
#define TCFG_LCD_PIN_RESET                        IO_PORTA_03      // LCD RESET 
#define TCFG_LCD_PIN_CS                           IO_PORTA_04      // LCD CS
#define TCFG_LCD_PIN_BL                           NO_CONFIG_PORT   // LCD BLCKLIGHT
#define TCFG_LCD_PIN_DC                           IO_PORTA_02      // LCD DC
#define TCFG_LCD_PIN_EN                           NO_CONFIG_PORT   // LCD EN
#define TCFG_LCD_PIN_TE                           NO_CONFIG_PORT   // LCD TE
#endif // TCFG_UI_ENABLE
// ------------UI配置------------

// ------------蓝牙配置------------
#define TCFG_BT_NAME_SEL_BY_AD_ENABLE             0                // 蓝牙名(AD采样)

#define TCFG_BT_PAGE_TIMEOUT                      8                // 单次回连时间(s)
#define TCFG_BT_POWERON_PAGE_TIME                 30               // 开机回连超时(s)
#define TCFG_BT_TIMEOUT_PAGE_TIME                 120              // 超距断开回连超时(s)
#define TCFG_DUAL_CONN_INQUIRY_SCAN_TIME          120              // 开机可被发现时间 (s)
#define TCFG_DUAL_CONN_PAGE_SCAN_TIME             0                // 等待第二台连接时间(s)
#define TCFG_AUTO_SHUT_DOWN_TIME                  0                // 无连接关机时间(s)
#define TCFG_A2DP_DELAY_TIME_SBC                  300              // A2DP延时SBC(msec)
#define TCFG_A2DP_DELAY_TIME_SBC_LO               60               // A2DP低延时SBC(msec)
#define TCFG_A2DP_DELAY_TIME_AAC                  300              // A2DP延时AAC(msec)
#define TCFG_A2DP_DELAY_TIME_AAC_LO               100              // A2DP低延时AAC(msec)
#define TCFG_A2DP_ADAPTIVE_MAX_LATENCY            550              // A2DP自适应最大延时(msec)
#define TCFG_BT_VOL_SYNC_ENABLE                   1                // 音量同步
#define TCFG_BT_MUSIC_INFO_ENABLE                 0                // 歌曲信息显示
#define TCFG_BT_DISPLAY_BAT_ENABLE                0                // 电量显示
#define TCFG_BT_HFP_ONLY_DISPLAY_BAT_ENABLE       0                // 仅保留电量显示
#define TCFG_BT_DUAL_CONN_ENABLE                  0                // 一拖二
#define TCFG_BT_INBAND_RING                       1                // 手机铃声
#define TCFG_BT_PHONE_NUMBER_ENABLE               0                // 来电报号
#define TCFG_A2DP_PREEMPTED_ENABLE                0                // 音频抢播
#define TCFG_BT_SUPPORT_AAC                       0                // AAC
#define TCFG_BT_MSBC_EN                           1                // MSBC
#define TCFG_BT_SBC_BITPOOL                       53               // sbcBitPool
#define TCFG_AAC_BITRATE                          320000           // AAC码率
#define TCFG_BT_SUPPORT_LHDC                      0                // LHDC_V3/V4
#define TCFG_BT_SUPPORT_LHDC_V5                   0                // LHDC_V5
#define TCFG_BT_SUPPORT_LDAC                      0                // LDAC
#define TCFG_BT_SUPPORT_HFP                       1                // HFP
#define TCFG_BT_SUPPORT_AVCTP                     1                // AVRCP
#define TCFG_BT_SUPPORT_A2DP                      1                // A2DP
#define TCFG_BT_SUPPORT_HID                       1                // HID
#define TCFG_BT_SUPPORT_SPP                       0                // SPP
#define TCFG_BT_SUPPORT_PNP                       1                // PNP
#define TCFG_BT_SUPPORT_PBAP                      0                // PBAP
#define TCFG_BT_SUPPORT_MAP                       0                // MAP
#define TCFG_BT_SUPPORT_PROFILE_HFP_AG            0                // HFP_AG
#define TCFG_BT_BACKGROUND_ENABLE                 0                // 蓝牙后台
#define TCFG_BT_BACKGROUND_GOBACK                 0                // 蓝牙后台连接断开返回
#define TCFG_BT_BACKGROUND_DETECT_TIME            1940             // 音乐检测时间
#define CONFIG_BT_MODE                            1                // 模式选择
#define TCFG_NORMAL_SET_DUT_MODE                  0                // NORMAL模式下使能DUT测试

#define TCFG_USER_TWS_ENABLE                      0                // TWS
#if TCFG_USER_TWS_ENABLE
#define CONFIG_TWS_USE_COMMMON_ADDR               1                // MAC地址
#define TCFG_BT_TWS_PAIR_MODE                     CONFIG_TWS_PAIR_BY_AUTO // 配对方式
#define TCFG_BT_TWS_CHANNEL_SELECT                CONFIG_TWS_MASTER_AS_LEFT // 声道选择
#define TCFG_TWS_PAIR_TIMEOUT                     6                // 开机配对超时(s)
#define TCFG_TWS_CONN_TIMEOUT                     6                // 单次连接超时(s)
#define TCFG_TWS_PAIR_ALWAYS                      0                // 单台连手机也能进行配对
#define CONFIG_TWS_POWEROFF_SAME_TIME             1                // 同步关机
#define CONFIG_TWS_AUTO_PAIR_WITHOUT_UNPAIR       1                // TWS连接超时自动配对新音箱
#define TCFG_TWS_PAIR_BY_BOTH_SIDES               0                // 两边同时按配对键进入配对
#define TCFG_TWS_AUTO_ROLE_SWITCH_ENABLE          0                // 自动主从切换
#define TCFG_TWS_POWER_BALANCE_ENABLE             0                // 主从电量平衡
#define TCFG_TWS_TONE_PLAY                        0                // TWS提示音播放
#define TCFG_LOCAL_TWS_ENABLE                     0                // TWS本地音乐转发
#define TCFG_LOCAL_TWS_SYNC_VOL                   0                // 本地音乐音量同步
#define TCFG_BACKGROUND_WITHOUT_EDR_CONNECT       0                // 后台关闭经典蓝牙连接
#define LOCAL_TWS_CODEC_TYPE                      167772160        // 编解码格式
#define LOCAL_TWS_CODEC_CHANNEL                   2                // 编解码声道数
#define LOCAL_TWS_CODEC_BIT_WIDTH                 0                // 编解码位宽
#define LOCAL_TWS_CODEC_FRAME_LEN                 100              // 帧持续时间
#define LOCAL_TWS_CODEC_SAMPLERATE                44100            // 采样率
#define LOCAL_TWS_CODEC_BIT_RATE                  192000           // 码率
#define LOCAL_TWS_CODEC_BITPOOL                   43               // bitpool
#endif // TCFG_USER_TWS_ENABLE

#define TCFG_USER_EMITTER_ENABLE                  0                // 发射器使能
#define TCFG_SUPPORT_DUAL_A2DP_SOURCE             0                // 发射器支持A2DP

#define TCFG_BT_SNIFF_ENABLE                      0                // sniff
#if TCFG_BT_SNIFF_ENABLE
#define TCFG_SNIFF_CHECK_TIME                     2                // 检测时间
#define CONFIG_LRC_WIN_SIZE                       400              // LRC窗口初值
#define CONFIG_LRC_WIN_STEP                       400              // LRC窗口步进
#define CONFIG_OSC_WIN_SIZE                       400              // OSC窗口初值
#define CONFIG_OSC_WIN_STEP                       400              // OSC窗口步进
#endif // TCFG_BT_SNIFF_ENABLE

#define TCFG_USER_BLE_ENABLE                      1                // BLE
#if TCFG_USER_BLE_ENABLE
#define TCFG_BT_BLE_TX_POWER                      4                // 最大发射功率
#define TCFG_BT_BLE_BREDR_SAME_ADDR               0                // 和2.1同地址
#endif // TCFG_USER_BLE_ENABLE

#define TCFG_THIRD_PARTY_PROTOCOLS_ENABLE         0                // 第三方协议配置
#if TCFG_THIRD_PARTY_PROTOCOLS_ENABLE
#define TCFG_THIRD_PARTY_PROTOCOLS_SEL            0                // 第三方协议选择
#define CONFIG_FINDMY_UARP_ENABLE                 0                // Findmy UARP 升级
#define RCSP_ADV_AURCAST_SINK                     0                // RCSP_ADV_AURCAST_SINK使能
#endif // TCFG_THIRD_PARTY_PROTOCOLS_ENABLE
// ------------蓝牙配置------------

// ------------公共配置------------
#define TCFG_LE_AUDIO_APP_CONFIG                  0                // le_audio 应用选择
#define LEA_LOCAL_SYNC_PLAY_EN                    1                // 本地同步播放
#define LEA_BIG_RX_CLOSE_EDR_EN                   0                // 接收端关EDR
#define LEA_CHANGE_MODE_NO_RESET                  0                // 发送端切模式不重置广播
#define LEA_BIG_FIX_ROLE                          0                // AURACAST或JL_BIS角色
#define LEA_CIG_FIX_ROLE                          1                // UNICAST或JL_CIS角色
#define LE_AUDIO_CODEC_TYPE                       0x8              // 编解码格式
#define LE_AUDIO_CODEC_CHANNEL                    1                // 编解码声道数
#define LE_AUDIO_CODEC_FRAME_LEN                  125              // 帧持续时间
#define LE_AUDIO_CODEC_SAMPLERATE                 32000            // 采样率
#define LEA_TX_DEC_OUTPUT_CHANNEL                 37               // 发送端解码输出
#define LEA_RX_DEC_OUTPUT_CHANNEL                 37               // 接收端解码输出
#define TCFG_KBOX_1T3_MODE_EN                     0                // 三合一使能
#define TCFG_3IN1_TX_CPU_SEL                      AW32N_AS_3IN1_TX // TX端芯片系列
#define TCFG_KBOX_1T3_BIND_EN                     0                // 绑定使能
#define TCFG_VENDOR_HT_PHY_EN                     1                // Vendor HT PHY 
#define TCFG_KBOX_1T3_WITH_TWS_MODE               1                // TWS+MIC连接方式

#define TCFG_BB_PKT_V3_EN                         0                // BB_PKT_V3功能
#if TCFG_BB_PKT_V3_EN
#define TCFG_BB_PKT_V3_LEVEL_SEL                  0                // 挡位选择
#endif // TCFG_BB_PKT_V3_EN
// ------------公共配置------------

// ------------JL_BIS配置------------
#define LEA_BIG_CUSTOM_DATA_EN                    1                // 自定义数据同步
#define LEA_BIG_VOL_SYNC_EN                       1                // 音量同步
#define TCFG_JL_BIS_SCAN_RSSI                     0                // 信号强度过滤
// ------------JL_BIS配置------------

// ------------JL_CIS配置------------
#define LEA_CIG_CENTRAL_CLOSE_EDR_CONN            0                // 主机关闭EDR
#define LEA_CIG_PERIPHERAL_CLOSE_EDR_CONN         1                // 从机关闭EDR
#define LEA_CIG_KEY_EVENT_SYNC                    0                // 按键同步
#define LEA_CIG_CONNECT_MODE                      LEA_CIG_2T1R_MODE // 连接方式
#define LEA_CIG_TRANS_MODE                        LEA_TRANS_SIMPLEX // 音频传输方式
// ------------JL_CIS配置------------

// ------------AURACAST配置------------
#define AURACAST_SOURCE_BIS_NUMS                  2                // source广播链路数
#define AURACAST_SINK_BIS_NUMS                    2                // sink最多接收链路数
#define AURACAST_TX_CODEC_CHANNEL                 2                // source音频通道
#define AURACAST_RX_CODEC_CHANNEL                 2                // sink音频通道
#define TCFG_AURACAST_PAWR_ENABLE                 0                // PAWR使能
#define TCFG_AURACAST_ENCRYPT_ENABLE              0                // Sink是否收听加密设备
#define TCFG_AURACAST_DEFAULT_KEY                 "8888"           // 默认密钥
#define TCFG_AURACAST_SOURCE_ENCRYPT_ENABLE       0                // Source是否加密
#define TCFG_AURACAST_SOURCE_ENCRYPT_DEFAULT_CODE "8888"           // 默认密钥
#define TCFG_BASS_EN                              0                // 是否开启BASS
// ------------AURACAST配置------------

// ------------升级配置------------
#define TCFG_UPDATE_ENABLE                        1                // 升级选择
#if TCFG_UPDATE_ENABLE
#define TCFG_UPDATE_STORAGE_DEV_EN                1                // 设备升级
#define TCFG_UPDATE_BLE_TEST_EN                   0                // ble蓝牙升级
#define TCFG_UPDATE_BT_LMP_EN                     1                // edr蓝牙升级
#define TCFG_TEST_BOX_ENABLE                      0                // 测试盒串口升级
#define TCFG_UPDATE_UART_IO_EN                    0                // 普通io串口升级
#define TCFG_UPDATE_UART_ROLE                     0                // 串口升级主从机选择
#define TCFG_UART_UPDATE_TX_PIN                   0                // TX_IO选择
#define TCFG_UART_UPDTAE_RX_PIN                   0                // RX_IO选择
#define CONFIG_UPDATE_JUMP_TO_MASK                0                // 升级维持io使能
#define CONFIG_SD_LATCH_IO                        PB02&1_PB08&1    // 升级需要维持的IO
#define CONFIG_UPDATE_MUTIL_CPU_UART              0                // 多芯片交互升级
#define CONFIG_UPDATE_MACHINE_NUM                 0                // 唯一设备号
#define TCFG_UPDATE_MUTIL_CPU_MASTER              0                // 是否固定为主机
#define CONFIG_UPDATE_MUTIL_CPU_UART_TX_PIN       0                // TX_IO选择
#define CONFIG_UPDATE_MUTIL_CPU_UART_RX_PIN       0                // RX_IO选择
#endif // TCFG_UPDATE_ENABLE
// ------------升级配置------------

// ------------音频配置------------
#define TCFG_AUDIO_GLOBAL_SAMPLE_RATE             44100            // 全局采样率
#define TCFG_AUDIO_DAC_MODE                       DAC_MODE_SINGLE  // 输出模式
#define TCFG_AUDIO_DAC_CONNECT_MODE               DAC_OUTPUT_LR    // 声道配置
#define TCFG_DAC_PERFORMANCE_MODE                 DAC_MODE_HIGH_PERFORMANCE // 性能模式
#define TCFG_DAC_POWER_MODE                       0                // 输出功率
#define TCFG_DAC_POWER_LEVEL                      0x3              // 音频供电档位
#define TCFG_AUDIO_VCM_CAP_EN                     0x1              // VCM电容
#define TCFG_AUDIO_FILTER_SELECT                  AUDIO_FILTER_BALANCE // Filter配置
#define TCFG_AUDIO_DAC_BUFFER_TIME_MS             50               // DMA长度(ms)
#define TCFG_AUDIO_DAC_IO_ENABLE                  0                // DAC_IO
#define TCFG_AUDIO_DAC_HP_PA_ISEL0                4                // PA_ISEL0
#define TCFG_AUDIO_DAC_HP_PA_ISEL1                4                // PA_ISEL1
#define TCFG_AUDIO_DAC_LP_PA_ISEL0                2                // PA_ISEL0
#define TCFG_AUDIO_DAC_LP_PA_ISEL1                2                // PA_ISEL1
#define TCFG_AUDIO_L_CHANNEL_GAIN                 0x03             // L Channel
#define TCFG_AUDIO_R_CHANNEL_GAIN                 0x03             // R Channel
#define TCFG_AUDIO_DIGITAL_GAIN                   0                // Digital Gain

#define TCFG_AUDIO_ADC_ENABLE                     1                // ADC配置
#if TCFG_AUDIO_ADC_ENABLE
#define TCFG_AUDIO_MIC_LDO_VSEL                   4                // MICLDO电压
#define TCFG_ADC_PERFORMANCE_MODE                 ADC_MODE_HIGH_PERFORMANCE // 性能模式
#define TCFG_ADC_LOW_LATENCY_FRAME_SIZE           0                // ADC低延时点数
#define TCFG_ADC0_ENABLE                          1                // 使能
#define TCFG_ADC0_MODE                            0                // 模式
#define TCFG_ADC0_AIN_SEL                         32               // 输入端口
#define TCFG_ADC0_BIAS_SEL                        1                // 供电端口
#define TCFG_ADC0_BIAS_RSEL                       12               // MIC BIAS上拉电阻挡位
#define TCFG_ADC0_POWER_IO                        0                // IO供电选择
#define TCFG_ADC0_DCC_EN                          1                // DCC使能
#define TCFG_ADC0_DCC_LEVEL                       5                // DCC 截止频率
#define TCFG_ADC0_USE_CASE                        1                // 使用场景
#define TCFG_ADC0_DIGITAL_GAIN                    0                // 数字增益
#define TCFG_LINEIN0_ENABLE                       1                // 使能
#define TCFG_LINEIN0_MODE                         0                // 模式
#define TCFG_LINEIN0_AIN_SEL                      1                // 输入端口
#define TCFG_LINEIN0_DCC_EN                       1                // DCC使能
#define TCFG_LINEIN0_DCC_LEVEL                    5                // DCC截止频率
#endif // TCFG_AUDIO_ADC_ENABLE

#define TCFG_AUDIO_AUX_ANALOG_PATH_ENABLE         0                // 模拟AUX配置
#if TCFG_AUDIO_AUX_ANALOG_PATH_ENABLE
#define TCFG_AUDIO_AUX_CH                         3                // 通道使能
#define TCFG_AUDIO_AUX0_AIN                       AUX_AIN_PORT0    // 输入选择
#define TCFG_AUDIO_AUX0_GAIN_BOOST                0                // 前级增益
#define TCFG_AUDIO_AUX1_AIN                       AUX_AIN_PORT1    // 输入选择
#define TCFG_AUDIO_AUX1_GAIN_BOOST                0                // 前级增益
#endif // TCFG_AUDIO_AUX_ANALOG_PATH_ENABLE

#define TCFG_AEC_TOOL_ONLINE_ENABLE               0                // 手机APP在线调试
#define TCFG_AUDIO_DMS_DUT_ENABLE                 1                // 通话产测
#define TCFG_ESCO_DL_CVSD_SR_USE_16K              1                // ESCO通话全局采样率
#define TCFG_LEA_CALL_DL_GLOBAL_SR                1                // LE Audio通话全局采样率
#define TCFG_TWS_ESCO_MODE                        TWS_ESCO_MASTER_AND_SLAVE // 通话模式
#define TCFG_AUDIO_SMS_TDE_STEREO_REF_ENABLE      0                // 1mic立体声回音消除
#define TCFG_AUDIO_SMS_SEL                        SMS_TDE          // 1mic算法选择
#define TCFG_AUDIO_DMS_GLOBAL_VERSION             DMS_GLOBAL_V200  // 2micDNS算法选择
#define TCFG_3MIC_MODE_SEL                        JLSP_3MIC_MODE2  // 3mic算法选择
#define TCFG_MUSIC_PLC_TYPE                       0                // PLC类型选择
#define TCFG_ESCO_PLC_TYPE                        1                // PLC类型选择
#define TCFG_LC3_PLC_TYPE                         1                // LC3 格式PLC类型配置
#define TCFG_JLA_PLC_TYPE                         1                // JLA 格式PLC类型配置
#define TCFG_JLA_V2_PLC_TYPE                      1                // JLA_V2 格式PLC类型配置
#define TCFG_OPUS_DEC_PLC_EN                      0                // OPUS格式PLC类型配置
#define TCFG_KWS_VOICE_RECOGNITION_ENABLE         0                // 关键词检测KWS
#define TCFG_KWS_MIC_CHA_SELECT                   AUDIO_ADC_MIC_0  // 麦克风选择
#define TCFG_SMART_VOICE_ENABLE                   0                // 离线语音识别
#define TCFG_SMART_VOICE_USE_AEC                  0                // 回音消除使能
#define TCFG_SMART_VOICE_MIC_CH_SEL               AUDIO_ADC_MIC_0  // 麦克风选择
#define TCFG_AUDIO_KWS_LANGUAGE_SEL               KWS_CH           // 模式选择
#define TCFG_DEC_WAV_ENABLE                       0                // WAV
#define TCFG_DEC_MP3_ENABLE                       1                // MP3
#define TCFG_DEC_FLAC_ENABLE                      0                // FLAC
#define TCFG_DEC_WMA_ENABLE                       0                // WMA
#define TCFG_DEC_APE_ENABLE                       0                // APE
#define TCFG_DEC_AAC_ENABLE                       0                // AAC
#define TCFG_DEC_OPUS_ENABLE                      0                // OPUS
#define TCFG_OPUS_DEC_SUPPORT_TYPE                1                // OPUS支持解码类型
#define TCFG_OPUS_FRAME_LEN                       40               // 帧长(byte)
#define TCFG_ENC_OPUS_TYPE                        2                // OPUS封装
#define TCFG_DEC_F2A_ENABLE                       0                // F2A
#define TCFG_DEC_WTG_ENABLE                       0                // WTG
#define TCFG_DEC_MTY_ENABLE                       0                // MTY
#define TCFG_DEC_WTS_ENABLE                       1                // WTS
#define TCFG_DEC_JLA_ENABLE                       0                // JLA
#define TCFG_DEC_JLA_V2_ENABLE                    0                // JLA_V2
#define TCFG_ENC_MSBC_ENABLE                      1                // MSBC
#define TCFG_ENC_CVSD_ENABLE                      1                // CVSD
#define TCFG_ENC_JLA_ENABLE                       0                // JLA
#define TCFG_ENC_SBC_ENABLE                       0                // SBC
#define TCFG_ENC_AMR_ENABLE                       0                // AMR
#define TCFG_ENC_OPUS_ENABLE                      0                // OPUS
#define TCFG_ENC_JLA_V2_ENABLE                    0                // JLA_V2
#define TCFG_ENC_AAC_ENABLE                       0                // AAC
#define TCFG_ENC_MP3_ENABLE                       0                // MP3
#define TCFG_ENC_MP3_TYPE                         0                // MP3格式选择
#define TCFG_ENC_ADPCM_ENABLE                     0                // ADPCM
#define TCFG_ENC_ADPCM_TYPE                       0                // ADPCM格式选择
#define TCFG_ENC_PCM_ENABLE                       0                // PCM
#define TCFG_DATA_EXPORT_UART_TX_PORT             IO_PORT_DM       // 串口发送引脚
#define TCFG_DATA_EXPORT_UART_BAUDRATE            2000000          // 串口波特率
#define TCFG_AUDIO_DATA_EXPORT_TYPE               0                // 串口导出使能
#define ALINK0_SAMPLE_RATE                        0                // Sample Rate
#define ALINK0_CH_NUM                             2                // Channels
#define ALINK0_WORK_MODE                          1                // Work Mode
#define ALINK0_CLK_MODE                           0                // Clk Mode
#define ALINK0_BIT_WIDTH                          -1               // Bit Width
#define ALINK0_IO_DRIVE_STRENGTH_MODE             255              // Drive Strength 
// ------------音频配置------------

// -----------用户自定义-----------

// -----------用户自定义-----------
#endif
