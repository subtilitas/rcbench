/**
 * @file test_plane_batch_guard.c
 * @brief A batch against what a person and the bench do beside the plain way,
 *        on the simulated plane (plane_batch_run_rig.h).
 *
 * The failures this is about: a wrong UP or DOWN that is kept and passes, a
 * servo driven with the pulses SERVO was left on, a link, a fault or a meter
 * lost for a moment between two ports, a grey button that acts, another
 * card's batch written over, a result lost by leaving, and a servo booked to
 * the position of another after a restart.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_version.h"
#include "plane_batch_run_rig.h"

/* servo_screen_int.h's, whose short names no rig may meet. */
void apply_profile(int t, uint16_t hz);

static plane_t g_p;
static plane_batch_data_t g_d;

/* CENTER done, the first surface before its GO. */
static void to_ready(plane_run_t run, bool writes)
{
    bp_up();
    bp_open();
    bp_start(run, writes);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
}

/* What the band says of the last thing done, an older alert out of the
 * way. */
/* The run under way to its first move's question. */
static bool to_ask(void)
{
    for (int i = 0; i < 2000 && pb_driven() && !pb.ask; ++i) {
        bp_ms(50u);
    }
    return pb.ask;
}

static const plane_learned_t *way(plane_key_t key)
{
    return &plane_ctl_plane()->pos[key].learned;
}

/* --------------------------------------------------- the wrong direction */

/* The surface goes up, DOWN is tapped, the run is stopped: the next run asks
 * again, and nothing of the answer is on the card. */
TEST_CASE(a_direction_is_kept_with_a_pass_alone)
{
    static const plane_goals_t g = { { 250u, 100u }, 5u, 5u, 0u };
    to_ready(PLANE_RUN_RUDDER_AUTO, true);
    CHECK_EQ(plane_set_goals(plane_ctl_edit(), PLANE_G_AILERONS, &g),
             PLANE_OK);
    pb_owe_save();
    pb_drop_cfg();
    bp_ms(500u);
    bp_go();
    CHECK(to_ask());
    bp_tap(PLANE_C_WAY, PLANE_THROW_DOWN);
    CHECK(pb_driven());
    bp_ms(2000u);
    bp_tap(PLANE_C_HOLD, 0);
    CHECK(bp_run_out());
    bp_ms(500u);
    CHECK_EQ(pb.b.ended, PLANE_ENDED_STOP);
    CHECK(!way(PLANE_K_AILERON_L1)->known);
    CHECK(bp_plane(&g_p));
    CHECK(!g_p.pos[PLANE_K_AILERON_L1].learned.known);
    bp_tap(PLANE_C_REPEAT, 0);
    bp_clip(PLANE_K_NONE);
    bp_center();
    bp_go();
    CHECK(to_ask());                /* asked anew */
    CHECK(bp_run_out());            /* and answered as it goes */
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_ms(500u);
    const plane_row_t *r = pb_row_now();
    const int up = way(PLANE_K_AILERON_L1)->at_1000us == PLANE_THROW_UP ? 0 : 1;
    CHECK(r->throw_ddeg[up] > 240 && r->throw_ddeg[up] < 260);
    CHECK(r->throw_ddeg[1 - up] < -90 && r->throw_ddeg[1 - up] > -110);
    CHECK(bp_plane(&g_p));
    CHECK(g_p.pos[PLANE_K_AILERON_L1].learned.known);
    bp_down();
}

/* A wrong answer that passed is taken back: on the RESULT, and on the next
 * READY.  READY names the direction it goes by. */
