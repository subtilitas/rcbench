/*
 * The round node's ANGLE faces and its power faces
 * (firmware/node/main/node_aface.c) with the faces' state of node_rface.c:
 * the angle with the trailing edge's travel, the hinge, ZERO and its hold,
 * the ANGLE SETUP with LENGTH, NODE AXIS, ARC SCALE, AUTO OFF and DIM
 * AFTER, the 6-step CALIBRATE, and the latch's messages, on the Waveshare
 * ESP32-S3-Touch-LCD-1.85 drawn at 360 x 360.
 *
 * The failures this is about: a string drawn outside radius 150 of the
 * round glass or cut short, in either language and at the readings'
 * extremes; an angle ring that runs the wrong way, past half a turn at
 * ARC SCALE, or shows an arc at 0; a travel in mm from the wrong LENGTH or
 * with the wrong sign; a hinge too steep shown as good; a ZERO taken while
 * the panel holds it; a hold's ring that never shows or shows on a tap; a
 * LENGTH outside 0 or 10 to 500mm; a CALIBRATE that goes on before its
 * face is taken or ends idle while the board is being turned; a power
 * message that names the Dial.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>
#include <stdio.h>

#include "dial_text.h"
#include "dk518_face.h"
#include "dkr_face.h"
#include "ncore_role.h"
#include "node_rface.h"
#include "ui_theme.h"

/** @brief The frame faces are drawn into. */
static gfx_color_t s_fb[DK518_SIZE * DK518_SIZE];

/** @brief What the strings of one face did. */
typedef struct {
    int  strings;       /**< strings drawn */
    int  outside;       /**< strings with a cell outside DK518_R_TEXT */
    char first_bad[48]; /**< the first bad string */
} seen_t;

/** @brief dk518_seen_fn: checks each string. @param ctx seen_t
 *  @param t the string */
