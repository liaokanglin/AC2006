#include "jlstream.h"
#include "media/audio_base.h"
#include "sync/audio_syncts.h"
#include "circular_buf.h"
#include "audio_splicing.h"
#include "app_config.h"
#include "gpio.h"
#include "audio_cvp.h"
#include "media/audio_general.h"
#include "audio_config_def.h"
#include "effects/convert_data.h"
#include "media/audio_dev_sync.h"
#include "media/audio_cfifo.h"
#include "reference_time.h"
#include "le_audio_player.h"


#if TCFG_VIR_UDISK_ENABLE

#define VIRTUAL_UDISK_MP3_SYNC 1
#define VIRTUAL_UDISK_SYNC_TIMER_MS  5
#define ENC_CACHE_BUF_SIZE	1024 * 40
#define VIRTUAL_UDISK_READ_START_SIZE (ENC_CACHE_BUF_SIZE / 2)
#define CACHE_READ_BUF_SIZE 1024
#define MP3_FRAME_LEN       384

#define ONE_SECOND_IN_MICRO     1000000

#define MP3_ENC_BITRATE         128000
#define MP3_ENC_SAMPLE_RATE     44100
#define MP3_ENC_FRAME_SAMPLES	1152
#define VIRTUAL_UDISK_BUF_TIME \
    (((VIRTUAL_UDISK_READ_START_SIZE) / MP3_FRAME_LEN) * ((u64)MP3_ENC_FRAME_SAMPLES * ONE_SECOND_IN_MICRO / MP3_ENC_SAMPLE_RATE))

#define UDISK_READ_TIMEOUT      500

enum udisk_stream_state : u8 {
    UDISK_STREAM_INIT = 0,
    UDISK_STREAM_START,
    UDISK_STREAM_PAUSE,
    UDISK_STREAM_STOP,
};

/* 帧类型 */
enum frame_type : u8 {
    FRAME_TYPE_INVALID = 0,
    FRAME_TYPE_VALID,   // 有效音频帧
    FRAME_TYPE_MUTE,    // 静音帧（自动填充）
};

// 在文件开头添加调试宏（调试完成后可改为0或删除）
#define DEBUG_SYNC 0

struct virtual_udisk_frame {
    u8 *data;
    u32 offset;
    u32 len;
    u32 timestamp;
    enum frame_type type;
    struct list_head entry;
};

/* 帧缓冲区管理结构 */
struct frame_buffer {
    struct list_head frames;        // 帧链表
    u32 total_len;                  // 当前总字节数
};

struct virtual_udisk_context {
    struct frame_buffer fb;
    struct virtual_udisk_frame *frame;
    void *node_hdl;
    u8 state;
    OS_MUTEX mutex;
};

struct virtual_udisk_node_hdl {
#if CONFIG_JLSTREAM_VERSION == 1
    char name[16];
#endif
    enum stream_scene scene;
    u8 reference_network;
    u16 frame_samples;
    struct list_head sync_list;
    u32 drop_samples;
    u32 sample_rate;
    u32 slave_sample_rate;      // 动态估计的从机采样率
    u32 latch_time;             // 理论时间戳（微秒）
    int total_error;            // 累积误差（微秒）
    u32 total_samples;          // 累积样本数
    u32 read_timeout;
    void *parent;
};

struct virtual_udisk_sync_node {
    u8 triggered;
    u32 timestamp;
    void *syncts;
    struct list_head entry;
};

static struct virtual_udisk_context *g_virtual_udisk = NULL;
#define __this      g_virtual_udisk

static int virtual_udisk_get_frame_num(struct virtual_udisk_node_hdl *hdl);

