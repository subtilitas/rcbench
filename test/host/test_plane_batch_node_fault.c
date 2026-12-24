/**
 * @file test_plane_batch_node_fault.c
 * @brief A batch on an RSN9 against what a person, the link, the node and
 *        the angle node do beside the plain way (plane_batch_node_rig.h).
 *
 * The failures this is about: a rail or a port that stays on or comes on
 * again without a hold; a port of the node that stays the batch's; a run on
 * another node than the plane's; a hold offered while the node's own ACCEPT
 * is missing; a port that drives a throttle taken for a servo.
 *
 * SPDX-License-Identifier: MIT
 */
#include "branch_rig.h"
#include "plane_batch_node_rig.h"

/** @brief What goes wrong. */
typedef enum { F_TAP, F_STOP, F_LINK, F_TRIP, F_ANGLE, F_LEAVE, F_BACK,
               F_LOST, F_COUNT } fault_t;
static const char *const k_fault[F_COUNT] = {
    "STOP RUN", "STOP", "link", "rail trip", "angle node", "leave", "back",
    "lost touch" };

static void strike(fault_t f)
{
    switch (f) {
    case F_TAP:   bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN); break;
    case F_STOP:  servo_screen_stop_pressed(true); run_stop(true); break;
    case F_LINK:  bn_link(false); break;
    case F_TRIP:  ++np.trips; np.rail = false; np.ports = 0u; break;
    case F_ANGLE: run.blind = true; break;
    case F_LEAVE: scr->leave(); break;
    case F_BACK:  CHECK(scr->back()); break;
    default:      scr->cancel(); break;
    }
}

static void heal(fault_t f)
{
    if (f == F_TAP) {
        scr->cancel();
    }
    if (run.stopped) {                  /* a STOP, or an error's */
        run_stop(false);
        np.accepted = true;             /* held on the node again */
    }
    if (f == F_LINK) {
        bn_link(true);
        np.accepted = true;
    }
    run.blind = false;
    (void)ui_router_withdraw_alert(ui_router_alert_number());
}

/** @brief Whether the run under way reads the angle. */
static bool measures(void)
{
    return pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO
           && pb.b.step == (uint8_t)PLANE_STEP_RUNNING;
}

/* A fault at any moment of the row and of a run, at any link time: off
 * within 2200ms, nothing on again without a hold, every port as it was, and
 * the batch goes on from there. */
TEST_CASE(any_fault_switches_off_and_gives_the_port_back)
{
    uint32_t rnd = 11u;
#define RND(n) (rnd = rnd * 1103515245u + 12345u, (rnd >> 16) % (n))
    for (int walk = 0; walk < 96; ++walk) {
        const fault_t f = (fault_t)(walk % (int)F_COUNT);
        const bool centering = RND(2u) == 0u;
        const plane_run_t kind = RND(2u) == 0u ? PLANE_RUN_LIMIT_RUN
                                               : PLANE_RUN_RUDDER_AUTO;
        const uint32_t lat = 30u + RND(111u);
        char when[96];
        bn_up(3u, lat, (uint8_t)RND(3u));
        bn_open();
        bn_start(kind, RND(2u) == 0u);
        if (!centering) {
            CHECK(bn_go());
            CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        }
        CHECK(bn_ready());
        bn_hold();
        const uint32_t in = RND(walk % 3 == 0 ? 60000u : 9000u);
        for (uint32_t t = 0u; t < in && pb_driven(); t += 60u) {
            bn_ms(60u);
            if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
                bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
            }
        }
        if (!pb_driven()) {
            bn_down();
            continue;                   /* it was over before */
        }
        (void)snprintf(when, sizeof(when), "walk %d: %s after %ums at %ums, "
                       "%s of run %d", walk, k_fault[f], (unsigned)in,
                       (unsigned)lat, centering ? "centering" : "running",
                       (int)kind);
        const bool goes_on = f == F_ANGLE && !measures();
        const plane_key_t struck = pb.b.key;
        const bool ending = pb.st.state == SERVO_RUN_ST_ENDING;
        strike(f);
        if (goes_on) {
            bn_ms(1500u);
            if (!pb_driven() && pb.b.ended == (uint8_t)PLANE_ENDED_ERROR) {
                T_FAIL("%s: a run that reads no angle ended", when);
            }
            CHECK(bn_run_out());
        }
        bn_ms(2200u);
        if (!goes_on && !np_off()) {
            T_FAIL("%s: on after 2200ms", when);
        }
        heal(f);
        for (int i = 0; i < 300 && pb_driven(); ++i) {
            bn_ms(100u);
        }
        bn_all_off(when);
        if (f == F_LEAVE) {
            CHECK_EQ(pb.b.step, PLANE_STEP_NONE);
            scr->enter();
        } else if (!goes_on && !ending && pb.b.centered[struck] && centering) {
            T_FAIL("%s: it counts as centered", when);
        }
        bn_down();
    }
