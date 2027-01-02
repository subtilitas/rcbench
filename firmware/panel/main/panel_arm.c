/**
 * @file
 * @brief The bench's arm on the control task: the state the loop starts from, the
 * watch on an arm until the render side has seen it, the run's totals, the
 * latched stop and the act the arming policy asks for, the OUTPUTS screen's
 * binding onto the IOmcu's output pages, disarming wherever it was
 * asked for, one motor command, and the screens' commands in their order.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "arming.h"
#include "endpoints_link.h"
#include "log_event.h"
#include "panel.h"
#include "panel_arm.h"
#include "panel_bench.h"
#include "panel_cmd.h"
#include "panel_control.h"
#include "panel_control_settings.h"
#include "panel_esc.h"
#include "panel_hitec.h"
#include "panel_kst.h"
#include "panel_link.h"
#include "panel_log_run.h"
#include "panel_outputs.h"
#include "panel_poll.h"
#include "panel_bustel.h"
#include "panel_rx.h"
#include "panel_services.h"
#include "panel_settings.h"
#include "panel_stop.h"
#include "panel_supply.h"
#include "panel_touch.h"
#include "panel_yge.h"
#include "prog_hold.h"
#include "rx_cancel.h"
#include "bench_state.h"
#include "bind_link.h"
#include "cmd_judge.h"
#include "cmd_say.h"
#include "cmd_queue.h"
#include "fw_c6.h"
#include "heartbeat.h"
#include "esc_link.h"
#include "hitec_link.h"
#include "kst_link.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_pages_bind.h"
#include "link_pages_control.h"
#include "link_pages_outputs.h"
#include "link_pages_status.h"
#include "motor_screen.h"
#include "out_bind.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "outputs_screen.h"
#include "panel_ble_sec.h"
#include "panel_devupd.h"
#include "panel_node_motor.h"
#include "panel_pair.h"
#include "panel_rio_prog.h"
#include "panel_pnode.h"
#include "panel_srv.h"
#include "prog_link.h"
#include "sense_link.h"
#include "servo_link.h"
#include "servo_node_target.h"
#include "servo_source.h"
#include "start_clear.h"
#include "supply.h"
#include "supply_link.h"
#include "telemetry_sim.h"
#include "tone_link.h"
#include "touch_loss.h"
#include "ui_band.h"
#include "ui_text.h"

/**
 * @brief A percentage, 0 to 100, as a position in OUT_SPAN units; values
 *        outside the range clamp.
 * @param pct the percentage; NaN counts as 0
 * @return 0 to OUT_SPAN (1000), rounded
 */
static uint16_t pct_to_span(float pct)
{
    if (!(pct > 0.0f)) {
        return 0u;
    }
    if (pct >= 100.0f) {
        return (uint16_t)OUT_SPAN;
    }
    return (uint16_t)((pct * (float)OUT_SPAN / 100.0f) + 0.5f);
}

/**
 * @brief Whether a servo programmer holds a port: a local one
 *        (s_prog_taken), or a session on a servo node port
 *        (panel_rio_prog.h).  Programming and an armed bench are exclusive.
 * @return true when a servo programmer holds a port
 */
static bool prog_or_node(void)
{
    return s_prog_taken || panel_rio_prog_held();
}

/*
 * The arm in flight, control task only.  An arm's two stamps are kept from
 * the moment it is taken, because the exchanges that apply it can take two
 * seconds, and the watch starts once it is applied.
 */
/** @brief The command's loss_gen when the arm in flight was taken. */
static uint32_t    s_arm_take_gen;
/** @brief s_drv_gaps when the arm in flight was taken. */
static uint32_t    s_arm_take_drv;
/** @brief The watch on the arm in flight. */
static arm_watch_t s_arm_watch;

/**
 * @brief The stop count this task has already let go for; see
 *        service_arming().
 */
static uint32_t    s_stops_served;
/** @brief When the outstanding disarm started holding the safety line down;
 *         it may for ARMING_DISARM_INHIBIT_MS (disarm_hold_ends()). */
static disarm_hold_t s_disarm_hold;

/**
 * @brief A percentage, 0 to 100, as hundredths of throttle travel, 0 to
 *        LINK_THROTTLE_MAX; values outside the range clamp.
 * @param pct the percentage; NaN counts as 0
 * @return 0 to LINK_THROTTLE_MAX (10000), in steps of 0.01%, rounded
 */
static uint16_t pct_to_hundredths(float pct)
{
    if (!(pct > 0.0f)) {
        return 0u;
    }
    if (pct >= 100.0f) {
        return (uint16_t)LINK_THROTTLE_MAX;
    }
    return (uint16_t)((pct * 100.0f) + 0.5f);
}

/*
 * The bench's own state, before the loop that maintains it.
 *
 * The last line is the one with a consequence outside this file:
 * s_pump_live tells exchange() that a control task exists, so the wait for a
 * link reply pumps the renderer instead of standing still.  Before this
 * point there is no such task and nothing to pump.
 */
void control_setup(telemetry_sim_t *sim, bench_state_t *bench)
{
    memset(bench, 0, sizeof(*bench));
    telemetry_sim_init(sim, NULL);
    /*
     * The panel's throttle is a channel in an output bank, under the same
     * arming and staleness rules as the IOmcu's outputs.  The slew is
     * not shared: this bank takes the `Ramp limit` setting and a bound
     * throttle channel on the IOmcu takes none, so the two ends do
     * answer that one differently.  Only this bank's answer is read, and
     * only while the link is down.
     */
    outputs_init(&s_out, now_ms());
    (void)outputs_set_role(&s_out, PANEL_CH_THROTTLE, OUT_ROLE_THROTTLE);
    (void)outputs_set_slew(&s_out, PANEL_CH_THROTTLE,
                           control_settings()->ramp);
    arming_init(&s_arm, now_ms(), HEARTBEAT_SETTLE_MS);
    /* And past the settle an arm waits for the far end's own word on the
     * line; see far_line_trusted(). */
    arming_set_line_wait(&s_arm, ARMING_LINE_WAIT_MS);
    /* No stop latched and no reset waiting: a restart clears the latch, and
     * the bench starts SAFE with every output off. */
    stop_reset_init();
    /* The supply starts switched off, its readings those of an off output. */
    supply_sim_init(&s_supply_sim);
    supply_sim_step(&s_supply_sim, 0.0f, &s_supply);
    supply_link_init(&s_supply_link);
    sense_link_init(&s_sense_link);
    servo_source_init(&s_servo_source);
    tone_link_init(&s_tone_link);
/// @cond X_MACRO
#define PROG_INIT(name, NAME, panel, kind, wait) \
    name##_link_init(&s_##name##_link);
    PROG_FAMILIES(PROG_INIT)
#undef PROG_INIT
/// @endcond
    rx_init();
    bustel_init();
    prog_link_init(&s_prog_link);
    s_supply_ms      = now_ms();
    s_supply_step_ms = now_ms();
    s_pump_live = true;
}