TEST_CASE(a_stored_direction_shows_and_is_taken_back)
{
    to_ready(PLANE_RUN_RUDDER_AUTO, true);
    CHECK(!bp_shows(PLANE_C_FORGET, 0));
    bp_go();
    CHECK(to_ask());
    bp_tap(PLANE_C_WAY, PLANE_THROW_DOWN);
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    CHECK(way(PLANE_K_AILERON_L1)->known);
    CHECK(bp_shows(PLANE_C_FORGET, 0));
    bp_page();
    bp_tap(PLANE_C_REPEAT, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_ms(500u);
    bool named = false;
    char want[32];
    (void)snprintf(want, sizeof(want), "1000us: %s",
                   way(PLANE_K_AILERON_L1)->at_1000us == PLANE_THROW_UP
                       ? TR(PL_UP) : TR(PL_DOWN));
    for (unsigned i = 0u; i < pb.rows; ++i) {
        named = named || strcmp(pb.row[i].value, want) == 0;
    }
    CHECK(named);
    CHECK(bp_shows(PLANE_C_FORGET, 0));
    bp_page();
    bp_tap(PLANE_C_FORGET, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(!way(PLANE_K_AILERON_L1)->known);
    CHECK(!bp_shows(PLANE_C_FORGET, 0));
    bp_go();
    CHECK(to_ask());
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    /* And on a PASS itself, which is none by a direction nobody stands
     * by. */
    CHECK_EQ(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].state, PLANE_PASSED);
    bp_tap(PLANE_C_FORGET, 0);
    CHECK(!way(PLANE_K_AILERON_L1)->known);
    CHECK_EQ(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].state, PLANE_OPEN);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_ms(500u);
    CHECK(bp_plane(&g_p));
    CHECK(!g_p.pos[PLANE_K_AILERON_L1].learned.known);
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_OPEN);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_OPEN);
    CHECK(!g_d.row[PLANE_K_AILERON_L1].throws);
    bp_down();
}

/* ------------------------------------------------------------- the pulses */

/* The pulse of the first CENTER at its rest, us. */
static uint16_t center_us(void)
{
    CHECK(bp_ready());
    bp_hold();
    uint16_t last = 0u;
    for (int i = 0; i < 400 && pb.b.key == PLANE_K_AILERON_L1
                    && pb_driven(); ++i) {
        bp_ms(20u);
        last = (pb.st.cmd_us != 0u) ? pb.st.cmd_us : last;
    }
    return last;
}

/* SERVO was left on another profile: the batch drives its own, STANDARD, and
 * NARROW 760 only where a person chose it on RUNS. */
