
#ifndef _LE_PAWR_RX_H_
#define _LE_PAWR_RX_H_

#include "typedef.h"
#include "pawr.h"

/* 注册应用层回调 */
void pawr_rx_register_app_callback(pawr_rx_app_callback_t cb);
void pawr_rx_scan_start(void);
void pawr_rx_scan_exit(void);
#endif /* _PAWR_RX_H_ */
