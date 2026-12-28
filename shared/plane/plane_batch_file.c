/**
 * @file
 * @brief A batch's file: the path, the writer and the reader.  See
 *        plane_batch_file.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_file.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base_crc32.h"

/** @brief The header without the format. */
#define HEAD "rcbench batch, format "
/** @brief The rows' head in format 1. */
#define COLUMNS_1 \
    "position,servo,port,state,reason,up_left_deg,down_right_deg," \
    "reserve_pct,tolerance_deg,throw_1000us_deg,throw_2000us_deg," \
    "end_1000us_us,end_2000us_us,binds,bind_1000us_us,bind_2000us_us," \
    "idle_ma,peak_ma,maker,family,model,serial,value_1,value_2,neutral_dus,lower_dus,upper_dus,reversed," \
    "drive,run"
/** @brief And in format 2. */
#define COLUMNS_2 COLUMNS_1 \
    ",line_deg,travel_ms,hold_ma,free_1000us_ma,free_2000us_ma,way_1000us," \
    "current_of,supply_v,restore_1,restore_2"
/** @brief And in format 3. */
#define COLUMNS_3 COLUMNS_2 \
    ",left_1000us_pct,left_2000us_pct,center,neutral_was_dus"
/** @brief The rows' head. */
#define COLUMNS COLUMNS_3 ",angles"
/** @brief The checksum's line without its digits. */
#define SUM "checksum,"
/** @brief The UTF-8 byte order mark. */
#define BOM "\xEF\xBB\xBF"
/** @brief Room for a cell and its terminator. */
#define CELL_SIZE 32u
/** @brief The cells of a position's row, in COLUMNS' order. */
enum {
    C_POSITION = 0,     /**< position: plane_key_text()                */
    C_SERVO,            /**< servo: its id                             */
    C_PORT,             /**< port: P1 or S1 on; empty for none         */
    C_STATE,            /**< state: a word of k_state                  */
    C_REASON,           /**< reason: why the run ended, a number       */
    C_UP,               /**< up_left_deg: the goal                     */
    C_DOWN,             /**< down_right_deg: the goal                  */
    C_RESERVE,          /**< reserve_pct: the goal                     */
    C_TOL,              /**< tolerance_deg: the goal                   */
    C_THROW_1,          /**< throw_1000us_deg: measured                */
    C_THROW_2,          /**< throw_2000us_deg: measured                */
    C_END_1,            /**< end_1000us_us: the end found, a pulse     */
    C_END_2,            /**< end_2000us_us: the other end              */
    C_BINDS,            /**< binds: a word of k_bound                  */
    C_BIND_1,           /**< bind_1000us_us: where it binds            */
    C_BIND_2,           /**< bind_2000us_us: where it binds            */
    C_IDLE,             /**< idle_ma: every servo, before the run      */
    C_PEAK,             /**< peak_ma: the highest current              */
    C_MAKER,            /**< maker: chosen by a person, of k_maker     */
    C_FAMILY,           /**< family: the servo as read, of k_maker     */
    C_MODEL,            /**< model: as the servo tells it              */
    C_SERIAL,           /**< serial: as the servo tells it             */
    C_VALUE_1,          /**< value_1: the first end register           */
    C_VALUE_2,          /**< value_2: the second end register          */
    C_NEUTRAL,          /**< neutral_dus: 0.1us units                  */
    C_LOWER,            /**< lower_dus: 0.1us units                    */
    C_UPPER,            /**< upper_dus: 0.1us units                    */
    C_REVERSED,         /**< reversed: yes or no                       */
    C_DRIVE,            /**< drive: KST 20k_sel, 1 OFF, 2 ON           */
    C_RUN,              /**< run: the name of the run's CSV            */
    CELLS_1,            /**< the cells of format 1                     */
    C_LINE = CELLS_1,   /**< line_deg                                  */
    C_TRAVEL,           /**< travel_ms                                 */
    C_HOLD,             /**< hold_ma                                   */
    C_FREE_1,           /**< free_1000us_ma                            */
    C_FREE_2,           /**< free_2000us_ma                            */
    C_WAY,              /**< way_1000us                                */
    C_OF,               /**< current_of                                */
    C_SUPPLY,           /**< supply_v                                  */
    C_RESTORE_1,        /**< restore_1                                 */
    C_RESTORE_2,        /**< restore_2                                 */
    CELLS_2,            /**< the cells of format 2                     */
    C_LEFT_1 = CELLS_2, /**< left_1000us_pct                           */
    C_LEFT_2,           /**< left_2000us_pct                           */
    C_CENTER,           /**< center                                    */
    C_CENTER_WAS,       /**< neutral_was_dus                           */
    CELLS_3,            /**< the cells of format 3                     */
    C_ANGLES = CELLS_3, /**< angles                                    */
    CELLS               /**< the cells of format 4                     */
};

/** @brief The results' words, by plane_state_t. */
static const char *const k_state[] = { "open", "passed", "failed",
                                       "skipped", "free", "binds" };
/** @brief The runs' words, by plane_run_t; none is no batch's. */
static const char *const k_run[] = { "none", "rudder_auto", "limit_run",
                                     "test" };
/** @brief The makers' words, by plane_maker_t; the families' from the
 *         second on, by servo_limrun_family_t. */
static const char *const k_maker[] = { "", "kst", "hitec_d", "hitec_c",
                                       "other" };
/** @brief How many of them are families, the empty one too. */
#define FAMILIES ((int)PLANE_MAKER_OTHER)
/** @brief Which ends bind, by plane_row_t's bound. */
static const char *const k_bound[] = { "", "none", "1000us", "2000us",
                                       "both" };
/** @brief The pulses' words, by plane_pulses_t. */
static const char *const k_pulses[] = { "standard", "narrow_760", "wide" };
_Static_assert(sizeof(k_pulses) / sizeof(k_pulses[0])
                   == (size_t)PLANE_PULSES_COUNT, "a word for each");
