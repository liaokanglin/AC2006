
#include "le_audio_plc_test.h"
#include <stdlib.h>

//丢包标志
static unsigned char errpacket[2] = {
    0x02, 0x00
};


struct le_audio_plc_test_hdl *le_audio_plc_test_open(struct le_audio_plc_test_param *param)
{
    struct le_audio_plc_test_hdl *hdl = zalloc(sizeof(struct le_audio_plc_test_hdl));
    ASSERT(hdl != NULL);
    hdl->plc_test_mode = param->plc_test_mode;
    hdl->packet_loss_rate = param->packet_loss_rate;
    hdl->packet_loss_interval = param->packet_loss_interval;
    hdl->packet_loss_num = param->packet_loss_num;
    printf(" plc_test_mode :%d ,loss_rate: %d, interval: %d , num:%d\n", hdl->plc_test_mode, hdl->packet_loss_rate, hdl->packet_loss_interval, hdl->packet_loss_num);

    return hdl;
}

int le_audio_plc_test_packet_loss_rate_change(void *priv, u8 loss_rate)
{
    struct le_audio_plc_test_hdl *hdl = (struct le_audio_plc_test_hdl *)priv;
    if (hdl->plc_test_mode == PACKET_LOSS_RANDOM_MODE) {
        printf("packet_loss_rate reset : %d -> %d\n", hdl->packet_loss_rate, loss_rate);

        hdl->packet_loss_rate = loss_rate;
    }

    return 0;
}

int le_audio_plc_test_run(void *priv, void *data, int len)
{
    struct le_audio_plc_test_hdl *hdl = (struct le_audio_plc_test_hdl *)priv;
    hdl->frame_num++;
    hdl->frame_num_total++;
    if (hdl->plc_test_mode == PACKET_LOSS_RANDOM_MODE) {
        int	random_num = rand() % 100; //生成0~99的随机数
        if (random_num < hdl->packet_loss_rate) {
            memset(data, 0, len);
            memcpy(data, errpacket, 2);
            hdl->packet_loss_count ++;
            hdl->packet_loss_total++;
            putchar('+');
            len = 2;
        }
        if (hdl->frame_num >= 100) { //每100帧打印一次当前100帧里面的丢包数量
            r_printf("plc_test count : %d, %d \n", hdl->frame_num, hdl->packet_loss_count);
            hdl->frame_num = 0;
            hdl->packet_loss_count = 0;
        }

    } else {
        if (hdl->frame_num >= hdl->packet_loss_interval + hdl->packet_loss_num) {
            hdl->frame_num = 0;
        }
        if (hdl->frame_num >= hdl->packet_loss_interval) {
            memset(data, 0, len);
            memcpy(data, errpacket, 2);
            hdl->packet_loss_total++;
            putchar('=');
            len = 2;
        }
    }

    if (hdl->frame_num_total % 1000 == 0) { //每1000帧打印一次总计包数及丢包数
        r_printf("plc_test count total: %d, %d\n", hdl->frame_num_total, hdl->packet_loss_total);
    }

    return len;
}


void le_audio_plc_test_close(void *priv)
{
    struct le_audio_plc_test_hdl *hdl = (struct le_audio_plc_test_hdl *)priv;

    free(hdl);

    return;
}

