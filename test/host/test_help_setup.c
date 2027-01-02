/**
 * @file
 * @brief SETUP's screen guide: two pages on the tiles, on a list and on
 * SENSORS, none over the keypad; every page fits in both languages and
 * themes, SAFE and ARMED, and marks each tile once.
 *
 * Cases:
 * - every_page_of_setup_fits
 * - the_tiles_pages_mark_every_tile_once
 * - a_list_marks_the_keys_of_a_row_whose_value_opens_the_keypad
 * - the_keypad_leaves_no_page
 * - the_list_draws_nothing_under_the_dock
 * - the_imu_entry_says_the_panel_reads_it
 * - the_servo_entry_names_the_four_steps_of_a_first_pairing
 *
 * SPDX-License-Identifier: MIT
 */

#include "nav_rig.h"

#include "help_check.h"
#include "out_bind.h"
#include "sensors_pane.h"
#include "wireless_pane.h"
#include "ui_board.h"
#include "ui_help.h"
#include "../../shared/ui/frame/ui_screen_test.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

/** @brief The board the next pose takes: a module, or the rbmod carrier. */
static uint16_t s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;

/** @brief SETUP's tiles on top. */
static void pose_hub(void)
{
    fresh();
    ui_board_set(s_board);
    to_overview();
    ui_router_goto(SCREEN_SETUP);
}

/**
 * @brief A tap on the tile of category @p cat.
 * @param cat The category.
 */
static void open_cat(setting_cat_t cat)
{
    gfx_rect_t r = gfx_rect_make(0, 0, 0, 0);
    (void)settings_hub_slot(settings_hub_cat_tile(cat), &r);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
}

/** @brief PANEL's list on top. */
static void pose_panel(void)
{
    pose_hub();
    open_cat(SET_CAT_APP);
}

/** @brief SD CARD's list on top. */
static void pose_card(void)
{
    pose_hub();
    open_cat(SET_CAT_CARD);
}

/** @brief SENSORS on top, its first entry selected. */
static void pose_sensors(void)
{
    pose_hub();
    open_cat(SET_CAT_SENSORS);
}

/** @brief WIRELESS on top, the IMU selected. */
static void pose_sensors_imu(void)
{
    pose_hub();
    open_cat(SET_CAT_WIRELESS);
    wireless_pane_select(WL_ENTRY_IMU);
}

/** @brief WIRELESS on top, the Dial selected and on. */
static void pose_wireless_dial(void)
{
    pose_hub();
    settings_set(SET_DIAL_EN, 1.0f);
    open_cat(SET_CAT_WIRELESS);
    wireless_pane_select(WL_ENTRY_DIAL);
}

/** @brief WIRELESS on top, the servo node selected and on. */
static void pose_wireless_srv(void)
{
    pose_hub();
    settings_set(SET_SNODE_EN, 1.0f);
    open_cat(SET_CAT_WIRELESS);
    wireless_pane_select(WL_ENTRY_SRV);
}

TEST_CASE(every_page_of_setup_fits)
{
    for (int b = 0; b < 2; ++b) {
        s_board = b ? (uint16_t)OUTBIND_BOARD_RBMOD
                    : (uint16_t)OUTBIND_BOARD_UNKNOWN;
        CHECK_EQ(check_every_state(settings_screen(), pose_hub, "hub"), 2);
        CHECK_EQ(check_every_state(settings_screen(), pose_panel, "panel"),
                 2);
        CHECK_EQ(check_every_state(settings_screen(), pose_card, "card"), 2);
        CHECK_EQ(check_every_state(settings_screen(), pose_sensors,
                                   "sensors"), 2);
        CHECK_EQ(check_every_state(settings_screen(), pose_sensors_imu,
                                   "wireless imu"), 2);
        CHECK_EQ(check_every_state(settings_screen(), pose_wireless_dial,
                                   "wireless dial"), 2);
        CHECK_EQ(check_every_state(settings_screen(), pose_wireless_srv,
                                   "wireless servo node"), 2);
        settings_set(SET_DIAL_EN, 0.0f);
        settings_set(SET_SNODE_EN, 0.0f);
    }
    s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    ui_board_set(s_board);
}

