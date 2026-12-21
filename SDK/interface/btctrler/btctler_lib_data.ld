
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

#if defined(LE_PKT_V3_CODE_AT_RAM)
		*(.ble_pkt_v3_ram_code)
#endif
#if defined(LE_BB_IRQ_CODE_AT_RAM)
		*(.le_bb_ram_code)
#endif
#if defined(LE_LL_IRQ_CODE_AT_RAM)
		*(.le_ll_ram_code)
#endif
#if defined(LE_AFH_CODE_AT_RAM)
		*(.le_afh_ram_code)
#endif

        btctler_data_end = .;


