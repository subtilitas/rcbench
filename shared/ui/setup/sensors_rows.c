/**
 * @file
 * @brief SETUP > SENSORS' list.  See sensors_rows.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sensors_rows.h"
#include "sensors_watch.h"
#include "sensors_rows_test.h"

#include <math.h>
#include <stdio.h>

#include "link_pages_prog.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "outputs_screen.h"
#include "sense_limit_link.h"
#include "settings_screen.h"
#include "settings_sensors.h"
#include "ui_text.h"
#include "ui_theme.h"

/**
 * @brief The parts' states as the control task and the panel last said, one
 *        instance per image.  Outside any screen's state: what the IOmcu
 *        reads does not change when SETUP is reset.
 */
typedef struct {
    uint16_t    status;   /**< the parts' states word */
    sens_part_t i228;     /**< the INA228's state */
    /** @brief The limits' marks: bits 0 to 11 the channels, 12 to 15
     *         sense_limit_st_t */
    uint16_t    limits;
    imu_link_t  imu;      /**< the IMU's state */
    uint16_t    imu_dhz;  /**< its rate, 0.1Hz */
    bool        imu_cal;  /**< the IMU's calibration runs */
} rows_state_t;

/** @brief The parts' states, one instance. */
static rows_state_t sr = { .imu = IMU_LINK_OFF };

void sensors_rows_set_status(uint16_t word)
{
    if (word != sr.status) {
        sr.status = word;
        settings_screen_invalidate();
    }
}

void sensors_rows_set_i228(sens_part_t st)
{
    if (st != sr.i228) {
        sr.i228 = st;
        settings_screen_invalidate();
    }
}

sens_part_t sensors_rows_i228(void)
{
    return sr.i228;
}

void sensors_rows_set_limits(uint16_t word)
{
    if (word != sr.limits) {
        sr.limits = word;
        settings_screen_invalidate();
    }
}

/**
 * @brief Whether a row is a LIMIT row.
 * @param id the row's setting
 * @param c  its channel, 0 to 11, for a SENSORS channel row
 * @return true for a LIMIT row
 */
static bool limit_row(setting_id_t id, int *c)
{
    if (id < SET_INA_CH_0 || id > SET_INA_CH_LAST) {
        return false;
    }
    const int k = (int)id - (int)SET_INA_CH_0;
    *c = k / SET_INA_CH_ROWS;
    return k % SET_INA_CH_ROWS == SET_INA_CH_ROWS - 1;
}

sens_part_t sensors_rows_status(int a)
{
    if (a < 0 || a >= SET_INA_PARTS) {
        return SENS_PART_UNKNOWN;
    }
    return SENS_PART_OF(sr.status, (unsigned)a);
}

/**
 * @brief Whether part @p a is fitted, by its setting.
 * @param a the INA3221 part, 0 to SET_INA_PARTS - 1; one out of range gives
 *          false
 * @return true when part @p a is fitted, by its setting
 */
static bool fitted(int a)
{
    return a >= 0 && a < SET_INA_PARTS && settings_get_bool(SET_INA_FIT(a));
}

const char *sensors_rows_title(int a, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    snprintf(buf, n, TR(SET_HD_INA_PART),
             (unsigned)(LINK_SN_I3221_ADDR_MIN + (unsigned)a));
    return buf;
}

const char *sensors_rows_word(sens_part_t st)
{
    static const ui_text_id_t k_words[SENS_PART_COUNT] = {
        [SENS_PART_UNKNOWN]   = TX_SENS_ST_UNKNOWN,
        [SENS_PART_PENDING]   = TX_SENS_ST_PENDING,
        [SENS_PART_SEARCHING] = TX_SENS_ST_SEARCHING,
        [SENS_PART_ONLINE]    = TX_SENS_ST_ONLINE,
        [SENS_PART_SILENT]    = TX_SENS_ST_SILENT,
        [SENS_PART_WRONG]     = TX_SENS_ST_WRONG,
        [SENS_PART_REFUSED]   = TX_SENS_ST_REFUSED,
        [SENS_PART_DARK]      = TX_SENS_ST_DARK,
        [SENS_PART_SAME_ADDR] = TX_SENS_ST_SAME_ADDR,
        [SENS_PART_OLD]       = TX_SENS_ST_OLD,
        [SENS_PART_NO_BUS]    = TX_SENS_ST_NO_BUS,
    };
    return ui_tr(((unsigned)st < (unsigned)SENS_PART_COUNT)
                     ? k_words[st] : TX_SENS_ST_UNKNOWN);
}

const char *sensors_rows_state(int a)
{
    return sensors_rows_word(sensors_rows_status(a));
}

