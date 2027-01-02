/**
 * @file
 * @brief SETUP > SENSORS > BUS SENSOR's rows.  See bus_sensor_pane.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "bus_sensor_pane.h"
#include "bus_sensor_pane_test.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_bustel.h"
#include "port_name.h"
#include "port_order.h"
#include "prog5v_box.h"
#include "settings.h"
#include "settings_screen.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

_Static_assert(BUSTEL_LINK_PORTS <= UI_SL_CHOICES_MAX,
               "every port has its choice");

/** @brief What the pane keeps between frames. */
typedef struct {
    bustel_feed_t f;         /**< the feed last handed in                    */
    bool          search;    /**< Search was tapped and not taken            */
    uint16_t      searches;  /**< ends of searches seen                      */
    bool          was_on;    /**< the sensor was ON in the last frame        */
} bus_sensor_pane_t;

/** @brief The pane's state, the frame task's. */
static bus_sensor_pane_t s;

void bus_sensor_pane_reset(void)
{
    memset(&s, 0, sizeof(s));
    s.f.id = (uint8_t)LINK_BT_NO_ID;
}

/**
 * @brief The number of the sensor at place @p i of those found.
 * @param i The place, 0 for the lowest.
 * @return 1 to 28; 0 past the last.
 */
static int found_at(int i)
{
    for (unsigned id = 0u; id < LINK_BT_SPORT_IDS; ++id) {
        if ((s.f.found & (1u << id)) != 0u && i-- == 0) {
            return (int)id + 1;
        }
    }
    return 0;
}

/**
 * @brief How many sensors the last search found.
 * @return 0 to 28
 */
static int found_n(void)
{
    int n = 0;
    while (found_at(n) != 0) {
        ++n;
    }
    return n;
}

/**
 * @brief A setting chosen: the list drawn anew with it.
 * @param id The setting.  @param v Its value.
 */
static void set(setting_id_t id, int v)
{
    settings_set(id, (float)v);
    settings_screen_invalidate();
}

void bus_sensor_pane_set_view(const bustel_feed_t *f)
{
    const bool on = settings_get_bool(SET_BTEL_EN);

    if (f != NULL) {
        s.f = *f;
    } else {
        memset(&s.f, 0, sizeof(s.f));
        s.f.id = (uint8_t)LINK_BT_NO_ID;
    }
    if (s.was_on && !on) {
        prog5v_box_left(PROG5V_BY_SENSOR);  /* the 5V this pane switched on */
    }
    s.was_on = on;
    if (s.f.searches != s.searches) {
        s.searches = s.f.searches;
        /* The only one there is: nothing to choose. */
        if (on && found_n() == 1
            && settings_get_int(SET_BTEL_ID) != found_at(0)) {
            set(SET_BTEL_ID, found_at(0));
        }
        settings_screen_invalidate();
    }
    settings_screen_live();
}

const bustel_feed_t *bus_sensor_pane_view(void) { return &s.f; }

bool bus_sensor_pane_take_search(void)
{
    const bool asked = s.search;
    s.search = false;
    return asked;
}

const char *bus_sensor_pane_reading(char *buf, size_t n)
{
    char v[16] = "--V";
    char a[16] = "--A";

    if (buf == NULL || n == 0u) {
        return "";
    }
    if (s.f.volt_ok) {
        (void)snprintf(v, sizeof(v), "%.2fV", (double)s.f.volts);
    }
    if (s.f.curr_ok) {
        (void)snprintf(a, sizeof(a), "%.2fA", (double)s.f.amps);
    }
    (void)snprintf(buf, n, "%s %s", v, a);
    return buf;
}

/**
 * @brief The words for a command the IOmcu refused.
 * @param ref Its link_bt_ref_t.
 * @return The text.
 */
static const char *refused(uint8_t ref)
{
    switch (ref) {
    case LINK_BT_REF_HELD:
    case LINK_BT_REF_BUSY:   return TR(BTEL_ST_IN_USE);
    case LINK_BT_REF_UNSAFE: return TR(BTEL_ST_STOPPED);
    case LINK_BT_REF_TARGET:
    case LINK_BT_REF_NO_PIN: return TR(BTEL_ST_NO_PIN);
    default:                 return TR(SENS_ST_REFUSED);
    }
}

