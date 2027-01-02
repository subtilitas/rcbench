/**
 * @file
 * @brief The rbmod carrier's version on the panel: the BOARD page's exchange
 *        (board_rev_link.h), the kept port numbers (ui_board_rev_step()) and
 *        the choice V1 | V2 on LAYOUT (carrier_rev.h).
 *
 * Cases:
 * - a_touch_before_the_row_is_drawn_is_not_its_own
 * - v1_and_v2_differ_in_j1_and_in_the_rows_alone
 * - the_view_says_what_the_iomcu_read_back
 * - an_ask_ends_with_its_reason
 * - an_older_iomcu_is_v2_and_takes_no_ask
 * - a_version_nobody_knows_is_no_version
 * - a_link_lost_after_the_ack_leaves_the_ask_open
 * - the_page_judges_what_is_written_to_it
 * - only_a_watch_of_a_port_moves
 * - the_kept_numbers_stay_on_their_gpio_once
 * - a_file_or_an_old_store_moves_to_the_carriers_version
 * - a_file_loaded_beside_a_held_target_moves_nothing_twice
 * - a_lent_target_waits_for_the_run_to_end
 * - without_a_version_read_the_kept_one_stands
 * - a_tap_asks_and_the_segment_waits_for_the_read_back
 * - a_locked_choice_says_why_on_a_tap
 * - a_second_finger_neither_ends_nor_makes_a_choice
 * - a_refused_tap_does_not_hide_the_next_notice
 * - a_version_not_read_is_told_and_drawn_dim
 * - numbers_that_follow_without_a_tap_say_so_once
 *
 * SPDX-License-Identifier: MIT
 */
#include "outputs_screen_rig.h"

#include "board_rev.h"
#include "board_rev_link.h"
#include "carrier_rev.h"
#include "guard_canvas.h"
#include "layout_screen.h"
#include "link_msg.h"
#include "link_pages_board.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"
#include "link_version.h"
#include "port_name.h"
#include "prog_choice.h"
#include "rbmod_order.h"
#include "settings.h"
#include "settings_file.h"
#include "settings_sensors.h"
#include "splash_screen.h"
#include "ui_board.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "../../shared/ui/supply/prog_choice_test.h"
#include "../../shared/ui/update/carrier_rev_test.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)
#define V1    OUTBIND_RBMOD_V1
#define V2    OUTBIND_RBMOD_V2

static board_rev_link_t g_l;

/* The state and the version shown. */
static void shows(board_rev_state_t st, uint8_t rev)
{
    const board_rev_view_t v = board_rev_link_view(&g_l);
    CHECK_EQ(v.state, st);
    CHECK_EQ(v.rev, rev);
}

/* An IOmcu of this build came up and read back @p rev. */
static void linked(uint8_t rev)
{
    bool w = true;
    uint16_t v;
    board_rev_link_came_up(&g_l, RBMOD, LINK_MINOR_BOARD_REV, false);
    shows(BOARD_REV_NONE, 0u);
    CHECK(board_rev_link_next(&g_l, &w, &v));
    CHECK(!w);
    CHECK(board_rev_link_read(&g_l, true, rev));
    CHECK(!board_rev_link_next(&g_l, &w, &v));
    shows(BOARD_REV_READY, rev);
}

/* The owed write is of @p rev. */
static void write_owed(uint8_t rev)
{
    bool w = false;
    uint16_t v = 0u;
    CHECK(board_rev_link_next(&g_l, &w, &v));
    CHECK(w);
    CHECK_EQ(v, rev);
}

TEST_CASE(v1_and_v2_differ_in_j1_and_in_the_rows_alone)
{
    static const uint8_t k_v1[4] = { 15u, 0u, 13u, 14u };
    static const uint8_t k_v2[4] = { 0u, 13u, 14u, 15u };
    CHECK_EQ(outbind_rbmod_rev(), V2);
    outbind_rbmod_rev_set(3u);
    outbind_rbmod_rev_set(0u);
    CHECK_EQ(outbind_rbmod_rev(), V2);
    const outbind_roles_t *b = outbind_roles(RBMOD);
    outbind_rbmod_rev_set(V1);
    const outbind_roles_t *a = outbind_roles(RBMOD);
    CHECK(a == outbind_rbmod_roles_of(V1) && b == outbind_rbmod_roles_of(V2));
    CHECK_EQ(memcmp(a->prog, k_v1, 4u), 0);
    CHECK_EQ(memcmp(b->prog, k_v2, 4u), 0);
    CHECK(a->gnd_top && !b->gnd_top);
    CHECK_EQ(a->conn_count, 2u);
    /* From the left: the other way round than the link counts. */
    static const uint8_t k_left1[4] = { 14u, 13u, 0u, 15u };
    static const uint8_t k_left2[4] = { 15u, 14u, 13u, 0u };
    CHECK_EQ(memcmp(a->conns[0].gpio, k_left1, 4u), 0);
    CHECK_EQ(memcmp(b->conns[0].gpio, k_left2, 4u), 0);
    CHECK_EQ(memcmp(&a->conns[1], &b->conns[1], sizeof(a->conns[1])), 0);
    /* Everything else as on V2. */
    CHECK_EQ(memcmp(a->out, b->out, sizeof(a->out)), 0);
    CHECK_EQ(memcmp(&a->ina, &b->ina, sizeof(a->ina)), 0);
    CHECK(a->sda == b->sda && a->scl == b->scl && a->tap == b->tap
          && a->pd_tx == b->pd_tx && a->pd_rx == b->pd_rx
          && a->prog_5v_en == b->prog_5v_en && a->heartbeat == b->heartbeat
          && a->others == b->others && a->other_count == b->other_count);
    /* Other boards know no version. */
    CHECK(outbind_roles(OUTBIND_BOARD_RSN) != NULL);
    CHECK(outbind_roles(OUTBIND_BOARD_PICO_HEADER) == NULL);
    for (unsigned p = 0; p < 4u; ++p) {
        const unsigned q = rbmod_order_port(p, V2, V1);
        CHECK_EQ(a->prog[q], b->prog[p]);
        CHECK_EQ(rbmod_order_port(q, V1, V2), p);
        CHECK_EQ(rbmod_order_port(p, V1, V1), p);
    }
    CHECK_EQ(rbmod_order_port(4u, V2, V1), 4u);
    CHECK_EQ(rbmod_order_rev(NULL), V2);
    outbind_rbmod_rev_set(V2);
}

