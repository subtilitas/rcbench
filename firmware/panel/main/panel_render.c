/**
 * @file
 * @brief The render side's services, once a frame on app_main: the programmer's
 * model, the supply's levels, the servo test's lines, the rotary knob, the
 * touch drain, the backlight's Dim after and the screens' commands on their
 * way to the control task.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "board.h"
#include "dial_ctl.h"
#include "esc_prog.h"
#include "esc_wire_panel.h"
#include "hitec_files.h"
#include "hitec_prog.h"
#include "hitec_record.h"
#include "out_bind.h"
#include "panel.h"
#include "panel_arm.h"
#include "panel_card.h"
#include "panel_cmd.h"
#include "panel_control_settings.h"
#include "panel_esc.h"
#include "panel_esc_card.h"
#include "panel_hitec.h"
#include "panel_kst.h"
#include "panel_log.h"
#include "panel_render.h"
#include "panel_supply.h"
#include "panel_supply_ask.h"
#include "panel_touch.h"
#include "panel_yge.h"
#include "prog5v_box.h"
#include "servo_take.h"
#include "servo_test_io.h"
#include "shot_gate.h"
#include "supply.h"
#include "yge_panel.h"
#include "analyser_pass.h"
#include "cmd_judge.h"
#include "cmd_queue.h"
#include "flash_gate.h"
#include "hitec_panel.h"
#include "knob.h"
#include "knob_task.h"
#include "dial_panel.h"
#include "on_clear.h"
#include "panel_dial.h"
#include "panel_snode.h"
#include "panel_srv.h"
#include "run_span.h"
#include "servo_node_runs.h"
#include "servo_run.h"
#include "kst_panel.h"
#include "kst_prog.h"
#include "log_cursors.h"
#include "motor_screen.h"
#include "esc_stick_panel.h"
#include "screen_dim.h"
#include "servo_active.h"
#include "servo_link.h"
#include "servo_screen.h"
#include "settings.h"
#include "srvn_screen.h"
#include "srvn_test.h"
#include "start_clear.h"
#include "storage.h"
#include "supply_screen.h"
#include "touch_loss.h"
#include "ui_screen.h"

static const char *TAG = "rcbench";  /**< ESP-IDF log tag. */

/** @brief The stamp of the programmers' starts (cmd_judge.h); render loop
 *         only. */
static cmd_asked_t s_prog_asked;

/** @brief The ARMs queued, counted before each is queued; with s_arms_taken
 *         the flash gates count an ARM still in the queue
 *         (arm_live_or_coming()).  Written by the render loop, read by any
 *         task that asks a gate; atomic. */
static atomic_uint s_arms_sent;
/** @brief ONs of the supply queued; with s_supply_ons_taken the gates count
 *         an ON still in the queue as live (supply_live_or_coming()).
 *         Written by the render loop, read by any task that asks a gate;
 *         atomic. */
static atomic_uint s_supply_ons_sent;
/** @brief ENDs of a servo test queued to the logger.  Render loop only. */
static unsigned    s_test_ends_sent;

void prog_asked_frame(void)
{
    cmd_asked_step(&s_prog_asked, atomic_load(&s_errors_found),
                   run_span_on());
}

/*
 * The programmer's model, once a frame: what the control task last
 * published, the commands it has decided on, and its file.
 *
 * A command the queue does not take is not carried out, and the model says
 * so when its answer does not come (KST_PROG_MSG_TIMEOUT).
 */
void kst_ui_service(void)
{
    static kst_prog_feed_t feed;
    static bool            file_out;

    snap_lock();
    feed = s_snap.kst;
    snap_unlock();
    feed.errors = s_prog_asked.asked;
    feed.offs = prog_offs_asked();
    kst_panel_feed(&feed);

    /* The card in the slot now, on the task RESCAN looks on: once for an
     * opening of the programmer or a tap on one of its actions
     * (storage_check()).  A card put in, or found in place of one taken
     * out or swapped, is mounted here. */
    /* The mount whose record the model has: the start's, read before
     * the render loop runs (kst_record_load(false)), then each one read
     * here.  A card mounted by LOGS or a run's start since is read at the
     * next look as well. */
    static bool     loaded_known;
    static unsigned loaded_mount;
    if (!loaded_known) {
        loaded_known = true;
        loaded_mount = storage_mount_count();
    }
    if (!file_out && kst_panel_card_look()
        && storage_check() == CARD_STATE_MOUNTED
        && storage_mount_count() != loaded_mount) {
        loaded_mount = storage_mount_count();
        /* And its record is read before a command or a file goes out: a
         * write interrupted before this start stands as at the start. */
        kst_record_load(true);
    }

    /* A command stays with the model while the queue has no room: one
     * taken here and not queued is gone, an ABORT among them. */
    kst_prog_cmd_t cmd;
    while (uxQueueSpacesAvailable(s_kst_q) > 0u && kst_panel_take(&cmd)) {
        if (xQueueSend(s_kst_q, &cmd, 0) != pdTRUE) {
            ESP_LOGW(TAG, "servo programmer: a command was lost");
        }
    }

    /* The servo files: the log task has the card.  No card call is made
     * here. */
    static bool card_out;
    if (card_out
        && atomic_load(&s_kst_card_answered)
               == atomic_load(&s_kst_card_sent)) {
        card_out = false;
        kst_panel_card_done(&s_kst_card_done);
    }
    if (!card_out && kst_panel_card_take(&s_kst_card_req)) {
        /* Before the count, which hands the request and this over. */
        s_kst_card_mount = storage_mount_count();
        atomic_fetch_add(&s_kst_card_sent, 1u);
        card_out = true;
    }

    if (file_out) {
        if (atomic_load(&s_kst_file_done) != atomic_load(&s_kst_file_sent)) {
            return;
        }
        file_out = false;
        kst_panel_file_done(atomic_load(&s_kst_file_ok));
    }
    const size_t len = kst_panel_file_take(s_kst_file, sizeof(s_kst_file));
    if (len != 0u) {
        s_kst_file_len = len;
        /* The card the model's record came from: a card mounted in its
         * place keeps its own record until the next look reads it. */
        s_kst_file_mount = loaded_mount;
        atomic_fetch_add(&s_kst_file_sent, 1u);
        file_out = true;
    }
}

