/**
 * @file
 * @brief The plane's file (shared/plane/plane_file.c): the paths, the text, the
 *         round trip over random planes, every refusal with its line, and
 *         changed files: every byte, every cut and random edits.
 *
 * Every text is parsed from a heap block of its exact length, so a read
 * past its end stops the sanitizer build.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "base_crc32.h"
#include "plane_file.h"

#define ADDR "A0:B1:C2:7F:3A:10 P"
#define COLUMNS "position,name,servo,port,supply_v,axis,sign,at_1000us," \
                "state,run\n"
#define GROUPS "group,up_left_deg,down_right_deg,reserve_pct," \
               "tolerance_deg,length_mm\n"
#define SUM_LINE 18u   /* "checksum,1A2B3C4D\n" */

static char g_text[2u * PLANE_FILE_MAX + 1u];
static plane_t g_work;

/* --- helpers -------------------------------------------------------------- */

static uint32_t g_seed = 1u;

static uint32_t rnd(uint32_t below)
{
    g_seed ^= g_seed << 13;
    g_seed ^= g_seed >> 17;
    g_seed ^= g_seed << 5;
    return g_seed % below;
}

static plane_file_res_t parse(const char *text, size_t len, plane_t *out)
{
    char *exact = malloc(len + (len == 0u ? 1u : 0u));
    REQUIRE_ALLOC(exact);
    memcpy(exact, text, len);
    const plane_file_res_t r = plane_file_parse(exact, len, out, &g_work);
    free(exact);
    return r;
}

/* What a file keeps of two planes is the same. */
static bool same(const plane_t *a, const plane_t *b)
{
    if (a->type != b->type || a->target != b->target
        || memcmp(a->count, b->count, sizeof(a->count)) != 0
        || a->run != b->run || a->batch != b->batch
        || strcmp(a->node_addr, b->node_addr) != 0
        || strcmp(a->node_name, b->node_name) != 0) {
        return false;
    }
    for (unsigned g = 0u; g < PLANE_GROUPS; ++g) {
        plane_goals_t x = { { 0u, 0u }, 0u, 0u, 0u };
        plane_goals_t y = x;
        if (plane_goals(a, (plane_group_t)g, &x)
                != plane_goals(b, (plane_group_t)g, &y)
            || memcmp(&x, &y, sizeof(x)) != 0) {
            return false;
        }
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_pos_t *x = plane_pos(a, (plane_key_t)k);
        const plane_pos_t *y = plane_pos(b, (plane_key_t)k);
        if (x == NULL && y == NULL) {
            continue;
        }
        if (x == NULL || y == NULL || strcmp(x->servo, y->servo) != 0
            || strcmp(x->run, y->run) != 0 || x->port != y->port
            || strcmp(x->name, y->name) != 0
            || x->supply_dv != y->supply_dv
            || x->state != y->state
            || memcmp(&x->learned, &y->learned, sizeof(x->learned)) != 0) {
            return false;
        }
    }
    return true;
}

/** @brief TEST's steps, 0.1V. */
static const unsigned k_supply[4] = { 48u, 60u, 74u, 84u };

static plane_goals_t random_goals(void)
{
    plane_goals_t g;
    g.tol_ddeg = (uint8_t)(1u + rnd(50u));
    for (unsigned i = 0u; i < 2u; ++i) {
        const unsigned low = 2u * g.tol_ddeg + 1u > PLANE_THROW_MIN_DDEG
                                 ? 2u * g.tol_ddeg + 1u : PLANE_THROW_MIN_DDEG;
        g.throw_ddeg[i] = (uint16_t)(low + rnd(PLANE_THROW_MAX_DDEG + 1u
                                               - low));
    }
    g.reserve_pct = (uint8_t)rnd(51u);
    g.length_mm = (uint16_t)(rnd(2u) ? 100u + rnd(401u) : 0u);
    return g;
}

/* A plane with any type, counts, target and contents; @p full fills
 * everything a position can hold. */
static plane_t random_plane(plane_type_t type, bool full)
{
    static const char *const kinds[] = {
        "rudder auto", "limit run", "automatic test",
    };
    plane_t p;
    plane_key_t keys[PLANE_SHOWN_MAX];
    char id[SERVO_ID_SIZE];
    char run[SERVO_NAME_SIZE];

    CHECK_EQ(plane_init(&p, type), PLANE_OK);
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        plane_range_t r;
        if (plane_ask(type, (plane_ask_t)a, &r)) {
            const unsigned v = r.min + rnd((uint32_t)(r.max - r.min) + 1u);
            CHECK_EQ(plane_set_count(&p, (plane_ask_t)a, full ? r.max : v),
                     PLANE_OK);
        }
    }
    if (full && plane_ask(type, PLANE_ASK_TAIL, NULL)) {
        CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_CROSS),
                 PLANE_OK);
    }
    if (full || rnd(2u) == 0u) {
        CHECK_EQ(plane_set_node(&p, ADDR, full ? "12345678901234567890123"
                                               : (rnd(2u) ? "RSN9 A.B" : "")),
                 PLANE_OK);
    }
    const size_t n = plane_list(&p, keys);
    const plane_run_t batch = full ? PLANE_RUN_TEST
                                   : (plane_run_t)rnd(PLANE_RUN_COUNT);
    if (batch != PLANE_RUN_NONE) {
        CHECK_EQ(plane_start_batch(&p, batch, rnd(1000u)), PLANE_OK);
    }
    plane_group_t groups[PLANE_GROUPS_MAX];
    const size_t gn = plane_groups(&p, groups);
    for (size_t i = 0u; i < gn; ++i) {
        plane_goals_t g = random_goals();
        g.length_mm = full ? 500u : g.length_mm;
        if (full || rnd(4u) != 0u) {
            CHECK_EQ(plane_set_goals(&p, groups[i], &g), PLANE_OK);
        }
    }
    unsigned port = 0u;
    for (size_t i = 0u; i < n; ++i) {
        if (!full && rnd(4u) == 0u) {
            continue;
        }
        (void)servo_id_build(id, sizeof(id),
                             full ? "ABCDEFGHIJKLMNOPQ" : "KST X-10.B",
                             rnd(SERVO_ID_SERIALS / 16u) * 16u
                                 + (uint32_t)i);
        CHECK_EQ(plane_set_servo(&p, keys[i], id, NULL), PLANE_OK);
        if (port < plane_ports(&p) && (full || rnd(3u) != 0u)) {
            CHECK_EQ(plane_set_port(&p, keys[i], ++port, NULL), PLANE_OK);
        }
        plane_pos_info_t info;
        CHECK(plane_pos_info(&p, keys[i], &info));
        if (full || rnd(3u) == 0u) {
            CHECK_EQ(plane_set_name(&p, keys[i],
                                    full ? "ABCDEFGHIJKLMNOPQRSTUVW"
                                         : "H\xC3\xB6he 2"), PLANE_OK);
            CHECK_EQ(plane_set_supply(&p, keys[i], k_supply[rnd(4u)]),
                     PLANE_OK);
        }
        if (info.hinge && (full || rnd(2u) == 0u)) {
            const plane_learned_t l = { true, (uint8_t)rnd(2u),
                                        rnd(2u) == 0u, (uint8_t)rnd(2u) };
            CHECK_EQ(plane_set_learned(&p, keys[i], &l), PLANE_OK);
        }
        const plane_state_t state =
            full ? PLANE_SKIPPED
                 : (batch == PLANE_RUN_NONE) ? PLANE_OPEN
                                             : (plane_state_t)rnd(4u);
        const bool ended = state == PLANE_PASSED || state == PLANE_FAILED;
        (void)snprintf(run, sizeof(run), "%s_%03u.csv",
                       kinds[full ? 2u
                                  : ended ? (unsigned)batch - 1u : rnd(3u)],
                       (unsigned)rnd(1000u));
        CHECK_EQ(plane_set_result(&p, keys[i], state,
                                  (full || rnd(4u)) ? run : ""), PLANE_OK);
    }
    return p;
}

