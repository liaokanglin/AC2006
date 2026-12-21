#ifndef __LP_NFC_TAG_H__
#define __LP_NFC_TAG_H__

#include "typedef.h"

#define NFC_BUF_SIZE        256 //取值36~256

#define CUSTOM_TAG  1//自定义标签，可读写
#define JL_BT_TAG   2//杰理蓝牙标签，只可读

struct lp_nfc_tag_platform_data {
    u8 uid[7];
    u8 tx_io;
    u8 rx_io;
    u8 gain_cfg0: 4;//增益配置0
    u8 gain_cfg1: 4;//增益配置1
    u8 bf_cfg: 3;//ATQ-A响应的bit1~5的防冲突值(只有其中1个bit为1)
    u8 cur_trim_cfg0: 5;//电流校准配置0
    u8 cur_trim_cfg1: 5;//电流校准配置1
    u8 rx_io_mode: 1;//RX 数字or模拟选择
    u8 op_mode: 2;//nfc operat mode
    u8 pause_cfg: 4;//pause dect cfg 滤波时间单位是一个lpnfc_clk周期，用于过滤载波的低脉冲信号
    u8 idle_timeout_time: 4;//空闲超时时间，单位s
    u8 tag_type: 2;//标签类型，0:杰理蓝牙标签(只可读)， 1:空白标签(可读写)
    u8 ctl_wkup_cyc_sel: 3;//检测到主机的灵敏度
    u8 ctl_invalid_cyc_sel: 3;//模拟稳定需要的时间周期的选择：2^(2 + x) 个 nfc_clk
    u8 ctl_valid_time;//单位ms,时间要大于invalid_cyc
    u8 ctl_scan_time;//扫描时间:单位10ms
    u8 sf_keep;//关机保持nfc
};

#define LP_NFC_TAG_PLATFORM_DATA_BEGIN(data) \
	static const struct lp_nfc_tag_platform_data data = {


//以下为SDK隐藏配置，用户不能随意更改
#define LP_NFC_TAG_PLATFORM_DATA_END() \
    .gain_cfg0 = 0b0100, \
    .gain_cfg1 = 0b0100, \
    .bf_cfg = 0b010, \
    .cur_trim_cfg0 = 0, \
    .cur_trim_cfg1 = 0, \
    .op_mode = 0b00, \
    .pause_cfg = 0b0010, \
    .idle_timeout_time = 3, \
    .ctl_invalid_cyc_sel = 0b011, \
    .ctl_valid_time = 5, \
    .ctl_scan_time = 1, \
};

//---------------------寄存器修改--------------------------------
//清寄存器
#define LPNFC_CON0_CLEAR()              (JL_NFC->CON0 = 0)
#define LPNFC_CON1_CLEAR()              (JL_NFC->CON1 = 0)
#define LPNFC_CON2_CLEAR()              (JL_NFC->CON2 = 0)
#define LPNFC_CON3_CLEAR()              (JL_NFC->CON3 = 0)

#define LPNFC_BUF0_GET()                (JL_NFC->BUF0)
#define LPNFC_BUF1_GET()                (JL_NFC->BUF1)
#define LPNFC_BUF2_GET()                (JL_NFC->BUF2)
#define LPNFC_BUF3_GET()                (JL_NFC->BUF3)
#define LPNFC_BUF0_SET(x)               (JL_NFC->BUF0 = (x))
#define LPNFC_BUF1_SET(x)               (JL_NFC->BUF1 = (x))
#define LPNFC_BUF2_SET(x)               (JL_NFC->BUF2 = (x))
#define LPNFC_BUF3_SET(x)               (JL_NFC->BUF3 = (x))
#define LPNFC_BUF0_CLEAR()              (JL_NFC->BUF0 = 0)
#define LPNFC_BUF1_CLEAR()              (JL_NFC->BUF1 = 0)
#define LPNFC_BUF2_CLEAR()              (JL_NFC->BUF2 = 0)
#define LPNFC_BUF3_CLEAR()              (JL_NFC->BUF3 = 0)


//电流trim cfg0 (gain 增益)
#define LPNFC_CUR_TRIM_CFG0(x)          (SFR(JL_NFC->CON1, 8, 5, ((x) & 0x1f)))

//电流trim cfg1 (level)
#define LPNFC_CUR_TRIM_CFG1(x)          (SFR(JL_NFC->CON1, 13, 5, ((x) & 0x1f)))

//RX_IO 数字 or 模拟 选择
#define LPNFC_RX_IO_MODE_ENABLE(x)      (SFR(JL_NFC->CON1, 21, 1, (!!(x))))

//TX IO 数字 or 模拟 选择
#define LPNFC_TX_IO_MODE_ENABLE(x)      (SFR(JL_NFC->CON1, 22, 1, (!!(x))))

//ACK EN
#define LPNFC_ALL_IDLE_ENABLE(x)        (SFR(JL_NFC->CON1, 26, 1, (!!(x))))