TEST_CASE(the_view_says_what_the_iomcu_read_back)
{
    bool w;
    uint16_t v;
    board_rev_link_init(&g_l);
    shows(BOARD_REV_NONE, 0u);
    CHECK(!board_rev_link_ask(&g_l, V1));
    CHECK(!board_rev_link_next(&g_l, &w, &v));
    linked(V2);
    CHECK(!board_rev_link_ask(&g_l, V2));      /* in force */
    CHECK(!board_rev_link_ask(&g_l, 3u));
    CHECK(board_rev_link_ask(&g_l, V1));
    shows(BOARD_REV_WAITING, V2);
    CHECK(!board_rev_link_ask(&g_l, V1));      /* one at a time */
    write_owed(V1);
    /* The ACK alone changes nothing. */
    board_rev_link_written(&g_l, true, 0u);
    shows(BOARD_REV_WAITING, V2);
    CHECK(board_rev_link_next(&g_l, &w, &v));
    CHECK(!w);
    CHECK(!board_rev_link_read(&g_l, false, 0u));   /* no answer: owed on */
    CHECK(board_rev_link_next(&g_l, &w, &v));
    CHECK(!w);
    CHECK(board_rev_link_read(&g_l, true, V1));
    shows(BOARD_REV_READY, V1);
    /* The link lost: not known. */
    board_rev_link_lost(&g_l);
    shows(BOARD_REV_NONE, 0u);
    CHECK_EQ(board_rev_link_view(NULL).state, BOARD_REV_NONE);
}

TEST_CASE(an_ask_ends_with_its_reason)
{
    bool w;
    uint16_t v;
    linked(V2);
    CHECK(board_rev_link_ask(&g_l, V1));
    write_owed(V1);
    board_rev_link_written(&g_l, true, LINK_NACK_BUSY);
    shows(BOARD_REV_BUSY, V2);
    CHECK(!board_rev_link_next(&g_l, &w, &v));
    /* Again, refused for another reason. */
    CHECK(board_rev_link_ask(&g_l, V1));
    write_owed(V1);
    board_rev_link_written(&g_l, true, LINK_NACK_BAD_VALUE);
    shows(BOARD_REV_REFUSED, V2);
    /* Taken, and V2 read back all the same. */
    CHECK(board_rev_link_ask(&g_l, V1));
    write_owed(V1);
    board_rev_link_written(&g_l, true, 0u);
    CHECK(!board_rev_link_read(&g_l, true, V2));
    shows(BOARD_REV_REFUSED, V2);
    /* No answer: the read says whether it arrived. */
    CHECK(board_rev_link_ask(&g_l, V1));
    write_owed(V1);
    board_rev_link_written(&g_l, false, 0u);
    shows(BOARD_REV_SILENT, V2);
    CHECK(!board_rev_link_read(&g_l, true, V2));
    shows(BOARD_REV_SILENT, V2);
    CHECK(board_rev_link_ask(&g_l, V1));
    write_owed(V1);
    board_rev_link_written(&g_l, false, 0u);
    CHECK(board_rev_link_read(&g_l, true, V1));
    shows(BOARD_REV_READY, V1);
    /* An ask on its way when the link goes is not the next IOmcu's.  The
     * poll that loses the link says so, and it stands until a read shows it
     * in force or a person asks again. */
    CHECK(board_rev_link_ask(&g_l, V2));
    board_rev_link_lost(&g_l);
    shows(BOARD_REV_SILENT, 0u);
    CHECK(!board_rev_link_ask(&g_l, V2));      /* no version is read */
    board_rev_link_came_up(&g_l, RBMOD, LINK_MINOR_BOARD_REV, false);
    shows(BOARD_REV_SILENT, 0u);
    CHECK(board_rev_link_next(&g_l, &w, &v));
    CHECK(!w);
    CHECK(board_rev_link_read(&g_l, true, V1));
    shows(BOARD_REV_SILENT, V1);
    CHECK(!board_rev_link_next(&g_l, &w, &v));
    CHECK(board_rev_link_ask(&g_l, V2));
    write_owed(V2);
    board_rev_link_written(&g_l, false, 0u);
    board_rev_link_lost(&g_l);
    shows(BOARD_REV_SILENT, 0u);
    board_rev_link_came_up(&g_l, RBMOD, LINK_MINOR_BOARD_REV, false);
    CHECK(board_rev_link_read(&g_l, true, V2));
    shows(BOARD_REV_READY, V2);                /* it had arrived */
    board_rev_link_lost(&g_l);
    linked(V1);
    /* Nor one stored after the new link came up. */
    atomic_store(&g_l.ask, V2);
    CHECK(!board_rev_link_next(&g_l, &w, &v));
}