#if (MP3_ENC_BITRATE == 64000 && MP3_ENC_SAMPLE_RATE == 48000)
//码率为64000，采样率为48k的mp3格式编码的静音包数据
static const unsigned char mp3_default_data[] = {
    0xFF, 0xFD, 0x44, 0x04, 0xF0, 0x90, 0x00, 0x00, 0x00, 0x03, 0xF0, 0x0F, 0xBE, 0xFB, 0xEF, 0xBE,
    0xFB, 0xEF, 0xBE, 0xFB, 0xE7, 0xFF, 0xEF, 0xFF, 0xDF, 0xFF, 0xBF, 0xDF, 0xEF, 0xF7, 0xEF, 0xDF,
    0xBF, 0x7E, 0xFD, 0xFF, 0xFB, 0xFF, 0xF7, 0xFF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF,
    0xBF, 0x7F, 0xFE, 0xFF, 0xFD, 0xFF, 0xFB, 0xFD, 0xFE, 0xFF, 0x7E, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF,
    0xFF, 0xBF, 0xFF, 0x7F, 0xFE, 0xFF, 0x7F, 0xBF, 0xDF, 0xBF, 0x7E, 0xFD, 0xFB, 0xF7, 0xFF, 0xEF,
    0xFF, 0xDF, 0xFF, 0xBF, 0xDF, 0xEF, 0xF7, 0xEF, 0xDF, 0xBF, 0x7E, 0xFD, 0xFF, 0xFB, 0xFF, 0xF7,
    0xFF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xBF, 0x7F, 0xFE, 0xFF, 0xFD, 0xFF, 0xFB,
    0xFD, 0xFE, 0xFF, 0x7E, 0xFD, 0xFB, 0xF7, 0xEF, 0xDF, 0xFF, 0xBF, 0xFF, 0x7F, 0xFE, 0xFF, 0x7F,
    0xBF, 0xDF, 0xBF, 0x7E, 0xFD, 0xFB, 0xF7, 0xFF, 0xEF, 0xFF, 0xDF, 0xFF, 0xBF, 0xDF, 0xEF, 0xF7,
    0xEF, 0xDF, 0xBF, 0x7E, 0xFD, 0xFF, 0xFB, 0xFF, 0xF7, 0xFF, 0xEF, 0xF7, 0xFB, 0xFD, 0xFB, 0xF7,
    0xEF, 0xDF, 0xBF, 0x7F, 0xFE, 0xFF, 0xFD, 0xFF, 0xFB, 0xFD, 0xFE, 0xFF, 0x7E, 0xFD, 0xFB, 0xF7,
    0xEF, 0xDF, 0xFF, 0xBF, 0xFF, 0x7F, 0xFE, 0xFF, 0x7F, 0xBF, 0xDF, 0xBF, 0x7E, 0xFD, 0xFB, 0xF0,
};
#elif (MP3_ENC_BITRATE == 128000 && MP3_ENC_SAMPLE_RATE == 44100)
//码率为128000，采样率为48k的mp3格式编码的静音包数据
static const unsigned char mp3_default_data[] = {
    0xff, 0xfd, 0x82, 0x04, 0x44, 0x33, 0x33, 0x32, 0x11, 0x33, 0x22, 0x11, 0x11, 0x11, 0x21, 0x44,
    0x94, 0x5a, 0x44, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa, 0xaa,
    0xaa, 0xaa, 0xfb, 0xef, 0xbe, 0xfb, 0xef, 0xbe, 0xfb, 0xef, 0xbe, 0xfb, 0xef, 0xbe, 0xfb, 0xef,
    0xbe, 0xfb, 0xef, 0xbe, 0xfb, 0xef, 0xbe, 0xfb, 0xef, 0xbe, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd,
    0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3,
    0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd,
    0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35,
    0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd,
    0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c,
    0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9,
    0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb,
    0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d,
    0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd,
    0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf,
    0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde,
    0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b,
    0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd,
    0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6,
    0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd,
    0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3,
    0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd,
    0xdd, 0xdd, 0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35,
    0xad, 0x7c, 0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd,
    0xb6, 0xf9, 0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c,
    0xd6, 0xdb, 0xe7, 0xcd, 0x7b, 0xde, 0xf7, 0xbd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xdd, 0xb6, 0xf9,
    0xad, 0x6d, 0xb6, 0xdf, 0x3e, 0x6b, 0x5a, 0xd6, 0xb5, 0xf3, 0x5f, 0x35, 0xad, 0x7c, 0xd6, 0xdb,
    0xe7, 0xcd
};
#elif (MP3_ENC_BITRATE == 128000 && MP3_ENC_SAMPLE_RATE == 48000)
static const unsigned char mp3_default_data[] = {
    0xFF, 0xFD, 0x84, 0x04, 0xF0, 0xF0, 0xB0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x00, 0x3E, 0xFB, 0xEF, 0xBE, 0xFB,
    0xEF, 0xBE, 0xFB, 0xEF, 0xBE, 0xFB, 0xE7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF,
    0xF7, 0xFF, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F,
    0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F,
    0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7,
    0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF,
    0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF,
    0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0xF7, 0xFF,
    0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF,
    0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F,
    0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F,
    0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7,
    0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0x7F,
    0xF7, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF,
    0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF,
    0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF,
    0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F,
    0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F,
    0xFF, 0x7F, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7,
    0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7,
    0xFF, 0x7F, 0xF7, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF,
    0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xFF, 0x7F, 0xF7, 0xFF, 0x7F,
    0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF7, 0xFF, 0xF0, 0x00, 0x00, 0x00,
};
#else
//其他采样率和码率,需要自行填充
static const unsigned char mp3_default_data[128] = {/*TODO*/};
#endif

