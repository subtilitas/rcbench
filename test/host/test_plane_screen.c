/**
 * @file
 * @brief PLANE through the glass (plane_screen.h): from the hub's tile to a
 *         plane saved, its servos by scan, list and keyboard, the ports of the
 *         bench and of a node, the angles per group, the refusals of an id, a
 *         port and a value, a gesture lost, and the repeat of a label over the
 *         wrap of the millisecond clock.
 *
 * The card under it is test_plane_card.c's.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_art.h"
#include "../../shared/ui/plane/plane_batch_int.h"
#include "../../shared/ui/plane/plane_int.h"

#include "port_view.h"
#include "../../shared/ui/servo_run/ready_sign.h"
#include "scan_flow.h"
#include "servo_active.h"
#include "servo_screen.h"
#include "settings_screen.h"
#include "ui_focus.h"
#include "help_check.h"
#include "ui_help.h"
#include "wireless_pane.h"
#include "../../shared/ui/plane/plane_screen_test.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/setup/scan_flow_test.h"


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

/* The cyan ring beside a dot whose target is @r. */
static bool ring_at(gfx_rect_t r)
{
    const int x = r.x + r.w / 2 + PLANE_ART_DOT + 3, y = r.y + r.h / 2;
    return ink_in(gfx_rect_make(x, y, 1, 1), UI_BAND_H, UI_ACCENT) == 1u;
}

/* The colour inside a dot's ring, left of its text. */
static gfx_color_t dot_fill(plane_key_t key)
{
    const gfx_rect_t r = plane_screen_part(PLANE_C_DOT, (int)key);
    const int x = r.x + r.w / 2, y = UI_BAND_H + r.y + r.h / 2 + 16;
    return g_fb[(size_t)y * UI_PANEL_W + (size_t)x];
}

/* The sign on a dot's upper right edge, an rdy_state_t; -1 for none: drawn
 * by itself on the same ground and compared, so its shape counts. */
static int dot_sign(plane_key_t key)
{
    enum { S = 2 * READY_SIGN_R + 1 };
    static const uint8_t k_st[] = { RDY_OK, RDY_BAD, RDY_WARN };
    const gfx_rect_t r = plane_screen_part(PLANE_C_DOT, (int)key);
    const int in = PLANE_DOT_SIGN;
    const int x = r.x + r.w / 2 + in - READY_SIGN_R;
    const int y = UI_BAND_H + r.y + r.h / 2 - in - READY_SIGN_R;
    for (size_t i = 0u; i < sizeof(k_st); ++i) {
        gfx_color_t ref[S * S];
        gfx_canvas_t c;
        gfx_canvas_init(&c, ref, S, S, S);
        gfx_clear(&c, UI_PANEL_SUNK);
        ready_sign_draw(&c, READY_SIGN_R, READY_SIGN_R, k_st[i]);
        bool match = true;
        for (int p = 0; p < S * S; ++p) {
            const int dx = p % S - READY_SIGN_R, dy = p / S - READY_SIGN_R;
            match = match && (dx * dx + dy * dy > 81         /* the ground's rim */
                            || ref[p] == g_fb[(size_t)(y + p / S) * UI_PANEL_W
                                              + (size_t)(x + p % S)]);
        }
        if (match) {
            return k_st[i];
        }
    }
    return -1;
}

/* The guide's pages of every page: each names a control and fits its dock;
 * none under a list or a question. */
static void guide_fits(void)
{
    const int n = pl_help_count();
    CHECK(n > 0);
    for (int i = 0; i < n; ++i) {
        ui_help_page_t h;
        CHECK(pl_help_page(i, &h));
        CHECK(h.count > 0);
    }
    CHECK(!pl_help_page(n, NULL));
    check_pages(plane_screen(), "plane");
}

/* A dot's port as drawn, J1-4 in 10 x 20 the widest: every lit pixel stands
 * 2px or more off the ground of the result's sign. */
TEST_CASE(a_results_sign_stands_clear_of_the_port)
{
    enum { S = 64, M = S / 2 };
    static const struct { const char *text; const gfx_font_t *face; } k[] = {
        { "J1-4", UI_FONT_BAND }, { "J1-1", UI_FONT_BAND },
        { "S9", UI_FONT_BODY },   { "P4", UI_FONT_BODY },
    };
    const int far = READY_SIGN_R + 3 + 2;
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        gfx_color_t fb[S * S];
        gfx_canvas_t c;
        unsigned lit = 0u;
        gfx_canvas_init(&c, fb, S, S, S);
        gfx_clear(&c, GFX_BLACK);
        CHECK(gfx_text_width(k[i].face, k[i].text, 1) <= 2 * PLANE_ART_DOT);
        gfx_text_in(&c, gfx_rect_make(M - PLANE_ART_DOT, M - 12,
                                      2 * PLANE_ART_DOT, 24),
                    k[i].text, k[i].face, GFX_WHITE, 1, GFX_ALIGN_CENTER);
        for (int p = 0; p < S * S; ++p) {
            if (fb[p] == GFX_BLACK) {
                continue;
            }
            ++lit;
            const int dx = p % S - (M + PLANE_DOT_SIGN);
            const int dy = p / S - (M - PLANE_DOT_SIGN);
            if (dx * dx + dy * dy < far * far) {
                T_FAIL("%s: a pixel %d, %d from the sign", k[i].text, dx, dy);
                return;
            }
        }
        CHECK(lit > 20u);
    }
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