TEST_CASE(a_batch_drives_its_own_pulses)
{
    static const struct {
        int      servo;             /* what SERVO is left on    */
        uint8_t  pulses;            /* what RUNS has            */
        uint16_t us;                /* PULSE CENTER then        */
        const char *row;
    } k_way[] = {
        { 1, PLANE_PULSES_STANDARD, 1500u, "1000/1500/2000us" },
        { 4, PLANE_PULSES_STANDARD, 1500u, "1000/1500/2000us" },
        { 0, PLANE_PULSES_NARROW, 760u, "660/760/860us" },
        { 0, PLANE_PULSES_WIDE, 1500u, "800/1500/2200us" },
    };
    for (size_t i = 0u; i < sizeof(k_way) / sizeof(k_way[0]); ++i) {
        const bool std = k_way[i].pulses == PLANE_PULSES_STANDARD;
        bp_up();
        apply_profile(k_way[i].servo, 50u);
        bp_open();
        CHECK_EQ(pb.pulses, PLANE_PULSES_STANDARD);
        bp_tap(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
        if (!std) {
            bp_tap(PLANE_C_PULSES, k_way[i].pulses);
        }
        bp_page();
        bp_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK_STR_EQ(pb.row[1].value, k_way[i].row);
        CHECK_EQ(pb.row[1].warn, !std);
        CHECK_EQ(pb.row[1].why[0] != '\0', !std);
        CHECK_EQ(center_us(), k_way[i].us);
        CHECK(bp_batch(1u, &g_d));
        CHECK_EQ(g_d.pulses, k_way[i].pulses);
        bp_down();
        /* The batch goes on with them after a restart. */
        pcard_t card = g_card;
        bp_up();
        g_card = card;
        bp_open();
        CHECK_EQ(pb.pulses, PLANE_PULSES_STANDARD);
        bp_tap(PLANE_C_CONTINUE, 0);
        bp_ms(500u);
        CHECK_STR_EQ(pb.row[1].value, k_way[i].row);
        bp_down();
    }
}

/* Amber points of the line over RUNS' pulse buttons, for why one is grey. */
static unsigned amber_over_pulses(void)
{
    const gfx_rect_t b = plane_screen_part(PLANE_C_PULSES, 0);
    unsigned n = 0u;
    scr->render(&cv, 0);
    for (int y = b.y - 44; y < b.y - 24; ++y) {
        for (int x = b.x; x < b.x + 480; ++x) {
            n += fb[y * W + x] == UI_WARN ? 1u : 0u;
        }
    }
    return n;
}

/* RUDDER AUTO drives 1000 to 2000us: the pair with narrower pulses cannot be
 * chosen from either side, and each side says why. */
TEST_CASE(rudder_auto_and_narrow_pulses_are_no_choice)
{
    bp_up();
    bp_open();
    CHECK_EQ(pb.run, PLANE_RUN_RUDDER_AUTO);
    CHECK(amber_over_pulses() > 100u);          /* why, without a tap */
    bp_tap(PLANE_C_PULSES, PLANE_PULSES_NARROW);
    CHECK_STR_EQ(ui_router_alert(), TR(PB_PULSE_RAUTO));
    CHECK_EQ(pb.pulses, PLANE_PULSES_STANDARD);
    bp_tap(PLANE_C_PULSES, PLANE_PULSES_WIDE);
    CHECK_EQ(pb.pulses, PLANE_PULSES_WIDE);
    bp_tap(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
    CHECK_EQ(amber_over_pulses(), 0u);
    bp_tap(PLANE_C_PULSES, PLANE_PULSES_NARROW);
    CHECK_EQ(pb.pulses, PLANE_PULSES_NARROW);
    band_clear();
    bp_tap(PLANE_C_RUN, PLANE_RUN_RUDDER_AUTO);
    CHECK_STR_EQ(ui_router_alert(), TR(PB_PULSE_RAUTO));
    CHECK_EQ(pb.run, PLANE_RUN_LIMIT_RUN);
    bp_down();
}

/* ------------------------------------------------------- between two ports */

typedef enum { S_LINK, S_FAULT, S_METER, S_COUNT } short_t;

static void strike(short_t f, bool on)
{
    if (f == S_LINK) {
        servo_screen_set_link(!on);
        if (on) {
            rig_link_lost();
        } else {
            CHECK(rig_link_up(LINK_PROTOCOL_MINOR));
        }
    } else if (f == S_FAULT) {
        ui_bench_status_t st = *ui_router_status();
        st.faults = on ? 1u : 0u;
        ui_router_set_status(&st);
    } else {
        ra.win_end = g_rig.ms + (on ? 10000000u : 50u);
    }
}

/* Whatever is lost between two ports, for a moment or for a second: no pulse
 * and no voltage after it without a new hold. */
TEST_CASE(nothing_goes_on_after_a_short_fault_between_two_ports)
{
    static const uint32_t k_ms[] = { 100u, 300u, 1000u };
    static const servo_run_code_t k_code[S_COUNT] = {
        SERVO_RUN_C_LINK, SERVO_RUN_C_FAULT, SERVO_RUN_C_METER_STALE };
    for (int f = 0; f < (int)S_COUNT; ++f) {
        for (size_t t = 0u; t < 3u; ++t) {
            bp_up();
            bp_open();
            bp_start(PLANE_RUN_LIMIT_RUN, false);
            CHECK(bp_ready());
            bp_hold();
            for (int i = 0; i < 5000 && !pb.chain; ++i) {
                bp_ms(2u);
            }
            CHECK(pb.chain);
            CHECK(plane_screen_batch_driven());
            const unsigned arms = ra.arms, rises = g_p5_rises;
            strike((short_t)f, true);
            bp_ms(k_ms[t]);
            strike((short_t)f, false);
            bp_ms(4000u);
            if (ra.arms != arms || g_p5_rises != rises
                || pb.b.step != PLANE_STEP_CENTER) {
                T_FAIL("fault %d for %ums: %u ARMs, %u ONs, step %u", f,
                       (unsigned)k_ms[t], ra.arms - arms, g_p5_rises - rises,
                       pb.b.step);
            }
            CHECK(pb.have);
            CHECK_EQ(pb.res.code, k_code[f]);
            CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
            bp_center();            /* the rest on a hold of its own */
            CHECK_EQ(pb.b.step, PLANE_STEP_READY);
            bp_down();
        }
    }
}

/* The batch drives from a hold to the end of what it started, and at no
 * other time: not while it is open, and not after a pass, a STOP, an error
 * or the screen left. */
TEST_CASE(a_batch_drives_from_its_hold_to_the_end_of_the_run)
{
    enum { E_STOP, E_LINK, E_LEFT, E_COUNT };
    for (int e = 0; e < (int)E_COUNT; ++e) {
        bp_up();
        CHECK(!plane_screen_batch_driven());
        bp_open();
        bp_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bp_ready());
        CHECK(pb.on);
        CHECK(!plane_screen_batch_driven());
        bp_hold();
        CHECK(plane_screen_batch_driven());
        CHECK(bp_run_out());
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);  /* every port centered */
        CHECK(!plane_screen_batch_driven());
        bp_go();
        CHECK(plane_screen_batch_driven());
        if (e == (int)E_STOP) {
            bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
            bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
        } else if (e == (int)E_LINK) {
            strike(S_LINK, true);
            bp_ms(300u);
            strike(S_LINK, false);
        } else {
            bp_ms(500u);
            scr->leave();
        }
        bp_ms(3000u);
        if (plane_screen_batch_driven()) {
            T_FAIL("end %d: still driven", e);
        }
        bp_down();
    }
}

