/**
 * @file
 * @brief Batches of a plane and what the panel reads out of them, as JSON,
 *        for the browser log viewer's SUMMARY (viewer/src/plane) to be held
 *        to.
 *
 * The cases are made here from a fixed sequence of numbers: each kind of
 * run on each type of plane, on the bench and on a servo node, with sides
 * that are left open, read about NODE AXIS, driven at another voltage and so
 * on, some with a plane that changed since.  Behind them a case for each
 * limit of a rule (gap_case()).  Each is written with the
 * panel's writers, read again with its readers and summed up with
 * plane_sum_make().  Behind them files with one change each, with the
 * reason and the line they are refused with.
 *
 * Usage, from the repository root:
 *
 *     plane_web --write OUT   write OUT
 *     plane_web --check OUT   exit 1 when OUT differs
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "plane_batch.h"
#include "plane_batch_file.h"
#include "plane_file.h"
#include "plane_sum.h"

/** @brief The node the planes of a servo node plug into. */
#define NODE_ADDR "A0:B1:C2:7F:3A:10 P"

/** @brief A case: the plane, its batch and the two files. */
typedef struct {
    plane_t            now;                          /**< the plane       */
    plane_batch_data_t batch;                        /**< its batch       */
    char               plane_text[PLANE_FILE_MAX + 1u];  /**< plane.csv   */
    char               batch_text[PLANE_BATCH_MAX + 1u]; /**< batch_NNN   */
} case_t;

static case_t g_case;
static uint32_t g_seed = 1u;

/** @brief The next number of the sequence.  @param n Its bound.
 *  @return 0 to @p n - 1. */
static unsigned next(unsigned n)
{
    g_seed = g_seed * 1103515245u + 12345u;
    return (unsigned)((g_seed >> 16) & 0x7FFFu) % n;
}

/** @brief A text as a JSON string.  @param f Where to.  @param s It. */
static void put_str(FILE *f, const char *s)
{
    fputc('"', f);
    for (; *s != '\0'; ++s) {
        const unsigned char c = (unsigned char)*s;
        if (c == '\n') {
            fputs("\\n", f);
        } else if (c == '"' || c == '\\' || c < 0x20u || c > 0x7Eu) {
            fprintf(f, "\\u%04x", c);
        } else {
            fputc(c, f);
        }
    }
    fputc('"', f);
}

/** @brief The plane of a case: each count somewhere in its range, a servo at
 *         most positions, goals for each group.  @param type Its type.
 *  @param node On a servo node. */
static void make_plane(plane_type_t type, bool node)
{
    plane_t *p = &g_case.now;
    (void)plane_init(p, type);
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        plane_range_t r;
        if (plane_ask(type, (plane_ask_t)a, &r)) {
            (void)plane_set_count(p, (plane_ask_t)a,
                                  r.min + next(r.max - r.min + 1u));
        }
    }
    if (node) {
        (void)plane_set_node(p, NODE_ADDR, "rcbench-srv-3A10");
    }
    for (unsigned g = 0u; g < PLANE_GROUPS; ++g) {
        const plane_goals_t goals = { { (uint16_t)(150u + next(150u)),
                                        (uint16_t)(80u + next(150u)) },
                                      (uint8_t)next(20u),
                                      (uint8_t)(1u + next(12u)), 0u };
        (void)plane_set_goals(p, (plane_group_t)g, &goals);
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        char id[SERVO_ID_SIZE];
        if (next(9u) != 0u
            && servo_id_build(id, sizeof(id), "KST_X10",
                              100u + (unsigned)i)) {
            (void)plane_set_servo(p, keys[i], id, NULL);
            (void)plane_set_port(p, keys[i],
                                 i < plane_ports(p) ? (unsigned)i + 1u : 0u,
                                 NULL);
        }
    }
}

/** @brief RUDDER AUTO's figures of a row.  @param r The row.
 *  @param key Its position. */
