#ifdef SUPPORT_MS_EXTENSIONS
#pragma bss_seg(".lp_nfc_tag.data.bss")
#pragma data_seg(".lp_nfc_tag.data")
#pragma const_seg(".lp_nfc_tag.text.const")
#pragma code_seg(".lp_nfc_tag.text")
#endif
#include "includes.h"
#include "asm/power_interface.h"
#include "asm/lp_nfc_tag.h"
#include "app_config.h"

#define LOG_TAG_CONST       LP_NFC
#define LOG_TAG             "[LP_NFC]"
#define LOG_ERROR_ENABLE
#define LOG_DEBUG_ENABLE
#define LOG_INFO_ENABLE
#define LOG_DUMP_ENABLE
#define LOG_CLI_ENABLE
#include "debug.h"

#if TCFG_LP_NFC_TAG_ENABLE

#define JIELI_TAG_ID        0x00//制造商ID

#define TAG_UID0            JIELI_TAG_ID
#define TAG_UID1            0x00
#define TAG_UID2            0x00
#define TAG_UID3            0x00
#define TAG_UID4            0x00
#define TAG_UID5            0x00
#define TAG_UID6            0x00

#define TAG_BUF_SIZE        NFC_BUF_SIZE //取值36~256
#define TAG_CC2             ((TAG_BUF_SIZE - 32) / 8)

static u8 blank_tag_nfc_buf[TAG_BUF_SIZE] = {
    TAG_UID0, TAG_UID1, TAG_UID2,     0x00,
    TAG_UID3, TAG_UID4, TAG_UID5, TAG_UID6,
    0x00,     0x00,     0x00,     0x00,
    0xe1,     0x10,  TAG_CC2,     0x00,
    0x03,     0x00,     0xFE,     0x00,
};

extern const u8 *bt_get_mac_addr();
extern const char *bt_get_local_name();

//----------------------------------------------------------------
void lp_nfc_tag_set_uid(const u8 *bt_mac_get)
{
    u8 nfc_uid[7];
#if 0
    nfc_uid[0] = 0x77;
    nfc_uid[1] = 0x88;
    nfc_uid[2] = 0x99;
    nfc_uid[3] = 0xaa;
    nfc_uid[4] = 0xbb;
    nfc_uid[5] = 0xcc;
    nfc_uid[6] = 0xdd;
#else
    nfc_uid[0] = JIELI_TAG_ID;
    for (u32 i = 0; i < 6; i ++) {
        nfc_uid[1 + i] = bt_mac_get[i] + JL_RAND->R64L;
    }

#endif

    lp_nfc_set_uid(nfc_uid, 7);
}

void lp_nfc_tag_set_bt_mac_addr(const u8 *bt_mac_get)
{
    u8 bt_mac[6];
#if 0
    bt_mac[0] = 0x11;
    bt_mac[1] = 0x22;
    bt_mac[2] = 0x33;
    bt_mac[3] = 0x44;
    bt_mac[4] = 0x55;
    bt_mac[5] = 0x66;
#else
    memcpy(bt_mac, bt_mac_get, 6);
#endif

    lp_nfc_set_bt_mac_addr(bt_mac, 6);
}

void lp_nfc_tag_set_bt_name(const char *bt_name_get)
{
    const char *bt_name = NULL;
#if 0
    bt_name = " jl_nfc_bt_tag ";
#else
    bt_name = bt_name_get;
#endif

    lp_nfc_set_bt_name((char *)bt_name, strlen(bt_name));
    log_info("bt name :%s\r\n", bt_name);
}


void lp_nfc_jl_bt_tag_set_name(const char *bt_name, u8 set_only)
{
    lp_nfc_tag_set_bt_name(bt_name);
}


void lp_nfc_jl_bt_tag_set_mac(const u8 *bt_mac, u8 set_only)
{
    lp_nfc_tag_set_bt_mac_addr(bt_mac);

}

int lp_nfc_tag_save_buf(void)
{
    u8 *nfc_buf = lp_nfc_get_buf();
    int ret = syscfg_write(VM_LP_NFC_TAG_BUF_DATA, nfc_buf, NFC_BUF_SIZE);
    if (ret != NFC_BUF_SIZE) {
        return 1;
    }
    return 0;
}

void lp_nfc_tag_init(const struct lp_nfc_tag_platform_data *pdata)
{
    log_info("*****************  lp nfc tag init ****************");
    if (!pdata) {
        return;
    }

    u8 *nfc_buf = lp_nfc_get_buf();
    if (pdata->tag_type != JL_BT_TAG) {
        memcpy(nfc_buf, blank_tag_nfc_buf, NFC_BUF_SIZE);
    }

    int ret = syscfg_read(VM_LP_NFC_TAG_BUF_DATA, nfc_buf, NFC_BUF_SIZE);
    if (ret != NFC_BUF_SIZE) {
        if (pdata->tag_type == JL_BT_TAG) {
            lp_nfc_tag_set_bt_mac_addr(bt_get_mac_addr());
            lp_nfc_tag_set_bt_name(bt_get_local_name());
        }
        lp_nfc_tag_set_uid(bt_get_mac_addr());
        lp_nfc_tag_save_buf();
    }

    lp_nfc_init(pdata, lp_nfc_tag_save_buf);
}

#endif

