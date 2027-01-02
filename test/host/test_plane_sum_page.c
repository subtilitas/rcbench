/**
 * @file
 * @brief What SUMMARY says (plane_sum_draw.c), read off the canvas: every
 *        word of a row, of the line under the rows and of a row's page, for
 *        batches made here and opened as LOGS opens them, off the card.
 *
 * The plane is a glider with 16 servos, 5 pairs and 6 single ones.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "../../shared/ui/plane/plane_art.h"
#include "../../shared/ui/plane/plane_sum_int.h"

#include "text_mask.h"
#include "../../shared/ui/plane/plane_screen_test.h"

/** @brief The rows' batch, until page_of() writes it. */
static plane_batch_data_t g_d;

/** @brief The glider in place of the rig's plane, on the bench or a node. */
static void glider(bool node)
{
    static const uint8_t k_most[][2] = {
        { PLANE_ASK_AILERONS, 2u }, { PLANE_ASK_FLAPS, 2u },
        { PLANE_ASK_AIRBRAKES, 1u }, { PLANE_ASK_OTHERS, 4u },
    };
    static const plane_goals_t g = { { 200u, 120u }, 10u, 5u, 45u };
    plane_t *p = plane_ctl_edit();
    CHECK_EQ(plane_init(p, PLANE_GLIDER), PLANE_OK);
    for (size_t i = 0u; i < sizeof(k_most) / sizeof(k_most[0]); ++i) {
        CHECK_EQ(plane_set_count(p, (plane_ask_t)k_most[i][0], k_most[i][1]),
                 PLANE_OK);
    }
    if (node) {
        CHECK_EQ(plane_set_node(p, "A0:B1:C2:7F:3A:10 P", "rcbench-srv-3A10"), PLANE_OK);
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    CHECK_EQ(n, 16u);
    for (size_t i = 0u; i < n; ++i) {
        char id[SERVO_ID_SIZE];
        (void)snprintf(id, sizeof(id), "KST_X10-%05u", (unsigned)i);
        CHECK_EQ(plane_set_servo(p, keys[i], id, NULL), PLANE_OK);
    }
    for (unsigned k = 0u; k < PLANE_GROUPS; ++k) {
        (void)plane_set_goals(p, (plane_group_t)k, &g);
    }
}

/** @brief Every servo of the run passed, each side with its figures. */
static void passed(plane_run_t run, bool node)
{
    glider(node);
    plane_t *p = plane_ctl_edit();
    memset(&g_d, 0, sizeof(g_d));
    g_d.number = 1u;
    g_d.run = (uint8_t)run;
    g_d.writes = run != PLANE_RUN_TEST;
    p->batch = 1u;
    p->run = (uint8_t)run;
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        const plane_pos_t *pos = plane_pos(p, (plane_key_t)k);
        plane_row_t *r = &g_d.row[k];
        if (pos == NULL || pos->servo[0] == '\0') {
            continue;
        }
        memcpy(r->servo, pos->servo, sizeof(r->servo));
        if (!plane_batch_takes(p, (plane_key_t)k, run)) {
            r->state = PLANE_SKIPPED;
            continue;
        }
        r->state = PLANE_PASSED;
        r->own = node;
        r->idle = !node;
        r->idle_ma = 50u;
        r->ident.known = true;
        if (run == PLANE_RUN_TEST) {
            r->travel_ms = node ? 0u : 150u;
            r->hold_ma = 300u;
            r->peak_ma = 1200u;
            continue;
        }
        r->way = plane_group((plane_key_t)k) != PLANE_G_NONE ? 1u : 0u;
        r->ends = true;
        r->bound = 1u;
        r->end_us[0] = 1100u;
        r->end_us[1] = 1880u;
        if (run == PLANE_RUN_RUDDER_AUTO) {
            r->throws = r->goals_known = r->line = true;
            r->line_ddeg = -15;
            CHECK(plane_goals(p, plane_group((plane_key_t)k), &r->goals));
            r->throw_ddeg[0] = 200;
            r->throw_ddeg[1] = -120;
        }
    }
}

/** @brief The batch on the card and its page.  @param row a row's page, or
 *         under 0 all of them */
