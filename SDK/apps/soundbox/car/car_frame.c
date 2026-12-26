#include "car_frame.h"
#include <string.h>

#define CAR_SYNC_FIRST    0xACu
#define CAR_SYNC_SECOND   0x69u
#define CAR_HEADER_SIZE   8u
#define CAR_CHECKSUM_SIZE 2u

/* 逐字节读写小端字段。接收帧头可以出现在任意偏移，不能假定地址已对齐。 */
static unsigned short read_le16(const unsigned char *bytes)
{
    return (unsigned short)(bytes[0] | ((unsigned int)bytes[1] << 8));
}

static void write_le16(unsigned char *bytes, unsigned short value)
{
    bytes[0] = (unsigned char)value;
    bytes[1] = (unsigned char)(value >> 8);
}

/*
 * 与 AC695 的 gx_ble_hid_pack_frame 相同，从 AC 开始逐字节累加。
 * 传入的是含末尾两个校验字节的整帧长度，这两个字节本身不参与计算。
 */
static unsigned short frame_checksum(const unsigned char *frame, unsigned short size)
{
    unsigned int sum = 0;
    unsigned short i;

    for (i = 0; i < size - CAR_CHECKSUM_SIZE; ++i) {
        sum += frame[i];
    }
    return (unsigned short)(sum & 0xFFFFu);
}

/* 组包只负责构造线上字节，不访问 UART，也不决定命令是否需要回 ACK。 */
unsigned short car_frame_pack(unsigned char *out, unsigned short capacity,
                              unsigned char cmd, const unsigned char *payload,
                              unsigned short payload_len)
{
    unsigned short size;

    /* 先限载荷长度再做加法，防止超长参数在转换为 16 位总长时回绕。 */
    if (!out || (payload_len && !payload) || payload_len > CAR_FRAME_MAX_PAYLOAD) {
        return 0;
    }
    size = (unsigned short)(payload_len + CAR_FRAME_OVERHEAD);
    if (size > capacity) {
        return 0;
    }

    /* 先放载荷再写头，允许调用者在同一发送缓冲中原地补帧头。 */
    if (payload_len) {
        memmove(out + CAR_HEADER_SIZE, payload, payload_len);
    }
    out[0] = CAR_SYNC_FIRST;
    out[1] = CAR_SYNC_SECOND;
    write_le16(out + 2, size);
    out[4] = 0;
    out[5] = cmd;
    write_le16(out + 6, payload_len);
    write_le16(out + size - CAR_CHECKSUM_SIZE, frame_checksum(out, size));
    return size;
}

/*
 * 按 AC695 的 process_queue 和 process_frame 顺序检查。
 * offset 以前的字节已处理完毕。搜索中只移动偏移量，每批最多搬一次残帧，
 * 避免收到一串噪声时每跳过一个字节就移动整个缓冲区。
 */
static void parse_available(struct car_frame_parser *parser, car_frame_handler on_frame)
{
    unsigned short offset = 0;

    while (offset + CAR_HEADER_SIZE <= parser->used) {
        const unsigned char *frame = parser->buffer + offset;
        unsigned short size;
        unsigned short payload_len;

        /*
         * 先核对同步字和整帧长度。8 字节头加 2 字节校验至少占 10 字节，
         * 旧代码最终也无法分发总长为 8 或 9 的帧，这里在读校验前就拒绝。
         */
        if (frame[0] != CAR_SYNC_FIRST || frame[1] != CAR_SYNC_SECOND) {
            ++offset;
            ++parser->resync_bytes;
            continue;
        }
        size = read_le16(frame + 2);
        if (size < CAR_FRAME_OVERHEAD || size > CAR_FRAME_MAX_SIZE) {
            ++parser->bad_lengths;
            ++offset;
            ++parser->resync_bytes;
            continue;
        }
        if (parser->used - offset < size) {
            /* 总长可信但本批未收齐。载荷中也能出现 AC 69，不可提前拆包。 */
            break;
        }

        payload_len = read_le16(frame + 6);
        if (frame_checksum(frame, size) != read_le16(frame + size - CAR_CHECKSUM_SIZE)) {
            ++parser->bad_checksums;
            /* 先处理当前坏帧，不能等整批收完再报错，否则后一帧可能已切换模式。 */
            if (parser->on_bad_checksum && parser->on_bad_checksum(size, payload_len)) {
                offset += size;
                continue;
            }
            /* 总长也可能已损坏，逐字节找回被错误长度覆盖的下一帧。 */
            ++offset;
            ++parser->resync_bytes;
            continue;
        }

        /*
         * 走到这里总长和校验均通过。若载荷长度单独出错，旧代码会丢弃
         * 整帧，不在载荷内部扫描同步字，也不向主控发送错误帧。
         */
        if (payload_len != size - CAR_FRAME_OVERHEAD) {
            ++parser->bad_payload_lengths;
        } else {
            ++parser->frames_ok;
            on_frame(frame[5], frame + CAR_HEADER_SIZE, payload_len);
        }
        offset += size;
    }

    /* 未收齐的头或半帧保留在缓冲区起点，下次 UART 收数继续拼接。 */
    if (offset) {
        parser->used -= offset;
        if (parser->used) {
            memmove(parser->buffer, parser->buffer + offset, parser->used);
        }
    }
}

/* 按剩余空间分批复制。即使一次读到多份满长报文，也不会覆盖尚未解析的字节。 */
void car_frame_feed(struct car_frame_parser *parser, const unsigned char *data,
                    unsigned short len, car_frame_handler on_frame)
{
    if (!parser || !data || !on_frame) {
        return;
    }
    while (len) {
        /*
         * 缓冲区大小等于协议允许的最大总长。填满时任一合法长度都已收齐，
         * parse_available 至少会消费一个字节，因此下轮始终有可写空间。
         */
        unsigned short count = CAR_FRAME_MAX_SIZE - parser->used;
        if (count > len) {
            count = len;
        }
        memcpy(parser->buffer + parser->used, data, count);
        parser->used += count;
        data += count;
        len -= count;
        parse_available(parser, on_frame);
    }
}