TEST_CASE(the_hubs_wide_tile_opens_it_and_the_home_tag_returns)
{
    pcard_fresh();
    on_plane();
    ui_router_goto(SCREEN_SERVO);
    const gfx_rect_t r = servo_hub_tile_rect(SERVO_HUB_PLANE_TILE);
    CHECK_EQ(r.w, 1004);
    draw();
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    CHECK_EQ(ui_router_current(), SCREEN_PLANE);
    CHECK_STR_EQ(ui_router_title(SCREEN_PLANE), "PLANE");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_router_title(SCREEN_PLANE), "MODELL");
    ui_text_set_language(UI_LANG_EN);
    CHECK(ui_router_home());
    CHECK_EQ(ui_router_current(), SCREEN_SERVO);
}

TEST_CASE(a_new_plane_is_named_counted_and_saved_by_create)
{
    pcard_fresh();
    on_plane();
    draw();
    CHECK(!shows(PLANE_C_ROW, 0));
    tap(PLANE_C_NEW, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_TYPE);
    draw();
    tap(PLANE_C_TYPE, PLANE_AEROBATICS);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    tap(PLANE_C_CREATE, 0);
    CHECK_STR_EQ(band_text(), "NAME THE PLANE FIRST");
    tap(PLANE_C_NAME, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_KEYS);
    draw();
    type_text("Extra ~1");
    key(UI_TK_OK);
    CHECK_STR_EQ(band_text(), "A PLANE'S NAME DOES NOT TAKE THIS CHARACTER: USE ANOTHER");
    CHECK_STR_EQ(plane_ctl_name(), "");
    tap(PLANE_C_NAME, 0);
    type_text("Extra 330");
    key(UI_TK_OK);
    CHECK_STR_EQ(plane_ctl_name(), "Extra 330");
    tap(PLANE_C_NAME, 0);
    key(UI_TK_CANCEL);
    CHECK_STR_EQ(plane_ctl_name(), "Extra 330");
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_AILERONS, 2u));
    CHECK_EQ(plane_list(plane_ctl_plane(), NULL), 7);
    CHECK(pcard_find("Planes/Extra 330/plane.csv") == NULL);
    draw();
    tap(PLANE_C_CREATE, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(ui_router_alert_is_success());
    CHECK_STR_EQ(band_text(), "Extra 330 SAVED");
    static plane_t p;
    CHECK(on_card("Extra 330", &p));
    CHECK_EQ(p.type, PLANE_AEROBATICS);
    CHECK_EQ(p.count[PLANE_ASK_AILERONS], 2);
    CHECK(!plane_ctl_dirty());
    CHECK_EQ(plane_screen_chosen(), PLANE_K_AILERON_L1);
    /* The same name again, spelled otherwise: refused, the draft kept. */
    CHECK(ui_router_home());
    frames(3);
    tap(PLANE_C_NEW, 0);
    tap(PLANE_C_TYPE, PLANE_DELTA);
    plane_ctl_set_name("EXTRA 330");
    tap(PLANE_C_CREATE, 0);
    CHECK_STR_EQ(band_text(), "A PLANE OF THIS NAME IS ON THE CARD");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    CHECK(plane_ctl_fresh());
    tap(PLANE_C_CANCEL, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(shows(PLANE_C_ROW, 0));
    CHECK(!shows(PLANE_C_ROW, 1));
}

TEST_CASE(a_servo_is_typed_selected_and_taken_off)
{
    with_glider();
    pcard_dir("Servos/KST_X10-00003");
    pcard_dir("Servos/KST_X10-00007");
    tap(PLANE_C_ROW, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    tap(PLANE_C_DOT, PLANE_K_FLAP_R1);
    CHECK_EQ(plane_screen_chosen(), PLANE_K_FLAP_R1);
    draw();
    tap(PLANE_C_TYPE_ID, 0);
    type_text("KST_X10-00001");
    key(UI_TK_OK);
    CHECK_STR_EQ(pos_at(PLANE_K_FLAP_R1)->servo, "KST_X10-00001");
    tap(PLANE_C_DOT, PLANE_K_FLAP_L1);
    tap(PLANE_C_TYPE_ID, 0);
    CHECK_STR_EQ(pl_v.tk.text, "KST_X10-");     /* the prefix typed last */
    type_text("KST_X10-00001");
    key(UI_TK_OK);
    CHECK_STR_EQ(band_text(), "KST_X10-00001 IS AT FLAP RIGHT ALREADY: TAKE IT AWAY THERE FIRST");
    CHECK_STR_EQ(pos_at(PLANE_K_FLAP_L1)->servo, "");
    tap(PLANE_C_SELECT, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_SERVOS);
    draw();
    tap(PLANE_C_POP_ROW, 2);
    CHECK_STR_EQ(pos_at(PLANE_K_FLAP_L1)->servo, "KST_X10-00007");
    tap(PLANE_C_SELECT, 0);
    tap(PLANE_C_POP_CLOSE, 0);
    CHECK_STR_EQ(pos_at(PLANE_K_FLAP_L1)->servo, "KST_X10-00007");
    tap(PLANE_C_SELECT, 0);
    tap(PLANE_C_POP_ROW, 0);
    CHECK_STR_EQ(pos_at(PLANE_K_FLAP_L1)->servo, "");
    CHECK(plane_ctl_dirty());
}

TEST_CASE(a_port_stands_at_one_position)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    draw();
    CHECK(shows(PLANE_C_POP_ROW, 4));
    CHECK(!shows(PLANE_C_POP_ROW, 5));          /* the bench has 4 */
    tap(PLANE_C_POP_ROW, 2);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 2);
    tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    CHECK_STR_EQ(band_text(), "P2 IS TAKEN BY AILERON LEFT");
    CHECK_EQ(pos_at(PLANE_K_AILERON_R1)->port, PLANE_PORT_NONE);
    tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 0);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, PLANE_PORT_NONE);
    /* An IOmcu with 1 programming port offers that one. */
    port_view_t v;
    port_view_unknown(&v);
    v.count = 1u;
    port_view_set(&v);
    tap(PLANE_C_PORT, 0);
    CHECK(shows(PLANE_C_POP_ROW, 1));
    CHECK(!shows(PLANE_C_POP_ROW, 2));
    port_view_unknown(&v);
    port_view_set(&v);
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