static void page_of(int row)
{
    static char text[PLANE_BATCH_MAX + 1u];
    char path[PLANE_BATCH_PATH_SIZE];
    const size_t n = plane_batch_format(plane_ctl_plane(), &g_d, text,
                                        sizeof(text));
    CHECK(n > 0u);
    (void)plane_batch_path(path, sizeof(path), "Bixler", 1u);
    pcard_put(path, text, n);
    ps_open(1u);
    bp_ms(300u);
    CHECK_EQ(ps.file, PB_FILE_READY);
    if (row >= 0) {
        bp_tap(PLANE_C_SUM_ROW, row);
        CHECK_EQ(ps.view, PS_VIEW_ONE);
    }
    scr->render(&cv, 0);
}

/** @brief Whether the page has a string in a face, by its first cells up to
 *         TEXT_MASK_W, in one of the inks SUMMARY draws in.  @param t it
 *  @param r where  @param font the face  @param only that ink alone, or the
 *         page's ground for any  @return whether it is so */
static bool in_ink(gfx_rect_t r, const char *t, const gfx_font_t *font,
                   gfx_color_t only)
{
    static gfx_color_t ref[TEXT_MASK_W * TEXT_MASK_H];
    const gfx_color_t ink[] = { UI_TEXT, UI_TEXT_DIM, UI_TEXT_FAINT, UI_WARN,
                                UI_OK, UI_DANGER, UI_ACCENT };
    const gfx_color_t on[] = { UI_BG, UI_PANEL };
    char cut[64];
    (void)snprintf(cut, sizeof(cut), "%s", t);
    size_t n = strlen(cut);
    while (n > 0u && (gfx_text_width(font, cut, 1) > TEXT_MASK_W
                      || ((unsigned char)t[n] & 0xC0u) == 0x80u)) {
        cut[--n] = '\0';            /* no half of a two-byte sign */
    }
    const int tw = gfx_text_width(font, cut, 1);
    const int th = gfx_text_height(font, 1);
    for (size_t i = 0u; i < sizeof(ink) / sizeof(ink[0]); ++i) {
        if (only != UI_BG && ink[i] != only) {
            continue;
        }
        for (size_t k = 0u; k < sizeof(on) / sizeof(on[0]); ++k) {
            gfx_canvas_t c;
            gfx_canvas_init(&c, ref, TEXT_MASK_W, TEXT_MASK_H, 0);
            gfx_clear(&c, on[k]);
            gfx_text(&c, 0, 0, cut, font, ink[i], 1);
            if (text_mask_at(cv.pixels, cv.stride, r, ref, tw, th)) {
                return true;
            }
        }
    }
    return false;
}

/** @brief The same in either face of the page.  @param r where
 *  @param t the string  @return whether it is so */
static bool has_in(gfx_rect_t r, const char *t)
{
    return in_ink(r, t, UI_FONT_BAND, UI_BG)
           || in_ink(r, t, UI_FONT_BODY, UI_BG)
           || in_ink(r, t, UI_FONT_LABEL, UI_BG);
}

/** @brief The same over a band of the page.  @param y its top  @param h its
 *         height  @param t the string */
#define HAS(y, h, t)                                                          \
    do {                                                                      \
        if (!has_in(gfx_rect_make(0, (y), UI_PANEL_W, (h)), (t))) {           \
            T_FAIL("not drawn: %s", (t));                                     \
        }                                                                     \
    } while (0)

/** @brief A row says it.  @param i the row  @param t the string */
static void row_has(int i, const char *t)
{
    const gfx_rect_t r = ps_row_rect(ps_sum(), i);
    if (!has_in(r, t)) {
        T_FAIL("row %d has no %s", i, t);
    }
}

/** @brief A card of a row's page says it.  @param i the side
 *  @param t the string */
static void card_has(int i, const char *t)
{
    if (!has_in(ps_card_rect(i), t)) {
        T_FAIL("card %d has no %s", i, t);
    }
}

/** @brief The head and the line under it. */
static void head_has(const char *t)
{
    HAS(PL_Y - 6, PS_HEAD_H + 2, t);
}

/** @brief The line under the rows. */
static void next_has(const char *t)
{
    HAS(PL_Y + PS_HEAD_H + PS_COL_H, PL_CH - PS_HEAD_H - PS_COL_H, t);
}

static void up(void)
{
    bp_up();
    bp_open();
}