static int virtual_udisk_adapter_bind(struct stream_node *node, u16 uuid)
{
    struct virtual_udisk_node_hdl *hdl = (struct virtual_udisk_node_hdl *)node->private_data;

    hdl->parent = __this;
    return 0;
}

static u32 virtual_udisk_update_frame_time(struct virtual_udisk_node_hdl *hdl, u32 sample_rate, int samples, u8 type)
{
    u32 now = audio_jiffies_usec();
    u32 time = now;

    if (type == 0) {
        // 丢帧：仅推进理论时间，不累积误差
        if (hdl->latch_time == 0) {
            hdl->latch_time = now;
        }
        hdl->drop_samples += samples;
        if (hdl->drop_samples >= hdl->sample_rate) {
            hdl->latch_time += ONE_SECOND_IN_MICRO;
            hdl->drop_samples -= hdl->sample_rate;
        }
        u32 expected_delta = (u32)((u64)hdl->drop_samples * ONE_SECOND_IN_MICRO / hdl->sample_rate);
        time = hdl->latch_time + expected_delta;
        /*hdl->latch_time = time;*/
        return time - VIRTUAL_UDISK_BUF_TIME;
    }

    if (hdl->drop_samples) {
        u32 drop_time = (u32)((u64)hdl->drop_samples * ONE_SECOND_IN_MICRO / hdl->sample_rate);
        hdl->drop_samples = 0;
        hdl->latch_time += drop_time;
    }
    // type == 1：实际读取
    if (hdl->latch_time == 0) {
        // 首次读取，初始化基准
        hdl->latch_time = now;
        time = now;
        hdl->total_error = 0;
        hdl->total_samples = 0;
#if DEBUG_SYNC
        r_printf("[INIT] now=%u\n", now);
#endif
    } else {
        // 理论时间严格按固定采样率线性增长
        u32 expected_delta = (u32)((u64)samples * ONE_SECOND_IN_MICRO / hdl->slave_sample_rate);
        time = hdl->latch_time + expected_delta;
        hdl->latch_time = time;

        // 计算本次误差（实际时间 - 理论时间）
        int error = (u32)now - (u32)time;
        hdl->total_error += error;
        hdl->total_samples += samples;

#if DEBUG_SYNC
        r_printf("[ERR] now=%u time=%u err=%d total_err=%d samples=%u\n",
                 now, time, error, hdl->total_error, hdl->total_samples);
#endif

        // 每 50 帧（约 1.2 秒）调整一次 latch_time，纠正累积误差
#define CALCULATE_NUM               50
#define ADJUST_THRESHOLD_SAMPLES    (CALCULATE_NUM * MP3_ENC_FRAME_SAMPLES)   // 50 * 1152 = 57600
        if (hdl->total_samples >= ADJUST_THRESHOLD_SAMPLES) {
            // 累积误差总时长 = 总样本数 / 采样率 (微秒)
            int delta_error = hdl->total_error / CALCULATE_NUM; //误差均值
            u32 total_expected = (u32)((u64)hdl->total_samples * ONE_SECOND_IN_MICRO / hdl->slave_sample_rate); //期望间隔
            u32 slave_sample_rate = hdl->slave_sample_rate - ((s64)delta_error * hdl->slave_sample_rate / total_expected);
            u32 max_sample_rate = hdl->sample_rate * 1005 / 1000; //最大与最小采样率偏差 < 5‰
            u32 min_sample_rate = hdl->sample_rate * 995 / 1000;
            if (slave_sample_rate > max_sample_rate) {
                slave_sample_rate = max_sample_rate;
            }
            if (slave_sample_rate < min_sample_rate) {
                slave_sample_rate = min_sample_rate;
            }
            /*低通滤波*/
            hdl->slave_sample_rate = 1 * slave_sample_rate / 10 + (10 - 1) * hdl->slave_sample_rate / 10;

            hdl->latch_time += delta_error / 10;
#if DEBUG_SYNC
            y_printf("[ADJ] total_err=%d, delta_error=%d, slave_sample_rate=%d %d, latch_time=%u, total_expected=%u\n",
                     hdl->total_error, delta_error, slave_sample_rate, hdl->slave_sample_rate, hdl->latch_time, total_expected);
#endif
            // 重置累积器
            hdl->total_error = 0;
            hdl->total_samples = 0;
        }
    }

    return time - VIRTUAL_UDISK_BUF_TIME;
}

