#ifndef HDMI_CEC_API_H
#define HDMI_CEC_API_H

#include "typedef.h"

void hdmi_cec_init(u8 cec_port, u8 cec_det_en);
int hdmi_cec_send_volume(u32 vol);
void hdmi_cec_close(void);

u32 hdmi_ddc_get_cec_physical_address(void);
void hdmi_detect_timer_add();
void hdmi_detect_timer_del();
u8 hdmi_cec_get_state(void);
void  sys_power_on_cec(void);
u8 get_cec_init_flag(void);
void  sys_power_off_cec(void);
void hdmi_open_cec(void);
extern const struct device_operations hdmi_dev_ops;
#endif