TEST_CASE(an_older_iomcu_is_v2_and_takes_no_ask)
{
    bool w;
    uint16_t v;
    board_rev_link_came_up(&g_l, RBMOD, LINK_MINOR_BOARD_REV - 1u, false);
    shows(BOARD_REV_OLD, V2);
    CHECK(!board_rev_link_next(&g_l, &w, &v));
    CHECK(!board_rev_link_ask(&g_l, V1));
    board_rev_link_came_up(&g_l, RBMOD, LINK_MINOR_RBMOD_PORTS - 1u, false);
    shows(BOARD_REV_OLD, 0u);
    /* The logic analyser image, and another board: no page is asked for. */
    board_rev_link_came_up(&g_l, RBMOD, LINK_PROTOCOL_MINOR, true);
    shows(BOARD_REV_NONE, 0u);
    CHECK(!board_rev_link_next(&g_l, &w, &v));
    board_rev_link_came_up(&g_l, OUTBIND_BOARD_PICO_HEADER,
                           LINK_PROTOCOL_MINOR, false);
    shows(BOARD_REV_NONE, 0u);
    CHECK(!board_rev_link_next(&g_l, &w, &v));
}

/* What a later IOmcu or a damaged register may answer: the panel keeps what
 * it had and reads again. */
TEST_CASE(a_version_nobody_knows_is_no_version)
{
    static const uint16_t k_none[4] = { 0u, 3u, 0x0102u, 0xFFFFu };
    bool w;
    uint16_t v;
    for (unsigned i = 0; i < 4u; ++i) {
        board_rev_link_init(&g_l);
        board_rev_link_came_up(&g_l, RBMOD, LINK_PROTOCOL_MINOR, false);
        CHECK(board_rev_link_next(&g_l, &w, &v));
        CHECK(!board_rev_link_read(&g_l, true, k_none[i]));
        shows(BOARD_REV_NONE, 0u);
        CHECK(!board_rev_link_ask(&g_l, V1));
        w = true;
        CHECK(board_rev_link_next(&g_l, &w, &v));
        CHECK(!w);
        CHECK(board_rev_link_read(&g_l, true, V2));
        /* The same behind a write: the ask stays open. */
        CHECK(board_rev_link_ask(&g_l, V1));
        write_owed(V1);
        board_rev_link_written(&g_l, true, 0u);
        CHECK(!board_rev_link_read(&g_l, true, k_none[i]));
        shows(BOARD_REV_WAITING, V2);
        CHECK(board_rev_link_read(&g_l, true, V1));
        shows(BOARD_REV_READY, V1);
    }
}

/* Written and acknowledged, and the link goes before the read: whether the
 * IOmcu kept it is known at the next link alone. */
TEST_CASE(a_link_lost_after_the_ack_leaves_the_ask_open)
{
    for (uint8_t in_force = V1; in_force <= V2; ++in_force) {
        board_rev_link_init(&g_l);
        linked(V2);
        CHECK(board_rev_link_ask(&g_l, V1));
        write_owed(V1);
        board_rev_link_written(&g_l, true, 0u);
        board_rev_link_lost(&g_l);
        shows(BOARD_REV_SILENT, 0u);
        board_rev_link_came_up(&g_l, RBMOD, LINK_PROTOCOL_MINOR, false);
        CHECK(board_rev_link_read(&g_l, true, in_force));
        shows(in_force == V1 ? BOARD_REV_READY : BOARD_REV_SILENT, in_force);
    }
}

TEST_CASE(the_page_judges_what_is_written_to_it)
{
    static const struct { uint8_t off, n; uint16_t v; bool busy; uint8_t nack; }
    k[] = {
        { 0u, 1u, V1, false, 0u },
        { 0u, 1u, V2, true, 0u },                   /* in force: no change */
        { 0u, 1u, V1, true, LINK_NACK_BUSY },
        { 0u, 1u, 0u, true, LINK_NACK_BAD_VALUE },  /* never taken later   */
        { 0u, 1u, 0x0101u, false, LINK_NACK_BAD_VALUE },
        { 0u, 2u, V1, false, LINK_NACK_BAD_RANGE },
        { 255u, 1u, V1, false, LINK_NACK_BAD_RANGE },
        { 1u, 0u, V1, false, 0u },
    };
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const uint16_t in[2] = { k[i].v, k[i].v };
        CHECK_EQ(board_rev_judge(k[i].off, k[i].n, in, V2, k[i].busy),
                 k[i].nack);
    }
    CHECK_EQ(board_rev_judge(0u, 1u, NULL, V2, false), LINK_NACK_BAD_RANGE);
}

