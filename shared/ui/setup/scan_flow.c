/**
 * @file
 * @brief The scan flow.  See scan_flow.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "scan_flow.h"
#include "scan_flow_test.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "plane_screen.h"
#include "scanner_pane.h"
#include "servo_id.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_text.h"

/** @brief Where the mailbox is: empty, being written, full, being read. */
enum {
    MAIL_EMPTY = 0, /**< a post or a pull may take it */
    MAIL_WRITING,   /**< the poster fills the line; a second one is refused */
    MAIL_FULL,      /**< a line waits for the next frame */
    MAIL_READING,   /**< the frame task copies the line out */
};

/** @brief The mailbox of one line, and the frame task's state. */
typedef struct {
    atomic_int        state;                          /**< MAIL_*            */
    char              line[SERVO_SCAN_LINE_MAX + 1u]; /**< the line waiting  */
    bool              too_long;                       /**< it was cut        */
    scan_flow_look_fn look;                           /**< the card's look-up */
    servo_scan_t      last;                           /**< the last result   */
    char              pending[SERVO_ID_SIZE];         /**< id whose answer is
                                                           due; "" for none */
    char              pending_dut[SETTINGS_TEXT_MAX]; /**< DUT NAME at its
                                                           scan             */
} flow_t;

/** @brief The one instance. */
static flow_t s_flow = { .last = SERVO_SCAN_REPEAT };

/**
 * @brief Run one line with the arm read from @p st.
 * @param line     The line; NULL counts as "".
 * @param too_long The scanner cut it.
 * @param now_ms   The millisecond clock.
 * @param st       The bench status this frame acts on.
 * @param from     SERVO_ACTIVE_SCAN for a scanned line, SERVO_ACTIVE_TYPED
 *                 for an id typed on SERVO ID's keyboard.
 * @return As scan_flow_line().
 */
static bool line_with(const char *line, bool too_long, uint32_t now_ms,
                      const ui_bench_status_t *st, servo_active_from_t from);

void scan_flow_set_look(scan_flow_look_fn fn)
{
    s_flow.look = fn;
}

bool scan_flow_post(const char *line)
{
    int expect = MAIL_EMPTY;
    if (line == NULL
        || !atomic_compare_exchange_strong(&s_flow.state, &expect,
                                           MAIL_WRITING)) {
        return false;
    }
    s_flow.too_long = strlen(line) > SERVO_SCAN_LINE_MAX;
    (void)snprintf(s_flow.line, sizeof(s_flow.line), "%s", line);
    atomic_store(&s_flow.state, MAIL_FULL);
    return true;
}

bool scan_flow_pull(scan_flow_has_fn has, scan_flow_take_fn take)
{
    int expect = MAIL_EMPTY;
    if (has == NULL || take == NULL || !has()
        || !atomic_compare_exchange_strong(&s_flow.state, &expect,
                                           MAIL_WRITING)) {
        return false;
    }
    bool too_long = false;
    if (!take(s_flow.line, sizeof(s_flow.line), &too_long)) {
        atomic_store(&s_flow.state, MAIL_EMPTY);
        return false;
    }
    s_flow.line[sizeof(s_flow.line) - 1u] = '\0';
    s_flow.too_long = too_long;
    atomic_store(&s_flow.state, MAIL_FULL);
    return true;
}

void scan_flow_tick(uint32_t now_ms, const ui_bench_status_t *st)
{
    int expect = MAIL_FULL;
    if (!atomic_compare_exchange_strong(&s_flow.state, &expect,
                                        MAIL_READING)) {
        return;
    }
    char line[SERVO_SCAN_LINE_MAX + 1u];
    memcpy(line, s_flow.line, sizeof(line));
    const bool too_long = s_flow.too_long;
    atomic_store(&s_flow.state, MAIL_EMPTY);
    (void)line_with(line, too_long, now_ms,
                    (st != NULL) ? st : ui_router_status(),
                    SERVO_ACTIVE_SCAN);
}

