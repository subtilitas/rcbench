/**
 * @file
 * @brief FINE CENTER of a plane's batch on a servo node, by holds and taps on
 *        the PLANE screen: the panel's own model, its `rio` task's half and
 *        its Bluetooth side against the node's own modules
 *        (node_core_far.h).
 *
 * The failures this is about: a grant that ends under a person's work; a
 * second hold or a card at the node; a servo let go while hands are at the
 * linkage; an end that leaves the rail or a port on, or one that comes on
 * again by itself; a new center that is not in the servo.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "plane_batch_core_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"
#include "../../shared/ui/servo_node/servo_node_prep_test.h"
#include "../../shared/ui/plane/plane_screen_test.h"

/** @brief S1's NEUTRAL, 0.1us. */
static int32_t neutral_now(void)
{
    kst_image_t img;
    int32_t dus = 0;
    memcpy(img.r, run.kst.reg, sizeof(img.r));
    CHECK(kst_field_display(KST_F_NEUTRAL, kst_field_get(&img, KST_F_NEUTRAL),
                            &dus));
    return dus;
}

/** @brief The plane of @p n servos behind a link of @p lat ms, CENTER's row
 *         done, its first surface on the ON page. */
static void at_on(unsigned n, uint32_t lat)
{
    pb_fine_sign((uint8_t)SERVO_FINE_SIGN_PULSE);
    up(n);
    /* up() keeps the servos in TEST's range: here their travel is theirs. */
    for (unsigned k = 0u; k < 10u; ++k) {
        bn.port[k].sv.cfg.limit_lo_us = bn.port[k].sv.cfg.limit_hi_us = 0u;
    }
    run.sv = bn.port[1].sv;
    np_lat(lat);
    bn_start(PLANE_RUN_RUDDER_AUTO, true);
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
}

/** @brief The bench gone, the sign as it ships. */
static void over(void)
{
    down();
    pb_fine_sign((uint8_t)SERVO_FINE_KST_SIGN);
}

/** @brief On to a page, 60s at most.  @param page It.  @return It came. */
static bool until(plane_fine_page_t page)
{
    for (int i = 0; i < 3000 && pb.fine.page != (uint8_t)page; ++i) {
        bn_ms(20u);
    }
    if (pb.fine.page != (uint8_t)page) {
        T_FAIL("page %u, not %d; step %u, code %d %s", pb.fine.page, (int)page,
               pb.b.step, (int)pb.res.code, pb.res.why);
    }
    return pb.fine.page == (uint8_t)page;
}

/** @brief The one hold on the panel, to LINKAGE: S@p k alone is on, under a
 *         grant and with no card at the node. */
static void to_linkage(unsigned k)
{
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK(until(PLANE_FINE_ON));
    CHECK(bn_ready());
    CHECK(np_off());
    const unsigned cards = core_did()->cards;
    bn_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_FINING);
    CHECK(until(PLANE_FINE_LINKAGE));
    CHECK(core_granted());
    CHECK_EQ(core_did()->cards, cards);
    CHECK_EQ(np.ports, 1u << (k - 1u));
    CHECK(np.rail);
    CHECK_EQ(nio_pulse_us(k), 1500u);
}

/** @brief A page's own hold.  @param id It. */
static void hold_on(plane_ctl_id_t id)
{
    bn_touch(id, 0, TOUCH_EVENT_DOWN);
    bn_ms(2060u);
    if (bn_shows(id, 0)) {
        bn_touch(id, 0, TOUCH_EVENT_UP);
    } else {
        ev(1, 1, TOUCH_EVENT_UP, 1);
    }
    bn_ms(40u);
}

/** @brief S1 holds a pulse for so long: the pin has it in every 20ms, the
 *         grant stands, nothing is refused.
 *  @param ms How long.  @param us The pulse. */
