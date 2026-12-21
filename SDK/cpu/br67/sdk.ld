












  msys_soar_ram_pdown_poff_enter = ABSOLUTE(0x7ef222c);
  _SFC_MEMORY_START_ADDR = ABSOLUTE(0x8000000);
  _SFC_MEMORY_END_ADDR = ABSOLUTE(0xfffffff);
  _SFC_MMU_START_ADDR = ABSOLUTE(0x6000000);
  _SFC_MMU_SIZE = ABSOLUTE(0x2000000);
  _MASK_ROM_ADDR = ABSOLUTE(0x7ea0000);
  _MASK_ROM_END = ABSOLUTE(0x7ef4000);
  _IRQ_MEM_ADDR = ABSOLUTE(0x7f2be00);
  _RAM_LIMIT_L = ABSOLUTE(0x7f00000);
  _RAM_LIMIT_H = ABSOLUTE(0x7f2c000);
  _MASK_USED_MEM_END = ABSOLUTE(0x7f2b044);
  _MASK_EXPORT_MEM_BEGIN = ABSOLUTE(0x7f2b300);
  _MASK_EXPORT_MEM_SIZE = ABSOLUTE(0xa6a);
  _UBOOT_LOADER_RAM_START = ABSOLUTE(0x7f00000);
  _UBOOT_LOADER_RAM_END = ABSOLUTE(0x7f2a700);
  _UBOOT_LOADER_RAM_SIZE = ABSOLUTE(0x2a700);
  g_boot_soft_flag = ABSOLUTE(0x7f2bc94);
  irq_lock_cnt = ABSOLUTE(0x7f2b7fc);
  unmask_suspend = ABSOLUTE(0x7f2b800);
  efuse_page0 = ABSOLUTE(0x7f2bd1c);
  efuse_page1 = ABSOLUTE(0x7f2bd20);
  efuse_page2 = ABSOLUTE(0x7f2bd24);
  efuse_page3 = ABSOLUTE(0x7f2bd28);
  nvram_list = ABSOLUTE(0x7f2bcb8);
  jlfs_image_head = ABSOLUTE(0x7f2bce0);
  flash_context = ABSOLUTE(0x7f2bd2c);
  tzflash_cpu2flash_addr = ABSOLUTE(0x7ef2230);
  tzflash_flash2cpu_addr = ABSOLUTE(0x7ef2234);
  tzflash_write_rom_reg = ABSOLUTE(0x7ef2238);
  tzflash_read_reg = ABSOLUTE(0x7ef223c);
  tzflash_update_reg = ABSOLUTE(0x7ef2240);
  tzflash_read = ABSOLUTE(0x7ef2244);
  tzflash_write_rom = ABSOLUTE(0x7ef2248);
  tzflash_erase_rom = ABSOLUTE(0x7ef224c);
  tzflash_erase_zone_rom = ABSOLUTE(0x7ef2250);
  tzflash_spi_init = ABSOLUTE(0x7ef2254);
  tzflash_sfc_init = ABSOLUTE(0x7ef2258);
  tzflash_ioctl_rom = ABSOLUTE(0x7ef225c);
  tzflash_sfc_reinit = ABSOLUTE(0x7ef2260);
  boot_mmu_init = ABSOLUTE(0x7ef2264);
  run_app = ABSOLUTE(0x7ef2268);
  app_version_check = ABSOLUTE(0x7ef226c);
  _PVK_EFUSE_READ = ABSOLUTE(0x7ef2270);
  _SDK_CHIP_KEY_VERIFY_V2 = ABSOLUTE(0x7ef2274);
  _JL_SM_DECRYPT = ABSOLUTE(0x7ef2278);
  crc16_xmodem = ABSOLUTE(0x7ef227c);
  local_irq_enable = ABSOLUTE(0x7ef2280);
  local_irq_disable = ABSOLUTE(0x7ef2284);
  request_irq = ABSOLUTE(0x7ef2288);
  unrequest_irq = ABSOLUTE(0x7ef228c);
  irq_unmask_set = ABSOLUTE(0x7ef2290);
  interrupt_init = ABSOLUTE(0x7ef2294);
  reg_set_ip = ABSOLUTE(0x7ef2298);
  bit_set_ie = ABSOLUTE(0x7ef229c);
  bit_clr_ie = ABSOLUTE(0x7ef22a0);
  hwi_all_close = ABSOLUTE(0x7ef22a4);
  unmask_enter_critical = ABSOLUTE(0x7ef22a8);
  unmask_exit_critical = ABSOLUTE(0x7ef22ac);
  irq_unmask_suspend = ABSOLUTE(0x7ef22b0);
  irq_unmask_resume = ABSOLUTE(0x7ef22b4);
  request_irq_debug_callback_register = ABSOLUTE(0x7ef22b8);
  lp_signature_set = ABSOLUTE(0x7ef22bc);
  memcpy = ABSOLUTE(0x7ef22c0);
  memmove = ABSOLUTE(0x7ef22c4);
  memcmp = ABSOLUTE(0x7ef22c8);
  memset = ABSOLUTE(0x7ef22cc);
  strcmp = ABSOLUTE(0x7ef22d0);
  strchr = ABSOLUTE(0x7ef22d4);
  strncpy = ABSOLUTE(0x7ef22d8);
  __udivdi3 = ABSOLUTE(0x7ef22dc);
  __divdi3 = ABSOLUTE(0x7ef22e0);
  __muldf3 = ABSOLUTE(0x7ef22e4);
  __floatsidf = ABSOLUTE(0x7ef22e8);
  memchr = ABSOLUTE(0x7ef22ec);
  ic_pll_init = ABSOLUTE(0x7ef22f0);
  sfc_suspend = ABSOLUTE(0x7ef22f4);
  sfc_resume = ABSOLUTE(0x7ef22f8);
  sfc_drop_cache = ABSOLUTE(0x7ef22fc);
  IcuEnable = ABSOLUTE(0x7ef2300);
  IcuInitial = ABSOLUTE(0x7ef2304);
  IcuFlushinvAll = ABSOLUTE(0x7ef2308);
  IcuWaitIdle = ABSOLUTE(0x7ef230c);
  IcuSetWayNum = ABSOLUTE(0x7ef2310);
  IcuDisable = ABSOLUTE(0x7ef2314);
  IcuPfetchRegion = ABSOLUTE(0x7ef2318);
  IcuLockRegion = ABSOLUTE(0x7ef231c);
  __crc16_mutex_init = ABSOLUTE(0x7ef2320);
  CRC16 = ABSOLUTE(0x7ef2324);
  CRC16_with_initval = ABSOLUTE(0x7ef2328);
  chip_crc16 = ABSOLUTE(0x7ef232c);
  CrcDecode = ABSOLUTE(0x7ef2330);
  mask_init = ABSOLUTE(0x7ef2334);
  mask_export_bss_ram_clear = ABSOLUTE(0x7ef2338);
  wdt_clear = ABSOLUTE(0x7ef233c);
  nvram_set_boot_param_with_args = ABSOLUTE(0x7ef2340);
  set_app_version_select_rules = ABSOLUTE(0x7ef2344);
  chip_reset = ABSOLUTE(0x7ef2348);
  flash_poweron = ABSOLUTE(0x7ef234c);
  flash_poweron_base = ABSOLUTE(0x7ef2350);
  flash_poweroff = ABSOLUTE(0x7ef2354);
  flash_poweroff_base = ABSOLUTE(0x7ef2358);
  spi_io_mount = ABSOLUTE(0x7ef235c);
  spi_io_unmount = ABSOLUTE(0x7ef2360);
  get_sfc_data_width = ABSOLUTE(0x7ef2364);
  spi_port_io_init = ABSOLUTE(0x7ef2368);
  spi_port_io_uninit = ABSOLUTE(0x7ef236c);
  usb_slave_mode = ABSOLUTE(0x7ef2370);
  rom_uart_up_io = ABSOLUTE(0x7f2bcdd);
  doe = ABSOLUTE(0x7ef2374);
  dec_isd_cfg_ini = ABSOLUTE(0x7ef2378);
  syscfg_get_item_ptr = ABSOLUTE(0x7ef237c);
  get_votp_otp_info = ABSOLUTE(0x7ef2380);
  get_otp_size = ABSOLUTE(0x7ef2384);
  read_otp_data = ABSOLUTE(0x7ef2388);
  syscfg_get_otp_item = ABSOLUTE(0x7ef238c);
  LZ4_setStreamDecode = ABSOLUTE(0x7ef2390);
  LZ4_decompress_safe_continue = ABSOLUTE(0x7ef2394);
  LZ4_decompress_generic = ABSOLUTE(0x7ef2398);
  LZ4_decompress_safe_usingDict = ABSOLUTE(0x7ef239c);
  sys_low_power_request = ABSOLUTE(0x7f2b9d8);
  ulTaskbeginTime = ABSOLUTE(0x7f2b9e8);
  os_current_task = ABSOLUTE(0x7ef23a0);
  os_task_priority = ABSOLUTE(0x7ef23a4);
  __task_create = ABSOLUTE(0x7ef23a8);
  task_create = ABSOLUTE(0x7ef23ac);
  task_delete = ABSOLUTE(0x7ef23b0);
  task_kill = ABSOLUTE(0x7ef23b4);
  task_info_reset = ABSOLUTE(0x7ef23b8);
  task_info_list_head_get = ABSOLUTE(0x7ef23bc);
  os_cpu_usage = ABSOLUTE(0x7ef23c0);
  get_task_info_list_num = ABSOLUTE(0x7ef23c4);
  simple_task_info_list_get = ABSOLUTE(0x7ef23c8);
  task_info_get_time = ABSOLUTE(0x7ef23cc);
  task_get_current_handle = ABSOLUTE(0x7ef23d0);
  task_info_enter_critical = ABSOLUTE(0x7ef23d4);
  task_info_exit_critical = ABSOLUTE(0x7ef23d8);
  task_info_update_runtime = ABSOLUTE(0x7ef23dc);
  os_var_info_get = ABSOLUTE(0x7ef23e0);
  pcTaskName = ABSOLUTE(0x7ef23e4);
  uxTaskStack = ABSOLUTE(0x7ef23e8);
  uxTaskStackDepth = ABSOLUTE(0x7ef23ec);
  OSCtxSw2 = ABSOLUTE(0x7ef23f0);
  OSCtxSw = ABSOLUTE(0x7ef23f4);
  os_init = ABSOLUTE(0x7ef23f8);
  os_current_task_prio = ABSOLUTE(0x7ef23fc);
  os_current_task_stask_size = ABSOLUTE(0x7ef2400);
  os_time_get = ABSOLUTE(0x7ef2404);
  os_task_create_static = ABSOLUTE(0x7ef2408);
  os_task_coreaffinityset = ABSOLUTE(0x7ef240c);
  os_task_create_affinity_core = ABSOLUTE(0x7ef2410);
  os_task_create = ABSOLUTE(0x7ef2414);
  os_time_dly = ABSOLUTE(0x7ef2418);
  os_task_del_req = ABSOLUTE(0x7ef241c);
  os_task_del_res = ABSOLUTE(0x7ef2420);
  os_task_del = ABSOLUTE(0x7ef2424);
  os_taskq_post = ABSOLUTE(0x7ef2428);
  os_taskq_accept = ABSOLUTE(0x7ef242c);
  __os_taskq_pend = ABSOLUTE(0x7ef2430);
  os_sem_create = ABSOLUTE(0x7ef2434);
  os_sem_del = ABSOLUTE(0x7ef2438);
  os_sem_pend = ABSOLUTE(0x7ef243c);
  os_sem_post = ABSOLUTE(0x7ef2440);
  os_sem_set = ABSOLUTE(0x7ef2444);
  os_sem_query = ABSOLUTE(0x7ef2448);
  os_sem_valid = ABSOLUTE(0x7ef244c);
  os_mutex_create = ABSOLUTE(0x7ef2450);
  os_mutex_del = ABSOLUTE(0x7ef2454);
  os_mutex_pend = ABSOLUTE(0x7ef2458);
  os_mutex_post = ABSOLUTE(0x7ef245c);
  os_mutex_valid = ABSOLUTE(0x7ef2460);
  os_taskq_flush = ABSOLUTE(0x7ef2464);
  os_task_get_handle = ABSOLUTE(0x7ef2468);
  OSInit = ABSOLUTE(0x7ef246c);
  OSSchedLock = ABSOLUTE(0x7ef2470);
  OSSchedUnlock = ABSOLUTE(0x7ef2474);
  os_start = ABSOLUTE(0x7ef2478);
  os_time_tick = ABSOLUTE(0x7ef247c);
  os_clk_critical_trim_start = ABSOLUTE(0x7ef2480);
  os_clk_critical_trim_end = ABSOLUTE(0x7ef2484);
  OS_SchedRoundRobin = ABSOLUTE(0x7ef2488);
  OS_EventTaskRdy = ABSOLUTE(0x7ef248c);
  OS_EventTaskWait = ABSOLUTE(0x7ef2490);
  OS_EventTO = ABSOLUTE(0x7ef2494);
  OS_Sched = ABSOLUTE(0x7ef2498);
  OSUpdateIdleTime = ABSOLUTE(0x7ef249c);
  prvGetExpectedIdleTime = ABSOLUTE(0x7ef24a0);
  os_taskq_post_msg = ABSOLUTE(0x7ef24a4);
  os_taskq_post_event = ABSOLUTE(0x7ef24a8);
  os_taskq_post_type = ABSOLUTE(0x7ef24ac);
  task_queue_post_event = ABSOLUTE(0x7ef24b0);
  task_queue_post_msg = ABSOLUTE(0x7ef24b4);
  task_queue_post = ABSOLUTE(0x7ef24b8);
  OSTaskQFlush = ABSOLUTE(0x7ef24bc);
  __OSTaskQFlushMsg = ABSOLUTE(0x7ef24c0);
  os_taskq_pend = ABSOLUTE(0x7ef24c4);
  os_taskq_pend_timeout = ABSOLUTE(0x7ef24c8);
  os_current_task_rom = ABSOLUTE(0x7ef24cc);
  OSTimeDly = ABSOLUTE(0x7ef24d0);
  OSTCBCur = ABSOLUTE(0x7f2b864);
  OSRunning = ABSOLUTE(0x7f2b85c);
  OSRdyTbl = ABSOLUTE(0x7f2b858);
  OSIdleCtr = ABSOLUTE(0x7f2b854);
  OSTCBHighRdy = ABSOLUTE(0x7f2b860);
  OSTCBPrioTbl = ABSOLUTE(0x7f2b868);
  idle_tcb = ABSOLUTE(0x7f2b96c);
  OSLockNesting = ABSOLUTE(0x7f2b850);
  OSNextTaskUnblockTime = ABSOLUTE(0x7f2b968);
  OS_Sw_Sf_Irq_Num = ABSOLUTE(0x7f2b808);
  OSTaskCreate = ABSOLUTE(0x7ef24d4);
  os_taskq_del_type = ABSOLUTE(0x7ef24d8);
  pmalloc_init = ABSOLUTE(0x7ef24dc);
  pmalloc = ABSOLUTE(0x7ef24e0);
  pfree = ABSOLUTE(0x7ef24e4);
  pmalloc_get_unused_pages = ABSOLUTE(0x7ef24e8);
  get_physic_address = ABSOLUTE(0x7ef24ec);
  pmalloc_get_hdl = ABSOLUTE(0x7ef24f0);
  vmm_init_ = ABSOLUTE(0x7ef24f4);
  vmalloc_ = ABSOLUTE(0x7ef24f8);
  vfree_ = ABSOLUTE(0x7ef24fc);
  vmem_get_phy_adr = ABSOLUTE(0x7ef2500);
  vmem_start = ABSOLUTE(0x7ef2504);
  vmem_end = ABSOLUTE(0x7ef2508);
  vmalloc_get_hdl = ABSOLUTE(0x7ef250c);
  vmalloc_v2 = ABSOLUTE(0x7ef2510);
  vfree_v2 = ABSOLUTE(0x7ef2514);
  vcopy_ = ABSOLUTE(0x7ef2518);
  lock_vir_mem = ABSOLUTE(0x7ef251c);
  unlock_vir_mem = ABSOLUTE(0x7ef2520);
  hw_mmu_disable = ABSOLUTE(0x7ef2524);
  pmalloc_defrag = ABSOLUTE(0x7ef2528);
  __pmalloc_continue = ABSOLUTE(0x7ef252c);
  __pfree_continue = ABSOLUTE(0x7ef2530);
  pmalloc_unused_coninues_pages_check = ABSOLUTE(0x7ef2534);
  pmalloc_defrag_debug_callback_register = ABSOLUTE(0x7ef2538);
  cbuf_read = ABSOLUTE(0x7ef253c);
  cbuf_prewrite = ABSOLUTE(0x7ef2540);
  cbuf_updata_prewrite = ABSOLUTE(0x7ef2544);
  cbuf_discard_prewrite = ABSOLUTE(0x7ef2548);
  cbuf_write = ABSOLUTE(0x7ef254c);
  cbuf_is_write_able = ABSOLUTE(0x7ef2550);
  cbuf_write_alloc = ABSOLUTE(0x7ef2554);
  cbuf_write_updata = ABSOLUTE(0x7ef2558);
  cbuf_read_alloc = ABSOLUTE(0x7ef255c);
  cbuf_read_updata = ABSOLUTE(0x7ef2560);
  cbuf_init = ABSOLUTE(0x7ef2564);
  cbuf_clear = ABSOLUTE(0x7ef2568);
  cbuf_rewrite = ABSOLUTE(0x7ef256c);
  cbuf_get_writeptr = ABSOLUTE(0x7ef2570);
  cbuf_get_data_size = ABSOLUTE(0x7ef2574);
  cbuf_get_readptr = ABSOLUTE(0x7ef2578);
  cbuf_read_goback = ABSOLUTE(0x7ef257c);
  cbuf_get_data_len = ABSOLUTE(0x7ef2580);
  cbuf_read_alloc_len = ABSOLUTE(0x7ef2584);
  cbuf_read_alloc_len_updata = ABSOLUTE(0x7ef2588);
  lbuf_init = ABSOLUTE(0x7ef258c);
  lbuf_avaliable = ABSOLUTE(0x7ef2590);
  lbuf_state = ABSOLUTE(0x7ef2594);
  lbuf_dump = ABSOLUTE(0x7ef2598);
  lbuf_free_space = ABSOLUTE(0x7ef259c);
  lbuf_alloc = ABSOLUTE(0x7ef25a0);
  lbuf_remain_space = ABSOLUTE(0x7ef25a4);
  lbuf_realloc = ABSOLUTE(0x7ef25a8);
  lbuf_empty = ABSOLUTE(0x7ef25ac);
  lbuf_clear = ABSOLUTE(0x7ef25b0);
  lbuf_real_size = ABSOLUTE(0x7ef25b4);
  lbuf_inc_ref = ABSOLUTE(0x7ef25b8);
  lbuf_push = ABSOLUTE(0x7ef25bc);
  lbuf_traversal = ABSOLUTE(0x7ef25c0);
  lbuf_pop = ABSOLUTE(0x7ef25c4);
  lbuf_free_check = ABSOLUTE(0x7ef25c8);
  lbuf_free = ABSOLUTE(0x7ef25cc);
  sys_timer_init = ABSOLUTE(0x7ef25d0);
  sys_timer_add = ABSOLUTE(0x7ef25d4);
  sys_timeout_add = ABSOLUTE(0x7ef25d8);
  sys_timer_modify = ABSOLUTE(0x7ef25dc);
  sys_timer_re_run = ABSOLUTE(0x7ef25e0);
  sys_timer_set_user_data = ABSOLUTE(0x7ef25e4);
  sys_timer_get_user_data = ABSOLUTE(0x7ef25e8);
  sys_timer_del = ABSOLUTE(0x7ef25ec);
  sys_timeout_del = ABSOLUTE(0x7ef25f0);
  sys_timer_get_ms = ABSOLUTE(0x7ef25f4);
  __sys_timer_get_timeout = ABSOLUTE(0x7ef25f8);
  sys_timeout_add_2_task = ABSOLUTE(0x7ef25fc);
  timer_no_response_callback_register = ABSOLUTE(0x7ef2600);
  usr_timer_add = ABSOLUTE(0x7ef2604);
  usr_timer_del = ABSOLUTE(0x7ef2608);
  usr_timeout_add = ABSOLUTE(0x7ef260c);
  usr_timeout_del = ABSOLUTE(0x7ef2610);
  usr_timer_modify = ABSOLUTE(0x7ef2614);
  usr_timeout_modify = ABSOLUTE(0x7ef2618);
  usr_timer_schedule = ABSOLUTE(0x7ef261c);
  usr_timer_get_head = ABSOLUTE(0x7ef2620);
  jiffies = ABSOLUTE(0x7f2b79c);
  jiffies_unit = ABSOLUTE(0x7f2b7a0);
  jiffies_msec = ABSOLUTE(0x7ef2624);
  jiffies_msec2offset = ABSOLUTE(0x7ef2628);
  jiffies_offset2msec = ABSOLUTE(0x7ef262c);
  jiffies_usec = ABSOLUTE(0x7ef2630);
  jiffies_usec2offset = ABSOLUTE(0x7ef2634);
  jiffies_offset2usec = ABSOLUTE(0x7ef2638);
  jiffies_and_tick_cnt_debug_callback_register = ABSOLUTE(0x7ef263c);
  audio_jiffies_usec_rom = ABSOLUTE(0x7ef2640);
  ASCII_ToUpper = ABSOLUTE(0x7ef2644);
  ASCII_ToLower = ABSOLUTE(0x7ef2648);
  ASCII_StrCmp = ABSOLUTE(0x7ef264c);
  ASCII_StrCmpNoCase = ABSOLUTE(0x7ef2650);
  ASCII_IntToStr = ABSOLUTE(0x7ef2654);
  ASCII_StrToInt = ABSOLUTE(0x7ef2658);
  ASCII_StrToHex = ABSOLUTE(0x7ef265c);
  ASCII_StrLen = ABSOLUTE(0x7ef2660);
  ASCII_WStrLen = ABSOLUTE(0x7ef2664);
  JBHash = ABSOLUTE(0x7ef2668);
  ASCII_StrCmpNoCaseAll = ABSOLUTE(0x7ef266c);
  fatfs_init = ABSOLUTE(0x7ef2670);
  __enter_fs = ABSOLUTE(0x7ef2674);
  __exit_fs = ABSOLUTE(0x7ef2678);
  fat_f_hdl_create = ABSOLUTE(0x7ef267c);
  fat_f_hdl_release = ABSOLUTE(0x7ef2680);
  fat_scan_hdl_create = ABSOLUTE(0x7ef2684);
  fat_scan_hdl_ft_info_create = ABSOLUTE(0x7ef2688);
  fat_scan_hdl_release = ABSOLUTE(0x7ef268c);
  fat_fs_hdl_create = ABSOLUTE(0x7ef2690);
  fat_fs_hdl_release = ABSOLUTE(0x7ef2694);
  fat_fs_hdl_check = ABSOLUTE(0x7ef2698);
  fat_fs_hdl_file_add = ABSOLUTE(0x7ef269c);
  fat_fs_hdl_file_sub = ABSOLUTE(0x7ef26a0);
  __fat_fread = ABSOLUTE(0x7ef26a4);
  __fat_fseek = ABSOLUTE(0x7ef26a8);
  __fat_flen = ABSOLUTE(0x7ef26ac);
  __fat_fpos = ABSOLUTE(0x7ef26b0);
  __fat_fscan_interrupt = ABSOLUTE(0x7ef26b4);
  __fat_fscan = ABSOLUTE(0x7ef26b8);
  __fat_fscan_subpath_or_pre_dir = ABSOLUTE(0x7ef26bc);
  __fat_fscan_release = ABSOLUTE(0x7ef26c0);
  __fat_fsel = ABSOLUTE(0x7ef26c4);
  __fat_fget_free_space = ABSOLUTE(0x7ef26c8);
  __fat_fget_attr = ABSOLUTE(0x7ef26cc);
  __fat_fget_attrs = ABSOLUTE(0x7ef26d0);
  __fat_ftruncate = ABSOLUTE(0x7ef26d4);
  fget_name_fix = ABSOLUTE(0x7ef26d8);
  __fat_fget_path = ABSOLUTE(0x7ef26dc);
  __fat_fget_name = ABSOLUTE(0x7ef26e0);
  fattime2systime = ABSOLUTE(0x7ef26e4);
  fat_fget_rsv_info = ABSOLUTE(0x7ef26e8);
  ff_scan_notify = ABSOLUTE(0x7ef26ec);
  ff_update_saveinfo = ABSOLUTE(0x7ef26f0);
  ff_set_DirBaseInfo = ABSOLUTE(0x7ef26f4);
  ftype_compare = ABSOLUTE(0x7ef26f8);
  fs_load_file = ABSOLUTE(0x7ef26fc);
  f_loadFileInfo = ABSOLUTE(0x7ef2700);
  ff_scan_dir = ABSOLUTE(0x7ef2704);
  ff_fast_scan_files = ABSOLUTE(0x7ef2708);
  ff_getfile_totalindir = ABSOLUTE(0x7ef270c);
  f_opendir_by_name = ABSOLUTE(0x7ef2710);
  set_bp_info = ABSOLUTE(0x7ef2714);
  put_bp_info = ABSOLUTE(0x7ef2718);
  ff_scan = ABSOLUTE(0x7ef271c);
  ff_scan_subpath_or_pre_dir = ABSOLUTE(0x7ef2720);
  ff_delete_file = ABSOLUTE(0x7ef2724);
  open_file_bynumber = ABSOLUTE(0x7ef2728);
  open_file_by_clust = ABSOLUTE(0x7ef272c);
  open_file_by_path = ABSOLUTE(0x7ef2730);
  ff_select_file = ABSOLUTE(0x7ef2734);
  fs_open_dir_info = ABSOLUTE(0x7ef2738);
  fs_exit_dir_info = ABSOLUTE(0x7ef273c);
  decode_lfn = ABSOLUTE(0x7ef2740);
  fs_lfn_deal = ABSOLUTE(0x7ef2744);
  fs_get_dir_info = ABSOLUTE(0x7ef2748);
  fs_getfile_byname_indir = ABSOLUTE(0x7ef274c);
  check_filenum = ABSOLUTE(0x7ef2750);
  fs_getfolder_fileinfo = ABSOLUTE(0x7ef2754);
  str_get_num = ABSOLUTE(0x7ef2758);
  my_pow10 = ABSOLUTE(0x7ef275c);
  check_file_num = ABSOLUTE(0x7ef2760);
  fs_enterfloder_fileinfo = ABSOLUTE(0x7ef2764);
  f_PickOutName = ABSOLUTE(0x7ef2768);
  f_Getname = ABSOLUTE(0x7ef276c);
  check_zero = ABSOLUTE(0x7ef2770);
  check_space = ABSOLUTE(0x7ef2774);
  long_name_fix = ABSOLUTE(0x7ef2778);
  f_Getpath = ABSOLUTE(0x7ef277c);
  fat_get_free_space = ABSOLUTE(0x7ef2780);
  fat_set_datetime_info = ABSOLUTE(0x7ef2784);
  f_GetTimeDate = ABSOLUTE(0x7ef2788);
  hidden_file = ABSOLUTE(0x7ef278c);
  ld_word_func = ABSOLUTE(0x7ef2790);
  ld_dword_func = ABSOLUTE(0x7ef2794);
  st_word_func = ABSOLUTE(0x7ef2798);
  st_dword_func = ABSOLUTE(0x7ef279c);
  get_powerof2 = ABSOLUTE(0x7ef27a0);
  UL1_SHIFT_R = ABSOLUTE(0x7ef27a4);
  UL1_SHIFT = ABSOLUTE(0x7ef27a8);
  file_name_cmp = ABSOLUTE(0x7ef27ac);
  get_fat_extern = ABSOLUTE(0x7ef27b0);
  clust2sect = ABSOLUTE(0x7ef27b4);
  move_window = ABSOLUTE(0x7ef27b8);
  load_dirinfo = ABSOLUTE(0x7ef27bc);
  f_opendir = ABSOLUTE(0x7ef27c0);
  f_readnextdir = ABSOLUTE(0x7ef27c4);
  f_GetName = ABSOLUTE(0x7ef27c8);
  create_name = ABSOLUTE(0x7ef27cc);
  create_exfat_name = ABSOLUTE(0x7ef27d0);
  f_open_by_dirinfo = ABSOLUTE(0x7ef27d4);
  f_read = ABSOLUTE(0x7ef27d8);
  f_seek = ABSOLUTE(0x7ef27dc);
  f_save_table = ABSOLUTE(0x7ef27e0);
  f_tell_status = ABSOLUTE(0x7ef27e4);
  f_seek_save_table = ABSOLUTE(0x7ef27e8);
  f_seek_to_base = ABSOLUTE(0x7ef27ec);
  follow_path = ABSOLUTE(0x7ef27f0);
  dir_find_extern = ABSOLUTE(0x7ef27f4);
  get_cluster = ABSOLUTE(0x7ef27f8);
  dir_next = ABSOLUTE(0x7ef27fc);
  get_fat_by_obj = ABSOLUTE(0x7ef2800);
  lfn_decode = ABSOLUTE(0x7ef2804);
  f_get_path_dj = ABSOLUTE(0x7ef2808);
  mbr_scan = ABSOLUTE(0x7ef280c);
  ff_wtoupper = ABSOLUTE(0x7ef2810);
  utf8_check = ABSOLUTE(0x7ef2814);
  Unicode2UTF8 = ABSOLUTE(0x7ef2818);
  UTF82Unicode = ABSOLUTE(0x7ef281c);
  resfile_open = ABSOLUTE(0x7ef2820);
  resfile_read = ABSOLUTE(0x7ef2824);
  resfile_write = ABSOLUTE(0x7ef2828);
  resfile_seek = ABSOLUTE(0x7ef282c);
  resfile_get_len = ABSOLUTE(0x7ef2830);
  resfile_get_pos = ABSOLUTE(0x7ef2834);
  resfile_close = ABSOLUTE(0x7ef2838);
  resfile_get_attrs = ABSOLUTE(0x7ef283c);
  resfile_get_name = ABSOLUTE(0x7ef2840);
  sdfile_init = ABSOLUTE(0x7ef2844);
  sdfile_get_burn_code = ABSOLUTE(0x7ef2848);
  sdfile_head_addr_get = ABSOLUTE(0x7ef284c);
  sdfile_flash_addr2cpu_addr = ABSOLUTE(0x7ef2850);
  sdfile_cpu_addr2flash_addr = ABSOLUTE(0x7ef2854);
  sdfile_get_votp_cfg_addr_len = ABSOLUTE(0x7ef2858);
  sdfile_get_ini_cfg_addr_len = ABSOLUTE(0x7ef285c);
  jlfs_get_isd_cfg_ptr = ABSOLUTE(0x7ef2860);
  sdfile_get_vm_info = ABSOLUTE(0x7ef2864);
  __sdfile_path_get_name = ABSOLUTE(0x7ef2868);
  sdfile_open_app_file = ABSOLUTE(0x7ef286c);
  sdfile_open_ext_res_file = ABSOLUTE(0x7ef2870);
  sdfile_open_res_file = ABSOLUTE(0x7ef2874);
  sdfile_get_ext_res_part_addr = ABSOLUTE(0x7ef2878);
  sdfile_get_app_part_addr = ABSOLUTE(0x7ef287c);
  sdfile_get_res_part_addr = ABSOLUTE(0x7ef2880);
  sdfile_open = ABSOLUTE(0x7ef2884);
  sdfile_read = ABSOLUTE(0x7ef2888);
  sdfile_seek = ABSOLUTE(0x7ef288c);
  sdfile_get_flash_head = ABSOLUTE(0x7ef2890);
  sdfile_write = ABSOLUTE(0x7ef2894);
  sdfile_close = ABSOLUTE(0x7ef2898);
  sdfile_len = ABSOLUTE(0x7ef289c);
  sdfile_pos = ABSOLUTE(0x7ef28a0);
  sdfile_get_name = ABSOLUTE(0x7ef28a4);
  sdfile_get_attrs = ABSOLUTE(0x7ef28a8);
  sdfile_get_disk_capacity = ABSOLUTE(0x7ef28ac);
  sdfile_delete_data = ABSOLUTE(0x7ef28b0);
  vm_obj = ABSOLUTE(0x7f2b328);
  vm_manage = ABSOLUTE(0x7f2b300);
  get_syscfg_vm_ops = ABSOLUTE(0x7ef28b4);
  sfc_read = ABSOLUTE(0x7ef28b8);
  sfc_write = ABSOLUTE(0x7ef28bc);
  sfc_erase = ABSOLUTE(0x7ef28c0);
  sfc_erase_zone = ABSOLUTE(0x7ef28c4);
  vm_check_all = ABSOLUTE(0x7ef28c8);
  vm_status = ABSOLUTE(0x7ef28cc);
  vm_read_flash = ABSOLUTE(0x7ef28d0);
  vm_read = ABSOLUTE(0x7ef28d4);
  vm_write_flash = ABSOLUTE(0x7ef28d8);
  vm_write = ABSOLUTE(0x7ef28dc);
  vm_close = ABSOLUTE(0x7ef28e0);
  vm_open = ABSOLUTE(0x7ef28e4);
  vm_erase_the_index = ABSOLUTE(0x7ef28e8);
  vm_eraser = ABSOLUTE(0x7ef28ec);
  vm_init = ABSOLUTE(0x7ef28f0);
  vm_update_recover_rom = ABSOLUTE(0x7ef28f4);
  vm_backup_for_update = ABSOLUTE(0x7ef28f8);
  vm_defrag_for_update = ABSOLUTE(0x7ef28fc);
  vm_warning_line_check = ABSOLUTE(0x7ef2900);
  vm_write_ram_list_check = ABSOLUTE(0x7ef2904);
  vm_init_check = ABSOLUTE(0x7ef2908);
  vm_write_slot_setting = ABSOLUTE(0x7ef290c);
  vm_warning_line_setting = ABSOLUTE(0x7ef2910);
  vm_get_magic_w_len_and_offset = ABSOLUTE(0x7ef2914);
  set_protect_info = ABSOLUTE(0x7ef2918);
  bt_vm_interface = ABSOLUTE(0x7ef291c);
  maskrom_vm_init = ABSOLUTE(0x7ef2920);
  maskrom_vm_ram_init = ABSOLUTE(0x7ef2924);
  vm_ram_read = ABSOLUTE(0x7ef2928);
  vm_ram_write = ABSOLUTE(0x7ef292c);
  vm_flush2flash = ABSOLUTE(0x7ef2930);
  vm_write_ram_off = ABSOLUTE(0x7ef2934);
  get_vm_ram_data_used_size = ABSOLUTE(0x7ef2938);
  vm_ram_direct_2_flash_switch = ABSOLUTE(0x7ef293c);
  get_vm_ram_direct_2_flash_switch = ABSOLUTE(0x7ef2940);
  get_vm_ram_storage_enable = ABSOLUTE(0x7ef2944);
  syscfg_file_open = ABSOLUTE(0x7ef2948);
  syscfg_file_close = ABSOLUTE(0x7ef294c);
  get_syscfg_bin_ops = ABSOLUTE(0x7ef2950);
  get_syscfg_bin_cfg = ABSOLUTE(0x7ef2954);
  get_syscfg_btif_ops = ABSOLUTE(0x7ef2958);
  get_syscfg_btif_cfg = ABSOLUTE(0x7ef295c);
  votp_read = ABSOLUTE(0x7ef2960);
  votp_get_ptr = ABSOLUTE(0x7ef2964);
  votp_write = ABSOLUTE(0x7ef2968);
  syscfg_otp_get_item_data_by_id_ptr = ABSOLUTE(0x7ef296c);
  get_syscfg_otp_ops = ABSOLUTE(0x7ef2970);
  syscfg_read = ABSOLUTE(0x7ef2974);
  syscfg_read_item = ABSOLUTE(0x7ef2978);
  syscfg_write = ABSOLUTE(0x7ef297c);
  syscfg_dma_write = ABSOLUTE(0x7ef2980);
  syscfg_read_string = ABSOLUTE(0x7ef2984);
  syscfg_ptr_read = ABSOLUTE(0x7ef2988);
  syscfg_tools_init_rom = ABSOLUTE(0x7ef298c);
  maskrom_cfg_tool_init = ABSOLUTE(0x7ef2990);
  maskrom_syscfg_ops_off_set = ABSOLUTE(0x7ef2994);
  get_sbc_frame_info = ABSOLUTE(0x7ef2998);
  get_sbc_dec_ops = ABSOLUTE(0x7ef299c);
  sbc_dec_loop_u = ABSOLUTE(0x7ef29a0);
  sbc_unpack_frame_u = ABSOLUTE(0x7ef29a4);
  sbc_synthesize_audio_u = ABSOLUTE(0x7ef29a8);
  sbc_oput_deal_normal = ABSOLUTE(0x7ef29ac);
  sbc_oput_deal_To_ch2 = ABSOLUTE(0x7ef29b0);
  sbc_bit_offset4 = ABSOLUTE(0x7ea5480);
  sbc_bit_offset8 = ABSOLUTE(0x7ea54c0);
  sbc_proto4_m0 = ABSOLUTE(0x7ea5540);
  sbc_proto4_m1 = ABSOLUTE(0x7ea5590);
  sbc_proto8_m0 = ABSOLUTE(0x7ea55e0);
  sbc_proto8_m1 = ABSOLUTE(0x7ea5680);
  syn_matrix4 = ABSOLUTE(0x7ea5720);
  syn_matrix8 = ABSOLUTE(0x7ea57a0);
  crc8_table = ABSOLUTE(0x7ea5380);
  sbc_div_new_table = ABSOLUTE(0x7ea59a0);
  get_msbc_enc_ops = ABSOLUTE(0x7ef29b4);
  get_msbc_dec_ops = ABSOLUTE(0x7ef29b8);
  msbc_enc_loop = ABSOLUTE(0x7ef29bc);
  msbc_dec_loop = ABSOLUTE(0x7ef29c0);
  msbc_synthesize_audio = ABSOLUTE(0x7ef29c4);
  input8_idx = ABSOLUTE(0x7ea5a0c);
  sbc_offset8_16k = ABSOLUTE(0x7ea5a04);
  analysis_consts_fixed8_simd_even = ABSOLUTE(0x7ea5a1c);
  analysis_consts_fixed8_simd_odd = ABSOLUTE(0x7ea5c5c);
  get_mp3_ops = ABSOLUTE(0x7ef29c8);
  mpegaudio_synth_full = ABSOLUTE(0x7ef29cc);
  mp3_decode = ABSOLUTE(0x7ef29d0);
  mpeg_decode_header = ABSOLUTE(0x7ef29d4);
  pre_decode = ABSOLUTE(0x7ea5e9c);
  music_decode = ABSOLUTE(0x7ea5eac);
  mp3_decoder_ops = ABSOLUTE(0x7ea754c);
  D_windowtab = ABSOLUTE(0x7ea6ccc);
  drc_advance_db2mag = ABSOLUTE(0x7ef29d8);
  drc_advance_mag2db = ABSOLUTE(0x7ef29dc);
  DrcAdvanceRmsFollowProcess24 = ABSOLUTE(0x7ef29e0);
  DrcAdvancePeakFollowProcess = ABSOLUTE(0x7ef29e4);
  DrcAdvanceGainProcess = ABSOLUTE(0x7ef29e8);
  DrcAdvance32To32RunTwo = ABSOLUTE(0x7ef29ec);
  DrcAdvance32To16RunTwo = ABSOLUTE(0x7ef29f0);
  DrcAdvance16To16RunTwo = ABSOLUTE(0x7ef29f4);
  DrcAdvance16To32RunTwo = ABSOLUTE(0x7ef29f8);
  DrcAdvanceLookAhead32To32RunTwo = ABSOLUTE(0x7ef29fc);
  DrcAdvanceLookAhead32To16RunTwo = ABSOLUTE(0x7ef2a00);
  DrcAdvanceRun = ABSOLUTE(0x7ef2a04);
  LimiterRun32To32 = ABSOLUTE(0x7ef2a08);
  LimiterLookAheadRun32To32 = ABSOLUTE(0x7ef2a0c);
  LimiterRun32To16 = ABSOLUTE(0x7ef2a10);
  LimiterLookAheadRun32To16 = ABSOLUTE(0x7ef2a14);
  design_lp = ABSOLUTE(0x7ef2a18);
  design_hp = ABSOLUTE(0x7ef2a1c);
  design_pe = ABSOLUTE(0x7ef2a20);
  design_ls = ABSOLUTE(0x7ef2a24);
  design_hs = ABSOLUTE(0x7ef2a28);
  butterworth_lp_design = ABSOLUTE(0x7ef2a2c);
  butterworth_hp_design = ABSOLUTE(0x7ef2a30);
  design_ls_Q = ABSOLUTE(0x7ef2a34);
  design_hs_Q = ABSOLUTE(0x7ef2a38);
  eq_db2mag = ABSOLUTE(0x7ef2a3c);
  eq_stable_check = ABSOLUTE(0x7ef2a40);
  get_wtgv2dec_ops = ABSOLUTE(0x7ef2a44);
  wtgv2_silk_Decode = ABSOLUTE(0x7ef2a48);
  wtgv2_silk_decode_frame = ABSOLUTE(0x7ef2a4c);
  wtgv2_silk_decoder_set_fs = ABSOLUTE(0x7ef2a50);
  wtgv2_silk_decode_indices = ABSOLUTE(0x7ef2a54);
  wtgv2_silk_decode_pulses = ABSOLUTE(0x7ef2a58);
  wtgv2_silk_decode_parameters = ABSOLUTE(0x7ef2a5c);
  wtgv2_silk_decode_core = ABSOLUTE(0x7ef2a60);
  wtgv2_silk_NLSF_CB_NB_MB = ABSOLUTE(0x7ea92cc);
  wtgv2_LSFCosTab_FIX_Q12 = ABSOLUTE(0x7ea91c8);
  icdf_global_table = ABSOLUTE(0x7ea97c4);
  ecc_secp256r1_verify = ABSOLUTE(0x7ef2a64);
  ecc_verify_with_sha256 = ABSOLUTE(0x7ef2a68);
  cryto_reset_bits_size = ABSOLUTE(0x7ef2a6c);
  g_hash_function = ABSOLUTE(0x7ef2a70);
  f1_hash_function = ABSOLUTE(0x7ef2a74);
  f2_hash_function = ABSOLUTE(0x7ef2a78);
  f3_hash_function = ABSOLUTE(0x7ef2a7c);
  h2_hash_function = ABSOLUTE(0x7ef2a80);
  h3_hash_function = ABSOLUTE(0x7ef2a84);
  h4_hash_function = ABSOLUTE(0x7ef2a88);
  h5_hash_function = ABSOLUTE(0x7ef2a8c);
  g_function = ABSOLUTE(0x7ef2a90);
  f1_function = ABSOLUTE(0x7ef2a94);
  f2_function = ABSOLUTE(0x7ef2a98);
  f3_function = ABSOLUTE(0x7ef2a9c);
  h3_function = ABSOLUTE(0x7ef2aa0);
  h4_function = ABSOLUTE(0x7ef2aa4);
  h5_function = ABSOLUTE(0x7ef2aa8);
  sha256Compute = ABSOLUTE(0x7ef2aac);
  uECC_compute_public_key = ABSOLUTE(0x7ef2ab0);
  uECC_valid_public_key = ABSOLUTE(0x7ef2ab4);
  uECC_make_key = ABSOLUTE(0x7ef2ab8);
  uECC_shared_secret = ABSOLUTE(0x7ef2abc);
  uECC_compress = ABSOLUTE(0x7ef2ac0);
  uECC_decompress = ABSOLUTE(0x7ef2ac4);
  uECC_vli_numBits = ABSOLUTE(0x7ef2ac8);
  hmacInit = ABSOLUTE(0x7ef2acc);
  hmacUpdate = ABSOLUTE(0x7ef2ad0);
  hmacFinal = ABSOLUTE(0x7ef2ad4);
  bi_initialize = ABSOLUTE(0x7ef2ad8);
  bi_read_from_byte = ABSOLUTE(0x7ef2adc);
  bi_poly_mod2 = ABSOLUTE(0x7ef2ae0);
  bi_poly_mul = ABSOLUTE(0x7ef2ae4);
  trim = ABSOLUTE(0x7ef2ae8);
  bi_wirte_to_byte = ABSOLUTE(0x7ef2aec);
  bi_free = ABSOLUTE(0x7ef2af0);
  bi_terminate = ABSOLUTE(0x7ef2af4);
  uECC_vli_isZero = ABSOLUTE(0x7ef2af8);
  uECC_vli_modSquare_fast = ABSOLUTE(0x7ef2afc);
  uECC_vli_modMult_fast = ABSOLUTE(0x7ef2b00);
  uECC_vli_modAdd = ABSOLUTE(0x7ef2b04);
  uECC_vli_modSub = ABSOLUTE(0x7ef2b08);
  uECC_vli_testBit = ABSOLUTE(0x7ef2b0c);
  uECC_vli_add = ABSOLUTE(0x7ef2b10);
  uECC_vli_rshift1 = ABSOLUTE(0x7ef2b14);
  uECC_vli_set = ABSOLUTE(0x7ef2b18);
  uECC_vli_sub = ABSOLUTE(0x7ef2b1c);
  uECC_vli_cmp_unsafe = ABSOLUTE(0x7ef2b20);
  uECC_set_rng = ABSOLUTE(0x7ef2b24);
  get_cvsd_codec_ops = ABSOLUTE(0x7ef2b28);
  btstack_rom_bss_size = ABSOLUTE(0x6c);
  btstack_rom_bss_begin = ABSOLUTE(0x7f2bc28);
  btstack_rom_bss_end = ABSOLUTE(0x7f2bc94);
  btstack_linked_list_empty = ABSOLUTE(0x7ef2b2c);
  btstack_linked_list_get_last_item = ABSOLUTE(0x7ef2b30);
  btstack_linked_list_add = ABSOLUTE(0x7ef2b34);
  btstack_linked_list_add_tail = ABSOLUTE(0x7ef2b38);
  btstack_linked_list_remove = ABSOLUTE(0x7ef2b3c);
  btstack_linked_list_count = ABSOLUTE(0x7ef2b40);
  btstack_linked_list_get_first_item = ABSOLUTE(0x7ef2b44);
  btstack_linked_list_pop = ABSOLUTE(0x7ef2b48);
  btstack_linked_list_iterator_init = ABSOLUTE(0x7ef2b4c);
  btstack_linked_list_iterator_has_next = ABSOLUTE(0x7ef2b50);
  btstack_linked_list_iterator_next = ABSOLUTE(0x7ef2b54);
  btstack_linked_list_iterator_remove = ABSOLUTE(0x7ef2b58);
  btstack_set_timer = ABSOLUTE(0x7ef2b5c);
  btstack_run_loop_remove_timer = ABSOLUTE(0x7ef2b60);
  stack_run_loop_register = ABSOLUTE(0x7ef2b64);
  stack_run_loop_remove = ABSOLUTE(0x7ef2b68);
  bt_profile_loop = ABSOLUTE(0x7ef2b6c);
  little_endian_read_16 = ABSOLUTE(0x7ef2b70);
  little_endian_read_24 = ABSOLUTE(0x7ef2b74);
  little_endian_read_32 = ABSOLUTE(0x7ef2b78);
  little_endian_store_16 = ABSOLUTE(0x7ef2b7c);
  little_endian_store_32 = ABSOLUTE(0x7ef2b80);
  big_endian_read_16 = ABSOLUTE(0x7ef2b84);
  big_endian_read_32 = ABSOLUTE(0x7ef2b88);
  big_endian_store_16 = ABSOLUTE(0x7ef2b8c);
  big_endian_store_32 = ABSOLUTE(0x7ef2b90);
  reverse_bytes = ABSOLUTE(0x7ef2b94);
  reverse_24 = ABSOLUTE(0x7ef2b98);
  reverse_48 = ABSOLUTE(0x7ef2b9c);
  reverse_56 = ABSOLUTE(0x7ef2ba0);
  reverse_64 = ABSOLUTE(0x7ef2ba4);
  reverse_128 = ABSOLUTE(0x7ef2ba8);
  reverse_256 = ABSOLUTE(0x7ef2bac);
  reverse_bd_addr = ABSOLUTE(0x7ef2bb0);
  bt_store_16 = ABSOLUTE(0x7ef2bb4);
  bt_store_32 = ABSOLUTE(0x7ef2bb8);
  net_store_16 = ABSOLUTE(0x7ef2bbc);
  net_store_32 = ABSOLUTE(0x7ef2bc0);
  bt_flip_addr = ABSOLUTE(0x7ef2bc4);
  swapX = ABSOLUTE(0x7ef2bc8);
  swap24 = ABSOLUTE(0x7ef2bcc);
  swap48 = ABSOLUTE(0x7ef2bd0);
  swap56 = ABSOLUTE(0x7ef2bd4);
  swap64 = ABSOLUTE(0x7ef2bd8);
  swap128 = ABSOLUTE(0x7ef2bdc);
  btstack_min = ABSOLUTE(0x7ef2be0);
  uuid_add_bluetooth_prefix = ABSOLUTE(0x7ef2be4);
  uuid_has_bluetooth_prefix = ABSOLUTE(0x7ef2be8);
  memory_pool_free = ABSOLUTE(0x7ef2bec);
  memory_pool_create = ABSOLUTE(0x7ef2bf0);
  memory_pool_get = ABSOLUTE(0x7ef2bf4);
  bt_music_info_handle_register = ABSOLUTE(0x7ef2bf8);
  bt_music_info_id3_handle_register = ABSOLUTE(0x7ef2bfc);
  bt_avrcp_image_handle_register = ABSOLUTE(0x7ef2c00);
  bt_music_vol_change_handle_register = ABSOLUTE(0x7ef2c04);
  is_support_vol_sync = ABSOLUTE(0x7ef2c08);
  profile_function_status_handle_register = ABSOLUTE(0x7ef2c0c);
  profile_string_info_update_callback_register = ABSOLUTE(0x7ef2c10);
  profile_channels_status_handle_register = ABSOLUTE(0x7ef2c14);
  bt_read_remote_name_handle_register = ABSOLUTE(0x7ef2c18);
  bt_get_battery_percent_handle_register = ABSOLUTE(0x7ef2c1c);
  bt_get_battery_value_handle_register = ABSOLUTE(0x7ef2c20);
  bt_spp_data_deal_handle_register = ABSOLUTE(0x7ef2c24);
  bt_fast_test_handle_register = ABSOLUTE(0x7ef2c28);
  bt_dut_test_handle_register = ABSOLUTE(0x7ef2c2c);
  bt_inquiry_result_handle_register = ABSOLUTE(0x7ef2c30);
  a2dp_connect_status_register = ABSOLUTE(0x7ef2c34);
  bt_system_timer_register = ABSOLUTE(0x7ef2c38);
  bt_mem_enter_mutex_register = ABSOLUTE(0x7ef2c3c);
  bt_profile_get_some_flags_handle_register = ABSOLUTE(0x7ef2c40);
  bt_set_auto_conn_device_num = ABSOLUTE(0x7ef2c44);
  bt_set_support_msbc_flag = ABSOLUTE(0x7ef2c48);
  bt_set_support_aac_flag = ABSOLUTE(0x7ef2c4c);
  bt_set_support_ldac_flag = ABSOLUTE(0x7ef2c50);
  bt_set_support_lhdc_flag = ABSOLUTE(0x7ef2c54);
  bt_set_support_lhdc_v5_flag = ABSOLUTE(0x7ef2c58);
  bt_set_support_non_a2dp_flag = ABSOLUTE(0x7ef2c5c);
  bt_set_simple_pair_flag = ABSOLUTE(0x7ef2c60);
  bt_change_hci_class_type = ABSOLUTE(0x7ef2c64);
  bt_set_super_timeout_value = ABSOLUTE(0x7ef2c68);
  bt_set_page_timeout_value = ABSOLUTE(0x7ef2c6c);
  bt_set_sbc_cap_bitpool = ABSOLUTE(0x7ef2c70);
  bt_set_a2dp_ldac_sampling_freq = ABSOLUTE(0x7ef2c74);
  bt_set_a2dp_lhdc_v5_sampling_freq = ABSOLUTE(0x7ef2c78);
  bt_emitter_set_enable_flag = ABSOLUTE(0x7ef2c7c);
  bt_get_remote_test_flag = ABSOLUTE(0x7ef2c80);
  bt_set_remote_test_flag = ABSOLUTE(0x7ef2c84);
  bt_set_user_ctrl_conn_num = ABSOLUTE(0x7ef2c88);
  bt_set_update_battery_time = ABSOLUTE(0x7ef2c8c);
  bt_set_disable_sco_flag = ABSOLUTE(0x7ef2c90);
  bt_set_simple_pair_param = ABSOLUTE(0x7ef2c94);
  bt_set_a2dp_discover_delay_time = ABSOLUTE(0x7ef2c98);
  stack_send_infor_2_user = ABSOLUTE(0x7ef2c9c);
  set_default_delay_report_time = ABSOLUTE(0x7ef2ca0);
  set_delay_report_time = ABSOLUTE(0x7ef2ca4);
  get_delay_report_time = ABSOLUTE(0x7ef2ca8);
  bt_set_max_remote_device_number = ABSOLUTE(0x7ef2cac);
  bt_profile_check_rfcomm_ch_type_handle_register = ABSOLUTE(0x7ef2cb0);
  bt_set_a2dp_support_delay_report = ABSOLUTE(0x7ef2cb4);
  bt_profile_crc16_handle_register = ABSOLUTE(0x7ef2cb8);
  bt_profile_stack_assert_handle_register = ABSOLUTE(0x7ef2cbc);
  bt_malloc_and_free_register = ABSOLUTE(0x7ef2cc0);
  bt_set_user_interface_struct_ptr = ABSOLUTE(0x7ef2cc4);
  bt_set_stack_config_struct_ptr = ABSOLUTE(0x7ef2cc8);
  bt_irq_disable_and_enable_register = ABSOLUTE(0x7ef2ccc);
  bt_profile_get_cid_to_connect_handle_register = ABSOLUTE(0x7ef2cd0);
  __bt_profile_enable = ABSOLUTE(0x7ef2cd4);
  bt_profile_a2dp_source_set_media_codec_handle_register = ABSOLUTE(0x7ef2cd8);
  bt_profile_search_info_decode_handle_register = ABSOLUTE(0x7ef2cdc);
  bt_profile_sdp_info_filter_handle_register = ABSOLUTE(0x7ef2ce0);
  bt_profile_hfp_at_parse_before_handle_register = ABSOLUTE(0x7ef2ce4);
  bt_spp_data_deal_for_default_ch_handle_register = ABSOLUTE(0x7ef2ce8);
  bt_avdtp_sep_get_callback = ABSOLUTE(0x7ef2cec);
  l2cap_outgoing_acl_len = ABSOLUTE(0x7ef2cf0);
  l2cap_create_signaling_internal_bredr = ABSOLUTE(0x7ef2cf4);
  l2cap_create_signaling_internal_le = ABSOLUTE(0x7ef2cf8);
  set_l2cap_max_mtu_in_rom = ABSOLUTE(0x7ef2cfc);
  get_l2cap_max_mtu_in_rom = ABSOLUTE(0x7ef2d00);
  rom_interface_ptr_init = ABSOLUTE(0x7ef2d04);
  hci_get_outgoing_acl_packet_buffer_in_rom = ABSOLUTE(0x7ef2d08);
  l2cap_send_prepared_in_rom = ABSOLUTE(0x7ef2d0c);
  l2cap_get_btaddr_via_local_cid = ABSOLUTE(0x7ef2d10);
  rfcomm_get_next_client_cid = ABSOLUTE(0x7ef2d14);
  rfcomm_clear_client_cid = ABSOLUTE(0x7ef2d18);
  l2cap_can_send_packet_now = ABSOLUTE(0x7ef2d1c);
  l2cap_create_channel_internal = ABSOLUTE(0x7ef2d20);
  l2cap_disconnect_internal = ABSOLUTE(0x7ef2d24);
  l2cap_accept_connection_internal = ABSOLUTE(0x7ef2d28);
  l2cap_decline_connection_internal = ABSOLUTE(0x7ef2d2c);
  l2cap_send_internal = ABSOLUTE(0x7ef2d30);
  btstack_memory_rfcomm_pool_in_rom_init = ABSOLUTE(0x7ef2d34);
  btstack_memory_rfcomm_multiplexer_get_in_rom = ABSOLUTE(0x7ef2d38);
  btstack_memory_rfcomm_multiplexer_free_in_rom = ABSOLUTE(0x7ef2d3c);
  btstack_memory_rfcomm_service_get_in_rom = ABSOLUTE(0x7ef2d40);
  btstack_memory_rfcomm_service_free_in_rom = ABSOLUTE(0x7ef2d44);
  btstack_memory_rfcomm_channel_get_in_rom = ABSOLUTE(0x7ef2d48);
  btstack_memory_rfcomm_channel_free_in_rom = ABSOLUTE(0x7ef2d4c);
  a2dp_open_ind = ABSOLUTE(0x7ef2d50);
  a2dp_close_ind = ABSOLUTE(0x7ef2d54);
  a2dp_start_ind = ABSOLUTE(0x7ef2d58);
  a2dp_suspend_ind = ABSOLUTE(0x7ef2d5c);
  a2dp_abort = ABSOLUTE(0x7ef2d60);
  a2dp_sep_ind_sbc = ABSOLUTE(0x7ec5bd4);
  __a2dp_conn_for_addr = ABSOLUTE(0x7ef2d64);
  bt_set_aac_bitrate = ABSOLUTE(0x7ef2d68);
  bt_a2dp_check_streaming_number = ABSOLUTE(0x7ef2d6c);
  __close_all_a2dp_media_coder = ABSOLUTE(0x7ef2d70);
  get_a2dp_sink_code_type = ABSOLUTE(0x7ef2d74);
  __a2dp_conn_send_discover_cnt = ABSOLUTE(0x7ef2d78);
  a2dp_send_cmd = ABSOLUTE(0x7ef2d7c);
  a2dp_init = ABSOLUTE(0x7ef2d80);
  a2dp_core_data_for_send = ABSOLUTE(0x7ef2d84);
  a2dp_core_data_for_set = ABSOLUTE(0x7ef2d88);
  a2dp_suspend = ABSOLUTE(0x7ef2d8c);
  a2dp_resume = ABSOLUTE(0x7ef2d90);
  a2dp_release = ABSOLUTE(0x7ef2d94);
  a2dp_get_volume_while_no_avctp = ABSOLUTE(0x7ef2d98);
  a2dp_source_api_init = ABSOLUTE(0x7ef2d9c);
  __sink_media_codec = ABSOLUTE(0x7ef2da0);
  __sink_media_codec_not_check_inuse = ABSOLUTE(0x7ef2da4);
  __sink_media_close = ABSOLUTE(0x7ef2da8);
  a2dp_sink_init_sink_codec = ABSOLUTE(0x7ef2dac);
  a2dp_source_init_sourch_codec = ABSOLUTE(0x7ef2db0);
  __a2dp_packet_handler = ABSOLUTE(0x7ef2db4);
  avdtp_packet_handler = ABSOLUTE(0x7ef2db8);
  send_request = ABSOLUTE(0x7ef2dbc);
  avdtp_core_data_for_send = ABSOLUTE(0x7ef2dc0);
  avdtp_tws_local_sep_deal = ABSOLUTE(0x7ef2dc4);
  avdtp_core_data_for_set = ABSOLUTE(0x7ef2dc8);
  __avctp_conn_for_addr = ABSOLUTE(0x7ef2dcc);
  __avctp_conn_for_channel = ABSOLUTE(0x7ef2dd0);
  avctp_send_vendordep = ABSOLUTE(0x7ef2dd4);
  avctp_send_vendordep_req = ABSOLUTE(0x7ef2dd8);
  avctp_get_sync_default_volume_every_time = ABSOLUTE(0x7ef2ddc);
  avctp_get_need_default_volume = ABSOLUTE(0x7ef2de0);
  set_cmd_pending_bit = ABSOLUTE(0x7ef2de4);
  avctp_try_send = ABSOLUTE(0x7ef2de8);
  bt_get_music_volume = ABSOLUTE(0x7ef2dec);
  avctp_init = ABSOLUTE(0x7ef2df0);
  avctp_core_data_for_send = ABSOLUTE(0x7ef2df4);
  avctp_core_data_for_set = ABSOLUTE(0x7ef2df8);
  avctp_cmd_send_state = ABSOLUTE(0x7ef2dfc);
  avctp_get_remote_vol_sync = ABSOLUTE(0x7ef2e00);
  get_pp_key_statue = ABSOLUTE(0x7ef2e04);
  __avctp_packet_handler = ABSOLUTE(0x7ef2e08);
  avctp_suspend = ABSOLUTE(0x7ef2e0c);
  avctp_resume = ABSOLUTE(0x7ef2e10);
  avctp_release = ABSOLUTE(0x7ef2e14);
  is_hfp_connecting_for_addr = ABSOLUTE(0x7ef2e18);
  __hfp_conn_for_addr = ABSOLUTE(0x7ef2e1c);
  hfp_check_conn_for_rfcomm_id = ABSOLUTE(0x7ef2e20);
  hfp_profile_init = ABSOLUTE(0x7ef2e24);
  hfp_send_cmd_io_ctrl = ABSOLUTE(0x7ef2e28);
  hfp_send_bcc_cmd = ABSOLUTE(0x7ef2e2c);
  hfp_refresh_siri_state = ABSOLUTE(0x7ef2e30);
  hfp_get_speak_vol_for_addr = ABSOLUTE(0x7ef2e34);
  hfp_core_data_for_send = ABSOLUTE(0x7ef2e38);
  hfp_core_data_for_set = ABSOLUTE(0x7ef2e3c);
  check_hfp_resend_data = ABSOLUTE(0x7ef2e40);
  hfp_remove_siri_timer_when_esco_open = ABSOLUTE(0x7ef2e44);
  hfp_suspend = ABSOLUTE(0x7ef2e48);
  hfp_resume = ABSOLUTE(0x7ef2e4c);
  hfp_release = ABSOLUTE(0x7ef2e50);
  hid_init = ABSOLUTE(0x7ef2e54);
  hid_send_cmd_ioctrl = ABSOLUTE(0x7ef2e58);
  hid_core_data_for_send = ABSOLUTE(0x7ef2e5c);
  hid_core_data_for_set = ABSOLUTE(0x7ef2e60);
  hid_diy_data_try_send = ABSOLUTE(0x7ef2e64);
  hid_diy_regiest_callback = ABSOLUTE(0x7ef2e68);
  hid_send_step_state = ABSOLUTE(0x7ef2e6c);
  __hid_ctrl_packet_handler = ABSOLUTE(0x7ef2e70);
  __hid_interrupt_packet_handler = ABSOLUTE(0x7ef2e74);
  bt_hid_suspend = ABSOLUTE(0x7ef2e78);
  bt_hid_resume = ABSOLUTE(0x7ef2e7c);
  bt_hid_release = ABSOLUTE(0x7ef2e80);
  rfcomm_change_credits_setting = ABSOLUTE(0x7ef2e84);
  rfcomm_packet_handler = ABSOLUTE(0x7ef2e88);
  rfcomm_init = ABSOLUTE(0x7ef2e8c);
  rfcomm_send_cretits_by_profile = ABSOLUTE(0x7ef2e90);
  rfcomm_send_internal = ABSOLUTE(0x7ef2e94);
  rfcomm_create_channel2 = ABSOLUTE(0x7ef2e98);
  rfcomm_create_channel_internal = ABSOLUTE(0x7ef2e9c);
  rfcomm_disconnect_internal = ABSOLUTE(0x7ef2ea0);
  rfcomm_register_service2 = ABSOLUTE(0x7ef2ea4);
  rfcomm_register_service_internal = ABSOLUTE(0x7ef2ea8);
  rfcomm_accept_connection_internal = ABSOLUTE(0x7ef2eac);
  is_rfcomm_other_conn = ABSOLUTE(0x7ef2eb0);
  rfc_channel_core_data_for_send = ABSOLUTE(0x7ef2eb4);
  rfc_channel_core_data_for_set = ABSOLUTE(0x7ef2eb8);
  rfc_multiplexer_core_data_for_send = ABSOLUTE(0x7ef2ebc);
  rfc_multiplexer_core_data_for_set = ABSOLUTE(0x7ef2ec0);
  tws_role_switch_rfc_channel_core_data_for_send = ABSOLUTE(0x7ef2ec4);
  tws_role_switch_rfc_channel_info_for_set = ABSOLUTE(0x7ef2ec8);
  sdp_init = ABSOLUTE(0x7ef2ecc);
  sdp_core_data_for_send = ABSOLUTE(0x7ef2ed0);
  sdp_core_data_for_set = ABSOLUTE(0x7ef2ed4);
  sdp_suspend = ABSOLUTE(0x7ef2ed8);
  sdp_resume = ABSOLUTE(0x7ef2edc);
  sdp_release = ABSOLUTE(0x7ef2ee0);
  sdp_send_service_search_attribute_request = ABSOLUTE(0x7ef2ee4);
  sdp_pnp_service_data = ABSOLUTE(0x7ea9d80);
  sdp_a2dp_service_data = ABSOLUTE(0x7ea9db9);
  sdp_avctp_ct_service_data = ABSOLUTE(0x7ea9e08);
  sdp_avctp_ta_service_data = ABSOLUTE(0x7ea9e4e);
  sdp_hfp_service_data = ABSOLUTE(0x7ea9e91);
  sdp_spp_service_data = ABSOLUTE(0x7ea9ede);
  sdp_normalize_uuid = ABSOLUTE(0x7ef2ee8);
  de_get_size_type = ABSOLUTE(0x7ef2eec);
  de_get_element_type = ABSOLUTE(0x7ef2ef0);
  de_get_header_size = ABSOLUTE(0x7ef2ef4);
  de_get_data_size = ABSOLUTE(0x7ef2ef8);
  de_get_len = ABSOLUTE(0x7ef2efc);
  de_get_normalized_uuid = ABSOLUTE(0x7ef2f00);
  de_store_descriptor_with_len = ABSOLUTE(0x7ef2f04);
  de_create_sequence = ABSOLUTE(0x7ef2f08);
  de_push_sequence = ABSOLUTE(0x7ef2f0c);
  de_pop_sequence = ABSOLUTE(0x7ef2f10);
  de_add_number = ABSOLUTE(0x7ef2f14);
  de_add_data = ABSOLUTE(0x7ef2f18);
  de_add_uuid128 = ABSOLUTE(0x7ef2f1c);
  sdp_add_attribute = ABSOLUTE(0x7ef2f20);
  sdp_decode_response_info_output = ABSOLUTE(0x7ef2f24);
  sdp_decode_p_attributes_response = ABSOLUTE(0x7ef2f28);
  sdp_filter_attributes_in_attributeIDList = ABSOLUTE(0x7ef2f2c);
  spd_get_filtered_size = ABSOLUTE(0x7ef2f30);
  sdp_get_attribute_value_for_attribute_id = ABSOLUTE(0x7ef2f34);
  sdp_record_matches_service_search_pattern = ABSOLUTE(0x7ef2f38);
  sdp_init_record_list = ABSOLUTE(0x7ef2f3c);
  sdp_packet_handler = ABSOLUTE(0x7ef2f40);
  sdp_channel_stast = ABSOLUTE(0x7ef2f44);
  sdp_decode_attributes_response = ABSOLUTE(0x7ef2f48);
  sdp_master_init = ABSOLUTE(0x7ef2f4c);
  check_sdp_master_channel_state = ABSOLUTE(0x7ef2f50);
  sdp_master_channel_disconnect = ABSOLUTE(0x7ef2f54);
  sdp_send_cmd_iotl = ABSOLUTE(0x7ef2f58);
  sdp_tws_connect_hfp_check = ABSOLUTE(0x7ef2f5c);
  connect_pending_connnecting_sdp_handler = ABSOLUTE(0x7ec4a50);
  sdp_stack = ABSOLUTE(0x7f2bc88);
  set_temp_link_key = ABSOLUTE(0x7ef2f60);
  get_support_profile = ABSOLUTE(0x7ef2f64);
  put_support_profile = ABSOLUTE(0x7ef2f68);
  get_link_key = ABSOLUTE(0x7ef2f6c);
  put_link_key = ABSOLUTE(0x7ef2f70);
  updata_last_link_key = ABSOLUTE(0x7ef2f74);
  delete_link_key = ABSOLUTE(0x7ef2f78);
  handle_a2dp_connect_flag = ABSOLUTE(0x7ef2f7c);
  handle_att_connect_flag = ABSOLUTE(0x7ef2f80);
  hfp_volume_interface = ABSOLUTE(0x7ef2f84);
  avrcp_volume_interface = ABSOLUTE(0x7ef2f88);
  handle_remote_dev_type = ABSOLUTE(0x7ef2f8c);
  remote_db_dev_type = ABSOLUTE(0x7ef2f90);
  remote_device_db_init_opt = ABSOLUTE(0x7ef2f94);
  bt_restore_remote_device_info_opt = ABSOLUTE(0x7ef2f98);
  restore_remote_device_info_profile = ABSOLUTE(0x7ef2f9c);
  bt_mask_cb = ABSOLUTE(0x7f2bb8c);
  bt_mask_cb_init = ABSOLUTE(0x7ef2fa0);
  bt_lmp_varible_init = ABSOLUTE(0x7ef2fa4);
  set_config_lmp_connection_num = ABSOLUTE(0x7ef2fa8);
  lmp_cmd_is_match_size = ABSOLUTE(0x7ef2fac);
  make_xor = ABSOLUTE(0x7ef2fb0);
  lmp_send_event_encryption_change = ABSOLUTE(0x7ef2fb4);
  lmp_send_event_role_change = ABSOLUTE(0x7ef2fb8);
  lmp_send_event_link_key_notification = ABSOLUTE(0x7ef2fbc);
  lmp_send_event_connection_request = ABSOLUTE(0x7ef2fc0);
  lmp_send_event_link_request = ABSOLUTE(0x7ef2fc4);
  lmp_send_event_auth_complete = ABSOLUTE(0x7ef2fc8);
  lmp_send_event_change_link_key_complete = ABSOLUTE(0x7ef2fcc);
  lmp_send_event_connection_complete = ABSOLUTE(0x7ef2fd0);
  lmp_send_event_mode_change = ABSOLUTE(0x7ef2fd4);
  lmp_conn_for_handle = ABSOLUTE(0x7ef2fd8);
  lmp_conn_for_address = ABSOLUTE(0x7ef2fdc);
  get_other_conn_esco = ABSOLUTE(0x7ef2fe0);
  lmp_get_other_conn = ABSOLUTE(0x7ef2fe4);
  lmp_get_enter_esco_conn = ABSOLUTE(0x7ef2fe8);
  lmp_check_exit_esco_conn = ABSOLUTE(0x7ef2fec);
  lmp_esco_conn_for_handle = ABSOLUTE(0x7ef2ff0);
  lmp_esco_rejust_establish = ABSOLUTE(0x7ef2ff4);
  lmp_conn_for_link = ABSOLUTE(0x7ef2ff8);
  lmp_private_remote_addr_for_handler = ABSOLUTE(0x7ef2ffc);
  lmp_private_handler_for_remote_addr = ABSOLUTE(0x7ef3000);
  check_lmp_for_addr = ABSOLUTE(0x7ef3004);
  lmp_get_tws_phone_addr = ABSOLUTE(0x7ef3008);
  lmp_conn_for_active_state = ABSOLUTE(0x7ef300c);
  get_lmp_connection_esco_link = ABSOLUTE(0x7ef3010);
  lmp_broadcase_encrytion_enbale = ABSOLUTE(0x7ef3014);
  lmp_connection_esco_open = ABSOLUTE(0x7ef3018);
  lmp_setup_complete = ABSOLUTE(0x7ef301c);
  lmp_conn_remote_address = ABSOLUTE(0x7ef3020);
  lmp_rx_features_req_ext = ABSOLUTE(0x7ef3024);
  lmp_rx_features_res_ext = ABSOLUTE(0x7ef3028);
  lmp_rx_feature_req = ABSOLUTE(0x7ef302c);
  lmp_rx_features_res = ABSOLUTE(0x7ef3030);
  lmp_rx_ping_req = ABSOLUTE(0x7ef3034);
  lmp_rx_ping_res = ABSOLUTE(0x7ef3038);
  lmp_rx_version_req = ABSOLUTE(0x7ef303c);
  lmp_rx_version_res = ABSOLUTE(0x7ef3040);
  lmp_rx_name_req = ABSOLUTE(0x7ef3044);
  lmp_rx_name_res = ABSOLUTE(0x7ef3048);
  lmp_connection_esco_wait_send_max_slot = ABSOLUTE(0x7ef304c);
  lmp_tx_max_slot = ABSOLUTE(0x7ef3050);
  lmp_rx_max_slot = ABSOLUTE(0x7ef3054);
  lmp_rx_max_slot_req = ABSOLUTE(0x7ef3058);
  lmp_rx_accepted_max_slot_req = ABSOLUTE(0x7ef305c);
  lmp_rx_not_accepted_max_slot_req = ABSOLUTE(0x7ef3060);
  lmp_rx_timing_accuracy_req = ABSOLUTE(0x7ef3064);
  lmp_rx_timing_accuracy_res = ABSOLUTE(0x7ef3068);
  lmp_tx_timing_accuracy_req = ABSOLUTE(0x7ef306c);
  lmp_tx_qos_req = ABSOLUTE(0x7ef3070);
  lmp_tx_clkoffset_req = ABSOLUTE(0x7ef3074);
  lmp_rx_clkoffset_req = ABSOLUTE(0x7ef3078);
  lmp_rx_clkoffset_res = ABSOLUTE(0x7ef307c);
  lmp_rx_detch = ABSOLUTE(0x7ef3080);
  lmp_tx_detch = ABSOLUTE(0x7ef3084);
  lmp_send_aclu_en = ABSOLUTE(0x7ef3088);
  lmp_tx_packet_type_table_req = ABSOLUTE(0x7ef308c);
  lmp_rx_packet_type_table_req = ABSOLUTE(0x7ef3090);
  lmp_rx_accept_packet_type_table_req = ABSOLUTE(0x7ef3094);
  lmp_rx_not_accept_packet_type_table_req = ABSOLUTE(0x7ef3098);
  lmp_rx_keypress_notification = ABSOLUTE(0x7ef309c);
  lmp_connection_ctl_slot = ABSOLUTE(0x7ef30a0);
  lmp_send_max_slot = ABSOLUTE(0x7ef30a4);
  lmp_conn_send_max_slot = ABSOLUTE(0x7ef30a8);
  get_1to2_conn_max_slot = ABSOLUTE(0x7ef30ac);
  lmp_master_tx_set_afh_user = ABSOLUTE(0x7ef30b0);
  lmp_rx_channel_classification = ABSOLUTE(0x7ef30b4);
  lmp_tx_channel_classification_req = ABSOLUTE(0x7ef30b8);
  lmp_rx_not_accepted_afh_req = ABSOLUTE(0x7ef30bc);
  lmp_rx_incr_power = ABSOLUTE(0x7ef30c0);
  lmp_rx_decr_power = ABSOLUTE(0x7ef30c4);
  lmp_rx_max_power = ABSOLUTE(0x7ef30c8);
  lmp_rx_min_power = ABSOLUTE(0x7ef30cc);
  lmp_rx_power_control = ABSOLUTE(0x7ef30d0);
  tx_power_req_cb = ABSOLUTE(0x7ef30d4);
  lmp_tx_power_req = ABSOLUTE(0x7ef30d8);
  lmp_set_supervision_timeout = ABSOLUTE(0x7ef30dc);
  lmp_rx_supervision_timeout = ABSOLUTE(0x7ef30e0);
  lmp_set_afh_timer = ABSOLUTE(0x7ef30e4);
  lmp_rx_set_afh = ABSOLUTE(0x7ef30e8);
  lmp_conn_set_afh_timer = ABSOLUTE(0x7ef30ec);
  lmp_tx_disconnect = ABSOLUTE(0x7ef30f0);
  lmp_rx_accepted_qos_req = ABSOLUTE(0x7ef30f4);
  lmp_rx_not_accepted_qos_req = ABSOLUTE(0x7ef30f8);
  lmp_rx_quality_of_service = ABSOLUTE(0x7ef30fc);
  lmp_rx_quality_of_service_req = ABSOLUTE(0x7ef3100);
  lmp_rx_host_connection_req = ABSOLUTE(0x7ef3104);
  lmp_rx_setup_complete = ABSOLUTE(0x7ef3108);
  lmp_rx_accepted_host_connection_req = ABSOLUTE(0x7ef310c);
  lmp_rx_not_accepted_host_connection_req = ABSOLUTE(0x7ef3110);
  lmp_tx_resume_encryption_req = ABSOLUTE(0x7ef3114);
  lmp_tx_supervision_timeout = ABSOLUTE(0x7ef3118);
  lmp_tx_features_req = ABSOLUTE(0x7ef311c);
  lmp_tx_get_remote_addr_req = ABSOLUTE(0x7ef3120);
  lmp_tx_version_req = ABSOLUTE(0x7ef3124);
  lmp_tx_features_req_ext = ABSOLUTE(0x7ef3128);
  lmp_tx_name_req = ABSOLUTE(0x7ef312c);
  lmp_tx_connection_req = ABSOLUTE(0x7ef3130);
  lmp_tx_setup_complete = ABSOLUTE(0x7ef3134);
  lmp_tx_max_slot_req = ABSOLUTE(0x7ef3138);
  lmp_tx_auto_rate = ABSOLUTE(0x7ef313c);
  lmp_tx_channel_classification_time = ABSOLUTE(0x7ef3140);
  lmp_rx_channel_classification_req = ABSOLUTE(0x7ef3144);
  lmp_channel_classification_close = ABSOLUTE(0x7ef3148);
  lmp_rx_accepted_ext = ABSOLUTE(0x7ef314c);
  lmp_rx_not_accepted_ext = ABSOLUTE(0x7ef3150);
  lmp_escape4_command_process = ABSOLUTE(0x7ef3154);
  lmp_rx_accepted = ABSOLUTE(0x7ef3158);
  lmp_rx_not_accepted = ABSOLUTE(0x7ef315c);
  lmp_normal_command_process = ABSOLUTE(0x7ef3160);
  lmp_role_machine_handler_register = ABSOLUTE(0x7ef3164);
  lmp_role_machine = ABSOLUTE(0x7ef3168);
  lmp_tx_set_afh_req = ABSOLUTE(0x7ef316c);
  lmp_tx_set_afh = ABSOLUTE(0x7ef3170);
  lmp_master_stage_conn = ABSOLUTE(0x7ef3174);
  lmp_master_wait_remote_pasue_enc_timeout = ABSOLUTE(0x7ef3178);
  lmp_master_stage_connected = ABSOLUTE(0x7ef317c);
  lmp_master_stage_auth_with_pin_code = ABSOLUTE(0x7ef3180);
  lmp_master_stage_enc_start_by_local = ABSOLUTE(0x7ef3184);
  lmp_master_stage_enc_start_by_remote = ABSOLUTE(0x7ef3188);
  lmp_master_check_c = ABSOLUTE(0x7ef318c);
  lmp_slave_start_enc_req = ABSOLUTE(0x7ef3190);
  lmp_slave_stage_conn = ABSOLUTE(0x7ef3194);
  lmp_slave_stage_auth_with_pin_code = ABSOLUTE(0x7ef3198);
  lmp_slave_stage_connected = ABSOLUTE(0x7ef319c);
  lmp_slave_stage_role_switch_on_enc = ABSOLUTE(0x7ef31a0);
  lmp_slave_stage_enc_start_by_local = ABSOLUTE(0x7ef31a4);
  lmp_slave_stage_enc_start_by_remote = ABSOLUTE(0x7ef31a8);
  lmp_slave_check_c = ABSOLUTE(0x7ef31ac);
  lmp_slave_init = ABSOLUTE(0x7ef31b0);
  lmp_role_switch_completed = ABSOLUTE(0x7ef31b4);
  lmp_role_switch_misc_alloc = ABSOLUTE(0x7ef31b8);
  lmp_role_switch_misc_free = ABSOLUTE(0x7ef31bc);
  lmp_role_switch_detach = ABSOLUTE(0x7ef31c0);
  lmp_role_switch_machine = ABSOLUTE(0x7ef31c4);
  __role_switch_post = ABSOLUTE(0x7ef31c8);
  __role_switch_schdule = ABSOLUTE(0x7ef31cc);
  __role_switch_probe = ABSOLUTE(0x7ef31d0);
  lmp_no_accepted_switch_req = ABSOLUTE(0x7ef31d4);
  lmp_rx_slot_offset = ABSOLUTE(0x7ef31d8);
  lmp_rx_switch_req = ABSOLUTE(0x7ef31dc);
  lmp_slave_tx_role_switch_req = ABSOLUTE(0x7ef31e0);
  role_switch_req_timeout = ABSOLUTE(0x7ef31e4);
  lmp_master_tx_role_switch_req = ABSOLUTE(0x7ef31e8);
  lmp_tx_role_switch_req = ABSOLUTE(0x7ef31ec);
  lmp_rx_accepted_switch_req = ABSOLUTE(0x7ef31f0);
  lmp_rx_not_accepted_switch_req = ABSOLUTE(0x7ef31f4);
  lmp_rx_role_switch_standby = ABSOLUTE(0x7ef31f8);
  lmp_master_stage_wait_remote_pasue_enc_and_role_switch = ABSOLUTE(0x7ef31fc);
  lmp_master_stage_role_switch_on_enc = ABSOLUTE(0x7ef3200);
  lmp_esco_conn_malloc = ABSOLUTE(0x7ef3204);
  lmp_create_esco_hci_handle = ABSOLUTE(0x7ef3208);
  lmp_esco_link_setup_post_cb = ABSOLUTE(0x7ef320c);
  lmp_master_sco_response = ABSOLUTE(0x7ef3210);
  lmp_setup_sco = ABSOLUTE(0x7ef3214);
  lmp_hci_disconnect_sync_connection = ABSOLUTE(0x7ef3218);
  lmp_rx_accepted_sco_link_req = ABSOLUTE(0x7ef321c);
  lmp_rx_sco_link_req = ABSOLUTE(0x7ef3220);
  lmp_slave_sco_conn_by_remote = ABSOLUTE(0x7ef3224);
  lmp_get_esco_conn_statu = ABSOLUTE(0x7ef3228);
  lmp_get_esco_link_statu = ABSOLUTE(0x7ef322c);
  lmp_get_esco_link_addr = ABSOLUTE(0x7ef3230);
  lmp_pause_encryption_enbale = ABSOLUTE(0x7ef3234);
  lmp_simple_pair_enbale = ABSOLUTE(0x7ef3238);
  lmp_secure_connections_enbale = ABSOLUTE(0x7ef323c);
  lmp_simple_pairing_fail = ABSOLUTE(0x7ef3240);
  lmp_free_encrypt = ABSOLUTE(0x7ef3244);
  lmp_tx_use_semi_permanent_key = ABSOLUTE(0x7ef3248);
  lmp_rx_not_accept_use_semi_permanent_key = ABSOLUTE(0x7ef324c);
  lmp_rx_use_semi_permanent_key = ABSOLUTE(0x7ef3250);
  lmp_tx_temp_rand_key = ABSOLUTE(0x7ef3254);
  lmp_rx_temp_rand = ABSOLUTE(0x7ef3258);
  lmp_rx_temp_key = ABSOLUTE(0x7ef325c);
  lmp_rx_in_rand = ABSOLUTE(0x7ef3260);
  lmp_in_rand_res = ABSOLUTE(0x7ef3264);
  lmp_rx_comb_key = ABSOLUTE(0x7ef3268);
  lmp_rx_combkey_tx_aurand = ABSOLUTE(0x7ef326c);
  lmp_rx_combkey_tx_combkey = ABSOLUTE(0x7ef3270);
  lmp_send_even_link_request_dly = ABSOLUTE(0x7ef3274);
  lmp_tx_encryption_mode_req_dly = ABSOLUTE(0x7ef3278);
  lmp_rx_au_rand = ABSOLUTE(0x7ef327c);
  lmp_legacy_rx_aurand_tx_sres_aurand = ABSOLUTE(0x7ef3280);
  lmp_legacy_rx_aurand_tx_sres = ABSOLUTE(0x7ef3284);
  lmp_secure_rx_aurand_tx_aurand_sres = ABSOLUTE(0x7ef3288);
  lmp_secure_rx_sres_tx_sres = ABSOLUTE(0x7ef328c);
  lmp_secure_rx_aurand_tx_sres = ABSOLUTE(0x7ef3290);
  lmp_check_is_legacy_auth = ABSOLUTE(0x7ef3294);
  lmp_rx_not_accept_sres = ABSOLUTE(0x7ef3298);
  lmp_rx_sres = ABSOLUTE(0x7ef329c);
  lmp_tx_in_rand = ABSOLUTE(0x7ef32a0);
  lmp_rx_not_accepted_in_rand = ABSOLUTE(0x7ef32a4);
  lmp_first_tx_combkey = ABSOLUTE(0x7ef32a8);
  lmp_rx_not_accept_au_rand = ABSOLUTE(0x7ef32ac);
  lmp_tx_au_rand = ABSOLUTE(0x7ef32b0);
  lmp_ecdh_publickey = ABSOLUTE(0x7ef32b4);
  lmp_build_publickey = ABSOLUTE(0x7ef32b8);
  lmp_authenticated_by_using_one_of_three_algorithms = ABSOLUTE(0x7ef32bc);
  lmp_io_capability_init = ABSOLUTE(0x7ef32c0);
  lmp_rx_io_capability_req = ABSOLUTE(0x7ef32c4);
  lmp_rx_encapsulated_payload = ABSOLUTE(0x7ef32c8);
  lmp_rx_pairing_confirm = ABSOLUTE(0x7ef32cc);
  lmp_f3_function = ABSOLUTE(0x7ef32d0);
  lmp_tx_dhkey_check = ABSOLUTE(0x7ef32d4);
  lmp_rx_pairing_number = ABSOLUTE(0x7ef32d8);
  lmp_rx_dhkey_check = ABSOLUTE(0x7ef32dc);
  lmp_dhkey_check_accept = ABSOLUTE(0x7ef32e0);
  lmp_dhkey_check = ABSOLUTE(0x7ef32e4);
  lmp_rx_accepted_encapsulated_header = ABSOLUTE(0x7ef32e8);
  lmp_rx_accepted_encapsulated_payload = ABSOLUTE(0x7ef32ec);
  lmp_rx_encapsulated_header = ABSOLUTE(0x7ef32f0);
  lmp_rx_encryption_mode_req = ABSOLUTE(0x7ef32f4);
  lmp_rx_encryption_key_size_req = ABSOLUTE(0x7ef32f8);
  lmp_tx_encryption_key_size_mask_req = ABSOLUTE(0x7ef32fc);
  lmp_rx_encryption_key_size_mask_req = ABSOLUTE(0x7ef3300);
  lmp_rx_start_encryption_req = ABSOLUTE(0x7ef3304);
  lmp_rx_stop_encryption_req = ABSOLUTE(0x7ef3308);
  lmp_rx_pause_encryption_aes_req = ABSOLUTE(0x7ef330c);
  lmp_rx_pause_encryption_req = ABSOLUTE(0x7ef3310);
  start_enc_req_prob_cb = ABSOLUTE(0x7ef3314);
  lmp_rx_resume_encryption_req = ABSOLUTE(0x7ef3318);
  lmp_tx_encryption_mode_req = ABSOLUTE(0x7ef331c);
  lmp_rx_not_accepted_encryption_mode_req = ABSOLUTE(0x7ef3320);
  lmp_rx_accepted_encryption_mode_req = ABSOLUTE(0x7ef3324);
  lmp_tx_encryption_key_size_req = ABSOLUTE(0x7ef3328);
  lmp_rx_accepted_encryption_key_size_req = ABSOLUTE(0x7ef332c);
  lmp_tx_start_encryption_req = ABSOLUTE(0x7ef3330);
  lmp_rx_accepted_start_encryption_req = ABSOLUTE(0x7ef3334);
  stop_enc_req_prob_cb = ABSOLUTE(0x7ef3338);
  lmp_tx_stop_encryption_req = ABSOLUTE(0x7ef333c);
  lmp_rx_accepted_stop_encryption_req = ABSOLUTE(0x7ef3340);
  lmp_tx_pause_encryption_aes_req = ABSOLUTE(0x7ef3344);
  lmp_tx_pause_encryption_req = ABSOLUTE(0x7ef3348);
  lmp_tx_keypress_notification = ABSOLUTE(0x7ef334c);
  lmp_tx_user_passkey_request_reply = ABSOLUTE(0x7ef3350);
  lmp_default_stage = ABSOLUTE(0x7ef3354);
  lmp_stage_wait_auth = ABSOLUTE(0x7ef3358);
  lmp_stage_connected_wait_link_key_reply = ABSOLUTE(0x7ef335c);
  lmp_stage_conn_wait_link_key_reply = ABSOLUTE(0x7ef3360);
  lmp_stage_auth_finish = ABSOLUTE(0x7ef3364);
  lmp_stage_wait_sres = ABSOLUTE(0x7ef3368);
  lmp_stage_auth_with_link_key_by_remote = ABSOLUTE(0x7ef336c);
  lmp_stage_auth_with_simple_pair_by_local = ABSOLUTE(0x7ef3370);
  lmp_stage_auth_with_link_key_by_local = ABSOLUTE(0x7ef3374);
  lmp_stage_auth_with_simple_pair_by_remote = ABSOLUTE(0x7ef3378);
  lmp_sniff_t_slot_attemp_reset = ABSOLUTE(0x7ef337c);
  lmp_sniff_is_the_main_sniff = ABSOLUTE(0x7ef3380);
  lmp_sniff_misc_alloc = ABSOLUTE(0x7ef3384);
  lmp_sniff_misc_free = ABSOLUTE(0x7ef3388);
  lmp_sniff_initiated_check = ABSOLUTE(0x7ef338c);
  lmp_sniff_detach = ABSOLUTE(0x7ef3390);
  lmp_esco_reset_sniff_param = ABSOLUTE(0x7ef3394);
  lmp_sniff_anchor_point_first = ABSOLUTE(0x7ef3398);
  lmp_sniff_anchor_point_preset = ABSOLUTE(0x7ef339c);
  lmp_tx_sniff_req = ABSOLUTE(0x7ef33a0);
  lmp_tx_unsniff_req = ABSOLUTE(0x7ef33a4);
  lmp_sniff_slot_ali = ABSOLUTE(0x7ef33a8);
  lmp_sniff_and_afh_offset_ali = ABSOLUTE(0x7ef33ac);
  lmp_sniff_subrating_cnt = ABSOLUTE(0x7ef33b0);
  get_1to2_conn_exit_sniff = ABSOLUTE(0x7ef33b4);
  lmp_in_sniff_mode = ABSOLUTE(0x7ef33b8);
  check_all_conn_in_sniff = ABSOLUTE(0x7ef33bc);
  lmp_rx_sniff_standby = ABSOLUTE(0x7ef33c0);
  lmp_rx_unsniff_req_delay_do = ABSOLUTE(0x7ef33c4);
  lmp_rx_accepted_unsniff_req = ABSOLUTE(0x7ef33c8);
  lmp_rx_not_accepted_unsniff_req = ABSOLUTE(0x7ef33cc);
  lmp_rx_not_accepted_sniff_req = ABSOLUTE(0x7ef33d0);
  lmp_rx_accepted_sniff_req = ABSOLUTE(0x7ef33d4);
  accepted_unsniff_req_cb = ABSOLUTE(0x7ef33d8);
  lmp_rx_unsniff_req = ABSOLUTE(0x7ef33dc);
  accepted_sniff_req_cb = ABSOLUTE(0x7ef33e0);
  lmp_rx_sniff_req = ABSOLUTE(0x7ef33e4);
  lmp_hci_exit_sniff_mode = ABSOLUTE(0x7ef33e8);
  lmp_hci_sniff_mode = ABSOLUTE(0x7ef33ec);
  tws_callback_lmp_enter_sniff = ABSOLUTE(0x7ef33f0);
  tws_callback_lmp_exit_sniff = ABSOLUTE(0x7ef33f4);
  lmp_name_stage_conn = ABSOLUTE(0x7ef33f8);
  lmp_name_req_machine = ABSOLUTE(0x7ef33fc);
  lmp_name_req_init = ABSOLUTE(0x7ef3400);
  btctler_bd_addr_cmp = ABSOLUTE(0x7ef3404);
  btctler_bd_addr_copy = ABSOLUTE(0x7ef3408);
  btctler_little_endian_read_16 = ABSOLUTE(0x7ef340c);
  btctler_little_endian_read_24 = ABSOLUTE(0x7ef3410);
  btctler_little_endian_read_32 = ABSOLUTE(0x7ef3414);
  btctler_little_endian_store_16 = ABSOLUTE(0x7ef3418);
  btctler_little_endian_store_24 = ABSOLUTE(0x7ef341c);
  btctler_little_endian_store_32 = ABSOLUTE(0x7ef3420);
  btctler_big_endian_read_16 = ABSOLUTE(0x7ef3424);
  btctler_big_endian_read_24 = ABSOLUTE(0x7ef3428);
  btctler_big_endian_read_32 = ABSOLUTE(0x7ef342c);
  btctler_big_endian_store_16 = ABSOLUTE(0x7ef3430);
  btctler_big_endian_store_24 = ABSOLUTE(0x7ef3434);
  btctler_big_endian_store_32 = ABSOLUTE(0x7ef3438);
  btctler_reverse_bytes = ABSOLUTE(0x7ef343c);
  btctler_reverse_24 = ABSOLUTE(0x7ef3440);
  btctler_reverse_32 = ABSOLUTE(0x7ef3444);
  btctler_reverse_48 = ABSOLUTE(0x7ef3448);
  btctler_reverse_56 = ABSOLUTE(0x7ef344c);
  btctler_reverse_64 = ABSOLUTE(0x7ef3450);
  btctler_reverse_128 = ABSOLUTE(0x7ef3454);
  btctler_reverse_256 = ABSOLUTE(0x7ef3458);
  btctler_reverse_bd_addr = ABSOLUTE(0x7ef345c);
  btctler_min = ABSOLUTE(0x7ef3460);
  btctler_max = ABSOLUTE(0x7ef3464);
  btctler_char_for_nibble = ABSOLUTE(0x7ef3468);
  btctler_nibble_for_char = ABSOLUTE(0x7ef346c);
  btctler_uuid_add_bluetooth_prefix = ABSOLUTE(0x7ef3470);
  btctler_uuid_has_bluetooth_prefix = ABSOLUTE(0x7ef3474);
  btctler_uuid128_to_str = ABSOLUTE(0x7ef3478);
  btctler_bd_addr_to_str = ABSOLUTE(0x7ef347c);
  btctler_sscanf_bd_addr = ABSOLUTE(0x7ef3480);
  btctler_atoi = ABSOLUTE(0x7ef3484);
  btctler_string_len_for_uint32 = ABSOLUTE(0x7ef3488);
  btctler_count_set_bits_uint32 = ABSOLUTE(0x7ef348c);
  btctler_crc8 = ABSOLUTE(0x7ef3490);
  btctler_crc8_check = ABSOLUTE(0x7ef3494);
  btctler_crc8_calc = ABSOLUTE(0x7ef3498);
  btctler_get_rand_from_assign_range = ABSOLUTE(0x7ef349c);
  btctler_memcmp_zero = ABSOLUTE(0x7ef34a0);
  btctler_CalcCrc32 = ABSOLUTE(0x7ef34a4);
  __vsprintf_len = ABSOLUTE(0x7ef34a8);
  __vsprintf = ABSOLUTE(0x7ef34ac);
  lmp_bt_store_16 = ABSOLUTE(0x7ef34b0);
  lmp_bt_store_32 = ABSOLUTE(0x7ef34b4);
  lmp_net_store_16 = ABSOLUTE(0x7ef34b8);
  lmp_net_store_32 = ABSOLUTE(0x7ef34bc);
  lmp_bt_flip_addr = ABSOLUTE(0x7ef34c0);
  lmp_char_for_nibble = ABSOLUTE(0x7ef34c4);
  lmp_bd_addr_to_str = ABSOLUTE(0x7ef34c8);
  endian_change = ABSOLUTE(0x7ef34cc);
  __get_access_addr = ABSOLUTE(0x7ef34d0);
  bredr_clkn_after = ABSOLUTE(0x7ef34d4);
  bredr_clkn_before = ABSOLUTE(0x7ef34d8);
  bredr_clkn2offset = ABSOLUTE(0x7ef34dc);
  bredr_offset2clkn = ABSOLUTE(0x7ef34e0);
  classic_get_lt_addr = ABSOLUTE(0x7ef34e4);
  classic_get_lt_addr_behind = ABSOLUTE(0x7ef34e8);
  classic_put_lt_addr = ABSOLUTE(0x7ef34ec);
  classic_change_lt_addr = ABSOLUTE(0x7ef34f0);
  classic_get_all_lt_addr = ABSOLUTE(0x7ef34f4);
  __read_fhs_packet = ABSOLUTE(0x7ef34f8);
  __write_fhs_packet = ABSOLUTE(0x7ef34fc);
  lmp_acl_link = ABSOLUTE(0x7f2bb38);
  hci_param_rom = ABSOLUTE(0x7f2bb34);
  gbredr_local_dev_rom = ABSOLUTE(0x7f2bb94);
  bt_task_hdl_rom = ABSOLUTE(0x7f2bba0);
  bt_task_varible_int = ABSOLUTE(0x7ef3500);
  bdmgr_task_pop = ABSOLUTE(0x7ef3504);
  bdmgr_task_loop = ABSOLUTE(0x7ef3508);
  __bdmgr_task_stop = ABSOLUTE(0x7ef350c);
  __bdmgr_task_run = ABSOLUTE(0x7ef3510);
  __task_index_inc = ABSOLUTE(0x7ef3514);
  task_schedule = ABSOLUTE(0x7ef3518);
  bdmgr_task_set_index = ABSOLUTE(0x7ef351c);
  bdmgr_task_sort_disable = ABSOLUTE(0x7ef3520);
  bdmgr_task_sort_enable = ABSOLUTE(0x7ef3524);
  bdmgr_task_schedule_enable = ABSOLUTE(0x7ef3528);
  bdmgr_task_schedule_disable = ABSOLUTE(0x7ef352c);
  bdmgr_task_del = ABSOLUTE(0x7ef3530);
  bdmgr_task_del_psw = ABSOLUTE(0x7ef3534);
  bdmgr_task_get_timing = ABSOLUTE(0x7ef3538);
  bdmgr_task_get_timing2 = ABSOLUTE(0x7ef353c);
  bdmgr_task_set_timing = ABSOLUTE(0x7ef3540);
  bdmgr_task_set_state = ABSOLUTE(0x7ef3544);
  get_bdmgr_task_state = ABSOLUTE(0x7ef3548);
  bdmgr_task_clr_state = ABSOLUTE(0x7ef354c);
  bdmgr_task_set_timing_flag_state = ABSOLUTE(0x7ef3550);
  bdmgr_task_set_timing_state = ABSOLUTE(0x7ef3554);
  bdmgr_task_clr_timing_state = ABSOLUTE(0x7ef3558);
  bdmgr_run_task = ABSOLUTE(0x7ef355c);
  bdmgr_get_task_remain_slot = ABSOLUTE(0x7ef3560);
  bdmgr_schedule_disable = ABSOLUTE(0x7ef3564);
  bdmgr_schedule_enable = ABSOLUTE(0x7ef3568);
  bdmgr_sort_tasks = ABSOLUTE(0x7ef356c);
  bdmgr_task_get_esco_conn_task = ABSOLUTE(0x7ef3570);
  bredr_link_check_used = ABSOLUTE(0x7ef3574);
  check_have_a2dp_start = ABSOLUTE(0x7ef3578);
  tws_link_rom = ABSOLUTE(0x7f2bb9c);
  edr_tws_link_rom_init = ABSOLUTE(0x7ef357c);
  sync_generation = ABSOLUTE(0x7ef3580);
  acc_rand_1 = ABSOLUTE(0x7ef3584);
  tws_acc_generation = ABSOLUTE(0x7ef3588);
  tws_update_super_timeout = ABSOLUTE(0x7ef358c);
  tws_set_last_bifoff = ABSOLUTE(0x7ef3590);
  tws_offset_adjust = ABSOLUTE(0x7ef3594);
  bredr_frame_role_switch_2_slave = ABSOLUTE(0x7ef3598);
  bredr_frame_role_switch_2_master = ABSOLUTE(0x7ef359c);
  tws_conn_adjust_clkoffset_enable = ABSOLUTE(0x7ef35a0);
  tws_link_role_switch = ABSOLUTE(0x7ef35a4);
  tws_link_cacl_bitoff = ABSOLUTE(0x7ef35a8);
  tws_link_cacl_clkoff_for_slave = ABSOLUTE(0x7ef35ac);
  s_sniffer_offset_cal_start = ABSOLUTE(0x7ef35b0);
  tws_forward_offset_cal = ABSOLUTE(0x7ef35b4);
  __read_reg_packet_seqn = ABSOLUTE(0x7ef35b8);
  __write_reg_seqn = ABSOLUTE(0x7ef35bc);
  tws_link_get_edr_link_timing = ABSOLUTE(0x7ef35c0);
  tws_link_set_edr_link_timing = ABSOLUTE(0x7ef35c4);
  tws_link_get_link_data_for_esco = ABSOLUTE(0x7ef35c8);
  tws_link_set_link_data_for_esco = ABSOLUTE(0x7ef35cc);
  tws_update_afh_is_disable = ABSOLUTE(0x7ef35d0);
  set_tws_update_afh_disable = ABSOLUTE(0x7ef35d4);
  tws_link_get_sniff_status = ABSOLUTE(0x7ef35d8);
  baseband_curr_time = ABSOLUTE(0x7ef35dc);
  READ_SLOT_CLK = ABSOLUTE(0x7ef35e0);
  bredr_read_slot_clk = ABSOLUTE(0x7ef35e4);
  bd_set_prio = ABSOLUTE(0x7ef35e8);
  __write_reg_bdaddr = ABSOLUTE(0x7ef35ec);
  __write_reg_bch = ABSOLUTE(0x7ef35f0);
  __write_reg_format = ABSOLUTE(0x7ef35f4);
  __write_reg_acl_ack_en = ABSOLUTE(0x7ef35f8);
  __write_reg_clkoffset = ABSOLUTE(0x7ef35fc);
  windset = ABSOLUTE(0x7ef3600);
  clkn0_phase = ABSOLUTE(0x7ef3604);
  __read_reg_clkoffset = ABSOLUTE(0x7ef3608);
  preserve_bitoff_cal = ABSOLUTE(0x7ef360c);
  bredr_bd_frame_enable = ABSOLUTE(0x7ef3610);
  bredr_bd_frame_is_enable = ABSOLUTE(0x7ef3614);
  bredr_bd_frame_disable = ABSOLUTE(0x7ef3618);
  bredr_bd_frame_without_reset_disable = ABSOLUTE(0x7ef361c);
  bredr_set_frame_bitoff = ABSOLUTE(0x7ef3620);
  bredr_get_frame_bitoff = ABSOLUTE(0x7ef3624);
  __rxoffset_cal = ABSOLUTE(0x7ef3628);
  __read_rx_match_master_clkn = ABSOLUTE(0x7ef362c);
  __read_reg_clkn = ABSOLUTE(0x7ef3630);
  rxoffset_cal = ABSOLUTE(0x7ef3634);
  m2s_offset_cal = ABSOLUTE(0x7ef3638);
  s2m_offset_cal = ABSOLUTE(0x7ef363c);
  m_tws_offset_cal = ABSOLUTE(0x7ef3640);
  s_sniffer_offset_cal = ABSOLUTE(0x7ef3644);
  s_forward_offset_cal = ABSOLUTE(0x7ef3648);
  __write_reg_txinfo = ABSOLUTE(0x7ef364c);
  __write_reg_packet_type = ABSOLUTE(0x7ef3650);
  __write_reg_rxptr = ABSOLUTE(0x7ef3654);
  __write_reg_mprptr = ABSOLUTE(0x7ef3658);
  bredr_get_rx_packet_ch = ABSOLUTE(0x7ef365c);
  bredr_frame_get_rx_payload_head = ABSOLUTE(0x7ef3660);
  get_mclkn_to_local_clkn = ABSOLUTE(0x7ef3664);
  get_mclkn = ABSOLUTE(0x7ef3668);
  local_clkn2mclkn = ABSOLUTE(0x7ef366c);
  finecnt_timer_set = ABSOLUTE(0x7ef3670);
  bredr_hw_read_lt_addr = ABSOLUTE(0x7ef3674);
  bredr_hw_write_lt_addr = ABSOLUTE(0x7ef3678);
  bredr_frq_table_remap = ABSOLUTE(0x7ef367c);
  g_edr_link_head = ABSOLUTE(0x7f2bb24);
  edr_link_rom_init = ABSOLUTE(0x7ef3680);
  edr_link_for_frame = ABSOLUTE(0x7ef3684);
  reverse_16bit = ABSOLUTE(0x7ef3688);
  get_rxcrc_for_mpr_buf = ABSOLUTE(0x7ef368c);
  get_curr_edr_link_num = ABSOLUTE(0x7ef3690);
  have_tws_link = ABSOLUTE(0x7ef3694);
  check_link_is_tws = ABSOLUTE(0x7ef3698);
  edr_get_mclk_ref_link = ABSOLUTE(0x7ef369c);
  link_conn_set_esco_lt_addr = ABSOLUTE(0x7ef36a0);
  edr_link_write_acl_lt_addr = ABSOLUTE(0x7ef36a4);
  edr_link_read_acl_lt_addr = ABSOLUTE(0x7ef36a8);
  esco_creart_lt_addr = ABSOLUTE(0x7ef36ac);
  link_conn_num_more_than_one = ABSOLUTE(0x7ef36b0);
  __clean_reg_rxfull = ABSOLUTE(0x7ef36b4);
  __clean_reg_txempty = ABSOLUTE(0x7ef36b8);
  bredr_frame_get_empty_txbuf_index = ABSOLUTE(0x7ef36bc);
  connection_tx_handler = ABSOLUTE(0x7ef36c0);
  __edr_link_head_err_irq_handler = ABSOLUTE(0x7ef36c4);
  edr_link_update_quality = ABSOLUTE(0x7ef36c8);
  edr_link_get_quality = ABSOLUTE(0x7ef36cc);
  get_edr_link_for_addr = ABSOLUTE(0x7ef36d0);
  edr_link_set_cb_private = ABSOLUTE(0x7ef36d4);
  edr_link_set_dut_enable = ABSOLUTE(0x7ef36d8);
  edr_link_tx_bulk_timeout_detect = ABSOLUTE(0x7ef36dc);
  is_esco_link_hw_en = ABSOLUTE(0x7ef36e0);
  edr_link_tx_bulk_sc_reset = ABSOLUTE(0x7ef36e4);
  edr_link_clean_extws_limit = ABSOLUTE(0x7ef36e8);
  link_conn_set_acl_rxtx_callback = ABSOLUTE(0x7ef36ec);
  role_switch_set_link_afh_chused = ABSOLUTE(0x7ef36f0);
  link_conn_set_afh = ABSOLUTE(0x7ef36f4);
  link_conn_set_ptt = ABSOLUTE(0x7ef36f8);
  link_conn_get_ptt = ABSOLUTE(0x7ef36fc);
  link_conn_set_encrypt_key = ABSOLUTE(0x7ef3700);
  link_conn_set_broadcast_encrypt = ABSOLUTE(0x7ef3704);
  link_conn_set_encrypt = ABSOLUTE(0x7ef3708);
  link_conn_get_encrypt = ABSOLUTE(0x7ef370c);
  edr_link_get_mclkn = ABSOLUTE(0x7ef3710);
  bredr_get_master_slot_clk = ABSOLUTE(0x7ef3714);
  edr_link_local2mclkn = ABSOLUTE(0x7ef3718);
  edr_link_mclkn2local = ABSOLUTE(0x7ef371c);
  edr_link_get_role = ABSOLUTE(0x7ef3720);
  link_conn_set_sniff_pdu = ABSOLUTE(0x7ef3724);
  role_switch_page_scan_completed = ABSOLUTE(0x7ef3728);
  role_switch_page_scan_rx_handler = ABSOLUTE(0x7ef372c);
  rs_page_scan_reset = ABSOLUTE(0x7ef3730);
  role_switch_page_scan_timeout = ABSOLUTE(0x7ef3734);
  role_switch_page_completed = ABSOLUTE(0x7ef3738);
  role_switch_page_rx_frame_config = ABSOLUTE(0x7ef373c);
  role_switch_page_rx_handler = ABSOLUTE(0x7ef3740);
  rs_page_reset = ABSOLUTE(0x7ef3744);
  role_switch_page_timeout = ABSOLUTE(0x7ef3748);
  local_clkn_to_master_clkn = ABSOLUTE(0x7ef374c);
  get_mclk_us = ABSOLUTE(0x7ef3750);
  bredr_current_network_clk = ABSOLUTE(0x7ef3754);
  bredr_local_master_offset_init = ABSOLUTE(0x7ef3758);
  bredr_usec_offset_between_master_and_local = ABSOLUTE(0x7ef375c);
  bredr_master_usec_to_local_usec = ABSOLUTE(0x7ef3760);
  bredr_local_usec_to_master_usec = ABSOLUTE(0x7ef3764);
  link_adjust_clkoffset_control = ABSOLUTE(0x7ef3768);
  edr_link_tx_empty = ABSOLUTE(0x7ef376c);
  edr_link_tx_release = ABSOLUTE(0x7ef3770);
  lc_local_slot_bitoff = ABSOLUTE(0x7ef3774);
  esco_v_rom = ABSOLUTE(0x7f2bb90);
  esco_link_init_rom = ABSOLUTE(0x7ef3778);
  bredr_link_esco_rx_irq_handler = ABSOLUTE(0x7ef377c);
  bredr_get_esco_hw = ABSOLUTE(0x7ef3780);
  bredr_put_esco_hw = ABSOLUTE(0x7ef3784);
  set_esco_forward_control = ABSOLUTE(0x7ef3788);
  tws_esco_role_switch_keep_run_frame = ABSOLUTE(0x7ef378c);
  bredr_esco_T_slot_tick = ABSOLUTE(0x7ef3790);
  esco_get_time_offset = ABSOLUTE(0x7ef3794);
  get_esco_buf_index = ABSOLUTE(0x7ef3798);
  bredr_esco_get_data = ABSOLUTE(0x7ef379c);
  esco_aes_upate_kick_master_clkn = ABSOLUTE(0x7ef37a0);
  tws_offset_cal_start = ABSOLUTE(0x7ef37a4);
  tws_esco_tws_offset_cal_start = ABSOLUTE(0x7ef37a8);
  tws_esco_tws_offset_adjust = ABSOLUTE(0x7ef37ac);
  tws_esco_adjust_bitoff_deal = ABSOLUTE(0x7ef37b0);
  tws_get_esco_buf_index = ABSOLUTE(0x7ef37b4);
  tws_d_sco_cal = ABSOLUTE(0x7ef37b8);
  bredr_esco_check_next_task = ABSOLUTE(0x7ef37bc);
  tws_esco_link_check_adjust_extws = ABSOLUTE(0x7ef37c0);
  tws_esco_link_forward = ABSOLUTE(0x7ef37c4);
  tws_esco_link_get_data = ABSOLUTE(0x7ef37c8);
  tws_bredr_esco_T_slot_tick = ABSOLUTE(0x7ef37cc);
  slot_timer_rom_init = ABSOLUTE(0x7ef37d0);
  slot_timer_irq_get_time_out = ABSOLUTE(0x7ef37d4);
  slot_timer_get = ABSOLUTE(0x7ef37d8);
  slot_timer_set_local_clkn_triger = ABSOLUTE(0x7ef37dc);
  __slot_timer_enable = ABSOLUTE(0x7ef37e0);
  slot_timer_set_finecnt = ABSOLUTE(0x7ef37e4);
  slot_timer_set_ext = ABSOLUTE(0x7ef37e8);
  slot_timer_set_usec = ABSOLUTE(0x7ef37ec);
  slot_timer_set = ABSOLUTE(0x7ef37f0);
  slot_timer_get_func = ABSOLUTE(0x7ef37f4);
  slot_timer_reset = ABSOLUTE(0x7ef37f8);
  slot_timer_put = ABSOLUTE(0x7ef37fc);
  slot_timer_disable = ABSOLUTE(0x7ef3800);
  slot_timer_enable = ABSOLUTE(0x7ef3804);
  slot_timer_is_enable = ABSOLUTE(0x7ef3808);
  slot_timer_remain = ABSOLUTE(0x7ef380c);
  slot_timer_remain_timeout = ABSOLUTE(0x7ef3810);
  slot_timer_handler = ABSOLUTE(0x7ef3814);
  slot_timer_set_sleep_ignore = ABSOLUTE(0x7ef3818);
  slot_timer_get_sleep_slot = ABSOLUTE(0x7ef381c);
  g_tlcap_rom = ABSOLUTE(0x7f2bb98);
  tlcap_send_cmd = ABSOLUTE(0x7ef3820);
  tlcap_channel_event_emit = ABSOLUTE(0x7ef3824);
  tlcap_packet_handler = ABSOLUTE(0x7ef3828);
  tlcap_get_device_state = ABSOLUTE(0x7ef382c);
  tlcap_setup_completed_cb = ABSOLUTE(0x7ef3830);
  tlcap_rx_setup_completed = ABSOLUTE(0x7ef3834);
  tlcap_tx_device_info_cb = ABSOLUTE(0x7ef3838);
  tlcap_slave_2_master = ABSOLUTE(0x7ef383c);
  tlcap_master_2_slave = ABSOLUTE(0x7ef3840);
  tlcap_rx_device_info = ABSOLUTE(0x7ef3844);
  tlcap_rx_role_switch_rsp = ABSOLUTE(0x7ef3848);
  tlcap_rs_cb = ABSOLUTE(0x7ef384c);
  tlcap_rx_role_switch_req = ABSOLUTE(0x7ef3850);
  tlcap_event_connect_event_handler = ABSOLUTE(0x7ef3854);
  __call_func = ABSOLUTE(0x7ef3858);
  __call_func_timeout = ABSOLUTE(0x7ef385c);
  tlcap_rx_sync_call_data = ABSOLUTE(0x7ef3860);
  sync_call_tx_cb = ABSOLUTE(0x7ef3864);
  tlcap_release = ABSOLUTE(0x7ef3868);
  tlcap_event_connect_timeout_handler = ABSOLUTE(0x7ef386c);
  tlcap_set_detach_timer = ABSOLUTE(0x7ef3870);
  tlcap_send_user_data = ABSOLUTE(0x7ef3874);
  tlcap_channel_packet_handler = ABSOLUTE(0x7ef3878);
  tlcap_event_handler = ABSOLUTE(0x7ef387c);
  tlcap_remove_pair_cb = ABSOLUTE(0x7ef3880);
  tws_api_remove_pairs = ABSOLUTE(0x7ef3884);
  tlcap_channel_open = ABSOLUTE(0x7ef3888);
  tlcap_channel_close = ABSOLUTE(0x7ef388c);
  tlcap_avaliable = ABSOLUTE(0x7ef3890);
  tlcap_get_detach_code = ABSOLUTE(0x7ef3894);
  tlcap_get_role_switch_code = ABSOLUTE(0x7ef3898);
  tlcap_channel_handler_register = ABSOLUTE(0x7ef389c);
  tlcap_detach_req_cb = ABSOLUTE(0x7ef38a0);
  tlcap_detach = ABSOLUTE(0x7ef38a4);
  tlcap_role_switch = ABSOLUTE(0x7ef38a8);
  tws_api_sync_call_by_link = ABSOLUTE(0x7ef38ac);
  tws_conn_rom = ABSOLUTE(0x7f2bb18);
  tws_conn_exist = ABSOLUTE(0x7ef38b0);
  tws_conn_get_mclkn = ABSOLUTE(0x7ef38b4);
  get_tws_conn_link = ABSOLUTE(0x7ef38b8);
  tws_conn_keep_run_task = ABSOLUTE(0x7ef38bc);
  tws_conn_try_run_task = ABSOLUTE(0x7ef38c0);
  user_bdmgr_task_state_update = ABSOLUTE(0x7ef38c4);
  tws_conn_offset2clkn = ABSOLUTE(0x7ef38c8);
  tws_conn_clkn2offset = ABSOLUTE(0x7ef38cc);
  tws_conn_offset2mclkn = ABSOLUTE(0x7ef38d0);
  tws_conn_mclkn2offset = ABSOLUTE(0x7ef38d4);
  tws_conn_rx_bulk_alloc = ABSOLUTE(0x7ef38d8);
  tws_conn_rx_bulk_free = ABSOLUTE(0x7ef38dc);
  tws_conn_tx_bulk_alloc = ABSOLUTE(0x7ef38e0);
  __tws_conn_tx_bulk_add = ABSOLUTE(0x7ef38e4);
  tws_conn_tx_bulk_add = ABSOLUTE(0x7ef38e8);
  tws_conn_tx_bulk_try_add = ABSOLUTE(0x7ef38ec);
  tws_conn_tx_bulk_free = ABSOLUTE(0x7ef38f0);
  tws_conn_send_cmd = ABSOLUTE(0x7ef38f4);
  tws_conn_flow_ctrl_tx_go = ABSOLUTE(0x7ef38f8);
  tws_conn_channel_send_cmd = ABSOLUTE(0x7ef38fc);
  tws_conn_rx_handler = ABSOLUTE(0x7ef3900);
  tws_get_tx_packet_type = ABSOLUTE(0x7ef3904);
  tws_conn_tx_timeout_check = ABSOLUTE(0x7ef3908);
  tws_send_acl_disable = ABSOLUTE(0x7ef390c);
  check_tws_tx_empty = ABSOLUTE(0x7ef3910);
  tws_conn_tx_handler = ABSOLUTE(0x7ef3914);
  tws_conn_tx_result = ABSOLUTE(0x7ef3918);
  tws_conn_set_run_slot = ABSOLUTE(0x7ef391c);
  tws_conn_run_lock = ABSOLUTE(0x7ef3920);
  tws_conn_run_unlock = ABSOLUTE(0x7ef3924);
  tws_conn_rx_emptry = ABSOLUTE(0x7ef3928);
  tws_conn_tx_emptry = ABSOLUTE(0x7ef392c);
  tws_conn_detch_edr_link = ABSOLUTE(0x7ef3930);
  tws_conn_start_post = ABSOLUTE(0x7ef3934);
  tws_conn_super_timeout_handler = ABSOLUTE(0x7ef3938);
  tws_conn_get_task = ABSOLUTE(0x7ef393c);
  tws_conn_role_switch = ABSOLUTE(0x7ef3940);
  tws_conn_role_switch_cb = ABSOLUTE(0x7ef3944);
  tws_conn_rx_role_switch_req = ABSOLUTE(0x7ef3948);
  tws_conn_rs_cb = ABSOLUTE(0x7ef394c);
  tws_master_tx_role_req = ABSOLUTE(0x7ef3950);
  tws_api_role_switch = ABSOLUTE(0x7ef3954);
  tws_conn_enter_sniff = ABSOLUTE(0x7ef3958);
  tws_conn_exit_sniff = ABSOLUTE(0x7ef395c);
  tws_conn_set_sniff_first_ap_timer = ABSOLUTE(0x7ef3960);
  tws_enter_esco_reset_timing = ABSOLUTE(0x7ef3964);
  fill_timing_from_rx_data = ABSOLUTE(0x7ef3968);
  tws_conn_role_switch_try_set_run_timing = ABSOLUTE(0x7ef396c);
  tws_conn_rx_set_run_timing = ABSOLUTE(0x7ef3970);
  tws_conn_rx_sniff_req = ABSOLUTE(0x7ef3974);
  tws_conn_rx_unsniff_req = ABSOLUTE(0x7ef3978);
  tws_conn_sniff_req_cb = ABSOLUTE(0x7ef397c);
  tws_conn_unsniff_req_cb = ABSOLUTE(0x7ef3980);
  tws_master_tx_unsniff_req = ABSOLUTE(0x7ef3984);
  tws_slave_tx_unsniff_req = ABSOLUTE(0x7ef3988);
  tws_conn_rx_pkg_handler = ABSOLUTE(0x7ef398c);
  tws_in_sniff_state = ABSOLUTE(0x7ef3990);
  tws_conn_register_pkg_handler = ABSOLUTE(0x7ef3994);
  tws_conn_register_evt_handler = ABSOLUTE(0x7ef3998);
  tws_conn_evt_handler = ABSOLUTE(0x7ef399c);
  tws_conn_set_timing_cb = ABSOLUTE(0x7ef39a0);
  tws_conn_listen_on_edr_link = ABSOLUTE(0x7ef39a4);
  tws_conn_exit_listen_on_edr_link = ABSOLUTE(0x7ef39a8);
  tws_conn_copy_edr_link = ABSOLUTE(0x7ef39ac);
  tws_conn_clone_edr_link = ABSOLUTE(0x7ef39b0);
  tws_conn_get_edr_link_timing = ABSOLUTE(0x7ef39b4);
  tws_conn_set_edr_link_timing = ABSOLUTE(0x7ef39b8);
  tws_conn_role_switch_on_edr_link = ABSOLUTE(0x7ef39bc);
  tws_conn_get_link_sta_for_role_switch = ABSOLUTE(0x7ef39c0);
  tws_conn_set_link_sta_for_role_switch = ABSOLUTE(0x7ef39c4);
  tws_conn_detch_exit_esco = ABSOLUTE(0x7ef39c8);
  set_esco_acl_lt_addr_suspend = ABSOLUTE(0x7ef39cc);
  set_esco_acl_lt_addr_resume = ABSOLUTE(0x7ef39d0);
  tws_conn_get_link_data_for_esco = ABSOLUTE(0x7ef39d4);
  tws_conn_set_link_sta_for_esco = ABSOLUTE(0x7ef39d8);
  tws_conn_reset_timing_esco_offset = ABSOLUTE(0x7ef39dc);
  tws_conn_set_max_slot = ABSOLUTE(0x7ef39e0);
  tws_conn_enter_esco = ABSOLUTE(0x7ef39e4);
  tws_conn_get_data_for_exit_esco = ABSOLUTE(0x7ef39e8);
  tws_conn_set_data_for_exit_esco = ABSOLUTE(0x7ef39ec);
  tws_conn_exit_esco = ABSOLUTE(0x7ef39f0);
  lmp_enter_esco_role_switch_cb = ABSOLUTE(0x7ef39f4);
  tws_conn_exit_esco_role_switch_cb = ABSOLUTE(0x7ef39f8);
  tws_conn_rx_enter_esco_role_switch_req = ABSOLUTE(0x7ef39fc);
  tws_conn_rx_exit_esco_role_switch_req = ABSOLUTE(0x7ef3a00);
  tws_conn_esco_role_switch = ABSOLUTE(0x7ef3a04);
  tws_conn_change_timing = ABSOLUTE(0x7ef3a08);
  tws_conn_reset_timing_state = ABSOLUTE(0x7ef3a0c);
  tws_conn_set_state = ABSOLUTE(0x7ef3a10);
  tws_conn_clr_state = ABSOLUTE(0x7ef3a14);
  current_tws_conn_state = ABSOLUTE(0x7ef3a18);
  tws_conn_tx_sniff_req = ABSOLUTE(0x7ef3a1c);
  tws_conn_tx_unsniff_req = ABSOLUTE(0x7ef3a20);
  tws_conn_in_sniff = ABSOLUTE(0x7ef3a24);
  tws_conn_esco_start_adjust_bitoff = ABSOLUTE(0x7ef3a28);
  tws_conn_get_cacl_bitoff = ABSOLUTE(0x7ef3a2c);
  tws_conn_creat_forward_esco = ABSOLUTE(0x7ef3a30);
  tws_esco_adjust_clkoffset_enable = ABSOLUTE(0x7ef3a34);
  tws_conn_remove_forward_esco = ABSOLUTE(0x7ef3a38);
  tws_conn_forward_esco = ABSOLUTE(0x7ef3a3c);
  tws_conn_esco_check_adjust_extws = ABSOLUTE(0x7ef3a40);
  tws_conn_d_sco_cal = ABSOLUTE(0x7ef3a44);
  tws_conn_esco_creart_lt_addr = ABSOLUTE(0x7ef3a48);
  tws_conn_cacl_clkoff_for_slave = ABSOLUTE(0x7ef3a4c);
  tws_conn_get_work_mode = ABSOLUTE(0x7ef3a50);
  tws_conn_get_rssi = ABSOLUTE(0x7ef3a54);
  tws_conn_try_run_slot = ABSOLUTE(0x7ef3a58);
  tws_conn_get_run_slot = ABSOLUTE(0x7ef3a5c);
  tws_conn_plink_enter_sniff = ABSOLUTE(0x7ef3a60);
  tws_conn_plink_exit_sniff = ABSOLUTE(0x7ef3a64);
  tws_conn_plink_pure_monitor = ABSOLUTE(0x7ef3a68);
  tws_conn_monitor_on_esco_link = ABSOLUTE(0x7ef3a6c);
  tws_conn_exit_monitor_on_esco_link = ABSOLUTE(0x7ef3a70);
  tws_conn_tx_bulk_del_cmd = ABSOLUTE(0x7ef3a74);
  g_tws_device_rom = ABSOLUTE(0x7f2bb88);
  tws_device_send_event = ABSOLUTE(0x7ef3a78);
  tws_device_set_role = ABSOLUTE(0x7ef3a7c);
  tws_device_get_role = ABSOLUTE(0x7ef3a80);
  tws_connected_event_notify = ABSOLUTE(0x7ef3a84);
  tws_sys_event_notify = ABSOLUTE(0x7ef3a88);
  tws_api_set_event_handler = ABSOLUTE(0x7ef3a8c);
  tws_esco_clear_rx_packet_state = ABSOLUTE(0x7ef3a90);
  tws_esco_rx_handler = ABSOLUTE(0x7ef3a94);
  tws_esco_tx_handler = ABSOLUTE(0x7ef3a98);
  tlsp_esco_req_adjust_bitoff_cb = ABSOLUTE(0x7ef3a9c);
  tws_conn_esco_adjust_bitoff_req = ABSOLUTE(0x7ef3aa0);
  tws_conn_esco_calback = ABSOLUTE(0x7ef3aa4);
  tlsp_channel_rx_adjust_esco_bitoff = ABSOLUTE(0x7ef3aa8);
  tlsp_channel_enter_esco_cb = ABSOLUTE(0x7ef3aac);
  check_tws_enter_esco_for_start_monitor = ABSOLUTE(0x7ef3ab0);
  tws_m2s_lmp_enter_esco = ABSOLUTE(0x7ef3ab4);
  tws_lmp_sync_exit_esco = ABSOLUTE(0x7ef3ab8);
  tlsp_exit_esco_req_cb = ABSOLUTE(0x7ef3abc);
  tws_m2s_lmp_exit_esco = ABSOLUTE(0x7ef3ac0);
  tlsp_rx_enter_esco_req = ABSOLUTE(0x7ef3ac4);
  tws_conn_rx_exit_esco_do = ABSOLUTE(0x7ef3ac8);
  tlsp_rx_exit_esco_req = ABSOLUTE(0x7ef3acc);
  g_tlsp_rom = ABSOLUTE(0x7f2bbb8);
  bt_tws_varible_init = ABSOLUTE(0x7ef3ad0);
  tlsp_channel_for_id = ABSOLUTE(0x7ef3ad4);
  tlsp_channel_for_channel = ABSOLUTE(0x7ef3ad8);
  tlsp_channel_for_lmp = ABSOLUTE(0x7ef3adc);
  get_cmd_bulk = ABSOLUTE(0x7ef3ae0);
  tx_lmp_conn_core_data = ABSOLUTE(0x7ef3ae4);
  rx_lmp_conn_core_data = ABSOLUTE(0x7ef3ae8);
  tx_lmp_link_core_data = ABSOLUTE(0x7ef3aec);
  rx_lmp_link_core_data = ABSOLUTE(0x7ef3af0);
  tx_btstack_core_data_tick = ABSOLUTE(0x7ef3af4);
  tlsp_channel_start_monitor = ABSOLUTE(0x7ef3af8);
  tlsp_channel_start_monitor_cb = ABSOLUTE(0x7ef3afc);
  rx_setup_lmp_conn_completed = ABSOLUTE(0x7ef3b00);
  rx_start_monitor = ABSOLUTE(0x7ef3b04);
  tlsp_channel_setup_lmp_conn = ABSOLUTE(0x7ef3b08);
  rx_create_req = ABSOLUTE(0x7ef3b0c);
  check_is_role_switch_step = ABSOLUTE(0x7ef3b10);
  get_role_switch_setep = ABSOLUTE(0x7ef3b14);
  get_last_sbc_packet_for_rx_acl_u = ABSOLUTE(0x7ef3b18);
  tlsp_master_set_extws_state_packet_list = ABSOLUTE(0x7ef3b1c);
  tlsp_master_tx_check_packet_list = ABSOLUTE(0x7ef3b20);
  tlsp_forward_a2dp_packet_cb = ABSOLUTE(0x7ef3b24);
  tlsp_forward_lost_packet = ABSOLUTE(0x7ef3b28);
  tlsp_tx_lost_packet_list = ABSOLUTE(0x7ef3b2c);
  tlsp_rx_lost_packet_list = ABSOLUTE(0x7ef3b30);
  tlsp_rx_forward_a2dp_packet = ABSOLUTE(0x7ef3b34);
  tlsp_channel_a2dp_forward_end = ABSOLUTE(0x7ef3b38);
  tlsp_role_switch_timeout = ABSOLUTE(0x7ef3b3c);
  tlsp_role_switch_faild = ABSOLUTE(0x7ef3b40);
  tlsp_role_switch_machine_accepted_cb = ABSOLUTE(0x7ef3b44);
  tlsp_role_switch_req_cb = ABSOLUTE(0x7ef3b48);
  tlsp_esco_role_switch_suspend_lt_addr_accepted_cb = ABSOLUTE(0x7ef3b4c);
  tlsp_esco_role_switch_wait_suspend_acl_lt_addr = ABSOLUTE(0x7ef3b50);
  tlsp_esco_role_switch_resume_lt_addr_accepted_cb = ABSOLUTE(0x7ef3b54);
  tlsp_esco_role_switch_wait_resume_acl_lt_addr = ABSOLUTE(0x7ef3b58);
  tlsp_role_switch_prepare_tx_post = ABSOLUTE(0x7ef3b5c);
  tlsp_rx_enter_sniff_req = ABSOLUTE(0x7ef3b60);
  tlsp_rx_exit_sniff_req = ABSOLUTE(0x7ef3b64);
  tlsp_channel_lmp_link_timeout_check = ABSOLUTE(0x7ef3b68);
  tlsp_channel_tx_lmp_timing = ABSOLUTE(0x7ef3b6c);
  tlsp_channel_rx_lmp_timing_res = ABSOLUTE(0x7ef3b70);
  tlsp_channel_lmp_aes_req = ABSOLUTE(0x7ef3b74);
  tlsp_channel_tx_lmp_aes_res = ABSOLUTE(0x7ef3b78);
  tlsp_channel_rx_lmp_aes_res = ABSOLUTE(0x7ef3b7c);
  tlsp_event_resume_handler = ABSOLUTE(0x7ef3b80);
  lmp_a2dp_state_channge_hook = ABSOLUTE(0x7ef3b84);
  check_wait_m_lmp_start_monitor = ABSOLUTE(0x7ef3b88);
  tlsp_event_suspend_handler = ABSOLUTE(0x7ef3b8c);
  tlsp_channel_detach_cb = ABSOLUTE(0x7ef3b90);
  tlsp_channel_rx_detach = ABSOLUTE(0x7ef3b94);
  tlsp_rx_lmp_conn_detach_req = ABSOLUTE(0x7ef3b98);
  tlsp_link_detach_check = ABSOLUTE(0x7ef3b9c);
  tlsp_link_detach_hanndler = ABSOLUTE(0x7ef3ba0);
  tlsp_event_exit_sniff_handler = ABSOLUTE(0x7ef3ba4);
  tlsp_channel_cmd_handler = ABSOLUTE(0x7ef3ba8);
  tlsp_packet_handler = ABSOLUTE(0x7ef3bac);
  tlsp_channel_exit_sniff_timeout = ABSOLUTE(0x7ef3bb0);
  tlsp_event_link_connect_handler = ABSOLUTE(0x7ef3bb4);
  tlsp_event_handler = ABSOLUTE(0x7ef3bb8);
  tws_phone_link_connection = ABSOLUTE(0x7ef3bbc);
  tws_lmp_conn_rx_handler = ABSOLUTE(0x7ef3bc0);
  tws_lmp_esco_link_setup = ABSOLUTE(0x7ef3bc4);
  bredr_esco_tws_link_open = ABSOLUTE(0x7ef3bc8);
  tws_esco_transmit_deal = ABSOLUTE(0x7ef3bcc);
  tws_master_notice_slave_step_fun = ABSOLUTE(0x7ef3bd0);
  tws_hook_lmp_try_to_enter_sniff = ABSOLUTE(0x7ef3bd4);
  tws_hook_lmp_enter_sniff_cb = ABSOLUTE(0x7ef3bd8);
  tws_hook_lmp_enter_sniff = ABSOLUTE(0x7ef3bdc);
  tlsp_channel_exit_forward = ABSOLUTE(0x7ef3be0);
  tlsp_channel_exit_forward_prob = ABSOLUTE(0x7ef3be4);
  tws_lmp_exit_sniff_post_cb = ABSOLUTE(0x7ef3be8);
  tws_hook_lmp_exit_sniff = ABSOLUTE(0x7ef3bec);
  tx_lmp_conn_detach_cb = ABSOLUTE(0x7ef3bf0);
  tws_phone_link_detach = ABSOLUTE(0x7ef3bf4);
  tws_phone_link_del = ABSOLUTE(0x7ef3bf8);
  tws_role_switch_unlock = ABSOLUTE(0x7ef3bfc);
  tws_conn_role_switch_lock_ms = ABSOLUTE(0x7ef3c00);
  tlsp_channel_get_tws_state = ABSOLUTE(0x7ef3c04);
  quick_conn_timeout = ABSOLUTE(0x7ef3c08);
  quick_page_rx_frame_config = ABSOLUTE(0x7ef3c0c);
  quick_page_step2 = ABSOLUTE(0x7ef3c10);
  quick_page_scan_step2 = ABSOLUTE(0x7ef3c14);
  quick_rx_irq_handler = ABSOLUTE(0x7ef3c18);
  baseband_quick_conn_resume = ABSOLUTE(0x7ef3c1c);
  baseband_quick_conn_suspend = ABSOLUTE(0x7ef3c20);
  page_switch_ab_train = ABSOLUTE(0x7ef3c24);
  bredr_pgdt_cfg = ABSOLUTE(0x7ef3c28);
  pgdt_bitoff_set = ABSOLUTE(0x7ef3c2c);
  page_config_reset = ABSOLUTE(0x7ef3c30);
  page_timeout = ABSOLUTE(0x7ef3c34);
  page_rx_frame_config = ABSOLUTE(0x7ef3c38);
  page_rx_handler = ABSOLUTE(0x7ef3c3c);
  baseband_page_set_param = ABSOLUTE(0x7ef3c40);
  baseband_page_resume = ABSOLUTE(0x7ef3c44);
  baseband_page_suspend = ABSOLUTE(0x7ef3c48);
  pgdt_disable = ABSOLUTE(0x7ef3c4c);
  page_scan_wifi_timeout = ABSOLUTE(0x7ef3c50);
  page_scan_timeout = ABSOLUTE(0x7ef3c54);
  bredr_frame_page_scan_rx_config = ABSOLUTE(0x7ef3c58);
  page_scan_rx_handler = ABSOLUTE(0x7ef3c5c);
  baseband_page_scan_set_param = ABSOLUTE(0x7ef3c60);
  baseband_page_scan_resume = ABSOLUTE(0x7ef3c64);
  baseband_page_scan_suspend = ABSOLUTE(0x7ef3c68);
  inquiry_scan_rx_handler = ABSOLUTE(0x7ef3c6c);
  baseband_inquiry_scan_set_param = ABSOLUTE(0x7ef3c70);
  baseband_inquiry_scan_resume = ABSOLUTE(0x7ef3c74);
  baseband_inquiry_scan_suspend = ABSOLUTE(0x7ef3c78);
  lmp_setup_esco = ABSOLUTE(0x7ef3c7c);
  lmp_master_esco_response = ABSOLUTE(0x7ef3c80);
  lmp_esco_link_removed = ABSOLUTE(0x7ef3c84);
  lmp_esco_negotiation_parameters = ABSOLUTE(0x7ef3c88);
  lmp_rx_esco_link_req = ABSOLUTE(0x7ef3c8c);
  lmp_slave_esco_conn_by_remote = ABSOLUTE(0x7ef3c90);
  check_esco_packet = ABSOLUTE(0x7ef3c94);
  pop_esco_packet = ABSOLUTE(0x7ef3c98);
  lmp_private_free_esco_packet = ABSOLUTE(0x7ef3c9c);
  lmp_private_get_esco_data_len = ABSOLUTE(0x7ef3ca0);
  esco_media_get_packet_num = ABSOLUTE(0x7ef3ca4);
  lmp_private_get_esco_conn_exist = ABSOLUTE(0x7ef3ca8);
  check_esco_conn_exist = ABSOLUTE(0x7ef3cac);
  lmp_private_get_esco_conn_num = ABSOLUTE(0x7ef3cb0);
  lmp_esco_conn_wait_tws_remove = ABSOLUTE(0x7ef3cb4);
  lmp_esco_tx_mute_data = ABSOLUTE(0x7ef3cb8);
  lmp_esco_set_rx_notify = ABSOLUTE(0x7ef3cbc);
  lmp_esco_set_tx_notify = ABSOLUTE(0x7ef3cc0);
  rom_media_hook_init = ABSOLUTE(0x7ef3cc4);
  jlstream_init = ABSOLUTE(0x7ef3cc8);
  jlstream_get_frame = ABSOLUTE(0x7ef3ccc);
  jlstream_return_frame = ABSOLUTE(0x7ef3cd0);
  jlstream_push_frame = ABSOLUTE(0x7ef3cd4);
  jlstream_pull_frame = ABSOLUTE(0x7ef3cd8);
  jlstream_pull_data = ABSOLUTE(0x7ef3cdc);
  jlstream_free_frame = ABSOLUTE(0x7ef3ce0);
  jlstream_free_iport_frames = ABSOLUTE(0x7ef3ce4);
  jlstream_get_iport_data_len = ABSOLUTE(0x7ef3ce8);
  jlstream_get_iport_delay = ABSOLUTE(0x7ef3cec);
  jlstream_get_iport_frame_num = ABSOLUTE(0x7ef3cf0);
  jlstream_wakeup_thread = ABSOLUTE(0x7ef3cf4);
  jlstream_add_thread = ABSOLUTE(0x7ef3cf8);
  g_jlstream = ABSOLUTE(0x7f2bbc8);
  stream_node_ioctl = ABSOLUTE(0x7ef3cfc);
  __stream_node_ioctl = ABSOLUTE(0x7ee9754);
  jlstream_node_ioctl = ABSOLUTE(0x7ef3d00);
  jlstream_ioctl = ABSOLUTE(0x7ef3d04);
  jlstream_iport_ioctl = ABSOLUTE(0x7ef3d08);
  jlstream_for_node = ABSOLUTE(0x7ef3d0c);
  jlstream_read_node_data = ABSOLUTE(0x7ef3d10);
  jlstream_read_node_port_data_wide = ABSOLUTE(0x7ef3d14);
  jlstream_read_stream_crc = ABSOLUTE(0x7ef3d18);
  jlstream_pipeline_parse = ABSOLUTE(0x7ef3d1c);
  jlstream_pipeline_parse_by_node_name = ABSOLUTE(0x7ef3d20);
  jlstream_set_scene = ABSOLUTE(0x7ef3d24);
  jlstream_set_coexist = ABSOLUTE(0x7ef3d28);
  jlstream_set_callback = ABSOLUTE(0x7ef3d2c);
  jlstream_set_dec_file = ABSOLUTE(0x7ef3d30);
  jlstream_set_enc_file = ABSOLUTE(0x7ef3d34);
  jlstream_start = ABSOLUTE(0x7ef3d38);
  jlstream_pp_toggle = ABSOLUTE(0x7ef3d3c);
  jlstream_stop = ABSOLUTE(0x7ef3d40);
  jlstream_release = ABSOLUTE(0x7ef3d44);
  jlstream_get_node = ABSOLUTE(0x7ef3d48);
  jlstream_set_node_param_s = ABSOLUTE(0x7ef3d4c);
  jlstream_get_node_param_s = ABSOLUTE(0x7ef3d50);
  jlstream_put_node = ABSOLUTE(0x7ef3d54);
  jlstream_set_node_param = ABSOLUTE(0x7ef3d58);
  jlstream_get_node_param = ABSOLUTE(0x7ef3d5c);
  jlstream_fade_init = ABSOLUTE(0x7ef3d60);
  jlstream_fade_data = ABSOLUTE(0x7ef3d64);
  jlstream_fade_out_32bit = ABSOLUTE(0x7ef3d68);
  jlstream_fade_out = ABSOLUTE(0x7ef3d6c);
  jlstream_fade_in_32bit = ABSOLUTE(0x7ef3d70);
  jlstream_fade_in = ABSOLUTE(0x7ef3d74);
  jlstream_cross_fade = ABSOLUTE(0x7ef3d78);
  jlstream_cross_fade_32bit = ABSOLUTE(0x7ef3d7c);
  jlstream_global_lock = ABSOLUTE(0x7ef3d80);
  jlstream_global_unlock = ABSOLUTE(0x7ef3d84);
  jlstream_global_locked = ABSOLUTE(0x7ef3d88);
  jlstream_global_pause = ABSOLUTE(0x7ef3d8c);
  jlstream_global_resume = ABSOLUTE(0x7ef3d90);
  jlstream_lock = ABSOLUTE(0x7ef3d94);
  jlstream_unlock = ABSOLUTE(0x7ef3d98);
  jlstream_handle_frame_timestamp = ABSOLUTE(0x7ef3d9c);
  jlstream_get_frame_time = ABSOLUTE(0x7ef3da0);
  jlstream_flow_ctrl_check = ABSOLUTE(0x7ef3da4);
  __jlstream_push_frame = ABSOLUTE(0x7ef3da8);
  jlstream_free = ABSOLUTE(0x7ef3dac);
  jlstream_ref_inc = ABSOLUTE(0x7ef3db0);
  jlstream_ref_dec = ABSOLUTE(0x7ef3db4);
  jlstream_node_lock = ABSOLUTE(0x7ef3db8);
  jlstream_node_unlock = ABSOLUTE(0x7ef3dbc);
  jlstream_create = ABSOLUTE(0x7ef3dc0);
  jlstream_create_s_node = ABSOLUTE(0x7ef3dc4);
  jlstream_create_node = ABSOLUTE(0x7ef3dc8);
  jlstream_open_node_iport = ABSOLUTE(0x7ef3dcc);
  jlstream_open_node_oport = ABSOLUTE(0x7ef3dd0);
  jlstream_link_port = ABSOLUTE(0x7ef3dd4);
  jlstream_negotiate = ABSOLUTE(0x7ef3dd8);
  jlstream_release_nodes = ABSOLUTE(0x7ef3ddc);
  jlstream_run = ABSOLUTE(0x7ef3de0);
  jlstream_read_pipeline_data = ABSOLUTE(0x7ef3de4);
  jlstream_read_info_data = ABSOLUTE(0x7ef3de8);
  jlstream_read_form_cfg_data = ABSOLUTE(0x7ef3dec);
  jlstream_read_form_data = ABSOLUTE(0x7ef3df0);
  jlstream_read_node_data_new = ABSOLUTE(0x7ef3df4);
  jlstream_read_form_node_info_base = ABSOLUTE(0x7ef3df8);
  jlstream_read_effects_online_param = ABSOLUTE(0x7ef3dfc);
  jlstream_read_node_info_data = ABSOLUTE(0x7ef3e00);
  jlstream_read_node_data_by_cfg_index = ABSOLUTE(0x7ef3e04);
  jlstream_read_bit_width = ABSOLUTE(0x7ef3e08);
  jlstream_is_contains_node_from = ABSOLUTE(0x7ef3e0c);
  jlstream_read_indicator_node_data = ABSOLUTE(0x7ef3e10);
  jldemuxer_file_coding_type_filter = ABSOLUTE(0x7ef3e14);
  source_plug_get_output_frame = ABSOLUTE(0x7ef3e18);
  source_plug_put_output_frame = ABSOLUTE(0x7ef3e1c);
  source_plug_get_output_frame_by_id = ABSOLUTE(0x7ef3e20);
  source_plug_put_output_frame_by_id = ABSOLUTE(0x7ef3e24);
  jldemuxer_get_tone_file_fmt = ABSOLUTE(0x7ef3e28);
  jlstream_init_maskrom_output_delay = ABSOLUTE(0x7ef3e2c);
  get_source_node_plug_uuid = ABSOLUTE(0x7ef3e30);
  jlstream_read_pipeline_param_group_num = ABSOLUTE(0x7ef3e34);
  decoder_node_get_plug_hook = ABSOLUTE(0x7ef3e38);
  decoder_plug_read_data = ABSOLUTE(0x7ef3e3c);
  decoder_plug_output_data = ABSOLUTE(0x7ef3e40);
  decoder_plug_pull_frame = ABSOLUTE(0x7ef3e44);
  decoder_plug_free_frame = ABSOLUTE(0x7ef3e48);
  encoder_plug_read_data = ABSOLUTE(0x7ef3e4c);
  encoder_plug_output_data = ABSOLUTE(0x7ef3e50);
  encoder_plug_get_output_frame = ABSOLUTE(0x7ef3e54);
  encoder_plug_free_frame = ABSOLUTE(0x7ef3e58);
  encoder_plug_put_output_frame = ABSOLUTE(0x7ef3e5c);
  encoder_plug_get_bit_width = ABSOLUTE(0x7ef3e60);
  audio_cfifo_init = ABSOLUTE(0x7ef3e64);
  audio_cfifo_reset = ABSOLUTE(0x7ef3e68);
  audio_cfifo_channel_add = ABSOLUTE(0x7ef3e6c);
  audio_cfifo_channel_del = ABSOLUTE(0x7ef3e70);
  audio_cfifo_read_update = ABSOLUTE(0x7ef3e74);
  audio_cfifo_channel_write = ABSOLUTE(0x7ef3e78);
  audio_cfifo_channel_write_fixed_data = ABSOLUTE(0x7ef3e7c);
  audio_cfifo_channel_clear = ABSOLUTE(0x7ef3e80);
  audio_cfifo_get_write_offset = ABSOLUTE(0x7ef3e84);
  audio_cfifo_get_unread_samples = ABSOLUTE(0x7ef3e88);
  audio_cfifo_channel_unread_diff_samples = ABSOLUTE(0x7ef3e8c);
  audio_cfifo_channel_num = ABSOLUTE(0x7ef3e90);
  audio_cfifo_set_readlock_samples = ABSOLUTE(0x7ef3e94);
  audio_cfifo_get_readlock_samples = ABSOLUTE(0x7ef3e98);
  audio_cfifo_read_with_callback = ABSOLUTE(0x7ef3e9c);
  audio_cfifo_channel_unread_samples = ABSOLUTE(0x7ef3ea0);
  audio_cfifo_channel_write_offset = ABSOLUTE(0x7ef3ea4);
  audio_cfifo_read_data = ABSOLUTE(0x7ef3ea8);
  audio_cfifo_get_fifo_rp = ABSOLUTE(0x7ef3eac);
  audio_cfifo_get_fifo_sample_size = ABSOLUTE(0x7ef3eb0);
  audio_cfifo_channel_add_with_fifo_rp = ABSOLUTE(0x7ef3eb4);
  eq_cos_sin = ABSOLUTE(0x7ef3eb8);
  eq_sqrt = ABSOLUTE(0x7ef3ebc);
  eq_exp = ABSOLUTE(0x7ef3ec0);
  eq_ln = ABSOLUTE(0x7ef3ec4);
  media_rom_decoder_node_init = ABSOLUTE(0x7ef3ec8);
  media_rom_encoder_node_init = ABSOLUTE(0x7ef3ecc);
  source_node_adapter = ABSOLUTE(0x7ea9f80);
  decoder_node_adapter = ABSOLUTE(0x7ea9f9c);
  encoder_node_adapter = ABSOLUTE(0x7ea9fb8);
  convert_node_adapter = ABSOLUTE(0x7ea9ff0);
  convert_data_round_node_adapter = ABSOLUTE(0x7ea9fd4);
  mixer_node_adapter = ABSOLUTE(0x7eaa00c);


  rom_stream_node_adapter_begin = ABSOLUTE(0x7ea9f80);
  rom_stream_node_adapter_end = ABSOLUTE(0x7eaa028);
  rom_source_node_plug_begin = ABSOLUTE(0x7eaa028);
  rom_source_node_plug_end = ABSOLUTE(0x7eaa0b4);
  tone_file_plug = ABSOLUTE(0x7eaa07c);
  ring_file_plug = ABSOLUTE(0x7eaa060);
  key_tone_file_plug = ABSOLUTE(0x7eaa044);
  file_play_plug = ABSOLUTE(0x7eaa028);
  music_file_plug = ABSOLUTE(0x7eaa098);
  wts_dec_plug = ABSOLUTE(0x7eaa0b4);
  sine_dec_plug = ABSOLUTE(0x7eaa0c8);
  sin_tone_open = ABSOLUTE(0x7eee084);
  sin_tone_make = ABSOLUTE(0x7eee104);
  sin_tone_close = ABSOLUTE(0x7eee29a);
  pcm_dec_plug = ABSOLUTE(0x7eaa0dc);
  sbc_decoder_sw_plug = ABSOLUTE(0x7eaa0f0);
  logAprx_CORDIC_float = ABSOLUTE(0x7ef3ed0);
  expAprx_CORDIC_float = ABSOLUTE(0x7ef3ed4);
  magnAprx_float = ABSOLUTE(0x7ef3ed8);
  VectorSet_float_f_f = ABSOLUTE(0x7ef3edc);
  VecMagRecAve_float_c_f_f = ABSOLUTE(0x7ef3ee0);
  VecMulScalar_float_c_f_c = ABSOLUTE(0x7ef3ee4);
  VecConjEleMul_float_c_c_c = ABSOLUTE(0x7ef3ee8);
  VecPlus_float_f_f_f = ABSOLUTE(0x7ef3eec);
  VecDivide_float_c_f_c_f = ABSOLUTE(0x7ef3ef0);
  VecPlus_float_c_c_c = ABSOLUTE(0x7ef3ef4);
  VecConjMulRecAve_float_c_c_c_f = ABSOLUTE(0x7ef3ef8);
  VecGetMag_float_c_f = ABSOLUTE(0x7ef3efc);
  VecMax_float_f_f = ABSOLUTE(0x7ef3f00);
  VecRecAve_float_f_f_f = ABSOLUTE(0x7ef3f04);
  VecEleMul_float_f_f_f = ABSOLUTE(0x7ef3f08);
  VecMagAndDiv_float_c_f_f_f = ABSOLUTE(0x7ef3f0c);
  VecMin_float_f_f = ABSOLUTE(0x7ef3f10);
  VecMinus_float_f_f_f = ABSOLUTE(0x7ef3f14);
  VecMean_float_f_f = ABSOLUTE(0x7ef3f18);
  VecEleMul_float_c_f_c = ABSOLUTE(0x7ef3f1c);
  VecMeanSqu_float_c_f = ABSOLUTE(0x7ef3f20);
  VecCopy_float_f_f = ABSOLUTE(0x7ef3f24);
  VecMin_float_f_f_f = ABSOLUTE(0x7ef3f28);
  VecDivide_float_f_f_f_f = ABSOLUTE(0x7ef3f2c);
  VecCompBT_float_f_f_f = ABSOLUTE(0x7ef3f30);
  VecCondCopy_float_f_f_f = ABSOLUTE(0x7ef3f34);
  VecMulScalar_float_f_f_f = ABSOLUTE(0x7ef3f38);
  VecPlusScalar_float_f_f_f = ABSOLUTE(0x7ef3f3c);
  VecMinScalar_float_f_f_f = ABSOLUTE(0x7ef3f40);
  VecOpposite_float_f_f = ABSOLUTE(0x7ef3f44);
  VecEleMla_float_f_f_f = ABSOLUTE(0x7ef3f48);
  VecEleMla_float_c_c_c = ABSOLUTE(0x7ef3f4c);
  VecMinus_float_c_c_c = ABSOLUTE(0x7ef3f50);
  VecDotProduct_float_f_f_f = ABSOLUTE(0x7ef3f54);
  VecDotProduct_float_c_c_c = ABSOLUTE(0x7ef3f58);
  VecDotProduct_float_c_f_c = ABSOLUTE(0x7ef3f5c);
  VecCopy_float_c_c = ABSOLUTE(0x7ef3f60);
  VecCopy_float_f_c = ABSOLUTE(0x7ef3f64);
  VecConjDotProduct_float_c_c_c = ABSOLUTE(0x7ef3f68);
  VecNormalize_float_c_c_f = ABSOLUTE(0x7ef3f6c);
  VecRecAve_float_c_c_f = ABSOLUTE(0x7ef3f70);
  VecOverlapShift_float_f_f_i = ABSOLUTE(0x7ef3f74);
  VecMax_float_f_f_f = ABSOLUTE(0x7ef3f78);
  VecConjEwMulAndDiv_float_c_c_f_f_c = ABSOLUTE(0x7ef3f7c);
  VecPlusMulScalar_float_c_c_f_c = ABSOLUTE(0x7ef3f80);
  VecMeanSq_float_f_f = ABSOLUTE(0x7ef3f84);
  VecCondCopy_float_c_i_c = ABSOLUTE(0x7ef3f88);
  VecEleMulAndDiv_float_f_f_f_f_f = ABSOLUTE(0x7ef3f8c);
  VectorSet_float_f_c = ABSOLUTE(0x7ef3f90);
  VecDivScalar_float_f_f_f = ABSOLUTE(0x7ef3f94);
  VecDivScalar_float_c_f_c = ABSOLUTE(0x7ef3f98);
  VecPlusScalar_float_c_f_c = ABSOLUTE(0x7ef3f9c);
  VecMinScalar_float_c_f_c = ABSOLUTE(0x7ef3fa0);
  VecEleMul_s16_s16_s32 = ABSOLUTE(0x7ef3fa4);
  VecEleMul_s16_s32_s16 = ABSOLUTE(0x7ef3fa8);
  VecEleMul_s32_s16_s32 = ABSOLUTE(0x7ef3fac);
  VecOvShift_s16_s16 = ABSOLUTE(0x7ef3fb0);
  VecOvShift_s16_s32 = ABSOLUTE(0x7ef3fb4);
  VecCopy_s16_s32 = ABSOLUTE(0x7ef3fb8);
  VecCopy_s32_s16 = ABSOLUTE(0x7ef3fbc);
  VecMinus_s16_s32_s32 = ABSOLUTE(0x7ef3fc0);
  VecMeanSq_s16_s32 = ABSOLUTE(0x7ef3fc4);
  VecMeanSq_s16_f32 = ABSOLUTE(0x7ef3fc8);
  VecOverShift_s16_f32 = ABSOLUTE(0x7ef3fcc);
  VecMinus_s16_f32_f32 = ABSOLUTE(0x7ef3fd0);
  VectorCopy_f32_s16 = ABSOLUTE(0x7ef3fd4);
  VecEleMul_s16_s16_f32 = ABSOLUTE(0x7ef3fd8);
  VecEleMul_f32_s16_f32 = ABSOLUTE(0x7ef3fdc);
  MatrixCopy_float_c_c = ABSOLUTE(0x7ef3fe0);
  MatrixCopy_float_f_f = ABSOLUTE(0x7ef3fe4);
  MatrixEwMulAndSumOneDim_float_c_c_c_s0 = ABSOLUTE(0x7ef3fe8);
  MatrixEwMulAndSumOneDim_float_c_c_c_s1 = ABSOLUTE(0x7ef3fec);
  MatrixEwMulAndSumOneDim_float_f_f_f_s0 = ABSOLUTE(0x7ef3ff0);
  MatrixEwMulAndSumOneDim_float_f_f_f_s1 = ABSOLUTE(0x7ef3ff4);
  MatrixEwConjMulAndSumOneDim_float_c_c_c_s0 = ABSOLUTE(0x7ef3ff8);
  MatrixEwConjMulAndSumOneDim_float_c_c_c_s1 = ABSOLUTE(0x7ef3ffc);
  WOLAAnalysisFilter_Float_M256_m4_r1 = ABSOLUTE(0x7ea1880);
  WOLASynthesisFilter_Float_M256_m4_r1 = ABSOLUTE(0x7ea0880);
  Freq2Bark_Coeff_Float_M256_bark64_fs16000 = ABSOLUTE(0x7ea4880);
  Freq2Bark_Idx_M256_bark64_fs16000 = ABSOLUTE(0x7ea5048);
  Freq2Bark_Len_M256_bark64_fs16000 = ABSOLUTE(0x7ea50c8);
  Bark2Freq_Coeff_Float_M256_bark64_fs16000 = ABSOLUTE(0x7ea4c64);
  Bark2Freq_Idx_M256_bark64_fs16000 = ABSOLUTE(0x7ea5148);
  Bark2Freq_Len_M256_bark64_fs16000 = ABSOLUTE(0x7ea524a);
  sine_long_1024 = ABSOLUTE(0x7ea2880);
  kbd_long_1024 = ABSOLUTE(0x7ea3880);

