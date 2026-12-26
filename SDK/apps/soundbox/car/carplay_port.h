#ifndef CARPLAY_PORT_H
#define CARPLAY_PORT_H

/* 与旧板的 MAC 和开机策略分开分配 VM 编号，不沿用 BR23 的系统配置号。
 * 使用定长字节字段避免对齐及大小端问题，今后变更布局需同步更新版本。 */
struct cp_settings {
    unsigned char version;
    unsigned char opened;
    unsigned char auto_connect;
    unsigned char mac[6];
};

/* BR67 相关的时间、互斥和持久化集中于适配层，便于 PC 上用可控时钟验收。 */
/* 初始化和 VM 读写均约定成功返回 0，短读或版本不兼容时使用默认值。 */
int cp_port_init(void);
void cp_lock(void);
void cp_unlock(void);
void cp_notify(void);
/* 仅由车机任务记录低频状态变化，禁止将手机地址和投屏载荷写入调试日志。 */
void cp_trace(unsigned char mode, const char *event);
unsigned int cp_now(void);
int cp_load(struct cp_settings *settings);
int cp_save(const struct cp_settings *settings);
int cp_soft_reset(void);
unsigned char cp_company(const unsigned char *addr);
/* 参数是已补零的 32 字节可写缓冲。返回 1 表示 VM 写入并更新本机名。 */
int bt_modify_name(unsigned char *new_name);
/* 已识别的安卓手机才申请经典 HID，不参与 BLE 通知及 RFCOMM。 */
void cp_android_hid(const unsigned char *addr);
void cp_read_name(const unsigned char *addr);

/* 扫描和寻呼是两件事。scan 同时设置可发现和可连接，page 按指定地址主动寻呼。 */
/* 两个控制命令都入队才算成功。失败时业务层保留目标，稍后按原顺序重试。 */
int cp_scan(unsigned char enabled);
/* 通过任务队列复制 3 个字参数，禁止传递业务任务栈上的地址。 */
typedef void (*cp_bt_callback)(unsigned int, unsigned int, unsigned int);
int cp_queue_bt(cp_bt_callback callback, unsigned int generation, unsigned int lo, unsigned int hi);
int cp_page(const unsigned char *addr);
void cp_cancel_page(void);
/* 断开及删除记录返回 1 表示命令队列暂忙，0 表示已提交，负数为其他错误。 */
int cp_drop_br(void);
int cp_delete_bonds(void);

#endif /* CARPLAY_PORT_H */