#undef RND
}

/* The node's link gone for a moment between two ports: the row ends. */
TEST_CASE(a_short_loss_between_two_ports_ends_the_row)
{
    static const uint32_t k_ms[] = { 100u, 300u, 1000u };
    for (size_t t = 0u; t < 3u; ++t) {
        bn_up(4u, 60u, RCNODE_SSRC_BENCH);
        bn_open();
        bn_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bn_ready());
        bn_hold();
        for (int i = 0; i < 5000 && !pb.chain; ++i) {
            bn_ms(20u);
        }
        CHECK(pb.chain);
        const unsigned ons = np.ons;
        bn_link(false);
        bn_ms(k_ms[t]);
        bn_link(true);
        bn_ms(400u);
        np.accepted = true;
        bn_ms(6000u);
        if (np.ons != ons || pb.b.step != PLANE_STEP_CENTER) {
            T_FAIL("%ums: %u ONs, step %u", (unsigned)k_ms[t], np.ons - ons,
                   pb.b.step);
        }
        CHECK_EQ(pb.res.code, SERVO_RUN_C_NODE_LOST);
        bn_all_off("after a short loss");
        CHECK(bn_go());                 /* the rest on its own hold */
        if (pb.b.step != PLANE_STEP_READY) {
            T_FAIL("the rest: step %u, code %d %s, cut %d", pb.b.step,
                   (int)pb.res.code, pb.res.why, (int)servo_run_row_cut());
        }
        bn_down();
    }
}

/* A new link: the page has no hold until the node's ACCEPT is held. */
TEST_CASE(accept_comes_first_as_its_own_step)
{
    bn_up(2u, 60u, RCNODE_SSRC_PASS);
    np.accepted = false;
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bn_shows(PLANE_C_ACCEPT, 0));
    CHECK(!bn_shows(PLANE_C_HOLD, 0));
    CHECK(!pb_ready());
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 5);    /* it asks */
    bn_tap(PLANE_C_ACCEPT, 0);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);    /* and anew */
    bn_ms(1000u);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 5);
    np.accepted = true;
    bn_ms(200u);
    CHECK(!bn_shows(PLANE_C_ACCEPT, 0));
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(np.jobs > 0u, true);
    bn_all_off("after ACCEPT");
    bn_down();
}

/* The page names the second hold only while the node asks for it: by the
 * node's flags, TEST's ARM by its own two. */
TEST_CASE(the_hold_on_the_node_shows_while_it_asks)
{
    for (int test = 0; test < 2; ++test) {
        bn_up(1u, 60u, RCNODE_SSRC_BENCH);
        bn_open();
        bn_start(test != 0 ? PLANE_RUN_TEST : PLANE_RUN_LIMIT_RUN, false);
        CHECK(bn_go());                     /* CENTER */
        CHECK(bn_ready());
        CHECK(servo_run_node_card());
        v.f.flags |= RCNODE_SF_RUN_FREE;
        push();
        CHECK_EQ(servo_run_node_card(), test != 0);
        v.f.flags &= (uint16_t)~RCNODE_SF_RUN_FREE;
        v.f.flags |= RCNODE_SF_BONDED | RCNODE_SF_APP_MODE;
        push();
        CHECK_EQ(servo_run_node_card(), test == 0);
        bn_down();
    }
}

/* Another node is bound: START says so, and USE THIS NODE asks for every
 * port before anything is driven. */
TEST_CASE(another_node_is_never_driven_silently)
{
    bn_up(2u, 60u, RCNODE_SSRC_BENCH);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "RSN9 OTHER");
    bn_open();
    bn_tap(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
    bn_tap(PLANE_C_START, 0);
    bn_ms(500u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
    CHECK(strstr(ui_router_alert(), "RSN9 OTHER") != NULL);
    CHECK(strstr(ui_router_alert(), "RSN9 DISCUS") != NULL);
    bn_tap(PLANE_C_USE_NODE, 0);
    CHECK(!bn_shows(PLANE_C_USE_NODE, 0));
    bn_ms(500u);
    bn_tap(PLANE_C_START, 0);
    bn_ms(500u);
    CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
    CHECK_EQ(pb.b.due, 3u);
    CHECK_EQ(np.jobs + np.ons, 0u);
    /* And in the middle of a batch, the binding changed on SETUP. */
    bn_tap(PLANE_C_GO_ON, 0);
    CHECK(bn_ready());
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:12 P");
    bn_ms(200u);
    CHECK(!pb_ready());
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);    /* none of it asked */
    bn_hold();
    CHECK(!pb_driven());
    CHECK_EQ(np.ons, 0u);
    bn_down();
}