TEST_CASE(a_target_is_the_bench_the_bound_node_or_the_planes_own)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_TARGET, 0);
    CHECK(shows(PLANE_C_POP_ROW, 1));           /* BIND A SERVO NODE */
    CHECK(!shows(PLANE_C_POP_ROW, 2));
    draw();
    ui_bench_status_t st = *ui_router_status();
    st.armed = true;
    ui_router_set_status(&st);
    tap(PLANE_C_POP_ROW, 1);
    CHECK_EQ(ui_router_current(), SCREEN_PLANE);
    CHECK_STR_EQ(band_text(), "SWITCH TO SAFE FIRST: BINDING OPENS SETUP ONLY ON "
                         "A SAFE BENCH");
    st.armed = false;
    ui_router_set_status(&st);
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK_EQ(ui_router_current(), SCREEN_SETUP);
    CHECK_EQ(settings_screen_category(), (int)SET_CAT_WIRELESS);
    CHECK_EQ(wireless_pane_selected(), WL_ENTRY_SRV);
    CHECK_EQ(ui_router_parent(SCREEN_SETUP), SCREEN_PLANE);
    ui_router_goto(ui_router_parent(SCREEN_SETUP));
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 2);  /* nothing lost by the way */
    CHECK(plane_ctl_dirty());
    bind_node();
    tap(PLANE_C_TARGET, 0);
    draw();
    CHECK(!shows(PLANE_C_POP_ROW, 2));
    tap(PLANE_C_POP_ROW, 1);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_UNPLUG);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_BENCH);
    draw();
    tap(PLANE_C_STAY, 0);                       /* BACK: nothing changed */
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 2);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_BENCH);
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 1);
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_NODE);
    CHECK_STR_EQ(plane_ctl_plane()->node_name, "rcbench-srv-3A10");
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, PLANE_PORT_NONE);
    tap(PLANE_C_CREATE, 0);                     /* DONE */
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 9);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 9);
    /* Another node bound: the plane keeps its own as a third row. */
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "OTHER");
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_TARGET, 0);
    draw();
    tap(PLANE_C_POP_ROW, 2);
    CHECK_STR_EQ(plane_ctl_plane()->node_name, "rcbench-srv-3A10");
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK_STR_EQ(plane_ctl_plane()->node_name, "OTHER");
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 9);  /* node to node: the wiring */
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 0);
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_BENCH);
    tap(PLANE_C_TARGET, 0);                     /* no port set: at once */
    tap(PLANE_C_POP_ROW, 1);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_NODE);
}

TEST_CASE(the_angles_are_one_set_a_group)
{
    with_glider();
    settings_set(SET_RUDDER_TOL, 0.7f);
    settings_set(SET_RUDDER_MARGIN, 20.0f);
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_ANGLES, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_ANGLES);
    draw();
    tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_AILERONS, PLANE_CELL_TOL));
    CHECK_STR_EQ(band_text(), "SET UP AND DOWN FIRST");
    tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_AILERONS, PLANE_CELL_UP));
    draw();
    pad(UI_KEY_1);
    pad(UI_KEY_OK);                 /* 1.0° is under twice 0.7° */
    CHECK_EQ(plane_screen_pop(), PLANE_POP_PAD);
    CHECK_STR_EQ(pl_v.kp.reason, "More than twice the tolerance");
    pad(UI_KEY_CLR);
    pad(UI_KEY_2);
    pad(UI_KEY_0);
    pad(UI_KEY_OK);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    plane_goals_t g;
    CHECK(plane_goals(plane_ctl_plane(), PLANE_G_AILERONS, &g));
    CHECK_EQ(g.throw_ddeg[0], 200);
    CHECK_EQ(g.throw_ddeg[1], 200);
    CHECK_EQ(g.tol_ddeg, 7);
    CHECK_EQ(g.reserve_pct, 20);
    static const struct {
        plane_cell_t cell;
        ui_key_t     key;
    } k[] = {
        { PLANE_CELL_DOWN, UI_KEY_9 }, { PLANE_CELL_TOL, UI_KEY_1 },
        { PLANE_CELL_RESERVE, UI_KEY_5 }, { PLANE_CELL_LENGTH, UI_KEY_4 },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_AILERONS, k[i].cell));
        pad(k[i].key);
        pad(UI_KEY_OK);
        if (k[i].cell == PLANE_CELL_LENGTH) {   /* 4mm: under 10mm */
            CHECK_STR_EQ(pl_v.kp.reason, "0 for none, or 10mm to 500mm");
            pad(UI_KEY_CLR);
            pad(k[i].key);
            pad(UI_KEY_0);
            pad(UI_KEY_OK);
        }
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    }
    CHECK(plane_goals(plane_ctl_plane(), PLANE_G_AILERONS, &g));
    CHECK_EQ(g.throw_ddeg[1], 90);
    CHECK_EQ(g.tol_ddeg, 10);
    CHECK_EQ(g.reserve_pct, 5);
    CHECK_EQ(g.length_mm, 40);
    CHECK(!plane_goals(plane_ctl_plane(), PLANE_G_FLAPS, NULL));
    tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_FLAPS, PLANE_CELL_UP));
    pad(UI_KEY_CANCEL);
    CHECK(!plane_goals(plane_ctl_plane(), PLANE_G_FLAPS, NULL));
    draw();
    tap(PLANE_C_SAVE, 0);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK(plane_goals(&p, PLANE_G_AILERONS, NULL));
    /* The value as it is, typed again, is no change. */
    tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_AILERONS, PLANE_CELL_DOWN));
    pad(UI_KEY_9);
    pad(UI_KEY_OK);
    CHECK(!plane_ctl_dirty());
    tap(PLANE_C_DONE, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
}

