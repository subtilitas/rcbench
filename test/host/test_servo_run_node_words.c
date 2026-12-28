/**
 * @file
 * @brief servo_run.h with node_prep where a servo node port cannot be set up,
 *        or does not go back as it was (servo_run_prep_rig.h): the reason a
 *        person reads, the code beside it, and the bench after it.
 *
 * The failures this is about: a hold on a pin that something else has, which
 * switches the rail on; a preparation that failed taken for another reason,
 * or with an output left on; a port left changed without a word, or with
 * another port's or voltage's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "servo_run_prep_rig.h"

#include "../../shared/ui/servo_run/servo_run_int.h"
#include "../../shared/ui/servo_run/servo_run_test.h"

/** @brief LIMIT RUN on S@p k, set up by its start, in force. */
static void in_force(unsigned k)
{
    servo_run_cfg_t c = cfg_of(SERVO_RUN_LIMIT, k);
    c.node_prep = true;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(400u);
}

/** @brief The hold's 2s, the finger off. */
static servo_run_start_t hold(void)
{
    hl_press(false);
    run_for(2300u);
    hl_lift();
    return hl_got;
}

/** @brief To the end of the run and of the way back, 60s at most. */
static void to_done(void)
{
    for (int i = 0; i < 600 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        run_for(100u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
}

/** @brief The node asked for nothing and nothing changed there. */
static void untouched(void)
{
    CHECK_EQ(np.ons + np.jobs, 0u);
    CHECK_EQ(np.flash_n, 0u);
    CHECK_EQ(np.mv, 7400u);
    CHECK(np_off());
    CHECK_EQ(memcmp(np.slots, nio.slots, sizeof(np.slots)), 0);
}

/** @brief A slot of the IOmcu as somebody bound it. */
static void slot_is(unsigned i, uint16_t drv, unsigned k, uint16_t range)
{
    uint16_t *r = &nio.slots[i * LINK_OS_STRIDE];
    r[LINK_OS_DRIVER] = drv;
    r[LINK_OS_PIN] = nio_gpio(k);
    r[LINK_OS_RANGE] = range;
    r[LINK_OS_RATE_HZ] = 50u;
}

/** @brief The frame of a node that reads as another board. */
static void see_board(void)
{
    np_see();
    nio_rio.snap.id[LINK_ID_HARDWARE] = 3u;
}

/* Every reason the port cannot be had stands on the list before the hold,
 * and the hold itself is refused with it: nothing is switched or written. */
TEST_CASE(a_port_that_cannot_be_had_is_refused_with_its_reason)
{
    static const struct {
        uint16_t    drv;        /* what S3 has on a slot, 0 none */
        uint16_t    range;
        const char *why;
    } k[] = {
        { LINK_DRIVER_PPM, LINK_OS_RANGE_OF(0u, 8u),
          "S3 CARRIES PPM, NO SERVO: FREE IT ON OUTPUTS OR TAKE ANOTHER "
          "PORT" },
        { LINK_DRIVER_SBUS, LINK_OS_RANGE_OF(0u, 8u),
          "S3 CARRIES S.BUS, NO SERVO: FREE IT ON OUTPUTS OR TAKE ANOTHER "
          "PORT" },
        { LINK_DRIVER_PWM, LINK_OS_RANGE_OF(0u, 2u),
          "S3 CARRIES PWM, NO SERVO: FREE IT ON OUTPUTS OR TAKE ANOTHER "
          "PORT" },
        { LINK_DRIVER_DSHOT, LINK_OS_RANGE_OF(0u, 1u),
          "S3 DRIVES A THROTTLE (DSHOT): FREE IT ON OUTPUTS OR TAKE ANOTHER "
          "PORT" },
        { LINK_DRIVER_DSHOT_BIDIR, LINK_OS_RANGE_OF(0u, 1u),
          "S3 DRIVES A THROTTLE (DSHOT): FREE IT ON OUTPUTS OR TAKE ANOTHER "
          "PORT" },
        /* On a programming port. */
        { 0u, 1u,
          "S3 DRIVES A THROTTLE (DSHOT): FREE IT ON OUTPUTS OR TAKE ANOTHER "
          "PORT" },
        { 0u, 2u, "S3: A BEC FEEDS THIS PORT" },
        { 0u, 3u, "NO PLACE FREE ON THE NODE: FREE A PIN ON OUTPUTS" },
        { 0u, 4u, "THE BATCH NEEDS A SERVO NODE(9x), THIS NODE IS ANOTHER BOARD. TAKE A PROG PORT" },
    };
    static const uint16_t dshot = LINK_PG_FN_DSHOT300;
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        np_up(3u, RCNODE_SSRC_BENCH);
        run_for(1000u);
        if (k[i].drv != 0u) {
            slot_is(0u, LINK_DRIVER_NONE, 3u, 0u);  /* a pin left behind */
            slot_is(1u, k[i].drv, 3u, k[i].range);
        } else if (k[i].range == 1u) {
            CHECK_EQ(nio_prog_put(LINK_PG_FUNC(0u), 1u, &dshot), 0);
            CHECK_EQ(nio_prog_pin(0u, 3u), 0);
        } else if (k[i].range == 2u) {
            v.pw.bec = 4u;
        } else if (k[i].range == 3u) {
            for (uint8_t p = 0u; p < LINK_PG_PORTS_MAX; ++p) {
                CHECK_EQ(nio_prog_put(LINK_PG_FUNC(p), 1u, &dshot), 0);
                CHECK_EQ(nio_prog_pin(p, p + 4u), 0);
            }
        }
        np_remember();
        run_for(4000u);
        in_force(3u);
        if (k[i].range == 4u) {
            run_see = see_board;
            run_for(100u);
            nio_rio.snap.id[LINK_ID_HARDWARE] = 3u;
        }
        if (!hl_lists(k[i].why)) {
            T_FAIL("%s: not on the list", k[i].why);
            (void)hl_refusals(true);
        }
        CHECK_EQ(hold(), SERVO_RUN_REFUSED);
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_NOT_STARTED);
        CHECK_EQ(r.code, SERVO_RUN_C_REFUSED);
        CHECK_STR_EQ(r.why, k[i].why);
        untouched();
        v.pw.bec = 0u;
        given_back();
    }
}