TEST_CASE(rudder_auto_in_words)
{
    up();
    passed(PLANE_RUN_RUDDER_AUTO, false);
    page_of(-1);
    head_has("RUDDER AUTO: ALL 12 PASSED");
    HAS(PL_Y + 10, 30, "4 WITHOUT A HINGE");
    next_has("EVERY SERVO OF THIS BATCH");
    row_has(0, "AILERONS OUTER");
    row_has(0, "20.0°");
    row_has(0, "12.0°");
    row_has(0, "0.0°");
    row_has(6, "L 20.0°");
    row_has(6, "R 12.0°");
    g_d.row[PLANE_K_AILERON_L1].used_pct[0] = 40u;
    g_d.row[PLANE_K_AILERON_L1].used_pct[1] = 44u;
    g_d.row[PLANE_K_AILERON_L1].arm_x10 = 5u;
    g_d.row[PLANE_K_AILERON_L1].horn_x10 = 20u;
    g_d.row[PLANE_K_AILERON_R1].used_pct[0] = 88u;
    g_d.row[PLANE_K_AILERON_R1].used_pct[1] = 80u;
    /* Off the tolerance, about another line, skipped, open. */
    g_d.row[PLANE_K_AILERON_R1].throw_ddeg[0] = 190;
    g_d.row[PLANE_K_AILERON_R1].state = PLANE_FAILED;
    g_d.row[PLANE_K_AILERON_R1].code = 316u;
    g_d.row[PLANE_K_AILERON_L2].line = false;
    g_d.row[PLANE_K_FLAP_L1].state = PLANE_SKIPPED;
    memset(&g_d.row[PLANE_K_RUDDER_1], 0, sizeof(plane_row_t));
    memcpy(g_d.row[PLANE_K_RUDDER_1].servo,
           plane_pos(plane_ctl_plane(), PLANE_K_RUDDER_1)->servo,
           SERVO_ID_SIZE);
    page_of(-1);
    head_has("RUDDER AUTO: 9 OF 12 PASS");
    row_has(0, "19.0°");
    const gfx_rect_t r0 = ps_row_rect(ps_sum(), 0);
    CHECK(in_ink(r0, "19.0°", UI_FONT_BAND, UI_DANGER));    /* out of it */
    CHECK(!in_ink(r0, "12.0°", UI_FONT_BAND, UI_DANGER));
    row_has(0, "1.0°");
    row_has(1, "AXIS / HINGE LINE");
    row_has(6, "OPEN");
    next_has("NEXT: AILERON RIGHT OUTER");
    page_of(0);
    HAS(PL_Y, 40, "DIFFERENCE UP 1.0°, DOWN ");
    card_has(0, "PASSED");
    card_has(0, "20.0° (ASKED 20.0°, TOL. ");
    card_has(0, "HINGE LINE, 1.5° OFF THE ");
    card_has(0, "1100us / 1880us");
    card_has(0, "1000us: UP");
    card_has(0, "50mA, ALL SERVOS");
    card_has(0, "44% TOO LITTLE");
    card_has(0, "CHANGE");
    card_has(0, "SERVO ARM 0.5x, SHORTER");
    card_has(0, "OR RUDDER HORN 2.0x, ");
    card_has(1, "FAILED");
    card_has(1, "88% GOOD");
    page_of(1);
    HAS(PL_Y, 40, "NOT COMPARED: ONE ANGLE I");
    card_has(0, "NODE AXIS");
    page_of(2);
    HAS(PL_Y, 40, "NOT COMPARED: BOTH SIDES ");
    card_has(0, "SKIPPED");
    page_of(6);
    card_has(0, "OPEN");
    bp_down();
}

/* A row's share and levers as the result card and the page of a pair say
 * them, in both languages. */
