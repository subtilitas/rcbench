/**
 * @file
 * @brief The bench under a start on a servo node port, from the 2s hold to
 *        the end of CENTER's row: the panel's link to its IOmcu, a fault on
 *        the band, the node and its IOmcu, each lost for 100ms or for good
 *        (servo_run_prep_rig.h).
 *
 * The failures this is about: a rail or a port that comes on after its link,
 * its node or the bench has failed, on no hold of its own; one that stays on;
 * a next port that still starts after it; an end under another reason; a run
 * refused for what stood before its hold.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "kst_cut_record.h"
#include "servo_run_prep_rig.h"

#define SHARES 4u
#include "suite_share.h"

#include "../../shared/ui/servo_run/servo_run_int.h"

/** @brief @p kind on S@p k, set up by its start, in force. */
static void in_force(servo_run_kind_t kind, unsigned k)
{
    servo_run_cfg_t c = cfg_of(kind == SERVO_RUN_RAUTO ? kind
                                                       : SERVO_RUN_LIMIT, k);
    c.kind = kind;
    c.node_prep = true;
    if (kind == SERVO_RUN_CENTER) {
        memset(&c.angle, 0, sizeof(c.angle));
    }
    node_k = k;                         /* the rig's servo is there */
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(400u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(servo_run_zero());
    }
}

/** @brief The caller's 2s, the finger off: the start goes. */
static void held(void)
{
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    for (int i = 0; i < 60 && hl_got < 0; ++i) {
        run_for(50u);
    }
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
}

/* A write cut on S3: CENTER does not start there, and does on S4 and with a
 * record of the bench's PROG PORT 1, whose number S3's port has on the
 * node. */
TEST_CASE(a_write_cut_on_its_port_keeps_center_from_starting)
{
    static const struct { uint8_t node; unsigned k; bool no; } k[] = {
        { 3u, 3u, true }, { 3u, 4u, false }, { 0u, 3u, false },
        /* Version 2 names S3 by its GPIO alone. */
        { KST_PROG_NODE_OPEN, 3u, true }, { KST_PROG_NODE_OPEN, 4u, false },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        np_up(k[i].k, RCNODE_SSRC_BENCH);
        run_for(1000u);
        cut_record(0u, k[i].node,
                   k[i].node == 0u ? 13u : port_ref_node_gpio(4u, 3u),
                   KST_F_NEUTRAL);
        in_force(SERVO_RUN_CENTER, k[i].k);
        run_for(1000u);
        if (hl_lists(cut_why(k[i].k == 3u ? "NODE S3" : "NODE S4")) != k[i].no) {
            T_FAIL("record %u: node %u gpio %u", i, kst_panel_model()->journal_node,
                   kst_panel_model()->journal_pin);
        }
        CHECK_EQ(hl_refusals(false) == 0, !k[i].no);
        given_back();
    }
}

/* A write cut on S3 of one node says nothing of S3 of another: not refused
 * there, and still refused on its own.  A record without the address counts
 * for every node, and so does each while no node is chosen. */
TEST_CASE(a_write_cut_on_another_node_does_not_keep_this_ones_port)
{
    static const char k_a[] = "A0:B1:C2:7F:3A:10 P";
    static const char k_b[] = "A0:B1:C2:7F:3A:11 P";
    static const struct { const char *rec, *at; bool no; } k[] = {
        { k_a, k_b, false }, { k_a, k_a, true }, { "", k_b, true },
        { k_a, "", true },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        np_up(3u, RCNODE_SSRC_BENCH);
        settings_set_text(SET_TEXT_SNODE_ADDR, k[i].at);
        run_for(1000u);
        cut_addr = k[i].rec;
        cut_record(0u, 3u, port_ref_node_gpio(4u, 3u), KST_F_NEUTRAL);
        cut_addr = "";
        in_force(SERVO_RUN_CENTER, 3u);
        run_for(1000u);
        if (hl_lists(cut_why("NODE S3")) != k[i].no) {
            T_FAIL("record %u: of %s at %s", i, k[i].rec, k[i].at);
        }
        given_back();
        settings_set_text(SET_TEXT_SNODE_ADDR, "");
    }
}

/** @brief S3 centered on the hold, S4 in force and its start under way. */
static void second_starts(void)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    in_force(SERVO_RUN_CENTER, 3u);
    held();
    for (int i = 0; i < 2000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        run_for(100u);
    }
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.verdict, SERVO_RUN_V_FOUND);
    servo_run_release();
    for (int i = 0; i < 100 && servo_run_own(); ++i) {
        run_for(50u);
    }
    in_force(SERVO_RUN_CENTER, 4u);
    servo_run_start_t s = SERVO_RUN_BUSY;
    for (int i = 0; i < 200 && s == SERVO_RUN_BUSY; ++i) {
        run_for(100u);
        if (hl_refusals(false) == 0) {
            s = servo_run_center_next();
        }
    }
    CHECK_EQ(s, SERVO_RUN_GO);
}

