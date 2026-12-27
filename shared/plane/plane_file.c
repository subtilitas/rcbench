/**
 * @file
 * @brief A plane's file: the path, the writer and the reader.  See
 *        plane_file.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_file.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "base_crc32.h"

_Static_assert(PLANE_PATH_SIZE + FM_NEW_SUFFIX_LEN <= FM_PATH_SIZE,
               "a plane's path, and the one a save writes first, fit");

/** @brief The header without the format. */
#define HEAD "rcbench plane, format "
/** @brief The head of the positions' table. */
#define COLUMNS "position,name,servo,port,supply_v,axis,sign,at_1000us," \
                "state,run"
/** @brief The head of the groups' table. */
#define GROUPS "group,up_left_deg,down_right_deg,reserve_pct," \
               "tolerance_deg,length_mm"
/** @brief The checksum's line without its digits. */
#define SUM "checksum,"
/** @brief Hex digits of the checksum. */
#define SUM_DIGITS 8u
/** @brief The UTF-8 byte order mark. */
#define BOM "\xEF\xBB\xBF"
/** @brief Cells of a position's row. */
#define CELLS 10u
/** @brief Cells of a group's row. */
#define GROUP_CELLS 6u
/** @brief Room for a cell and its terminator: the longest one taken is a
 *         servo's id, SERVO_ID_MAX, or a node's name. */
#define CELL_SIZE 32u

/** @brief The types' words, by plane_type_t. */
static const char *const k_types[PLANE_TYPE_COUNT] = {
    "glider", "aerobatics", "motor", "delta", "helicopter", "servos",
};
/** @brief The counts' words, by plane_ask_t. */
static const char *const k_asks[PLANE_ASK_COUNT] = {
    "ailerons", "flaps", "airbrakes", "tail", "elevators", "rudders",
    "elevons", "swash", "tail_rotor", "servos", "others",
};
/** @brief The tails' words, by plane_tail_t. */
static const char *const k_tails[] = { "cross", "t", "v" };
/** @brief The targets' words, by plane_target_t. */
static const char *const k_targets[] = { "bench", "node" };
/** @brief The axes' words, by plane_learned_t's axis. */
static const char *const k_axes[] = { "x", "y" };
/** @brief The signs' words, by plane_learned_t's neg. */
static const char *const k_signs[] = { "+", "-" };
/** @brief The throws' words, by plane_learned_t's at_1000us. */
static const char *const k_throws[] = { "up", "down" };
/** @brief The results' words, by plane_state_t. */
static const char *const k_states[PLANE_STATE_COUNT] = {
    "open", "passed", "failed", "skipped", "free", "binds",
};

/** @brief The kinds of run, by plane_run_t. */
static const char *const k_runs[PLANE_RUN_COUNT] = {
    "none", "rudder_auto", "limit_run", "test",
};

/** @brief How many words a table holds. */
#define WORDS(t) (sizeof(t) / sizeof((t)[0]))

_Static_assert(PLANE_DIR_SIZE <= CARD_PLANE_DIR_MAX,
               "LOGS lists every plane's folder");

const char *plane_type_text(plane_type_t type)
{
    return ((unsigned)type < PLANE_TYPE_COUNT) ? k_types[type] : "";
}

/* ================================================================== path */

fm_name_t plane_dir(char *out, size_t n, const char *name)
{
    if (out == NULL || n == 0u) {
        return FM_NAME_LONG;
    }
    fm_name_t e = fm_name_check(name);
    for (const char *c = name; e == FM_NAME_OK && *c != '\0'; ++c) {
        if (c[0] == '~' && c[1] >= '0' && c[1] <= '9') {
            e = FM_NAME_CHAR;
        }
    }
    if (e != FM_NAME_OK) {
        out[0] = '\0';
        return e;
    }
    const int k = snprintf(out, n, "%s/%s", CARD_PLANES, name);
    if (k < 0 || (size_t)k >= n) {
        out[0] = '\0';
        return FM_NAME_LONG;
    }
    return FM_NAME_OK;
}

