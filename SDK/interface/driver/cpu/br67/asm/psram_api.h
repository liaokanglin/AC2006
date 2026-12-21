#ifndef __PSRAM_API_H__
#define __PSRAM_API_H__

enum psram_group_port {
    PSRAM_PORT_PORTA = 0,
    PSRAM_PORT_PORTB,
};

enum psram_data_width {
    PSRAM_MODE_1_WIRE = 0,
    PSRAM_MODE_4_WIRE_CMD1_ADR4_DAT4,
    PSRAM_MODE_4_WIRE_CMD4_ADR4_DAT4,
};

struct psram_platform_data {
    u32 power_port;
    u32 psram_clk_mhz; // 48,64,80,96,120
    enum psram_group_port port;
    enum psram_data_width data_width;
};

#define PSRAM_PLATFORM_DATA_BEGIN(data) \
		static const struct psram_platform_data data = {

#define PSRAM_PLATFORM_DATA_END()  \
};


/* ---------------------------------------------------------------------------- */
/**
 * @brief psram硬件初始化函数
 *
 * @param config: psram配置参数
 */
/* ---------------------------------------------------------------------------- */
void psram_init(const struct psram_platform_data *config);

void psram_exit_sleep(void);


enum psram_power_status {
    PSRAM_STATE_POWER_OFF,
    PSRAM_STATE_POWER_ON,
    PSRAM_STATE_POWER_STANDBY,
};
void psram_enter_sleep(enum psram_power_status status);

#endif /* #ifndef __PSRAM_API_H__ */