/** @brief line_deg of throws of which nobody knows what they are about. */
#define LINE_UNKNOWN "unknown"
/** @brief What 1000us gives, by plane_row_t's way. */
static const char *const k_way[] = { "", "up", "down" };
/** @brief FINE CENTER's end, by plane_center_t. */
static const char *const k_center[] = { "", "straight", "set" };
/** @brief A run without angles, by plane_row_t's no_angles. */
static const char *const k_angles[] = { "", "none" };
/** @brief Whose the currents are, by plane_row_t's own. */
static const char *const k_of[] = { "rail", "port" };
/** @brief The targets' words, by plane_target_t. */
static const char *const k_target[] = { "bench", "node" };
/** @brief No and yes. */
static const char *const k_yes[] = { "no", "yes" };

/** @brief How many words a table holds. */
#define WORDS(t) ((int)(sizeof(t) / sizeof((t)[0])))

fm_name_t plane_batch_path(char *out, size_t n, const char *name,
                           unsigned number)
{
    const fm_name_t e = plane_dir(out, n, name);
    if (e != FM_NAME_OK) {
        return e;
    }
    const size_t at = strlen(out);
    const int k = snprintf(out + at, n - at, "/batch_%03u.csv", number);
    if (number > PLANE_BATCH_LAST || k < 0 || (size_t)k >= n - at) {
        out[0] = '\0';
        return FM_NAME_LONG;
    }
    return FM_NAME_OK;
}

/* =============================================================== writing */

/** @brief The text being written. */
typedef struct {
    char  *out;   /**< the buffer            */
    size_t cap;   /**< its bytes             */
    size_t len;   /**< bytes written         */
    bool   full;  /**< something did not fit */
} writer_t;

/** @brief Append text.  @param w The text.  @param fmt As printf's. */
__attribute__((format(printf, 2, 3)))
static void put(writer_t *w, const char *fmt, ...)
{
    if (w->full) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    const int k = vsnprintf(w->out + w->len, w->cap - w->len, fmt, ap);
    va_end(ap);
    w->full = k < 0 || (size_t)k >= w->cap - w->len;
    w->len += w->full ? 0u : (size_t)k;
}

/**
 * @brief A cell with a whole number, empty where it is not known.
 * @param w the writer
 * @param known whether there is a value
 * @param v the value
 */
static void put_num(writer_t *w, bool known, unsigned v)
{
    if (known) {
        put(w, "%u", v);
    }
    put(w, ",");
}

/**
 * @brief A cell with one decimal, degrees or volts, from tenths; empty where
 *        it is not known.
 * @param w the writer
 * @param known whether there is a value
 * @param ddeg the value, tenths
 */
static void put_deg(writer_t *w, bool known, int ddeg)
{
    if (known) {
        put(w, "%s%d.%d", ddeg < 0 ? "-" : "", abs(ddeg) / 10,
            abs(ddeg) % 10);
    }
    put(w, ",");
}

/**
 * @brief A cell with what a servo tells of itself: its commas, and what is
 *         no printable ASCII, as "_".
 * @param w the writer
 * @param t the text
 */
static void put_told(writer_t *w, const char *t)
{
    for (; *t != '\0'; ++t) {
        put(w, "%c", (*t < ' ' || *t > '~' || *t == ',') ? '_' : *t);
    }
    put(w, ",");
}

/**
 * @brief The cells of the servo as the run left it.
 * @param w the writer
 * @param i what the servo told; its cells are empty while it is not known
 */
static void put_ident(writer_t *w, const servo_ident_t *i)
{
    const bool r = i->known && i->range;
    put(w, "%s,", i->known ? k_maker[i->family + 1u] : "");
    put_told(w, i->known ? i->model : "");
    put_told(w, i->known ? i->unit : "");
    put_num(w, r, i->value[0]);
    put_num(w, r, i->value[1]);
    for (unsigned k = 0u; k < 3u; ++k) {
        put_num(w, r, i->pulse_dus[k]);
    }
    put(w, "%s,", r ? k_yes[i->reversion ? 1 : 0] : "");
    put_num(w, i->known, i->drive);
}

/**
 * @brief The letter of the plane's ports.
 * @param p the plane
 * @return 'S' for a servo node's ports, 'P' for the bench's
 */
static char port_letter(const plane_t *p)
{
    return (p->target == (uint8_t)PLANE_ON_NODE) ? 'S' : 'P';
}

/**
 * @brief Whether the run goes with the pulses: RUDDER AUTO drives 1000 to
 *         2000us, which NARROW 760 does not cover.
 * @param d the batch: its run and its pulses
 * @return false for RUDDER AUTO with NARROW 760
 */
static bool pulses_go(const plane_batch_data_t *d)
{
    return d->run != (uint8_t)PLANE_RUN_RUDDER_AUTO
           || d->pulses != (uint8_t)PLANE_PULSES_NARROW;
}

/**
 * @brief The ports to be checked: "P1 P3", or none.
 * @param w the writer
 * @param p the plane
 * @param check bit i for port i + 1
 */
static void put_check(writer_t *w, const plane_t *p, uint16_t check)
{
    const char *gap = "";
    put(w, "check,%s", check == 0u ? "none" : "");
    for (unsigned i = 0u; i < PLANE_NODE_PORTS; ++i) {
        if ((check & (1u << i)) != 0u) {
            put(w, "%s%c%u", gap, port_letter(p), i + 1u);
            gap = " ";
        }
    }
    put(w, "\n");
}

/** @brief The plane as it is: "glider bench 2 2 1 0 1 1 0 0 0 0 4".
 *  @param w The writer.  @param p The plane. */
static void put_shape(writer_t *w, const plane_t *p)
{
    put(w, "plane,%s %s", plane_type_text((plane_type_t)p->type),
        k_target[p->target]);
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        put(w, " %u", (unsigned)p->count[a]);
    }
    put(w, "\n");
}

