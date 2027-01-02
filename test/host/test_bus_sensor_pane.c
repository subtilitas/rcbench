/**
 * @file
 * @brief SETUP > SENSORS > BUS SENSOR (bus_sensor_pane.h): the rows ON and
 *        OFF, every state's words in both languages, the port and the
 *        sensor chosen, the only sensor found taken by itself, the port's 5V
 *        by a 2s hold and off on the press, and an unknown value as `--`.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include <string.h>

#include "bus_sensor_pane.h"
#include "prog5v_box.h"
#include "sensors_pane.h"
#include "../../shared/ui/setup/sensors_pane_test.h"
#include "settings_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/setup/bus_sensor_pane_test.h"
#include "link_pages_bustel.h"

static bustel_feed_t f;

/* The 5V's published states: prog5v_box.c's ST_*. */
enum { P5_NO_SWITCH = 0, P5_READ_OFF = 2, P5_READ_ON = 3 };

/* The 8 x 16 cells of a UTF-8 text. */
static int ui_text_cells(const char *t)
{
    int n = 0;
    for (; *t != '\0'; ++t) {
        n += ((unsigned char)*t & 0xC0u) != 0x80u ? 1 : 0;
    }
    return n;
}

/* A tap and a drag, in the body's coordinates. */
static void tap_body(int x, int y) { tap(x, y + UI_BAND_H); }
static void drag_body(int x, int y, int x1, int y1)
{
    touch(x, y + UI_BAND_H, TOUCH_EVENT_DOWN, 0u);
    for (int i = 1; i <= 4; ++i) {
        touch(x + (x1 - x) * i / 4, y + (y1 - y) * i / 4 + UI_BAND_H,
              TOUCH_EVENT_MOVE, 0u);
    }
    touch(x1, y1 + UI_BAND_H, TOUCH_EVENT_UP, 0u);
}

/* The sensor ON with the feed of @p state. */
static void start(bustel_state_t state)
{
    settings_set_store(NULL);
    settings_init();
    settings_set(SET_BTEL_EN, 1.0f);
    fresh();
    to_overview();
    bus_sensor_pane_reset();
    prog5v_box_publish(P5_NO_SWITCH, 0u, PROG5V_HELD_NONE);
    memset(&f, 0, sizeof(f));
    f.state = (uint8_t)state;
    f.id = (uint8_t)LINK_BT_NO_ID;
    bus_sensor_pane_set_view(&f);
}

/* The row labelled @p id now, NULL for none. */
static const ui_setlist_custom_t *row(ui_text_id_t id)
{
    const ui_setlist_custom_t *r[BUS_SENSOR_ROWS_MAX] = { NULL };
    const int n = bus_sensor_pane_rows(r, BUS_SENSOR_ROWS_MAX);
    for (int i = 0; i < n; ++i) {
        if (r[i]->label == id) {
            return r[i];
        }
    }
    return NULL;
}
static const char *value(ui_text_id_t id)
{
    static char buf[48];
    const ui_setlist_custom_t *r = row(id);
    buf[0] = '\0';
    if (r == NULL) {
        return "no row";
    }
    r->value_text(buf, sizeof(buf));
    return buf;
}
static const char *state(gfx_color_t *ink)
{
    static char buf[48];
    gfx_color_t any;
    return bus_sensor_pane_state(buf, sizeof(buf), ink != NULL ? ink : &any);
}
static void live(void)
{
    f.state = (uint8_t)BUSTEL_LIVE;
    f.volt_ok = f.curr_ok = true;
    f.volts = 23.28f;
    f.amps = 36.0f;
    f.age_ms = 14u;
    f.iv_mean = 100u;
    f.iv_max = 112u;
    f.iv_n = 50u;
    f.grade = (uint8_t)BUSTEL_GRADE_MEASURE;
    bus_sensor_pane_set_view(&f);
}

TEST_CASE(off_shows_the_enable_row_alone)
{
    start(BUSTEL_OFF);
    CHECK_EQ(bus_sensor_pane_rows(NULL, 0), BUS_SENSOR_ROWS_MAX - 1);
    settings_set(SET_BTEL_EN, 0.0f);
    CHECK_EQ(bus_sensor_pane_rows(NULL, 0), 0);
    gfx_color_t ink = UI_OK;
    CHECK_STR_EQ(state(&ink), TR(OFF));
    CHECK_EQ(ink, UI_TEXT_DIM);
    CHECK_EQ(sensors_pane_entry_of(SET_BTEL_EN), SENS_ENTRY_BUSTEL);
}