/* ----------------------------------------------------------- grey buttons */

/* CONTINUE and every choice of RUNS while START writes: refused with the
 * reason, and the new batch opens. */
TEST_CASE(nothing_of_runs_acts_while_a_new_batch_is_written)
{
    static const struct { plane_ctl_id_t id; int arg; } k_tap[] = {
        { PLANE_C_CONTINUE, 0 }, { PLANE_C_START, 0 },
        { PLANE_C_RUN, PLANE_RUN_RUDDER_AUTO },
        { PLANE_C_PULSES, PLANE_PULSES_NARROW },
    };
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_tap(PLANE_C_SKIP, 0);
    bp_ms(500u);
    CHECK(scr->back());
    bp_ms(300u);
    bp_tap(PLANE_C_BATCH, 0);
    bp_ms(300u);
    CHECK(bp_shows(PLANE_C_CONTINUE, 0));
    bp_touch(PLANE_C_START, 0, TOUCH_EVENT_DOWN);
    bp_touch(PLANE_C_START, 0, TOUCH_EVENT_UP);
    CHECK(pb.starting);
    for (size_t i = 0u; i < sizeof(k_tap) / sizeof(k_tap[0]); ++i) {
        band_clear();
        bp_touch(k_tap[i].id, k_tap[i].arg, TOUCH_EVENT_DOWN);
        bp_touch(k_tap[i].id, k_tap[i].arg, TOUCH_EVENT_UP);
        CHECK_STR_EQ(ui_router_alert(), TR(PB_WRITING));
        CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
    }
    bp_ms(500u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
    CHECK_EQ(plane_ctl_plane()->batch, 2u);
    CHECK_EQ(plane_ctl_plane()->run, PLANE_RUN_LIMIT_RUN);
    CHECK_EQ(plane_ctl_batch()->pulses, PLANE_PULSES_STANDARD);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK(bp_ready());
    bp_down();
}

/* --------------------------------------------------------------- the card */

/* The text of a file, over it. */
static void put(const char *path, const char *text)
{
    pcard_put(path, text, strlen(text));
}

/* A card whose plane of that name is another: its batch file stays until a
 * person says so, and the question's STAY leaves the way open. */
TEST_CASE(another_cards_batch_is_not_written_over)
{
    char rows[PLANE_BATCH_PATH_SIZE], file[PLANE_PATH_SIZE];
    (void)plane_batch_path(rows, sizeof(rows), "Bixler", 1u);
    (void)plane_path(file, sizeof(file), "Bixler");
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_go();
    put(rows, "theirs");
    put(file, "another plane");
    CHECK(bp_run_out());
    bp_ms(500u);
    CHECK_EQ(pb.failed, PLANE_ST_CHANGED);
    CHECK_EQ(pcard_find(rows)->len, 6);
    for (int stay = 0; stay < 2; ++stay) {
        bp_tap(PLANE_C_SAVE_AGAIN, 0);
        CHECK_EQ(pl_v.pop, PLANE_POP_CHANGED);
        if (stay == 0) {
            bp_tap(PLANE_C_STAY, 0);
        } else {
            CHECK(scr->back());
        }
        CHECK_EQ(pl_v.pop, PLANE_POP_NONE);
        CHECK_EQ(pb.saving, PB_SAVE_NONE);
        CHECK_EQ(pcard_find(rows)->len, 6);
    }
    bp_tap(PLANE_C_SAVE_AGAIN, 0);
    bp_touch(PLANE_C_KEEP, 0, TOUCH_EVENT_DOWN);
    bp_ms(2100u);
    bp_ms(500u);
    CHECK_EQ(pb.failed, PLANE_ST_OK);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_FREE);
    bp_down();
}