EXTERN(
_start




breakpoint_init
dac_node_adapter


clk_sync_node_adapter
resample_node_adapter
bt_audio_sync_node_adapter


adc_file_plug
msbc_decoder_sw_plug





msbc_encoder_plug
cvsd_decoder_plug
cvsd_encoder_plug
wdrc_node_adapter
voice_changer_node_adapter







noisegate_node_adapter



frequency_shift_node_adapter



howling_suppress_node_adapter
vocal_remover_node_adapter
eq_node_adapter
mp3_dec_plug
fat_vfs_ops
indicator_node_adapter







channel_expander_node_adapter
fade_node_adapter
limiter_node_adapter
preverb_echo_combined_node_adapter
);

UPDATA_SIZE = 0x200;
UPDATA_BEG = _MASK_EXPORT_MEM_BEGIN - UPDATA_SIZE;
UPDATA_BREDR_BASE_BEG = 0x2f0000;

RAM_LIMIT_L = 0x7F00000;
RAM_LIMIT_H = UPDATA_BEG;
PHY_RAM_SIZE = RAM_LIMIT_H - RAM_LIMIT_L;


ISR_BASE = _IRQ_MEM_ADDR;
ROM_RAM_SIZE = _MASK_EXPORT_MEM_SIZE;
ROM_RAM_BEG = _MASK_EXPORT_MEM_BEGIN;