static void fill_throws(plane_row_t *r, plane_key_t key)
{
    r->goals_known = plane_goals(&g_case.now, plane_group(key), &r->goals);
    r->goals.length_mm = 0u;
    r->throws = next(8u) != 0u;
    r->line_unknown = r->throws && next(6u) == 0u;
    r->line = r->throws && !r->line_unknown && next(5u) != 0u;
    r->line_ddeg = (int16_t)(r->line ? (int)next(400u) - 200 : 0);
    const int up = (int)r->goals.throw_ddeg[0] + (int)next(15u) - 7;
    const int down = -((int)r->goals.throw_ddeg[1] + (int)next(15u) - 7);
    const unsigned first = r->way == 2u ? 1u : 0u;
    r->throw_ddeg[first] = (int16_t)(r->throws ? up : 0);
    r->throw_ddeg[1u - first] = (int16_t)(r->throws ? down : 0);
    if ((unsigned)key % 4u != 0u) {
        /* No draw of the sequence: the figures of the other cells stay. */
        const unsigned used = 20u + 7u * (unsigned)key;
        r->used_pct[0] = (uint16_t)used;
        r->used_pct[1] = (uint16_t)(used / 2u);
        r->arm_x10 = (uint8_t)(used < 80u ? 5u : 0u);
        r->horn_x10 = (uint8_t)(used < 80u ? 20u : used > 100u ? 9u : 0u);
    }
}

/** @brief A row's figures.  @param r The row.  @param key Its position. */
static void fill(plane_row_t *r, plane_key_t key)
{
    const plane_batch_data_t *d = &g_case.batch;
    const bool node = g_case.now.target == (uint8_t)PLANE_ON_NODE;
    r->way = (uint8_t)(plane_group(key) == PLANE_G_NONE ? 0u : next(6u) % 3u);
    r->own = node;
    r->no_angles = d->run != (uint8_t)PLANE_RUN_RUDDER_AUTO
                   && (unsigned)key % 3u == 0u;
    r->idle = !node && next(6u) != 0u;
    r->idle_ma = (uint16_t)(r->idle ? 30u + next(260u) : 0u);
    if (d->run == (uint8_t)PLANE_RUN_TEST) {
        r->travel_ms = (uint16_t)(node ? 0u : 90u + next(120u));
        r->hold_ma = (uint16_t)(next(7u) != 0u ? 150u + next(400u) : 0u);
        r->peak_ma = (uint16_t)(900u + next(900u));
        r->supply_dv = (uint8_t)(next(5u) != 0u ? 74u : 60u);
        return;
    }
    if (d->run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        fill_throws(r, key);
    }
    r->ends = next(9u) != 0u;
    if (r->ends) {
        r->end_us[0] = (uint16_t)(900u + next(300u));
        r->end_us[1] = (uint16_t)(1800u + next(300u));
        r->bound = (uint8_t)(1u + next(4u));
        r->bind_us[0] = (uint16_t)(((r->bound - 1u) & 1u) != 0u
                                       ? r->end_us[0] - 20u : 0u);
        r->bind_us[1] = (uint16_t)(((r->bound - 1u) & 2u) != 0u
                                       ? r->end_us[1] + 20u : 0u);
        r->free_ma[0] = (uint16_t)(80u + next(60u));
        r->free_ma[1] = (uint16_t)(80u + next(60u));
    }
}

/** @brief The batch of a case.  @param run Its kind.  @param writes It
 *         programs.  @param rough Some sides open, failed or skipped, some
 *         with values to restore. */
static void make_batch(plane_run_t run, bool writes, bool rough)
{
    plane_batch_data_t *d = &g_case.batch;
    memset(d, 0, sizeof(*d));
    d->number = (uint16_t)(1u + next(900u));
    d->run = (uint8_t)run;
    d->writes = writes;
    d->pulses = (uint8_t)(run == PLANE_RUN_LIMIT_RUN
                              ? next(PLANE_PULSES_COUNT) : 0u);
    (void)plane_start_batch(&g_case.now, run, d->number);
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_key_t key = (plane_key_t)k;
        const plane_pos_t *pos = plane_pos(&g_case.now, key);
        plane_row_t *r = &d->row[k];
        if (pos == NULL || pos->servo[0] == '\0') {
            continue;
        }
        memcpy(r->servo, pos->servo, sizeof(r->servo));
        r->port = pos->port;
        const unsigned roll = rough ? next(8u) : 7u;
        const bool found = run == PLANE_RUN_LIMIT_RUN && !writes;
        r->state = (uint8_t)(roll == 0u   ? PLANE_OPEN
                             : roll == 1u ? PLANE_FAILED
                             : roll == 2u ? PLANE_SKIPPED
                             : !found     ? PLANE_PASSED
                             : next(3u) == 0u ? PLANE_BINDS : PLANE_FREE);
        if (!plane_batch_takes(&g_case.now, key, run)
            || r->state == (uint8_t)PLANE_SKIPPED) {
            continue;
        }
        fill(r, key);
        if (r->state == (uint8_t)PLANE_FAILED) {
            r->code = (uint16_t)(run == PLANE_RUN_TEST ? 318u : 309u);
            r->restore[0] = (uint16_t)(writes ? 96u : 0u);
            r->restore[1] = (uint16_t)(writes ? 104u : 0u);
        }
        r->ident = (servo_ident_t){ .known = true, .drive = 1u,
                                    .model = "X10", .unit = "0042" };
        (void)snprintf(r->run, sizeof(r->run), "%s_%03u.csv",
                       run == PLANE_RUN_RUDDER_AUTO ? "rudder auto"
                       : run == PLANE_RUN_LIMIT_RUN ? "limit run"
                                                    : "automatic test", k);
    }
}