TEST_CASE(only_a_watch_of_a_port_moves)
{
    static const uint16_t k[6][2] = {
        { LINK_SM_WATCH_NONE, LINK_SM_WATCH_NONE },
        { LINK_SM_WATCH_OUT(7u), LINK_SM_WATCH_OUT(7u) },
        { LINK_SM_WATCH_SUPPLY, LINK_SM_WATCH_SUPPLY },
        { LINK_SM_WATCH_PROG_5V, LINK_SM_WATCH_PROG_5V },
        { LINK_SM_WATCH_PORT(0u), LINK_SM_WATCH_PORT(1u) },
        { LINK_SM_WATCH_PORT(3u), LINK_SM_WATCH_PORT(0u) },
    };
    uint16_t map[LINK_SM_KEPT];
    memset(map, 0, sizeof(map));
    for (unsigned c = 0; c < 4u; ++c) {
        map[LINK_SM_WATCH(c)] = k[c][0];
    }
    CHECK(!board_rev_watches(map, V2, V1));         /* none is a port's */
    for (unsigned c = 4u; c < 6u; ++c) {
        map[LINK_SM_WATCH(c)] = k[c][0];
    }
    CHECK(board_rev_watches(map, V2, V1));
    for (unsigned c = 0; c < 6u; ++c) {
        CHECK_EQ(map[LINK_SM_WATCH(c)], k[c][1]);
    }
}

/* ------------------------------------------------------ the kept numbers */

static unsigned g_moved;
static void moved(setting_id_t id)
{
    (void)id;
    ++g_moved;
}

static bool g_hold;
static bool hold_target(setting_id_t id)
{
    return g_hold && id == SET_SERVO_TARGET;
}

/* A panel of 4.48 or later on the carrier: SERVO TESTER at PORT @p target,
 * 0x41's CH1 at PORT 4 and CH2 at OUT 2, the receiver on PORT 1. */
static void panel(int target)
{
    fresh();
    settings_set_store(NULL);
    g_hold = false;
    settings_set_hold(hold_target);
    settings_init();
    settings_set(SET_RBMOD_PORTS, 2.0f);
    settings_set(SET_SERVO_TARGET, (float)target);
    settings_set(SET_INA_W(3), (float)(SENS_W_PORT_1 + 3));
    settings_set(SET_INA_W(4), (float)(SENS_W_OUT_1 + 1));
    settings_set(SET_RX_PORT, 0.0f);
    settings_set(SET_BTEL_PORT, 0.0f);
    outbind_rbmod_rev_set(V2);
    ui_board_set(RBMOD);
    prog_choice_reset();
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    g_moved = 0u;
}

static void numbers(int target, int watched, int rx, uint8_t rev)
{
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), target);
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1 + watched - 1);
    CHECK_EQ(settings_get_int(SET_INA_W(4)), SENS_W_OUT_1 + 1);
    CHECK_EQ(settings_get_int(SET_RX_PORT), rx - 1);
    CHECK_EQ(settings_get_int(SET_RBMOD_REV), rev);
    CHECK_EQ(outbind_rbmod_rev(), rev);
}

static void panel_done(void)
{
    settings_set_hold(NULL);
    settings_set_store(NULL);
    settings_init();
    outbind_rbmod_rev_set(V2);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog_choice_reset();
}

TEST_CASE(the_kept_numbers_stay_on_their_gpio_once)
{
    static const int k_on_v1[5] = { 0, 2, 3, 4, 1 };
    for (int t = 1; t <= 4; ++t) {
        panel(t);
        CHECK(!ui_board_rev_step(V2, moved));
        CHECK_EQ(g_moved, 0u);
        CHECK(ui_board_rev_step(V1, moved));
        numbers(k_on_v1[t], 1, 2, V1);
        CHECK_EQ(settings_get_int(SET_BTEL_PORT), 1);
        CHECK_EQ(g_moved, 4u);
        CHECK(!ui_board_rev_step(V1, moved));      /* once */
        CHECK_EQ(g_moved, 4u);
        CHECK(ui_board_rev_step(V2, moved));
        numbers(t, 4, 1, V2);
        CHECK_EQ(settings_get_int(SET_BTEL_PORT), 0);
    }
    /* A watch of the supply is no port's. */
    panel(1);
    settings_set(SET_INA_W(5), (float)SENS_W_SUPPLY);
    CHECK(ui_board_rev_step(V1, moved));
    CHECK_EQ(settings_get_int(SET_INA_W(5)), SENS_W_SUPPLY);
    numbers(2, 1, 2, V1);
    /* The servo outputs and a servo node's port have no J1 number. */
    static const int k_other[2] = { 0, 5 };
    for (unsigned k = 0; k < 2u; ++k) {
        panel(k_other[k]);
        CHECK(ui_board_rev_step(V1, NULL));
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), k_other[k]);
    }
    /* A session holds the target: nothing moves until it ends. */
    panel(1);
    g_hold = true;
    CHECK(!ui_board_rev_step(V1, moved));
    numbers(1, 4, 1, V2);
    g_hold = false;
    CHECK(ui_board_rev_step(V1, moved));
    numbers(2, 1, 2, V1);
    /* A reset of every setting leaves the version, which is the board's. */
    settings_reset_all();
    CHECK_EQ(settings_get_int(SET_RBMOD_REV), V1);
    panel_done();
}

TEST_CASE(a_file_or_an_old_store_moves_to_the_carriers_version)
{
    /* A backup of a V2 panel loaded on a V1: no key, so V2's numbers. */
    panel(1);
    CHECK(ui_board_rev_step(V1, NULL));
    settings_set(SET_SERVO_TARGET, 3.0f);
    settings_set(SET_INA_W(3), (float)(SENS_W_PORT_1 + 3));
    settings_set(SET_RX_PORT, 0.0f);
    settings_set(SET_RBMOD_REV, (float)V2);
    CHECK(ui_board_rev_step(V1, NULL));
    numbers(4, 1, 2, V1);
    /* A store of the order before 4.48, GPIO 13, 14, 15, 0: PORT 3 is GPIO
     * 15, V1's position 1.  The receiver's port is younger than that order
     * and keeps its default. */
    panel(3);
    settings_set(SET_RBMOD_PORTS, 0.0f);
    CHECK(ui_board_rev_step(V1, NULL));
    numbers(1, 2, 1, V1);
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 1);
    CHECK(!ui_board_rev_step(V1, NULL));
    panel_done();
}

