/*
 * lea_rx.c
 *
 * APP_MODE_LEA_RX - Auracast 接收端模式（受控：杰理之家rcsp触发进入/BASS触发进入；按键/删除音源/手机蓝牙播歌能量检测退出）
 * 作用：
 *  - 防止在作为接收端接收广播时，切换为本地播放、PC模式启动音源播放导致与接收音源逻辑产生冲突
 *  - 因此新增一个蓝牙模式下的子模式，与本地模式、PC模式对立
 *
   条件：
    -当RCSP_ADV_SINK或TCFG_BASS_EN打开时，LEA_RX开启
    -需开启蓝牙后台、RCSP第三方的杰理之家、LE_AUDIO接收端使能
 *
 * 规则：
 *  - 开启LEA_RX后，不影响原先按键双击进入广播音箱模式流程，不会进入LEA_RX。但是经过适配和测试，两个流程之间可以互相中断（按键开广播时自动扫描连接）。
 *  - 调用 app_lea_rx_request_enter_from_app() 进入lea_rx 模式，之后根据调用函数的来源来进行不同的处理。
 */

#include "system/includes.h"
#include "app_action.h"
#include "app_main.h"
#include "default_event_handler.h"
#include "tone_player.h"
#include "app_tone.h"
#include "le_audio_common.h"
#include "wireless_trans.h"
#include "soundbox.h"
#include "lea_rx_mode.h"

#include "rcsp_auracast.h"
#include "le_audio_stream.h"
#include "le_audio_player.h"

#if (TCFG_APP_LEA_RX_MODE_EN)

/* request flag / prev mode 保存 */
static enum app_mode_t lea_rx_prev_mode = APP_MODE_NULL;
u8 enter_request_from = 0;// 1:key/bass, 2:rcsp

/**
 * @brief 请求进入 LEA_RX 模式
 *
 * 若已在 LEA_RX：
 *   - add_source_param != NULL：添加音源
 *   - 否则直接返回
 *
 * 若不在 LEA_RX：
 *   - 记录来源模式和请求来源
 *   - 发送消息触发模式切换
 *   - 可携带参数在切换后自动添加音源
 *
 * @param from_mode         进入前的模式
 * @param request_from      请求来源
 * @param add_source_param  音源参数（NULL 表示不添加）
 */
void app_lea_rx_request_enter_from_app(enum app_mode_t from_mode, u8 request_from, auracast_sink_source_info_t *add_source_param)
{
    y_printf("app_lea_rx_request_enter_from_app\n");
    if (TRUE == app_in_mode(APP_MODE_LEA_RX)) {
        y_printf("in APP_MODE_LEA_RX already\n");
        if (add_source_param) {
            /* 通过消息队列异步处理，不直接同步调用 app_lea_rx_add_source，
             * 保证所有协议栈操作在 app_core 主循环同一上下文执行 */
            app_send_message2(APP_MSG_LEA_RX_ADD_SOURCE, MSG_NO_PARAM, (int)add_source_param);
        }
        return;
    }

    /* 只记录来源模式，不直接进入：由消息队列唤起模式切换流程 */
    lea_rx_prev_mode = from_mode;
    enter_request_from = request_from;

    if (add_source_param) {
        y_printf("param is true %d\n", add_source_param);
        app_send_message2(APP_MSG_GOTO_MODE, APP_MODE_LEA_RX, (int)add_source_param);//多带个参数可以在切换之后直接add音源，用于add触发模式切换。在lea_rx init中实现
    } else {
        app_send_message(APP_MSG_GOTO_MODE, APP_MODE_LEA_RX);
    }
}

/* 外部由 APP 调用：请求退出 LEA_RX（进入记录的模式） */
void app_lea_rx_request_exit_from_app()
{
    y_printf("app_lea_rx_request_exit_from_app\n");
    if (TRUE == app_in_mode(APP_MODE_LEA_RX)) {
        app_send_message(APP_MSG_GOTO_MODE, APP_MODE_BT);
        return;
    }
    r_printf("not lea_rx mode cannot exit lea_rx!!!!!!!!!!!!!!!!!!!!!\n");
}

