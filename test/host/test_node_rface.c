/*
 * The round node's faces (firmware/node/main/node_rface.c, node_aface.c):
 * the boot face, METER, EXTREMES, the ANGLE face, SETUP, CALIBRATE, the
 * update and the power latch's messages of the Waveshare
 * ESP32-S3-Touch-LCD-1.85, as scenes of the round GUI drawn at 360 x 360.
 *
 * The failures this is about: a string drawn outside radius 150 of the
 * round glass or cut short, a reading outside its cell, in either
 * language and at the readings' extremes; SETUP opened while a panel is
 * linked; a choice, a shunt or a name taken on a HOLD that should drop it;
 * a shunt or a name outside the node's rules; the boot face that never
 * ends in the POWER role; an I2C scan that names the board's own parts as
 * unknown; a current ring that runs clockwise for a negative current; an
 * angle ring that runs the wrong way, past half a turn or not at all; a
 * travel in mm from the wrong LENGTH; a ZERO taken while the panel holds
 * it; a CALIBRATE that goes on before its face is taken.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <stdio.h>

#include "dial_text.h"
#include "dk518_face.h"
#include "dkr_face.h"
#include "ncore_role.h"
#include "node_rface.h"
#include "ui_theme.h"

/** @brief The frame faces are drawn into. */
static gfx_color_t s_fb[DK518_SIZE * DK518_SIZE];

/** @brief The board's parts, as node_rdisp.c gives them. */
static const nscan_part_t k_parts[] = {
    { 0x20u, "TCA9554" }, { 0x51u, "PCF85063" }, { 0x6Bu, "QMI8658" },
};

/** @brief What the strings of one face did. */
typedef struct {
    int  strings;  /**< strings drawn */
    int  outside;  /**< strings with a cell outside DK518_R_TEXT */
    int  off_cell; /**< cell strings outside their cell */
    char first_bad[48]; /**< the first bad string */
} seen_t;

/** @brief dk518_seen_fn: checks each string. @param ctx seen_t
 *  @param t the string */
static void on_seen(void *ctx, const dk518_seen_t *t)
{
    seen_t *s = ctx;
    ++s->strings;
    bool bad = false;
    if (!dk518_box_inside(t->box, DK518_R_TEXT)) {
        ++s->outside;
        bad = true;
    }
    if (t->cell >= 0) {
        const gfx_rect_t c = dk518_cell_rect(t->cell);
        if (t->box.x < c.x || t->box.y < c.y
            || t->box.x + t->box.w > c.x + c.w
            || t->box.y + t->box.h > c.y + c.h) {
            ++s->off_cell;
            bad = true;
        }
    }
    if (bad && s->first_bad[0] == '\0') {
        snprintf(s->first_bad, sizeof s->first_bad, "%s", t->s);
    }
}

/** @brief The C6-1.47's frame the same faces are drawn into. */
static gfx_color_t s_rfb[DKR_W * DKR_H];

/** @brief What the strings of one face did on the rectangle. */
typedef struct {
    int  strings;  /**< strings drawn */
    int  outside;  /**< strings outside the text area (DKR_TEXT_IN) */
    int  off_cell; /**< cell strings outside their cell */
    int  overlaps; /**< strings whose ink covers another's */
    gfx_rect_t box[48]; /**< the ink boxes drawn so far */
    char first_bad[48]; /**< the first bad string */
} rseen_t;

/** @brief dkr_seen_fn: checks each string. @param ctx rseen_t
 *  @param t the string */
static void on_rseen(void *ctx, const dkr_seen_t *t)
{
    rseen_t *s = ctx;
    ++s->strings;
    bool bad = false;
    if (!dkr_box_inside(t->box, t->in)) {
        ++s->outside;
        bad = true;
    }
    if (t->cell >= 0) {
        const gfx_rect_t c = dkr_cell_rect(t->cell);
        if (t->box.x < c.x || t->box.y < c.y
            || t->box.x + t->box.w > c.x + c.w
            || t->box.y + t->box.h > c.y + c.h) {
            ++s->off_cell;
            bad = true;
        }
    }
    /* The ink: a font's cell has blank rows above the capitals and below
     * the descenders, a quarter of its height each, which the lines of
     * one block share. */
    const gfx_rect_t ink = gfx_rect_make(t->box.x, t->box.y + t->box.h / 4,
                                         t->box.w, t->box.h - t->box.h / 2);
    for (int k = 0; k < s->strings - 1 && k < 48; ++k) {
        gfx_rect_t o;
        if (gfx_rect_intersect(s->box[k], ink, &o)) {
            ++s->overlaps;
            bad = true;
        }
    }
    if (s->strings - 1 < 48) {
        s->box[s->strings - 1] = ink;
    }
    if (bad && s->first_bad[0] == '\0') {
        snprintf(s->first_bad, sizeof s->first_bad, "%s", t->s);
    }
}

/**
 * @brief Draw a scene on the C6-1.47's 172 x 320 display and check every
 *        string.
 * @param sc   the scene
 * @param what its name in a failure
 * @return true when every string lies inside the rounded text area, every
 *         cell string inside its cell, none over another, and nothing was
 *         cut short
 */
