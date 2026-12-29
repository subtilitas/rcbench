/**
 * @file
 * @brief A batch on a servo node(9x) against what a person, the link, the node and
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
#include "link_pages_outputs.h"
#include "plane_batch_node_rig.h"
#include "../../shared/ui/servo_node/servo_node_prep_test.h"
#include "../../shared/ui/servo_run/servo_run_test.h"

/** @brief What goes wrong. */
typedef enum { F_TAP, F_STOP, F_LINK, F_TRIP, F_ANGLE, F_LEAVE, F_BACK,
               F_LOST, F_IOMCU, F_CARD, F_OFF, F_COUNT } fault_t;
static const char *const k_fault[F_COUNT] = {
    "STOP RUN", "STOP", "link", "rail trip", "angle node", "leave", "back",
    "lost touch", "IOmcu restart", "card pulled",
    "RAIL OFF on the node" };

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
    case F_IOMCU: np_iomcu_restart(); break;
    case F_CARD:  g_card.mounted = false; break;
    case F_OFF:   ++np.offs; np.rail = false; np.ports = 0u; break;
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
    if (f == F_CARD) {
        g_card.mounted = true;
        ++g_card.mount;
    }
    np.iomcu_gone = false;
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
    for (int walk = 0; walk < 120; ++walk) {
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
        const bool goes_on = f == F_CARD
                             || (f == F_ANGLE && !measures());
        const plane_key_t struck = pb.b.key;
        const bool ending = pb.st.state == SERVO_RUN_ST_ENDING;
        strike(f);
        if (goes_on) {
            bn_ms(1500u);
            if (!pb_driven() && f == F_ANGLE
                && pb.b.ended == (uint8_t)PLANE_ENDED_ERROR) {
                T_FAIL("%s: a run that reads no angle ended", when);
            }
            CHECK(bn_run_out());
        }
        bn_ms(2200u);
        if (!goes_on && !np_off()) {
            T_FAIL("%s: on after 2200ms: rail %d, ports %x, state %d, code %d",
                   when, np.rail, np.ports, (int)pb.st.state,
                   (int)pb.res.code);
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

/* RAIL OFF on the node between two ports: the row ends, the rest goes on its
 * own hold, and the OFF before that hold ends nothing of it. */
TEST_CASE(an_off_on_the_node_between_two_ports_ends_the_row)
{
    bn_up(4u, 60u, RCNODE_SSRC_BENCH);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bn_ready());
    bn_hold();
    for (int i = 0; i < 5000 && !pb.chain; ++i) {
        bn_ms(20u);
    }
    CHECK(pb.chain);
    ++np.offs;
    np.rail = false;
    np.ports = 0u;
    bn_ms(6000u);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
    CHECK_EQ(pb.res.code, SERVO_RUN_C_SUPPLY_OFF);
    bn_all_off("after an OFF on the node");
    ++np.offs;                          /* one more, with nothing under way */
    bn_ms(400u);
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bn_down();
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
    CHECK(!servo_run_node_take_again());
    bn_tap(PLANE_C_ACCEPT, 0);
    CHECK(servo_run_node_take_again());                 /* and anew, once */
    CHECK(!servo_run_node_take_again());
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 5);
    np.accepted = true;
    bn.halted = true;                   /* held, but on a node after a STOP */
    bn_ms(200u);
    CHECK(bn_shows(PLANE_C_ACCEPT, 0));
    CHECK(!pb_ready());
    bn.halted = false;
    bn_ms(200u);
    CHECK(!bn_shows(PLANE_C_ACCEPT, 0));
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK_EQ(np.jobs > 0u, true);
    bn_all_off("after ACCEPT");
    bn_down();
}

/* A node that accepts a paired panel by itself: the page shows no question of
 * it, and nothing is driven before the ports can be read. */
TEST_CASE(a_node_that_asks_nobody_shows_no_accept)
{
    bn_up(2u, 60u, RCNODE_SSRC_PASS);
    np.accepted = false;
    v.f.flags |= RCNODE_SF_RUN_FREE;
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(!bn_shows(PLANE_C_ACCEPT, 0));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 5);    /* it asks itself */
    np.accepted = true;
    bn_ms(500u);
    CHECK(bn_ready());
    CHECK(bn_go());
    CHECK_EQ(ble_cards(), 0u);
    v.f.flags &= (uint16_t)~RCNODE_SF_RUN_FREE;
    bn_down();
}