/* 是否在 lea_rx 模式（外部查询） */
int app_is_in_lea_rx_mode(void)
{
    struct app_mode *m = app_get_current_mode();
    if (m && m->name == APP_MODE_LEA_RX) {
        return 1;
    }
    return 0;
}

/**
 * @brief 打开 LEA_RX 扫描
 *
 * 前提：
 *   - rcsp_param 不能为空
 *   - 当前必须处于 LEA_RX 模式
 *
 * 行为：
 *   - 记录请求来源为 RCSP
 *   - 发送消息触发扫描开启
 *
 * @param rcsp_param  扫描参数
 *
 * @return 0 成功，负值失败
 */
int app_lea_rx_scan_open(lea_rx_rcsp_param_t *rcsp_param)
{
    y_printf("%s\n", __func__);

    //cppcheck-suppress knownConditionTrueFalse
    if (!rcsp_param) {
        return -EINVAL;
    }

    if (!app_is_in_lea_rx_mode()) {
        return -EPERM;
    }

    // //监听过程拒绝开启扫描
    // if (auracast_app_get_listening_status(NULL) != 0){
    //     r_printf("cannot scan when listening!\n");
    //     return -EBUSY;
    // }

    //cppcheck-suppress knownConditionTrueFalse
    if (rcsp_param) {
        enter_request_from = enter_request_RCSP;
        app_send_message(APP_MSG_LEA_RX_SCAN_OPEN_RCSP, (int)rcsp_param);
    } else {
        app_send_message(APP_MSG_LEA_RX_SCAN_OPEN, MSG_NO_PARAM);
    }

    return 0;
}

/**
 * @brief 关闭 LEA_RX 扫描
 *
 * 前提：
 *   - 当前必须处于 LEA_RX 模式
 *
 * 行为：
 *   - 记录请求来源为 RCSP（若有参数）
 *   - 发送消息触发扫描关闭
 *
 * @param rcsp_param  扫描参数（可为 NULL）
 *
 * @return 0 成功，负值失败
 */
int app_lea_rx_scan_close(lea_rx_rcsp_param_t *rcsp_param)
{
    y_printf("%s\n", __func__);
    if (!app_is_in_lea_rx_mode()) {
        return -EPERM;
    }

    if (rcsp_param) {
        enter_request_from = enter_request_RCSP;
        app_send_message(APP_MSG_LEA_RX_SCAN_CLOSE_RCSP, (int)rcsp_param);
    } else {
        app_send_message(APP_MSG_LEA_RX_SCAN_CLOSE, MSG_NO_PARAM);
    }

    return 0;
}

/**
 * @brief 添加 LEA_RX 音源
 *
 * 前提：
 *   - add_source_param 不能为空
 *
 * 行为：
 *   - 若不在 LEA_RX：先请求切换模式
 *   - 若正在扫描：先关闭扫描
 *   - 若已有音源：先停止当前监听
 *   - 发送消息触发音源添加
 *
 * @param add_source_param  音源信息
 * @param rcsp_param        RCSP 参数（可为 NULL）
 *
 * @return 0 成功，负值失败
 */
int app_lea_rx_add_source(auracast_sink_source_info_t *add_source_param,
                          lea_rx_rcsp_param_t *rcsp_param)
{
    y_printf("%s\n", __func__);
    if (!add_source_param) {
        return -EINVAL;
    }
    /* 1. 若不在 LEA_RX，先请求切模式 */
    if (!app_is_in_lea_rx_mode()) {
        struct app_mode *cur = app_get_current_mode();
        if (!cur) {
            return -EPERM;
        }
        //目前只有rcsp会发生未进入先add的情况，bass是直接通过携带add参数的enter触发进入
        app_lea_rx_request_enter_from_app(cur->name, enter_request_RCSP, add_source_param);
        return 0;   // 由 enter 链路处理
    }

    //关闭扫描
    if (auracast_sink_scan_state_get()) {
        app_lea_rx_scan_close(NULL);
    }

    //已有音源时先终止再add(该动作不能移到handle中处理，否则会导致杰理之家的状态异常)
    if (auracast_sink_big_state_get()) {
        y_printf("have source already!!!\n");
        auracast_sink_media_close();
        app_auracast_sink_big_sync_terminate();
#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)
        auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE, AURACAST_SINK_SYNC_NO_ERROR);
#endif
    }

    y_printf("app_send_message_add_source\n");
    if (rcsp_param) {
        enter_request_from = enter_request_RCSP;
        app_send_message2(APP_MSG_LEA_RX_ADD_SOURCE_RCSP, (int)rcsp_param, (int)add_source_param);
    } else {
        app_send_message2(APP_MSG_LEA_RX_ADD_SOURCE, MSG_NO_PARAM, (int)add_source_param);
    }
    return 0;   // 请求已受理
}

