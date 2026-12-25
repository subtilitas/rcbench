/**
 * @file test_servo_run_fine.c
 * @brief servo_run.h's FINE CENTER on the bench's own port, with the
 *        modelled KST servo and its programmer (servo_run_bench_rig.h).
 *
 * The failures this is about: a write the wrong way or of another register;
 * an end that leaves the pulse or the supply on, or brings either back; a
 * write cut between NEUTRAL's two registers after which the servo is driven
 * on; an old center that is lost.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_run_bench_rig.h"

#include "off_press.h"
#include "kst_cut_record.h"
#include "servo_orig_keep.h"

/* servo_screen_int.h's and servo_run_int.h's, whose layout macros this suite
 * does not take. */
bool lim_seam_center_now(uint16_t dus[3]);
bool servo_orig_keep_center(uint16_t dus);
bool lim_fine_write(uint16_t dus);

/** @brief The records' two copies. */
static uint8_t g_mem[2][SERVO_ORIG_BYTES];

/** @brief The records as the memory has them.  @return them */
static servo_orig_list_t kept(void)
{
    servo_orig_list_t l;
    memset(&l, 0, sizeof(l));
    (void)servo_orig_get(&l, g_mem[0], SERVO_ORIG_BYTES);
    (void)servo_orig_get(&l, g_mem[1], SERVO_ORIG_BYTES);
    return l;
}

/** @brief FINE CENTER on the rig's port.  @return it */
static servo_run_cfg_t fine_cfg(void)
{
    servo_run_cfg_t c = cfg_of(SERVO_RUN_FINE);
    c.angle = (servo_run_angle_t){ 0 };
    c.fine_sign = (uint8_t)SERVO_FINE_SIGN_PULSE;
    return c;
}

/** @brief NEUTRAL in the servo's registers, 0.1us.  @return it */
static int32_t neutral(void)
{
    kst_image_t img;
    int32_t dus = 0;
    memcpy(img.r, g_rig.sim.reg, sizeof(img.r));
    CHECK(kst_field_display(KST_F_NEUTRAL, kst_field_get(&img, KST_F_NEUTRAL),
                            &dus));
    return dus;
}

/** @brief Where the shaft stands off the servo's middle, in the horn model's
 *         us.  The model names the place by NEUTRAL's own number, which a new
 *         NEUTRAL moves: the way from it is what a real shaft would show, if
 *         NEUTRAL is a pulse.  @return it */
static float shaft(void)
{
    kst_image_t img;
    int32_t dus = 0;
    memcpy(img.r, g_rig.sim.acting, sizeof(img.r));
    (void)kst_field_display(KST_F_NEUTRAL, kst_field_get(&img, KST_F_NEUTRAL),
                            &dus);
    return sim_horn_us(g_rig.sim.acting, ra.cmd, 4.0f, false)
           - (float)dus / 10.0f;
}

/** @brief Set it.  @param dus NEUTRAL, 0.1us */
static void neutral_set(int32_t dus)
{
    kst_image_t img;
    uint16_t raw = 0u;
    memcpy(img.r, g_rig.sim.reg, sizeof(img.r));
    CHECK(kst_field_raw_from_display(KST_F_NEUTRAL, dus, &raw));
    CHECK(kst_field_set(&img, KST_F_NEUTRAL, raw));
    memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
    memcpy(g_rig.sim.acting, img.r, sizeof(img.r));
}

/** @brief The caller up, the servo's NEUTRAL at @p dus, no record. */
static void bench(int32_t dus)
{
    caller_up();
    memset(g_mem, 0, sizeof(g_mem));
    servo_orig_keep_start(g_mem, NULL, 0u);
    g_rig.on_rail = true;
    ra.pd_poll = true;
    neutral_set(dus);
}

/** @brief The hold.  @return what the start said */
static servo_run_start_t hold_start(void)
{
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    return (servo_run_start_t)hl_got;
}

/** @brief On to a state of servo_fine.h, 30s at most.
 *  @param st it  @return whether it came */
static bool until(servo_fine_state_t st)
{
    for (int i = 0; i < 30000; ++i) {
        const servo_fine_t *f = servo_run_fine();
        if (f != NULL && f->state == (uint8_t)st) {
            return true;
        }
        ra_ms(1u);
    }
    return false;
}

/** @brief FINE CENTER from the hold to its page. */
static void to_hold(void)
{
    const servo_run_cfg_t c = fine_cfg();
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK_EQ(hl_refusals(true), 0);
    CHECK_EQ(hold_start(), SERVO_RUN_GO);
    CHECK(until(SERVO_FINE_HOLD));
    CHECK(ra.armed && g_rig.sup_on);
}