static void held(uint32_t ms, uint16_t us)
{
    unsigned bad = 0u;
    /* The tunnel holds the task: a turn takes longer than its 20ms. */
    for (const uint32_t t0 = nio_now; nio_now - t0 < ms;) {
        bn_ms(20u);
        bad += nio_pulse_us(1u) != us || !np.rail || np.ports != 1u
                       || !core_granted() || run.stopped
                   ? 1u : 0u;
    }
    if (bad != 0u) {
        T_FAIL("%u looks in %ums not held at %u: pulse %u, rail %d, grant %d",
               bad, (unsigned)ms, us, nio_pulse_us(1u), np.rail,
               core_granted());
    }
}

/** @brief Whether the page's title says that everything is off. */
static bool said_off(void)
{
    return pb.fine.power == (uint8_t)SERVO_RUN_PW_OFF;
}

/** @brief The run is over: until the port is back no page says that it holds,
 *         none has a control, and off is said only where it is, 600ms after
 *         the end at the latest where the node still says so.
 *  @param when For the report.  @param link The node's frames come. */
static void nothing_holds(const char *when, bool link)
{
    const uint32_t t0 = nio_now;
    while (pb.b.step == (uint8_t)PLANE_STEP_FINING && nio_now - t0 < 20000u) {
        if (pb.fine.page != (uint8_t)PLANE_FINE_OVER
            || (said_off() && !np_off())
            || (link && !said_off() && nio_now - t0 > 600u)
            || bn_shows(PLANE_C_FINE_OK, 0) || bn_shows(PLANE_C_HOLD, 0)) {
            T_FAIL("%s: page %u, off %d %d after %ums", when, pb.fine.page,
                   said_off(), np_off(), (unsigned)(nio_now - t0));
            return;
        }
        bn_ms(20u);
    }
}

/* The whole step on S1 under one hold on the panel: taps, WRITE, OLD CENTER
 * BACK, ADJUST, another WRITE, STANDS STRAIGHT; RUDDER AUTO takes the servo
 * with its new center, and the next surface follows. */
TEST_CASE(a_new_center_by_one_hold_on_the_panel)
{
    at_on(2u, 30u);
    const int32_t first = neutral_now();
    to_linkage(1u);
    for (int i = 0; i < 3; ++i) {
        bn_tap(PLANE_C_FINE_UP, 0);
    }
    bn_tap(PLANE_C_FINE_DOWN, 0);
    held(1000u, 1504u);
    const unsigned cards = core_did()->cards;
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_WRITE));
    CHECK(until(PLANE_FINE_CHECK));
    CHECK_EQ(pb.fine.us, 4);
    CHECK(neutral_now() <= first - 30);
    held(1000u, 1500u);
    hold_on(PLANE_C_FINE_BACK);
    CHECK(until(PLANE_FINE_WRITE));
    CHECK(until(PLANE_FINE_CHECK));
    CHECK_NEAR((float)neutral_now(), (float)first, 3.0f);
    bn_tap(PLANE_C_FINE_ADJUST, 0);
    CHECK(until(PLANE_FINE_LINKAGE));
    bn_tap(PLANE_C_FINE_UP, 0);
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_CHECK));
    CHECK(core_granted());
    CHECK_EQ(core_did()->cards, cards);
    const int32_t now_dus = neutral_now();
    bn_tap(PLANE_C_FINE_OK, 0);
    CHECK_EQ(pb.fine.page, PLANE_FINE_OVER);
    nothing_holds("straight", true);
    CHECK(bn_run_out());
    bn_all_off("straight");
    CHECK(!core_granted());
    CHECK(!run.stopped && !core_latched());
    CHECK_EQ(plane_ctl_batch()->row[PLANE_K_AILERON_L1].center,
             PLANE_CENTER_SET);
    /* RUDDER AUTO of this surface, with the center it has now. */
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    CHECK(bn_go());
    if (pb.b.ended != (uint8_t)PLANE_ENDED_PASS) {
        T_FAIL("ended %u, code %d %s", pb.b.ended, (int)pb.res.code,
               pb.res.why);
    }
    CHECK_NEAR((float)neutral_now(), (float)now_dus, 1.0f);
    /* The next one holds on its own port, and stays as it is. */
    CHECK(!plane_batch_moves_on(&pb.b));
    bn_on();
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    to_linkage(2u);
    bn_tap(PLANE_C_FINE_OK, 0);
    CHECK(bn_run_out());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_R1);
    CHECK_EQ(run.clash, 0u);
    CHECK_EQ(run.other, 0u);
    over();
}

