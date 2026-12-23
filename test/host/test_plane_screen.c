/*
 * PLANE through the glass (plane_screen.h, plane_ctl.h): from the hub's tile
 * to a plane saved, its servos by scan, list and keyboard, the ports of the
 * bench and of a node, the angles per group, the refusals of an id, a port
 * and a value, the card pulled out while a plane is edited, a full card, a
 * file changed by another hand, the question on unsaved changes, a gesture
 * lost, and the repeat of a label over the wrap of the millisecond clock.
 * The card is plane_card_rig.h's; its requests run between frames.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_art.h"
#include "../../shared/ui/plane/plane_int.h"

#include "port_view.h"
#include "scan_flow.h"
#include "servo_active.h"
#include "servo_screen.h"
#include "settings_screen.h"
#include "ui_focus.h"
#include "help_check.h"
#include "ui_help.h"
#include "wireless_pane.h"

/* A glider "Discus" on the card and the screen on LIST. */
static void with_glider(void)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_GLIDER);
    pcard_plane("Discus", &p);
    on_plane();
}

static const plane_pos_t *at(plane_key_t key)
{
    return plane_pos(plane_ctl_plane(), key);
}

/* The card's file of a plane, read whole. */
static bool on_card(const char *name, plane_t *out)
{
    static plane_t work;
    char path[PLANE_PATH_SIZE];
    (void)plane_path(path, sizeof(path), name);
    const pcard_file_t *f = pcard_find(path);
    return f != NULL
           && plane_file_parse(f->data, (size_t)f->len, out, &work).err
                  == PLANE_FILE_OK;
}

/* The plane on a row of the page. */
static const char *row_name(int row)
{
    uint8_t n = 0u;
    const plane_entry_t *e = plane_ctl_planes(&n);
    return (row < (int)n) ? e[row].name : "";
}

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

/* The amber ring beside a dot whose target is @r. */
static bool ring_at(gfx_rect_t r)
{
    const int x = r.x + r.w / 2 + PLANE_ART_DOT + 3, y = r.y + r.h / 2;
    return ink_in(gfx_rect_make(x, y, 1, 1), UI_BAND_H, UI_WARN) == 1u;
}

static void type_text(const char *text)
{
    (void)snprintf(pl_v.tk.text, sizeof(pl_v.tk.text), "%s", text);
    pl_v.tk.len = (int)strlen(text);
    pl_v.tk.cur = pl_v.tk.len;
}

static void key(int k)
{
    const gfx_rect_t r = ui_textkey_key_rect(&pl_v.tk, k);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(2);
}

static void pad(ui_key_t k)
{
    const gfx_rect_t r = ui_keypad_key_rect(&pl_v.kp, k);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(2);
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
    CHECK_STR_EQ(band_text(), "THIS CHARACTER IS NOT ALLOWED IN A PLANE'S NAME");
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
    CHECK_STR_EQ(at(PLANE_K_FLAP_R1)->servo, "KST_X10-00001");
    tap(PLANE_C_DOT, PLANE_K_FLAP_L1);
    tap(PLANE_C_TYPE_ID, 0);
    CHECK_STR_EQ(pl_v.tk.text, "KST_X10-");     /* the prefix typed last */
    type_text("KST_X10-00001");
    key(UI_TK_OK);
    CHECK_STR_EQ(band_text(), "KST_X10-00001 IS AT FLAP RIGHT ALREADY");
    CHECK_STR_EQ(at(PLANE_K_FLAP_L1)->servo, "");
    tap(PLANE_C_SELECT, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_SERVOS);
    draw();
    tap(PLANE_C_POP_ROW, 1);
    CHECK_STR_EQ(at(PLANE_K_FLAP_L1)->servo, "KST_X10-00007");
    tap(PLANE_C_SELECT, 0);
    tap(PLANE_C_POP_CLOSE, 0);
    CHECK_STR_EQ(at(PLANE_K_FLAP_L1)->servo, "KST_X10-00007");
    tap(PLANE_C_SELECT, 0);
    tap(PLANE_C_POP_ROW, 0);
    CHECK_STR_EQ(at(PLANE_K_FLAP_L1)->servo, "");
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
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 2);
    tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    CHECK_STR_EQ(band_text(), "P2 IS TAKEN BY AILERON LEFT");
    CHECK_EQ(at(PLANE_K_AILERON_R1)->port, PLANE_PORT_NONE);
    tap(PLANE_C_DOT, PLANE_K_AILERON_L1);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 0);
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, PLANE_PORT_NONE);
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
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 2);  /* nothing lost by the way */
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
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 2);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_BENCH);
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 1);
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_NODE);
    CHECK_STR_EQ(plane_ctl_plane()->node_name, "RSN9");
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, PLANE_PORT_NONE);
    tap(PLANE_C_CREATE, 0);                     /* DONE */
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 9);
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 9);
    /* Another node bound: the plane keeps its own as a third row. */
    settings_set_text(SET_TEXT_SNODE_ADDR, "A0:B1:C2:7F:3A:11 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "OTHER");
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_TARGET, 0);
    draw();
    tap(PLANE_C_POP_ROW, 2);
    CHECK_STR_EQ(plane_ctl_plane()->node_name, "RSN9");
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK_STR_EQ(plane_ctl_plane()->node_name, "OTHER");
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 9);  /* node to node: the wiring */
    tap(PLANE_C_TARGET, 0);
    tap(PLANE_C_POP_ROW, 0);
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_BENCH);
    tap(PLANE_C_TARGET, 0);                     /* no port set: at once */
    tap(PLANE_C_POP_ROW, 1);
    CHECK_EQ(plane_ctl_plane()->target, PLANE_ON_NODE);
}

