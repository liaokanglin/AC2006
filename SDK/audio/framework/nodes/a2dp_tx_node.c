#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".a2dp_tx_node.data.bss")
#pragma data_seg(".a2dp_tx_node.data")
#pragma const_seg(".a2dp_tx_node.text.const")
#pragma code_seg(".a2dp_tx_node.text")
#endif
#include "jlstream.h"
#include "btstack/avctp_user.h"
#include "classic/hci_lmp.h"
#include "media/audio_base.h"
#include "effects/effects_adj.h"
#include "sync/audio_syncts.h"
#include "codec/sbc_enc_source.h"
#include "codec/sbc.h"
#include "app_config.h"
#include "btstack/avctp_user.h"

#if TCFG_A2DP_TX_NODE_ENABLE
#define LOG_TAG             "[STREAM]"
#define LOG_TAG_CONST       JLSTREAM
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#define BT_PROTOCOL_A2DP    0
#define BT_PROTOCOL_BIS     1
#define BT_PROTOCOL_CIS     2

struct bt_tx_param {
    u8 protocol;
    u8 jl_timestamp;
    u8 frame_num;
} __attribute__((packed));


struct a2dp_tx_sync_node {
    u8 trigger;
    void *syncts;
    struct list_head entry;
};

struct a2dp_tx_hdl {
    u8 start;
    u8 num;
    u8 reference_network;
    u8 first_timestamp;
    u8 bt_addr[6];
    u16 packet_size;
    u8 *packet;
    u32 timestamp;
    u32 start_timestamp;
    void *conn;
    int offset;
    u32 sample_rate;
    u32 sample_offset;
    u32 coding_type;
    struct stream_node *node;
    struct bt_tx_param tx_param;
    u32 local_latch_time;
    struct list_head sync_list;
};

extern int bt_a2dp_get_packet_frame_num(void);
extern void bt_edr_conn_system_clock_init(void *addr, u8 factor);
extern u32 bt_edr_conn_master_to_local_time(void *addr, u32 usec);
extern u32 bt_edr_conn_local_to_master_time(void *addr, u32 usec);
extern void *a2dp_sbc_encoder_get_param(u8 *addr);


static int a2dp_tx_timestamp_init(struct a2dp_tx_hdl *hdl)
{
    if (!hdl->tx_param.jl_timestamp) {
        return 0;
    }

    hdl->local_latch_time = audio_jiffies_usec();
    hdl->start_timestamp = hdl->local_latch_time * TIMESTAMP_US_DENOMINATOR;
    /*r_printf("a2dp tx timestamp init : %u, %u\n", hdl->local_latch_time, hdl->start_timestamp);*/
    hdl->first_timestamp = 1;
    return 0;
}

static void a2dp_tx_timestamp_handler(struct a2dp_tx_hdl *hdl)
{
    int tx_pcm_frames = 0;
    struct a2dp_tx_sync_node *node;

    if (!hdl->tx_param.jl_timestamp) {
        return;
    }

    if (hdl->coding_type == AUDIO_CODING_SBC) {
        tx_pcm_frames = hdl->num * 128;
    } else if (hdl->coding_type == AUDIO_CODING_AAC) {
        tx_pcm_frames = 1024;
    }

    hdl->sample_offset += tx_pcm_frames;

    if (hdl->sample_offset >= hdl->sample_rate) {
        hdl->sample_offset -= hdl->sample_rate;
        hdl->start_timestamp += PCM_SAMPLE_ONE_SECOND;
        hdl->local_latch_time += 1000000L;
    }

    u32 time = hdl->local_latch_time + ((u64)hdl->sample_offset * 1000000) / hdl->sample_rate;

    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (!node->trigger) {
            node->trigger = 1;
            sound_pcm_syncts_latch_trigger(node->syncts);
        }
        sound_pcm_update_frame_num(node->syncts, tx_pcm_frames);
        if (audio_syncts_latch_enable(node->syncts)) {
            sound_pcm_update_frame_num_and_time(node->syncts, 0, time, 0);
        }
    }
}