/* A person takes 12 minutes at the linkage, a tap every 5: the servo is held
 * all along, by one grant, and WRITE goes under it. */
TEST_CASE(twelve_minutes_at_the_linkage)
{
    at_on(1u, 30u);
    to_linkage(1u);
    held(300000u, 1500u);
    bn_tap(PLANE_C_FINE_UP, 0);
    held(300000u, 1502u);
    bn_tap(PLANE_C_FINE_UP, 0);
    held(120000u, 1504u);
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_CHECK));
    held(1000u, 1500u);
    CHECK_EQ(core_did()->cards, 0u);
    bn_tap(PLANE_C_FINE_OK, 0);
    CHECK(bn_run_out());
    bn_all_off("12min");
    over();
}

/* Nobody comes back: off 10 minutes after the last touch, and it stays. */
TEST_CASE(ten_minutes_without_a_touch)
{
    at_on(1u, 30u);
    to_linkage(1u);
    held(SERVO_FINE_IDLE_MS - 10000u, 1500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINING);
    CHECK(pb.fine.left_s != 0u && pb.fine.left_s <= 10u);
    bn_ms(11000u);
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.fine.why, PLANE_FINE_WHY_NO_TOUCH);
    CHECK(np_off());
    bn_all_off("10min");
    CHECK(!core_granted());
    CHECK(!run.stopped && !core_latched());
    over();
}

/* 8 steps a second over a link that takes 100ms for each exchange: the value
 * and the pin are together 300ms after the finger leaves. */
TEST_CASE(a_held_key_over_a_slow_link)
{
    at_on(1u, 100u);
    to_linkage(1u);
    bn_touch(PLANE_C_FINE_DOWN, 0, TOUCH_EVENT_DOWN);
    for (const uint32_t t0 = nio_now; nio_now - t0 < 2000u;) {
        bn_ms(20u);
    }
    bn_touch(PLANE_C_FINE_DOWN, 0, TOUCH_EVENT_UP);
    for (const uint32_t t0 = nio_now; nio_now - t0 < 300u;) {
        bn_ms(20u);
    }
    CHECK(pb.fine.us <= -20 && pb.fine.us >= -30);
    CHECK_EQ(nio_pulse_us(1u), 1500 + pb.fine.us);
    held(2000u, (uint16_t)(1500 + pb.fine.us));
    over();
}

/* A person who pushes against the servo, 2.4A: the panel ends the run after
 * 1500ms as on the bench.  The node's own rule is 3.0A, so it asks nobody. */
TEST_CASE(a_push_ends_on_the_panel)
{
    at_on(1u, 30u);
    to_linkage(1u);
    uint32_t ms = 0u;
    CHECK_EQ(core_stall_rule(&ms), 3000u);
    CHECK_EQ(ms, 400u);
    run.sv.cfg.stop_hi_us = 1400u;          /* shorter than a push that ends it */
    bn_ms(800u);
    run.sv.cfg.stop_hi_us = 1880u;
    held(1000u, 1500u);
    run.sv.cfg.stop_hi_us = 1400u;
    const uint32_t t0 = nio_now;
    while (np.rail && nio_now - t0 < 5000u) {
        bn_ms(20u);
    }
    CHECK(nio_now - t0 >= 1400u && nio_now - t0 <= 2200u);
    bn_ms(1000u);
    CHECK(np_off());
    CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
    CHECK_EQ(pb.fine.why, PLANE_FINE_WHY_PUSHED);
    CHECK_EQ(core_did()->cards, 0u);
    over();
}

/* Cut between the two registers of NEUTRAL: S1 of this node is refused, by
 * this page and by CENTER, and says why. */
