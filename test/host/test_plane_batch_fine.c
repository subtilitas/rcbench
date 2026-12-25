/**
 * @file test_plane_batch_fine.c
 * @brief FINE CENTER in a whole batch on a simulated plane
 *        (plane_batch_run_rig.h), by holds and taps on the PLANE screen.
 *
 * The failures this is about: a step that comes where the bench cannot do it;
 * a servo driven without a hold; an end that leaves an output on; a new
 * center that is not on the card, or a PASS that outlives it; a servo whose
 * center is not known and is driven on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "servo_orig_keep.h"

static plane_t g_p;
static plane_batch_data_t g_d;

/** @brief NEUTRAL in registers, 0.1us.  @param reg Them.  @return it */
static int32_t neutral_in(const uint8_t *reg)
{
    kst_image_t img;
    int32_t dus = 0;
    memcpy(img.r, reg, sizeof(img.r));
    CHECK(kst_field_display(KST_F_NEUTRAL, kst_field_get(&img, KST_F_NEUTRAL),
                            &dus));
    return dus;
}

/** @brief Set it in a servo that is not on the port.
 *  @param key Whose.  @param dus NEUTRAL, 0.1us */
static void neutral_set(plane_key_t key, int32_t dus)
{
    kst_image_t img;
    uint16_t raw = 0u;
    uint8_t *reg = bp.at[bp_port] == key ? g_rig.sim.reg : bp.servo[key].reg;
    memcpy(img.r, reg, sizeof(img.r));
    CHECK(kst_field_raw_from_display(KST_F_NEUTRAL, dus, &raw));
    CHECK(kst_field_set(&img, KST_F_NEUTRAL, raw));
    memcpy(reg, img.r, sizeof(img.r));
}

/** @brief The bench, the sign as if it were measured, a batch begun. */
static void up(void)
{
    pb_fine_sign((uint8_t)SERVO_FINE_SIGN_PULSE);
    bp_up();
    bp_open();
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
}

/** @brief The bench gone, the sign as it ships. */
static void down(void)
{
    bp_down();
    pb_fine_sign((uint8_t)SERVO_FINE_KST_SIGN);
}

/** @brief On to a page, 30s at most.  @param page it  @return it came */
static bool until(plane_fine_page_t page)
{
    for (int i = 0; i < 1500 && pb.fine.page != (uint8_t)page; ++i) {
        bp_ms(20u);
    }
    if (pb.fine.page != (uint8_t)page) {
        T_FAIL("page %u, not %d; step %u, code %d", pb.fine.page, (int)page,
               pb.b.step, (int)pb.res.code);
    }
    return pb.fine.page == (uint8_t)page;
}

/** @brief The page's hold, to LINKAGE. */
static void to_linkage(void)
{
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK(until(PLANE_FINE_ON));
    CHECK(!ra.armed && !g_p5_page.drive);
    CHECK(bp_ready());
    bp_page();
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_FINING);
    CHECK(until(PLANE_FINE_LINKAGE));
    CHECK(ra.armed && g_p5_page.drive);
}

/** @brief A page's own hold, 2.1s.  @param id it */
static void hold_on(plane_ctl_id_t id)
{
    bp_touch(id, 0, TOUCH_EVENT_DOWN);
    bp_ms(2060u);
    if (bp_shows(id, 0)) {
        bp_touch(id, 0, TOUCH_EVENT_UP);
    } else {
        ev(1, 1, TOUCH_EVENT_UP, 1);
    }
    bp_ms(40u);
}

/** @brief This one is straight as it is: a tap where its page shows. */
static void straight(void)
{
    if (pb.b.step == (uint8_t)PLANE_STEP_FINE) {
        bp_ms(100u);
        bp_tap(PLANE_C_FINE_OK, 0);
    }
}

/** @brief Whether the page's title says that everything is off. */
static bool said_off(void)
{
    return pb.fine.power == (uint8_t)SERVO_RUN_PW_OFF;
}