static bool fits_rect(const dial_scene_t *sc, const char *what)
{
    dkr_render_t r;
    gfx_canvas_t c;
    rseen_t s;
    memset(&s, 0, sizeof s);
    dkr_render_init(&r);
    r.seen = on_rseen;
    r.seen_ctx = &s;
    gfx_canvas_init(&c, s_rfb, DKR_W, DKR_H, 0);
    if (dkr_render_scene(&r, &c, sc) != DKR_DRAWN) {
        printf("    %s: not drawn on 172 x 320\n", what);
        return false;
    }
    if (s.outside != 0 || s.off_cell != 0 || s.overlaps != 0
        || r.shortened != 0u || s.strings == 0) {
        printf("    %s (lang %u, 172 x 320): %d outside, %d off their cell,"
               " %d over another, %u cut, first \"%s\"\n", what,
               (unsigned)sc->lang, s.outside, s.off_cell, s.overlaps,
               (unsigned)r.shortened, s.first_bad);
        return false;
    }
    return true;
}

/**
 * @brief Draw a scene on the round display and on the C6-1.47's, and
 *        check every string on both.
 * @param sc the scene
 * @param what its name in a failure
 * @return true when every string lies inside radius 150, every cell string
 *         inside its cell, and nothing was cut short
 */
static bool fits(const dial_scene_t *sc, const char *what)
{
    dk518_render_t r;
    gfx_canvas_t c;
    seen_t s;
    memset(&s, 0, sizeof s);
    dk518_render_init(&r);
    r.seen = on_seen;
    r.seen_ctx = &s;
    gfx_canvas_init(&c, s_fb, DK518_SIZE, DK518_SIZE, 0);
    if (dk518_render_scene(&r, &c, sc) != DK518_DRAWN) {
        printf("    %s: not drawn\n", what);
        return false;
    }
    if (s.outside != 0 || s.off_cell != 0 || r.shortened != 0u
        || s.strings == 0) {
        printf("    %s (lang %u): %d outside, %d off their cell, %u cut, "
               "first \"%s\"\n", what, (unsigned)sc->lang, s.outside,
               s.off_cell, (unsigned)r.shortened, s.first_bad);
        return false;
    }
    return fits_rect(sc, what);
}

/** @brief The values in force: no name, AUTO, 200µΩ, LIGHT OFF.
 *  @param v receives them */
static void vals_def(nst_vals_t *v)
{
    memset(v, 0, sizeof *v);
    v->i228 = RCNODE_I228_AUTO;
    v->shunt = 200u;
    v->light = NST_LIGHT_OFF;
    v->range = RCNODE_RANGE_AUTO;
}

/** @brief A POWER node at t 0 with both roles offered.  @param s the state */
static void power_node(nrf_t *s)
{
    nst_vals_t v;
    vals_def(&v);
    nrf_init(s, &v, RCNODE_ROLE_POWER,
             (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                       | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)),
             k_parts, sizeof k_parts / sizeof k_parts[0], 0u);
}

/** @brief A run on a 6S pack.  @param l receives the readings
 *  @param lang RCNODE_LANG_* */
static void live_run(nrf_live_t *l, uint8_t lang)
{
    memset(l, 0, sizeof *l);
    l->lang = lang;
    nv_stats_t st;
    nv_stats_init(&st);
    nv_stats_add(&st, 25150, 200000);
    nv_stats_add(&st, 21480, 68400000);
    nv_stats_frame(&st, &l->f);
    nv_stats_add(&st, 22180, 35240000);
    nv_stats_frame(&st, &l->f);
    l->acc = true;
    l->q_uc = 1234LL * 3600000LL;   /* 1234mAh */
    l->e_mj = 278LL * 360000LL;     /* 27.8Wh */
    l->temp_ok = true;
    l->temp_mdeg = 71500;
    l->fs_ma = nrf_fs_ma(200u, 0u);
    l->v_ref_mv = 25150;
    l->linked = true;
    l->rssi_ok = true;
    l->rssi = -65;
    l->batt_mv = 3950u;
    l->ble_name = "rcbench-pwr-3A10";
    l->version = "0.23.18";
    l->board = "WAVESHARE 1.85";
}

/** @brief A cell's value and unit.  @param s the scene @param i the cell
 *  @return its value and unit glued, in a static buffer */
static const char *cell_text(const dial_scene_t *s, int i)
{
    static char b[32];
    snprintf(b, sizeof b, "%s%s", s->cell[i].value, s->cell[i].unit);
    return b;
}

TEST_CASE(the_current_full_scale_follows_shunt_and_range)
{
    CHECK_EQ(nrf_fs_ma(200u, 0u), 819200);
    CHECK_EQ(nrf_fs_ma(200u, 1u), 204800);
    CHECK_EQ(nrf_fs_ma(10000u, 0u), 16384);
    CHECK_EQ(nrf_fs_ma(0u, 0u), 0);
}