/* A step of the preparation the node does not take: its line and its code,
 * no run, everything off and the port as it was. */
TEST_CASE(a_preparation_that_fails_says_which_step)
{
    static const struct {
        const char      *why;
        servo_run_code_t code;
        uint8_t          src;
    } k[] = {
        { "THE NODE'S OUTPUTS DID NOT GO OFF. PULL THE NODE'S SUPPLY", SERVO_RUN_C_NODE_PREP,
          RCNODE_SSRC_BENCH },
        { "THE PANEL COULD NOT STORE WHAT S3 HAD: NOTHING CHANGED. TRY AGAIN",
          SERVO_RUN_C_NODE_PREP, RCNODE_SSRC_BENCH },
        { "S3 DID NOT CHANGE TO SOURCE BENCH. SET IT ON SERVO NODE, TAB CHANNELS", SERVO_RUN_C_NODE_PREP,
          RCNODE_SSRC_PASS },
        { "THE NODE DID NOT TAKE THE SETTING OF S3. TRY AGAIN OR TAKE ANOTHER PORT", SERVO_RUN_C_NODE_PREP,
          RCNODE_SSRC_BENCH },
        { "THE NODE DID NOT TAKE 5.00V. SET IT ON SERVO NODE, TAB POWER", SERVO_RUN_C_NODE_PREP,
          RCNODE_SSRC_BENCH },
        { "S3 DID NOT COME ON. SEE THE REASON ON SERVO NODE, TAB POWER", SERVO_RUN_C_NODE_RAIL, RCNODE_SSRC_BENCH },
        { NULL, SERVO_RUN_C_NODE_LOST, RCNODE_SSRC_BENCH },
        { NULL, SERVO_RUN_C_NODE_TRIP, RCNODE_SSRC_BENCH },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        np_up(3u, k[i].src);
        if (i == 1u) {                  /* a panel without its flash */
            servo_run_node_store(NULL, NULL, NULL, 0u);
        }
        run_for(1000u);
        in_force(3u);
        CHECK_EQ(hl_refusals(true), 0);
        np.rail = np.deaf_off = i == 0u;
        np.deaf_src = i == 2u;
        nio_refuse = i == 3u ? LINK_NACK_BAD_VALUE : 0u;
        np.deaf_mv = i == 4u;
        np.deaf_port = i == 5u;
        const uint32_t errors = servo_node_runs_errors();
        CHECK_EQ(hold(), SERVO_RUN_GO);
        if (i == 6u) {
            run_link(false);
            np.job_due = false;
        } else if (i == 7u) {
            ++np.trips;
            np.rail = false;
            np.ports = 0u;
        }
        for (int t = 0; t < 200 && srn_preparing(); ++t) {
            run_for(100u);
        }
        CHECK(!srn_preparing());
        nio_refuse = 0u;
        np.deaf_off = np.deaf_src = np.deaf_mv = np.deaf_port = false;
        np.rail = np.rail && i != 0u;
        to_done();
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.code, k[i].code);
        CHECK_EQ(r.verdict, SERVO_RUN_V_NOT_STARTED);
        if (k[i].why != NULL) {
            CHECK_STR_EQ(r.why, k[i].why);
        } else {
            CHECK(r.why[0] != '\0');
        }
        CHECK_EQ(r.off, i == 6u ? SERVO_RUN_OFF_LOST : SERVO_RUN_OFF_READ);
        CHECK(np_off());
        CHECK_EQ(np.ons, i == 5u ? 1u : 0u);
        CHECK_EQ(servo_node_runs_errors() - errors, i == 5u ? 1u : 0u);
        CHECK_EQ(np.hot, 0u);
        if (run.stopped) {
            run_stop(false);
        }
        if (i == 6u) {
            run_link(true);
        }
        np.accepted = true;
        for (int t = 0; t < 600 && np.flash_n != 0u; ++t) {
            run_for(100u);
        }
        CHECK_EQ(np.flash_n, 0u);
        CHECK(np_as_before(3u, k[i].src, 7400u));
        given_back();
    }
}