TEST_CASE(every_state_has_words_that_fit_in_both_languages)
{
    for (int lang = 0; lang < 2; ++lang) {
        start(BUSTEL_OFF);
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (int st = 0; st < BUSTEL_STATE_COUNT; ++st) {
            for (int ref = 0; ref <= LINK_BT_REF_ID; ++ref) {
                f.state = (uint8_t)st;
                f.ref = (uint8_t)ref;
                f.found = 0x0FFFFFFFu;
                bus_sensor_pane_set_view(&f);
                const char *w = state(NULL);
                CHECK(w[0] != '\0');
                CHECK(ui_text_cells(w) <= 25);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(what_needs_the_user_is_amber_and_what_waits_is_not)
{
    gfx_color_t ink;
    start(BUSTEL_NO_PORT);
    CHECK_STR_EQ(state(&ink), TR(BTEL_ST_NO_PORT));
    CHECK_EQ(ink, UI_WARN);
    start(BUSTEL_SEARCHING);
    (void)state(&ink);
    CHECK_EQ(ink, UI_TEXT_DIM);
    start(BUSTEL_REFUSED);
    f.ref = LINK_BT_REF_HELD;
    bus_sensor_pane_set_view(&f);
    CHECK_STR_EQ(state(&ink), TR(BTEL_ST_IN_USE));
    f.ref = LINK_BT_REF_NO_PIN;
    bus_sensor_pane_set_view(&f);
    CHECK_STR_EQ(state(&ink), TR(BTEL_ST_NO_PIN));
    live();
    CHECK_STR_EQ(state(&ink), "23.28V 36.00A");
    CHECK_EQ(ink, UI_OK);
}

TEST_CASE(unknown_is_dashes_and_never_zero)
{
    start(BUSTEL_NO_ANSWER);
    CHECK_STR_EQ(value(TX_BTEL_ROW_READ), "--V --A");
    CHECK_STR_EQ(value(TX_BTEL_ROW_POWER), "--W");
    CHECK_STR_EQ(value(TX_BTEL_ROW_AGE), "--ms");
    CHECK_STR_EQ(value(TX_BTEL_ROW_IV), "--ms");
    CHECK_STR_EQ(value(TX_BTEL_ROW_GRADE), "--");
    live();
    CHECK_STR_EQ(value(TX_BTEL_ROW_READ), "23.28V 36.00A");
    CHECK_STR_EQ(value(TX_BTEL_ROW_POWER), "838.1W");
    CHECK_STR_EQ(value(TX_BTEL_ROW_AGE), "14ms");
    CHECK_STR_EQ(value(TX_BTEL_ROW_IV), "100ms, MAX 112ms");
    CHECK_STR_EQ(value(TX_BTEL_ROW_GRADE), TR(BTEL_V_SLOW));
    f.curr_ok = false;
    f.grade = (uint8_t)BUSTEL_GRADE_SOURCE;
    bus_sensor_pane_set_view(&f);
    CHECK_STR_EQ(value(TX_BTEL_ROW_READ), "23.28V --A");
    CHECK_STR_EQ(value(TX_BTEL_ROW_POWER), "--W");
    CHECK_STR_EQ(value(TX_BTEL_ROW_GRADE), TR(BTEL_V_FAST));
    f.grade = (uint8_t)BUSTEL_GRADE_NONE;
    bus_sensor_pane_set_view(&f);
    CHECK_STR_EQ(value(TX_BTEL_ROW_GRADE), TR(BTEL_V_COUNTING));
    bus_sensor_pane_set_view(NULL);
    CHECK_STR_EQ(value(TX_BTEL_ROW_READ), "--V --A");
    CHECK_STR_EQ(bus_sensor_pane_reading(NULL, 0u), "");
    CHECK_STR_EQ(bus_sensor_pane_state(NULL, 0u, NULL), "");
    CHECK_STR_EQ(value(TX_BTEL_ROW_BUS), "S.PORT");
}

TEST_CASE(a_port_is_chosen_and_drops_the_sensor_of_the_last)
{
    start(BUSTEL_NO_PORT);
    const ui_setlist_custom_t *p = row(TX_BTEL_ROW_PORT);
    CHECK_STR_EQ(value(TX_BTEL_ROW_PORT), TR(BTEL_V_NONE));
    CHECK_EQ(p->choices(), 4);
    CHECK_EQ(p->chosen(), -1);
    CHECK(row(TX_BTEL_ROW_SEARCH)->locked() != NULL);
    settings_set(SET_BTEL_ID, 20.0f);
    p->pick(2);
    CHECK_EQ(p->chosen(), 2);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 0);
    CHECK(row(TX_BTEL_ROW_SEARCH)->locked() == NULL);
    CHECK_STR_EQ(value(TX_BTEL_ROW_PORT), p->choice(2));
    settings_set(SET_BTEL_ID, 20.0f);
    p->pick(2);                        /* the same again keeps it */
    p->pick(4);
    p->pick(-1);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 20);
    CHECK_STR_EQ(p->choice(4), "");
}

TEST_CASE(the_only_sensor_found_is_taken)
{
    start(BUSTEL_CHOOSE);
    f.searches = 1u;
    f.found = 1u << 19;
    bus_sensor_pane_set_view(&f);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 20);
    CHECK_STR_EQ(value(TX_BTEL_ROW_ID), "ID 20");
    /* The same search is used once: a choice made after it stands. */
    settings_set(SET_BTEL_ID, 3.0f);
    bus_sensor_pane_set_view(&f);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 3);
}