/* A plane every kind of line of the file is in. */
static plane_t sample(void)
{
    static const plane_goals_t wing = { { 200u, 120u }, 10u, 5u, 45u };
    static const plane_goals_t tail = { { 250u, 250u }, 0u, 10u, 0u };
    static const plane_learned_t l = { true, 0u, false, PLANE_THROW_UP };
    static const plane_learned_t r = { true, 1u, true, PLANE_THROW_DOWN };
    plane_t p;

    CHECK_EQ(plane_init(&p, PLANE_GLIDER), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    CHECK_EQ(plane_set_node(&p, ADDR, "RSN9 DISCUS"), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_AILERON_L1, "KST_X10-0000A", NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_port(&p, PLANE_K_AILERON_L1, 1u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, PLANE_K_AILERON_L1, 74u), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_RUDDER_AUTO, 7u), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_AILERONS, &wing), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, PLANE_K_AILERON_L1, &l), PLANE_OK);
    CHECK_EQ(plane_set_result(&p, PLANE_K_AILERON_L1, PLANE_PASSED,
                              "rudder auto_007.csv"), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_AILERON_R1, "KST_X10-0000B", NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_port(&p, PLANE_K_AILERON_R1, 4u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, PLANE_K_AILERON_R1, &r), PLANE_OK);
    CHECK_EQ(plane_set_result(&p, PLANE_K_AILERON_R1, PLANE_FAILED,
                              "rudder auto_003.csv"), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_RUDDERS, &tail), PLANE_OK);
    CHECK_EQ(plane_set_result(&p, PLANE_K_RUDDER_1, PLANE_SKIPPED, NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_OTHER_1, "TOW-00001", NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_name(&p, PLANE_K_OTHER_1, "tow hook"), PLANE_OK);
    return p;
}

static const char k_sample[] =
    "rcbench plane, format 1\n"
    "# The goals of a group hold for all its surfaces, left and right.\n"
    "# up_left_deg: up, on a rudder to the left; the angle is positive "
    "there.\n"
    "# at_1000us: the throw a pulse of 1000us gives, up or down.\n"
    "# After an edit by hand delete the line checksum.\n"
    "type,glider\n"
    "target,node\n"
    "node_address,A0:B1:C2:7F:3A:10 P\n"
    "node_name,RSN9 DISCUS\n"
    "ailerons,1\n"
    "flaps,1\n"
    "airbrakes,0\n"
    "tail,cross\n"
    "others,1\n"
    "run,rudder_auto\n"
    "batch,007\n"
    GROUPS
    "ailerons,20.0,12.0,10,0.5,45\n"
    "flaps,,,,,\n"
    "elevators,,,,,\n"
    "rudders,25.0,25.0,0,1.0,\n"
    COLUMNS
    "aileron_l1,,KST_X10-0000A,S1,7.4,x,+,up,passed,rudder auto_007.csv\n"
    "flap_l1,,,,,,,,open,\n"
    "flap_r1,,,,,,,,open,\n"
    "aileron_r1,,KST_X10-0000B,S4,,y,-,down,failed,rudder auto_003.csv\n"
    "elevator_1,,,,,,,,open,\n"
    "other_1,tow hook,TOW-00001,,,,,,open,\n"
    "rudder_1,,,,,,,,skipped,\n"
    "end\n";

/* The sample without its checksum, with @p from replaced by @p to once.
 * Its length, and the text in g_text. */
static size_t edited(const char *from, const char *to)
{
    const char *at = strstr(k_sample, from);

    CHECK(at != NULL);
    if (at == NULL) {
        g_text[0] = '\0';
        return 0u;
    }
    const int n = snprintf(g_text, sizeof(g_text), "%.*s%s%s",
                           (int)(at - k_sample), k_sample, to,
                           at + strlen(from));
    return (size_t)n;
}

/* The line of the sample that holds @p what. */
static unsigned line_of(const char *what)
{
    const char *at = strstr(k_sample, what);
    unsigned n = 1u;

    CHECK(at != NULL);
    for (const char *p = k_sample; at != NULL && p < at; ++p) {
        n += (*p == '\n') ? 1u : 0u;
    }
    return n;
}

/* A refused text leaves the plane as it was. */
static plane_file_res_t refused(size_t len, plane_file_err_t err,
                                unsigned line)
{
    static plane_t out;
    static plane_t was;

    memset(&out, 0xA5, sizeof(out));
    memset(&was, 0xA5, sizeof(was));
    const plane_file_res_t r = parse(g_text, len, &out);
    CHECK_EQ(r.err, err);
    CHECK_EQ(r.line, line);
    CHECK_EQ(r.rule == PLANE_OK, err != PLANE_FILE_ERR_RULE);
    CHECK_EQ(r.who != PLANE_K_NONE, r.rule == PLANE_ERR_SERVO_TAKEN
                                        || r.rule == PLANE_ERR_PORT_TAKEN);
    CHECK(memcmp(&out, &was, sizeof(out)) == 0);
    return r;
}

/* The sample with one replacement is refused at the replaced line. */
static plane_file_res_t refused_edit(const char *from, const char *to,
                                     plane_file_err_t err)
{
    const unsigned line = line_of(from);
    return refused(edited(from, to), err, line);
}

