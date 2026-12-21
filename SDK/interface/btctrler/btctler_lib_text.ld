
		. = ALIGN(4);
        tws_sync_call_begin = .;
        KEEP(*(.tws_sync_call))
        tws_sync_call_end = .;

		. = ALIGN(4);
        tws_func_stub_begin = .;
        KEEP(*(.tws_func_stub))
        tws_func_stub_end = .;

#if !defined(LE_PKT_V3_CODE_AT_RAM)
        *(.ble_pkt_v3_ram_code)
#endif
#if !defined(LE_BB_IRQ_CODE_AT_RAM)
		*(.le_bb_ram_code)
#endif
#if !defined(LE_LL_IRQ_CODE_AT_RAM)
		*(.le_ll_ram_code)
#endif
#if !defined(LE_AFH_CODE_AT_RAM)
		*(.le_afh_ram_code)
#endif

