/**
 * @file
 * @brief OUTPUTS with two boards (outputs_node.h): the board switch shown
 *        only with a node ON, linked and answering, its counts and its
 *        taps in both views; the node's grid, a binding written to the node
 *        and never to the bench and the reverse, the refusals while ARMED,
 *        while a session holds the tunnel and while a write is on its way,
 *        a write lost or refused with nothing assumed bound, a reading
 *        taken only from a pass after the write, a board 3 node, held and
 *        reserved cells, the port tags, and the node going mid-visit.
 *
 * Cases:
 * - the_switch_is_hidden_without_a_node_that_answers
 * - the_switch_counts_each_boards_pins_and_picks_the_board
 * - the_switch_stands_in_the_board_views_column_and_moves_its_foot
 * - a_node_tap_writes_the_node_and_a_bench_tap_the_bench
 * - a_tap_is_refused_while_armed_in_a_session_and_while_writing
 * - a_write_lost_or_refused_leaves_nothing_assumed_bound
 * - a_refused_write_keeps_the_write_before_it
 * - a_write_keeps_the_node_view_while_it_holds_the_tunnel
 * - a_routine_reading_keeps_a_press_on_a_cell
 * - a_slow_healthy_write_is_not_cut
 * - a_reading_is_taken_only_from_a_pass_after_the_write
 * - a_board_3_node_takes_no_binding_and_says_why
 * - held_and_reserved_cells_name_their_holder
 * - prog_port_binds_and_frees_a_programming_port
 * - a_port_write_not_taken_changes_nothing
 * - the_open_list_marks_prog_port
 * - an_output_whose_source_is_not_bench_takes_no_pin
 * - the_port_tags_follow_the_nodes_frame
 * - the_node_going_returns_to_the_bench
 * - the_list_picks_a_protocol_and_home_closes_it
 * - the_node_view_draws_and_repaints_on_a_change
 * - an_entry_asked_for_the_node_opens_on_it_once
 * - the_endpoints_write_and_a_binding_write_take_turns
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_node_drive.h"
#include "picker_screen_rig.h"
#include "bolt_look.h"

#include "outputs_node.h"
#include "outputs_pages.h"
#include "outputs_screen_int.h"
#include "port_view.h"
#include "rcnode.h"
#include "servo_screen.h"
#include "srv_node.h"
#include "ui_board.h"
#include "ui_cats.h"
#include "srvn_screen.h"
#include "wireless_srv.h"
#include "link_pages_bind.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "../../shared/ui/frame/ui_cats_test.h"
#include "../../shared/ui/node_link/outputs_node_test.h"
#include "../../shared/ui/outputs/outputs_screen_test.h"

#define NODE ((uint16_t)OUTBIND_BOARD_RSN9)

static srv_view_t     s_v;        /**< the node as WIRELESS sees it */
static rio_snap_t     s_snap;     /**< the node IOmcu's snapshot */
static uint32_t       s_now;      /**< the clock */
static int            s_node_writes;
static rio_bind_job_t s_job;      /**< the last job posted */
static bool           s_take = true; /**< the hook takes a job */

/** @brief The node's apply hook: counts and keeps the job. */
static bool on_node(const rio_bind_job_t *job)
{
    if (!s_take) {
        return false;
    }
    ++s_node_writes;
    s_job = *job;
    return true;
}

/** @brief The screen under test. */
static const ui_screen_t *view(void) { return outputs_view_screen(); }

/** @brief One touch event at (@p x, @p y). */
static void send(touch_event_type_t type, int x, int y)
{
    touch_event_t e = { type, { 0, (int16_t)x, (int16_t)y, 40 }, 0u };
    view()->event(&e);
}

/** @brief One touch event of contact @p id at (@p x, @p y). */
static void send_id(touch_event_type_t type, uint8_t id, int x, int y)
{
    touch_event_t e = { type, { id, (int16_t)x, (int16_t)y, 40 }, 0u };
    view()->event(&e);
}

/** @brief A tap at the center of @p r. */
static void press(gfx_rect_t r)
{
    send(TOUCH_EVENT_DOWN, r.x + r.w / 2, r.y + r.h / 2);
    send(TOUCH_EVENT_UP, r.x + r.w / 2, r.y + r.h / 2);
}

/** @brief Segment @p i of the switch in the view drawn. */
static gfx_rect_t seg(int i)
{
    const bool board = outputs_view_is_board();
    const gfx_rect_t r = outputs_node_sw_rect(board);
    if (board) {
        return gfx_rect_make(r.x, r.y + i * (r.h / 2), r.w, r.h / 2 - 2);
    }
    return gfx_rect_make(r.x + i * (r.w / 2), r.y, r.w / 2 - 4, r.h);
}

/** @brief The node's binding of @p board: S1 and S2 SERVO PWM, S3
 *         DSHOT300 when @p dshot. */
static outbind_t node_bind(uint16_t board, bool dshot)
{
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, board);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, outbind_cell_index(board, 0u)));
    CHECK(outbind_toggle(&b, outbind_cell_index(board, 1u)));
    if (dshot) {
        outbind_set_proto(&b, proto_named("DSHOT300"));
        CHECK(outbind_toggle(&b, outbind_cell_index(board, 2u)));
    }
    return b;
}

/** @brief A snapshot of board @p board holding @p b, its pass from
 *         @p from_ms to @p at_ms, published at @p at_ms. */
static void snap(uint16_t board, const outbind_t *b, uint32_t from_ms,
                 uint32_t at_ms)
{
    memset(&s_snap, 0, sizeof s_snap);
    s_snap.gen = 1u;
    s_snap.have_id = s_snap.have_cat = s_snap.have_out = true;
    s_snap.have_cfg = s_snap.have_prog = true;
    s_snap.id[LINK_ID_PROTOCOL_MAJOR] = 4u;
    s_snap.id[LINK_ID_PROTOCOL_MINOR] = 46u;
    s_snap.id[LINK_ID_HARDWARE] = board;
    (void)outbind_to_slots(b, s_snap.out);
    outputs_slots_defaults(&s_snap.out[LINK_OS_COUNT]);
    outbind_to_chan_cfg(b, s_snap.cfg, 1000u, 2000u);
    outputs_chan_cfg_defaults(&s_snap.cfg[LINK_CC_COUNT]);
    s_snap.complete = true;
    s_snap.from_ms = from_ms;
    s_snap.at_ms = at_ms;
    s_now = at_ms;
    outputs_node_set_snapshot(&s_snap, s_now);
}

/** @brief The node ON and linked, its frame SAFE, of IOmcu board
 *         @p board. */
static void node_up(uint8_t board)
{
    settings_set(SET_SNODE_EN, 1.0f);
    memset(&s_v, 0, sizeof s_v);
    s_v.link = (uint8_t)SRV_LINK_UP;
    s_v.fresh = true;
    s_v.f.arm = RCNODE_SRV_SAFE;
    s_v.f.board = board;
    s_v.f.fitted = 0x01FFu;
    wireless_pane_set_srv(&s_v);
    srvn_screen_set_view(&s_v, s_now);
}

