#ifndef PA_CONTROLLER_DEMO_H
#define PA_CONTROLLER_DEMO_H

#define    D2AB_CONTROL_IO  0
#define    D2AB_CONTROL_PWM 1


void pa_umute(void);

void pa_mute(void);

void fm_PA_D2AB(void);

void fm_PA_AB2D(void);

void user_PA_scan_enable(void);

void user_PA_scan_disable(void);

#endif
