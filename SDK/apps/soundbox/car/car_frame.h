#ifndef CAR_FRAME_H
#define CAR_FRAME_H

/*
 * 海奇主控与蓝牙模块之间的串口帧。字段偏移从 0 开始，双字节字段低位在前。
 *
 * 偏移       字节数   含义
 * 0, 1          2    固定同步字 AC 69
 * 2, 3          2    整帧长度，包含头、载荷和校验和
 * 4             1    帧 ID，模块发送时固定为 0，接收时只参与校验
 * 5             1    命令号
 * 6, 7          2    载荷长度 N
 * 8 ... 7+N     N    载荷，可为空，内部出现 AC 69 也不转义
 * 8+N, 9+N      2    前面所有字节累加后的低 16 位
 *
 * AC695 的 gx_uart.c 允许整帧达到 1536 字节。这里的容量按整帧计算，
 * 不再经过旧的 1024 字节临时数组，避免截断 HiCar 的长报文。
 */
#define CAR_FRAME_MAX_SIZE     1536u
#define CAR_FRAME_OVERHEAD     10u
#define CAR_FRAME_MAX_PAYLOAD  (CAR_FRAME_MAX_SIZE - CAR_FRAME_OVERHEAD)

/*
 * 每个接收方向独享一个解析器。建议作为静态变量，首次使用前全部清零。
 * 在 UART 任务中串行调用，禁止在中断和任务中同时操作同一个解析器。
 * 计数器仅供调试器观察，不向主控发送诊断数据。
 */
struct car_frame_parser {
    unsigned char buffer[CAR_FRAME_MAX_SIZE]; /* 已收到但还没有处理完的连续字节 */
    unsigned short used;                     /* buffer 中的有效字节数 */
    unsigned int frames_ok;                  /* 已交付给命令层的帧数 */
    unsigned int bad_lengths;                /* 同步字正确，但整帧长度超界的次数 */
    unsigned int bad_checksums;              /* 已收完整帧但累加和不符的次数 */
    unsigned int bad_payload_lengths;        /* 校验正确，但 N 与整帧长度不符的次数 */
    unsigned int resync_bytes;               /* 为寻找新帧头逐字节跳过的总字节数 */
    /* 完整帧校验错时同步通知业务层，只传长度，不传损坏的命令或载荷。
     * 返回非零丢整帧，返回 0 或未设置回调则逐字节重新找帧头。 */
    int (*on_bad_checksum)(unsigned short size, unsigned short payload_len);
};

/*
 * 在 car_frame_feed 内同步回调，payload 指向解析器的接收缓冲。
 * 指针只在本次回调中有效，异步使用前必须复制，回调中也不能重入解析器。
 * payload_len 为 0 时不可解引用 payload。命令层仍需检查各命令参数长度。
 */
typedef void (*car_frame_handler)(unsigned char cmd, const unsigned char *payload,
                                  unsigned short payload_len);

/*
 * 输入本次 UART 实际读到的 len 字节，允许半帧、多帧或大于缓冲区的批次。
 * 每个完整合法帧按线上的先后顺序回调一次，残余字节留到下次继续解析。
 * 无返回值。空指针或空输入不改变解析器状态，坏帧不会交给 on_frame。
 */
void car_frame_feed(struct car_frame_parser *parser, const unsigned char *data,
                    unsigned short len, car_frame_handler on_frame);

/*
 * 将 cmd 和 payload 编成一整帧。capacity 是 out 可写的总字节数。
 * 成功返回待发送的总长度。容量不足、载荷超长或指针无效时返回 0，
 * 不修改 out。只有发送空载荷时才允许 payload 为空指针。
 */
unsigned short car_frame_pack(unsigned char *out, unsigned short capacity,
                              unsigned char cmd, const unsigned char *payload,
                              unsigned short payload_len);

#endif /* CAR_FRAME_H */