/* The page names the second hold only while the node asks for it: by the
 * node's flag for the hold here, and from an older node for TEST by its own
 * two. */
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
        CHECK(!servo_run_node_card());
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
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-3A11");
    bn_open();
    bn_tap(PLANE_C_RUN, (int)PLANE_RUN_LIMIT_RUN);
    bn_tap(PLANE_C_START, 0);
    bn_ms(500u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
    CHECK(strstr(ui_router_alert(), "rcbench-srv-3A11") != NULL);
    CHECK(strstr(ui_router_alert(), "rcbench-srv-3A10") != NULL);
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

/** @brief Whether a red row of READY says what is owed. */
static bool owed_row(void)
{
    const char *owed = servo_run_node_owed();
    bool said = false;
    for (unsigned i = 0u; owed != NULL && i < pb.rows; ++i) {
        said = said || (pb.row[i].bad && strcmp(pb.row[i].why, owed) == 0);
    }
    return said;
}

/* A plane that has no batch yet goes to the bound node: its file alone is
 * written, and no error is said. */
TEST_CASE(use_this_node_without_a_batch_saves_the_plane)
{
    bn_up(2u, 60u, RCNODE_SSRC_BENCH);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-3A11");
    bn_open();
    ui_router_set_alert(NULL);
    bn_tap(PLANE_C_USE_NODE, 0);
    bn_ms(500u);
    CHECK_EQ(pb.failed, PLANE_ST_OK);
    CHECK(!plane_ctl_dirty());
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(), "Discus SAVED") == 0);
    bool kept = false;
    for (int i = 0; i < PCARD_FILES; ++i) {
        kept = kept || (g_card.f[i].used && g_card.f[i].len > 0
                        && strstr(g_card.f[i].path, "plane.csv") != NULL
                        && strstr(g_card.f[i].data, "7F:3A:11") != NULL);
    }
    CHECK(kept);
    bn_down();
}

/* USE THIS NODE while the batch's file is read: the answer would forget that
 * the ports are to be looked at. */
TEST_CASE(use_this_node_waits_for_the_batchs_file)
{
    bn_up(2u, 60u, RCNODE_SSRC_BENCH);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-3A11");
    bn_ms(500u);
    pb_open_runs();
    CHECK_EQ(pb.file, PB_FILE_READING);
    pb_node_use();
    CHECK_STR_EQ(ui_router_alert(), TR(PL_READING));
    CHECK(pb_node_offers());            /* the plane is as it was */
    bn_ms(500u);
    CHECK_EQ(pb.file, PB_FILE_READY);
    bn_tap(PLANE_C_USE_NODE, 0);
    CHECK(!pb_node_offers());
    bn_ms(500u);
    bn_tap(PLANE_C_CONTINUE, 0);
    bn_ms(300u);
    CHECK_EQ(pb.b.step, PLANE_STEP_WIRE);
    CHECK_EQ(pb.b.due, 3u);
    bn_down();
}

/* This node's own port waits to go back, its card not held: ASK AGAIN is a
 * request of its own, the need stands; and one that cannot go back is left by
 * a person. */
TEST_CASE(a_port_of_this_node_asks_again_or_is_left)
{
    uint8_t note[SNP_NOTE_MAX];
    snp_note_t o;
    bn_up(1u, 60u, RCNODE_SSRC_BENCH);
    memset(&o, 0, sizeof(o));
    o.k = 4u;
    (void)snprintf(o.addr, sizeof(o.addr), "%s", BN_ADDR);
    np.flash_n = snp_note_put(&o, note);
    servo_run_node_store(np_keep, NULL, note, np.flash_n);
    np.accepted = false;
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    bn_ms(1000u);
    CHECK(servo_run_node_here());
    CHECK(bn_shows(PLANE_C_ACCEPT, 0));
    bn_tap(PLANE_C_ACCEPT, 0);
    CHECK(servo_run_node_take_again());
    CHECK(servo_run_node_need(SCREEN_PLANE) != 0u);
    np.rail = true;                     /* a person's: nothing goes back */
    np.accepted = true;
    bn_ms(1000u);
    CHECK(servo_run_node_owed() != NULL);
    CHECK(!pb_ready());
    CHECK(owed_row());
    bn_tap(PLANE_C_LEAVE_PORT, 0);
    CHECK(servo_run_node_owed() == NULL);
    CHECK_EQ(np.flash_n, 0u);
    np.rail = false;
    CHECK(bn_go());
    bn_down();
}

/* The panel tries a port of this node every 5s and the node refuses: the page
 * reads the same in every frame, with nothing in LEAVE's place, until it is
 * given up. */