/** @brief The pulse moved by @p us, tap by tap. */
static void nudge(int us)
{
    for (int k = 0; k < abs(us); k += SERVO_FINE_STEP_US) {
        CHECK(servo_run_fine_do(us > 0 ? SERVO_FINE_ASK_UP
                                       : SERVO_FINE_ASK_DOWN));
        ra_ms(40u);
    }
    CHECK_EQ(ra.cmd, 1500 + us);
}

/** @brief Off, and off for 10s more with nobody's hold. */
static bool stays_off(void)
{
    const int bad = t_case_failed;
    ra_ms(140u);            /* a power cycle's OFF is asked once it reads OFF */
    CHECK(!ra.armed);
    CHECK(!g_rig.sup_on);
    const unsigned arms = ra.arms, ons = ra.pd_ons;
    for (int i = 0; i < 1000; ++i) {
        ra_ms(10u);
        CHECK(!ra.armed && !g_rig.sup_on);
    }
    CHECK_EQ(ra.arms, arms);
    CHECK_EQ(ra.pd_ons, ons);
    return t_case_failed == bad;
}

/** @brief The run's result.  @return it */
static servo_run_result_t result(void)
{
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    return r;
}

/** @brief The configuration gone, whatever port is held first. */
static void done(void)
{
    given_back();
}

TEST_CASE(a_nudge_is_written_and_stands_at_the_center)
{
    static const int k_us[] = { 6, -20, 40, -40 };
    for (size_t i = 0u; i < sizeof(k_us) / sizeof(k_us[0]); ++i) {
        bench(15200);
        uint8_t before[KST_REG_COUNT];
        memcpy(before, g_rig.sim.reg, sizeof(before));
        to_hold();
        nudge(k_us[i]);
        const float want = shaft();
        CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
        CHECK(until(SERVO_FINE_CHECK));
        CHECK_EQ(ra.cmd, 1500u);
        CHECK_NEAR(shaft(), want, 0.3f);
        /* Up in the pulse is down in NEUTRAL, and nothing else moved. */
        CHECK((neutral() < 15200) == (k_us[i] > 0));
        for (unsigned a = 0u; a < KST_REG_COUNT; ++a) {
            CHECK(a == 0x0Au || a == 0x0Bu || g_rig.sim.reg[a] == before[a]);
        }
        const servo_fine_t *f = servo_run_fine();
        CHECK_NEAR((float)f->was_dus, 15200.0f, 3.0f);
        CHECK_NEAR((float)f->now_dus, (float)neutral(), 1.0f);
        CHECK_EQ(kept().n, 1u);         /* until a person accepts it */
        CHECK(servo_run_fine_do(SERVO_FINE_ASK_STRAIGHT));
        stays_off();
        to_done();
        const servo_run_result_t r = result();
        CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
        CHECK_EQ(r.files, SERVO_RUN_F_NONE);
        CHECK(r.ident.known && r.ident.range);
        CHECK_EQ(r.ident.pulse_dus[0], neutral());
        CHECK_EQ(kept().n, 0u);
        CHECK_EQ(ra.opens_csv + ra.opens_txt, 0u);
        done();
    }
}

TEST_CASE(straight_at_once_opens_no_session)
{
    bench(15002);
    const unsigned starts = g_rig.starts;
    to_hold();
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_STRAIGHT));
    stays_off();
    to_done();
    const servo_run_result_t r = result();
    CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
    CHECK(!r.ident.known);
    CHECK_EQ(g_rig.starts, starts);
    CHECK_EQ(g_rig.sim.n_writes, 0u);
    CHECK_EQ(kept().n, 0u);
    done();
}

TEST_CASE(the_old_center_comes_back)
{
    bench(15200);
    uint8_t before[KST_REG_COUNT];
    memcpy(before, g_rig.sim.reg, sizeof(before));
    to_hold();
    nudge(30);
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
    CHECK(until(SERVO_FINE_CHECK));
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_ADJUST));
    nudge(-10);
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
    CHECK(until(SERVO_FINE_CHECK));
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_BACK));
    CHECK(until(SERVO_FINE_CHECK));
    CHECK_EQ(memcmp(before, g_rig.sim.reg, sizeof(before)), 0);
    CHECK(servo_run_stop());
    stays_off();
    to_done();
    CHECK_EQ(kept().n, 0u);     /* nothing of the run is left in the servo */
    /* The first session's file has the servo as found: no other is saved. */
    CHECK_EQ(g_rig.fc.saves, 1u);
    done();
}