/*
 * The run's charge and energy, counted here from what is shown -- the ESC's
 * readings over the link, the model's while it is down -- so one count runs
 * through the whole run whatever the source does; see bench_totals_t.
 * Control task only.  s_totals_ms is when it last counted.
 */
bench_totals_t s_totals;
uint32_t       s_totals_ms;
/* The run's totals of the supply's readings (s_rail, panel_poll.c), counted
 * over the same steps as s_totals.  Control task only. */
bench_totals_t s_rail_totals;

/**
 * @brief An arm was applied: number it, and watch it until the render side has
 * seen it.  The snapshot carries the number; the render side acknowledges it
 * at the end of a frame that began with the bench armed and found no loss.
 */
static void arm_applied(void)
{
    /* A run starts with nothing counted. */
    bench_totals_reset(&s_totals);
    bench_totals_reset(&s_rail_totals);
    s_totals_ms = now_ms();
    ++s_arm_gen;
    arm_watch_begin(&s_arm_watch, s_arm_take_gen, s_arm_take_drv, s_arm_gen);
}

/**
 * @brief A touch loss before the render side has seen an arm: the one answer
 *        to it, from every place that looks.
 *
 * Until the render side has seen the bench armed, a loss there is answered
 * by cancelling screens that still believe the bench is disarmed, which
 * posts no disarm: the render side reads the snapshot at the start of its
 * frame, so a frame can begin before this arm was published and find a loss
 * after.  So a loss of either kind between the taking and that
 * acknowledgement -- the render side dropping gestures, or a gap this task
 * found in the driver's stream -- is a stop here.  After the
 * acknowledgement a loss is seen by the render side against an armed bench
 * and answered there.
 *
 * A stop and not a disarm, because control_pump() looks inside every
 * exchange's wait, where a disarm cannot write the far end:
 * arming_stop() drops the heartbeat now, the IOmcu fails safe within
 * HEARTBEAT_MAX_GAP_MS (150ms) whatever this task is waiting for, and the
 * next service_arming() disarms the bank and the far end and switches the
 * supply's output off (supply_follow_stops()).  A queued drive command
 * carries the old stop count and is dropped.  The heartbeat stays withheld
 * until the next arm; the operator repeats the hold.
 */
void arm_watch_look(void)
{
    if (outputs_armed(&s_out)
        && arm_watch_lost(&s_arm_watch, atomic_load(&s_loss_gen),
                          atomic_load(&s_drv_gaps), atomic_load(&s_arm_ack))) {
        arming_stop(&s_arm);
        log_event_here(LOG_EVT_ERROR, LOG_SITE_TOUCH);
        control_alert(TR(ALERT_TOUCH_LOST_ARMING));
    }
}

/*
 * The look at the touch stream for an arm still being handed over, once
 * per pass and after the snapshot is published.  control_pump() looks too,
 * inside every exchange's wait, with the same answer (arm_watch_look());
 * this is the look that also ends the watch once the bench is no longer
 * armed.
 */
void arm_watch_service(void)
{
    if (!outputs_armed(&s_out)) {
        arm_watch_end(&s_arm_watch);
        return;
    }
    arm_watch_look();
}

/*
 * The latched stop, and then the act the arming policy asks for.
 *
 * link_up is passed in because an arm and a disarm are written to the
 * IOmcu's control page only while the link is up.  The flag is the
 * control loop's own and is published nowhere this could read it.
 */
bool panel_disarm_pending(void)
{
    return arming_disarm_pending(atomic_load(&s_disarm_request),
                                 arming_owner(&s_arm), arming_ask(&s_arm),
                                 rx_cancel_upto());
}

/**
 * @brief A disarm that was asked for, whether or not its queue entry
 *        survived.
 *
 * Doing it twice is doing it once: the policy, the bank and the far end all
 * take the same state again.  Called between queue entries as well as before
 * the drain, because a backlog of servo positions can hold the drain for
 * seconds -- three exchanges each -- and a disarm must not wait behind
 * commands that were asked for before it.
 * @param link_up true to write the disarm to the IOmcu as well
 */
static void service_disarm(bool link_up)
{
    bool owed = false;

    if (panel_disarm_pending()) {
        /* The receiver's cancellation (rx_cancel.h) is a number that stays:
         * an arm it covers is disarmed in whichever pass finds it, owner
         * set at once or later, and never another screen's arm. */
        atomic_store(&s_disarm_request, true);
    }
    if (servo_link_take_release()) {
        owed = true;
    }

    if (atomic_load(&s_disarm_request)) {
        disarm_hold_seen(&s_disarm_hold, now_ms());
        const bool told = disarm_here(link_up);
        /*
         * The request stands until the far end has taken it, or until the
         * line has been down long enough that the far end has failed safe
         * on its own account (disarm_hold_ends()).
         */
        if (disarm_hold_ends(&s_disarm_hold, told, now_ms())) {
            atomic_store(&s_disarm_request, false);
        }
        owed = true;
    }

    /* Whichever of the two it was, the position it let go of is settled
     * here rather than at the end of the drain, behind whatever else is
     * queued. */
    if (owed) {
        servo_link_service(link_up);
    }
}

/** @brief The fault bitmap of the newest answer to the line question of the
 *         arm under way (far_line_trusted()).  Control task only. */
static uint16_t s_line_faults;
/** @brief The arm under way has had an answer to its line question. */
static bool s_line_known;

/**
 * @brief The alert for an arm the IOmcu refused or never came to trust
 *        the line for (ui_band_arm_refused()): the bitmap the band shows,
 *        its heartbeat bit taken from the arm's own line answer where it
 *        had one, which is newer than the 500ms STATUS read.
 * @return The alert, in the language showing.
 */