TEST_CASE(of_several_sensors_one_is_chosen)
{
    start(BUSTEL_CHOOSE);
    f.searches = 1u;
    f.found = (1u << 0) | (1u << 27);
    bus_sensor_pane_set_view(&f);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 0);
    CHECK_STR_EQ(state(NULL), "2 FOUND: CHOOSE ONE");
    const ui_setlist_custom_t *r = row(TX_BTEL_ROW_ID);
    CHECK_EQ(r->choices(), 2);
    CHECK_EQ(r->chosen(), -1);
    CHECK_STR_EQ(r->choice(0), "ID 1");
    CHECK_STR_EQ(r->choice(1), "ID 28");
    CHECK_STR_EQ(r->choice(2), "");
    r->pick(2);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 0);
    r->pick(1);
    CHECK_EQ(settings_get_int(SET_BTEL_ID), 28);
    CHECK_EQ(r->chosen(), 1);
    f.found = 0x0FFFFFFFu;             /* more than the list holds */
    bus_sensor_pane_set_view(&f);
    CHECK_EQ(r->choices(), UI_SL_CHOICES_MAX);
}

TEST_CASE(search_asks_once_a_tap)
{
    start(BUSTEL_LIVE);
    CHECK(!bus_sensor_pane_take_search());
    row(TX_BTEL_ROW_SEARCH)->tap();
    CHECK(bus_sensor_pane_take_search());
    CHECK(!bus_sensor_pane_take_search());
    CHECK_STR_EQ(value(TX_BTEL_ROW_SEARCH), TR(BTEL_V_SEARCH));
    f.state = (uint8_t)BUSTEL_SEARCHING;
    bus_sensor_pane_set_view(&f);
    CHECK_STR_EQ(value(TX_BTEL_ROW_SEARCH), TR(BTEL_ST_SEARCHING));
}

TEST_CASE(the_ports_5v_is_a_hold_on_and_a_press_off)
{
    start(BUSTEL_NO_ANSWER);
    CHECK(row(TX_BTEL_ROW_5V) == NULL);        /* no switch on this board */
    prog5v_box_publish(P5_READ_OFF, 21u, PROG5V_HELD_NONE);
    const ui_setlist_custom_t *r = row(TX_BTEL_ROW_5V);
    CHECK(r != NULL && r->held != NULL && r->tap == NULL && r->action);
    CHECK(r->locked() == NULL);
    CHECK_STR_EQ(value(TX_BTEL_ROW_5V), TR(P5_ON));
    prog5v_cmd_t cmd;
    (void)prog5v_box_poll_cmd(&cmd);
    r->held();
    CHECK(prog5v_box_poll_cmd(&cmd) && cmd.on);
    prog5v_box_publish(P5_READ_ON, 21u, PROG5V_HELD_NONE);
    prog5v_box_reading(true, 5020u, 120, 1u);
    r = row(TX_BTEL_ROW_5V);
    CHECK(r->stop && r->held == NULL);
    CHECK(strstr(value(TX_BTEL_ROW_5V), "5.02V 0.120A") != NULL);
    prog5v_box_reading(false, 0u, 0, 0u);
    CHECK_STR_EQ(value(TX_BTEL_ROW_5V), TR(SUP_PROG5V_ON));
    r->tap();
    CHECK(prog5v_box_poll_cmd(&cmd) && cmd.off);
    /* A session of a programmer holds it: no hold taken. */
    prog5v_box_publish(P5_READ_OFF, 21u, 1u);
    CHECK(row(TX_BTEL_ROW_5V)->locked() != NULL);
}

