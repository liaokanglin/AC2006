#include "bt_tx_channel.h"
#include "media/audio_base.h"
#include "app_config.h"

#define LOG_TAG             "[BT_TX_ENC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_BT_TX_CHANNEL_ENABLE

/*
 * bt_tx_encode.c — 编码器管理与纯编码接口
 * 职责: 编码器 ops 表 + bt_tx_encode_frame()
 */

// =====================================================================
// 编码器外部声明
// =====================================================================
// CVSD
extern void *cvsd_common_encoder_open(struct encoder_fmt *fmt);
extern void cvsd_common_encoder_close(void *encoder);
extern int cvsd_encode_frame(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);

// MSBC
extern void *msbc_common_encoder_open(struct encoder_fmt *fmt);
extern void msbc_common_encoder_close(void *encoder);
extern int msbc_encode_frame(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);

// LC3
extern void *lc3_common_encoder_open(struct encoder_fmt *fmt);
extern void lc3_common_encoder_close(void *encoder);
extern int lc3_encode_frame(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);

// JLA
extern void *jla_common_encoder_open(struct encoder_fmt *fmt);
extern void jla_common_encoder_close(void *encoder);
extern int jla_encode_frame(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);

// JLA_V2
extern void *jla_v2_common_encoder_open(struct encoder_fmt *fmt);
extern void jla_v2_common_encoder_close(void *encoder);
extern int jla_v2_encode_frame(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);
extern int jla_v2_get_mux_info(void *encoder);

// OPUS
extern void *opus_common_encoder_open(struct encoder_fmt *fmt);
extern void opus_common_encoder_close(void *encoder);
extern int opus_encode_frame(void *encoder, u8 *iframe_data, int iframe_size, u8 *oframe_data);

// =====================================================================
// 编码器表
// =====================================================================
static const struct bt_tx_encode_ops encoder_table[] = {
#if TCFG_ESCO_MULTI_TX_CH_ENABLE
    {
        .coding_type   = AUDIO_CODING_CVSD,
        .open          = cvsd_common_encoder_open,
        .encode_frame  = cvsd_encode_frame,
        .close         = cvsd_common_encoder_close,
    },
    {
        .coding_type   = AUDIO_CODING_MSBC,
        .open          = msbc_common_encoder_open,
        .encode_frame  = msbc_encode_frame,
        .close         = msbc_common_encoder_close,
    },
#endif
#if TCFG_LE_AUDIO_APP_CONFIG
    {
        .coding_type   = AUDIO_CODING_LC3,
        .open          = lc3_common_encoder_open,
        .encode_frame  = lc3_encode_frame,
        .close         = lc3_common_encoder_close,
    },
#endif
#if TCFG_ENC_JLA_ENABLE
    {
        .coding_type   = AUDIO_CODING_JLA,
        .open          = jla_common_encoder_open,
        .encode_frame  = jla_encode_frame,
        .close         = jla_common_encoder_close,
    },
#endif
#if ((LE_AUDIO_CODEC_TYPE == AUDIO_CODING_JLA_V2) || TCFG_ENC_JLA_V2_ENABLE)
    {
        .coding_type   = AUDIO_CODING_JLA_V2,
        .open          = jla_v2_common_encoder_open,
        .encode_frame  = jla_v2_encode_frame,
        .close         = jla_v2_common_encoder_close,
    },
#endif
#if TCFG_ENC_OPUS_ENABLE
    {
        .coding_type   = AUDIO_CODING_OPUS,
        .open          = opus_common_encoder_open,
        .encode_frame  = opus_encode_frame,
        .close         = opus_common_encoder_close,
    },
#endif
};

const struct bt_tx_encode_ops *bt_tx_get_encoder_ops(u32 coding_type)
{
    for (int i = 0; i < ARRAY_SIZE(encoder_table); i++) {
        if (encoder_table[i].coding_type == coding_type) {
            return &encoder_table[i];
        }
    }
    return NULL;
}