/* A surface taken away with a servo on it: SAVE says what goes and asks; the
 * file and the memory agree after it, and BACK changes nothing. */
TEST_CASE(a_save_asks_before_a_removed_surfaces_servo_goes)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_DOT, PLANE_K_FLAP_L1);
    tap(PLANE_C_TYPE_ID, 0);
    type_text("KST_X10-00001");
    key(UI_TK_OK);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_ANGLES, 0);
    tap(PLANE_C_GOAL, plane_goal_arg(PLANE_G_FLAPS, PLANE_CELL_UP));
    pad(UI_KEY_9);
    pad(UI_KEY_OK);
    tap(PLANE_C_DONE, 0);
    tap(PLANE_C_SAVE, 0);
    CHECK(!plane_ctl_dirty());
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 0u));
    tap(PLANE_C_CREATE, 0);                     /* DONE */
    unsigned places = 0u, groups = 0u;
    CHECK(plane_hidden(plane_ctl_plane(), &places, &groups));
    CHECK_EQ(places, 1);
    CHECK_EQ(groups, 1);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_LOSE);
    CHECK(!shows(PLANE_C_DISCARD, 0));
    draw();
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(p.count[PLANE_ASK_FLAPS], 1);
    tap(PLANE_C_STAY, 0);
    CHECK(plane_ctl_dirty());
    /* Back on the drawing with the flaps again: the servo is there. */
    tap(PLANE_C_SURFACES, 0);
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 1u));
    CHECK_STR_EQ(at(PLANE_K_FLAP_L1)->servo, "KST_X10-00001");
    tap(PLANE_C_COUNT, plane_count_arg(PLANE_ASK_FLAPS, 0u));
    tap(PLANE_C_CREATE, 0);
    /* The question of the way out leads to the same one, and SAVE WITHOUT
     * THEM leaves then. */
    CHECK(ui_router_home());
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_LOSE);
    CHECK(ui_router_home());                    /* closed: no way out */
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    tap(PLANE_C_SAVE, 0);
    g_card.room = 1u;                           /* a save that fails */
    tap(PLANE_C_KEEP, 0);
    CHECK_STR_EQ(band_text(), "THE CARD IS FULL: NOT SAVED");
    CHECK(plane_hidden(plane_ctl_plane(), NULL, NULL));
    g_card.room = 1u << 20;
    tap(PLANE_C_SAVE, 0);
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(!plane_ctl_dirty());
    CHECK(!plane_hidden(plane_ctl_plane(), NULL, NULL));
    CHECK(on_card("Discus", &p));
    CHECK_EQ(p.count[PLANE_ASK_FLAPS], 0);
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
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    }
    CHECK(plane_goals(plane_ctl_plane(), PLANE_G_AILERONS, &g));
    CHECK_EQ(g.throw_ddeg[1], 90);
    CHECK_EQ(g.tol_ddeg, 10);
    CHECK_EQ(g.reserve_pct, 5);
    CHECK_EQ(g.length_mm, 4);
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
    CHECK_STR_EQ(at(PLANE_K_OTHER_1)->name, "tow hook");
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
    CHECK_STR_EQ(at(PLANE_K_AILERON_L1)->servo, "");
    (void)band_text();
    tap(PLANE_C_SCAN, 0);
    CHECK(plane_screen_scanning());
    draw();
    CHECK(scan_flow_line("kst_x10-00001", false, 10000u));
    CHECK_STR_EQ(at(PLANE_K_AILERON_L1)->servo, "KST_X10-00001");
    CHECK_STR_EQ(servo_active_id(), "KST_X10-00009");
    CHECK_EQ(plane_screen_chosen(), PLANE_K_FLAP_L1);
    draw();
    CHECK(scan_flow_line("https://example.org", false, 14000u));
    CHECK_STR_EQ(band_text(), "NO SERVO ID: https://example.org");
    CHECK(scan_flow_line("x", true, 14000u));
    CHECK_STR_EQ(band_text(), "THE LABEL IS TOO LONG FOR A SERVO ID");
    CHECK(scan_flow_line("KST_X10-00001", false, 20000u));
    CHECK_STR_EQ(band_text(), "KST_X10-00001 IS AT AILERON LEFT ALREADY");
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
    CHECK_STR_EQ(band_text(), "KST_X10-00001 IS AT AILERON LEFT ALREADY");
    CHECK(!plane_screen_scan(NULL, false, 0u));
}