/** @brief A person's work since the batch: other angles, a servo changed, one
 *         taken off, one added. */
static void change_plane(void)
{
    plane_t *p = &g_case.now;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    const plane_goals_t goals = { { 222u, 111u }, 10u, 5u, 0u };
    (void)plane_set_goals(p, plane_group(keys[0]), &goals);
    (void)plane_set_servo(p, keys[n / 2u], "MKS_HV-0000Z", NULL);
    (void)plane_set_servo(p, keys[n - 1u], next(2u) == 0u ? "" : "MKS_HV-0001Z",
                          NULL);
}

/** @brief The batch's text as an older format wrote it, without a checksum:
 *         format 3 ends after `neutral_was_dus`, format 2 after `restore_2`,
 *         format 1 after `run` and has no line `plane`.
 *  @param format 1 to 3. */
static void as_format(unsigned format)
{
    const unsigned cells = format == 1u ? 30u : format == 2u ? 40u : 44u;
    static char out[PLANE_BATCH_MAX + 1u];
    size_t len = 0u;
    char *save = NULL;
    for (const char *line = strtok_r(g_case.batch_text, "\n", &save);
         line != NULL; line = strtok_r(NULL, "\n", &save)) {
        if ((format == 1u && strncmp(line, "plane,", 6u) == 0)
            || strncmp(line, "checksum,", 9u) == 0) {
            continue;
        }
        if (strncmp(line, "rcbench batch", 13u) == 0) {
            line = format == 1u   ? "rcbench batch, format 1"
                   : format == 2u ? "rcbench batch, format 2"
                                  : "rcbench batch, format 3";
        }
        unsigned commas = 0u;
        size_t k = 0u;
        while (line[k] != '\0' && (line[k] != ',' || ++commas < cells
                                   || line[0] == '#')) {
            ++k;
        }
        len += (size_t)snprintf(out + len, sizeof(out) - len, "%.*s\n",
                                (int)k, line);
    }
    memcpy(g_case.batch_text, out, len + 1u);
}

/** @brief A side of the summary.  @param f Where to.  @param e The side.
 *  @param figs How many figures. */
static void put_side(FILE *f, const plane_sum_side_t *e, unsigned figs)
{
    fprintf(f, "{\"key\":\"%s\",\"state\":%u,\"mark\":%u,\"amps\":%u,"
               "\"axis\":%d,\"unsure\":%d,\"byPulse\":%d,\"figs\":[",
            plane_key_text(e->key), e->state, e->mark, e->amps, e->axis,
            e->unsure, e->by_pulse);
    for (unsigned k = 0u; k < figs; ++k) {
        if (e->fig[k].known) {
            fprintf(f, "%s[%d,%d]", k > 0u ? "," : "", (int)e->fig[k].v,
                    e->fig[k].out);
        } else {
            fprintf(f, "%snull", k > 0u ? "," : "");
        }
    }
    fputs("]}", f);
}

