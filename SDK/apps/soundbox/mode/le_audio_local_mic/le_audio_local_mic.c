#include "big.h"
#include "system/includes.h"
#include "app_le_broadcast.h"
#include "app_config.h"
#include "app_main.h"
#include "le_audio_common.h"
#include "soundbox.h"
#include "le_broadcast.h"
#include "app_le_auracast.h"
#include "le_connected.h"
#include "app_le_connected.h"


#include "le_audio_local_mic.h"
#include "le_audio_mix_mic_recorder.h"


#if LE_AUDIO_LOCAL_MIC_EN


void alone_local_mic_close(void)
{
    u32 rets;//, reti;
    __asm__ volatile("%0 = rets":"=r"(rets));
    if (is_local_le_audio_music_runing()) {
        ASSERT(0, "err(%s), 音乐正在跑广播，不适用该函数, 请调用函数：local_mic_tx_le_audio_close! addr: %x\n", __func__, rets);
    }

    //如果是bis 广播
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN))
    for (u8 i = 0; i < BIG_MAX_NUMS; i++) {
        broadcast_alone_local_mic_close(app_get_bis_hdl(i));
    }
#elif (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SINK_EN | LE_AUDIO_AURACAST_SOURCE_EN))
    auracast_alone_local_mic_close();

#elif (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
    for (u8 i = 0; i < CIG_MAX_NUMS; i++) {
        connected_alone_local_mic_close(app_get_cig_hdl(i));
    }
#endif
}


void alone_local_mic_open(void)
{
    u32 rets;//, reti;
    __asm__ volatile("%0 = rets":"=r"(rets));
    if (is_local_le_audio_music_runing()) {
        ASSERT(0, "err(%s), 音乐正在跑广播，不适用该函数, 请调用函数：local_mix_mic_le_audio_open! addr: %x\n", __func__, rets);
    }

    //如果是bis广播
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN))
    for (u8 i = 0; i < BIG_MAX_NUMS; i++) {
        broadcast_alone_local_mic_open(app_get_bis_hdl(i));
    }
#elif (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SINK_EN | LE_AUDIO_AURACAST_SOURCE_EN))
    auracast_alone_local_mic_open();

#elif (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
    for (u8 i = 0; i < CIG_MAX_NUMS; i++) {
        connected_alone_local_mic_open(app_get_cig_hdl(i));
    }
#endif
}


/*
1、如果打开了广播，
	1）音乐播放情况下：直接打开mic混合广播
	2）音乐没播歌情况下：
2、如果没开广播：
	1）音乐播放情况下：
	2）音乐没播歌情况下：
*/
void le_audio_local_mic_switch()
{
#if LEA_BIG_FIX_ROLE == LEA_ROLE_AS_RX
    return;
#endif
    y_printf(">> App Msg LE Audio Mix Mic On Off!\n");
    int local_le_audio_mic_status = get_local_le_audio_status();
    if (get_local_mic_le_audio_en()) {	//close
        y_printf(">> ** close tx mic!");
        set_local_mic_le_audio_en(0);
        //广播mic要关闭
        if (is_local_mix_mic_le_audio_runing()) {
#if (LEA_BIG_FIX_ROLE == 0)
            //如果不固定角色
            if (local_le_audio_mic_status == LOCAL_MIX_MIC_OPEN_MUSIC_CLOSE) {
                //切换广播角色 为接收端
                if (get_le_audio_curr_role() == LE_AUDIO_ROLE_AS_TRANSMITTER) {
                    update_le_audio_deal_scene(LE_AUDIO_MUSIC_START);
                    //进入接收端
                    le_audio_scene_deal(LE_AUDIO_MUSIC_STOP);
                }
            } else if (local_le_audio_mic_status == LOCAL_MIX_MIC_OPEN_MUSIC_OPEN) {
                local_mic_tx_le_audio_close();
            }
#else 	//固定为发送端
            /* le_audio_scene_deal(LE_AUDIO_MUSIC_STOP); */
            if (local_le_audio_mic_status == LOCAL_MIX_MIC_OPEN_MUSIC_CLOSE) {
                alone_local_mic_close();
            } else if (local_le_audio_mic_status == LOCAL_MIX_MIC_OPEN_MUSIC_OPEN) {
                local_mic_tx_le_audio_close();
            }
#endif
        }
    } else {		//open
        y_printf(">> ** open tx mic!");
        set_local_mic_le_audio_en(1);
        //广播mic要打开
        if (!get_le_audio_curr_role()) {
            printf(">> will open LE_Audio!\n");
            //如果没有开广播，那就打开广播
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN))
            app_auracast_switch();
#elif ((TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_BIS_TX_EN | LE_AUDIO_JL_BIS_RX_EN)))
            app_broadcast_switch();
#elif (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_JL_CIS_CENTRAL_EN | LE_AUDIO_JL_CIS_PERIPHERAL_EN))
            app_connected_switch();
#endif
        } else if (get_le_audio_curr_role() == LE_AUDIO_ROLE_AS_RECEIVER) {
            //此时是接收端
            printf("Broadcast Rx->Tx open mic - %d\n", __LINE__);
            le_audio_scene_deal(LE_AUDIO_MUSIC_START);      //广播不固定接收端发送端时，进入搜台前要切成发送端

        } else {
            //此时是发送端
            if (is_local_le_audio_music_runing()) {
                printf("Boradst Tx, music runing will open mic\n");
                local_mix_mic_le_audio_open(NULL);
            } else {
                printf("Boradst Tx, music closed will open mic\n");
                alone_local_mic_open();
            }
        }
    }
}


















#endif

