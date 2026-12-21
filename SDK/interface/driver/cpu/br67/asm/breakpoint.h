#ifndef __BREAKPOINT_H__
#define __BREAKPOINT_H__

#include "typedef.h"

#define BREAKPOINT_MAX_NUM                  32

/* --------------------------------------------------------------------------*/
/**
 * @brief 断点结构体信息
 */
/* ----------------------------------------------------------------------------*/
enum BREAKPOINT_MODE {
    BREAKPOINT_INSERT_MODE = 0,  		//插入模式
    BREAKPOINT_NORMAL_SKIP_MODE,  		//普通函数替换模式
    BREAKPOINT_INTERRUPT_SKIP_MODE,  	//中断函数替换模式
    BREAKPOINT_PART_REWRITE_MODE,  		//函数内部语句部分重写模式
    BREAKPOINT_CHILD_MODE,  			//子断点入口
};

typedef struct breakpoint_settings {
    u32 mode;                       //0:插入模式，1:跳转模式
    union {
        struct {
            void *target_addr;      //替换断点位置
            void *rewrite_fun;      		//替换处理函数
        };
        struct {
            void *insert_target_addr;   //插入断点位置
            void *insert_fun;      		//插入处理函数
        };
        struct {
            void *part_rewrite_target_addr;     //函数部分重写断点位置
            void *part_rewrite_fun;      		//函数部分重写处理函数
            void *part_rewrite_fun_return_addr; //函数部分重写返回地址
        };
        struct {
            struct breakpoint_settings *child;
            u32 child_item_num;
        };
    };
} BP_ST;

struct breakpoint_handle {
    BP_ST *bp_table;
    u8 bp_num;
};

extern const BP_ST break_point_table[BREAKPOINT_MAX_NUM];

// 这两个宏的值跟断点中断函数有关
#define INSERT_OR_PART_REWRITE_REG_SP_OFFSET             (5)  // 改写寄存器的栈偏移，sp加上该偏移会得到进入断点后r0所保存在栈中的位置
#define INSERT_OR_PART_REWRITE_SP_OFFSET                 (21) // 改写栈内存的栈偏移, sp加上该偏移会得到进入断点前的sp指针值

// 重写指定r寄存器的值
// mode: 断点的类型
// sp: PUSP_REG2SP() 宏获取的sp值
// Rx: 是需要改写的寄存器序号，r0~r15对于0~15
// rewrite_val: 是需要重写的Rx值
// 如 REWRITE_Rx_REG(BREAKPOINT_PART_REWRITE_MODE, sp, 2, 0x55aa) 表示部分重写类型的断点将r2寄存器的值重写为0x55aa, 即r2=0x55aa
#define REWRITE_Rx_REG(mode, sp, Rx, rewrite_val) \
    _Static_assert(((mode) == BREAKPOINT_INSERT_MODE) || ((mode) == BREAKPOINT_PART_REWRITE_MODE), "err: breakpoint mode err, unsupport other mode !!!\n"); \
    _Static_assert((Rx) <= 15, "err: breakpoint Rx err, unsupport Rx > 15 !!!\n"); \
    sp[INSERT_OR_PART_REWRITE_REG_SP_OFFSET + Rx] = rewrite_val; \


// 获取指定r寄存器的值. 可实现获取出来然后执行位操作，可以只改写r寄存器的特定bit；以及实现获取局部变量的值
// 参数同REWRITE_Rx_REG
#define GET_Rx_REG_VAL(mode, sp, Rx) \
    sp[INSERT_OR_PART_REWRITE_REG_SP_OFFSET + Rx]; \
    _Static_assert(((mode) == BREAKPOINT_INSERT_MODE) || ((mode) == BREAKPOINT_PART_REWRITE_MODE), "err: breakpoint mode err, unsupport other mode !!!\n"); \
    _Static_assert((Rx) <= 15, "err: breakpoint Rx err, unsupport Rx > 15 !!!\n"); \

// 重写指定栈内存的值
// mode: 断点的类型
// sp: PUSP_REG2SP() 宏获取的sp值
// type: 要重写的栈内存大小，如b[sp]表示大小为u8类型，h[sp]表示大小为u16类型, [sp]表示大小为u32类型
// offset: 表示栈内存的偏移，如[sp + 4]则偏移为4, [sp + 12]则偏移为12
// rewrite_val: 是需要重写的栈内存值
// 如 REWRITE_SP_VAL(BREAKPOINT_PART_REWRITE_MODE, sp, u16, 2, 0x55aa) 表示部分重写类型的断点将栈内存偏移2的u16类型数据重写为0x55aa，即h[sp + 2] = 0x55aa
#define REWRITE_SP_VAL(mode, sp, type, offset, rewrite_val) \
    _Static_assert(((mode) == BREAKPOINT_INSERT_MODE) || ((mode) == BREAKPOINT_PART_REWRITE_MODE), "err: breakpoint mode err, unsupport other mode !!!\n"); \
    *((type *)&(((u8 *)sp)[(INSERT_OR_PART_REWRITE_SP_OFFSET * sizeof(void *)) + offset])) = (type)rewrite_val; \


#define PUSP_REG2SP(tmp_sp) \
    __asm__ volatile("[--sp] = {rets}"); \
    __asm__ volatile("%0 = sp + 4;" : "=r"(tmp_sp));     // 额外的 4 是进入每个重写的函数后都需要保存的rets

#define POP_SP2REG() \
    __asm__ volatile("{pc} = [sp++]"); \

// 用于定义需要读改局部变量的断点函数
// func 默认被定义为 void func(void)
// 默认给用户函数传入 u32 *sp 参数
// 注：func函数内不能有除了u32 *sp之外的局部变量，__bp_func则不受限制,且__bp_func必需非内联
#define BP_PART_REWRITE_FUNC_DEF(func)            \
    static _NOINLINE_ void __bp_##func (u32 *sp); \
    void _NORETURN_ func (void) \
    {                           \
        u32 *sp;                \
        PUSP_REG2SP(sp);        \
        __bp_##func(sp);          \
        POP_SP2REG();           \
    }                           \
    static _NOINLINE_ void __bp_##func (u32 *sp)

/* ---------------------------------------------------------------------------- */
/**
 * @brief 断点函数初始化
 *
 * @param bp_table: 断点列表
 * @param bp_num: 断点数目
 *
 * @return
 */
/* ---------------------------------------------------------------------------- */
int breakpoint_init(void);

void breakpoint_reg_modify(BP_ST *old_bp, BP_ST *new_bp);

#endif /* #ifndef __BREAKPOINT_H__ */