/** @brief What fails. */
typedef enum { C_LINK, C_FAULT, C_NODE, C_IOMCU, C_LINK_DIP, C_FAULT_DIP,
               C_NSTOP, C_NLOST, C_NERR, C_NSTOP_OFF,
               C_COUNT } cut_t;
static const char *const k_cut[C_COUNT] = { "the panel's link", "a fault",
                                            "the node's link",
                                            "the node's IOmcu",
                                            "the link under a frame",
                                            "a fault under a frame",
                                            "STOP on the node", "PANEL LOST",
                                            "a stall stop on the node",
                                            "STOP and RAIL OFF there" };
static const servo_run_code_t k_code[C_COUNT] = {
    SERVO_RUN_C_LINK, SERVO_RUN_C_FAULT, SERVO_RUN_C_NODE_LOST,
    SERVO_RUN_C_NODE_LOST, SERVO_RUN_C_LINK, SERVO_RUN_C_FAULT,
    SERVO_RUN_C_NODE_STOP, SERVO_RUN_C_NODE_ERROR, SERVO_RUN_C_NODE_ERROR,
    SERVO_RUN_C_NODE_STOP };
/** @brief And its words on the card. */
static const char *const k_word[C_COUNT] = { "link lost", "FAULT of the IOmcu",
                                             "Servo node lost",
                                             "Servo node lost",
                                             "link lost",
                                             "FAULT of the IOmcu",
                                             "STOP pressed at the servo node",
                                             "Error at the servo node",
                                             "Error at the servo node",
                                             "STOP pressed at the servo node" };
/** @brief The counts the control task hands over. */
static uint32_t g_links, g_faults;

/** @brief The faults on the band. */
static void faults(uint16_t f)
{
    ui_bench_status_t st = *ui_router_status();
    st.faults = f;
    ui_router_set_status(&st);
}

/** @brief The failure begins. */
static void strike(cut_t c)
{
    switch (c) {
    case C_LINK:  servo_screen_set_link(false); break;
    case C_FAULT: faults(1u); break;
    case C_NODE:  run_link(false); np.job_due = false; break;
    case C_LINK_DIP:  servo_screen_set_lost(++g_links, g_faults); break;
    case C_FAULT_DIP: servo_screen_set_lost(g_links, ++g_faults); break;
    case C_IOMCU: np_iomcu_restart(); break;
    default:                    /* SAFE and every output off, by itself */
        np.rail = false;
        np.ports = 0u;
        nio_arm(false);
        ++v.node_errs;
        np.offs += c == C_NSTOP_OFF ? 1u : 0u;  /* in one frame with it */
        v.f.panel = c == C_NSTOP || c == C_NSTOP_OFF
                        ? RCNODE_SRV_STOPPED
                    : c == C_NLOST ? RCNODE_SRV_LOST : RCNODE_SRV_LINKED;
        break;
    }
}

/** @brief It is over. */
static void heal(cut_t c)
{
    servo_screen_set_link(true);
    faults(0u);
    np.iomcu_gone = false;
    v.f.panel = RCNODE_SRV_LINKED;
    if (c == C_NODE) {
        run_link(true);
        np.accepted = true;
    }
}

/** @brief The configuration away and the port back, 60s at most. */
static void let_go(void)
{
    if (run.stopped) {
        run_stop(false);
    }
    np.accepted = true;
    servo_run_release();
    for (int i = 0; i < 600 && (np.flash_n != 0u || servo_run_own()); ++i) {
        run_for(100u);
    }
    CHECK_EQ(np.flash_n, 0u);
    CHECK(np_off());
}

/** @brief S5 asked for on the hold of before: no start, nothing on. */
static void no_next(void)
{
    const unsigned ons = np.ons;
    in_force(SERVO_RUN_CENTER, 5u);
    CHECK_EQ(servo_run_center_next(), SERVO_RUN_NO_HOLD);
    run_for(1000u);
    CHECK_EQ(np.ons, ons);
    CHECK(np_off());
}

/** @brief @p c at a moment of a start on S@p k, for 100ms or for good:
 *         nothing comes on after it, all is off within 2200ms, the reason is
 *         its own, S@p k is as it was and no other port starts without a
 *         hold. */
