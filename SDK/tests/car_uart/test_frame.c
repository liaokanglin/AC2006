/*
 * PC 端直接编译 AC2006C 工程的 car_frame.c，入口由测试程序统一提供。
 * 所有输入均为内存中的二进制字节流，不打开串口，也不依赖蓝牙协议栈。
 */
#include "car_frame.h"
#include <assert.h>
#include <string.h>

/* 以下两个固定样例已与 AC695 的 gx_ble_hid_pack_frame 组包结果逐字节核对。 */
static const unsigned char version[] = {0xAC, 0x69, 10, 0, 0, 0xA4, 0, 0, 0xC3, 1};
static const unsigned char hicar[] = {0xAC, 0x69, 11, 0, 0, 0x08, 1, 0, 4, 0x2D, 1};

/* 同步回调内立即核对命令、载荷和顺序，不能把解析器内部的指针留到下一批。 */
struct expected_frame {
    unsigned char cmd;
    const unsigned char *data;
    unsigned short len;
};

static const struct expected_frame *next_frame;
static unsigned int remaining;

static void expect(const struct expected_frame *frames, unsigned int count)
{
    assert(remaining == 0); /* 上一个场景不允许少回调 */
    next_frame = frames;
    remaining = count;
}

static void check_frame(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    assert(remaining != 0); /* 坏帧、重复帧或额外回调都在这里报错 */
    assert(cmd == next_frame->cmd);
    assert(len == next_frame->len);
    if (len) {
        assert(memcmp(data, next_frame->data, len) == 0);
    }
    ++next_frame;
    --remaining;
}

/* 验证固定样例、原地组包和失败时不改写输出区的约定。 */
static void test_pack_bounds(void)
{
    unsigned char out[1537];
    unsigned char original[sizeof(out)];

    assert(car_frame_pack(out, 10, 0xA4, NULL, 0) == sizeof(version));
    assert(memcmp(out, version, sizeof(version)) == 0);
    out[0] = 4;
    assert(car_frame_pack(out, 11, 0x08, out, 1) == sizeof(hicar));
    assert(memcmp(out, hicar, sizeof(hicar)) == 0);

    memset(out, 0x5A, sizeof(out));
    memcpy(original, out, sizeof(out));
    assert(car_frame_pack(NULL, 10, 0xA4, NULL, 0) == 0);
    assert(car_frame_pack(out, 9, 0xA4, NULL, 0) == 0);
    assert(car_frame_pack(out, 11, 0x08, NULL, 1) == 0);
    assert(car_frame_pack(out, 1535, 0x0B, original, 1526) == 0);
    assert(car_frame_pack(out, 1537, 0x0B, original, 1527) == 0);
    assert(car_frame_pack(out, 1537, 0x0B, original, 65535) == 0);
    assert(memcmp(out, original, sizeof(out)) == 0);
}

/*
 * 按 AC695 的合法载荷范围遍历，不从被测宏推导上限，避免误改容量后漏测。
 * 载荷含 0、FF 和 AC 69，也覆盖 HiCar 1046 字节以及累加和多次回绕。
 */
static void test_all_lengths(void)
{
    struct car_frame_parser parser = {0};
    unsigned char payload[1526];
    unsigned char storage[1536 + 2];
    unsigned char *out = storage + 1;

    for (unsigned int i = 0; i < sizeof(payload); ++i) {
        payload[i] = (unsigned char)i;
    }
    payload[1] = 0xAC;
    payload[2] = 0x69;

    for (unsigned short n = 0; n <= 1526; ++n) {
        const struct expected_frame wanted = {0x0B, payload, n};
        unsigned short size = n + 10;
        unsigned int sum = 0;

        /* 前后各留一个哨兵字节。输出区故意错开一个字节，检查非对齐读写。 */
        storage[0] = out[size] = 0xA5;
        assert(car_frame_pack(out, size, 0x0B, payload, n) == size);
        assert(storage[0] == 0xA5 && out[size] == 0xA5);
        assert(out[0] == 0xAC && out[1] == 0x69);
        assert(out[2] + 256 * out[3] == size);
        assert(out[4] == 0 && out[5] == 0x0B);
        assert(out[6] + 256 * out[7] == n);
        assert(memcmp(out + 8, payload, n) == 0);
        for (unsigned int i = 0; i < n + 8u; ++i) {
            sum += out[i];
        }
        assert(out[size - 2] + 256u * out[size - 1] == (sum & 0xFFFFu));

        /* 每帧拆成两批，切分点随长度变化，第一批不能提前触发命令处理。 */
        unsigned short split = 1 + (17 * n + 3) % (size - 1);
        expect(&wanted, 1);
        car_frame_feed(&parser, out, split, check_frame);
        assert(remaining == 1 && parser.used == split);
        car_frame_feed(&parser, out + split, size - split, check_frame);
        assert(remaining == 0 && parser.used == 0);
    }
    assert(parser.frames_ok == 1527 && parser.resync_bytes == 0);
    assert(!parser.bad_checksums && !parser.bad_lengths && !parser.bad_payload_lengths);
}