/** @brief What ends a run from outside. */
enum { BY_STOP, BY_CANCEL, BY_OFF, BY_LINK, BY_METER, BY_RELEASE, BYS };

/** @brief Do it.  @param by which */
static void end_by(int by)
{
    switch (by) {
    case BY_STOP:    (void)servo_run_stop(); break;
    case BY_CANCEL:  servo_run_cancel(); break;
    case BY_OFF:     off_press_note(); break;
    case BY_LINK:    servo_screen_set_lost(g_rig.ms, 0u); break;
    case BY_METER:   ra.win_end = g_rig.ms + 10000000u; break;
    default:         servo_run_release(); break;
    }
}

TEST_CASE(every_end_in_every_state_leaves_all_off)
{
    for (int st = SERVO_FINE_CENTER; st <= SERVO_FINE_CHECK; ++st) {
        for (int by = 0; by < BYS; ++by) {
            bench(15200);
            const servo_run_cfg_t c = fine_cfg();
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            ra_ms(200u);
            CHECK_EQ(hold_start(), SERVO_RUN_GO);
            if (st > SERVO_FINE_HOLD) {
                CHECK(until(SERVO_FINE_HOLD));
                nudge(40);
                CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
            }
            CHECK(until((servo_fine_state_t)st));
            end_by(by);
            ra_ms(by == BY_METER ? 400u : 60u);
            if (!stays_off()) {
                printf("state %d, end %d\n", st, by);
            }
            done();
        }
    }
}

TEST_CASE(an_off_in_the_hold_starts_nothing)
{
    bench(15200);
    const servo_run_cfg_t c = fine_cfg();
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    hl_press(false);
    ra_ms(1000u);
    servo_run_cancel();
    ra_ms(1500u);
    hl_lift();
    CHECK(hl_got != SERVO_RUN_GO);
    CHECK_EQ(ra.arms, 0u);
    given_back_from(true);
}

TEST_CASE(a_pulse_not_taken_ends_it)
{
    bench(15002);
    to_hold();
    nudge(40);
    ra.no_ack = true;
    /* The last one landed up to 100ms ago, the refresh's own time. */
    ra_ms(SERVO_FINE_ACK_MS - 120u);
    CHECK_EQ(servo_run_fine()->state, SERVO_FINE_HOLD);
    ra_ms(180u);
    stays_off();
    to_done();
    CHECK_EQ(result().code, SERVO_RUN_C_LINK);
    done();
}

/* A position is taken for the first time after the ARM: its age counts from
 * there, at the start and after a write, and none taken ends the run. */
TEST_CASE(no_position_taken_after_an_arm_ends_it)
{
    for (int again = 0; again < 2; ++again) {
        bench(15200);
        const servo_run_cfg_t c = fine_cfg();
        CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
        ra_ms(200u);
        ra.no_ack = again == 0;
        CHECK_EQ(hold_start(), SERVO_RUN_GO);
        CHECK(until(SERVO_FINE_CENTER));
        if (again == 1) {
            CHECK(until(SERVO_FINE_HOLD));
            nudge(20);
            CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
            CHECK(until(SERVO_FINE_ARM));
            ra.no_ack = true;
        }
        const uint32_t from = g_rig.ms;
        for (int i = 0; i < 5000 && servo_screen_limit_running(); ++i) {
            ra_ms(1u);
        }
        CHECK(g_rig.ms - from <= SERVO_FINE_ACK_MS + 500u);
        stays_off();
        to_done();
        CHECK_EQ(result().code, SERVO_RUN_C_LINK);
        done();
    }
}

/* ARM ends the position the panel's link says again: the center's is sent
 * after each, though the pulse is the one of before. */
TEST_CASE(the_position_is_sent_after_every_arm)
{
    bench(15200);
    to_hold();
    CHECK(ra.pos_held);
    nudge(20);
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
    CHECK(until(SERVO_FINE_CHECK));
    CHECK(ra.pos_held);
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_BACK));
    CHECK(until(SERVO_FINE_ARM));
    CHECK(!ra.pos_held);
    CHECK(until(SERVO_FINE_CHECK));
    CHECK(ra.pos_held);
    CHECK_EQ(ra.cmd, 1500u);
    CHECK(servo_run_stop());
    stays_off();
    to_done();
    done();
}