/** @brief A summary.  @param f Where to.  @param s It. */
static void put_sum(FILE *f, const plane_sum_t *s)
{
    fprintf(f, "{\"figs\":%u,\"total\":%u,\"apart\":%u,\"changed\":%d,"
               "\"next\":%u,\"nextKey\":\"%s\",\"count\":[",
            s->figs, s->total, s->apart, s->changed, s->next,
            plane_key_text(s->next_key));
    for (unsigned k = 0u; k < PLANE_STATE_COUNT; ++k) {
        fprintf(f, "%s%u", k > 0u ? "," : "", s->count[k]);
    }
    fputs("],\"rows\":[", f);
    for (unsigned i = 0u; i < s->rows; ++i) {
        const plane_sum_row_t *w = &s->row[i];
        fputs(i > 0u ? ",\n  [" : "\n  [", f);
        put_side(f, &w->side[0], s->figs);
        fputc(',', f);
        if (w->side[1].key != PLANE_K_NONE) {
            put_side(f, &w->side[1], s->figs);
        } else {
            fputs("null", f);
        }
        for (unsigned k = 0u; k < s->figs; ++k) {
            fprintf(f, ",[%u,%d]", w->diff[k].why, (int)w->diff[k].v);
        }
        fputc(']', f);
    }
    fputs("]}", f);
}

/** @brief A case as JSON, read from its two files.  @param f Where to.
 *  @param last The batch is the plane's last one.  @return false when a file
 *         is refused. */
static bool put_case(FILE *f, bool last)
{
    static plane_t now, work, then;
    static plane_batch_data_t d;
    static plane_sum_t s;
    if (plane_file_parse(g_case.plane_text, strlen(g_case.plane_text), &now,
                         &work).err != PLANE_FILE_OK
        || plane_batch_parse(g_case.batch_text, strlen(g_case.batch_text),
                             NULL, &d).err != PLANE_FILE_OK) {
        fputs("plane_web: a case is refused\n", stderr);
        return false;
    }
    plane_batch_then(&d, &now, &then);
    plane_sum_make(&s, &d, &then, last ? &now : NULL);
    fprintf(f, "{\"last\":%d,\"plane\":", last);
    put_str(f, g_case.plane_text);
    fputs(",\n \"batch\":", f);
    put_str(f, g_case.batch_text);
    fputs(",\n \"sum\":", f);
    put_sum(f, &s);
    fputc('}', f);
    return true;
}

/** @brief The first row with a servo.  @param from Where to look from.
 *  @return its position. */
static plane_key_t row_at(unsigned from)
{
    while (from + 1u < PLANE_KEYS
           && g_case.batch.row[from].servo[0] == '\0') {
        ++from;
    }
    return (plane_key_t)from;
}

/** @brief The cases at the limits of the rules, each a motor plane. */
typedef enum {
    GAP_BENCH_SINCE,   /**< format 1 of S1 to S6, the plane on the bench */
    GAP_CHECK_ONLY,    /**< format 1, a port in the line `check` alone   */
    GAP_TARGET,        /**< a batch of a node, the plane on the bench   */
    GAP_COUNTS,        /**< another count since                          */
    GAP_NO_GOALS,      /**< the goals taken away since                   */
    GAP_REST_200,      /**< AT REST exactly at its limit                 */
    GAP_UNDER_REST,    /**< the peak is under the current at rest        */
    GAP_RESTORE_2,     /**< a value to restore in the second cell only   */
    GAP_TOLERANCE,     /**< one throw off by the tolerance, one by more  */
    GAP_COUNT
} gap_t;