TEST_CASE(an_owed_port_reads_the_same_in_every_frame)
{
    uint8_t note[SNP_NOTE_MAX];
    snp_note_t o;
    bn_up(2u, 60u, RCNODE_SSRC_BENCH);
    memset(&o, 0, sizeof(o));
    o.k = 4u;
    o.src = RCNODE_SSRC_OFF;
    (void)snprintf(o.addr, sizeof(o.addr), "%s", BN_ADDR);
    np.flash_n = snp_note_put(&o, note);
    np.deaf_src = true;
    np.accepted = false;
    servo_run_node_store(np_keep, NULL, note, np.flash_n);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    np.accepted = true;
    bn_ms(200u);
    unsigned seen = 0u;
    for (; seen < 3000u && servo_run_node_owed() != NULL; ++seen) {
        if (!bn_shows(PLANE_C_LEAVE_PORT, 0) || bn_shows(PLANE_C_ONLY, 0)
            || pb_ready() || !owed_row()) {
            T_FAIL("frame %u: LEAVE %d, ONLY %d, ready %d, said %d", seen,
                   bn_shows(PLANE_C_LEAVE_PORT, 0),
                   bn_shows(PLANE_C_ONLY, 0), pb_ready(), owed_row());
            break;
        }
        bn_ms(20u);
    }
    CHECK(seen > 500u);                 /* 3 tries, 5s apart */
    CHECK(servo_run_node_owed() == NULL);
    bn_ms(100u);
    CHECK(bn_shows(PLANE_C_ONLY, 0));
    bn_down();
}

/* The screen is left in a run and opened again: the port still goes back, the
 * hold is grey and says so, and nothing that starts a servo is offered. */
TEST_CASE(the_hold_is_grey_while_the_port_goes_back)
{
    bn_up(2u, 140u, RCNODE_SSRC_BENCH);
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bn_ready());
    CHECK(bn_shows(PLANE_C_ONLY, 0));
    bn_hold();
    CHECK(servo_run_node_returns() != NULL);
    scr->leave();
    scr->enter();
    for (int k = 0; k < 12; ++k) {      /* fingers faster than the link */
        if (k == 0) {
            pb_open_runs();
        } else if (k == 4) {
            pb_start();
        }
        pcard_frame();
        scr->tick(0.001f);
    }
    CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
    unsigned said = 0u;
    for (int i = 0; i < 2000 && servo_run_node_returns() != NULL; ++i) {
        bool row = false;
        for (unsigned r = 0u; r < pb.rows; ++r) {
            row = row || (pb.row[r].bad
                          && strcmp(pb.row[r].why, servo_run_node_returns()) == 0);
        }
        CHECK(!pb_ready());
        CHECK(!bn_shows(PLANE_C_ONLY, 0));
        CHECK(!bn_shows(PLANE_C_LEAVE_PORT, 0));
        CHECK(row);
        bn_ms(20u);
        ++said;
    }
    CHECK(said > 0u);
    CHECK(bn_ready());
    bn_down();
}

/* A servo nobody knows the maker of, and a port that waits: LEAVE stands
 * instead of the makers, whose tap would name one. */
TEST_CASE(leave_that_port_stands_instead_of_the_makers)
{
    uint8_t note[SNP_NOTE_MAX];
    snp_note_t o;
    bn_up(1u, 60u, RCNODE_SSRC_BENCH);
    bn_open();
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_L1,
                             "ACME-00001", NULL), PLANE_OK);
    bn_start(PLANE_RUN_LIMIT_RUN, true);
    CHECK(bn_go());                             /* CENTER */
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bn_ms(8000u);
    CHECK(bn_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    memset(&o, 0, sizeof(o));
    o.k = 4u;
    (void)snprintf(o.addr, sizeof(o.addr), "A0:B1:C2:7F:3A:22 P");
    np.flash_n = snp_note_put(&o, note);
    servo_run_node_store(np_keep, NULL, note, np.flash_n);
    bn_ms(200u);
    const uint8_t maker = pb_row_now()->maker;
    for (int m = 1; m <= 4; ++m) {
        CHECK(!bn_shows(PLANE_C_MAKER, m));
    }
    CHECK(owed_row());
    bn_tap(PLANE_C_LEAVE_PORT, 0);
    CHECK_EQ(pb_row_now()->maker, maker);
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    CHECK(servo_run_node_owed() == NULL);
    CHECK(bn_shows(PLANE_C_MAKER, PLANE_MAKER_KST));
    CHECK(!pb_ready());
    bn_down();
}