/* A failed START leaves the plane as the card has it. */
TEST_CASE(a_failed_start_leaves_the_plane_unchanged)
{
    bp_up();
    bp_open();
    g_card.room = 1u;
    bp_tap(PLANE_C_START, 0);
    bp_ms(1000u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
    CHECK(!plane_ctl_dirty());
    g_card.room = 1u << 20;
    bp_start(PLANE_RUN_LIMIT_RUN, false);   /* and starts at once then */
    bp_down();
}

/* A result the card did not take, and a person who leaves: a question, and
 * whatever is answered, SAVE on PLANE brings the figures. */
TEST_CASE(a_result_is_not_lost_by_leaving)
{
    for (int how = 0; how < 3; ++how) {
        to_ready(PLANE_RUN_LIMIT_RUN, false);
        bp_go();
        g_card.mounted = false;
        CHECK(bp_run_out());
        bp_ms(500u);
        CHECK(pb.failed != PLANE_ST_OK);
        const uint16_t idle = pb_row_now()->idle_ma;
        CHECK(idle != 0u);
        if (how < 2) {
            CHECK(scr->back());
            CHECK_EQ(pl_v.pop, PLANE_POP_UNSAVED);
            CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
            bp_tap(PLANE_C_STAY, 0);
            CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
            CHECK(scr->back());
        }
        if (how == 0) {             /* SAVE AGAIN, the card back in */
            g_card.mounted = true;
            ++g_card.mount;
            bp_ms(100u);
            bp_tap(PLANE_C_KEEP, 0);
            bp_ms(500u);
            CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
            CHECK(!plane_ctl_dirty());
        } else {
            if (how == 1) {
                bp_tap(PLANE_C_DISCARD, 0);
            } else {                /* another screen: nobody is asked */
                scr->leave();
                scr->enter();
            }
            bp_ms(200u);
            CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
            CHECK(plane_ctl_dirty());
            g_card.mounted = true;
            ++g_card.mount;
            bp_ms(100u);
            bp_tap(PLANE_C_BATCH, 0);       /* not before it is saved */
            CHECK_EQ(pl_v.page, PLANE_PAGE_PLANE);
            bp_tap(PLANE_C_SAVE, 0);
            bp_ms(500u);
            CHECK(!plane_ctl_dirty());
        }
        CHECK(bp_batch(1u, &g_d));
        CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_FREE);
        CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].idle_ma, idle);
        CHECK(bp_plane(&g_p));
        CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_FREE);
        bp_down();
    }
}

/* A save that failed is owed: with the card back SAVE AGAIN writes both. */
TEST_CASE(a_failed_save_is_owed)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_go();
    g_card.deny = true;
    CHECK(bp_run_out());
    bp_ms(500u);
    CHECK_EQ(pb.failed, PLANE_ST_DENIED);
    CHECK(pb.owed);
    const unsigned writes = g_card.writes;
    bp_ms(3000u);
    CHECK_EQ(g_card.writes, writes);        /* not tried by itself */
    g_card.deny = false;
    bp_tap(PLANE_C_SAVE_AGAIN, 0);
    bp_ms(500u);
    CHECK_EQ(pb.failed, PLANE_ST_OK);
    CHECK_STR_EQ(ui_router_alert(), TR(PB_RESULT_KEPT));
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_FREE);
    bp_down();
}

/* The screen left while the servo goes back to its center: the verdict was
 * there, and stands. */
TEST_CASE(a_verdict_stands_when_the_screen_is_left_on_the_way_back)
{
    static const char *back;
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_go();
    back = ui_servo_str(servo_limrun_phase_str(SERVO_LIMRUN_PH_RETURN));
    for (int i = 0; i < 20000 && strcmp(pb.st.phase, back) != 0; ++i) {
        bp_ms(10u);
    }
    CHECK(pb_driven());
    scr->leave();
    bp_ms(1500u);
    CHECK(!ra.armed && !g_p5_page.drive);
    CHECK_EQ(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].state, PLANE_FREE);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].state, PLANE_FREE);
    scr->enter();
    bp_down();
}

/* ------------------------------------------------- the servos replugged */

/* The panel starts anew with the card as it is, the servos as they are
 * plugged in. */
static void power_cycle(void)
{
    const pcard_t card = g_card;
    plane_key_t at[4];
    memcpy(at, bp.at, sizeof(at));
    bp_down();
    bp_up();
    g_card = card;
    g_card.pull_after = 0;
    for (unsigned i = 0u; i < 4u; ++i) {
        if (at[i] < PLANE_KEYS && bp.at[i] != at[i]) {
            bp_plug(at[i], i + 1u);
        }
    }
    bp_open();
}