static void a2dp_tx_handle_frame(struct stream_iport *iport, struct stream_note *note)
{
    struct a2dp_tx_hdl *hdl = (struct a2dp_tx_hdl *)iport->node->private_data;
    struct stream_frame *frame;

    while (1) {
        frame = jlstream_pull_frame(iport, note);
        if (!frame) {
            break;
        }

        if (hdl->offset + frame->len > hdl->packet_size) {
            /*g_printf("send : %d, %d\n", hdl->num, hdl->offset);*/
            bt_source_a2dp_send_media_packet(hdl->conn, hdl->packet, hdl->offset, hdl->num, hdl->timestamp);
            a2dp_tx_timestamp_handler(hdl);
            hdl->offset = 0;
            hdl->num = 0;
        }

        if (hdl->offset == 0) {
            if (hdl->tx_param.jl_timestamp == 1) {
                if (hdl->first_timestamp) {
                    int time_diff = frame->timestamp - hdl->start_timestamp;
                    time_diff /= TIMESTAMP_US_DENOMINATOR;
                    hdl->local_latch_time += time_diff;

                    hdl->start_timestamp = bt_edr_conn_local_to_master_time(hdl->bt_addr, frame->timestamp);
                    hdl->first_timestamp = 0;
                    hdl->sample_offset = 0;
                    /*r_printf("start : %u, %u, %d, %u\n", frame->timestamp, hdl->start_timestamp, time_diff, hdl->local_latch_time);*/
                } else {
                    hdl->timestamp = hdl->start_timestamp + PCM_SAMPLE_TO_TIMESTAMP(hdl->sample_offset, hdl->sample_rate);
                }
            } else {
                hdl->timestamp = frame->timestamp;
            }
        }
        memcpy(hdl->packet + hdl->offset, frame->data, frame->len);
        hdl->num++;
        hdl->offset += frame->len;
        if (hdl->num >= hdl->tx_param.frame_num) {
            /*g_printf("send 2: %d, %d, %d\n", hdl->num, hdl->offset, hdl->diff);*/
            bt_source_a2dp_send_media_packet(hdl->conn, hdl->packet, hdl->offset, hdl->num, hdl->timestamp);
            a2dp_tx_timestamp_handler(hdl);
            hdl->offset = 0;
            hdl->num = 0;
        }

        jlstream_free_frame(frame);
    }
}

static int a2dp_tx_bind(struct stream_node *node, u16 uuid)
{
    return 0;
}

static void a2dp_tx_open_iport(struct stream_iport *iport)
{
    struct a2dp_tx_hdl *hdl = (struct a2dp_tx_hdl *)iport->node->private_data;

#if CONFIG_JLSTREAM_VERSION == 1
    iport->handle_frame = a2dp_tx_handle_frame;
#endif

    INIT_LIST_HEAD(&hdl->sync_list);

    int len = jlstream_read_node_config(NODE_UUID_A2DP_TX, hdl_node(hdl)->subid, (void *)&hdl->tx_param, sizeof(hdl->tx_param), NULL);
    if (len < sizeof(hdl->tx_param)) {
        log_error("a2dp tx get params error\n");
        return;
    }
}

static void a2dp_tx_set_bt_addr(struct a2dp_tx_hdl *hdl, void *bt_addr)
{
    memcpy(hdl->bt_addr, bt_addr, 6);

    if (hdl->tx_param.jl_timestamp == 1) {
        bt_edr_conn_system_clock_init(hdl->bt_addr, TIMESTAMP_US_DENOMINATOR);
    }
}


u32 get_a2dp_tx_sr(u8 sbc_freqency)
{
    /* #define SBC_FREQ_16000		0x00 */
    /* #define SBC_FREQ_32000		0x01 */
    /* #define SBC_FREQ_44100		0x02 */
    /* #define SBC_FREQ_48000		0x03 */

    u32 sr[] = {16000, 32000, 44100, 48000};
    if (sbc_freqency >= ARRAY_SIZE(sr)) {
        log_error("a2dp sbc get sample_rate error %d\n", sbc_freqency);
    }
    return sr[sbc_freqency];
}
u8 get_a2dp_channel_mode(u8 mode)
{
    /* [> channel mode <] */
    /* #define SBC_MODE_MONO		0x00 */
    /* #define SBC_MODE_DUAL_CHANNEL	0x01 */
    /* #define SBC_MODE_STEREO		0x02 */
    /* #define SBC_MODE_JOINT_STEREO	0x03 */

    if (mode == SBC_MODE_MONO) {
        return AUDIO_CH_MIX;
    } else {
        return AUDIO_CH_LR;
    }
}