/**
 * @brief The Hitec programmer's model, once a frame on app_main: it reads
 *        what the control task published (hitec_publish()), and its
 *        commands go to the control task's queue.
 *
 * A command the queue does not take stays with the model; one the model
 * hands over and the queue then refuses is lost, and the model says so
 * when its answer does not come (HITEC_PROG_MSG_TIMEOUT).
 */
void hitec_ui_service(void)
{
    static hitec_prog_feed_t feed;
    static bool file_out;
    hitec_prog_cmd_t cmd;

    snap_lock();
    feed = s_snap.hitec;
    snap_unlock();
    feed.errors = s_prog_asked.asked;
    feed.offs = prog_offs_asked();
    hitec_panel_feed(&feed);

    while (uxQueueSpacesAvailable(s_hitec_q) > 0u && hitec_panel_take(&cmd)) {
        if (xQueueSend(s_hitec_q, &cmd, 0) != pdTRUE) {
            ESP_LOGW(TAG, "Hitec programmer: a command was lost");
        }
    }

    /* The card in the slot now, once for a tap that looks
     * (hitec_panel_card_look()): a card put in, or found in place of one
     * taken out or swapped, is mounted here. */
    if (hitec_panel_card_look()) {
        (void)storage_check();
    }

    /* The servo files: the log task has the card.  No card call is made
     * here. */
    static bool card_out;
    if (card_out
        && atomic_load(&s_hitec_card_answered)
               == atomic_load(&s_hitec_card_sent)) {
        card_out = false;
        hitec_panel_card_done(&s_hitec_card_done);
    }
    if (!card_out && hitec_panel_card_take(&s_hitec_card_req)) {
        /* Before the count, which hands the request and this over. */
        s_hitec_card_mount = storage_mount_count();
        atomic_fetch_add(&s_hitec_card_sent, 1u);
        card_out = true;
    }

    /* The record of a write: the log task has the card.  No card call is
     * made here. */
    if (file_out) {
        if (atomic_load(&s_hitec_file_done)
            != atomic_load(&s_hitec_file_sent)) {
            return;
        }
        file_out = false;
        hitec_panel_file_done(atomic_load(&s_hitec_file_ok));
    }
    const size_t len = hitec_panel_file_take(s_hitec_file,
                                             sizeof(s_hitec_file));
    if (len != 0u) {
        s_hitec_file_len = len;
        /* Written to the card mounted now, or to none. */
        s_hitec_file_mount = storage_mount_count();
        atomic_fetch_add(&s_hitec_file_sent, 1u);
        file_out = true;
    }
}

/*
 * Take what the screens have decided and hand it to the control task.
 *
 * Called after every touch event as well as once a pass, because a screen's
 * enter() can be long: a command recorded by the screen being left must not
 * wait behind the work of the screen being entered.
 */
void flush_screen_commands(uint32_t stops_now);

/** @brief The drives offered to s_cmd_q (cmd_queue.h); render loop only. */
static cmdq_drives_t s_drives;

/**
 * @brief A command as its offer and its loss look at it (cmd_queue.h).
 * @param pc The command.
 * @return It.
 */
static cmdq_cmd_t cmd_facts_of(const panel_cmd_t *pc)
{
    static const uint8_t k_motor[] = {
        [MOTOR_CMD_ARM]      = CMDQ_ASK_ARM,
        [MOTOR_CMD_DISARM]   = CMDQ_ASK_DISARM,
        [MOTOR_CMD_THROTTLE] = CMDQ_ASK_THROTTLE,
    };
    static const uint8_t k_servo[] = {
        [SERVO_CMD_ARM]      = CMDQ_ASK_ARM,
        [SERVO_CMD_DISARM]   = CMDQ_ASK_DISARM,
        [SERVO_CMD_POSITION] = CMDQ_ASK_MOVE,
        [SERVO_CMD_CENTER]   = CMDQ_ASK_MOVE,
        [SERVO_CMD_SWEEP]    = CMDQ_ASK_MOVE,
        [SERVO_CMD_HOLD]     = CMDQ_ASK_HOLD,
        [SERVO_CMD_RELEASE]  = CMDQ_ASK_RELEASE,
    };
    cmdq_cmd_t c = { 0 };

    switch (pc->kind) {
    case PANEL_CMD_MOTOR:
        if ((size_t)pc->motor.kind < sizeof(k_motor)) {
            c.ask = (cmdq_ask_t)k_motor[pc->motor.kind];
        }
        break;
    case PANEL_CMD_SERVO:
        c.servo = true;
        c.bank = pc->servo.bank;
        c.ends_sweep = pc->servo.ends_sweep;
        if ((size_t)pc->servo.kind < sizeof(k_servo)) {
            c.ask = (cmdq_ask_t)k_servo[pc->servo.kind];
        }
        break;
    case PANEL_CMD_SUPPLY:
        c.supply_on = pc->supply.on;
        c.supply_off = pc->supply.off;
        break;
    case PANEL_CMD_PROG5V:
        c.prog_on = pc->prog5v.on;
        c.prog_off = pc->prog5v.off;
        break;
    case PANEL_CMD_OUTPUTS:
        c.binding = true;
        break;
    default:
        break;
    }
    return c;
}