static void on_seen(void *ctx, const dk518_seen_t *t)
{
    seen_t *s = ctx;
    ++s->strings;
    if (!dk518_box_inside(t->box, DK518_R_TEXT)) {
        ++s->outside;
        if (s->first_bad[0] == '\0') {
            snprintf(s->first_bad, sizeof s->first_bad, "%s", t->s);
        }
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

/** @brief The frame the C6-1.47's strings are checked on, DKR_TURN_*. */
static uint8_t s_rturn;

/** @brief dkr_seen_fn: checks each string. @param ctx rseen_t
 *  @param t the string */
static void on_rseen(void *ctx, const dkr_seen_t *t)
{
    rseen_t *s = ctx;
    ++s->strings;
    bool bad = false;
    if (!dkr_box_in(s_rturn, t->box, t->in)) {
        ++s->outside;
        bad = true;
    }
    if (t->cell >= 0) {
        const gfx_rect_t c = dkr_cell_at(s_rturn, t->cell);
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
 * @brief Draw a scene on the C6-1.47's display in one turn and check every
 *        string.
 * @param sc   the scene
 * @param what its name in a failure
 * @param turn DKR_TURN_*
 * @return true when every string lies inside the rounded text area, every
 *         cell string inside its cell, none over another, and nothing was
 *         cut short
 */
static bool fits_turn(const dial_scene_t *sc, const char *what, uint8_t turn)
{
    dkr_render_t r;
    gfx_canvas_t c;
    rseen_t s;
    int w = 0;
    int h = 0;
    memset(&s, 0, sizeof s);
    s_rturn = turn;
    dkr_render_init(&r);
    CHECK(dkr_render_turn(&r, turn));
    r.seen = on_rseen;
    r.seen_ctx = &s;
    dkr_frame_size(turn, &w, &h);
    gfx_canvas_init(&c, s_rfb, w, h, 0);
    if (dkr_render_scene(&r, &c, sc) != DKR_DRAWN) {
        printf("    %s: not drawn on %d x %d\n", what, w, h);
        return false;
    }
    if (s.outside != 0 || s.off_cell != 0 || s.overlaps != 0
        || r.shortened != 0u || s.strings == 0) {
        printf("    %s (lang %u, %d x %d): %d outside, %d off their cell,"
               " %d over another, %u cut, first \"%s\"\n", what,
               (unsigned)sc->lang, w, h, s.outside, s.off_cell, s.overlaps,
               (unsigned)r.shortened, s.first_bad);
        return false;
    }
    return true;
}

/**
 * @brief Draw a scene on the C6-1.47's 172 x 320 portrait display and on
 *        its 320 x 172 landscape frame, and check every string on both.
 * @param sc   the scene
 * @param what its name in a failure
 * @return true when both fit (fits_turn())
 */
static bool fits_rect(const dial_scene_t *sc, const char *what)
{
    return fits_turn(sc, what, DKR_TURN_NONE)
           && fits_turn(sc, what, DKR_TURN_LEFT);
}

/**
 * @brief Draw a scene on the round display and on the C6-1.47's, and
 *        check every string on both.
 * @param sc   the scene
 * @param what its name in a failure
 * @return true when every string lies inside radius 150 and nothing was
 *         cut short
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
    if (s.outside != 0 || r.shortened != 0u || s.strings == 0) {
        printf("    %s (lang %u): %d outside, %u cut, first \"%s\"\n", what,
               (unsigned)sc->lang, s.outside, (unsigned)r.shortened,
               s.first_bad);
        return false;
    }
    return fits_rect(sc, what);
}

/** @brief An ANGLE node at t 0, both roles offered, its settings: X, LENGTH
 *  60mm, 45°.  @param s the state */
static void angle_node(nrf_t *s)
{
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    v.shunt = 200u;
    nrf_init(s, &v, RCNODE_ROLE_ANGLE,
             (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                       | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)), NULL, 0u, 0u);
    naf_set_t a;
    naf_set_default(&a);
    a.len_mm = 60u;
    nrf_aset(s, &a);
}

/** @brief The ANGLE face after the boot face.  @param s the state */
static void angle_face(nrf_t *s)
{
    angle_node(s);
    (void)nrf_tick(s, NRF_BOOT_MS, false);
}

/** @brief A linked node at +12.4° with a good hinge, calibrated, the
 *  panel's LENGTH 60mm.  @param l receives the readings
 *  @param lang RCNODE_LANG_* */
static void live_angle(nrf_live_t *l, uint8_t lang)
{
    memset(l, 0, sizeof *l);
    l->lang = lang;
    l->linked = true;
    l->rssi_ok = true;
    l->rssi = -65;
    l->batt_mv = 3950u;
    l->ble_name = "rcbench-ang-3A10";
    l->version = "0.24.0";
    l->board = "WAVESHARE 1.85";
    l->ang.online = true;
    l->ang.have = true;
    l->ang.deg = 12.4f;
    l->ang.q = 0.98f;
    l->ang.cal = true;
    l->ang.len_mm = 60u;
}

/** @brief The scene of a state.  @param s the state @param l the readings
 *  @param sc receives it */
static void scene(const nrf_t *s, const nrf_live_t *l, dial_scene_t *sc)
{
    nrf_scene(s, l, NRF_BOOT_MS, sc);
}

TEST_CASE(the_boot_face_ends_in_the_angle_face_after_10s_or_a_link)
{
    nrf_t s;
    angle_node(&s);
    CHECK_EQ(nrf_tick(&s, NRF_BOOT_MS - 1u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_BOOT);
    (void)nrf_tick(&s, NRF_BOOT_MS, false);
    CHECK_EQ(s.mode, NRF_ANGLE);
    angle_node(&s);
    (void)nrf_tick(&s, 100u, true);
    CHECK_EQ(s.mode, NRF_ANGLE);
}

TEST_CASE(the_angle_face_shows_the_angle_and_the_travel_in_mm)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_face(&s);
    live_angle(&l, RCNODE_LANG_EN);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.title, "ANGLE-3A10 X");
    CHECK_EQ(sc.pill, DIAL_PILL_WORD);
    CHECK_STR_EQ(sc.pill_text, "PANEL");
    CHECK_STR_EQ(sc.block[0].text, "DEFLECTION");
    CHECK_STR_EQ(sc.block[1].text, "+12.4");
    CHECK_STR_EQ(sc.block[1].unit, "\xC2\xB0");
    CHECK_EQ(sc.block[1].kind, DIAL_B_NUMBER);
    CHECK_STR_EQ(sc.block[2].text, "TRAILING EDGE");
    CHECK_STR_EQ(sc.block[3].text, "+12.9mm");    /* 60 x sin(12.4°) */
    CHECK_STR_EQ(sc.hint[0].text, "HINGE OK");
    CHECK_EQ(sc.hint[0].color, UI_C_OK);
    CHECK_STR_EQ(sc.hint[1].text, "LENGTH 60mm");
    /* Negative, without a link: LOCAL and the ZERO's hold. */
    l.linked = false;
    l.ang.deg = -23.0f;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.pill_text, "LOCAL");
    CHECK_STR_EQ(sc.block[1].text, "-23.0");
    CHECK_STR_EQ(sc.block[3].text, "-23.4mm");
    CHECK_STR_EQ(sc.hint[1].text, "HOLD: ZERO");
    /* 0 has no sign, -0.04 rounds to it. */
    l.ang.deg = -0.04f;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "0.0");
    CHECK_STR_EQ(sc.block[3].text, "0.0mm");
    /* NODE AXIS Y in the title tag; a 16-character NAME keeps the tag. */
    naf_set_t a = s.aset;
    a.axis = NAF_AXIS_Y;
    nrf_aset(&s, &a);
    strcpy(s.vals.name, "0123456789ABCDEF");
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.title, "0123456789ABC Y");
    /* German. */
    live_angle(&l, RCNODE_LANG_DE);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[0].text, "AUSSCHLAG");
    CHECK_STR_EQ(sc.block[2].text, "HINTERKANTE");
    CHECK_STR_EQ(sc.hint[1].text, "LÄNGE 60mm");
}

TEST_CASE(without_a_length_the_face_asks_for_one_where_it_is_set)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_face(&s);
    live_angle(&l, RCNODE_LANG_EN);
    l.ang.len_mm = 0u;   /* neither the panel nor the node has one */
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[2].text, "SET LENGTH FOR mm");
    CHECK_STR_EQ(sc.block[3].text, "");
    CHECK_STR_EQ(sc.hint[1].text, "SETUP > LENGTH");
    l.linked = false;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.hint[1].text, "HOLD: ZERO");
}

TEST_CASE(the_travel_is_length_times_sine_rounded_to_a_tenth)
{
    CHECK_EQ(naf_edge_mm10(12.4f, 60u), 129);
    CHECK_EQ(naf_edge_mm10(-23.0f, 60u), -234);
    CHECK_EQ(naf_edge_mm10(90.0f, 500u), 5000);
    CHECK_EQ(naf_edge_mm10(-90.0f, 500u), -5000);
    CHECK_EQ(naf_edge_mm10(0.0f, 500u), 0);
    CHECK_EQ(naf_edge_mm10(30.0f, 10u), 50);
    CHECK_EQ(naf_edge_mm10(30.0f, 9u), 0);
    CHECK_EQ(naf_edge_mm10(30.0f, 0u), 0);
    CHECK_EQ(naf_edge_mm10(NAN, 60u), 0);
}

/** @brief Ring 0 of a scene with the angle at ARC SCALE.  @param deg °
 *  @param arc ARC SCALE, ° @return the ring */