const char *bus_sensor_pane_state(char *buf, size_t n, gfx_color_t *ink)
{
    const char *word = "";

    if (buf == NULL || n == 0u || ink == NULL) {
        return "";
    }
    buf[0] = '\0';
    *ink = UI_TEXT_DIM;
    if (!settings_get_bool(SET_BTEL_EN)) {
        (void)snprintf(buf, n, "%s", TR(OFF));
        return buf;
    }
    switch ((bustel_state_t)s.f.state) {
    case BUSTEL_LIVE:
        *ink = UI_OK;
        return bus_sensor_pane_reading(buf, n);
    case BUSTEL_CHOOSE:
        *ink = UI_WARN;
        (void)snprintf(buf, n, TR(BTEL_ST_CHOOSE), (unsigned)found_n());
        return buf;
    case BUSTEL_SEARCHING:
        word = TR(BTEL_ST_SEARCHING);
        break;
    case BUSTEL_OFF:            /* the control task has not seen ON yet */
    case BUSTEL_ASKING:
        word = TR(BTEL_ST_ASKING);
        break;
    default:
        *ink = UI_WARN;
        word = s.f.state == (uint8_t)BUSTEL_NO_PORT    ? TR(BTEL_ST_NO_PORT)
               : s.f.state == (uint8_t)BUSTEL_NO_LINK  ? TR(BTEL_ST_NO_LINK)
               : s.f.state == (uint8_t)BUSTEL_TOO_OLD  ? TR(BTEL_ST_TOO_OLD)
               : s.f.state == (uint8_t)BUSTEL_NONE_FOUND ? TR(BTEL_ST_NONE)
               : s.f.state == (uint8_t)BUSTEL_NO_ANSWER
                   ? TR(BTEL_ST_NO_ANSWER)
               : s.f.state == (uint8_t)BUSTEL_STOPPED  ? TR(BTEL_ST_STOPPED)
               : s.f.state == (uint8_t)BUSTEL_NO_ROOM  ? TR(BTEL_ST_NO_ROOM)
                                                       : refused(s.f.ref);
        break;
    }
    (void)snprintf(buf, n, "%s", word);
    return buf;
}

/* ------------------------------------------------------------------ Port */

/** @brief The choices of Port.  @return 4. */
static int port_choices(void) { return (int)BUSTEL_LINK_PORTS; }

/**
 * @brief The port at place @p i of the list, in the board's order.
 * @param i The place.
 * @return 0 to 3
 */
static int port_at(int i)
{
    return (int)port_order_port((unsigned)i, BUSTEL_LINK_PORTS) - 1;
}

/** @brief Choice @p i's text.  @param i The choice.
 *  @return the text, "" past the last */
static const char *port_choice(int i)
{
    static char text[UI_SL_CHOICES_MAX][24];

    if (i < 0 || i >= port_choices()) {
        return "";
    }
    port_name_bench_port((unsigned)port_at(i) + 1u, PORT_NAME_NO_PIN,
                         PORT_NAME_SHORT, text[i], sizeof(text[i]));
    return text[i];
}

/** @brief The choice in force.  @return It, -1 while none is. */
static int port_chosen(void)
{
    for (int i = 0; i < port_choices(); ++i) {
        if (port_at(i) == settings_get_int(SET_BTEL_PORT)) {
            return i;
        }
    }
    return -1;
}

/** @brief Port's value.  @param out Receives it.  @param n Its size. */
static void port_value(char *out, size_t n)
{
    const int i = port_chosen();
    (void)snprintf(out, n, "%s", i >= 0 ? port_choice(i) : TR(BTEL_V_NONE));
}

/** @brief Choice @p i picked.  Another port has another sensor.
 *  @param i The choice. */
static void port_pick(int i)
{
    if (i < 0 || i >= port_choices() || i == port_chosen()) {
        return;
    }
    set(SET_BTEL_ID, 0);
    set(SET_BTEL_PORT, port_at(i));
}

/* ---------------------------------------------------------------- Port 5V */

/** @brief The 5V's reading.  @param out Receives it.  @param n Its size. */
static void p5_value(char *out, size_t n)
{
    uint16_t mv = 0u;
    int16_t ma = 0;

    if (prog5v_box_last(&mv, &ma, NULL)) {
        (void)snprintf(out, n, "%s %.2fV %.3fA", TR(SUP_PROG5V_ON),
                       (double)mv / 1000.0, (double)ma / 1000.0);
    } else {
        (void)snprintf(out, n, "%s", TR(SUP_PROG5V_ON));
    }
}

