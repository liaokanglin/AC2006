/* 单独模拟板级 API。以下编号只用于断言，不能复制到实际板级配置。 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define CAR_BOARD_HOST_MOCK 1
#define TCFG_EQ_ENABLE 1
#define TCFG_APP_FM_EMITTER_EN 1
#define TCFG_APP_BT_EN 1
#define TCFG_APP_IIS_EN 1
#define TCFG_IIS_NODE_ENABLE 1
#define TCFG_IIS_RX_NODE_ENABLE 1
#define IO_GROUP_NUM 16
#define BIT(n) (1u << (n))
#define IO_PORT_SPILT(io) ((io) / IO_GROUP_NUM), BIT((io) % IO_GROUP_NUM)
#define CAR_BOARD_GPIO_MAP {{7,18,15,1},{8,19,1,0},{9,IO_PORTA_05,15,0},{10,IO_PORT_DP,15,0}}

enum {
    IO_PORTA_05 = 5, IO_PORTA_06, IO_PORT_DP, IO_PORT_DM,
    PORT_INPUT_FLOATING, PORT_OUTPUT_LOW, PORT_OUTPUT_HIGH, PORT_HIGHZ,
    APP_MSG_GOTO_MODE, MSG_FROM_APP, APP_MODE_IDLE, APP_MODE_IIS, APP_MODE_BT, APP_MODE_FM,
    TIMERx, GPTIMER_MODE_PWM, GPTIMER_ERR_INIT_FAIL = 255, OS_NO_ERR = 0
};

static int post_error, target, posts, resets;
static int os_taskq_post_type(const char *task, int source, int len, int *msg)
{
    assert(!strcmp(task, "app_core") && source == MSG_FROM_APP && len == 3);
    assert(msg[0] == APP_MSG_GOTO_MODE && msg[2] == 0);
    target = msg[1];
    ++posts;
    return post_error;
}
static void cpu_reset(void) { ++resets; }

typedef enum { EQ_MODE_CUSTOM = 6 } EQ_MODE;
static struct eq_seg_info { float gain; } eq[10];
static unsigned int sections = 10;
static int applied, eq_error;
static unsigned int eq_get_table_nsection(EQ_MODE mode)
{
    assert(mode == EQ_MODE_CUSTOM);
    return sections;
}
static struct eq_seg_info *eq_mode_get_seg(EQ_MODE mode, unsigned int index)
{
    assert(mode == EQ_MODE_CUSTOM && !index);
    return eq;
}
static int eq_mode_set(EQ_MODE mode) { applied = mode; return eq_error; }

static unsigned int freq, power, starts, stops;
static unsigned int fm_emitter_manage_get_fre(void) { return freq; }
static void fm_emitter_manage_start(void) { ++starts; }
static void fm_emitter_manage_stop(void) { ++stops; }
static void fm_emitter_manage_set_power(unsigned int p, unsigned int f) { assert(f == freq); power = p; }
static void fm_emitter_manage_set_fre(unsigned int f) { freq = f; }

static unsigned int now;
static int sample, reads, writes, level, mode, gpio_error;
static unsigned int sys_timer_get_ms(void) { return now; }
static int gpio_hw_port_pin_judge(int port, int pin) { return port == 1 && pin != 0; }
static int gpio_set_mode(int port, int pin, int m)
{
    assert(port == 1 && pin == BIT(2));
    mode = m;
    return gpio_error;
}
static int gpio_write(int io, int value)
{
    assert(io == 18);
    ++writes;
    level = value;
    return gpio_error;
}
static int gpio_read(int io) { assert(io == 18); ++reads; return sample; }

struct gptimer_config {
    struct { unsigned int freq, duty, port, pin; } pwm;
    unsigned int mode;
};
static unsigned int allocated, hz, duty, released, started;
static unsigned int gptimer_init(int id, const struct gptimer_config *cfg)
{
    assert(id == TIMERx && cfg->mode == GPTIMER_MODE_PWM && !cfg->pwm.duty);
    assert(cfg->pwm.port == 1 && cfg->pwm.pin == BIT(2));
    hz = cfg->pwm.freq;
    return allocated;
}
static unsigned int gptimer_start(unsigned int id)
{
    assert(id == allocated && mode == PORT_OUTPUT_LOW);
    ++started;
    return 0;
}
static unsigned int gptimer_set_pwm_duty(unsigned int id, unsigned int value)
{
    assert(id == allocated);
    duty = value;
    return 0;
}
static unsigned int gptimer_deinit(unsigned int id) { assert(id == allocated); ++released; return 0; }

#include "car_board.c"

static int count, reply, reason, tx_error;
int car_app_reply(unsigned char cmd, const unsigned char *data, unsigned short len)
{
    ++count;
    reply = cmd;
    if (cmd == MY_CMD_OK) {
        assert(!data && !len);
    } else if (cmd == MY_CMD_ERR) {
        assert(len == 1);
        reason = data[0];
    } else {
        assert(cmd == 0x32 && len == 2 && data[0] == 7 && data[1] == sample);
    }
    return tx_error;
}

/* expected 为 -1 时要求静默，0 为 OK，正数为 ERR 原因码。 */
static void check(unsigned char cmd, unsigned char *data, int len, int expected)
{
    count = 0;
    enum car_cmd_result result = car_board_command(cmd, data, len);
    assert(count == (expected >= 0));
    if (expected <= 0) {
        assert(result == CAR_CMD_MATCHED && (expected < 0 || reply == MY_CMD_OK));
    } else {
        assert(reply == MY_CMD_ERR && reason == expected);
        assert(result == (expected == 2 ? CAR_CMD_PENDING : CAR_CMD_BAD_ARGUMENT));
    }
}
#define CHECK(cmd, expected, ...) check(cmd, (unsigned char[]){__VA_ARGS__}, \
                                        sizeof((unsigned char[]){__VA_ARGS__}), expected)