static int a2dp_tx_ioc_fmt_nego(struct stream_iport *iport)
{
    struct a2dp_tx_hdl *hdl = (struct a2dp_tx_hdl *)iport->node->private_data;
    struct stream_fmt *in_fmt = &iport->prev->fmt;
    int ret = NEGO_STA_ACCPTED;

    hdl->coding_type = in_fmt->coding_type;

    if (hdl->coding_type == AUDIO_CODING_AAC) {
        /*TDDO : AAC格式发送*/
    }

    u8 sbc_need_free = 0;
    sbc_t *sbc_param = a2dp_sbc_encoder_get_param(hdl->bt_addr);

    if (!sbc_param) {
        log_error("no sbc param, use initlized param\n");
        sbc_param = zalloc(sizeof(sbc_t));
        sbc_param->frequency = SBC_FREQ_44100;    // 给sbc_param初值,防止未连接emitter的时候nego不过
        sbc_param->blocks = SBC_BLK_16;
        sbc_param->subbands = SBC_SB_8;
        sbc_param->mode = SBC_MODE_STEREO;
        sbc_param->allocation = 0;
        sbc_param->endian = SBC_LE;
        sbc_param->bitpool = 38;
        sbc_need_free = 1;
    }

    u32 sample_rate = get_a2dp_tx_sr(sbc_param->frequency);
    if (in_fmt->sample_rate != sample_rate) {
        in_fmt->sample_rate = sample_rate;
        ret = NEGO_STA_CONTINUE;
    }



    u8 channel_mode = get_a2dp_channel_mode(sbc_param->mode);
    if (in_fmt->channel_mode != channel_mode) {
        in_fmt->channel_mode = channel_mode;
        ret = NEGO_STA_CONTINUE;
    }

#if defined(CONFIG_CPU_BR31) || defined(CONFIG_CPU_BR67)
    u32 bit_rate = ((sbc_param->bitpool) | (sbc_param->mode << 8) | (sbc_param->blocks << 10) | (sbc_param->subbands << 12) | (sbc_param->allocation << 14) | (sbc_param->endian << 16));
#else
    u32 bit_rate = ((sbc_param->bitpool) | (sbc_param->mode << 8) | (sbc_param->blocks << 16) | (sbc_param->subbands << 20) | (sbc_param->allocation << 24) | (sbc_param->endian << 28));
#endif
    if (in_fmt->bit_rate != bit_rate) {//sbc编码使用
        in_fmt->bit_rate = bit_rate;
        ret = NEGO_STA_CONTINUE;
    }

    hdl->sample_rate = in_fmt->sample_rate;
    /* printf("====bit_rate %x\n", bit_rate); */
    /* printf("a2dp_tx frequency %d, sr %d, bitpool %d, mode %d, channle_mode %x,allocation %d, blocks %d, subbands %d, endian %d\n", sbc_param->frequency, sample_rate, sbc_param->bitpool, sbc_param->mode, channel_mode, sbc_param->allocation, sbc_param->blocks, sbc_param->subbands, sbc_param->endian); */
    if (sbc_need_free) {
        free(sbc_param);
    }

    return ret;
}

__attribute__((weak))
int bt_a2dp_get_packet_frame_num(void)
{
    return 0;
}

static int a2dp_tx_start(struct a2dp_tx_hdl *hdl)
{
    hdl->start = 1;
    /*TODO */
    /*hdl->conn = a2dp_tx_open();*/

    hdl->packet_size = bt_get_source_send_a2dp_buf_size();

    //根据协商设置组帧数
    if (bt_a2dp_get_packet_frame_num()) {
        hdl->tx_param.frame_num = bt_a2dp_get_packet_frame_num();
    }

    ASSERT(hdl->packet_size != 0);
    hdl->packet = malloc(hdl->packet_size);
    if (!hdl->packet) {
        log_error("a2dp tx packet buffer error.");
    }
    g_printf("a2dp tx packet size : %d\n", hdl->packet_size);
    a2dp_tx_timestamp_init(hdl);
    hdl->offset = 0;
    hdl->num = 0;
    return 0;
}

