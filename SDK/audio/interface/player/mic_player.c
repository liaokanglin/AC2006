#include "jlstream.h"
#include "mic_player.h"
#include "app_config.h"
#include "effects/audio_pitchspeed.h"
#include "audio_config_def.h"
#include "scene_switch.h"
#include "btstack/avctp_user.h"
#include "local_tws_config.h"

struct mic_file_player {
    struct jlstream *stream;
};

static struct mic_file_player *g_mic_player = NULL;

static void mic_player_callback(void *private_data, int event)
{
    struct mic_file_player *player = g_mic_player;
    struct jlstream *stream = (struct jlstream *)private_data;

    switch (event) {
    case STREAM_EVENT_START:
#if TCFG_VOCAL_REMOVER_NODE_ENABLE
        music_vocal_remover_update_parm();
#endif

        break;
    }
}

#ifdef CONFIG_WIRELESS_MIC_CASE_ENABLE
static void llns_dns_bypass_reset_latency(void *priv)
{
    (void)priv;

#if (TCFG_LLNS_DNS_NODE_ENABLE)
    int bypass_latency = 3000; //us
    int no_bypass_latency = 30000; //us
    extern bool get_llns_dns_bypass_status(void);
    int node_bypass = get_llns_dns_bypass_status();

    if (node_bypass) {
        g_printf("reset play latency:%d", bypass_latency);
        //llns_dns bypass后重新设置播放同步节点延时
        jlstream_set_node_param(NODE_UUID_PLAY_SYNC, "9B3B4", &bypass_latency, sizeof(bypass_latency));
        jlstream_set_node_param(NODE_UUID_PLAY_SYNC, "9B3B2", &bypass_latency, sizeof(bypass_latency));
    } else {
        g_printf("reset play latency:%d", no_bypass_latency);
        //llns_dns bypass后重新设置播放同步节点延时
        jlstream_set_node_param(NODE_UUID_PLAY_SYNC, "9B3B4", &no_bypass_latency, sizeof(no_bypass_latency));
        jlstream_set_node_param(NODE_UUID_PLAY_SYNC, "9B3B2", &no_bypass_latency, sizeof(no_bypass_latency));
    }
    jlstream_set_node_specify_param(NODE_UUID_LLNS_DNS, "LLNS_DNS1", NODE_IOC_SET_PRIV_FMT, &node_bypass, sizeof(node_bypass));
    y_printf("llns_dns1_bypass:%d", node_bypass);
#endif
}
#endif

int mic_player_open(void)
{
    int err;
    struct mic_file_player *player;

#if TCFG_LOCAL_TWS_ENABLE
    struct stream_enc_fmt fmt = {0};
    local_tws_get_enc_fmt(&fmt);
#endif

#ifdef CONFIG_WIRELESS_MIC_CASE_ENABLE
    u16 uuid = jlstream_event_notify(STREAM_EVENT_GET_PIPELINE_UUID, (int)"mic_effect");
#else
    u16 uuid = jlstream_event_notify(STREAM_EVENT_GET_PIPELINE_UUID, (int)"mic");
#endif
    if (uuid == 0) {
        return -EFAULT;
    }

    player = malloc(sizeof(*player));
    if (!player) {
        return -ENOMEM;
    }

    player->stream = jlstream_pipeline_parse(uuid, NODE_UUID_ADC);

    if (!player->stream) {
        err = -ENOMEM;
        goto __exit0;
    }
#if TCFG_USER_EMITTER_ENABLE
    void *bt_addr = get_cur_connect_emitter_mac_addr();
    if (!bt_addr) {
        printf("========================= err bt_addr null");
    } else {
        jlstream_node_ioctl(player->stream, NODE_UUID_A2DP_TX, NODE_IOC_SET_BTADDR, (int)bt_addr);
    }

#endif

    u16 irq_point = AUDIO_ADC_IRQ_POINTS;
#if (defined(TCFG_ADC_IRQ_INTERVAL) &&  TCFG_ADC_IRQ_INTERVAL) //根据配置设置中断点数
#if (defined(TCFG_AUDIO_ADC_SAMPLE_RATE) &&  TCFG_AUDIO_ADC_SAMPLE_RATE)
    irq_point =  TCFG_AUDIO_ADC_SAMPLE_RATE * TCFG_ADC_IRQ_INTERVAL / 1000000;  //sr * interval(us) / 1000000
#endif
#endif
    //设置 mic 中断点数
    jlstream_node_ioctl(player->stream, NODE_UUID_SOURCE, NODE_IOC_SET_PRIV_FMT, irq_point);


    jlstream_set_callback(player->stream, player->stream, mic_player_callback);
#ifdef CONFIG_WIRELESS_MIC_CASE_ENABLE
    jlstream_set_scene(player->stream, STREAM_SCENE_WIRELESS_MIC);
#if (TCFG_LLNS_DNS_NODE_ENABLE)
    //根据llns_dns是否bypass重设延时
    llns_dns_bypass_reset_latency(player);
#endif
#else
    jlstream_set_scene(player->stream, STREAM_SCENE_MIC);
#endif
#if TCFG_LOCAL_TWS_ENABLE
    err = jlstream_ioctl(player->stream, NODE_IOC_SET_ENC_FMT, (int)&fmt);
    if (err == 0) {
        err = jlstream_start(player->stream);
    }
#else
    err = jlstream_start(player->stream);
#endif
    if (err) {
        goto __exit1;
    }

    g_mic_player = player;

    return 0;

__exit1:
    jlstream_release(player->stream);
__exit0:
    free(player);
    return err;
}

bool mic_player_runing(void)
{
    return g_mic_player != NULL;
}

void mic_player_close()
{
    struct mic_file_player *player = g_mic_player;

    if (!player) {
        return;
    }
    jlstream_stop(player->stream, 50);
    jlstream_release(player->stream);

    free(player);
    g_mic_player = NULL;

    jlstream_event_notify(STREAM_EVENT_CLOSE_PLAYER, (int)"mic");
}