TEST_CASE(a_card_pulled_out_leaves_the_plane_and_a_later_save_works)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 3);
    g_card.mounted = false;
    frames(3);
    draw();
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 3);
    tap(PLANE_C_SELECT, 0);
    CHECK_STR_EQ(band_text(), "No SD card.");
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(),
                 "NO SD CARD: THE PLANE STAYS HERE UNTIL IT IS SAVED");
    CHECK(plane_ctl_dirty());
    g_card.mounted = true;
    ++g_card.mount;
    frames(3);
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(), "Discus SAVED");
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 3);
    /* On LIST the rows go with the card and come with the next one. */
    CHECK(ui_router_home());
    frames(3);
    CHECK(shows(PLANE_C_ROW, 0));
    g_card.mounted = false;
    frames(3);
    draw();
    CHECK(!shows(PLANE_C_ROW, 0));
    pcard_fresh();
    g_card.mount = 9u;
    const plane_t q = fresh(PLANE_DELTA);
    pcard_plane("A", &q);
    pcard_plane("B", &q);
    frames(3);
    CHECK(shows(PLANE_C_ROW, 1));
    /* The list of servos goes with its card. */
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SELECT, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_SERVOS);
    ++g_card.mount;
    frames(2);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
}

TEST_CASE(a_full_card_is_said_and_the_changes_stay)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    g_card.room = pcard_used();
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(), "THE CARD IS FULL: NOT SAVED");
    CHECK(plane_ctl_dirty());
    CHECK(ui_router_home());
    draw();
    tap(PLANE_C_KEEP, 0);           /* a save that fails does not leave */
    CHECK_STR_EQ(band_text(), "THE CARD IS FULL: NOT SAVED");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    g_card.room = 1u << 20;
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(!plane_ctl_dirty());
    g_card.deny = true;
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_SAVE, 0);
    CHECK_STR_EQ(band_text(), "THE CARD IS WRITE-PROTECTED: NOT SAVED");
}

