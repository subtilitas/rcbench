/**
 * @file
 * @brief OUTPUTS' views of a pin another protocol holds for
 *        tools/render_ui.py (render_outputs.h).
 *
 * outputs-take: the RP2350-CAN with its drawing, SERVO PWM on GPIO 0 to 2
 * and DSHOT600 on GPIO 6 and 7, SERVO PWM picked and GPIO 7 tapped: the
 * card over the board, DSHOT600 keeping 1 pin and CH4 becoming a servo
 * channel.  outputs-take-last: SERVO PWM on GPIO 28 alone, DSHOT600 BIDIR
 * picked and GPIO 28 tapped: SERVO PWM keeps no pin, CH0 becomes a motor
 * channel, the longest names on the card.  outputs-take-why: SENSORS and
 * PD MINI wired as on outputs-iface, SERVO PWM picked and GPIO 16 tapped:
 * no card, the reason names SENSORS.  outputs-grid-take: a board with
 * neither a shape nor a drawing, SERVO PWM on GPIO 0 to 2 and DSHOT300 on
 * GPIO 4 to 6, GPIO 5 tapped: the card over the grid's two right columns.
 * outputs-rbmod-take: the rbmod carrier as outputs-rbmod poses it,
 * DSHOT300 picked and J2-3 tapped.
 *
 * With a servo node on board 4 (rsn9), protocol 4.46, ON and linked, its
 * IOmcu answering: S1 and S2 SERVO PWM, S3 DSHOT300, programming port 1
 * on S7; S1 and S2 powered, S3 to S7 off, S8 a BEC, S9 without a switch.
 * outputs-node-board: outputs as posed, the switch at the IN USE column's
 * foot.  outputs-node-grid: outputs-grid with the switch in its left
 * column.  outputs-node: SERVO NODE, SERVO PWM picked and S4 tapped,
 * written.  outputs-node-port: PROG PORT picked, S7 its port 1's, S4 tapped,
 * written.  outputs-node-refused: DSHOT600 picked and S5 tapped, refused
 * for want of a PIO block.  outputs-node-b3: a board 3 node, its cells grey
 * and the reason.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_outputs.h"

#include <string.h>

#include "link_pages_bind.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pins.h"
#include "link_pages_prog.h"
#include "link_pages_rx.h"
#include "out_bind.h"
#include "outputs_node.h"
#include "outputs_pages.h"
#include "outputs_screen.h"
#include "outputs_spots.h"
#include "picker_screen.h"
#include "rx_pass_map.h"
#include "settings.h"
#include "settings_sensors.h"
#include "srv_node.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "wireless_srv.h"
#include "../../shared/ui/node_link/outputs_node_test.h"
#include "../../shared/ui/outputs/outputs_screen_test.h"
#include "../../shared/ui/outputs/picker_screen_test.h"

/** @brief The drawing the IOmcu serves for the RP2350-CAN. */
extern const uint8_t  board_drawing_rp2350_can[];
extern const uint32_t board_drawing_rp2350_can_bytes; /**< its size */

/**
 * @brief A tap at (@p x, @p y) of the body, through the router.
 * @param x the column
 * @param y the row under the band
 */
static void tap(int x, int y)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)x,
                                   .y = (int16_t)(UI_BAND_H + y),
                                   .strength = 40 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/**
 * @brief Protocol @p name's index in the catalogue.
 * @param name the name
 * @return the index, OFF for none
 */
static uint8_t proto(const char *name)
{
    for (uint8_t i = 0; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(outbind_protos()[i].name, name) == 0) {
            return i;
        }
    }
    return 0u;
}

/**
 * @brief Bind GPIO @p gpio of board @p board to protocol @p name.
 * @param b     the binding
 * @param board the board
 * @param name  the protocol
 * @param gpio  the pin
 */
static void bind(outbind_t *b, uint16_t board, const char *name, uint8_t gpio)
{
    outbind_set_proto(b, proto(name));
    (void)outbind_toggle(b, outbind_index_of(board, gpio));
}

/**
 * @brief Both views hold @p b, @p picked selected, the board view
 *        following.
 * @param b      the binding
 * @param picked the protocol selected
 */