static void cut(cut_t c, bool brief, unsigned k, const char *when)
{
    const unsigned ons = np.ons;
    const char *len = brief ? "100ms" : "long";
    strike(c);
    run_for(100u);
    if (brief) {
        heal(c);
    }
    run_for(100u);
    const unsigned sent = np.ons;       /* one was on its way */
    run_for(2000u);
    if (np.ons != sent || sent - ons > 1u || !np_off()) {
        T_FAIL("%s, %s, %s: %u ONs after it, rail %d, ports %x", k_cut[c],
               len, when, np.ons - ons, np.rail, np.ports);
    }
    servo_run_result_t r;
    const bool got = servo_run_result(&r);
    /* The steps can find the node's own pages gone first, and name it. */
    const bool named = (r.code == k_code[c]
                        && strstr(r.why, k_word[c]) != NULL)
                       || (c == C_NODE
                           && strstr(r.why, "THE NODE'S OUTPUTS") != NULL);
    if (!got || !named || r.verdict != SERVO_RUN_V_NOT_STARTED) {
        T_FAIL("%s, %s, %s: verdict %d, code %d, \"%s\"", k_cut[c], len, when,
               (int)r.verdict, (int)r.code, r.why);
    }
    CHECK(!svs_row_on_node());
    heal(c);
    let_go();
    CHECK(np_as_before(k, RCNODE_SSRC_BENCH, 7400u));
    no_next();
}

/** @brief Each failure, short and long, at the moments of the start under way
 *         up to its pulse: every 200ms of the set-up, every frame of the
 *         steps.  The failures are dealt out to the shares; the start itself
 *         runs in each. */
static void cuts(unsigned k)
{
    unsigned set = 0u, steps = 0u, n = 0u;
    for (int at = 0; at < 400 && (srn_preparing() || svs_seq_busy()); ++at) {
        const bool seq = svs_seq_busy();
        char when[48];
        (void)snprintf(when, sizeof(when), "%dms in, %s", at * 50,
                       seq ? "in the steps" : "in the set-up");
        set += seq ? 0u : 1u;
        steps += seq ? 1u : 0u;
        for (int i = 0; i < 2 * (int)C_COUNT && (seq || at % 4 == 0); ++i) {
            /* Under a frame there is no long one. */
            if ((i / 2 < (int)C_LINK_DIP || i % 2 == 0) && share_mine(n++)
                && branch()) {
                cut((cut_t)(i / 2), i % 2 == 0, k, when);
                branch_end();
            }
        }
        run_for(50u);
    }
    CHECK(set > 0u);
    CHECK(steps > 0u);
}

TEST_CASE(what_fails_while_the_next_port_starts_ends_it_and_the_row)
{
    second_starts();
    cuts(4u);
    let_go();
}

TEST_CASE(what_fails_after_the_hold_ends_the_first_start)
{
    static const servo_run_kind_t k_kind[] = {
        SERVO_RUN_CENTER, SERVO_RUN_LIMIT, SERVO_RUN_RAUTO };
    for (int i = 0; i < 3; ++i) {
        np_up(3u, RCNODE_SSRC_BENCH);
        run_for(1000u);
        in_force(k_kind[i], 3u);
        held();
        cuts(3u);
        let_go();
    }
}

/* A fault for 100ms while CENTER itself runs: the servo is let go, and no
 * next port starts. */
TEST_CASE(a_fault_in_center_ends_the_row)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    in_force(SERVO_RUN_CENTER, 3u);
    held();
    for (int i = 0; i < 600 && hl_state() != SERVO_RUN_ST_RUNNING; ++i) {
        run_for(20u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_RUNNING);
    faults(1u);
    run_for(100u);
    faults(0u);
    run_for(2100u);
    CHECK(np_off());
    servo_run_result_t r;
    CHECK(servo_run_result(&r));
    CHECK_EQ(r.code, SERVO_RUN_C_FAULT);
    CHECK_EQ(servo_run_row_cut(), SERVO_RUN_C_FAULT);
    let_go();
    no_next();
}

/* A panel without its IOmcu, or with a fault that stands: a node's run goes
 * as before.  Another fault, or the same one again, ends its start. */