/** @brief Hands the node's view, as changed, to WIRELESS. */
static void push(void) { wireless_pane_set_srv(&s_v); }

/** @brief The bench on the rbmod carrier (the grid view) and a board 4
 *         node, OUTPUTS entered. */
static void setup(void)
{
    ui_text_set_language(UI_LANG_EN);
    ui_theme_set(UI_THEME_DARK);
    settings_set_store(NULL);
    settings_init();
    settings_set_hold(NULL);
    servo_screen_set_bench_armed(false);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
    ui_cats_force(UI_CAT_RANDOM);
    ui_cats_seed(1u);
    view()->reset();
    picker_screen_set_prog_ports(0u, NULL);
    outputs_screen_set_prog_ports(0u, NULL);
    s_applied = 0;
    s_node_writes = 0;
    s_take = true;
    outputs_screen_set_apply(on_apply);
    picker_screen_set_apply(on_apply);
    outputs_node_set_apply(on_node);
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_RBMOD);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    CHECK(outbind_toggle(&b, outbind_cell_index(OUTBIND_BOARD_RBMOD, 0u)));
    outputs_screen_set_binding(&b);
    picker_screen_set_binding(&b);
    node_up((uint8_t)NODE);
    const outbind_t nb = node_bind(NODE, false);
    snap(NODE, &nb, 9000u, 10000u);
    view()->enter();
    view()->tick(0.016f);
}

/** @brief The node view on SERVO PWM. */
static void on_node_pwm(void)
{
    setup();
    press(seg(1));
    CHECK(outputs_node_shown());
    outputs_node_select(proto_named("SERVO PWM"));
}

/** @brief The node view's reason line. */
static const char *why_line(void)
{
    static char buf[96];
    (void)outputs_node_reason(buf, sizeof buf);
    return buf;
}

/** @brief Draws a frame. */
static void frame(void)
{
    gfx_canvas_t c = { s_px, SCREEN_W, SCREEN_H, SCREEN_W,
                       { 0, 0, SCREEN_W, SCREEN_H } };
    view()->render(&c, 0);
}

/** @brief Whether the node's binding holds S @p k. */
static bool holds(const outbind_t *b, unsigned k)
{
    return outbind_group_of(b, outbind_cell_index(b->board,
                                                  (uint8_t)(k - 1u)))
           != 0u;
}

TEST_CASE(the_switch_is_hidden_without_a_node_that_answers)
{
    setup();
    CHECK(outputs_node_available());
    CHECK(outputs_node_sw_rect(false).w > 0);
    CHECK(outputs_node_sw_rect(true).w > 0);
    CHECK_EQ(outputs_node_board(), NODE);

    /* SERVO NODE OFF in WIRELESS. */
    settings_set(SET_SNODE_EN, 0.0f);
    CHECK(!outputs_node_available());
    CHECK_EQ(outputs_node_sw_rect(false).w, 0);
    CHECK_EQ(outputs_node_board_foot(), PK_FOOT);
    settings_set(SET_SNODE_EN, 1.0f);

    /* The link not up, or its frame stale. */
    s_v.link = (uint8_t)SRV_LINK_QUIET;
    push();
    CHECK(!outputs_node_available());
    s_v.link = (uint8_t)SRV_LINK_UP;
    push();
    s_v.fresh = false;
    push();
    CHECK(!outputs_node_available());
    s_v.fresh = true;
    push();
    CHECK(outputs_node_available());

    /* The snapshot at 2499ms is current, at 2500ms the IOmcu does not
     * answer. */
    outputs_node_set_snapshot(&s_snap, s_snap.at_ms + 2499u);
    CHECK(outputs_node_available());
    outputs_node_set_snapshot(&s_snap, s_snap.at_ms + 2500u);
    CHECK(!outputs_node_available());
    CHECK_EQ(outputs_node_board(), 0u);
    outputs_node_set_snapshot(NULL, s_snap.at_ms);
    CHECK(!outputs_node_available());

    /* A board other than 3 or 4, and none read. */
    const outbind_t nb = node_bind(NODE, false);
    snap(5u, &nb, 10000u, 11000u);
    CHECK(!outputs_node_available());
    snap(NODE, &nb, 11000u, 12000u);
    s_snap.have_id = false;
    outputs_node_set_snapshot(&s_snap, s_now);
    CHECK(!outputs_node_available());
    snap(OUTBIND_BOARD_RSN, &nb, 12000u, 13000u);
    CHECK(outputs_node_available());

    /* A tap where the switch would be goes to the view. */
    settings_set(SET_SNODE_EN, 0.0f);
    press(gfx_rect_make(COL_X, 330, 100, 40));
    CHECK(!outputs_node_shown());
    outputs_node_show(true);
    CHECK(!outputs_node_shown());
}

TEST_CASE(the_switch_counts_each_boards_pins_and_picks_the_board)
{
    setup();
    CHECK(!outputs_view_is_board());
    unsigned bound = 0u, pins = 0u;
    outputs_node_counts(false, &bound, &pins);
    CHECK_EQ(bound, 1u);
    CHECK_EQ(pins, (unsigned)outbind_cell_count(OUTBIND_BOARD_RBMOD));
    outputs_node_counts(true, &bound, &pins);
    CHECK_EQ(bound, 2u);
    CHECK_EQ(pins, 9u);
    outputs_node_counts(true, NULL, NULL);

    /* SERVO NODE: the node view, on the overview at its first visit. */
    const uint32_t rev = outputs_screen_revision();
    press(seg(1));
    CHECK(outputs_node_shown());
    CHECK(outputs_screen_revision() != rev);
    CHECK_EQ(outputs_node_binding()->proto, 0u);
    CHECK_EQ(outputs_node_binding()->board, NODE);
    /* A press that slides off the segment picks nothing. */
    const gfx_rect_t b0 = seg(0);
    send(TOUCH_EVENT_DOWN, b0.x + 4, b0.y + 4);
    send(TOUCH_EVENT_MOVE, b0.x + 4, b0.y + 4);
    send(TOUCH_EVENT_UP, 900, 300);
    CHECK(outputs_node_shown());
    /* BENCH IOMCU: back to the bench's view. */
    press(seg(0));
    CHECK(!outputs_node_shown());
    /* A press under way dropped by lost events. */
    send(TOUCH_EVENT_DOWN, seg(1).x + 4, seg(1).y + 4);
    view()->cancel();
    send(TOUCH_EVENT_UP, seg(1).x + 4, seg(1).y + 4);
    CHECK(!outputs_node_shown());
    /* The node view's own switch picks the bench again. */
    press(seg(1));
    CHECK(outputs_node_shown());
    press(seg(0));
    CHECK(!outputs_node_shown());
    CHECK(!outputs_node_sw_event(NULL, false));

    /* Contact 1 rests on SERVO NODE while contact 2 taps a bench cell:
     * the tap is the grid's, and contact 1's release picks the node. */
    outputs_screen_select(proto_named("SERVO PWM"));
    const gfx_rect_t s1 = seg(1);
    const gfx_rect_t c1 = outputs_grid_rect(OUTPUTS_GRID_CELL);
    send_id(TOUCH_EVENT_DOWN, 1u, s1.x + 4, s1.y + 4);
    send_id(TOUCH_EVENT_DOWN, 2u, c1.x + 20, c1.y + 20);
    send_id(TOUCH_EVENT_UP, 2u, c1.x + 20, c1.y + 20);
    CHECK_EQ(s_applied, 1);
    CHECK(!outputs_node_shown());
    send_id(TOUCH_EVENT_UP, 1u, s1.x + 4, s1.y + 4);
    CHECK(outputs_node_shown());

    /* A new visit opens on the bench's board. */
    view()->leave();
    view()->enter();
    CHECK(!outputs_node_shown());
}