TEST_CASE(a_cut_write_keeps_the_port_out)
{
    at_on(1u, 30u);
    to_linkage(1u);
    for (int i = 0; i < 14; ++i) {     /* 28us: both registers of NEUTRAL */
        bn_tap(PLANE_C_FINE_DOWN, 0);
    }
    const unsigned was = run.kst.n_writes;
    hold_on(PLANE_C_FINE_WRITE);
    for (int i = 0; i < 2000 && run.kst.n_writes == was; ++i) {
        run_for(10u);
    }
    CHECK_EQ(run.kst.n_writes, was + 1u);
    CHECK(pb_stop());
    bn_ms(20000u);
    CHECK(np_off());
    CHECK_EQ(pb.fine.held, PLANE_FINE_HELD_UNKNOWN);
    CHECK(kst_prog_journal_held(kst_panel_model()));
    CHECK(!pb_ready());
    CHECK(lim_journal_why() != NULL && strstr(lim_journal_why(), "S1") != NULL);
    bn_tap(PLANE_C_FINE_OK, 0);             /* STANDS STRAIGHT: CENTER's */
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    bn_ms(1000u);
    CHECK(!pb_ready());
    CHECK(np_off());
    over();
}

/** @brief The page's pixels, as one number. */
static uint32_t drawn(void)
{
    uint32_t h = 2166136261u;
    plane_screen_invalidate();
    scr->render(&cv, 0);
    for (size_t p = 0u; p < (size_t)W * H; ++p) {
        h = (h ^ fb[p]) * 16777619u;
    }
    return h;
}

/* STOP RUN at the linkage, and the node takes the port's OFF and not the
 * rail's: the page says that it switches off, after 2s that it did not and
 * what to do, and is never green.  With its supply pulled it goes on. */
TEST_CASE(a_rail_that_stays_on_is_not_called_off)
{
    at_on(1u, 30u);
    to_linkage(1u);
    np.deaf_off = true;
    bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    const uint32_t t0 = nio_now;
    uint32_t going = 0u;
    while (nio_now - t0 < 30000u) {
        bn_ms(20u);
        if (pb.fine.page != (uint8_t)PLANE_FINE_OVER || said_off()) {
            T_FAIL("page %u, power %u after %ums", pb.fine.page,
                   pb.fine.power, (unsigned)(nio_now - t0));
            break;
        }
        if (pb.fine.power == (uint8_t)SERVO_RUN_PW_GOING) {
            going = nio_now - t0;
        }
    }
    ev(1, 1, TOUCH_EVENT_UP, 1);
    CHECK(np.rail && np.ports == 0u);
    CHECK(going >= 1500u && going <= 2500u);
    CHECK_EQ(pb.fine.power, SERVO_RUN_PW_ON);
    const uint32_t stays = drawn();
    if (branch()) {             /* the OFF is taken late: off, and on */
        np.deaf_off = false;
        core_off(RCNODE_SPT_RAIL);
        bn_ms(3000u);
        CHECK(np_off());
        CHECK(said_off());
        CHECK_EQ(pb.fine.page, PLANE_FINE_ON);
        branch_end();
    }
    np.deaf_off = false;
    np.rail = false;            /* its supply pulled */
    bn_link(false);
    bn_ms(3000u);
    CHECK_EQ(pb.fine.page, PLANE_FINE_ON);
    CHECK_EQ(pb.fine.power, SERVO_RUN_PW_UNREAD);
    CHECK(drawn() != stays);
    over();
}

/* The IOmcu's answers stop while the radio is up, and an exchange takes 450ms:
 * a pulse whose command is not taken for 400ms ends the step, all off. */
TEST_CASE(a_silent_or_slow_tunnel_ends_the_step)
{
    at_on(1u, 30u);
    to_linkage(1u);
    for (int slow = 0; slow < 2; ++slow) {
        if (!branch()) {
            continue;
        }
        const uint32_t t0 = nio_now;
        if (slow != 0) {
            nio_cost = 450u;
        }
        while (np.rail && nio_now - t0 < 5000u) {
            nio_end = slow != 0 ? -1 : (int)SRV_TUN_TIMEOUT;
            bn_ms(20u);
        }
        const uint32_t took = nio_now - t0;
        nio_end = -1;
        nio_cost = 30u;
        if (took > 1500u) {
            T_FAIL("slow %d: rail %d after %ums", slow, np.rail,
                   (unsigned)took);
        }
        nothing_holds(slow != 0 ? "slow" : "silent", false);
        bn_ms(5000u);
        CHECK(np_off());
        CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
        CHECK(pb.fine.why != (uint8_t)PLANE_FINE_WHY_NONE);
        CHECK(!core_granted());
        branch_end();
    }
    over();
}

