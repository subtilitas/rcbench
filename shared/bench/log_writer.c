/**
 * @file
 * @brief Writes a run as CSV rows to a sink, see log_writer.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_writer.h"

#include "link_pages_bench.h"
#include "supply.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

_Static_assert(LOG_WRITER_SUPPLY_LINE_MAX <= LOG_WRITER_LINE_MAX,
               "a supply row is built in the bench row's buffer");

/*
 * Units in the header row, not on a row of their own.  The reader counts a
 * separate units row as data, so a file in that shape reports its first row
 * as unreadable cells.
 */
/** @brief The header of a bench file up to rpm. */
static const char *const k_head =
    "time (s);voltage (V);current (A);power (W);rpm (rpm);";
/**
 * @brief A MOTOR file's commanded throttle, after rpm.
 *
 * A SERVO file has none: its run arms no motor, and its fullest file has
 * 27 cells without it.
 */
static const char *const k_throttle = "throttle (%);";
/** @brief The header of a bench file from the ESC temperature to window. */
static const char *const k_head_rest =
    "esc (C);motor (C);charge (mAh);energy (Wh);"
    "ina voltage (V);ina current (A);esc current (A);window;";
/** @brief SERVO_SENSE's three channels, without SENSE_MAP. */
static const char *const k_ch123 =
    "ch1 current (A);ch1 max (A);ch1 voltage (V);"
    "ch2 current (A);ch2 max (A);ch2 voltage (V);"
    "ch3 current (A);ch3 max (A);ch3 voltage (V);";
/** @brief The last three columns: what produced the row, what happened to
 *         the run at it (log_event.h), and the run's description
 *         (log_info.h). */
static const char *const k_tail =
    "source;" LOG_EVENT_HEAD ";" LOG_INFO_HEAD "\n";

/** @brief The supply figures of a SERVO run's row, by column (log_rail_t). */
enum {
    RAIL_NONE = 0,  /**< a column the bench sample fills */
    RAIL_V,         /**< voltage */
    RAIL_I,         /**< current */
    RAIL_P,         /**< power */
    RAIL_Q,         /**< charge */
    RAIL_E,         /**< energy */
};

/**
 * @brief The last column of both files: what produced the row's values.
 *
 * @param modelled true when the row's values are modelled.
 * @return LOG_WRITER_SRC_MODEL or LOG_WRITER_SRC_MEASURED.
 */
static const char *source_word(bool modelled)
{
    return modelled ? LOG_WRITER_SRC_MODEL : LOG_WRITER_SRC_MEASURED;
}

/**
 * @brief The last column of a bench row: the model's, a node's, or a
 *        meter's.
 *
 * @param w The writer, for the servo node's window the row carries.
 * @param b The row.
 * @return LOG_WRITER_SRC_MODEL, LOG_WRITER_SRC_NODE or
 *         LOG_WRITER_SRC_MEASURED.
 */
static const char *bench_source_word(const log_writer_t *w,
                                     const bench_state_t *b)
{
    if (bench_state_simulated(b)) {
        return LOG_WRITER_SRC_MODEL;
    }
    if (w->node_ports != 0u && w->node.have) {
        return LOG_WRITER_SRC_NODE;   /* the servo node's window is on it */
    }
    if (b->from_node && (b->flags & (uint16_t)LINK_BN_SENSED) != 0u) {
        return LOG_WRITER_SRC_NODE;
    }
    return LOG_WRITER_SRC_MEASURED;
}

/** @brief A supply run's file: what was asked beside what was delivered, and which
 * of the two the supply was holding. */
static const char *const k_supply_header =
    "time (s);set (V);voltage (V);limit (A);current (A);power (W);mode;"
    "charge (mAh);energy (Wh);source;" LOG_EVENT_HEAD ";" LOG_INFO_HEAD
    "\n";

/**
 * @brief A short write latches the writer, and the bytes the sink took stay in
 *        the file: nothing takes them back out of a card.
 *
 * Nothing is written after them either, a line feed least of all.  The row they
 * start has no line feed, and that is what the reader drops it by
 * (log_reader_row()): a row cut after "95" of "9554" has its fields and a
 * number that parses, and only the missing terminator tells it from a whole
 * row.
 *
 * @param w The writer.
 * @param s The bytes.
 * @param n The number of bytes.
 * @return true when the sink took all n bytes.
 */