/**
 * @brief Whether a run is active, the arm read from @p st: the SERVO
 *         screens' own check (start sequences included) or the bench
 *         ARMED on SERVO.
 * @param st the bench status of this frame; NULL counts as not armed
 * @return true while one is
 */
static bool run_active_with(const ui_bench_status_t *st)
{
    const bool servo_armed = st != NULL && st->armed
                             && (st->armed_roles & UI_ARMED_SERVO) != 0u;
    return servo_screen_run_active() || servo_armed;
}

bool scan_flow_run_active(void)
{
    return run_active_with(ui_router_status());
}

/**
 * @brief Whether the screen on top takes a scanned line.
 * @return false on the splash and on the two update screens
 */
static bool screen_takes(void)
{
    switch (ui_router_current()) {
    case SCREEN_SPLASH:
    case SCREEN_UPDATE:
    case SCREEN_COPROC_UPDATE:
        return false;
    default:
        return true;
    }
}

/**
 * @brief The notice for what the card knows of @p id; a known servo's name
 *        becomes DUT NAME.
 * @param card What the card knows.
 * @param id   The id.
 * @param name The newest run's name, "" for none.
 * @param out  The notice.
 * @param n    Its size.
 */
static void card_notice(scan_card_t card, const char *id, const char *name,
                        char *out, size_t n)
{
    switch (card) {
    case SCAN_CARD_NONE:
        (void)snprintf(out, n, TR(SCAN_NO_CARD), id);
        break;
    case SCAN_CARD_NEW:
        (void)snprintf(out, n, TR(SCAN_NEW), id);
        break;
    case SCAN_CARD_KNOWN:
        if (name[0] != '\0') {
            settings_set_text(SET_TEXT_DUT_NAME, name);
            (void)snprintf(out, n, TR(SCAN_SET_NAME), id, name);
            break;
        }
        (void)snprintf(out, n, TR(SCAN_SET), id);
        break;
    default:
        (void)snprintf(out, n, TR(SCAN_SET), id);
        break;
    }
}

/**
 * @brief The notice of a line that set the active servo, after the card's
 *        look-up.  A hook that answers SCAN_CARD_UNKNOWN leaves the id
 *        pending for scan_flow_answer().
 * @param id  The id.
 * @param out The notice.
 * @param n   Its size.
 */
static void set_notice(const char *id, char *out, size_t n)
{
    char name[SETTINGS_TEXT_MAX] = "";
    const scan_card_t card = (s_flow.look != NULL)
                                 ? s_flow.look(id, name, sizeof(name))
                                 : SCAN_CARD_UNKNOWN;
    name[sizeof(name) - 1u] = '\0';
    s_flow.pending[0] = '\0';
    if (s_flow.look != NULL && card == SCAN_CARD_UNKNOWN) {
        (void)snprintf(s_flow.pending, sizeof(s_flow.pending), "%s", id);
        (void)snprintf(s_flow.pending_dut, sizeof(s_flow.pending_dut), "%s",
                       settings_text(SET_TEXT_DUT_NAME));
    }
    card_notice(card, id, name, out, n);
}

bool scan_flow_answer(const char *id, scan_card_t card, const char *name)
{
    if (id == NULL || s_flow.pending[0] == '\0'
        || strcmp(id, s_flow.pending) != 0) {
        return false;
    }
    s_flow.pending[0] = '\0';
    const char *active = servo_active_id();
    if (card == SCAN_CARD_UNKNOWN || active == NULL || strcmp(active, id) != 0
        || run_active_with(ui_router_status())) {
        return false;
    }
    /* A DUT NAME typed since the scan stays: the answer names the id. */
    const bool typed = strcmp(settings_text(SET_TEXT_DUT_NAME),
                              s_flow.pending_dut) != 0;
    char cut[SETTINGS_TEXT_MAX];
    (void)snprintf(cut, sizeof(cut), "%s",
                   (name != NULL && !typed) ? name : "");
    char notice[UI_ALERT_MAX];
    card_notice(card, id, cut, notice, sizeof(notice));
    ui_router_set_notice(notice);
    return true;
}