//HYS EN
//#define LPNFC_HYS_ENABLE(x)             (SFR(JL_NFC->CON1, 27, 1, (!!(x))))

//载波长度阈值设置
#define LPNFC_ST_TH0_VAL(x)             (SFR(JL_NFC->CON2, 0, 8, ((x) & 0xff)))
#define LPNFC_ST_TH1_VAL(x)             (SFR(JL_NFC->CON2, 8, 8, ((x) & 0xff)))
#define LPNFC_ST_TH2_VAL(x)             (SFR(JL_NFC->CON2, 16, 8, ((x) & 0xff)))
#define LPNFC_ST_TH3_VAL(x)             (SFR(JL_NFC->CON2, 24, 8, ((x) & 0xff)))

//应答超时时间设置，要求大于30
#define LPNFC_PICC_ACK_TIMEOUT_CFG(x)   (SFR(JL_NFC->CON3, 0, 8, ((x) & 0xff)))

//NFC 操作模式
//0b00: amp always work
//0b01: amp work when transmit enable
//0b1x: amp work when load enable
#define LPNFC_OP_MODE_CFG(x)            (SFR(JL_NFC->CON0, 2, 2, ((x) & 0x3)))

//串联级别, 即UID长度
//0b00: CL1 支持4byte UID
//0b01: CL2 支持7byte UID
//0b10: CL3 支持10byte UID
//0b11: reserved
#define LPNFC_CL_LEVEL_CFG(x)           (SFR(JL_NFC->CON0, 4, 2, ((x) & 0x3)))

//ATQ-A响应的bit1~5的防冲突值(只有其中1个bit为1)
//0b000: 00001
//0b001: 00010
//0b010: 00100
//0b011: 01000
//0b100: 10000
//0b1xx: reserved
#define LPNFC_BF_CFG(x)                 (SFR(JL_NFC->CON0, 6, 3, ((x) & 0x7)))

//暂停检测配置，即滤波时间，单位是一个lpnfc_clk周期，用于过滤载波的低脉冲信号
#define LPNFC_PAUSE_DECT_CFG(x)         (SFR(JL_NFC->CON0, 12, 4, ((x) & 0xf)))

//nfc模块时钟源选择
//0: sys clk
//1: rc clk
#define LPNFC_CLK_SEL(x)                (SFR(JL_NFC->CON0, 24, 1, (!!(x))))

//nfc REQA中断
#define LPNFC_INI_IE_ENABLE(x)          (SFR(JL_NFC->CON0, 9, 1, (!!(x))))
#define LPNFC_INI_PENDING_IS()          (JL_NFC->CON0 & BIT(27))
#define LPNFC_INI_PENDING_CLEAR()       (JL_NFC->CON0 |= BIT(26))

//nfc read中断
#define LPNFC_RDC_IE_ENABLE(x)          (SFR(JL_NFC->CON0, 10, 1, (!!(x))))
#define LPNFC_RDC_PENDING_IS()          (JL_NFC->CON0 & BIT(29))
#define LPNFC_RDC_PENDING_CLEAR()       (JL_NFC->CON0 |= BIT(28))

//nfc write中断
#define LPNFC_WRC_IE_ENABLE(x)          (SFR(JL_NFC->CON0, 11, 1, (!!(x))))
#define LPNFC_WRC_PENDING_IS()          (JL_NFC->CON0 & BIT(31))
#define LPNFC_WRC_PENDING_CLEAR()       (JL_NFC->CON0 |= BIT(30))

//nfc 分析读写命令后，回ACK/NACK
#define LPNFC_RSP_ACK()                 (JL_NFC->CON0 |= BIT(1))
#define LPNFC_RSP_NACK()                (JL_NFC->CON0 &= ~BIT(1))

//增益配置
//0b00xx: floating
//ob01xx: bypass
//ob10xx: amplifier0, 此时 xx有效:增益挡位
//ob11xx: amplifier1, 此时 xx有效:增益挡位
#define LPNFC_GAIN_CFG0(x)              (SFR(JL_NFC->CON1, 0, 4, ((x) & 0xf)))
#define LPNFC_GAIN_CFG1(x)              (SFR(JL_NFC->CON1, 4, 4, ((x) & 0xf)))

//RX IO 0.9V 低功耗模式选择
#define LPNFC_RX_LP_MODE(x)             (SFR(JL_NFC->CON1, 24, 2, ((!(x)) + 1)))

//模块开关
#define LPNFC_ENABLE(x)                 (SFR(JL_NFC->CON0, 0, 1, (!!(x))))

#define LPNFC_IS_ENABLE()               (JL_NFC->CON0 & BIT(0))

/*******************************  低功耗相关  ********************************/

//清寄存器
#define LPNFC_CTL_CON0_CLEAR()          (P3_NFC_CON0 = 0)
#define LPNFC_CTL_CON1_CLEAR()          (P3_NFC_CON1 = 0)
#define LPNFC_CTL_CON2_CLEAR()          (P3_NFC_CON2 = 0)
#define LPNFC_CTL_CON3_CLEAR()          (P3_NFC_CON3 = 0)