static bool put(log_writer_t *w, const char *s, size_t n)
{
    if (w->failed || w->sink.write == NULL) {
        w->failed = true;
        return false;
    }
    if (w->sink.write(w->sink.ctx, s, n) < (int)n) {
        w->failed = true;
        return false;
    }
    return true;
}

/**
 * @brief Part of the header row: put(), and its separators counted into
 *        the header's columns.
 *
 * @param w The writer.
 * @param s The text.
 * @return true when the sink took it all.
 */
static bool put_head(log_writer_t *w, const char *s)
{
    for (const char *c = s; *c != '\0'; ++c) {
        w->n_cols = (uint8_t)(w->n_cols + (*c == LOG_WRITER_SEP ? 1u : 0u));
    }
    return put(w, s, strlen(s));
}

void log_writer_init(log_writer_t *w, const log_sink_t *sink)
{
    if (w == NULL) {
        return;
    }
    memset(w, 0, sizeof(*w));
    if (sink != NULL) {
        w->sink = *sink;
    }
}

/**
 * @brief Tell the sink to keep what it has been given.
 *
 * A writer that has already failed is refused before anything is attempted.
 * The file has a hole in it from the row that failed, and a flush that
 * succeeds after that would clear the pending count and report a commit --
 * which is a caller being told an incomplete file is safely on the card.
 * Once failed, always failed; the file is closed and said to be short.
 *
 * Nothing to commit is success, not a transaction: on a card an empty commit
 * costs a directory write and buys nothing.
 *
 * @param w The writer.
 * @return true on success or when nothing is pending.
 */
static bool commit(log_writer_t *w)
{
    if (w->failed) {
        return false;
    }
    if (w->pending == 0u) {
        return true;
    }
    if (w->sink.flush != NULL && !w->sink.flush(w->sink.ctx)) {
        w->failed = true;
        return false;
    }
    w->pending     = 0u;
    w->committed_s = w->last_s;
    return true;
}

bool log_writer_commit(log_writer_t *w)
{
    if (w == NULL) {
        return false;
    }
    return commit(w);
}

void log_writer_set_cols(log_writer_t *w, const log_cols_t *cols)
{
    if (w == NULL || w->header_done) {
        return;
    }
    w->by_map = cols != NULL;
    memset(&w->cols, 0, sizeof(w->cols));
    if (cols == NULL) {
        return;
    }
    /* At most LOG_COLS_MAX groups, each on a channel there is. */
    const unsigned n = (cols->n > LOG_COLS_MAX) ? LOG_COLS_MAX : cols->n;
    for (unsigned i = 0u; i < n; ++i) {
        if (cols->ch[i] < BENCH_CHW_CHANNELS) {
            w->cols.ch[w->cols.n] = cols->ch[i];
            memcpy(w->cols.name[w->cols.n], cols->name[i],
                   sizeof(w->cols.name[0]));
            ++w->cols.n;
        }
    }
}

void log_writer_set_node_ports(log_writer_t *w, uint16_t ports)
{
    if (w == NULL || w->header_done) {
        return;
    }
    w->node_ports = (uint16_t)(ports & LOG_NODE_MASK);
}

void log_writer_set_node(log_writer_t *w, const log_node_t *row)
{
    if (w == NULL) {
        return;
    }
    if (row == NULL) {
        memset(&w->node, 0, sizeof(w->node));
        return;
    }
    w->node = *row;
}

void log_writer_set_bus(log_writer_t *w, const log_bus_t *row)
{
    if (w == NULL) {
        return;
    }
    const bool cols = w->header_done ? w->bus.cols
                                     : row != NULL && row->cols;
    if (row != NULL) {
        w->bus = *row;
    } else {
        memset(&w->bus, 0, sizeof(w->bus));
    }
    w->bus.cols = cols;
}

/**
 * @brief The telemetry sensor's column names, each with its separator.
 * @param w The writer.
 * @return true when the sink took them all.
 */