/** @brief The run is over: until its result no page says that it holds, none
 *         has a control, and off is said only where it is.
 *  @param when For the report. */
static void nothing_holds(const char *when)
{
    for (int i = 0; i < 500 && pb.b.step == (uint8_t)PLANE_STEP_FINING; ++i) {
        const bool off = !ra.armed && !g_p5_page.drive;
        if (pb.fine.page != (uint8_t)PLANE_FINE_OVER || (said_off() && !off)
            || bp_shows(PLANE_C_FINE_OK, 0) || bp_shows(PLANE_C_HOLD, 0)) {
            T_FAIL("%s: page %u, off %d %d", when, pb.fine.page, said_off(),
                   off);
            return;
        }
        bp_ms(20u);
    }
}

TEST_CASE(a_new_center_goes_into_the_servo_and_onto_the_card)
{
    up();
    neutral_set(PLANE_K_AILERON_L1, 15060);
    bp_center();
    /* The next hold at once: CENTER's row is over, its next port is not. */
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    to_linkage();
    bp_page();
    CHECK(!pb_ready());
    for (int i = 0; i < 3; ++i) {
        bp_tap(PLANE_C_FINE_UP, 0);
    }
    bp_tap(PLANE_C_FINE_DOWN, 0);
    CHECK_EQ(pb.fine.us, 4);
    CHECK_EQ(ra.cmd, 1504u);
    bp_tap(PLANE_C_FINE_OK, 0);     /* grey off 0 */
    CHECK_EQ(pb.b.step, PLANE_STEP_FINING);
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_WRITE));
    CHECK(until(PLANE_FINE_CHECK));
    bp_page();
    CHECK_EQ(pb.fine.us, 4);
    CHECK(neutral_in(g_rig.sim.reg) < 15050);
    /* The old one back, then ADJUST and another. */
    hold_on(PLANE_C_FINE_BACK);
    CHECK(until(PLANE_FINE_WRITE));
    CHECK(until(PLANE_FINE_CHECK));
    CHECK_EQ(pb.fine.us, 0);
    CHECK_NEAR((float)neutral_in(g_rig.sim.reg), 15060.0f, 3.0f);
    bp_page();
    hold_on(PLANE_C_FINE_BACK);     /* grey: it is back */
    CHECK_EQ(pb.fine.page, PLANE_FINE_CHECK);
    bp_tap(PLANE_C_FINE_ADJUST, 0);
    CHECK(until(PLANE_FINE_LINKAGE));
    bp_tap(PLANE_C_FINE_UP, 0);
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_CHECK));
    const int32_t now = neutral_in(g_rig.sim.reg);
    bp_tap(PLANE_C_FINE_OK, 0);
    nothing_holds("straight");
    CHECK(bp_run_out());
    bp_all_off("straight");
    /* Its own run is next. */
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    CHECK(bp_batch(1u, &g_d));
    const plane_row_t *r = &g_d.row[PLANE_K_AILERON_L1];
    CHECK_EQ(r->center, PLANE_CENTER_SET);
    CHECK_NEAR((float)r->center_was_dus, 15060.0f, 3.0f);
    CHECK_EQ(r->ident.pulse_dus[SERVO_LIMRUN_P_NEUTRAL], now);
    /* The run takes the servo for the one it was, its new center too. */
    bp_go();
    CHECK(bp_run_out());
    if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
        T_FAIL("ended %u, code %d %s", pb.b.ended, (int)pb.res.code,
               pb.res.why);
    }
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].center, PLANE_CENTER_SET);
    CHECK_NEAR((float)neutral_in(g_rig.sim.reg), (float)now, 1.0f);
    /* The next one: the angle node off, its page, its own run. */
    CHECK(!plane_batch_moves_on(&pb.b));
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(pb.fine.why, PLANE_FINE_WHY_NONE);
    straight();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    bp_ms(500u);
    CHECK(bp_batch(1u, &g_d));
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].center, PLANE_CENTER_STRAIGHT);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_R1].center_was_dus, 0u);
    down();
}