CMAC_RAM0_BEG = 0x150000;
CMAC_RAM0_END = RAM_LIMIT_H;
CMAC_RAM0_SIZE = CMAC_RAM0_END - CMAC_RAM0_BEG;



RAM0_BEG = RAM_LIMIT_L;




RAM0_END = RAM_LIMIT_H;


RAM0_SIZE = RAM0_END - RAM0_BEG;


CODE_BEG = 0x8000100;







EQ_PRIV_COEFF_BASE =0x2F0600;
EQ_PRIV_SECTION_NUM = 10;
EQ_PRIV_COEFF_END = EQ_PRIV_COEFF_BASE + 4 * EQ_PRIV_SECTION_NUM * (5+3)*2;





FREE_IACHE0_WAY = 0;




ICACHE0_RAM_SIZE = 0*4K;





MEMORY
{
 code0(rx) : ORIGIN = CODE_BEG, LENGTH = 524288
 ram0(rwx) : ORIGIN = RAM0_BEG, LENGTH = RAM0_SIZE






    icache0_ram(rw) : ORIGIN = 0x7D00000+((4-FREE_IACHE0_WAY)*4K), LENGTH = ICACHE0_RAM_SIZE



}


ENTRY(_start)

SECTIONS
{

.debug_str : { *(.debug_str) }
.debug_loc : { *(.debug_loc) }
.debug_abbrev : { *(.debug_abbrev) }
.debug_info : { *(.debug_info) }
.debug_ranges : { *(.debug_ranges) }
.debug_macinfo : { *(.debug_macinfo) }

.debug_pubnames : { *(.debug_pubnames) }
.debug_pubtypes : { *(.debug_pubtypes) }
.debug_frame : { *(.debug_frame) }
.debug_line : { *(.debug_line) }
.debug_aranges : { *(.debug_aranges) }

    . = ORIGIN(ram0);

    .mmu_tlb ALIGN(0x4000):
    {
        *(.mmu_tlb_segment);
    } > ram0

 .boot_info ALIGN(32):
 {
  *(.boot_info)
        . = ALIGN(4);

        *(.debug_record)
        . = ALIGN(4);
 } > ram0

 .irq_stack ALIGN(32):
    {
        _cpu0_sstack_begin = .;
        *(.cpu0_stack)
        _cpu0_sstack_end = .;
  . = ALIGN(4);

    } > ram0

 .data ALIGN(32):SUBALIGN(4)
 {

        . = ALIGN(4);
        *(.data_magic)

        . = ALIGN(4);
        app_mode_begin = .;
  KEEP(*(.app_mode))
        app_mode_end = .;

  . = ALIGN(4);

        local_tws_ops_begin = .;
  KEEP(*(.local_tws))
        local_tws_ops_end = .;

  . = ALIGN(4);

        *(.data*)
        *(.*.data)

         . = ALIGN(4);
         __fm_movable_slot_start = .;
         *(.movable.slot.1);
         __fm_movable_slot_end = .;

         __bt_movable_slot_start = .;
         *(.movable.slot.2);
         __bt_movable_slot_end = .;

         . = ALIGN(4);
         __aac_movable_slot_start = .;
         *(.movable.slot.3)
         __aac_movable_slot_end = .;

         . = ALIGN(4);
         __aec_movable_slot_start = .;
         *(.movable.slot.4)
         __aec_movable_slot_end = .;

   . = ALIGN(4);
         __mic_eff_movable_slot_start = .;
         *(.movable.slot.5)
         __mic_eff_movable_slot_end = .;

        . = ALIGN(4);
         __power_driver_movable_slot_start = .;
         *(.movable.slot.6)
         __power_driver_movable_slot_end = .;
   . = ALIGN(4);


     *(.crypto_ecdh_data)
     *(.crypto_data)
     *(.uECC_data)
     *(.ECDH_sample_data)
 . = ALIGN(4);
 } > ram0

 .bss ALIGN(32):SUBALIGN(4)
    {
        . = ALIGN(4);
        *(.bss)
        *(.*.data.bss)
        . = ALIGN(4);
        *(.*.data.bss.nv)
        . = ALIGN(4);
        *(.volatile_ram)

  *(.btstack_pool)

        *(.mem_heap)
  *(.memp_memory_x)

        . = ALIGN(4);

        *(.usb.data.bss.exchange)


        . = ALIGN(4);
  *(.non_volatile_ram)

        . = ALIGN(4);



        *(.uECC_bss)
        *(.ECDH_sample_bss)
        *(.crypto_bss)
 . = ALIGN(32);

    } > ram0


 .data_code ALIGN(32):SUBALIGN(4)
 {
  data_code_pc_limit_begin = .;





    . = ALIGN(4);
 cvp_data_code_begin = . ;
    . = ALIGN(4);
    cvp_data_code_end = . ;
    cvp_data_code_size = cvp_data_code_end - cvp_data_code_begin ;

    media_data_code_start = .;
    . = ALIGN(4);
    *(.kws_common_data_multi_26k)
    *(.jlsp_kws_music_code)
    *(.jlsp_kws_music_const)
    *(.jlsp_far_keyword_const)
    *(.jlsp_far_keyword_code)
    *(.jlsp_far_front_code)
    *(.jlsp_far_front_const)
    . = ALIGN(4);
    *(.pSOUND360TD_cal_sparse_code)
    *(.pSOUND360TD_cal_code)
    *(.pSOUND360TD_cal_const)
    *(.spatial_mem)
    *(.TDSpatial.text)
    *(.TDSpatial.text.cache.L2)
    . = ALIGN(4);
 *(.dac_io_irq_handler.text.cache.L2)
    . = ALIGN(4);
    media_data_code_end = .;
    media_data_code_size = media_data_code_end - media_data_code_start;

        btctler_data_start = .;

        BTCTLER_CONTROLLER_DATA_START = .;
        *(.bt_rf_data)
  *(.vendor_manager_data)
  *(.device_manager_data)
  *(.hci_controller_data)
  *(.hci_interface_data)
        BTCTLER_CONTROLLER_DATA_SIZE = ABSOLUTE(. - BTCTLER_CONTROLLER_DATA_START);

        BTCTLER_LE_CONTROLLER_DATA_START = .;
        *(.ble_ll_data)
        *(.ble_hci_data)
        *(.classic_hci_data)
        *(.ble_rf_data)
        BTCTLER_LE_CONTROLLER_DATA_SIZE = ABSOLUTE(. - BTCTLER_LE_CONTROLLER_DATA_START);

        BTCTLER_CL_DATA_START = .;
        *(.classic_lmp_data)
        *(.classic_lmp_auth_data)
        *(.classic_lmp_bigint_data)
        *(.classic_lmp_crypt_data)
        *(.classic_lmp_ecdh_data)
        *(.classic_lmp_linkbulk_data)
        *(.classic_lmp_hmac_data)
        *(.classic_rf_data)
        *(.classic_bb_data)
        BTCTLER_CL_DATA_SIZE = ABSOLUTE(. - BTCTLER_CL_DATA_START);
        btctler_data_end = .;
 *(.flushinv_icache)
        *(.cache)
        *(.os_critical_code)
        *(.os.text*)
        *(.volatile_ram_code)



        *(.memory.text.cache.L1)


        *(.clock.text.cache.L1)



        *(.sfc.text.cache.L1)
        *(.movable.text.cache.L1)
        *(.usb.text.cache.L1)



        *(.gptimer.text.cache.L1)


       *(.audio.text.cache.L1)
       *(.uart.text.cache.L1)
       *(.timer.text.cache.L1)
        *(.ui_ram)
        *(.fm.text.cache.L1)
         . = ALIGN(4);
        *(.hw_eq_irq_handler.text.cache.L1)
         . = ALIGN(4);
        *(.hw_eq_irq_handler.text.cache.L1)

         . = ALIGN(4);
        *(.movable.stub.1)
        *(.movable.stub.2)
        *(.movable.stub.3)
        *(.movable.stub.4)
        *(.movable.stub.5)
        *(.movable.stub.6)


  . = ALIGN(4);
        *(.bank_code.text.cache.L2)

 } > ram0

 .data_code_z ALIGN(32):SUBALIGN(4)
 {
  . = ALIGN(4);
  . = ALIGN(4);
 } > ram0






 OVERLAY : AT(0x200000) SUBALIGN(4)
    {
  .overlay_aec
  {
            . = ALIGN(4);
   aec_code_begin = . ;
   . = ALIGN(4);
   aec_code_end = . ;
   aec_code_size = aec_code_end - aec_code_begin ;
  }
        .overlay_aac
        {

        }

 } > ram0


    .ram0_empty0 ALIGN(4) :
 {
        . = . + 4;
    } > ram0


 OVERLAY : AT(0x210000) SUBALIGN(4)
    {
  .overlay_aec_ram
  {
            . = ALIGN(4);
  }

  .overlay_aac_ram
  {
            . = ALIGN(4);



  }

  .overlay_mp3
  {
   *(.mp3_mem)
   *(.mp3_ctrl_mem)
   *(.mp3pick_mem)
   *(.mp3pick_ctrl_mem)
   *(.dec2tws_mem)
  }

     .overlay_wav
  {

   *(.wav_mem)
   *(.wav_ctrl_mem)
  }


  .overlay_wma
  {
   *(.wma_mem)
   *(.wma_ctrl_mem)
   *(.wmapick_mem)
   *(.wmapick_ctrl_mem)
  }
  .overlay_ape
        {
            *(.ape_mem)
            *(.ape_ctrl_mem)
  }
  .overlay_flac
        {
            *(.flac_mem)

            *(.flac_ctrl_mem)
  }
  .overlay_m4a
        {
            *(.m4a_mem)
            *(.m4a_ctrl_mem)
         *(.m4apick_mem)
   *(.m4apick_ctrl_mem)

  }
  .overlay_amr
        {
            *(.amr_mem)
            *(.amr_ctrl_mem)
  }
  .overlay_alac
  {
   *(.alac_ctrl_mem)
  }
  .overlay_dts
        {
            *(.dts_mem)
            *(.dts_ctrl_mem)
  }
  .overlay_fm
  {
   *(.fm_mem)
  }
        .overlay_pc
  {



  }




    } > ram0


    bank_code_run_addr = .;

    OVERLAY : AT(0x300000) SUBALIGN(4)
    {
        .overlay_bank0
        {
            *(.bank.code.0*)
            *(.bank.const.0*)
            . = ALIGN(4);
        }
        .overlay_bank1
        {
            *(.bank.code.1*)
            *(.bank.const.1*)
            . = ALIGN(4);
        }
        .overlay_bank2
        {
            *(.bank.code.2*)
            *(.bank.const.2*)
            *(.bank.ecdh.*)
            . = ALIGN(4);
        }
        .overlay_bank3
        {
            *(.bank.code.3*)
            *(.bank.const.3*)
            *(.bank.enc.*)
            . = ALIGN(4);
        }
        .overlay_bank4
        {
            *(.bank.code.4*)
            *(.bank.const.4*)
            . = ALIGN(4);
        }
        .overlay_bank5
        {
            *(.bank.code.5*)
            *(.bank.const.5*)
            . = ALIGN(4);
        }
        .overlay_bank6
        {
            *(.bank.code.6*)
            *(.bank.const.6*)
            . = ALIGN(4);
        }
        .overlay_bank7
        {
            *(.bank.code.7*)
            *(.bank.const.7*)
            . = ALIGN(4);
        }
        .overlay_bank8
        {
            *(.bank.code.8*)
            *(.bank.const.8*)
            . = ALIGN(4);
        }
        .overlay_bank9
        {
            *(.bank.code.9*)
            *(.bank.const.9*)
            . = ALIGN(4);
        }
    } > ram0


 data_code_pc_limit_end = .;
 __report_overlay_end = .;

 _HEAP_BEGIN = . ;
 _HEAP_END = RAM0_END;
    . = ORIGIN(icache0_ram);
    .icache0_ram_data_code ALIGN(32):SUBALIGN(4)
    {
  icache0_ram_data_code_pc_limit_begin = .;
  . = ALIGN(4);
        *(.icache0_code)
  . = ALIGN(4);
  icache0_ram_data_code_pc_limit_end = .;
    } > icache0_ram

    .icache0_ram_bss ALIGN(32):SUBALIGN(4)
    {
  . = ALIGN(4);
        *(.icache0_pool)
  . = ALIGN(4);
    } > icache0_ram
    . = ORIGIN(code0);
    .text ALIGN(4):SUBALIGN(4)
    {
        PROVIDE(text_rodata_begin = .);

        *(.startup.text)

  *(.text)
        *(.*.text)
        *(.*.text.const)
        *(.*.text.const.*)
  . = ALIGN(4);


        *(.*.text.cache.L1*)
        *(.*.text.cache.L2*)


  . = ALIGN(4);
     update_target_begin = .;
     PROVIDE(update_target_begin = .);
     KEEP(*(.update_target))
     update_target_end = .;
     PROVIDE(update_target_end = .);
  . = ALIGN(4);

  *(.LOG_TAG_CONST*)
        *(.rodata*)

  . = ALIGN(4);
        PROVIDE(text_rodata_end = .);

        clock_critical_handler_begin = .;
        KEEP(*(.clock_critical_txt))
        clock_critical_handler_end = .;

        chargestore_handler_begin = .;
        KEEP(*(.chargestore_callback_txt))
        chargestore_handler_end = .;



        . = ALIGN(4);
        app_msg_handler_begin = .;
  KEEP(*(.app_msg_handler))
        app_msg_handler_end = .;

        . = ALIGN(4);
        app_msg_prob_handler_begin = .;
  KEEP(*(.app_msg_prob_handler))
        app_msg_prob_handler_end = .;

        . = ALIGN(4);
        app_charge_handler_begin = .;
  KEEP(*(.app_charge_handler.0))
  KEEP(*(.app_charge_handler.1))
        app_charge_handler_end = .;

        . = ALIGN(4);
        scene_ability_begin = .;
  KEEP(*(.scene_ability))
        scene_ability_end = .;



        . = ALIGN(4);
        stream_node_adapter_begin = .;
        KEEP(*(.stream_node_adapter))
        stream_node_adapter_end = .;

        . = ALIGN(4);
        source_node_plug_begin = .;
        KEEP(*(.source_node_plug))
        source_node_plug_end = .;

        . = ALIGN(4);
        decoder_plug_begin = .;
        KEEP(*(.decoder_plug))
        decoder_plug_end = .;

        . = ALIGN(4);
        encoder_plug_begin = .;
        KEEP(*(.encoder_plug))
        encoder_plug_end = .;

        . = ALIGN(4);
        audio_package_begin = .;
        KEEP(*(.audio_package_handler))
        audio_package_end = .;

        fm_dev_begin = .;
        KEEP(*(.fm_dev))
        fm_dev_end = .;

        fm_emitter_dev_begin = .;
        KEEP(*(.fm_emitter_dev))
        fm_emitter_dev_end = .;

        storage_device_begin = .;
        KEEP(*(.storage_device))
        storage_device_end = .;


  . = ALIGN(4);
        *(.gpio.text.cache.L2)
  *(.LED_code)
  *(.LED_const)



  . = ALIGN(4);
        *(.clock.text.cache.L2)


  . = ALIGN(4);
     key_ops_begin = .;
        KEEP(*(.key_operation))
     key_ops_end = .;

        . = ALIGN(4);
        key_callback_begin = .;
  KEEP(*(.key_cb))
        key_callback_end = .;

  . = ALIGN(4);
  tool_interface_begin = .;
  KEEP(*(.tool_interface))
  tool_interface_end = .;

        . = ALIGN(4);
        effects_online_adjust_begin = .;
        KEEP(*(.effects_online_adjust))
        effects_online_adjust_end = .;

        . = ALIGN(4);
        le_audio_mode_ops_begin = .;
        KEEP(*(.le_audio_mode_ops))
        le_audio_mode_ops_end = .;

        . = ALIGN(4);
        wireless_trans_ops_begin = .;
        KEEP(*(.wireless_trans))
        wireless_trans_ops_end = .;

        . = ALIGN(4);
        connected_sync_channel_begin = .;
        KEEP(*(.connected_call_sync))
        connected_sync_channel_end = .;

        . = ALIGN(4);
        conn_sync_call_func_begin = .;
        KEEP(*(.connected_sync_call_func))
        conn_sync_call_func_end = .;

        . = ALIGN(4);
        conn_data_trans_stub_begin = .;
        KEEP(*(.conn_data_trans_stub))
        conn_data_trans_stub_end = .;

        . = ALIGN(4);
        vm_reg_id_begin = .;
        KEEP(*(.vm_manage_id_text))
        vm_reg_id_end = .;

        . = ALIGN(4);
        wireless_data_callback_func_begin = .;
        KEEP(*(.wireless_call_sync))
        wireless_data_callback_func_end = .;

        . = ALIGN(4);
        wireless_sync_call_func_begin = .;
        KEEP(*(.wireless_sync_call_func))
        wireless_sync_call_func_end = .;

        . = ALIGN(4);
        wireless_custom_data_trans_stub_begin = .;
        KEEP(*(.wireless_custom_data_trans_stub))
        wireless_custom_data_trans_stub_end = .;


        . = ALIGN(4);
        conn_data_trans_stub_begin = .;
        KEEP(*(.conn_data_trans_stub))
        conn_data_trans_stub_end = .;

  . = ALIGN(4);
        __fm_movable_region_start = .;
        *(.movable.region.1)
        __fm_movable_region_end = .;
        __fm_movable_region_size = ABSOLUTE(__fm_movable_region_end - __fm_movable_region_start);

  . = ALIGN(4);
        __bt_movable_region_start = .;
        *(.movable.region.2)
        __bt_movable_region_end = .;
        __bt_movable_region_size = ABSOLUTE(__bt_movable_region_end - __bt_movable_region_start);

  . = ALIGN(4);
        __aac_movable_region_start = .;
        *(.movable.region.3)
        __aac_movable_region_end = .;
        __aac_movable_region_size = ABSOLUTE(__aac_movable_region_end - __aac_movable_region_start);
        . = ALIGN(4);
        __aec_movable_region_start = .;
        *(.movable.region.4)
        __aec_movable_region_end = .;
        __aec_movable_region_size = ABSOLUTE(__aec_movable_region_end - __aec_movable_region_start);

  . = ALIGN(4);
        __mic_eff_movable_region_start = .;
        *(.movable.region.5)
        __mic_eff_movable_region_end = .;
        __mic_eff_movable_region_size = ABSOLUTE(__mic_eff_movable_region_end - __mic_eff_movable_region_start);

        . = ALIGN(4);
        __power_driver_movable_region_start = .;
        *(.movable.region.6)
        __power_driver_movable_region_end = .;
        __power_driver_movable_region_size = ABSOLUTE(__power_driver_movable_region_end - __power_driver_movable_region_start);


        *(.opcore_table_maskrom)
        *(.bfilt_table_maskroom)
        *(.bfilt_code)
        *(.bfilt_const)


  . = ALIGN(4);
  __VERSION_BEGIN = .;
        KEEP(*(.sys.version))
        __VERSION_END = .;

        *(.noop_version)
  . = ALIGN(4);



  *(.crypto_ecdh_code)
     *(.crypto_ecdh_const)

     *(.crypto_bigint_code)
     *(.crypto_bigint_const)

     *(.crypto_code)
     *(.crypto_const)

     *(.ECDH_sample_code)
     *(.ECDH_sample_const)

     *(.uECC_code)
     *(.uECC_const)

     *(.hmac_code)
     *(.hmac_const)

     *(.hash_sample_code)
     *(.hash_sample_const)

     *(.aes_cmac_sample_code)
  *(.aes_cmac_sample_const)

  . = ALIGN(4);
        tws_sync_call_begin = .;
        KEEP(*(.tws_sync_call))
        tws_sync_call_end = .;

  . = ALIGN(4);
        tws_func_stub_begin = .;
        KEEP(*(.tws_func_stub))
        tws_func_stub_end = .;


        *(.ble_pkt_v3_ram_code)


  *(.le_bb_ram_code)


  *(.le_ll_ram_code)


  *(.le_afh_ram_code)

        . = ALIGN(4);
        tws_tone_cb_begin = .;
        KEEP(*(.tws_tone_callback))
        tws_tone_cb_end = .;

        . = ALIGN(4);
  _record_handle_begin = .;
  PROVIDE(record_handle_begin = .);
  KEEP(*(.debug_record_handle_ops))
  _record_handle_end = .;
  PROVIDE(record_handle_end = .);

  . = ALIGN(32);
   } > code0

}





