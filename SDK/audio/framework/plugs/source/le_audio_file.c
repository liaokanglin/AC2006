/*************************************************************************************************/
/*!
*  \file      le_audio_file.c
*
*  \brief
*
*  Copyright (c) 2011-2023 ZhuHai Jieli Technology Co.,Ltd.
*
*/
/*************************************************************************************************/
#include "source_node.h"
#include "le_audio_stream.h"
#include "reference_time.h"
#include "system/timer.h"
#include "app_config.h"
#include "effects/effects_adj.h"
#include "sync/audio_syncts.h"
#include "audio_mixer.h"

struct le_audio_file_handle {
    u8 start;
    u8 step;
    u8 reference;
    u8 timestamp_enable;
    u8 le_audio_disconnect;
    void *file;
    struct stream_node *node;
    int play_latency;
    u16 timer;
    u8 ble_to_local_time;
    u8 ble_to_local_id;
    u8 nplc_mode;
    u32 coding_type;
};

struct le_audio_file_params {
    u8 ble_to_local_time;
} __attribute__((packed));

static void abandon_le_audio_data(void *p)
{
    struct le_audio_file_handle *hdl = (struct le_audio_file_handle *)p;
    while (le_audio_stream_get_frame_num(hdl->file, 1) > 0) {
        struct le_audio_frame *le_audio_frame = le_audio_stream_get_frame(hdl->file);
        if (!le_audio_frame) {
            break;
        }
        le_audio_stream_free_frame(hdl->file, le_audio_frame);
    }
}

static void le_audio_file_start_abandon_data(struct le_audio_file_handle *hdl)
{
    if (hdl->timer == 0) {
        hdl->timer = sys_timer_add(hdl, abandon_le_audio_data, 50);
        puts("start_abandon_le_audio_data\n");
    }
}

static void le_audio_file_stop_abandon_data(struct le_audio_file_handle *hdl)
{
    if (hdl->timer) {
        abandon_le_audio_data(hdl);
        puts("stop_abandon_le_audio_data\n");
        sys_timer_del(hdl->timer);
        hdl->timer = 0;
    }
}

static enum stream_node_state le_audio_get_frame(void *file, struct stream_frame **pframe)
{
    struct le_audio_file_handle *hdl = (struct le_audio_file_handle *)file;
    struct le_audio_frame *le_audio_frame = NULL;
    struct stream_frame *frame;

    /* if (hdl->step == 0) {  */
    /* if (!hdl->timestamp_enable && le_audio_stream_get_frame_num(hdl->file) < 3) { */
    /* *pframe = NULL; */
    /* return NODE_STA_RUN | NODE_STA_SOURCE_NO_DATA; */
    /* } */
    /* hdl->step = 1; */
    /* } */
    le_audio_frame = le_audio_stream_get_frame(hdl->file);
    if (!le_audio_frame) {
        *pframe = NULL;
        return NODE_STA_RUN | NODE_STA_SOURCE_NO_DATA;
    }

    frame = jlstream_get_frame(hdl->node->oport, le_audio_frame->len);
    if (frame == NULL) {
        *pframe = NULL;
        return NODE_STA_RUN;
    }

    memcpy(frame->data, le_audio_frame->data, le_audio_frame->len);
    if (hdl->ble_to_local_time) {
        le_audio_frame->timestamp = le_audio_ble_to_local_time(hdl->ble_to_local_id, le_audio_frame->timestamp);
    }
    /*put_buf(frame->data, 16);*/
    frame->len = le_audio_frame->len;
    frame->timestamp = (le_audio_frame->timestamp & 0xfffffff) * TIMESTAMP_US_DENOMINATOR;
    frame->flags |= FRAME_FLAG_TIMESTAMP_ENABLE | FRAME_FLAG_UPDATE_TIMESTAMP;