/* A finger on a key: the tap's step after 0.45s and 8 a second, to 40us; one
 * that slides off adds nothing more, nor does the release. */
TEST_CASE(a_held_key_repeats_to_the_limit)
{
    up();
    bp_center();
    to_linkage();
    bp_touch(PLANE_C_FINE_UP, 0, TOUCH_EVENT_DOWN);
    bp_ms(400u);
    CHECK_EQ(pb.fine.us, 0);
    bp_ms(700u);
    const int8_t us = pb.fine.us;
    CHECK(us >= 10 && us <= 14);
    ev(1, 1, TOUCH_EVENT_MOVE, 1);
    bp_ms(1000u);
    CHECK_EQ(pb.fine.us, us);
    ev(1, 1, TOUCH_EVENT_UP, 1);
    bp_ms(100u);
    CHECK_EQ(pb.fine.us, us);
    bp_touch(PLANE_C_FINE_UP, 0, TOUCH_EVENT_DOWN);
    bp_ms(5000u);
    bp_touch(PLANE_C_FINE_UP, 0, TOUCH_EVENT_UP);
    bp_ms(100u);
    CHECK_EQ(pb.fine.us, 40);
    CHECK_EQ(ra.cmd, 1540u);
    bp_page();
    bp_tap(PLANE_C_FINE_ZERO, 0);
    bp_ms(3000u);
    CHECK_EQ(pb.fine.us, 0);
    /* 0 has nothing to write. */
    const unsigned writes = g_rig.sim.n_writes;
    hold_on(PLANE_C_FINE_WRITE);
    CHECK_EQ(pb.fine.page, PLANE_FINE_LINKAGE);
    CHECK_EQ(g_rig.sim.n_writes, writes);
    /* A second finger beside the first counts as a touch. */
    bp_ms(3000u);
    const uint32_t was = servo_run_fine()->touch_ms;
    ev(400, 200, TOUCH_EVENT_DOWN, 2);
    CHECK(servo_run_fine()->touch_ms != was);
    ev(400, 200, TOUCH_EVENT_UP, 2);
    down();
}

/** @brief What ends a page from outside. */
enum { BY_RUN, BY_STOP, BY_CANCEL, BY_LINK, BY_LEAVE, BYS };

TEST_CASE(every_page_ends_with_all_off)
{
    static const plane_fine_page_t k_page[] = {
        PLANE_FINE_NONE, PLANE_FINE_LINKAGE, PLANE_FINE_WRITE,
        PLANE_FINE_CHECK,
    };
    for (unsigned k = 0u; k < sizeof(k_page) / sizeof(k_page[0]); ++k) {
        for (int by = 0; by < BYS; ++by) {
            char when[40];
            (void)snprintf(when, sizeof(when), "page %u, end %d", k, by);
            up();
            bp_center();
            if (k == 0u) {
                CHECK(until(PLANE_FINE_ON));
                CHECK(bp_ready());
                bp_hold();
                bp_ms(400u);
                CHECK_EQ(pb.fine.page, PLANE_FINE_NONE);
            } else {
                to_linkage();
            }
            if (k > 1u) {
                bp_tap(PLANE_C_FINE_UP, 0);
                hold_on(PLANE_C_FINE_WRITE);
                CHECK(until(k_page[k]));
            }
            switch (by) {
            case BY_RUN:    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN); break;
            case BY_STOP:   p5_stop(true); break;
            case BY_CANCEL: scr->cancel(); break;
            case BY_LINK:   servo_screen_set_lost(g_rig.ms, 0u); break;
            default:        scr->leave(); break;
            }
            bp_ms(60u);
            CHECK(!ra.armed);
            nothing_holds(when);
            if (by == BY_RUN) {
                bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
            }
            bp_all_off(when);
            if (by != BY_LEAVE) {
                CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
                CHECK_EQ(pb.fine.page, PLANE_FINE_ON);
                CHECK(pb.fine.why != (uint8_t)PLANE_FINE_WHY_NONE);
                scr->render(&cv, 0);
            }
            if (by == BY_CANCEL && k == 3u) {
                CHECK_EQ(pb.fine.held, PLANE_FINE_HELD_NEW);
                CHECK(plane_ctl_batch()->row[pb.b.key].center_was_dus != 0u);
                CHECK_EQ(plane_ctl_batch()->row[pb.b.key].center,
                         PLANE_CENTER_NONE);
            }
            if (by == BY_STOP) {
                p5_stop(false);
            }
            down();
        }
    }
}