/** @brief The hold's label.  @param out Receives it.  @param n Its size. */
static void p5_on_value(char *out, size_t n)
{
    (void)snprintf(out, n, "%s", TR(P5_ON));
}

/** @brief Why the 5V takes no hold.  @return The reason, or NULL. */
static const char *p5_locked(void)
{
    return prog5v_box_live() ? prog5v_box_input_why()
                             : prog5v_box_locked_why();
}

/** @brief The 2s hold reached. */
static void p5_held(void) { prog5v_box_ask_on(PROG5V_BY_SENSOR); }

/** @brief The press on the row while the 5V is on. */
static void p5_off(void) { prog5v_box_ask_off(PROG5V_BY_SENSOR); }

/* ------------------------------------------------------- Search and Sensor */

/** @brief Search's value.  @param out Receives it.  @param n Its size. */
static void search_value(char *out, size_t n)
{
    (void)snprintf(out, n, "%s", s.f.state == (uint8_t)BUSTEL_SEARCHING
                                     ? TR(BTEL_ST_SEARCHING)
                                     : TR(BTEL_V_SEARCH));
}

/** @brief Why Search takes no tap.  @return The reason, or NULL. */
static const char *search_locked(void)
{
    return port_chosen() < 0 ? TR(BTEL_ST_NO_PORT) : NULL;
}

/** @brief Search tapped. */
static void search_tap(void) { s.search = true; }

/** @brief Sensor's choices: those found.  @return Their number. */
static int id_choices(void)
{
    const int n = found_n();
    return n < UI_SL_CHOICES_MAX ? n : UI_SL_CHOICES_MAX;
}

/** @brief Choice @p i's text.  @param i The choice.
 *  @return the text, "" past the last */
static const char *id_choice(int i)
{
    static char text[UI_SL_CHOICES_MAX][8];

    if (i < 0 || i >= id_choices()) {
        return "";
    }
    (void)snprintf(text[i], sizeof(text[i]), "ID %d", found_at(i));
    return text[i];
}

/** @brief The choice in force.  @return It, -1 for none of them. */
static int id_chosen(void)
{
    for (int i = 0; i < id_choices(); ++i) {
        if (found_at(i) == settings_get_int(SET_BTEL_ID)) {
            return i;
        }
    }
    return -1;
}

/** @brief Choice @p i picked.  @param i The choice. */
static void id_pick(int i)
{
    if (i >= 0 && i < id_choices()) {
        set(SET_BTEL_ID, found_at(i));
    }
}

/** @brief Sensor's value.  @param out Receives it.  @param n Its size. */
static void id_value(char *out, size_t n)
{
    const int id = settings_get_int(SET_BTEL_ID);
    if (id > 0) {
        (void)snprintf(out, n, "ID %d", id);
    } else {
        (void)snprintf(out, n, "%s", TR(BTEL_V_NONE));
    }
}

/* ------------------------------------------------------------- the values */

/** @brief Reading's value.  @param out Receives it.  @param n Its size. */
static void read_value(char *out, size_t n)
{
    (void)bus_sensor_pane_reading(out, n);
}

/** @brief Power's value.  @param out Receives it.  @param n Its size. */
static void power_value(char *out, size_t n)
{
    if (s.f.volt_ok && s.f.curr_ok) {
        (void)snprintf(out, n, "%.1fW", (double)(s.f.volts * s.f.amps));
    } else {
        (void)snprintf(out, n, "--W");
    }
}

/** @brief Age's value.  @param out Receives it.  @param n Its size. */
static void age_value(char *out, size_t n)
{
    if (s.f.volt_ok || s.f.curr_ok) {
        (void)snprintf(out, n, "%ums", (unsigned)s.f.age_ms);
    } else {
        (void)snprintf(out, n, "--ms");
    }
}

/** @brief The interval's value.  @param out Receives it.  @param n Size. */
static void iv_value(char *out, size_t n)
{
    if (s.f.iv_n > 0u) {
        (void)snprintf(out, n, TR(BTEL_V_IV), (unsigned)s.f.iv_mean,
                       (unsigned)s.f.iv_max);
    } else {
        (void)snprintf(out, n, "--ms");
    }
}

/** @brief Speed's value.  @param out Receives it.  @param n Its size. */
static void grade_value(char *out, size_t n)
{
    (void)snprintf(out, n, "%s",
                   s.f.grade == (uint8_t)BUSTEL_GRADE_SOURCE ? TR(BTEL_V_FAST)
                   : s.f.grade == (uint8_t)BUSTEL_GRADE_MEASURE
                       ? TR(BTEL_V_SLOW)
                   : s.f.iv_n > 0u ? TR(BTEL_V_COUNTING) : "--");
}