static bool bus_head(log_writer_t *w)
{
    for (unsigned c = 0u; w->bus.cols && c < LOG_BUS_COLS; ++c) {
        char name[LOG_BUS_NAME_MAX + 2u];
        (void)snprintf(name, sizeof(name), "%s%c", log_bus_head(c),
                       LOG_WRITER_SEP);
        if (!put_head(w, name)) {
            return false;
        }
    }
    return true;
}

/**
 * @brief The servo node's column names, each with its separator.
 * @param w The writer.
 * @return true when the sink took them all.
 */
static bool node_head(log_writer_t *w)
{
    const unsigned cols = log_node_cols(w->node_ports);
    for (unsigned c = 0u; c < cols; ++c) {
        char name[LOG_NODE_NAME_MAX + 1u];
        (void)log_node_head(w->node_ports, c, name, LOG_NODE_NAME_MAX);
        const size_t k = strlen(name);
        name[k] = LOG_WRITER_SEP;
        name[k + 1u] = '\0';
        if (!put_head(w, name)) {
            return false;
        }
    }
    return true;
}

void log_writer_set_info(log_writer_t *w, const char *cell)
{
    if (w == NULL || w->rows > 0u) {
        return;
    }
    size_t k = 0u;
    if (cell != NULL) {
        for (; cell[k] != '\0' && k + 1u < sizeof(w->info); ++k) {
            const unsigned char c = (unsigned char)cell[k];
            w->info[k] = (c < 0x20u || c == 0x7Fu || c == ';' || c == '"')
                             ? '_' : cell[k];
        }
    }
    w->info[k] = '\0';
}

void log_writer_set_event(log_writer_t *w, const char *cell)
{
    if (w == NULL) {
        return;
    }
    size_t k = 0u;
    if (cell != NULL) {
        for (; cell[k] != '\0' && k + 1u < sizeof(w->event); ++k) {
            const unsigned char c = (unsigned char)cell[k];
            w->event[k] = (c < 0x20u || c == 0x7Fu || c == ';' || c == '"')
                              ? '_' : cell[k];
        }
    }
    w->event[k] = '\0';
}

/**
 * @brief The `info` cell of the next row: the run's description on the
 *        first, empty on every other.
 * @param w The writer.
 * @return The cell.
 */
static const char *info_cell(const log_writer_t *w)
{
    return (w->rows == 0u) ? w->info : "";
}

/** @brief A SERVO run's file: the commanded pulse and the measured angle,
 *         before source. */
static const char *const k_servo_cols = "pulse (us);angle (deg);";

/**
 * @brief The header of a bench file: a motor run's, or with @p servo a
 *        SERVO run's, which has no k_throttle and adds k_servo_cols before
 *        source.
 *
 * @param w     The writer.
 * @param servo true for a SERVO run's file.
 * @return true on success; false when a write failed.
 */
static bool header(log_writer_t *w, bool servo)
{
    if (w == NULL || w->header_done) {
        return w != NULL && !w->failed;
    }
    w->header_done = true;   /* set before the write: one attempt per file */
    w->n_cols = 1u;          /* the separators count the rest */
    const char *const throttle = servo ? "" : k_throttle;
    if (!put_head(w, k_head) || !put_head(w, throttle)
        || !put_head(w, k_head_rest)) {
        return false;
    }
    const char *const tail_servo = servo ? k_servo_cols : "";
    if (!w->by_map) {
        return put_head(w, k_ch123) && put_head(w, tail_servo)
               && node_head(w) && bus_head(w) && put_head(w, k_tail);
    }
    static const char *const k_what[3] = { "current (A)", "max (A)",
                                           "voltage (V)" };
    for (unsigned i = 0u; i < w->cols.n; ++i) {
        for (unsigned q = 0u; q < 3u; ++q) {
            /* A name of LOG_COL_NAME_MAX - 1 and " voltage (V);" fit. */
            char cell[LOG_COL_NAME_MAX + 16];
            (void)snprintf(cell, sizeof(cell), "%s %s;", w->cols.name[i],
                           k_what[q]);
            if (!put_head(w, cell)) {
                return false;
            }
        }
    }
    return put_head(w, tail_servo) && node_head(w) && bus_head(w)
           && put_head(w, k_tail);
}

bool log_writer_header(log_writer_t *w)
{
    return header(w, false);
}