/**
 * @brief Answer for a command a full queue dropped (cmdq_drop_acts()): the
 *        control task never sees it.  An ARM or an ON counts as dealt with,
 *        so no flash gate waits on it.  A binding's number goes to the
 *        control task, which reads the outputs back (outputs_lost_service()).
 *        Render loop only.
 * @param pc The command.
 */
static void cmd_dropped(const panel_cmd_t *pc)
{
    ESP_LOGW(TAG, "control queue full: command %d dropped", (int)pc->kind);
    const cmdq_cmd_t c = cmd_facts_of(pc);
    switch (cmdq_drop_acts(&s_drives, &c, pc->drive_no)) {
    case CMDQ_DROP_ARM: {
        const uint32_t ask = c.servo ? pc->servo.ask : pc->motor.ask;
        atomic_fetch_add(&s_arms_taken, 1u);
        motor_screen_arm_refused(ask);
        servo_screen_arm_refused(ask);
        analyser_pass_arm_refused(ask);
        esc_stick_panel_arm_refused(ask);
        break;
    }
    case CMDQ_DROP_SUPPLY:
        atomic_fetch_add(&s_supply_ons_taken, 1u);
        atomic_fetch_add(&s_supply_ons_refused, 1u);
        break;
    case CMDQ_DROP_PROG:
        atomic_fetch_add(&s_psup_ons_taken, 1u);
        break;
    case CMDQ_DROP_BINDING:
        atomic_store(&s_outputs_lost, pc->outputs_seq);
        break;
    case CMDQ_DROP_DISARM:
        atomic_fetch_add(&s_lets_go, 1u);
        atomic_store(&s_disarm_request, true);
        break;
    default:
        break;
    }
}

/**
 * @brief Queue a command, and do not lose it.  Every command is already taken
 *        from its screen by the time it gets here, so a refused send is a
 *        discarded disarm or a throttle that never arrives.  What stops
 *        something acts through its flag before the queue
 *        (cmdq_offer_acts()): applying it twice costs nothing.
 * @param in the command, copied.  A full queue is waited for 5ms, then loses
 *        its oldest entry (cmd_dropped())
 */
static void send_cmd(const panel_cmd_t *in)
{
    panel_cmd_t cmd = *in;
    const panel_cmd_t *pc = &cmd;
    const cmdq_cmd_t c = cmd_facts_of(pc);
    const uint32_t acts = cmdq_offer_acts(&c);

    if ((acts & CMDQ_OFFER_LETS_GO) != 0u) {
        const uint32_t gen = atomic_fetch_add(&s_lets_go, 1u) + 1u;
        if ((acts & CMDQ_OFFER_HOLD) != 0u) {
            cmd.lets_go = gen;
        }
    }
    if ((acts & CMDQ_OFFER_DISARM) != 0u) {
        atomic_store(&s_disarm_request, true);
    }
    if ((acts & CMDQ_OFFER_RELEASE) != 0u) {
        servo_link_ask_release();
    }
    if ((acts & CMDQ_OFFER_HOLD) != 0u) {
        servo_link_ask_hold();
    }
    if ((acts & CMDQ_OFFER_SUPPLY_OFF) != 0u) {
        atomic_fetch_add(&s_supply_offs, 1u);
        atomic_store(&s_supply_off_request, true);
    }
    if ((acts & CMDQ_OFFER_PROG_OFF) != 0u) {
        /* Counted by the caller. */
        atomic_store(&s_prog5v_off_request, true);
    }
    if ((acts & CMDQ_OFFER_ARM) != 0u) {
        /* Counted before it is queued: the flash gates see it coming
         * (arm_live_or_coming()). */
        atomic_fetch_add(&s_arms_sent, 1u);
    }

    cmd.drive_no = cmdq_drive_offer(&s_drives, cmdq_drive_of(&c));
    panel_cmd_t stale;
    bool ok = false;
    for (cmdq_op_t op = CMDQ_SEND; op != CMDQ_DONE; op = cmdq_next(op, ok)) {
        switch (op) {
        case CMDQ_SEND:
            ok = xQueueSend(s_cmd_q, pc, pdMS_TO_TICKS(5)) == pdTRUE;
            break;
        case CMDQ_EVICT:
            ok = xQueueReceive(s_cmd_q, &stale, 0) == pdTRUE;
            break;
        case CMDQ_TELL_OLD:
            cmd_dropped(&stale);
            break;
        case CMDQ_AGAIN:
            ok = xQueueSend(s_cmd_q, pc, 0) == pdTRUE;
            break;
        case CMDQ_TELL_NEW:
            cmd_dropped(pc);
            break;
        case CMDQ_DONE:
        default:
            break;
        }
    }
}

/**
 * @brief The render loop's record of s_touch_q: what it has taken, and the
 *        losses it found there, for the frame log.  Render loop only.
 */
static touch_seq_rx_t s_tq_rx = { .next = 1u };    /* touch_seq_rx_init() */
unsigned              s_tq_lost;

/*
 * Whether the supply's output is on, or an ON for it is queued and not yet
 * taken.  Read at the moment it is asked, from what the control task stores
 * when it switches, so an ON queued earlier in this frame counts.
 */
bool supply_live_or_coming(void)
{
    /* The counters before the flag.  The control task stores the flag
     * before it counts an ON taken, so read in this order there is no
     * moment at which both say nothing is coming while the output is on. */
    const bool coming = atomic_load(&s_supply_ons_taken)
                        != atomic_load(&s_supply_ons_sent);
    return coming || atomic_load(&s_supply_live);
}