/**
 * @brief 删除 LEA_RX 音源
 *
 * 前提：
 *   - 当前存在音源
 *
 * 行为：
 *   - 无音源：返回失败并更新状态
 *   - 不在 LEA_RX：强制终止同步并返回
 *   - 发送消息触发音源删除
 *   - 删除后请求退出 LEA_RX
 *
 * @param rcsp_param  RCSP 参数（可为 NULL）
 *
 * @return 0 成功，负值失败
 */
int app_lea_rx_del_source(lea_rx_rcsp_param_t *rcsp_param)
{
    y_printf("%s\n", __func__);

    /* 2. 决定是否允许 del（例如：已无音源） */
    if (!auracast_sink_big_state_get()) {
        r_printf("have not source already!!!\n");
#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)
        auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE, AURACAST_SINK_SYNC_FAILD);
#endif
        return -ENOTBLK;   // 已无音源
    }

    if (!app_is_in_lea_rx_mode()) {
        //用于未进入LEA_RX时，按键开启了广播，app会显示同步中，但无法删除音源

        app_auracast_sink_close(APP_AURACAST_STATUS_STOP);
#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)
        auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE, AURACAST_SINK_SYNC_NO_ERROR);
#endif
        return -EPERM;
    }

    if (rcsp_param) {
        enter_request_from = enter_request_RCSP;
        app_send_message(APP_MSG_LEA_RX_DEL_SOURCE_RCSP, (int)rcsp_param);
    } else {
        app_send_message(APP_MSG_LEA_RX_DEL_SOURCE, MSG_NO_PARAM);
    }
    //删除音源动作后退出LEA_RX
    app_lea_rx_request_exit_from_app();

    return 0;
}

/* 初始化（进入时） */
static int app_lea_rx_init(auracast_sink_source_info_t *add_source_param)
{
    y_printf("%s\n", __func__);

    int ret = bt_work_mode_select(BT_MODE_AURACAST);
    if (ret < 0) {
        r_printf("%s: bt_work_mode_select AURACAST failed, ret=%d, async retry pending\n", __func__, ret);
#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)
        if (enter_request_from == enter_request_RCSP) {
            auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE, AURACAST_SINK_SYNC_FAILD);
        }
#endif
        return -1;
    }
    if (g_bt_hdl.work_mode != BT_MODE_AURACAST) {
        /* tone 播放等场景下返回 0 但模式未切换 */
        r_printf("%s: work_mode=%d, not AURACAST\n", __func__, g_bt_hdl.work_mode);
#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)
        if (enter_request_from == enter_request_RCSP) {
            auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE, AURACAST_SINK_SYNC_FAILD);
        }
#endif
        return -1;
    }
    le_audio_scene_deal(LE_AUDIO_APP_MODE_ENTER);

    if (add_source_param) {
        app_send_message2(APP_MSG_LEA_RX_ADD_SOURCE, MSG_NO_PARAM, (int)add_source_param);
        return 0;
    }

    //如果进入模式来源是key则自动开扫描
    if (enter_request_from == enter_request_KEY_BASS) {
        app_send_message(APP_MSG_LEA_RX_SCAN_OPEN, MSG_NO_PARAM);
    }

    return 0;
}

/* 退出（离开时） */
static void app_lea_rx_exit(void)
{
    y_printf("%s\n", __func__);
    app_auracast_sink_close(APP_AURACAST_STATUS_STOP);

    le_audio_scene_deal(LE_AUDIO_APP_MODE_EXIT);
    bt_work_mode_select(BT_MODE_SIGLE_BOX);

#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)//如果是rcsp发起的则需要回复
    auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE,  AURACAST_SINK_SYNC_NO_ERROR);
    //如果退出不提醒app状态改变会导致app一直显示连接音源中