TEST_CASE(the_boot_face_offers_setup_and_ends_after_10s)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    power_node(&s);
    live_run(&l, RCNODE_LANG_EN);
    l.linked = false;
    nrf_scene(&s, &l, 3000u, &sc);
    CHECK_EQ(sc.face, DIAL_FACE_OTHER);
    CHECK(sc.has_title);
    CHECK_STR_EQ(sc.title, "rcbench");
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: SETUP");
    CHECK_STR_EQ(sc.hint[1].text, "7s");
    CHECK(sc.ring[0].used);
    CHECK_EQ(sc.ring[0].end, gfx_ring_end(7000u, NRF_BOOT_MS));
    CHECK_EQ(nrf_tick(&s, NRF_BOOT_MS - 1u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_BOOT);
    CHECK_EQ(nrf_tick(&s, NRF_BOOT_MS, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_METER);
    /* A link ends the boot face at once. */
    power_node(&s);
    CHECK_EQ(nrf_tick(&s, 100u, true), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_METER);
}

TEST_CASE(setup_opens_from_the_boot_face_only_without_a_link)
{
    nrf_t s;
    power_node(&s);
    CHECK_EQ(nrf_press(&s, 500u, true), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_BOOT);
    CHECK(!nrf_in_setup(&s));
    nrf_turn(&s, 1, 600u);
    CHECK_EQ(nrf_hold(&s, 700u), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_BOOT);
    CHECK_EQ(nrf_press(&s, 800u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK(nrf_in_setup(&s));
    /* METER opens no SETUP. */
    power_node(&s);
    (void)nrf_tick(&s, NRF_BOOT_MS, false);
    CHECK_EQ(nrf_press(&s, NRF_BOOT_MS + 1u, false), NRF_ACT_NONE);
    CHECK_EQ(nrf_hold(&s, NRF_BOOT_MS + 2u), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_METER);
}

TEST_CASE(another_role_keeps_the_boot_face_and_a_short_setup)
{
    nrf_t s;
    nst_vals_t v;
    uint8_t rows[NRF_ROW_N];
    vals_def(&v);
    nrf_init(&s, &v, RCNODE_ROLE_BALANCE,
             (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                       | NCORE_ROLE_BIT(RCNODE_ROLE_BALANCE)), NULL, 0u, 0u);
    (void)nrf_tick(&s, 3u * NRF_BOOT_MS, false);
    CHECK_EQ(s.mode, NRF_BOOT);
    (void)nrf_tick(&s, 3u * NRF_BOOT_MS, true);
    CHECK_EQ(s.mode, NRF_BOOT);
    CHECK_EQ(nrf_rows(&s, rows), 3u);
    CHECK_EQ(rows[0], NRF_ROW_ROLE);
    CHECK_EQ(rows[1], NRF_ROW_NAME);
    CHECK_EQ(rows[2], NRF_ROW_SAVE);
    nrf_live_t l;
    dial_scene_t sc;
    live_run(&l, RCNODE_LANG_EN);
    l.linked = false;
    nrf_scene(&s, &l, 3u * NRF_BOOT_MS, &sc);
    CHECK_STR_EQ(sc.block[1].text, "BALANCE");
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: SETUP");
    CHECK_STR_EQ(sc.hint[1].text, "");
    CHECK(!sc.ring[0].used);
    /* SETUP returns to the boot face, not to METER. */
    CHECK_EQ(nrf_press(&s, 3u * NRF_BOOT_MS, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_EQ(nrf_hold(&s, 3u * NRF_BOOT_MS), NRF_ACT_LEAVE);
    CHECK_EQ(s.mode, NRF_BOOT);
    (void)nrf_press(&s, 3u * NRF_BOOT_MS, false);
    nrf_turn(&s, 2, 3u * NRF_BOOT_MS);
    CHECK_EQ(nrf_press(&s, 3u * NRF_BOOT_MS, false), NRF_ACT_SAVE);
    CHECK_EQ(s.mode, NRF_BOOT);
    (void)nrf_press(&s, 3u * NRF_BOOT_MS, false);
    CHECK_EQ(nrf_tick(&s, 3u * NRF_BOOT_MS, true), NRF_ACT_LEAVE);
    CHECK_EQ(s.mode, NRF_BOOT);
    /* An image that offers no role opens no ROLE choice. */
    nrf_init(&s, &v, RCNODE_ROLE_BALANCE, 0u, NULL, 0u, 0u);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    power_node(&s);
    CHECK_EQ(nrf_rows(&s, rows), 8u);
    CHECK_EQ(rows[6], NRF_ROW_SCAN);
    CHECK_EQ(rows[7], NRF_ROW_SAVE);
}

TEST_CASE(meter_shows_six_readings_and_three_rings)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    power_node(&s);
    (void)nrf_tick(&s, NRF_BOOT_MS, true);
    live_run(&l, RCNODE_LANG_EN);
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_EQ(sc.face, DIAL_FACE_READING);
    CHECK_STR_EQ(sc.title, "POWER-3A10");
    CHECK_EQ(sc.pill, DIAL_PILL_WORD);
    CHECK_STR_EQ(sc.pill_text, "PANEL");
    CHECK_EQ(sc.bars, 3);
    CHECK(sc.batt_known);
    CHECK_EQ(sc.batt_pct, 72);
    CHECK(!sc.usb);
    CHECK_STR_EQ(cell_text(&sc, 0), "22.18V");
    CHECK_STR_EQ(cell_text(&sc, 1), "35.2A");
    CHECK_STR_EQ(cell_text(&sc, 2), "782W");
    CHECK_STR_EQ(cell_text(&sc, 3), "1234mAh");
    CHECK_STR_EQ(cell_text(&sc, 4), "27.8Wh");
    CHECK_STR_EQ(cell_text(&sc, 5), "71.5\xC2\xB0" "C");
    CHECK_EQ(sc.cell[0].color, UI_C_VOLT);
    CHECK_EQ(sc.cell[1].color, UI_C_CURR);
    CHECK_EQ(sc.cell[2].color, UI_C_POWER);
    /* Rings: the current of 819.2A full scale, the voltage of 25.15V x
     * 1.25, the power of their product. */
    CHECK(sc.ring[0].used && !sc.ring[0].ccw);
    CHECK_EQ(sc.ring[0].end, gfx_ring_end(35240u, 819200u));
    CHECK_EQ(sc.ring[1].end, gfx_ring_end(22180u, 31437u));
    CHECK_EQ(sc.ring[2].end, gfx_ring_end(781623u, 25753190u));
    CHECK(!sc.ring[3].used);
    CHECK_STR_EQ(sc.hint[0].text, "EDGE: MAX / MIN");
    /* A negative current runs its ring anticlockwise. */
    nv_stats_t st;
    nv_stats_init(&st);
    nv_stats_add(&st, 22000, -12000000);
    nv_stats_frame(&st, &l.f);
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK(sc.ring[0].ccw);
    CHECK_STR_EQ(cell_text(&sc, 1), "-12.0A");
    /* No window: dashes, NO SENSOR; no TMP1075: dashes. */
    memset(&l.f, 0, sizeof l.f);
    l.temp_ok = false;
    l.acc = false;
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    for (int i = 0; i < DIAL_CELLS; ++i) {
        CHECK_STR_EQ(cell_text(&sc, i), "--");
    }
    CHECK_STR_EQ(sc.hint[0].text, "NO SENSOR");
    CHECK_EQ(sc.hint[0].color, UI_C_WARN);
}

TEST_CASE(the_furniture_follows_the_link_name_and_cell)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    power_node(&s);
    (void)nrf_tick(&s, NRF_BOOT_MS, false);
    live_run(&l, RCNODE_LANG_DE);
    l.linked = false;
    l.batt_mv = 0u;
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_STR_EQ(sc.pill_text, "LOKAL");
    CHECK_EQ(sc.bars, 0);
    CHECK(sc.usb);
    CHECK(!sc.batt_known);
    CHECK_STR_EQ(sc.title, "LEISTUNG-3A10");
    /* A NAME is the title; a cell under 1.00V is USB. */
    strcpy(s.vals.name, "F5B-PACK");
    l.batt_mv = 999u;
    l.linked = true;
    l.rssi = -50;
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_STR_EQ(sc.title, "F5B-PACK");
    CHECK(sc.usb);
    CHECK_EQ(sc.bars, 4);
    /* No BLE name yet: the role's word alone. */
    s.vals.name[0] = '\0';
    l.ble_name = NULL;
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_STR_EQ(sc.title, "LEISTUNG");
}

TEST_CASE(a_rename_from_the_panel_reaches_the_title_and_setup)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    nst_vals_t v;
    power_node(&s);
    (void)nrf_tick(&s, NRF_BOOT_MS, true);
    live_run(&l, RCNODE_LANG_EN);
    vals_def(&v);
    strcpy(v.name, "F5B-PACK");
    nrf_vals(&s, &v);
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_STR_EQ(sc.title, "F5B-PACK");
    v.name[0] = '\0';
    nrf_vals(&s, &v);
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_STR_EQ(sc.title, "POWER-3A10");
    /* SETUP starts from the values in force; while open, its copy stays. */
    power_node(&s);
    strcpy(v.name, "NEW");
    nrf_vals(&s, &v);
    (void)nrf_press(&s, 100u, false);
    CHECK_STR_EQ(s.edit.name, "NEW");
    strcpy(v.name, "OTHER");
    nrf_vals(&s, &v);
    CHECK_STR_EQ(s.edit.name, "NEW");
    CHECK_STR_EQ(s.vals.name, "NEW");
    nrf_vals(NULL, &v);
    nrf_vals(&s, NULL);
}

TEST_CASE(extremes_show_highest_and_lowest_and_reset_on_press)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    power_node(&s);
    (void)nrf_tick(&s, NRF_BOOT_MS, true);
    CHECK_EQ(nrf_press(&s, NRF_BOOT_MS, true), NRF_ACT_NONE);
    nrf_turn(&s, 1, NRF_BOOT_MS);
    CHECK_EQ(s.mode, NRF_EXTREMES);
    live_run(&l, RCNODE_LANG_EN);
    nrf_scene(&s, &l, NRF_BOOT_MS, &sc);
    CHECK_EQ(sc.face, DIAL_FACE_READING);
    CHECK_STR_EQ(sc.cell[0].label, "VOLT MAX");
    CHECK_STR_EQ(cell_text(&sc, 0), "25.15V");
    CHECK_STR_EQ(cell_text(&sc, 1), "21.48V");
    CHECK_STR_EQ(cell_text(&sc, 2), "68.4A");
    CHECK_STR_EQ(cell_text(&sc, 3), "0.2A");
    CHECK_STR_EQ(cell_text(&sc, 5), "5.0W");
    CHECK(!sc.ring[0].used);
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: RESET ALL");
    CHECK_EQ(nrf_press(&s, NRF_BOOT_MS, true), NRF_ACT_RESET);
    nrf_turn(&s, -1, NRF_BOOT_MS);
    CHECK_EQ(s.mode, NRF_METER);
    nrf_turn(&s, -3, NRF_BOOT_MS);
    CHECK_EQ(s.mode, NRF_EXTREMES);
}

/** @brief Open SETUP on a fresh POWER node.  @param s the state */
static void open_setup(nrf_t *s)
{
    power_node(s);
    (void)nrf_press(s, 100u, false);
}

/** @brief Move the list's focus to a row.  @param s the state
 *  @param row nrf_row_t */
static void focus(nrf_t *s, unsigned row)
{
    nrf_turn(s, -20, 200u);
    nrf_turn(s, (int32_t)row, 200u);
}

TEST_CASE(the_list_moves_clamps_and_shows_the_focused_value)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    open_setup(&s);
    live_run(&l, RCNODE_LANG_EN);
    l.linked = false;
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_EQ(sc.face, DIAL_FACE_NAV);
    CHECK_STR_EQ(sc.title, "SETUP");
    CHECK_STR_EQ(sc.block[1].text, "ROLE");
    CHECK_STR_EQ(sc.block[3].text, "POWER");
    CHECK_EQ(sc.ticks, 8u);   /* the POWER role's rows */
    nrf_turn(&s, -5, 200u);
    CHECK_EQ(s.row, 0);
    nrf_turn(&s, 3, 200u);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "SHUNT");
    CHECK_STR_EQ(sc.block[3].text, "200u\xCE\xA9");
    CHECK_EQ(sc.tick_cur, 3);
    nrf_turn(&s, 50, 200u);
    CHECK_EQ(s.row, 7u);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "SAVE");
    /* HOLD leaves without saving. */
    CHECK_EQ(nrf_hold(&s, 300u), NRF_ACT_LEAVE);
    CHECK_EQ(s.mode, NRF_METER);
    CHECK(!nrf_in_setup(&s));
}

