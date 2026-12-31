/**
 * @file
 * @brief The browser simulator's bench: arming, STOP and its reset, the
 *        output bank, the SERVO screen's link and the bench model, as the
 *        panel's control task runs them while no IOmcu answers.
 *
 * Each function names the panel function it stands for.  What the panel
 * does only with a link (exchanges, the far end's line, CLEAR) has no
 * counterpart: the link never comes up here.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_bench.h"
#include "sim_supply.h"

#include <stddef.h>
#include <string.h>

#include "arming.h"
#include "cmd_judge.h"
#include "cmd_queue.h"
#include "cmd_say.h"
#include "heartbeat.h"
#include "link_host.h"
#include "link_port.h"
#include "log_cadence.h"
#include "outputs.h"
#include "prog_link.h"
#include "rx_cancel.h"
#include "servo_link.h"
#include "stop_latch.h"
#include "telemetry_sim.h"
#include "ui_band.h"
#include "ui_text.h"

/** @brief The clock of the pass under way, ms. */
static uint32_t s_now;
/** @brief The arming policy, as s_arm on the panel. */
static arming_t s_arm;
/** @brief This end's output bank, as s_out on the panel. */
static outputs_t s_out;
/** @brief The STOP reset's machine, as s_stop_latch (panel_stop.c). */
static stop_latch_t s_latch;
/** @brief When the latest STOP was applied, ms. */
static uint32_t s_stop_press_ms;
/** @brief STOP resets completed, as s_stop_resets. */
static uint32_t s_resets;
/** @brief The stops arming_stop_unserved() has seen. */
static uint32_t s_stops_served;
/** @brief A STOP the router latched, for the next pass. */
static bool s_stop_request;
/** @brief A press applied at its DOWN, which the router latches as well.
 *         One mark whatever the presses of a frame: the router latches them
 *         as one. */
static bool s_stop_counted;
/** @brief A completed reset hold, for the next pass, and when it completed. */
static bool s_reset_request;
static uint32_t s_reset_ms;           /**< see s_reset_request */
/** @brief The model and its last sample, as control_task()'s locals. */
static telemetry_sim_t s_sim;
static bench_state_t s_bench;         /**< see s_sim */
/** @brief The model's cadence, as s_log_cad. */
static log_cadence_t s_cad;
/** @brief The link host, never answered; servo_link.c holds it. */
static link_host_t s_host;
/** @brief The programming ports' state; servo_link.c holds it. */
static prog_link_t s_prog;
/** @brief The alert of the pass, for the render side. */
static const char *s_alert;
/** @brief s_alert goes with the STOP that stands (control_alert_keep()). */
static bool s_alert_stop;
/** @brief Errors found, as s_errors_found: a command asked before one is
 *         refused. */
static uint32_t s_errors;
/** @brief Disarms and releases asked, as s_lets_go. */
static uint32_t s_lets_go;
/** @brief A disarm asked and not yet served, and its window. */
static bool s_disarm_request;
static disarm_hold_t s_disarm_hold;   /**< see s_disarm_request */

/** @brief Commands the queue holds; s_cmd_q holds 8 on the panel. */
#define SIM_CMD_Q 8

/** @brief A command and the counts it was asked under, as panel_cmd_t. */
typedef struct {
    servo_cmd_t  sv;     /**< the command */
    cmd_counts_t asked;  /**< the counts of the frame that posted it */
} sim_cmd_t;

static sim_cmd_t s_cmd[SIM_CMD_Q];  /**< the queue, as s_cmd_q */
static int s_cmd_head;              /**< its oldest entry */
static int s_cmd_count;             /**< its entries */

/** @brief control_alert(): the band shows @p text. */
static void alert(const char *text)
{
    s_alert = text;
    s_alert_stop = false;
}

/**
 * @brief link_port_t.exchange: no IOmcu, so nothing answers.
 * @return always false
 */
static bool no_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                        link_msg_t *reply)
{
    (void)ctx;
    (void)h;
    (void)req;
    (void)reply;
    return false;
}

/** @brief link_port_t.now_ms: the pass's clock. */
static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return s_now;
}