/**
 * @brief A reading that is not finite is written as an empty cell, which the
 *        reader counts as absent.
 *
 * "nan" is not a number to the reader, and 0 is a wrong
 * value.
 *
 * @param out      Receives the text.
 * @param cap      The size of out, in bytes.
 * @param v        The reading.
 * @param decimals The digits after the point.
 * @return The number of characters written; 0 for a value that is not finite.
 */
static int fmt(char *out, size_t cap, float v, int decimals)
{
    if (!isfinite(v)) {
        return 0;
    }
    return snprintf(out, cap, "%.*f", decimals, (double)v);
}

/**
 * @brief The end of every row, whichever kind: the line goes out, the counts
 *        move, and the commit comes on rows or on the run's own clock,
 *        whichever is first.
 *
 * The clock bound is what holds when rows arrive slower than 20Hz -- the far
 * end answering every other poll, say -- where waiting for
 * LOG_WRITER_FLUSH_ROWS would leave more than a second of run at risk.
 *
 * @param w    The writer.
 * @param t_s  The time of the row, in s.
 * @param line The row text.
 * @param n    The length of line, in bytes.
 * @return true when the row is written.
 */
static bool finish_row(log_writer_t *w, float t_s, char *line, int n)
{
    w->event[0] = '\0';     /* the event is this row's and no later one's */
    w->node.have = false;   /* and so is the node's window */
    line[n++] = '\n';
    if (!put(w, line, (size_t)n)) {
        return false;
    }
    ++w->rows;
    ++w->pending;
    w->last_s = t_s;
    if (w->pending >= LOG_WRITER_FLUSH_ROWS
        || (t_s - w->committed_s) >= LOG_WRITER_FLUSH_S) {
        return commit(w);
    }
    return true;
}

/**
 * @brief One cell of a row: the separator, then the value if @p present.
 *
 * False once the row no longer fits, checked before anything is written past
 * what the last cell left: snprintf answers the length it wanted, not the one
 * it had, so an offset taken from it unchecked points past the line.
 *
 * @param line     The row text.
 * @param cap      The size of line, in bytes.
 * @param n        The length of the row so far; updated.
 * @param present  true when v is written.
 * @param v        The value.
 * @param decimals The digits after the point.
 * @return true when the cell fits.
 */
static bool cell(char *line, size_t cap, int *n, bool present, float v,
                 int decimals)
{
    if (*n < 0 || (size_t)*n + 2u >= cap) {
        return false;
    }
    line[(*n)++] = LOG_WRITER_SEP;
    if (present) {
        const int k = fmt(line + *n, cap - (size_t)*n, v, decimals);
        if (k < 0 || (size_t)*n + (size_t)k >= cap) {
            return false;
        }
        *n += k;
    }
    return true;
}

/**
 * @brief Appends one text cell to a row.
 *
 * @param line The row text.
 * @param cap  The size of line, in bytes.
 * @param n    The length of the row so far; updated.
 * @param text The text.
 * @return true when the cell fits.
 */
static bool text_cell(char *line, size_t cap, int *n, const char *text)
{
    if (*n < 0 || (size_t)*n + 2u >= cap) {
        return false;
    }
    line[(*n)++] = LOG_WRITER_SEP;
    const int k = snprintf(line + *n, cap - (size_t)*n, "%s", text);
    if (k < 0 || (size_t)*n + (size_t)k >= cap) {
        return false;
    }
    *n += k;
    return true;
}