/** @brief The cells since format 2.  @param w The writer.
 *  @param r The row. */
static void put_more(writer_t *w, const plane_row_t *r)
{
    put(w, ",");
    if (r->line_unknown) {
        put(w, "%s,", LINE_UNKNOWN);
    } else {
        put_deg(w, r->line, r->line_ddeg);
    }
    put_num(w, r->travel_ms != 0u, r->travel_ms);
    put_num(w, r->hold_ma != 0u, r->hold_ma);
    put_num(w, r->free_ma[0] != 0u, r->free_ma[0]);
    put_num(w, r->free_ma[1] != 0u, r->free_ma[1]);
    put(w, "%s,%s,", k_way[r->way], k_of[r->own ? 1 : 0]);
    put_deg(w, r->supply_dv != 0u, r->supply_dv);
    put_num(w, r->restore[0] != 0u, r->restore[0]);
    put_num(w, r->restore[1] != 0u, r->restore[1]);
    put_num(w, r->left_pct[0] != 0u, r->left_pct[0] - 1u);
    put_num(w, r->left_pct[1] != 0u, r->left_pct[1] - 1u);
    put(w, "%s,", k_center[r->center]);
    put_num(w, r->center_was_dus != 0u, r->center_was_dus);
    put(w, "%s\n", k_angles[r->no_angles ? 1 : 0]);
}

/**
 * @brief A position's row.
 * @param w the writer
 * @param p the plane
 * @param key the position
 * @param r its row
 */
static void put_row(writer_t *w, const plane_t *p, plane_key_t key,
                    const plane_row_t *r)
{
    put(w, "%s,%s,", plane_key_text(key), p->pos[key].servo);
    if (r->port != 0u) {
        put(w, "%c%u", port_letter(p), (unsigned)r->port);
    }
    put(w, ",%s,%u,", k_state[r->state], (unsigned)r->code);
    const plane_goals_t *g = &r->goals;
    put_deg(w, r->goals_known, g->throw_ddeg[0]);
    put_deg(w, r->goals_known, g->throw_ddeg[1]);
    put_num(w, r->goals_known, g->reserve_pct);
    put_deg(w, r->goals_known, g->tol_ddeg);
    put_deg(w, r->throws, r->throw_ddeg[0]);
    put_deg(w, r->throws, r->throw_ddeg[1]);
    put_num(w, r->ends, r->end_us[0]);
    put_num(w, r->ends, r->end_us[1]);
    put(w, "%s,", k_bound[!r->ends ? 0u : r->bound != 0u ? r->bound : 1u]);
    put_num(w, r->bind_us[0] != 0u, r->bind_us[0]);
    put_num(w, r->bind_us[1] != 0u, r->bind_us[1]);
    put_num(w, r->idle, r->idle_ma);
    put_num(w, r->peak_ma != 0u, r->peak_ma);
    put(w, "%s,", k_maker[r->maker]);
    put_ident(w, &r->ident);
    put(w, "%s", r->run);
    put_more(w, r);
}

size_t plane_batch_format(const plane_t *p, const plane_batch_data_t *d,
                          char *out, size_t cap)
{
    if (out == NULL || cap == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (p == NULL || d == NULL || d->run == 0u || d->run >= WORDS(k_run)
        || d->pulses >= WORDS(k_pulses) || !pulses_go(d)) {
        return 0u;
    }
    writer_t w = { out, cap, 0u, false };
    put(&w, HEAD "%u\n", PLANE_BATCH_FORMAT);
    put(&w, "# reason: docs/Servo.md, Reason codes; from 900 docs/Planes.md.\n"
            "# idle_ma: every servo plugged in, before the pulse.\n"
            "# family to drive: the servo as the run left it.\n");
    put(&w, "batch,%03u\nrun,%s\nwrites,%s\npulses,%s\n",
        (unsigned)d->number, k_run[d->run], k_yes[d->writes ? 1 : 0],
        k_pulses[d->pulses]);
    put_check(&w, p, d->check);
    put_shape(&w, p);
    put(&w, COLUMNS "\n");
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        const plane_row_t *r = &d->row[keys[i]];
        if (p->pos[keys[i]].servo[0] != '\0'
            && strcmp(r->servo, p->pos[keys[i]].servo) == 0) {
            put_row(&w, p, keys[i], r);
        }
    }
    put(&w, "end\n");
    put(&w, SUM "%08lX\n", (unsigned long)base_crc32_fast(0u, out, w.len));
    if (w.full) {
        out[0] = '\0';
        return 0u;
    }
    return w.len;
}

/* =============================================================== reading */

/** @brief A piece of the file. */
typedef struct {
    const char *p;   /**< its first byte */
    size_t      n;   /**< its bytes      */
} span_t;

/** @brief Where the reader is, and what it has. */
typedef struct {
    span_t              rest;  /**< the bytes after the line           */
    plane_file_res_t    res;   /**< the answer so far, with the line   */
    const plane_t      *p;     /**< the plane; NULL: every row is taken */
    unsigned            format; /**< the file's                         */
    plane_batch_data_t *d;     /**< the batch read into                */
    unsigned            items; /**< lines before the rows that stood   */
    bool                row[PLANE_KEYS]; /**< the rows that stood      */
} reader_t;

/**
 * @brief Take the next line, without its line end and the empty cells a
 *         spreadsheet adds.
 * @param r the reader; the line goes off its rest
 * @param line receives it
 * @return false at the end of the file.
 */
static bool next_line(reader_t *r, span_t *line)
{
    if (r->rest.n == 0u) {
        return false;
    }
    const char *lf = memchr(r->rest.p, '\n', r->rest.n);
    line->p = r->rest.p;
    line->n = (lf != NULL) ? (size_t)(lf - r->rest.p) : r->rest.n;
    const size_t took = line->n + ((lf != NULL) ? 1u : 0u);
    r->rest.p += took;
    r->rest.n -= took;
    if (lf != NULL && line->n > 0u && line->p[line->n - 1u] == '\r') {
        --line->n;
    }
    ++r->res.line;
    return true;
}