/** @brief The port servo_link.c writes through: nothing is carried. */
static const link_port_t k_port = {
    .exchange = no_exchange, .now_ms = port_now, .ctx = NULL,
    .between = NULL,
};

/** @brief disarm_here() (panel_arm.c) with the link down. */
static void disarm_here(void)
{
    arming_request_disarm(&s_arm);
    outputs_arm(&s_out, false, s_now);
    servo_link_let_go();
}

/** @brief servo_ctx_armed() (main.c). */
static bool ctx_armed(void *ctx)
{
    (void)ctx;
    return outputs_armed(&s_out);
}

/** @brief servo_ctx_stopped() (main.c). */
static bool ctx_stopped(void *ctx)
{
    (void)ctx;
    return arming_stopped(&s_arm);
}

/** @brief servo_ctx_alert() (main.c): the resume alerts need a link. */
static void ctx_alert(void *ctx, servo_link_alert_t a)
{
    (void)ctx;
    if (a == SERVO_LINK_ALERT_SBUS_SERVO) {
        alert(TR(ALERT_SBUS_SERVO));
    }
}

/** @brief servo_ctx_disarm() (main.c). */
static void ctx_disarm(void *ctx, bool link_up)
{
    (void)ctx;
    (void)link_up;
    disarm_here();
}

/** @brief servo_ctx_stop_count() (main.c). */
static uint32_t ctx_stop_count(void *ctx)
{
    (void)ctx;
    return arming_stop_count(&s_arm) + s_errors;
}

/** @brief servo_ctx_arm_surfaces() (main.c). */
static void ctx_arm_surfaces(void *ctx, uint32_t ask)
{
    (void)ctx;
    arming_request_arm_owner(&s_arm, s_now, OUT_ROLE_BIT(OUT_ROLE_SURFACE),
                             ask, ARMING_OWNER_SERVO);
}

/** @brief servo_ctx_refuse_arm() (main.c): the refusal, with the link's
 *         reason. */
static void ctx_refuse_arm(void *ctx, uint32_t ask, servo_link_refuse_t why)
{
    (void)ctx;
    arming_refuse_ask(&s_arm, ask);
    if (why == SERVO_LINK_REFUSE_LINK) {
        alert(TR(RXP_ARM_NOLINK));
    }
}

/** @brief k_servo_ctx (main.c). */
static const servo_link_ctx_t k_servo_ctx = {
    .host = &s_host, .port = &k_port, .prog = &s_prog, .ctx = NULL,
    .armed = ctx_armed, .stopped = ctx_stopped, .alert = ctx_alert,
    .disarm = ctx_disarm, .stop_count = ctx_stop_count,
    .arm_surfaces = ctx_arm_surfaces, .arm_bank = NULL,
    .refuse_arm = ctx_refuse_arm,
};

/** @brief read_inputs() (panel_stop.c) with the link down and no supply. */
static void latch_inputs(stop_latch_in_t *in)
{
    in->now_ms      = s_now;
    in->pressed     = arming_pressed_count(&s_arm);
    in->press_ms    = s_stop_press_ms;
    in->breaks      = 0u;
    in->break_ms    = 0u;
    in->held        = arming_held(&s_arm);
    in->link_up     = false;
    in->local_on    = outputs_armed(&s_out) || sim_supply_on();
    in->supply_page = false;
    in->prog_page   = false;
}

/** @brief io_read() (panel_stop.c): no IOmcu answers. */
static bool latch_read(void *ctx, uint8_t page, uint8_t reg, uint16_t *out)
{
    (void)ctx;
    (void)page;
    (void)reg;
    *out = 0u;   /* nothing read */
    return false;
}

/** @brief io_resume() (panel_stop.c). */
static void latch_resume(void *ctx)
{
    (void)ctx;
    ++s_resets;
    arming_stop_release(&s_arm);
}

/** @brief io_refresh() (panel_stop.c). */
static void latch_refresh(void *ctx, stop_latch_in_t *in)
{
    (void)ctx;
    latch_inputs(in);
}

/** @brief k_io (panel_stop.c); CLEAR has nobody to go to. */
static const stop_latch_io_t k_latch_io = {
    .ctx = NULL, .read = latch_read, .resume = latch_resume, .clear = NULL,
    .refresh = latch_refresh,
};