TEST_CASE(a_damaged_file_is_shown_and_not_opened)
{
    with_glider();
    pcard_put("Planes/Discus/plane.csv", "rcbench plane, format 1\nend\n",
              28u);
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    draw();
    CHECK(shows(PLANE_C_ROW, 0));
    tap(PLANE_C_ROW, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(band_text(), "DAMAGED: REPAIR OR DELETE plane.csv IN FILES");
    /* Damaged between the list and the tap: the read says so. */
    with_glider();
    pcard_put("Planes/Discus/plane.csv", "x", 1u);
    tap(PLANE_C_ROW, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(band_text(), "plane.csv, line 1: not a plane's file");
    with_glider();
    pcard_find("Planes/Discus/plane.csv")->used = false;
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THE PLANE IS NOT ON THIS CARD");
}

/* Every reason a file is refused for has words, in both languages. */
TEST_CASE(every_reason_has_its_words)
{
    char buf[96];
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int e = PLANE_FILE_ERR_ARG; e <= (int)PLANE_FILE_ERR_RULE; ++e) {
            (void)pl_file_text((plane_file_err_t)e, 1234u, buf, sizeof(buf));
            CHECK(gfx_text_cells(buf) <= 62);
            CHECK(strlen(buf) > 20u);
        }
        for (int st = PLANE_ST_ARG; st <= (int)PLANE_ST_CHANGED; ++st) {
            CHECK(pl_store_text((plane_st_t)st)[0] != '\0');
        }
        for (int r = PLANE_ERR_ARG; r <= (int)PLANE_ERR_GROUP; ++r) {
            CHECK(gfx_text_cells(pl_rule_text((plane_err_t)r)) <= 60);
        }
        for (int n = FM_NAME_EMPTY; n <= (int)FM_NAME_RESERVED; ++n) {
            CHECK(pl_name_text((fm_name_t)n)[0] != '\0');
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(unsaved_changes_are_asked_about_and_kept)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_pop(), PLANE_POP_LEAVE);
    draw();
    tap(PLANE_C_STAY, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(ui_router_home());
    CHECK(ui_router_home());                    /* closes the question */
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    /* Off the screen another way and back: the plane and its changes. */
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_PLANE);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 1);
    CHECK(plane_ctl_dirty());
    CHECK(ui_router_home());
    tap(PLANE_C_KEEP, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 1);
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 4);
    CHECK(ui_router_home());
    tap(PLANE_C_DISCARD, 0);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 1);
    tap(PLANE_C_ROW, 0);
    CHECK(ui_router_home());                    /* nothing changed: at once */
    frames(3);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
}

/* The hold on OVERWRITE for @p s seconds. */
static void hold_overwrite(float s)
{
    const gfx_rect_t r = plane_screen_part(PLANE_C_KEEP, 0);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    for (float t = 0.0f; t < s; t += 0.05f) {
        ui_router_tick(0.05f);
        draw();
    }
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
    frames(3);
}

TEST_CASE(a_file_changed_by_another_hand_is_asked_about)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    plane_t other = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&other, PLANE_ASK_FLAPS, 2u), PLANE_OK);
    pcard_plane("Discus", &other);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    draw();
    hold_overwrite(1.0f);
    CHECK_STR_EQ(band_text(), "HOLD OVERWRITE FOR 2s");
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    hold_overwrite(2.2f);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(p.count[PLANE_ASK_FLAPS], 1);
    /* READ AGAIN takes the card's. */
    pcard_plane("Discus", &other);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 2);
    tap(PLANE_C_SAVE, 0);
    tap(PLANE_C_DISCARD, 0);
    CHECK_EQ(plane_ctl_plane()->count[PLANE_ASK_FLAPS], 2);
    CHECK(!plane_ctl_dirty());
}

/* READ AGAIN on a file that does not read, and without a card: the plane and
 * its changes stay, and can still be saved. */
TEST_CASE(read_again_that_fails_keeps_the_plane)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    pcard_put("Planes/Discus/plane.csv", "x", 1u);
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    tap(PLANE_C_DISCARD, 0);                    /* READ AGAIN */
    CHECK_STR_EQ(band_text(), "plane.csv, line 1: not a plane's file");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 1);
    CHECK(plane_ctl_dirty());
    tap(PLANE_C_SAVE, 0);
    CHECK_EQ(plane_screen_pop(), PLANE_POP_CHANGED);
    g_card.mounted = false;
    tap(PLANE_C_DISCARD, 0);
    CHECK_STR_EQ(band_text(), "No SD card.");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK(plane_ctl_dirty());
    g_card.mounted = true;
    ++g_card.mount;
    frames(3);
    tap(PLANE_C_SAVE, 0);
    hold_overwrite(2.2f);
    static plane_t p;
    CHECK(on_card("Discus", &p));
    CHECK_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->port, 1);
}