bool arm_live_or_coming(void)
{
    /* The count taken before the snapshot.  The control task publishes the
     * snapshot before it counts an ARM taken, so read in this order there
     * is no moment at which both say no arm is under way while one is.
     * s_arms_sent last, so an ARM queued meanwhile shuts the gate for a
     * reader on another task. */
    const unsigned taken = atomic_load(&s_arms_taken);
    snap_lock();
    const bool armed = s_snap.armed;
    const bool waits = s_snap.arm_wanted;
    snap_unlock();
    return flash_gate_arm(armed, waits, atomic_load(&s_arms_sent), taken);
}

bool prog5v_live_or_coming(void)
{
    /* The counters before the flag, as above: the control task publishes
     * s_psup_live before it counts an ON taken. */
    const bool psup_coming = atomic_load(&s_psup_ons_taken)
                             != atomic_load(&s_psup_ons_sent);
    return psup_coming || atomic_load(&s_psup_live);
}

bool supplies_live_or_coming(void)
{
    return supply_live_or_coming() || prog5v_live_or_coming()
           || atomic_load(&s_supply_port_on);
}

/*
 * The supply screen's limits and set points, as the levels the control task
 * reads.  Every frame, from the render loop that owns the screen.
 */
void publish_supply_levels(void)
{
    const supply_limits_t lim = supply_screen_limits();
    atomic_store(&s_supply_vmax_mv, (unsigned)lroundf(lim.v_max * 1000.0f));
    atomic_store(&s_supply_imax_ma, (unsigned)lroundf(lim.i_max * 1000.0f));
    atomic_store(&s_supply_trip_ma, (unsigned)lroundf(lim.trip_i * 1000.0f));
    atomic_store(&s_supply_trip_mv, (unsigned)lroundf(lim.trip_v * 1000.0f));
    atomic_store(&s_supply_trip_ms, (unsigned)lroundf(lim.trip_s * 1000.0f));
    atomic_store(&s_supply_set_mv,
                 (unsigned)lroundf(supply_screen_set_v() * 1000.0f));
    atomic_store(&s_supply_set_ma,
                 (unsigned)lroundf(supply_screen_set_i() * 1000.0f));
}

/*
 * The servo test's lines and SERVO NODE > TEST's, from the screens to the
 * logger, as many as the queue takes; the rest wait in the screens'
 * outboxes for the next frame.  One run's files at a time: from an OPEN to
 * its END only that screen's lines go.  Every frame, whichever screen is
 * up, so a run ended by leaving SERVO or SERVO NODE still writes its
 * report.  And where the files went back to the screen that opened them,
 * once the logger has answered every OPEN sent.
 */
_Static_assert(SNT_OUT_OPEN == SERVO_TEST_OUT_OPEN && SNT_OUT_CSV == SERVO_TEST_OUT_CSV
                   && SNT_OUT_TXT == SERVO_TEST_OUT_TXT && SNT_OUT_END == SERVO_TEST_OUT_END,
               "TEST's lines are the servo test's kinds");
_Static_assert(SNT_LINE_MAX <= TEST_LINE_MAX && SERVO_TEST_LINE_MAX <= TEST_LINE_MAX,
               "a line of either run fits the logger's");

/** @brief Whose run's files the logger has open. */
typedef enum {
    OWN_NONE = 0, /**< none */
    OWN_SERVO,    /**< SERVO's test or limit run */
    OWN_NT,       /**< SERVO NODE > TEST's run */
} test_owner_t;
/** @brief Whose run's files the logger has open. */
static test_owner_t s_test_owner;
/** @brief The last OPEN sent was SERVO NODE > TEST's. */
static bool s_test_open_nt;

void test_lines_service(void)
{
    bool open_waits = false;     /* a new run's OPEN not yet queued */
    for (;;) {
        const char *text = NULL;
        servo_test_out_t k = SERVO_TEST_OUT_NONE;
        bool nt = false;
        if (s_test_owner != OWN_NT) {
            k = servo_screen_test_peek(&text);
        }
        if (k == SERVO_TEST_OUT_NONE && s_test_owner != OWN_SERVO) {
            k = (servo_test_out_t)srvn_screen_test_peek(&text);
            nt = k != SERVO_TEST_OUT_NONE;
        }
        if (k == SERVO_TEST_OUT_NONE) {
            break;
        }
        test_line_t l;
        l.kind = (uint8_t)k;
        l.prefix = nt ? (uint8_t)LOG_PREFIX_NTEST : (uint8_t)servo_screen_test_prefix();
        const bool open = k == SERVO_TEST_OUT_OPEN
                          || k == SERVO_TEST_OUT_OPEN_TXT;
        /* An OPEN carries the servo the run took at its START: none can
         * be set while the run holds it (servo_screen_run_active()).
         * SERVO NODE > TEST names the servo itself: one its caller
         * configured (servo_run.h), else none. */
        const char *id = nt ? srvn_screen_test_servo() : servo_active_id();
        snprintf(l.text, sizeof(l.text), "%s",
                 open ? ((id != NULL) ? id : "") : text);
        if (xQueueSend(s_test_q, &l, 0) != pdTRUE) {
            open_waits = open;
            break;
        }
        if (open) {
            atomic_fetch_add(&s_test_opens_sent, 1u);
            s_test_owner = nt ? OWN_NT : OWN_SERVO;
            s_test_open_nt = nt;
        }
        if (k == SERVO_TEST_OUT_END) {
            ++s_test_ends_sent;
            s_test_owner = OWN_NONE;
        }
        if (nt) {
            srvn_screen_test_pop();
        } else {
            servo_screen_test_pop();
        }
    }
    /* Not the last run's number for a run whose OPEN still waits.  The
     * counts are read before the number and the report state, which the
     * logger stores before it counts. */
    const unsigned sent = atomic_load(&s_test_opens_sent);
    const unsigned done = atomic_load(&s_test_opens_done);
    const unsigned ends = atomic_load(&s_test_ends_done);
    if (sent != 0u && !open_waits && done == sent) {
        log_test_files_t f;
        log_test_files(&f);
        if (s_test_open_nt) {
            srvn_screen_test_files(f.dir, f.state > 0 ? f.name : "", f.mount);
        } else {
            servo_screen_test_files_at(&f, atomic_load(&s_test_report));
        }
    }
    /* No run starts until the logger has taken the last run's OPEN and
     * END, and the screen has their answer: one number and one report
     * state in flight at a time, each the run's that sent it. */
    const bool busy = open_waits || done != sent || ends != s_test_ends_sent;
    servo_screen_test_logger_busy(busy);
    srvn_screen_test_logger_busy(busy);
}