TEST_CASE(what_stood_before_the_hold_is_no_failure_of_the_start)
{
    for (int i = 0; i < 4; ++i) {
        np_up(3u, RCNODE_SSRC_BENCH);
        run_for(1000u);
        if (i == 0) {
            servo_screen_set_link(false);
        } else {
            faults(1u);
        }
        in_force(SERVO_RUN_LIMIT, 3u);
        held();
        run_for(200u);
        CHECK(srn_preparing());
        if (i == 2) {
            faults(3u);
        } else if (i == 3) {
            faults(0u);
            run_for(100u);
            faults(1u);
        }
        for (int t = 0; t < 300 && hl_state() == SERVO_RUN_ST_STEPS; ++t) {
            run_for(50u);
        }
        CHECK_EQ(hl_state() == SERVO_RUN_ST_RUNNING, i < 2);
        run_for(2200u);
        if (i >= 2) {
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.code, SERVO_RUN_C_FAULT);
            CHECK(np_off());
        }
        servo_screen_set_link(true);
        faults(0u);
        let_go();
    }
}

/* LIMIT RUN and RUDDER AUTO of SERVO itself on S3, whose rail a person
 * switched on: the hold's steps end, the rail and S3 go off with them. */
TEST_CASE(what_fails_in_servos_own_start_switches_the_node_off)
{
    static const servo_fn_t k_fn[] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int f = 0; f < 2; ++f) {
        run_see = NULL;
        run_req = NULL;
        run_job = NULL;
        run_fresh(3u);
        CHECK_EQ(run_bind_port(3u), OUTPUTS_OK);
        run_up(k_fn[f]);
        hl_fresh();
        hl_press(false);
        for (int i = 0; i < 60 && hl_got < 0; ++i) {
            run_for(50u);
            if (ui_hold_tick(&hl_hold, 0.05f)) {
                hl_got = (int)servo_run_start(&hl_hold);
            }
        }
        hl_lift();
        CHECK_EQ(hl_got, SERVO_RUN_GO);
        CHECK(svs_seq_busy());
        for (int at = 0; at < 100 && svs_seq_busy(); ++at) {
            for (int c = (int)C_LINK; c <= (int)C_FAULT; ++c) {
                if (!branch()) {
                    continue;
                }
                strike((cut_t)c);
                run_for(100u);
                servo_screen_set_link(true);
                faults(0u);
                run_for(2100u);
                if (svs_seq_busy() || servo_screen_limit_running()
                    || servo_screen_rauto_running()
                    || (v.f.flags & RCNODE_SF_RAIL) != 0u || v.f.port_on != 0u
                    || outputs_driving(&nio.bank)) {
                    T_FAIL("%s, %d frames in: rail %d, ports %x", k_cut[c], at,
                           (v.f.flags & RCNODE_SF_RAIL) != 0u, v.f.port_on);
                }
                const char *why = svs_seq_failure();
                CHECK(why != NULL && strstr(why, k_word[c]) != NULL);
                branch_end();
            }
            run_for(50u);
        }
    }
}

/* STOPPED, PANEL LOST and errors that the node read before the hold are none
 * of the start's; the same once more under it is. */
TEST_CASE(what_the_node_read_before_the_hold_ends_no_start)
{
    for (int i = 0; i < 4; ++i) {
        np_up(3u, RCNODE_SSRC_BENCH);
        run_for(1000u);
        const uint8_t was = i % 2 == 0 ? RCNODE_SRV_STOPPED : RCNODE_SRV_LOST;
        v.f.panel = was;
        v.node_errs = 5u;
        in_force(SERVO_RUN_LIMIT, 3u);
        held();
        run_for(200u);
        CHECK(srn_preparing());
        if (i >= 2) {
            v.f.panel = RCNODE_SRV_LINKED;
            run_for(100u);
            v.f.panel = was;
        }
        for (int t = 0; t < 300 && hl_state() == SERVO_RUN_ST_STEPS; ++t) {
            run_for(50u);
        }
        CHECK_EQ(hl_state() == SERVO_RUN_ST_RUNNING, i < 2);
        if (i >= 2) {
            run_for(2200u);
            servo_run_result_t r;
            CHECK(servo_run_result(&r));
            CHECK_EQ(r.code, i == 2 ? SERVO_RUN_C_NODE_STOP
                                    : SERVO_RUN_C_NODE_ERROR);
            CHECK(np_off());
        }
        v.f.panel = RCNODE_SRV_LINKED;
        let_go();
    }
}

/* The frame that shows the loss: SERVO's service alone, as the panel calls it
 * before the screens, ends the start, and no ON is asked in it or after. */