/* The next request out and its answer held back, as a slow card does it. */
static plane_done_t g_late;
static void ask_only(void)
{
    const plane_feed_t feed = { g_card.mounted, g_card.mount };
    plane_req_t req;
    CHECK(plane_ctl_tick(&feed, &req));
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &g_late);
}

/* A press and a release without a frame between or after. */
static void tap_now(plane_ctl_id_t id, int arg)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN);
    touch_at(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP);
}

/* CREATE while its save is under way: name, counts, target, CANCEL and the
 * home tag stand still, a second CREATE asks for nothing, and the plane is
 * the file that was written. */
TEST_CASE(a_new_plane_stands_still_while_it_is_created)
{
    pcard_fresh();
    const plane_t other = fresh(PLANE_DELTA);
    pcard_plane("Other", &other);
    on_plane();
    tap(PLANE_C_NEW, 0);
    tap(PLANE_C_TYPE, PLANE_GLIDER);
    plane_ctl_set_name("Wing");
    tap_now(PLANE_C_CREATE, 0);
    ask_only();
    draw();
    tap_now(PLANE_C_CREATE, 0);
    static const struct {
        plane_ctl_id_t id;
        int            arg;
    } k_still[] = {
        { PLANE_C_NAME, 0 }, { PLANE_C_TARGET, 0 }, { PLANE_C_CANCEL, 0 },
        { PLANE_C_COUNT, (int)PLANE_ASK_FLAPS * 8 + 2 },
    };
    for (size_t i = 0u; i < sizeof(k_still) / sizeof(k_still[0]); ++i) {
        (void)band_text();
        tap_now(k_still[i].id, k_still[i].arg);
        CHECK_STR_EQ(band_text(), "SAVING");
        CHECK_EQ(plane_screen_pop(), PLANE_POP_NONE);
        CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    }
    CHECK_EQ(plane_ctl_plane()->count[PLANE_ASK_FLAPS], 1);
    CHECK(ui_router_home());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
    plane_ctl_set_name("Other");                /* past the screen */
    plane_ctl_done(&g_late);
    CHECK_STR_EQ(plane_ctl_name(), "Wing");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    const plane_feed_t feed = { true, g_card.mount };
    plane_req_t req;
    CHECK(!plane_ctl_tick(&feed, &req));        /* one save, not two */
}

/* The rows show once the page is whole: more folders than one request looks
 * into stand between the two planes. */
TEST_CASE(a_page_read_in_parts_shows_no_row_before_its_end)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_DELTA);
    pcard_plane("A", &p);
    char path[24];
    for (unsigned i = 0u; i < 8u; ++i) {
        (void)snprintf(path, sizeof(path), "Planes/B%u", i);
        pcard_dir(path);
    }
    pcard_plane("C", &p);
    on_plane();
    plane_ctl_ask_list();
    ask_only();
    plane_ctl_done(&g_late);
    CHECK_EQ(g_late.count, 1);
    CHECK(!shows(PLANE_C_ROW, 0));
    ask_only();
    plane_ctl_done(&g_late);
    CHECK_STR_EQ(row_name(0), "A");
    CHECK_STR_EQ(row_name(1), "C");
}

/* A save asked on the drawing answers on EDIT PLANE: the page stays. */
TEST_CASE(a_saves_answer_leaves_edit_plane_open)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    tap_now(PLANE_C_SAVE, 0);
    ask_only();
    tap_now(PLANE_C_SURFACES, 0);
    plane_ctl_done(&g_late);
    CHECK(!plane_ctl_dirty());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
}

/* SAVE in the question on the way out, and a change made before its answer:
 * the plane stays with that change. */
TEST_CASE(a_change_during_the_last_save_keeps_the_plane)
{
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    CHECK(ui_router_home());
    tap_now(PLANE_C_KEEP, 0);
    ask_only();
    pl_set_port(3u);
    plane_ctl_done(&g_late);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_PLANE);
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 3);
    CHECK(plane_ctl_dirty());
}

/* A plane read for a row, and a new one begun before the answer: the new
 * one stays. */
TEST_CASE(a_read_answered_late_takes_no_other_planes_place)
{
    with_glider();
    tap_now(PLANE_C_ROW, 0);
    ask_only();
    tap_now(PLANE_C_NEW, 0);
    tap_now(PLANE_C_TYPE, PLANE_DELTA);
    plane_ctl_done(&g_late);
    CHECK_EQ(plane_ctl_plane()->type, PLANE_DELTA);
    CHECK(plane_ctl_fresh());
    CHECK_STR_EQ(plane_ctl_name(), "");
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_SETUP);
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