/** @brief Bus's value.  @param out Receives it.  @param n Its size. */
static void bus_value(char *out, size_t n)
{
    (void)snprintf(out, n, "S.PORT");
}

/** @brief Port: the programming ports. */
static const ui_setlist_custom_t k_port = {
    .label = TX_BTEL_ROW_PORT, .help = TX_BTEL_ROW_PORT_HELP,
    .value_text = port_value, .choices = port_choices, .choice = port_choice,
    .chosen = port_chosen, .pick = port_pick,
};
/** @brief Port 5V while it is off: the 2s hold. */
static const ui_setlist_custom_t k_p5_on = {
    .label = TX_BTEL_ROW_5V, .help = TX_BTEL_ROW_5V_HELP,
    .value_text = p5_on_value, .locked = p5_locked, .held = p5_held,
    .hold_hint = TX_HOLD_HINT_PROG5V, .action = true,
};
/** @brief Port 5V while it is on: off on the press. */
static const ui_setlist_custom_t k_p5_off = {
    .label = TX_BTEL_ROW_5V, .help = TX_BTEL_ROW_5V_ON_HELP,
    .value_text = p5_value, .tap = p5_off, .stop = true, .live = true,
};
/** @brief Search: every ID once. */
static const ui_setlist_custom_t k_search = {
    .label = TX_BTEL_ROW_SEARCH, .help = TX_BTEL_ROW_SEARCH_HELP,
    .value_text = search_value, .tap = search_tap, .locked = search_locked,
    .live = true,
};
/** @brief Sensor: those found. */
static const ui_setlist_custom_t k_id = {
    .label = TX_BTEL_ROW_ID, .help = TX_BTEL_ROW_ID_HELP,
    .value_text = id_value, .choices = id_choices, .choice = id_choice,
    .chosen = id_chosen, .pick = id_pick,
};
/** @brief Reading: volts and amps. */
static const ui_setlist_custom_t k_read = {
    .label = TX_BTEL_ROW_READ, .help = TX_BTEL_ROW_READ_HELP,
    .value_text = read_value, .live = true,
};
/** @brief Power: their product. */
static const ui_setlist_custom_t k_power = {
    .label = TX_BTEL_ROW_POWER, .help = TX_BTEL_ROW_POWER_HELP,
    .value_text = power_value, .live = true,
};
/** @brief Age: of the older value. */
static const ui_setlist_custom_t k_age = {
    .label = TX_BTEL_ROW_AGE, .help = TX_BTEL_ROW_AGE_HELP,
    .value_text = age_value, .live = true,
};
/** @brief New value every: mean and longest interval. */
static const ui_setlist_custom_t k_iv = {
    .label = TX_BTEL_ROW_IV, .help = TX_BTEL_ROW_IV_HELP,
    .value_text = iv_value, .live = true,
};
/** @brief Speed: the grade. */
static const ui_setlist_custom_t k_grade = {
    .label = TX_BTEL_ROW_GRADE, .help = TX_BTEL_ROW_GRADE_HELP,
    .value_text = grade_value, .live = true,
};
/** @brief Bus: S.Port. */
static const ui_setlist_custom_t k_bus = {
    .label = TX_BTEL_ROW_BUS, .help = TX_BTEL_ROW_BUS_HELP,
    .value_text = bus_value,
};

int bus_sensor_pane_rows(const ui_setlist_custom_t **out, int max)
{
    const ui_setlist_custom_t *const rows[] = {
        &k_port,
        !prog5v_box_shown() ? NULL : prog5v_box_stops() ? &k_p5_off : &k_p5_on,
        &k_search, &k_id, &k_read, &k_power, &k_iv, &k_grade, &k_age, &k_bus,
    };
    _Static_assert(sizeof(rows) / sizeof(rows[0]) == BUS_SENSOR_ROWS_MAX,
                   "BUS_SENSOR_ROWS_MAX counts the rows");
    int n = 0;

    if (!settings_get_bool(SET_BTEL_EN)) {
        return 0;
    }
    for (int i = 0; i < BUS_SENSOR_ROWS_MAX; ++i) {
        if (rows[i] == NULL) {
            continue;
        }
        if (out != NULL && n < max) {
            out[n] = rows[i];
        }
        ++n;
    }
    return n;
}