static void rule_edit(const char *from, const char *to, plane_err_t rule)
{
    const plane_file_res_t r = refused_edit(from, to, PLANE_FILE_ERR_RULE);
    CHECK_EQ(r.rule, rule);
}

/* --- the paths ------------------------------------------------------------- */

TEST_CASE(a_plane_is_a_folder_under_planes)
{
    char dir[PLANE_DIR_SIZE];
    char path[PLANE_PATH_SIZE];
    char name[FM_NAME_MAX + 2u];

    CHECK_EQ(plane_dir(dir, sizeof(dir), "DISCUS 3m"), FM_NAME_OK);
    CHECK_STR_EQ(dir, "Planes/DISCUS 3m");
    CHECK_EQ(plane_path(path, sizeof(path), "M\xC3\xB6we"), FM_NAME_OK);
    CHECK_STR_EQ(path, "Planes/M\xC3\xB6we/plane.csv");

    memset(name, 'A', sizeof(name));
    name[FM_NAME_MAX] = '\0';
    CHECK_EQ(plane_dir(dir, sizeof(dir), name), FM_NAME_OK);
    CHECK_EQ(strlen(dir), sizeof(dir) - 1u);
    CHECK_EQ(plane_path(path, sizeof(path), name), FM_NAME_OK);
    CHECK_EQ(strlen(path), sizeof(path) - 1u);
    CHECK_EQ(fm_path_check(path), FM_PATH_OK);
    CHECK_EQ(plane_dir(dir, sizeof(dir) - 1u, name), FM_NAME_LONG);
    CHECK_STR_EQ(dir, "");
    CHECK_EQ(plane_path(path, sizeof(path) - 1u, name), FM_NAME_LONG);
    CHECK_STR_EQ(path, "");
    CHECK_EQ(plane_path(path, 4u, name), FM_NAME_LONG);
    name[FM_NAME_MAX] = 'A';
    name[FM_NAME_MAX + 1u] = '\0';
    CHECK_EQ(plane_path(path, sizeof(path), name), FM_NAME_LONG);
}

TEST_CASE(a_name_the_card_does_not_take_is_refused)
{
    char out[PLANE_PATH_SIZE] = "x";

    CHECK_EQ(plane_path(out, sizeof(out), "A/B"), FM_NAME_CHAR);
    CHECK_STR_EQ(out, "");
    CHECK_EQ(plane_dir(out, sizeof(out), ""), FM_NAME_EMPTY);
    CHECK_EQ(plane_dir(out, sizeof(out), NULL), FM_NAME_EMPTY);
    CHECK_EQ(plane_dir(out, sizeof(out), ".."), FM_NAME_EDGE);
    CHECK_EQ(plane_dir(out, sizeof(out), "con"), FM_NAME_RESERVED);
    CHECK_EQ(plane_dir(out, sizeof(out), "DISCUS~1"), FM_NAME_CHAR);
    CHECK_STR_EQ(out, "");
    CHECK_EQ(plane_dir(out, sizeof(out), "A~0B"), FM_NAME_CHAR);
    CHECK_EQ(plane_dir(out, sizeof(out), "A~9"), FM_NAME_CHAR);
    CHECK_EQ(plane_dir(out, sizeof(out), "~A~"), FM_NAME_OK);
    CHECK_EQ(plane_dir(NULL, 9u, "A"), FM_NAME_LONG);
    out[0] = 'x';
    CHECK_EQ(plane_dir(out, 0u, "A"), FM_NAME_LONG);
    CHECK_EQ(out[0], 'x');
}

/* --- the text and the round trip --------------------------------------------- */

TEST_CASE(the_text_is_format_1)
{
    const plane_t p = sample();
    const size_t n = plane_file_format(&p, g_text, PLANE_FILE_MAX + 1u);

    CHECK_EQ(n, sizeof(k_sample) - 1u + SUM_LINE);
    CHECK_EQ(strlen(g_text), n);
    CHECK(memcmp(g_text, k_sample, sizeof(k_sample) - 1u) == 0);
    char sum[SUM_LINE + 1u];
    (void)snprintf(sum, sizeof(sum), "checksum,%08lX\n",
                   (unsigned long)base_crc32_fast(0u, k_sample,
                                           sizeof(k_sample) - 1u));
    CHECK_STR_EQ(g_text + sizeof(k_sample) - 1u, sum);
}

TEST_CASE(a_small_buffer_gets_no_half_file)
{
    const plane_t p = sample();
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text));

    for (size_t cap = 1u; cap <= n; ++cap) {
        char *out = malloc(cap);
        REQUIRE_ALLOC(out);
        CHECK_EQ(plane_file_format(&p, out, cap), 0u);
        CHECK_EQ(out[0], '\0');
        free(out);
    }
    CHECK_EQ(plane_file_format(&p, g_text, n + 1u), n);
    CHECK_EQ(plane_file_format(&p, NULL, 10u), 0u);
    CHECK_EQ(plane_file_format(&p, g_text, 0u), 0u);
    CHECK_EQ(g_text[0], 'r');
    CHECK_EQ(plane_file_format(NULL, g_text, 10u), 0u);
    CHECK_STR_EQ(g_text, "");
}

static void round_trip(const plane_t *p)
{
    static char again[PLANE_FILE_MAX + 1u];
    plane_t q;

    memset(&q, 0xA5, sizeof(q));
    const size_t n = plane_file_format(p, g_text, PLANE_FILE_MAX + 1u);
    CHECK(n > 0u);
    const plane_file_res_t r = parse(g_text, n, &q);
    CHECK_EQ(r.err, PLANE_FILE_OK);
    CHECK_EQ(r.line, 0u);
    CHECK_EQ(r.rule, PLANE_OK);
    CHECK_EQ(r.key, PLANE_K_NONE);
    CHECK_EQ(r.group, PLANE_G_NONE);
    CHECK_EQ(r.who, PLANE_K_NONE);
    CHECK(same(p, &q));
    CHECK_EQ(plane_file_format(&q, again, sizeof(again)), n);
    CHECK_STR_EQ(again, g_text);
}

TEST_CASE(random_planes_come_back_as_they_were)
{
    g_seed = 20261222u;
    for (unsigned i = 0u; i < 6000u; ++i) {
        const plane_t p = random_plane((plane_type_t)(i % PLANE_TYPE_COUNT),
                                       false);
        round_trip(&p);
    }
}