gfx_color_t sensors_rows_state_color(int a)
{
    return sensors_rows_word_color(sensors_rows_status(a));
}

gfx_color_t sensors_rows_word_color(sens_part_t st)
{
    switch (st) {
    case SENS_PART_ONLINE:
        return UI_OK;
    case SENS_PART_UNKNOWN:
    case SENS_PART_PENDING:
    case SENS_PART_SEARCHING:
        return UI_TEXT_DIM;
    default:
        return UI_WARN;
    }
}

bool sensors_rows_unheld(setting_id_t id)
{
    if (!settings_sensors_row(id) || id <= SET_INA_FIT_LAST) {
        return false;
    }
    switch (sensors_rows_status(settings_sensors_part(id))) {
    case SENS_PART_REFUSED:
    case SENS_PART_DARK:
    case SENS_PART_SAME_ADDR:
    case SENS_PART_OLD:
    case SENS_PART_NO_BUS:
        return true;
    default:
        break;
    }
    int c = 0;
    return limit_row(id, &c) && (sr.limits & (1u << c)) != 0u;
}

const char *sensors_rows_why(setting_id_t id)
{
    switch (sensors_rows_status(settings_sensors_part(id))) {
    case SENS_PART_OLD:       return TR(SET_SENS_OLD);
    case SENS_PART_DARK:      return TR(SET_SENS_DARK);
    case SENS_PART_SAME_ADDR: return TR(SET_SENS_SAME_ADDR);
    case SENS_PART_NO_BUS:    return TR(SET_SENS_NO_BUS);
    default:                  break;
    }
    int c = 0;
    if (limit_row(id, &c) && (sr.limits >> 12) == SENSE_LIMIT_ST_OLD) {
        return TR(SET_SENS_LIM_OLD);
    }
    return TR(SET_UNHELD);
}

/**
 * @brief Whether a row is one of the INA228's shunt and maximum rows.
 * @param id the row's setting
 * @return true for INA228 shunt and INA228 max current
 */
static bool i228_pair_row(setting_id_t id)
{
    return id == SET_INA228_UOHM || id == SET_INA228_MAX_A;
}

const char *sensors_rows_i228_alert(char *buf, size_t n, unsigned uohm,
                                    unsigned da)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    if (uohm * da <= LINK_SN_I228_DA_UOHM_MAX) {
        snprintf(buf, n, "%s", TR(ALERT_SENSE_I228_SETUP));
    } else {
        const unsigned top = link_sn_i228_max_da(uohm);
        snprintf(buf, n, TR(ALERT_SENSE_I228_RANGE), uohm, top / 10u, top % 10u);
    }
    return buf;
}

const char *sensors_rows_i228_line(setting_id_t id)
{
    /* One line a frame: the row being drawn. */
    static char s_line[48];
    if (!i228_pair_row(id)) {
        return "";
    }
    const unsigned uohm = (unsigned)settings_get_int(SET_INA228_UOHM);
    const unsigned da = (unsigned)lrintf(settings_get(SET_INA228_MAX_A) * 10.0f);
    if (id == SET_INA228_MAX_A) {
        const unsigned top = link_sn_i228_max_da(uohm);
        snprintf(s_line, sizeof(s_line), TR(SET_I228_MAX_LINE), top / 10u,
                 top % 10u, uohm);
    } else {
        snprintf(s_line, sizeof(s_line), TR(SET_I228_SHUNT_LINE),
                 link_sn_i228_max_uohm(da), da / 10u, da % 10u);
    }
    return s_line;
}

bool sensors_rows_i228_over(void)
{
    const unsigned uohm = (unsigned)settings_get_int(SET_INA228_UOHM);
    const unsigned da = (unsigned)lrintf(settings_get(SET_INA228_MAX_A) * 10.0f);
    return uohm * da > LINK_SN_I228_DA_UOHM_MAX;
}

const char *sensors_rows_alert(char *buf, size_t n, sense_limit_link_ev_t ev,
                               unsigned ch, uint16_t ma, int watch)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    switch (ev) {
    case SENSE_LIMIT_LINK_EV_OVER: {
        if (ch >= (unsigned)SET_INA_CHANNELS) {
            break;
        }
        char target[24] = "";
        if (watch > SENS_W_NONE && watch < SENS_W_COUNT) {
            char at[16];
            const bool place = sensors_watch_place(watch, at, sizeof(at));
            snprintf(target, sizeof(target), " (%s)",
                     place ? at : ui_setting_option(SET_INA_W(ch), watch));
        }
        const unsigned ca = ((unsigned)ma + 5u) / 10u;
        snprintf(buf, n, TR(ALERT_SENSE_OVER),
                 (unsigned)(LINK_SN_I3221_ADDR_MIN + ch / 3u), ch % 3u + 1u,
                 target, ca / 100u, ca % 100u);
        break;
    }
    case SENSE_LIMIT_LINK_EV_LOST:
        snprintf(buf, n, "%s", TR(ALERT_SENSE_OVER_LOST));
        break;
    case SENSE_LIMIT_LINK_EV_REFUSED:
        snprintf(buf, n, "%s", TR(ALERT_SENSE_LIMITS));
        break;
    default:
        break;
    }
    return buf;
}