int main(void)
{
    const int modes[] = { APP_MODE_IDLE, APP_MODE_IIS, APP_MODE_BT };
    for (int i = 0; i < 3; ++i) {
        CHECK(0x04, 0, i);
        assert(target == modes[i]);
    }
    CHECK(0x04, 2, 3);
    CHECK(0x04, 1, 4);
    post_error = -1;
    CHECK(0x04, 2, 2);
    tx_error = -1;
    post_error = 0;
    CHECK(0x04, 0, 0);
    assert(posts == 5);
    tx_error = 0;
    CHECK(0x07, 2, 1);
    check(0x09, NULL, 0, 2);
    assert(!resets);
    check(0x05, NULL, 0, -1);
    assert(resets == 1);

    CHECK(0xEC, 0, 5);
    CHECK(0xEC, 5, 7);
    CHECK(0xEC, 5, 6, 1, 2, 3, 4, 5, 6, 7, 8, 9);
    sections = 9;
    CHECK(0xEC, 2, 6, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
    assert(applied == 5 && !eq[0].gain);
    sections = 10;
    CHECK(0xEC, 0, 6, 128, 244, 255, 0, 1, 5, 11, 12, 13, 127);
    const int expected[] = {-12, -12, -1, 0, 1, 5, 11, 12, 12, 12};
    assert(applied == 6);
    for (int i = 0; i < 10; ++i) {
        assert(eq[i].gain == expected[i]);
    }
    eq_error = -1;
    CHECK(0xEC, 2, 1);

    CHECK(0xE3, 2, 1);
    assert(!starts);
    freq = 875;
    CHECK(0xE3, 0, 1);
    CHECK(0xE5, 0, 0xE8, 3);
    CHECK(0xE4, 0, 3);
    CHECK(0xE3, 0, 0);
    assert(starts == 1 && stops == 1 && freq == 1000 && power == 3);

    CHECK(0x30, 2, 99, 1);
    CHECK(0x30, 2, 9, 1);
    CHECK(0x30, 2, 10, 1);
    CHECK(0x30, 2, 8, 1);
    CHECK(0x30, 5, 7, 4);
    CHECK(0x31, -1, 7, 1);
    assert(!writes);
    CHECK(0x30, 0, 7, 1);
    assert(mode == PORT_OUTPUT_HIGH);
    CHECK(0x31, 0, 7, 1);
    assert(writes == 1 && level == 1);
    gpio_error = -1;
    CHECK(0x31, 2, 7, 0);
    CHECK(0x30, 2, 7, 1);
    gpio_error = 0;
    CHECK(0x31, -1, 7, 0);
    CHECK(0x30, 0, 7, 0);
    assert(mode == PORT_INPUT_FLOATING);
    count = 0;
    now = 99; car_board_poll();
    assert(!reads);
    now = 100; car_board_poll();
    assert(reads == 1 && count == 1 && reply == 0x32);
    now = 200; car_board_poll();
    assert(reads == 2 && count == 1);
    sample = 1; now = 300; car_board_poll();
    assert(count == 2);
    sample = -1; now = 400; car_board_poll();
    assert(count == 2);
    CHECK(0x30, 0, 7, 3);
    assert(mode == PORT_HIGHZ);
    now = 500; car_board_poll();
    assert(reads == 4);

    CHECK(0x30, 0, 7, 2);
    CHECK(0x33, 5, 7, 0, 0);
    CHECK(0x33, 5, 7, 1, 101);
    CHECK(0x33, 5, 7, 2, 10);
    CHECK(0x33, 2, 8, 0, 8);
    CHECK(0x33, 2, 7, 1, 50);
    allocated = GPTIMER_ERR_INIT_FAIL;
    CHECK(0x33, 2, 7, 0, 8);
    assert(!started && !released);
    allocated = 0;
    CHECK(0x33, -1, 7, 0, 8);
    CHECK(0x33, -1, 7, 1, 50);
    assert(started == 1 && hz == 8000 && duty == 5000);
    CHECK(0x33, -1, 7, 0, 2);
    assert(started == 2 && released == 1 && hz == 2000);
    CHECK(0x30, 0, 7, 0);
    assert(released == 2);
    puts("PASS: board commands");
    return 0;
}