/* The elevator was plugged in at P1 when the power went: neither CONTINUE
 * nor a new batch drives P1 as the aileron before a person looked. */
TEST_CASE(after_a_replug_the_servos_are_plugged_in_as_drawn)
{
    for (int ran = 0; ran < 2; ++ran) {
    for (int anew = 0; anew < 2; ++anew) {
        to_ready(PLANE_RUN_LIMIT_RUN, false);
        for (int i = 0; i < 3; ++i) {
            bp_tap(PLANE_C_SKIP, 0);
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_PLUG);
        CHECK_EQ(pb.b.key, PLANE_K_ELEVATOR_1);
        bp_tap(PLANE_C_PLUG, 1);
        bp_plug(PLANE_K_ELEVATOR_1, 1u);
        bp_tap(PLANE_C_GO_ON, 0);
        bp_ms(500u);
        if (ran != 0) {
            bp_center();
            bp_go();
            CHECK(bp_run_out());
            bp_ms(500u);
        }
        power_cycle();
        if (anew == 0) {
            bp_tap(PLANE_C_CONTINUE, 0);
        } else {
            bp_tap(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
            bp_tap(PLANE_C_START, 0);
        }
        bp_ms(500u);
        if (ran != 0 && anew == 0) {
            CHECK_EQ(pb.b.step, PLANE_STEP_END);
            bp_down();
            continue;               /* nothing is left to drive */
        }
        if (anew == 0) {            /* none of the row is at P1 */
            CHECK_EQ(pb.b.step, PLANE_STEP_PLUG);
            bp_down();
            continue;
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
        CHECK_EQ(pb.b.due, 1u);
        CHECK(!bp_shows(PLANE_C_HOLD, 0));
        bp_page();
        band_clear();
        bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
        CHECK_STR_EQ(ui_router_alert(), TR(PB_WIRE_FIRST));
        CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
        bp_all_off("WIRE");
        bp_plug(PLANE_K_AILERON_L1, 1u);
        bp_tap(PLANE_C_GO_ON, 0);
        CHECK(pb.b.step == PLANE_STEP_CENTER
              || pb.b.step == PLANE_STEP_PLUG);
        bp_down();
    }
    }
}

/* The elevator plugged in at P1 and run, the rest skipped: the batch is at
 * its END. */
static void elevator_at_p1(void)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    for (int i = 0; i < 3; ++i) {
        bp_tap(PLANE_C_SKIP, 0);
    }
    bp_tap(PLANE_C_PLUG, 1);
    bp_plug(PLANE_K_ELEVATOR_1, 1u);
    bp_tap(PLANE_C_GO_ON, 0);
    bp_ms(500u);
    bp_center();
    bp_go();
    CHECK(bp_run_out());
    bp_ms(500u);
}

/* The elevator is to go to P2: the plug moved, the power gone before PLUGGED
 * IN, with the card out from then on.  P2 is asked for all the same. */
TEST_CASE(a_plug_moved_before_plugged_in_is_known)
{
    for (int tapped = 0; tapped < 2; ++tapped) {
        to_ready(PLANE_RUN_LIMIT_RUN, false);
        for (int i = 0; i < 3; ++i) {
            bp_tap(PLANE_C_SKIP, 0);
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_PLUG);
        if (tapped != 0) {
            bp_tap(PLANE_C_PLUG, 2);
        }
        bp_ms(500u);
        const pcard_t card = g_card;
        const unsigned at = tapped != 0 ? 2u : 1u;
        CHECK(bp_batch(1u, &g_d));
        CHECK((g_d.check & (1u << (at - 1u))) != 0u);
        bp_plug(PLANE_K_ELEVATOR_1, at);
        bp_tap(PLANE_C_GO_ON, 0);
        g_card = card;                          /* it took none of that */
        power_cycle();
        bp_tap(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
        bp_tap(PLANE_C_START, 0);
        bp_ms(500u);
        CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
        CHECK((pb.b.due & (1u << (at - 1u))) != 0u);
        bp_down();
    }
}

/* A batch at its END runs one servo again: not before a person looked. */
TEST_CASE(a_run_from_the_end_asks_for_the_wiring_first)
{
    elevator_at_p1();
    power_cycle();
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    bp_tap(PLANE_C_AGAIN, PLANE_K_AILERON_L1);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
    CHECK(!bp_shows(PLANE_C_HOLD, 0));
    CHECK(!bp_shows(PLANE_C_SKIP, 0));
    bp_page();
    bp_all_off("WIRE from the END");
    bp_plug(PLANE_K_AILERON_L1, 1u);
    bp_tap(PLANE_C_GO_ON, 0);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_center();
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_FREE);
    /* As drawn now, and saved: not asked again. */
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.check, 0u);
    power_cycle();
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    bp_tap(PLANE_C_AGAIN, PLANE_K_AILERON_L1);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_down();
}

