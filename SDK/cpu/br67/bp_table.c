#include "asm/breakpoint.h"
#include "app_config.h"
#include "system/init.h"

#define stream_timer_reset_rom (void *)0x7ee9de4

int stream_timer_reset_overwrite(void *__stream, int timeout);

/* --------------------------------------------------------------------------*/
/**
 * @brief 断点检测及跳转函数
 */
/* ----------------------------------------------------------------------------*/
//init


#if FATFS_USE_DMA_MALLOC_ENABLE
#define fatfs_fread_malloc2dma_malloc_normal_rewrite_addr (void *)0x7eca582
extern int f_read_rom_overwrite(void *p, u8 *buff, u32 btr);

#define fatfs_fshdl_create_malloc2dma_malloc_normal_rewrite_addr (void *)0x7ecd31e
extern void *fat_fs_hdl_create_rom_overwrite(void *p, u32 bass_addr);

#define fatfs_fshdl_release_malloc2dma_malloc_normal_rewrite_addr (void *)0x7ecd334
extern void fat_fs_hdl_release_rom_overwrite(void *hdl);

#endif

// jldemuxer mp3 分块扫描优化, 修改后需重新编译 cpu 和 lib/media 库
#define JLDEMUXER_MP3_DEMUX_OPTIMIZE_ENABLE 1

#if JLDEMUXER_MP3_DEMUX_OPTIMIZE_ENABLE
extern int jldemuxer_get_tone_file_fmt_overwrite(void *info_t, void *fmt_t);
#define jldemuxer_get_tone_file_fmt (void *)0x7ef3e28
#endif

#if TCFG_TONE_SIN_ENABLE
#define sine_decoder_run_rom (void *)0x7eedec2
extern int sine_decoder_run_overwrite(void *_sine);
#endif

#if TCFG_LOCAL_TWS_ENABLE ||TCFG_LE_AUDIO_APP_CONFIG
#define audio_jiffies_usec_rom (void *)(0x7ec7558)
extern unsigned long audio_jiffies_usec(void);
#endif

#if (defined CONFIG_BT_DUT_FLASH_INTERFERE && CONFIG_BT_DUT_FLASH_INTERFERE)
#define idle_task_rom (void *)0x7ecf3e4
extern void idle_task_overwrite(void *priv);
#endif

void vm_init_part_rewrite1();
void vm_init_part_rewrite2();
void vm_init_part_rewrite3();
void btif_cfg_get_info_overwrite(void);
void syscfg_btif_init_overwrite(void);
void btif_eara_check_id_overwrite(void);

// 调试关中断时间需要打开该宏,同时需要配置lib_system_config.c中的config_irq_time_debug_enable
#define TCFG_IRQ_TIME_DEBUG_ENABLE 0
#if TCFG_IRQ_TIME_DEBUG_ENABLE
#define local_irq_disable_rom  (void *)(0x7ed3472)
#define local_irq_enable_rom   (void *)(0x7ed34a8)
void local_irq_disable_overwrite();
void local_irq_enable_overwrite();
#endif

const BP_ST break_point_table[BREAKPOINT_MAX_NUM] = {
    /* {BREAKPOINT_NORMAL_SKIP_MODE, jlstream_negotiate_rom, jlstream_negotiate_overwrite}, */
#if JLDEMUXER_MP3_DEMUX_OPTIMIZE_ENABLE
    {BREAKPOINT_NORMAL_SKIP_MODE, jldemuxer_get_tone_file_fmt, jldemuxer_get_tone_file_fmt_overwrite},
#endif

#if TCFG_TONE_SIN_ENABLE
    {BREAKPOINT_NORMAL_SKIP_MODE, sine_decoder_run_rom, sine_decoder_run_overwrite},
#endif

#if (defined CONFIG_BT_DUT_FLASH_INTERFERE && CONFIG_BT_DUT_FLASH_INTERFERE)
    {BREAKPOINT_NORMAL_SKIP_MODE, idle_task_rom, idle_task_overwrite},
#endif

#if TCFG_LOCAL_TWS_ENABLE ||TCFG_LE_AUDIO_APP_CONFIG
    {BREAKPOINT_NORMAL_SKIP_MODE, audio_jiffies_usec_rom, audio_jiffies_usec},
#endif

    {BREAKPOINT_NORMAL_SKIP_MODE, stream_timer_reset_rom, stream_timer_reset_overwrite},

#if TCFG_IRQ_TIME_DEBUG_ENABLE
    {BREAKPOINT_NORMAL_SKIP_MODE, local_irq_disable_rom, local_irq_disable_overwrite},
    {BREAKPOINT_NORMAL_SKIP_MODE, local_irq_enable_rom, local_irq_enable_overwrite},
#endif

#if FATFS_USE_DMA_MALLOC_ENABLE
    {BREAKPOINT_NORMAL_SKIP_MODE, fatfs_fread_malloc2dma_malloc_normal_rewrite_addr, f_read_rom_overwrite},
    {BREAKPOINT_NORMAL_SKIP_MODE, fatfs_fshdl_create_malloc2dma_malloc_normal_rewrite_addr, fat_fs_hdl_create_rom_overwrite},
    {BREAKPOINT_NORMAL_SKIP_MODE, fatfs_fshdl_release_malloc2dma_malloc_normal_rewrite_addr, fat_fs_hdl_release_rom_overwrite},
#endif

#ifdef CONFIG_VM_IN_MASKROM
    {BREAKPOINT_INSERT_MODE, (void *)0x7EC829A, vm_init_part_rewrite1},
    {BREAKPOINT_INSERT_MODE, (void *)0x7EC82EC, vm_init_part_rewrite2},
    {BREAKPOINT_INSERT_MODE, (void *)0x7EC82C8, vm_init_part_rewrite3},
#endif

#ifdef CONFIG_CFG_TOOL_IN_MASKROM
    {BREAKPOINT_INSERT_MODE, (void *)0x7ECE5EA, btif_cfg_get_info_overwrite},
    {BREAKPOINT_INSERT_MODE, (void *)0x7ECE6B2, syscfg_btif_init_overwrite},
    {
        .mode = BREAKPOINT_PART_REWRITE_MODE,
        .part_rewrite_target_addr = (void *)0x7ECE70E,
        .part_rewrite_fun = btif_eara_check_id_overwrite,
        .part_rewrite_fun_return_addr = (void *)0x7ECE714,
    },
#endif

};