static dial_ring_t ring_at(float deg, uint8_t arc)
{
    dial_scene_t sc;
    memset(&sc, 0, sizeof sc);
    naf_angle_ring(&sc, deg, arc, UI_C_ACCENT);
    return sc.ring[0];
}

TEST_CASE(the_ring_is_half_a_turn_each_way_at_arc_scale_and_no_further)
{
    const uint32_t half = GFX_RING_TURN / 2u;
    dial_ring_t r = ring_at(45.0f, 45u);
    CHECK(r.used);
    CHECK_EQ(r.end, half);
    CHECK(!r.ccw);
    r = ring_at(-45.0f, 45u);
    CHECK_EQ(r.end, half);
    CHECK(r.ccw);
    r = ring_at(22.5f, 45u);
    CHECK_EQ(r.end, gfx_ring_end(225u, 900u));
    CHECK(!r.ccw);
    r = ring_at(-12.4f, 45u);
    CHECK_EQ(r.end, gfx_ring_end(124u, 900u));
    CHECK(r.ccw);
    /* Beyond the scale: half a turn, the side kept. */
    r = ring_at(60.0f, 45u);
    CHECK_EQ(r.end, half);
    CHECK(!r.ccw);
    r = ring_at(-179.9f, 45u);
    CHECK_EQ(r.end, half);
    CHECK(r.ccw);
    /* 0: the track alone, no direction. */
    r = ring_at(0.0f, 45u);
    CHECK(r.used);
    CHECK_EQ(r.end, 0u);
    CHECK(!r.ccw);
    r = ring_at(0.04f, 45u);
    CHECK_EQ(r.end, 0u);
    /* Another scale: +45° on 90° is a quarter turn. */
    r = ring_at(45.0f, 90u);
    CHECK_EQ(r.end, GFX_RING_TURN / 4u);
    r = ring_at(-10.0f, 10u);
    CHECK_EQ(r.end, half);
    CHECK(r.ccw);
}

TEST_CASE(the_hinge_goes_amber_from_0_87g_and_red_under_0_50g)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_face(&s);
    live_angle(&l, RCNODE_LANG_EN);
    l.ang.q = 0.87f;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.hint[0].text, "HINGE OK");
    CHECK_STR_EQ(sc.block[4].text, "");
    l.ang.q = 0.62f;
    l.ang.cal = false;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "HINGE STEEP 0.62g");
    CHECK_EQ(sc.block[4].color, UI_C_WARN);
    CHECK_STR_EQ(sc.hint[0].text, "NOT CALIBRATED");
    CHECK_EQ(sc.hint[0].color, UI_C_WARN);
    CHECK_EQ(sc.block[1].color, UI_C_ACCENT);
    /* Calibrated and steep: the hint asks for a level hinge, no HINGE OK. */
    l.ang.cal = true;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "HINGE STEEP 0.62g");
    CHECK_STR_EQ(sc.hint[0].text, "LAY THE HINGE LEVEL");
    CHECK_EQ(sc.hint[0].color, UI_C_WARN);
    l.ang.cal = false;
    l.ang.q = 0.31f;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "HINGE TOO STEEP 0.31g");
    CHECK_EQ(sc.block[4].color, UI_C_DANGER);
    CHECK_STR_EQ(sc.hint[0].text, "LAY THE HINGE LEVEL");
    CHECK_EQ(sc.block[1].color, UI_C_TEXT_DIM);
    CHECK_EQ(sc.ring[0].color, UI_C_DANGER);
    /* No frame: dashes, no arc, NO SENSOR. */
    l.ang.have = false;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "--");
    CHECK_STR_EQ(sc.block[1].unit, "");
    CHECK_STR_EQ(sc.block[3].text, "--mm");
    CHECK_EQ(sc.ring[0].end, 0u);
    CHECK_STR_EQ(sc.hint[0].text, "NO SENSOR");
    /* The cell low under 3.50V, below the hinge's line. */
    live_angle(&l, RCNODE_LANG_EN);
    l.batt_mv = 3480u;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "BATTERY LOW 3.48V");
    CHECK_EQ(sc.block[4].color, UI_C_WARN);
    CHECK_EQ(sc.batt_pct, 20u);
    l.ang.q = 0.40f;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "HINGE TOO STEEP 0.40g");
    l.batt_mv = 0u;    /* on USB: no cell, no warning */
    l.ang.q = 0.98f;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "");
}