static const char *arm_refused_alert(void)
{
    uint16_t faults = far_end_faults_shown();
    if (s_line_known) {
        faults = (uint16_t)((faults & ~(uint16_t)LINK_FAULT_HEARTBEAT)
                            | (s_line_faults
                               & (uint16_t)LINK_FAULT_HEARTBEAT));
    }
    return ui_tr(ui_band_arm_refused(faults, control_settings()->hw_stop));
}

/**
 * @brief The latched stop and the act the arming policy asks for, once a
 *        pass of the control task: the router's backstop STOP unless the
 *        pump counted the same press, the let-go every stop owes, the
 *        supply, then the arm or the disarm.
 * @param link_up whether the link to the IOmcu answers
 */
void service_arming(bool link_up)
{
    /* The servo node's half of the bench's state first: a SAFE it asks of
     * the local bench is served by service_disarm() below. */
    panel_pair_service();
    panel_node_motor_service();   /* a MOTOR & ESC run on the node */
    /*
     * STOP latches rather than clearing on the next frame: a stop that lasts
     * one frame is one the IOmcu may never see, and its monostable holds
     * for longer than a frame.  A pressed STOP is released by its reset
     * alone, a hold of STOP for 2s (stop_reset_service()); an arm is
     * refused while it stands.
     *
     * This is the router's backstop for a press the pump's own hit test
     * missed; a press it saw has already been applied there.
     */
    if (atomic_exchange(&s_stop_request, false)
        && atomic_exchange(&s_stop_counted, 0u) == 0u) {
        stop_pressed_here();                /* the band's STOP, pressed */
    }

    /*
     * Every stop lets go of what was being driven, whether or not the bench
     * was armed and whichever thing raised it -- a press, the far end, touch
     * that stopped answering.  A bench that was not armed still had a servo
     * held, and nothing else would have released it: the position would go on
     * being refreshed every 100ms, over the top of an outputs binding made
     * later.
     */
    service_disarm(link_up);

    if (arming_stop_unserved(&s_arm, &s_stops_served)) {
        throttle_to_zero();
        servo_link_let_go();
    }
    supply_follow_stops();
    /* After the let-go: the reset is confirmed on a bench that reads off. */
    stop_reset_service(link_up);

    /*
     * One place decides, and it is the one under test.  A disarm here is the
     * policy's, not this loop's: a latched stop, dead touch, or an arm that
     * finished settling.
     */
    /*
     * An arm past its settle asks the far end whether it trusts the line,
     * once a pass until it does or the bound has passed; a yes that comes
     * back past the bound arms nothing.  With no far end there is nobody to
     * ask and the settle alone decides, however late this pass is.  The exchange pumps, so a STOP can land in
     * it: the policy then holds no arm and drops the answer.
     *
     * A question nobody answers is the link going quiet under a waiting
     * arm, and is stopped here as poll_far_end() stops it on its own edge:
     * left to the policy it would run past the bound and be given up, and
     * the poll would then find no arm to stop.
     */
    if (!link_up) {
        arming_line_nobody(&s_arm);
    } else if (arming_line_wanted(&s_arm, now_ms())) {
        bool answered = true;
        uint16_t bits = 0u;
        const bool trusted = far_line_trusted(&answered, &bits);
        if (answered) {
            s_line_faults = bits;
            s_line_known  = true;
            arming_line_report(&s_arm, trusted);
        } else if (arming_link_lost(&s_arm, outputs_armed(&s_out))) {
            far_end_stop_here();
        }
    }

    const bool was_touch_dead = arming_touch_dead(&s_arm, now_ms());
    const arming_action_t act = arming_step(&s_arm, now_ms());
    switch (act) {
    case ARMING_ACT_DISARM:
        outputs_arm(&s_out, false, now_ms());
        throttle_to_zero();
        servo_link_let_go();
        if (was_touch_dead) {
            log_event_here(LOG_EVT_ERROR, LOG_SITE_TOUCH);
            control_alert(TR(ALERT_TOUCH_STOPPED));
        }
        if (link_up) {
            link_msg_t ack = { 0 };
            (void)control_write(false, &ack);
        }
        break;
    case ARMING_ACT_ARM: {
        link_msg_t ack = { 0 };
        const uint32_t quiet = s_unanswered;
        /*
         * Each point of the handshake is decided by arming_handshake_step()
         * from what this loop learned for it; the writes, the alerts and
         * the bank stay here.
         */
        arming_hs_facts_t facts = { .link_up    = link_up,
                                    .port_taken = prog_or_node() };
        if (arming_handshake_step(&s_arm, ARMING_HS_HANDED, &facts, now_ms())
            == ARMING_HS_PROG) {
            control_alert(panel_esc_taken() ? TR(ALERT_ARM_ESC)
                                                     : TR(ALERT_ARM_PROG));
            break;
        }
        /*
         * An arm starts from nothing, and this is where that is made true
         * rather than hoped for.  ARM and THROTTLE travel in one
         * transaction, so a command left over from before the disarm is the
         * first thing the far end acts on -- and it steps straight to it.
         * The IOmcu's throttle is bank channel 8, off the CHAN_CFG
         * page that addresses channels 0 to 7, so its slew is never
         * configured and stays at the zero outputs_init() left: there is no
         * ramp on that channel at any time.
         *
         * Every disarm returns the command to zero as well.  A disarm that
         * forgot to would be a motor stepping to its old position on a bench
         * the operator had just stopped, and there has been one.
         */
        throttle_to_zero();
        servo_link_let_go();
        /*
         * And the surfaces are centered before the arm, not after it.  The far
         * end applies ARM and stamps every channel's clock before it steps its
         * outputs, so a channel still holding a position at that moment
         * renders it for as long as the center takes to arrive.
         */
        servo_link_service(link_up);
        facts.release_owed = link_up && servo_link_release_owed();
        /* Asked only where the answer decides: asking can take an
         * exchange. */
        facts.rate_settled = !link_up || facts.release_owed
                             || servo_link_rate_settled();
        /*
         * And the throttle's pulse endpoints, owed or blocked by the last
         * answer.  This task pays the debt (endpoints_service(), at the
         * poll), so no payment is under way while this runs.  An edit the
         * settings screen publishes during the CLEAR is asked about again
         * after it, and one during the frame that arms after that.
         */
        facts.endpoints_blocked = endpoints_blocked(&s_endpoints);
        switch (arming_handshake_step(&s_arm, ARMING_HS_PREPARED, &facts,
                                      now_ms())) {
        case ARMING_HS_SERVO_HELD:
            /*
             * The release did not land, so the far end still holds the
             * position.  Arming now would render it before anything else
             * reached it, so the arm is refused and the debt stays; the next
             * attempt starts by paying it.
             *
             * Only while there is a link.  With none, the debt cannot be paid
             * by anybody and nothing at the far end is being armed either, so
             * refusing would leave the panel unable to arm its own bank --
             * the simulator included -- until an IOmcu answered again.
             * What the far end must not do meanwhile is arm; see
             * poll_far_end().
             */
            arm_write_failed(quiet, TR(ALERT_SERVO_NOT_RELEASED));
            break;
        case ARMING_HS_SERVO_RATE:
            /* The far end may hold a rate faster than the surfaces' servos
             * take, and nothing here knows otherwise; refused like an
             * unpaid release, and asked again on the next attempt. */
            arm_write_failed(quiet, TR(ALERT_SERVO_RATE));
            break;
        case ARMING_HS_ENDPOINTS:
            /*
             * Idle pulse and Full pulse not in force at the far end: owed,
             * or refused or stored otherwise by the last answer.  The frame
             * that arms carries no CHAN_CFG, so the throttle would run on
             * whatever range the far end holds.  Refused like an unpaid
             * release, nothing written; the alert names what to change,
             * and the operator holds ARM again.
             */
            arm_write_failed(
                quiet, motor_endpoints_alert(endpoints_block(&s_endpoints)));
            break;
        case ARMING_HS_CLOSED:
            /* Past the arm's deadline before CLEAR; see below. */
            control_alert(arm_refused_alert());
            break;
        case ARMING_HS_GO: {
            /*
             * Two exchanges: CLEAR on its own, then the frame that arms.
             * Each can wait a second, and what the operator wants can change
             * between them: the pump runs inside both and applies a stop,
             * and a disarm can be posted while the clear is still on the
             * wire.  Asked again before the write that actually arms,
             * because after it the far end is driving and nothing here can
             * take it back for the length of a timeout.
             *
             * CLEAR travels first and alone.  The far end checks ARM against
             * its failsafe before it applies a CLEAR from the same frame, so
             * a frame carrying both is refused with NOT_ARMED exactly when
             * the clear was needed.  The frame that arms carries ARM,
             * THROTTLE and the pole count together, so the run starts on the
             * count that was sent or does not start; control_arm() says why.
             */
            /*
             * And the arm's deadline, the one its wait for the line ended
             * at, is asked again before each of the two writes: the
             * exchanges above and the CLEAR are answered in about a
             * millisecond and can be answered up to LINK_HOST_TIMEOUT_MS
             * (1000ms) late.  Past it the arm is given up and nothing
             * further is written (arming_handshake_open()): before CLEAR
             * as a refusal, after it as a stop, whose withheld heartbeat
             * sets the far end's latch again.  The frame that arms is the
             * limit: acknowledged late, it has armed the far end, at rest.
             */
            if (!control_clear_failsafe(&ack)) {
                arm_write_failed(quiet, arm_refused_alert());
                break;
            }
            facts.disarm_asked   = panel_disarm_pending();
            facts.endpoints_blocked = endpoints_blocked(&s_endpoints);
            const arming_hs_t cleared =
                arming_handshake_step(&s_arm, ARMING_HS_CLEARED, &facts,
                                      now_ms());
            if (cleared == ARMING_HS_WITHDRAWN) {
                /* Stopped or disarmed while the clear was in flight.  No
                 * alert: the operator asked for this and knows. */
                break;
            }
            if (cleared == ARMING_HS_ENDPOINTS) {
                control_alert(
                    motor_endpoints_alert(endpoints_block(&s_endpoints)));
                break;
            }
            if (cleared != ARMING_HS_GO) {
                control_alert(arm_refused_alert());
                break;
            }
            if (!control_arm(&ack)) {
                arm_write_failed(quiet, arm_refused_alert());
                break;
            }
            /*
             * An edit published while the frame that arms was on the wire.
             * The far end is armed at rest on the range it held; ARM = 0
             * goes in the next exchange, and the bank here is not armed.
             */
            facts.endpoints_blocked = endpoints_blocked(&s_endpoints);
            if (arming_handshake_step(&s_arm, ARMING_HS_ARMED, &facts,
                                      now_ms())
                == ARMING_HS_ENDPOINTS) {
                (void)disarm_here(link_up);
                control_alert(
                    motor_endpoints_alert(endpoints_block(&s_endpoints)));
            } else {
                /* The roles the far end armed, which an older one makes
                 * every role. */
                outputs_arm_roles(&s_out, outputs_arm_roles_of(s_arm_value),
                                  now_ms());
                arm_applied();
            }
            break;
        }
        case ARMING_HS_LOCAL:
            outputs_arm_roles(&s_out,
                              (uint8_t)(arming_roles(&s_arm) & OUT_ROLES_ALL),
                              now_ms());
            arm_applied();
            break;
        default:
            /* No other verdict is given at ARMING_HS_PREPARED. */
            break;
        }
        break;
    }
    case ARMING_ACT_GIVE_UP:
        /* The far end did not come to trust the line inside the bound.
         * Nothing was written, CLEAR included, so its arm latch stands. */
        control_alert(arm_refused_alert());
        break;
    default:
        break;
    }
    if (act == ARMING_ACT_ARM || act == ARMING_ACT_GIVE_UP) {
        /* The arm is decided: the next one asks about the line afresh. */
        s_line_known  = false;
        s_line_faults = 0u;
    }
}