static int virtual_udisk_sample_feedback_to_syncts(struct virtual_udisk_node_hdl *hdl, int samples, u32 timestamp, u8 type)
{
    struct virtual_udisk_sync_node *node = NULL;
    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (!node->triggered) {
            if (audio_syncts_support_use_trigger_timestamp(node->syncts)) {
                u8 enable = audio_syncts_get_trigger_timestamp(node->syncts, &node->timestamp);
                if (!enable) {
                    continue;
                }
            }
            int time_diff = timestamp - node->timestamp;
            if (time_diff >= 0) {
                sound_pcm_syncts_latch_trigger(node->syncts);
                node->triggered = 1;
                //y_printf("virtual_udisk syncts trigger : %u, %u\n", timestamp, node->timestamp);
            }
        }

        if (node->triggered) {
            sound_pcm_update_frame_num(node->syncts, samples);
            u32 time = virtual_udisk_update_frame_time(hdl, hdl->slave_sample_rate, samples, type);
            sound_pcm_update_frame_num_and_time(node->syncts, 0, time, 0);
        }
    }
    return 0;
}

static void virtual_udisk_push_frame(struct frame_buffer *fb, void *data, int len, u32 timestamp, enum frame_type type)
{
    struct virtual_udisk_frame *new_frame = (struct virtual_udisk_frame *)zalloc(sizeof(struct virtual_udisk_frame) + len);

    new_frame->data = (u8 *)(new_frame + 1);
    memcpy(new_frame->data, data, len);
    new_frame->len = len;
    new_frame->timestamp = timestamp;
    new_frame->type = type;
    list_add_tail(&new_frame->entry, &fb->frames);
    fb->total_len += len;
}

static void virtual_udisk_drop_frame(struct virtual_udisk_node_hdl *hdl)
{
    struct virtual_udisk_context *ctx = (struct virtual_udisk_context *)hdl->parent;
    struct virtual_udisk_frame *udisk_frame = list_first_entry(&ctx->fb.frames, struct virtual_udisk_frame, entry);

    if (udisk_frame) {
        list_del(&udisk_frame->entry);
        ctx->fb.total_len -= udisk_frame->len;
        virtual_udisk_sample_feedback_to_syncts(hdl, hdl->frame_samples, udisk_frame->timestamp, 0);
        free(udisk_frame);
    }

}

static int virtual_udisk_frame_len(struct frame_buffer *fb)
{
    return fb->total_len;
}

static int virtual_udisk_frame_buffer_init(struct frame_buffer *fb, int max_size)
{
    INIT_LIST_HEAD(&fb->frames);

    do {
        virtual_udisk_push_frame(&__this->fb, (void *)mp3_default_data, sizeof(mp3_default_data), 0, FRAME_TYPE_MUTE);
    } while (virtual_udisk_frame_len(&__this->fb) < VIRTUAL_UDISK_READ_START_SIZE);
    return 0;
}

