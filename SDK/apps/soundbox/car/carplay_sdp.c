/*
 * 按 08 选择发布单通道服务或 HiCar 双通道服务。这里负责 SDP 记录和经典蓝牙 EIR，
 * RFCOMM 建链、通道收发和扫描开关由车机状态机管理。PC 验收直接使用下方
 * 同一份字节表和组包逻辑，只跳过与 BR67 链接脚本、ROM 有关的代码。
 */
#ifndef CARPLAY_HOST_TEST
#include "app_config.h"
#include "system/includes.h"
#endif

#if defined(CARPLAY_HOST_TEST) || TCFG_CARPLAY_ENABLE
#include "carplay.h"
#include "carplay_port.h"
#include <string.h>

/*
 * 保持 AC695 的 wifi_cp_aa_interface.c 的三种用途和字节序。
 * 模块接受入连时提供末字节 FF 的本地服务，向 iPhone 发起查询则用 FE。
 * 只有给海奇主控的 C0 和 EIR 的第一个 UUID 使用下面的 CarPlay 服务号。
 */
#define CP_IAP2_PREFIX \
    0x00, 0x00, 0x00, 0x00, 0xde, 0xca, 0xfa, 0xde, \
    0xde, 0xca, 0xde, 0xaf, 0xde, 0xca, 0xca
#define CP_LOCAL_UUID_BYTES CP_IAP2_PREFIX, 0xff

const unsigned char cp_local_uuid[16] = { CP_LOCAL_UUID_BYTES };
const unsigned char cp_phone_uuid[16] = { CP_IAP2_PREFIX, 0xfe };
const unsigned char cp_service_uuid[16] = {
    0xec, 0x88, 0x43, 0x48, 0xcd, 0x41, 0x40, 0xa2,
    0x97, 0x27, 0x57, 0x5d, 0x50, 0xbf, 0x1f, 0xd3
};

/* 对齐 AC695 的 Android_auto_uuid_128 和 carlife_service_uuid_128。
 * 两种模式从 SDP 到 EIR、C0 全部按下列字节顺序复制，不使用倒序备用表。 */
static const unsigned char android_auto_uuid[16] = {
    0x4d, 0xe1, 0x7a, 0x00, 0x52, 0xcb, 0x11, 0xe6,
    0xbd, 0xf4, 0x08, 0x00, 0x20, 0x0c, 0x9a, 0x66
};
static const unsigned char carlife_uuid[16] = {
    0xa4, 0x5b, 0xc7, 0xe5, 0xbb, 0x50, 0x49, 0x49,
    0x9d, 0xe1, 0xf7, 0x82, 0x99, 0xcf, 0x6d, 0x78
};

/* 保持旧机 FE35、FE36 的完整 128 位表示。SDP、EIR、主动查手机和
 * 通道上报都按同一字节序处理。不要写成短 UUID 或按首包内容猜服务。 */
#define HICAR_UUID_BYTES(low) \
    0x00, 0x00, 0xfe, low, 0x00, 0x00, 0x10, 0x00, \
    0x80, 0x00, 0x00, 0x80, 0x5f, 0x9b, 0x34, 0xfb
/* 6951 normal_service_uuid_128。复用 A 记录，不额外注册 SDK 默认 SPP。 */
static const unsigned char normal_uuid[16] = {
    0x00, 0x00, 0x11, 0x01, 0x00, 0x00, 0x10, 0x00,
    0x80, 0x00, 0x00, 0x80, 0x5f, 0x9b, 0x34, 0xfb
};
static const unsigned char hicar_fe35_uuid[16] = { HICAR_UUID_BYTES(0x35) };
static const unsigned char hicar_fe36_uuid[16] = { HICAR_UUID_BYTES(0x36) };

const unsigned char *cp_report_uuid(unsigned char mode, unsigned char ch)
{
    if (ch != CP_CH_A) {
        return mode == CP_MODE_HICAR && ch == CP_CH_B ? hicar_fe36_uuid : NULL;
    }
    switch (mode) {
    case CP_MODE_BT:           return normal_uuid;
    case CP_MODE_CARPLAY:      return cp_service_uuid;
    case CP_MODE_ANDROID_AUTO: return android_auto_uuid;
    case CP_MODE_CARLIFE:      return carlife_uuid;
    case CP_MODE_HICAR:        return hicar_fe35_uuid;
    default:                   return NULL;
    }
}

/*
 * 与旧工程槽位 A 的 96 字节模板一致。SDK 在栈启动时登记这块内存的地址，
 * 模式切换只替换其中两个字段，保持原有记录句柄和 RFCOMM 通道号不变。
 * SDP 多字节数值使用大端序，与车机 AC 69 串口帧的小端长度不同。
 * 最后的两个 00 沿用 SDK 固定数组的填充，不计入 0x005b 的序列长度。
 */