/** @brief The files of a case at a limit.  @param g Which. */
static void gap_case(gap_t g)
{
    plane_batch_data_t *d = &g_case.batch;
    const bool node = g == GAP_BENCH_SINCE || g == GAP_CHECK_ONLY
                      || g == GAP_TARGET;
    const plane_run_t run = (g == GAP_REST_200 || g == GAP_UNDER_REST
                             || g == GAP_BENCH_SINCE) ? PLANE_RUN_TEST
                            : g == GAP_RESTORE_2 ? PLANE_RUN_LIMIT_RUN
                                                 : PLANE_RUN_RUDDER_AUTO;
    g_seed = 300u + (unsigned)g;
    make_plane(PLANE_MOTOR, node);
    make_batch(run, run != PLANE_RUN_TEST, false);
    plane_row_t *r = &d->row[row_at(0u)];
    if (g == GAP_REST_200 || g == GAP_UNDER_REST) {
        for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
            plane_row_t *w = &d->row[k];
            w->idle = w->servo[0] != '\0';
            w->idle_ma = w->idle ? 200u : 0u;
            w->peak_ma = w->idle ? (g == GAP_UNDER_REST ? 150u : 900u) : 0u;
        }
    } else if (g == GAP_RESTORE_2) {
        r->state = (uint8_t)PLANE_FAILED;
        r->restore[1] = 104u;
    } else if (g == GAP_TOLERANCE) {
        const int tol = (int)r->goals.tol_ddeg;
        r->throws = true;
        r->throw_ddeg[0] = (int16_t)((int)r->goals.throw_ddeg[0] + tol);
        r->throw_ddeg[1] = (int16_t)(-(int)r->goals.throw_ddeg[1] - tol - 1);
    } else if (g == GAP_CHECK_ONLY) {
        for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
            d->row[k].port = 0u;
        }
        d->check = 1u << 2;
    }
    (void)plane_batch_format(&g_case.now, d, g_case.batch_text,
                             sizeof(g_case.batch_text));
    if (g == GAP_BENCH_SINCE || g == GAP_CHECK_ONLY) {
        as_format(1u);
    }
    if (node) {
        (void)plane_set_bench(&g_case.now);
    } else if (g == GAP_COUNTS) {
        const unsigned was = g_case.now.count[PLANE_ASK_FLAPS];
        (void)plane_set_count(&g_case.now, PLANE_ASK_FLAPS,
                              was != 0u ? 0u : 1u);
    } else if (g == GAP_NO_GOALS) {
        (void)plane_set_goals(&g_case.now, plane_group(row_at(0u)), NULL);
    }
    (void)plane_file_format(&g_case.now, g_case.plane_text,
                            sizeof(g_case.plane_text));
}

/** @brief Every case.  @param f Where to.  @return false for a refused one. */
static bool put_cases(FILE *f)
{
    bool ok = true;
    for (unsigned i = 0u; i < 42u && ok; ++i) {
        const plane_run_t run = (plane_run_t)(1u + i % 3u);
        const bool changed = i % 5u == 3u;
        g_seed = 77u + i;
        make_plane((plane_type_t)(i % (unsigned)PLANE_TYPE_COUNT),
                   (i / 6u) % 3u == 2u);
        if (run == PLANE_RUN_RUDDER_AUTO
            && g_case.now.type == (uint8_t)PLANE_HELICOPTER) {
            make_plane(PLANE_AEROBATICS, false);
        }
        make_batch(run, run == PLANE_RUN_RUDDER_AUTO || i % 2u == 0u,
                   i % 4u != 1u);
        (void)plane_batch_format(&g_case.now, &g_case.batch,
                                 g_case.batch_text,
                                 sizeof(g_case.batch_text));
        if (i % 7u == 6u) {
            as_format(1u);
        } else if (i % 7u == 5u) {
            as_format(2u);
        } else if (i % 7u == 4u) {
            as_format(3u);
        } else if (changed) {
            change_plane();
        }
        (void)plane_file_format(&g_case.now, g_case.plane_text,
                                sizeof(g_case.plane_text));
        fputs(i > 0u ? ",\n" : "", f);
        ok = put_case(f, i % 6u != 5u);
    }
    for (unsigned g = 0u; g < (unsigned)GAP_COUNT && ok; ++g) {
        gap_case((gap_t)g);
        fputs(",\n", f);
        ok = put_case(f, true);
    }
    return ok;
}

/** @brief A change to a file, and which file. */
typedef struct {
    bool        batch; /**< of the batch; false: of the plane           */
    const char *from;  /**< what goes                                   */
    const char *to;    /**< what comes in its place                     */
} edit_t;

/** @brief The changes, each to the last case's files without their
 *         checksum but for those that name it. */