TEST_CASE(zero_is_the_faces_hold_and_shows_its_answer_for_2s)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_face(&s);
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    CHECK_EQ(nrf_hold(&s, 20000u), NRF_ACT_ZERO);
    CHECK_EQ(s.mode, NRF_ANGLE);
    nrf_zero_done(&s, NAF_ZERO_TAKEN, 20000u);
    l.ang.deg = 0.0f;
    l.ang.zeroed = true;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "0.0");
    CHECK_EQ(sc.block[1].color, UI_C_OK);
    CHECK_STR_EQ(sc.block[4].text, "ZERO SET");
    CHECK_EQ(sc.block[4].color, UI_C_OK);
    CHECK_STR_EQ(sc.hint[0].text, "THIS SCREEN ONLY");
    CHECK_STR_EQ(sc.hint[1].text, "NOT SAVED");
    (void)nrf_tick(&s, 20000u + NAF_MSG_MS - 1u, false);
    CHECK(s.msg);
    (void)nrf_tick(&s, 20000u + NAF_MSG_MS, false);
    CHECK(!s.msg);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "");
    CHECK_STR_EQ(sc.hint[0].text, "HINGE OK");
    /* Linked: the caller's policy refuses it; the face says where. */
    l.linked = true;
    CHECK_EQ(nrf_hold(&s, 30000u), NRF_ACT_ZERO);
    nrf_zero_done(&s, NAF_ZERO_LINKED, 30000u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "ZERO ON THE PANEL");
    CHECK_EQ(sc.block[4].color, UI_C_WARN);
    CHECK_STR_EQ(sc.hint[0].text, "HINGE OK");
    nrf_zero_done(&s, NAF_ZERO_NO_FRAME, 30000u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[4].text, "NO SENSOR");
    /* A PRESS opens SETUP only without a link. */
    CHECK_EQ(nrf_press(&s, 30000u, true), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_ANGLE);
    CHECK_EQ(nrf_press(&s, 30000u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
}

TEST_CASE(a_hold_shows_a_second_ring_from_200ms_filling_over_1s)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_face(&s);
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    l.hold_ms = NAF_HOLD_SHOW_MS - 1u;   /* a tap: nothing */
    scene(&s, &l, &sc);
    CHECK(!sc.ring[1].used);
    CHECK_STR_EQ(sc.block[2].text, "TRAILING EDGE");
    l.hold_ms = 600u;
    scene(&s, &l, &sc);
    CHECK(sc.ring[0].used);
    CHECK(sc.ring[1].used);
    CHECK(!sc.ring[1].ccw);
    CHECK_EQ(sc.ring[1].color, UI_C_TEXT);
    CHECK_EQ(sc.ring[1].end, gfx_ring_end(600u, 1000u));
    CHECK_STR_EQ(sc.block[2].text, "HOLD TO ZERO");
    CHECK_STR_EQ(sc.block[3].text, "");
    CHECK_STR_EQ(sc.block[4].text, "0.6s / 1.0s");
    CHECK_STR_EQ(sc.hint[0].text, "RELEASE: CANCEL");
    CHECK_EQ(sc.block[1].color, UI_C_TEXT_DIM);
    l.hold_ms = 1500u;
    scene(&s, &l, &sc);
    CHECK_EQ(sc.ring[1].end, GFX_RING_TURN);
    CHECK_STR_EQ(sc.block[4].text, "1.0s / 1.0s");
    /* Linked the ring shows, the ZERO's words do not. */
    l.linked = true;
    l.hold_ms = 600u;
    scene(&s, &l, &sc);
    CHECK(sc.ring[1].used);
    CHECK_STR_EQ(sc.block[2].text, "TRAILING EDGE");
    /* The same ring in SETUP, after the face's own rings. */
    l.linked = false;
    (void)nrf_press(&s, 100u, false);
    scene(&s, &l, &sc);
    int used = 0;
    for (int i = 0; i < DIAL_RINGS; ++i) {
        used += sc.ring[i].used ? 1 : 0;
    }
    CHECK_EQ(used, 1);
    naf_hold_ring(NULL, 600u);
}

/** @brief The node's screen turns: angle_setup_at() offers ORIENTATION. */
static bool s_turns;

/** @brief Open the ANGLE SETUP and focus a row.  @param s the state
 *  @param row nrf_row_t */
static void angle_setup_at(nrf_t *s, uint8_t row)
{
    uint8_t rows[NRF_ROW_N];
    angle_face(s);
    nrf_turns(s, s_turns);
    (void)nrf_press(s, 100u, false);
    const unsigned n = nrf_rows(s, rows);
    for (unsigned i = 0u; i < n; ++i) {
        if (rows[i] == row) {
            nrf_turn(s, (int32_t)i, 100u);
            return;
        }
    }
}

TEST_CASE(the_angle_setup_has_its_nine_rows)
{
    static const uint8_t want[] = {
        NRF_ROW_ROLE, NRF_ROW_NAME, NRF_ROW_AXIS, NRF_ROW_LEN, NRF_ROW_ARC,
        NRF_ROW_AUTO_OFF, NRF_ROW_DIM, NRF_ROW_CAL, NRF_ROW_SAVE,
    };
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    uint8_t rows[NRF_ROW_N];
    angle_face(&s);
    CHECK_EQ(nrf_rows(&s, rows), sizeof want);
    CHECK(memcmp(rows, want, sizeof want) == 0);
    angle_setup_at(&s, NRF_ROW_LEN);
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.title, "SETUP");
    CHECK_STR_EQ(sc.block[1].text, "LENGTH");
    CHECK_STR_EQ(sc.block[3].text, "60mm");
    CHECK_STR_EQ(sc.block[2].text, "ARC SCALE");
    nrf_turn(&s, -1, 100u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "NODE AXIS");
    CHECK_STR_EQ(sc.block[3].text, "X");
    nrf_turn(&s, 2, 100u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "45\xC2\xB0");
    nrf_turn(&s, 1, 100u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "10min");
    nrf_turn(&s, 1, 100u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "30s");
    nrf_turn(&s, 1, 100u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "CALIBRATE");
    CHECK_STR_EQ(sc.block[3].text, "CALIBRATED");
    l.ang.cal = false;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "NOT CALIBRATED");
}

