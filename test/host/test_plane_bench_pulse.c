/**
 * @file
 * @brief A batch on the bench's own programming port down to the pin: the
 *        PLANE screen over the panel's link and the IOmcu's renderer
 *        (bench_port_glue.h), on the simulated plane.
 *
 * The failures this is about: a batch that switches the ports' 5V on, arms and
 * says ARMED while no pin carries a pulse; a pulse on a pin of another servo;
 * one left after SAFE; and a fault shown in red while the meter's channel is
 * being set for the port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "bench_port_glue.h"
#include "plane_batch_run_rig.h"

#include "prog_choice.h"
#include "sense_map_link.h"
#include "servo_node_target.h"
#include "../../shared/ui/servo_run/servo_limit_int.h"
#include "../../shared/ui/servo_run/servo_ready_int.h"
#include "port_name.h"
#include "rbmod_told.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"

/** @brief J2-1, which shares PWM slice 0 with J1-4. */
#define PWM04_PIN 1u
/** @brief A pin's bit of glue_pulsing(). */
#define PIN_BIT(n) ((uint64_t)1u << (n))

/** @brief The bench, PLANE open on RUNS.
 *  @param panel J2-1 bound in the panel's view.
 *  @param iomcu J2-1 bound in the IOmcu. */
static void up(bool panel, bool iomcu)
{
    glue_out = panel ? PWM04_PIN : 0xFFu;
    glue_out_iomcu = iomcu ? PWM04_PIN : 0xFFu;
    glue.on = false;
    bp_up();
    rbmod_told();
    bp_open();
}

/** @brief @p ms of the bench, and that no other pin carries a pulse.
 *  @param ms  the time  @param pin the port's GPIO
 *  @return whether it carried one at any time */
static bool pulse_in(uint32_t ms, uint8_t pin)
{
    static uint32_t safe_ms;    /* SAFE so long with a pulse still out */
    bool seen = false;
    for (uint32_t t = 0u; t < ms; t += 10u) {
        bp_ms(10u);
        const uint64_t on = glue_pulsing();
        CHECK_EQ(on & ~PIN_BIT(pin), 0u);
        safe_ms = (on != 0u && !glue.armed) ? safe_ms + 10u : 0u;
        CHECK(safe_ms <= 2u * GLUE_PASS_MS);    /* the pass after the SAFE */
        seen = seen || on != 0u;
    }
    return seen;
}

/** @brief The row of the ready card with a label.  @return NULL for none */
static const pb_check_t *row_of_label(const char *label)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, label) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/** @brief The row with a reason.  @return NULL for none */
static const pb_check_t *row_of_why(const char *why)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].why, why) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/** @brief The hold without its result, which a case looks at.  A grey one
 *         takes it as a press. */
static void press_hold(void)
{
    if (bp_shows(PLANE_C_HOLD, 0)) {
        bp_hold();
    }
}

/* CENTER on P1 and GO on P1 and on P3: the pulse is on the port's pin alone,
 * within the run's range, and gone with SAFE. */