static const edit_t k_edits[] = {
    { true, "format 5", "format 6" },
    { true, "format 5", "format 0" },
    { true, "format 5", "format 2" },
    { true, "format 5", "format 3" },
    { true, "format 5", "format 4" },
    { true, "down,rail,,,,,", "down,rail,,,,99,0" },
    { true, "down,rail,,,,,", "down,rail,,,,100," },
    { true, ",,,,\nend\n", ",44,40,0.5,2.0\nend\n" },
    { true, ",,,,\nend\n", ",44,,0.5,2.0\nend\n" },
    { true, ",,,,\nend\n", ",1000,40,,\nend\n" },
    { true, ",,,,\nend\n", ",44,40,10.0,\nend\n" },
    { true, "rcbench batch", "something else" },
    { true, "\nend\n", "\n" },
    { true, "\nend\n", "\nend\nchecksum,00000000\n" },
    { true, "writes,", "wrote," },
    { true, "run,limit_run", "run,none" },
    { true, "check,none", "check,P1 P9" },
    { true, "plane,", "plane,kite " },
    { true, ",line_deg,", ",line," },
    { true, "\naileron_l1,", "\nwinglet,", },
    { true, "\naileron_r1,", "\naileron_l1," },
    { true, "\nend\n", ",,,\nend\n" },
    { true, "\nend\n", ",x\nend\n" },
    { true, ",passed,", ",great," },
    { true, "KST_X10-0002S", "KST" },
    { true, "check,none", "# a note\n\ncheck,none,,," },
    { true, "batch,656", "batch,999" },
    { true, "batch,656", "batch,1000" },
    { true, ",1004,2067,none,", ",,,none," },
    { true, "down,rail,,,", "down,rail,25.5,,104" },
    { true, "down,rail,,,", "down,rail,25.6,," },
    { true, "run,limit_run\nwrites,yes\npulses,standard",
      "run,rudder_auto\nwrites,yes\npulses,narrow_760" },
    { true, "P1,passed,0,,,,", "P1,passed,0,2.0,12.0,50,1.0" },
    { true, "P1,passed,0,,,,", "P1,passed,0,2.1,12.0,50,1.0" },
    { true, "P1,passed,0,,,,", "P1,passed,0,2.1,12.0,51,1.0" },
    { false, "\nailerons,,,,", "\nailerons,2.0,12.0,50,1.0" },
    { false, "\nailerons,,,,", "\nailerons,2.1,12.0,50,1.0" },
    { false, "\nailerons,,,,", "\nailerons,2.1,12.0,51,1.0" },
    { false, "format 1", "format 2" },
    { false, "format 1", "format x" },
    { false, "\nend\n", "\n" },
    { false, "\nend\n", "\nend\nchecksum,00000000\n" },
    { false, "\nend\n", "\nend\nmore\n" },
    { false, "type,", "sort," },
    { false, "ailerons,1\n", "ailerons,3\n" },
    { false, "ailerons,1\n", "ailerons,1\nailerons,1\n" },
    { false, "ailerons,1\n", "" },
    { false, "ailerons,1\n", "elevons,1\n" },
    { false, "\nbatch,", "\nbatch,x" },
    { false, "\nrun,limit_run", "" },
    { false, "group,up", "groups,up" },
    { false, "\nailerons,", "\nailerons,999," },
    { false, "\nrudders,", "\nailerons," },
    { false, "\naileron_r1,", "\naileron_l1," },
    { false, "\naileron_r1,", "\nwinglet," },
    { false, ",P1,", ",P2," },
    { false, ",P1,", ",S1," },
    { false, "KST_X10-0002T", "KST_X10-0002S" },
    { false, "target,bench", "target,moon" },
};

/** @brief The two files the changes are made to: a motor plane whose every
 *         position has a servo, after a LIMIT RUN. */
static void make_base(void)
{
    plane_t *p = &g_case.now;
    (void)plane_init(p, PLANE_MOTOR);
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        char id[SERVO_ID_SIZE];
        (void)servo_id_build(id, sizeof(id), "KST_X10", 100u + (unsigned)i);
        (void)plane_set_servo(p, keys[i], id, NULL);
        (void)plane_set_port(p, keys[i], i < 4u ? (unsigned)i + 1u : 0u, NULL);
    }
    g_seed = 5u;
    make_batch(PLANE_RUN_LIMIT_RUN, true, false);
    (void)plane_batch_format(p, &g_case.batch, g_case.batch_text,
                             sizeof(g_case.batch_text));
    (void)plane_file_format(p, g_case.plane_text, sizeof(g_case.plane_text));
    *strstr(g_case.batch_text, "checksum,") = '\0';
    *strstr(g_case.plane_text, "checksum,") = '\0';
}

/** @brief A file with its change, and what the panel says.  @param f Where to.
 *  @param e The change.  @return false when the text to go is not there. */