/* Cut between NEUTRAL's two registers: the page says that the center is not
 * known, and neither its hold nor CENTER's drives the servo. */
TEST_CASE(a_cut_write_keeps_the_servo_out_of_the_batch)
{
    up();
    neutral_set(PLANE_K_AILERON_L1, 14800);
    bp_center();
    to_linkage();
    for (int i = 0; i < 10; ++i) {
        bp_tap(PLANE_C_FINE_UP, 0);
    }
    const unsigned was = g_rig.sim.n_writes;
    hold_on(PLANE_C_FINE_WRITE);
    for (int i = 0; i < 20000 && g_rig.sim.n_writes == was; ++i) {
        bp_ms(1u);
    }
    CHECK_EQ(g_rig.sim.n_writes, was + 1u);
    CHECK(pb_stop());
    bp_all_off("cut");
    CHECK_EQ(pb.fine.held, PLANE_FINE_HELD_UNKNOWN);
    /* RUDDER AUTO compares its servo with no center that is not known. */
    CHECK(plane_ctl_batch()->row[PLANE_K_AILERON_L1].ident.known);
    CHECK(!plane_ctl_batch()->row[PLANE_K_AILERON_L1].ident.range);
    bp_ms(1000u);
    CHECK(!pb_ready());
    scr->render(&cv, 0);
    const unsigned arms = ra.arms;
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    /* STANDS STRAIGHT leads to CENTER, which is refused too. */
    bp_tap(PLANE_C_FINE_OK, 0);
    straight();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_ms(1000u);
    CHECK(!pb_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_EQ(ra.arms, arms);
    down();
}

/* The configuration goes under a write: no result names the servo, and what a
 * run before read of its pulses holds no more. */
TEST_CASE(a_run_lost_under_its_write_forgets_the_center)
{
    up();
    neutral_set(PLANE_K_AILERON_L1, 14800);
    bp_center();
    to_linkage();
    bp_tap(PLANE_C_FINE_UP, 0);
    hold_on(PLANE_C_FINE_WRITE);
    for (int i = 0; i < 20000 && !servo_run_fine()->sent; ++i) {
        bp_ms(1u);
    }
    bp_ms(20u);
    plane_row_t *r = &plane_ctl_batch()->row[PLANE_K_AILERON_L1];
    r->ident.known = r->ident.range = true;
    pb_run_lost();
    CHECK_EQ(pb.fine.held, PLANE_FINE_HELD_UNKNOWN);
    CHECK(r->ident.known && !r->ident.range);
    CHECK_EQ(r->center, PLANE_CENTER_NONE);
    down();
}

/* A run stopped behind a write leaves its center: STANDS STRAIGHT on the ON
 * page is a new center then, and none once RESTORE brought the old one back,
 * before that tap or after it. */
TEST_CASE(straight_after_a_stop_says_which_center_it_is)
{
    static uint8_t mem[2][SERVO_ORIG_BYTES];
    for (int back = 0; back < 3; ++back) {
        up();
        neutral_set(PLANE_K_AILERON_L1, 15060);
        bp_center();
        to_linkage();
        bp_tap(PLANE_C_FINE_UP, 0);
        hold_on(PLANE_C_FINE_WRITE);
        CHECK(until(PLANE_FINE_CHECK));
        CHECK(pb_stop());
        bp_all_off("stopped");
        plane_row_t *r = &plane_ctl_batch()->row[PLANE_K_AILERON_L1];
        const uint16_t was = r->center_was_dus;
        CHECK_NEAR((float)was, 15060.0f, 3.0f);
        if (back == 2) {
            bp_ms(200u);
            bp_tap(PLANE_C_FINE_OK, 0);
            CHECK_EQ(r->center, PLANE_CENTER_SET);
        }
        if (back != 0) {
            servo_orig_list_t l;
            memset(&l, 0, sizeof(l));
            memset(mem, 0, sizeof(mem));
            (void)snprintf(l.done[0].id, sizeof(l.done[0].id), "%s", r->servo);
            CHECK(kst_field_raw_from_display(KST_F_NEUTRAL, was,
                                             &l.done[0].neutral));
            l.done_n = 1u;
            l.seq = 1u;
            (void)servo_orig_put(&l, mem[0]);
            servo_orig_keep_start(mem, NULL, 0u);
            neutral_set(PLANE_K_AILERON_L1, was);
        }
        bp_ms(200u);
        CHECK_EQ(r->center_was_dus, back != 0 ? 0u : was);
        if (back != 0) {
            CHECK_EQ(r->ident.pulse_dus[SERVO_LIMRUN_P_NEUTRAL], was);
        }
        if (back == 2) {
            CHECK_EQ(r->center, PLANE_CENTER_NONE);     /* asked again */
            down();
            servo_orig_keep_start(NULL, NULL, 0u);
            continue;
        }
        CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
        bp_tap(PLANE_C_FINE_OK, 0);
        CHECK_EQ(r->center, back != 0 ? PLANE_CENTER_STRAIGHT
                                      : PLANE_CENTER_SET);
        down();
        servo_orig_keep_start(NULL, NULL, 0u);
    }
}

/* What the pages say, posed: each is drawn in both languages, none like
 * another, and a change of any of them repaints. */
TEST_CASE(every_page_and_every_end_reads_differently)
{
    static const plane_fine_view_t k[] = {
        { .page = PLANE_FINE_ON },
        { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_NO_TOUCH },
        { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_PUSHED },
        { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_PUSHED,
          .held = PLANE_FINE_HELD_OLD },
        { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_PUSHED,
          .held = PLANE_FINE_HELD_NEW },
        { .page = PLANE_FINE_ON, .why = PLANE_FINE_WHY_PUSHED,
          .held = PLANE_FINE_HELD_UNKNOWN },
        { .page = PLANE_FINE_LINKAGE },
        { .page = PLANE_FINE_LINKAGE, .us = 40 },
        { .page = PLANE_FINE_LINKAGE, .us = -40 },
        { .page = PLANE_FINE_LINKAGE, .us = 40, .left_s = 42u },
        { .page = PLANE_FINE_WRITE },
        { .page = PLANE_FINE_WRITE, .at = 2u, .of = 4u },
        { .page = PLANE_FINE_WRITE, .at = 2u, .of = 4u, .phase = "X" },
        { .page = PLANE_FINE_CHECK, .us = 6 },
        { .page = PLANE_FINE_CHECK, .us = 6, .left_s = 42u },
        { .page = PLANE_FINE_CHECK },
        { .page = PLANE_FINE_OVER },
        { .page = PLANE_FINE_OVER, .why = PLANE_FINE_WHY_NO_TOUCH },
        { .page = PLANE_FINE_OVER, .why = PLANE_FINE_WHY_PUSHED },
        { .page = PLANE_FINE_OVER, .power = SERVO_RUN_PW_GOING },
        { .page = PLANE_FINE_OVER, .power = SERVO_RUN_PW_ON },
        { .page = PLANE_FINE_OVER, .power = SERVO_RUN_PW_UNREAD },
        { .page = PLANE_FINE_ON, .power = SERVO_RUN_PW_ON },
        { .page = PLANE_FINE_ON, .power = SERVO_RUN_PW_UNREAD },
    };
    enum { N = sizeof(k) / sizeof(k[0]) };
    uint32_t seen[2 * N], sig[N];
    unsigned n = 0u;
    up();
    bp_center();
    CHECK(until(PLANE_FINE_ON));
    const plane_fine_view_t was = pb.fine;
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l != 0 ? UI_LANG_DE : UI_LANG_EN);
        for (unsigned i = 0u; i < N; ++i) {
            pb.fine = k[i];
            pb.fine.step_us = 2u;
            pb.fine.most_us = 40u;
            sig[i] = pf_signature(&pb.fine);
            memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
            pf_draw(&cv, &pb.fine);
            uint32_t h = 2166136261u;
            for (size_t p = 0u; p < (size_t)W * H; ++p) {
                h = (h ^ fb[p]) * 16777619u;
            }
            for (unsigned o = 0u; o < n; ++o) {
                if (seen[o] == h) {
                    T_FAIL("view %u, language %d is view %u again", i, l, o);
                }
            }
            seen[n++] = h;
            for (unsigned o = 0u; l == 0 && o < i; ++o) {
                /* The phase's words are the batch's own part. */
                if (sig[o] == sig[i] && k[i].phase == NULL) {
                    T_FAIL("view %u repaints no view %u", i, o);
                }
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    pb.fine = was;
    CHECK_STR_EQ(pf_label(PLANE_C_HOLD), "");
    down();
}

/* A surface that stands straight has its run open: a batch continued goes to
 * its READY, and to the page of one that does not. */
TEST_CASE(a_batch_continued_asks_for_the_rest)
{
    up();
    bp_center();
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_ms(100u);
    bp_tap(PLANE_C_FINE_OK, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_tap(PLANE_C_DOT, (int)PLANE_K_AILERON_R1);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    to_linkage();
    scr->leave();                   /* as the power goes: nothing is said */
    bp_all_off("left");
    bp_open();
    bp_tap(PLANE_C_CONTINUE, 0);
    bp_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);  /* its center is done */
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_ms(100u);
    bp_tap(PLANE_C_SKIP, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    down();
}

/* A servo plugged in later has no CENTER of its own: this page's hold brings
 * it there.  A label that names no maker: asked first, then this page. */
TEST_CASE(a_servo_plugged_in_later_and_one_without_a_name)
{
    up();
    bp_center();
    straight();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_tap(PLANE_C_SKIP, 0);
    straight();
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_SKIP, 0);
    CHECK_EQ(pb.b.key, PLANE_K_ELEVATOR_1);
    CHECK_EQ(pb.b.step, PLANE_STEP_PLUG);
    bp_plug(PLANE_K_ELEVATOR_1, 1u);
    bp_tap(PLANE_C_PLUG, 1);
    bp_tap(PLANE_C_GO_ON, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    to_linkage();
    bp_tap(PLANE_C_FINE_OK, 0);
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    down();

    pb_fine_sign((uint8_t)SERVO_FINE_SIGN_PULSE);
    bp_up();
    bp_open();
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                             "ACME-00001", NULL), PLANE_OK);
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    bp_center();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_tap(PLANE_C_MAKER, (int)PLANE_MAKER_KST);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bp_tap(PLANE_C_FINE_OK, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    down();
}

/* A PASS is of the center it was measured with. */
TEST_CASE(a_new_center_opens_a_pass_again)
{
    up();
    bp_center();
    straight();
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    bp_ms(500u);
    plane_ctl_batch()->row[PLANE_K_AILERON_L1].center = PLANE_CENTER_NONE;
    bp_ms(100u);
    bp_tap(PLANE_C_REPEAT, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].state, PLANE_PASSED);
    bp_clip(PLANE_K_NONE);
    to_linkage();
    bp_tap(PLANE_C_FINE_UP, 0);
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_CHECK));
    bp_tap(PLANE_C_FINE_OK, 0);
    CHECK(bp_run_out());
    bp_ms(500u);
    CHECK(bp_plane(&g_p));
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_OPEN);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    down();
}