/* A file of a V2 panel with every number a port has. */
static const char k_v2_file[] =
    "rcbench settings, format 1\n"
    "Panel: 0.27.0\n"
    "Written: not known\n"
    "srv_target = PORT 3\n"
    "rx_port = %d\n"
    "rbmod_ports = 2\n"
    "%s"
    "end\n";

TEST_CASE(a_file_loaded_beside_a_held_target_moves_nothing_twice)
{
    static sf_load_t l;
    char text[256];
    /* By a session's hold, and by a run the target is lent to. */
    for (int lent = 0; lent < 2; ++lent) {
        panel(1);
        CHECK(ui_board_rev_step(V1, NULL));
        numbers(2, 1, 2, V1);
        if (lent != 0) {
            CHECK(settings_lend(SET_SERVO_TARGET, 4.0f));
        } else {
            g_hold = true;
        }
        const int n = snprintf(text, sizeof(text), k_v2_file, 3, "");
        CHECK_EQ(sf_parse(text, (size_t)n, &l, NULL), SF_OK);
        (void)sf_apply(&l);
        CHECK_EQ(settings_get_int(SET_RBMOD_REV), V1);
        /* Its other numbers are V2's too, and are left with the target. */
        CHECK_EQ(settings_get_int(SET_RX_PORT), 1);
        CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1);
        CHECK(!ui_board_rev_step(V1, moved));
        g_hold = false;
        settings_lend_end();
        CHECK(!ui_board_rev_step(V1, moved));
        numbers(2, 1, 2, V1);
        /* A file of the same version: all but the target. */
        g_hold = true;
        const int m = snprintf(text, sizeof(text), k_v2_file, 3,
                               "rbmod_rev = 1\n");
        CHECK_EQ(sf_parse(text, (size_t)m, &l, NULL), SF_OK);
        (void)sf_apply(&l);
        CHECK_EQ(settings_get_int(SET_RX_PORT), 3);
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
        g_hold = false;
        panel_done();
    }
}

TEST_CASE(a_lent_target_waits_for_the_run_to_end)
{
    /* An old store and another version read while a run has the target. */
    panel(3);
    settings_set(SET_RBMOD_PORTS, 0.0f);
    CHECK(settings_lend(SET_SERVO_TARGET, 2.0f));
    CHECK(!ui_board_rev_step(V1, moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 0);
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1 + 3);
    settings_lend_end();
    CHECK(ui_board_rev_step(V1, moved));
    numbers(1, 2, 1, V1);
    panel_done();
}

TEST_CASE(without_a_version_read_the_kept_one_stands)
{
    panel(1);
    CHECK(ui_board_rev_step(V1, NULL));
    /* The panel starts again with no link, or meets the LA image. */
    outbind_rbmod_rev_set(V2);
    CHECK(ui_board_rev_step(0u, moved));
    numbers(2, 1, 2, V1);
    CHECK_EQ(g_moved, 0u);
    /* Another board: nothing moves. */
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    CHECK(!ui_board_rev_step(V2, moved));
    numbers(2, 1, 2, V1);
    /* An IOmcu older than 4.61 numbers as V2 does: the wires stay. */
    ui_board_set(RBMOD);
    CHECK(ui_board_rev_step(V2, NULL));
    numbers(1, 4, 1, V2);
    panel_done();
}

/* ------------------------------------------------------------ the choice */

static uint8_t g_asked;
static bool    g_take;
static bool on_ask(uint8_t rev)
{
    g_asked = rev;
    return g_take;
}

static gfx_color_t s_px[GUARD_CANVAS_PIXELS(UI_PANEL_W, UI_BODY_H)];
static gfx_canvas_t s_c;

/* LAYOUT drawn in full. */
static void draw(void)
{
    guard_canvas_t g;
    guard_canvas_init(&g, &s_c, s_px, UI_PANEL_W, UI_BODY_H);
    layout_screen()->render(&s_c, -1);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
}

static void tap_rev(uint8_t rev)
{
    const gfx_rect_t r = carrier_rev_rect(rev);
    const int16_t x = (int16_t)(r.x + r.w / 2), y = (int16_t)(r.y + r.h / 2);
    const touch_event_t d = { TOUCH_EVENT_DOWN, { 0, x, y, 40 }, 0u };
    const touch_event_t u = { TOUCH_EVENT_UP, { 0, x, y, 40 }, 0u };
    g_asked = 0u;
    ui_router_set_alert(NULL);
    layout_screen()->event(&d);
    layout_screen()->event(&u);
}

/* The router on LAYOUT, a screen with the band. */
static void router_on(void)
{
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_LAYOUT);
}

static void layout(board_rev_state_t st, uint8_t rev, bool live)
{
    panel(0);
    if (rev != 0u) {
        outbind_rbmod_rev_set(rev);
    }
    g_take = true;
    carrier_rev_set_ask(on_ask);
    carrier_rev_feed((board_rev_view_t){ st, rev, rev != 0u && st != BOARD_REV_NONE
                                             && st != BOARD_REV_OLD }, live);
    layout_screen()->reset();
    layout_screen()->enter();
    draw();
}