/* A port of another node waits to go back: no hold until a person links that
 * node or leaves the port as it is. */
TEST_CASE(a_port_of_another_node_waits_or_is_left)
{
    uint8_t note[SNP_NOTE_MAX];
    snp_note_t o;
    bn_up(1u, 60u, RCNODE_SSRC_BENCH);
    memset(&o, 0, sizeof(o));
    o.k = 4u;
    (void)snprintf(o.addr, sizeof(o.addr), "A0:B1:C2:7F:3A:22 P");
    np.flash_n = snp_note_put(&o, note);
    servo_run_node_store(np_keep, NULL, note, np.flash_n);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    bn_ms(2000u);
    CHECK(!pb_ready());
    CHECK(strstr(servo_run_node_owed(), "S4") != NULL);
    CHECK(!servo_run_node_here());
    CHECK_EQ(servo_run_node_need(SCREEN_PLANE), 1u);    /* its own alone */
    CHECK_EQ(np.jobs + np.ons, 0u);
    bn_tap(PLANE_C_LEAVE_PORT, 0);
    CHECK(servo_run_node_owed() == NULL);
    CHECK_EQ(np.flash_n, 0u);
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bn_down();
}

/* A node without the channel stream: nothing starts. */
TEST_CASE(an_older_firmware_is_refused_with_its_reason)
{
    bn_up(2u, 60u, RCNODE_SSRC_BENCH);
    bn_open();
    v.win_st = (uint8_t)SRV_WINS_NONE;
    bn_ms(100u);
    bn_tap(PLANE_C_START, 0);
    bn_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
    CHECK_STR_EQ(ui_router_alert(), TR(PB_NODE_OLD));
    CHECK_EQ(np.jobs + np.ons, 0u);
    v.win_st = (uint8_t)SRV_WINS_ON;
    bn_down();
}

/* A throttle on the servo's pin: named, never moved. */
TEST_CASE(a_throttle_on_the_port_is_named_and_stays)
{
    bn_up(1u, 60u, RCNODE_SSRC_BENCH);
    uint16_t *o = &nio.slots[3u * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT;
    o[LINK_OS_PIN] = nio_gpio(1u);
    np_remember();
    bn_ms(3000u);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    bn_ms(2000u);
    CHECK(!pb_ready());
    bool named = false;
    for (unsigned i = 0u; i < pb.rows; ++i) {
        named = named || (pb.row[i].bad && strstr(pb.row[i].why, "DSHOT"));
    }
    CHECK(named);
    bn_hold();
    CHECK_EQ(np.jobs + np.ons, 0u);
    bn_all_off("a throttle");
    bn_down();
}

/* A tenth servo is plugged in at a port the page names S1 to S9. */
TEST_CASE(more_servos_than_ports_go_on_by_a_plug)
{
    bn_up(10u, 40u, RCNODE_SSRC_BENCH);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    for (int i = 0; i < 9; ++i) {       /* those with a port left out */
        bn_tap(PLANE_C_DOT, (int)pb.b.at[i]);
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_PLUG);
    for (int i = 1; i <= 9; ++i) {
        CHECK(bn_shows(PLANE_C_PLUG, i));
    }
    bn_tap(PLANE_C_PLUG, 7);
    bn_tap(PLANE_C_GO_ON, 0);
    CHECK(bn_go());
    CHECK_EQ(node_k, 7u);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
    bn_all_off("the tenth");
    bn_down();
}

int main(void)
{
    RUN(accept_comes_first_as_its_own_step);
    RUN(the_hold_on_the_node_shows_while_it_asks);
    RUN(another_node_is_never_driven_silently);
    RUN(a_port_of_another_node_waits_or_is_left);
    RUN(an_older_firmware_is_refused_with_its_reason);
    RUN(a_throttle_on_the_port_is_named_and_stays);
    RUN(more_servos_than_ports_go_on_by_a_plug);
    RUN(a_short_loss_between_two_ports_ends_the_row);
    RUN(any_fault_switches_off_and_gives_the_port_back);
    return test_summary("plane_batch_node_fault");
}
