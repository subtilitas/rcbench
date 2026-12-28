/**
 * @file
 * @brief LIMIT RUN and RUDDER AUTO on a servo node port with the node set
 *        up through the writes OUTPUTS makes, judged by its IOmcu's own
 *        rules, from the screen's START to the servo (node_run_rig.h).
 *
 * The failures this is about: a run that asks two owners of one pin, which
 * the IOmcu refuses (prog_port.h, pin_ok()), and so starts on no port; a
 * pulse beside a programming frame; a pulse left on the pin by a STOP, a
 * lost link, an error or a refusal; a command that ends the run for a
 * hiccup of the tunnel shorter than the IOmcu's command timeout.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_run_rig.h"

#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "servo_end_ask.h"
#include "servo_rudder_auto.h"
#include "ui_setlist.h"
#include "ui_text.h"

#include "../../shared/ui/servo_run/servo_run_int.h"
#include "../../shared/ui/servo_run/servo_end_ask_test.h"

/* Of servo_screen_int.h, whose layout macros are the rig's too. */
bool lim_node_asks(void);

/** @brief LIMIT RUN's list: the row MODE. */
#define LR_MODE 0

/** @brief Whether the run on the screen goes. */
static bool going(servo_fn_t fn)
{
    return fn == SERVO_FN_RAUTO ? servo_screen_rauto_running()
                                : servo_screen_limit_running();
}

/** @brief The reason a hold is refused with, "" for none. */
static const char *why_of(servo_fn_t fn)
{
    const char *w = fn == SERVO_FN_RAUTO ? rauto_hold_blocked(NULL)
                                         : lim_hold_blocked(NULL);
    return w != NULL ? w : "";
}

/** @brief START of @p fn, held through its sequence and the node's card. */
static bool begin(servo_fn_t fn)
{
    if (fn == SERVO_FN_RAUTO) {
        ev(SV_RA_START_X, SV_RA_START_Y, TOUCH_EVENT_DOWN, 1);
        run_for(2300u);
        ev(SV_RA_START_X, SV_RA_START_Y, TOUCH_EVENT_UP, 1);
    } else {
        lim_begin();
    }
    for (int i = 0; i < 100 && !going(fn); ++i) {
        run_for(100u);
    }
    return going(fn);
}

/** @brief Port @p k set up and @p fn's run started on it. */
static bool started(servo_fn_t fn, unsigned k)
{
    run_fresh(k);
    CHECK_EQ(run_bind_port(k), OUTPUTS_OK);
    run_up(fn);
    CHECK_STR_EQ(why_of(fn), "");
    return begin(fn);
}

/** @brief Passes until the pulse leaves the middle; 30s at most. */
static bool searching(servo_fn_t fn)
{
    for (int i = 0; i < 3000 && going(fn); ++i) {
        run_for(10u);
        const uint16_t us = nio_pulse_us(node_k);
        if (us != 0u && us != 1500u) {
            return true;
        }
    }
    return false;
}

/** @brief The run to its end; 300s at most. */
static void to_end(servo_fn_t fn)
{
    for (int i = 0; i < 600 && going(fn); ++i) {
        run_for(500u);
    }
    CHECK(!going(fn));
    run_for(3000u);
}

/** @brief The most a pulse may lie from the one before on a node port, us:
 *         the ramp's 25us of a frame, twice where one job of the tunnel
 *         (40ms) spans two frames, and 1us of CMD's 1000 steps. */
#define JUMP_MAX_US 51u

/** @brief The bench after a run: SAFE, the pin quiet and still the port's,
 *         no pulse beside a frame and none on another port. */
static void quiet(unsigned k)
{
    CHECK_EQ(nio_pulse_us(k), 0u);
    CHECK(!outputs_driving(&nio.bank));
    CHECK_EQ(ble_session()->st, SNL_IDLE);
    CHECK_EQ(nio_owners(k), 1u);
    CHECK_EQ(run.clash, 0u);
    CHECK_EQ(run.other, 0u);
}

/** @brief The line of the page by the node's frame.
 *  @param rail the rail's flag
 *  @param mv the rail's voltage
 *  @param port the port's switch
 *  @param fitted whether the board has one
 *  @return the line */