TEST_CASE(a_tap_asks_and_the_segment_waits_for_the_read_back)
{
    layout(BOARD_REV_READY, V2, false);
    const gfx_rect_t r1 = carrier_rev_rect(V1), r2 = carrier_rev_rect(V2);
    CHECK(r1.h >= UI_TAP_MIN && r1.w >= UI_TAP_MIN && r1.x + r1.w <= r2.x);
    tap_rev(V2);                           /* in force: nothing to ask */
    CHECK_EQ(g_asked, 0u);
    tap_rev(V1);
    CHECK_EQ(g_asked, V1);
    /* The picture still shows V2, whatever was asked. */
    draw();
    CHECK_EQ(gfx_pixel_get(&s_c, r2.x + 6, r2.y + r2.h / 2), UI_PANEL_HI);
    CHECK(gfx_pixel_get(&s_c, r1.x + 6, r1.y + r1.h / 2) != UI_PANEL_HI);
    /* Read back: V1, and the picture is another one. */
    const unsigned was = carrier_rev_look();
    outbind_rbmod_rev_set(V1);
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, V1, true }, false);
    CHECK(carrier_rev_look() != was);
    draw();
    CHECK_EQ(gfx_pixel_get(&s_c, r1.x + 6, r1.y + r1.h / 2), UI_PANEL_HI);
    /* A press that slid off, or was cut, asks nothing. */
    const touch_event_t d = { TOUCH_EVENT_DOWN,
        { 0, (int16_t)(r2.x + 9), (int16_t)(r2.y + 9), 40 }, 0u };
    const touch_event_t off = { TOUCH_EVENT_UP, { 0, 5, 5, 40 }, 0u };
    const touch_event_t on = { TOUCH_EVENT_UP, d.point, 0u };
    g_asked = 0u;
    layout_screen()->event(&d);
    layout_screen()->event(&off);
    layout_screen()->event(&d);
    layout_screen()->cancel();
    layout_screen()->event(&on);
    CHECK_EQ(g_asked, 0u);
    CHECK(!carrier_rev_event(NULL));
    /* Off the carrier LAYOUT has no such control. */
    ui_board_set(OUTBIND_BOARD_RSN);
    tap_rev(V2);
    CHECK_EQ(g_asked, 0u);
    carrier_rev_set_ask(NULL);
    panel_done();
}

TEST_CASE(a_locked_choice_says_why_on_a_tap)
{
    static const struct {
        board_rev_state_t st;
        uint8_t           rev;
        bool              live;
        int               why;
    } k[] = {
        { BOARD_REV_READY,   V2, true,  TX_CREV_WHY_LOCKED },
        { BOARD_REV_BUSY,    V2, true,  TX_CREV_WHY_LOCKED },
        { BOARD_REV_OLD,     V2, false, TX_CREV_WHY_OLD },
        { BOARD_REV_OLD,     0u, true,  TX_CREV_WHY_OLD },
        { BOARD_REV_NONE,    0u, false, TX_CREV_WHY_LINK },
        { BOARD_REV_WAITING, V2, false, TX_CREV_WAITING },
    };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        router_on();
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            layout(k[i].st, k[i].rev, k[i].live);
            tap_rev(V1);
            CHECK_EQ(g_asked, 0u);
            CHECK_STR_EQ(ui_router_alert(), ui_tr((ui_text_id_t)k[i].why));
        }
        /* After a refusal it takes the next tap. */
        static const board_rev_state_t k_again[3] = {
            BOARD_REV_BUSY, BOARD_REV_REFUSED, BOARD_REV_SILENT };
        for (size_t i = 0; i < 3u; ++i) {
            layout(k_again[i], V2, false);
            tap_rev(V1);
            CHECK_EQ(g_asked, V1);
        }
        /* The link went between the picture and the tap. */
        g_take = false;
        tap_rev(V1);
        CHECK_STR_EQ(ui_router_alert(), TR(CREV_WHY_LINK));
    }
    ui_text_set_language(UI_LANG_EN);
    carrier_rev_set_ask(NULL);
    panel_done();
}

TEST_CASE(a_second_finger_neither_ends_nor_makes_a_choice)
{
    layout(BOARD_REV_READY, V2, false);
    const gfx_rect_t r = carrier_rev_rect(V1);
    const int16_t x = (int16_t)(r.x + 9), y = (int16_t)(r.y + 9);
    const touch_event_t d = { TOUCH_EVENT_DOWN, { 0, x, y, 40 }, 0u };
    const touch_event_t u = { TOUCH_EVENT_UP, { 0, x, y, 40 }, 0u };
    const touch_event_t other = { TOUCH_EVENT_UP, { 1, x, y, 40 }, 0u };
    g_asked = 0u;
    CHECK(carrier_rev_event(&d));
    (void)carrier_rev_event(&other);
    CHECK_EQ(g_asked, 0u);
    CHECK(carrier_rev_event(&u));
    CHECK_EQ(g_asked, V1);
    /* Nobody takes the choice: the tap is told so. */
    router_on();
    layout(BOARD_REV_READY, V2, false);
    carrier_rev_set_ask(NULL);
    tap_rev(V1);
    CHECK_EQ(g_asked, 0u);
    CHECK_STR_EQ(ui_router_alert(), TR(CREV_WHY_LINK));
    ui_router_set_alert(NULL);
    panel_done();
}