void sim_bench_init(uint32_t now_ms)
{
    s_now = now_ms;
    memset(&s_bench, 0, sizeof(s_bench));
    telemetry_sim_init(&s_sim, NULL);
    /* A sample from the start: its SIMULATED flag is the watermark, which
     * covers the first frame too. */
    telemetry_sim_step(&s_sim, 0.0f, 0.0f, &s_bench);
    sim_supply_init(now_ms);
    log_cadence_init(&s_cad, now_ms);
    outputs_init(&s_out, now_ms);
    /* PANEL_CH_THROTTLE (panel_bench.h) is channel 0. */
    (void)outputs_set_role(&s_out, 0u, OUT_ROLE_THROTTLE);
    arming_init(&s_arm, now_ms, HEARTBEAT_SETTLE_MS);
    arming_set_line_wait(&s_arm, ARMING_LINE_WAIT_MS);
    link_host_init(&s_host, now_ms);
    prog_link_init(&s_prog);
    servo_link_init(&k_servo_ctx);
    stop_latch_in_t in = { 0 };
    latch_inputs(&in);
    stop_latch_init(&s_latch, &in);
}

bool sim_bench_stop_press(void)
{
    const bool latched = arming_held(&s_arm);
    /* stop_pressed_here() (panel_stop.c). */
    arming_stop_pressed(&s_arm);
    s_stop_press_ms = s_now;
    s_stop_counted = true;
    return latched;
}

void sim_bench_stop_request(void)
{
    if (s_stop_counted) {
        s_stop_counted = false;   /* the press the DOWN applied */
        return;
    }
    s_stop_request = true;
}

void sim_bench_stop_dropped(void)
{
    s_stop_counted = false;
}

void sim_bench_reset_request(void)
{
    s_reset_request = true;
    s_reset_ms = s_now;
}

/** @brief stop_reset_service() (panel_stop.c). */
static void reset_service(void)
{
    stop_latch_in_t in = { 0 };
    latch_inputs(&in);
    in.hold_done = s_reset_request;
    in.hold_ms = s_reset_ms;
    s_reset_request = false;
    switch (stop_latch_run(&s_latch, &in, &k_latch_io)) {
    case STOP_LATCH_GIVE_UP:
        alert(TR(ALERT_STOP_NO_CONFIRM));
        break;
    case STOP_LATCH_REFUSED:
        alert(TR(ALERT_STOP_HOLD_BROKEN));
        break;
    default:
        break;
    }
}

/** @brief panel_disarm_pending() (panel_arm.c). */
static bool disarm_pending(void)
{
    return arming_disarm_pending(s_disarm_request, arming_owner(&s_arm),
                                 arming_ask(&s_arm), rx_cancel_upto());
}

/** @brief service_disarm() (panel_arm.c) with the link down: nobody is told,
 *         so the request ends when its window does. */
static void service_disarm(void)
{
    bool owed = false;
    if (disarm_pending()) {
        s_disarm_request = true;
    }
    if (servo_link_take_release()) {
        owed = true;
    }
    if (s_disarm_request) {
        disarm_hold_seen(&s_disarm_hold, s_now);
        disarm_here();
        if (disarm_hold_ends(&s_disarm_hold, false, s_now)) {
            s_disarm_request = false;
        }
        owed = true;
    }
    if (owed) {
        servo_link_service(false);
    }
}

/** @brief cmd_counts_now() (panel_arm.c). */
static cmd_counts_t counts_now(void)
{
    cmd_counts_t c = {
        .stops = arming_stop_count(&s_arm), .lets_go = s_lets_go,
        .resets = s_resets, .errors = s_errors,
        .pressed = arming_pressed_count(&s_arm),
    };
    return c;
}

/** @brief cmd_kind() (panel_arm.c) for a command of SERVO. */
static cmd_kind_t servo_kind(const servo_cmd_t *sv)
{
    switch (sv->kind) {
    case SERVO_CMD_ARM:
        return sv->bank ? CMD_KIND_ARM_BANK : CMD_KIND_ARM_SERVO;
    case SERVO_CMD_DISARM:
        return sv->bank ? CMD_KIND_DISARM_BANK : CMD_KIND_OTHER;
    case SERVO_CMD_POSITION:
    case SERVO_CMD_CENTER:
    case SERVO_CMD_SWEEP:
    case SERVO_CMD_HOLD:
        return CMD_KIND_DRIVE;
    default:
        return CMD_KIND_OTHER;
    }
}