static const char *line_of(bool rail, uint16_t mv, bool port, bool fitted)
{
    v.f.flags = rail ? (uint16_t)(v.f.flags | RCNODE_SF_RAIL)
                     : (uint16_t)(v.f.flags & ~RCNODE_SF_RAIL);
    v.f.rail_mv = mv;
    v.f.port_on = port ? K_BIT : 0u;
    v.f.fitted = fitted ? 0x01FFu : 0u;
    push();
    return svs_run_power(0u, NULL);
}

/** @brief After a run that ended well on the node's own card: its rail and
 *         the port off, and the line of the page follows its frame: a rail
 *         measured at 3.0V is on whatever its flag says, and reaches no
 *         servo behind a port that is off. */
static void no_power(void)
{
    ui_color_id_t col = UI_C_WARN;
    const uint16_t mv = v.f.rail_mv;
    CHECK_EQ(v.f.flags & RCNODE_SF_RAIL, 0u);
    CHECK_EQ(v.f.port_on, 0u);
    CHECK_STR_EQ(svs_run_power(0u, &col), TR(SRP_IS_OFF));
    CHECK_EQ(col, UI_C_TEXT);
    CHECK_STR_EQ(line_of(true, 5000u, false, true), TR(SRP_IS_OFF));
    CHECK_STR_EQ(line_of(true, 5000u, false, false), TR(SRP_IS_ON));
    CHECK_STR_EQ(line_of(false, 5000u, false, true), TR(SRP_IS_OFF));
    CHECK_STR_EQ(line_of(false, 5000u, false, false), TR(SRP_IS_ON));
    CHECK_STR_EQ(line_of(false, 3000u, true, true), TR(SRP_IS_ON));
    CHECK_STR_EQ(line_of(false, 2999u, true, true), TR(SRP_IS_OFF));
    CHECK_STR_EQ(line_of(true, 0u, true, true), TR(SRP_IS_ON));
    CHECK_STR_EQ(svs_run_power(0u, &col), TR(SRP_IS_ON));
    CHECK_EQ(col, UI_C_DANGER);
    v.fresh = false;
    push();
    CHECK_STR_EQ(svs_run_power(0u, NULL), TR(SRP_IS_UNREAD));
    v.fresh = true;
    v.f.rail_mv = mv;
    v.f.port_on = 0u;
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    push();
}

/* The set-up an operator makes on OUTPUTS, on every port: PROG PORT ticked
 * opens both runs; SERVO PWM ticked in its place refuses them naming the
 * change; the second owner of a pin is refused in either order and the
 * first keeps it; unticked, the pin is free. */
TEST_CASE(prog_port_ticked_on_outputs_opens_the_runs_on_every_port)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        for (int i = 0; i < 2; ++i) {
            char want[128];
            run_fresh(k);
            run_up(k_fn[i]);
            snprintf(want, sizeof want, "NODE S%u: THE RUN NEEDS PROG PORT ON "
                     "ITS PIN. TICK IT ON OUTPUTS", k);
            CHECK_STR_EQ(why_of(k_fn[i]), want);

            run_fresh(k);
            CHECK_EQ(nio_bind_servo(K_BIT), OUTPUTS_OK);
            nio_read_all();
            run_up(k_fn[i]);
            snprintf(want, sizeof want, "NODE S%u: AN OUTPUT HOLDS ITS PIN, "
                     "THE RUN NEEDS PROG PORT: CHANGE IT ON OUTPUTS", k);
            CHECK_STR_EQ(why_of(k_fn[i]), want);
            CHECK_EQ(run_bind_port(k), OUTPUTS_REFUSED);
            CHECK_EQ(nio_owners(k), 1u);

            run_fresh(k);
            CHECK_EQ(run_bind_port(k), OUTPUTS_OK);
            CHECK_EQ(nio_bind_servo(K_BIT), OUTPUTS_REFUSED);
            CHECK_EQ(nio_owners(k), 1u);
            run_up(k_fn[i]);
            CHECK_STR_EQ(why_of(k_fn[i]), "");
            CHECK_EQ(nio_pulse_us(k), 0u);
        }
        CHECK_EQ(run_free_port(k), OUTPUTS_OK);
        CHECK_EQ(nio_owners(k), 0u);
        CHECK_EQ(nio_bind_servo(K_BIT), OUTPUTS_OK);
        CHECK_EQ(nio_owners(k), 1u);
    }
}