TEST_CASE(a_batch_drives_the_pin_of_its_port)
{
    up(false, false);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK_EQ(glue_pulsing(), 0u);
    CHECK(bp_ready());
    press_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
    uint64_t pins = 0u;
    uint16_t us[4] = { 0u, 0u, 0u, 0u };
    for (int i = 0; i < 20000 && pb_driven(); ++i) {
        bp_ms(10u);
        pins |= glue_pulsing();
        for (unsigned k = 0u; k < 4u; ++k) {
            const uint16_t v = glue.us[k_glue_pin[k]];
            us[k] = v != 0u ? v : us[k];
        }
    }
    /* CENTER takes the ports of the batch one after the other. */
    CHECK_EQ(pins, PIN_BIT(0u) | PIN_BIT(13u) | PIN_BIT(14u));
    CHECK_EQ(us[0], 1500u);
    CHECK_EQ(us[1], 1500u);
    CHECK_EQ(us[2], 1500u);
    bp_ms(200u);
    CHECK_EQ(glue_pulsing(), 0u);
    static const uint8_t k_pin[3] = { 0u, 13u, 14u };
    for (unsigned k = 0u; k < 3u; ++k) {
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        const uint8_t pin = k_glue_pin[plane_batch_port(&pb.b) - 1u];
        CHECK_EQ(pin, k_pin[k]);
        CHECK(bp_ready());
        press_hold();
        CHECK_EQ(pb.b.step, PLANE_STEP_RUNNING);
        uint16_t lo = 3000u, hi = 0u;
        for (int i = 0; i < 60000 && pb_driven(); ++i) {
            (void)pulse_in(10u, pin);
            const uint16_t v = glue.us[pin];
            lo = v != 0u && v < lo ? v : lo;
            hi = v > hi ? v : hi;
        }
        CHECK(lo < 1400u && hi > 1600u);
        CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
        bp_ms(200u);
        CHECK_EQ(glue_pulsing(), 0u);
        CHECK(!glue.armed);
        if (k < 2u) {
            bp_tap(PLANE_C_GO_ON, 0);
            bp_ms(500u);
        }
    }
    CHECK_EQ(glue.nacks, 0u);
    bp_down();
}

/* J2-1 bound as an output: J1-4 cannot give the pulse, the port list is
 * grey, PORT is red before the hold and the hold does nothing. */
TEST_CASE(a_port_on_a_taken_slice_is_red_before_the_hold)
{
    char say[64];
    up(true, true);
    (void)snprintf(say, sizeof(say), TR(PC_SLICE), "J1-4", 0u, "J2-1", 1u);
    CHECK_STR_EQ(servo_run_port_refusal(1u), say);
    CHECK(servo_run_port_refusal(2u) == NULL);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_ms(4000u);
    const pb_check_t *r = row_of_label(TR(PL_PORT));
    CHECK(r != NULL);
    if (r != NULL) {
        CHECK(r->bad && !r->waits && !r->warn);
        CHECK_STR_EQ(r->why, say);
        CHECK_STR_EQ(r->value, TR(RDY_TAG_SLICE));
    }
    unsigned rows = 0u;
    for (unsigned i = 0u; i < pb.rows; ++i) {
        rows += strcmp(pb.row[i].why, say) == 0;
    }
    CHECK_EQ(rows, 1u);
    /* The one gate of every ARM says it, SERVO's own included. */
    CHECK(servo_arm_refusal() != NULL
          && strcmp(servo_arm_refusal(), say) == 0);
    rdy_row_t row;
    CHECK(lim_ready_row(0, &row));
    CHECK_EQ(row.st, RDY_BAD);
    CHECK_STR_EQ(row.value, TR(RDY_TAG_SLICE));
    CHECK(!pb_ready());
    press_hold();
    CHECK(!pulse_in(3000u, 0u));
    CHECK_EQ(ra.arms, 0u);
    CHECK(!g_p5_page.drive);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    scr->leave();
    bp_ms(500u);
    /* LIVE, SWEEP and RUDDER: PORT red with the reason, PROG 5V waits on it,
     * and the hold names PORT. */
    static const servo_fn_t k_fn[3] = { SERVO_FN_LIVE, SERVO_FN_SWEEP,
                                        SERVO_FN_RUDDER };
    for (unsigned i = 0u; i < 3u; ++i) {
        const ui_screen_t *fn = servo_fn_screen(k_fn[i]);
        fn->enter();
        int at = -1;
        CHECK(drive_ready_row(0, &row));
        CHECK_EQ(row.st, RDY_BAD);
        CHECK_STR_EQ(row.value, TR(RDY_TAG_SLICE));
        CHECK(row.why != NULL && strcmp(row.why, say) == 0);
        CHECK(drive_ready_row(drive_ready_count() - 2, &row));
        CHECK_STR_EQ(row.label, "PROG 5V");
        CHECK_EQ(row.st, RDY_IDLE);
        CHECK(drive_hold_blocked(&at) != NULL);
        CHECK_EQ(at, 0);
        fn->leave();
    }
    bp_down();
}