TEST_CASE(the_switch_stands_in_the_board_views_column_and_moves_its_foot)
{
    setup();
    /* The bench on a drawn board: the board view. */
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, BOARD);
    outputs_screen_set_binding(&b);
    picker_screen_set_binding(&b);
    CHECK(serve_drawing());
    view()->tick(0.016f);
    CHECK(outputs_view_is_board());
    const gfx_rect_t r = outputs_node_sw_rect(true);
    CHECK_EQ(r.x, OB_CLR_X);
    CHECK_EQ(r.y + r.h, PK_FOOT);
    CHECK_EQ(outputs_node_board_foot(), r.y - 8);
    /* UNBIND ALL PINS stands on the switch. */
    bind_reading_t odd;
    memset(&odd, 0, sizeof odd);
    odd.state = BIND_READ_ODD;
    odd.bind = b;
    outputs_screen_set_reading(&odd);
    outputs_screen_select(proto_named("SERVO PWM"));
    CHECK(outputs_unbind_offered());
    CHECK_EQ(outputs_unbind_rect().y + outputs_unbind_rect().h, r.y - 8);
    frame();
    /* A tap on SERVO NODE in the board view. */
    press(seg(1));
    CHECK(outputs_node_shown());
    CHECK(!outputs_view_is_board());
    frame();

    /* The grid view's PROG PORT entry takes the left column: no switch. */
    setup();
    const uint8_t held[1] = { OUTPUTS_NO_PIN };
    outputs_screen_set_prog_ports(1u, held);
    outputs_screen_select_port(0u);
    CHECK_EQ(outputs_node_sw_rect(false).w, 0);
    frame();
}

TEST_CASE(a_node_tap_writes_the_node_and_a_bench_tap_the_bench)
{
    on_node_pwm();
    press(outputs_node_cell_rect(3u));
    CHECK_EQ(s_node_writes, 1);
    CHECK_EQ(s_applied, 0);
    CHECK_EQ(s_job.seq, 1u);
    CHECK_EQ(s_job.bind.board, NODE);
    CHECK(holds(&s_job.bind, 1u) && holds(&s_job.bind, 2u)
          && holds(&s_job.bind, 3u));
    CHECK(outputs_node_writing());
    CHECK_EQ(outputs_node_result(), OUTPUTS_IDLE);
    CHECK(holds(outputs_node_binding(), 3u));
    char line[32];
    CHECK_EQ(outputs_node_cell(3u, line, sizeof line), OUTPUTS_CELL_TICKED);
    CHECK_STR_EQ(line, "GPIO 18");
    frame();

    /* The bench's grid writes the bench only. */
    rio_bind_res_t ok = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                          SRV_TUN_DONE, s_now };
    outputs_node_set_result(&ok);
    press(seg(0));
    CHECK(!outputs_node_shown());
    outputs_screen_select(proto_named("SERVO PWM"));
    const gfx_rect_t c1 = outputs_grid_rect(OUTPUTS_GRID_CELL);
    press(c1);
    CHECK_EQ(s_applied, 1);
    CHECK_EQ(s_last.board, (uint16_t)OUTBIND_BOARD_RBMOD);
    CHECK_EQ(s_node_writes, 1);
}

TEST_CASE(a_tap_is_refused_while_armed_in_a_session_and_while_writing)
{
    on_node_pwm();
    /* ARMED, and the card asking. */
    s_v.f.arm = RCNODE_SRV_ARMED;
    push();
    CHECK(!outputs_node_tap(3u));
    CHECK_STR_EQ(why_line(), "SERVO NODE ARMED: SWITCH IT TO SAFE TO BIND");
    s_v.f.arm = RCNODE_SRV_ARM_ASK;
    push();
    CHECK(!outputs_node_tap(3u));
    CHECK_STR_EQ(why_line(), "SERVO NODE ARMED: SWITCH IT TO SAFE TO BIND");
    s_v.f.arm = RCNODE_SRV_SAFE;
    push();
    /* A programmer session holds the tunnel. */
    outputs_node_set_session(true);
    CHECK(!outputs_node_tap(3u));
    CHECK_STR_EQ(why_line(), "A PROGRAMMER HOLDS THE SERVO NODE: TAP LEAVE THERE FIRST");
    outputs_node_set_session(false);
    /* A LIMIT RUN or RUDDER AUTO holds a node port's channel: no binding
     * changes its CHAN_CFG under the run, between its sessions too. */
    const snd_chan_t held = { .ch = 5u, .role = LINK_CC_ROLE_SURFACE, .min_us = 950u,
                              .max_us = 2050u, .rate_hz = 50u };
    servo_node_drive_hold(3u, &held);
    CHECK(!outputs_node_tap(3u));
    CHECK_STR_EQ(why_line(), "A SERVO RUN USES THE NODE PORT: END IT ON SERVO FIRST");
    CHECK(!outputs_node_tap(5u));
    servo_node_drive_hold(0u, NULL);
    CHECK_EQ(s_node_writes, 0);
    /* The hook takes nothing. */
    s_take = false;
    CHECK(!outputs_node_tap(3u));
    CHECK_STR_EQ(why_line(), "NOT SENT, THE NODE IS BUSY OR AWAY: TAP AGAIN");
    CHECK(!holds(outputs_node_binding(), 3u));
    s_take = true;
    /* One write at a time. */
    CHECK(outputs_node_tap(3u));
    CHECK(!outputs_node_tap(4u));
    CHECK_STR_EQ(why_line(), "WAIT: THE LAST WRITE IS ON ITS WAY");
    CHECK_EQ(s_node_writes, 1);
    /* No apply hook at all. */
    outputs_node_set_apply(NULL);
    rio_bind_res_t ok = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                          SRV_TUN_DONE, s_now };
    outputs_node_set_result(&ok);
    CHECK(!outputs_node_tap(4u));
    CHECK_STR_EQ(why_line(), "NOT SENT, THE NODE IS BUSY OR AWAY: TAP AGAIN");
    /* Out of range. */
    CHECK(!outputs_node_tap(0u));
    CHECK(!outputs_node_tap(10u));
    CHECK_EQ(outputs_node_cell(10u, NULL, 0u), OUTPUTS_CELL_NONE);
}