/**
 * @brief The outputs screen's choice, onto the IOmcu's two output pages.
 *
 * Leaves what became of it in s_outputs_result, which app_main hands to the
 * screen; screen state is app_main's alone.
 * @param bind the protocols and their pins, as the screen left them
 * @return true when a page may have been written: the rate reset that leads
 *         the sequence landed, or there is none
 */
static bool write_output_binding(const outbind_t *bind)
{
    /* The binding model fills slots 1 to 8; slots 9 to 16 are sent unbound
     * and channels 9 to 16 at their defaults, to a 4.41 IOmcu only. */
    static uint16_t cfg[LINK_CC_ALL];
    static uint16_t slots[LINK_OS_ALL];
    outbind_to_chan_cfg(bind, cfg, endpoints_min(&s_endpoints),
                        endpoints_max(&s_endpoints));
    outputs_chan_cfg_defaults(&cfg[LINK_CC_COUNT]);
    (void)outbind_to_slots(bind, slots);
    outputs_slots_defaults(&slots[LINK_OS_COUNT]);

    /*
     * The sequence is bind_link_write()'s: prepared and committed whole on an
     * IOmcu speaking 4.10, page by page on an older one.
     *
     * A write that got no answer and one that was refused are different things
     * to be told.  REFUSED sends the operator back to the pins they chose; NO
     * LINK sends them to the cable.  Collapsing the two would send them to the
     * wrong one every time the link dropped mid-write.
     */
    outputs_result_t res = OUTPUTS_OK;
    bind_rate_t rate = BIND_RATE_NOT_SENT;
    switch (bind_link_write(&s_host, &k_port, far_minor(), cfg, slots,
                            &rate)) {
    case BIND_WRITTEN: res = OUTPUTS_OK;      break;
    case BIND_REFUSED: res = OUTPUTS_REFUSED; break;
    case BIND_NO_LINK:
    default:           res = OUTPUTS_NO_LINK; break;
    }
    /* The sequence put each slot back at its own rate first, or found that
     * it could not: the rate this end holds the far end to follows it. */
    servo_link_rate_reset_note(rate != BIND_RATE_NOT_SENT,
                               rate == BIND_RATE_LANDED);
    /* A refusal of the binding itself has a cause on a 4.38 IOmcu; a
     * refused rate reset left the register at an earlier one, and a
     * binding this end refused (bind_link_fits()) reached no register. */
    uint8_t why = (uint8_t)LINK_BW_NONE;
    if (res == OUTPUTS_REFUSED && rate != BIND_RATE_REFUSED
        && bind_link_fits(far_minor(), slots)) {
        why = bind_link_why(&s_host, &k_port, far_minor());
    }
    atomic_store(&s_outputs_result, OUTPUTS_RESULT_PACK(res, why));
    return rate == BIND_RATE_NOT_SENT || rate == BIND_RATE_LANDED;
}