TEST_CASE(a_choice_is_taken_on_press_and_dropped_on_hold)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    open_setup(&s);
    live_run(&l, RCNODE_LANG_EN);
    /* ROLE: ANGLE taken. */
    CHECK_EQ(nrf_press(&s, 200u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_PICK);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.title, "ROLE");
    CHECK_STR_EQ(sc.block[1].text, "POWER");
    nrf_turn(&s, 1, 200u);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_EQ(s.role_edit, RCNODE_ROLE_ANGLE);
    /* INA228 ADDRESS: 0x45 turned to, then dropped by HOLD. */
    focus(&s, NRF_ROW_ADDR);
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 6, 200u);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "0x45");
    CHECK_EQ(nrf_hold(&s, 200u), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_EQ(s.edit.i228, RCNODE_I228_AUTO);
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 99, 200u);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.edit.i228, 0x4Fu);
    /* INA228 RANGE and LIGHT. */
    focus(&s, NRF_ROW_RANGE);
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 2, 200u);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.edit.range, RCNODE_RANGE_COARSE);
    focus(&s, NRF_ROW_LIGHT);
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 1, 200u);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.edit.light, NST_LIGHT_POWER);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[3].text, "POWER");
    /* The values in force stay until SAVE. */
    CHECK_EQ(s.vals.light, NST_LIGHT_OFF);
}