/* A file of a newer format is not damaged, and neither is one the card does
 * not read: the advice differs. */
TEST_CASE(each_file_that_does_not_open_has_its_own_advice)
{
    static const char k_newer[] = "rcbench plane, format 2\nend\n";
    with_glider();
    pcard_put("Planes/Discus/plane.csv", k_newer, sizeof(k_newer) - 1u);
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THIS PLANE IS FROM A NEWER FIRMWARE: UPDATE THE "
                              "PANEL TO OPEN IT");
    g_card.fail_read = true;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THE CARD DOES NOT READ plane.csv: TAKE IT OUT "
                              "AND PUT IT IN AGAIN");
    /* Newer since the list was read. */
    with_glider();
    pcard_put("Planes/Discus/plane.csv", k_newer, sizeof(k_newer) - 1u);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(band_text(), "THIS PLANE IS FROM A NEWER FIRMWARE: UPDATE THE "
                              "PANEL TO OPEN IT");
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
    CHECK_EQ(at(PLANE_K_AILERON_L1)->port, 2);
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
    CHECK_EQ(ink_in(r, UI_BAND_H, UI_WARN), 0);
    ui_router_goto(SCREEN_PLANE);
    frames(3);
    tap(PLANE_C_ROW, 0);
    pl_set_port(2u);
    ui_router_goto(SCREEN_SERVO);
    frames(2);
    draw();
    CHECK(ink_in(r, UI_BAND_H, UI_WARN) > 50);
}

/* The chosen dot has its amber ring, the others none; the hint that the plane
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
                 "THE SCANNER IS OFF: SWITCH IT ON IN SETUP > SENSORS");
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

TEST_CASE(a_list_past_a_page_turns_round)
{
    pcard_fresh();
    const plane_t p = fresh(PLANE_DELTA);
    char name[8];
    for (int i = 0; i < 12; ++i) {
        (void)snprintf(name, sizeof(name), "P%02d", i);
        pcard_plane(name, &p);
    }
    for (unsigned i = 0u; i < 20u; ++i) {
        char path[48];
        (void)snprintf(path, sizeof(path), "Servos/%s", id_of(i + 1u));
        pcard_dir(path);
    }
    on_plane();
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_PREV, 0);                       /* round: the last five */
    CHECK_STR_EQ(row_name(0), "P07");
    CHECK_STR_EQ(row_name(4), "P11");
    draw();
    tap(PLANE_C_PREV, 0);
    CHECK_STR_EQ(row_name(0), "P02");
    tap(PLANE_C_PREV, 0);                       /* cut at the top: whole */
    CHECK_STR_EQ(row_name(0), "P00");
    CHECK_STR_EQ(row_name(4), "P04");
    tap(PLANE_C_NEXT, 0);
    CHECK_STR_EQ(row_name(0), "P05");
    tap(PLANE_C_NEXT, 0);
    CHECK_STR_EQ(row_name(1), "P11");
    CHECK(!shows(PLANE_C_ROW, 2));
    /* The page's planes go while another screen is up: the top again. */
    pcard_find("Planes/P10")->used = false;
    pcard_find("Planes/P10/plane.csv")->used = false;
    pcard_find("Planes/P11")->used = false;
    pcard_find("Planes/P11/plane.csv")->used = false;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(6);
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_NEXT, 0);
    CHECK_STR_EQ(row_name(0), "P05");
    CHECK_STR_EQ(row_name(4), "P09");
    tap(PLANE_C_NEXT, 0);                       /* round to the top */
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_NEXT, 0);
    ++g_card.mount;                             /* another card: the top */
    frames(6);
    CHECK_STR_EQ(row_name(0), "P00");
    tap(PLANE_C_NEXT, 0);
    tap(PLANE_C_ROW, 0);
    CHECK_STR_EQ(plane_ctl_name(), "P05");
    tap(PLANE_C_SELECT, 0);
    tap(PLANE_C_POP_NEXT, 0);
    draw();
    CHECK(shows(PLANE_C_POP_ROW, 6));
    CHECK(!shows(PLANE_C_POP_ROW, 7));
    tap(PLANE_C_POP_PREV, 0);
    tap(PLANE_C_POP_NEXT, 0);
    tap(PLANE_C_POP_ROW, 6);
    CHECK_STR_EQ(at(PLANE_K_ELEVON_L1)->servo, id_of(1u));
}