static int a2dp_tx_stop(struct a2dp_tx_hdl *hdl)
{
    hdl->start = 0;

    if (hdl->packet) {
        free(hdl->packet);
        hdl->packet = NULL;
    }
    /*TODO */
    /*
    if (hdl->conn) {
        a2dp_tx_close(hdl->conn);
    }
    */
    return 0;
}

static int a2dp_tx_mount_syncts(struct a2dp_tx_hdl *hdl, void *syncts, u32 timestamp, u8 network)
{
    struct a2dp_tx_sync_node *node = NULL;

    if (!hdl->tx_param.jl_timestamp) {
        return 0;
    }

    list_for_each_entry(node, &hdl->sync_list, entry) {
        if ((u32)node->syncts == (u32)syncts) {
            return 0;
        }
    }

    node = (struct a2dp_tx_sync_node *)zalloc(sizeof(struct a2dp_tx_sync_node));
    node->syncts = syncts;

    /*g_printf("a2dp tx mount syncts : 0x%x, %u\n", (u32)syncts, timestamp);*/
    if (hdl->reference_network == 0xff) {
        hdl->reference_network = network;
    }
    list_add(&node->entry, &hdl->sync_list);

    return 0;
}

static void a2dp_tx_unmount_syncts(struct a2dp_tx_hdl *hdl, void *syncts)
{
    struct a2dp_tx_sync_node *node;

    if (!hdl->tx_param.jl_timestamp) {
        return;
    }

    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (node->syncts == syncts) {
            goto unmount;
        }
    }

    return;

unmount:
    /*g_printf("a2dp tx unmount syncts : 0x%x\n", syncts);*/
    list_del(&node->entry);
    free(node);
}

static int a2dp_tx_syncts_handler(struct a2dp_tx_hdl *hdl, struct audio_syncts_ioc_params *params)
{
    if (!params) {
        return 0;
    }

    switch (params->cmd) {
    case AUDIO_SYNCTS_MOUNT_ON_SNDPCM:
        a2dp_tx_mount_syncts(hdl, (void *)params->data[0], params->data[1], params->data[2]);
        break;
    case AUDIO_SYNCTS_UMOUNT_ON_SNDPCM:
        a2dp_tx_unmount_syncts(hdl, (void *)params->data[0]);
        break;
    }

    return 0;
}

static int a2dp_tx_buffer_latency(struct a2dp_tx_hdl *hdl)
{
    return 0;
}

static int a2dp_tx_ioctl(struct stream_iport *iport, int cmd, int arg)
{
    struct a2dp_tx_hdl *hdl = (struct a2dp_tx_hdl *)iport->node->private_data;

    switch (cmd) {
    case NODE_IOC_OPEN_IPORT:
        a2dp_tx_open_iport(iport);
        break;
    case NODE_IOC_SET_BTADDR:
        a2dp_tx_set_bt_addr(hdl, (void *)arg);
        break;
    case NODE_IOC_CLOSE_IPORT:
        break;
    case NODE_IOC_START:
        a2dp_tx_start(hdl);
        break;
    case NODE_IOC_STOP:
        a2dp_tx_stop(hdl);
        break;
    case NODE_IOC_SYNCTS:
        a2dp_tx_syncts_handler(hdl, (struct audio_syncts_ioc_params *)arg);
        break;
    case NODE_IOC_NEGOTIATE:
        *(int *)arg |= a2dp_tx_ioc_fmt_nego(iport);
        break;
    case NODE_IOC_GET_DELAY:
        return a2dp_tx_buffer_latency(hdl);;
    }

    return 0;
}

static void a2dp_tx_release(struct stream_node *node)
{

}


REGISTER_STREAM_NODE_ADAPTER(a2dp_tx_adapter) = {
#if CONFIG_JLSTREAM_VERSION == 1
    .name       = "a2dp_tx",
#endif
    .uuid       = NODE_UUID_A2DP_TX,
    .bind       = a2dp_tx_bind,
    .ioctl      = a2dp_tx_ioctl,
    .release    = a2dp_tx_release,
#if CONFIG_JLSTREAM_VERSION > 1
    .handle_frame = a2dp_tx_handle_frame,
#endif
    .hdl_size   = sizeof(struct a2dp_tx_hdl),
};
#endif