/**
 * @brief @p ma as amperes to 0.001A, with its sign: "0.153A", "-0.005A".
 * @param buf where it goes.
 * @param n   the size of @p buf, bytes.
 * @param ma  the current, mA.
 * @return @p buf.
 */
static const char *amps(char *buf, size_t n, long ma)
{
    const unsigned long m = (ma < 0) ? (unsigned long)(-ma)
                                     : (unsigned long)ma;
    snprintf(buf, n, "%s%lu.%03luA", (ma < 0) ? "-" : "", m / 1000ul,
             m % 1000ul);
    return buf;
}

const char *sensors_rows_trip_line(char *buf, size_t n, unsigned ch,
                                   int watch, bool have, int16_t peak_ma,
                                   uint16_t limit_ma)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    if (ch >= (unsigned)SET_INA_CHANNELS) {
        return buf;
    }
    /* The settings' own option names: the console is English.  A place,
     * J1-4, is the same in every language. */
    const setting_def_t *d = settings_def(SET_INA_W(ch));
    char target[24] = "";
    if (watch > SENS_W_NONE && watch < SENS_W_COUNT && d != NULL
        && d->options != NULL && watch < d->option_count) {
        char at[16];
        const bool place = sensors_watch_place(watch, at, sizeof(at));
        snprintf(target, sizeof(target), " (%s)",
                 place ? at : d->options[watch]);
    }
    char peak[40] = "no window read";
    if (have) {
        char a[16];
        snprintf(peak, sizeof(peak), "highest window read %s",
                 amps(a, sizeof(a), peak_ma));
    }
    char limit[16];
    snprintf(buf, n, "INA3221 0x%02X CH%u%s over its limit of %s: %s",
             (unsigned)(LINK_SN_I3221_ADDR_MIN + ch / 3u), ch % 3u + 1u,
             target, amps(limit, sizeof(limit), limit_ma), peak);
    return buf;
}

/**
 * @brief The short name of a board's rail a channel watches, in the
 *        language showing.
 * @param code a SENSE_MAP WATCH value.
 * @return "RAIL A", "RAIL B" or "PROG 5V" for LINK_SM_WATCH_RAIL_A to
 *         LINK_SM_WATCH_PROG_5V; NULL for any other value.
 */
static const char *rail_name(uint16_t code)
{
    switch (code) {
    case LINK_SM_WATCH_RAIL_A:  return TR(SENS_RAIL_A);
    case LINK_SM_WATCH_RAIL_B:  return TR(SENS_RAIL_B);
    case LINK_SM_WATCH_PROG_5V: return TR(SENS_PROG_5V);
    default:                    return NULL;
    }
}

const char *sensors_rows_channel(int c, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const char *rail = (c >= 0 && c < SET_INA_CHANNELS)
        ? rail_name(settings_sensors_watch_code(settings_get_int(SET_INA_W(c))))
        : NULL;
    if (rail != NULL) {
        /* A board's rail, by its name: the board fixes the channel. */
        snprintf(buf, n, "%s", rail);
    } else if (c >= 0 && c < SET_INA_CHANNELS) {
        snprintf(buf, n, "0x%02X CH%u",
                 (unsigned)(LINK_SN_I3221_ADDR_MIN + (unsigned)c / 3u),
                 (unsigned)c % 3u + 1u);
    }
    return buf;
}

const char *sensors_rows_meter(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    char ch[16];
    (void)sensors_rows_channel((int)settings_sensors_fast(), ch, sizeof(ch));
    snprintf(buf, n, (ch[0] != '\0') ? "INA3221 %s" : "INA3221", ch);
    return buf;
}

const char *sensors_rows_short(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    char ch[16];
    (void)sensors_rows_channel((int)settings_sensors_fast(), ch, sizeof(ch));
    snprintf(buf, n, (ch[0] != '\0') ? "INA %s" : "INA3221", ch);
    return buf;
}

int sensors_rows_watcher(uint16_t code)
{
    for (int c = 0; c < SET_INA_CHANNELS; ++c) {
        if (fitted(c / 3) && settings_sensors_dmohm(c) != 0u
            && settings_sensors_watch_code(settings_get_int(SET_INA_W(c)))
                   == code) {
            return c;
        }
    }
    return -1;
}