SECTIONS
{
    .data : ALIGN(4)
    {
        update_data_start = .;

        update_data_end = .;
    } > ram0

    .bss (NOLOAD) :ALIGN(4)
    {
        update_bss_start = .;

        *(.update_bss)
        update_bss_end = .;
    } > ram0

    .text : ALIGN(4)
    {
  update_code_start = .;

  *(.bt_updata_ram_code)
  *(.update_const)
  *(.update_code)

  update_code_end = .;

  . = ALIGN(4);
    } > code0


    UPDATE_CODE_TOTAL_SIZE = update_code_end - update_code_start;
}
SECTIONS
{
    .data : ALIGN(4)
    {
        btstack_data_start = .;
        *(.bt_stack_data)
        *(.ble_db_data)
        *(.ble_sm_data)
        *(.ble_att_data)
        *(.ble_gatt_data)
        *(.fmna_stack_data)
        *(.fmna_plaform_data)
        *(.fmna_crypto_data)


        BTSTACK_LE_HOST_MESH_DATA_START = .;
  . = (. +3) & ~ 3;
        _net_buf_pool_list = .;
        *(._net_buf_pool.static.*)

        *(.ble_mesh_data)
        *(.ble_mesh_tinycrypt_data)
        BTSTACK_LE_HOST_MESH_DATA_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_DATA_START);

        btstack_data_end = .;

    } > ram0

    .bss (NOLOAD) :ALIGN(4)
    {
        btstack_bss_start = .;
        *(.bt_stack_bss)
        *(.ble_db_bss)
        *(.ble_sm_bss)
        *(.ble_att_bss)
        *(.ble_gatt_bss)
        *(.btstack_pool)
        *(.fmna_stack_bss)
        *(.fmna_plaform_bss)
        *(.fmna_crypto_bss)


        BTSTACK_LE_HOST_MESH_BSS_START = .;
        *(.ble_mesh_bss)
        *(.ble_mesh_tinycrypt_bss)
        BTSTACK_LE_HOST_MESH_BSS_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_BSS_START);

        btstack_bss_end = .;
    } > ram0

    .text : ALIGN(4)
    {
        btstack_code_start = .;

        . = ALIGN(4);
        bt_stack_sdp_table_const_begin = .;
        KEEP(*(.bt_stack_sdp_table_const))
            bt_stack_sdp_table_const_end = .;

        a2dp_source_media_codec_begin = .;
        KEEP(*(.a2dp_source_media_codec))
            a2dp_source_media_codec_end = .;
        a2dp_sink_media_probe_begin = .;
        KEEP(*(.a2dp_sink_media_probe))
            a2dp_sink_media_probe_end = .;

        a2dp_sink_media_codec_begin = .;
        KEEP(*(.a2dp_sink_media_codec))
            a2dp_sink_media_codec_end = .;

        a2dp_event_handler_begin = .;
        KEEP(*(.a2dp_event_handler))
            a2dp_event_handler_end = .;

        sdp_record_item_begin = .;
        KEEP(*(.sdp_record_item))
            sdp_record_item_end = .;

        bt_sleep_begin = .;
        KEEP(*(.bt_sleep))
            bt_sleep_end = .;

  *(.bt_stack_const)
  *(.bt_stack_code)
        *(.ble_db_const)
        *(.ble_db_code)
        *(.ble_sm_const)
        *(.ble_sm_code)
        *(.ble_att_const)
        *(.ble_att_code)
        *(.ble_gatt_const)
        *(.ble_gatt_code)
        *(.fmna_stack_const)
        *(.fmna_stack_code)
        *(.fmna_plaform_const)
        *(.fmna_plaform_code)
        *(.fmna_crypto_const)
        *(.fmna_crypto_code)


        BTSTACK_LE_HOST_MESH_CODE_START = .;
        *(.ble_mesh_code)
        *(.ble_mesh_tinycrypt_code)

        *(.ble_mesh_const)
        *(.ble_mesh_tinycrypt_const)
        BTSTACK_LE_HOST_MESH_CODE_SIZE = ABSOLUTE(. - BTSTACK_LE_HOST_MESH_CODE_START);

        btstack_code_end = .;
  . = ALIGN(4);
    } > code0
}