bool log_writer_supply_row(log_writer_t *w, float t_s,
                           const supply_state_t *s)
{
    if (w == NULL || s == NULL) {
        return false;
    }
    if (!w->header_done) {
        w->header_done = true;   /* one attempt per file, as the bench's */
        w->n_cols = 1u;
        if (!put_head(w, k_supply_header)) {
            return false;
        }
    }
    if (w->failed) {
        return false;
    }
    /* In the writer, not on the stack: the first row carries the info
     * cell. */
    char *line = w->line;
    const size_t cap = LOG_WRITER_SUPPLY_LINE_MAX;
    int n = fmt(line, cap, t_s, 3);
    if (n <= 0) {
        return false;   /* a row with no time is not a row */
    }
    const uint8_t both = (uint8_t)(SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT);
    const bool v_ok = (s->ok & SUPPLY_OK_VOLTAGE) != 0u;
    const bool i_ok = (s->ok & SUPPLY_OK_CURRENT) != 0u;
    const char *mode = (s->mode == SUPPLY_MODE_CC) ? "CC"
                       : (s->mode == SUPPLY_MODE_CV) ? "CV" : "OFF";
    /* What was asked is always known; what arrived only when it did.  A row
     * that does not fit -- a value no supply gives, from a driver that has
     * gone wrong -- fails the log as an oversized bench row does. */
    const bool fits =
        cell(line, cap, &n, true, s->set_v, 2)
        && cell(line, cap, &n, v_ok, s->v, 2)
        && cell(line, cap, &n, true, s->set_i, 2)
        && cell(line, cap, &n, i_ok, s->i, 3)
        && cell(line, cap, &n, (s->ok & both) == both, s->p, 2)
        && text_cell(line, cap, &n, s->online ? mode : "")
        && cell(line, cap, &n, (s->counted & BENCH_COUNTED_CHARGE) != 0u,
                (float)s->charge_mah, 0)
        && cell(line, cap, &n, (s->counted & BENCH_COUNTED_ENERGY) != 0u,
                (float)s->energy_wh, 2)
        && text_cell(line, cap, &n, source_word(s->modelled))
        && text_cell(line, cap, &n, w->event)
        && text_cell(line, cap, &n, info_cell(w));
    if (!fits || (size_t)n + 2u >= cap) {
        w->failed = true;
        return false;
    }
    return finish_row(w, t_s, line, n);
}

/**
 * @brief The cell of a supply figure on a SERVO run's row (RAIL_*), from
 *        @p r: false when @p r has no reading or total of it.
 *
 * @param r     The supply's reading and totals, or NULL.
 * @param which RAIL_V to RAIL_E.
 * @param v     Receives the figure when true.
 * @return true when the figure is a reading or a counted total.
 */
static bool rail_figure(const log_rail_t *r, unsigned which, float *v)
{
    if (r == NULL) {
        return false;
    }
    const uint8_t both = (uint8_t)(SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT);
    switch (which) {
    case RAIL_V:
        *v = r->v;
        return (r->ok & SUPPLY_OK_VOLTAGE) != 0u;
    case RAIL_I:
        *v = r->i;
        return (r->ok & SUPPLY_OK_CURRENT) != 0u;
    case RAIL_P:
        *v = r->p;
        return (r->ok & both) == both;
    case RAIL_Q:
        *v = r->charge_mah;
        return (r->counted & BENCH_COUNTED_CHARGE) != 0u;
    case RAIL_E:
    default:
        *v = r->energy_wh;
        return (r->counted & BENCH_COUNTED_ENERGY) != 0u;
    }
}

/**
 * @brief One bench row, a motor run's with @p servo false and a SERVO run's
 *        with it true: then the five columns k_cols marks are @p rail's.
 *
 * @param w     The writer.
 * @param t_s   The time of the row, in s.
 * @param b     The bench sample.
 * @param servo true for a SERVO run's row.
 * @param rail  The supply's figures on a SERVO run's row, or NULL.
 * @param sv    The pulse and angle on a SERVO run's row, or NULL.
 * @return true when the row is written.
 */