TEST_CASE(the_linkage_check_in_words)
{
    static const struct {
        uint16_t    used[2];
        uint8_t     arm, horn;
        bool        good;
        const char *share[2], *lever[2], *other[2];
    } k[] = {
        { { 44u, 40u }, 5u, 20u, false,
          { "TRAVEL USED 44% TOO LITTLE", "WEG GENUTZT 44% ZU WENIG" },
          { "SERVO ARM 0.5x, SHORTER", "SERVOHORN 0.5x, KÜRZER" },
          { "OR RUDDER HORN 2.0x, LONGER", "ODER RUDERHORN 2.0x, LÄNGER" } },
        { { 1u, 79u }, 0u, 12u, false,
          { "TRAVEL USED 79% TOO LITTLE", "WEG GENUTZT 79% ZU WENIG" },
          { "RUDDER HORN 1.2x, LONGER", "RUDERHORN 1.2x, LÄNGER" }, { NULL, NULL } },
        { { 1u, 79u }, 9u, 0u, false,
          { "TRAVEL USED 79% TOO LITTLE", "WEG GENUTZT 79% ZU WENIG" },
          { "SERVO ARM 0.9x, SHORTER", "SERVOHORN 0.9x, KÜRZER" }, { NULL, NULL } },
        { { 80u, 100u }, 0u, 0u, true,
          { "TRAVEL USED 100% GOOD", "WEG GENUTZT 100% GUT" },
          { NULL, NULL }, { NULL, NULL } },
        { { 101u, 1u }, 11u, 0u, false,
          { "TRAVEL USED 101% TARGET NOT REACHED",
            "WEG GENUTZT 101% SOLL NICHT ERREICHT" },
          { "SERVO ARM 1.1x, LONGER", "SERVOHORN 1.1x, LÄNGER" }, { NULL, NULL } },
        { { 999u, 1u }, 0u, 9u, false,
          { "TRAVEL USED 999% TARGET NOT REACHED",
            "WEG GENUTZT 999% SOLL NICHT ERREICHT" },
          { "RUDDER HORN 0.9x, SHORTER", "RUDERHORN 0.9x, KÜRZER" }, { NULL, NULL } },
    };
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
            const plane_row_t r = { .used_pct = { k[i].used[0], k[i].used[1] },
                                    .arm_x10 = k[i].arm,
                                    .horn_x10 = k[i].horn };
            char b[64];
            int ink = -1;
            CHECK(pb_linkage_text(&r, b, sizeof(b), &ink));
            CHECK_STR_EQ(b, k[i].share[lang]);
            CHECK_EQ(ink, k[i].good ? (int)UI_C_OK : (int)UI_C_WARN);
            const int levers = (k[i].lever[lang] != NULL ? 1 : 0)
                               + (k[i].other[lang] != NULL ? 1 : 0);
            CHECK_EQ(pb_lever_text(&r, -1, b, sizeof(b)), levers);
            for (int n = 0; n < levers; ++n) {
                (void)pb_lever_text(&r, n, b, sizeof(b));
                CHECK_STR_EQ(b, n == 0 ? k[i].lever[lang] : k[i].other[lang]);
                CHECK(gfx_text_width(UI_FONT_BAND, b, 1) <= PL_RW - 20);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    const plane_row_t none = { .arm_x10 = 5u };
    char b[64];
    int ink = 0;
    CHECK(!pb_used_text(&none, b, sizeof(b), &ink));
    CHECK(!pb_linkage_text(&none, b, sizeof(b), &ink));
    CHECK_EQ(pb_lever_text(&none, 0, b, sizeof(b)), 0);
}

/* The plane as it is now marks the rows: another servo, none, other angles. */
TEST_CASE(a_plane_changed_since_in_words)
{
    static const plane_goals_t g = { { 250u, 120u }, 10u, 5u, 45u };
    up();
    passed(PLANE_RUN_RUDDER_AUTO, false);
    page_of(-1);
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_AILERON_R1,
                             "KST_X10-000ZZ", NULL), PLANE_OK);
    CHECK_EQ(plane_set_goals(plane_ctl_edit(), PLANE_G_FLAPS, &g), PLANE_OK);
    plane_screen_invalidate();
    scr->render(&cv, 0);
    head_has("THE PLANE WAS CHANGED SIN");
    head_has("RUDDER AUTO: 7 OF 12 PASS");  /* 4 flaps and that one open */
    next_has("NEXT: FLAP LEFT OUTER IS ");
    row_has(0, "OTHER SERVO");
    int flaps = -1;
    for (int i = 0; i < (int)ps_sum()->rows; ++i) {
        flaps = ps_sum()->row[i].side[0].key == PLANE_K_FLAP_L1 ? i : flaps;
    }
    CHECK(flaps > 0);
    row_has(flaps, "OLD ANGLES");
    bp_tap(PLANE_C_SUM_ROW, 0);
    scr->render(&cv, 0);
    card_has(1, "OTHER SERVO");
    bp_tap(PLANE_C_SUM_BACK, 0);
    bp_tap(PLANE_C_SUM_ROW, flaps);
    scr->render(&cv, 0);
    card_has(0, "OLD ANGLES");
    /* A later batch of the plane: this one is an older one. */
    plane_ctl_edit()->batch = 4u;
    ps_open(1u);
    bp_ms(300u);
    scr->render(&cv, 0);
    next_has("AN OLDER BATCH: THE PLANE");
    /* Its rows stand as they were, whatever the plane has now. */
    CHECK(!ps_sum()->changed);
    CHECK_EQ(ps_sum()->row[0].side[1].mark, PLANE_MARK_NONE);
    CHECK_EQ(ps_sum()->row[flaps].side[0].mark, PLANE_MARK_NONE);
    CHECK(!has_in(ps_row_rect(ps_sum(), 0), "OTHER SERVO"));
    CHECK(in_ink(gfx_rect_make(0, PL_Y - 6, UI_PANEL_W, 30),
                 "RUDDER AUTO: ALL 12 P", UI_FONT_BODY, UI_OK));
    bp_down();
}