#endif
}

#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)
static void lea_rx_rcsp_respond(lea_rx_rcsp_param_t *rcsp_param, u8 *tbuf, u8 tbuf_len)
{
    auracast_app_packet_response(rcsp_param->status, rcsp_param->opcode, rcsp_param->sn,
                                 tbuf, tbuf_len,
                                 rcsp_param->ble_con_handle, rcsp_param->spp_remote_addr);
}
#endif

/* lea_rx 模式的消息处理（最小） */
int lea_rx_msg_handler(int *msg)
{
    int ret;
    y_printf("lea_rx_msg_handler\n");
    if (false == app_in_mode(APP_MODE_LEA_RX)) {
        return 0;
    }
    auracast_sink_source_info_t *add_source_param = (auracast_sink_source_info_t *)msg[2];
    switch (msg[0]) {

#if (defined(RCSP_ADV_AURCAST_SINK) && RCSP_ADV_AURCAST_SINK)//如果是rcsp发起的则需要回复
    case APP_MSG_LEA_RX_SCAN_OPEN_RCSP:
        y_printf("LEA_RX SCAN_OPEN_RCSP\n");
        ret = auracast_sink_scan_start();

        if (ret == 0) {
            y_printf("app_auracast_sink_scan_start SUCEES in lea_rx_msg_handler\n");
            lea_rx_rcsp_param_t *rcsp_param = (lea_rx_rcsp_param_t *)msg[1];
            ASSERT(rcsp_param, "param err in APP_MSG_LEA_RX_ADD_SOURCE");
            if (auracast_sink_big_state_get()) {
                rcsp_param->tbuf[1] = AURACAST_SINK_SCAN_STATUS_IS_LISTENING;    // status
            } else {
                rcsp_param->tbuf[1] = AURACAST_SINK_SCAN_STATUS_SUCCESS;    // status
            }
            lea_rx_rcsp_respond(rcsp_param, rcsp_param->tbuf, sizeof(rcsp_param->tbuf));
        } else {
            y_printf("app_auracast_sink_scan_start FALSE in lea_rx_msg_handler\n");
        }
        break;

    case APP_MSG_LEA_RX_SCAN_CLOSE_RCSP:
        y_printf("LEA_RX SCAN_CLOSE_RCSP\n");
        ret = app_auracast_sink_scan_stop();

        if (ret == 0) {
            y_printf("app_auracast_sink_scan_stop SUCEES in lea_rx_msg_handler\n");
            lea_rx_rcsp_param_t *rcsp_param = (lea_rx_rcsp_param_t *)msg[1];
            ASSERT(rcsp_param, "param err in APP_MSG_LEA_RX_ADD_SOURCE");
            if (auracast_sink_big_state_get()) {
                rcsp_param->tbuf[1] = AURACAST_SINK_SCAN_STATUS_IS_LISTENING;    // status
            } else {
                rcsp_param->tbuf[1] = AURACAST_SINK_SCAN_STATUS_SUCCESS;    // status
            }
            lea_rx_rcsp_respond(rcsp_param, rcsp_param->tbuf, sizeof(rcsp_param->tbuf));
        } else {
            y_printf("app_auracast_sink_scan_stop FALSE in lea_rx_msg_handler\n");
        }
        break;

    case APP_MSG_LEA_RX_ADD_SOURCE_RCSP:
        ASSERT(add_source_param, "info err in APP_MSG_LEA_RX_ADD_SOURCE_RCSP");
        // 关闭扫描
        if (auracast_sink_scan_state_get()) {
            app_auracast_sink_scan_stop();
        }
        ret = app_auracast_sink_big_sync_create(add_source_param);
        if (ret == 0) {
            y_printf("app_auracast_sink_big_sync_create SUCEES in lea_rx_msg_handler\n");
            lea_rx_rcsp_param_t *rcsp_param = (lea_rx_rcsp_param_t *)msg[1];
            ASSERT(rcsp_param, "param err in APP_MSG_LEA_RX_ADD_SOURCE");
            lea_rx_rcsp_respond(rcsp_param, rcsp_param->tbuf, sizeof(rcsp_param->tbuf));
            auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_SYNCING, AURACAST_SINK_SYNC_NO_ERROR);
        } else {
            y_printf("app_auracast_sink_big_sync_create FALSE in lea_rx_msg_handler\n");
            lea_rx_rcsp_param_t *rcsp_param = (lea_rx_rcsp_param_t *)msg[1];
            rcsp_param->tbuf[2] = 0x01;
            lea_rx_rcsp_respond(rcsp_param, rcsp_param->tbuf, sizeof(rcsp_param->tbuf));
        }
        y_printf("create ret = %d\n", ret);
        break;

    case APP_MSG_LEA_RX_DEL_SOURCE_RCSP:
        y_printf("LEA_RX del source_RCSP\n");

        app_auracast_sink_close(APP_AURACAST_STATUS_STOP);

        lea_rx_rcsp_param_t *rcsp_param = (lea_rx_rcsp_param_t *)msg[1];
        ASSERT(rcsp_param, "param err in APP_MSG_LEA_RX_ADD_SOURCE");
        auracast_app_packet_response(rcsp_param->status, rcsp_param->opcode, rcsp_param->sn,
                                     rcsp_param->tbuf, sizeof(rcsp_param->tbuf),
                                     rcsp_param->ble_con_handle, rcsp_param->spp_remote_addr);
        auracast_app_notify_listening_status(AURACAST_SINK_SYNC_STATE_IDLE, AURACAST_SINK_SYNC_NO_ERROR);
        break;
#endif

    case APP_MSG_LEA_RX_SCAN_OPEN:
        y_printf("LEA_RX SCAN_OPEN\n");
        // app_auracast_open();
        //cppcheck-suppress unreadVariable
        ret = auracast_sink_scan_start();
        break;

    case APP_MSG_LEA_RX_SCAN_CLOSE:
        y_printf("LEA_RX SCAN_CLOSE\n");
        //cppcheck-suppress unreadVariable
        ret = app_auracast_sink_scan_stop();
        break;

    case APP_MSG_LEA_RX_ADD_SOURCE:
        y_printf("APP_MSG_LEA_RX_ADD_SOURCE\n");
        ASSERT(add_source_param, "info err in APP_MSG_LEA_RX_ADD_SOURCE");
        y_printf("add_source_param creat %d\n", add_source_param);
        // 关闭扫描
        if (auracast_sink_scan_state_get()) {
            app_auracast_sink_scan_stop();
        }
        ret = app_auracast_sink_big_sync_create(add_source_param);
        y_printf("create ret = %d\n", ret);
        break;

    case APP_MSG_LEA_RX_DEL_SOURCE:
        y_printf("LEA_RX del source\n");
        app_auracast_sink_close(APP_AURACAST_STATUS_STOP);
        break;

    case APP_MSG_CHANGE_MODE:
        y_printf("APP_MSG_CHANGE_MODE to APP_MODE_BT\n");
        app_send_message(APP_MSG_GOTO_MODE, APP_MODE_BT);
        break;

    default:
        app_common_key_msg_handler(msg);
        break;
    }

    return 0;
}