/* LIMIT RUN on S1 to S9: the servo read, both stops at 1150 and 1880us
 * found through a horn of 1.2us a us (pulses 1208 and 1817us, 10us steps),
 * one card, no SRV_CMD, everything off at the end. */
TEST_CASE(limit_run_runs_to_its_end_on_every_node_port)
{
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        if (!started(SERVO_FN_LIMRUN, k)) {
            T_FAIL("S%u: LIMIT RUN did not start", k);
            continue;
        }
        to_end(SERVO_FN_LIMRUN);
        quiet(k);
        no_power();
        CHECK(has(report, "Result:         FOUND"));
        CHECK(run.lo >= 1190u && run.lo <= 1210u);
        CHECK(run.hi >= 1810u && run.hi <= 1830u);
        CHECK(run.jump <= JUMP_MAX_US);
        CHECK_EQ(run.offs, 0u);
        CHECK_EQ(ble_cards(), 1u);
        CHECK_EQ(ble_cmds(), 0u);
        /* The port's range is the run's, written to the flash once. */
        CHECK(nio.kept <= 3u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    }
}

/* LIMIT RUN with PULSE MAX 2300us beside MIN 1000 and CENTER 1500us: the
 * port rests at the middle of the range it is given, so that range is
 * 700 to 2300us, and no switch to ARMED moves the pulse off the center. */
TEST_CASE(a_lopsided_pulse_range_moves_no_pulse_at_the_arm)
{
    run_fresh(2u);
    CHECK_EQ(run_bind_port(2u), OUTPUTS_OK);
    run_up(SERVO_FN_LIMRUN);
    open_settings();
    sl_tap(HL_MAX);
    keys("2300");
    go(SERVO_FN_LIMRUN);
    run_for(200u);
    CHECK_STR_EQ(why_of(SERVO_FN_LIMRUN), "");
    CHECK(begin(SERVO_FN_LIMRUN));
    to_end(SERVO_FN_LIMRUN);
    quiet(2u);
    CHECK(has(report, "Result:         FOUND"));
    CHECK(run.jump > 0u && run.jump <= JUMP_MAX_US);
}

/* RUDDER AUTO on S1 to S9 with ANGLE SOURCE NODE: the range set to its
 * margin's 950 to 2050us, the servo's end points written between two
 * switches to ARMED, PASS. */
TEST_CASE(rudder_auto_runs_to_its_end_on_every_node_port)
{
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        if (!started(SERVO_FN_RAUTO, k)) {
            T_FAIL("S%u: RUDDER AUTO did not start: %s", k,
                   why_of(SERVO_FN_RAUTO));
            continue;
        }
        to_end(SERVO_FN_RAUTO);
        quiet(k);
        no_power();
        CHECK(has(report, "Result:         PASS"));
        CHECK_EQ(run.offs, 0u);
        CHECK(run.jump <= JUMP_MAX_US);
        CHECK_EQ(ble_cards(), 1u);
        CHECK(run.lo >= 950u && run.hi <= 2050u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    }
}

/* STOP while the pulse is out: the session gone at once, the pin quiet
 * once the node took it, and nothing sent on the port after it. */
TEST_CASE(a_stop_mid_run_leaves_the_pin_quiet)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int i = 0; i < 2; ++i) {
        CHECK(started(k_fn[i], 4u));
        CHECK(searching(k_fn[i]));
        const unsigned writes = nio.prog_writes;
        run_stop(true);
        run_for(20u);
        CHECK_EQ(ble_session()->st, SNL_IDLE);
        run_for(200u);
        CHECK_EQ(nio_pulse_us(4u), 0u);
        CHECK(nio.prog_writes <= writes + 1u);  /* one on its way */
        run_for(2000u);
        CHECK(!going(k_fn[i]));
        quiet(4u);
        /* Released: the bit is taken off, and no pulse comes back. */
        run_stop(false);
        run_for(2000u);
        quiet(4u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    }
}

/* RUDDER AUTO on a KST servo of each NEUTRAL at the ends and the middle of
 * what a servo may hold, at 0%, 10% and 50% margin, the surface's stops past
 * the range: the search reaches the margin's end on both sides and the run
 * never asks a pulse past the port's range.  ZERO stands at the angle of
 * NEUTRAL 1500.0us, so the verdict of the other two is the center's. */