TEST_CASE(a_write_lost_or_refused_leaves_nothing_assumed_bound)
{
    on_node_pwm();
    CHECK(outputs_node_tap(3u));
    /* A result of another write is not this one's. */
    rio_bind_res_t res = { 9u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                           SRV_TUN_DONE, s_now };
    outputs_node_set_result(&res);
    CHECK(outputs_node_writing());
    outputs_node_set_result(NULL);
    /* The link lost mid-write: NO LINK, the binding read back. */
    res.seq = 1u;
    res.result = OUTPUTS_NO_LINK;
    res.status = SRV_TUN_LINK_END;
    outputs_node_set_result(&res);
    CHECK(!outputs_node_writing());
    CHECK_EQ(outputs_node_result(), OUTPUTS_NO_LINK);
    CHECK(!holds(outputs_node_binding(), 3u));
    CHECK(holds(outputs_node_binding(), 1u));
    CHECK_EQ(outputs_node_binding()->proto, proto_named("SERVO PWM"));
    CHECK_STR_EQ(why_line(), "");
    /* A second result for it changes nothing. */
    outputs_node_set_result(&res);
    CHECK_EQ(outputs_node_result(), OUTPUTS_NO_LINK);

    /* Refused for want of a PIO block: the cause on the reason line. */
    CHECK(outputs_node_tap(4u));
    res.seq = 2u;
    res.result = OUTPUTS_REFUSED;
    res.why = (uint8_t)LINK_BW_SILICON;
    outputs_node_set_result(&res);
    CHECK_EQ(outputs_node_result(), OUTPUTS_REFUSED);
    CHECK(!holds(outputs_node_binding(), 4u));
    CHECK_STR_EQ(why_line(), "NO ROOM FOR ONE MORE PROTOCOL: SWITCH ONE OFF");
    frame();

    /* No result in 68999ms waits; at 69000ms it is NO LINK. */
    CHECK(outputs_node_tap(5u));
    const uint32_t at = s_now;
    outputs_node_set_snapshot(&s_snap, at + 68999u);
    CHECK(outputs_node_writing());
    outputs_node_set_snapshot(&s_snap, at + 69000u);
    CHECK(!outputs_node_writing());
    CHECK_EQ(outputs_node_result(), OUTPUTS_NO_LINK);
    CHECK(!holds(outputs_node_binding(), 5u));
}

TEST_CASE(a_refused_write_keeps_the_write_before_it)
{
    /* S3 written, S4 refused, then S5: no reading came between, and S3
     * stays bound on the screen and in the next job. */
    on_node_pwm();
    CHECK(outputs_node_tap(3u));
    rio_bind_res_t res = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                           SRV_TUN_DONE, s_now };
    outputs_node_set_result(&res);
    CHECK(outputs_node_tap(4u));
    res.seq = 2u;
    res.result = OUTPUTS_REFUSED;
    res.why = (uint8_t)LINK_BW_SILICON;
    outputs_node_set_result(&res);
    CHECK(holds(outputs_node_binding(), 3u));
    CHECK(!holds(outputs_node_binding(), 4u));
    CHECK(outputs_node_tap(5u));
    CHECK_EQ(s_job.seq, 3u);
    CHECK(holds(&s_job.bind, 3u) && holds(&s_job.bind, 5u));
    CHECK(!holds(&s_job.bind, 4u));
    /* Lost as well: the same fallback. */
    res.seq = 3u;
    res.result = OUTPUTS_NO_LINK;
    res.why = (uint8_t)LINK_BW_NONE;
    outputs_node_set_result(&res);
    CHECK(holds(outputs_node_binding(), 3u));
    CHECK(!holds(outputs_node_binding(), 5u));
}

TEST_CASE(a_write_keeps_the_node_view_while_it_holds_the_tunnel)
{
    /* The write holds the tunnel, so the snapshot ages past 2500ms: the
     * node view and its reading stay until the result. */
    on_node_pwm();
    const uint32_t at = s_snap.at_ms;
    CHECK(outputs_node_tap(3u));
    outputs_node_set_snapshot(&s_snap, at + 2500u);
    view()->tick(0.016f);
    CHECK(outputs_node_available());
    CHECK(outputs_node_shown());
    CHECK_EQ(outputs_node_read_state(), BIND_READ_OK);
    outputs_node_set_snapshot(&s_snap, at + 68999u);
    CHECK(outputs_node_shown());
    CHECK(holds(outputs_node_binding(), 3u));
    /* The result came; the snapshot still stale: back to the bench. */
    rio_bind_res_t ok = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                          SRV_TUN_DONE, at + 68999u };
    outputs_node_set_result(&ok);
    outputs_node_set_snapshot(&s_snap, at + 68999u);
    view()->tick(0.016f);
    CHECK(!outputs_node_available());
    CHECK(!outputs_node_shown());
    CHECK_EQ(outputs_node_read_state(), BIND_READ_NONE);

    /* No result by 69000ms: NO LINK, and the stale node goes. */
    on_node_pwm();
    const uint32_t at2 = s_snap.at_ms;
    CHECK(outputs_node_tap(4u));
    outputs_node_set_snapshot(&s_snap, at2 + 68999u);
    CHECK(outputs_node_shown());
    outputs_node_set_snapshot(&s_snap, at2 + 69000u);
    CHECK_EQ(outputs_node_result(), OUTPUTS_NO_LINK);
    CHECK(!outputs_node_available());
}

TEST_CASE(a_slow_healthy_write_is_not_cut)
{
    /* The bound is every exchange at its longest. */
    CHECK_EQ(RIO_BIND_JOB_MAX_MS, 68000u);
    CHECK_EQ(RIO_BIND_JOB_MAX_MS,
             RIO_BIND_EXCHANGES * (1000u + SRV_TUN_ANSWER_MS));
    /* 33 exchanges at 500ms and the WHY read at 1999ms: 18499ms, past the
     * old 15000ms; the write stays on its way and its result lands. */
    on_node_pwm();
    const uint32_t at = s_snap.at_ms;
    CHECK(outputs_node_tap(3u));
    const uint32_t slow = 33u * 500u + 1999u;
    outputs_node_set_snapshot(&s_snap, at + slow);
    CHECK(outputs_node_writing());
    CHECK(outputs_node_shown());
    rio_bind_res_t res = { 1u, OUTPUTS_REFUSED, RIO_BIND_SENT,
                           LINK_BW_SILICON, SRV_TUN_DONE, at + slow };
    outputs_node_set_result(&res);
    CHECK_EQ(outputs_node_result(), OUTPUTS_REFUSED);
    CHECK_STR_EQ(why_line(), "NO ROOM FOR ONE MORE PROTOCOL: SWITCH ONE OFF");
    /* Every exchange at its longest still returns within the bound. */
    on_node_pwm();
    const uint32_t at2 = s_snap.at_ms;
    CHECK(outputs_node_tap(4u));
    outputs_node_set_snapshot(&s_snap, at2 + RIO_BIND_JOB_MAX_MS);
    CHECK(outputs_node_writing());
    res.seq = 1u;
    res.result = OUTPUTS_OK;
    res.why = (uint8_t)LINK_BW_NONE;
    res.end_ms = at2 + RIO_BIND_JOB_MAX_MS;
    outputs_node_set_result(&res);
    CHECK_EQ(outputs_node_result(), OUTPUTS_OK);
    CHECK(holds(outputs_node_binding(), 4u));
}