#define CP_CLASS_OFFSET   18
#define CP_PROFILE_OFFSET 64
/* A/B 使用相同的记录格式。模板一次写入两个 UUID 字段，避免将 FE36
 * 的服务类别换对了，协议描述中却残留 FE35 或苹果的 UUID。 */
#define CP_SDP_BYTES(handle, local_id, uuid) \
    0x36, 0x00, 0x5b, \
    /* 0x0000 服务记录句柄低字节为 11 或 12，对应下面的链接段登记项。 */ \
    0x09, 0x00, 0x00, 0x0a, 0x00, 0x01, 0x00, handle, \
    /* 0x0001 服务类别列表，偏移 18 开始写入本地服务 UUID。 */ \
    0x09, 0x00, 0x01, 0x36, 0x00, 0x11, 0x1c, uuid, \
    /* 0x0004 协议描述列表，先 L2CAP，再 RFCOMM。偏移 53 是本地通道号。 */ \
    0x09, 0x00, 0x04, 0x36, 0x00, 0x0e, \
    0x36, 0x00, 0x03, 0x19, 0x01, 0x00, \
    0x36, 0x00, 0x05, 0x19, 0x00, 0x03, 0x08, local_id, \
    /* 0x0009 配置文件描述列表，偏移 64 为相同的 UUID，版本 0x0100。 */ \
    0x09, 0x00, 0x09, 0x36, 0x00, 0x17, 0x36, 0x00, 0x14, 0x1c, \
    uuid, 0x09, 0x01, 0x00, \
    /* 0x0100 服务名为旧板使用的 JL_SPP。 */ \
    0x09, 0x01, 0x00, 0x25, 0x06, 0x4a, 0x4c, 0x5f, 0x53, 0x50, 0x50, \
    0x00, 0x00

unsigned char cp_sdp_record[96] = {
    CP_SDP_BYTES(0x11, CP_LOCAL_ID, CP_LOCAL_UUID_BYTES)
};
const unsigned char cp_sdp_record_b[96] = {
    CP_SDP_BYTES(0x12, CP_LOCAL_ID_B, HICAR_UUID_BYTES(0x36))
};

/* 这里记录已经发布的模式。切换期间主控选择可能已经改变，旧 BR 还在
 * 拆链，此时保持隐藏。控制器回调只对单次读取的模式组包，不拼接两种 UUID。 */
static volatile unsigned char cp_published = CP_SDP_HIDDEN;

unsigned char cp_sdp_mode(void)
{
    return cp_published;
}

#ifndef CARPLAY_HOST_TEST
/*
 * 对齐 BR67 的 apps/common/config/bt_profile_config.c。
 * btstack_v21_main 遍历 .sdp_record_item 段，按顺序读取占位指针、句柄、
 * 原始 SDP 数据指针。登记项只读，所指记录在 RAM 中保留一份。
 */
struct cp_record_item {
    void *offset_item;
    u32 service_record_handle;
    u8 *service_record;
};
const struct cp_record_item cp_sdp_record_item sec(.sdp_record_item) = {
    .offset_item = NULL,
    .service_record_handle = 0x00010011,
    .service_record = cp_sdp_record,
};

/* B 固定给 FE36，记录常驻只读区。SDK 的登记项沿用 u8 * 原型，实际不会修改。 */
const struct cp_record_item cp_sdp_record_item_b sec(.sdp_record_item) = {
    .offset_item = NULL,
    .service_record_handle = 0x00010012,
    .service_record = (u8 *)cp_sdp_record_b,
};

/*
 * 这两个符号没有配套公开头文件。当前 BR67 的 btstack_main.c.o 在初始化时
 * 把 sdp_record_filter 注册给同名 ROM 入口，回调参数指向记录字节而非登记项。
 * 更换协议栈版本时需重新核对函数原型。保留 SDK 对其他蓝牙服务的过滤规则。
 */
extern int sdp_record_filter(u8 *record);
extern void bt_profile_sdp_info_filter_handle_register(int (*filter)(u8 *record));

static int cp_sdp_filter(u8 *record)
{
    /* BR67 此回调中 1 放行、0 隐藏，和旧 user_define_sdp_info_filter 极性相反。 */
    if (record == cp_sdp_record) {
        return cp_published != CP_SDP_HIDDEN;
    }
    if (record == cp_sdp_record_b) {
        /* 两条记录共用一个发布标志，切出 HiCar 后立即隐藏 B。 */
        return cp_published == CP_MODE_HICAR;
    }
    return sdp_record_filter(record);
}
#endif