const char *sensors_rows_port_watch(unsigned port, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    if (port >= LINK_PG_PORTS_MAX) {
        return buf;
    }
    int c = sensors_rows_watcher((uint16_t)LINK_SM_WATCH_PORT(port));
    if (c < 0) {
        /* The ports' own 5V, on a board that solders its INA3221 there,
         * feeds every port. */
        c = sensors_rows_watcher((uint16_t)LINK_SM_WATCH_PROG_5V);
    }
    if (c >= 0) {
        char name[16];
        snprintf(buf, n, "INA3221 %s",
                 sensors_rows_channel(c, name, sizeof(name)));
    }
    return buf;
}

void sensors_rows_publish_watch(void)
{
    for (unsigned port = 0u; port < LINK_PG_PORTS_MAX; ++port) {
        char label[24];
        outputs_screen_set_port_watch(
            (uint8_t)port, sensors_rows_port_watch(port, label, sizeof(label)));
    }
}

/* ------------------------------------------------- the Bluetooth IMU */

void sensors_rows_set_imu(imu_link_t link, uint16_t rate_dhz)
{
    /* The rate is shown in whole Hz: a change under 1Hz repaints nothing. */
    if (link != sr.imu || (rate_dhz + 5u) / 10u != (sr.imu_dhz + 5u) / 10u) {
        settings_screen_invalidate();
    }
    sr.imu = link;
    sr.imu_dhz = rate_dhz;
}

void sensors_rows_set_imu_cal(bool running)
{
    sr.imu_cal = running;
}

imu_link_t sensors_rows_imu(void)
{
    return sr.imu;
}

const char *sensors_rows_imu_word(imu_link_t link, uint16_t rate_dhz,
                                  char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    switch (link) {
    case IMU_LINK_STARTING:  snprintf(buf, n, "%s", TR(IMU_ST_STARTING));  break;
    case IMU_LINK_NO_BT:     snprintf(buf, n, "%s", TR(IMU_ST_NO_BT));     break;
    case IMU_LINK_C6_FAILED:
        snprintf(buf, n, "%s", settings_screen_c6_failed());
        break;
    case IMU_LINK_READY:     snprintf(buf, n, "%s", TR(IMU_ST_READY));     break;
    case IMU_LINK_SCANNING:  snprintf(buf, n, "%s", TR(IMU_ST_SCANNING));  break;
    case IMU_LINK_CONNECTING:
        snprintf(buf, n, "%s", TR(IMU_ST_CONNECTING));
        break;
    case IMU_LINK_BOUND:     snprintf(buf, n, "%s", TR(IMU_ST_BOUND));     break;
    case IMU_LINK_CONNECTED:
        snprintf(buf, n, TR(IMU_ST_CONNECTED), (unsigned)((rate_dhz + 5u) / 10u));
        break;
    case IMU_LINK_NO_FRAMES: snprintf(buf, n, "%s", TR(IMU_ST_NO_FRAMES)); break;
    case IMU_LINK_OFF:
    default:                 snprintf(buf, n, "%s", TR(OFF));              break;
    }
    return buf;
}

const char *sensors_rows_imu_state(char *buf, size_t n, gfx_color_t *ink)
{
    if (ink != NULL) {
        *ink = sensors_rows_imu_color(sr.imu);
    }
    return sensors_rows_imu_word(sr.imu, sr.imu_dhz, buf, n);
}

gfx_color_t sensors_rows_imu_color(imu_link_t link)
{
    switch (link) {
    case IMU_LINK_CONNECTED:
        return UI_OK;
    case IMU_LINK_NO_BT:
    case IMU_LINK_C6_FAILED:
    case IMU_LINK_NO_FRAMES:
        return UI_WARN;
    default:
        return UI_TEXT_DIM;
    }
}

const char *sensors_rows_imu_notice(setting_id_t id)
{
    if (!settings_get_bool(SET_IMU_EN)) {
        return NULL;
    }
    const bool now = sr.imu == IMU_LINK_CONNECTED;
    if (id == SET_IMU_RATE) {
        return !now ? TR(IMU_RATE_LATER)
               : sr.imu_cal ? TR(IMU_RATE_AFTER_CAL) : TR(IMU_RATE_SAVED);
    }
    if (id == SET_IMU_ALGO) {
        return !now ? TR(IMU_ALGO_LATER)
               : sr.imu_cal ? TR(IMU_ALGO_AFTER_CAL) : TR(IMU_ALGO_SAVED);
    }
    return NULL;
}