TEST_CASE(ten_minutes_without_a_touch_and_a_servo_that_pushes)
{
    bench(15002);
    to_hold();
    ra_ms(SERVO_FINE_IDLE_MS - 1000u);
    CHECK_EQ(servo_run_fine()->state, SERVO_FINE_HOLD);
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_TOUCH));
    ra_ms(SERVO_FINE_IDLE_MS - 1000u);
    CHECK_EQ(servo_run_fine()->state, SERVO_FINE_HOLD);
    ra_ms(1100u);
    stays_off();
    to_done();
    CHECK_EQ(result().code, SERVO_RUN_C_NO_ANSWER);
    done();

    bench(15002);
    to_hold();
    ra.fixed = true;
    ra.fixed_a = 1.2f;
    ra_ms(SERVO_FINE_PUSH_MS - 200u);
    CHECK_EQ(servo_run_fine()->state, SERVO_FINE_HOLD);
    ra_ms(300u);
    stays_off();
    to_done();
    CHECK_EQ(result().code, SERVO_RUN_C_STALL);
    done();

    bench(15002);
    to_hold();
    ra.fixed = true;
    ra.fixed_a = 3.0f;
    ra_ms(100u);
    stays_off();
    to_done();
    CHECK_EQ(result().code, SERVO_RUN_C_CURRENT);
    done();
}

/* From 1480us 20us of pulse are a write of both registers.  Cut after each. */
TEST_CASE(a_write_cut_in_the_middle_keeps_the_servo_out_of_use)
{
    for (unsigned after = 1u; after <= 2u; ++after) {
        for (int by = BY_STOP; by <= BY_LINK; ++by) {
            bench(14800);
            to_hold();
            nudge(20);
            const unsigned was = g_rig.sim.n_writes;
            CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
            for (int i = 0; i < 20000 && g_rig.sim.n_writes < was + after;
                 ++i) {
                ra_ms(1u);
            }
            CHECK_EQ(g_rig.sim.n_writes, was + after);
            CHECK_EQ(servo_run_fine()->state, SERVO_FINE_WRITE);
            end_by(by);
            ra_ms(60u);
            stays_off();
            CHECK_EQ(servo_run_fine()->held, SERVO_FINE_HELD_UNKNOWN);
            const servo_orig_list_t l = kept();
            CHECK_EQ(l.n, 1u);
            kst_image_t img = sim_bench_image();
            CHECK(kst_field_set(&img, KST_F_NEUTRAL,
                                l.rec[0].value[SERVO_ORIG_F_NEUTRAL]));
            int32_t dus = 0;
            CHECK(kst_field_display(KST_F_NEUTRAL,
                                    kst_field_get(&img, KST_F_NEUTRAL), &dus));
            CHECK_NEAR((float)dus, 14800.0f, 3.0f);
            to_done();
            done();
            /* Neither of the two starts on this port. */
            CHECK(kst_prog_journal_held(M));
            static const servo_run_kind_t k_kind[] = { SERVO_RUN_FINE,
                                                       SERVO_RUN_CENTER };
            for (unsigned k = 0u; k < 2u; ++k) {
                servo_run_cfg_t c = fine_cfg();
                c.kind = k_kind[k];
                c.fine_sign = k == 0u ? c.fine_sign : 0u;
                CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
                ra_ms(200u);
                CHECK(hl_lists(cut_why("P1")));
                char tag[24];
                CHECK_STR_EQ(ready_tag(cut_why("P1"), tag, sizeof(tag)),
                             TR(RDY_TAG_CUT_WRITE));
                const unsigned arms = ra.arms;
                CHECK(hold_start() != SERVO_RUN_GO);
                ra_ms(1000u);
                CHECK_EQ(ra.arms, arms);
                CHECK(!g_rig.sup_on);
                done();
            }
        }
    }
}

/* The record counts on its own port and on no other, and CENTER asks for a
 * write of NEUTRAL alone. */