/**
 * @brief A line without the commas at its end.
 * @param s the line
 * @return it, shorter
 */
static span_t bare(span_t s)
{
    while (s.n > 0u && s.p[s.n - 1u] == ',') {
        --s.n;
    }
    return s;
}

/**
 * @brief Whether a piece is a text.
 * @param s the piece
 * @param text the text
 * @return true when they are equal
 */
static bool is(span_t s, const char *text)
{
    return s.n == strlen(text) && memcmp(s.p, text, s.n) == 0;
}

/**
 * @brief Whether a piece starts with a text, which goes off its front.
 * @param s the piece
 * @param text the text
 * @return false, with the piece as it was, when it starts with another
 */
static bool skip(span_t *s, const char *text)
{
    const size_t n = strlen(text);
    if (s->n < n || memcmp(s->p, text, n) != 0) {
        return false;
    }
    s->p += n;
    s->n -= n;
    return true;
}

/**
 * @brief Refuse the file at its line unless @p ok.
 * @param r the reader; the first refusal stays
 * @param ok whether it reads
 * @param err why not
 * @return @p ok.
 */
static bool need(reader_t *r, bool ok, plane_file_err_t err)
{
    if (!ok && r->res.err == PLANE_FILE_OK) {
        r->res.err = err;
    }
    return ok;
}

/**
 * @brief A word's place in a table into @p out.
 * @param s the piece
 * @param words the table
 * @param n how many it holds
 * @param out receives the place, from 0; not written on false
 * @return false for another word.
 */
static bool word(span_t s, const char *const *words, int n, uint8_t *out)
{
    for (int i = 0; i < n; ++i) {
        if (is(s, words[i])) {
            *out = (uint8_t)i;
            return true;
        }
    }
    return false;
}

/**
 * @brief A whole number up to 65535.
 * @param s the piece, 1 to 5 digits
 * @param out receives the number
 * @return false for anything else.
 */
static bool num(span_t s, uint16_t *out)
{
    unsigned v = 0u;
    if (s.n == 0u || s.n > 5u) {
        return false;
    }
    for (size_t i = 0u; i < s.n; ++i) {
        if (s.p[i] < '0' || s.p[i] > '9') {
            return false;
        }
        v = v * 10u + (unsigned)(s.p[i] - '0');
    }
    *out = (uint16_t)v;
    return v <= UINT16_MAX;
}

/**
 * @brief Degrees with one decimal, or none, into tenths, 180.0° at most.
 * @param s the piece
 * @param out receives the tenths; not written on false
 * @return false for anything else.
 */
static bool deg(span_t s, int16_t *out)
{
    const bool neg = skip(&s, "-");
    uint16_t whole = 0u, tenth = 0u;
    if (s.n > 2u && s.p[s.n - 2u] == '.') {
        const span_t t = { s.p + s.n - 1u, 1u };
        if (!num(t, &tenth)) {
            return false;
        }
        s.n -= 2u;
    }
    if (!num(s, &whole) || whole > 180u) {
        return false;
    }
    const int v = whole * 10 + tenth;
    *out = (int16_t)(neg ? -v : v);
    return true;
}

/**
 * @brief A piece of printable ASCII as a text of @p size bytes.
 * @param s the piece
 * @param out receives it with its terminator; not written on false
 * @param size its room, bytes
 * @return false for one too long or with another character.
 */
static bool text_of(span_t s, char *out, size_t size)
{
    if (s.n >= size) {
        return false;
    }
    for (size_t i = 0u; i < s.n; ++i) {
        if (s.p[i] < ' ' || s.p[i] > '~') {
            return false;
        }
    }
    memcpy(out, s.p, s.n);
    out[s.n] = '\0';
    return true;
}

/**
 * @brief Whether @p n cells are all filled, into @p known, or all empty.
 * @param c the first of the cells
 * @param n how many
 * @param known receives true when all are filled
 * @return false for some filled.
 */
static bool together(const span_t *c, size_t n, bool *known)
{
    size_t have = 0u;
    for (size_t i = 0u; i < n; ++i) {
        have += (c[i].n > 0u) ? 1u : 0u;
    }
    *known = have == n;
    return have == 0u || have == n;
}

/**
 * @brief A whole number, or an empty cell for 0.
 * @param s the cell
 * @param out receives the number; left as it is by an empty one
 * @param known receives false for an empty one
 * @return false for anything else
 */
static bool num_or_none(span_t s, uint16_t *out, bool *known)
{
    *known = s.n > 0u;
    return !*known || num(s, out);
}

/**
 * @brief The goals' cells.
 * @param c the row's cells
 * @param w receives the goals and whether they are known
 * @return false for some of the 4 filled, or one out of its range
 */
static bool read_goals(const span_t *c, plane_row_t *w)
{
    int16_t up = 0, down = 0, tol = 0;
    uint16_t reserve = 0u;
    if (!together(&c[C_UP], 4u, &w->goals_known)) {
        return false;
    }
    if (!w->goals_known) {
        return true;
    }
    if (!deg(c[C_UP], &up) || !deg(c[C_DOWN], &down) || !deg(c[C_TOL], &tol)
        || !num(c[C_RESERVE], &reserve) || up < 0 || down < 0 || tol < 0
        || tol > UINT8_MAX || reserve > UINT8_MAX) {
        return false;
    }
    w->goals = (plane_goals_t){ { (uint16_t)up, (uint16_t)down },
                                (uint8_t)reserve, (uint8_t)tol, 0u };
    return plane_goals_check(&w->goals) == PLANE_OK;
}

/**
 * @brief The figures' cells.
 * @param c the row's cells
 * @param w receives the throws, the ends and the currents
 * @return false for half a pair, or a cell that does not read
 */