/** @brief A run on S3 cut by its link; what a person did is up to the
 *         caller. */
static void owed(void)
{
    in_force(3u);
    CHECK_EQ(hold(), SERVO_RUN_GO);
    for (int i = 0; i < 300 && !srn_ready(); ++i) {
        run_for(20u);
    }
    CHECK(srn_ready());
    run_link(false);
    np.job_due = false;
    run_for(3000u);
    given_back();
    CHECK(np_off());
    CHECK(servo_run_node_owed() != NULL);
}

/** @brief The node, linked again, accepted, and its port's way back over. */
static void linked(void)
{
    np.accepted = true;
    for (int i = 0; i < 900 && (np.flash_n != 0u || srn_working()); ++i) {
        run_for(100u);
    }
    CHECK_EQ(np.flash_n, 0u);
    CHECK(servo_run_node_owed() == NULL);
    CHECK(np_off());
}

/* What became of an owed port is said once, with its port and its set
 * points, and an OFF the person did not set beside it. */
TEST_CASE(what_became_of_an_owed_port_is_said_once)
{
    static const struct {
        uint16_t    mv;         /* the set point before the run */
        uint8_t     src;        /* the source before it */
        const char *say;
    } k[] = {
        { 7400u, RCNODE_SSRC_BENCH, "S3 IS BACK AS IT WAS. THE SET POINT "
          "STAYS 5.00V, IT WAS 7.40V" },
        { 4800u, RCNODE_SSRC_BENCH, "S3 IS BACK AS IT WAS, THE SET POINT "
          "LOWERED FROM 5.00V TO 4.80V" },
        { 5000u, RCNODE_SSRC_BENCH, "SERVO NODE: THE PORT IS BACK AS IT WAS "
          "BEFORE THE BATCH" },
        { 7400u, RCNODE_SSRC_OFF, "S3 IS BACK AS IT WAS. THE SET POINT "
          "STAYS 5.00V, IT WAS 7.40V. S3 SOURCE OFF" },
        { 5000u, RCNODE_SSRC_OFF, "SERVO NODE: THE PORT IS BACK AS IT WAS "
          "BEFORE THE BATCH. S3 SOURCE OFF" },
        { 7400u, RCNODE_SSRC_BENCH, "SERVO NODE: THE PORT WAS CHANGED "
          "SINCE, IT STAYS AS IT IS" },
        { 7400u, RCNODE_SSRC_BENCH, "SERVO NODE DID NOT TAKE THE PORT BACK: "
          "LOOK AT OUTPUTS" },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        np_up(3u, k[i].src);
        np.mv = k[i].mv;
        run_for(1000u);
        owed();
        run_link(true);
        run_for(100u);
        if (i == 5u) {
            CHECK_EQ(nio_prog_pin(0u, 7u), 0);
        }
        nio_refuse = i == 6u ? LINK_NACK_BAD_VALUE : 0u;
        if (k[i].src == RCNODE_SSRC_OFF) {
            /* A person freed the pin, and the node passed the receiver on. */
            CHECK_EQ(nio_prog_pin(0u, 0u), 0);
            run_for(100u);
            np.src[2] = RCNODE_SSRC_PASS;
        }
        const unsigned ons = np.ons;
        linked();
        nio_refuse = 0u;
        const char *say = servo_run_node_say();
        CHECK(say != NULL);
        CHECK_STR_EQ(say != NULL ? say : "", k[i].say);
        CHECK(servo_run_node_say() == NULL);
        CHECK_EQ(np.ons, ons);
        CHECK_EQ(np.mv, k[i].mv < 5000u ? k[i].mv : 5000u);
        if (i < 5u) {
            CHECK_EQ(np.src[2], k[i].src == RCNODE_SSRC_OFF
                                    ? RCNODE_SSRC_OFF : np.src[2]);
            CHECK(np_as_before(3u, k[i].src, k[i].mv));
        } else {
            CHECK_EQ(nio_owners(i == 5u ? 7u : 3u), 1u);
        }
        given_back();
    }
}