/**
 * @brief The alert of a command cmd_judge() did not let through, as
 *        arm_refused_say() and arm_overtaken_say() (panel_arm.c) post it
 *        for what can happen here.
 */
static void judged_say(cmd_verdict_t v, const cmd_facts_t *f,
                       const cmd_after_t *after)
{
    if (v == CMD_HELD) {
        alert(TR(ALERT_STOP_HELD));
        s_alert_stop = true;
        return;
    }
    const ui_text_id_t say = cmd_say_arm(v, f, after);
    if (say != TX_COUNT) {
        alert(ui_tr(say));
    }
}

/**
 * @brief cmd_counts() (panel_arm.c): whether a command still counts.  The
 *        touch stream never loses an event here, so the second look sees
 *        the same stream as the first.
 * @param q the command
 * @return true to carry it out
 */
static bool cmd_go(const sim_cmd_t *q)
{
    cmd_facts_t f = { .kind = servo_kind(&q->sv) };
    f.owner = arming_owner(&s_arm);
    f.asked = q->asked;
    f.now = counts_now();
    if (cmd_kind_arms(f.kind)) {
        f.held = arming_held(&s_arm);
    }
    cmd_verdict_t v = cmd_judge(&f, NULL);
    judged_say(v, &f, NULL);
    if (v == CMD_PUMP) {
        cmd_after_t after = { .now = counts_now(),
                              .held = arming_held(&s_arm) };
        v = cmd_judge(&f, &after);
        judged_say(v, &f, &after);
    }
    if (v != CMD_GO && cmd_kind_arms(f.kind)) {
        arming_refuse_ask(&s_arm, q->sv.ask);
    }
    return v == CMD_GO;
}

/** @brief drain_commands() (panel_arm.c) for SERVO's commands. */
static void drain_commands(void)
{
    while (s_cmd_count > 0) {
        const sim_cmd_t q = s_cmd[s_cmd_head];
        s_cmd_head = (s_cmd_head + 1) % SIM_CMD_Q;
        --s_cmd_count;
        service_disarm();
        if (cmd_go(&q)) {
            servo_link_apply(q.sv, false, q.asked.stops + q.asked.errors);
        }
    }
}

/** @brief service_arming() (panel_arm.c) with the link down. */
static void service_arming(void)
{
    if (s_stop_request) {
        s_stop_request = false;
        arming_stop_pressed(&s_arm);
        s_stop_press_ms = s_now;
    }
    service_disarm();
    if (arming_stop_unserved(&s_arm, &s_stops_served)) {
        servo_link_let_go();
    }
    reset_service();
    arming_line_nobody(&s_arm);
    switch (arming_step(&s_arm, s_now)) {
    case ARMING_ACT_DISARM:
        outputs_arm(&s_out, false, s_now);
        servo_link_let_go();
        break;
    case ARMING_ACT_ARM: {
        arming_hs_facts_t facts = { .link_up = false, .port_taken = false };
        if (arming_handshake_step(&s_arm, ARMING_HS_HANDED, &facts, s_now)
            == ARMING_HS_PROG) {
            alert(TR(ALERT_ARM_PROG));
            break;
        }
        servo_link_let_go();
        servo_link_service(false);
        facts.rate_settled = true;
        if (arming_handshake_step(&s_arm, ARMING_HS_PREPARED, &facts, s_now)
            == ARMING_HS_LOCAL) {
            outputs_arm_roles(&s_out,
                              (uint8_t)(arming_roles(&s_arm) & OUT_ROLES_ALL),
                              s_now);
        }
        break;
    }
    default:
        break;
    }
}

/**
 * @brief error_act() (panel_supply.c) for an error of the supply, whose
 *        output is off already: every error switches every output off, so an
 *        ARMED bench, or one with an ARM waiting, goes to SAFE.
 */
static void error_found(void)
{
    ++s_errors;
    (void)stop_latch_error(&s_latch);
    if (arming_link_needed(&s_arm, outputs_armed(&s_out))) {
        s_disarm_request = true;
        service_disarm();
    }
}