/** @brief What ends a page from outside. */
enum { BY_RUN, BY_STOP, BY_NODE_STOP, BY_NODE_OFF, BY_PORT_OFF, BY_LINK,
       BY_BOND, BY_IOMCU, BY_LEAVE, BYS };

/** @brief Ended there now: everything off within 700ms, nothing on later.
 *  @param by What ends it.  @param page Where, for the report. */
static void ended(int by, unsigned page)
{
    char when[40];
    (void)snprintf(when, sizeof(when), "page %u, end %d", page, by);
    switch (by) {
    case BY_RUN:       bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN); break;
    case BY_STOP:      run_stop(true); break;
    case BY_NODE_STOP: core_stop(0u); break;
    case BY_NODE_OFF:  core_off(RCNODE_SPT_RAIL); break;
    case BY_PORT_OFF:  core_off(1u); break;
    case BY_LINK:      bn_link(false); break;
    case BY_BOND:      core_unbond(); run_bond_lost(); break;
    case BY_IOMCU:     core_iomcu_mum(); break;
    default:           scr->leave(); break;
    }
    if (by == BY_IOMCU) {
        bn_ms(1000u);           /* its silence is an error of the node then */
    }
    /* A bond lost in the set-up: it waits for its read, and is not over. */
    if (by != BY_LEAVE && !(by == BY_BOND && page == 0u)) {
        bn_ms(260u);            /* an OFF there is read in the next frame */
        nothing_holds(when, by != BY_LINK && by != BY_BOND && by != BY_IOMCU);
    }
    bn_ms(700u);
    if (by == BY_RUN) {
        bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
    }
    const unsigned ons = np.ons;
    const bool off = np_off();
    bn_ms(5000u);
    for (int i = 0; i < 20 && pb_driven(); ++i) {
        bn_ms(500u);            /* a set-up waits 10s for its read */
    }
    if (!off || !np_off() || np.ons != ons || pb_driven()
        || core_granted()) {
        T_FAIL("%s: off %d then %d, %u ONs, driven %d, grant %d", when, off,
               np_off(), np.ons - ons, pb_driven(), core_granted());
    }
    const bool by_hand = by == BY_RUN || by == BY_NODE_OFF || by == BY_PORT_OFF
                         || by == BY_LEAVE;
    const bool stop = by == BY_STOP || by == BY_NODE_STOP;
    if ((by_hand || stop) && run.stopped != stop) {
        T_FAIL("%s: STOP %d", when, run.stopped);
    }
    if (by != BY_LEAVE) {
        CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
        if (by != BY_BOND) {    /* the node still says what it does */
            CHECK_EQ(pb.fine.power, by == BY_LINK ? SERVO_RUN_PW_UNREAD
                                                  : SERVO_RUN_PW_OFF);
        }
        CHECK(pb.fine.why != (uint8_t)PLANE_FINE_WHY_NONE);
        scr->render(&cv, 0);
    }
}

/* Every page, whatever ends it: SAFE, the port and the rail off, and none of
 * them on again without a hold. */