TEST_CASE(the_tiles_pages_mark_every_tile_once)
{
    for (int b = 0; b < 2; ++b) {
        s_board = b ? (uint16_t)OUTBIND_BOARD_RBMOD
                    : (uint16_t)OUTBIND_BOARD_UNKNOWN;
        pose_hub();
        int marked[SETTINGS_HUB_SLOTS] = { 0 };
        int saves = 0;
        for (int n = 0; n < 2; ++n) {
            ui_help_page_t p;
            REQUIRE(ui_help_page(settings_screen(), false, n, &p));
            for (int i = 0; i < p.count; ++i) {
                gfx_rect_t r = p.item[i].rect;
                saves += r.y > 400;
                for (int k = 0; k < settings_hub_tiles(); ++k) {
                    gfx_rect_t t;
                    REQUIRE(settings_hub_slot(k, &t));
                    marked[k] += r.y == t.y && r.x >= t.x
                                 && r.x < t.x + t.w;
                }
            }
        }
        for (int k = 0; k < settings_hub_tiles(); ++k) {
            if (marked[k] != 1) {
                T_FAIL("board %d: tile %d marked %d times", b, k, marked[k]);
            }
        }
        CHECK_EQ(saves, 1);
        /* Each tile named as it reads: PANEL first. */
        ui_help_page_t p;
        REQUIRE(ui_help_page(settings_screen(), false, 0, &p));
        CHECK_STR_EQ(p.item[0].label, ui_setting_category(SET_CAT_APP));
        CHECK_EQ(p.item[0].text, TX_HG_SET_PANEL);
        /* The hub holds no tile past its last: page 2 ends on SAVE. */
        REQUIRE(ui_help_page(settings_screen(), false, 1, &p));
        CHECK_EQ(p.count, (settings_hub_tiles() > 8) ? 5 : 4);
        CHECK(!ui_help_page(settings_screen(), false, 2, &p));
    }
    s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    ui_board_set(s_board);
}

TEST_CASE(a_list_marks_the_keys_of_a_row_whose_value_opens_the_keypad)
{
    s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    pose_panel();
    ui_help_page_t p;
    REQUIRE(ui_help_page(settings_screen(), false, 1, &p));
    CHECK_EQ(p.title, TX_HG_SET_TITLE_VALUES);
    /* Theme, the first row, is a choice; Brightness, the second, opens the
     * keypad: "-", its value, "+" and SAVE. */
    REQUIRE(p.count == 4);
    CHECK_STR_EQ(p.item[0].label, "-");
    CHECK_EQ(p.item[1].text, TX_HG_SET_VALUE);
    CHECK_STR_EQ(p.item[2].label, "+");
    CHECK_EQ(p.item[3].text, TX_HG_SET_SAVE);
    const gfx_rect_t minus = settings_screen_row_part(1, SETTINGS_ROW_MINUS);
    CHECK_EQ(p.item[0].rect.x, minus.x);
    CHECK_EQ(p.item[0].rect.y, minus.y);
    /* SD CARD has no row with a keypad: its first row with keys, a switch,
     * with "<" and ">". */
    pose_card();
    REQUIRE(ui_help_page(settings_screen(), false, 1, &p));
    REQUIRE(p.count == 3);
    CHECK_STR_EQ(p.item[0].label, "<");
    CHECK_STR_EQ(p.item[1].label, ">");
    CHECK_EQ(p.item[0].rect.y,
             settings_screen_row_part(0, SETTINGS_ROW_MINUS).y);
    /* The first page marks the row that leads, whole in the pane. */
    REQUIRE(ui_help_page(settings_screen(), false, 0, &p));
    CHECK_EQ(p.item[0].text, TX_HG_SET_ROW);
    CHECK(p.item[0].rect.y >= settings_screen_list_rect().y);
    /* SENSORS adds its selected entry, named as its card names it. */
    pose_sensors();
    REQUIRE(ui_help_page(settings_screen(), false, 0, &p));
    CHECK_EQ(p.title, TX_HG_SET_TITLE_SENSORS);
    char name[40];
    CHECK_STR_EQ(p.item[0].label,
                 sensors_pane_name(sensors_pane_selected(), name,
                                   sizeof(name)));
    CHECK_EQ(p.item[0].text, TX_HG_SET_ENTRY);
}

/* The IMU and the Dial are the panel's, over Bluetooth LE through the
 * ESP32-C6: their entries' marks say so and not that the IOmcu reads them,
 * every SENSORS entry's but the last two says the IOmcu reads it.  The
 * scanner's, on the panel's header P3, says it is not needed, and BUS
 * SENSOR's names the programming port. */
TEST_CASE(the_imu_entry_says_the_panel_reads_it)
{
    s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    for (int e = 0; e < SENS_ENTRY_COUNT; ++e) {
        pose_sensors();
        settings_screen_open_on(SET_CAT_SENSORS, e);
        ui_help_page_t p;
        REQUIRE(ui_help_page(settings_screen(), false, 0, &p));
        CHECK_EQ(p.item[0].text, (e == SENS_ENTRY_BUSTEL)
                                     ? TX_HG_SET_ENTRY_BUSTEL
                                 : (e == SENS_ENTRY_SCANNER)
                                     ? TX_HG_SET_ENTRY_SCANNER
                                     : TX_HG_SET_ENTRY);
    }
    for (int e = 0; e < WL_ENTRY_COUNT; ++e) {
        pose_hub();
        open_cat(SET_CAT_WIRELESS);
        wireless_pane_select(e);
        ui_help_page_t p;
        REQUIRE(ui_help_page(settings_screen(), false, 0, &p));
        CHECK_EQ(p.title, TX_HG_SET_TITLE_WIRELESS);
        const ui_text_id_t want = (e == WL_ENTRY_IMU)     ? TX_HG_SET_ENTRY_IMU
                                  : (e == WL_ENTRY_DIAL)  ? TX_HG_SET_ENTRY_DIAL
                                  : (e == WL_ENTRY_PNODE) ? TX_HG_SET_ENTRY_PNODE
                                  : (e == WL_ENTRY_PRINTER)
                                      ? TX_HG_SET_ENTRY_PRINTER
                                  : (e == WL_ENTRY_ANG) ? TX_HG_SET_ENTRY_ANG
                                  : (e == WL_ENTRY_SRV) ? TX_HG_SET_ENTRY_SRV
                                      : TX_HG_SET_ENTRY_BAL;
        CHECK_EQ(p.item[0].text, want);
    }
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        const char *s = ui_tr_in((ui_lang_t)l, TX_HG_SET_ENTRY_IMU);
        CHECK(strstr(s, "IOmcu") == NULL);
        CHECK(strstr(s, "Bluetooth LE") != NULL);
        CHECK(strstr(s, "ESP32-C6") != NULL);
    }
}