/* 48 empty folders before the only plane: it is on the first page. */
TEST_CASE(empty_folders_hide_no_plane)
{
    pcard_fresh();
    char path[32];
    for (unsigned i = 0u; i < 48u; ++i) {
        (void)snprintf(path, sizeof(path), "Planes/A%02u", i);
        pcard_dir(path);
    }
    const plane_t p = fresh(PLANE_DELTA);
    pcard_plane("Bee", &p);
    on_plane();
    frames(12);
    CHECK_STR_EQ(row_name(0), "Bee");
    CHECK(!shows(PLANE_C_NEXT, 0));
    /* None at all is an end too. */
    pcard_find("Planes/Bee/plane.csv")->used = false;
    ui_router_goto(SCREEN_SERVO);
    ui_router_goto(SCREEN_PLANE);
    frames(30);
    CHECK_EQ(plane_ctl_list_state(), PLANE_LIST_READY);
    CHECK_STR_EQ(row_name(0), "");
}

/* A list that arrives under the finger: the press on a row is off. */
TEST_CASE(a_press_on_a_row_takes_no_row_of_the_next_list)
{
    static plane_done_t done;
    with_glider();
    pcard_dir("Servos/KST_X10-00003");
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_SELECT, 0);
    const gfx_rect_t r = plane_screen_part(PLANE_C_POP_ROW, 1);
    CHECK(!gfx_rect_empty(r));
    touch_at(r.x + 20, r.y + 20, TOUCH_EVENT_DOWN);
    memset(&done, 0, sizeof(done));
    done.op = (uint8_t)PLANE_REQ_SERVOS;
    done.count = 2u;
    done.total = 2u;
    (void)snprintf(done.servo[0], sizeof(done.servo[0]), "%s", id_of(9u));
    (void)snprintf(done.servo[1], sizeof(done.servo[1]), "%s", id_of(8u));
    plane_ctl_done(&done);
    touch_at(r.x + 20, r.y + 20, TOUCH_EVENT_UP);
    CHECK_STR_EQ(at(PLANE_K_AILERON_L1)->servo, "");
    CHECK_EQ(plane_screen_pop(), PLANE_POP_SERVOS);
    /* While one is read only NO SERVO can be tapped. */
    plane_ctl_ask_servos();
    CHECK(shows(PLANE_C_POP_ROW, 0));
    CHECK(!shows(PLANE_C_POP_ROW, 1));
    tap(PLANE_C_POP_CLOSE, 0);
    /* LIST the same. */
    CHECK(ui_router_home());
    frames(3);
    const gfx_rect_t q = plane_screen_part(PLANE_C_ROW, 0);
    CHECK(!gfx_rect_empty(q));
    touch_at(q.x + 20, q.y + 20, TOUCH_EVENT_DOWN);
    plane_ctl_ask_list();
    CHECK(!shows(PLANE_C_ROW, 0));
    frames(3);
    touch_at(q.x + 20, q.y + 20, TOUCH_EVENT_UP);
    frames(3);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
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

/* An edit made while the save is on the card's task stays unsaved, and an
 * answer for a plane dropped since changes nothing. */
TEST_CASE(an_answer_is_for_the_plane_it_was_asked_for)
{
    static plane_done_t done;
    with_glider();
    tap(PLANE_C_ROW, 0);
    tap(PLANE_C_PORT, 0);
    tap(PLANE_C_POP_ROW, 1);
    plane_feed_t feed = { true, g_card.mount };
    plane_req_t req;
    plane_ctl_ask_save(false);
    CHECK(plane_ctl_tick(&feed, &req));
    CHECK(!plane_ctl_tick(&feed, &req));        /* one at a time */
    pl_set_port(2u);
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &done);
    plane_ctl_done(&done);
    CHECK(plane_ctl_dirty());
    CHECK(!plane_ctl_saving());
    plane_ctl_ask_save(false);
    CHECK(plane_ctl_tick(&feed, &req));
    plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &done);
    plane_ctl_new(PLANE_DELTA);
    plane_ctl_done(&done);
    CHECK(plane_ctl_fresh());
    CHECK(plane_ctl_dirty());
    CHECK(!plane_ctl_tick(NULL, &req));
    plane_ctl_done(NULL);
}

