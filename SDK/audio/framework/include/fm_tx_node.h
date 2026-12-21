#ifndef __FM_TX_NODE__H
#define __FM_TX_NODE__H





u8 audio_fm_tx_is_working(void);

//fm 驱动拿数接口
void fm_tx_tx_handler(s16 *buf, u32 len);
#endif
