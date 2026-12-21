#ifndef CAR_APP_H
#define CAR_APP_H

/* 在 cfg_file_parse() 完成后，由 app_core 调用一次。成功返回 0，失败返回负数。 */
int car_app_init(void);

/*
 * 仅在 UART 接收任务调用。data 只在调用期间有效，len 为驱动本次实际读到的
 * 字节数。驱动发现 DMA 溢出或读错时，传入 (NULL, 0) 丢弃不完整的前半帧。
 */
void car_app_receive(const unsigned char *data, unsigned short len);

/* 在接收任务内同步组帧并发送。返回 0 表示整帧发完，失败时不自动重发。 */
int car_app_reply(unsigned char cmd, const unsigned char *payload, unsigned short len);

/* F7 修改的 4 字节 PIN 只保存在 RAM 中，F8 查询与 BR67 配对共用这一份。 */
const char *car_app_pin_code(void);

#endif /* CAR_APP_H */