/*
 * Disarming, wherever it was asked for.
 *
 * Two screens can arm the bench and both disarm it the same way: the policy
 * is told, this end's own bank stops driving, the throttle goes to zero so
 * the next arm cannot carry the last one's command, and the far end is told
 * while there is a link to tell it on.
 */
bool disarm_here(bool link_up)
{
    panel_pair_local_disarm();   /* the servo node SAFE in this pass */
    arming_request_disarm(&s_arm);
    outputs_arm(&s_out, false, now_ms());
    throttle_to_zero();
    servo_link_let_go();
    if (!link_up) {
        return false;   /* nothing to tell it on, so it has not been told */
    }
    link_msg_t ack = { 0 };
    return control_write(false, &ack);
}

/**
 * @brief One motor command.  Arming is asked of the policy rather than done
 *        here; the throttle is a channel command like any other.
 * @param mc the command
 * @param link_up true to tell the IOmcu of a disarm
 * @param bench the bench's state, whose peaks MOTOR_CMD_RESET_PEAKS clears
 */
static void apply_motor_cmd(const motor_cmd_t *mc, bool link_up,
                            bench_state_t *bench)
{
    switch (mc->kind) {
    case MOTOR_CMD_ARM:
        /*
         * Arming is the deliberate act that clears a stop the far end or the
         * link latched; a pressed STOP refuses it (arming_held()).  The
         * policy clears the latch, gives the heartbeat time to be believed
         * and only then asks for the write; see shared/safety/arming.c.
         */
        /* The throttle's outputs, and no other: a servo bound beside the
         * motor stays without a pulse.  Armed for the surfaces, the bench
         * disarms first (arming_request_arm_roles()).  The screen's
         * stamp goes with it, for a refusal to name.  Motors on the
         * servo node: the node first, through the bench's one state.
         * Motors no longer where the screen showed them: refused there. */
        if (panel_node_motor_arm(mc)) {
            break;
        }
        arming_request_arm_owner(&s_arm, now_ms(),
                                 OUT_ROLE_BIT(OUT_ROLE_THROTTLE), mc->ask,
                                 ARMING_OWNER_MOTOR);
        break;
    case MOTOR_CMD_DISARM:
        (void)disarm_here(link_up);
        break;
    case MOTOR_CMD_THROTTLE:
        s_throttle_hundredths = pct_to_hundredths(mc->value);
        (void)outputs_set(&s_out, PANEL_CH_THROTTLE,
                          pct_to_span(mc->value), now_ms());
        break;
    case MOTOR_CMD_RESET_PEAKS: bench_state_reset_peaks(bench); break;
    default: break;
    }
}

/**
 * @brief The bench as a start step's CLEAR finds it now (start_clear.h).
 * @param pc      the CLEAR as queued
 * @param link_up whether the link is up
 * @return the bench
 */
static start_clear_t clear_bench(const panel_cmd_t *pc, bool link_up)
{
    const start_clear_t c = {
        .asked = { pc->stops, pc->lets_go, pc->resets, pc->clear_withdrawn,
                   pc->errors },
        .now = { arming_stop_count(&s_arm), atomic_load(&s_lets_go),
                 atomic_load(&s_stop_resets), start_clear_withdrawn(),
                 atomic_load(&s_errors_found) },
        .touch = arm_watch_take_ok(pc->loss_gen, atomic_load(&s_loss_gen),
                                   s_tq_tx.lost_notice, pc->consumed_seq),
        .link_up = link_up,
        .held = arming_held(&s_arm),
        .port = s_prog_taken,
        .armed = outputs_armed(&s_out),
        .alone = pc->clear_alone,
    };
    return c;
}