static bool read_figures(const span_t *c, plane_row_t *w)
{
    bool peak = false, bind = false;
    return together(&c[C_THROW_1], 2u, &w->throws)
           && (!w->throws || (deg(c[C_THROW_1], &w->throw_ddeg[0])
                              && deg(c[C_THROW_2], &w->throw_ddeg[1])))
           && together(&c[C_END_1], 2u, &w->ends)
           && (!w->ends || (num(c[C_END_1], &w->end_us[0])
                            && num(c[C_END_2], &w->end_us[1])))
           && word(c[C_BINDS], k_bound, WORDS(k_bound), &w->bound)
           && (w->bound != 0u) == w->ends
           && num_or_none(c[C_BIND_1], &w->bind_us[0], &bind)
           && num_or_none(c[C_BIND_2], &w->bind_us[1], &bind)
           && num_or_none(c[C_IDLE], &w->idle_ma, &w->idle)
           && num_or_none(c[C_PEAK], &w->peak_ma, &peak);
}

/**
 * @brief The cells of the servo as the run left it.
 * @param c the row's cells
 * @param i receives them
 * @return false for a cell that does not read, or one filled without a family
 */
static bool read_ident(const span_t *c, servo_ident_t *i)
{
    uint8_t family = 0u, yes = 0u;
    uint16_t drive = 0u;
    if (!word(c[C_FAMILY], k_maker, FAMILIES, &family)) {
        return false;
    }
    i->known = family != 0u;
    if (!i->known) {
        bool any = false;
        return together(&c[C_FAMILY], C_RUN - C_FAMILY, &any) && !any;
    }
    i->family = (uint8_t)(family - 1u);
    if (!text_of(c[C_MODEL], i->model, sizeof(i->model))
        || !text_of(c[C_SERIAL], i->unit, sizeof(i->unit))
        || !together(&c[C_VALUE_1], C_DRIVE - C_VALUE_1, &i->range)
        || !num(c[C_DRIVE], &drive) || drive > 2u) {
        return false;
    }
    i->drive = (uint8_t)drive;
    if (!i->range) {
        return true;
    }
    const bool ok = num(c[C_VALUE_1], &i->value[0])
                    && num(c[C_VALUE_2], &i->value[1])
                    && num(c[C_NEUTRAL], &i->pulse_dus[0])
                    && num(c[C_LOWER], &i->pulse_dus[1])
                    && num(c[C_UPPER], &i->pulse_dus[2])
                    && word(c[C_REVERSED], k_yes, WORDS(k_yes), &yes);
    i->reversion = yes != 0u;
    return ok;
}

/**
 * @brief The port's cell; without a plane the letter says the target.
 * @param r the reader; its plane, where it has one, names the target
 * @param c the cell
 * @param port receives the port, from 1; left as it is by an empty cell
 * @return false for another letter, or a port the target does not have
 */
static bool read_port(reader_t *r, span_t c, uint8_t *port)
{
    if (c.n == 0u) {
        return true;
    }
    if (c.n != 2u) {
        return false;
    }
    const bool node = c.p[0] == 'S';
    const unsigned top = r->p != NULL ? plane_ports(r->p)
                         : node       ? PLANE_NODE_PORTS
                                      : PLANE_BENCH_PORTS;
    if ((r->p != NULL ? c.p[0] != port_letter(r->p) : !node && c.p[0] != 'P')
        || c.p[1] < '1' || c.p[1] > (char)('0' + (int)top)) {
        return false;
    }
    if (!r->d->shape.known) {
        r->d->shape.target = (uint8_t)(node ? PLANE_ON_NODE : PLANE_ON_BENCH);
    }
    *port = (uint8_t)(c.p[1] - '0');
    return true;
}

/**
 * @brief The ports to be checked, as put_check() writes them.
 * @param r the reader
 * @param c the line's value: "none", or the ports with a space between
 * @param check receives bit i for port i + 1
 * @return false for anything else
 */
static bool read_check(reader_t *r, span_t c, uint16_t *check)
{
    if (is(c, "none")) {
        return true;
    }
    for (size_t i = 0u; i + 2u <= c.n; i += 3u) {
        uint8_t port = 0u;
        if (!read_port(r, (span_t){ c.p + i, 2u }, &port)
            || (i + 2u < c.n && c.p[i + 2u] != ' ')) {
            return false;
        }
        *check = (uint16_t)(*check | (1u << (port - 1u)));
    }
    return c.n % 3u == 2u;
}

/** @brief A piece up to the next space, which goes off its front with it.
 *  @param s The span.  @return The piece; empty at its end. */
static span_t next_word(span_t *s)
{
    span_t w = { s->p, 0u };
    while (w.n < s->n && w.p[w.n] != ' ') {
        ++w.n;
    }
    const size_t took = w.n + (w.n < s->n ? 1u : 0u);
    s->p += took;
    s->n -= took;
    return w;
}

/** @brief The plane as it was, as put_shape() writes it.  @param c The line's
 *         value.  @param s Receives it.  @return false for anything else. */
static bool read_shape(span_t c, plane_shape_t *s)
{
    const span_t type = next_word(&c);
    uint8_t t = 0u;
    while (t < PLANE_TYPE_COUNT && !is(type, plane_type_text((plane_type_t)t))) {
        ++t;
    }
    if (t == PLANE_TYPE_COUNT
        || !word(next_word(&c), k_target, WORDS(k_target), &s->target)) {
        return false;
    }
    s->type = t;
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        plane_range_t r;
        uint16_t v = 0u;
        if (!num(next_word(&c), &v)
            || (plane_ask((plane_type_t)t, (plane_ask_t)a, &r)
                && (v < r.min || v > r.max)) || v > UINT8_MAX) {
            return false;
        }
        s->count[a] = (uint8_t)v;
    }
    s->known = c.n == 0u;
    return s->known;
}