TEST_CASE(a_cut_write_is_of_its_port_and_of_its_field)
{
    enum { NO = KST_PROG_NO_PIN };
    static const struct { uint8_t port, node; kst_field_id_t f;
                          bool center, fine; uint8_t pin; } k[] = {
        { RIG_PORT, 0u, KST_F_NEUTRAL, true, true, NO },
        { RIG_PORT, 0u, KST_F_DUTY, false, true, NO },
        { RIG_PORT, KST_PROG_NODE_OPEN, KST_F_NEUTRAL, true, true, NO },
        { RIG_PORT + 1u, 0u, KST_F_NEUTRAL, false, false, NO },
        /* Port 1 of a servo node, S1 there and S3. */
        { RIG_PORT, 1u, KST_F_NEUTRAL, false, false, NO },
        { RIG_PORT, 3u, KST_F_NEUTRAL, false, false, NO },
        /* The ports renumbered since, V1 chosen on a carrier counted as V2:
         * the record is where its GPIO is, whatever the number. */
        { RIG_PORT + 1u, 0u, KST_F_NEUTRAL, true, true, RIG_PIN },
        { RIG_PORT, 0u, KST_F_NEUTRAL, false, false, RIG_PIN + 1u },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int fine = 0; fine < 2; ++fine) {
            bench(15002);
            cut_record(k[i].port, k[i].node, k[i].pin, k[i].f);
            port_view_t v;
            port_view_unknown(&v);
            v.count = 4u;
            v.pin[RIG_PORT] = RIG_PIN;
            port_view_set(&v);
            servo_run_cfg_t c = fine_cfg();
            c.kind = fine != 0 ? SERVO_RUN_FINE : SERVO_RUN_CENTER;
            c.fine_sign = fine != 0 ? c.fine_sign : 0u;
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            ra_ms(200u);
            const bool no = fine != 0 ? k[i].fine : k[i].center;
            if (hl_lists(cut_why("P1")) != no) {
                T_FAIL("record %u, fine %d", i, fine);
            }
            CHECK_EQ(hl_refusals(false) == 0, !no);
            given_back_from(true);  /* nothing ran */
        }
    }
}

/* The servo keeps one of the two registers, or both: what the run says is
 * what the servo holds, and it is not driven on. */
TEST_CASE(a_write_that_does_not_land_says_what_is_held)
{
    static const int k_reg[] = { 0x0A, 0x0B, -1 };
    for (unsigned i = 0u; i < 3u; ++i) {
        bench(14800);
        const int32_t was = neutral();
        to_hold();
        nudge(20);
        g_rig.sim.fault[0] = (sim_fault_t){ .kind = SIM_WRITE,
                                            .reg = k_reg[i], .count = 1000u,
                                            .action = SIM_F_WRITE_IGNORE };
        g_rig.sim.n_faults = 1u;
        CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
        for (int k = 0; k < 30000 && servo_screen_limit_running(); ++k) {
            ra_ms(1u);
        }
        stays_off();
        const servo_fine_t *f = servo_run_fine();
        CHECK_EQ(kept().n, f->held == (uint8_t)SERVO_FINE_HELD_OLD ? 0u : 1u);
        if (f->held == (uint8_t)SERVO_FINE_HELD_OLD) {
            CHECK_EQ(neutral(), was);
        } else if (f->held == (uint8_t)SERVO_FINE_HELD_NEW) {
            CHECK_EQ(f->now_dus, neutral());
        }
        to_done();
        CHECK_EQ(result().code, SERVO_RUN_C_WRITE);
        done();
    }
}

/** @brief What keeps a step from its end. */
enum { NO_REST, NO_ARM_AGAIN, OTHER_SERVO, NO_SERVO, FAR_CENTER, SILENT, STEPS };

/* Each step that does not come to its end ends the run with its own reason,
 * everything off. */
TEST_CASE(each_step_that_fails_has_its_reason)
{
    static const struct { int what; servo_run_code_t code; } k[] = {
        { NO_REST, SERVO_RUN_C_NOT_AT_REST },
        { NO_ARM_AGAIN, SERVO_RUN_C_NO_SWITCH },
        { OTHER_SERVO, SERVO_RUN_C_NO_SERVO },
        { NO_SERVO, SERVO_RUN_C_NO_SERVO },
        { FAR_CENTER, SERVO_RUN_C_NEW_CENTER },
        { SILENT, SERVO_RUN_C_PROG },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        bench(k[i].what == FAR_CENTER ? 13650 : 15200);
        if (k[i].what == NO_REST) {
            const servo_run_cfg_t c = fine_cfg();
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            ra_ms(200u);
            CHECK_EQ(hold_start(), SERVO_RUN_GO);
            CHECK(until(SERVO_FINE_CENTER));
            ra.fixed = true;
        } else {
            to_hold();
            nudge(40);
            if (k[i].what == NO_SERVO) {
                g_rig.sim.fault[0] = (sim_fault_t){ .kind = SIM_ANY,
                    .reg = -1, .count = 100000u, .action = SIM_F_DEAF };
                g_rig.sim.n_faults = 1u;
            }
            CHECK(servo_run_fine_do(SERVO_FINE_ASK_WRITE));
        }
        if (k[i].what == OTHER_SERVO) {
            CHECK(until(SERVO_FINE_CHECK));
            neutral_set(15600);         /* another one is on the port */
            CHECK(servo_run_fine_do(SERVO_FINE_ASK_BACK));
        } else if (k[i].what == NO_ARM_AGAIN) {
            CHECK(until(SERVO_FINE_LEAVE));
            ra.no_arm = true;
        } else if (k[i].what == SILENT) {
            CHECK(until(SERVO_FINE_LEAVE));
            g_rig.cut = true;
        }
        for (int n = 0; n < 60000 && servo_screen_limit_running(); ++n) {
            /* A servo that swings: 0.2A and 0.8A in turn. */
            ra.fixed_a = (g_rig.ms / 100u) % 2u != 0u ? 0.8f : 0.2f;
            ra_ms(1u);
        }
        CHECK(!servo_screen_limit_running());
        g_rig.cut = false;
        stays_off();
        to_done();
        if (result().code != k[i].code) {
            T_FAIL("%d: code %d, end %u", k[i].what, (int)result().code,
                   servo_run_fine()->end);
        }
        done();
    }
}