/*
 * The rotary knob turns the slider of the bench screen on top: the throttle
 * on MOTOR & ESC, the horn on SERVO; on LOGS' plot it moves the cursor.
 *
 * The motion is taken at the start of the frame together with the screen it
 * was turned on and the router's navigation count, and applied at the end,
 * after the last touch drain and the tick.  A motion turned on another
 * screen, with the setting off, in a frame in which the router navigated at
 * all (a tap on a menu item navigates inside the drain, and a tap away and a
 * tap back lands on the same screen), in a frame that lost touch events, or
 * in a frame in which a finger owned the slider or the dial is dropped and
 * not applied later.  The knob's command is posted after the frame's flush
 * and goes with the next one.  If the next frame's first drain finds a touch
 * loss, the command is withdrawn before the loss flushes the screens
 * (knob_withdraw()), so a frame that lost touch never moves the output from
 * the knob.  The knob moves a value by how far it turned; it arms nothing,
 * and a disarm, a stop or leaving the screen act exactly as they do for the
 * touch slider.
 *
 * The M5Stack Dial's turn takes the same path (dial_panel.h): its detents,
 * each SETUP's Dial step, add to the wired knob's span in the same frame
 * under the same rules.  Its button's PRESS is a throttle of 0% or a CENTER
 * under the turn's rules; its HOLD is a DISARM, which no frame refuses.
 * Neither arms.  On a screen the Dial navigates (dial_navigate(), never
 * while ARMED) the turn moves the focus, PRESS is a synthetic tap of one
 * call and HOLD is BACK, so no hold on the panel completes from it.
 */
knob_turn_t knob_take(void)
{
    const bool on = settings_get_bool(SET_KNOB_EN);
    knob_task_set_enabled(on);
    const int steps = knob_task_take();
    /* RUDDER's step keys stand in for a knob that does not answer. */
    servo_screen_set_knob(on && knob_task_answers());
    motor_screen_knob_frame();
    servo_screen_knob_frame();
    return (knob_turn_t){ .steps = on ? steps : 0,
                          .route = ui_router_current(),
                          .navigations = ui_router_navigations(),
                          .dial = panel_dial_take() };
}

/**
 * @brief Withdraw the knob's command posted in the last frame, when this
 *        frame's first drain finds a touch loss.
 */
static void knob_withdraw(void)
{
    motor_screen_knob_cancel();
    servo_screen_knob_cancel();
}

/**
 * @brief Dim after's state (screen_dim.h): render loop only.  Zeroed, it is
 *        awake with the minutes counted from 0ms, as screen_dim_init() at
 *        0ms leaves it.  knob_apply() wakes it for the Dial, drain_touch()
 *        for a touch, backlight_service() steps it.
 */
static screen_dim_t s_dim;

void knob_apply(const knob_turn_t *turn, bool frame_lost,
                const shot_facts_t *facts)
{
    /* The Dial's input wakes a dim panel; on an idle bench the input that
     * woke it is dropped, as a waking touch is. */
    const dial_input_t dial = dial_dim_filter(&s_dim, &turn->dial,
                                              ui_router_current(), facts,
                                              now_ms());
    /* Only a frame with a turn or a press asks the router, so an idle
     * frame leaves a help bubble open; a HOLD acts in any case. */
    const bool steady = !frame_lost
                        && ui_router_navigations() == turn->navigations
                        && ui_router_current() == turn->route;
    const bool taken = steady && dial_knob_take(turn->steps, &dial);
    /* Where the Dial navigates (SAFE, a list on top) its input is the
     * focus layer's and moves no output. */
    const bool nav = dial_navigate(turn->route, &dial, steady, taken);
    float span = 0.0f;
    if (taken && turn->steps != 0) {
        span = knob_span_fraction(turn->steps,
                                  settings_get_int(SET_KNOB_SCALE));
    }
    if (taken && !nav) {
        span += dial_span(turn->route, dial.detents,
                          dial_step_tenths(settings_get_int(SET_DIAL_THR)),
                          dial_step_tenths(settings_get_int(SET_DIAL_SRV)));
    }
    /* Every SERVO screen takes the turn; the shared code moves the horn on
     * LIVE, SWEEP, RUDDER and RUDDER AUTO only. */
    if (span != 0.0f) {
        if (turn->route == SCREEN_MOTOR) {
            motor_screen_knob(span);
        } else if (servo_screen_owns(turn->route)) {
            servo_screen_knob(span);
        }
    }
    /* On LOGS' plot a turn moves the cursor a row a Dial detent and a
     * row each 256 knob steps (log_cursors.h); it drives no output. */
    if (taken && !nav && turn->route == SCREEN_LOGS) {
        (void)log_viewer_turn(turn->steps, dial.detents);
    }
    /* After the turn: a PRESS's 0% or CENTER wins over it, a HOLD's DISARM
     * over both. */
    if (!nav) {
        (void)dial_gestures(ui_router_current(), &dial, taken);
    }
}