void sim_bench_pass(uint32_t now_ms)
{
    s_now = now_ms;
    /* control_pump(): a healthy touch controller answers every poll. */
    arming_touch_seen(&s_arm, now_ms);
    arming_touch_poll(&s_arm, now_ms);
    service_arming();
    drain_commands();
    /* supply_pump() and the supply's commands: an ON is judged against the
     * counts as they stand after this pass's stops. */
    cmd_on_counts_t on_now;
    sim_bench_on_counts(&on_now);
    const sim_supply_out_t so =
        sim_supply_pass(now_ms, &on_now, arming_held(&s_arm));
    if (so.error) {
        error_found();
    }
    if (so.alert != NULL) {
        alert(so.alert);
        s_alert_stop = so.stop;
    }
    outputs_step(&s_out, now_ms);
    servo_link_service(false);
    /* advance_model_and_log(): the model at its cadence, throttle 0. */
    float step_s = 0.0f;
    if (log_cadence_model_due(&s_cad, now_ms, false, &step_s)) {
        telemetry_sim_step(&s_sim, 0.0f, step_s, &s_bench);
    }
}

void sim_bench_servo(const servo_cmd_t *sv, const sim_snap_t *asked)
{
    if (s_cmd_count >= SIM_CMD_Q) {
        return;   /* the screens post at most one a frame */
    }
    /* cmd_facts_of() and send_cmd() (panel_render.c). */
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
    c.servo = true;
    c.bank = sv->bank;
    c.ends_sweep = sv->ends_sweep;
    if ((size_t)sv->kind < sizeof(k_servo)) {
        c.ask = (cmdq_ask_t)k_servo[sv->kind];
    }
    sim_cmd_t q = {
        .sv = *sv,
        .asked = { .stops = asked->stops, .lets_go = s_lets_go,
                   .resets = asked->resets, .errors = asked->errors,
                   .pressed = asked->pressed },
    };
    const uint32_t acts = cmdq_offer_acts(&c);
    if ((acts & CMDQ_OFFER_LETS_GO) != 0u) {
        const uint32_t gen = ++s_lets_go;
        if ((acts & CMDQ_OFFER_HOLD) != 0u) {
            q.asked.lets_go = gen;
        }
    }
    if ((acts & CMDQ_OFFER_DISARM) != 0u) {
        s_disarm_request = true;
    }
    if ((acts & CMDQ_OFFER_RELEASE) != 0u) {
        servo_link_ask_release();
    }
    if ((acts & CMDQ_OFFER_HOLD) != 0u) {
        servo_link_ask_hold();
    }
    s_cmd[(s_cmd_head + s_cmd_count) % SIM_CMD_Q] = q;
    ++s_cmd_count;
}

void sim_bench_snap(sim_snap_t *out)
{
    out->armed       = outputs_armed(&s_out);
    out->armed_roles = outputs_armed_roles(&s_out);
    out->arm_wanted  = arming_link_needed(&s_arm, out->armed);
    out->held        = arming_held(&s_arm);
    out->stops       = arming_stop_count(&s_arm);
    out->pressed     = arming_pressed_count(&s_arm);
    out->resets      = s_resets;
    out->errors      = s_errors;
    out->lets_go     = s_lets_go;
    out->arm_refused = arming_refused_ask(&s_arm);
    out->run_seconds = arming_run_seconds(&s_arm);
    out->bench       = s_bench;
}

const char *sim_bench_take_alert(bool *stop_kept)
{
    const char *a = s_alert;
    *stop_kept = s_alert_stop;
    s_alert = NULL;
    s_alert_stop = false;
    return a;
}

bool sim_bench_stop_stands(void)
{
    return arming_held(&s_arm)
           || stop_latch_state(&s_latch) != STOP_LATCH_UNLATCHED;
}

void sim_bench_on_counts(cmd_on_counts_t *out)
{
    memset(out, 0, sizeof(*out));
    out->stops = arming_stop_count(&s_arm);
    out->pressed = arming_pressed_count(&s_arm);
    out->resets = s_resets;
    out->errors = s_errors;
    out->offs = sim_supply_offs();
}