static bool put_edit(FILE *f, const edit_t *e)
{
    static char text[PLANE_BATCH_MAX + 1024u];
    static plane_t out, work;
    static plane_batch_data_t d;
    const char *of = e->batch ? g_case.batch_text : g_case.plane_text;
    const char *at = strstr(of, e->from);
    if (at == NULL) {
        fprintf(stderr, "plane_web: no \"%s\" in the file\n", e->from);
        return false;
    }
    (void)snprintf(text, sizeof(text), "%.*s%s%s", (int)(at - of), of, e->to,
                   at + strlen(e->from));
    const plane_file_res_t r =
        e->batch ? plane_batch_parse(text, strlen(text), NULL, &d)
                 : plane_file_parse(text, strlen(text), &out, &work);
    fprintf(f, "{\"of\":\"%s\",\"from\":", e->batch ? "batch" : "plane");
    put_str(f, e->from);
    fputs(",\"to\":", f);
    put_str(f, e->to);
    fprintf(f, ",\"err\":%d,\"line\":%u}", (int)r.err, r.line);
    return true;
}

/** @brief A file as long as one may be, and one byte longer.
 *  @param f Where to.  @param batch Of the batch; false: of the plane.
 *  @return false when the text to go is not there. */
static bool put_long(FILE *f, bool batch)
{
    static char to[PLANE_BATCH_MAX + 1u];
    const size_t most = batch ? PLANE_BATCH_MAX : PLANE_FILE_MAX;
    const size_t len = strlen(batch ? g_case.batch_text : g_case.plane_text);
    bool ok = true;
    for (size_t more = 0u; more < 2u; ++more) {
        /* A comment before `end` fills it: "\n#...\nend\n". */
        const size_t pad = most + more - len;
        memset(to, '#', sizeof(to));
        to[0] = '\n';
        memcpy(&to[pad], "\nend\n", 6u);
        const edit_t e = { batch, "\nend\n", to };
        fputs(",\n", f);
        ok = put_edit(f, &e) && ok;
    }
    return ok;
}

/** @brief The whole file.  @param f Where to.  @return false when a case or
 *         a change does not fit. */
static bool put_all(FILE *f)
{
    fputs("{\"cases\":[\n", f);
    bool ok = put_cases(f);
    make_base();
    fputs("\n],\n\"base\":{\"batch\":", f);
    put_str(f, g_case.batch_text);
    fputs(",\n\"plane\":", f);
    put_str(f, g_case.plane_text);
    fputs("},\n\"edits\":[\n", f);
    for (size_t i = 0u; i < sizeof(k_edits) / sizeof(k_edits[0]); ++i) {
        fputs(i > 0u ? ",\n" : "", f);
        ok = put_edit(f, &k_edits[i]) && ok;
    }
    ok = put_long(f, true) && put_long(f, false) && ok;
    fputs("\n]}\n", f);
    return ok;
}

int main(int argc, char **argv)
{
    if (argc != 3 || (strcmp(argv[1], "--write") != 0
                      && strcmp(argv[1], "--check") != 0)) {
        fputs("usage: plane_web --write|--check OUT\n", stderr);
        return 2;
    }
    char *text = NULL;
    size_t len = 0u;
    FILE *out = open_memstream(&text, &len);
    if (out == NULL) {
        return 1;
    }
    bool ok = put_all(out);
    fclose(out);
    if (ok && strcmp(argv[1], "--write") == 0) {
        FILE *f = fopen(argv[2], "wb");
        ok = f != NULL && fwrite(text, 1u, len, f) == len;
        ok = f != NULL && fclose(f) == 0 && ok;
    } else if (ok) {
        FILE *f = fopen(argv[2], "rb");
        char *old = (char *)malloc(len + 1u);
        const size_t got = (f != NULL && old != NULL)
                               ? fread(old, 1u, len + 1u, f) : 0u;
        ok = old != NULL && got == len && memcmp(old, text, len) == 0;
        if (!ok) {
            fprintf(stderr, "%s differs from the panel's reading; run "
                    "plane_web --write %s\n", argv[2], argv[2]);
        }
        free(old);
        if (f != NULL) {
            fclose(f);
        }
    }
    free(text);
    return ok ? 0 : 1;
}