/*
 * Stamped with what this loop knows of the touch stream as it queues the
 * command: the gestures it has dropped (s_loss_gen, which only this loop
 * writes) and the number of the last event it took.  The control task
 * compares both when it takes an arm; see arm_watch_take_ok().
 */
uint32_t s_render_resets;
uint32_t s_render_pressed;

/** @brief The counts an ON, an ARM and a drive are held against, as the
 *         flush before they were asked left them: a hold that completes
 *         after a flush is handed over by the next one. */
typedef struct {
    unsigned edits;   /**< s_pdmini_edits */
    unsigned errors;  /**< s_errors_found */
    uint32_t seq;     /**< panel_srv_stop_seq(), for a servo node's ARM */
} on_counts_t;

void flush_screen_commands(uint32_t stops_now)
{
    static on_counts_t before;   /* app_main only */
    /* The settings before every command: the control task judges one by the
     * target its screen showed, or a newer one. */
    control_settings_publish();
    const uint32_t loss_gen = atomic_load(&s_loss_gen);
    const uint32_t consumed = s_tq_rx.next - 1u;
    /* TEST's START, for its ARM. */
    panel_srv_test_stamp(loss_gen, consumed, before.seq);
    motor_cmd_t mc;
    while (motor_screen_poll_cmd(&mc)) {
        panel_cmd_t pc = { .kind = PANEL_CMD_MOTOR, .motor = mc,
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .lets_go = atomic_load(&s_lets_go),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    /* A stick run on MOTOR & ESC > PROGRAM moves the throttle and arms as
     * LIVE does, through the same commands and the same policy. */
    while (esc_stick_panel_poll_cmd(&mc)) {
        panel_cmd_t pc = { .kind = PANEL_CMD_MOTOR, .motor = mc,
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .lets_go = atomic_load(&s_lets_go),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    servo_cmd_t sv;
    /* A run on a node port: its ARMs ask the node's RUN card and grant
     * before the ARM goes. */
    srv_go_t go;
    (void)servo_run_node_go(&go);
    panel_srv_run_go(&go);
    panel_srv_run_scope(servo_node_runs_scope());
    /* A run's stall row counts every 50ms sense window: the stream at 20
     * packets a second while one goes, SERVO NODE > TEST's too. */
    panel_srv_win_fast(servo_node_runs_scope() || srvn_screen_test_watched());
    /* A node port's command goes to the node (a DISARM to both). */
    if (servo_screen_take(&sv) && !panel_snode_route(&sv, loss_gen, consumed,
                                                      before.seq)) {
        panel_cmd_t pc = { .kind = PANEL_CMD_SERVO, .servo = sv,
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .lets_go = atomic_load(&s_lets_go),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    /* The RECEIVER screen's ARM or DISARM of the pass-through's outputs:
     * the same arming service, the same counts. */
    if (servo_screen_rx_take(&sv)) {
        panel_cmd_t pc = { .kind = PANEL_CMD_SERVO, .servo = sv,
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .lets_go = atomic_load(&s_lets_go),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    /* ARM + START's FAILSAFE CLEAR, with the counts a drive carries: one
     * asked before a stop, a disarm or a STOP's reset is not written. */
    if (servo_screen_take_clear()) {
        panel_cmd_t pc = { .kind = PANEL_CMD_CLEAR,
                           .clear_withdrawn = start_clear_withdrawn(),
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .lets_go = atomic_load(&s_lets_go),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    /* On a board with the ports' own supply a programmer's port holds no
     * PD mini control (supply_link_session_blocks()). */
    supply_screen_set_ports_own(atomic_load(&s_psup_owns));
    /* A programming port's command on the supply, onto the screen before
     * the screen's set points are published; see s_supply_adopt_mv. */
    const unsigned adopt = atomic_load(&s_supply_adopt_gen);
    if (adopt != atomic_load(&s_supply_adopt_done)) {
        supply_screen_adopt((float)atomic_load(&s_supply_adopt_mv) / 1000.0f,
                            (float)atomic_load(&s_supply_adopt_ma) / 1000.0f);
    }
    /* And the operator's own back once the port is done and the output
     * reads off, read after the count: as new as the command taken. */
    supply_screen_port_done(atomic_load(&s_supply_free_off)
                            && !servo_screen_output_held());
    /* The limits and the set points first, as levels; see
     * s_supply_set_mv. */
    publish_supply_levels();
    atomic_store(&s_supply_adopt_done, adopt);
    /* FAILSAFE CLEAR ahead of a supply's own ON: the same command, for
     * FAULT 01 alone.  The ON follows once STATUS reads clear. */
    if (on_clear_take()) {
        panel_cmd_t pc = { .kind = PANEL_CMD_CLEAR, .clear_alone = true,
                           .clear_withdrawn = start_clear_withdrawn(),
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .lets_go = atomic_load(&s_lets_go),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    supply_cmd_t sc;
    if (supply_screen_poll_cmd(&sc)) {
        if (sc.on) {
            atomic_fetch_add(&s_supply_ons_sent, 1u);
        }
        panel_cmd_t pc = { .kind = PANEL_CMD_SUPPLY, .supply = sc,
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .supply_offs = atomic_load(&s_supply_offs),
                           .resets = s_render_resets,
                           .pdmini_edits = before.edits,
                           .errors = before.errors,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    /* And the PROG 5V box's: its OFF counted first, so an ON still in the
     * queue behind an earlier frame is not applied after it. */
    prog5v_cmd_t p5;
    if (prog5v_box_poll_cmd(&p5)) {
        if (p5.off) {
            atomic_fetch_add(&s_prog5v_offs, 1u);
        }
        if (p5.on) {
            /* Counted before it is queued: the gates see it coming. */
            atomic_fetch_add(&s_psup_ons_sent, 1u);
        }
        panel_cmd_t pc = { .kind = PANEL_CMD_PROG5V, .prog5v = p5,
                           .stops = stops_now,
                           .pressed = s_render_pressed,
                           .prog5v_offs = atomic_load(&s_prog5v_offs),
                           .errors = before.errors,
                           .resets = s_render_resets,
                           .loss_gen = loss_gen,
                           .consumed_seq = consumed };
        send_cmd(&pc);
    }
    /* What the commands of the next flush are held against: not moved while
     * an ON waits for its CLEAR, and the errors not from the hold that starts a
     * run to its end either (run_span.h): its ONs and ARMs all go back to
     * that hold. */
    const bool waits = supply_screen_on_waits() || prog5v_box_on_waits();
    if (!waits) {
        before.edits = atomic_load(&s_pdmini_edits);
    }
    if (!waits && !run_span_on()) {
        before.errors = atomic_load(&s_errors_found);
        before.seq    = panel_srv_stop_seq();
    }
}

/**
 * @brief The screens' record of the glass is stale: an event between the last one
 * they saw and the next never reached them.  Every gesture in progress is
 * dropped, which asks for nothing -- what letting go early already does --
 * except where abandoning is itself the failure (a disarm press; see
 * ui_router_cancel_gestures()).  What that posts goes now, not at the end of
 * the frame: a lost event is what a stalled renderer produces, and a DISARM
 * must not wait behind the render and the flip.
 *
 * The STOP marker goes too, unless a request is already raised or the
 * marked press is still to come.  The marker says the router will latch a
 * stop the control task already applied.  A marked press the router has
 * taken was cancelled with its gestures, and one among the lost never
 * reaches it, so no request follows to consume the marker; one left
 * standing would swallow the next stop that genuinely needs the backstop.
 * A marked press queued after the item at @p cur, or the event at @p cur
 * itself, is dispatched after the cancel and latches, so its marker stays
 * (stop_mark_keeps()).  A request the router latched before the
 * loss will consume it as it should -- including one still in the router's
 * own latch, which this frame would hand over only later: it is handed over
 * here first, the same way, so the marker is kept for it.  The residual is
 * a request raised by the backstop between the load and the store, which
 * resolves to a stop applied twice, and that latches the same way one does.
 *
 * @param stops_now the stop count the commands flushed here carry
 * @param cur the s_touch_q number of the item that showed the loss, or the
 *        last published number for a loss at the end of a drain
 * @param cur_is_event whether that item is an event dispatched next
 */
static void touch_stream_broke(uint32_t stops_now, uint32_t cur,
                               bool cur_is_event)
{
    /* A throttle or position the knob posted last frame and the flush below
     * would send is not sent: this frame lost touch. */
    knob_withdraw();
    ui_router_cancel_gestures();
    atomic_fetch_add(&s_loss_gen, 1u);
    if (ui_router_take_stop()) {
        atomic_store(&s_stop_request, true);
    }
    if (!atomic_load(&s_stop_request)) {
        unsigned mark = atomic_load(&s_stop_counted);
        if (mark != 0u && !stop_mark_keeps(mark, cur, cur_is_event)) {
            /* Only this marker: one the control task wrote meanwhile is a
             * later press's. */
            (void)atomic_compare_exchange_strong(&s_stop_counted, &mark, 0u);
        }
    }
    flush_screen_commands(stops_now);
}

/** @brief The duty the backlight was last set to, %: display_init()'s. */
static unsigned s_backlight_pct = SCREEN_FULL_PCT;

void backlight_service(const shot_facts_t *facts)
{
    const unsigned pct = screen_dim_step(&s_dim, now_ms(),
                                         settings_get_int(SET_DIM_AFTER),
                                         facts);
    if (pct == s_backlight_pct) {
        return;
    }
    /* Tried again next frame if the LEDC refuses. */
    if (board_backlight_percent((int)pct) == ESP_OK) {
        s_backlight_pct = pct;
    }
}

void backlight_line(void)
{
    char line[SCREEN_DIM_LINE_MAX];
    (void)screen_dim_line(&s_dim, now_ms(), settings_get_int(SET_DIM_AFTER),
                          line, sizeof(line));
    ESP_LOGI(TAG, "%s, PWM %u%%", line, s_backlight_pct);
}

/**
 * @brief Hand the screens what the control task saw of the panel.  Render
 *        loop only.
 * @param stops_now the stop count the commands flushed here carry
 * @param facts this frame's facts of the screenshot gate, for Dim after
 * @return whether the stream was found broken
 */
bool drain_touch(uint32_t stops_now, const shot_facts_t *facts)
{
    bool lost = false;
    /*
     * What the control task saw of the panel, numbered.  The last number
     * it published is read before the drain: every item up to it had
     * been offered by then, so one the drain does not deliver was
     * dropped (touch_seq_tail()).
     *
     * A loss is answered before the next event is dispatched.  The
     * events after it were captured around the one that went missing,
     * and dispatching them into a screen whose record of the glass is
     * stale is what the cancellation exists to prevent: a queued movement
     * on a reused track id commands a servo position, an orphan release
     * applies a binding change, and cancelling afterwards cannot take
     * either back.  A notice from the control task -- a gap in the
     * driver's stream -- arrives in the same order, ahead of the events
     * that followed that gap.
     */
    const uint32_t tq_published = atomic_load(&s_tq_published);
    touch_item_t item;
    while (xQueueReceive(s_touch_q, &item, 0) == pdTRUE) {
        const uint32_t missed = touch_seq_take(&s_tq_rx, item.seq);
        s_tq_lost += missed;
        if (missed > 0u || item.lost) {
            touch_stream_broke(stops_now, item.seq, !item.lost);
            lost = true;
        }
        if (item.lost) {
            continue;
        }
        /*
         * Dim after: any event wakes the backlight, and a press that came
         * down on a dim screen reaches no screen, its MOVEs and UP neither.
         * A press on STOP goes on: the control task applied it already, and
         * the router latches it and consumes the marker for it.  So does
         * every press of a frame whose facts say the bench is not idle.
         */
        if (!screen_dim_touch(&s_dim, &item.evt, ui_router_stop_live(),
                              facts, now_ms())) {
            continue;
        }
        const ui_screen_id_t before = ui_router_current();
        ui_router_event(&item.evt);
        /*
         * A navigation, and only a navigation, is taken out before the
         * next event is dispatched.
         *
         * Leaving a bench screen records a disarm, and entering a screen
         * runs its enter() there and then -- the log viewer's reads the
         * card's whole root directory.  Two taps in one drain, HOME and
         * then LOGS, would otherwise leave the disarm sitting in the
         * screen while the walk ran, and the output stays live for as
         * long as that takes.
         *
         * Not after every event.  The servo screen holds one pending
         * command and lets the next overwrite it, so a drag's queued
         * MOVEs collapse to where the finger is now.  Taking each one out
         * as it arrives turns that into a queue of positions the finger
         * has already left, and the horn follows them one link exchange
         * at a time.  A navigation is the one thing that cannot be
         * coalesced away, and nothing else here needs to jump the queue.
         *
         * STOP is unaffected either way: the control task hit-tests its
         * band itself.
         */
        if (ui_router_current() != before) {
            flush_screen_commands(stops_now);
        }
    }
    {
        const uint32_t tail = touch_seq_tail(&s_tq_rx, tq_published);
        if (tail > 0u) {
            s_tq_lost += tail;
            touch_stream_broke(stops_now, tq_published, false);
            lost = true;
        }
    }    return lost;
}

/*
 * The outputs screen's choice, on its way to the control task.
 *
 * The screen runs on app_main and the link belongs to the control task, so
 * this queues rather than writes.  Everything the far end thinks of the
 * choice comes back as a word the control task leaves behind.
 */
void outputs_apply(const outbind_t *b)
{
    if (b == NULL) {
        return;
    }
    static uint32_t seq;            /* the bindings offered, numbered */
    panel_cmd_t pc = { .kind = PANEL_CMD_OUTPUTS, .bind = *b,
                       .outputs_seq = ++seq };
    send_cmd(&pc);
}

void esc_ui_service(void)
{
    static esc_prog_feed_t feed;
    static esc_prog_cmd_t cmd;

    snap_lock();
    feed = s_snap.esc;
    snap_unlock();
    feed.errors = s_prog_asked.asked;
    feed.offs = prog_offs_asked();
    esc_wire_panel_feed(&feed);
    while (uxQueueSpacesAvailable(s_esc_q) > 0u
           && esc_wire_panel_next_cmd(&cmd)) {
        if (xQueueSend(s_esc_q, &cmd, 0) != pdTRUE) {
            break;
        }
    }
    if (esc_wire_panel_card_look()) {
        (void)storage_check();
    }
    /* The files: the log task has the card.  No card call is made here. */
    static bool card_out;

    if (card_out
        && atomic_load(&s_esc_card_answered) == atomic_load(&s_esc_card_sent)) {
        card_out = false;
        esc_wire_panel_card_done(&s_esc_card_done);
    }
    if (!card_out && esc_wire_panel_card_take(&s_esc_card_req)) {
        /* Before the count, which hands the request over. */
        s_esc_card_mount = storage_mount_count();
        atomic_fetch_add(&s_esc_card_sent, 1u);
        card_out = true;
    }
}

void yge_ui_service(void)
{
    static yge_prog_feed_t feed;
    static yge_prog_cmd_t cmd;

    snap_lock();
    feed = s_snap.yge;
    snap_unlock();
    feed.errors = s_prog_asked.asked;
    feed.offs = prog_offs_asked();
    yge_panel_feed(&feed);
    while (uxQueueSpacesAvailable(s_yge_q) > 0u && yge_panel_next_cmd(&cmd)) {
        if (xQueueSend(s_yge_q, &cmd, 0) != pdTRUE) {
            break;
        }
    }
    if (yge_panel_card_look()) {
        (void)storage_check();
    }
    /* The files: the log task has the card.  No card call is made here. */
    static bool card_out;

    if (card_out
        && atomic_load(&s_yge_card_answered) == atomic_load(&s_yge_card_sent)) {
        card_out = false;
        yge_panel_card_done(&s_yge_card_done);
    }
    if (!card_out && yge_panel_card_take(&s_yge_card_req)) {
        /* Before the count, which hands the request over. */
        s_yge_card_mount = storage_mount_count();
        atomic_fetch_add(&s_yge_card_sent, 1u);
        card_out = true;
    }
}