TEST_CASE(length_is_0_or_10_to_500mm_by_1mm_then_5mm)
{
    CHECK_EQ(naf_len_turn(0u, 1), 10u);
    CHECK_EQ(naf_len_turn(10u, -1), 0u);
    CHECK_EQ(naf_len_turn(0u, -3), 0u);
    CHECK_EQ(naf_len_turn(55u, 5), 60u);
    CHECK_EQ(naf_len_turn(99u, 1), 100u);
    CHECK_EQ(naf_len_turn(100u, 1), 105u);
    CHECK_EQ(naf_len_turn(105u, -1), 100u);
    CHECK_EQ(naf_len_turn(100u, -1), 99u);
    CHECK_EQ(naf_len_turn(103u, -1), 100u);
    CHECK_EQ(naf_len_turn(495u, 3), 500u);
    CHECK_EQ(naf_len_turn(0u, 1000), 500u);
    CHECK_EQ(naf_len_turn(500u, -1000), 0u);

    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_setup_at(&s, NRF_ROW_LEN);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.mode, NRF_LEN);
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    nrf_turn(&s, -5, 100u);
    scene(&s, &l, &sc);
    CHECK_EQ(sc.face, DIAL_FACE_VALUE);
    CHECK_STR_EQ(sc.title, "LENGTH");
    CHECK_STR_EQ(sc.block[0].text, "55");
    CHECK_STR_EQ(sc.block[0].unit, "mm");
    CHECK_STR_EQ(sc.block[1].text, "0 TO 500");
    CHECK_STR_EQ(sc.block[2].text, "STEP 1  WAS 60");
    /* A HOLD drops it, a PRESS takes it. */
    CHECK_EQ(nrf_hold(&s, 100u), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    CHECK_EQ(s.aedit.len_mm, 60u);
    (void)nrf_press(&s, 100u, false);
    nrf_turn(&s, -100, 100u);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.aedit.len_mm, 0u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "NONE");
    CHECK_EQ(s.aset.len_mm, 60u);   /* in force until SAVE */
}

TEST_CASE(the_choices_and_save_hand_the_angle_settings_over)
{
    nrf_t s;
    angle_setup_at(&s, NRF_ROW_AXIS);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.mode, NRF_PICK);
    CHECK_EQ(s.pick, 0u);
    nrf_turn(&s, 1, 100u);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.aedit.axis, NAF_AXIS_Y);
    nrf_turn(&s, 2, 100u);             /* ARC SCALE */
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.pick, 3u);              /* 45° */
    nrf_turn(&s, 2, 100u);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.aedit.arc_deg, 90u);
    nrf_turn(&s, 1, 100u);             /* AUTO OFF */
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.pick, 2u);              /* 10min */
    nrf_turn(&s, -2, 100u);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.aedit.auto_off, 0u);
    nrf_turn(&s, 1, 100u);             /* DIM AFTER */
    (void)nrf_press(&s, 100u, false);
    nrf_turn(&s, 1, 100u);
    (void)nrf_hold(&s, 100u);          /* kept as it was */
    CHECK_EQ(s.aedit.dim, 30u);
    (void)nrf_press(&s, 100u, false);
    nrf_turn(&s, 1, 100u);
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.aedit.dim, 60u);
    CHECK_EQ(s.aset.axis, NAF_AXIS_X);
    nrf_turn(&s, 2, 100u);             /* SAVE */
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_SAVE);
    CHECK_EQ(s.mode, NRF_ANGLE);
    CHECK_EQ(s.aset.axis, NAF_AXIS_Y);
    CHECK_EQ(s.aset.arc_deg, 90u);
    CHECK_EQ(s.aset.auto_off, 0u);
    CHECK_EQ(s.aset.dim, 60u);
    CHECK_EQ(s.aset.len_mm, 60u);
    /* While SETUP is open the store's values wait. */
    naf_set_t a;
    naf_set_default(&a);
    (void)nrf_press(&s, 100u, false);
    nrf_aset(&s, &a);
    CHECK_EQ(s.aset.axis, NAF_AXIS_Y);
    CHECK_EQ(nrf_hold(&s, 100u), NRF_ACT_LEAVE);
    CHECK_EQ(s.mode, NRF_ANGLE);
    nrf_aset(&s, &a);
    CHECK_EQ(s.aset.axis, NAF_AXIS_X);
}

TEST_CASE(stored_settings_out_of_their_choices_read_as_the_defaults)
{
    naf_set_t a;
    naf_set_default(&a);
    CHECK_EQ(a.axis, NAF_AXIS_X);
    CHECK_EQ(a.len_mm, 0u);
    CHECK_EQ(a.arc_deg, 45u);
    CHECK_EQ(a.auto_off, 10u);
    CHECK_EQ(a.dim, 30u);
    CHECK(naf_set_mend(&a));
    a.axis = 2u;
    a.len_mm = 9u;
    a.arc_deg = 50u;
    a.auto_off = 7u;
    a.dim = 20u;
    CHECK(!naf_set_mend(&a));
    CHECK_EQ(a.axis, NAF_AXIS_X);
    CHECK_EQ(a.len_mm, 0u);
    CHECK_EQ(a.arc_deg, 45u);
    CHECK_EQ(a.auto_off, 10u);
    CHECK_EQ(a.dim, 30u);
    a.len_mm = 500u;
    a.arc_deg = 90u;
    CHECK(naf_set_mend(&a));
    CHECK(!naf_set_mend(NULL));
    CHECK_EQ(naf_arc_deg(0u), 10u);
    CHECK_EQ(naf_arc_deg(NAF_ARC_N - 1u), 90u);
    CHECK_EQ(naf_arc_deg(NAF_ARC_N), NAF_ARC_DEFAULT);
}