/**
 * @brief A start step's FAILSAFE CLEAR (servo_start_seq.h), ARM + START's or
 *        a supply's own ON's (on_clear.h): CLEAR written once while SAFE,
 *        the write of ARM's own CLEAR (ARMING_HS_GO), so it lifts what that
 *        lifts and nothing more.  It arms nothing: ARM stays 0 and each
 *        output still needs its own ON or ARM.  When it may go is
 *        start_clear_open()'s and start_clear_go()'s.  STATUS is read before
 *        it, for the faults as they are now, and straight after, so the
 *        screens see the failsafe go within a frame rather than at the next
 *        500ms read.  A CLEAR not written leaves the steps to fail at
 *        SERVO_SEQ_CLEAR_MS (500ms).
 * @param pc      the CLEAR as queued, with the counts it was asked under
 * @param link_up whether the link is up
 */
static void apply_clear_cmd(const panel_cmd_t *pc, bool link_up)
{
    start_clear_t c = clear_bench(pc, link_up);
    if (!start_clear_open(&c)) {
        return;
    }
    bool answered = false;
    uint16_t faults = (uint16_t)LINK_FAULT_HEARTBEAT;
    (void)far_line_trusted(&answered, &faults);
    /* The STATUS exchange can wait up to LINK_HOST_TIMEOUT_MS (1000ms) and
     * the pump inside it applies a STOP: asked again before the write, as
     * ARM's handshake asks before each of its writes. */
    c = clear_bench(pc, link_up);
    if (start_clear_go(&c, answered, faults)) {
        link_msg_t ack = { 0 };
        (void)control_clear_failsafe(&ack);
    }
    if (answered) {
        far_end_status_now();
    }
}

/*
 * What the screens asked for, in the order they asked it.
 *
 * The screens run on app_main and the link belongs to this task, so a command
 * crosses as a queue entry and is acted on here.  link_up is passed in
 * because most of these write to the far end, and the flag that says whether
 * that is possible is the control loop's.
 */
/** @brief ARMs drain_commands() has dealt with and arms_taken_publish()
 *         has not yet counted; control task only. */
static unsigned s_arms_drained;

void arms_taken_publish(void)
{
    if (s_arms_drained != 0u) {
        atomic_fetch_add(&s_arms_taken, s_arms_drained);
        s_arms_drained = 0u;
    }
}

atomic_uint s_outputs_lost;
/** @brief The number of the last binding taken off s_cmd_q; control task
 *         only. */
static uint32_t s_outputs_taken;

/**
 * @brief A binding a full queue dropped: LAST WRITE reads NOT WRITTEN, and
 *        the IOmcu is asked what it holds, because the screens show the tap.
 *        A newer binding that was taken replaced it.  Control task only,
 *        with s_cmd_q drained.
 * @param link_up The link.
 */
static void outputs_lost_service(bool link_up)
{
    static uint32_t told;
    if (!cmdq_lost_owed(atomic_load(&s_outputs_lost), s_outputs_taken,
                        &told)) {
        return;
    }
    atomic_store(&s_outputs_result, (int)OUTPUTS_IDLE);
    if (link_up) {
        read_outputs_binding();
    } else {
        post_no_reading();
    }
}

/**
 * @brief What a command asks for, for cmd_judge(): the kinds of the two
 *        screens' commands in one list.
 * @param pc The command.
 * @return Its kind.
 */
static cmd_kind_t cmd_kind(const panel_cmd_t *pc)
{
    if (pc->kind == PANEL_CMD_CLEAR) {
        return CMD_KIND_DRIVE;
    }
    if (pc->kind == PANEL_CMD_MOTOR) {
        return pc->motor.kind == MOTOR_CMD_ARM        ? CMD_KIND_ARM_MOTOR
               : pc->motor.kind == MOTOR_CMD_THROTTLE ? CMD_KIND_DRIVE
                                                      : CMD_KIND_OTHER;
    }
    if (pc->kind != PANEL_CMD_SERVO) {
        return CMD_KIND_OTHER;
    }
    switch (pc->servo.kind) {
    case SERVO_CMD_ARM:
        return pc->servo.bank ? CMD_KIND_ARM_BANK : CMD_KIND_ARM_SERVO;
    case SERVO_CMD_DISARM:
        return pc->servo.bank ? CMD_KIND_DISARM_BANK : CMD_KIND_OTHER;
    case SERVO_CMD_POSITION:
    case SERVO_CMD_CENTER:
    case SERVO_CMD_SWEEP:
    case SERVO_CMD_HOLD:
        return CMD_KIND_DRIVE;
    case SERVO_CMD_NONE:
    case SERVO_CMD_RELEASE:
    default:
        return CMD_KIND_OTHER;
    }
}

/**
 * @brief The counts a command that drives is held to, read now.
 * @return The counts.
 */
static cmd_counts_t cmd_counts_now(void)
{
    cmd_counts_t c;
    c.stops = arming_stop_count(&s_arm);
    c.pressed = arming_pressed_count(&s_arm);
    c.lets_go = atomic_load(&s_lets_go);
    c.resets = atomic_load(&s_stop_resets);
    c.errors = atomic_load(&s_errors_found);
    return c;
}

/** @brief A drive refused as its target moved, not yet told to the screen. */
static atomic_bool s_drive_moved;

bool drive_moved_take(void)
{
    return atomic_exchange(&s_drive_moved, false);
}

/**
 * @brief Whether SERVO's target is another one than the command was pressed
 *        for (servo_cmd_targets()), by the target last published: never one
 *        older than the command (control_servo_target()).
 * @param pc The command.
 * @return true then; false for every command that names no target.
 */
static bool servo_order_moved(const panel_cmd_t *pc)
{
    if (pc->kind != PANEL_CMD_SERVO || !servo_cmd_targets(&pc->servo)) {
        return false;
    }
    const order_target_t now =
        servo_order_bench(control_servo_target(), &s_prog_link);
    return order_target_moved(&pc->servo.at, &now);
}

/**
 * @brief A command and the bench as it is now, for cmd_judge(): read one
 *        after the other in the judge's order, an ARM's part for an ARM
 *        only.
 * @param pc   The command.
 * @param line ALERT_MAX characters; takes the alert that names the update
 *             when one refuses the ARM.
 * @return The facts before the pump.
 */