/* 模拟 UART 逐字节回调，以及单批 DMA 同时读回短帧和两个最大帧的情况。 */
static void test_stream(void)
{
    struct car_frame_parser parser = {0};
    unsigned char payload[1526];
    unsigned char bytes[10 + 1536 + 1536];
    const struct expected_frame wanted[] = {
        {0xA4, NULL, 0}, {0x0B, payload, 1526}, {0xC1, payload, 1526}
    };

    memset(payload, 0xFF, sizeof(payload));
    memcpy(bytes, version, 10);
    assert(car_frame_pack(bytes + 10, 1536, 0x0B, payload, 1526) == 1536);
    assert(car_frame_pack(bytes + 1546, 1536, 0xC1, payload, 1526) == 1536);

    expect(wanted, 3);
    for (unsigned int i = 0; i < sizeof(bytes); ++i) {
        car_frame_feed(&parser, bytes + i, 1, check_frame);
    }
    assert(!remaining && !parser.used && parser.frames_ok == 3);
    expect(wanted, 3);
    car_frame_feed(&parser, bytes, sizeof(bytes), check_frame);
    assert(!remaining && !parser.used && parser.frames_ok == 6);

    /* 半包期间遇到空读或参数错误，原来的残帧仍应保留。 */
    expect(wanted, 1);
    car_frame_feed(&parser, version, 9, check_frame);
    car_frame_feed(&parser, version + 9, 0, check_frame);
    car_frame_feed(&parser, NULL, 1, check_frame);
    car_frame_feed(&parser, version + 9, 1, NULL);
    assert(remaining == 1 && parser.used == 9);
    car_frame_feed(&parser, version + 9, 1, check_frame);
    assert(!remaining && !parser.used && parser.frames_ok == 7);
}

/*
 * 错帧恢复的判据来自 AC695 的 process_queue / process_frame。
 * 普通模式总长或校验错时逐字节找头。HiCar 的错误应答与整帧丢弃见 test_carplay.c。
 */
static void test_resync(void)
{
    struct car_frame_parser parser = {0};
    const struct expected_frame query = {0xA4, NULL, 0};
    const struct expected_frame mode = {0x08, hicar + 8, 1};
    const unsigned char noise[] = {0xFF, 0, 0xAC, 0xAC};
    unsigned char short_header[8] = {0xAC, 0x69, 9, 0};
    unsigned char long_header[8] = {0xAC, 0x69, 1, 6}; /* 1537 */
    unsigned char outer[20];

    /* 上批末尾的 AC 与下批开头的 69 组成帧头，前一个 AC 属于噪声。 */
    expect(&query, 1);
    car_frame_feed(&parser, noise, sizeof(noise), check_frame);
    car_frame_feed(&parser, version + 1, 9, check_frame);
    assert(!remaining && parser.resync_bytes == 3);
    expect(&mode, 1);
    car_frame_feed(&parser, short_header, sizeof(short_header), check_frame);
    car_frame_feed(&parser, long_header, sizeof(long_header), check_frame);
    car_frame_feed(&parser, hicar, sizeof(hicar), check_frame);
    assert(!remaining && parser.bad_lengths == 2 && parser.resync_bytes == 19);

    /* 载荷中嵌入完整的 A4 帧。修改 ID 但保留原校验，接收方应找回内层 A4。 */
    assert(car_frame_pack(outer, 20, 0xC1, version, 10) == 20);
    outer[4] = 1;
    expect(&query, 1);
    car_frame_feed(&parser, outer, 20, check_frame);
    assert(!remaining && parser.bad_checksums == 1 && parser.used == 2);

    /* ID 加 1，载荷长度减 1，累加和不变。内层 A4 必须随坏外帧一起丢弃。 */
    outer[6] = 9;
    expect(&mode, 1);
    car_frame_feed(&parser, outer, 20, check_frame);
    assert(remaining == 1 && parser.bad_payload_lengths == 1 && !parser.used);
    car_frame_feed(&parser, hicar, sizeof(hicar), check_frame);
    assert(!remaining && parser.frames_ok == 4);

    /* 接收时允许非零 ID，只要该字节也已计入校验。 */
    memcpy(outer, version, 10);
    outer[4] = 1;
    ++outer[8];
    expect(&query, 1);
    car_frame_feed(&parser, outer, 10, check_frame);
    assert(!remaining && parser.frames_ok == 5 && !parser.used);
}

void test_frame(void)
{
    test_pack_bounds();
    test_all_lengths();
    test_stream();
    test_resync();
}