static bool bench_row(log_writer_t *w, float t_s, const bench_state_t *b,
                      bool servo, const log_rail_t *rail,
                      const log_servo_t *sv)
{
    if (w == NULL || b == NULL) {
        return false;
    }
    if (!w->header_done && !header(w, servo)) {
        return false;
    }

    /*
     * Each measured column carries the flag that says whether anything
     * measured it.  A field with no flag set is written empty rather than as
     * a number: log_parse_with() refuses an empty cell instead of guessing,
     * so an empty column reads as absent, while a 0 reads as a measurement.
     * The bench has quantities nothing measures -- a motor temperature has no
     * sensor at all -- and a run's permanent record must not report them as
     * zero any more than the screen may draw them as zero.
     *
     * Power carries both halves because it is their product.  Charge and
     * energy carry what the panel counted (bench_state_t.counted): a run
     * with no current to count has no consumption to record, and its record
     * must not show 0mAh that nothing counted.
     */
    /*
     * On a SERVO run's row voltage, current, power, charge and energy are the
     * supply's (rail, RAIL_*), at the decimals of a supply file: a servo's
     * idle current is tens of mA and its power under a watt.
     */
    /*
     * The commanded throttle, the k_throttle column, is a MOTOR file's alone,
     * to 0.1% as MOTOR & ESC shows it.  A row without one, a window's alone,
     * has it empty.
     */
    static const struct {
        int decimals; size_t offset; uint16_t flag; uint8_t counted;
        uint8_t rail; int rail_decimals; bool throttle;
    } k_cols[] = {
        { 2, offsetof(bench_state_t, voltage),    LINK_BN_VOLTAGE_OK, 0u,
             RAIL_V, 2, false },
        { 2, offsetof(bench_state_t, current),    LINK_BN_CURRENT_OK, 0u,
             RAIL_I, 3, false },
        { 0, offsetof(bench_state_t, power),
             (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK), 0u,
             RAIL_P, 2, false },
        { 0, offsetof(bench_state_t, rpm),        LINK_BN_RPM_OK, 0u,
             RAIL_NONE, 0, false },
        { 1, offsetof(bench_state_t, throttle_pct), 0u, 0u,
             RAIL_NONE, 0, true },
        { 1, offsetof(bench_state_t, temp_esc),   LINK_BN_TEMP_OK, 0u,
             RAIL_NONE, 0, false },
        { 1, offsetof(bench_state_t, temp_motor), LINK_BN_TEMP_MOT_OK, 0u,
             RAIL_NONE, 0, false },
        { 0, offsetof(bench_state_t, charge_mah), 0u, BENCH_COUNTED_CHARGE,
             RAIL_Q, 0, false },
        { 2, offsetof(bench_state_t, energy_wh),  0u, BENCH_COUNTED_ENERGY,
             RAIL_E, 2, false },
    };

    /* In the writer, not on the stack: up to 27 cells, every one checked
     * against the end. */
    char *line = w->line;
    const size_t cap = sizeof(w->line);
    int n = fmt(line, cap, t_s, 3);
    if (n <= 0) {
        return false;   /* a row with no time is not a row */
    }
    for (size_t i = 0; i < sizeof(k_cols) / sizeof(k_cols[0]); ++i) {
        if (servo && k_cols[i].throttle) {
            continue;               /* not a column of a SERVO file */
        }
        if ((size_t)n + 2u >= cap) {
            w->failed = true;
            return false;
        }
        line[n++] = LOG_WRITER_SEP;
        float v;
        if (servo && k_cols[i].rail != RAIL_NONE) {
            if (rail_figure(rail, k_cols[i].rail, &v)) {
                n += fmt(line + n, cap - (size_t)n, v,
                         k_cols[i].rail_decimals);
            }
            continue;               /* no supply figure: an empty cell */
        }
        if (k_cols[i].throttle && !b->throttle_ok) {
            continue;               /* no throttle on this row */
        }
        const uint16_t need = k_cols[i].flag;
        if (need == (uint16_t)LINK_BN_RPM_OK && bench_state_rpm_over(b)) {
            /* Above the register's ceiling: the bound, marked as one.  A
             * reader takes the cell as 65535 (log_split_value()), so the
             * column stays numeric. */
            const int m = snprintf(line + n, cap - (size_t)n, "%s",
                                   BENCH_RPM_OVER_TEXT);
            if (m > 0 && (size_t)m < cap - (size_t)n) {
                n += m;
            }
            continue;
        }
        if (need != 0u && (b->flags & need) != need) {
            continue;               /* nothing measured it: an empty cell */
        }
        if (k_cols[i].counted != 0u
            && (b->counted & k_cols[i].counted) == 0u) {
            continue;               /* nothing counted it: an empty cell */
        }
        memcpy(&v, (const char *)b + k_cols[i].offset, sizeof(v));
        n += fmt(line + n, cap - (size_t)n, v, k_cols[i].decimals);
    }
    /*
     * Where the voltage and current came from, beside them: the INA228's
     * own, empty while it is not BENCH's source, and the ESC's own current
     * whichever page carried it, so a run with both says what the ESC
     * claimed against what was measured.
     */
    float ina_v = 0.0f;
    float ina_i = 0.0f;
    float esc_i = 0.0f;
    const bool have_v   = bench_state_ina_voltage(b, &ina_v);
    const bool have_i   = bench_state_ina_current(b, &ina_i);
    const bool have_esc = bench_state_esc_current(b, &esc_i);
    bool fits = cell(line, cap, &n, have_v, ina_v, 2)
                && cell(line, cap, &n, have_i, ina_i, 2)
                && cell(line, cap, &n, have_esc, esc_i, 2);
    /*
     * The INA3221's window, on the row that first carries it and on no
     * other: its number, then per channel the mean and highest current and
     * the lowest bus voltage, empty for a channel the window has no
     * readings of, and for the quantity a window holds no sample of.  A
     * row with no new window has these cells empty.
     */
    const bool win = b->servo_new;
    fits = fits && cell(line, cap, &n, win, (float)b->servo_window, 0);
    /* With the map, each watched target's channel from the same window of
     * SENSE_WIN_A or SENSE_WIN_B; without, SERVO_SENSE's three. */
    const bool same = win && b->chw.window == b->servo_window;
    const unsigned groups = w->by_map ? w->cols.n : 3u;
    for (unsigned k = 0u; k < groups; ++k) {
        bool i;
        bool v;
        float mean;
        float max;
        float min;
        if (w->by_map) {
            const unsigned c = w->cols.ch[k];
            const uint16_t bit = (uint16_t)(1u << c);
            const bool ch = same && (b->chw.ok & bit) != 0u;
            i    = ch && (b->chw.no_current & bit) == 0u;
            v    = ch && (b->chw.no_voltage & bit) == 0u;
            mean = ch ? (float)b->chw.mean_ma[c] : 0.0f;
            max  = ch ? (float)b->chw.max_ma[c] : 0.0f;
            min  = ch ? (float)b->chw.min_mv[c] : 0.0f;
        } else {
            const bool ch = win && (b->servo_ok & (1u << k)) != 0u;
            i    = ch && (b->servo_no_current & (1u << k)) == 0u;
            v    = ch && (b->servo_no_voltage & (1u << k)) == 0u;
            mean = (float)b->servo_mean_ma[k];
            max  = (float)b->servo_max_ma[k];
            min  = (float)b->servo_min_mv[k];
        }
        fits = fits
               && cell(line, cap, &n, i, mean / 1000.0f, 3)
               && cell(line, cap, &n, i, max / 1000.0f, 3)
               && cell(line, cap, &n, v, min / 1000.0f, 3);
    }
    /* A SERVO run's pulse and angle, empty where there is none. */
    if (servo) {
        fits = fits
               && cell(line, cap, &n, sv != NULL && sv->pulse_ok,
                       (sv != NULL) ? (float)sv->pulse_us : 0.0f, 0)
               && cell(line, cap, &n, sv != NULL && sv->angle_ok,
                       (sv != NULL) ? sv->angle_deg : 0.0f, 1);
    }
    /* The servo node's window, empty on a row without one. */
    fits = fits && log_node_cells(line, cap, &n, LOG_WRITER_SEP,
                                  w->node_ports, &w->node);
    /* The telemetry sensor at the sample, on a file with its columns. */
    fits = fits && (!w->bus.cols
                    || log_bus_cells(line, cap, &n, LOG_WRITER_SEP,
                                     &w->bus.at));
    fits = fits && text_cell(line, cap, &n, bench_source_word(w, b))
           && text_cell(line, cap, &n, w->event)
           && text_cell(line, cap, &n, info_cell(w));
    if (!fits || (size_t)n + 2u >= cap) {
        w->failed = true;
        return false;
    }
    return finish_row(w, t_s, line, n);
}