/* A center far off PULSE CENTER: RUDDER AUTO's new travel turns the surface
 * off straight, its verify says so, and REPEAT leads back to this page. */
TEST_CASE(a_step_too_far_can_be_taken_back)
{
    up();
    neutral_set(PLANE_K_AILERON_L1, 15000);
    bp_center();
    to_linkage();
    for (int i = 0; i < 15; ++i) {
        bp_tap(PLANE_C_FINE_UP, 0);
    }
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_CHECK));
    bp_tap(PLANE_C_FINE_OK, 0);
    CHECK(bp_run_out());
    straight();
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.res.code, SERVO_RUN_C_VERIFY);
    CHECK_STR_EQ(pb_why_check((uint16_t)pb.res.code), TR(PBC_CENTER_SET));
    bp_ms(500u);
    bp_tap(PLANE_C_REPEAT, 0);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_STR_EQ(pb_why_check((uint16_t)SERVO_RUN_C_VERIFY),
                 TR(PBC_CENTER_SET));
    bp_clip(PLANE_K_NONE);
    to_linkage();
    for (int i = 0; i < 15; ++i) {
        bp_tap(PLANE_C_FINE_DOWN, 0);
    }
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_CHECK));
    CHECK_NEAR((float)neutral_in(g_rig.sim.reg), 15000.0f, 20.0f);
    bp_tap(PLANE_C_FINE_OK, 0);
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_go();
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.ended, PLANE_ENDED_PASS);
    down();
}