BTSTACK_LE_HOST_MESH_RAM_TOTAL = BTSTACK_LE_HOST_MESH_DATA_SIZE + BTSTACK_LE_HOST_MESH_BSS_SIZE;
BTSTACK_LE_HOST_MESH_FLASH_TOTAL = BTSTACK_LE_HOST_MESH_CODE_SIZE;

BTSTACK_CODE_SIZE = (btstack_code_end - btstack_code_start) + (btstack_data_end - btstack_data_start);

SECTIONS
{
    .data ALIGN(4):SUBALIGN(4)
    {
        driver_data_start = .;

        CLOCK_DATA_START = .;
        *(.clock_data)
        CLOCK_DATA_SIZE = ABSOLUTE(. - CLOCK_DATA_START);

        *(.debug_data)

        *(.uart_data)

        *(.power_driver.data)

        driver_data_end = .;
        . = ALIGN(32);
    } > ram0

    .data_code ALIGN(4):SUBALIGN(4)
    {

        *(.power_driver.text.cache.L1)


    } > ram0

    .bss ALIGN(4):SUBALIGN(4)
    {
        driver_bss_start = .;

        CLOCK_BSS_START = .;
        *(.clock_bss)
        CLOCK_BSS_SIZE = ABSOLUTE(. - CLOCK_BSS_START);

        *(.debug_bss)

        *(.power_driver.data.bss)

        *(.uart_bss)

        *(.sd_var)

        . = ALIGN(4);
        driver_bss_end = .;
    } > ram0

    .text ALIGN(4):SUBALIGN(4)
    {
        driver_code_start = .;

        *(.fm_code)

        CLOCK_CODE_START = .;
        *(.clock_code)
        *(.clock_const)
        CLOCK_CODE_SIZE = ABSOLUTE(. - CLOCK_CODE_START);

        *(.debug_code)
        *(.debug_const)


        _TZSPI_CODE_START = . ;
        *(.tzflash_text_cache)
        . = ALIGN(4);
        _TZSPI_CODE_END = . ;
        . = ALIGN(4);

        . = ALIGN(4);
        _SFC_TRIM_CODE_START = . ;
        *(.sfc_trim_code)
        . = ALIGN(4);
        _SFC_TRIM_CODE_END = . ;

        . = ALIGN(4);
        tzspi_target_begin = .;
        PROVIDE(tzspi_target_begin = .);
        KEEP(*(.tzspi_target))
        tzspi_target_end = .;
        PROVIDE(tzspi_target_end = .);

        . = ALIGN(4);
        *(.hsafe.code*)

        *(.power_driver.text)
        *(.power_driver.text.const)

        . = ALIGN(4);
        lp_target_begin = .;
        PROVIDE(lp_target_begin = .);
        KEEP(*(.lp_target))
        lp_target_end = .;
        PROVIDE(lp_target_end = .);

        . = ALIGN(4);
        lp_request_begin = .;
        PROVIDE(lp_request_begin = .);
        KEEP(*(.lp_request))
        lp_request_end = .;
        PROVIDE(lp_request_end = .);

        . = ALIGN(4);
        pdrv_text_cache_l2_begin = .;
        PROVIDE(pdrv_text_cache_l2_begin = .);

        deepsleep_target_begin = .;
        PROVIDE(deepsleep_target_begin = .);
        KEEP(*(.deepsleep_target))
        deepsleep_target_end = .;
        PROVIDE(deepsleep_target_end = .);

        *(.power_driver.text.cache.fetch)

        pdrv_text_cache_l2_end = .;
        PROVIDE(pdrv_text_cache_l2_end = .);

        . = ALIGN(4);
        sleep_target_begin = .;
        PROVIDE(sleep_target_begin = .);
        KEEP(*(.sleep_target))
        sleep_target_end = .;
        PROVIDE(sleep_target_end = .);

        . = ALIGN(4);
        p2m_msg_handler_begin = .;
        PROVIDE(p2m_msg_handler_begin = .);
        KEEP(*(.p2m_msg_handler))
        PROVIDE(p2m_msg_handler_end = .);
        p2m_msg_handler_end = .;

        . = ALIGN(4);
        phw_begin = .;
        PROVIDE(phw_begin = .);
        KEEP(*(.phw_operation))
        PROVIDE(phw_end = .);
        phw_end = .;

        . = ALIGN(4);
        __usb_class_start = .;
        PROVIDE(__usb_class_start = .);
        KEEP(*(.usb.class))
        PROVIDE(__usb_class_end = .);
        __usb_class_end = .;

        . = ALIGN(4);
        __usb_host_class_start = .;
        PROVIDE(__usb_host_class_start = .);
        KEEP(*(.usb.host.class))
        PROVIDE(__usb_host_class_end = .);
        __usb_host_class_end = .;

     . = ALIGN(4);
        *(.uart_code)
        *(.uart_const)

        driver_code_end = .;
        . = ALIGN(4);
    } > code0


    DRIVER_RAM_TOTAL = (driver_data_end - driver_data_start) + (driver_bss_end - driver_bss_start);
    DRIVER_CODE_TOTAL = (driver_code_end - driver_code_start);
}
SECTIONS {
    .data ALIGN(32): SUBALIGN(4)
    {
        media_lib_data_begin = .;
        . = ALIGN(4);


 . = ALIGN(4);
 audio_sync_data_begin = .;
        *(.audio_sync_data)
 audio_sync_data_end = .;
 . = ALIGN(4);
    *(.pSOUND360TD_cal_data)

    *(.jlsp_kws_yesno_data)
    *(.jlsp_kws_common_data)
    *(.jlsp_kws_phone_call_data)
    *(.jlsp_kws_india_english_music_data)
    *(.jlsp_kws_india_english_phone_call_data)
    *(.jlsp_far_keyword_data)
    *(.jlsp_far_front_data)

 *(.lhdc.data)
 *(.lhdcv4_dec.data)
 *(.lhdc_v5.data)
 *(.lhdcv5_dec.data)
    *(.ldac.data)
    *(.ldac_enc.data)
    *(.ldac_dec.data)

    *(.msbc_data)
    *(.cvsd_data)
    *(.sbc_data)
    *(.sbc_dec.data)
    *(.bt_aac_dec.data)
 *(.bt_aac_dec_data)
    *(.btaac_rom_dec.data)
    *(.aac.data)
    *(.aac_data)
 *(.sbc_eng_data)
 *(.bt_audioplc_data)
 *(.lc3_dec.data)
 *(.lc3_enc.data)



 *(.jla_codec_c_data)
 *(.jl_codec_c_data)
 *(.jla_lw_codec_data)
 *(.jla_lw.data)
 *(.jla_ll_codec.data)
 *(.jla_ll.data)

 *(.jla_v2_dec_data)
 *(.jla_v2_enc_data)
 *(.jla_v2_codec_c_data)
 *(.jla_v2_codec_ari_c_data)
    *(.jla_v2_plc_c_data)


 *(.mp3_dec.data)
 *(.mp3.data)
    *(.mp3tsy_dec.data)
 *(.mp3_data)
 *(.mp3_dec_data)
    *(.mp3tsy_dec_data)
    *(.mp3tsy_data)
 *(.wma_dec.data)
 *(.wma.data)
 *(.wma_data)
 *(.wma_dec_data)
    *(.wav_dec.data)
    *(.wav.data)
    *(.wav_dec_data)
 *(.wav_data)
 *(.flac_dec.data)
 *(.flac.data)
 *(.flac_data)
 *(.flac_dec_data)
    *(.mty.data)
 *(.f2a_dec.data)
 *(.f2a.data)
 *(.opus_enc.data)
 *(.opus.data)
 *(.ogg_opus_dec.data)
 *(.ogg.data)
 *(.ogg_vorbis_dec.data)
    *(.aptx_dec.data)
    *(.wtg_dec.data)
    *(.g729.data)
    *(.wtgv2_dec.data)
    *(.wtgv2_data)
    *(.wtgv2dec_data)
    *(.wts.data)
    *(.dts_dec.data)
    *(.dts.data)
 *(.f2a_dec.data)
 *(.f2a.data)
 *(.m4a_dec.data)
 *(.m4a.data)
 *(.m4a_dec_data)
 *(.m4a_data)
 *(.alac.data)
 *(.amr_dec.data)
 *(.alac_data)
 *(.amr_dec_data)
 *(.amr.data)
 *(.alac_data)
 *(.ape_dec.data)
 *(.ape.data)
 *(.ape_dec_data)
 *(.ape_data)
 *(.llns_dns.data)

 *(.audio_track_data)
 *(.audio_eq_data)
    *(.audio_drc_data)
    *(.audio_vbass_data)
    *(.audio_surround_data)
 *(.audio_pitch_data)
 *(.audio_pitchspeed_data)
    *(.pitchshifter_data)
 *(.audio_noisegate_data)
 *(.howlings_phf_data)
    *(.audio_reverb_data)
    *(.audio_echo_data)

 *(.anc_data)
 *(.anc_core_data)
 *(.anc_user_data)
 *(.anc_box_data)
 *(.anc_btspp_data)
 *(.anc_debug_data)
 media_lib_data_end = .;
        media_lib_data_size = media_lib_data_end - media_lib_data_begin ;
        . = ALIGN(4);
    } > ram0

    .bss(NOLOAD): SUBALIGN(4)
    {
        media_lib_bss_begin = .;
        . = ALIGN(4);


 . = ALIGN(4);
 audio_sync_bss_begin = .;
    *(.audio_sync_bss)
 audio_sync_bss_end = .;

 . = ALIGN(4);
    *(.jlsp_kws_yesno_bss)
    *(.jlsp_kws_common_bss)
    *(.jlsp_kws_music_bss)
    *(.jlsp_kws_phone_call_bss)
    *(.jlsp_kws_india_english_music_bss)
    *(.jlsp_kws_india_english_phone_call_bss)
    *(.jlsp_far_keyword_bss)
    *(.jlsp_far_front_bss)

 *(.lhdc.data.bss)
 *(.lhdcv4dec_data.bss)
 *(.lhdc_v5.data.bss)
 *(.lhdcv5_dec.data.bss)
    *(.ldac_dec.data.bss)
    *(.ldac.data.bss)
    *(.ldac_enc.data.bss)

    *(.cvsd_bss)
 *(.bt_aac_dec_bss)
    *(.bt_aac_dec.data.bss)
    *(.btaac_ron_dec.data.bss)
    *(.aac.data.bss)
 *(.sbc_eng_bss)
 *(.sbc_bss)
 *(.sbc_dec.data.bss)
 *(.bt_audioplc_bss)
 *(.lc3_dec.data.bss)
 *(.lc3_enc.data.bss)



 *(.jla_codec_c_bss)
 *(.jl_codec_c_bss)
 *(.jla_lw_codec_bss)
 *(.jla_lw.bss)
 *(.jla_ll.bss)

 *(.jla_v2_dec_bss)
 *(.jla_v2_enc_bss)
 *(.jla_v2_codec_c_bss)
 *(.jla_v2_codec_ari_c_bss)
    *(.jla_v2_plc_c_bss)


 *(.mp3_dec.data.bss)
 *(.mp3.data.bss)
 *(.mp3tsy.data.bss)
 *(.mty.data.bss)
 *(.flac_dec.data.bss)
 *(.flac.data.bss)
 *(.wma_dec.data.bss)
 *(.wma.data.bss)
 *(.wav.data.bss)
 *(.wav_dec.data.bss)
  *(.f2a_dec.data.bss)
  *(.f2a.data.bss)
  *(.opus_enc.data.bss)
  *(.opus.data.bss)
 *(.ogg_opus_dec.bss)
  *(.ogg.data.bss)
 *(.ogg_vorbis_dec.bss)
    *(.aptx_dec.data.bss)
    *(.wtg_dec.data.bss)
    *(.g729.data.bss)
    *(.wtgv2_dec.data.bss)
    *(.wts.data.bss)
    *(.dts_dec.data.bss)
    *(.dts.data.bss)
 *(.ape_dec.data.bss)
 *(.ape.data.bss)
 *(.amr_dec.data.bss)
 *(.amr.data.bss)
 *(.m4a_dec.data.bss)
 *(.m4a.data.bss)
 *(.alac.data.bss)
 *(.llns_dns.bss)

 *(.audio_track_bss)

 *(.anc_bss)
 *(.anc_core_bss)
 *(.anc_user_bss)
 *(.anc_box_bss)
 *(.anc_btspp_bss)
 *(.anc_debug_bss)

    *(.jlsp_model_bss)
    *(.jlsp_ahs_bss)
 media_lib_bss_end = .;
        media_lib_bss_size = media_lib_bss_end - media_lib_bss_begin ;
        . = ALIGN(4);
    } > ram0

    .text ALIGN(32): SUBALIGN(4)
    {
        media_lib_bss_begin = .;
        . = ALIGN(4);


    . = ALIGN(4);
    media_text_start = .;
    audio_sync_code_begin = .;
    *(.audio_sync_code)
    audio_sync_code_end = .;



    *(.jlsp_kws_common_code)
    *(.jlsp_kws_common_const)



    *(.jlsp_kws_yesno_code)
    *(.jlsp_kws_yesno_const)
    *(.kws_common_data_multi_57k)
    *(.jlsp_kws_phone_call_code)
    *(.jlsp_kws_phone_call_const)



    *(.jlsp_kws_india_english_music_code)
    *(.jlsp_kws_india_english_music_const)
    *(.jlsp_kws_india_english_phone_call_code)
    *(.jlsp_kws_india_english_phone_call_const)
    *(.msbc_enc)
    *(.msbc_code)
    *(.msbc_const)
    *(.msbc_codec_code)
    *(.msbc_codec_const)
    *(.msbc_codec.cache.L2.const)
    *(.msbc_codec.cache.L2.code)



    *(.cvsd_codec)
    *(.cvsd_code)
    *(.cvsd_const)


    aac_dec_code_begin = .;
    *(.bt_aac_dec_code)
    *(.bt_aac_dec_sparse_code)
    aac_dec_code_end = .;
    aac_dec_code_size = aac_dec_code_end - aac_dec_code_begin ;

    . = ALIGN(4);
    bt_aac_dec_const_begin = .;
    *(.bt_aac_dec_const)
    *(.bt_aac_dec_sparse_const)
    bt_aac_dec_const_end = .;
    bt_aac_dec_const_size = bt_aac_dec_const_end - bt_aac_dec_const_begin ;

    . = ALIGN(4);
    *(.aac_mem)
    *(.aac_ctrl_mem)


    . = ALIGN(4);
    *(.bt_audioplc_code)
    *(.bt_audioplc_sparse_code)
    *(.bt_audioplc_const)
    *(.lf_audioplc_code)
    *(.lf_audioplc_sparse_code)
    *(.lf_audioplc_const)
    *(.lfaudio_plc.text.L2.run)

    . = ALIGN(4);
    *(.pcm_code)
    *(.pcm_const)


    *(.lhdc.text.const)
    *(.lhdc.text)
    *(.lhdc_dec.text.cache.L2.run)
    *(.lhdcv4_dec.text)
    *(.lhdcv4_dec.const)
 *(.lhdcv4_dec.text.cache.L2.run)
    . = ALIGN(4);



    *(.lhdc_v5.text.const)
    *(.lhdc_v5.text)
    *(.lhdc_v5_dec.text.cache.L2.run)

    *(.lhdcv5_dec.text)
    *(.lhdcv5_dec.const)
 *(.lhdcv5_dec.text.cache.L2.run)



    *(.ldac_dec.text)
    *(.ldac_dec.text.const)
    *(.ldac.text)
    *(.ldac.text.const)

    *(.ldac_enc.text)
    *(.ldac_enc.text.const)

    *(.sbc_code)
    *(.sbc_const)
 *(.sbc_dec.text.cache.L2.const)
 *(.sbc_dec.text.cache.L2.run)

    *(.sbc_eng_code)
    *(.sbc_eng_const)
    *(.bt_aac_dec.text)
    *(.bt_aac_dec.text.const)
    *(.btaac_rom_dec.text)
    *(.aac.text.const)
    *(.aac.text)
    *(.aac_code)
    *(.aac_const)
    *(.bt_aac_dec_core_sparse_code)
    *(.bt_aac_dec_eng_code)
    *(.bt_aac_dec_core_code)
    *(.bt_aac_dec_eng_const)
    *(.aac_encode_code)
    *(.plc_code)
    *(.plc_const)

    *(.wtg_dec.text)
    *(.g729.text)
    *(.g729.text.const)
    *(.g729_code)
    *(.g729_const)
    *(.wtgv2_code)
    *(.wtgv2_const)
    *(.wtgv2dec_code)
    *(.wtgv2dec_const)
    *(.wtgv2dec_str)
    *(.wtg_decv2_sparse_code)
    *(.wtgv2_dec.text)
    *(.wts.text)
    *(.wts.text.const)
    *(.f2a_dec.text)
    *(.f2a.text)
    *(.f2a.text.const)

    *(.mp3_dec.text)
    *(.mp3.text)
    *(.mp3.text.const)
    *(.mp3tsy_dec.text)
    *(.mp3_code)
    *(.mp3_const)
    *(.mp3_decstream_const)
    *(.mp3_decstream_code)
    *(.mp3_decstream_sparse_code)
    *(.mp3_decstream_sparse_const)
    *(.mp3_dec_sparse_code)
    *(.mp3_dec_sparse_const)
    *(.mp3_dec_code)
    *(.mp3_dec_const)
    *(.mp3tsy_dec_code)
    *(.mty_code)
    *(.mp3tsy_dec_sparse_code)
    *(.mp3tsy_dec_const)
    *(.mty.text)
    *(.mty.text.const)
    *(.f2a_dec.text)
    *(.f2a.text)
    *(.f2a.text.const)

    *(.opus_enc.text)
    *(.opus_enc.text.const)
    *(.opus.text)
    *(.opus.text.const)
    *(.ogg_opus_dec.text)
    *(.ogg.text)
    *(.ogg.text.const)
    *(.ogg_vorbis_dec.text)
    *(.jlvodecode.text)
 *(.jlvodecode.text.const)
 *(.jlvodecode.text.cache.L2.code)
    *(.jlvoencode.text)
    *(.jlvoencode.text.const)
    *(.jlvoencode.text.cache.L2.code)

    *(.ape_dec.text)
    *(.ape_dec.text.const)
    *(.ape.text)
    *(.ape.text.const)
    *(.ape_dec_sparse_code)
    *(.ape_dec_sparse_const)
    *(.ape_dec_code)
    *(.ape_dec_const)
    *(.ape_const)
    *(.ape_code)

    *(.alac_const)
    *(.alac_code)
    *(.alac_dec_code)
    *(.wma_dec.text)
    *(.wma.text)
    *(.wma.text.const)
    *(.wma_code)
    *(.wma_const)
    *(.wma_dec_code)
    *(.wma_dec_const)
    *(.wma_dec_sparse_code)
    *(.wma_dec_sparse_const)
    *(.wma_decstream_const)
    *(.wma_decstream_code)
    *(.wma_decstream_sparse_code)
    *(.wma_decstream_sparse_const)

    *(.wav_dec.text)
    *(.wav.text)
    *(.wav.text.const)
    *(.wav_dec_sparse_code)
    *(.wav_dec_sparse_const)

    *(.wav_dec_code)
    *(.wav_dec_const)
    *(.wav_const)
    *(.wav_code)

    *(.wtg_dec_code )
    *(.wtg_dec_const)
    *(.wtg_dec_sparse_code)

    *(.sine_code)
    *(.sine_const)


    *(.aptx_dec.text)
    *(.aptx_dec.text.const)
    *(.amr_dec.text)
    *(.amr_dec.text.const)
    *(.amr.text)
    *(.amr.text.const)
    *(.amr_code)
    *(.amr_const)
    *(.amr_dec_sparse_code)
    *(.amr_dec_sparse_const)
    *(.amr_dec_const)
    *(.amr_dec_code)
 *(.amr_encode_code)
 *(.amr_encode_const)
    *(.audio_decoder_code)
    *(.audio_decoder_const)
    *(.audio_track_const)
    *(.audio_track_code)

    *(.dts_dec.text)
    *(.dts_dec.text.const)
    *(.dts.text)
    *(.dts.text.const)
    *(.dts_dec_ff_const)
    *(.dts_dec_sparse_code)
    *(.dts_dec_sparse_const)
    *(.dts_dec_const)
    *(.dts_code)
    *(.dts_dec_code)
    *(.flac_dec.text)
    *(.flac_dec.text.const)
    *(.flac.text)
    *(.flac.text.const)
    *(.flac_code)
    *(.flac_dec_code)
    *(.flac_dec_const)
    *(.flac_dec_sparse_code)
    *(.m4a_dec.text)
    *(.m4a_dec.text.const)
    *(.m4a_dec.bt_aac.text.const)
    *(.m4a.text)
    *(.m4a.text.const)
    *(.m4a_dec_code)
    *(.m4a_dec_ff_const)
    *(.m4a_dec_const)
    *(.m4a_const)
    *(.m4a_code)
    *(.m4a_dec_sparse_code)
    *(.m4a_dec_sparse_const)
    *(.alac.text)
    *(.alac.text.const)

    *(.mp3_encode_code)
    *(.mp3_enc_code)
    *(.mp3_enc_const)
    *(.mp3_enc_sparse_code)
    *(.mp3_enc_sparse_const)
    . = ALIGN(4);
    *(.mp2_encode_code)
    *(.mp2_encode_const)
    *(.mp2_encode_sparse_code)
    *(.mp2_encode_sparse_const)
    . = ALIGN(4);
    *(.adpcm_encode_code)
    *(.adpcm_encode_const)
    *(.adpcm_encode_sparse_code)
    *(.adpcm_encode_sparse_const)
    . = ALIGN(4);
    . = ALIGN(4);

    *(.lc3_dec.text.const)
    *(.lc3_dec.text)
    *(.lc3_enc.text.const)
    *(.lc3_enc.text)
    *(.lc3_codec_c_const)
    *(.lc3_codec_c_code)
    *(.lc3_codec_c_sparse_code)
    *(.lc3_codec_d_code)
    *(.lc3_codec_e_code)
 *(.lc3_plc_c_const)
 *(.lc3_plc_c_code)
    . = ALIGN(4);


    *(.jla_dec.text.const)
    *(.jla_dec.text)
    *(.jla_enc.text.const)
    *(.jla_enc.text)
    *(.jla_codec_c_const)
    *(.jla_codec_c_code)
    *(.jla_codec_c_sparse_code)
    *(.jla_codec_d_code)
    *(.jla_codec_e_code)
    . = ALIGN(4);


 *(.jl_codec_c_const)
 *(.jl_codec_c_code)
 *(.jl_codec_ari_c_const)
 *(.jl_codec_ari_c_code)
 *(.jl_codec_c_sparse_code)
 *(.jl_codec_d_code)
 *(.jl_codec_e_code)
 *(.jl_codec_const)
 *(.jl_codec_t8k_code)
 *(.jl_codec_t16k_code)
 *(.jl_codec_t24k_code)
 *(.jl_codec_t32k_code)
 *(.jl_codec_t441k_code)

 *(.jla_lw_codec_const)
 *(.jla_lw_codec_code)
 *(.jla_lw.const)
 *(.jla_lw.code)

 *(.jla_ll.const)
 *(.jla_ll.code)
 *(.jla_ll_codec.text)
 *(.jla_ll_codec.text.const)
 *(.jla_ll_codec.text.cache.L2.decode)
 *(.jla_ll_codec.text.cache.L2.const)
 *(.jla_ll_codec.text.cache.L2.run)


 *(.jla_v2_enc_const)
 *(.jla_v2_enc_code)
 *(.jla_v2_dec_const)
 *(.jla_v2_dec_code)
 *(.jla_v2_codec_c_const)
 *(.jla_v2_codec_c_code)
 *(.jla_v2_codec_ari_c_const)
 *(.jla_v2_codec_ari_c_code)
 *(.jla_v2_codec_c_sparse_code)
 *(.jla_v2_codec_e_code)
 *(.jla_v2_decoder_const)
 *(.jla_v2_decoder_code)
 *(.jla_v2_codec_d_code)
    *(.jla_v2_plc_c_const)
    *(.jla_v2_plc_c_code)

    *(.speex_code)
    *(.speex_encoder_code)
    *(.opus_code)
    *(.opus_encoder_code)

    *(.audio_codec_code)



    *(.llns_dns_barktab.const)
    *(.llns_dns.const)
    *(.llns_dns.code)
    *(.conv_params)
    *(.seq_params)
    *(.seq2_params)







    *(.media_device_code)
    *(.media_device_const)
    *(.audio_encoder_code)
    *(.audio_encoder_const)
    *(.mixer_code)
    *(.mixer_const)
    *(.dec_server_code)
    *(.dec_server_const)
    *(.rec_server_code)
    *(.rec_server_const)
    *(.auto_mute_code)
    *(.auto_mute_const)
    *(.wireless_sync_code)
    *(.wireless_sync_const)

    anc_code_begin = .;
    *(.anc_user_const)
    *(.anc_user_code)
    *(.anc_const)
    *(.anc_code)
    *(.anc_core_const)
    *(.anc_core_code)
    *(.anc_box_const)
    *(.anc_box_code)
    *(.anc_btspp_const)
    *(.anc_btspp_code)
    *(.anc_debug_const)
    *(.anc_debug_code)
    anc_code_end = .;
    anc_code_size = anc_code_end - anc_code_begin;


    *(.bt_compressor_sparse_const)
    *(.bt_compressor_sparse_code)
    *(.compressor_sparse_code)
    *(.compressor_sparse_const)
    *(.drc_sparse_code)
    *(.drc_sparse_const)

    *(.bt_limiter_sparse_const)
    *(.bt_limiter_sparse_code)
    *(.limiter_sparse_code)
    *(.limiter_sparse_const)

    *(.bt_crossOver_sparse_const)
    *(.bt_crossOver_sparse_code)
    *(.crossOver_sparse_code)
    *(.crossOver_sparse_const)
    *(.reverb_cal_sparse_code)


    *(.reverb_cal_code)
    *(.reverb_cal_const)
    *(.platereverb_code)
    *(.platereverb_const)
    *(.audio_reverb_code)
    *(.audio_reverb_const)
    *(.reverb0_code)
    *(.reverb0_const)



    *(.audio_echo_code)
    *(.audio_echo_const)
    *(.echo_cal_code)
    *(.echo_cal_const)



    *(.audio_eq_code)
    *(.audio_eq_const)


    *(.audio_drc_code)
    *(.audio_drc_const)
    *(.drc_const)
    *(.drc_code)
    *(.sw_drc_code)
    *(.sw_drc_const)



    *(.howlings_phf_code)
    *(.howlings_phf_const)

    *(.notchhowling_code)
    *(.notchhowling_const)
    *(.notchhowling_sparse_code)
    *(.notchhowling_sparse_const)

    *(.howlings_phf_sparse_code)


    *(.audio_noisegate_code)
    *(.audio_noisegate_const)

    *(.noisegate_code)
    *(.noisegate_const)
    *(.noisegate_sparse_code)
    *(.noisegate_sparse_const)



    *(.audio_gain_code)
    *(.audio_gain_const)



    *(.dynamic_eq_code)
    *(.dynamic_eq_const)
    *(.dynamic_eq_detect_code)
    *(.dynamic_eq_detect_const)
    *(.dynamic_eq_sparse_code)
    *(.dynamic_eq_sparse_const)
    *(.dynamic_eq_detect_sparse_code)
    *(.dynamic_eq_detect_sparse_const)




    *(.audio_mic_effect_const)
    *(.audio_mic_effect_code)


    *(.audio_mic_stream_const)
    *(.audio_mic_stream_code)


    *(.audio_effect_adj_const)
    *(.audio_effect_adj_code)



    *(.audio_vbass_code)
    *(.audio_vbass_const)
    *(.vbss_code)
    *(.vbss_const)
    *(.vbss_sparse_code)
    *(.vbss_sparse_const)


    *(.pitchshifter_code)
    *(.pitchshifter_const)
    *(.audio_pitch_code)
    *(.audio_pitch_const)
    *(.audio_pitchspeed_code)
    *(.audio_pitchspeed_const)
    *(.pitchshifter_sparse_code)


    *(.audio_surround_code)
    *(.audio_surround_const)
    *(.sur_cal_common_code)
    *(.sur_TYPE0_cal_code)
    *(.sur_TYPE1_cal_code)
    *(.sur_TYPE0_cal_const)
    *(.sur_TYPE1_cal_const)

    *(.sur_LRDRIFT2_cal_code)
    *(.sur_LRDRIFT2_cal_const)
    *(.sur_ROTATE_cal_code)
    *(.sur_ROTATE_cal_const)
    *(.sur_LRDRIFT_cal_code)
    *(.sur_LRDRIFT_cal_const)
    *(.sur_cal_sparse_code)

 *(.limiter.text)
    *(.limiter.text.const)
 *(.limiter.text.cache.L2.code)
 *(.limiter.text.cache.L2.const)


 *(.multiband_limiter.text)
 *(.multiband_limiter.text.const)


    *(.multiband_crossover.text)
 *(.multiband_crossover.text.const)


    *(.multiband_drc.text)
 *(.multiband_drc.text.const)


 *(.virtual_surround_pro.text)
 *(.virtual_surround_pro.text.const)
 *(.sas.text.cache.L2.code)
 *(.sas.text.cache.L2.const)
    *(.sas.text)
    *(.sas.text.code)


    *(.iir_filter.text.cache.L2.code)
    *(.iir_filter.text.cache.L2.const)
    *(.iir_filter.text)
    *(.iir_filter.text.const)
 *(.sof_eq.text)
 *(.sof_eq.text.const)



 *(.Phaser.text.cache.L2.code)






 *(.flanger.text.cache.L2.code)





 *(.chorus_adv.text.cache.L2.code)





 *(.pingpong_echo.text.cache.L2.code)





 *(.distortion.text.cache.L2.code)
 *(.distortion.text.cache.L2.const)





 *(.freq_compressor.text.cache.L2.code)
 *(.freq_compressor.text.cache.L2.const)



 *(.gain_mix.text.cache.L2.code)
 *(.gain_mix.text.cache.L2.const)



    *(.jlsp_model_data)
    *(.jlsp_model_const)
    *(.jlsp_model_code)
    *(.jlsp_ahs_data)
    *(.jlsp_ahs_const)
    *(.jlsp_ahs_code)

    . = ALIGN(4);
    media_code_begin = .;
    *(.media.*.text)
    . = ALIGN(4);

    *(.app_audio_code)
    *(.app_audio_const)

    *(.compressor_code)
    *(.compressor_const)
    *(.bt_compressor_const)
    *(.bt_compressor_code)

    *(.crossOver_code)
    *(.crossOver_const)
    *(.bt_crossOver_const)
    *(.bt_crossOver_code)

    *(.limiter_code)
    *(.limiter_const)
    *(.bt_limiter_const)
    *(.bt_limiter_code)
    *(.drc_const)
    *(.drc_code)

    *(.audio_gain_code)
    *(.audio_gain_const)

    *(.vbss_code)
    *(.vbss_const)
    *(.vbss_sparse_code)
    *(.vbss_sparse_const)

    *(.specshow_code)
    *(.specshow_const)
    *(.specshow_sparse_code)
    *(.specshow_sparse_const)
    *(.spectrum_fft_code)
    *(.spectrum_fft_const)
    *(.spectrum_eq_code)
    *(.spectrum_eq_const)
    *(.audio_vocal_remove_code)


    . = ALIGN(4);
    *(.sur_cal_const)
    *(.sur_cal_code)
    . = ALIGN(4);
    *(.lib_pitchshift_code)
    *(.lib_pitchshift_const)
    *(.resample_fastcal_sparse_code)
    *(.resample_fastcal_code)
    *(.resample_fastcal_const)


    . = ALIGN(4);
    _audio_decoder_begin = .;
    PROVIDE(audio_decoder_begin = .);
KEEP(*(.audio_decoder))
    _audio_decoder_end = .;
    PROVIDE(audio_decoder_end = .);

    _audio_encoder_begin = .;
    PROVIDE(audio_encoder_begin = .);
KEEP(*(.audio_encoder))
    _audio_encoder_end = .;
    PROVIDE(audio_encoder_end = .);

    _audio_package_begin = .;
    PROVIDE(audio_package_begin = .);
KEEP(*(.audio_package))
    _audio_package_end = .;
    PROVIDE(audio_package_end = .);

    _audio_dev_begin = .;
    PROVIDE(audio_dev_begin = .);
KEEP(*(.audio_device))
    _audio_dev_end = .;
    PROVIDE(audio_dev_end = .);

    _audio_hwaccel_begin = .;
    PROVIDE(audio_hwaccel_begin = .);
KEEP(*(.audio_hwaccel))
    _audio_hwaccel_end = .;
    PROVIDE(audio_hwaccel_end = .);

    media_code_end = .;
    . = ALIGN(4);
    media_code_size = media_code_end - media_code_begin;

    . = ALIGN(4);
    media_text_end = .;
 media_lib_bss_end = .;
        media_lib_bss_size = media_lib_bss_end - media_lib_bss_begin ;
        . = ALIGN(4);
    } > code0
}
SECTIONS
{
    .data ALIGN(32):SUBALIGN(4)
    {
        audio_cvp_data_begin = .;
     . = ALIGN(4);
        *(.jlsp_aec_data)
        *(.jlsp_nlp_data)
        *(.jlsp_dns_data)
        *(.jlsp_enc_data)
        *(.jlsp_prep_data)
        *(.jlsp_wn_data)
        *(.jlsp_tri_data)
        *(.jlsp_agc_data)
        *(.jlsp_dms_hybrid_data)
        *(.jlsp_dms_awn_data)
        *(.sms_data)
        *(.smsvf_data)
        *(.sms_stereo_data)
        *(.dms_data)
        *(.data._*)
        *(.aec_data)
        *(.res_data)
        *(.ns_data)
        *(.jlsp_data)
        *(.nlp_data)
        *(.der_data)
        *(.qmf_data)
        *(.fft_data)
        audio_cvp_data_end = .;
        audio_cvp_data_size = audio_cvp_data_end - audio_cvp_data_begin ;
     . = ALIGN(4);
    } > ram0

    .bss (NOLOAD):SUBALIGN(4)
    {
     audio_cvp_bss_begin = .;
        . = ALIGN(4);
        *(.sms_bss)
        *(.smsvf_bss)
        *(.sms_stereo_bss)
        *(.aec_bss)
        *(.nlp_bss)
        *(.res_bss)
        *(.ns_bss)
        *(.der_bss)
        . = ALIGN(4);
        *(.jlsp_bss)
        *(.jlsp_aec_bss)
        *(.jlsp_nlp_bss)
        *(.jlsp_dns_bss)
        *(.jlsp_enc_bss)
        *(.jlsp_prep_bss)
        *(.jlsp_wn_bss)
        *(.jlsp_tri_bss)
        *(.jlsp_agc_bss)
        *(.jlsp_dms_hybrid_bss)
        *(.jlsp_dms_awn_bss)
     audio_cvp_bss_end = .;
     audio_cvp_bss_size = audio_cvp_bss_end - audio_cvp_bss_begin ;
    } > ram0

    .text ALIGN(32):SUBALIGN(4)
    {
        . = ALIGN(4);
        cvp_code_begin = . ;
        *(.dns_16k_data)
        *(.dns_8k_data)
        . = ALIGN(4);
  *(.jlsp_const)
  *(.jlsp_code)
        *(.jlsp_dns_code)
        *(.jlsp_dns_const)
        *(.dns_param_data_wind)
        *(.dns_common_data_wind)

  *(.ns_sparse_code )
  *(.aec_sparse_code)
  *(.nlp_sparse_code)
  *(.der_sparse_code)
  *(.qmf_sparse_code)
        *(.sms_sparse_code)
        *(.smsvf_sparse_code)
        *(.sms_stereo_sparse_code)
        *(.dms_sparse_code)
        *(.opcore_maskrom)

        . = ALIGN(4);
        *(.text._*)


        *(.jlsp_aec_code)
  *(.jlsp_aec_const)


        *(.nlp_code)
        *(.nlp_const)
  *(.qmf_code)
  *(.qmf_const)
        *(.jlsp_nlp_code)
  *(.jlsp_nlp_const)


  *(.ns_code)
  *(.ns_const)


  . = ALIGN(4);
  *(.aec_mem)
        *(.aec_mux)
  *(.aec_code)
  *(.aec_const)
  *(.res_code)
  *(.res_const)
        *(.bark_const)
  *(.fft_code)
  *(.fft_const)
        *(.der_code)
        *(.der_const)


     . = ALIGN(4);
        *(.dns_common_data)
        *(.dns_param_data_single)
        *(.dns_param_data_dual)
     . = ALIGN(4);


        *(.agc_code)
        *(.agc_const)
        *(.jlsp_agc_code)
        *(.jlsp_agc_const)


        *(.dms_code)
        *(.dms_const)
        *(.jlsp_enc_code)
        *(.jlsp_enc_const)
        *(.jlsp_dms_hybrid_code)
        *(.jlsp_dms_hybrid_const)
  *(.jlsp_dms_awn_code)
        *(.jlsp_dms_awn_const)


        *(.sms_const)
        *(.smsvf_const)
        *(.sms_code)
        *(.smsvf_code)
        *(.sms_stereo_const)
        *(.sms_stereo_code)



        *(.jlsp_prep_code)
        *(.jlsp_prep_const)


        *(.jlsp_wn_code)
        *(.jlsp_wn_const)


        *(.jlsp_tri_code)
        *(.jlsp_tri_const)

  . = ALIGN(4);
  *(.conv_params)
  *(.seq_params)

  . = ALIGN(4);
  cvp_code_end = . ;
  cvp_code_size = cvp_code_end - cvp_code_begin ;

    } > code0

}
SECTIONS
{
    .data : ALIGN(4)
    {
        utils_data_start = .;
        *(.utils_data)
        utils_data_end = .;
  . = ALIGN(4);

    } > ram0

    .bss (NOLOAD) :ALIGN(4)
    {
        utils_bss_start = .;
        *(.utils_bss)
        utils_bss_end = .;
  . = ALIGN(4);

    } > ram0

    .text : ALIGN(4)
    {
        utils_text_start = .;
        *(.utils_text)

  . = ALIGN(4);
  vfs_ops_begin = .;
  KEEP(*(.vfs_operations))
  vfs_ops_end = .;

  . = ALIGN(4);
     _resfile_ops_begin = .;
  PROVIDE(resfile_ops_begin = .);
     KEEP(*(.resfile_ops))
     _resfile_ops_end = .;
     PROVIDE(resfile_ops_end = .);

        utils_text_end = .;
  . = ALIGN(4);
    } > code0

 .data_code ALIGN(4):
 {
  . = ALIGN(4);
    } > ram0
}
SECTIONS
{
    .data : ALIGN(4)
    {
  . = ALIGN(4);
        system_data_start = .;

  _video_subdev_begin = .;
  PROVIDE(video_subdev_begin = .);
  KEEP(*(.video_subdev.0))
  KEEP(*(.video_subdev.1))
  KEEP(*(.video_subdev.2))
  KEEP(*(.video_subdev.3))
  KEEP(*(.video_subdev.4))
  KEEP(*(.video_subdev.5))
  _video_subdev_end = .;
  PROVIDE(video_subdev_end = .);

  _audio_subdev_begin = .;
  PROVIDE(audio_subdev_begin = .);
  KEEP(*(.audio_subdev.0))
  KEEP(*(.audio_subdev.1))
  KEEP(*(.audio_subdev.2))
  KEEP(*(.audio_subdev.3))
  _audio_subdev_end = .;
  PROVIDE(audio_subdev_end = .);

  _iic_device_begin = .;
  PROVIDE(iic_device_begin = .);
  KEEP(*(.iic))
  _iic_device_end = .;
  PROVIDE(iic_device_end = .);

        _avin_spi_device_begin = .;
  PROVIDE(avin_spi_device_begin = .);
  KEEP(*(.sw_spi))
  _avin_spi_device_end = .;
  PROVIDE(avin_spi_device_end = .);

  _video_dev_begin = .;
  PROVIDE(video_dev_begin = .);
  KEEP(*(.video_device))
  _video_dev_end = .;
  PROVIDE(video_dev_end = .);

  _key_driver_ops_begin = .;
  PROVIDE(key_driver_ops_begin = .);
  KEEP(*(.key_driver_ops))
  _key_driver_ops_end = .;
  PROVIDE(key_driver_ops_end = .);

  _touch_driver_begin = .;
  PROVIDE(touch_driver_begin = .);
  KEEP(*(.touch_driver))
  _touch_driver_end = .;
  PROVIDE(touch_driver_end = .);

  _static_hi_timer_begin = .;
  PROVIDE(static_hi_timer_begin = .);
  KEEP(*(.hi_timer))
  _static_hi_timer_end = .;
  PROVIDE(static_hi_timer_end = .);

  _sys_cpu_timer_begin = .;
  PROVIDE(sys_cpu_timer_begin = .);
  KEEP(*(.sys_cpu_timer))
  _sys_cpu_timer_end = .;
  PROVIDE(sys_cpu_timer_end = .);

     _sys_config_begin = .;
     PROVIDE(sys_config_begin = .);
     KEEP(*(.sys_cfg))
     _sys_config_end = .;
     PROVIDE(sys_config_end = .);

     _sys_fat_begin = .;
     PROVIDE(sys_fat_begin = .);
     KEEP(*(.fs_fat))
     _sys_fat_end = .;
     PROVIDE(sys_fat_end = .);

  _app_begin = .;
  PROVIDE(app_begin = .);
  KEEP(*(.app))
  _app_end = .;
  PROVIDE(app_end = .);

     *(.crypto_ecdh_data)
     *(.crypto_data)

     *(.mem_data)
        *(.os_port_data)

  *(.os_str)
        *(.os_data)

     *(.uECC_data)
     *(.ECDH_sample_data)

 . = ALIGN(4);
         __movable_slot_start = .;
         *(movable.slot.*);
         __movable_slot_end = .;

 . = ALIGN(4);
        system_data_end = .;

    } > ram0

    .bss (NOLOAD) :ALIGN(4)
    {
        system_bss_start = .;
        . = ALIGN(4);
        *(.os_bss)
        *(.mem_heap)
  *(.memp_memory_x)
        *(.mem_bss)
        *(.os_port_bss)

        *(.uECC_bss)
        *(.ECDH_sample_bss)
 . = ALIGN(4);

        system_bss_end = .;

    } > ram0

    .text : ALIGN(4)
    {
  . = ALIGN(4);
        system_text_start = .;

   _device_node_begin = .;
     PROVIDE(device_node_begin = .);
     KEEP(*(.device))
     _device_node_end = .;
     PROVIDE(device_node_end = .);

  config_target_begin = .;
     PROVIDE(config_target_begin = .);
     KEEP(*(.config_target))
  config_target_end = .;
     PROVIDE(config_target_end = .);

     system_code_begin = .;
     KEEP(*(.system.*.text))
     system_code_end = .;
  . = ALIGN(4);
  system_code_size = system_code_end - system_code_begin;

     _lib_version_begin = .;
     PROVIDE(lib_version_begin = .);
     KEEP(*(.lib_version))
     _lib_version_end = .;
     PROVIDE(lib_version_end = .);

  _initcall_begin = .;
  PROVIDE(initcall_begin = .);
     KEEP(*(.initcall))
  _initcall_end = .;
  PROVIDE(initcall_end = .);

  _early_initcall_begin = .;
  PROVIDE(early_initcall_begin = .);
  KEEP(*(.early.initcall))
  _early_initcall_end = .;
  PROVIDE(early_initcall_end = .);

  _late_initcall_begin = .;
  PROVIDE(late_initcall_begin = .);
  KEEP(*(.late.initcall))
  _late_initcall_end = .;
  PROVIDE(late_initcall_end = .);

  _platform_initcall_begin = .;
  PROVIDE(platform_initcall_begin = .);
  KEEP(*(.platform.initcall))
  _platform_initcall_end = .;
  PROVIDE(platform_initcall_end = .);

  _module_initcall_begin = .;
  PROVIDE(module_initcall_begin = .);
  KEEP(*(.module.initcall))
  _module_initcall_end = .;
  PROVIDE(module_initcall_end = .);

  platform_uninitcall_begin = .;
  KEEP(*(.platform.uninitcall))
  platform_uninitcall_end = .;

  _sys_event_handler_begin = .;
  PROVIDE(sys_event_handler_begin = .);
  KEEP(*(.sys_event.4.handler))
  KEEP(*(.sys_event.3.handler))
  KEEP(*(.sys_event.2.handler))
  KEEP(*(.sys_event.1.handler))
  KEEP(*(.sys_event.0.handler))
  _sys_event_handler_end = .;
  PROVIDE(sys_event_handler_end = .);

  _syscfg_arg_begin = .;
  PROVIDE(syscfg_arg_begin = .);
  KEEP(*(.syscfg.arg))
  _syscfg_arg_end = .;
  PROVIDE(syscfg_arg_end = .);

  _syscfg_handler_begin = .;
  PROVIDE(syscfg_handler_begin = .);
  KEEP(*(.syscfg.handler))
  _syscfg_handler_end = .;
  PROVIDE(syscfg_handler_end = .);

  _syscfg_ops_begin = .;
  PROVIDE(syscfg_ops_begin = .);
  KEEP(*(.syscfg.2.ops))
  KEEP(*(.syscfg.1.ops))
  KEEP(*(.syscfg.0.ops))
  _syscfg_ops_end = .;
  PROVIDE(syscfg_ops_end = .);

  _server_info_begin = .;
  PROVIDE(server_info_begin = .);
  KEEP(*(.server_info))
  _server_info_end = .;
  PROVIDE(server_info_end = .);

  _bus_device_begin = .;
  PROVIDE(bus_device_begin = .);
  KEEP(*(.bus_device))
  _bus_device_end = .;
  PROVIDE(bus_device_end = .);

     _sys_power_hal_ops_begin = .;
     PROVIDE(sys_power_hal_ops_begin = .);
     KEEP(*(.sys_power_hal_ops))
     _sys_power_hal_ops_end = .;
     PROVIDE(sys_power_hal_ops_end = .);

     crypto_begin = .;
     *(.crypto_ecdh_code)
     *(.crypto_ecdh_const)

     *(.crypto_bigint_code)
     *(.crypto_bigint_const)

     *(.crypto_code)
     *(.crypto_const)

     *(.ECDH_sample_code)
     *(.ECDH_sample_const)

     *(.uECC_code)
     *(.uECC_const)

     *(.hmac_code)
     *(.hmac_const)

     *(.hash_sample_code)
     *(.hash_sample_const)

     *(.aes_cmac_sample_code)
     *(.aes_cmac_sample_const)
     crypto_end = .;
     crypto_size = . - crypto_begin;

        *(.mem_code)
        *(.mem_const)

  *(.os_code)
        *(.os_port_code)
        *(.os_port_const)

        *(.os_const)

        *(.math_fast_funtion_code)

        __movable_function_start = .;
        *(movable.text.*);
        *(movable.stub.*);
        *(movable.region.*);

        __movable_function_end = .;
        __movable_function_size = __movable_function_end - __movable_function_start;

     . = ALIGN(4);
        system_text_end = .;


        system_code_total_size = system_text_end - system_text_start;
    } > code0

 .data_code ALIGN(32):
 {
  . = ALIGN(4);

  . = ALIGN(4);
    } > ram0
}