TEST_CASE(the_shunt_steps_by_its_size_and_stays_in_range)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    open_setup(&s);
    live_run(&l, RCNODE_LANG_EN);
    focus(&s, NRF_ROW_SHUNT);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.mode, NRF_SHUNT);
    nrf_turn(&s, -1, 200u);
    CHECK_EQ(s.shunt, 195u);
    nrf_turn(&s, -100, 200u);
    CHECK_EQ(s.shunt, RCNODE_SHUNT_MIN_UOHM);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_EQ(sc.face, DIAL_FACE_VALUE);
    CHECK_STR_EQ(sc.title, "SHUNT");
    CHECK_STR_EQ(sc.block[0].text, "50");
    CHECK_STR_EQ(sc.block[0].unit, "u\xCE\xA9");
    CHECK_EQ(sc.block[0].color, UI_C_WARN);
    nrf_turn(&s, 31, 200u);    /* 30 x 5 to 200, then 10 */
    CHECK_EQ(s.shunt, 210u);
    nrf_turn(&s, 1000, 200u);
    CHECK_EQ(s.shunt, RCNODE_SHUNT_MAX_UOHM);
    CHECK_EQ(nrf_hold(&s, 200u), NRF_ACT_NONE);
    CHECK_EQ(s.edit.shunt, 200u);
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 81, 200u);    /* 200 + 80 x 10 = 1000, + 50 */
    CHECK_EQ(s.shunt, 1050u);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_EQ(s.edit.shunt, 1050u);
}