static void show(outbind_t *b, const char *picked)
{
    outbind_set_proto(b, proto(picked));
    outputs_screen_set_binding(b);
    picker_screen_set_binding(b);
    outputs_screen_select(proto(picked));
    picker_screen_follow(outputs_screen_binding()->proto,
                         outputs_screen_editable());
    ui_router_tick(0.0f);
}

/**
 * @brief A tap on GPIO @p gpio's key on the board view.
 * @param board the board
 * @param gpio  the pin
 */
static void tap_key(uint16_t board, uint8_t gpio)
{
    gfx_rect_t k;
    if (picker_screen_button_rect(outbind_index_of(board, gpio), &k)) {
        tap(k.x + k.w / 2, k.y + k.h / 2);
    }
}

/**
 * @brief The board views: the RP2350-CAN with its drawing.
 * @param view the view's name
 */
static void board_views(const char *view)
{
    const uint16_t brd = OUTBIND_BOARD_PICO_HEADER;
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, brd);
    static const uint8_t none[LINK_PG_PORTS_MAX] = { 0xFFu, 0xFFu, 0xFFu,
                                                     0xFFu };
    picker_screen_set_prog_ports(0u, none);
    if (strcmp(view, "outputs-take-last") == 0) {
        bind(&b, brd, "SERVO PWM", 28u);
        show(&b, "DSHOT600 BIDIR");
    } else {
        for (uint8_t g = 0; g < 3u; ++g) {
            bind(&b, brd, "SERVO PWM", g);
        }
        bind(&b, brd, "DSHOT600", 6u);
        bind(&b, brd, "DSHOT600", 7u);
        show(&b, "SERVO PWM");
    }
    (void)picker_screen_set_drawing(board_drawing_rp2350_can,
                                    board_drawing_rp2350_can_bytes, NULL);
    if (strcmp(view, "outputs-take-why") == 0) {
        settings_set(SET_INA228_EN, 1.0f);
        settings_set(SET_INA_FIT(0), 1.0f);
        settings_set(SET_SENSE_SDA, 16.0f);
        settings_set(SET_PDMINI_EN, 1.0f);
        settings_set(SET_PDMINI_RX, 18.0f);
        settings_set(SET_PDMINI_TX, 19.0f);
        settings_set(SET_TONE_EN, 1.0f);
        ui_router_tick(0.0f);
        tap_key(brd, 16u);
        return;
    }
    tap_key(brd, strcmp(view, "outputs-take-last") == 0 ? 28u : 7u);
}

/**
 * @brief The grid of a board with neither a shape nor a drawing.
 * @param take true taps GPIO 5, held by DSHOT300
 */
static void grid_view(bool take)
{
    const uint16_t learned = 4242u;
    uint16_t cat[LINK_CAT_COUNT] = { 0 };
    for (unsigned i = 0; i < 12u && i < LINK_CAT_COUNT; ++i) {
        cat[i] = LINK_CAT_OF(i, i + 1u, LINK_PIN_FREE);
    }
    (void)outbind_learn_board(learned, cat);
    outbind_t g;
    outbind_init(&g);
    outbind_set_board(&g, learned);
    for (uint8_t i = 0; i < 3u; ++i) {
        bind(&g, learned, "SERVO PWM", i);
    }
    for (uint8_t i = 4; i < 7u; ++i) {
        bind(&g, learned, "DSHOT300", i);
    }
    show(&g, "SERVO PWM");
    if (take) {
        tap(OU_CELL_X(5) + 60, OU_CELL_Y(5) + 30);
    }
}

/** @brief The node's IOmcu as the snapshot holds it. */
static rio_snap_t s_snap;

/** @brief A node job taken and left on its way. */
static rio_bind_job_t s_job;

/**
 * @brief The node's apply hook: keeps the job.
 * @param job the job
 * @return true
 */
static bool node_post(const rio_bind_job_t *job)
{
    s_job = *job;
    return true;
}

/**
 * @brief The servo node ON, linked and answering as the file's comment
 *        says, on IOmcu board @p board.
 * @param board 3 or 4
 */