TEST_CASE(limit_run_in_words)
{
    up();
    passed(PLANE_RUN_LIMIT_RUN, false);
    page_of(-1);
    head_has("LIMIT RUN: ALL 16 PASSED");
    row_has(0, "1100us");
    row_has(0, "1880us");
    row_has(0, "0us");
    /* No way known on one side; the rudder's; a servo without a surface. */
    g_d.row[PLANE_K_AILERON_R1].way = 0u;
    g_d.row[PLANE_K_AILERON_L2].way = 2u;
    g_d.row[PLANE_K_RUDDER_1].way = 2u;
    page_of(-1);
    row_has(0, "DIRECTION NOT KNOWN");
    row_has(0, "1100-1880us");
    page_of(0);
    HAS(PL_Y, 40, "NOT COMPARED: WHICH WAY 1");
    page_of(1);
    HAS(PL_Y, 40, "DIFFERENCE UP 20us, DOWN ");
    card_has(0, "1000us: DOWN");
    const int last = (int)ps_sum()->rows - 1;
    page_of(last);
    card_has(0, "1000us: RIGHT");
    g_d.row[PLANE_K_RUDDER_1].way = 1u;
    page_of(last);
    card_has(0, "1000us: LEFT");
    /* SEARCH ONLY: free is good, and what binds is no pass. */
    for (int k = 0; k < (int)PLANE_KEYS; ++k) {
        if (g_d.row[k].servo[0] != '\0') {
            g_d.row[k].state = PLANE_FREE;
            g_d.row[k].free_ma[0] = 112u;
        }
    }
    g_d.writes = false;
    page_of(-1);
    head_has("LIMIT RUN: ALL 16 FREE");
    page_of(0);
    card_has(0, "FREE");
    card_has(0, "112mA / 0mA");
    plane_row_t *r = &g_d.row[PLANE_K_AILERON_R1];
    r->state = PLANE_BINDS;
    for (unsigned side = 0u; side < 2u; ++side) {
        r->bound = side == 0u ? 2u : 3u;
        r->bind_us[side] = 1210u;
        r->bind_us[1u - side] = 0u;
        page_of(-1);
        head_has("LIMIT RUN: 15 OF 16 FREE,");
        next_has("NEXT: AILERON RIGHT OUTER");
        page_of(0);
        card_has(1, "BINDS AT");
        card_has(1, side == 0u ? "1210us / -" : "- / 1210us");
    }
    r->state = PLANE_SKIPPED;
    page_of(-1);
    next_has("NEXT: AILERON RIGHT OUTER");
    head_has("LIMIT RUN: 15 OF 16 FREE,");
    bp_down();
}

TEST_CASE(a_test_in_words)
{
    up();
    passed(PLANE_RUN_TEST, false);
    page_of(-1);
    head_has("AUTOMATIC TEST: ALL 16 PA");
    HAS(PL_Y + 10, 30, "CURRENTS ABOVE REST");
    row_has(0, "150ms");
    row_has(0, "250mA");
    row_has(0, "1150mA");
    /* A rest over 200mA, none measured, and two voltages. */
    g_d.row[PLANE_K_AILERON_R1].idle_ma = 431u;
    g_d.row[PLANE_K_AILERON_L2].idle = false;
    g_d.row[PLANE_K_FLAP_L1].supply_dv = 74u;
    page_of(-1);
    row_has(0, "REST HIGH");
    row_has(1, "NO REST");
    int flaps = 0;
    while (ps_sum()->row[flaps].side[0].key != PLANE_K_FLAP_L1) {
        ++flaps;
    }
    row_has(flaps, "TWO VOLTAGES");
    page_of(0);
    HAS(PL_Y, 40, "DIFFERENCE TIME 0ms. CURR");
    card_has(0, "250mA ABOVE REST");
    card_has(1, "300mA, ALL SERVOS");
    card_has(1, "431mA, ALL SERVOS");
    page_of(1);
    card_has(0, "1200mA, ALL SERVOS");
    page_of(flaps);
    HAS(PL_Y, 40, "NOT COMPARED: THE TWO TES");
    card_has(0, "7.4V");
    bp_down();
}