TEST_CASE(the_name_is_taken_one_character_at_a_time)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    open_setup(&s);
    live_run(&l, RCNODE_LANG_EN);
    strcpy(s.edit.name, "AB");
    focus(&s, NRF_ROW_NAME);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.mode, NRF_NAME);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.title, "NAME");
    CHECK_STR_EQ(sc.block[0].text, "_");
    CHECK_STR_EQ(sc.block[1].text, "A");
    /* A keeps; B turned to C; then END. */
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 1, 200u);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[0].text, "A_");
    CHECK_STR_EQ(sc.block[1].text, "C");
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: NEXT");
    (void)nrf_press(&s, 200u, false);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "END");
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: DONE");
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_STR_EQ(s.edit.name, "AC");
    /* Turned back from A: END, then SPACE at the set's end. */
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, -2, 200u);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "SPACE");
    /* A leading space is dropped; END at once is no name. */
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 1, 200u);       /* C to D */
    (void)nrf_press(&s, 200u, false);
    (void)nrf_press(&s, 200u, false);  /* END */
    CHECK_STR_EQ(s.edit.name, "D");
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, -1, 200u);      /* D to C */
    nrf_turn(&s, -3, 200u);      /* C to END */
    (void)nrf_press(&s, 200u, false);
    CHECK_STR_EQ(s.edit.name, "");
    /* 16 characters end it; HOLD drops what was typed. */
    (void)nrf_press(&s, 200u, false);
    for (int i = 0; i < 16; ++i) {
        nrf_turn(&s, 1, 200u);   /* END to A */
        (void)nrf_press(&s, 200u, false);
    }
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_STR_EQ(s.edit.name, "AAAAAAAAAAAAAAAA");
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 3, 200u);
    (void)nrf_press(&s, 200u, false);
    CHECK_EQ(nrf_hold(&s, 200u), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_STR_EQ(s.edit.name, "AAAAAAAAAAAAAAAA");
}

/** @brief Mark an address in a scan.  @param r the scan @param a the
 *  address @param ina an INA228 @param tmp a TMP1075 */
static void mark(nscan_t *r, uint8_t a, bool ina, bool tmp)
{
    r->answered[a / 8u] |= (uint8_t)(1u << (a & 7u));
    ++r->n;
    if (ina) {
        r->ina228[a / 8u] |= (uint8_t)(1u << (a & 7u));
        ++r->n_ina228;
    }
    if (tmp) {
        r->tmp1075[a / 8u] |= (uint8_t)(1u << (a & 7u));
        ++r->n_tmp1075;
    }
}

/** @brief The 1.85's bus with a MATEK INA228 board and a TMP1075.
 *  @param r receives the scan */
static void scan_ws185(nscan_t *r)
{
    memset(r, 0, sizeof *r);
    r->done = true;
    mark(r, 0x20u, false, false);
    mark(r, 0x40u, true, false);
    mark(r, 0x48u, false, true);
    mark(r, 0x51u, false, false);
    mark(r, 0x6Bu, false, false);
}

TEST_CASE(the_scan_names_the_boards_parts)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    nscan_t r;
    char b[32];
    open_setup(&s);
    live_run(&l, RCNODE_LANG_EN);
    scan_ws185(&r);
    nrf_scan_line(&s, &r, 0x20u, b, sizeof b);
    CHECK_STR_EQ(b, "0x20 TCA9554");
    nrf_scan_line(&s, &r, 0x40u, b, sizeof b);
    CHECK_STR_EQ(b, "0x40 INA228");
    nrf_scan_line(&s, &r, 0x48u, b, sizeof b);
    CHECK_STR_EQ(b, "0x48 TMP1075");
    nrf_scan_line(&s, &r, 0x6Bu, b, sizeof b);
    CHECK_STR_EQ(b, "0x6B QMI8658");
    nrf_scan_line(&s, &r, 0x18u, b, sizeof b);
    CHECK_STR_EQ(b, "0x18");
    focus(&s, NRF_ROW_SCAN);
    CHECK_EQ(nrf_press(&s, 200u, false), NRF_ACT_SCAN);
    CHECK_EQ(s.mode, NRF_SCAN);
    nrf_scan_done(&s, &r);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.title, "I2C SCAN");
    CHECK_STR_EQ(sc.block[1].text, "0x20 TCA9554");
    CHECK_STR_EQ(sc.block[2].text, "0x40 INA228");
    CHECK_STR_EQ(sc.block[3].text, "5 FOUND");
    nrf_turn(&s, 9, 200u);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "0x6B QMI8658");
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: AGAIN");
    CHECK_EQ(nrf_press(&s, 200u, false), NRF_ACT_SCAN);
    CHECK_EQ(nrf_hold(&s, 200u), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[3].text, "5 FOUND");
    /* Nothing answers. */
    memset(&r, 0, sizeof r);
    r.done = true;
    (void)nrf_press(&s, 200u, false);
    nrf_scan_done(&s, &r);
    nrf_scene(&s, &l, 200u, &sc);
    CHECK_STR_EQ(sc.block[1].text, "NONE");
    CHECK_STR_EQ(sc.block[3].text, "NO ADDRESS ANSWERS");
}

