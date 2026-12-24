/**
 * @file test_plane_sum_page.c
 * @brief What SUMMARY says (plane_sum_draw.c), read off the canvas: every
 *        word of a row, of the line under the rows and of a row's page, for
 *        batches made here and opened as LOGS opens them, off the card.
 *
 * The plane is a glider with 16 servos, 5 pairs and 6 single ones.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"

#include "../../shared/ui/plane/plane_sum_int.h"

#include "text_mask.h"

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
        CHECK_EQ(plane_set_node(p, "A0:B1:C2:7F:3A:10 P", "RSN9"), PLANE_OK);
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
 *  @param r where  @param font the face  @return whether it is so */
static bool in_face(gfx_rect_t r, const char *t, const gfx_font_t *font)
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
    return in_face(r, t, UI_FONT_BAND) || in_face(r, t, UI_FONT_BODY);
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
    card_has(1, "FAILED");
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
    page_of(-1);
    next_has("AN OLDER BATCH: THE PLANE");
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
    for (unsigned fam = 0u; fam < 2u; ++fam) {
        r->ident.family = (uint8_t)fam;
        page_of(-1);
        next_has("NEXT: AILERON RIGHT OUTER");
        const int y = PL_Y + PS_HEAD_H + PS_COL_H + 6 * PS_ROW_H;
        const gfx_rect_t end = gfx_rect_make(UI_PANEL_W / 3, y,
                                             2 * UI_PANEL_W / 3, 30);
        CHECK(has_in(end, fam == 0u ? "SERVO, KST, RESTORE."
                                    : "SERVO, HITEC, RESTORE."));
    }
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

int main(void)
{
    RUN(rudder_auto_in_words);
    RUN(a_plane_changed_since_in_words);
    RUN(limit_run_in_words);
    RUN(a_test_in_words);
    RUN(a_test_on_a_node_in_words);
    RUN(what_comes_next_in_words);
    return test_summary("plane_sum_page");
}