/** @brief An end's share, 0 to 99, as put_more() writes it.  @param c The
 *         cell.  @param pct Receives 1 + it; 0 for an empty one.
 *  @return false for anything else. */
static bool read_left(span_t c, uint8_t *pct)
{
    uint16_t v = 0u;
    if (c.n > 0u && (!num(c, &v) || v > 99u)) {
        return false;
    }
    *pct = (uint8_t)(c.n > 0u ? v + 1u : 0u);
    return true;
}

/** @brief The cells since format 2, and those of format 3 and 4.  @param c The row's
 *         cells, empty for those its format has not.
 *  @param w Receives them.  @return false for one out of its range. */
static bool read_more(const span_t *c, plane_row_t *w)
{
    uint8_t of = 0u, none = 0u;
    int16_t v = 0;
    bool have = false;
    w->line_unknown = is(c[C_LINE], LINE_UNKNOWN);
    w->line = c[C_LINE].n > 0u && !w->line_unknown;
    if ((w->line && !deg(c[C_LINE], &w->line_ddeg))
        || !num_or_none(c[C_TRAVEL], &w->travel_ms, &have)
        || !num_or_none(c[C_HOLD], &w->hold_ma, &have)
        || !num_or_none(c[C_FREE_1], &w->free_ma[0], &have)
        || !num_or_none(c[C_FREE_2], &w->free_ma[1], &have)
        || !word(c[C_WAY], k_way, WORDS(k_way), &w->way)
        || !word(c[C_OF], k_of, WORDS(k_of), &of)
        || (c[C_SUPPLY].n > 0u && !deg(c[C_SUPPLY], &v)) || v < 0
        || v > UINT8_MAX || !num_or_none(c[C_RESTORE_1], &w->restore[0], &have)
        || !num_or_none(c[C_RESTORE_2], &w->restore[1], &have)
        || !read_left(c[C_LEFT_1], &w->left_pct[0])
        || !read_left(c[C_LEFT_2], &w->left_pct[1])
        || !word(c[C_CENTER], k_center, WORDS(k_center), &w->center)
        || !num_or_none(c[C_CENTER_WAS], &w->center_was_dus, &have)
        || !word(c[C_ANGLES], k_angles, WORDS(k_angles), &none)) {
        return false;
    }
    w->own = of != 0u;
    w->no_angles = none != 0u;
    w->supply_dv = (uint8_t)v;
    return true;
}

/** @brief The cells of a row.  @param r The reader.
 *  @return How many the file's format has. */
static size_t cells_in(const reader_t *r)
{
    return r->format >= 4u   ? CELLS
           : r->format == 3u ? CELLS_3
           : r->format == 2u ? CELLS_2 : CELLS_1;
}

/** @brief The rows' head.  @param r The reader.
 *  @return The one of the file's format. */
static const char *head_of(const reader_t *r)
{
    return r->format >= 4u   ? COLUMNS
           : r->format == 3u ? COLUMNS_3
           : r->format == 2u ? COLUMNS_2 : COLUMNS_1;
}

/** @brief A line's cells.  @param line The line.  @param c Receives them,
 *  empty from the last one of the line on.
 *  @param want How many it has to have.  @return false for more or fewer than @p want. */
static bool cells_of(span_t line, span_t c[CELLS], size_t want)
{
    size_t n = 0u, from = 0u;
    for (size_t i = 0u; i <= line.n; ++i) {
        if (i < line.n && line.p[i] != ',') {
            continue;
        }
        const span_t cell = { line.p + from, i - from };
        from = i + 1u;
        if (n < want) {
            c[n++] = cell;
        } else if (cell.n > 0u) {
            return false;
        }
    }
    for (size_t i = n; i < CELLS; ++i) {
        /* One the file's format has not reads as an empty one. */
        c[i] = (span_t){ "", 0u };
    }
    return n == want;
}

/** @brief The number of lines before the rows' head: 5, and `plane` since
 *         format 2.  @param r The reader.  @return 5 or 6. */
static unsigned items_of(const reader_t *r)
{
    return r->format >= 2u ? 6u : 5u;
}

/**
 * @brief A position by its name, of any plane; PLANE_K_NONE for no name.
 * @param s the name
 * @return the position
 */
static plane_key_t any_key(span_t s)
{
    unsigned k = 0u;
    while (k < PLANE_KEYS && !is(s, plane_key_text((plane_key_t)k))) {
        ++k;
    }
    return k < PLANE_KEYS ? (plane_key_t)k : PLANE_K_NONE;
}

/**
 * @brief A position's row; one the plane no longer has is left out.
 * @param r the reader; the row goes into its batch
 * @param line the line
 * @return false when the file is refused
 */
static bool read_row(reader_t *r, span_t line)
{
    span_t c[CELLS];
    const bool more = r->format >= 2u;
    if (!need(r, cells_of(line, c, cells_in(r)),
              PLANE_FILE_ERR_MALFORMED)) {
        return false;
    }
    const plane_key_t key = any_key(c[C_POSITION]);
    if (key != PLANE_K_NONE && r->p != NULL && plane_pos(r->p, key) == NULL) {
        return true;
    }
    r->res.key = key;
    if (!need(r, key != PLANE_K_NONE, PLANE_FILE_ERR_KEY)
        || !need(r, !r->row[key], PLANE_FILE_ERR_TWICE)) {
        return false;
    }
    r->row[key] = true;
    plane_row_t *row = &r->d->row[key];
    servo_id_t id;
    char servo[CELL_SIZE];
    if (!text_of(c[C_SERVO], servo, sizeof(servo))
        || !servo_id_parse(servo, &id)
        || !text_of(c[C_RUN], row->run, sizeof(row->run))) {
        return need(r, false, PLANE_FILE_ERR_VALUE);
    }
    memcpy(row->servo, id.text, sizeof(row->servo));
    row->line_unknown = !more && c[C_THROW_1].n > 0u;
    return need(r, read_port(r, c[C_PORT], &row->port)
                       && word(c[C_STATE], k_state, WORDS(k_state), &row->state)
                       && num(c[C_REASON], &row->code) && read_goals(c, row)
                       && read_figures(c, row)
                       && word(c[C_MAKER], k_maker, WORDS(k_maker), &row->maker)
                       && read_ident(c, &row->ident)
                       && (!more || read_more(c, row)),
                PLANE_FILE_ERR_VALUE);
}