TEST_CASE(every_page_ends_with_the_node_off)
{
    at_on(1u, 30u);
    CHECK(bn_ready());
    bn_hold();
    for (int by = 0; by < BYS; ++by) {      /* the port is being set up */
        if (branch()) {
            ended(by, 0u);
            branch_end();
        }
    }
    CHECK(until(PLANE_FINE_LINKAGE));
    for (int by = 0; by < BYS; ++by) {
        if (branch()) {
            ended(by, 1u);
            branch_end();
        }
    }
    bn_tap(PLANE_C_FINE_UP, 0);
    hold_on(PLANE_C_FINE_WRITE);
    CHECK(until(PLANE_FINE_WRITE));
    unsigned n = 0u;
    CHECK_EQ(pb.fine.at, 1u);
    CHECK_EQ(pb.fine.of, 4u);
    for (; pb.fine.page == (uint8_t)PLANE_FINE_WRITE; ++n) {
        if (branch()) {                     /* each step of the session */
            ended((int)(n % (unsigned)BYS), 2u);
            branch_end();
        }
        bn_ms(140u);
    }
    CHECK(n >= 3u * (unsigned)BYS);
    CHECK_EQ(pb.fine.page, PLANE_FINE_CHECK);
    for (int by = 0; by < BYS; ++by) {
        if (branch()) {
            ended(by, 3u);
            branch_end();
        }
    }
    over();
}

/** @brief READY's row of a label.  @param label It.  @return It or NULL */
static const pb_check_t *row(const char *label)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, label) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/* The page names all that the hold switches on, and keeps it back without
 * its node. */
TEST_CASE(the_page_says_what_goes_on_and_what_is_missing)
{
    at_on(1u, 30u);
    CHECK(bn_ready());
    const pb_check_t *r = row(TR(PB_L_GOES_ON));
    CHECK(r != NULL && strcmp(r->value, "5.00V, S1, ARM") == 0 && !r->warn);
    const uint32_t alone = drawn();
    if (branch()) {                         /* no link: grey, with the why */
        bn_link(false);
        bn_ms(1500u);
        CHECK(!pb_ready());
        r = row(TR(PL_NODE));
        CHECK(r != NULL && r->bad);
        CHECK(drawn() != alone);
        bn_hold();
        CHECK_EQ(pb.b.step, PLANE_STEP_FINE);
        CHECK(np_off());
        branch_end();
    }
    if (branch()) {     /* APP MODE off: the node asks on its screen too */
        core_app_mode(false);
        bn_ms(1500u);
        CHECK(bn_shows(PLANE_C_ACCEPT, 0));
        CHECK(!bn_shows(PLANE_C_HOLD, 0));
        CHECK(!bn_shows(PLANE_C_FINE_OK, 0));
        CHECK(!pb_ready());
        CHECK(drawn() != alone);
        branch_end();
    }
    if (branch()) {     /* a port that waits to go back: said, or left so */
        uint8_t note[SNP_NOTE_MAX];
        snp_note_t o;
        memset(&o, 0, sizeof(o));
        o.k = 4u;
        (void)snprintf(o.addr, sizeof(o.addr), "%s", BN_ADDR);
        np.flash_n = snp_note_put(&o, note);
        np.deaf_src = true;                 /* it does not go back yet */
        np.rail = true;
        servo_run_node_store(np_keep, NULL, note, np.flash_n);
        bn_ms(500u);
        CHECK(servo_run_node_owed() != NULL);
        CHECK(!pb_ready());
        CHECK(bn_shows(PLANE_C_LEAVE_PORT, 0));
        CHECK(drawn() != alone);
        bn_tap(PLANE_C_LEAVE_PORT, 0);
        CHECK(servo_run_node_owed() == NULL);
        CHECK(!bn_shows(PLANE_C_LEAVE_PORT, 0));
        branch_end();
    }
    if (branch()) {     /* a board without port switches feeds all of them */
        v.f.fitted = 0u;
        bn_ms(500u);
        CHECK(drawn() != alone);
        branch_end();
    }
    over();
}

int main(void)
{
    RUN(a_new_center_by_one_hold_on_the_panel);
    RUN(twelve_minutes_at_the_linkage);
    RUN(ten_minutes_without_a_touch);
    RUN(a_held_key_over_a_slow_link);
    RUN(a_push_ends_on_the_panel);
    RUN(a_cut_write_keeps_the_port_out);
    RUN(a_rail_that_stays_on_is_not_called_off);
    RUN(a_silent_or_slow_tunnel_ends_the_step);
    RUN(every_page_ends_with_the_node_off);
    RUN(the_page_says_what_goes_on_and_what_is_missing);
    return test_summary("plane_batch_node_fine");
}