TEST_CASE(save_hands_the_values_over_and_setup_ends_idle_or_linked)
{
    nrf_t s;
    open_setup(&s);
    focus(&s, NRF_ROW_LIGHT);
    (void)nrf_press(&s, 200u, false);
    nrf_turn(&s, 2, 200u);
    (void)nrf_press(&s, 200u, false);
    focus(&s, NRF_ROW_SAVE);
    CHECK_EQ(nrf_press(&s, 300u, false), NRF_ACT_SAVE);
    CHECK_EQ(s.mode, NRF_METER);
    CHECK_EQ(s.edit.light, NST_LIGHT_TEMP);
    CHECK_EQ(s.vals.light, NST_LIGHT_TEMP);
    open_setup(&s);
    CHECK_EQ(nrf_tick(&s, 100u + NRF_IDLE_MS - 1u, false), NRF_ACT_NONE);
    nrf_turn(&s, 1, 100u + NRF_IDLE_MS - 1u);
    CHECK_EQ(nrf_tick(&s, 100u + 2u * NRF_IDLE_MS - 2u, false),
             NRF_ACT_NONE);
    CHECK_EQ(nrf_tick(&s, 100u + 2u * NRF_IDLE_MS - 1u, false),
             NRF_ACT_LEAVE);
    CHECK_EQ(s.mode, NRF_METER);
    open_setup(&s);
    CHECK_EQ(nrf_tick(&s, 200u, true), NRF_ACT_LEAVE);
    CHECK_EQ(s.mode, NRF_METER);
}

TEST_CASE(the_update_face_names_the_boot_key)
{
    dial_face_view_t v;
    dial_scene_t sc;
    memset(&v, 0, sizeof v);
    v.upd = DIAL_UPD_ASK;
    v.upd_secs = 27u;
    v.upd_from[1] = 23u;
    v.upd_to[1] = 24u;
    nrf_scene_update(&sc, RCNODE_LANG_EN, &v);
    CHECK_EQ(sc.face, DIAL_FACE_UPDATE);
    CHECK_STR_EQ(sc.title, "UPDATE");
    CHECK_STR_EQ(sc.block[1].text, "HOLD BOOT TO ACCEPT");
    CHECK_STR_EQ(sc.block[2].text, "27s LEFT");
    CHECK_STR_EQ(sc.hint[0].text, "OR WAIT: REFUSED");
    v.upd = DIAL_UPD_SEND;
    v.upd_pct = 40u;
    nrf_scene_update(&sc, RCNODE_LANG_DE, &v);
    CHECK_STR_EQ(sc.block[1].text, "40");
    CHECK_STR_EQ(sc.block[2].text, "KNOTEN AN LASSEN");
}

/** @brief Build and check every face of a state in one language.
 *  @param s the state @param l the readings @param what its name
 *  @return true when every face fits */
static bool face_fits(const nrf_t *s, const nrf_live_t *l, const char *what)
{
    dial_scene_t sc;
    nrf_scene(s, l, 1000u, &sc);
    return fits(&sc, what);
}