/**
 * @brief A line before the rows: batch, run, writes, pulses, check, plane
 *         and the head, in this order.
 * @param r the reader; its items says which line is due
 * @param line the line
 * @return false when the file is refused
 */
static bool read_item(reader_t *r, span_t line)
{
    static const char *const k_item[] = { "batch,", "run,", "writes,",
                                          "pulses,", "check,", "plane," };
    uint16_t v = 0u;
    uint8_t w = 0u;
    if (r->items == items_of(r)) {
        ++r->items;
        return need(r, is(bare(line), head_of(r)), PLANE_FILE_ERR_MISSING);
    }
    line = bare(line);
    if (!need(r, skip(&line, k_item[r->items]), PLANE_FILE_ERR_MISSING)) {
        return false;
    }
    bool ok = false;
    switch (r->items++) {
    case 0u:
        ok = num(line, &v) && v <= PLANE_BATCH_LAST;
        r->d->number = v;
        break;
    case 1u:
        ok = word(line, k_run, WORDS(k_run), &w) && w != 0u;
        r->d->run = w;
        break;
    case 2u:
        ok = word(line, k_yes, WORDS(k_yes), &w);
        r->d->writes = w != 0u;
        break;
    case 3u:
        ok = word(line, k_pulses, WORDS(k_pulses), &w);
        r->d->pulses = w;
        ok = ok && pulses_go(r->d);
        break;
    case 4u:
        ok = read_check(r, line, &r->d->check);
        break;
    default:
        ok = read_shape(line, &r->d->shape);
        break;
    }
    return need(r, ok, PLANE_FILE_ERR_VALUE);
}

/**
 * @brief Line 1: it names the file and its format.
 * @param r the reader; receives the format
 * @return false for another file, or a format this panel does not know
 */
static bool read_head(reader_t *r)
{
    span_t line = { NULL, 0u };
    uint16_t format = 0u;
    (void)skip(&r->rest, BOM);
    if (!next_line(r, &line) || !skip(&line, HEAD)) {
        r->res.line = 1u;
        return need(r, false, PLANE_FILE_ERR_NOT_PLANE);
    }
    const bool ok = num(bare(line), &format) && format != 0u;
    r->format = format;
    return need(r, ok, PLANE_FILE_ERR_VERSION)
           && need(r, format <= PLANE_BATCH_FORMAT, PLANE_FILE_ERR_NEWER);
}

/**
 * @brief The file's end: the line `end`, then the checksum, if any, and
 *         nothing else.
 * @param r the reader, its rest at the file's start
 * @return false without `end`, with a wrong checksum, or with more behind them
 */
static bool check_end(reader_t *r)
{
    span_t line = { NULL, 0u };
    uint32_t sum = 0u;
    bool end = false, summed = false;
    (void)skip(&r->rest, BOM);
    while (next_line(r, &line)) {
        if (!end) {
            sum = base_crc32_fast(sum, line.p, line.n);
            sum = base_crc32_fast(sum, "\n", 1u);
            end = is(bare(line), "end");
        } else if (bare(line).n > 0u) {
            char want[sizeof(SUM) + 8u];
            (void)snprintf(want, sizeof(want), SUM "%08lX",
                           (unsigned long)sum);
            if (!need(r, !summed && is(bare(line), want),
                      PLANE_FILE_ERR_CHECKSUM)) {
                return false;
            }
            summed = true;
        }
    }
    return need(r, end, PLANE_FILE_ERR_TRUNCATED);
}

/**
 * @brief The lines after the first, up to `end`.
 * @param r the reader, behind line 1
 * @return false when the file is refused
 */
static bool read_body(reader_t *r)
{
    span_t line = { NULL, 0u };
    while (next_line(r, &line) && !is(bare(line), "end")) {
        if (bare(line).n == 0u || line.p[0] == '#') {
            continue;
        }
        if (!((r->items <= items_of(r)) ? read_item(r, line) : read_row(r, line))) {
            return false;
        }
    }
    return need(r, r->items == items_of(r) + 1u, PLANE_FILE_ERR_MISSING);
}

plane_file_res_t plane_batch_parse(const char *text, size_t len,
                                   const plane_t *p, plane_batch_data_t *out)
{
    reader_t r;
    memset(&r, 0, sizeof(r));
    r.res.key = PLANE_K_NONE;
    r.res.group = PLANE_G_NONE;
    r.res.who = PLANE_K_NONE;
    if (text == NULL || out == NULL) {
        r.res.err = PLANE_FILE_ERR_ARG;
        return r.res;
    }
    memset(out, 0, sizeof(*out));
    if (len > PLANE_BATCH_MAX) {
        r.res.err = PLANE_FILE_ERR_OVERSIZED;
        return r.res;
    }
    r.p = p;
    r.d = out;
    r.rest = (span_t){ text, len };
    bool ok = read_head(&r);
    if (ok) {
        r.rest = (span_t){ text, len };
        r.res.line = 0u;
        ok = check_end(&r);
    }
    if (ok) {
        r.rest = (span_t){ text, len };
        r.res.line = 0u;
        ok = read_head(&r) && read_body(&r);
    }
    if (!ok) {
        memset(out, 0, sizeof(*out));
        return r.res;
    }
    r.res.line = 0u;
    return r.res;
}

/* ================================================ from one to the other */