fm_name_t plane_path(char *out, size_t n, const char *name)
{
    const fm_name_t e = plane_dir(out, n, name);
    if (e != FM_NAME_OK) {
        return e;
    }
    const size_t at = strlen(out);
    if (n - at < sizeof("/" PLANE_FILE_NAME)) {
        out[0] = '\0';
        return FM_NAME_LONG;
    }
    memcpy(out + at, "/" PLANE_FILE_NAME, sizeof("/" PLANE_FILE_NAME));
    return FM_NAME_OK;
}

/* =============================================================== writing */

/** @brief The text being written. */
typedef struct {
    char  *out;   /**< the buffer                       */
    size_t cap;   /**< its bytes                        */
    size_t len;   /**< bytes written                    */
    bool   full;  /**< something did not fit            */
} writer_t;

/**
 * @brief Append text.
 * @param w   The text.
 * @param fmt As printf's.
 */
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
    if (k < 0 || (size_t)k >= w->cap - w->len) {
        w->full = true;
        return;
    }
    w->len += (size_t)k;
}

/**
 * @brief Append the row of one group.
 * @param w     The text.
 * @param p     The plane.
 * @param group The group; the plane has it.
 */
static void put_group(writer_t *w, const plane_t *p, plane_group_t group)
{
    plane_goals_t g;
    put(w, "%s,", plane_group_text(group));
    if (!plane_goals(p, group, &g)) {
        put(w, ",,,,\n");
        return;
    }
    put(w, "%u.%u,%u.%u,%u,%u.%u,", g.throw_ddeg[0] / 10u,
        g.throw_ddeg[0] % 10u, g.throw_ddeg[1] / 10u, g.throw_ddeg[1] % 10u,
        (unsigned)g.reserve_pct, g.tol_ddeg / 10u, g.tol_ddeg % 10u);
    if (g.length_mm != 0u) {
        put(w, "%u", (unsigned)g.length_mm);
    }
    put(w, "\n");
}

/**
 * @brief Append the row of one position.
 * @param w   The text.
 * @param p   The plane.
 * @param key The position; the plane has it.
 */
static void put_row(writer_t *w, const plane_t *p, plane_key_t key)
{
    const plane_pos_t *s = &p->pos[key];
    put(w, "%s,%s,%s,", plane_key_text(key), s->name, s->servo);
    if (s->port != PLANE_PORT_NONE) {
        put(w, "%c%u", (p->target == (uint8_t)PLANE_ON_NODE) ? 'S' : 'P',
            (unsigned)s->port);
    }
    put(w, ",");
    if (s->supply_dv != 0u) {
        put(w, "%u.%u", s->supply_dv / 10u, s->supply_dv % 10u);
    }
    if (s->learned.known) {
        put(w, ",%s,%s,%s", k_axes[s->learned.axis],
            k_signs[s->learned.neg ? 1 : 0], k_throws[s->learned.at_1000us]);
    } else {
        put(w, ",,,");
    }
    put(w, ",%s,%s\n", k_states[s->state], s->run);
}