static void virtual_udisk_handle_frame(struct stream_iport *iport, struct stream_note *note)
{
    struct virtual_udisk_node_hdl *hdl = (struct virtual_udisk_node_hdl *)iport->node->private_data;
    struct virtual_udisk_context *ctx = (struct virtual_udisk_context *)hdl->parent;

    struct stream_frame *frame = jlstream_pull_frame(iport, NULL);
    if (!frame) {
        return;
    }

    os_mutex_pend(&ctx->mutex, 0);
    if (ctx->state == UDISK_STREAM_START) {
        if (virtual_udisk_frame_len(&ctx->fb) >= ENC_CACHE_BUF_SIZE || time_after(jiffies, hdl->read_timeout)) {
            y_printf("virtual udisk full : %d, %d\n", virtual_udisk_frame_len(&ctx->fb), ENC_CACHE_BUF_SIZE);
            while (virtual_udisk_frame_len(&ctx->fb) > VIRTUAL_UDISK_READ_START_SIZE) {
                virtual_udisk_drop_frame(hdl);
            }
            ctx->state = UDISK_STREAM_PAUSE;
            hdl->read_timeout = jiffies + msecs_to_jiffies(UDISK_READ_TIMEOUT);
        }
    } else {
        if (ctx->state == UDISK_STREAM_PAUSE) {
            while (virtual_udisk_frame_len(&ctx->fb) > VIRTUAL_UDISK_READ_START_SIZE) {
                virtual_udisk_drop_frame(hdl);
            }
        }
    }

    virtual_udisk_push_frame(&ctx->fb, frame->data, frame->len, frame->timestamp, FRAME_TYPE_VALID);
    /*printf("w : %d\n", frame->len);*/
    if (ctx->state == UDISK_STREAM_INIT) {
        r_printf("udisk stream start : %d...\n", virtual_udisk_frame_len(&ctx->fb));
        hdl->read_timeout = jiffies + msecs_to_jiffies(UDISK_READ_TIMEOUT);
        ctx->state = UDISK_STREAM_START;
    }
    os_mutex_post(&ctx->mutex);
    jlstream_free_frame(frame);
}

int virtual_file_read(void *buf, u32 addr, u32 len)
{
    struct virtual_udisk_node_hdl *hdl;
    int rlen = 0;

    os_mutex_pend(&__this->mutex, 0);
    hdl = __this->node_hdl;

    if (__this->state == UDISK_STREAM_PAUSE) {
        __this->state = UDISK_STREAM_START;
    }

    if (virtual_udisk_frame_len(&__this->fb) < len) {
        do {
            virtual_udisk_push_frame(&__this->fb, (void *)mp3_default_data, sizeof(mp3_default_data), 0, FRAME_TYPE_MUTE);
        } while (virtual_udisk_frame_len(&__this->fb) < VIRTUAL_UDISK_READ_START_SIZE);
        __this->state = UDISK_STREAM_INIT;
    }

    while (rlen < len) {
        struct virtual_udisk_frame *udisk_frame = __this->frame;
        if (!udisk_frame) {
            udisk_frame = list_first_entry(&__this->fb.frames, struct virtual_udisk_frame, entry);
            if (!udisk_frame) {
                break;
            }
            list_del(&udisk_frame->entry);
            __this->frame = udisk_frame;
            if (hdl && udisk_frame->type == FRAME_TYPE_VALID) {
                //读取音频流写入的有效帧
                virtual_udisk_sample_feedback_to_syncts(hdl, hdl->frame_samples, udisk_frame->timestamp, 1);
            }
        }

        if (udisk_frame) {
            int tmp_len = len - rlen;
            if (tmp_len > udisk_frame->len - udisk_frame->offset) {
                tmp_len = udisk_frame->len - udisk_frame->offset;
            }

            memcpy((u8 *)buf + rlen, udisk_frame->data + udisk_frame->offset, tmp_len);
            rlen += tmp_len;
            udisk_frame->offset += tmp_len;
            __this->fb.total_len -= tmp_len;

            if (udisk_frame->offset >= udisk_frame->len) {
                /*printf("r : %d, %d\n", udisk_frame->len, rlen);*/
                free(udisk_frame);
                __this->frame = NULL;
            }
        }
    }

    if (__this->state == UDISK_STREAM_INIT) {
        do {
            virtual_udisk_push_frame(&__this->fb, (void *)mp3_default_data, sizeof(mp3_default_data), 0, FRAME_TYPE_MUTE);
        } while (virtual_udisk_frame_len(&__this->fb) < VIRTUAL_UDISK_READ_START_SIZE);
    }

    if (hdl) {
        hdl->read_timeout = jiffies + msecs_to_jiffies(UDISK_READ_TIMEOUT);
    }
    os_mutex_post(&__this->mutex);
    return rlen;
}