static void node_up(uint16_t board)
{
    settings_set(SET_SNODE_EN, 1.0f);
    static srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.link = (uint8_t)SRV_LINK_UP;
    v.fresh = true;
    v.f.board = (uint8_t)board;
    v.f.fitted = 0x00FFu;
    v.f.port_on = 0x0003u;
    v.pw_fresh = true;
    v.pw.bec = 0x0080u;
    wireless_pane_set_srv(&v);
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, board);
    outbind_set_proto(&b, proto("SERVO PWM"));
    (void)outbind_toggle(&b, outbind_cell_index(board, 0u));
    (void)outbind_toggle(&b, outbind_cell_index(board, 1u));
    outbind_set_proto(&b, proto("DSHOT300"));
    (void)outbind_toggle(&b, outbind_cell_index(board, 2u));
    memset(&s_snap, 0, sizeof(s_snap));
    s_snap.gen = 1u;
    s_snap.have_id = s_snap.have_cat = s_snap.have_out = true;
    s_snap.have_cfg = s_snap.have_prog = true;
    s_snap.id[LINK_ID_PROTOCOL_MAJOR] = 4u;
    s_snap.id[LINK_ID_PROTOCOL_MINOR] = 46u;
    s_snap.id[LINK_ID_HARDWARE] = board;
    (void)outbind_to_slots(&b, s_snap.out);
    outputs_slots_defaults(&s_snap.out[LINK_OS_COUNT]);
    outbind_to_chan_cfg(&b, s_snap.cfg, 1000u, 2000u);
    outputs_chan_cfg_defaults(&s_snap.cfg[LINK_CC_COUNT]);
    s_snap.prog[LINK_PG_COUNT] = 1u;
    s_snap.prog[LINK_PG_REG(0u, LINK_PG_PIN)] =
        outbind_pins(board)[outbind_cell_index(board, 6u)].gpio;
    s_snap.complete = true;
    s_snap.from_ms = 1000u;
    s_snap.at_ms = 1500u;
    outputs_node_set_apply(node_post);
    outputs_node_set_snapshot(&s_snap, 1600u);
    ui_router_tick(0.0f);
}

/**
 * @brief SERVO NODE picked on the switch, protocol @p picked selected and
 *        S @p k tapped, its write ended @p result for cause @p why.
 * @param picked the protocol; NULL PROG PORT
 * @param k      the cell, 0 for none
 * @param result the write's result
 * @param why    its cause
 */
static void node_view(const char *picked, unsigned k, outputs_result_t result,
                      uint8_t why)
{
    outputs_node_show(true);
    if (picked != NULL) {
        outputs_node_select(proto(picked));
    } else {
        outputs_node_select_port();
    }
    ui_router_tick(0.0f);
    if (k == 0u) {
        return;
    }
    const gfx_rect_t r = outputs_node_cell_rect(k);
    tap(r.x + r.w / 2, r.y + r.h / 2);
    const rio_bind_res_t res = { s_job.seq, (uint8_t)result,
                                 (uint8_t)RIO_BIND_SENT, why,
                                 (uint8_t)SRV_TUN_DONE, 1700u };
    outputs_node_set_result(&res);
    ui_router_tick(0.0f);
}

/**
 * @brief The node's views; see the file's comment.
 * @param view the view's name
 * @return true when @p view is one of these
 */