/* A note of another node names it, blocks a hold, and is not written to the
 * node that is linked; PLANE's way to it opens only for the node's own. */
TEST_CASE(a_port_owed_by_another_node_names_it)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    owed();
    CHECK(servo_run_node_here());
    CHECK_STR_EQ(servo_run_node_owed(), "S3 IS NOT BACK AS IT WAS YET: LINK "
                                        "THE NODE, SAFE, RAIL OFF");
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK_EQ(servo_run_node_need(SCREEN_PLANE), 3u);
    CHECK_EQ(servo_run_node_need(SCREEN_SERVO), 0u);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    CHECK(!servo_run_node_here());
    CHECK_EQ(servo_run_node_need(SCREEN_PLANE), 0u);
    static const char k_line[] = "S3 OF NODE A0:B1:C2:7F:3A:10 IS NOT BACK "
                                 "AS IT WAS. LINK THAT NODE";
    CHECK_STR_EQ(servo_run_node_owed(), k_line);
    const unsigned jobs = np.jobs, ons = np.ons;
    run_link(true);
    np.accepted = true;
    run_for(8000u);
    in_force(4u);
    CHECK(hl_lists(k_line));
    CHECK_EQ(hold(), SERVO_RUN_REFUSED);
    CHECK_EQ(np.jobs, jobs);
    CHECK_EQ(np.ons, ons);
    CHECK(np_off());
    CHECK(np.flash_n != 0u);
    given_back();
    /* Its own node again: the port goes back. */
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:10 P");
    linked();
    CHECK(np_as_before(3u, RCNODE_SSRC_BENCH, 7400u));
    CHECK_EQ(servo_run_node_need(SCREEN_PLANE), 0u);
}

/* The flash holds a note that does not read: no hold goes before a person
 * has seen it. */
TEST_CASE(a_note_that_does_not_read_blocks_until_it_is_seen)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    memset(np.flash, 0x5E, 40u);
    np.flash_n = 40u;
    np_restart();
    run_for(1000u);
    in_force(3u);
    static const char k_line[] = "What a port of a node had before a run is "
                                 "not known. Look at OUTPUTS.";
    CHECK(hl_lists(k_line));
    CHECK_EQ(hold(), SERVO_RUN_REFUSED);
    CHECK_EQ(np.ons + np.jobs, 0u);
    CHECK_EQ(np.flash_n, 40u);
    CHECK_EQ(servo_run_node_need(SCREEN_PLANE), 3u);    /* the target's */
    servo_run_node_leave();
    CHECK_EQ(np.flash_n, 0u);
    CHECK(!hl_lists(k_line));
    CHECK_EQ(hold(), SERVO_RUN_GO);
    CHECK(servo_run_stop());
    to_done();
    CHECK(np_off());
    CHECK(np_as_before(3u, RCNODE_SSRC_BENCH, 7400u));
    given_back();
}

int main(void)
{
    /* Before anything stored a note: the panel has none, and no flash. */
    CHECK(servo_run_node_owed() == NULL);
    CHECK(!servo_run_node_here());
    RUN(a_port_that_cannot_be_had_is_refused_with_its_reason);
    RUN(a_preparation_that_fails_says_which_step);
    RUN(what_became_of_an_owed_port_is_said_once);
    RUN(a_port_owed_by_another_node_names_it);
    RUN(a_note_that_does_not_read_blocks_until_it_is_seen);
    return test_summary("servo_run_node_words");
}