TEST_CASE(a_routine_reading_keeps_a_press_on_a_cell)
{
    on_node_pwm();
    /* A reading of the same pins between the press and its release. */
    const gfx_rect_t c3 = outputs_node_cell_rect(3u);
    send(TOUCH_EVENT_DOWN, c3.x + 20, c3.y + 20);
    const outbind_t same = node_bind(NODE, false);
    snap(NODE, &same, 10500u, 11000u);
    CHECK_EQ(outputs_node_read_state(), BIND_READ_OK);
    send(TOUCH_EVENT_UP, c3.x + 20, c3.y + 20);
    CHECK_EQ(s_node_writes, 1);
    CHECK(holds(&s_job.bind, 3u));
    rio_bind_res_t ok = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                          SRV_TUN_DONE, 11000u };
    outputs_node_set_result(&ok);
    /* A reading that moves a pin drops the press. */
    const gfx_rect_t c4 = outputs_node_cell_rect(4u);
    send(TOUCH_EVENT_DOWN, c4.x + 20, c4.y + 20);
    const outbind_t moved = node_bind(NODE, true);
    snap(NODE, &moved, 11000u, 12000u);
    send(TOUCH_EVENT_UP, c4.x + 20, c4.y + 20);
    CHECK_EQ(s_node_writes, 1);
    /* And one that is not readable. */
    send(TOUCH_EVENT_DOWN, c4.x + 20, c4.y + 20);
    s_snap.have_cfg = false;
    s_snap.at_ms = 13000u;
    outputs_node_set_snapshot(&s_snap, 13000u);
    send(TOUCH_EVENT_UP, c4.x + 20, c4.y + 20);
    CHECK_EQ(s_node_writes, 1);
}

TEST_CASE(a_reading_is_taken_only_from_a_pass_after_the_write)
{
    on_node_pwm();
    CHECK(outputs_node_tap(3u));
    /* A pass while the write is on its way is not taken. */
    const outbind_t before = node_bind(NODE, false);
    snap(NODE, &before, 10100u, 10500u);
    CHECK(holds(outputs_node_binding(), 3u));
    rio_bind_res_t ok = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                          SRV_TUN_DONE, 11000u };
    outputs_node_set_result(&ok);
    CHECK_EQ(outputs_node_result(), OUTPUTS_OK);
    CHECK(holds(outputs_node_binding(), 3u));
    /* A pass that started 1ms before the write ended is not taken. */
    snap(NODE, &before, 10999u, 11500u);
    CHECK(holds(outputs_node_binding(), 3u));
    /* One that started as it ended is: the node read without S3. */
    snap(NODE, &before, 11000u, 12000u);
    CHECK(!holds(outputs_node_binding(), 3u));
    CHECK_EQ(outputs_node_read_state(), BIND_READ_OK);
    CHECK_EQ(outputs_node_binding()->proto, proto_named("SERVO PWM"));
    /* The same pass again changes nothing; a pass of pages no binding
     * describes is NOT MAPPED, and a stale snapshot NOT READ. */
    snap(NODE, &before, 11000u, 12000u);
    s_snap.out[LINK_OS_COUNT + LINK_OS_DRIVER] = (uint16_t)LINK_DRIVER_PWM;
    s_snap.at_ms = 13000u;
    outputs_node_set_snapshot(&s_snap, 13000u);
    CHECK_EQ(outputs_node_read_state(), BIND_READ_ODD);
    CHECK_STR_EQ(why_line(), "PINS DAMAGED: CLEAR ALL ON OUTPUTS, THEN SET THEM");
    CHECK(!outputs_node_tap(4u));
    s_snap.have_cfg = false;
    s_snap.at_ms = 14000u;
    outputs_node_set_snapshot(&s_snap, 14000u);
    CHECK_EQ(outputs_node_read_state(), BIND_READ_NONE);
    CHECK_STR_EQ(why_line(), "PINS NOT READ YET: CHECK THE LINK TO THE IOMCU");
}

TEST_CASE(a_board_3_node_takes_no_binding_and_says_why)
{
    setup();
    node_up((uint8_t)OUTBIND_BOARD_RSN);
    const outbind_t b3 = node_bind(OUTBIND_BOARD_RSN, false);
    snap(OUTBIND_BOARD_RSN, &b3, 10000u, 11000u);
    CHECK(outputs_node_available());
    press(seg(1));
    CHECK(outputs_node_shown());
    outputs_node_select(proto_named("SERVO PWM"));
    CHECK_STR_EQ(why_line(), "ONLY ON A SERVO NODE(9x), THIS IS BOARD 3: BIND ANOTHER");
    CHECK(!outputs_node_tap(4u));
    press(outputs_node_cell_rect(4u));
    CHECK_EQ(s_node_writes, 0);
    frame();
}

TEST_CASE(held_and_reserved_cells_name_their_holder)
{
    setup();
    /* S3 DSHOT300; port 1 of the node's PROG page on S4 with SERVO PWM,
     * port 2 on S5 parked (NONE), port 3 refused. */
    const outbind_t nb = node_bind(NODE, true);
    snap(NODE, &nb, 10000u, 11000u);
    s_snap.prog[LINK_PG_COUNT] = 3u;
    s_snap.prog[LINK_PG_REG(0u, LINK_PG_PIN)] =
        outbind_pins(NODE)[outbind_cell_index(NODE, 3u)].gpio;
    s_snap.prog[LINK_PG_FUNC(0u)] = (uint16_t)LINK_PG_FN_SERVO_PWM;
    s_snap.prog[LINK_PG_REG(1u, LINK_PG_PIN)] =
        outbind_pins(NODE)[outbind_cell_index(NODE, 4u)].gpio;
    s_snap.prog[LINK_PG_FUNC(1u)] = (uint16_t)LINK_PG_FN_NONE;
    s_snap.prog[LINK_PG_REG(2u, LINK_PG_PIN)] =
        outbind_pins(NODE)[outbind_cell_index(NODE, 5u)].gpio;
    s_snap.prog[LINK_PG_FLAGS] = LINK_PG_F_REFUSED(2u);
    s_snap.at_ms = 11500u;
    outputs_node_set_snapshot(&s_snap, 11500u);
    press(seg(1));
    outputs_node_select(proto_named("SERVO PWM"));
    char line[32];
    CHECK_EQ(outputs_node_cell(3u, line, sizeof line), OUTPUTS_CELL_HELD);
    CHECK_STR_EQ(line, "DSHOT300");
    CHECK(!outputs_node_tap(3u));
    CHECK_STR_EQ(why_line(), "S3 IS DSHOT300'S: PICK DSHOT300 TO UNTICK IT");
    CHECK_EQ(outputs_node_cell(4u, line, sizeof line), OUTPUTS_CELL_RESERVED);
    CHECK_STR_EQ(line, "PROG PORT 1");
    CHECK(!outputs_node_tap(4u));
    CHECK_STR_EQ(why_line(), "S4 IS PROG PORT 1'S: PICK PROG PORT TO UNTICK IT");
    /* A port without a function holds its pin as well. */
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_RESERVED);
    CHECK_STR_EQ(line, "PROG PORT 2");
    CHECK_EQ(outputs_node_cell(6u, line, sizeof line), OUTPUTS_CELL_FREE);
    CHECK_EQ(outputs_node_cell(1u, NULL, 0u), OUTPUTS_CELL_TICKED);
    CHECK_EQ(s_node_writes, 0);
    frame();
    /* OFF takes no pin. */
    outputs_node_select(0u);
    CHECK(!outputs_node_tap(6u));
    CHECK_STR_EQ(why_line(), "CHOOSE A PROTOCOL, THEN TAP PINS");
    outputs_node_select(OUTBIND_PROTOS);
    CHECK_EQ(outputs_node_binding()->proto, 0u);
}