static int virtual_udisk_get_frame_num(struct virtual_udisk_node_hdl *hdl)
{
    int num = 0;
    struct virtual_udisk_context *ctx = (struct virtual_udisk_context *)hdl->parent;

    struct virtual_udisk_frame *frame = NULL;
    os_mutex_pend(&ctx->mutex, 0);
    list_for_each_entry(frame, &ctx->fb.frames, entry) {
        num++;
    }
    os_mutex_post(&ctx->mutex);
    return num;
}

int virtual_file_write(void *buf, u32 len)
{
    int wlen = 0;
    os_mutex_pend(&__this->mutex, 0);
    // TODO
    os_mutex_post(&__this->mutex);
    return wlen;
}

static void virtual_udisk_adapter_open_iport(struct stream_iport *iport)
{
    struct virtual_udisk_node_hdl *hdl = (struct virtual_udisk_node_hdl *)iport->node->private_data;
    INIT_LIST_HEAD(&hdl->sync_list);
    hdl->reference_network = 0xff;
#if CONFIG_JLSTREAM_VERSION == 1
    iport->handle_frame = virtual_udisk_handle_frame;
#endif
}

static int virtual_udisk_ioc_negotiate(struct stream_iport *iport)
{
    struct virtual_udisk_node_hdl *hdl = (struct virtual_udisk_node_hdl *)iport->node->private_data;
    struct stream_fmt *in_fmt = &iport->prev->fmt;
    u8 bit_width = audio_general_out_dev_bit_width();
    int ret = NEGO_STA_ACCPTED;
    printf("bit_width:%d\n", bit_width);
    if (bit_width) {
        if (in_fmt->bit_wide != DATA_BIT_WIDE_24BIT) {
            in_fmt->bit_wide = DATA_BIT_WIDE_24BIT;
            ret = NEGO_STA_CONTINUE;
        }
    } else {
        if (in_fmt->bit_wide != DATA_BIT_WIDE_16BIT) {
            in_fmt->bit_wide = DATA_BIT_WIDE_16BIT;
            ret = NEGO_STA_CONTINUE;
        }
    }
    if (in_fmt->coding_type != AUDIO_CODING_MP3) {
        r_printf(">>>>>>> in_fmt->coding_type: %x\n", in_fmt->coding_type);
        in_fmt->coding_type = AUDIO_CODING_MP3;
        ret = NEGO_STA_CONTINUE;
    }
    hdl->sample_rate = in_fmt->sample_rate;
    return ret;
}

static void virtual_udisk_ioc_start(struct virtual_udisk_node_hdl *hdl)
{
    y_printf(">>>>>>>>>>>>>>>>>>>>>>>>> VIR UDISK START!\n");
    os_mutex_pend(&__this->mutex, 0);
    hdl->frame_samples = MP3_ENC_FRAME_SAMPLES;
    __this->node_hdl = hdl;

    hdl->slave_sample_rate = hdl->sample_rate;  // 初始化为 48000
    hdl->latch_time = 0;
    hdl->total_error = 0;
    hdl->total_samples = 0;
    os_mutex_post(&__this->mutex);
}

static void virtual_udisk_ioc_stop(struct virtual_udisk_node_hdl *hdl)
{
    r_printf(">>>>>>>>>>>>>>>>>>>>>>>>> VIR UDISK STOP!\n");
    os_mutex_pend(&__this->mutex, 0);
    __this->node_hdl = NULL;
    __this->state = UDISK_STREAM_INIT;
    os_mutex_post(&__this->mutex);
}

#if VIRTUAL_UDISK_MP3_SYNC
static int virtual_udisk_mount_syncts(struct virtual_udisk_node_hdl *hdl, void *syncts, u32 timestamp, u8 network)
{
    struct virtual_udisk_sync_node *node = NULL;

    os_mutex_pend(&__this->mutex, 0);
    list_for_each_entry(node, &hdl->sync_list, entry) {
        if ((u32)node->syncts == (u32)syncts) {
            os_mutex_post(&__this->mutex);
            return 0;
        }
    }
    node = (struct virtual_udisk_sync_node *)zalloc(sizeof(struct virtual_udisk_sync_node));
    node->syncts = syncts;
    node->timestamp = timestamp;
    if (hdl->reference_network == 0xff) {
        hdl->reference_network = network;
    }
    list_add(&node->entry, &hdl->sync_list);
    os_mutex_post(&__this->mutex);
    return 0;
}