// =====================================================================
// ESCO SWB 模式: H2 header 插入 + 编码
// =====================================================================
static int tx_encode_esco_swb(struct bt_tx_channel_context *ctx,
                              u8 *pcm_frame, int pcm_len, u8 *enc_frame)
{
    u8 H2_header_index[4] = {0x08, 0x38, 0xC8, 0xF8};
    struct bt_tx_sub_channel *ch;

    ch = list_first_entry(bt_tx_channel_get_ch_list(ctx), struct bt_tx_sub_channel, entry);
    enc_frame[0] = 0x01;
    enc_frame[1] = H2_header_index[ch->sco_h2_header_index++];
    if (ch->sco_h2_header_index >= 4) {
        ch->sco_h2_header_index = 0;
    }

    int frame_len = ctx->ops->encode_frame(ctx->encoder, pcm_frame, pcm_len, enc_frame + 2);
    if (!frame_len) {
        log_error("encode frame failed");
        return 0;
    }
    return frame_len + 2;
}

// =====================================================================
// 编码器生命周期（封装 open/close，供 bt_tx_channel_prepare/stop 调用）
// =====================================================================

int bt_tx_encoder_open(struct bt_tx_channel_context *ctx, u16 frame_len)
{
    if (!ctx) {
        return -EINVAL;
    }

    // 已有编码器，不重复创建
    if (ctx->encoder) {
        return 0;
    }

    // 计算 PCM 帧长度
    int bytes_per_sample = (ctx->fmt.bit_width ? 4 : 2) * ctx->fmt.ch_num;
    ctx->pcm_frame_len = bt_tx_get_pcms_of_codec_frame(ctx) * bytes_per_sample;
    ctx->frame_len = frame_len;

    ctx->ops = bt_tx_get_encoder_ops(ctx->coding_type);
    if (!ctx->ops) {
        return -ENODEV;  // 无匹配编码器，由调用方设置 passthrough
    }

    ctx->encoder = ctx->ops->open(&ctx->fmt);
    if (!ctx->encoder) {
        log_error("Failed to create encoder for coding_type=0x%x", ctx->coding_type);
        return -EINVAL;
    }
#if TCFG_ENC_JLA_V2_ENABLE
    if (jla_v2_get_mux_info(ctx->encoder) & JLA_V2_FRAME_MUX_NPLC_IN_HEAD) {
        ctx->frame_len += JLA_V2_MUX_HEAD_LEN * ctx->fmt.ch_num;
    }
#endif
    log_info("Encoder created: coding_type=0x%x, pcm_frame_len=%d, codec frame len=%d",
             ctx->coding_type, ctx->pcm_frame_len, ctx->frame_len);
    return 0;
}

void bt_tx_encoder_close(struct bt_tx_channel_context *ctx)
{
    if (!ctx || !ctx->encoder) {
        return;
    }
    ctx->ops->close(ctx->encoder);
    ctx->encoder = NULL;
    ctx->ops = NULL;
    log_info("Encoder closed");
}

// =====================================================================
// bt_tx_encode_frame — 纯编码，输入 PCM，输出编码帧
// =====================================================================
int bt_tx_encode_frame(struct bt_tx_channel_context *ctx, u8 *pcm_frame, int pcm_len, u8 *enc_frame)
{
    if (!ctx) {
        return 0;
    }

    // 有编码器: 走编码路径
    if (ctx->ops && ctx->encoder) {
        if (ctx->type == BT_ESCO_TYPE
            && (ctx->coding_type == AUDIO_CODING_MSBC || ctx->coding_type == AUDIO_CODING_LC3)) {
            // ESCO SWB: H2 header 模式
            return tx_encode_esco_swb(ctx, pcm_frame, pcm_len, enc_frame);
        } else {
            return ctx->ops->encode_frame(ctx->encoder, pcm_frame, pcm_len, enc_frame);
        }
    }

    // 无编码器（passthrough 模式下的 cfifo 路径）：直接复制 PCM
    memcpy(enc_frame, pcm_frame, pcm_len);
    return pcm_len;
}

#endif // TCFG_BT_TX_CHANNEL_ENABLE