/* The same output known to the IOmcu alone: the port's function is refused
 * there, its pulse reads back off, and nothing arms on it. */
TEST_CASE(a_port_the_iomcu_refuses_never_arms)
{
    up(false, true);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_ms(4000u);
    press_hold();
    CHECK(!pulse_in(8000u, 0u));
    CHECK(glue.nacks > 0u);
    const prog_link_drive_t d = prog_link_drive(&glue.prog);
    CHECK_EQ(d.target, 1u);
    CHECK_EQ(d.pin, PROG_LINK_NO_PIN);
    CHECK(!d.pwm);
    CHECK_EQ(ra.arms, 0u);
    CHECK(!ra.armed);
    bp_down();
}

/* A FUNC write whose reply is lost, one that is lost itself and one refused
 * as busy are no refusal of the port: its row is never red, and the servo gets
 * its pulse. */
TEST_CASE(a_function_write_without_an_answer_is_no_refusal)
{
    for (int way = 0; way < 3; ++way) {
        up(false, false);
        settings_set(SET_SERVO_TARGET, 0.0f);
        bp_ms(500u);
        CHECK_EQ(prog_port_pwm(&glue.page), 0u);
        glue.lose_reply = way == 0 ? 1u : 0u;
        glue.lose_write = way == 1 ? 1u : 0u;
        glue.busy       = way == 2 ? 1u : 0u;
        bp_start(PLANE_RUN_LIMIT_RUN, false);
        for (int i = 0; i < 300; ++i) {
            CHECK(servo_run_port_refusal(1u) == NULL);
            bp_ms(10u);
        }
        CHECK_EQ(glue.lose_reply + glue.lose_write + glue.busy, 0u);
        CHECK_EQ(glue.prog.regs[LINK_PG_FUNC(0u)], LINK_PG_FN_SERVO_PWM);
        press_hold();
        CHECK(pulse_in(500u, 0u));
        CHECK(ra.arms > 0u);
        bp_down();
    }
}

/* The set-up's port list: P1 has the reason's tag beside whose it is, and is
 * chosen all the same, as the plane is stored data; the batch refuses it. */
TEST_CASE(the_port_list_names_a_taken_slice)
{
    char buf[80], tag[32], name[48];
    bool chosen, taken;
    up(true, true);
    pl_v.chosen = PLANE_K_AILERON_L1;
    pl_v.pop = (uint8_t)PLANE_POP_PORTS;
    CHECK_STR_EQ(ready_tag(pl_port_refusal(1u), tag, sizeof(tag)),
                 TR(RDY_TAG_SLICE));
    CHECK(pl_port_refusal(4u) == NULL && pl_port_refusal(0u) == NULL);
    const char *t = pl_row_text(4, buf, sizeof(buf), &chosen, &taken);
    (void)pl_pos_name(plane_ctl_plane(), PLANE_K_AILERON_L1, name,
                      sizeof(name));
    CHECK(strncmp(t, "J1-4  ", 6u) == 0 && strncmp(t + 6, name, 6u) == 0);
    CHECK(chosen && !taken);
    pl_set_port(0u);
    pl_v.chosen = PLANE_K_ELEVATOR_1;
    pl_set_port(1u);
    CHECK_EQ(plane_pos(plane_ctl_plane(), PLANE_K_ELEVATOR_1)->port, 1u);
    pl_pop_close();
    bp_down();
}

/* An IOmcu older than the ports by position keeps the standard outputs as
 * its target: every port is refused before the hold, by its own words. */
TEST_CASE(an_older_iomcu_drives_no_port_of_a_batch)
{
    up(false, false);
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS - 1u);
    CHECK(servo_run_port_refusal(1u) != NULL
          && strcmp(servo_run_port_refusal(1u), TR(PC_OLD_IOMCU_RBMOD)) == 0);
    /* SERVO's own page names the outputs it drives instead. */
    CHECK(servo_arm_refusal() == NULL);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_ms(4000u);
    const pb_check_t *r = row_of_label(TR(PL_PORT));
    CHECK(r != NULL && r->bad && !r->waits);
    CHECK(!pb_ready());
    press_hold();
    CHECK(!pulse_in(3000u, 0u));
    CHECK_EQ(ra.arms, 0u);
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    bp_down();
}