size_t plane_file_format(const plane_t *p, char *out, size_t cap)
{
    if (out == NULL || cap == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (p == NULL) {
        return 0u;
    }
    writer_t w = { out, cap, 0u, false };
    put(&w, HEAD "%u\n", PLANE_FORMAT);
    put(&w, "# The goals of a group hold for all its surfaces, left and right.\n"
            "# up_left_deg: up, on a rudder to the left; the angle is "
            "positive there.\n"
            "# at_1000us: the throw a pulse of 1000us gives, up or down.\n"
            "# After an edit by hand delete the line checksum.\n");
    put(&w, "type,%s\ntarget,%s\n", k_types[p->type], k_targets[p->target]);
    if (p->target == (uint8_t)PLANE_ON_NODE) {
        put(&w, "node_address,%s\nnode_name,%s\n", p->node_addr,
            p->node_name);
    }
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        if (!plane_ask((plane_type_t)p->type, (plane_ask_t)a, NULL)) {
            continue;
        }
        if (a == (unsigned)PLANE_ASK_TAIL) {
            put(&w, "%s,%s\n", k_asks[a], k_tails[p->count[a]]);
        } else {
            put(&w, "%s,%u\n", k_asks[a], (unsigned)p->count[a]);
        }
    }
    if (p->run == (uint8_t)PLANE_RUN_NONE) {
        put(&w, "run,none\nbatch,none\n");
    } else {
        put(&w, "run,%s\nbatch,%03u\n", k_runs[p->run], (unsigned)p->batch);
    }
    put(&w, GROUPS "\n");
    plane_group_t groups[PLANE_GROUPS_MAX];
    size_t n = plane_groups(p, groups);
    for (size_t i = 0u; i < n; ++i) {
        put_group(&w, p, groups[i]);
    }
    put(&w, COLUMNS "\n");
    plane_key_t keys[PLANE_SHOWN_MAX];
    n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        put_row(&w, p, keys[i]);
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
    span_t           rest;     /**< the bytes after the line            */
    plane_file_res_t res;      /**< the answer so far, with the line    */
    plane_t         *w;        /**< the plane read into                 */
    bool             type;     /**< `type` stood                        */
    bool             target;   /**< `target` stood                      */
    bool             node;     /**< its value is node                   */
    bool             addr;     /**< `node_address` stood                */
    bool             name;     /**< `node_name` stood                   */
    bool             run;      /**< `run` stood                         */
    bool             batch;    /**< `batch` stood                       */
    uint8_t          kind;     /**< the value of `run`, a plane_run_t   */
    bool             asked[PLANE_ASK_COUNT]; /**< the counts that stood */
    bool             group[PLANE_GROUPS];    /**< the groups that stood */
    bool             row[PLANE_KEYS];        /**< the positions that stood */
} reader_t;

/**
 * @brief Take the next line, without its LF or CR LF.
 * @param r    The reader; its line number goes up by one.
 * @param line Receives the line.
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
 * @brief Whether a piece is a text.
 * @param s    The piece.
 * @param text The text.
 * @return true when all of it is.
 */
static bool is(span_t s, const char *text)
{
    const size_t n = strlen(text);
    return s.n == n && memcmp(s.p, text, n) == 0;
}

/**
 * @brief A line without the commas at its end: a spreadsheet fills every
 *        line up to the cells of the longest one.
 * @param s The line.
 * @return The line up to its last other character.
 */
static span_t bare(span_t s)
{
    while (s.n > 0u && s.p[s.n - 1u] == ',') {
        --s.n;
    }
    return s;
}

/**
 * @brief Take a text off the front of a piece.
 * @param s    The piece.
 * @param text The text.
 * @return false, with the piece as it was, when it does not start with it.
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
 * @brief The place of a word in a table.
 * @param s     The word.
 * @param words The table.
 * @param n     Its words.
 * @return The place; -1 for another word.
 */
static int word_of(span_t s, const char *const *words, size_t n)
{
    for (size_t i = 0u; i < n; ++i) {
        if (is(s, words[i])) {
            return (int)i;
        }
    }
    return -1;
}

/**
 * @brief Read a whole number of 1 to 3 digits.
 * @param s   The digits.
 * @param out Receives it.
 * @return false for anything else.
 */
static bool number(span_t s, unsigned *out)
{
    unsigned v = 0u;
    if (s.n == 0u || s.n > 3u) {
        return false;
    }
    for (size_t i = 0u; i < s.n; ++i) {
        if (s.p[i] < '0' || s.p[i] > '9') {
            return false;
        }
        v = v * 10u + (unsigned)(s.p[i] - '0');
    }
    *out = v;
    return true;
}

/**
 * @brief Read a number with at most one decimal: "20" and "20.0" are 200.
 * @param s   The text.
 * @param out Receives it in tenths.
 * @return false for anything else.
 */
static bool tenths(span_t s, unsigned *out)
{
    unsigned whole = 0u;
    unsigned tenth = 0u;
    span_t head = s;
    const char *dot = (s.n > 0u) ? memchr(s.p, '.', s.n) : NULL;
    if (dot != NULL) {
        head.n = (size_t)(dot - s.p);
        const span_t tail = { dot + 1, s.n - head.n - 1u };
        if (tail.n != 1u || !number(tail, &tenth)) {
            return false;
        }
    }
    if (!number(head, &whole)) {
        return false;
    }
    *out = whole * 10u + tenth;
    return true;
}