text_begin = ADDR(.text);
text_size = SIZEOF(.text);
text_end = text_begin + text_size;
ASSERT((text_size % 4) == 0,"!!! text_size Not Align 4 Bytes !!!");

_sdk_text_addr = text_begin;
_sdk_text_size = text_size;
_sdk_text_addr_end = _sdk_text_addr + _sdk_text_size;

bss_begin = ADDR(.bss);
bss_size = SIZEOF(.bss);
bss_end = bss_begin + bss_size;
ASSERT((bss_size % 4) == 0,"!!! bss_size Not Align 4 Bytes !!!");

data_addr = ADDR(.data);
data_begin = text_begin + text_size;
data_size = SIZEOF(.data);
ASSERT((data_size % 4) == 0,"!!! data_size Not Align 4 Bytes !!!");





data_code_addr = ADDR(.data_code);
data_code_begin = data_begin + data_size;
data_code_size = SIZEOF(.data_code);
ASSERT((data_code_size % 4) == 0,"!!! data_code_size Not Align 4 Bytes !!!");

data_code_z_addr = ADDR(.data_code_z);



data_code_z_begin = data_code_begin + data_code_size;

data_code_z_size = SIZEOF(.data_code_z);
ASSERT((data_code_z_size % 4) == 0,"!!! data_code_size Not Align 4 Bytes !!!");