bool log_writer_event_row(log_writer_t *w, float t_s)
{
    if (w == NULL || !w->header_done || !isfinite(t_s) || w->n_cols < 3u) {
        return false;
    }
    if (w->failed) {
        return false;
    }
    char *line = w->line;
    const size_t cap = sizeof(w->line);
    int n = fmt(line, cap, t_s, 3);
    /* Every cell between the time and the event empty: n_cols - 3 of
     * them, then event and info. */
    bool fits = n > 0;
    for (unsigned k = 3u; k < w->n_cols && fits; ++k) {
        fits = cell(line, cap, &n, false, 0.0f, 0);
    }
    fits = fits && text_cell(line, cap, &n, w->event)
           && text_cell(line, cap, &n, info_cell(w));
    if (!fits || (size_t)n + 2u >= cap) {
        w->failed = true;
        return false;
    }
    return finish_row(w, t_s, line, n);
}

bool log_writer_row(log_writer_t *w, float t_s, const bench_state_t *b)
{
    return bench_row(w, t_s, b, false, NULL, NULL);
}

bool log_writer_servo_row(log_writer_t *w, float t_s, const bench_state_t *b,
                          const log_rail_t *rail, const log_servo_t *sv)
{
    return bench_row(w, t_s, b, true, rail, sv);
}