static void virtual_udisk_unmount_syncts(struct virtual_udisk_node_hdl *hdl, void *syncts)
{
    struct virtual_udisk_sync_node *node = NULL;

    os_mutex_pend(&__this->mutex, 0);
    list_for_each_entry(node, &hdl->sync_list, entry) {
        if (node->syncts == syncts) {
            list_del(&node->entry);
            free(node);
            break;
        }
    }
    os_mutex_post(&__this->mutex);
}

static int virtual_udisk_syncts_handler(struct virtual_udisk_node_hdl *hdl, struct audio_syncts_ioc_params *params)
{
    if (!params) {
        return 0;
    }
    switch (params->cmd) {
    case AUDIO_SYNCTS_MOUNT_ON_SNDPCM:
        printf(">> Virtual Udisk Sync Mount!\n");
        virtual_udisk_mount_syncts(hdl, (void *)params->data[0], params->data[1], params->data[2]);
        break;
    case AUDIO_SYNCTS_UMOUNT_ON_SNDPCM:
        printf(">> Virtual Udisk Sync Unmount!\n");
        virtual_udisk_unmount_syncts(hdl, (void *)params->data[0]);
        break;
    }
    return 0;
}
#endif

static int virtual_udisk_get_delay(struct virtual_udisk_node_hdl *hdl)
{
    return 0; // 可根据需要实现
}

static int virtual_udisk_adapter_ioctl(struct stream_iport *iport, int cmd, int arg)
{
    int ret = 0;
    struct virtual_udisk_node_hdl *hdl = (struct virtual_udisk_node_hdl *)iport->node->private_data;
    switch (cmd) {
    case NODE_IOC_OPEN_IPORT:
        virtual_udisk_adapter_open_iport(iport);
        break;
    case NODE_IOC_NEGOTIATE:
        *(int *)arg |= virtual_udisk_ioc_negotiate(iport);
        break;
    case NODE_IOC_SET_SCENE:
        hdl->scene = arg;
        break;
    case NODE_IOC_START:
        virtual_udisk_ioc_start(hdl);
        break;
    case NODE_IOC_SUSPEND:
    case NODE_IOC_STOP:
        virtual_udisk_ioc_stop(hdl);
        break;
    case NODE_IOC_SYNCTS:
#if VIRTUAL_UDISK_MP3_SYNC
        virtual_udisk_syncts_handler(hdl, (struct audio_syncts_ioc_params *)arg);
#endif
        break;
    case NODE_IOC_SET_PARAM:
        break;
    case NODE_IOC_GET_DELAY:
        ret = virtual_udisk_get_delay(hdl);
        break;
    default:
        break;
    }
    return ret;
}

static void virtual_udisk_adapter_release(struct stream_node *node)
{
    r_printf(">>>>>>>>>>>>>>>>>>>>>>>>> VIR UDISK Release!\n");
    struct virtual_udisk_node_hdl *hdl = (struct virtual_udisk_node_hdl *)node->private_data;
    os_mutex_pend(&__this->mutex, 0);
    __this->node_hdl = NULL;
    os_mutex_post(&__this->mutex);
}

REGISTER_STREAM_NODE_ADAPTER(virtual_udisk_node_adapter) = {
#if CONFIG_JLSTREAM_VERSION == 1
    .name       = "virtual_udisk",
#endif
    .uuid       = NODE_UUID_VIRTUAL_UDISK,
    .bind       = virtual_udisk_adapter_bind,
    .ioctl      = virtual_udisk_adapter_ioctl,
    .release    = virtual_udisk_adapter_release,
#if CONFIG_JLSTREAM_VERSION > 1
    .handle_frame = virtual_udisk_handle_frame,
#endif
    .hdl_size   = sizeof(struct virtual_udisk_node_hdl),
};

int virtual_udisk_init(void)
{
    __this = (struct virtual_udisk_context *)zalloc(sizeof(struct virtual_udisk_context));
    os_mutex_create(&__this->mutex);
    virtual_udisk_frame_buffer_init(&__this->fb, ENC_CACHE_BUF_SIZE);
    r_printf("virtual udisk init...\n");
    return 0;
}
platform_initcall(virtual_udisk_init);
#endif