/* The reasons name the ranges the plane holds. */
TEST_CASE(a_refused_angle_names_the_range_in_force)
{
    char want[48];
    snprintf(want, sizeof(want), "%.1f° to %.1f°",
             PLANE_THROW_MIN_DDEG / 10.0, PLANE_THROW_MAX_DDEG / 10.0);
    CHECK_STR_EQ(pl_rule_text(PLANE_ERR_THROW), want);
    snprintf(want, sizeof(want), "0 for none, or %umm to %umm",
             (unsigned)PLANE_LENGTH_MIN_MM, (unsigned)PLANE_LENGTH_MAX_MM);
    CHECK_STR_EQ(pl_rule_text(PLANE_ERR_LENGTH), want);
}

TEST_CASE(a_servo_without_a_surface_has_a_name_in_place_of_angles)
{
    pcard_fresh();
    plane_t p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    pcard_plane("Discus", &p);
    on_plane();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_DOT, PLANE_K_OTHER_1);
    CHECK(!shows(PLANE_C_ANGLES, 0));
    tap(PLANE_C_POS_NAME, 0);
    type_text("tow, hook");
    key(UI_TK_OK);
    CHECK_STR_EQ(band_text(), "No comma, 23 characters at most");
    tap(PLANE_C_POS_NAME, 0);
    type_text("tow hook");
    key(UI_TK_OK);
    CHECK_STR_EQ(pos_at(PLANE_K_OTHER_1)->name, "tow hook");
    draw();
}

TEST_CASE(next_goes_round_the_open_positions)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    plane_t *p = plane_ctl_edit();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    CHECK_EQ(n, 6);
    CHECK_EQ(plane_set_node(p, ADDR, ""), PLANE_OK);
    for (size_t i = 0u; i < n; ++i) {
        CHECK_EQ(plane_screen_chosen(), keys[i]);
        tap(PLANE_C_NEXT_OPEN, 0);
    }
    CHECK_EQ(plane_screen_chosen(), keys[0]);   /* round to the first */
    for (size_t i = 0u; i < n; ++i) {
        CHECK_EQ(plane_set_servo(p, keys[i], id_of((unsigned)i), NULL),
                 PLANE_OK);
        CHECK_EQ(plane_set_port(p, keys[i], (unsigned)i + 1u, NULL),
                 PLANE_OK);
    }
    plane_ctl_edited();
    draw();
    tap(PLANE_C_NEXT_OPEN, 0);
    CHECK_EQ(plane_screen_chosen(), keys[0]);   /* every one is set */
    CHECK_EQ(plane_set_port(p, keys[4], PLANE_PORT_NONE, NULL), PLANE_OK);
    tap(PLANE_C_NEXT_OPEN, 0);
    CHECK_EQ(plane_screen_chosen(), keys[4]);
}

TEST_CASE(scan_fills_one_servo_after_the_other)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    scan_flow_reset();
    CHECK(servo_active_clear(false));
    /* Without SCAN a label makes the active servo, as on every screen. */
    CHECK(scan_flow_line("KST_X10-00009", false, 0u));
    CHECK_STR_EQ(servo_active_id(), "KST_X10-00009");
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "");
    (void)band_text();
    tap(PLANE_C_SCAN, 0);
    CHECK(plane_screen_scanning());
    draw();
    CHECK(scan_flow_line("kst_x10-00001", false, 10000u));
    CHECK_STR_EQ(pos_at(PLANE_K_AILERON_L1)->servo, "KST_X10-00001");
    CHECK_STR_EQ(servo_active_id(), "KST_X10-00009");
    CHECK_EQ(plane_screen_chosen(), PLANE_K_FLAP_L1);
    draw();
    CHECK(scan_flow_line("https://example.org", false, 14000u));
    CHECK_STR_EQ(band_text(), "NO SERVO ID: https://example.org. SCAN A SERVO LABEL");
    CHECK(scan_flow_line("x", true, 14000u));
    CHECK_STR_EQ(band_text(), "THE LABEL IS TOO LONG FOR A SERVO ID: SCAN A SERVO LABEL");
    CHECK(scan_flow_line("KST_X10-00001", false, 20000u));
    CHECK_STR_EQ(band_text(), "KST_X10-00001 IS AT AILERON LEFT ALREADY: TAKE IT AWAY THERE FIRST");
    CHECK_EQ(plane_screen_chosen(), PLANE_K_FLAP_L1);
    tap(PLANE_C_SCAN_END, 0);
    CHECK(!plane_screen_scanning());
    /* The last open position ends the scan. */
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(plane_ctl_plane(), keys);
    tap(PLANE_C_SCAN, 0);
    for (size_t i = 1u; i < n; ++i) {
        CHECK(plane_screen_scanning());
        CHECK(scan_flow_line(id_of(20u + (unsigned)i), false,
                             30000u + 5000u * (uint32_t)i));
    }
    CHECK(!plane_screen_scanning());
    CHECK(ui_router_alert_is_success());
    CHECK_STR_EQ(band_text(), "Every position has a servo.");
    /* Leaving the screen ends it too. */
    tap(PLANE_C_SCAN, 0);
    ui_router_goto(SCREEN_SERVO);
    CHECK(!plane_screen_scanning());
    CHECK(!plane_screen_scan("KST_X10-00030", false, 0u));
}