/* On a servo node the port's own current, and no travel time. */
TEST_CASE(a_test_on_a_node_in_words)
{
    up();
    passed(PLANE_RUN_TEST, true);
    page_of(-1);
    HAS(PL_Y + 10, 30, "CURRENTS OF EACH PORT");
    row_has(0, "300mA");
    page_of(0);
    card_has(0, "300mA, THIS PORT");
    CHECK(!has_in(ps_card_rect(0), "TRAVEL TIME"));
    CHECK(!has_in(ps_card_rect(0), "REST"));
    bp_down();
}

/* The values to restore come first, in the maker's words; the name gives way
 * where the line is full. */
TEST_CASE(what_comes_next_in_words)
{
    up();
    passed(PLANE_RUN_RUDDER_AUTO, false);
    plane_row_t *r = &g_d.row[PLANE_K_AILERON_R1];
    r->state = PLANE_FAILED;
    r->code = 308u;
    r->restore[0] = 120u;
    r->restore[1] = 118u;
    const int y = PL_Y + PS_HEAD_H + PS_COL_H + 6 * PS_ROW_H;
    for (unsigned fam = 0u; fam < 2u; ++fam) {
        r->ident.family = (uint8_t)fam;
        page_of(-1);
        next_has("NEXT: AILERON RIGHT OUTER");
        CHECK(has_in(gfx_rect_make(UI_PANEL_W / 3, y, 2 * UI_PANEL_W / 3, 30),
                     fam == 0u ? "OLD VALUES: SERVO, KST."
                               : "OLD VALUES: SERVO, HITEC."));
    }
    /* Each row that owes one says so, whichever comes next. */
    row_has(0, "RIGHT: RESTORE");
    CHECK(!has_in(ps_row_rect(ps_sum(), 1), "RESTORE"));
    g_d.row[PLANE_K_AILERON_L1].restore[1] = 90u;
    g_d.row[PLANE_K_AILERON_L2].restore[0] = 90u;
    g_d.row[PLANE_K_RUDDER_1].restore[0] = 90u;
    page_of(-1);
    row_has(0, "LEFT+RIGHT: RESTORE");
    row_has(1, "LEFT: RESTORE");
    row_has(6, "RESTORE");
    g_d.row[PLANE_K_AILERON_L1].restore[1] = 0u;
    g_d.row[PLANE_K_AILERON_L2].restore[0] = 0u;
    g_d.row[PLANE_K_RUDDER_1].restore[0] = 0u;
    page_of(0);
    card_has(1, "VALUES BEFORE");
    card_has(1, "120 / 118");
    ui_text_set_language(UI_LANG_DE);
    for (int i = -1; i < (int)ps_sum()->rows; ++i) {
        page_of(i);
        bp_page();
    }
    page_of(0);
    card_has(1, "WERTE VORHER");
    ui_text_set_language(UI_LANG_EN);
    /* An open one: CONTINUE. */
    r->state = PLANE_PASSED;
    r->code = r->restore[0] = r->restore[1] = 0u;
    r->run[0] = '\0';
    r = &g_d.row[PLANE_K_ELEVATOR_1];
    r->state = PLANE_OPEN;
    r->throws = r->ends = false;
    page_of(-1);
    next_has("NEXT: ELEVATOR IS OPEN. C");
    bp_down();
}