scan_card_t scan_flow_card_of(servo_look_t look)
{
    switch (look) {
    case SERVO_LOOK_NO_FOLDER:
    case SERVO_LOOK_NO_RUNS:
        return SCAN_CARD_NEW;
    case SERVO_LOOK_RUNS:
        return SCAN_CARD_KNOWN;
    default:
        return SCAN_CARD_UNKNOWN;
    }
}

bool scan_flow_line(const char *line, bool too_long, uint32_t now_ms)
{
    return line_with(line, too_long, now_ms, ui_router_status(),
                     SERVO_ACTIVE_SCAN);
}

bool scan_flow_typed(const char *id)
{
    /* No clock: a typed id is never a repeat (servo_scan_decide_from()).
     * The run check is scan_flow_run_active()'s, as for a scan: the
     * router's status read through run_active_with(). */
    return line_with(id, false, 0u, ui_router_status(), SERVO_ACTIVE_TYPED);
}

static bool line_with(const char *line, bool too_long, uint32_t now_ms,
                      const ui_bench_status_t *st, servo_active_from_t from)
{
    /* A typed id comes from SERVO's own keyboard: its screen is on top. */
    if (from != SERVO_ACTIVE_TYPED && !screen_takes()) {
        return false;
    }
    if (line == NULL) {
        line = "";
    }
    /* TEST on SETUP > SENSORS > SCANNER: a scanned line shows there alone. */
    if (from == SERVO_ACTIVE_SCAN && scanner_pane_testing(now_ms)) {
        scanner_pane_test_line(line, too_long, run_active_with(st), now_ms);
        return true;
    }
    /* SCAN on PLANE: the label's id goes to the position it shows. */
    if (from == SERVO_ACTIVE_SCAN
        && plane_screen_scan(line, too_long, now_ms)) {
        return true;
    }
    const servo_scan_t r = servo_scan_decide_from(line, too_long,
                                                  run_active_with(st), now_ms,
                                                  from);
    s_flow.last = r;
    scanner_pane_line(line, r, now_ms);
    char notice[UI_ALERT_MAX];
    const char *id = servo_active_id();
    switch (r) {
    case SERVO_SCAN_SET:
        set_notice(id, notice, sizeof(notice));
        break;
    case SERVO_SCAN_SAME:
        (void)snprintf(notice, sizeof(notice), TR(SCAN_SAME), id);
        break;
    case SERVO_SCAN_REFUSED_RUN:
        if (id != NULL) {
            (void)snprintf(notice, sizeof(notice), TR(SCAN_RUN), id);
        } else {
            (void)snprintf(notice, sizeof(notice), "%s", TR(SCAN_RUN_NONE));
        }
        break;
    case SERVO_SCAN_MALFORMED:
        (void)snprintf(notice, sizeof(notice), TR(SCAN_MALFORMED), line);
        break;
    case SERVO_SCAN_TOO_LONG:
        (void)snprintf(notice, sizeof(notice), "%s", TR(SCAN_TOO_LONG));
        break;
    default:   /* a repeat, or the run's own servo: nobody needs telling */
        return true;
    }
    ui_router_set_notice(notice);
    return true;
}

servo_scan_t scan_flow_last(void)
{
    return s_flow.last;
}

void scan_flow_status(ui_bench_status_t *st)
{
    if (st == NULL) {
        return;
    }
    st->servo_id = servo_active_id();
    st->servo_from = (uint8_t)servo_active_from();
    st->servo_run = st->servo_id != NULL && run_active_with(st);
}

void scan_flow_reset(void)
{
    atomic_store(&s_flow.state, MAIL_EMPTY);
    s_flow.look = NULL;
    s_flow.last = SERVO_SCAN_REPEAT;
    s_flow.pending[0] = '\0';
}