void log_rail_take_ina(log_rail_t *out, const sense_link_win_t *win,
                       bool row_modelled)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (win == NULL) {
        return;
    }
    if (row_modelled) {
        out->withheld = true;   /* the part reads through the IOmcu */
        return;
    }
    out->v = (float)win->mean_mv / 1000.0f;
    out->i = (float)win->mean_ma / 1000.0f;
    out->p = out->v * out->i;
    out->ok = (uint8_t)((win->voltage ? SUPPLY_OK_VOLTAGE : 0u)
                        | (win->current ? SUPPLY_OK_CURRENT : 0u));
}

/** @brief The packed angle that is no angle (log_servo_pack()). */
#define LOG_SERVO_NO_ANGLE 0x8000u

uint32_t log_servo_pack(bool pulse_ok, uint16_t pulse_us, bool angle_ok,
                        float angle_deg)
{
    const uint32_t us = pulse_ok ? (uint32_t)pulse_us : 0u;
    uint32_t angle = LOG_SERVO_NO_ANGLE;
    if (angle_ok && isfinite(angle_deg)) {
        const long cdeg = lroundf(angle_deg * 100.0f);
        if (cdeg >= -32767L && cdeg <= 32767L) {
            angle = (uint32_t)(uint16_t)(int16_t)cdeg;
        }
    }
    return (us << 16) | angle;
}

void log_servo_unpack(uint32_t packed, bool row_modelled, log_servo_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->pulse_us = (uint16_t)(packed >> 16);
    out->pulse_ok = out->pulse_us != 0u;
    const uint16_t angle = (uint16_t)(packed & 0xFFFFu);
    /* The encoder reads through the IOmcu: a modelled row has no angle. */
    if (angle != LOG_SERVO_NO_ANGLE && !row_modelled) {
        out->angle_deg = (float)(int16_t)angle / 100.0f;
        out->angle_ok  = true;
    }
}

void log_rail_take(log_rail_t *out, const supply_state_t *s,
                   bool row_modelled)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (s == NULL) {
        return;
    }
    if (s->modelled != row_modelled) {
        out->withheld = true;
        return;
    }
    out->v  = s->v;
    out->i  = s->i;
    out->p  = s->p;
    out->ok = (uint8_t)(s->ok & (SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT));
}

void log_rail_count(bench_totals_t *t, log_rail_t *r, float dt_s,
                    bool driving)
{
    if (t == NULL || r == NULL) {
        return;
    }
    if (r->withheld) {
        r->charge_mah = 0.0f;
        r->energy_wh  = 0.0f;
        r->counted    = 0u;
        return;
    }
    float dt = dt_s;
    if (!(dt > 0.0f) || !driving) {
        dt = 0.0f;              /* negative, zero or NaN counts nothing */
    } else if (dt > BENCH_TOTALS_MAX_STEP_S) {
        dt = BENCH_TOTALS_MAX_STEP_S;
    }
    if (driving) {
        const uint8_t both = (uint8_t)(SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT);
        bench_totals_add_time(t, dt);
        if ((r->ok & SUPPLY_OK_CURRENT) != 0u) {
            t->mah += (double)r->i * (double)dt * (1000.0 / 3600.0);
            t->counted |= BENCH_COUNTED_CHARGE;
        }
        if ((r->ok & both) == both) {
            t->wh += (double)r->p * (double)dt * (1.0 / 3600.0);
            t->counted |= BENCH_COUNTED_ENERGY;
        }
    }
    r->charge_mah = (float)t->mah;
    r->energy_wh  = (float)t->wh;
    r->counted    = t->counted;
}