/* All passed, and a servo has gone since: no green. */
TEST_CASE(all_passed_on_another_plane_is_amber)
{
    const gfx_rect_t head = gfx_rect_make(0, PL_Y - 6, UI_PANEL_W, 30);
    up();
    passed(PLANE_RUN_RUDDER_AUTO, false);
    page_of(-1);
    CHECK(in_ink(head, "RUDDER AUTO: ALL 12 P", UI_FONT_BODY, UI_OK));
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_RUDDER_1, "", NULL),
             PLANE_OK);
    plane_screen_invalidate();
    scr->render(&cv, 0);
    CHECK(in_ink(head, "RUDDER AUTO: ALL 11 P", UI_FONT_BODY, UI_WARN));
    /* A servo where there was none is open, by the name it has now. */
    CHECK_EQ(plane_set_servo(plane_ctl_edit(), PLANE_K_RUDDER_1,
                             "KST_X10-000ZZ", NULL), PLANE_OK);
    CHECK_EQ(plane_set_name(plane_ctl_edit(), PLANE_K_RUDDER_1, "my rudder"),
             PLANE_OK);
    plane_screen_invalidate();
    scr->render(&cv, 0);
    head_has("RUDDER AUTO: 11 OF 12 PAS");
    next_has("NEXT: my rudder IS OPEN. ");
    bp_down();
}

/* Throws out of a file of format 1: nobody knows what they are about. */
TEST_CASE(an_axis_not_known_in_words)
{
    up();
    passed(PLANE_RUN_RUDDER_AUTO, false);
    g_d.row[PLANE_K_AILERON_R1].line = false;
    g_d.row[PLANE_K_AILERON_R1].line_unknown = true;
    page_of(-1);
    row_has(0, "AXIS NOT KNOWN");
    page_of(0);
    HAS(PL_Y, 40, "NOT COMPARED: ABOUT WHICH");
    card_has(1, "NOT KNOWN");
    bp_down();
}

/* What comes next names the position in full: every name there is, and a
 * person's own of the most cells, before each of the sentences. */