bool plane_batch_carry_one(plane_row_t *to, const plane_batch_data_t *from,
                           const char *id)
{
    (void)snprintf(to->servo, sizeof(to->servo), "%s", id);
    for (unsigned f = 0u; f < PLANE_KEYS && id[0] != '\0'; ++f) {
        const plane_row_t *r = &from->row[f];
        if (strcmp(r->servo, id) == 0) {
            to->maker = r->maker;
            to->ident = r->ident;
            memcpy(to->restore, r->restore, sizeof(to->restore));
            return true;
        }
    }
    return false;
}

void plane_batch_then(const plane_batch_data_t *d, const plane_t *now,
                      plane_t *then)
{
    if (d == NULL || now == NULL || then == NULL) {
        return;
    }
    const plane_shape_t *s = &d->shape;
    (void)plane_init(then, (plane_type_t)(s->known ? s->type : now->type));
    memcpy(then->count, s->known ? s->count : now->count,
           sizeof(then->count));
    then->target = s->target;
    then->run = d->run;
    then->batch = d->number;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_row_t *r = &d->row[k];
        plane_pos_t *pos = &then->pos[k];
        memcpy(pos->servo, r->servo, sizeof(pos->servo));
        memcpy(pos->run, r->run, sizeof(pos->run));
        pos->port = r->port;
        pos->state = r->state;
        if (r->servo[0] != '\0'
            && strcmp(r->servo, now->pos[k].servo) == 0) {
            memcpy(pos->name, now->pos[k].name, sizeof(pos->name));
        }
    }
}

bool plane_batch_goals_stand(const plane_t *p, plane_key_t key,
                             const plane_row_t *r)
{
    plane_goals_t g;
    return p != NULL && r != NULL && r->goals_known
           && plane_goals(p, plane_group(key), &g)
           && g.throw_ddeg[0] == r->goals.throw_ddeg[0]
           && g.throw_ddeg[1] == r->goals.throw_ddeg[1]
           && g.reserve_pct == r->goals.reserve_pct
           && g.tol_ddeg == r->goals.tol_ddeg;
}

unsigned plane_batch_catch_up(plane_t *p, const plane_batch_data_t *d)
{
    unsigned n = 0u;
    if (p == NULL || d == NULL || d->run != p->run || d->number != p->batch) {
        return 0u;
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_list(p, keys);
    for (size_t i = 0u; i < k; ++i) {
        const plane_row_t *r = &d->row[keys[i]];
        const plane_pos_t *pos = &p->pos[keys[i]];
        if (pos->servo[0] == '\0' || strcmp(r->servo, pos->servo) != 0
            || (pos->state == (uint8_t)PLANE_OPEN)
                   == (r->state == (uint8_t)PLANE_OPEN)) {
            continue;
        }
        if (r->state == (uint8_t)PLANE_OPEN) {
            if (p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                && pos->state == (uint8_t)PLANE_PASSED) {
                (void)plane_set_learned(p, keys[i], NULL);
            }
            n += (plane_set_result(p, keys[i], PLANE_OPEN, NULL) == PLANE_OK)
                     ? 1u : 0u;
            continue;
        }
        const bool ended = r->state != (uint8_t)PLANE_SKIPPED;
        if (ended && p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
            && !plane_batch_goals_stand(p, keys[i], r)) {
            continue;               /* new goals opened it since */
        }
        n += (plane_set_result(p, keys[i], (plane_state_t)r->state,
                               ended ? r->run : NULL) == PLANE_OK)
                 ? 1u : 0u;
    }
    return n;
}

void plane_batch_plug_at(plane_batch_data_t *d, const plane_t *p,
                         plane_key_t key, unsigned port)
{
    if (d == NULL || p == NULL || key >= PLANE_KEYS || port == 0u
        || port > PLANE_NODE_PORTS) {
        return;
    }
    const uint16_t bit = (uint16_t)(1u << (port - 1u));
    const unsigned own = p->pos[key].port;
    d->row[key].port = (uint8_t)port;
    d->check = (uint16_t)((own == port) ? d->check & ~(unsigned)bit
                                        : d->check | bit);
    if (own != PLANE_PORT_NONE && own != port) {
        d->check = (uint16_t)(d->check | (1u << (own - 1u)));
    }
}

bool plane_batch_plug_opens(plane_batch_data_t *d, const plane_t *p,
                            plane_key_t key, unsigned port)
{
    if (d == NULL || p == NULL || key >= PLANE_KEYS || port == 0u
        || port > PLANE_NODE_PORTS) {
        return false;
    }
    const uint16_t was = d->check;
    const unsigned own = p->pos[key].port;
    d->check = (uint16_t)(was | (1u << (port - 1u))
                          | (own != PLANE_PORT_NONE ? 1u << (own - 1u) : 0u));
    return d->check != was;
}

void plane_batch_as_drawn(plane_batch_data_t *d, const plane_t *p,
                          uint16_t ports)
{
    if (d == NULL || p == NULL) {
        return;
    }
    d->check = (uint16_t)(d->check & ~(unsigned)ports);
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        plane_row_t *r = &d->row[k];
        if (r->port != 0u && (ports & (1u << (r->port - 1u))) != 0u) {
            r->port = strcmp(r->servo, p->pos[k].servo) == 0
                          ? p->pos[k].port : 0u;
        }
    }
}

uint16_t plane_batch_replugged(const plane_t *p, const plane_batch_data_t *d)
{
    uint16_t at = (d != NULL) ? d->check : 0u;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = (p != NULL && d != NULL) ? plane_list(p, keys) : 0u;
    for (size_t i = 0u; i < n; ++i) {
        /* Its port had another servo than the plane has now.  Where the
         * plane's own ones were plugged in, `check` holds. */
        const plane_row_t *r = &d->row[keys[i]];
        if (r->port != 0u && strcmp(r->servo, p->pos[keys[i]].servo) != 0) {
            at = (uint16_t)(at | (1u << (r->port - 1u)));
        }
    }
    return at;
}