    if (hdl->coding_type == AUDIO_CODING_PCM) { //pcm格式补包，需接入plc处理
        u8 *frame_head = (u8 *)frame->data;
        if ((frame_head[0] == pcm_err_frame[0]) && (frame_head[1] == pcm_err_frame[1]) && (frame_head[2] == pcm_err_frame[2]) && (frame_head[3] == pcm_err_frame[3])) {
            memset(frame->data, 0x0, sizeof(pcm_err_frame));
            frame->flags |= FRAME_FLAG_FILL_PACKET;
        }
    }

    le_audio_stream_free_frame(hdl->file, le_audio_frame);
    *pframe = frame;

    //Rx 断连，这里给pause 的标志，关掉对应的mixer_ch,避免mixer卡到其他路
    if (hdl->le_audio_disconnect) {
        return NODE_STA_DEC_PAUSE;
    }


    return NODE_STA_RUN;

}

static void *le_audio_file_init(void *priv, struct stream_node *node)
{
    struct le_audio_file_handle *hdl = (struct le_audio_file_handle *)zalloc(sizeof(struct le_audio_file_handle));

    hdl->node = node;
#if (defined(WIRELESS_MIC_PRODUCT_MODE)&& WIRELESS_MIC_PRODUCT_MODE)
    node->type |= NODE_TYPE_IRQ | NODE_TYPE_FLOW_CTRL;		//无线mic应用 使用irq类型,优化效率,需要要保证所有节点没有拆包输出.
#else
    node->type |= /* NODE_TYPE_IRQ | */ NODE_TYPE_FLOW_CTRL;//关闭irq类型的配置，避免解码器拆包的情况下，激活不及时的问题
#endif


    u16 plug_uuid = get_source_node_plug_uuid(priv);
    struct le_audio_file_params params = {0};
    jlstream_read_node_data_by_cfg_index(plug_uuid, hdl->node->subid, 0, (void *)&params, NULL);
    hdl->ble_to_local_time = params.ble_to_local_time;
    printf("hdl->ble_to_local_time : %d\n", hdl->ble_to_local_time);
    return hdl;
}

static int le_audio_file_set_bt_addr(struct le_audio_file_handle *hdl, void *bt_addr)
{
    hdl->file = (void *)bt_addr;

    return 0;
}
static void le_audio_rx_tick_handler(void *priv, int cmd)
{
    struct le_audio_file_handle *hdl = (struct le_audio_file_handle *)priv;

    switch (cmd) {
    case LE_AUDIO_RX_WAKEUP:
        if (hdl->start) {
            if (!(hdl->node->type & NODE_TYPE_IRQ) &&
                !(hdl->node->state & NODE_STA_SOURCE_NO_DATA)) {
                return;
            }
            jlstream_wakeup_thread(NULL, hdl->node, NULL);
        }
        break;
    case LE_AUDIO_RX_DISCONNECT:
        struct mixer_info info = {0};
        int err = stream_node_ioctl(hdl->node, NODE_UUID_MIXER, NODE_IOC_GET_MIXER_INFO, (int)&info);
        if (err) {
            if (info.active_mixer_ch_num > 1) { //mixer 存在多路连接时，使用快速关闭mix_ch 流程
                hdl->le_audio_disconnect = 1;
            }
        }
        break;
    }
}

static int le_audio_file_get_fmt(struct le_audio_file_handle *hdl, struct stream_fmt *fmt)
{
    struct le_audio_stream_format le_audio_fmt = {0};

    if (hdl->file) {
        int err = le_audio_stream_get_rx_format(hdl->file, &le_audio_fmt);
        if (err) {
            return -EAGAIN;
        }
    }
    fmt->frame_dms = le_audio_fmt.frame_dms;
    fmt->bit_rate = le_audio_fmt.bit_rate;
    fmt->coding_type = le_audio_fmt.coding_type;
    fmt->sample_rate = le_audio_fmt.sample_rate;
    fmt->channel_mode = le_audio_fmt.nch == 2 ? AUDIO_CH_LR : AUDIO_CH_MIX;
    hdl->coding_type = fmt->coding_type ;
    hdl->nplc_mode =  le_audio_fmt.nplc_mode;
    if (hdl->coding_type == AUDIO_CODING_PCM) {
        //PCM格式源端双声道，解码输出配置为单声道时，强制使用MIX模式输出
        if (le_audio_fmt.nch == 2 && AUDIO_CH_NUM(LEA_TX_DEC_OUTPUT_CHANNEL) == 1) {
            fmt->channel_mode = AUDIO_CH_MIX;
        }
    }
    return 0;
}