static cmd_facts_t cmd_facts(const panel_cmd_t *pc, char *line)
{
    cmd_facts_t f = { .kind = cmd_kind(pc) };
    f.owner = arming_owner(&s_arm);
    f.asked = (cmd_counts_t){ .stops = pc->stops, .lets_go = pc->lets_go,
                              .resets = pc->resets, .errors = pc->errors,
                              .pressed = pc->pressed };
    f.now = cmd_counts_now();
    f.moved = servo_order_moved(pc);
    if (cmd_kind_arms(f.kind)) {
        f.held = arming_held(&s_arm);
        f.node_off_late = panel_srv_off_late();
        f.programming = prog_or_node();
        f.pass_ok = rx_pass_arm_ok();
        f.fed = rx_pass_servo_block();
        f.updating = panel_upd_refusal(FW_C6_ASK_ARM, line);
        f.pairing = panel_ble_sec_writing();
        f.no_meter = panel_pnode_arm_refused();
    }
    return f;
}

/**
 * @brief The alert of an ARM the bench refuses, or of a command whose target
 *        moved; what overtook an ARM has its words in arm_overtaken_say().
 * @param v    The refusal.
 * @param line The alert that names the update, for CMD_UPDATE.
 */
static void arm_refused_say(cmd_verdict_t v, const char *line)
{
    switch (v) {
    case CMD_HELD:
        /* A pressed STOP stands: its reset releases it, not an arm, and
         * takes this alert back.  The latch stays as it is. */
        control_alert_keep(&s_stop_alert, TR(ALERT_STOP_HELD));
        break;
    case CMD_MOVED:
        /* Pressed for another output than SERVO's target is now: nothing
         * goes to that one. */
        control_alert(TR(ORDER_MOVED));
        break;
    case CMD_NODE_OFF_LATE:
        /* An output of the servo node can be on, its OFF not taken: no
         * bench is armed beside it, a STOP reset in between or not. */
        control_alert(TR(SNODE_ARM_OFF_LATE));
        break;
    case CMD_PROGRAMMING:
        /* Programming a servo and an armed bench are exclusive, whichever
         * screen asks. */
        control_alert(panel_esc_taken() ? TR(ALERT_ARM_ESC)
                                                 : TR(ALERT_ARM_PROG));
        break;
    case CMD_PASS_OFF:
        /* The pass-through went off while the ARM was on its way: nothing
         * is armed for outputs the receiver does not feed. */
        control_alert(TR(RXP_ARM_OFF));
        break;
    case CMD_FED:
        /* An output the receiver feeds, or not known to be off, is no
         * output SERVO arms. */
        control_alert(rx_pass_unconfirmed() ? TR(RXP_SERVO_UNCONFIRMED)
                                            : TR(RXP_SERVO_FED_CTRL));
        break;
    case CMD_UPDATE:
        /* The C6 radio's update ends in a restart of the panel, the
         * IOmcu's in one of the IOmcu; a wireless device's holds the Dial's
         * link and runs only on a SAFE bench. */
        control_alert(line);
        break;
    case CMD_PAIRING:
        /* A pairing's keys go to the panel's flash when the node answers,
         * and the write stalls STOP (flash_gate.h). */
        control_alert(TR(ALERT_ARM_PAIRING));
        break;
    case CMD_NO_METER:
        /* MOTOR & ESC's and ESC STICK's runs read BENCH: with INA228 SOURCE
         * NODE they need the node streaming, and streaming a reading. */
        control_alert(panel_pnode_unread() ? TR(ALERT_ARM_PNODE_UNREAD)
                                           : TR(ALERT_ARM_PNODE));
        break;
    case CMD_GO:
    case CMD_PUMP:
    case CMD_STALE:
    case CMD_TOUCH:
    case CMD_CANCELLED:
    case CMD_NOT_OWNER:
    default:
        break;
    }
}

/**
 * @brief The alert of an ARM that something overtook, before the drain or in
 *        it (cmd_say_arm()).
 * @param v     The verdict.
 * @param f     The facts it was judged on.
 * @param after The bench after the drain; NULL before it.
 */
static __attribute__((noinline)) void arm_overtaken_say(
    cmd_verdict_t v, const cmd_facts_t *f, const cmd_after_t *after)
{
    const ui_text_id_t say = cmd_say_arm(v, f, after);
    if (say == TX_ALERT_STOP_HELD) {
        control_alert_keep(&s_stop_alert, ui_tr(say));
    } else if (say != TX_COUNT) {
        control_alert(ui_tr(say));
    }
}

/**
 * @brief cmd_judge()'s first answer for a command, a refusal's alert posted.
 *        Out of line, so the alert's text stays off the frame that pumps and
 *        that carries the command out.
 * @param pc The command.
 * @param f  Receives the facts it was judged on.
 * @return A cmd_verdict_t: go on, or how the command ended.
 */
static __attribute__((noinline)) cmd_verdict_t cmd_first(const panel_cmd_t *pc,
                                                         cmd_facts_t *f)
{
    char line[ALERT_MAX];
    *f = cmd_facts(pc, line);
    const cmd_verdict_t v = cmd_judge(f, NULL);
    arm_refused_say(v, line);
    arm_overtaken_say(v, f, NULL);
    return v;
}

/**
 * @brief Whether a command still counts (cmd_judge()).
 *
 * Nothing arms across a touch loss.  The hold that posted an ARM may have
 * completed on a contact whose release went missing, and the render side can
 * cancel only what it has not yet handed over; the ARM was.  So the driver's
 * queue is drained first -- a loss in it that happened before now is found
 * and queued as a notice the render side has not consumed -- and the ARM is
 * dropped when the render side has dropped gestures since it posted, or has
 * a notice it had not yet seen.  The operator repeats the hold.
 *
 * Every ARM not taken is refused under its stamp, so the screen that asked
 * reads SAFE again rather than ARMING (ui_value_refused()).  A screen that
 * has since been stopped, disarmed or left, or asked again, finds a stamp
 * that is not its waiting one and changes nothing.
 *
 * @param pc The command.
 * @return true to carry it out.
 */