bank_code_load_addr = data_code_z_begin;
common_code_run_addr = data_code_z_addr;



aec_addr = ADDR(.overlay_aec);
aec_begin = data_code_begin + data_code_size;
aec_size = SIZEOF(.overlay_aec);

overlay_code_begin = aec_addr;
__report_overlay_begin = aec_addr;

aac_addr = ADDR(.overlay_aac);
aac_begin = aec_begin + aec_size;
aac_size = SIZEOF(.overlay_aac);
icache0_ram_data_code_addr = ADDR(.icache0_ram_data_code);



icache0_ram_data_code_begin = aac_begin + aac_size;


icache0_ram_data_code_size = SIZEOF(.icache0_ram_data_code);
ASSERT((icache0_ram_data_code_size % 4) == 0,"!!! icache0_ram_data_code_size Not Align 4 Bytes !!!");
ASSERT(_HEAP_BEGIN > bss_begin,"_HEAP_BEGIN < bss_begin");
ASSERT(_HEAP_BEGIN > data_addr,"_HEAP_BEGIN < data_addr");
ASSERT(_HEAP_BEGIN > data_code_addr,"_HEAP_BEGIN < data_code_addr");

ASSERT(_HEAP_BEGIN > __report_overlay_begin,"_HEAP_BEGIN < __report_overlay_begin");

