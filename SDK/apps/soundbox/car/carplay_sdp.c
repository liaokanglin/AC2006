/*
 * 只发布 iPhone 使用的本地 iAP2 服务。这里负责 SDP 记录和经典蓝牙 EIR，
 * RFCOMM 建链、通道收发和扫描开关由车机状态机管理。PC 验收直接使用下方
 * 同一份字节表和组包逻辑，只跳过与 BR67 链接脚本、ROM 有关的代码。
 */
#ifndef CARPLAY_HOST_TEST
#include "app_config.h"
#include "system/includes.h"
#endif

#if defined(CARPLAY_HOST_TEST) || TCFG_CARPLAY_ENABLE
#include "carplay.h"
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

/*
 * 与旧工程槽位 A 的 96 字节模板一致。SDP 多字节数值使用大端序，
 * 与车机 AC 69 串口帧的小端长度不同。两个 128 位字段共用 FF 常量，
 * 避免只改 ServiceClassIDList 却漏掉 BluetoothProfileDescriptorList。
 * 最后的两个 00 沿用 SDK 固定数组的填充，不计入 0x005b 的序列长度。
 */
const unsigned char cp_sdp_record[96] = {
    0x36, 0x00, 0x5b,
    /* 0x0000 服务记录句柄为 0x00010011，对应下面的链接段登记项。 */
    0x09, 0x00, 0x00, 0x0a, 0x00, 0x01, 0x00, 0x11,
    /* 0x0001 服务类别列表，偏移 18 开始写入本地服务 UUID。 */
    0x09, 0x00, 0x01, 0x36, 0x00, 0x11, 0x1c, CP_LOCAL_UUID_BYTES,
    /* 0x0004 协议描述列表，先 L2CAP，再 RFCOMM。偏移 53 是本地通道号。 */
    0x09, 0x00, 0x04, 0x36, 0x00, 0x0e,
    0x36, 0x00, 0x03, 0x19, 0x01, 0x00,
    0x36, 0x00, 0x05, 0x19, 0x00, 0x03, 0x08, CP_LOCAL_ID,
    /* 0x0009 配置文件描述列表，偏移 64 为相同的 UUID，版本 0x0100。 */
    0x09, 0x00, 0x09, 0x36, 0x00, 0x17, 0x36, 0x00, 0x14, 0x1c,
    CP_LOCAL_UUID_BYTES, 0x09, 0x01, 0x00,
    /* 0x0100 服务名为旧板使用的 JL_SPP。 */
    0x09, 0x01, 0x00, 0x25, 0x06, 0x4a, 0x4c, 0x5f, 0x53, 0x50, 0x50,
    0x00, 0x00
};

/* 服务表保持只读，蓝牙任务和控制器回调只读取此单字节发布标志。
 * 切换服务时先关闭扫描再变更标志，重新开扫描才会让控制器重建 EIR。 */
static volatile unsigned char cp_published;

#ifndef CARPLAY_HOST_TEST
/*
 * 对齐 BR67 的 apps/common/config/bt_profile_config.c。
 * btstack_v21_main 遍历 .sdp_record_item 段，按顺序读取占位指针、句柄、
 * 原始 SDP 数据指针。SDK 的字段类型是 u8 *，实际字节表放在只读区。
 */
const struct {
    void *offset_item;
    u32 service_record_handle;
    u8 *service_record;
} cp_sdp_record_item sec(.sdp_record_item) = {
    .offset_item = NULL,
    .service_record_handle = 0x00010011,
    .service_record = (u8 *)cp_sdp_record,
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
        return cp_published;
    }
    return sdp_record_filter(record);
}
#endif

/* 在 BT_STATUS_INIT_OK 之后覆盖协议栈的默认过滤器。尚未选中 CarPlay 时隐藏。 */
void cp_sdp_install(void)
{
    cp_published = 0;
#ifndef CARPLAY_HOST_TEST
    bt_profile_sdp_info_filter_handle_register(cp_sdp_filter);
#endif
}

/* 由车机任务在切换模式或蓝牙开关时调用，统一控制 SDP 和 EIR 两条发现路径。 */
void cp_sdp_publish(unsigned char enabled)
{
    cp_published = (enabled != 0);
}

/* 蓝牙退出时先停扫描再调用，恢复库的默认过滤器，下次栈初始化后重新安装。 */
void cp_sdp_uninstall(void)
{
    cp_published = 0;
#ifndef CARPLAY_HOST_TEST
    bt_profile_sdp_info_filter_handle_register(sdp_record_filter);
#endif
}

/*
 * 覆盖当前 BR67 btctrler.a 内的同名弱函数。控制器在本机名称之后传来
 * 可追加区域的起始地址，返回值是本次新增的字节数。此回调不可阻塞。
 * 这里仅追加 3 字节发射功率和 34 字节 UUID 列表，不写结束符，不覆盖名称。
 */
#ifndef CARPLAY_HOST_TEST
/* 禁止链接期内联，便于在最终 ELF 中确认控制器选中的是本工程的强实现。 */
__attribute__((noinline))
#endif
unsigned char add_data_2_eir(unsigned char *eir)
{
    unsigned int i;
    if (!cp_published || !eir) {
        return 0;
    }

    eir[0] = 2;
    eir[1] = 0x0a; /* Tx Power Level */
    eir[2] = 3;
    eir[3] = 1 + sizeof(cp_service_uuid) + sizeof(cp_local_uuid);
    eir[4] = 0x06; /* 128 位 UUID 的非完整列表，沿用 AC695 的类型值 */
    memcpy(eir + 5, cp_service_uuid, sizeof(cp_service_uuid));
    /* 旧代码的 apple_iap2_uuid_128_3 仅对第二个 UUID 做反序。 */
    for (i = 0; i < sizeof(cp_local_uuid); ++i) {
        eir[5 + sizeof(cp_service_uuid) + i] = cp_local_uuid[sizeof(cp_local_uuid) - 1 - i];
    }
    return 5 + sizeof(cp_service_uuid) + sizeof(cp_local_uuid);
}
#endif /* CARPLAY_HOST_TEST || TCFG_CARPLAY_ENABLE */
