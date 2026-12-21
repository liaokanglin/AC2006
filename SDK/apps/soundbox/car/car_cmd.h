#ifndef CAR_CMD_H
#define CAR_CMD_H

/*
 * 分发结果只用于本地验收和故障统计，不是串口协议中的命令号。
 * MATCHED 包括旧工程明确要求不回包的分支。TX 故障由 UART 层单独统计，
 * 不因发送失败再执行一遍有副作用的命令。
 */
enum car_cmd_result {
    CAR_CMD_MATCHED,
    CAR_CMD_BAD_ARGUMENT,
    CAR_CMD_WRONG_MODE,
    CAR_CMD_PENDING,     /* 已识别旧命令，依赖的业务还没有移植 */
    CAR_CMD_UNKNOWN      /* AC695 的有效分发代码里也没有此命令 */
};

/* 参数只在当前帧回调中有效。调用前已检查帧长和校验，这里检查命令自己的参数。 */
enum car_cmd_result car_cmd_dispatch(unsigned char cmd, const unsigned char *data,
                                     unsigned short len);

#endif /* CAR_CMD_H */