TEST_CASE(the_keypad_leaves_no_page)
{
    s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    pose_panel();
    CHECK_EQ(ui_help_count(settings_screen(), false), 2);
    const gfx_rect_t v = settings_screen_row_part(1, SETTINGS_ROW_VALUE);
    tap(v.x + v.w / 2, UI_BAND_H + v.y + v.h / 2);
    REQUIRE(settings_screen_keypad()->open);
    CHECK_EQ(ui_help_count(settings_screen(), false), 0);
    CHECK(!ui_router_guide_shown());
    ui_help_page_t p;
    CHECK(!ui_help_page(settings_screen(), false, 0, &p));
}

/* The dock's half holds the dock and nothing of the list: the list clips
 * its rows inside the router's clip, not in place of it. */
TEST_CASE(the_list_draws_nothing_under_the_dock)
{
    static gfx_color_t alone[(size_t)W * H];
    s_board = (uint16_t)OUTBIND_BOARD_UNKNOWN;
    for (int page = 0; page < 2; ++page) {
        pose_panel();
        const gfx_rect_t g = ui_band_guide_rect();
        tap(g.x + g.w / 2, g.y + g.h / 2);
        REQUIRE(ui_router_guide_open());
        ui_help_page_t p;
        if (page == 1) {
            REQUIRE(ui_help_page(settings_screen(), false, 0, &p));
            const gfx_rect_t b = ui_help_button_rect(p.side, UI_HELP_HIT_NEXT);
            tap(b.x + 10, b.y + 10);
        }
        REQUIRE(ui_help_page(settings_screen(), false, page, &p));
        for (int f = 0; f < 4; ++f) {
            /* From frame 2 on the list repaints on its own, as a save
             * taken by the store makes it. */
            if (f >= 2) {
                settings_screen_invalidate();
            }
            ui_router_tick(0.05f);
            ui_router_render(&cv, f & 1);
        }
        gfx_canvas_t c2;
        gfx_canvas_init(&c2, alone, W, H, W);
        gfx_clear(&c2, 0);
        ui_help_render_dock(&c2, &p, page, 2, false, UI_HELP_HIT_NONE);
        const gfx_rect_t d = ui_help_dock_rect(p.side);
        int diff = 0;
        for (int y = UI_BAND_H; y < UI_ALERT_Y; ++y) {
            for (int x = d.x - 8; x < d.x + d.w + 8; ++x) {
                diff += fb[(size_t)y * W + x] != alone[(size_t)y * W + x];
            }
        }
        if (diff != 0) {
            T_FAIL("page %d: %d pixels of the dock's half differ", page + 1,
                   diff);
        }
    }
}

/* A first pairing works without the documents: the entry's guide and the
 * pairing row's help line name 10s and the node's words in order, in both
 * languages: MENU, then BOND, then PAIR. */
TEST_CASE(the_servo_entry_names_the_four_steps_of_a_first_pairing)
{
    static const char *const k_en[] = { "MENU", "BOND", "PAIR" };
    static const char *const k_de[] = { "MENÜ", "BOND", "KOPPELN" };
    static const ui_text_id_t k_text[] = { TX_HG_SET_ENTRY_SRV,
                                           TX_SNODE_ROW_PAIR_HELP };
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        const char *const *w = (l == (int)UI_LANG_DE) ? k_de : k_en;
        for (size_t t = 0; t < sizeof(k_text) / sizeof(k_text[0]); ++t) {
            const char *s = ui_tr_in((ui_lang_t)l, k_text[t]);
            CHECK(strstr(s, "10s") != NULL);
            const char *at = s;
            for (int i = 0; i < 3; ++i) {
                const char *hit = strstr(at, w[i]);
                if (hit == NULL) {
                    T_FAIL("language %d text %d: no %s after the step before",
                           l, (int)t, w[i]);
                    break;
                }
                at = hit;
            }
        }
    }
}

int main(void)
{
    RUN(every_page_of_setup_fits);
    RUN(the_tiles_pages_mark_every_tile_once);
    RUN(a_list_marks_the_keys_of_a_row_whose_value_opens_the_keypad);
    RUN(the_keypad_leaves_no_page);
    RUN(the_list_draws_nothing_under_the_dock);
    RUN(the_imu_entry_says_the_panel_reads_it);
    RUN(the_servo_entry_names_the_four_steps_of_a_first_pairing);
    return test_summary("help_setup");
}