/** @brief The left aileron's servo answers no programmer. */
static void mute_first(void)
{
    bp.servo[PLANE_K_AILERON_L1].mute = true;
    bp_swap(bp_port);
}

/* SEARCH ONLY with a servo that no programmer reads: GO reads in vain, the
 * pulse comes back on the port's pin alone and goes to both ends of the
 * batch's range, and row, file and summary hold that nothing was read. */
TEST_CASE(a_search_needs_no_answer_of_the_servo)
{
    static plane_batch_data_t file;
    up(false, false);
    mute_first();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_center();
    bp_go();
    uint16_t lo = 3000u, hi = 0u;
    uint32_t back_ms = 0u;
    const uint32_t from = g_rig.ms;
    bool gone = false;
    for (int i = 0; i < 60000 && pb_driven(); ++i) {
        (void)pulse_in(10u, 0u);
        const uint16_t v = glue.us[0];
        lo = v != 0u && v < lo ? v : lo;
        hi = v > hi ? v : hi;
        gone = gone || kst_prog_state(M) != KST_PROG_PWM;
        if (gone && back_ms == 0u && v != 0u) {
            back_ms = g_rig.ms - from;
        }
    }
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
    CHECK_EQ(lo, 1000u);
    CHECK_EQ(hi, 2000u);
    /* From GO's end over the arrival at PULSE CENTER, the CONNECT without an
     * answer and the LEAVE to the pulse again. */
    printf("the read without an answer: %ums\n", (unsigned)back_ms);
    CHECK(gone && back_ms < 8000u);
    CHECK_EQ(kst_link_faults(&g_rig.link), 0u);
    const plane_row_t *r = pb_row_now();
    CHECK_EQ(r->code, 0u);
    CHECK(r->ends && !r->ident.known && pb_unread(r, pb.run));
    bp_ms(500u);
    CHECK(bp_batch(1u, &file));
    CHECK(pb_unread(&file.row[PLANE_K_AILERON_L1], PLANE_RUN_LIMIT_RUN));
    /* The next servo answers, and its row says so. */
    bp_tap(PLANE_C_GO_ON, 0);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
    CHECK(pb_row_now()->ident.known && !pb_unread(pb_row_now(), pb.run));
    /* Again without an answer: nothing of the servo read before stays. */
    bp.servo[pb.b.key].mute = true;
    bp_swap(bp_port);
    bp_tap(PLANE_C_REPEAT, 0);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
    CHECK(pb_unread(pb_row_now(), pb.run));
    bp_down();
}

/* The servo's plug out after CENTER: no answer and no current.  The row has the
 * reason, no ends, and no word of a servo that does not answer. */
TEST_CASE(a_search_of_an_empty_port_has_no_ends)
{
    up(false, false);
    mute_first();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_center();
    bp.servo[PLANE_K_AILERON_L1].dead = true;
    bp_swap(bp_port);
    bp_go();
    CHECK(bp_run_out());
    const plane_row_t *r = pb_row_now();
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FAIL);
    CHECK_EQ(r->code, SERVO_RUN_C_NOT_SEEN);
    CHECK(!r->ends && !pb.res.values.ends && !pb_unread(r, pb.run));
    bp_all_off("an empty port");
    bp_down();
}

/* With SEARCH+PROG the same servo ends the run, before anything is driven to
 * an end, and the reason asks for the slot first. */