TEST_CASE(rudder_auto_reaches_the_margins_ends_on_every_neutral)
{
    static const uint16_t k_n[3] = { 13600u, 15000u, 16400u };
    static const uint8_t k_m[3] = { 0u, 10u, 50u };
    for (int i = 0; i < 9; ++i) {
        const uint16_t n = k_n[i / 3];
        const uint8_t m = k_m[i % 3];
        run_fresh(8u);
        run_servo_us(KST_F_NEUTRAL, n);
        run.sv.cfg.stop_lo_us = 300u;
        run.sv.cfg.stop_hi_us = 2700u;
        CHECK_EQ(run_bind_port(8u), OUTPUTS_OK);
        run_up(SERVO_FN_RAUTO);
        settings_set(SET_RUDDER_MARGIN, (float)m);
        CHECK_STR_EQ(why_of(SERVO_FN_RAUTO), "");
        CHECK(begin(SERVO_FN_RAUTO));
        to_end(SERVO_FN_RAUTO);
        quiet(8u);
        uint16_t us[2];
        servo_rauto_pulse_range(m, n, us);
        CHECK(!has(report, "Pulse past node channel range"));
        CHECK(!has(report, "ABORTED"));
        CHECK_EQ(run.offs, 0u);
        /* CMD has 1000 steps across the port's range: within 1us. */
        CHECK(run.lo + 1u >= us[0] && run.lo <= us[0] + 1u);
        CHECK(run.hi + 1u >= us[1] && run.hi <= us[1] + 1u);
    }
}

/* LIMIT RUN with MODE SEARCH+PROG: the angles written, the check after it
 * drives the port again, PASS, on one card. */
TEST_CASE(a_limit_run_programs_the_servo_between_its_pulses)
{
    run_fresh(3u);
    CHECK_EQ(run_bind_port(3u), OUTPUTS_OK);
    run_up(SERVO_FN_LIMRUN);
    settings_request_save();
    tap(SV_FOOT_SET_X, SV_FOOT_Y);
    ui_setlist_t *sl = (ui_setlist_t *)servo_screen_list();
    CHECK(sl->open);
    ui_setlist_scroll_to(sl, LR_MODE);
    const gfx_rect_t r = ui_setlist_row_part(sl, LR_MODE, UI_SL_PART_VALUE);
    tap(r.x + r.w / 2, r.y + r.h / 2);
    CHECK(scr->back());
    CHECK_STR_EQ(why_of(SERVO_FN_LIMRUN), "");
    CHECK(begin(SERVO_FN_LIMRUN));
    to_end(SERVO_FN_LIMRUN);
    quiet(3u);
    CHECK(has(report, "Result:         PASS"));
    CHECK(run.kst.n_writes > 0u);
    CHECK_EQ(run.offs, 0u);
    CHECK_EQ(ble_cards(), 1u);
}

/* The question on an end near the center, answered after 31s: the node's
 * grant ended at 30s in SAFE, so the run's pulse waits for a second hold on
 * the node and the card says so while it does.  Held, the run goes on to
 * PASS; not held, the node closes its card and the run ends with everything
 * off.  Answered after 5s, no second card opens. */
