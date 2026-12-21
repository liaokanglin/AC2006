#ifndef _LE_AUDIO_PLC_TEST_H_
#define _LE_AUDIO_PLC_TEST_H_

#include "le_audio_stream.h"
#include "typedef.h"
#include "generic/list.h"

#define PACKET_LOSS_PERIODIC_MODE			0  //周期性丢包模式
#define PACKET_LOSS_RANDOM_MODE				1  //随机性丢包模式

#define PACKET_LOSS_RATE_1_PERCENT    1
#define PACKET_LOSS_RATE_6_PERCENT    6
#define PACKET_LOSS_RATE_12_PERCENT   12
#define PACKET_LOSS_RATE_18_PERCENT   18
#define PACKET_LOSS_RATE_24_PERCENT   24


struct le_audio_plc_test_hdl {
    void *priv;
    u8 plc_test_mode;
    u8 packet_loss_rate; 	//丢包百分比
    u16 packet_loss_count;	//丢包统计
    u16 frame_num; 			//帧数统计
    u32 packet_loss_total;	//总丢包统计
    u32 frame_num_total; 	//总帧数统计
    u16 packet_loss_interval; 	//固定丢包的间隔，每多少包丢帧
    u16 packet_loss_num;      	//固定丢包的间隔，每次连续丢多少帧
};
struct le_audio_plc_test_param {
    u8 plc_test_mode; 			//0：固定间隔丢包， 1：根据丢包率随机丢包
    u8 packet_loss_rate; 		//随机丢包设置丢包率
    u16 packet_loss_interval; 	//固定丢包的间隔，每多少包丢帧
    u16 packet_loss_num;      	//固定丢包的间隔，每次连续丢多少帧
};



struct le_audio_plc_test_hdl *le_audio_plc_test_open(struct le_audio_plc_test_param *param);

int le_audio_plc_test_packet_loss_rate_change(void *priv, u8 loss_rate);
int le_audio_plc_test_run(void *priv, void *data, int len);

void le_audio_plc_test_close(void *priv);

#endif