/* The colour inside a dot's ring, left of its text. */
static gfx_color_t dot_fill(plane_key_t key)
{
    const gfx_rect_t r = plane_screen_part(PLANE_C_DOT, (int)key);
    const int x = r.x + r.w / 2, y = UI_BAND_H + r.y + r.h / 2 + 16;
    return g_fb[(size_t)y * UI_PANEL_W + (size_t)x];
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

/* What was asked for goes with the card: neither a read nor a list waits
 * for the next card and lands on another page then. */
TEST_CASE(a_request_not_sent_ends_with_its_card)
{
    with_glider();
    plane_ctl_ask_open("Discus");
    CHECK(plane_ctl_opening());
    g_card.mounted = false;
    frames(3);
    CHECK(!plane_ctl_opening());
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK_STR_EQ(band_text(), "No SD card.");
    g_card.mounted = true;
    ++g_card.mount;
    frames(5);
    CHECK_EQ(plane_screen_page(), PLANE_PAGE_LIST);
    CHECK(shows(PLANE_C_ROW, 0));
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
        PLANE_POP_UNPLUG,
    };
    with_glider();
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
    RUN(the_hubs_wide_tile_opens_it_and_the_home_tag_returns);
    RUN(a_new_plane_is_named_counted_and_saved_by_create);
    RUN(a_servo_is_typed_selected_and_taken_off);
    RUN(a_port_stands_at_one_position);
    RUN(a_target_is_the_bench_the_bound_node_or_the_planes_own);
    RUN(a_save_asks_before_a_removed_surfaces_servo_goes);
    RUN(the_angles_are_one_set_a_group);
    RUN(a_servo_without_a_surface_has_a_name_in_place_of_angles);
    RUN(next_goes_round_the_open_positions);
    RUN(scan_fills_one_servo_after_the_other);
    RUN(a_repeated_label_counts_once_over_the_clocks_wrap);
    RUN(a_card_pulled_out_leaves_the_plane_and_a_later_save_works);
    RUN(a_full_card_is_said_and_the_changes_stay);
    RUN(a_damaged_file_is_shown_and_not_opened);
    RUN(every_reason_has_its_words);
    RUN(unsaved_changes_are_asked_about_and_kept);
    RUN(a_file_changed_by_another_hand_is_asked_about);
    RUN(read_again_that_fails_keeps_the_plane);
    RUN(a_new_plane_stands_still_while_it_is_created);
    RUN(a_page_read_in_parts_shows_no_row_before_its_end);
    RUN(a_saves_answer_leaves_edit_plane_open);
    RUN(a_change_during_the_last_save_keeps_the_plane);
    RUN(a_read_answered_late_takes_no_other_planes_place);
    RUN(a_question_ends_the_scan);
    RUN(each_file_that_does_not_open_has_its_own_advice);
    RUN(the_same_choice_again_changes_nothing);
    RUN(the_hub_shows_a_plane_that_is_not_saved);
    RUN(the_chosen_dot_and_a_vertical_hinge_show);
    RUN(a_target_that_is_not_there_is_named);
    RUN(scan_needs_the_scanner_on);
    RUN(what_the_page_shows_paints_it_again);
    RUN(a_lists_rows_say_what_is_taken_and_what_is_chosen);
    RUN(a_list_past_a_page_turns_round);
    RUN(empty_folders_hide_no_plane);
    RUN(a_press_on_a_row_takes_no_row_of_the_next_list);
    RUN(a_press_acts_on_its_release_there_and_only_once);
    RUN(the_home_tag_climbs_the_new_planes_pages);
    RUN(an_answer_is_for_the_plane_it_was_asked_for);
    RUN(the_dots_show_what_a_position_has);
    RUN(a_second_contact_presses_nothing);
    RUN(a_request_not_sent_ends_with_its_card);
    RUN(the_guide_marks_what_shows);
    RUN(the_dial_has_every_control_with_a_label);
    return test_summary("plane_screen");
}