static bool node_views(const char *view)
{
    if (strcmp(view, "outputs-node-board") == 0) {
        node_up(OUTBIND_BOARD_RSN9);
    } else if (strcmp(view, "outputs-node-grid") == 0) {
        grid_view(false);
        node_up(OUTBIND_BOARD_RSN9);
    } else if (strcmp(view, "outputs-node") == 0) {
        node_up(OUTBIND_BOARD_RSN9);
        node_view("SERVO PWM", 4u, OUTPUTS_OK, (uint8_t)LINK_BW_NONE);
    } else if (strcmp(view, "outputs-node-port") == 0) {
        node_up(OUTBIND_BOARD_RSN9);
        s_snap.prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
        for (uint8_t p = 1u; p < LINK_PG_PORTS_MAX; ++p) {
            s_snap.prog[LINK_PG_REG(p, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        }
        s_snap.from_ms = 1600u;         /* a later reading */
        s_snap.at_ms = 1650u;
        outputs_node_set_snapshot(&s_snap, 1650u);
        node_view(NULL, 4u, OUTPUTS_OK, (uint8_t)LINK_BW_NONE);
    } else if (strcmp(view, "outputs-node-refused") == 0) {
        node_up(OUTBIND_BOARD_RSN9);
        node_view("DSHOT600", 5u, OUTPUTS_REFUSED, (uint8_t)LINK_BW_SILICON);
    } else if (strcmp(view, "outputs-node-b3") == 0) {
        node_up(OUTBIND_BOARD_RSN);
        node_view("SERVO PWM", 0u, OUTPUTS_IDLE, (uint8_t)LINK_BW_NONE);
    } else {
        return false;
    }
    return true;
}

/**
 * @brief The copy views: an S.BUS line on GPIO 0, COPY S.BUS picked with GPIO
 *        2 on channel 3 and GPIO 6 on channel 7, and GPIO 5 ticked: its
 *        channel list over the pins.
 * @param board true for the RP2350-CAN's board view, false for the grid of a
 *        board with neither a shape nor a drawing
 */
static void copy_view(bool board)
{
    outbind_set_sbus(true);
    const uint16_t brd = board ? (uint16_t)OUTBIND_BOARD_PICO_HEADER : 4242u;
    if (!board) {
        uint16_t cat[LINK_CAT_COUNT] = { 0 };
        for (unsigned i = 0; i < 12u && i < LINK_CAT_COUNT; ++i) {
            cat[i] = LINK_CAT_OF(i, i + 1u, LINK_PIN_FREE);
        }
        (void)outbind_learn_board(brd, cat);
    }
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, brd);
    static const uint8_t none[LINK_PG_PORTS_MAX] = { 0xFFu, 0xFFu, 0xFFu,
                                                     0xFFu };
    picker_screen_set_prog_ports(0u, none);
    bind(&b, brd, "S.BUS", 0u);
    bind(&b, brd, "COPY S.BUS", 2u);
    (void)outbind_set_copy_ch(&b, outbind_index_of(brd, 2u), 3u);
    bind(&b, brd, "COPY S.BUS", 6u);
    (void)outbind_set_copy_ch(&b, outbind_index_of(brd, 6u), 7u);
    show(&b, "COPY S.BUS");
    if (board) {
        (void)picker_screen_set_drawing(board_drawing_rp2350_can,
                                        board_drawing_rp2350_can_bytes, NULL);
        ui_router_tick(0.0f);
        tap_key(brd, 5u);
    } else {
        tap(OU_CELL_X(5) + 60, OU_CELL_Y(5) + 30);
    }
}

bool render_outputs_pose(const char *view)
{
    if (strcmp(view, "outputs-copy") == 0
        || strcmp(view, "outputs-grid-copy") == 0) {
        copy_view(strcmp(view, "outputs-copy") == 0);
        return true;
    }
    if (node_views(view)) {
        return true;
    }
    if (strcmp(view, "outputs-take") == 0
        || strcmp(view, "outputs-take-last") == 0
        || strcmp(view, "outputs-take-why") == 0) {
        board_views(view);
        return true;
    }
    if (strcmp(view, "outputs-grid-take") == 0) {
        grid_view(true);
        return true;
    }
    if (strcmp(view, "outputs-rbmod-take") == 0) {
        /* The carrier as outputs-rbmod: DSHOT300 picked, J2-3 tapped. */
        outputs_screen_select(proto("DSHOT300"));
        ui_router_tick(0.0f);
        tap(OU_CELL_X(2) + 60, OU_CELL_Y(2) + 30);
        return true;
    }
    if (strcmp(view, "outputs-rbmod-rx") == 0) {
        /* The carrier in the overview: the second output follows receiver
         * channel 5 reversed; the first is tapped for its list. */
        outputs_screen_select(0u);
        ui_router_tick(0.0f);
        (void)rxp_map_set(1u, (uint16_t)(5u | LINK_RP_MAP_REVERSE));
        tap(OU_CELL_X(1) + 60, OU_CELL_Y(1) + 30);
        return true;
    }
    return false;
}