/**
 * @brief A piece as a terminated text.
 * @param s   The piece.
 * @param out Receives it.
 * @return false for one longer than CELL_SIZE - 1 or with a NUL in it.
 */
static bool text_of(span_t s, char out[CELL_SIZE])
{
    if (s.n >= CELL_SIZE || memchr(s.p, '\0', s.n) != NULL) {
        return false;
    }
    memcpy(out, s.p, s.n);
    out[s.n] = '\0';
    return true;
}

/**
 * @brief Refuse the file at the line the reader is at.
 * @param r   The reader.
 * @param err Why.
 * @return always false, for the caller to return.
 */
static bool refuse(reader_t *r, plane_file_err_t err)
{
    r->res.err = err;
    return false;
}

/**
 * @brief Refuse the file at the line the reader is at unless @p ok.
 * @param r   The reader.
 * @param ok  Whether the line holds.
 * @param err Why not.
 * @return @p ok.
 */
static bool need(reader_t *r, bool ok, plane_file_err_t err)
{
    if (!ok) {
        r->res.err = err;
    }
    return ok;
}

/**
 * @brief Take an answer of plane.h.
 * @param r The reader.
 * @param e The answer.
 * @return true for PLANE_OK; else the file is refused.
 */
static bool rule(reader_t *r, plane_err_t e)
{
    if (e == PLANE_OK) {
        return true;
    }
    r->res.rule = e;
    return refuse(r, PLANE_FILE_ERR_RULE);
}

/**
 * @brief Read line 1.
 * @param r The reader, at the start of the file.
 * @return false when refused.
 */
static bool read_head(reader_t *r)
{
    span_t line = { NULL, 0u };
    unsigned format = 0u;
    (void)skip(&r->rest, BOM);
    if (!next_line(r, &line)) {
        r->res.line = 1u;
        return refuse(r, PLANE_FILE_ERR_NOT_PLANE);
    }
    if (!skip(&line, HEAD)) {
        return refuse(r, PLANE_FILE_ERR_NOT_PLANE);
    }
    if (!number(bare(line), &format) || format == 0u) {
        return refuse(r, PLANE_FILE_ERR_VERSION);
    }
    return need(r, format <= PLANE_FORMAT, PLANE_FILE_ERR_NEWER);
}

/**
 * @brief Whether a line is the checksum's with the digits of @p sum.
 * @param line The line.
 * @param sum  The sum of the lines before it.
 * @return true when it fits.
 */
static bool sum_fits(span_t line, uint32_t sum)
{
    char want[sizeof(SUM) + SUM_DIGITS];
    (void)snprintf(want, sizeof(want), SUM "%08lX", (unsigned long)sum);
    return is(line, want);
}

/**
 * @brief Hold the file's end: the line `end`, then the checksum, if any,
 *        and nothing else.
 * @param r The reader, at the start of the file; at its end afterwards.
 * @return false when refused.
 */
static bool check_end(reader_t *r)
{
    span_t line = { NULL, 0u };
    uint32_t sum = 0u;
    bool end = false;
    bool summed = false;
    (void)skip(&r->rest, BOM);
    while (next_line(r, &line)) {
        if (!end) {
            sum = base_crc32_fast(sum, line.p, line.n);
            sum = base_crc32_fast(sum, "\n", 1u);
            end = is(bare(line), "end");
        } else if (bare(line).n > 0u) {
            if (summed || !sum_fits(bare(line), sum)) {
                return refuse(r, PLANE_FILE_ERR_CHECKSUM);
            }
            summed = true;
        }
    }
    return need(r, end, PLANE_FILE_ERR_TRUNCATED);
}

/**
 * @brief Take a first cell that stands once at most.
 * @param r    The reader.
 * @param seen Whether it stood; set.
 * @return false when it stood before.
 */
static bool once(reader_t *r, bool *seen)
{
    if (*seen) {
        return refuse(r, PLANE_FILE_ERR_TWICE);
    }
    *seen = true;
    return true;
}

/**
 * @brief Read the line `type`.
 * @param r     The reader.
 * @param value The second cell.
 * @return false when refused.
 */