/* A new batch left at the question, by the home tag or by the power: it asks
 * again until a person has answered, and not after. */
TEST_CASE(a_new_batch_keeps_the_question_of_the_wiring)
{
    for (int power = 0; power < 2; ++power) {
        elevator_at_p1();
        power_cycle();
        bp_tap(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
        bp_tap(PLANE_C_START, 0);
        for (int again = 0; again < 3; ++again) {
            bp_ms(500u);
            CHECK_EQ(plane_ctl_plane()->batch, 2u);
            CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
            if (power != 0) {
                power_cycle();
            } else {
                CHECK(scr->back());
                bp_ms(300u);
                bp_tap(PLANE_C_BATCH, 0);
                bp_ms(300u);
            }
            bp_tap(PLANE_C_CONTINUE, 0);
        }
        bp_ms(500u);
        bp_plug(PLANE_K_AILERON_L1, 1u);
        bp_tap(PLANE_C_GO_ON, 0);
        bp_ms(500u);
        CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
        power_cycle();
        bp_tap(PLANE_C_CONTINUE, 0);
        bp_ms(500u);
        CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
        bp_down();
    }
}

/* The batch's file gone, after NARROW pulses: nothing goes on before a
 * person has chosen the pulses and plugged the servos in as drawn. */
TEST_CASE(without_its_file_a_batch_asks_for_pulses_and_wiring)
{
    static const plane_ctl_id_t k_go[] = { PLANE_C_CONTINUE, PLANE_C_START };
    char rows[PLANE_BATCH_PATH_SIZE];
    (void)plane_batch_path(rows, sizeof(rows), "Bixler", 1u);
    for (int bad = 0; bad < 2; ++bad) {
        bp_up();
        bp_open();
        bp_tap(PLANE_C_RUN, PLANE_RUN_LIMIT_RUN);
        bp_tap(PLANE_C_PULSES, PLANE_PULSES_NARROW);
        bp_start(PLANE_RUN_LIMIT_RUN, false);
        if (bad != 0) {
            put(rows, "nothing of a batch");
        } else {
            pcard_find(rows)->used = false;
        }
        power_cycle();
        for (int i = bad; i < 2; ++i) {
            band_clear();
            bp_tap(k_go[i], 0);
            CHECK_STR_EQ(ui_router_alert(), TR(PB_PULSE_LOST));
            CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
        }
        bp_page();
        bp_tap(PLANE_C_PULSES, PLANE_PULSES_NARROW);
        bp_tap(k_go[bad], 0);
        bp_ms(500u);
        CHECK_EQ(plane_ctl_batch()->pulses, PLANE_PULSES_NARROW);
        CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
        CHECK_EQ(pb.b.due, 7u);            /* each port of the plane */
        bp_tap(PLANE_C_GO_ON, 0);
        bp_ms(500u);
        CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
        CHECK_EQ(center_us(), 760u);
        bp_down();
    }
}

/* ASK AGAIN after a PASS, and the power gone between the two files: the rows
 * say open, the plane passed. */
TEST_CASE(asked_again_stands_when_the_power_goes_between_the_files)
{
    char file[PLANE_PATH_SIZE];
    (void)plane_path(file, sizeof(file), "Bixler");
    to_ready(PLANE_RUN_RUDDER_AUTO, true);
    bp_go();
    CHECK(to_ask());
    bp_tap(PLANE_C_WAY, PLANE_THROW_DOWN);
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_ms(500u);
    static pcard_file_t old;
    old = *pcard_find(file);
    bp_tap(PLANE_C_FORGET, 0);
    bp_ms(500u);
    *pcard_find(file) = old;
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_PASSED);
    power_cycle();
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    CHECK_EQ(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].state, PLANE_OPEN);
    CHECK(!way(PLANE_K_AILERON_L1)->known);
    CHECK(bp_plane(&g_p));
    CHECK(!g_p.pos[PLANE_K_AILERON_L1].learned.known);
    bp_down();
}