TEST_CASE(a_late_answer_needs_a_second_hold_on_the_node)
{
    static const struct { uint32_t wait_ms, card_ms; unsigned cards; } k[] = {
        { 5000u, 2100u, 1u }, { 31000u, 2100u, 2u },
        { 31000u, UINT32_MAX, 2u },
    };
    const gfx_rect_t left = { UI_MARGIN, UI_MARGIN, 620, 436 - UI_MARGIN };
    for (unsigned i = 0u; i < 3u; ++i) {
        run_fresh(3u);
        run.sv.cfg.stop_lo_us = 1400u;
        CHECK_EQ(run_bind_port(3u), OUTPUTS_OK);
        run_up(SERVO_FN_LIMRUN);
        settings_request_save();
        tap(SV_FOOT_SET_X, SV_FOOT_Y);
        ui_setlist_t *sl = (ui_setlist_t *)servo_screen_list();
        ui_setlist_scroll_to(sl, LR_MODE);
        const gfx_rect_t m = ui_setlist_row_part(sl, LR_MODE,
                                                 UI_SL_PART_VALUE);
        tap(m.x + m.w / 2, m.y + m.h / 2);
        CHECK(scr->back());
        CHECK(begin(SERVO_FN_LIMRUN));
        for (int n = 0; n < 3000 && !ea_shown() && going(SERVO_FN_LIMRUN);
             ++n) {
            run_for(50u);
        }
        CHECK(ea_shown());
        ble_card(k[i].card_ms);
        run_for(k[i].wait_ms);
        CHECK_EQ(ble_cards(), 1u);
        CHECK(!lim_node_asks());
        const gfx_rect_t r = ea_rect(left, EA_WRITE, SERVO_LIMRUN_LO);
        CHECK(r.w > 0);
        ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1);
        run_for(2100u);
        ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
        CHECK(!ea_shown());
        bool said = false;
        for (int n = 0; n < 30000 && going(SERVO_FN_LIMRUN); ++n) {
            run_for(20u);
            if (lim_node_asks()) {
                CHECK_EQ(nio_pulse_us(3u), 0u);
                said = true;
            }
        }
        CHECK_EQ(said, k[i].cards == 2u);
        run_for(3000u);
        quiet(3u);
        CHECK_EQ(ble_cards(), k[i].cards);
        CHECK_EQ(has(report, "Result:         PASS"),
                 k[i].card_ms != UINT32_MAX);
    }
}

/* The radio gone mid-run: the run aborted, the node SAFE by itself 300ms after
 * the last KEEPALIVE, the pin quiet.  The next link finds the port's bit
 * still on and takes it off, before any ARM. */
TEST_CASE(a_link_lost_mid_run_leaves_the_pin_quiet)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int i = 0; i < 2; ++i) {
        CHECK(started(k_fn[i], 7u));
        CHECK(searching(k_fn[i]));
        run_link(false);
        run_for(400u);
        CHECK_EQ(nio_pulse_us(7u), 0u);
        CHECK(!outputs_driving(&nio.bank));
        run_for(2000u);
        CHECK(!going(k_fn[i]));
        CHECK(has(report, "Result:         ABORTED"));
        CHECK_EQ(prog_port_pwm(&nio.prog), 1u << run_port(7u));
        run_stop(false);
        run_link(true);
        run_for(3000u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
        quiet(7u);
    }
}

/* The bond gone mid-run while the link stands: no page write reaches the
 * port any more, SAFE does.  The run ends as an error with the pin quiet,
 * and the port takes no command until the next run. */
TEST_CASE(a_bond_lost_mid_run_is_an_error_and_leaves_the_pin_quiet)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int i = 0; i < 2; ++i) {
        CHECK(started(k_fn[i], 7u));
        CHECK(searching(k_fn[i]));
        const uint32_t errors = run_errors();
        run_bond_lost();
        run_for(400u);
        CHECK_EQ(nio_pulse_us(7u), 0u);
        CHECK(!outputs_driving(&nio.bank));
        run_for(2000u);
        CHECK(!going(k_fn[i]));
        CHECK(run_errors() > errors);
        CHECK(has(report, "Result:         ABORTED"));
        ble_bond(true);
        rio_link(&nio_rio, true, nio_rio.gen);
        run_for(500u);
        CHECK_EQ(nio_pulse_us(7u), 0u);
    }
}

/* A command the tunnel does not carry, and one the IOmcu refuses: an error
 * each, every output off, the run over and the pin quiet. */