TEST_CASE(the_longest_plane_fits_with_cr_lf)
{
    g_seed = 7u;
    for (unsigned t = 0u; t < PLANE_TYPE_COUNT; ++t) {
        const plane_t p = random_plane((plane_type_t)t, true);
        size_t lines = 0u;
        round_trip(&p);
        for (const char *c = g_text; *c != '\0'; ++c) {
            lines += (*c == '\n') ? 1u : 0u;
        }
        CHECK(strlen(g_text) + lines <= PLANE_FILE_MAX);
    }
}

TEST_CASE(a_hidden_position_is_not_in_the_file)
{
    plane_t p = sample();
    plane_t q;

    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 0u), PLANE_OK);
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text));
    CHECK(strstr(g_text, "TOW-00001") == NULL);
    CHECK_EQ(parse(g_text, n, &q).err, PLANE_FILE_OK);
    CHECK_EQ(plane_set_count(&q, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    const plane_pos_t *s = plane_pos(&q, PLANE_K_OTHER_1);
    CHECK(s != NULL && s->servo[0] == '\0');
}

/* --- the files of format 1 ----------------------------------------------------- */

/* fixtures/plane/<type>.csv, by plane_type_t: every count at its largest, so
 * every count, group and position has its word in a file.  The files are the
 * format: a change that rewrites one needs a new PLANE_FORMAT. */
static const struct {
    const char  *file;
    plane_tail_t tail;
    plane_run_t  run;
    bool         node;
} k_golden[PLANE_TYPE_COUNT] = {
    [PLANE_GLIDER]     = { "glider", PLANE_TAIL_V, PLANE_RUN_RUDDER_AUTO,
                           true },
    [PLANE_AEROBATICS] = { "aerobatics", PLANE_TAIL_CROSS,
                           PLANE_RUN_LIMIT_RUN, false },
    [PLANE_MOTOR]      = { "motor", PLANE_TAIL_T, PLANE_RUN_TEST, true },
    [PLANE_DELTA]      = { "delta", PLANE_TAIL_CROSS, PLANE_RUN_NONE, false },
    [PLANE_HELICOPTER] = { "helicopter", PLANE_TAIL_CROSS,
                           PLANE_RUN_LIMIT_RUN, true },
    [PLANE_SERVOS]     = { "servos", PLANE_TAIL_CROSS, PLANE_RUN_TEST,
                           false },
};

static plane_t golden(plane_type_t type)
{
    static const char *const runs[] = {
        "", "rudder auto", "limit run", "automatic test",
    };
    plane_t p;
    plane_key_t keys[PLANE_SHOWN_MAX];
    char text[SERVO_NAME_SIZE];

    CHECK_EQ(plane_init(&p, type), PLANE_OK);
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        plane_range_t r;
        if (plane_ask(type, (plane_ask_t)a, &r)) {
            CHECK_EQ(plane_set_count(&p, (plane_ask_t)a,
                                     (a == (unsigned)PLANE_ASK_TAIL)
                                         ? (unsigned)k_golden[type].tail
                                         : r.max), PLANE_OK);
        }
    }
    if (k_golden[type].node) {
        CHECK_EQ(plane_set_node(&p, ADDR, "RSN9"), PLANE_OK);
    }
    if (k_golden[type].run != PLANE_RUN_NONE) {
        CHECK_EQ(plane_start_batch(&p, k_golden[type].run, 12u), PLANE_OK);
    }
    plane_group_t groups[PLANE_GROUPS_MAX];
    const unsigned gn = (unsigned)plane_groups(&p, groups);
    for (unsigned i = 0u; i < gn; ++i) {
        const plane_goals_t g = {
            { (uint16_t)(200u + i), (uint16_t)(100u + i) },
            (uint8_t)(10u + i), (uint8_t)(5u + i), (uint16_t)(20u * i),
        };
        if (i != 1u) {
            CHECK_EQ(plane_set_goals(&p, groups[i], &g), PLANE_OK);
        }
    }
    const unsigned n = (unsigned)plane_list(&p, keys);
    for (unsigned i = 0u; i < n; ++i) {
        plane_pos_info_t info;
        const plane_key_t k = keys[i];

        CHECK(plane_pos_info(&p, k, &info));
        (void)snprintf(text, sizeof(text), "GOLD-%05u", i);
        CHECK_EQ(plane_set_servo(&p, k, text, NULL), PLANE_OK);
        CHECK_EQ(plane_set_port(&p, k, (i < plane_ports(&p)) ? i + 1u : 0u,
                                NULL), PLANE_OK);
        CHECK_EQ(plane_set_supply(&p, k, (i % 3u) ? k_supply[i % 4u] : 0u),
                 PLANE_OK);
        if (!info.hinge) {
            (void)snprintf(text, sizeof(text), "own name %u", i);
            CHECK_EQ(plane_set_name(&p, k, text), PLANE_OK);
        } else {
            const plane_learned_t l = { true, (uint8_t)(i & 1u),
                                        (i & 2u) != 0u,
                                        (uint8_t)((i >> 2) & 1u) };
            CHECK_EQ(plane_set_learned(&p, k, &l), PLANE_OK);
        }
        if (k_golden[type].run != PLANE_RUN_NONE) {
            (void)snprintf(text, sizeof(text), "%s_%03u.csv",
                           runs[k_golden[type].run], i);
            CHECK_EQ(plane_set_result(&p, k, (plane_state_t)(i % 4u),
                                      (i % 4u) ? text : ""), PLANE_OK);
        }
    }
    return p;
}

TEST_CASE(the_files_of_format_1_are_read_and_written_as_they_are)
{
    for (unsigned t = 0u; t < PLANE_TYPE_COUNT; ++t) {
        static char file[PLANE_FILE_MAX + 1u];
        char path[64];
        const plane_t want = golden((plane_type_t)t);
        plane_t got;

        (void)snprintf(path, sizeof(path), "fixtures/plane/%s.csv",
                       k_golden[t].file);
        FILE *f = fopen(path, "rb");
        CHECK(f != NULL);
        if (f == NULL) {
            continue;
        }
        const size_t n = fread(file, 1u, sizeof(file) - 1u, f);
        (void)fclose(f);
        file[n] = '\0';
        CHECK_EQ(plane_file_format(&want, g_text, PLANE_FILE_MAX + 1u), n);
        CHECK_STR_EQ(g_text, file);
        const plane_file_res_t r = parse(file, n, &got);
        CHECK_EQ(r.err, PLANE_FILE_OK);
        CHECK(r.err == PLANE_FILE_OK && same(&want, &got));
    }
}

/* --- what a person may change ------------------------------------------------ */

static void taken(size_t len)
{
    const plane_t want = sample();
    plane_t p;
    const plane_file_res_t r = parse(g_text, len, &p);

    CHECK_EQ(r.err, PLANE_FILE_OK);
    CHECK(r.err == PLANE_FILE_OK && same(&want, &p));
}

