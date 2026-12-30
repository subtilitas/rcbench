/**
 * @file
 * @brief PLANE's list of ports (plane_pop.c): every name of a position whole
 *        in a node's two columns and in the bench's one, and the reason a
 *        port gives no pulse under the name.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_int.h"
#include "../../shared/ui/plane/plane_screen_test.h"
#include "../../shared/ui/servo_run/servo_ready_int.h"

#include "link_pages_prog.h"
#include "prog_choice.h"
#include "port_picks.h"

/* Pixels of one colour in a rectangle of the body. */
static unsigned ink_in(gfx_rect_t r, int dy, gfx_color_t ink)
{
    unsigned n = 0u;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += (g_fb[(y + dy) * UI_PANEL_W + x] == ink) ? 1u : 0u;
        }
    }
    return n;
}

/* Every name a place of a plane can have stands whole in a node's list of
 * ports, in English and German. */
TEST_CASE(the_ports_of_a_node_name_their_servos_whole)
{
    static const ui_text_id_t k_kind[] = {
        TX_PL_K_AILERON, TX_PL_K_FLAP, TX_PL_K_AIRBRAKE, TX_PL_K_ELEVON,
        TX_PL_K_VTAIL, TX_PL_K_ELEVATOR, TX_PL_K_RUDDER,
    };
    static const ui_text_id_t k_side[] = { TX_PL_LEFT, TX_PL_RIGHT };
    static const ui_text_id_t k_which[] = { TX_PL_OUTER, TX_PL_INNER };
    char top[40], low[40], name[64], got[96];
    for (int de = 0; de < 2; ++de) {
        ui_text_set_language(de != 0 ? UI_LANG_DE : UI_LANG_EN);
        for (size_t i = 0u; i < 4u * sizeof(k_kind) / sizeof(k_kind[0]); ++i) {
            const char *side = ui_tr(k_side[i % 2u]);
            const char *kind = ui_tr(k_kind[i / 4u]);
            (void)snprintf(name, sizeof(name), "%s %s%s%s", kind, side,
                           i % 4u < 2u ? "" : " ",
                           i % 4u < 2u ? "" : ui_tr(k_which[(i / 2u) % 2u]));
            CHECK_EQ(pl_pop_lines(name, true, top, low, sizeof(top)), 2);
            CHECK(gfx_text_cells(top) <= PL_POP_BESIDE);
            CHECK(gfx_text_cells(low) <= PL_POP_CELLS);
            (void)snprintf(got, sizeof(got), "%s%s%s", top,
                           low[0] != '\0' ? " " : "", low);
            CHECK_STR_EQ(got, name);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    /* One line under the port where every name of the list fits it, and
     * where a first word has no room beside the port. */
    CHECK_EQ(pl_pop_lines("AILERON LEFT", false, top, low, sizeof(top)), 1);
    CHECK_STR_EQ(top, "");
    CHECK_STR_EQ(low, "AILERON LEFT");
    CHECK_EQ(pl_pop_lines("TAUMELSCHEIBE 1", true, top, low, sizeof(top)), 1);
    CHECK_STR_EQ(low, "TAUMELSCHEIBE 1");
    CHECK_EQ(pl_pop_lines("FLAP 1", true, top, low, sizeof(top)), 2);
    CHECK_STR_EQ(top, "FLAP 1");
    CHECK_STR_EQ(low, "");
}

/* A node's 9 ports in two columns.  In English AILERON RIGHT fits the line
 * under S2 and nothing stands beside the port; QUERRUDER RECHTS does not, and
 * its first word stands there. */
TEST_CASE(a_name_too_long_for_its_column_starts_beside_the_port)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    plane_t *p = plane_ctl_edit();
    p->target = (uint8_t)PLANE_ON_NODE;
    CHECK_EQ(plane_set_port(p, PLANE_K_AILERON_R1, 2u, NULL), PLANE_OK);
    plane_ctl_edited();
    tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
    tap(PLANE_C_PORT, 0);
    CHECK_EQ(pl_pop_cols(), 2);
    const gfx_rect_t r = plane_screen_part(PLANE_C_POP_ROW, 2);
    const gfx_rect_t beside = gfx_rect_make(r.x + 12 + PL_POP_NAME_DX, r.y,
                                            8 * PL_POP_BESIDE, r.h / 2);
    draw();
    CHECK_EQ(ink_in(beside, UI_BAND_H, UI_TEXT_FAINT), 0u);
    ui_text_set_language(UI_LANG_DE);
    ui_router_invalidate();
    draw();
    CHECK(ink_in(beside, UI_BAND_H, UI_TEXT_FAINT) > 40u);
    ui_text_set_language(UI_LANG_EN);
    ui_router_invalidate();
    draw();
}

/** @brief The bench's port list on the rbmod carrier, open for the left
 *         aileron, in German: P1 of the right outer one, or no wide name.
 *  @param wide QUERRUDER RECHTS AUSSEN on J1-4, else RUDDER. */
static void bench_ports(bool wide)
{
    with_glider();
    ui_text_set_language(UI_LANG_DE);
    tap(PLANE_C_ROW, 0);
    plane_t *p = plane_ctl_edit();
    CHECK_EQ(plane_set_count(p, PLANE_ASK_AILERONS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_port(p, wide ? PLANE_K_AILERON_R1 : PLANE_K_RUDDER_1,
                            1u, NULL), PLANE_OK);
    plane_ctl_edited();
    tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
    tap(PLANE_C_PORT, 0);
    draw();
}

/* The bench's 4 ports in one column: a name of 23 cells stands whole beside
 * its port in 8 x 16, the reason an old IOmcu gives no pulse whole under it,
 * and no row moves for it. */
TEST_CASE(a_wide_name_and_the_reason_stand_whole_in_the_benchs_list)
{
    static const char k_name[] = "QUERRUDER RECHTS AUSSEN";
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    rbmod_told();
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS - 1u);
    bench_ports(false);
    CHECK_EQ(pl_pop_cols(), 1);
    CHECK(!pl_pop_small());
    gfx_rect_t was[5];
    for (int i = 0; i < 5; ++i) {
        was[i] = plane_screen_part(PLANE_C_POP_ROW, i);
    }
    bench_ports(true);
    CHECK(pl_pop_small());
    for (int i = 0; i < 5; ++i) {
        const gfx_rect_t r = plane_screen_part(PLANE_C_POP_ROW, i);
        CHECK(memcmp(&r, &was[i], sizeof(r)) == 0);
    }
    char buf[96], port[8], tag[32];
    bool chosen, taken;
    const char *t = pl_row_text(1, buf, sizeof(buf), &chosen, &taken);
    CHECK_STR_EQ(strstr(t, "  ") + 2, k_name);
    CHECK(taken);
    const gfx_rect_t r = plane_screen_part(PLANE_C_POP_ROW, 1);
    (void)pl_port_text(plane_ctl_plane(), 1u, port, sizeof(port));
    /* Older than 4.48 the port is its GPIO, in the name's face. */
    CHECK_STR_EQ(port, "GPIO 13");
    const int x = r.x + 12 + gfx_text_width(UI_FONT_LABEL, port, 1)
                  + PL_POP_NAME_GAP;
    const int end = x + gfx_text_width(UI_FONT_LABEL, k_name, 1);
    /* Its last letter is drawn inside the row, and nothing follows it. */
    CHECK(end <= r.x + r.w - 6);
    CHECK(ink_in(gfx_rect_make(end - 8, r.y, 8, r.h / 2), UI_BAND_H,
                 UI_TEXT_FAINT) > 5u);
    CHECK_EQ(ink_in(gfx_rect_make(end, r.y, r.x + r.w - 6 - end, r.h / 2),
                    UI_BAND_H, UI_TEXT_FAINT), 0u);
    /* The reason under it, whole, in both languages. */
    for (int lang = 0; lang < UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        const char *why = pl_port_refusal(1u);
        CHECK(why != NULL);
        CHECK(gfx_text_width(UI_FONT_BAND,
                             ready_tag(why, tag, sizeof(tag)), 1)
              <= r.w - 18);
        ui_router_invalidate();
        draw();
        CHECK(ink_in(gfx_rect_make(r.x + 12, r.y + r.h / 2, r.w - 18,
                                   r.h / 2), UI_BAND_H, UI_WARN) > 60u);
        CHECK_EQ(ink_in(gfx_rect_make(r.x + 12, r.y, r.w - 18, r.h / 2),
                        UI_BAND_H, UI_WARN), 0u);
    }
    ui_text_set_language(UI_LANG_EN);
    prog_choice_set_far_minor(0u);
    ui_board_set(0u);
    rbmod_untold(BOARD_REV_NONE);
}

/* Beside GPIO 13 a name of 17 cells ends inside the row in 10 x 20 and one of
 * 18 is written small; beside J1-3 20 cells fit. */
TEST_CASE(a_name_beside_a_gpio_has_three_cells_less)
{
    static const char *const k_name[3] = { "ABCDEFGHIJKLMNOPQ",
                                           "ABCDEFGHIJKLMNOPQR",
                                           "ABCDEFGHIJKLMNOPQRST" };
    for (int told = 0; told < 2; ++told) {
        pick_carrier(OUTBIND_RBMOD_V2);
        if (told == 0) {
            rbmod_untold(BOARD_REV_OLD);
        }
        for (int i = 0; i < 3; ++i) {
            bench_ports(false);
            plane_t *p = plane_ctl_edit();
            CHECK_EQ(plane_set_port(p, PLANE_K_RUDDER_1, 2u, NULL), PLANE_OK);
            CHECK_EQ(plane_set_name(p, PLANE_K_RUDDER_1, k_name[i]), PLANE_OK);
            CHECK_EQ(pl_pop_small(), told == 0 && i > 0);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    pick_done();
}

/* Row n of the bench's list is J1-n (row 0 is none), and the pick gives the
 * position that plug's port. */
TEST_CASE(a_row_of_the_benchs_list_is_its_plug)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        pick_carrier(rev);
        with_glider();
        tap(PLANE_C_ROW, 0);
        tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
        for (int row = 0; row < 4; ++row) {
            tap(PLANE_C_PORT, 0);
            draw();
            char buf[96], want[8];
            bool chosen, taken;
            const char *t = pl_row_text(row + 1, buf, sizeof(buf), &chosen,
                                        &taken);
            (void)snprintf(want, sizeof(want), "J1-%d", row + 1);
            CHECK(strncmp(t, want, strlen(want)) == 0);
            tap(PLANE_C_POP_ROW, row + 1);
            CHECK_EQ(pick_gpio(plane_ctl_plane()->pos[PLANE_K_AILERON_L1].port),
                     k_pick_j1[rev - 1u][row]);
        }
    }
    pick_done();
}

/* The names move under the open list: it closes. */
TEST_CASE(the_port_list_closes_when_a_name_moves)
{
    pick_carrier(OUTBIND_RBMOD_V2);
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
    plane_screen()->tick(0.016f);
    tap(PLANE_C_PORT, 0);
    plane_screen()->tick(0.016f);
    CHECK_EQ(pl_v.pop, PLANE_POP_PORTS);
    rbmod_untold(BOARD_REV_NONE);
    plane_screen()->tick(0.016f);
    CHECK_EQ(pl_v.pop, PLANE_POP_NONE);
    pick_done();
}

int main(void)
{
    RUN(the_ports_of_a_node_name_their_servos_whole);
    RUN(a_name_too_long_for_its_column_starts_beside_the_port);
    RUN(a_wide_name_and_the_reason_stand_whole_in_the_benchs_list);
    RUN(a_name_beside_a_gpio_has_three_cells_less);
    RUN(a_row_of_the_benchs_list_is_its_plug);
    RUN(the_port_list_closes_when_a_name_moves);
    return test_summary("plane_ports");
}