TEST_CASE(calibrate_runs_six_faces_each_taken_before_the_next)
{
    static const int k_face[NAF_CAL_STEPS] = { 5, 4, 1, 0, 3, 2 };
    for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
        CHECK_EQ(naf_cal_face(i), k_face[i]);
    }
    CHECK_EQ(naf_cal_face(NAF_CAL_STEPS), -1);
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    angle_setup_at(&s, NRF_ROW_CAL);
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_CAL);
    CHECK_EQ(s.mode, NRF_CAL);
    CHECK_EQ(s.cal.step, 0u);
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    l.ang.cal_ms = 1200u;
    l.ang.cal_spread_mg = 3u;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.title, "CALIBRATE");
    CHECK_EQ(sc.pill, DIAL_PILL_NONE);
    CHECK_STR_EQ(sc.block[0].text, "STEP 1 / 6");
    CHECK_STR_EQ(sc.block[1].text, "SCREEN UP");
    CHECK_STR_EQ(sc.block[2].text, "HOLD STILL 2s");
    CHECK_STR_EQ(sc.block[3].text, "SPREAD 3mg");
    CHECK_EQ(sc.ticks, 6u);
    CHECK_EQ(sc.tick_cur, 0u);
    CHECK_EQ(sc.ring[0].end, gfx_ring_end(1200u, 2000u));
    CHECK_STR_EQ(sc.hint[0].text, "NEXT AFTER 2s STILL");
    CHECK_STR_EQ(sc.hint[1].text, "HOLD: CANCEL");
    /* Not taken: a PRESS does nothing; no idle end. */
    CHECK_EQ(nrf_press(&s, 200u, false), NRF_ACT_NONE);
    CHECK_EQ(nrf_tick(&s, 200u + 3u * NRF_IDLE_MS, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_CAL);
    for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
        CHECK_EQ(s.cal.step, i);
        nrf_cal_taken(&s, true);
        if (i == 2u) {
            l.ang.cal_mg = 1000u;
            scene(&s, &l, &sc);
            CHECK_STR_EQ(sc.block[1].text, "USB-C UP");
            CHECK_STR_EQ(sc.block[2].text, "TAKEN 1.000g");
            CHECK_STR_EQ(sc.block[3].text, "NEXT: USB-C DOWN");
            CHECK_EQ(sc.ring[0].end, GFX_RING_TURN);
            CHECK_EQ(sc.ring[0].color, UI_C_OK);
            CHECK_STR_EQ(sc.hint[0].text, "PRESS: NEXT");
            CHECK_EQ(sc.tick_cur, 2u);
        }
        if (i == NAF_CAL_STEPS - 1u) {
            scene(&s, &l, &sc);
            CHECK_STR_EQ(sc.block[3].text, "NEXT: RESULT");
            CHECK_EQ(nrf_press(&s, 300u, false), NRF_ACT_CAL_SOLVE);
        } else {
            CHECK_EQ(nrf_press(&s, 300u, false), NRF_ACT_CAL);
            CHECK(!s.cal.taken);
        }
    }
    static const uint16_t g[NAF_CAL_STEPS] = { 998u, 1003u, 1001u, 999u,
                                               1002u, 997u };
    nrf_cal_done(&s, true, g, true);
    nrf_cal_taken(&s, false);     /* the result stays */
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[0].text, "|g| PER FACE");
    CHECK_STR_EQ(sc.block[1].text, "0.998  1.003  1.001");
    CHECK_STR_EQ(sc.block[2].text, "0.999  1.002  0.997");
    CHECK_STR_EQ(sc.block[3].text, "ACCEPTED");
    CHECK_EQ(sc.block[3].color, UI_C_OK);
    CHECK_STR_EQ(sc.block[4].text, "SAVED");
    CHECK_STR_EQ(sc.hint[0].text, "PRESS: DONE");
    CHECK_EQ(nrf_press(&s, 400u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_LIST);
    /* Refused; and a HOLD ends it at any step. */
    (void)nrf_press(&s, 500u, false);
    nrf_cal_taken(&s, true);
    CHECK_EQ(nrf_press(&s, 500u, false), NRF_ACT_CAL);
    CHECK_EQ(nrf_hold(&s, 500u), NRF_ACT_CAL_END);
    CHECK_EQ(s.mode, NRF_LIST);
    (void)nrf_press(&s, 600u, false);
    s.cal.step = NAF_CAL_STEPS - 1u;
    nrf_cal_done(&s, false, NULL, true);
    CHECK(!s.cal.saved);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "REFUSED");
    CHECK_EQ(sc.block[3].color, UI_C_DANGER);
    CHECK_STR_EQ(sc.block[4].text, "CALIBRATE AGAIN");
    CHECK_EQ(sc.ring[0].color, UI_C_DANGER);
    /* Outside CALIBRATE these do nothing. */
    angle_face(&s);
    nrf_cal_taken(&s, true);
    nrf_cal_done(&s, true, g, true);
    CHECK(!s.cal.taken);
    CHECK(!s.cal.done);
}

TEST_CASE(a_power_message_takes_the_screen_in_node_words)
{
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    ncore_latch_out_t o;
    angle_face(&s);
    live_angle(&l, RCNODE_LANG_EN);
    memset(&o, 0, sizeof o);
    o.msg = NCORE_LM_WARN;
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_EQ(sc.face, DIAL_FACE_OFF_WARN);
    CHECK_STR_EQ(sc.title, "ANGLE-3A10");
    CHECK_STR_EQ(sc.block[0].text, "RELEASE NOW TO SWITCH OFF");
    CHECK_STR_EQ(sc.block[1].text, "HOLD ON TO UNBIND");
    CHECK_EQ(sc.ring[0].end, GFX_RING_TURN);
    nrf_scene_power(&sc, &s, &l, &o, 500u);   /* the blink's dark half */
    CHECK_EQ(sc.ring[0].end, 0u);
    o.msg = NCORE_LM_ASK;
    o.focus_off = true;
    o.secs = 8u;
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_EQ(sc.face, DIAL_FACE_OFF_ASK);
    CHECK_STR_EQ(sc.title, "SWITCH OFF?");
    CHECK_STR_EQ(sc.hint[1].text, "8s LEFT");
    l.lang = RCNODE_LANG_DE;
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_STR_EQ(sc.title, "AUSSCHALTEN?");
    l.lang = RCNODE_LANG_EN;
    o.msg = NCORE_LM_EMPTY;
    l.batt_mv = 3280u;
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_EQ(sc.pill, DIAL_PILL_NONE);
    CHECK_STR_EQ(sc.title, "ANGLE-3A10");
    CHECK_STR_EQ(sc.block[0].text, "BATTERY EMPTY");
    CHECK_STR_EQ(sc.block[1].text, "3.28V");
    CHECK_STR_EQ(sc.block[2].text, "SWITCHING OFF");
    CHECK_STR_EQ(sc.hint[0].text, "CHARGE OVER USB-C");
    o.msg = NCORE_LM_ON_USB;
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_STR_EQ(sc.block[0].text, "ON USB");
    CHECK_STR_EQ(sc.block[1].text, "UNPLUG TO SWITCH OFF");
    CHECK_EQ(sc.deco, DIAL_DECO_WAIT);
    o.msg = NCORE_LM_OFF;
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_STR_EQ(sc.block[0].text, "SWITCHING OFF");
    /* The POWER role's title in its messages. */
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    nrf_init(&s, &v, RCNODE_ROLE_POWER, 0u, NULL, 0u, 0u);
    l.ble_name = "rcbench-pwr-3A10";
    nrf_scene_power(&sc, &s, &l, &o, 0u);
    CHECK_STR_EQ(sc.title, "POWER-3A10");
    nrf_scene_power(&sc, NULL, &l, &o, 0u);
    CHECK(!sc.has_title);
}