TEST_CASE(the_5v_it_switched_on_goes_off_with_the_sensor)
{
    start(BUSTEL_LIVE);
    prog5v_cmd_t cmd;
    prog5v_box_publish(P5_READ_OFF, 21u, PROG5V_HELD_NONE);
    (void)prog5v_box_poll_cmd(&cmd);
    row(TX_BTEL_ROW_5V)->held();
    (void)prog5v_box_poll_cmd(&cmd);
    prog5v_box_publish(P5_READ_ON, 21u, PROG5V_HELD_NONE);
    (void)prog5v_box_poll_cmd(&cmd);
    /* SETUP and SUPPLY left: the sensor still needs it. */
    prog5v_box_left(PROG5V_BY_SUPPLY);
    CHECK(!prog5v_box_poll_cmd(&cmd) || !cmd.off);
    settings_set(SET_BTEL_EN, 0.0f);
    bus_sensor_pane_set_view(&f);
    CHECK(prog5v_box_poll_cmd(&cmd) && cmd.off);
}

/* The left list has one entry more than shows: a drag scrolls it, a drag
 * selects nothing, and the entry opened from elsewhere shows whole. */
TEST_CASE(the_left_list_scrolls_to_its_last_entry)
{
    start(BUSTEL_OFF);
    ui_router_goto(SCREEN_SETUP);
    settings_screen_open_on(SET_CAT_SENSORS, SENS_ENTRY_BUS);
    ui_router_tick(1.0f / 60.0f);
    const gfx_rect_t first = settings_screen_entry_rect(0);
    const gfx_rect_t last = settings_screen_entry_rect(SENS_ENTRY_BUSTEL);
    const int x = first.x + 40;
    const int y = settings_screen_entry_rect(5).y + 24;
    CHECK_EQ(last.y - first.y, 9 * 48);
    drag_body(x, y, x, y - 100);
    CHECK_EQ(settings_screen_entry_rect(0).y, first.y - 48);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_BUS);
    tap_body(x, settings_screen_entry_rect(SENS_ENTRY_BUSTEL).y + 24);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_BUSTEL);
    drag_body(x, y, x, y + 300);
    CHECK_EQ(settings_screen_entry_rect(0).y, first.y);
    /* Under the list's lower edge the hidden entry takes no tap. */
    settings_screen_open_on(SET_CAT_SENSORS, SENS_ENTRY_BUS);
    tap_body(x, last.y + 2);
    CHECK_EQ(sensors_pane_selected(), SENS_ENTRY_BUS);
    settings_screen_open_on(SET_CAT_SENSORS, SENS_ENTRY_BUSTEL);
    CHECK_EQ(settings_screen_entry_rect(SENS_ENTRY_BUSTEL).y, last.y - 48);
}

int main(void)
{
    RUN(off_shows_the_enable_row_alone);
    RUN(every_state_has_words_that_fit_in_both_languages);
    RUN(what_needs_the_user_is_amber_and_what_waits_is_not);
    RUN(unknown_is_dashes_and_never_zero);
    RUN(a_port_is_chosen_and_drops_the_sensor_of_the_last);
    RUN(the_only_sensor_found_is_taken);
    RUN(of_several_sensors_one_is_chosen);
    RUN(search_asks_once_a_tap);
    RUN(the_ports_5v_is_a_hold_on_and_a_press_off);
    RUN(the_5v_it_switched_on_goes_off_with_the_sensor);
    RUN(the_left_list_scrolls_to_its_last_entry);
    return test_summary("bus_sensor_pane");
}