/** @brief The node's PROG page read: port @p port on S@p k (0 none), with
 *         function @p fn, of @p count ports. */
static void prog_reads(uint16_t count, uint8_t port, unsigned k, uint16_t fn)
{
    s_snap.prog[LINK_PG_COUNT] = count;
    s_snap.prog[LINK_PG_REG(port, LINK_PG_PIN)] =
        k == 0u ? (uint16_t)LINK_PG_PIN_NONE
                : outbind_pins(NODE)[outbind_cell_index(NODE, (uint8_t)(k - 1u))]
                      .gpio;
    s_snap.prog[LINK_PG_FUNC(port)] = fn;
}

/** @brief The snapshot read whole again from after the last write. */
static void read_again(void)
{
    s_snap.from_ms = s_now + 10u;
    s_snap.at_ms = s_now + 900u;
    s_now = s_snap.at_ms;
    outputs_node_set_snapshot(&s_snap, s_now);
}

/** @brief The last job's result @p r. */
static void answer(outputs_result_t r)
{
    const rio_bind_res_t res = { s_job.seq, (uint8_t)r, RIO_BIND_SENT,
                                 LINK_BW_NONE, SRV_TUN_DONE, s_now };
    outputs_node_set_result(&res);
}

/** @brief The node view with two programming ports without a pin. */
static void on_prog_port(void)
{
    on_node_pwm();
    prog_reads(2u, 0u, 0u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    prog_reads(2u, 1u, 0u, (uint16_t)LINK_PG_FN_NONE);
    read_again();
    press(outputs_node_face_rect());
    press(outputs_node_row_rect((int)OUTBIND_LIST_ROWS));
    CHECK(!view()->covered());
}

/* PROG PORT is the list's last row.  A tap gives an output's pin to the
 * first programming port without one, a tap on a ticked cell frees it, one
 * with FUNC NONE gets SERVO PWM; a pin a protocol holds and a third pin on
 * two ports say why not. */
TEST_CASE(prog_port_binds_and_frees_a_programming_port)
{
    on_prog_port();
    char line[32];
    CHECK_EQ(outputs_node_cell(1u, line, sizeof line), OUTPUTS_CELL_HELD);
    CHECK_STR_EQ(line, "SERVO PWM");
    CHECK(!outputs_node_tap(1u));
    CHECK_STR_EQ(why_line(), "S1 IS SERVO PWM'S: PICK SERVO PWM TO UNTICK IT");
    CHECK_EQ(s_node_writes, 0);
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_FREE);
    CHECK(outputs_node_tap(5u));
    CHECK_EQ(s_node_writes, 1);
    CHECK_EQ(s_job.kind, RIO_BIND_PORT_ON);
    CHECK_EQ(s_job.port, 0u);
    CHECK_EQ(s_job.gpio, 22u);
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_TICKED);
    CHECK_STR_EQ(line, "PROG PORT 1");
    CHECK(!outputs_node_tap(6u));               /* its result comes first */
    answer(OUTPUTS_OK);
    prog_reads(2u, 0u, 5u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    prog_reads(2u, 1u, 9u, (uint16_t)LINK_PG_FN_NONE);
    read_again();
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_TICKED);
    /* Both ports have a pin. */
    CHECK(!outputs_node_tap(6u));
    CHECK_STR_EQ(why_line(), "ALL 2 PROG PORTS HAVE A PIN: UNTICK ONE");
    /* The one without a function gets SERVO PWM on its own pin. */
    CHECK_EQ(outputs_node_cell(9u, line, sizeof line), OUTPUTS_CELL_HELD);
    CHECK_STR_EQ(line, "PROG PORT 2");
    CHECK(outputs_node_tap(9u));
    CHECK_EQ(s_job.kind, RIO_BIND_PORT_ON);
    CHECK_EQ(s_job.port, 1u);
    CHECK_EQ(s_job.gpio, 32u);
    answer(OUTPUTS_REFUSED);                    /* nothing assumed */
    CHECK_EQ(outputs_node_result(), OUTPUTS_REFUSED);
    CHECK_EQ(outputs_node_cell(9u, line, sizeof line), OUTPUTS_CELL_HELD);
    frame();
    /* Unticked. */
    read_again();
    CHECK(outputs_node_tap(5u));
    CHECK_EQ(s_job.kind, RIO_BIND_PORT_OFF);
    CHECK_EQ(s_job.port, 0u);
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_FREE);
    /* Lost: the port as last read. */
    answer(OUTPUTS_NO_LINK);
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_TICKED);
    /* A protocol picked again: the ports' pins are not its. */
    read_again();
    outputs_node_select(proto_named("SERVO PWM"));
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_RESERVED);
    CHECK_EQ(outputs_node_cell(1u, line, sizeof line), OUTPUTS_CELL_TICKED);
}

/* The panel takes no job: the port's pin is not shown given, nor a slot's
 * given up.  A held cell's reason goes once its port is free, and a node
 * whose PROG page was not read shows no port. */