static __attribute__((noinline)) bool cmd_counts(const panel_cmd_t *pc)
{
    cmd_facts_t f;
    cmd_verdict_t v = cmd_first(pc, &f);
    if (v == CMD_PUMP) {
        control_pump();
        cmd_after_t after;
        after.now = cmd_counts_now();
        after.held = arming_held(&s_arm);
        after.touch.asked_gen = pc->loss_gen;
        after.touch.now_gen = atomic_load(&s_loss_gen);
        after.touch.notice = s_tq_tx.lost_notice;
        after.touch.consumed = pc->consumed_seq;
        after.moved = servo_order_moved(pc);
        after.cancelled = f.kind == CMD_KIND_ARM_BANK
                          && rx_cancelled(pc->servo.ask);
        v = cmd_judge(&f, &after);
        if (v == CMD_MOVED) {
            arm_refused_say(v, "");
        }
        arm_overtaken_say(v, &f, &after);
        if (v == CMD_GO) {
            /* What the watch on the applied arm starts from
             * (arm_applied()); a refused ARM leaves an earlier one's. */
            s_arm_take_gen = pc->loss_gen;
            s_arm_take_drv = atomic_load(&s_drv_gaps);
        }
    }
    if (v == CMD_MOVED && !cmd_kind_arms(f.kind)) {
        /* The sweep it would have ended is not said again. */
        servo_link_hold_sweep();
        atomic_store(&s_drive_moved, true);
    }
    if (v != CMD_GO && cmd_kind_arms(f.kind)) {
        arming_refuse_ask(&s_arm, pc->kind == PANEL_CMD_MOTOR ? pc->motor.ask
                                                              : pc->servo.ask);
    }
    return v == CMD_GO;
}

void drain_commands(bool link_up, bench_state_t *bench)
{
    panel_cmd_t pc;
    while (xQueueReceive(s_cmd_q, &pc, 0) == pdTRUE) {
        if (panel_cmd_arms(&pc)) {
            /* Taken or refused below; counted for the flash gates once
             * this pass's snapshot shows which (arms_taken_publish()). */
            ++s_arms_drained;
        }
        /*
         * Between entries, because a backlog of positions is seconds of
         * exchanges and a disarm asked for during it must not wait them out.
         */
        service_disarm(link_up);
        supply_service();

        /* The supply is the panel's own and touches no link; its ON carries
         * its own checks.  See apply_supply_cmd(). */
        if (pc.kind == PANEL_CMD_SUPPLY) {
            apply_supply_cmd(&pc);
            continue;
        }
        if (pc.kind == PANEL_CMD_PROG5V) {
            apply_prog5v_cmd(&pc);
            continue;
        }

        /*
         * Nothing asked for before a stop drives anything after it.
         *
         * The count of stops the sender had seen is no longer current, so
         * something stopped the bench between the asking and the arriving.
         * An arm would clear that stop's own latch; a position or a throttle
         * would put back what the stop had just let go of, and nothing
         * queued behind it settles the surfaces a second time: no STOP
         * comes through this queue.
         *
         * The same for a STOP latch released between the asking and the
         * arriving: an arm queued while the STOP stood is one the latch
         * refused, and the reset does not make it current.
         *
         * Only what drives.  A disarm, a release or a binding asked for
         * before the stop still means what it meant.
         */
        if (!cmd_counts(&pc)) {
            continue;
        }
        if (pc.kind == PANEL_CMD_CLEAR) {
            apply_clear_cmd(&pc, link_up);
            continue;
        }
        if (pc.kind == PANEL_CMD_OUTPUTS) {
            s_outputs_taken = pc.outputs_seq;
            if (!link_up) {
                atomic_store(&s_outputs_result, (int)OUTPUTS_NO_LINK);
                post_no_reading();
                continue;
            }
            /*
             * Only over pages that were read.  A binding queued before a
             * read failed, or built on a screen that showed nothing, would
             * replace whatever the far end holds; the screens refuse the
             * tap themselves once they are told, and this is the same rule
             * for a command already on its way (bind_link_may_write()).
             * Nothing is sent.  LAST WRITE goes from WRITTEN to NOT WRITTEN;
             * a NO LINK or REFUSED that explains the state stays.
             */
            if (!bind_link_may_write(s_bind_read, s_board, &pc.bind)) {
                int was = (int)OUTPUTS_OK;
                (void)atomic_compare_exchange_strong(&s_outputs_result, &was,
                                                     (int)OUTPUTS_IDLE);
                continue;
            }
            /* The receiver map is of the binding before until the screens
             * have followed the reading below.  An ARM of the pass-through
             * that still waits for the line was asked on that map: it ends. */
            (void)rx_pass_rebound();
            if (arming_owner(&s_arm) == ARMING_OWNER_RECEIVER) {
                (void)disarm_here(link_up);
            }
            /* The sequence leads with the SERVO rate reset and writes
             * nothing over a rate that did not go back: a refusal is told
             * as REFUSED, no answer as NO LINK. */
            if (!write_output_binding(&pc.bind)) {
                /* No page was written.  The screens still show the tap, so
                 * the far end is asked what it holds. */
                read_outputs_binding();
                continue;
            }
            /*
             * What the horn may drive has changed, and what this end sent is
             * not the answer: a write whose acknowledgement was lost was
             * applied over there all the same, so a result of NO LINK does
             * not mean the old binding still stands.  The mask goes unknown
             * and the far end is asked, here rather than at the next link-up
             * edge -- the operator can bind a servo and walk straight to the
             * screen that drives it, and a read that fails is retried by the
             * poll loop.
             *
             * The debt is not voided.  A binding writes the roles and the
             * slots and not the commands, so a surface the horn left
             * somewhere is still there afterwards and still owes a center.
             * The release goes to whatever is a surface under the new
             * binding: a channel this binding turned into a motor carries the
             * rest its new role brought with it, and a servo horn writing to
             * it would undo exactly that.  What stops here is the holding --
             * the screen's position was for the wiring just replaced.
             */
            servo_link_forget_binding();
            servo_link_let_go();
            /* And the throttle channels may have moved: the pair is asked
             * again at the next poll, and a switch to ARMED waits for it. */
            endpoints_recheck(&s_endpoints);
            read_outputs_binding();
            continue;
        }
        if (pc.kind == PANEL_CMD_SERVO) {
            servo_link_apply(pc.servo, link_up, pc.stops + pc.errors);
            continue;
        }

        apply_motor_cmd(&pc.motor, link_up, bench);
    }
    outputs_lost_service(link_up);
}