PROVIDE(HEAP_BEGIN = _HEAP_BEGIN);
PROVIDE(HEAP_END = _HEAP_END);
_MALLOC_SIZE = _HEAP_END - _HEAP_BEGIN;
PROVIDE(MALLOC_SIZE = _HEAP_END - _HEAP_BEGIN);

ASSERT(MALLOC_SIZE >= 0x8000, "heap space too small !")




report_text_beign = ADDR(.text);
report_text_size = SIZEOF(.text);
report_text_end = report_text_beign + report_text_size;

report_mmu_tlb_begin = ADDR(.mmu_tlb);
report_mmu_tlb_size = SIZEOF(.mmu_tlb);
report_mmu_tlb_end = report_mmu_tlb_begin + report_mmu_tlb_size;

report_boot_info_begin = ADDR(.boot_info);
report_boot_info_size = SIZEOF(.boot_info);
report_boot_info_end = report_boot_info_begin + report_boot_info_size;

report_irq_stack_begin = ADDR(.irq_stack);
report_irq_stack_size = SIZEOF(.irq_stack);
report_irq_stack_end = report_irq_stack_begin + report_irq_stack_size;

report_data_begin = ADDR(.data);
report_data_size = SIZEOF(.data);
report_data_end = report_data_begin + report_data_size;

report_bss_begin = ADDR(.bss);
report_bss_size = SIZEOF(.bss);
report_bss_end = report_bss_begin + report_bss_size;

report_data_code_begin = ADDR(.data_code);
report_data_code_size = SIZEOF(.data_code);
report_data_code_end = report_data_code_begin + report_data_code_size;

report_overlay_begin = __report_overlay_begin;
report_overlay_size = __report_overlay_end - __report_overlay_begin;
report_overlay_end = __report_overlay_end;

report_heap_beign = _HEAP_BEGIN;
report_heap_size = _HEAP_END - _HEAP_BEGIN;
report_heap_end = _HEAP_END;

BR67_PHY_RAM_SIZE = PHY_RAM_SIZE;
BR67_SDK_RAM_SIZE = report_mmu_tlb_size + report_boot_info_size + report_irq_stack_size + report_data_size + report_bss_size + report_overlay_size + report_data_code_size + report_heap_size;