/** @brief The ANGLE state's faces, checked.  @param s the state @param l
 *  the readings @param what its name @return true when they fit */
static bool face_fits(const nrf_t *s, const nrf_live_t *l, const char *what)
{
    dial_scene_t sc;
    scene(s, l, &sc);
    return fits(&sc, what);
}

TEST_CASE(every_angle_face_fits_the_round_glass_in_both_languages)
{
    for (uint8_t lang = 0u; lang < 2u; ++lang) {
        nrf_t s;
        nrf_live_t l;
        char what[48];
        s_turns = true;         /* ORIENTATION among the rows */
        angle_face(&s);
        nrf_turns(&s, true);
        strcpy(s.vals.name, "WWWWWWWWWWWWWWWW");
        live_angle(&l, lang);
        /* The widest readings: -180.0°, -500.0mm, a steep hinge. */
        static const float k_deg[] = { -179.96f, 90.0f, -90.0f, 0.0f, 3.1f };
        static const float k_q[] = { 0.98f, 0.62f, 0.31f, 0.0f };
        for (size_t d = 0; d < sizeof k_deg / sizeof k_deg[0]; ++d) {
            for (size_t q = 0; q < sizeof k_q / sizeof k_q[0]; ++q) {
                l.ang.deg = k_deg[d];
                l.ang.q = k_q[q];
                l.ang.len_mm = 500u;
                l.ang.cal = q % 2u == 0u;
                l.batt_mv = q == 1u ? 3480u : 3950u;
                snprintf(what, sizeof what, "angle %zu/%zu", d, q);
                CHECK(face_fits(&s, &l, what));
                l.ang.len_mm = 0u;
                l.linked = !l.linked;
                CHECK(face_fits(&s, &l, "angle, no length"));
            }
        }
        l.ang.have = false;
        CHECK(face_fits(&s, &l, "angle, no frame"));
        l.ang.have = true;
        l.linked = false;
        l.hold_ms = 900u;
        CHECK(face_fits(&s, &l, "zero hold"));
        l.hold_ms = 0u;
        for (int z = NAF_ZERO_TAKEN; z <= NAF_ZERO_NO_FRAME; ++z) {
            nrf_zero_done(&s, (naf_zero_t)z, 100u);
            CHECK(face_fits(&s, &l, "zero answer"));
        }
        /* SETUP: every row, every choice, LENGTH at its ends. */
        uint8_t rows[NRF_ROW_N];
        const unsigned n = nrf_rows(&s, rows);
        for (unsigned i = 0u; i < n; ++i) {
            angle_setup_at(&s, rows[i]);
            snprintf(what, sizeof what, "angle list row %u", rows[i]);
            CHECK(face_fits(&s, &l, what));
            l.ang.cal = !l.ang.cal;
            CHECK(face_fits(&s, &l, what));
            if (rows[i] == NRF_ROW_CAL || rows[i] == NRF_ROW_SAVE
                || rows[i] == NRF_ROW_NAME) {
                continue;
            }
            (void)nrf_press(&s, 100u, false);
            for (int k = 0; k < 8; ++k) {
                snprintf(what, sizeof what, "angle row %u at %d", rows[i], k);
                CHECK(face_fits(&s, &l, what));
                nrf_turn(&s, rows[i] == NRF_ROW_LEN ? 100 : 1, 100u);
            }
        }
        /* CALIBRATE: each step under way and taken, both results, with
         * the edges' names of every turn. */
        l.ang.cal_ms = 2000u;
        l.ang.cal_spread_mg = 999u;
        l.ang.cal_mg = 9999u;
        for (uint8_t t = 0u; t < NST_TURN_N; ++t) {
            naf_cal_edges(t != NST_TURN_NONE);
            naf_cal_turn(t);
            angle_setup_at(&s, NRF_ROW_CAL);
            (void)nrf_press(&s, 100u, false);
            for (unsigned i = 0u; i < NAF_CAL_STEPS; ++i) {
                snprintf(what, sizeof what, "cal step %u, turn %u", i,
                         (unsigned)t);
                CHECK(face_fits(&s, &l, what));
                nrf_cal_taken(&s, true);
                CHECK(face_fits(&s, &l, what));
                (void)nrf_press(&s, 100u, false);
            }
        }
        naf_cal_edges(false);
        naf_cal_turn(NST_TURN_NONE);
        const uint16_t g[NAF_CAL_STEPS] = { 9999u, 9999u, 9999u, 9999u,
                                            9999u, 9999u };
        nrf_cal_done(&s, true, g, false);
        CHECK(face_fits(&s, &l, "cal accepted, not saved"));
        s.cal.saved = true;
        CHECK(face_fits(&s, &l, "cal accepted"));
        s.cal.ok = false;
        CHECK(face_fits(&s, &l, "cal refused"));
        /* The power messages. */
        ncore_latch_out_t o;
        dial_scene_t sc;
        memset(&o, 0, sizeof o);
        o.secs = 10u;
        for (int m = NCORE_LM_WARN; m <= NCORE_LM_ON_USB; ++m) {
            o.msg = (ncore_lmsg_t)m;
            o.focus_off = !o.focus_off;
            nrf_scene_power(&sc, &s, &l, &o, 0u);
            snprintf(what, sizeof what, "power message %u", (unsigned)m);
            CHECK(fits(&sc, what));
        }
    }
    s_turns = false;
}