//可理解为唤醒的灵敏度: 2^(5 + x) 个13.56MHz的载波周期 = 2^(5+x) * 73.7ns
//0b000 : 32 个13.56MHz的载波周期(32 * 73.7ns)
//0b001 : 64 个13.56MHz的载波周期(64 * 73.7ns)
//0b010 : 128个13.56MHz的载波周期(128* 73.7ns)
//0b011 : 256个13.56MHz的载波周期(256* 73.7ns)
//0b100 : 512个13.56MHz的载波周期(512* 73.7ns)
//0b1xx : reserved
#define LPNFC_CTL_WKUP_CYC_SEL(x)       (SFR(P3_NFC_CON0, 5, 3, ((x) & 0x7)))

//nfc clk sel:
//0b00 : wclk
//0b01 : osl_clk
//0b10 : strc32k
//0b11 : test_clk
#define LPNFC_CTL_CLK_SEL(x)            (SFR(P3_NFC_CON3, 0, 2, ((x) & 0x3)))

//模拟稳定需要的时间周期的选择：2^(2 + x) 个 nfc_clk
//0b000 : 4  * nfc_clk
//0b001 : 8  * nfc_clk
//0b010 : 16 * nfc_clk
//0b011 : 32 * nfc_clk
//0b100 : 64 * nfc_clk
//0b101 : 128* nfc_clk
//0b110 : 256* nfc_clk
//0b111 : 512* nfc_clk
#define LPNFC_CTL_INVALID_CYC_SEL(x)    (SFR(P3_NFC_CON0, 2, 3, ((x) & 0x7)))

//P33_NFC工作的总时间，它包括invalid_cyc，所以该时间要大于invalid_cyc
//比如周期时间设10ms, 则公式：10 * 1000 / (1000 / 200) = 10 * 200 = 10 * 200K / 1000
#define LPNFC_CTL_VALID_CYC(x)          {SFR(P3_NFC_CON1, 0, 8, ((x) & 0xff)); SFR(P3_NFC_CON2, 0, 4, (((x) >> 8) & 0xf));}

//flt en
#define LPNFC_CTL_FLT_ENABLE(x)         (SFR(P3_NFC_CON3, 2, 1, (!!(x))))

//wkup en, 如果检测到主机就会起唤醒中断
#define LPNFC_CTL_WKUP_ENABLE(x)        (SFR(P3_NFC_CON3, 3, 1, (!!(x))))

//clr pnd
#define LPNFC_CTL_WKUP_PND_CLR()        (SFR(P3_NFC_CON3, 6, 1, 1))

//RX IO ANA sel
#define LPNFC_CTL_RX_LP_MODE(x)         (SFR(P3_NFC_CON0, 1, 1, (!(x))))

//p33_nfc_ctl 模块开关
#define LPNFC_CTL_ENABLE(x)             (SFR(P3_NFC_CON0, 0, 1, (!!(x))))
#define LPNFC_CTL_IS_ENABLE()           (P3_NFC_CON0 & BIT(0))

//可以p3_timer硬件触发start，也可以软件主动触发start
#define LPNFC_CTL_START(x)              (SFR(P3_NFC_CON3, 5, 1, (!!(x))))

//允许lp_tmr2 kst定时启动nfc
#define LPNFC_CTL_TMR2_KST_EN(x)        (SFR(P3_NFC_CON3, 4, 1, (!!(x))))

#define P3_LP_TMR2_PND_CLR		BIT(6)
#define P3_LP_TMR2_WKUP_CLR		BIT(4)


//-----------------------对外函数----------------------------------------
void lp_nfc_tag_set_uid(const u8 *bt_mac_get);
void lp_nfc_tag_set_bt_mac_addr(const u8 *bt_mac_get);
void lp_nfc_tag_set_bt_name(const char *bt_name_get);
void lp_nfc_tag_init(const struct lp_nfc_tag_platform_data *pdata);
int lp_nfc_tag_save_buf(void);

void lp_nfc_jl_bt_tag_set_name(const char *bt_name, u8 set_only);

void lp_nfc_jl_bt_tag_set_mac(const u8 *bt_mac, u8 set_only);

u8 *lp_nfc_get_buf(void);
void lp_nfc_set_uid(u8 *uid, u8 len);
void lp_nfc_set_bt_mac_addr(u8 *mac, u8 len);
void lp_nfc_set_bt_name(char *name, u8 len);
int lp_nfc_buf_init(u32 tag_type);
void lp_nfc_lowpower_enter(u32 lowpwr_mode);
void lp_nfc_lowpower_exit(u32 lowpwr_mode);
void lp_nfc_enable(void);
void lp_nfc_disable(void);
u32 lp_nfc_is_sf_keep(void);
void lp_nfc_init(const struct lp_nfc_tag_platform_data *pdata, void *arg);
#endif


