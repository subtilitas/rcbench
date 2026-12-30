/**
 * @file
 * @brief OUTPUTS on a board that solders its pins, the rbmod carrier.
 *
 * Cases:
 * - the_grid_is_j2_1_to_j2_4_named_by_their_place
 * - a_tap_gives_a_servo_output_the_protocol
 * - a_throttle_beside_a_surface_on_slice_2_is_refused_by_name
 * - a_prog_port_entry_names_its_pin_and_offers_nothing
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "outputs_screen_rig.h"

#include "port_name.h"
#include "ui_board.h"
#include "rbmod_told.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/* The carrier's binding with nothing bound, as a read hands it over. */
static void fresh_carrier(void)
{
    fresh();
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    outputs_screen_set_binding(&b);
    ui_board_set(RBMOD);
    rbmod_told();
}

/* Center of the grid cell at position @p pos (J2-1 is 0). */
static void cell_at_pos(int pos, int *x, int *y)
{
    const int col = pos / OU_GRID_ROWS, row = pos % OU_GRID_ROWS;
    *x = OU_GRID_X + col * (OU_CELL_W + OU_CELL_GAP) + OU_CELL_W / 2;
    *y = OU_GRID_Y + row * (OU_CELL_H + OU_ROW_GAP) + OU_CELL_H / 2;
}

static void tap_pos(int pos)
{
    int x, y;
    cell_at_pos(pos, &x, &y);
    tap(x, y);
}

static uint8_t at(uint8_t gpio) { return outbind_index_of(RBMOD, gpio); }

/* The screen drawn into a canvas with guards: every pixel painted, none
 * outside it. */
static void draw_guarded(void)
{
    static gfx_color_t px[GUARD_CANVAS_PIXELS(RIG_W, RIG_H)];
    guard_canvas_t g;
    gfx_canvas_t c;
    guard_canvas_init(&g, &c, px, RIG_W, RIG_H);
    outputs_screen_invalidate();
    scr()->render(&c, 0);
    CHECK_EQ(guard_canvas_touched(&g), 0u);
    CHECK_EQ(guard_canvas_unpainted(&g), 0u);
}

TEST_CASE(the_grid_is_j2_1_to_j2_4_named_by_their_place)
{
    fresh_carrier();
    char label[32];
    CHECK_EQ(outputs_screen_cell(at(2u), label, sizeof(label)),
             OUTPUTS_CELL_FREE);
    CHECK_STR_EQ(label, "GPIO 2");
    CHECK_EQ(outputs_screen_cell(at(1u), label, sizeof(label)),
             OUTPUTS_CELL_FREE);
    CHECK_STR_EQ(label, "GPIO 1");
    char name[8];
    /* Each name is its connector and position: J2-n and J1-n. */
    static const uint8_t k_out[4]  = { 1u, 2u, 4u, 5u };
    static const uint8_t k_prog[4] = { 15u, 14u, 13u, 0u };
    for (unsigned n = 0; n < 4u; ++n) {
        char want[8];
        CHECK(port_name_place(RBMOD, k_out[n], name, sizeof(name)));
        snprintf(want, sizeof(want), "J2-%u", n + 1u);
        CHECK_STR_EQ(name, want);
        CHECK(port_name_place(RBMOD, k_prog[n], name, sizeof(name)));
        snprintf(want, sizeof(want), "J1-%u", n + 1u);
        CHECK_STR_EQ(name, want);
    }
    CHECK(!port_name_place(RBMOD, 22u, name, sizeof(name)));
    CHECK_STR_EQ(name, "");
    CHECK(!port_name_place(OUTBIND_BOARD_PICO_HEADER, 2u, name,
                           sizeof(name)));
    CHECK(!port_name_place(RBMOD, 2u, NULL, 8u));
    /* Drawn whole, and nothing outside the canvas. */
    draw_guarded();
}