/* A label held under the scanner: dropped within 3000ms of the last read,
 * over the wrap of the clock too, and taken again after it. */
TEST_CASE(a_repeated_label_counts_once_over_the_clocks_wrap)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SCAN, 0);
    const uint32_t t0 = UINT32_MAX - 1000u;
    CHECK(plane_screen_scan("KST_X10-00001", false, t0));
    (void)band_text();
    CHECK(plane_screen_scan("KST_X10-00001", false,
                            t0 + SERVO_SCAN_REPEAT_MS - 1u));
    CHECK_STR_EQ(band_text(), "");
    CHECK(plane_screen_scan("KST_X10-00001", false,
                            t0 + 2u * SERVO_SCAN_REPEAT_MS - 1u));
    CHECK_STR_EQ(band_text(), "KST_X10-00001 IS AT AILERON LEFT ALREADY: TAKE IT AWAY THERE FIRST");
    CHECK(!plane_screen_scan(NULL, false, 0u));
}

/* A label read while the question on a changed file shows goes to no
 * position of the plane. */
TEST_CASE(a_question_ends_the_scan)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SCAN, 0);
    CHECK(plane_screen_scan("KST_X10-00001", false, 100u));
    const plane_t other = fresh(PLANE_DELTA);
    pcard_plane("Discus", &other);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    CHECK(!plane_screen_scanning());
    CHECK(!plane_screen_scan("KST_X10-00002", false, 9000u));
}

/* What is set already, chosen again, changes nothing: no question on the way
 * out and no SAVE. */
TEST_CASE(the_same_choice_again_changes_nothing)
{
    with_glider();
    bind_node();
    tap(PLANE_C_ROW, 0);
    pl_set_port(2u);
    CHECK(pl_set_servo("KST_X10-00001"));
    tap(PLANE_C_SAVE, 0);
    CHECK(!plane_ctl_dirty());
    const unsigned writes = g_card.writes;
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    CHECK(!plane_ctl_dirty());
    CHECK(pl_set_servo("KST_X10-00001"));
    CHECK(!plane_ctl_dirty());
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 0);                    /* the bench again */
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    CHECK_EQ(pos_at(PLANE_K_AILERON_L1)->port, 2);
    CHECK(!plane_ctl_dirty());
    tap(PLANE_C_CREATE, 0);
    tap(PLANE_C_SAVE, 0);                       /* SAVED: writes nothing */
    CHECK_EQ(g_card.writes, writes);
    pl_set_port(3u);
    CHECK(plane_ctl_dirty());
}

/* The hub's tile says that a plane is not saved. */
TEST_CASE(the_hub_shows_a_plane_that_is_not_saved)
{
    with_glider();
    ui_router_goto(SCREEN_SERVO);
    frames(2);
    draw();
    const gfx_rect_t r = servo_hub_tile_rect(SERVO_HUB_PLANE_TILE);
    const unsigned cyan = (unsigned)ink_in(r, UI_BAND_H, UI_ACCENT);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    tap(PLANE_C_ROW, 0);
    pl_set_port(2u);
    ui_router_goto(SCREEN_SERVO);
    frames(2);
    draw();
    /* A star in cyan, the word in the text's ink. */
    CHECK((unsigned)ink_in(r, UI_BAND_H, UI_ACCENT) > cyan);
    CHECK_EQ(ink_in(r, UI_BAND_H, UI_WARN), 0);
}

/* The chosen dot has its cyan ring, the others none; the hint that the plane
 * lies on its side is a rudder's, on the servo's card. */
TEST_CASE(the_chosen_dot_and_a_vertical_hinge_show)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    static const plane_key_t k_two[] = { PLANE_K_ELEVATOR_1, PLANE_K_RUDDER_1 };
    const gfx_rect_t hint = gfx_rect_make(PL_RX + 10, PL_Y + 324, PL_RW - 20,
                                          40);
    for (size_t i = 0u; i < 2u; ++i) {
        const gfx_rect_t mine = plane_screen_part(PLANE_C_DOT, k_two[i]);
        const gfx_rect_t other = plane_screen_part(PLANE_C_DOT, k_two[1u - i]);
        tap(PLANE_C_DOT, k_two[i]);
        draw();
        CHECK(ring_at(mine) && !ring_at(other));
        CHECK_EQ(ink_in(hint, UI_BAND_H, UI_TEXT_DIM) > 20, i == 1u);
    }
}

/* A plane for a node that is not bound here, and a port the bench does not
 * have: the drawing's card says so. */
TEST_CASE(a_target_that_is_not_there_is_named)
{
    char buf[48];
    with_glider();
    bind_node();
    tap(PLANE_C_ROW, 0);
    pl_set_port(4u);
    CHECK(pl_target_warn(plane_ctl_plane(), buf, sizeof(buf)) == NULL);
    port_view_t two;
    memset(&two, 0, sizeof(two));
    two.count = 2u;
    port_view_set(&two);
    const char *w = pl_target_warn(plane_ctl_plane(), buf, sizeof(buf));
    CHECK(w != NULL);
    CHECK_STR_EQ((w != NULL) ? w : "", "PORT 4: THE BENCH HAS 2");
    draw();
    pl_target_pick(1);
    CHECK(pl_target_warn(plane_ctl_plane(), buf, sizeof(buf)) == NULL);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    w = pl_target_warn(plane_ctl_plane(), buf, sizeof(buf));
    CHECK_STR_EQ((w != NULL) ? w : "", "THIS NODE IS NOT BOUND");
}