/* 主循环（与 sink.c 风格一致） */
struct app_mode *app_enter_lea_rx_mode(int arg)
{
    y_printf("app_enter_lea_rx_mode\n");
    y_printf("lea_rx arg %d\n", arg);
#if (TCFG_LE_AUDIO_APP_CONFIG & (LE_AUDIO_AURACAST_SOURCE_EN | LE_AUDIO_AURACAST_SINK_EN))
    int msg[32] = {0};
#else
    int msg[16] = {0};
#endif
    struct app_mode *next_mode = NULL;

    if (app_lea_rx_init((auracast_sink_source_info_t *)arg) != 0) {
        r_printf("app_enter_lea_rx_mode: init failed, exit LEA_RX\n");
        app_send_message(APP_MSG_GOTO_MODE, APP_MODE_BT);
    }

    while (1) {
        y_printf("lea_rx while once time\n");
        if (!app_get_message(msg, ARRAY_SIZE(msg), lea_rx_mode_key_table)) {
            continue;
        }

        next_mode = app_mode_switch_handler(msg);
        if (next_mode) {
            y_printf("goto %d from lea_rx\n", next_mode->name);
            break;
        }

        switch (msg[0]) {
        case MSG_FROM_APP:
            y_printf("msg_B: %d %d %d \n", msg[0], msg[1], msg[2]);
            lea_rx_msg_handler(msg + 1);
            break;
        case MSG_FROM_DEVICE:
            y_printf("MSG_FROM_DEVICE\n");
            break;
        }

        app_default_msg_handler(msg);
    }