TEST_CASE(a_tap_gives_a_servo_output_the_protocol)
{
    fresh_carrier();
    choose_named("SERVO PWM");
    tap_pos(3);                      /* J2-4, GP5 */
    tap_pos(0);                      /* J2-1, GP1 */
    CHECK_EQ(s_applied, 2);
    const uint8_t g = (uint8_t)proto_row("SERVO PWM");
    CHECK_EQ(s_last.pins[g], ((uint32_t)1u << at(5u)) | ((uint32_t)1u << at(1u)));
    uint16_t regs[LINK_OS_COUNT];
    CHECK_EQ(outbind_to_slots(&s_last, regs), 2u);
    CHECK_EQ(regs[LINK_OS_PIN], 5u);
    CHECK_EQ(regs[LINK_OS_STRIDE + LINK_OS_PIN], 1u);
    /* A tap past the fourth cell is no cell. */
    tap_pos(4);
    CHECK_EQ(s_applied, 2);
    /* The four outputs are all a protocol can have here. */
    tap_pos(1);
    tap_pos(2);
    CHECK_EQ(s_applied, 4);
    CHECK_STR_EQ(reason(), "SERVO PWM USES 4 PINS");
}

TEST_CASE(a_throttle_beside_a_surface_on_slice_2_is_refused_by_name)
{
    fresh_carrier();
    choose_named("SERVO PWM");
    tap_pos(2);                      /* J2-3, GP4 */
    CHECK_EQ(s_applied, 1);
    choose_named("MOTOR PWM");
    char label[32];
    CHECK_EQ(outputs_screen_cell(at(5u), label, sizeof(label)),
             OUTPUTS_CELL_HELD);
    CHECK_STR_EQ(label, "SLICE OF J2-3");
    tap_pos(3);                      /* J2-4, GP5 */
    CHECK_EQ(s_applied, 1);
    CHECK_STR_EQ(reason(), "J2-4 GPIO 5: SAME PWM SLICE AS J2-3 GPIO 4");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(reason(),
                 "J2-4 GPIO 5: GLEICHER PWM-SLICE WIE J2-3 GPIO 4");
    ui_text_set_language(UI_LANG_EN);
    /* J2-2 is another slice: taken. */
    tap_pos(1);
    CHECK_EQ(s_applied, 2);
}

TEST_CASE(a_prog_port_entry_names_its_pin_and_offers_nothing)
{
    fresh_carrier();
    static const uint8_t pins[4] = { 0u, 13u, 14u, 15u };
    outputs_screen_set_prog_ports(4u, pins);
    port_view_t v;
    port_view_unknown(&v);
    v.count = 4u;
    v.has_func = true;
    for (unsigned n = 0; n < 4u; ++n) {
        v.pin[n]  = pins[n];
        v.func[n] = (uint8_t)LINK_PG_FN_NONE;
    }
    port_view_set(&v);
    tap(OU_COL_X + OU_COL_W / 2, OU_DD_Y + OU_DD_H / 2);
    tap(OU_POP_X(1), OU_POP_ROW_Y(1));       /* J1-2, PROG PORT 3 */
    CHECK_EQ(outputs_screen_port_shown(), 2);
    /* An IOmcu older than 4.48 numbers its ports otherwise or holds FUNC
     * at NONE: no tester rows. */
    CHECK_STR_EQ(reason(), "PIN FIXED. UPDATE THE IOMCU (4.48) TO USE THE TESTER");
    /* PIN takes no tap: the screen stays. */
    tap(OU_COL_X + 40, OU_PIN_Y);
    CHECK_EQ(outputs_screen_port_shown(), 2);
    draw_guarded();

    /* Back on the module the entry is the module's again. */
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    CHECK(strcmp(reason(), "PIN FIXED. UPDATE THE IOMCU (4.48) TO USE THE TESTER")
          != 0);
    port_view_unknown(&v);
    port_view_set(&v);
    outputs_screen_set_prog_ports(OUTPUTS_PORTS_UNKNOWN, NULL);
}

int main(void)
{
    RUN(the_grid_is_j2_1_to_j2_4_named_by_their_place);
    RUN(a_tap_gives_a_servo_output_the_protocol);
    RUN(a_throttle_beside_a_surface_on_slice_2_is_refused_by_name);
    RUN(a_prog_port_entry_names_its_pin_and_offers_nothing);
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    return test_summary("outputs_screen_carrier");
}