/* SCAN with the scanner off says where to switch it on. */
TEST_CASE(scan_needs_the_scanner_on)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    settings_set(SET_SCANNER_ENABLE, 0.0f);
    tap(PLANE_C_SCAN, 0);
    CHECK(!plane_screen_scanning());
    CHECK_STR_EQ(band_text(),
                 "THE SCANNER IS OFF: SENSORS IN SETUP SWITCHES IT ON");
}

/* Every change of what the page draws paints it again, and a still page is
 * not painted twice. */
TEST_CASE(what_the_page_shows_paints_it_again)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    draw();
    draw();
    const ui_screen_t *s = plane_screen();
    g_fb[UI_PANEL_W * 300 + 500] = 0x1234u;
    s->render(&g_cv, 0);
    s->render(&g_cv, 1);
    s->render(&g_cv, 2);
    g_fb[UI_PANEL_W * 300 + 500] = 0x1234u;
    s->render(&g_cv, 0);
    CHECK_EQ(g_fb[UI_PANEL_W * 300 + 500], 0x1234u);
    port_view_t two;
    memset(&two, 0, sizeof(two));
    two.count = 2u;
    port_view_set(&two);
    s->render(&g_cv, 0);
    CHECK(g_fb[UI_PANEL_W * 300 + 500] != 0x1234u);
}

/* A row of the lists: which is marked, and which is another position's. */
TEST_CASE(a_lists_rows_say_what_is_taken_and_what_is_chosen)
{
    bool chosen = false, taken = false;
    char buf[96];
    with_glider();
    bind_node();
    tap(PLANE_C_ROW, 0);
    pl_set_port(2u);
    tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    pl_set_port(3u);
    tap(PLANE_C_PORT, 0);
    draw();
    const gfx_rect_t mine = plane_screen_part(PLANE_C_POP_ROW, 1);
    const gfx_rect_t held = plane_screen_part(PLANE_C_POP_ROW, 2);
    CHECK(ink_in(mine, UI_BAND_H, UI_TEXT) > 20);
    CHECK_EQ(ink_in(held, UI_BAND_H, UI_TEXT), 0);
    CHECK(ink_in(held, UI_BAND_H, UI_TEXT_FAINT) > 20);
    (void)pl_row_text(2, buf, sizeof(buf), &chosen, &taken);
    CHECK(taken && !chosen);
    (void)pl_row_text(3, buf, sizeof(buf), &chosen, &taken);
    CHECK(chosen && !taken);
    (void)pl_row_text(1, buf, sizeof(buf), &chosen, &taken);
    CHECK(!chosen && !taken);
    tap(PLANE_C_POP_CLOSE, 0);
    pl_target_pick(1);
    pl_pop_open(PLANE_POP_TARGET);
    (void)pl_row_text(1, buf, sizeof(buf), &chosen, &taken);
    CHECK(chosen);
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    (void)pl_row_text(1, buf, sizeof(buf), &chosen, &taken);
    CHECK(!chosen);                             /* the bound one is another */
    (void)pl_row_text(2, buf, sizeof(buf), &chosen, &taken);
    CHECK(chosen);
}

/* PORT and SELECT for every position: the list lies over neither its dot nor
 * the button that opened it, where the second tap of a double tap lands. */
TEST_CASE(a_list_leaves_the_chosen_position_in_sight)
{
    static const plane_ctl_id_t k_open[] = { PLANE_C_PORT, PLANE_C_SELECT };
    with_glider();
    tap(PLANE_C_ROW, 0);
    for (int node = 0; node < 2; ++node) {
        if (node == 1) {
            settings_set(SET_SNODE_EN, 1.0f);
            settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:10 P");
            pl_target_pick(1);
        }
        plane_key_t keys[PLANE_SHOWN_MAX];
        const size_t n = plane_list(plane_ctl_plane(), keys);
        CHECK(n > 4u);
        for (size_t i = 0u; i < n; ++i) {
            tap(PLANE_C_DOT, (int)keys[i]);
            const gfx_rect_t dot = plane_screen_part(PLANE_C_DOT, (int)keys[i]);
            for (size_t o = 0u; o < 2u; ++o) {
                const gfx_rect_t from = plane_screen_part(k_open[o], 0);
                tap(k_open[o], 0);
                draw();
                const gfx_rect_t b = pl_pop_box();
                gfx_rect_t both;
                CHECK(b.w > 0 && b.y >= 0 && b.y + b.h <= PL_Y + PL_CH);
                CHECK(!gfx_rect_intersect(b, dot, &both));
                CHECK(!gfx_rect_intersect(b, from, &both));
                tap(PLANE_C_POP_CLOSE, 0);
            }
        }
    }
}