/* g_text of @p len bytes with CR LF for each LF. */
static size_t crlf(size_t len)
{
    static char out[sizeof(g_text)];
    size_t n = 0u;

    for (size_t i = 0u; i < len; ++i) {
        if (g_text[i] == '\n') {
            out[n++] = '\r';
        }
        out[n++] = g_text[i];
    }
    memcpy(g_text, out, n);
    return n;
}

TEST_CASE(line_ends_comments_and_a_byte_order_mark_are_taken)
{
    const plane_t p = sample();
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text));

    taken(n);
    taken(n - 1u);                          /* the last LF missing */
    taken(n - SUM_LINE);                    /* edited: no checksum */
    taken(n - SUM_LINE - 1u);
    taken(crlf(n));
    (void)plane_file_format(&p, g_text + 3, sizeof(g_text) - 3u);
    memcpy(g_text, "\xEF\xBB\xBF", 3u);
    taken(n + 3u);
    (void)plane_file_format(&p, g_text, sizeof(g_text));
    memcpy(g_text + n, "\n\r\n\n", 4u);
    taken(n + 4u);                          /* empty lines after it */
    taken(edited("flaps,1\n", "\n# Fl\xC3\xBCgel, 2 \n\r\nflaps,1\n"));
    taken(edited("KST_X10-0000A,S1", "kst_x10-0000a,S1"));
    taken(edited("ailerons,20.0,12.0,10,0.5,45", "ailerons,20,12,010,0.5,045"));
    taken(edited("batch,007", "batch,7"));
    taken(edited("flaps,,,,,\nelevators,,,,,\n",
                 "elevators,,,,,\nflaps,,,,,\n"));
    /* The lines in another order. */
    taken(edited("ailerons,1\nflaps,1\n", "flaps,1\nailerons,1\n"));
    taken(edited("flap_l1,,,,,,,,open,\nflap_r1,,,,,,,,open,\n",
                 "flap_r1,,,,,,,,open,\nflap_l1,,,,,,,,open,\n"));
}

TEST_CASE(the_empty_cells_of_a_spreadsheet_are_taken)
{
    /* Every line filled up to 10 cells, and one line more than that. */
    for (unsigned more = 0u; more < 3u; ++more) {
        const char *s = k_sample;
        size_t n = 0u;
        while (*s != '\0') {
            const size_t len = strcspn(s, "\n");
            unsigned cells = 1u;
            for (size_t i = 0u; i < len; ++i) {
                cells += (s[i] == ',') ? 1u : 0u;
            }
            memcpy(g_text + n, s, len);
            n += len;
            for (; cells < 10u + more; ++cells) {
                g_text[n++] = ',';
            }
            g_text[n++] = '\n';
            s += len + 1u;
        }
        memcpy(g_text + n, ",,,,\n", 5u);
        taken(n);
        taken(n + 5u);
        taken(crlf(n + 5u));
    }
    /* A cell behind the last one that is not empty is no padding. */
    (void)refused_edit("skipped,", "skipped,,,x", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("flaps,1", "flaps,1,,x", PLANE_FILE_ERR_MALFORMED);
}

/* --- refusals ---------------------------------------------------------------- */

TEST_CASE(a_null_or_shared_room_is_refused)
{
    plane_t p = sample();
    const plane_t was = p;

    CHECK_EQ(plane_file_parse(NULL, 3u, &p, &g_work).err,
             PLANE_FILE_ERR_ARG);
    CHECK_EQ(plane_file_parse("a", 1u, NULL, &g_work).err,
             PLANE_FILE_ERR_ARG);
    CHECK_EQ(plane_file_parse("a", 1u, &p, NULL).err, PLANE_FILE_ERR_ARG);
    CHECK_EQ(plane_file_parse("a", 1u, &p, &p).err, PLANE_FILE_ERR_ARG);
    CHECK(same(&p, &was));
}

TEST_CASE(another_file_a_newer_and_a_large_one_are_refused)
{
    (void)snprintf(g_text, sizeof(g_text), "%s", k_sample);
    (void)refused(0u, PLANE_FILE_ERR_NOT_PLANE, 1u);
    (void)refused_edit("rcbench plane", "rcbench settings",
                       PLANE_FILE_ERR_NOT_PLANE);
    (void)refused_edit("format 1", "format 2", PLANE_FILE_ERR_NEWER);
    (void)refused_edit("format 1", "format 999", PLANE_FILE_ERR_NEWER);
    (void)refused_edit("format 1", "format 0", PLANE_FILE_ERR_VERSION);
    (void)refused_edit("format 1", "format ", PLANE_FILE_ERR_VERSION);
    (void)refused_edit("format 1", "format 1a", PLANE_FILE_ERR_VERSION);
    (void)refused_edit("format 1", "format 1000", PLANE_FILE_ERR_VERSION);

    size_t n = edited("# up_left_deg", "# up_left_deg");
    memset(g_text + n, '\n', PLANE_FILE_MAX + 1u - n);
    taken(PLANE_FILE_MAX);
    (void)refused(PLANE_FILE_MAX + 1u, PLANE_FILE_ERR_OVERSIZED, 0u);
}

TEST_CASE(a_wrong_checksum_or_more_after_the_end_is_refused)
{
    const plane_t p = sample();
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text));
    const unsigned at = line_of("end\n") + 1u;

    g_text[n - 2u] = (g_text[n - 2u] == '0') ? '1' : '0';
    (void)refused(n, PLANE_FILE_ERR_CHECKSUM, at);
    (void)plane_file_format(&p, g_text, sizeof(g_text));
    memcpy(strstr(g_text, "S1,7.4"), "S1,8.4", 6u);
    (void)refused(n, PLANE_FILE_ERR_CHECKSUM, at);
    (void)plane_file_format(&p, g_text, sizeof(g_text));
    memmove(g_text + n, g_text + n - SUM_LINE, SUM_LINE);
    (void)refused(n + SUM_LINE, PLANE_FILE_ERR_CHECKSUM, at + 1u);
    (void)refused(edited("end\n", "end\n# more\n"),
                  PLANE_FILE_ERR_CHECKSUM, at);
}