TEST_CASE(a_command_not_taken_mid_run_is_an_error)
{
    for (int i = 0; i < 2; ++i) {
        CHECK(started(SERVO_FN_LIMRUN, 9u));
        CHECK(searching(SERVO_FN_LIMRUN));
        CHECK_EQ(run.offs, 0u);
        if (i == 0) {
            nio_end = SRV_TUN_TIMEOUT;
        } else {
            nio_refuse = LINK_NACK_BAD_VALUE;
        }
        run_for(400u);
        nio_refuse = 0u;
        CHECK_EQ(ble_session()->st, SNL_IDLE);
        CHECK_EQ(nio_pulse_us(9u), 0u);
        CHECK(run.offs >= 1u);
        run_for(2000u);
        CHECK(!going(SERVO_FN_LIMRUN));
        CHECK(run.stopped);
        run_stop(false);
        run_for(2000u);
        quiet(9u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    }
}

/* The port not to be set up, its pin gone since the snapshot or a write
 * refused: no card opens, nothing is ARMED, the pin stays quiet. */
TEST_CASE(a_port_that_cannot_be_set_up_refuses_the_arm)
{
    for (int i = 0; i < 2; ++i) {
        run_fresh(2u);
        CHECK_EQ(run_bind_port(2u), OUTPUTS_OK);
        run_up(SERVO_FN_LIMRUN);
        CHECK_STR_EQ(why_of(SERVO_FN_LIMRUN), "");
        lim_begin();
        if (i == 0) {
            nio.prog.regs[LINK_PG_REG(run_port(2u), LINK_PG_PIN)] = nio_gpio(5u);
        } else {
            nio_refuse = LINK_NACK_BAD_VALUE;
        }
        for (int n = 0; n < 150 && !going(SERVO_FN_LIMRUN); ++n) {
            run_for(100u);
            CHECK(!outputs_driving(&nio.bank));
            CHECK_EQ(nio_pulse_us(2u), 0u);
        }
        nio_refuse = 0u;
        CHECK(!going(SERVO_FN_LIMRUN));
        CHECK(!svs_seq_busy());
        CHECK_EQ(ble_cards(), 0u);
        CHECK(ble_session()->refusals >= 1u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    }
}

/* A servo that answers no programmer: SEARCH ONLY searches it from PULSE
 * CENTER, the values not read; RUDDER AUTO, which writes, ends after its
 * CONNECT with no end searched.  The pin is quiet after both. */
TEST_CASE(a_servo_without_a_programmer_is_searched_and_not_written)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int i = 0; i < 2; ++i) {
        run_fresh(6u);
        CHECK_EQ(run_bind_port(6u), OUTPUTS_OK);
        run_up(k_fn[i]);
        run.plain = true;
        CHECK(begin(k_fn[i]));
        to_end(k_fn[i]);
        CHECK_EQ(has(report, "Result:         FAIL"), i == 1);
        CHECK_EQ(has(report, "not read"), i == 0);
        CHECK_EQ(run.lo < 1500u, i == 0);
        CHECK_EQ(run.hi > 1500u, i == 0);
        run_stop(false);
        run_for(2000u);
        quiet(6u);
    }
}

/* A job of 100ms, the slowest the tunnel takes: both runs still end as
 * they do at 40ms, no command timeout between two commands. */
TEST_CASE(a_slow_tunnel_carries_a_run)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int i = 0; i < 2; ++i) {
        run_fresh(5u);
        CHECK_EQ(run_bind_port(5u), OUTPUTS_OK);
        run_up(k_fn[i]);
        nio_cost = 100u;
        CHECK(begin(k_fn[i]));
        to_end(k_fn[i]);
        quiet(5u);
        CHECK_EQ(run.offs, 0u);
        CHECK(has(report, i == 0 ? "Result:         FOUND"
                                 : "Result:         PASS"));
    }
}

/* Board 3 has no IOmcu programming port the panel uses: each node port is
 * refused as a target and names the board. */
TEST_CASE(a_board_3_node_is_refused_as_a_target)
{
    run_fresh(3u);
    run_up(SERVO_FN_LIMRUN);
    node_feed = NULL;
    nio_ms = NULL;
    v.f.board = 3u;
    push();
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        char line[96];
        CHECK(servo_node_target_refusal(k, line, sizeof line));
        CHECK(has(line, "BOARD 3"));
    }
}

/* The state line of LIMIT RUN's card that names the output it ran on. */
static bool card_names(const char *port)
{
    char b[96];
    bool found = false;
    for (int i = 0; servo_screen_limit_line(i, b, sizeof(b))[0] != '\0'; ++i) {
        CHECK(strstr(b, "PWM OFF") == NULL);
        found |= strcmp(b, port) == 0;
    }
    return found;
}

/* The result names the node port the run used, in the language of the
 * moment, also with another node port or a local port chosen since. */