/* More servos on the card than the list holds: it says so under its rows. */
TEST_CASE(select_says_that_it_holds_the_highest_ids_alone)
{
    static const unsigned k_have[] = { PLANE_SERVOS_MAX,
                                       PLANE_SERVOS_MAX + 1u };
    for (size_t i = 0u; i < 2u; ++i) {
        with_glider();
        for (unsigned n = 0u; n < k_have[i]; ++n) {
            char dir[40];
            (void)snprintf(dir, sizeof(dir), "Servos/%s", id_of(n + 1u));
            pcard_dir(dir);
        }
        tap(PLANE_C_ROW, 0);
        tap(PLANE_C_SELECT, 0);
        frames(3);
        draw();
        const gfx_rect_t b = pl_pop_box();
        const gfx_rect_t last = plane_screen_part(PLANE_C_POP_ROW, 5);
        const gfx_rect_t hint = gfx_rect_make(b.x + 14, last.y + last.h,
                                              b.w - 28, 28);
        CHECK_EQ(ink_in(hint, UI_BAND_H, UI_WARN) > 100, i == 1u);
    }
}

TEST_CASE(a_press_acts_on_its_release_there_and_only_once)
{
    with_glider();
    const gfx_rect_t r = plane_screen_part(PLANE_C_NEW, 0);
    touch_at(r.x + 5, r.y + 5, TOUCH_EVENT_DOWN);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    touch_at(5, 400, TOUCH_EVENT_MOVE);
    touch_at(5, 400, TOUCH_EVENT_UP);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    touch_at(r.x + 5, r.y + 5, TOUCH_EVENT_DOWN);
    ui_router_cancel_gestures();
    touch_at(r.x + 5, r.y + 5, TOUCH_EVENT_UP);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    touch_at(5, 400, TOUCH_EVENT_DOWN);         /* on nothing */
    touch_at(5, 400, TOUCH_EVENT_UP);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
}

TEST_CASE(the_home_tag_climbs_the_new_planes_pages)
{
    pcard_fresh();
    on_plane();
    tap(PLANE_C_NEW, 0);
    tap(PLANE_C_TYPE, PLANE_HELICOPTER);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_TYPE);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(!plane_ctl_dirty());
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SURFACES, 0);
    CHECK(!shows(PLANE_C_NAME, 0));     /* a saved plane's is its folder's */
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    tap(PLANE_C_ANGLES, 0);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
}

TEST_CASE(the_dots_show_what_a_position_has)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    plane_t *p = plane_ctl_edit();
    static const plane_key_t k_key[] = {
        PLANE_K_AILERON_R1, PLANE_K_FLAP_L1, PLANE_K_FLAP_R1,
    };
    for (unsigned i = 0u; i < 3u; ++i) {
        CHECK_EQ(plane_set_servo(p, k_key[i], id_of(i), NULL), PLANE_OK);
        CHECK_EQ(plane_set_port(p, k_key[i], i + 1u, NULL), PLANE_OK);
    }
    p->pos[PLANE_K_FLAP_L1].state = (uint8_t)PLANE_PASSED;
    p->pos[PLANE_K_FLAP_R1].state = (uint8_t)PLANE_FAILED;
    plane_ctl_edited();
    draw();
    CHECK_EQ(dot_fill(PLANE_K_AILERON_R1), UI_ACCENT);
    CHECK_EQ(dot_fill(PLANE_K_FLAP_L1), UI_OK);
    CHECK_EQ(dot_fill(PLANE_K_FLAP_R1), UI_DANGER);
    CHECK(dot_fill(PLANE_K_RUDDER_1) != UI_ACCENT);     /* no servo */
    /* A result has its sign on the dot's edge too: a check, a cross; a dot
     * without a result has none. */
    CHECK_EQ(dot_sign(PLANE_K_FLAP_L1), (int)RDY_OK);
    CHECK_EQ(dot_sign(PLANE_K_FLAP_R1), (int)RDY_BAD);
    CHECK_EQ(dot_sign(PLANE_K_AILERON_R1), -1);
    /* TYPE starts from the id that is there. */
    tap(PLANE_C_DOT, PLANE_K_FLAP_L1);
    tap(PLANE_C_TYPE_ID, 0);
    CHECK_STR_EQ(pl_v.tk.text, id_of(1u));
}

TEST_CASE(a_second_contact_presses_nothing)
{
    with_glider();
    const gfx_rect_t r = plane_screen_part(PLANE_C_NEW, 0);
    touch_at(r.x + 5, r.y + 5, TOUCH_EVENT_DOWN);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 2u, .x = 20,
                                   .y = (int16_t)(UI_BAND_H + 80) } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    frames(3);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(!plane_ctl_opening());
    touch_at(r.x + 5, r.y + 5, TOUCH_EVENT_UP);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_TYPE);
}

TEST_CASE(the_guide_marks_what_shows)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        with_glider();
        ui_text_set_language((ui_lang_t)lang);
        frames(3);
        guide_fits();
        tap(PLANE_C_NEW, 0);
        guide_fits();
        tap(PLANE_C_TYPE, PLANE_AEROBATICS);
        CHECK_EQ(pl_help_count(), 2);
        guide_fits();
        pl_go(PLANE_PAGE_LIST);
        plane_ctl_drop();
        frames(3);
        tap(PLANE_C_ROW, 0);
        guide_fits();
        tap(PLANE_C_PORT, 0);
        CHECK_EQ(pl_help_count(), 0);
        tap(PLANE_C_POP_CLOSE, 0);
        tap(PLANE_C_ANGLES, 0);
        guide_fits();
    }
    ui_text_set_language(UI_LANG_EN);
}

/** @brief Whether the button at @p r of the body is drawn as @p label.
 *  @param r the button, body px  @param label its label
 *  @return true when it is */