    // app_lea_rx_exit();

    return next_mode;
}

/* try_enter：仅当 APP 发起且来源模式匹配时允许进入 */
static int lea_rx_mode_try_enter(int arg)
{
    y_printf("%s\n", __func__);
    return 0; /* 允许进入 */
}

/* try_exit：这里简单允许退出（按需要可加检查） */
static int lea_rx_mode_try_exit(void)
{
    y_printf("%s\n", __func__);
    app_lea_rx_exit();
    return 0;
}

/* ops 注册 */
static const struct app_mode_ops lea_rx_mode_ops = {
    .try_enter      = lea_rx_mode_try_enter,
    .try_exit       = lea_rx_mode_try_exit,
};

/* 注册 APP_MODE_LEA_RX */
REGISTER_APP_MODE(lea_rx_mode) = {
    .name   = APP_MODE_LEA_RX,
    .index  = 0xff,
    .ops    = &lea_rx_mode_ops,
};

static int lea_rx_media_open(void *rx_audio, void *args)
{
    y_printf("lea_rx_rx_open\n");
    int err;
    struct le_audio_player_hdl *rx_audio_hdl =
        (struct le_audio_player_hdl *)rx_audio;

    if (!rx_audio || !args) {
        return -EPERM;
    }

    /* 参数由 LE Audio 框架传入 */
    struct le_audio_stream_params *params =
        (struct le_audio_stream_params *)args;

    /* 1. 创建 LE Audio stream */
    rx_audio_hdl->le_audio =
        le_audio_stream_create(params->conn, &params->fmt);
    if (!rx_audio_hdl->le_audio) {
        return -ENOMEM;
    }

    /* 2. 打开 RX stream */
    rx_audio_hdl->rx_stream =
        le_audio_stream_rx_open(rx_audio_hdl->le_audio,
                                params->fmt.coding_type);
    if (!rx_audio_hdl->rx_stream) {
        return -ENOMEM;
    }

    /* 3. 打开播放器 */
    err = le_audio_player_open(rx_audio_hdl->le_audio, params);
    if (err) {
        ASSERT(0, "lea_rx player open fail");
        return err;
    }

    return 0;
}

static int lea_rx_media_close(void *rx_audio)
{
    y_printf("lea_rx_rx_close\n");
    struct le_audio_player_hdl *rx_audio_hdl =
        (struct le_audio_player_hdl *)rx_audio;

    if (!rx_audio_hdl) {
        return -EPERM;
    }

    /* 1. 关闭播放器 */
    if (rx_audio_hdl->le_audio) {
        le_audio_player_close(rx_audio_hdl->le_audio);
    }

    /* 2. 关闭 RX stream */
    if (rx_audio_hdl->rx_stream) {
        le_audio_stream_rx_close(rx_audio_hdl->rx_stream);
        rx_audio_hdl->rx_stream = NULL;
    }

    /* 3. 释放 LE Audio stream */
    if (rx_audio_hdl->le_audio) {
        le_audio_stream_free(rx_audio_hdl->le_audio);
        rx_audio_hdl->le_audio = NULL;
    }

    return 0;
}

REGISTER_LE_AUDIO_OPS(lea_rx_ops) = {
    .mode = APP_MODE_LEA_RX,

    .local_audio_open  = NULL,
    .local_audio_close = NULL,

    .tx_le_audio_open  = NULL,
    .tx_le_audio_close = NULL,

    .rx_le_audio_open  = lea_rx_media_open,
    .rx_le_audio_close = lea_rx_media_close,

    .play_status       = NULL,
};

#endif