TEST_CASE(limit_runs_card_names_the_node_port_it_ran_on)
{
    CHECK(started(SERVO_FN_LIMRUN, 1u));
    for (int i = 0; i < 6000 && going(SERVO_FN_LIMRUN); ++i) {
        run_for(100u);
    }
    CHECK(!going(SERVO_FN_LIMRUN));
    CHECK(card_names("NODE S1 GPIO 20"));
    /* The search wrote nothing to the servo; its report still goes to the
     * card, and the line says which of the two it is. */
    CHECK(card_names("WRITING REPORT"));
    ui_text_set_language(UI_LANG_DE);
    CHECK(card_names("MODUL S1 GPIO 20"));
    CHECK(card_names("BERICHT WIRD GESCHRIEBEN"));
    ui_text_set_language(UI_LANG_EN);
    servo_screen_test_files(7, true);
    CHECK(card_names("LIMIT007.TXT"));
    settings_set(SET_SERVO_TARGET, (float)PORT_REF_TARGET_NODE_FIRST + 4.0f);
    CHECK(card_names("NODE S1 GPIO 20"));
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(card_names("NODE S1 GPIO 20"));
}

/* SETTINGS' line on the servo rate with a node port chosen: the node's port
 * and its rate, not the bench's own output; without the node's page the
 * port alone. */
TEST_CASE(the_rate_note_names_the_node_port)
{
    char l1[96], l2[96];
    run_fresh(1u);
    CHECK_EQ(run_bind_port(1u), OUTPUTS_OK);
    run_up(SERVO_FN_LIMRUN);
    CHECK(!servo_screen_rate_note(l1, l2, sizeof(l1)));
    CHECK_STR_EQ(l1, "Active: NODE S1 runs at 50Hz.");
    CHECK_STR_EQ(l2, "The node sets the rate, not FRAME RATE.");
    /* No programming port on the pin: the port, its rate not known. */
    run_fresh(5u);
    run_up(SERVO_FN_LIMRUN);
    CHECK(!servo_screen_rate_note(l1, l2, sizeof(l1)));
    CHECK_STR_EQ(l1, "NODE S5: its rate is not known.");
}

/* SERVO left at every 250ms of the runs' first 6s, their session's CONNECT
 * and its read with the port's supply read on: the port is given back each
 * time and the pin stays quiet. */
TEST_CASE(servo_left_in_a_run_gives_the_port_back)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    unsigned held = 0u, read = 0u;
    for (int i = 0; i < 48; ++i) {
        const servo_fn_t fn = k_fn[i & 1];
        CHECK(started(fn, 6u));
        run_for((uint32_t)(i / 2) * 250u);
        const link_kst_state_t st = kst_port_state(&run.page);
        const kst_prog_state_t m = kst_prog_state(kst_panel_model());
        held += st != LINK_KST_PWM;
        read += m == KST_PROG_WORKING;
        const unsigned offs = run.offs;
        scr->leave();
        run_for(6000u);
        if (kst_port_state(&run.page) != LINK_KST_PWM) {
            T_FAIL("run %d left at %dms, port %d, model %d: still held", i & 1,
                   i / 2 * 250, (int)st, (int)m);
        }
        CHECK_EQ(run.offs, offs);       /* no error, so no STOP */
        CHECK(!going(fn));
        quiet(6u);
        scr->enter();
    }
    CHECK(held >= 16u);
    CHECK(read >= 8u);
}

int main(void)
{
    RUN(prog_port_ticked_on_outputs_opens_the_runs_on_every_port);
    RUN(limit_run_runs_to_its_end_on_every_node_port);
    RUN(a_lopsided_pulse_range_moves_no_pulse_at_the_arm);
    RUN(rudder_auto_runs_to_its_end_on_every_node_port);
    RUN(rudder_auto_reaches_the_margins_ends_on_every_neutral);
    RUN(a_limit_run_programs_the_servo_between_its_pulses);
    RUN(a_late_answer_needs_a_second_hold_on_the_node);
    RUN(a_stop_mid_run_leaves_the_pin_quiet);
    RUN(a_link_lost_mid_run_leaves_the_pin_quiet);
    RUN(a_bond_lost_mid_run_is_an_error_and_leaves_the_pin_quiet);
    RUN(a_command_not_taken_mid_run_is_an_error);
    RUN(a_port_that_cannot_be_set_up_refuses_the_arm);
    RUN(a_servo_without_a_programmer_is_searched_and_not_written);
    RUN(a_slow_tunnel_carries_a_run);
    RUN(a_board_3_node_is_refused_as_a_target);
    RUN(limit_runs_card_names_the_node_port_it_ran_on);
    RUN(the_rate_note_names_the_node_port);
    RUN(servo_left_in_a_run_gives_the_port_back);
    return test_summary("servo_node_start");
}