static bool no_reads(gfx_rect_t r, const char *label)
{
    const size_t n = (size_t)UI_PANEL_W * UI_PANEL_H * sizeof(gfx_color_t);
    gfx_color_t *was = malloc(n);
    REQUIRE_ALLOC(was);
    memcpy(was, g_fb, n);
    gfx_canvas_t c;
    gfx_canvas_init(&c, g_fb, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    r.y = (int16_t)(r.y + UI_BAND_H);
    ui_button_font(&c, r, label, UI_PANEL_HI, false, true,
                   ui_button_face(label, r.w, r.h, 6, UI_FONT_BODY,
                                  UI_FONT_BAND));
    const bool still = memcmp(was, g_fb, n) == 0;
    free(was);
    return still;
}

TEST_CASE(the_dial_has_every_control_with_a_label)
{
    static ui_focus_list_t f;
    static const plane_page_t k_page[] = {
        PLANE_PAGE_LIST, PLANE_PAGE_TYPE, PLANE_PAGE_SETUP, PLANE_PAGE_PLANE,
        PLANE_PAGE_ANGLES,
    };
    static const plane_pop_t k_pop[] = {
        PLANE_POP_NONE, PLANE_POP_PORTS, PLANE_POP_SERVOS, PLANE_POP_TARGET,
        PLANE_POP_LEAVE, PLANE_POP_CHANGED, PLANE_POP_LOSE,
        PLANE_POP_UNPLUG, PLANE_POP_UNSAVED,
    };
    /* STAY answers a question about leaving, CANCEL any other. */
    static const struct { plane_pop_t pop; const char *no; } k_no[] = {
        { PLANE_POP_LEAVE, "STAY" },   { PLANE_POP_UNSAVED, "STAY" },
        { PLANE_POP_CHANGED, "CANCEL" }, { PLANE_POP_LOSE, "CANCEL" },
        { PLANE_POP_UNPLUG, "CANCEL" },
    };
    with_glider();
    for (size_t j = 0u; j < sizeof(k_no) / sizeof(k_no[0]); ++j) {
        frames(3);
        pl_v.pop = (uint8_t)k_no[j].pop;
        memset(&f, 0, sizeof(f));
        CHECK(ui_focus_collect(SCREEN_PLANE, &f));
        CHECK_STR_EQ(f.item[0].label, k_no[j].no);
        const gfx_rect_t b = pl_rect(PLANE_C_STAY, 0);
        plane_screen_invalidate();
        draw();
        if (!no_reads(b, k_no[j].no)) {
            T_FAIL("question %d does not read %s", (int)k_no[j].pop,
                   k_no[j].no);
        }
    }
    pl_v.pop = (uint8_t)PLANE_POP_NONE;
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SELECT, 0);
    for (size_t i = 0u; i < sizeof(k_page) / sizeof(k_page[0]); ++i) {
        for (size_t j = 0u; j < sizeof(k_pop) / sizeof(k_pop[0]); ++j) {
            pl_go(k_page[i]);
            frames(3);
            pl_v.pop = (uint8_t)k_pop[j];
            memset(&f, 0, sizeof(f));
            CHECK(ui_focus_collect(SCREEN_PLANE, &f));
            CHECK(f.count > 0);
            for (int n = 0; n < f.count; ++n) {
                CHECK(f.item[n].label[0] != '\0');
            }
        }
    }
    pl_go(PLANE_PAGE_ANGLES);
    pl_goal_open(plane_goal_arg(PLANE_G_FLAPS, PLANE_CELL_UP));
    memset(&f, 0, sizeof(f));
    CHECK(plane_screen_focus(&f));
    CHECK(f.keypad == &pl_v.kp);
    pl_go(PLANE_PAGE_PLANE);
    pl_keys_open(PL_KEYS_ID);
    CHECK(!plane_screen_focus(&f));
    CHECK(!plane_screen_focus(NULL));
}

int main(void)
{
    RUN(a_results_sign_stands_clear_of_the_port);
    RUN(the_ports_of_a_node_name_their_servos_whole);
    RUN(the_hubs_wide_tile_opens_it_and_the_home_tag_returns);
    RUN(a_new_plane_is_named_counted_and_saved_by_create);
    RUN(a_servo_is_typed_selected_and_taken_off);
    RUN(a_port_stands_at_one_position);
    RUN(a_name_too_long_for_its_column_starts_beside_the_port);
    RUN(a_target_is_the_bench_the_bound_node_or_the_planes_own);
    RUN(the_angles_are_one_set_a_group);
    RUN(a_refused_angle_names_the_range_in_force);
    RUN(a_servo_without_a_surface_has_a_name_in_place_of_angles);
    RUN(next_goes_round_the_open_positions);
    RUN(scan_fills_one_servo_after_the_other);
    RUN(a_repeated_label_counts_once_over_the_clocks_wrap);
    RUN(a_question_ends_the_scan);
    RUN(the_same_choice_again_changes_nothing);
    RUN(the_hub_shows_a_plane_that_is_not_saved);
    RUN(the_chosen_dot_and_a_vertical_hinge_show);
    RUN(a_target_that_is_not_there_is_named);
    RUN(scan_needs_the_scanner_on);
    RUN(what_the_page_shows_paints_it_again);
    RUN(a_lists_rows_say_what_is_taken_and_what_is_chosen);
    RUN(a_list_leaves_the_chosen_position_in_sight);
    RUN(select_says_that_it_holds_the_highest_ids_alone);
    RUN(a_press_acts_on_its_release_there_and_only_once);
    RUN(the_home_tag_climbs_the_new_planes_pages);
    RUN(the_dots_show_what_a_position_has);
    RUN(a_second_contact_presses_nothing);
    RUN(the_guide_marks_what_shows);
    RUN(the_dial_has_every_control_with_a_label);
    return test_summary("plane_screen");
}