static bool read_type(reader_t *r, span_t value)
{
    if (!once(r, &r->type)) {
        return false;
    }
    const int t = word_of(value, k_types, WORDS(k_types));
    if (t < 0) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_init(r->w, (plane_type_t)t));
}

/**
 * @brief Read the line `target`, `node_address` or `node_name`.
 * @param r     The reader.
 * @param key   The first cell.
 * @param value The second cell.
 * @return false when refused; PLANE_FILE_ERR_KEY for another first cell.
 */
static bool read_target(reader_t *r, span_t key, span_t value)
{
    char text[CELL_SIZE];
    if (is(key, "target")) {
        const int t = word_of(value, k_targets, WORDS(k_targets));
        if (!once(r, &r->target)) {
            return false;
        }
        r->node = t == (int)PLANE_ON_NODE;
        return need(r, t >= 0, PLANE_FILE_ERR_VALUE);
    }
    const bool addr = is(key, "node_address");
    if ((!addr && !is(key, "node_name")) || !r->node) {
        return refuse(r, PLANE_FILE_ERR_KEY);
    }
    if (!once(r, addr ? &r->addr : &r->name)) {
        return false;
    }
    if (!r->addr) {
        return refuse(r, PLANE_FILE_ERR_MISSING);
    }
    if (!text_of(value, text)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, addr ? plane_set_node(r->w, text, "")
                        : plane_set_node(r->w, r->w->node_addr, text));
}

/**
 * @brief Read the line `run` or `batch`.
 * @param r     The reader.
 * @param first Whether it is `run`.
 * @param value The second cell.
 * @return false when refused.
 */
static bool read_batch(reader_t *r, bool first, span_t value)
{
    if (!once(r, first ? &r->run : &r->batch)) {
        return false;
    }
    if (first) {
        const int k = word_of(value, k_runs, WORDS(k_runs));
        r->kind = (uint8_t)((k < 0) ? 0 : k);
        return need(r, k >= 0, PLANE_FILE_ERR_VALUE);
    }
    if (!r->run) {
        return refuse(r, PLANE_FILE_ERR_MISSING);
    }
    if (r->kind == (uint8_t)PLANE_RUN_NONE) {
        return need(r, is(value, k_runs[PLANE_RUN_NONE]),
                    PLANE_FILE_ERR_VALUE);
    }
    unsigned n = 0u;
    if (!number(value, &n)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_start_batch(r->w, (plane_run_t)r->kind, n));
}

/**
 * @brief Read a line before the groups: a first cell and its value.
 * @param r    The reader.
 * @param line The line.
 * @return false when refused.
 */
static bool read_item(reader_t *r, span_t line)
{
    const char *comma = (line.n > 0u) ? memchr(line.p, ',', line.n) : NULL;
    if (comma == NULL) {
        return refuse(r, PLANE_FILE_ERR_MALFORMED);
    }
    const span_t key = { line.p, (size_t)(comma - line.p) };
    const span_t value = bare((span_t){ comma + 1, line.n - key.n - 1u });
    if (value.n > 0u && memchr(value.p, ',', value.n) != NULL) {
        return refuse(r, PLANE_FILE_ERR_MALFORMED);
    }
    if (is(key, "type")) {
        return read_type(r, value);
    }
    if (!r->type) {
        return refuse(r, PLANE_FILE_ERR_MISSING);
    }
    if (is(key, "run") || is(key, "batch")) {
        return read_batch(r, is(key, "run"), value);
    }
    const int a = word_of(key, k_asks, WORDS(k_asks));
    if (a < 0) {
        return read_target(r, key, value);
    }
    if (!plane_ask((plane_type_t)r->w->type, (plane_ask_t)a, NULL)) {
        return refuse(r, PLANE_FILE_ERR_KEY);
    }
    if (!once(r, &r->asked[a])) {
        return false;
    }
    unsigned v = 0u;
    if (a == (int)PLANE_ASK_TAIL) {
        const int t = word_of(value, k_tails, WORDS(k_tails));
        if (t < 0) {
            return refuse(r, PLANE_FILE_ERR_VALUE);
        }
        v = (unsigned)t;
    } else if (!number(value, &v)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_set_count(r->w, (plane_ask_t)a, v));
}