/* A note that does not read: said in a row of its own beside whatever else the
 * node asks for, and no run before a person has seen it. */
TEST_CASE(a_note_that_does_not_read_is_seen_first)
{
    bn_up(1u, 60u, RCNODE_SSRC_BENCH);
    static const uint8_t k_torn[5] = { 0x5Eu, 1u, 4u, 0u, 0u };
    memcpy(np.flash, k_torn, sizeof(k_torn));
    np_restart();
    np.flash_n = sizeof(k_torn);
    servo_run_node_store(np_keep, NULL, k_torn, sizeof(k_torn));
    bn_open();
    bn_start(PLANE_RUN_LIMIT_RUN, false);
    bn_ms(2000u);
    CHECK(servo_run_node_card());       /* today's node asks for its card */
    CHECK_STR_EQ(servo_run_node_owed(), TR(PB_NODE_NOTE));
    CHECK(owed_row());
    CHECK(!pb_ready());
    bn_hold();
    CHECK(!pb_driven());
    CHECK_EQ(np.flash_n, sizeof(k_torn));
    bn_tap(PLANE_C_LEAVE_PORT, 0);
    CHECK(servo_run_node_owed() == NULL);
    CHECK_EQ(np.flash_n, 0u);
    CHECK(bn_go());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bn_down();
}

/** @brief Drive the step to its end. @param b Receives each voltage of the
 *         rail while a port was on, as SUPPLY writes a single one. */