/* The tap asked for V1 and the IOmcu refused.  V1 read later, on another
 * bench, is not that tap's doing. */
TEST_CASE(a_refused_tap_does_not_hide_the_next_notice)
{
    char want[128];
    router_on();
    layout(BOARD_REV_READY, V2, false);
    tap_rev(V1);
    CHECK_EQ(g_asked, V1);
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_REFUSED, V2, true }, false);
    CHECK(!carrier_rev_follow(NULL));
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, V1, true }, false);
    CHECK(carrier_rev_follow(NULL));
    (void)snprintf(want, sizeof(want), TR(CREV_FOLLOWED), 1u);
    const char *said = ui_router_alert();
    CHECK(said != NULL && strcmp(said, want) == 0);
    ui_router_set_alert(NULL);
    carrier_rev_set_ask(NULL);
    panel_done();
}

/* Whether a pixel of @p color is in line @p n of the row's two. */
static bool line_has(int n, gfx_color_t color)
{
    const gfx_rect_t r = carrier_rev_rect(V2);
    for (int y = r.y + 1 + 26 * n; y < r.y + 21 + 26 * n;
         ++y) {
        for (int x = r.x + r.w + 10; x < 1000; ++x) {
            if (gfx_pixel_get(&s_c, x, y) == color) {
                return true;
            }
        }
    }
    return false;
}

TEST_CASE(a_version_not_read_is_told_and_drawn_dim)
{
    static const struct { board_rev_state_t st; uint8_t rev; bool read; }
    k[] = {
        { BOARD_REV_READY, V2, true },   { BOARD_REV_NONE, 0u, false },
        { BOARD_REV_OLD, V2, false },    { BOARD_REV_SILENT, 0u, false },
        { BOARD_REV_SILENT, V2, true },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        layout(k[i].st, k[i].rev, false);
        CHECK_EQ(line_has(0, UI_TEXT), k[i].read);
        CHECK(k[i].read || line_has(0, UI_TEXT_DIM));
        CHECK_EQ(line_has(1, UI_WARN), k[i].st != BOARD_REV_READY);
    }
    /* The read alone makes another picture. */
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_SILENT, 0u, false }, true);
    const unsigned was = carrier_rev_look();
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_SILENT, V2, true }, true);
    CHECK(carrier_rev_look() != was);
    carrier_rev_set_ask(NULL);
    panel_done();
}

TEST_CASE(numbers_that_follow_without_a_tap_say_so_once)
{
    char want[128];
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        router_on();
        /* A link-up reads V1: a notice, once. */
        layout(BOARD_REV_READY, V2, false);
        (void)carrier_rev_follow(NULL);
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_NONE, 0u, false }, false);
        ui_router_set_alert(NULL);
        CHECK(!carrier_rev_follow(NULL));
        CHECK(ui_router_alert() == NULL);
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, V1, true }, false);
        CHECK(carrier_rev_follow(NULL));
        (void)snprintf(want, sizeof(want), TR(CREV_FOLLOWED), 1u);
        CHECK_STR_EQ(ui_router_alert(), want);
        ui_router_set_alert(NULL);
        CHECK(!carrier_rev_follow(NULL));
        CHECK(ui_router_alert() == NULL);
        /* The next start of the panel on the same bench: none. */
        outbind_rbmod_rev_set(V2);
        CHECK(carrier_rev_follow(NULL));
        CHECK(ui_router_alert() == NULL);
        /* Tapped: the segment shows it, no notice. */
        layout_screen()->reset();
        draw();
        tap_rev(V2);
        CHECK_EQ(g_asked, V2);
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_WAITING, V1, true }, false);
        CHECK(!carrier_rev_follow(NULL));
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, V2, true }, false);
        CHECK(carrier_rev_follow(NULL));
        CHECK_EQ(settings_get_int(SET_RBMOD_REV), V2);
        CHECK(ui_router_alert() == NULL);
        /* A tap refused, and V1 on a later link-up: told. */
        draw();
        tap_rev(V1);
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_BUSY, V2, true }, false);
        CHECK(!carrier_rev_follow(NULL));
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, V1, true }, false);
        CHECK(carrier_rev_follow(NULL));
        CHECK_STR_EQ(ui_router_alert(), want);
        ui_router_set_alert(NULL);
    }
    ui_text_set_language(UI_LANG_EN);
    carrier_rev_set_ask(NULL);
    panel_done();
}

/* Runs first: no case has drawn LAYOUT yet. */
TEST_CASE(a_touch_before_the_row_is_drawn_is_not_its_own)
{
    const touch_event_t d = { TOUCH_EVENT_DOWN, { 0, 0, 0, 40 }, 0u };
    const touch_event_t u = { TOUCH_EVENT_UP, { 0, 0, 0, 40 }, 0u };
    g_asked = 0u;
    carrier_rev_set_ask(on_ask);
    CHECK(!carrier_rev_event(&d));
    CHECK(!carrier_rev_event(&u));
    carrier_rev_cancel();
    CHECK_EQ(g_asked, 0u);
    /* And the first tap on the row drawn counts. */
    layout(BOARD_REV_READY, V2, false);
    tap_rev(V1);
    CHECK_EQ(g_asked, V1);
    carrier_rev_set_ask(NULL);
    panel_done();
}