TEST_CASE(a_run_that_writes_needs_the_answer)
{
    char buf[128];
    up(false, false);
    mute_first();
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                             "ACME-00001", NULL), PLANE_OK);
    bp_start(PLANE_RUN_LIMIT_RUN, true);
    bp_center();
    bp_tap(PLANE_C_MAKER, PLANE_MAKER_KST);     /* no other one is asked */
    bp_go();
    CHECK(bp_run_out());
    /* The report names the wire beside the position. */
    CHECK_STR_EQ(svs_lim()->cfg.output, "J1-4 PROG PORT, GPIO 0");
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FAIL);
    CHECK_EQ(pb_row_now()->code, SERVO_RUN_C_NO_SERVO);
    CHECK(!pb_unread(pb_row_now(), pb.run));
    CHECK(strstr(pb_why_check_at(SERVO_RUN_C_NO_SERVO, 1u, false, buf,
                                 sizeof(buf)), "J1-4") != NULL);
    bp_all_off("no answer");
    bp_down();
}

/** @brief The meter as the panel tells it.  @param why SERVO_SOURCE_WHY_NONE:
 *         it is the INA3221  @param at the change count */
static void meter(servo_source_why_t why, uint32_t at)
{
    servo_screen_source_why(why);
    servo_screen_source(why == SERVO_SOURCE_WHY_NONE ? SERVO_SOURCE_INA3221
                                                     : SERVO_SOURCE_MODEL, at);
}

/** @brief SERVO on the outputs without one bound: no channel, so the meter
 *         is OFF.  A batch is opened on P1, whose channel is set from there;
 *         what the panel last said of the meter stands until its next poll.
 */