TEST_CASE(the_service_ends_the_start_before_it_asks_an_on)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    in_force(SERVO_RUN_CENTER, 3u);
    held();
    unsigned cut_at = 0u;
    for (int at = 0; at < 400 && srn_preparing(); ++at) {
        if (branch()) {
            const unsigned ons = np.ons;
            strike(C_LINK);
            svs_run_service();
            servo_run_result_t r;
            if (!servo_run_result(&r) || r.code != SERVO_RUN_C_LINK) {
                T_FAIL("%dms in: code %d after the service", at * 10,
                       (int)r.code);
            }
            heal(C_LINK);
            run_for(2000u);
            CHECK(np.ons - ons <= 1u);  /* one was on its way */
            CHECK(np_off());
            branch_end();
        }
        ++cut_at;
        run_for(10u);
    }
    CHECK(cut_at > 0u);
    let_go();
}

/* The cut closes the row in its own frame: what asks for the next port, or
 * keeps the node's rail on for it, finds no row before the next service. */
TEST_CASE(the_cut_closes_the_row_in_its_own_frame)
{
    second_starts();
    CHECK(svs_row_on_node());
    for (int i = 0; i < 2; ++i) {
        if (branch()) {
            strike(i == 0 ? C_LINK : C_FAULT);
            svs_run_watch();
            CHECK(!svs_row_on_node());
            CHECK_EQ(servo_run_row_cut(), i == 0 ? SERVO_RUN_C_LINK
                                                 : SERVO_RUN_C_FAULT);
            CHECK_EQ(servo_run_center_next(), SERVO_RUN_NO_HOLD);
            heal(C_LINK);
            CHECK(!svs_row_on_node());
            branch_end();
        }
    }
    let_go();
}

/* Between two ports nothing runs: a loss of the link or a fault over before
 * the next frame still closes the row, and the next port needs a hold. */
TEST_CASE(a_loss_under_a_frame_between_two_ports_closes_the_row)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    in_force(SERVO_RUN_CENTER, 3u);
    held();
    for (int i = 0; i < 2000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        run_for(100u);
    }
    CHECK_EQ(servo_run_row_cut(), SERVO_RUN_C_NONE);
    for (int i = 0; i < 4; ++i) {
        if (i == 2) {
            run_for(3000u);     /* its result read, the row waits */
        }
        if (branch()) {
            strike(i % 2 == 0 ? C_LINK_DIP : C_FAULT_DIP);
            run_for(i < 2 ? 3000u : 100u);
            CHECK(!svs_row_on_node());
            CHECK_EQ(servo_run_row_cut(), i % 2 == 0 ? SERVO_RUN_C_LINK
                                                     : SERVO_RUN_C_FAULT);
            let_go();
            no_next();
            branch_end();
        }
    }
    let_go();
}

/* STOP on the node, PANEL LOST or an error there for 100ms between two ports:
 * the row is closed, by what it was, without the panel's own STOP. */
TEST_CASE(a_halt_on_the_node_between_two_ports_closes_the_row)
{
    np_up(3u, RCNODE_SSRC_BENCH);
    run_for(1000u);
    in_force(SERVO_RUN_CENTER, 3u);
    held();
    for (int i = 0; i < 2000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        run_for(100u);
    }
    CHECK_EQ(servo_run_row_cut(), SERVO_RUN_C_NONE);
    CHECK(svs_row_on_node());
    for (int k = 0; k < 2; ++k) {
        for (cut_t c = C_NSTOP; c < C_COUNT; ++c) {
            if (branch()) {
                strike(c);
                run_for(100u);
                heal(c);
                CHECK(!svs_row_on_node());
                CHECK_EQ(servo_run_row_cut(), k_code[c]);
                let_go();
                no_next();
                branch_end();
            }
        }
        run_for(3000u);         /* its result read, the row waits */
    }
    let_go();
}

int main(int argc, char **argv)
{
    share_init(argc, argv);
    RUN_IN(0u, a_write_cut_on_its_port_keeps_center_from_starting);
    RUN_IN(0u, a_write_cut_on_another_node_does_not_keep_this_ones_port);
    RUN_IN(1u, a_halt_on_the_node_between_two_ports_closes_the_row);
    RUN_IN(2u, what_the_node_read_before_the_hold_ends_no_start);
    RUN(what_fails_while_the_next_port_starts_ends_it_and_the_row);
    RUN(what_fails_after_the_hold_ends_the_first_start);
    RUN_IN(2u, a_fault_in_center_ends_the_row);
    RUN_IN(3u, what_stood_before_the_hold_is_no_failure_of_the_start);
    RUN_IN(1u, what_fails_in_servos_own_start_switches_the_node_off);
    RUN_IN(2u, the_service_ends_the_start_before_it_asks_an_on);
    RUN_IN(3u, the_cut_closes_the_row_in_its_own_frame);
    RUN_IN(3u, a_loss_under_a_frame_between_two_ports_closes_the_row);
    return test_summary("servo_run_node_row");
}