static void bn_fed(char *b, size_t n)
{
    unsigned last = 0u;
    size_t at = 0u;
    b[0] = '\0';
    for (int i = 0; i < 90000 && pb_driven(); ++i) {
        bn_ms(20u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
        if (np.rail && np.ports != 0u && np.mv != last) {
            last = np.mv;
            at += (size_t)snprintf(b + at, n - at, "%s%.2fV", at > 0u ? " " : "",
                                   (double)last / 1000.0);
            CHECK(at < n);
        }
    }
    CHECK(!pb_driven());
}

/** @brief READY's row by its label.  @return NULL without one. */
static const pb_check_t *row_of(const char *label)
{
    for (unsigned i = 0u; i < pb.rows; ++i) {
        if (strcmp(pb.row[i].label, label) == 0) {
            return &pb.row[i];
        }
    }
    return NULL;
}

/* Before each hold the page names the voltages the rail then has while a
 * port is on: 5.00V in RAIL ON, a TEST's steps in SUPPLY. */
TEST_CASE(ready_names_the_voltage_of_the_run)
{
    static const struct {
        plane_run_t run;
        uint8_t     own;
        const char *supply, *fed;
    } k_v[] = {
        { PLANE_RUN_LIMIT_RUN, 84u, NULL, "5.00V" },
        { PLANE_RUN_RUDDER_AUTO, 0u, NULL, "5.00V" },
        { PLANE_RUN_TEST, 84u, "8.4V", "8.40V" },
        { PLANE_RUN_TEST, 48u, "4.8V", "4.80V" },
        { PLANE_RUN_TEST, 0u, "4.8/6.0/5.0-3.0V",
          "4.80V 6.00V 5.00V 4.80V 4.60V 4.40V 4.20V 4.00V 3.80V 3.60V "
          "3.40V 3.20V 3.00V" },
    };
    for (size_t i = 0u; i < sizeof(k_v) / sizeof(k_v[0]); ++i) {
        char fed[120];
        bn_up(1u, 60u, RCNODE_SSRC_BENCH);
        for (unsigned k = 0u; k < 10u; ++k) {   /* free over its range */
            bn.port[k].sv.cfg.limit_lo_us = 1150u;
            bn.port[k].sv.cfg.limit_hi_us = 1850u;
        }
        run.sv = bn.port[1].sv;
        bn_open();
        plane_ctl_edit()->pos[PLANE_K_AILERON_L1].supply_dv = k_v[i].own;
        bn_start(k_v[i].run, k_v[i].run == PLANE_RUN_RUDDER_AUTO);
        CHECK(bn_ready());
        CHECK(row_of(TR(PB_L_SUPPLY)) == NULL);
        CHECK(strstr(row_of(TR(PB_L_GOES_ON))->value, "5.00V, ") != NULL);
        bn_hold();
        bn_fed(fed, sizeof(fed));
        CHECK(strcmp(fed, "5.00V") == 0);
        CHECK_EQ(pb.b.step, PLANE_STEP_READY);
        CHECK(bn_ready());
        const pb_check_t *r = row_of(TR(PB_L_SUPPLY));
        CHECK_EQ(r != NULL, k_v[i].supply != NULL);
        char says[32] = "";
        if (r != NULL) {
            (void)snprintf(says, sizeof(says), "%s", r->value);
        }
        CHECK_EQ(strstr(row_of(TR(PB_L_GOES_ON))->value, "5.00V, ") != NULL,
                 r == NULL);
        bn_hold();
        bn_fed(fed, sizeof(fed));
        if (strcmp(says, r != NULL ? k_v[i].supply : "") != 0
            || strcmp(fed, k_v[i].fed) != 0) {
            T_FAIL("case %d: row %s, rail %s", (int)i, says, fed);
        }
        bn_down();
    }
}

/* The run gets the voltages its hold was given for: a step switched on while
 * the node is set up is not in it. */
TEST_CASE(a_step_switched_on_after_the_hold_is_not_run)
{
    char fed[120];
    bn_up(1u, 60u, RCNODE_SSRC_BENCH);
    for (unsigned k = 0u; k < 10u; ++k) {
        bn.port[k].sv.cfg.limit_lo_us = 1150u;
        bn.port[k].sv.cfg.limit_hi_us = 1850u;
    }
    run.sv = bn.port[1].sv;
    settings_set(SET_SERVO_STEP_60, 0.0f);
    bn_open();
    bn_start(PLANE_RUN_TEST, false);
    CHECK(bn_go());
    CHECK(bn_ready());
    CHECK_STR_EQ(row_of(TR(PB_L_SUPPLY))->value, "4.8/5.0-3.0V");
    bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    for (int ms = 0; ms < 3000 && !pb_driven(); ms += 20) {
        bn_ms(20u);
    }
    /* The hold went, the test itself has not started. */
    CHECK(pb_driven() && !snt_running(srvn_screen_test_run()));
    settings_set(SET_SERVO_STEP_60, 1.0f);
    bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
    bn_fed(fed, sizeof(fed));
    CHECK_STR_EQ(fed, "4.80V 5.00V 4.80V 4.60V 4.40V 4.20V 4.00V 3.80V 3.60V "
                      "3.40V 3.20V 3.00V");
    bn_down();
}

/* On a node too a servo set to a lower voltage keeps a test back, a skipped
 * one as well: its port shares the rail. */
TEST_CASE(a_lower_voltage_on_a_node_keeps_the_test_back)
{
    bn_up(2u, 60u, RCNODE_SSRC_BENCH);
    bn_open();
    plane_ctl_edit()->pos[PLANE_K_AILERON_R1].supply_dv = 48u;
    bn_start(PLANE_RUN_TEST, false);
    bn_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    CHECK(bn_go());
    CHECK_EQ(pb.b.key, PLANE_K_AILERON_L1);
    bn_ms(8000u);
    const pb_check_t *r = row_of(TR(PB_L_SUPPLY));
    CHECK(r != NULL && r->bad && strstr(r->why, "S2") != NULL);
    CHECK(!pb_ready());
    plane_ctl_edit()->pos[PLANE_K_AILERON_R1].supply_dv = 60u;
    CHECK(bn_ready());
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
    CHECK(owed_row());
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
    RUN(a_node_that_asks_nobody_shows_no_accept);
    RUN(the_hold_on_the_node_shows_while_it_asks);
    RUN(another_node_is_never_driven_silently);
    RUN(use_this_node_without_a_batch_saves_the_plane);
    RUN(use_this_node_waits_for_the_batchs_file);
    RUN(a_port_of_this_node_asks_again_or_is_left);
    RUN(an_owed_port_reads_the_same_in_every_frame);
    RUN(the_hold_is_grey_while_the_port_goes_back);
    RUN(leave_that_port_stands_instead_of_the_makers);
    RUN(a_note_that_does_not_read_is_seen_first);
    RUN(ready_names_the_voltage_of_the_run);
    RUN(a_step_switched_on_after_the_hold_is_not_run);
    RUN(a_lower_voltage_on_a_node_keeps_the_test_back);
    RUN(a_port_of_another_node_waits_or_is_left);
    RUN(an_older_firmware_is_refused_with_its_reason);
    RUN(a_throttle_on_the_port_is_named_and_stays);
    RUN(more_servos_than_ports_go_on_by_a_plug);
    RUN(a_short_loss_between_two_ports_ends_the_row);
    RUN(an_off_on_the_node_between_two_ports_ends_the_row);
    RUN(any_fault_switches_off_and_gives_the_port_back);
    return test_summary("plane_batch_node_fault");
}