TEST_CASE(what_comes_next_has_room_for_every_name)
{
    static const ui_text_id_t k_next[] = {
        TX_PS_NX_RESTORE, TX_PS_NX_FAILED, TX_PS_NX_OPEN, TX_PS_NX_BINDS,
        TX_PS_NX_SKIPPED,
    };
    static plane_t p;
    const int w = UI_PANEL_W - 2 * PL_X - 8;
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        int cells = (int)PLANE_POS_NAME_SIZE - 1;
        for (unsigned t = 0u; t < PLANE_TYPE_COUNT; ++t) {
            CHECK_EQ(plane_init(&p, (plane_type_t)t), PLANE_OK);
            for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
                plane_range_t r;
                if (plane_ask((plane_type_t)t, (plane_ask_t)a, &r)) {
                    (void)plane_set_count(&p, (plane_ask_t)a, r.max);
                }
            }
            plane_key_t keys[PLANE_SHOWN_MAX];
            const size_t n = plane_list(&p, keys);
            for (size_t i = 0u; i < n; ++i) {
                char name[48];
                (void)pl_pos_name(&p, keys[i], name, sizeof(name));
                const int c = gfx_text_width(UI_FONT_BAND, name, 1) / 10;
                cells = c > cells ? c : cells;
            }
        }
        for (size_t i = 0u; i < sizeof(k_next) / sizeof(k_next[0]); ++i) {
            /* The two "%s" are 4 cells; the second is KST or HITEC. */
            const int fix = gfx_text_width(UI_FONT_BAND, ui_tr(k_next[i]), 1)
                            - (i == 0u ? 40 : 20) + (i == 0u ? 50 : 0);
            if (fix + 10 * cells > w) {
                T_FAIL("lang %d, sentence %d: %dpx in %dpx", lang, (int)i,
                       fix + 10 * cells, w);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/** @brief Clear the blob of @p ink at a pixel of the canvas.
 *  @param at Pixels still to look at.  @param n How many.  @param ink It.
 *  @return its pixels */
static unsigned blob_clear(int *at, unsigned n, gfx_color_t ink)
{
    unsigned size = 0u;
    while (n > 0u) {
        const int i = at[--n];
        if (fb[i] != ink) {
            continue;
        }
        fb[i] = (gfx_color_t)~ink;
        ++size;
        at[n++] = i - 1;
        at[n++] = i + 1;
        at[n++] = i - UI_PANEL_W;
        at[n++] = i + UI_PANEL_W;
    }
    return size;
}

/** @brief The pixels of a check in its own colour, drawn by itself. */
static unsigned check_size(void)
{
    enum { S = 24 };
    static gfx_color_t px[S * S];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, S, S, S);
    gfx_clear(&c, UI_PANEL_SUNK);
    pl_state_sign(&c, S / 2, S / 2, UI_OK);
    unsigned n = 0u;
    for (int i = 0; i < S * S; ++i) {
        n += px[i] == UI_OK ? 1u : 0u;
    }
    CHECK(n >= 10u);
    return n;
}

/* A result reads without its colour: the signs differ in shape. */
TEST_CASE(a_results_sign_differs_in_shape)
{
    enum { S = 24 };
    const gfx_color_t ink[] = { UI_OK, UI_DANGER, UI_WARN, UI_TEXT_FAINT };
    static gfx_color_t px[4][S * S];
    for (size_t i = 0u; i < 4u; ++i) {
        gfx_canvas_t c;
        gfx_canvas_init(&c, px[i], S, S, S);
        gfx_clear(&c, UI_PANEL);
        pl_state_sign(&c, S / 2, S / 2, ink[i]);
        for (size_t k = 0u; k < i; ++k) {
            unsigned d = 0u;
            for (int p = 0; p < S * S; ++p) {
                d += (px[i][p] != UI_PANEL) != (px[k][p] != UI_PANEL) ? 1u : 0u;
            }
            if (d < 30u) {
                T_FAIL("signs %u and %u differ in %u pixels", (unsigned)i, (unsigned)k, d);
            }
        }
    }
}

/* SUMMARY's drawing under a few rows is a quarter of the plane's page: each
 * dot stands by itself, those of the tail too. */
TEST_CASE(the_small_drawing_keeps_its_dots_apart)
{
    static int at[4 * UI_PANEL_W * UI_PANEL_H];
    static const uint8_t k_tail[] = { PLANE_TAIL_CROSS, PLANE_TAIL_V };
    static const int k_h[] = { 426, 260, 200, 150 };
    for (size_t t = 0u; t < 2u; ++t) {
        for (size_t h = 0u; h < sizeof(k_h) / sizeof(k_h[0]); ++h) {
            bp_up();
            glider(false);
            plane_t *p = plane_ctl_edit();
            CHECK_EQ(plane_set_count(p, PLANE_ASK_TAIL, k_tail[t]), PLANE_OK);
            plane_key_t keys[PLANE_SHOWN_MAX];
            const size_t n = plane_list(p, keys);
            unsigned want = 0u, have = 0u;
            for (size_t i = 0u; i < n; ++i) {
                plane_spot_t s;
                char id[SERVO_ID_SIZE];
                (void)snprintf(id, sizeof(id), "KST_X11-%05u", (unsigned)i);
                (void)plane_set_servo(p, keys[i], id, NULL);
                p->pos[keys[i]].state = (uint8_t)PLANE_PASSED;
                want += plane_art_spot(p, keys[i], &s) ? 1u : 0u;
            }
            gfx_canvas_t c;
            gfx_canvas_init(&c, fb, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
            gfx_clear(&c, UI_BG);
            pl_draw_small(&c, gfx_rect_make(20, 20, 980, k_h[h]));
            /* 260px and less: the dot is its sign alone, a check that no
             * neighbour's covers a pixel of. */
            const unsigned whole = k_h[h] <= 260 ? check_size() : 40u;
            for (int i = UI_PANEL_W; i < UI_PANEL_W * (UI_PANEL_H - 1); ++i) {
                if (fb[i] == UI_OK) {
                    at[0] = i;
                    have += blob_clear(at, 1u, UI_OK) >= whole ? 1u : 0u;
                }
            }
            if (have != want) {
                T_FAIL("tail %u, %dpx high: %u of %u dots stand alone",
                       (unsigned)t, k_h[h], have, want);
            }
            bp_down();
        }
    }
}

int main(void)
{
    RUN(rudder_auto_in_words);
    RUN(the_linkage_check_in_words);
    RUN(a_plane_changed_since_in_words);
    RUN(limit_run_in_words);
    RUN(a_test_in_words);
    RUN(a_test_on_a_node_in_words);
    RUN(what_comes_next_in_words);
    RUN(all_passed_on_another_plane_is_amber);
    RUN(an_axis_not_known_in_words);
    RUN(what_comes_next_has_room_for_every_name);
    RUN(a_results_sign_differs_in_shape);
    RUN(the_small_drawing_keeps_its_dots_apart);
    return test_summary("plane_sum_page");
}
