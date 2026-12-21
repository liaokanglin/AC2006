#ifndef _PC_H_
#define _PC_H_

#include "system/event.h"
#include "music/music_player.h"


struct app_mode *app_enter_pc_mode(int arg);
int pc_app_msg_handler(int *msg);

#if TCFG_VIR_UDISK_ENABLE && TCFG_VIR_UDISK_LED_ENABLE
void virtual_udisk_dongle_led_deal(u8 status);
#endif


#endif