static void meter_changes(void)
{
    up(false, false);
    settings_set(SET_SERVO_TARGET, 0.0f);
    bp_ms(200u);
    CHECK_EQ(settings_sensors_fast(), LINK_SM_FAST_NONE);
    meter(SERVO_SOURCE_WHY_OFF, 3u);
    ra.win_at = 2u;             /* what the queue still holds is older */
    bp_tap(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
    bp_tap(PLANE_C_START, 0);
    bp_ms(20u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
}

/** @brief The meter's row is the amber one, and the hold is grey. */
static void amber(void)
{
    const pb_check_t *r = row_of_why(TR(SV_LIM_INA_SETTLES));
    CHECK(r != NULL);
    CHECK(r != NULL && r->bad && r->waits && !r->warn);
    CHECK(row_of_why(TR(SV_LIM_INA_SETUP)) == NULL);
    CHECK(row_of_why(TR(SV_LIM_INA_NO_WIN)) == NULL);
    CHECK(!pb_ready());
}

/* The states of a channel being set, OFF from before it, the map not held and
 * no window yet, are one amber row; then the row is met and the hold is
 * offered. */
TEST_CASE(the_meter_being_set_is_amber_and_ends)
{
    meter_changes();
    amber();                    /* in the first frame */
    bp_ms(100u);
    amber();
    servo_screen_source_why(SERVO_SOURCE_WHY_NOT_HELD);
    for (unsigned i = 0u; i < 7u; ++i) {
        bp_ms(100u);
        amber();
    }
    servo_screen_source_why(SERVO_SOURCE_WHY_NO_WINDOW);
    bp_ms(100u);
    amber();
    servo_screen_source_why(SERVO_SOURCE_WHY_SETTLING);
    bp_ms(900u);
    amber();
    meter(SERVO_SOURCE_WHY_NONE, 4u);
    ra.win_at = 4u;
    CHECK(bp_ready());
    CHECK(row_of_why(TR(SV_LIM_INA_SETTLES)) == NULL);
    ra.win_at = 0u;
    bp_down();
}

/** @brief The meter's reason of the configuration in force: 0 none, 1 it ends
 *         by itself, 2 a fault. */
static int meter_said(void)
{
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    for (size_t i = 0u; i < n; ++i) {
        if (w[i].why == TR(SV_LIM_INA_SETTLES)) {
            return w[i].waits && !w[i].by_start && !w[i].warn ? 1 : 2;
        }
        if (w[i].why == TR(SV_LIM_INA_SETUP)) {
            return 2;
        }
    }
    return 0;
}

/* A configuration that went back to a target without a channel, and the next
 * one after a while: the channel is set anew, and says so from its first
 * frame. */
TEST_CASE(the_meter_is_set_anew_for_the_next_configuration)
{
    servo_run_cfg_t c = { .kind = SERVO_RUN_LIMIT, .port = 1u };
    up(false, false);
    scr->leave();
    settings_set(SET_SERVO_TARGET, 0.0f);
    bp_ms(500u);
    for (unsigned gap = 0u; gap < 2u; ++gap) {
        CHECK_EQ(settings_sensors_fast(), LINK_SM_FAST_NONE);
        meter(SERVO_SOURCE_WHY_OFF, 3u);
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        CHECK_EQ(meter_said(), 1);
        meter(SERVO_SOURCE_WHY_NONE, 4u);
        ra.win_at = 4u;
        for (unsigned t = 0u; t < 4000u; t += 20u) {
            servo_run_tick(0.02f);
            bp_ms(20u);
        }
        CHECK_EQ(meter_said(), 0);
        servo_run_release();
        for (unsigned t = 0u; t < 5000u * gap + 200u; t += 20u) {
            bp_ms(20u);
        }
        CHECK(!servo_run_own());
        ra.win_at = 2u;
        servo_screen_source(SERVO_SOURCE_MODEL, 4u);
    }
    ra.win_at = 0u;
    scr->enter();
    bp_down();
}

/* Not set up after the time is a fault, OFF too; an IOmcu too old for it is
 * red at once. */
TEST_CASE(the_meter_is_red_after_the_time)
{
    const uint32_t all = SENSE_MAP_LINK_SETTLE_MS + SENSE_LINK_GRACE_MS;
    meter_changes();
    bp_ms(all - 200u);
    amber();
    bp_ms(300u);
    const pb_check_t *r = row_of_why(TR(SV_LIM_INA_SETUP));
    CHECK(r != NULL && r->bad && !r->waits);
    CHECK(!pb_ready());
    /* A state of being set later on is no change of the channel. */
    servo_screen_source_why(SERVO_SOURCE_WHY_NO_WINDOW);
    bp_ms(100u);
    r = row_of_why(TR(SV_LIM_INA_NO_WIN));
    CHECK(r != NULL && r->bad && !r->waits);
    bp_down();
    ra.win_at = 0u;

    meter_changes();
    amber();
    servo_screen_source_why(SERVO_SOURCE_WHY_OLD);
    bp_ms(100u);
    r = row_of_why(TR(SV_LIM_INA_SETUP));
    CHECK(r != NULL && r->bad && !r->waits);
    servo_screen_source_why(SERVO_SOURCE_WHY_OFF);
    bp_ms(all);
    r = row_of_why(TR(SV_LIM_INA_SETUP));
    CHECK(r != NULL && r->bad && !r->waits);
    ra.win_at = 0u;
    bp_down();
}

/* No channel for the port at all: red at once, however new the change. */
TEST_CASE(a_port_without_a_channel_is_red_at_once)
{
    meter_changes();
    amber();
    for (int c = 0; c < 3 * SET_INA_PARTS; ++c) {
        settings_set(SET_INA_SH(c), 0.0f);
    }
    bp_ms(100u);
    CHECK_EQ(settings_sensors_fast(), LINK_SM_FAST_NONE);
    const pb_check_t *r = row_of_why(TR(SV_LIM_INA_SETUP));
    CHECK(r != NULL && r->bad && !r->waits);
    ra.win_at = 0u;
    bp_down();
}

/* A servo that is not seen, does not answer or moved nothing is asked for by
 * its slot on the bench's J1, and not on a servo node nor for another
 * reason. */
TEST_CASE(a_servo_in_the_wrong_slot_is_a_cause)
{
    static const uint16_t k_code[3] = { SERVO_RUN_C_NOT_SEEN,
                                        SERVO_RUN_C_NO_SERVO,
                                        PLANE_WHY_MOVE_SMALL };
    char buf[128];
    up(false, false);
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (unsigned i = 0u; i < 3u; ++i) {
            const char *t = pb_why_check_at(k_code[i], 3u, false, buf,
                                            sizeof(buf));
            CHECK(strstr(t, lang == 0 ? "slot, J1-2" : "Platz, J1-2")
                  != NULL);
            CHECK(strlen(t) <= 84u);
            t = pb_why_check_at(k_code[i], 3u, true, buf, sizeof(buf));
            CHECK_STR_EQ(t, pb_why_check(k_code[i]));
            t = pb_why_check_at(k_code[i], 0u, false, buf, sizeof(buf));
            CHECK_STR_EQ(t, pb_why_check(k_code[i]));
        }
    }
    ui_text_set_language(UI_LANG_EN);
    /* The plane's own texts say the port the same way, a node's stays S3. */
    plane_t p = *plane_ctl_plane();
    p.target = (uint8_t)PLANE_ON_BENCH;
    CHECK_STR_EQ(pl_port_text(&p, 3u, buf, sizeof(buf)), "J1-2");
    p.target = (uint8_t)PLANE_ON_NODE;
    CHECK_STR_EQ(pl_port_text(&p, 3u, buf, sizeof(buf)), "S3");
    CHECK_STR_EQ(pl_port_text(&p, PLANE_PORT_NONE, buf, sizeof(buf)), "");
    /* The version not known: the wire, as SERVO, KST and RECEIVER say it,
     * never the link's number, and no slot is named. */
    p.target = (uint8_t)PLANE_ON_BENCH;
    rbmod_untold(BOARD_REV_OLD);
    static const char *const k_wire[4] = { "GPIO 0", "GPIO 13", "GPIO 14",
                                           "GPIO 15" };
    for (unsigned n = 1u; n <= 4u; ++n) {
        char say[16];
        CHECK_STR_EQ(pl_port_text(&p, n, buf, sizeof(buf)), k_wire[n - 1u]);
        port_name_bench_port(n, PORT_NAME_NO_PIN, PORT_NAME_SHORT, say,
                             sizeof(say));
        CHECK_STR_EQ(buf, say);
    }
    const uint8_t ports = pb.b.ports;
    pb.b.ports = 4u;
    pb_ports_text(0xFu, buf, sizeof(buf));
    pb.b.ports = ports;
    CHECK_STR_EQ(buf, "GPIO 0/13/14/15");
    CHECK_STR_EQ(pb_why_check_at(k_code[0], 3u, false, buf, sizeof(buf)),
                 pb_why_check(k_code[0]));
    rbmod_told();
    CHECK_STR_EQ(pb_why_check_at(SERVO_RUN_C_STOP, 1u, false, buf,
                                 sizeof(buf)),
                 pb_why_check(SERVO_RUN_C_STOP));
    bp_down();
}

/* CENTER of a whole row on the carrier: the ports of one connector in one
 * word, so the values keep the size they have on every other card. */
TEST_CASE(the_ports_of_a_connector_are_one_word)
{
    up(false, false);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    const pb_check_t *r = row_of_label(TR(PL_PORT));
    CHECK(r != NULL);
    CHECK_STR_EQ(r != NULL ? r->value : "", "J1-2/3/4");
    bp_down();
}

int main(void)
{
    RUN(a_batch_drives_the_pin_of_its_port);
    RUN(a_port_on_a_taken_slice_is_red_before_the_hold);
    RUN(a_port_the_iomcu_refuses_never_arms);
    RUN(a_search_needs_no_answer_of_the_servo);
    RUN(a_search_of_an_empty_port_has_no_ends);
    RUN(a_run_that_writes_needs_the_answer);
    RUN(a_function_write_without_an_answer_is_no_refusal);
    RUN(the_port_list_names_a_taken_slice);
    RUN(an_older_iomcu_drives_no_port_of_a_batch);
    RUN(the_meter_being_set_is_amber_and_ends);
    RUN(the_meter_is_set_anew_for_the_next_configuration);
    RUN(the_meter_is_red_after_the_time);
    RUN(a_port_without_a_channel_is_red_at_once);
    RUN(a_servo_in_the_wrong_slot_is_a_cause);
    RUN(the_ports_of_a_connector_are_one_word);
    return test_summary("plane_bench_pulse");
}