/* The run taken from the batch after the answer: the answer goes with it. */
TEST_CASE(an_answer_goes_with_a_run_that_is_lost)
{
    to_ready(PLANE_RUN_RUDDER_AUTO, true);
    bp_go();
    CHECK(to_ask());
    bp_tap(PLANE_C_WAY, PLANE_THROW_DOWN);
    CHECK(pb_way_now()->known);
    pb_run_lost();
    CHECK_EQ(pb.b.ended, PLANE_ENDED_ERROR);
    CHECK(!pb_way_now()->known);
    CHECK(!bp_shows(PLANE_C_FORGET, 0));
    bp_down();
}

/* Nothing replugged: no page more. */
TEST_CASE(a_restart_without_a_replug_asks_nothing)
{
    to_ready(PLANE_RUN_LIMIT_RUN, false);
    bp_go();
    CHECK(bp_run_out());
    bp_ms(500u);
    power_cycle();
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_down();
}

/* -------------------------------------------------------- another tail */

/* A V tail: two surfaces that go up and down, in the batch's order before
 * no rudder, and each asked for its own direction. */
TEST_CASE(a_v_tail_runs_without_a_side)
{
    static const plane_goals_t g = { { 200u, 180u }, 5u, 5u, 0u };
    static plane_t p;
    bp_up();
    CHECK_EQ(plane_init(&p, PLANE_MOTOR), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_V), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    for (int i = 0; i < 4; ++i) {
        bp.at[i] = PLANE_K_NONE;
    }
    bp_fit(&p, PLANE_K_VTAIL_L, "KST_X10-0000E", 1u, true);
    bp_fit(&p, PLANE_K_VTAIL_R, "KST_X10-0000F", 2u, false);
    CHECK_EQ(plane_set_goals(&p, plane_group(PLANE_K_VTAIL_L), &g),
             PLANE_OK);
    pcard_plane("Bixler", &p);
    bp_open();
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    bp_center();
    for (int i = 0; i < 2; ++i) {
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        CHECK_EQ(pb.b.key, i == 0 ? PLANE_K_VTAIL_L : PLANE_K_VTAIL_R);
        bp_go();
        CHECK(bp_run_out());
        CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
        bp_page();
        bp_tap(PLANE_C_GO_ON, 0);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_END);
    bp_down();
}

/* A servo that failed is "NICHT BESTANDEN"; FEHLER is an error's word. */
TEST_CASE(german_has_a_word_of_its_own_for_a_servo_that_failed)
{
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(TR(PB_FAIL), "NICHT BESTANDEN");
    CHECK_STR_EQ(TR(PB_V_FAILED), "NICHT BESTANDEN");
    CHECK(strstr(TR(PB_COUNTS_RUN), "FEHLER") == NULL);
    CHECK(strstr(TR(PB_COUNTS_SEARCH), "FEHLER") == NULL);
    CHECK(strstr(TR(PB_ERROR), "FEHLER") != NULL);
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(a_direction_is_kept_with_a_pass_alone);
    RUN(a_stored_direction_shows_and_is_taken_back);
    RUN(a_batch_drives_its_own_pulses);
    RUN(rudder_auto_and_narrow_pulses_are_no_choice);
    RUN(nothing_goes_on_after_a_short_fault_between_two_ports);
    RUN(a_batch_drives_from_its_hold_to_the_end_of_the_run);
    RUN(nothing_of_runs_acts_while_a_new_batch_is_written);
    RUN(another_cards_batch_is_not_written_over);
    RUN(a_failed_start_leaves_the_plane_unchanged);
    RUN(a_result_is_not_lost_by_leaving);
    RUN(a_failed_save_is_owed);
    RUN(a_verdict_stands_when_the_screen_is_left_on_the_way_back);
    RUN(after_a_replug_the_servos_are_plugged_in_as_drawn);
    RUN(a_plug_moved_before_plugged_in_is_known);
    RUN(a_run_from_the_end_asks_for_the_wiring_first);
    RUN(a_new_batch_keeps_the_question_of_the_wiring);
    RUN(without_its_file_a_batch_asks_for_pulses_and_wiring);
    RUN(asked_again_stands_when_the_power_goes_between_the_files);
    RUN(an_answer_goes_with_a_run_that_is_lost);
    RUN(a_restart_without_a_replug_asks_nothing);
    RUN(a_v_tail_runs_without_a_side);
    RUN(german_has_a_word_of_its_own_for_a_servo_that_failed);
    return test_summary("plane_batch_guard");
}