static int le_audio_file_get_fmt_ex(struct le_audio_file_handle *hdl, struct stream_fmt_ex *fmt)
{
    if (hdl) {
        fmt->nplc_mode = hdl->nplc_mode;
        return 1;
    }

    return 0;
}



static int le_audio_file_start(struct le_audio_file_handle *hdl)
{
    if (hdl->start) {
        return 0;
    }

    le_audio_stream_set_rx_tick_handler(hdl->file, hdl, le_audio_rx_tick_handler);

    hdl->start = 1;
    hdl->le_audio_disconnect = 0;
    int err = stream_node_ioctl(hdl->node, NODE_UUID_BT_AUDIO_SYNC, NODE_IOC_SYNCTS, 0);
    if (err) {
        err = stream_node_ioctl(hdl->node, NODE_UUID_PLAY_SYNC, NODE_IOC_SYNCTS, 0);
        if (err) {
            return 0;
        }
    }
    hdl->timestamp_enable = 1;
    if (!hdl->reference) {
        hdl->reference = audio_reference_clock_select(hdl->file, 2);
    }
    if (hdl->ble_to_local_time) {
        hdl->ble_to_local_id = le_audio_ble_to_local_time_init();
    }


    return 0;
}

static int le_audio_file_stop(struct le_audio_file_handle *hdl)
{
    if (hdl->reference) {
        audio_reference_clock_exit(hdl->reference);
    }
    if (hdl->ble_to_local_time) {
        le_audio_ble_to_local_time_close(hdl->ble_to_local_id);
    }
    hdl->reference = 0;

    if (hdl->start) {
        le_audio_stream_set_rx_tick_handler(hdl->file, NULL, NULL);

        le_audio_file_stop_abandon_data(hdl);
        hdl->start = 0;
    }

    return 0;
}

static int le_audio_file_ioctl(void *file, int cmd, int arg)
{
    int err = 0;
    struct le_audio_file_handle *hdl = (struct le_audio_file_handle *)file;

    switch (cmd) {
    case NODE_IOC_SET_BTADDR:
        le_audio_file_set_bt_addr(hdl, (void *)arg);
        break;
    case NODE_IOC_GET_FMT:
        le_audio_file_get_fmt(hdl, (struct stream_fmt *)arg);
        stream_node_ioctl(hdl->node, NODE_UUID_BT_AUDIO_SYNC, NODE_IOC_SET_SYNC_NETWORK, hdl->ble_to_local_time ? AUDIO_NETWORK_LOCAL : AUDIO_NETWORK_BLE);
        break;
    case NODE_IOC_GET_FMT_EX:
        err = le_audio_file_get_fmt_ex(hdl, (struct stream_fmt_ex *)arg);
        break;
    case NODE_IOC_START:
        le_audio_file_start(hdl);
        le_audio_file_stop_abandon_data(hdl);
        break;
    case NODE_IOC_SUSPEND:
        le_audio_file_stop(hdl);
        le_audio_file_start_abandon_data(hdl);
        break;
    case NODE_IOC_STOP:
        le_audio_file_stop(hdl);
        break;
    }

    return err;
}

static void le_audio_file_release(void *file)
{
    struct le_audio_file_handle *hdl = (struct le_audio_file_handle *)file;

    le_audio_file_stop_abandon_data(hdl);

    free(hdl);
}

REGISTER_SOURCE_NODE_PLUG(le_audio_file_plug) = {
    .uuid       = NODE_UUID_LE_AUDIO_SINK,
    .init       = le_audio_file_init,
    .get_frame  = le_audio_get_frame,
    .ioctl      = le_audio_file_ioctl,
    .release    = le_audio_file_release,
};