/**
 * @brief Whether every line that stands before the groups stood.
 * @param r The reader, at the head of the groups.
 * @return false when refused.
 */
static bool items_whole(reader_t *r)
{
    bool whole = r->type && r->target && r->batch
                 && (!r->node || (r->addr && r->name));
    for (unsigned a = 0u; whole && a < PLANE_ASK_COUNT; ++a) {
        whole = r->asked[a] || !plane_ask((plane_type_t)r->w->type,
                                          (plane_ask_t)a, NULL);
    }
    return need(r, whole, PLANE_FILE_ERR_MISSING);
}

/**
 * @brief Whether cells are filled or empty together.
 * @param c      The cells.
 * @param n      How many.
 * @param filled Receives which of the two.
 * @return false for some filled and some empty.
 */
static bool together(const span_t *c, size_t n, bool *filled)
{
    *filled = c[0].n > 0u;
    for (size_t i = 1u; i < n; ++i) {
        if ((c[i].n > 0u) != *filled) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Read a position's servo and port.
 * @param r The reader; its key is the position's.
 * @param c The cells servo and port.
 * @return false when refused.
 */
static bool read_wiring(reader_t *r, const span_t c[2])
{
    char id[CELL_SIZE];
    unsigned port = PLANE_PORT_NONE;
    if (!text_of(c[0], id)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    if (!rule(r, plane_set_servo(r->w, r->res.key, id, &r->res.who))) {
        return false;
    }
    span_t digits = c[1];
    if (digits.n > 0u
        && (!skip(&digits, r->node ? "S" : "P") || digits.n != 1u
            || !number(digits, &port) || port == PLANE_PORT_NONE)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_set_port(r->w, r->res.key, port, &r->res.who));
}

/**
 * @brief Read a position's supply.
 * @param r    The reader; its key is the position's.
 * @param cell The cell.
 * @return false when refused.
 */
static bool read_supply(reader_t *r, span_t cell)
{
    unsigned dv = 0u;
    /* 0 stands for none in plane.h and is an empty cell here. */
    if (cell.n > 0u && (!tenths(cell, &dv) || dv == 0u)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_set_supply(r->w, r->res.key, dv));
}

/**
 * @brief Read a position's name.
 * @param r    The reader; its key is the position's.
 * @param cell The cell.
 * @return false when refused.
 */
static bool read_name(reader_t *r, span_t cell)
{
    char name[CELL_SIZE];
    if (!text_of(cell, name)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_set_name(r->w, r->res.key, name));
}

/**
 * @brief Read a group's goals.
 * @param r The reader; its group is the row's.
 * @param c The 5 cells: both throws, the reserve, the tolerance, the length.
 * @return false when refused.
 */
static bool read_goals(reader_t *r, const span_t c[5])
{
    bool filled = false;
    unsigned v[4];
    unsigned mm = 0u;
    if (!together(c, 4u, &filled) || (!filled && c[4].n > 0u)) {
        return refuse(r, PLANE_FILE_ERR_MALFORMED);
    }
    if (!filled) {
        return true;
    }
    if (!tenths(c[0], &v[0]) || !tenths(c[1], &v[1]) || !number(c[2], &v[2])
        || !tenths(c[3], &v[3])
        || (c[4].n > 0u && (!number(c[4], &mm) || mm == 0u))) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    /* The members are narrower than the numbers: a value past the member's
     * type is past its range too, and stays so. */
    const plane_goals_t g = {
        { (uint16_t)v[0], (uint16_t)v[1] },
        (uint8_t)((v[2] > UINT8_MAX) ? UINT8_MAX : v[2]),
        (uint8_t)((v[3] > UINT8_MAX) ? UINT8_MAX : v[3]),
        (uint16_t)mm,
    };
    return rule(r, plane_set_goals(r->w, r->res.group, &g));
}

/**
 * @brief Read a position's directions.
 * @param r The reader; its key is the position's.
 * @param c The 3 cells: axis, sign and the throw at 1000us.
 * @return false when refused.
 */
static bool read_learned(reader_t *r, const span_t c[3])
{
    bool filled = false;
    if (!together(c, 3u, &filled)) {
        return refuse(r, PLANE_FILE_ERR_MALFORMED);
    }
    if (!filled) {
        return true;
    }
    const int axis = word_of(c[0], k_axes, WORDS(k_axes));
    const int sign = word_of(c[1], k_signs, WORDS(k_signs));
    const int at = word_of(c[2], k_throws, WORDS(k_throws));
    if (axis < 0 || sign < 0 || at < 0) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    const plane_learned_t l = { true, (uint8_t)axis, sign == 1, (uint8_t)at };
    return rule(r, plane_set_learned(r->w, r->res.key, &l));
}

/**
 * @brief Read a position's result.
 * @param r The reader; its key is the position's.
 * @param c The cells state and run.
 * @return false when refused.
 */
static bool read_result(reader_t *r, const span_t c[2])
{
    char run[CELL_SIZE];
    const int state = word_of(c[0], k_states, WORDS(k_states));
    if (state < 0 || !text_of(c[1], run)) {
        return refuse(r, PLANE_FILE_ERR_VALUE);
    }
    return rule(r, plane_set_result(r->w, r->res.key, (plane_state_t)state,
                                    run));
}

/**
 * @brief Take a row apart.
 * @param r    The reader.
 * @param line The row.
 * @param c    Receives the cells.
 * @param want How many a row has; empty ones behind them are left out.
 * @return false when refused.
 */
static bool cells_of(reader_t *r, span_t line, span_t *c, size_t want)
{
    size_t n = 0u;
    size_t from = 0u;
    for (size_t i = 0u; i <= line.n; ++i) {
        if (i < line.n && line.p[i] != ',') {
            continue;
        }
        const span_t cell = { line.p + from, i - from };
        from = i + 1u;
        if (n < want) {
            c[n++] = cell;
        } else if (cell.n > 0u) {
            return refuse(r, PLANE_FILE_ERR_MALFORMED);
        }
    }
    return need(r, n == want, PLANE_FILE_ERR_MALFORMED);
}

/**
 * @brief Whether the plane has a group.
 * @param p     The plane.
 * @param group The group.
 * @return true when the plane has a group.
 */
static bool in_plane(const plane_t *p, plane_group_t group)
{
    plane_group_t list[PLANE_GROUPS_MAX];
    const size_t n = plane_groups(p, list);
    for (size_t i = 0u; i < n; ++i) {
        if (list[i] == group) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Read a group's row.
 * @param r    The reader.
 * @param line The line.
 * @return false when refused.
 */
static bool read_group(reader_t *r, span_t line)
{
    span_t c[GROUP_CELLS] = { { NULL, 0u } };
    if (!cells_of(r, line, c, GROUP_CELLS)) {
        return false;
    }
    unsigned g = 0u;
    while (g < PLANE_GROUPS && !is(c[0], plane_group_text((plane_group_t)g))) {
        ++g;
    }
    if (!in_plane(r->w, (plane_group_t)g)) {
        return refuse(r, PLANE_FILE_ERR_KEY);
    }
    r->res.group = (plane_group_t)g;
    if (!once(r, &r->group[g]) || !read_goals(r, &c[1])) {
        return false;
    }
    r->res.group = PLANE_G_NONE;
    return true;
}

/**
 * @brief Whether every group of the plane had its row.
 * @param r The reader, at the head of the positions.
 * @return false when refused, with the first one missing as group.
 */
static bool groups_whole(reader_t *r)
{
    for (unsigned g = 0u; g < PLANE_GROUPS; ++g) {
        if (!r->group[g] && in_plane(r->w, (plane_group_t)g)) {
            r->res.group = (plane_group_t)g;
            return refuse(r, PLANE_FILE_ERR_MISSING);
        }
    }
    return true;
}

/**
 * @brief Read a position's row.
 * @param r    The reader.
 * @param line The line.
 * @return false when refused.
 */
static bool read_row(reader_t *r, span_t line)
{
    span_t c[CELLS] = { { NULL, 0u } };
    if (!cells_of(r, line, c, CELLS)) {
        return false;
    }
    unsigned k = 0u;
    while (k < PLANE_KEYS && !is(c[0], plane_key_text((plane_key_t)k))) {
        ++k;
    }
    if (plane_pos(r->w, (plane_key_t)k) == NULL) {
        return refuse(r, PLANE_FILE_ERR_KEY);
    }
    r->res.key = (plane_key_t)k;
    const bool ok = once(r, &r->row[k]) && read_name(r, c[1])
                    && read_wiring(r, &c[2]) && read_supply(r, c[4])
                    && read_learned(r, &c[5]) && read_result(r, &c[8]);
    if (ok) {
        r->res.key = PLANE_K_NONE;
    }
    return ok;
}

/**
 * @brief Whether every position of the plane had its row.
 * @param r The reader, at the line `end`.
 * @return false when refused, with the first one missing as key.
 */
static bool rows_whole(reader_t *r)
{
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        if (!r->row[k] && plane_pos(r->w, (plane_key_t)k) != NULL) {
            r->res.key = (plane_key_t)k;
            return refuse(r, PLANE_FILE_ERR_MISSING);
        }
    }
    return true;
}

/** @brief The part of the file a line stands in. */
typedef enum {
    IN_ITEMS = 0,   /**< before the groups     */
    IN_GROUPS,      /**< the groups            */
    IN_ROWS,        /**< the positions         */
} part_t;

/**
 * @brief Read one line that is neither empty nor a comment nor `end`.
 * @param r    The reader.
 * @param line The line.
 * @param part The part it stands in; moved on at a table's head.
 * @return false when refused.
 */
static bool read_line(reader_t *r, span_t line, part_t *part)
{
    const bool groups = is(bare(line), GROUPS);
    if (*part == IN_ITEMS && groups) {
        *part = IN_GROUPS;
        return items_whole(r);
    }
    if (*part != IN_ROWS && is(bare(line), COLUMNS)) {
        /* The head of the groups is missing, or it is this one's turn. */
        const bool turn = *part == IN_GROUPS;
        *part = IN_ROWS;
        return need(r, turn, PLANE_FILE_ERR_MISSING) && groups_whole(r);
    }
    switch (*part) {
    case IN_ITEMS:  return read_item(r, line);
    case IN_GROUPS: return read_group(r, line);
    case IN_ROWS:   break;
    }
    return read_row(r, line);
}

/**
 * @brief Read the lines after the header up to `end`, which is there.
 * @param r The reader.
 * @return false when refused.
 */
static bool read_body(reader_t *r)
{
    span_t line = { NULL, 0u };
    part_t part = IN_ITEMS;
    while (next_line(r, &line)) {
        if (bare(line).n == 0u || line.p[0] == '#') {
            continue;
        }
        if (is(bare(line), "end")) {
            break;
        }
        if (!read_line(r, line, &part)) {
            return false;
        }
    }
    return (part == IN_ROWS) ? rows_whole(r)
                             : refuse(r, PLANE_FILE_ERR_MISSING);
}

/**
 * @brief Put the reader at the start of the file and read line 1.
 * @param r    The reader.
 * @param text The file.
 * @param len  Its bytes.
 * @return false when refused.
 */
static bool at_start(reader_t *r, const char *text, size_t len)
{
    r->rest = (span_t){ text, len };
    r->res.line = 0u;
    return read_head(r);
}

plane_file_res_t plane_file_parse(const char *text, size_t len, plane_t *out,
                                  plane_t *work)
{
    reader_t r;
    memset(&r, 0, sizeof(r));
    r.res.key = PLANE_K_NONE;
    r.res.group = PLANE_G_NONE;
    r.res.who = PLANE_K_NONE;
    if (text == NULL || out == NULL || work == NULL || work == out) {
        (void)refuse(&r, PLANE_FILE_ERR_ARG);
        return r.res;
    }
    if (len > PLANE_FILE_MAX) {
        (void)refuse(&r, PLANE_FILE_ERR_OVERSIZED);
        return r.res;
    }
    r.w = work;
    if (!at_start(&r, text, len)) {
        return r.res;
    }
    r.rest = (span_t){ text, len };
    r.res.line = 0u;
    if (!check_end(&r) || !at_start(&r, text, len)) {
        return r.res;
    }
    if (read_body(&r)) {
        *out = *work;
        r.res.line = 0u;
    }
    return r.res;
}