/* A center asked with no session open writes nothing and opens no record; one
 * no servo takes neither. */
TEST_CASE(a_center_without_a_session_is_refused)
{
    bench(15200);
    CHECK(!lim_fine_write(15000u));
    CHECK(!servo_orig_keep_center(15000u));
    CHECK_EQ(kst_panel_run_neutral(60000u), KST_PROG_MSG_EDIT_LOCKED);
    uint16_t raw = 0u, dus[3];
    CHECK(!kst_panel_run_neutral_now(&raw));
    CHECK(!lim_seam_center_now(dus));
    CHECK_EQ(kept().n, 0u);
    CHECK_EQ(g_rig.sim.n_writes, 0u);
    given_back_from(true);
}

TEST_CASE(what_fine_center_does_not_take)
{
    bench(15002);
    servo_run_cfg_t c = fine_cfg();
    c.fine_sign = (uint8_t)SERVO_FINE_KST_SIGN;     /* not measured */
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_FINE);
    c = fine_cfg();
    c.fine_sign = 3u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_FINE);
    c = fine_cfg();
    c.port = 0u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_FINE);
    c = fine_cfg();
    c.node = true;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_FINE);
    c = fine_cfg();
    c.kind = SERVO_RUN_CENTER;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_FINE);
    CHECK(servo_run_fine() == NULL);
    CHECK(!servo_run_fine_do(SERVO_FINE_ASK_UP));
}

/* A CENTER's hold covers the next port for 3s: not after a FINE CENTER. */
TEST_CASE(no_center_goes_by_itself_around_it)
{
    bench(15002);
    servo_run_cfg_t c = fine_cfg();
    c.kind = SERVO_RUN_CENTER;
    c.fine_sign = 0u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    ra_ms(200u);
    CHECK_EQ(hold_start(), SERVO_RUN_GO);
    to_done();
    CHECK_EQ(result().verdict, SERVO_RUN_V_FOUND);
    done();
    to_hold();                  /* within the 3s, by a hold of its own */
    CHECK(servo_run_fine_do(SERVO_FINE_ASK_STRAIGHT));
    to_done();
    done();
    c.port = 2u;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK_EQ(servo_run_center_next(), SERVO_RUN_NO_HOLD);
    done();
}

int main(void)
{
    RUN(a_nudge_is_written_and_stands_at_the_center);
    RUN(straight_at_once_opens_no_session);
    RUN(the_old_center_comes_back);
    RUN(every_end_in_every_state_leaves_all_off);
    RUN(an_off_in_the_hold_starts_nothing);
    RUN(a_pulse_not_taken_ends_it);
    RUN(no_position_taken_after_an_arm_ends_it);
    RUN(the_position_is_sent_after_every_arm);
    RUN(ten_minutes_without_a_touch_and_a_servo_that_pushes);
    RUN(a_write_cut_in_the_middle_keeps_the_servo_out_of_use);
    RUN(a_cut_write_is_of_its_port_and_of_its_field);
    RUN(a_write_that_does_not_land_says_what_is_held);
    RUN(each_step_that_fails_has_its_reason);
    RUN(a_center_without_a_session_is_refused);
    RUN(what_fine_center_does_not_take);
    RUN(no_center_goes_by_itself_around_it);
    return test_summary("servo_run_fine");
}