TEST_CASE(a_line_out_of_place_is_refused)
{
    (void)refused_edit("type,glider\n", "", PLANE_FILE_ERR_MISSING);
    (void)refused_edit("type,glider\n", "flaps,1\ntype,glider\n",
                       PLANE_FILE_ERR_MISSING);
    (void)refused(edited("type,glider\n", "type,glider\ntype,glider\n"),
                  PLANE_FILE_ERR_TWICE, line_of("target,"));
    (void)refused(edited("target,node\n", "target,node\ntarget,node\n"),
                  PLANE_FILE_ERR_TWICE, line_of("node_address"));
    (void)refused_edit("node_name,RSN9 DISCUS", "node_address," ADDR,
                       PLANE_FILE_ERR_TWICE);
    (void)refused_edit("flaps,1", "ailerons,1", PLANE_FILE_ERR_TWICE);
    (void)refused_edit("node_address," ADDR "\n", "",
                       PLANE_FILE_ERR_MISSING);
    (void)refused_edit("target,node\n", "", PLANE_FILE_ERR_KEY);
    (void)refused_edit("ailerons,1", "elevons,1", PLANE_FILE_ERR_KEY);
    (void)refused_edit("ailerons,1", "elevators,1", PLANE_FILE_ERR_KEY);
    (void)refused_edit("ailerons,1", "Ailerons,1", PLANE_FILE_ERR_KEY);
    (void)refused_edit("ailerons,1", "ailerons", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("run,rudder_auto", "batch,007",
                       PLANE_FILE_ERR_MISSING);
    (void)refused_edit("batch,007", "run,test", PLANE_FILE_ERR_TWICE);
    (void)refused(edited("batch,007\n", "batch,007\nbatch,007\n"),
                  PLANE_FILE_ERR_TWICE, line_of("group,"));
    (void)refused(edited("target,node", "target,bench"), PLANE_FILE_ERR_KEY,
                  line_of("node_address"));
    /* A line missing is told at the head of the groups. */
    const unsigned head = line_of("group,") - 1u;
    (void)refused(edited("flaps,1\n", ""), PLANE_FILE_ERR_MISSING, head);
    (void)refused(edited("others,1\n", ""), PLANE_FILE_ERR_MISSING, head);
    (void)refused(edited("batch,007\n", ""), PLANE_FILE_ERR_MISSING, head);
    (void)refused(edited("node_name,RSN9 DISCUS\n", ""),
                  PLANE_FILE_ERR_MISSING, head);
    /* Without its head a table's rows are no lines of the part before it. */
    (void)refused(edited(GROUPS, ""), PLANE_FILE_ERR_MALFORMED, head + 1u);
    (void)refused(edited(COLUMNS, ""), PLANE_FILE_ERR_MALFORMED,
                  line_of(COLUMNS));
    (void)refused_edit(GROUPS "ailerons,20.0,12.0,10,0.5,45\nflaps,,,,,\n"
                       "elevators,,,,,\nrudders,25.0,25.0,0,1.0,\n", "",
                       PLANE_FILE_ERR_MISSING);
    (void)refused(edited(GROUPS, GROUPS GROUPS), PLANE_FILE_ERR_KEY,
                  head + 2u);
    (void)refused(edited(COLUMNS, COLUMNS COLUMNS), PLANE_FILE_ERR_KEY,
                  line_of(COLUMNS) + 1u);
    /* `end` before the positions. */
    (void)edited(COLUMNS, "end\n");
    const size_t n = (size_t)(strstr(g_text, "end\n") - g_text) + 4u;
    (void)refused(n, PLANE_FILE_ERR_MISSING, line_of(COLUMNS));
}

TEST_CASE(a_value_that_is_none_is_refused)
{
    char long_name[48];

    (void)refused_edit("type,glider", "type,Glider", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("target,node", "target,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("tail,cross", "tail,0", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("flaps,1", "flaps,-1", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("flaps,1", "flaps,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("flaps,1", "flaps,0001", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("run,rudder_auto", "run,auto", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("batch,007", "batch,none", PLANE_FILE_ERR_VALUE);
    (void)refused(edited("run,rudder_auto", "run,none"),
                  PLANE_FILE_ERR_VALUE, line_of("batch,"));
    (void)refused_edit("batch,007", "batch,1000", PLANE_FILE_ERR_VALUE);
    rule_edit("flaps,1", "flaps,3", PLANE_ERR_COUNT);
    rule_edit(ADDR, "A0:B1:C2:7F:3A:10", PLANE_ERR_ADDR);
    rule_edit("RSN9 DISCUS", "RSN9 DISCUS ", PLANE_ERR_NODE_NAME);
    memset(long_name, 'A', sizeof(long_name));
    long_name[31] = '\0';
    rule_edit("RSN9 DISCUS", long_name, PLANE_ERR_NODE_NAME);
    long_name[31] = 'A';
    long_name[32] = '\0';
    (void)refused_edit("RSN9 DISCUS", long_name, PLANE_FILE_ERR_VALUE);
}

TEST_CASE(a_group_is_held_to_its_cells)
{
    static const char wing[] = "20.0,12.0,10,0.5,45";
    plane_file_res_t r;

    (void)refused_edit("flaps,,,,,", "flaps,,,,", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("flaps,,,,,", "flaps,,,,,,1",
                       PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("flaps,,,,,", "flap,,,,,", PLANE_FILE_ERR_KEY);
    (void)refused_edit("flaps,,,,,", "airbrakes,,,,,", PLANE_FILE_ERR_KEY);
    r = refused_edit("elevators,,,,,", "flaps,,,,,", PLANE_FILE_ERR_TWICE);
    CHECK_EQ(r.group, PLANE_G_FLAPS);
    CHECK_EQ(r.key, PLANE_K_NONE);
    r = refused(edited("rudders,25.0,25.0,0,1.0,\n", ""),
                PLANE_FILE_ERR_MISSING, line_of(COLUMNS) - 1u);
    CHECK_EQ(r.group, PLANE_G_RUDDERS);

    (void)refused_edit(wing, "20.0,12.0,,0.5,45", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit(wing, ",12.0,10,0.5,45", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit(wing, ",,,,45", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit(wing, ",,,,5", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("20.0,", "20.05,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("20.0,", "20.,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("20.0,", ".5,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("12.0,", "12.x,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",10,0.5", ",1.0,0.5", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",10,0.5", ",10,half", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("0.5,45", "0.5,0", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("0.5,45", "0.5,4.5", PLANE_FILE_ERR_VALUE);
    rule_edit("0.5,45", "0.5,501", PLANE_ERR_LENGTH);
    rule_edit("0.5,45", "0.5,9", PLANE_ERR_LENGTH);
    rule_edit("20.0,", "0.4,", PLANE_ERR_THROW);
    rule_edit("20.0,", "90.1,", PLANE_ERR_THROW);
    rule_edit("20.0,", "999.9,", PLANE_ERR_THROW);
    rule_edit(",10,0.5", ",51,0.5", PLANE_ERR_RESERVE);
    rule_edit(",10,0.5", ",256,0.5", PLANE_ERR_RESERVE);
    rule_edit(",10,0.5", ",266,0.5", PLANE_ERR_RESERVE);
    rule_edit(",10,0.5", ",10,5.1", PLANE_ERR_TOLERANCE);
    rule_edit(",10,0.5", ",10,26.1", PLANE_ERR_TOLERANCE);
    r = refused_edit("12.0,", "1.0,", PLANE_FILE_ERR_RULE);
    CHECK_EQ(r.rule, PLANE_ERR_THROW_SMALL);
    CHECK_EQ(r.group, PLANE_G_AILERONS);
}

TEST_CASE(a_row_is_held_to_its_cells)
{
    plane_file_res_t r;

    (void)refused_edit("flap_l1,,", "flap_l1,", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("flap_l1", "flap_l9", PLANE_FILE_ERR_KEY);
    (void)refused_edit("flap_l1", "flap_l2", PLANE_FILE_ERR_KEY);
    r = refused_edit("flap_r1", "flap_l1", PLANE_FILE_ERR_TWICE);
    CHECK_EQ(r.key, PLANE_K_FLAP_L1);
    r = refused(edited("flap_l1,,,,,,,,open,\n", ""),
                PLANE_FILE_ERR_MISSING, line_of("end\n") - 1u);
    CHECK_EQ(r.key, PLANE_K_FLAP_L1);

    r = refused_edit("KST_X10-0000B", "KST_X10-0000A", PLANE_FILE_ERR_RULE);
    CHECK_EQ(r.rule, PLANE_ERR_SERVO_TAKEN);
    CHECK_EQ(r.key, PLANE_K_AILERON_R1);
    CHECK_EQ(r.who, PLANE_K_AILERON_L1);
    r = refused_edit(",S4,", ",S1,", PLANE_FILE_ERR_RULE);
    CHECK_EQ(r.rule, PLANE_ERR_PORT_TAKEN);
    CHECK_EQ(r.who, PLANE_K_AILERON_L1);
    rule_edit("tow hook", "tow hook.", PLANE_ERR_NAME);
    rule_edit("tow hook", "a tow hook of 24 bytes..", PLANE_ERR_NAME);
    (void)refused_edit("tow hook", "a tow hook of 32 bytes and more.",
                       PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",7.4,", ",0,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",7.4,", ",7.4V,", PLANE_FILE_ERR_VALUE);
    rule_edit(",7.4,", ",8.5,", PLANE_ERR_SUPPLY);
    rule_edit(",7.4,", ",5.0,", PLANE_ERR_SUPPLY);
    rule_edit(",7.4,", ",30.0,", PLANE_ERR_SUPPLY);
    rule_edit("flap_l1,,,,", "flap_l1,,,,6.0", PLANE_ERR_NO_SERVO);
    rule_edit("KST_X10-0000A", "KST_X10-000A", PLANE_ERR_SERVO);
    (void)refused_edit("KST_X10-0000A",
                       "KST_X10_KST_X10_KST_X10_KST-0000A",
                       PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",S4,", ",P4,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",S4,", ",4,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",S4,", ",S,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",S4,", ",S0,", PLANE_FILE_ERR_VALUE);
    (void)refused_edit(",S4,", ",S10,", PLANE_FILE_ERR_VALUE);

    (void)refused_edit("x,+,up", "x,,up", PLANE_FILE_ERR_MALFORMED);
    (void)refused_edit("x,+,up", "z,+,up", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("x,+,up", "x,1,up", PLANE_FILE_ERR_VALUE);
    (void)refused_edit("x,+,up", "x,+,left", PLANE_FILE_ERR_VALUE);
    rule_edit("rudder_1,,,,,,,", "rudder_1,,,,,x,+,up", PLANE_ERR_NO_SERVO);
    rule_edit("TOW-00001,,,,,", "TOW-00001,,,x,+,up", PLANE_ERR_NO_HINGE);
    rule_edit("rudder auto_003.csv", "limit run_003.csv", PLANE_ERR_RUN);
    const plane_file_res_t none =
        refused(edited("run,rudder_auto\nbatch,007", "run,none\nbatch,none"),
                PLANE_FILE_ERR_RULE, line_of("aileron_l1"));
    CHECK_EQ(none.rule, PLANE_ERR_NO_BATCH);
    (void)refused_edit("skipped", "done", PLANE_FILE_ERR_VALUE);
    rule_edit("skipped", "passed", PLANE_ERR_NO_SERVO);
    rule_edit("rudder auto_007.csv", "rudder auto_007.txt", PLANE_ERR_RUN);
    (void)refused_edit("rudder auto_007.csv",
                       "rudder auto_007 of the DISCUS 3m.csv",
                       PLANE_FILE_ERR_VALUE);
}

TEST_CASE(the_last_position_is_held_as_the_others)
{
    const plane_t p = golden(PLANE_AEROBATICS);
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text)) - SUM_LINE;
    char *row = strstr(g_text, "rudder_2");
    unsigned line = 1u;

    CHECK(row != NULL);
    if (row == NULL) {
        return;
    }
    for (const char *c = g_text; c < row; ++c) {
        line += (*c == '\n') ? 1u : 0u;
    }
    row[7] = '3';
    (void)refused(n, PLANE_FILE_ERR_KEY, line);
    memcpy(row, "end\n", 4u);
    const plane_file_res_t r = refused((size_t)(row - g_text) + 4u,
                                       PLANE_FILE_ERR_MISSING, line);
    CHECK_EQ(r.key, PLANE_K_RUDDER_2);
}

TEST_CASE(a_nul_in_a_cell_is_refused)
{
    const unsigned line = line_of("KST_X10-0000A");
    const size_t n = edited("KST_X10-0000A", "KST_X10-0000A#");

    *strchr(strstr(g_text, "0000A"), '#') = '\0';
    (void)refused(n, PLANE_FILE_ERR_VALUE, line);
}

/* --- changed files ------------------------------------------------------------ */

/* Whatever the bytes, the reader takes a plane its own writer brings back,
 * or refuses with a line of the file and leaves the plane alone. */
static bool held(const char *text, size_t len)
{
    static plane_t out;
    static plane_t was;
    static char again[PLANE_FILE_MAX + 1u];

    memset(&out, 0xA5, sizeof(out));
    memset(&was, 0xA5, sizeof(was));
    const plane_file_res_t r = parse(text, len, &out);
    if (r.err != PLANE_FILE_OK) {
        unsigned lines = 1u;
        for (size_t i = 0u; i < len; ++i) {
            lines += (text[i] == '\n') ? 1u : 0u;
        }
        CHECK(memcmp(&out, &was, sizeof(out)) == 0);
        CHECK(r.line <= lines);
        CHECK_EQ(r.line == 0u, r.err == PLANE_FILE_ERR_OVERSIZED);
        CHECK_EQ(r.rule != PLANE_OK, r.err == PLANE_FILE_ERR_RULE);
        return false;
    }
    const size_t n = plane_file_format(&out, again, sizeof(again));
    CHECK(n > 0u);
    CHECK_EQ(parse(again, n, &was).err, PLANE_FILE_OK);
    CHECK(same(&out, &was));
    /* No servo and no port twice. */
    for (unsigned a = 0u; a < PLANE_KEYS; ++a) {
        for (unsigned b = 0u; b < a; ++b) {
            CHECK(out.pos[a].servo[0] == '\0'
                  || strcmp(out.pos[a].servo, out.pos[b].servo) != 0);
            CHECK(out.pos[a].port == PLANE_PORT_NONE
                  || out.pos[a].port != out.pos[b].port);
        }
    }
    return true;
}

TEST_CASE(a_changed_byte_is_refused_by_the_checksum)
{
    static char text[PLANE_FILE_MAX + 1u];
    const plane_t p = sample();
    const size_t n = plane_file_format(&p, text, sizeof(text));

    for (size_t i = 0u; i < n; ++i) {
        const char was = text[i];
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            text[i] = (char)((unsigned char)was ^ (1u << bit));
            CHECK(!held(text, n));
        }
        text[i] = was;
    }
}

TEST_CASE(a_cut_file_is_refused)
{
    const plane_t p = sample();
    const size_t n = plane_file_format(&p, g_text, sizeof(g_text));
    const size_t whole = n - SUM_LINE;       /* up to `end` and its LF */

    for (size_t len = 0u; len < n - 1u; ++len) {
        const bool complete = len == whole || len == whole - 1u;
        CHECK_EQ(held(g_text, len), complete);
    }
    /* Any cut before `end` says so, or that it is no plane's file. */
    for (size_t len = strlen("rcbench plane, format 1"); len < whole - 1u;
         ++len) {
        plane_t out;
        CHECK_EQ(parse(g_text, len, &out).err, PLANE_FILE_ERR_TRUNCATED);
    }
}

/* One random edit of @p text; its new length. */
static size_t mutate(char *text, size_t len, size_t cap)
{
    static const char chars[] = ",,,\n\n#.0123456789SPxy+-abenopst\r\xEF";
    const size_t at = rnd((uint32_t)len);
    size_t from = at;
    size_t to = at;

    /* The line around the place. */
    while (from > 0u && text[from - 1u] != '\n') {
        --from;
    }
    while (to < len && text[to] != '\n') {
        ++to;
    }
    to += (to < len) ? 1u : 0u;
    const size_t line = to - from;
    switch (rnd(5u)) {
    case 0u:                                  /* a character replaced */
        text[at] = chars[rnd(sizeof(chars) - 1u)];
        return len;
    case 1u:                                  /* one put in */
        if (len + 1u > cap) {
            return len;
        }
        memmove(text + at + 1u, text + at, len - at);
        text[at] = chars[rnd(sizeof(chars) - 1u)];
        return len + 1u;
    case 2u:                                  /* one taken out */
        memmove(text + at, text + at + 1u, len - at - 1u);
        return len - 1u;
    case 3u:                                  /* a line twice */
        if (len + line > cap) {
            return len;
        }
        memmove(text + to, text + from, len - from);
        return len + line;
    default:                                  /* a line taken out */
        memmove(text + from, text + to, len - to);
        return len - line;
    }
}

TEST_CASE(random_edits_are_taken_whole_or_refused)
{
    static char text[2u * PLANE_FILE_MAX];
    unsigned took = 0u;
    unsigned refusals = 0u;

    g_seed = 99u;
    for (unsigned i = 0u; i < 60000u; ++i) {
        const plane_t p = random_plane((plane_type_t)rnd(PLANE_TYPE_COUNT),
                                       false);
        size_t n = plane_file_format(&p, text, sizeof(text));
        /* Without its checksum the rules alone decide. */
        n -= (rnd(8u) != 0u) ? SUM_LINE : 0u;
        for (unsigned k = 1u + rnd(4u); k > 0u && n > 1u; --k) {
            n = mutate(text, n, sizeof(text));
        }
        if (held(text, n)) {
            ++took;
        } else {
            ++refusals;
        }
    }
    /* Both ways are met: neither is a corner the edits miss. */
    CHECK(took > 1000u);
    CHECK(refusals > 1000u);
}

TEST_CASE(random_bytes_are_refused)
{
    static char text[PLANE_FILE_MAX + 8u];

    g_seed = 5u;
    for (unsigned i = 0u; i < 3000u; ++i) {
        const size_t n = rnd(sizeof(text) + 1u);
        for (size_t k = 0u; k < n; ++k) {
            text[k] = (char)rnd(256u);
        }
        CHECK(!held(text, n));
        memcpy(text, "rcbench plane, format 1\n", 24u);
        CHECK(!held(text, n));
    }
}

int main(void)
{
    RUN(a_plane_is_a_folder_under_planes);
    RUN(a_name_the_card_does_not_take_is_refused);
    RUN(the_text_is_format_1);
    RUN(a_small_buffer_gets_no_half_file);
    RUN(random_planes_come_back_as_they_were);
    RUN(the_longest_plane_fits_with_cr_lf);
    RUN(a_hidden_position_is_not_in_the_file);
    RUN(the_files_of_format_1_are_read_and_written_as_they_are);
    RUN(line_ends_comments_and_a_byte_order_mark_are_taken);
    RUN(the_empty_cells_of_a_spreadsheet_are_taken);
    RUN(a_null_or_shared_room_is_refused);
    RUN(another_file_a_newer_and_a_large_one_are_refused);
    RUN(a_wrong_checksum_or_more_after_the_end_is_refused);
    RUN(a_line_out_of_place_is_refused);
    RUN(a_value_that_is_none_is_refused);
    RUN(a_group_is_held_to_its_cells);
    RUN(a_row_is_held_to_its_cells);
    RUN(the_last_position_is_held_as_the_others);
    RUN(a_nul_in_a_cell_is_refused);
    RUN(a_changed_byte_is_refused_by_the_checksum);
    RUN(a_cut_file_is_refused);
    RUN(random_edits_are_taken_whole_or_refused);
    RUN(random_bytes_are_refused);
    return test_summary("plane_file");
}