TEST_CASE(every_face_fits_the_round_glass_in_both_languages)
{
    for (uint8_t lang = 0u; lang < 2u; ++lang) {
        nrf_t s;
        nrf_live_t l;
        live_run(&l, lang);
        l.linked = false;
        power_node(&s);
        CHECK(face_fits(&s, &l, "boot"));
        l.ble_name = "rcbench-pwr-3A10";
        l.version = "0.23.18-rc12";
        CHECK(face_fits(&s, &l, "boot, long version"));
        (void)nrf_tick(&s, NRF_BOOT_MS, true);
        CHECK(face_fits(&s, &l, "meter"));
        /* The readings at their widest. */
        nv_stats_t st;
        nv_stats_init(&st);
        nv_stats_add(&st, 99990, -999900000);
        nv_stats_add(&st, 0, 999900000);
        nv_stats_frame(&st, &l.f);
        l.q_uc = -99999LL * 3600000LL;
        l.e_mj = 9999LL * 3600000LL;
        l.temp_mdeg = -40000;
        strcpy(s.vals.name, "WWWWWWWWWWWWWWWW");
        CHECK(face_fits(&s, &l, "meter, widest"));
        nrf_turn(&s, 1, 1000u);
        CHECK(face_fits(&s, &l, "extremes, widest"));
        memset(&l.f, 0, sizeof l.f);
        nrf_turn(&s, 1, 1000u);
        CHECK(face_fits(&s, &l, "meter, no sensor"));
        live_run(&l, lang);
        l.linked = false;
        /* SETUP: every row focused, every choice of every list. */
        open_setup(&s);
        strcpy(s.edit.name, "WWWWWWWWWWWWWWWW");
        for (unsigned row = 0; row < NRF_ROW_N; ++row) {
            char what[32];
            focus(&s, row);
            snprintf(what, sizeof what, "list row %u", row);
            CHECK(face_fits(&s, &l, what));
            if (row == NRF_ROW_ROLE || row == NRF_ROW_ADDR
                || row == NRF_ROW_RANGE || row == NRF_ROW_LIGHT) {
                (void)nrf_press(&s, 200u, false);
                for (int k = 0; k < 18; ++k) {
                    snprintf(what, sizeof what, "pick row %u at %d", row, k);
                    CHECK(face_fits(&s, &l, what));
                    nrf_turn(&s, 1, 200u);
                }
                (void)nrf_hold(&s, 200u);
            }
        }
        focus(&s, NRF_ROW_SHUNT);
        (void)nrf_press(&s, 200u, false);
        CHECK(face_fits(&s, &l, "shunt"));
        nrf_turn(&s, 2000, 200u);
        CHECK(face_fits(&s, &l, "shunt at its top"));
        (void)nrf_hold(&s, 200u);
        focus(&s, NRF_ROW_NAME);
        (void)nrf_press(&s, 200u, false);
        for (int k = 0; k < 15; ++k) {
            (void)nrf_press(&s, 200u, false);
        }
        for (int k = 0; k < 44; ++k) {
            CHECK(face_fits(&s, &l, "name at 16"));
            nrf_turn(&s, 1, 200u);
        }
        (void)nrf_hold(&s, 200u);
        nscan_t r;
        memset(&r, 0, sizeof r);
        r.done = true;
        for (uint8_t a = 0x08u; a <= 0x77u; ++a) {
            mark(&r, a, a >= 0x40u && a <= 0x47u, a >= 0x48u && a <= 0x4Fu);
        }
        focus(&s, NRF_ROW_SCAN);
        (void)nrf_press(&s, 200u, false);
        nrf_scan_done(&s, &r);
        for (int k = 0; k < 112; ++k) {
            CHECK(face_fits(&s, &l, "scan"));
            nrf_turn(&s, 1, 200u);
        }
        memset(&r, 0, sizeof r);
        r.done = true;
        nrf_scan_done(&s, &r);
        CHECK(face_fits(&s, &l, "scan, none"));
        /* The update. */
        dial_face_view_t v;
        dial_scene_t sc;
        memset(&v, 0, sizeof v);
        v.upd_from[0] = 10u;
        v.upd_from[1] = 230u;
        v.upd_from[2] = 180u;
        v.upd_to[0] = 10u;
        v.upd_to[1] = 240u;
        v.upd_to[2] = 100u;
        v.upd_secs = 30u;
        for (uint8_t u = DIAL_UPD_ASK; u <= DIAL_UPD_DONE; ++u) {
            v.upd = u;
            v.upd_pct = 100u;
            nrf_scene_update(&sc, lang, &v);
            CHECK(fits(&sc, "update"));
        }
    }
}

TEST_CASE(the_scan_finds_a_boards_part_by_address)
{
    CHECK_STR_EQ(nscan_part(k_parts, 3u, 0x51u), "PCF85063");
    CHECK(nscan_part(k_parts, 3u, 0x40u) == NULL);
    CHECK(nscan_part(NULL, 3u, 0x51u) == NULL);
    CHECK(nscan_part(k_parts, 0u, 0x20u) == NULL);
}

int main(void)
{
    RUN(the_current_full_scale_follows_shunt_and_range);
    RUN(the_boot_face_offers_setup_and_ends_after_10s);
    RUN(setup_opens_from_the_boot_face_only_without_a_link);
    RUN(another_role_keeps_the_boot_face_and_a_short_setup);
    RUN(meter_shows_six_readings_and_three_rings);
    RUN(the_furniture_follows_the_link_name_and_cell);
    RUN(a_rename_from_the_panel_reaches_the_title_and_setup);
    RUN(extremes_show_highest_and_lowest_and_reset_on_press);
    RUN(the_list_moves_clamps_and_shows_the_focused_value);
    RUN(a_choice_is_taken_on_press_and_dropped_on_hold);
    RUN(the_shunt_steps_by_its_size_and_stays_in_range);
    RUN(the_name_is_taken_one_character_at_a_time);
    RUN(the_scan_names_the_boards_parts);
    RUN(save_hands_the_values_over_and_setup_ends_idle_or_linked);
    RUN(the_update_face_names_the_boot_key);
    RUN(every_face_fits_the_round_glass_in_both_languages);
    RUN(the_scan_finds_a_boards_part_by_address);
    return test_summary("node_rface");
}