TEST_CASE(a_port_write_not_taken_changes_nothing)
{
    on_prog_port();
    char line[32];
    frame();                                    /* cells free to a port */
    s_take = false;
    CHECK(!outputs_node_tap(5u));
    CHECK_STR_EQ(why_line(), "NOT SENT, THE NODE IS BUSY OR AWAY: TAP AGAIN");
    CHECK(!outputs_node_writing());
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_FREE);
    outputs_node_select(proto_named("SERVO PWM"));
    CHECK(!outputs_node_tap(1u));               /* an untick, not sent */
    CHECK_EQ(outputs_node_cell(1u, line, sizeof line), OUTPUTS_CELL_TICKED);
    s_take = true;
    CHECK_EQ(s_node_writes, 0);
    /* Both ports hold a pin: the free cells take none. */
    prog_reads(2u, 0u, 5u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    prog_reads(2u, 1u, 9u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    read_again();
    CHECK(!outputs_node_tap(5u));
    CHECK_STR_EQ(why_line(), "S5 IS PROG PORT 1'S: PICK PROG PORT TO UNTICK IT");
    prog_reads(2u, 0u, 0u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    read_again();
    CHECK(strstr(why_line(), "PROG PORT") == NULL);  /* freed since */
    prog_reads(2u, 0u, 5u, (uint16_t)LINK_PG_FN_SERVO_PWM);
    read_again();
    outputs_node_select_port();
    frame();
    s_snap.have_prog = false;
    read_again();
    CHECK_EQ(outputs_node_cell(5u, line, sizeof line), OUTPUTS_CELL_FREE);
    CHECK(!outputs_node_tap(5u));
    CHECK_EQ(s_node_writes, 0);
}

/* The open list with PROG PORT picked marks its row and no protocol's. */
TEST_CASE(the_open_list_marks_prog_port)
{
    on_prog_port();
    press(outputs_node_face_rect());
    CHECK(view()->covered());
    frame();
    press(outputs_node_row_rect(proto_named("SERVO PWM")));
    CHECK(!view()->covered());
    CHECK_EQ(outputs_node_cell(1u, NULL, 0u), OUTPUTS_CELL_TICKED);
}

/* While PASS-THROUGH drives an output its pin is its own: neither a
 * protocol nor PROG PORT takes it, and the line names SOURCE. */
TEST_CASE(an_output_whose_source_is_not_bench_takes_no_pin)
{
    on_prog_port();
    s_v.win_st = (uint8_t)SRV_WINS_ON;
    s_v.win_fresh = true;
    s_v.w.have_win = true;
    s_v.w.win.flags = RCNODE_SWF_PASS;
    s_v.w.win.src = (uint32_t)RCNODE_SSRC_BENCH << (2u * 5u);
    srvn_screen_set_view(&s_v, s_now);
    CHECK(!outputs_node_tap(5u));
    CHECK_STR_EQ(why_line(),
                 "S5'S SOURCE IS NOT BENCH: SET IT ON SERVO NODE'S CHANNELS");
    outputs_node_select(proto_named("SERVO PWM"));
    CHECK(!outputs_node_tap(5u));
    CHECK_STR_EQ(why_line(),
                 "S5'S SOURCE IS NOT BENCH: SET IT ON SERVO NODE'S CHANNELS");
    CHECK_EQ(s_node_writes, 0);
    CHECK(outputs_node_tap(6u));
    answer(OUTPUTS_OK);
}

TEST_CASE(the_port_tags_follow_the_nodes_frame)
{
    setup();
    gfx_color_t ink;
    s_v.f.fitted = 0x01FEu;              /* S1 has no switch */
    s_v.f.port_on = 0x0002u;             /* S2 on */
    s_v.f.tripped = 0x0004u;             /* S3 tripped */
    s_v.pw_fresh = true;
    s_v.pw.bec = 0x0008u;                /* S4 a BEC */
    push();
    CHECK_STR_EQ(outputs_node_port_tag(1u, &ink), "NO SWITCH");
    CHECK_STR_EQ(outputs_node_port_tag(2u, &ink), "ON");
    CHECK_EQ(ink, UI_WARN);              /* no rail behind it: amber */
    s_v.pw.state = LINK_PW_STATE_RUN;
    s_v.f.flags |= RCNODE_SF_RAIL;
    push();
    CHECK_STR_EQ(outputs_node_port_tag(2u, &ink), "ON");
    CHECK_EQ(ink, UI_DANGER);
    CHECK_STR_EQ(outputs_node_port_tag(3u, &ink), "CRIT 4.0A");
    CHECK_EQ(ink, UI_DANGER);
    CHECK_STR_EQ(outputs_node_port_tag(4u, &ink), "BEC");
    CHECK_STR_EQ(outputs_node_port_tag(5u, NULL), "PWR OFF");
    CHECK_STR_EQ(outputs_node_port_tag(0u, &ink), "--");
    CHECK_STR_EQ(outputs_node_port_tag(10u, NULL), "--");
    s_v.fresh = false;
    push();
    CHECK_STR_EQ(outputs_node_port_tag(2u, &ink), "--");
    CHECK_EQ(ink, UI_TEXT_DIM);
}

TEST_CASE(the_node_going_returns_to_the_bench)
{
    on_node_pwm();
    frame();
    /* The snapshot goes stale: the bench's view, the switch gone. */
    outputs_node_set_snapshot(&s_snap, s_snap.at_ms + 2500u);
    view()->tick(0.016f);
    CHECK(!outputs_node_shown());
    CHECK(!outputs_view_is_board());
    CHECK_EQ(outputs_node_read_state(), BIND_READ_NONE);
    frame();
    /* It answers again: offered, not shown until picked. */
    const outbind_t nb = node_bind(NODE, false);
    snap(NODE, &nb, 20000u, 21000u);
    CHECK(outputs_node_available());
    CHECK(!outputs_node_shown());
    CHECK_EQ(outputs_node_read_state(), BIND_READ_OK);
}

TEST_CASE(the_list_picks_a_protocol_and_home_closes_it)
{
    on_node_pwm();
    press(outputs_node_face_rect());
    CHECK(view()->covered());
    const uint8_t d = proto_named("DSHOT300");
    press(outputs_node_row_rect((int)d));
    CHECK(!view()->covered());
    CHECK_EQ(outputs_node_binding()->proto, d);
    /* Opened again, a press elsewhere closes it without a pick. */
    press(outputs_node_face_rect());
    press(gfx_rect_make(900, 400, 10, 10));
    CHECK(!view()->covered());
    CHECK_EQ(outputs_node_binding()->proto, d);
    /* Home closes it; with none open home leaves. */
    press(outputs_node_face_rect());
    frame();
    CHECK(view()->back());
    CHECK(!view()->covered());
    CHECK(!view()->back());
    /* A release that is not a tap picks nothing; a press on no cell is
     * nothing. */
    send(TOUCH_EVENT_DOWN, outputs_node_cell_rect(6u).x + 5,
         outputs_node_cell_rect(6u).y + 5);
    view()->cancel();
    send(TOUCH_EVENT_UP, outputs_node_cell_rect(6u).x + 5,
         outputs_node_cell_rect(6u).y + 5);
    send(TOUCH_EVENT_DOWN, 1000, 500);
    send(TOUCH_EVENT_UP, 1000, 500);
    CHECK_EQ(s_node_writes, 0);
    view()->leave();
}

TEST_CASE(the_node_view_draws_and_repaints_on_a_change)
{
    on_node_pwm();
    gfx_canvas_t c = { s_px, SCREEN_W, SCREEN_H, SCREEN_W,
                       { 0, 0, SCREEN_W, SCREEN_H } };
    view()->render(&c, 0);
    /* Nothing changed: the frame is left as drawn. */
    memset(s_px, 0, sizeof s_px);
    view()->render(&c, 0);
    CHECK_EQ(s_px[100], 0u);
    /* A port switched on: repainted, its ON plain without the rail and behind
     * the bolt with it. */
    const gfx_rect_t all = gfx_rect_make(0, 0, SCREEN_W, SCREEN_H);
    s_v.f.port_on = 0x0004u;
    push();
    view()->render(&c, 0);
    CHECK(s_px[100] != 0u);
    CHECK_EQ(bolts_in(&c, all), 0);
    s_v.f.flags |= RCNODE_SF_RAIL;
    push();
    view()->render(&c, 0);
    CHECK_EQ(bolts_in(&c, all), 1);
    /* Another frame buffer draws whole. */
    memset(s_px, 0, sizeof s_px);
    view()->render(&c, 1);
    CHECK(s_px[100] != 0u);
    memset(s_px, 0, sizeof s_px);
    view()->render(&c, -1);
    CHECK(s_px[100] != 0u);
    outputs_node_invalidate();
    view()->render(&c, 0);
    /* A write on its way reads WRITING under LAST WRITE. */
    CHECK(outputs_node_tap(3u));
    view()->render(&c, 0);
}

/*
 * MOTOR & ESC's TARGET sends the operator to the node's board: the entry
 * opens on it once; the next entry, and one while the node does not
 * answer, opens on the bench's.
 */
TEST_CASE(an_entry_asked_for_the_node_opens_on_it_once)
{
    setup();
    CHECK(!outputs_node_shown());
    outputs_node_open_on(true);
    view()->enter();
    CHECK(outputs_node_shown());
    view()->enter();
    CHECK(!outputs_node_shown());
    outputs_node_open_on(false);
    view()->enter();
    CHECK(!outputs_node_shown());
    /* The node gone: the bench's board, and the request is not kept. */
    outputs_node_open_on(true);
    outputs_node_set_snapshot(NULL, s_now);
    view()->enter();
    CHECK(!outputs_node_shown());
    const outbind_t nb = node_bind(NODE, false);
    snap(NODE, &nb, s_now, s_now + 1u);
    view()->enter();
    CHECK(!outputs_node_shown());
}

/*
 * MOTOR & ESC's endpoints write and a binding write never run on one
 * reading: a tap is refused while the other write is on its way, and a
 * snapshot pass counts for the other only from the binding write's end on.
 */
TEST_CASE(the_endpoints_write_and_a_binding_write_take_turns)
{
    on_node_pwm();
    CHECK(outputs_node_quiet_since(s_now));
    outputs_node_set_other(true);
    CHECK(!outputs_node_tap(3u));
    CHECK_EQ(s_node_writes, 0);
    CHECK_STR_EQ(why_line(), "WAIT: THE LAST WRITE IS ON ITS WAY");
    outputs_node_set_other(false);
    CHECK(outputs_node_tap(3u));
    CHECK_EQ(s_node_writes, 1);
    /* On its way: no pass is quiet. */
    CHECK(!outputs_node_quiet_since(s_now + 5000u));
    const uint32_t end = s_now + 300u;
    rio_bind_res_t ok = { 1u, OUTPUTS_OK, RIO_BIND_SENT, LINK_BW_NONE,
                          SRV_TUN_DONE, end };
    outputs_node_set_result(&ok);
    /* A pass that started 1ms before the end is not after it; at the end
     * it is. */
    CHECK(!outputs_node_quiet_since(end - 1u));
    CHECK(outputs_node_quiet_since(end));
    CHECK(outputs_node_quiet_since(end + 1u));
}

/* One press at a time, on a cell and on the switch: a second finger takes
 * neither over, and the first one's release acts on what it pressed. */
TEST_CASE(a_second_finger_leaves_the_press_of_the_node_view_alone)
{
    on_node_pwm();
    const gfx_rect_t c3 = outputs_node_cell_rect(3u);
    const gfx_rect_t c4 = outputs_node_cell_rect(4u);
    send_id(TOUCH_EVENT_DOWN, 1u, c3.x + 4, c3.y + 4);
    send_id(TOUCH_EVENT_DOWN, 2u, c4.x + 4, c4.y + 4);
    send_id(TOUCH_EVENT_UP, 2u, c4.x + 4, c4.y + 4);
    CHECK_EQ(s_node_writes, 0);
    send_id(TOUCH_EVENT_UP, 1u, c3.x + 4, c3.y + 4);
    CHECK_EQ(s_node_writes, 1);
    CHECK(holds(&s_job.bind, 3u) && !holds(&s_job.bind, 4u));

    const gfx_rect_t s0 = seg(0), s1 = seg(1);
    send_id(TOUCH_EVENT_DOWN, 1u, s0.x + 4, s0.y + 4);
    send_id(TOUCH_EVENT_DOWN, 2u, s1.x + 4, s1.y + 4);
    send_id(TOUCH_EVENT_UP, 2u, s1.x + 4, s1.y + 4);
    CHECK(outputs_node_shown());
    send_id(TOUCH_EVENT_UP, 1u, s0.x + 4, s0.y + 4);
    CHECK(!outputs_node_shown());
}

int main(void)
{
    RUN(the_endpoints_write_and_a_binding_write_take_turns);
    RUN(an_entry_asked_for_the_node_opens_on_it_once);
    RUN(the_switch_is_hidden_without_a_node_that_answers);
    RUN(the_switch_counts_each_boards_pins_and_picks_the_board);
    RUN(the_switch_stands_in_the_board_views_column_and_moves_its_foot);
    RUN(a_node_tap_writes_the_node_and_a_bench_tap_the_bench);
    RUN(a_tap_is_refused_while_armed_in_a_session_and_while_writing);
    RUN(a_write_lost_or_refused_leaves_nothing_assumed_bound);
    RUN(a_refused_write_keeps_the_write_before_it);
    RUN(a_write_keeps_the_node_view_while_it_holds_the_tunnel);
    RUN(a_routine_reading_keeps_a_press_on_a_cell);
    RUN(a_slow_healthy_write_is_not_cut);
    RUN(a_reading_is_taken_only_from_a_pass_after_the_write);
    RUN(a_board_3_node_takes_no_binding_and_says_why);
    RUN(held_and_reserved_cells_name_their_holder);
    RUN(prog_port_binds_and_frees_a_programming_port);
    RUN(a_port_write_not_taken_changes_nothing);
    RUN(the_open_list_marks_prog_port);
    RUN(an_output_whose_source_is_not_bench_takes_no_pin);
    RUN(the_port_tags_follow_the_nodes_frame);
    RUN(the_node_going_returns_to_the_bench);
    RUN(the_list_picks_a_protocol_and_home_closes_it);
    RUN(the_node_view_draws_and_repaints_on_a_change);
    RUN(a_second_finger_leaves_the_press_of_the_node_view_alone);
    return test_summary("outputs_node");
}