/* 在 BT_STATUS_INIT_OK 之后覆盖协议栈的默认过滤器。尚未选中投屏模式时隐藏。 */
void cp_sdp_install(void)
{
    cp_published = CP_SDP_HIDDEN;
#ifndef CARPLAY_HOST_TEST
    bt_profile_sdp_info_filter_handle_register(cp_sdp_filter);
#endif
}

/* 车机任务先关扫描，等旧手机断开后才切换 UUID。重复 02 或同模式恢复扫描
 * 无需改写正在使用的记录。实际切换时先隐藏，两个字段都更新后再放行。
 * BR67 的临界区只包含两次 16 字节复制，不在其中提交蓝牙命令或操作 UART。 */
void cp_sdp_publish(unsigned char mode)
{
    const unsigned char *local = (mode == CP_MODE_CARPLAY) ? cp_local_uuid : cp_report_uuid(mode, CP_CH_A);
    if (mode == cp_published) {
        /* 重复开蓝牙时不制造短暂的空档，以免恰好入队的建链通知丢失模式。 */
        return;
    }
    cp_published = CP_SDP_HIDDEN;
    if (!local) {
        return;
    }
    if (memcmp(cp_sdp_record + CP_CLASS_OFFSET, local, 16)) {
#ifndef CARPLAY_HOST_TEST
        local_irq_disable();
#endif
        memcpy(cp_sdp_record + CP_CLASS_OFFSET, local, 16);
        memcpy(cp_sdp_record + CP_PROFILE_OFFSET, local, 16);
#ifndef CARPLAY_HOST_TEST
        local_irq_enable();
#endif
    }
    cp_published = mode;
    cp_trace(mode, "SDP ready");
}

/* 蓝牙退出时先停扫描再调用，恢复库的默认过滤器，下次栈初始化后重新安装。 */
void cp_sdp_uninstall(void)
{
    cp_published = CP_SDP_HIDDEN;
#ifndef CARPLAY_HOST_TEST
    bt_profile_sdp_info_filter_handle_register(sdp_record_filter);
#endif
}

/*
 * 覆盖当前 BR67 btctrler.a 内的同名弱函数。控制器在本机名称之后传来
 * 可追加区域的起始地址，返回值是本次新增的字节数。此回调不可阻塞。
 * 追加 3 字节发射功率和 18 或 34 字节 UUID 列表，不写结束符，不覆盖名称。
 */
#ifndef CARPLAY_HOST_TEST
/* 禁止链接期内联，便于在最终 ELF 中确认控制器选中的是本工程的强实现。 */
__attribute__((noinline))
#endif
unsigned char add_data_2_eir(unsigned char *eir)
{
    unsigned int i;
    unsigned char mode = cp_published;
    const unsigned char *uuid = cp_report_uuid(mode, CP_CH_A);
    if (!uuid || !eir) {
        return 0;
    }

    eir[0] = 2;
    eir[1] = 0x0a; /* Tx Power Level */
    eir[2] = 3;
    if (mode == CP_MODE_BT) {
        /* 普通串口在 SDP 可查，旧 EIR 只追加功率字段。 */
        return 3;
    }
    eir[3] = 1 + sizeof(cp_service_uuid);
    eir[4] = 0x06; /* 128 位 UUID 的非完整列表，沿用 AC695 的类型值 */
    memcpy(eir + 5, uuid, sizeof(cp_service_uuid));
    if (mode == CP_MODE_HICAR) {
        /* AC695 依次填入正序 FE35、FE36。即使海奇先连 FE36，广播顺序也不变。 */
        eir[3] += sizeof(hicar_fe36_uuid);
        memcpy(eir + 5 + sizeof(hicar_fe35_uuid), hicar_fe36_uuid, sizeof(hicar_fe36_uuid));
        return 5 + sizeof(hicar_fe35_uuid) + sizeof(hicar_fe36_uuid);
    }
    if (mode != CP_MODE_CARPLAY) {
        /* 量产机两种安卓模式都只有一个 128 位 UUID，后续空间归控制器。 */
        return 5 + sizeof(cp_service_uuid);
    }
    eir[3] += sizeof(cp_local_uuid);
    /* 旧代码的 apple_iap2_uuid_128_3 仅对第二个 UUID 做反序。 */
    for (i = 0; i < sizeof(cp_local_uuid); ++i) {
        eir[5 + sizeof(cp_service_uuid) + i] = cp_local_uuid[sizeof(cp_local_uuid) - 1 - i];
    }
    return 5 + sizeof(cp_service_uuid) + sizeof(cp_local_uuid);
}
#endif /* CARPLAY_HOST_TEST || TCFG_CARPLAY_ENABLE */