/** Walk CALIBRATE to step @p step (0-based) in @p lang and draw it. */
static void cal_step_scene(unsigned step, uint8_t lang, dial_scene_t *sc)
{
    nrf_t s;
    nrf_live_t l;
    angle_setup_at(&s, NRF_ROW_CAL);
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_CAL);
    for (unsigned i = 0u; i < step; ++i) {
        nrf_cal_taken(&s, true);
        CHECK_EQ(nrf_press(&s, 300u, false), NRF_ACT_CAL);
    }
    live_angle(&l, lang);
    l.linked = false;
    scene(&s, &l, sc);
}

TEST_CASE(calibrate_names_the_edges_as_the_boards_screen_reads)
{
    /* Step 5 takes node +Y down (acc_cal face 3), step 6 +Y up (face 2). */
    CHECK_EQ(naf_cal_face(4u), 3);
    CHECK_EQ(naf_cal_face(5u), 2);
    dial_scene_t sc;
    /* The 1.85 (NC_CAL_EDGE_SWAP 0): USB-C at the bottom of the screen,
     * node +Y the right edge, so +Y down is the left edge up. */
    naf_cal_edges(false);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_LEFT_UP);
    CHECK_EQ(naf_cal_name(5u), DIAL_N_FACE_RIGHT_UP);
    cal_step_scene(4u, RCNODE_LANG_EN, &sc);
    CHECK_STR_EQ(sc.block[1].text, "LEFT EDGE UP");
    /* The C6-1.47 (NC_CAL_EDGE_SWAP 1): USB-C at the top, node +Y the
     * left edge, so +Y down is the right edge up. */
    naf_cal_edges(true);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_RIGHT_UP);
    CHECK_EQ(naf_cal_name(5u), DIAL_N_FACE_LEFT_UP);
    CHECK_EQ(naf_cal_name(0u), DIAL_N_FACE_SCREEN_UP);   /* the rest stay */
    CHECK_EQ(naf_cal_name(2u), DIAL_N_FACE_USB_UP);
    CHECK_EQ(naf_cal_name(NAF_CAL_STEPS), DIAL_N_RESULT);
    cal_step_scene(4u, RCNODE_LANG_EN, &sc);
    CHECK_STR_EQ(sc.block[1].text, "RIGHT EDGE UP");
    cal_step_scene(4u, RCNODE_LANG_DE, &sc);
    CHECK_STR_EQ(sc.block[1].text, "RECHTE KANTE OBEN");
    cal_step_scene(5u, RCNODE_LANG_EN, &sc);
    CHECK_STR_EQ(sc.block[1].text, "LEFT EDGE UP");
    cal_step_scene(5u, RCNODE_LANG_DE, &sc);
    CHECK_STR_EQ(sc.block[1].text, "LINKE KANTE OBEN");
    /* Step 5 taken: the next face named is step 6's. */
    nrf_t s;
    nrf_live_t l;
    angle_setup_at(&s, NRF_ROW_CAL);
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_CAL);
    for (unsigned i = 0u; i < 4u; ++i) {
        nrf_cal_taken(&s, true);
        CHECK_EQ(nrf_press(&s, 300u, false), NRF_ACT_CAL);
    }
    nrf_cal_taken(&s, true);
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    l.ang.cal_mg = 1000u;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[3].text, "NEXT: LEFT EDGE UP");
    naf_cal_edges(false);
}

int main(void)
{
    RUN(the_boot_face_ends_in_the_angle_face_after_10s_or_a_link);
    RUN(the_angle_face_shows_the_angle_and_the_travel_in_mm);
    RUN(without_a_length_the_face_asks_for_one_where_it_is_set);
    RUN(the_travel_is_length_times_sine_rounded_to_a_tenth);
    RUN(the_ring_is_half_a_turn_each_way_at_arc_scale_and_no_further);
    RUN(the_hinge_goes_amber_from_0_87g_and_red_under_0_50g);
    RUN(zero_is_the_faces_hold_and_shows_its_answer_for_2s);
    RUN(a_hold_shows_a_second_ring_from_200ms_filling_over_1s);
    RUN(the_angle_setup_has_its_nine_rows);
    RUN(length_is_0_or_10_to_500mm_by_1mm_then_5mm);
    RUN(the_choices_and_save_hand_the_angle_settings_over);
    RUN(stored_settings_out_of_their_choices_read_as_the_defaults);
    RUN(calibrate_runs_six_faces_each_taken_before_the_next);
    RUN(calibrate_names_the_edges_as_the_boards_screen_reads);
    RUN(a_power_message_takes_the_screen_in_node_words);
    RUN(every_angle_face_fits_the_round_glass_in_both_languages);
    return test_summary("node_aface");
}