/** @brief The UI's frame after the control task's pass: the page fed.
 *  @return whether a name of a port moved */
static bool names_move(unsigned *seen)
{
    carrier_rev_feed(board_rev_link_view(&g_l), false);
    return port_name_moved(seen);
}

/* A person stands there with the plug: the link goes and comes back, and no
 * port changes its name on the way.  What makes the version doubtful does,
 * once: another board, an IOmcu without the page, a first read without an
 * answer. */
TEST_CASE(a_loss_of_the_link_changes_no_name)
{
    static const uint8_t revs[2] = { V1, V2 };
    unsigned seen = 0u;
    char b[24];
    bool w;
    uint16_t v;
    for (unsigned r = 0u; r < 2u; ++r) {
        fresh();
        settings_init();
        board_rev_link_init(&g_l);
        ui_board_set(RBMOD);
        prog_choice_reset();
        prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
        outbind_rbmod_rev_set(revs[r]);
        linked(revs[r]);
        (void)names_move(&seen);
        port_name_bench_port(4u, PORT_NAME_NO_PIN, PORT_NAME_LONG, b,
                             sizeof(b));
        CHECK_STR_EQ(b, "J1-1 PROG PORT");
        /* Lost, for a while, and back; the page not read yet, and read. */
        board_rev_link_lost(&g_l);
        prog_choice_set_far_minor(0u);
        CHECK(!names_move(&seen));
        CHECK(!names_move(&seen));
        board_rev_link_came_up(&g_l, RBMOD, LINK_PROTOCOL_MINOR, false);
        prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
        CHECK(!names_move(&seen));
        CHECK(board_rev_link_next(&g_l, &w, &v) && !w);
        CHECK(board_rev_link_read(&g_l, true, revs[r]));
        CHECK(!names_move(&seen));
        CHECK(carrier_rev_known());
        /* A read of a later page that fails, the version known: no change. */
        CHECK(!board_rev_link_read(&g_l, false, 0u));
        CHECK(!names_move(&seen));
        /* Another board. */
        board_rev_link_lost(&g_l);
        CHECK(!names_move(&seen));
        board_rev_link_came_up(&g_l, OUTBIND_BOARD_PICO_HEADER,
                               LINK_PROTOCOL_MINOR, false);
        ui_board_set((uint16_t)OUTBIND_BOARD_PICO_HEADER);
        CHECK(names_move(&seen));
        CHECK(!names_move(&seen));
        CHECK(!carrier_rev_known());
        /* The carrier's version names nothing there. */
        carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, V1, true },
                         false);
        CHECK(!port_name_moved(&seen));
        CHECK(!names_move(&seen));
    }
    /* Back on the carrier: an IOmcu without the page, one on the logic
     * analyser image, and one whose first read has no answer. */
    for (unsigned k = 0u; k < 3u; ++k) {
        ui_board_set(RBMOD);
        linked(V2);
        (void)names_move(&seen);
        CHECK(carrier_rev_known());
        board_rev_link_lost(&g_l);
        board_rev_link_came_up(&g_l, RBMOD,
                               k == 0u ? LINK_MINOR_BOARD_REV - 1u
                                       : LINK_PROTOCOL_MINOR, k == 1u);
        if (k == 2u) {
            CHECK(!names_move(&seen));
            CHECK(!board_rev_link_read(&g_l, false, 0u));
        }
        CHECK(names_move(&seen));
        CHECK(!names_move(&seen));
        CHECK(!carrier_rev_known());
    }
    /* The port order of an IOmcu before 4.48 stays through a loss too. */
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS - 1u);
    CHECK_EQ(prog_choice_gpio(1u), 13u);
    prog_choice_set_far_minor(0u);
    CHECK_EQ(prog_choice_gpio(1u), 13u);
    CHECK(!prog_choice_offered());
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
    outbind_rbmod_rev_set(V2);
}

int main(void)
{
    ui_text_set_language(UI_LANG_EN);
    RUN(a_touch_before_the_row_is_drawn_is_not_its_own);
    RUN(v1_and_v2_differ_in_j1_and_in_the_rows_alone);
    RUN(the_view_says_what_the_iomcu_read_back);
    RUN(an_ask_ends_with_its_reason);
    RUN(an_older_iomcu_is_v2_and_takes_no_ask);
    RUN(a_version_nobody_knows_is_no_version);
    RUN(a_link_lost_after_the_ack_leaves_the_ask_open);
    RUN(the_page_judges_what_is_written_to_it);
    RUN(only_a_watch_of_a_port_moves);
    RUN(the_kept_numbers_stay_on_their_gpio_once);
    RUN(a_file_or_an_old_store_moves_to_the_carriers_version);
    RUN(a_file_loaded_beside_a_held_target_moves_nothing_twice);
    RUN(a_lent_target_waits_for_the_run_to_end);
    RUN(without_a_version_read_the_kept_one_stands);
    RUN(a_tap_asks_and_the_segment_waits_for_the_read_back);
    RUN(a_locked_choice_says_why_on_a_tap);
    RUN(a_second_finger_neither_ends_nor_makes_a_choice);
    RUN(a_refused_tap_does_not_hide_the_next_notice);
    RUN(a_version_not_read_is_told_and_drawn_dim);
    RUN(numbers_that_follow_without_a_tap_say_so_once);
    RUN(a_loss_of_the_link_changes_no_name);
    return test_summary("carrier_rev");
}