/* No step: with the sign not known, with other pulses, in LIMIT RUN, for
 * another maker's servo. */
TEST_CASE(the_step_comes_only_where_the_bench_can)
{
    for (int k = 0; k < 4; ++k) {
        pb_fine_sign((uint8_t)(k == 0 ? SERVO_FINE_SIGN_NONE
                                      : SERVO_FINE_SIGN_CENTER));
        bp_up();
        bp_open();
        if (k == 3) {
            for (unsigned i = 0u; i < PLANE_KEYS; ++i) {
                char id[16];
                (void)snprintf(id, sizeof(id), "HITEC-%05u", i);
                if (plane_ctl_plane()->pos[i].servo[0] != '\0') {
                    CHECK_EQ(plane_set_servo(plane_ctl_edit(), (plane_key_t)i,
                                             id, NULL), PLANE_OK);
                }
            }
        }
        if (k == 1) {
            pb.pulses = (uint8_t)PLANE_PULSES_WIDE;
        }
        bp_start(k == 2 ? PLANE_RUN_LIMIT_RUN : PLANE_RUN_RUDDER_AUTO, true);
        bp_center();
        if (pb.b.step != (uint8_t)PLANE_STEP_READY) {
            T_FAIL("case %d: step %u", k, pb.b.step);
        }
        down();
    }
}

int main(void)
{
    RUN(a_new_center_goes_into_the_servo_and_onto_the_card);
    RUN(a_held_key_repeats_to_the_limit);
    RUN(every_page_ends_with_all_off);
    RUN(a_cut_write_keeps_the_servo_out_of_the_batch);
    RUN(a_run_lost_under_its_write_forgets_the_center);
    RUN(straight_after_a_stop_says_which_center_it_is);
    RUN(every_page_and_every_end_reads_differently);
    RUN(a_batch_continued_asks_for_the_rest);
    RUN(a_servo_plugged_in_later_and_one_without_a_name);
    RUN(a_new_center_opens_a_pass_again);
    RUN(a_step_too_far_can_be_taken_back);
    RUN(the_step_comes_only_where_the_bench_can);
    return test_summary("plane_batch_fine");
}
