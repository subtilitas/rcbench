/**
 * @file
 * @brief A batch's file (plane_batch_file.h) and its two requests on the card
 *         (plane_store.h): every cell there and back, a damaged file refused
 *         whole, the card pulled at each call of a save.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_rig.h"

#include <stdio.h>

#include "plane_batch.h"
#include "plane_batch_file.h"
#include "plane_card_rig.h"

static char g_text[PLANE_STORE_BUF + 8u];
static plane_t g_p;
static plane_batch_data_t g_d, g_e;
static plane_done_t g_done;

/* A full glider, each row filled to its longest. */
static void full(bool node)
{
    g_p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_AILERONS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_FLAPS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_AIRBRAKES, 1u), PLANE_OK);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_OTHERS, 4u), PLANE_OK);
    if (node) {
        CHECK_EQ(plane_set_node(&g_p, ADDR, ""), PLANE_OK);
    }
    CHECK_EQ(plane_start_batch(&g_p, PLANE_RUN_RUDDER_AUTO, 999u), PLANE_OK);
    memset(&g_d, 0, sizeof(g_d));
    g_d.number = 999u;
    g_d.run = PLANE_RUN_RUDDER_AUTO;
    g_d.writes = true;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&g_p, keys);
    CHECK_EQ(n, 16u);
    for (size_t i = 0; i < n; ++i) {
        CHECK_EQ(plane_set_servo(&g_p, keys[i], id_of(65000u + (unsigned)i),
                                 NULL), PLANE_OK);
        plane_row_t *r = &g_d.row[keys[i]];
        memcpy(r->servo, g_p.pos[keys[i]].servo, sizeof(r->servo));
        r->port = (uint8_t)(1u + i % (node ? 9u : 4u));
        r->state = (uint8_t)(i % PLANE_STATE_COUNT);
        r->code = 318u;
        r->goals_known = true;
        r->goals = (plane_goals_t){ { 900u, 899u }, 50u, 50u, 0u };
        r->throws = r->ends = r->idle = true;
        r->throw_ddeg[0] = -900;
        r->throw_ddeg[1] = 5;
        r->end_us[0] = 1000u;
        r->end_us[1] = 2000u;
        r->bound = (uint8_t)(1u + i % 4u);
        r->bind_us[0] = 65535u;
        r->bind_us[1] = 1u;
        r->idle_ma = 12345u;
        r->peak_ma = 12345u;
        r->maker = PLANE_MAKER_HITEC_D;
        r->ident = (servo_ident_t){ .known = true, .family = 2u,
                                    .model = "HS-5645MG-ABCDEF",
                                    .unit = "1234567", .range = true,
                                    .value = { 65535u, 0u },
                                    .pulse_dus = { 15000u, 9000u, 21000u },
                                    .reversion = true, .drive = 2u };
        (void)snprintf(r->run, sizeof(r->run), "rudder auto_999.csv");
        r->line = true;
        r->line_ddeg = -299;
        r->travel_ms = 65535u;
        r->hold_ma = r->free_ma[0] = r->free_ma[1] = 12345u;
        r->way = 2u;
        r->own = node;
        r->supply_dv = 84u;
        r->restore[0] = r->restore[1] = 65535u;
        r->left_pct[0] = 100u;
        r->left_pct[1] = 1u;
        r->center = PLANE_CENTER_STRAIGHT;
        r->center_was_dus = 65535u;
        r->no_angles = true;
        r->used_pct[0] = 999u;
        r->used_pct[1] = 1u;
        r->arm_x10 = 99u;
        r->horn_x10 = 1u;
    }
}

/** @brief The text as an older format has it: format 4 without the linkage
 *         check's cells, format 3 without `angles` too,
 *         format 2 without the cells after `restore_2`, format 1 without the line `plane` and the cells
 *         after the run.  The checksum goes, as after an edit.
 *  @param t The text.  @param n Its length.  @param format 1 to 4.
 *  @return The new length. */
static size_t as_format(char *t, size_t n, unsigned format)
{
    const unsigned cells = format == 1u ? 30u : format == 2u ? 40u
                           : format == 3u ? 44u : 45u;
    static char out[PLANE_STORE_BUF + 8u];
    size_t k = 0u, from = 0u;
    for (size_t i = 0u; i < n; ++i) {
        if (t[i] != '\n') {
            continue;
        }
        size_t end = i;
        const char *line = t + from;
        const bool head = strncmp(line, "position,", 9u) == 0;
        unsigned commas = 0u;
        for (size_t c = from; c < i && line[0] != '#'; ++c) {
            commas += t[c] == ',' ? 1u : 0u;
            if (commas == cells) {
                end = c;
                break;
            }
        }
        CHECK(!head || end < i);
        if ((format != 1u || strncmp(line, "plane,", 6u) != 0)
            && strncmp(line, "checksum,", 9u) != 0) {
            memcpy(out + k, line, end - from);
            k += end - from;
            out[k++] = '\n';
        }
        from = i + 1u;
    }
    out[k] = '\0';
    char *f = strstr(out, "format 5");
    REQUIRE_ALLOC(f);
    f[7] = (char)('0' + format);
    memcpy(t, out, k + 1u);
    return k;
}

/* The glider's position in place @p i. */
static plane_key_t keys_at(size_t i)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    return i < plane_list(&g_p, keys) ? keys[i] : PLANE_K_NONE;
}

/* Whether two batches are the same, every cell of them: as text. */
static bool same(const plane_batch_data_t *a, const plane_batch_data_t *b)
{
    static char x[PLANE_STORE_BUF], y[PLANE_STORE_BUF];
    const size_t n = plane_batch_format(&g_p, a, x, sizeof(x));
    return n > 0u && plane_batch_format(&g_p, b, y, sizeof(y)) == n
           && memcmp(x, y, n) == 0;
}

TEST_CASE(every_cell_comes_back)
{
    for (int node = 0; node < 2; ++node) {
        full(node != 0);
        const size_t n = plane_batch_format(&g_p, &g_d, g_text,
                                            PLANE_BATCH_MAX + 1u);
        CHECK(n > 0u && n <= PLANE_BATCH_MAX);
        const plane_file_res_t r = plane_batch_parse(g_text, n, &g_p, &g_e);
        CHECK_EQ(r.err, PLANE_FILE_OK);
        CHECK(same(&g_d, &g_e));
        const plane_row_t *w = &g_e.row[PLANE_K_AILERON_L1];
        CHECK_EQ(w->throw_ddeg[0], -900);
        CHECK_EQ(w->throw_ddeg[1], 5);
        CHECK_EQ(w->goals.throw_ddeg[1], 899u);
        CHECK_EQ(w->ident.pulse_dus[2], 21000u);
        CHECK_EQ(w->ident.value[0], 65535u);
        CHECK(w->ident.reversion);
        CHECK_STR_EQ(w->ident.model, "HS-5645MG-ABCDEF");
        CHECK_STR_EQ(w->ident.unit, "1234567");
        CHECK_EQ(w->idle_ma, 12345u);
        CHECK_EQ(w->bind_us[0], 65535u);
        CHECK_EQ(w->bind_us[1], 1u);
        CHECK(w->line);
        CHECK_EQ(w->line_ddeg, -299);
        CHECK_EQ(w->travel_ms, 65535u);
        CHECK_EQ(w->hold_ma, 12345u);
        CHECK_EQ(w->free_ma[1], 12345u);
        CHECK_EQ(w->way, 2u);
        CHECK_EQ(w->own, node != 0);
        CHECK_EQ(w->supply_dv, 84u);
        CHECK_EQ(w->restore[0], 65535u);
        CHECK_EQ(w->restore[1], 65535u);
        CHECK_EQ(w->left_pct[0], 100u);
        CHECK_EQ(w->left_pct[1], 1u);
        CHECK_EQ(w->center, PLANE_CENTER_STRAIGHT);
        CHECK_EQ(w->center_was_dus, 65535u);
        CHECK_EQ(w->used_pct[0], 999u);
        CHECK_EQ(w->used_pct[1], 1u);
        CHECK_EQ(w->arm_x10, 99u);
        CHECK_EQ(w->horn_x10, 1u);
        CHECK(g_e.shape.known);
        CHECK_EQ(g_e.shape.target, node != 0 ? PLANE_ON_NODE : PLANE_ON_BENCH);
        CHECK_EQ(g_e.shape.count[PLANE_ASK_OTHERS], 4u);
        CHECK_EQ(g_e.row[keys_at(3u)].bound, 4u);
        CHECK_EQ(g_e.row[keys_at(4u)].state, PLANE_FREE);
        CHECK_EQ(g_e.row[keys_at(5u)].state, PLANE_BINDS);
        CHECK_EQ(plane_batch_format(&g_p, &g_d, g_text, n), 0u);
    }
    /* Nothing measured: empty cells, and nothing comes back. */
    memset(g_d.row, 0, sizeof(g_d.row));
    memcpy(g_d.row[PLANE_K_AILERON_L1].servo,
           g_p.pos[PLANE_K_AILERON_L1].servo, SERVO_ID_SIZE);
    size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    CHECK(same(&g_d, &g_e));
    CHECK(!g_e.row[PLANE_K_AILERON_L1].ident.known);
    CHECK(!g_e.row[PLANE_K_AILERON_L1].idle);
    /* A comma in what a servo tells breaks no row. */
    g_d.row[PLANE_K_AILERON_L1].ident = (servo_ident_t){ .known = true,
                                                         .model = "A,B" };
    n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    CHECK_STR_EQ(g_e.row[PLANE_K_AILERON_L1].ident.model, "A_B");
}

/* A file of the panel's image before: read, and what it does not say is not
 * known. */
TEST_CASE(format_1_is_still_read)
{
    for (int node = 0; node < 2; ++node) {
        full(node != 0);
        size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
        n = as_format(g_text, n, 1u);
        CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
        const plane_row_t *w = &g_e.row[PLANE_K_AILERON_L1];
        CHECK_STR_EQ(w->run, "rudder auto_999.csv");
        CHECK_EQ(w->throw_ddeg[0], -900);
        CHECK(!w->line && !w->own && w->travel_ms == 0u && w->hold_ma == 0u);
        CHECK_EQ(w->way, 0u);
        CHECK_EQ(w->restore[0], 0u);
        CHECK_EQ(w->left_pct[0] + w->left_pct[1], 0u);
        CHECK(!g_e.shape.known);
        /* What its throws were read about stays unknown in format 5. */
        CHECK(w->line_unknown);
        static char t[PLANE_BATCH_MAX + 1u];
        static plane_batch_data_t two;
        const size_t m = plane_batch_format(&g_p, &g_e, t, sizeof(t));
        CHECK(strstr(t, ",unknown,") != NULL);
        CHECK_EQ(plane_batch_parse(t, m, &g_p, &two).err, PLANE_FILE_OK);
        CHECK(two.row[PLANE_K_AILERON_L1].line_unknown);
        CHECK(!two.row[PLANE_K_AILERON_L1].line);
        /* Alone too: the letter of a port says the target. */
        CHECK_EQ(plane_batch_parse(g_text, n, NULL, &g_e).err, PLANE_FILE_OK);
        CHECK_EQ(g_e.shape.target, node != 0 ? PLANE_ON_NODE : PLANE_ON_BENCH);
        /* A cell more than format 1 has. */
        char *end = strstr(g_text, "\nend\n");
        REQUIRE_ALLOC(end);
        memmove(end + 2, end, strlen(end) + 1u);
        memcpy(end, ",9", 2u);
        CHECK_EQ(plane_batch_parse(g_text, n + 2u, &g_p, &g_e).err,
                 PLANE_FILE_ERR_MALFORMED);
    }
}

/** @brief The linkage check's cells cleared: a file before format 5 has
 *         none.  @param d The batch written. */
static void no_linkage(plane_batch_data_t *d)
{
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        CHECK_EQ(g_e.row[k].used_pct[0] + g_e.row[k].used_pct[1], 0u);
        CHECK_EQ(g_e.row[k].arm_x10 + g_e.row[k].horn_x10, 0u);
        d->row[k].used_pct[0] = d->row[k].used_pct[1] = 0u;
        d->row[k].arm_x10 = d->row[k].horn_x10 = 0u;
    }
}

/* A file of 0.24.1-rc7: every cell but the shares, which are none then, and
 * written again as format 5. */
TEST_CASE(format_2_is_still_read)
{
    for (int node = 0; node < 2; ++node) {
        full(node != 0);
        size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
        n = as_format(g_text, n, 2u);
        CHECK(strstr(g_text, "restore_2\n") != NULL);
        CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
        CHECK(g_e.shape.known);
        for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
            CHECK_EQ(g_e.row[k].left_pct[0] + g_e.row[k].left_pct[1], 0u);
            CHECK_EQ(g_e.row[k].center + g_e.row[k].center_was_dus, 0u);
            g_d.row[k].left_pct[0] = g_d.row[k].left_pct[1] = 0u;
            g_d.row[k].center = 0u;
            g_d.row[k].center_was_dus = 0u;
            g_d.row[k].no_angles = false;
        }
        no_linkage(&g_d);
        CHECK(same(&g_d, &g_e));
        /* A cell more than format 2 has. */
        char *end = strstr(g_text, "\nend\n");
        REQUIRE_ALLOC(end);
        memmove(end + 2, end, strlen(end) + 1u);
        memcpy(end, ",9", 2u);
        CHECK_EQ(plane_batch_parse(g_text, n + 2u, &g_p, &g_e).err,
                 PLANE_FILE_ERR_MALFORMED);
    }
}

/* A cell or the plane's line replaced in the text, its checksum gone. */
static plane_file_err_t with(const char *was, const char *is)
{
    static char t[PLANE_STORE_BUF + 32u];
    const char *at = strstr(g_text, was), *sum = strstr(g_text, "checksum,");
    REQUIRE_ALLOC(at);
    REQUIRE_ALLOC(sum);
    const int n = snprintf(t, sizeof(t), "%.*s%s%.*s", (int)(at - g_text),
                           g_text, is, (int)(sum - at) - (int)strlen(was),
                           at + strlen(was));
    return (plane_file_err_t)plane_batch_parse(t, (size_t)n, NULL, &g_e).err;
}

/* A file of 0.24.1-rc8: every cell but `angles`. */
TEST_CASE(format_3_is_still_read)
{
    full(false);
    size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    n = as_format(g_text, n, 3u);
    CHECK(strstr(g_text, "neutral_was_dus\n") != NULL);
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        CHECK(!g_e.row[k].no_angles);
        g_d.row[k].no_angles = false;
    }
    no_linkage(&g_d);
    CHECK(same(&g_d, &g_e));
    /* A cell more than format 3 has. */
    char *end = strstr(g_text, "\nend\n");
    REQUIRE_ALLOC(end);
    memmove(end + 5, end, strlen(end) + 1u);
    memcpy(end, ",none", 5u);
    CHECK_EQ(plane_batch_parse(g_text, n + 5u, &g_p, &g_e).err,
             PLANE_FILE_ERR_MALFORMED);
}

/* A file of format 4: every cell but the linkage check's. */
TEST_CASE(format_4_is_still_read)
{
    full(false);
    size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    n = as_format(g_text, n, 4u);
    CHECK(strstr(g_text, ",angles\n") != NULL);
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    CHECK(g_e.row[PLANE_K_AILERON_L1].no_angles);
    no_linkage(&g_d);
    CHECK(same(&g_d, &g_e));
    /* A cell more than format 4 has. */
    char *end = strstr(g_text, "\nend\n");
    REQUIRE_ALLOC(end);
    memmove(end + 3, end, strlen(end) + 1u);
    memcpy(end, ",44", 3u);
    CHECK_EQ(plane_batch_parse(g_text, n + 3u, &g_p, &g_e).err,
             PLANE_FILE_ERR_MALFORMED);
}

/* What formats 2 to 5 add is held to its ranges. */
TEST_CASE(what_formats_2_to_5_add_is_checked)
{
    full(false);
    (void)plane_batch_format(&g_p, &g_d, g_text, PLANE_BATCH_MAX + 1u);
    const char *more = ",-29.9,65535,12345,12345,12345,down,rail,8.4,"
                       "65535,65535,99,0,straight,65535,none,999,1,9.9,0.1\n";
    CHECK(strstr(g_text, more) != NULL);
    const char *shape = "plane,glider bench 2 2 1 0 1 1 0 0 0 0 4\n";
    if (strstr(g_text, shape) == NULL) {
        T_FAIL("%.60s", strstr(g_text, "plane,"));
        return;
    }
    static const struct { const char *was, *is; plane_file_err_t e; } k[] = {
        { ",down,rail,", ",up,port,", PLANE_FILE_OK },
        { ",down,rail,", ",,rail,", PLANE_FILE_OK },
        { ",down,rail,", ",left,rail,", PLANE_FILE_ERR_VALUE },
        { ",down,rail,", ",down,,", PLANE_FILE_ERR_VALUE },
        { ",-29.9,65535,", ",-29.9,6553x,", PLANE_FILE_ERR_VALUE },
        { ",-29.9,65535,", ",x,65535,", PLANE_FILE_ERR_VALUE },
        { ",8.4,", ",-8.4,", PLANE_FILE_ERR_VALUE },
        { ",8.4,", ",25.6,", PLANE_FILE_ERR_VALUE },
        { ",65535,65535,99,0,", ",65535,65536,99,0,", PLANE_FILE_ERR_VALUE },
        { ",99,0,", ",,,", PLANE_FILE_OK },
        { ",99,0,", ",100,0,", PLANE_FILE_ERR_VALUE },
        { ",99,0,", ",99,-1,", PLANE_FILE_ERR_VALUE },
        { ",straight,65535,", ",set,15002,", PLANE_FILE_OK },
        { ",straight,65535,", ",,,", PLANE_FILE_OK },
        { ",straight,65535,", ",bent,,", PLANE_FILE_ERR_VALUE },
        { ",straight,65535,", ",set,65536,", PLANE_FILE_ERR_VALUE },
        { ",65535,none,999", ",65535,,999", PLANE_FILE_OK },
        { ",65535,none,999", ",65535,some,999", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",,,,\n", PLANE_FILE_OK },
        { ",999,1,9.9,0.1\n", ",44,40,,\n", PLANE_FILE_OK },
        { ",999,1,9.9,0.1\n", ",44,40,0.5,\n", PLANE_FILE_OK },
        { ",999,1,9.9,0.1\n", ",44,,,\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",0,40,,\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",1000,40,,\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",40,1000,,\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",,,0.5,\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",44,40,0.0,2.0\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",44,40,0.5,10.0\n", PLANE_FILE_ERR_VALUE },
        { ",999,1,9.9,0.1\n", ",44,40,-0.5,2.0\n", PLANE_FILE_ERR_VALUE },
        { "plane,glider bench 2", "plane,glider bench 3",
          PLANE_FILE_ERR_VALUE },
        { "plane,glider bench 2", "plane,kite bench 2",
          PLANE_FILE_ERR_VALUE },
        { "plane,glider bench 2", "plane,glider table 2",
          PLANE_FILE_ERR_VALUE },
        { " 0 4\n", " 0 4 1\n", PLANE_FILE_ERR_VALUE },
        { " 0 4\n", " 0\n", PLANE_FILE_ERR_VALUE },
        { "plane,", "plain,", PLANE_FILE_ERR_MISSING },
        { ",horn_x\n", "\n", PLANE_FILE_ERR_MISSING },
        { "aileron_l1,", "nose_l1,", PLANE_FILE_ERR_KEY },
        { "rudder_1,", "aileron_l1,", PLANE_FILE_ERR_TWICE },
        { ",P1,", ",S9,", PLANE_FILE_OK },
        { ",P1,", ",P5,", PLANE_FILE_ERR_VALUE },
        { ",P1,", ",Q1,", PLANE_FILE_ERR_VALUE },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        const plane_file_err_t e = with(k[i].was, k[i].is);
        if (e != k[i].e) {
            T_FAIL("%s: %d, not %d", k[i].is, (int)e, (int)k[i].e);
        }
    }
}

/* The file alone gives the plane as it was, whatever became of it. */
TEST_CASE(a_batch_brings_its_own_plane)
{
    static plane_t then, now;
    full(true);
    CHECK_EQ(plane_set_name(&g_p, PLANE_K_AILERON_L1, "TIP"), PLANE_OK);
    CHECK_EQ(plane_set_name(&g_p, PLANE_K_AILERON_R1, "TIP R"), PLANE_OK);
    size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    now = g_p;
    CHECK_EQ(plane_set_servo(&now, PLANE_K_AILERON_R1, "ACME-00001", NULL),
             PLANE_OK);
    CHECK_EQ(plane_batch_parse(g_text, n, NULL, &g_e).err, PLANE_FILE_OK);
    plane_batch_then(&g_e, &now, &then);
    CHECK_EQ(plane_list(&then, NULL), 16u);
    CHECK_EQ(then.target, PLANE_ON_NODE);
    CHECK_EQ(then.batch, 999u);
    CHECK_EQ(then.run, PLANE_RUN_RUDDER_AUTO);
    const plane_pos_t *pos = plane_pos(&then, PLANE_K_AILERON_L1);
    REQUIRE_ALLOC(pos);
    CHECK_STR_EQ(pos->servo, g_p.pos[PLANE_K_AILERON_L1].servo);
    CHECK_STR_EQ(pos->run, "rudder auto_999.csv");
    CHECK_STR_EQ(pos->name, "TIP");
    CHECK_EQ(pos->port, 1u);
    CHECK_STR_EQ(then.pos[PLANE_K_AILERON_R1].name, "");
    /* Another type since: the batch's plane is what it was. */
    now = fresh(PLANE_HELICOPTER);
    plane_batch_then(&g_e, &now, &then);
    CHECK_EQ(then.type, PLANE_GLIDER);
    CHECK_EQ(plane_list(&then, NULL), 16u);
    /* Format 1 does not say it: the plane of now lends its shape. */
    n = as_format(g_text, n, 1u);
    CHECK_EQ(plane_batch_parse(g_text, n, NULL, &g_e).err, PLANE_FILE_OK);
    plane_batch_then(&g_e, &now, &then);
    CHECK_EQ(then.type, PLANE_HELICOPTER);
    CHECK_EQ(then.target, PLANE_ON_NODE);
    memset(&then, 0, sizeof(then));
    plane_batch_then(NULL, &now, &then);
    plane_batch_then(&g_e, NULL, &then);
    plane_batch_then(&g_e, &now, NULL);
    CHECK_EQ(then.batch, 0u);
    CHECK_STR_EQ(plane_type_text(PLANE_TYPE_COUNT), "");
}

TEST_CASE(a_damaged_file_is_refused_whole)
{
    static plane_batch_data_t none;
    full(false);
    const size_t n = plane_batch_format(&g_p, &g_d, g_text,
                                        PLANE_BATCH_MAX + 1u);
    static char hurt[PLANE_STORE_BUF + 8u];
    /* Cut anywhere: no line `end`, or a checksum that does not fit. */
    const char *sum = strstr(g_text, "checksum,");
    REQUIRE_ALLOC(sum);
    for (size_t k = 0; k < n - 1u; ++k) {
        const plane_file_res_t r = plane_batch_parse(g_text, k, &g_p, &g_e);
        const bool whole = k == (size_t)(sum - g_text)
                           || k + 1u == (size_t)(sum - g_text);
        if ((r.err == PLANE_FILE_OK) != whole) {
            T_FAIL("cut at %u: %d", (unsigned)k, (int)r.err);
        }
        if (!whole) {
            CHECK(memcmp(&g_e, &none, sizeof(none)) == 0);
        }
    }
    /* A byte changed: the checksum sees it, or the header does. */
    for (size_t k = 0; k < n; k += 3u) {
        memcpy(hurt, g_text, n);
        hurt[k] = (char)(hurt[k] ^ 0x02);
        CHECK(plane_batch_parse(hurt, n, &g_p, &g_e).err != PLANE_FILE_OK);
    }
    /* Without its checksum, random cells: read or refused, never past the
     * plane's keys. */
    const size_t body = (size_t)(sum - g_text);
    uint32_t x = 7u;
    for (int i = 0; i < 20000; ++i) {
        memcpy(hurt, g_text, body);
        for (int j = 0; j < 3; ++j) {
            static const char k_c[] = ",0189.-xP\n";
            x = x * 1664525u + 1013904223u;
            hurt[(x >> 8) % body] = k_c[(x >> 4) % 10u];
        }
        const plane_file_res_t r = plane_batch_parse(hurt, body, &g_p, &g_e);
        CHECK(r.err != PLANE_FILE_OK || r.line == 0u);
    }
    CHECK_EQ(plane_batch_parse(NULL, 1u, &g_p, &g_e).err, PLANE_FILE_ERR_ARG);
    CHECK_EQ(plane_batch_parse(g_text, PLANE_BATCH_MAX + 1u, &g_p, &g_e).err,
             PLANE_FILE_ERR_OVERSIZED);
}

TEST_CASE(a_refusal_names_the_line)
{
    g_p = fresh(PLANE_SERVOS);
    static const struct {
        const char      *text;
        plane_file_err_t err;
        unsigned         line;
    } t[] = {
        { "", PLANE_FILE_ERR_NOT_PLANE, 1u },
        { "rcbench plane, format 1\nend\n", PLANE_FILE_ERR_NOT_PLANE, 1u },
        { "rcbench batch, format 0\nend\n", PLANE_FILE_ERR_VERSION, 1u },
        { "rcbench batch, format 6\nend\n", PLANE_FILE_ERR_NEWER, 1u },
        { "rcbench batch, format 1\nrun,test\nend\n",
          PLANE_FILE_ERR_MISSING, 2u },
        { "rcbench batch, format 1\nbatch,1000\nend\n",
          PLANE_FILE_ERR_VALUE, 2u },
        { "rcbench batch, format 1\nbatch,1\nrun,none\nend\n",
          PLANE_FILE_ERR_VALUE, 3u },
        { "rcbench batch, format 1\nbatch,1\nrun,test\nend\n",
          PLANE_FILE_ERR_MISSING, 4u },
#define TO_PULSES "rcbench batch, format 1\nbatch,1\nrun,rudder_auto\nwrites,yes\n"
        { TO_PULSES "pulses,narrow_760\nend\n", PLANE_FILE_ERR_VALUE, 5u },
        { TO_PULSES "pulses,wide\ncheck,P1  P2\nend\n",
          PLANE_FILE_ERR_VALUE, 6u },
        { TO_PULSES "pulses,wide\ncheck,P5\nend\n",
          PLANE_FILE_ERR_VALUE, 6u },
        { TO_PULSES "pulses,wide\ncheck,\nend\n",
          PLANE_FILE_ERR_MISSING, 6u },
        { TO_PULSES "pulses,wide\nend\n", PLANE_FILE_ERR_MISSING, 6u },
    };
#undef TO_PULSES
    full(false);
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        const plane_file_res_t r = plane_batch_parse(t[i].text,
                                                     strlen(t[i].text), &g_p,
                                                     &g_e);
        CHECK_EQ(r.err, t[i].err);
        CHECK_EQ(r.line, t[i].line);
    }
}

TEST_CASE(a_new_batch_takes_the_servos_along)
{
    full(false);
    static plane_batch_data_t old, now;
    old = g_d;
    memset(&now, 0, sizeof(now));
    /* A servo goes from one position to another, a new one takes its. */
    char id[SERVO_ID_SIZE];
    memcpy(id, g_p.pos[PLANE_K_AILERON_L1].servo, sizeof(id));
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_AILERON_L1, "", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_FLAP_L1, id, NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_AILERON_L1, "ACME-00001", NULL),
             PLANE_OK);
    old.row[PLANE_K_AILERON_L1].maker = PLANE_MAKER_KST;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        CHECK_EQ(plane_batch_carry_one(&now.row[k], &old, g_p.pos[k].servo),
                 k != PLANE_K_AILERON_L1 && g_p.pos[k].servo[0] != '\0');
    }
    CHECK_EQ(now.row[PLANE_K_FLAP_L1].maker, PLANE_MAKER_KST);
    CHECK(now.row[PLANE_K_FLAP_L1].ident.known);
    CHECK_EQ(now.row[PLANE_K_FLAP_L1].restore[0], 65535u);
    CHECK_EQ(now.row[PLANE_K_AILERON_L1].restore[0], 0u);
    CHECK(!now.row[PLANE_K_AILERON_L1].ident.known);
    CHECK_EQ(now.row[PLANE_K_AILERON_L1].maker, PLANE_MAKER_NONE);
    CHECK_EQ(now.row[PLANE_K_FLAP_L1].code, 0u);    /* no result with it */
}

TEST_CASE(a_plane_one_result_behind_catches_up)
{
    full(false);
    static const plane_goals_t g = { { 900u, 899u }, 50u, 50u, 45u };
    CHECK_EQ(plane_set_goals(&g_p, PLANE_G_AILERONS, &g), PLANE_OK);
    memset(g_d.row, 0, sizeof(g_d.row));
    plane_row_t *r = &g_d.row[PLANE_K_AILERON_L1];
    memcpy(r->servo, g_p.pos[PLANE_K_AILERON_L1].servo, sizeof(r->servo));
    r->state = PLANE_PASSED;
    r->goals_known = true;
    r->goals = g;
    (void)snprintf(r->run, sizeof(r->run), "rudder auto_003.csv");
    plane_t was = g_p;
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 1u);
    CHECK_EQ(g_p.pos[PLANE_K_AILERON_L1].state, PLANE_PASSED);
    CHECK_STR_EQ(g_p.pos[PLANE_K_AILERON_L1].run, "rudder auto_003.csv");
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 0u);
    /* Other goals since, another servo, another batch: open stays open. */
    g_p = was;
    r->goals.throw_ddeg[0] = 300u;
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 0u);
    r->goals = g;
    g_d.number = 998u;
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 0u);
    g_d.number = 999u;
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_AILERON_L1, "ACME-00001", NULL),
             PLANE_OK);
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 0u);
}

/* The plane's file as the requests know it, and "over whatever is there". */
static uint32_t g_crc;
static bool g_force;

static plane_st_t card(plane_req_op_t op, unsigned number, size_t len,
                       bool fresh_one)
{
    plane_req_t q;
    memset(&q, 0, sizeof(q));
    q.op = (uint8_t)op;
    q.batch = (uint16_t)number;
    q.len = len;
    q.fresh = fresh_one;
    q.force = g_force;
    q.crc = g_crc;
    (void)snprintf(q.name, sizeof(q.name), "Discus");
    plane_store_run(&k_card_io, &q, g_text, PLANE_STORE_BUF, &g_done);
    CHECK_EQ(g_done.op, op);
    return (plane_st_t)g_done.result;
}

/* The text of one state of the batch. */
static size_t text_with(uint8_t state)
{
    g_d.row[PLANE_K_AILERON_L1].state = state;
    return plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
}

/* The plane itself on the card. */
static void with_plane(void)
{
    plane_req_t q;
    memset(&q, 0, sizeof(q));
    q.op = (uint8_t)PLANE_REQ_SAVE;
    q.fresh = true;
    q.len = plane_file_format(&g_p, g_text, sizeof(g_text));
    (void)snprintf(q.name, sizeof(q.name), "Discus");
    plane_store_run(&k_card_io, &q, g_text, PLANE_STORE_BUF, &g_done);
    CHECK_EQ(g_done.result, PLANE_ST_OK);
    g_crc = g_done.crc;
}

/* The rows of a plane that is not the one on the card: refused before a
 * byte is written, and written once a person said so. */
TEST_CASE(another_planes_rows_are_not_written_over)
{
    pcard_fresh();
    full(false);
    with_plane();
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_OPEN), true),
             PLANE_ST_OK);
    g_crc ^= 1u;                    /* another plane of this name */
    const unsigned writes = g_card.writes;
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_PASSED), false),
             PLANE_ST_CHANGED);
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 8u, text_with(PLANE_PASSED), true),
             PLANE_ST_CHANGED);
    CHECK_EQ(g_card.writes, writes);
    g_force = true;
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_PASSED), false),
             PLANE_ST_OK);
    g_force = false;
    /* A card without the plane, with such a file: another's as well. */
    char path[PLANE_PATH_SIZE];
    (void)plane_path(path, sizeof(path), "Discus");
    CHECK_EQ(k_card_io.remove(k_card_io.ctx, path), PLANE_IO_OK);
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_PASSED), false),
             PLANE_ST_CHANGED);
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_PASSED), true),
             PLANE_ST_EXISTS);
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 8u, text_with(PLANE_PASSED), false),
             PLANE_ST_OK);
}

/* A position taken off the plane: its row is left out, the others stay. */
TEST_CASE(a_row_of_a_position_that_went_is_left_out)
{
    full(false);
    g_d.pulses = (uint8_t)PLANE_PULSES_NARROW;
    CHECK_EQ(plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text)), 0u);
    g_d.pulses = (uint8_t)PLANE_PULSES_WIDE;
    const size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    CHECK_EQ(g_e.pulses, PLANE_PULSES_WIDE);
    CHECK_EQ(g_e.row[PLANE_K_FLAP_L1].servo[0], '\0');
    CHECK_STR_EQ(g_e.row[PLANE_K_AILERON_L1].servo,
                 g_p.pos[PLANE_K_AILERON_L1].servo);
}

/* Which ports to look at after a replug. */
TEST_CASE(the_ports_of_a_replug)
{
    full(false);
    memset(&g_d.row, 0, sizeof(g_d.row));
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        (void)plane_set_port(&g_p, (plane_key_t)k, PLANE_PORT_NONE, NULL);
    }
    CHECK_EQ(plane_set_port(&g_p, PLANE_K_AILERON_L1, 1u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&g_p, PLANE_K_AILERON_R1, 2u, NULL), PLANE_OK);
    static const plane_key_t k_at[3] = { PLANE_K_AILERON_L1,
                                         PLANE_K_AILERON_R1,
                                         PLANE_K_FLAP_L1 };
    for (int i = 0; i < 3; ++i) {
        memcpy(g_d.row[k_at[i]].servo, g_p.pos[k_at[i]].servo,
               SERVO_ID_SIZE);
    }
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 0u);
    g_d.row[PLANE_K_AILERON_L1].port = 1u;
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 0u);
    g_d.row[PLANE_K_FLAP_L1].port = 2u;     /* no port of its own */
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 0u);
    g_d.row[PLANE_K_AILERON_L1].port = 4u;  /* its own is P1 */
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 0u);    /* `check` has it */
    g_d.check = 1u;
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 1u);
    g_d.check = 0u;
    g_d.row[PLANE_K_AILERON_L1].servo[0] = '\0';    /* another servo now */
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 8u);
    plane_batch_as_drawn(&g_d, &g_p, 1u);           /* P4 was not looked at */
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 8u);
    plane_batch_as_drawn(&g_d, &g_p, 8u);
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 0u);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].port, 0u);
    CHECK_EQ(plane_batch_replugged(NULL, &g_d), 0u);
    CHECK_EQ(plane_batch_replugged(&g_p, NULL), 0u);
}

/* What is to be checked: from a servo plugged in elsewhere until all are
 * plugged in as drawn, through the file. */
TEST_CASE(the_ports_to_check_stay_until_all_is_as_drawn)
{
    full(false);
    memset(&g_d.row, 0, sizeof(g_d.row));
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        (void)plane_set_port(&g_p, (plane_key_t)k, PLANE_PORT_NONE, NULL);
    }
    CHECK_EQ(plane_set_port(&g_p, PLANE_K_AILERON_L1, 1u, NULL), PLANE_OK);
    memcpy(g_d.row[PLANE_K_AILERON_L1].servo,
           g_p.pos[PLANE_K_AILERON_L1].servo, SERVO_ID_SIZE);
    memcpy(g_d.row[PLANE_K_FLAP_L1].servo, g_p.pos[PLANE_K_FLAP_L1].servo,
           SERVO_ID_SIZE);
    plane_batch_plug_at(&g_d, &g_p, PLANE_K_FLAP_L1, 1u);
    CHECK_EQ(g_d.check, 1u);
    plane_batch_plug_at(&g_d, &g_p, PLANE_K_AILERON_L1, 3u);
    CHECK_EQ(g_d.check, 5u);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].port, 3u);
    const size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    CHECK(strstr(g_text, "\ncheck,P1 P3\n") != NULL);
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    CHECK_EQ(g_e.check, 5u);
    plane_batch_plug_at(&g_d, &g_p, PLANE_K_AILERON_L1, 1u);
    CHECK_EQ(g_d.check, 4u);            /* back at its own */
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d) & 4u, 4u);
    plane_batch_as_drawn(&g_d, &g_p, 0x1FFu);
    CHECK_EQ(g_d.check, 0u);
    CHECK_EQ(g_d.row[PLANE_K_FLAP_L1].port, 0u);
    CHECK_EQ(g_d.row[PLANE_K_AILERON_L1].port, 1u);
    CHECK_EQ(plane_batch_replugged(&g_p, &g_d), 0u);
}

/* PLUG names a port: it is to be checked from there on, and so is the port
 * the servo leaves empty. */
TEST_CASE(a_port_named_for_a_plug_is_to_be_checked)
{
    full(false);
    memset(&g_d.row, 0, sizeof(g_d.row));
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        (void)plane_set_port(&g_p, (plane_key_t)k, PLANE_PORT_NONE, NULL);
    }
    CHECK_EQ(plane_set_port(&g_p, PLANE_K_AILERON_L1, 1u, NULL), PLANE_OK);
    g_d.check = 0u;
    plane_batch_plug_at(&g_d, &g_p, PLANE_K_AILERON_L1, 3u);
    CHECK_EQ(g_d.check, 5u);                /* P1 is empty */
    g_d.check = 0u;
    CHECK(plane_batch_plug_opens(&g_d, &g_p, PLANE_K_AILERON_L1, 3u));
    CHECK_EQ(g_d.check, 5u);
    CHECK(!plane_batch_plug_opens(&g_d, &g_p, PLANE_K_AILERON_L1, 3u));
    g_d.check = 0u;
    CHECK(plane_batch_plug_opens(&g_d, &g_p, PLANE_K_FLAP_L1, 9u));
    CHECK_EQ(g_d.check, 256u);
    CHECK(plane_batch_plug_opens(&g_d, &g_p, PLANE_K_FLAP_L1, 2u));
    CHECK_EQ(g_d.check, 258u);              /* the one named before stays */
    CHECK(!plane_batch_plug_opens(&g_d, &g_p, PLANE_K_FLAP_L1, 0u));
    CHECK(!plane_batch_plug_opens(&g_d, &g_p, PLANE_K_FLAP_L1, 10u));
    CHECK(!plane_batch_plug_opens(NULL, &g_p, PLANE_K_FLAP_L1, 1u));
    CHECK(!plane_batch_plug_opens(&g_d, NULL, PLANE_K_FLAP_L1, 1u));
    CHECK(!plane_batch_plug_opens(&g_d, &g_p, PLANE_KEYS, 1u));
}

TEST_CASE(a_cut_save_leaves_one_whole_batch)
{
    for (int cut = 0; cut < 12; ++cut) {
        for (int torn = 0; torn < 2; ++torn) {
            pcard_fresh();
            full(false);
            with_plane();
            CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_OPEN),
                          true), PLANE_ST_OK);
            CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_OPEN),
                          true), PLANE_ST_EXISTS);
            const size_t n = text_with(PLANE_PASSED);
            g_card.pull_after = cut;
            g_card.fail_rename = (cut == 0 && torn) ? 1 : 0;
            const plane_st_t st = card(PLANE_REQ_BATCH_SAVE, 7u, n, false);
            const bool pulled = !g_card.mounted;
            CHECK_EQ(st == PLANE_ST_NO_CARD, pulled);
            g_card.mounted = true;
            g_card.pull_after = 0;
            CHECK_EQ(card(PLANE_REQ_BATCH_READ, 7u, 0u, false), PLANE_ST_OK);
            CHECK_EQ(plane_batch_parse(g_text, g_done.len, &g_p, &g_e).err,
                     PLANE_FILE_OK);
            const uint8_t is = g_e.row[PLANE_K_AILERON_L1].state;
            CHECK(is == PLANE_OPEN || is == PLANE_PASSED);
            CHECK(st != PLANE_ST_OK || is == PLANE_PASSED);
            /* And the next save works. */
            CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, text_with(PLANE_FAILED),
                          false), PLANE_ST_OK);
        }
    }
    CHECK_EQ(card(PLANE_REQ_BATCH_READ, 8u, 0u, false), PLANE_ST_MISSING);
    CHECK_EQ(card(PLANE_REQ_BATCH_READ, 1000u, 0u, false), PLANE_ST_ARG);
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 7u, 0u, false), PLANE_ST_ARG);
    g_card.room = 10u;
    CHECK_EQ(card(PLANE_REQ_BATCH_SAVE, 9u, text_with(PLANE_OPEN), true),
             PLANE_ST_FULL);
    CHECK_EQ(card(PLANE_REQ_BATCH_READ, 9u, 0u, false), PLANE_ST_MISSING);
}

/* A result stands for the goals it was made with, each of the four. */
TEST_CASE(a_result_stands_for_its_goals)
{
    static plane_t p;
    static plane_row_t r;
    const plane_goals_t g = { { 200u, 120u }, 10u, 5u, 45u };
    CHECK_EQ(plane_init(&p, PLANE_GLIDER), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_AILERONS, &g), PLANE_OK);
    memset(&r, 0, sizeof(r));
    CHECK(!plane_batch_goals_stand(&p, PLANE_K_AILERON_L1, &r));
    r.goals_known = true;
    r.goals = g;
    CHECK(plane_batch_goals_stand(&p, PLANE_K_AILERON_L1, &r));
    CHECK(!plane_batch_goals_stand(&p, PLANE_K_OTHER_1, &r));
    CHECK(!plane_batch_goals_stand(NULL, PLANE_K_AILERON_L1, &r));
    CHECK(!plane_batch_goals_stand(&p, PLANE_K_AILERON_L1, NULL));
    for (int i = 0; i < 4; ++i) {
        r.goals = g;
        r.goals.throw_ddeg[0] = (uint16_t)(i == 0 ? 210u : 200u);
        r.goals.throw_ddeg[1] = (uint16_t)(i == 1 ? 130u : 120u);
        r.goals.reserve_pct = (uint8_t)(i == 2 ? 20u : 10u);
        r.goals.tol_ddeg = (uint8_t)(i == 3 ? 10u : 5u);
        CHECK(!plane_batch_goals_stand(&p, PLANE_K_AILERON_L1, &r));
    }
}

int main(void)
{
    RUN(every_cell_comes_back);
    RUN(format_1_is_still_read);
    RUN(format_2_is_still_read);
    RUN(format_3_is_still_read);
    RUN(format_4_is_still_read);
    RUN(what_formats_2_to_5_add_is_checked);
    RUN(a_batch_brings_its_own_plane);
    RUN(a_damaged_file_is_refused_whole);
    RUN(a_refusal_names_the_line);
    RUN(a_new_batch_takes_the_servos_along);
    RUN(a_plane_one_result_behind_catches_up);
    RUN(another_planes_rows_are_not_written_over);
    RUN(a_row_of_a_position_that_went_is_left_out);
    RUN(the_ports_of_a_replug);
    RUN(the_ports_to_check_stay_until_all_is_as_drawn);
    RUN(a_port_named_for_a_plug_is_to_be_checked);
    RUN(a_cut_save_leaves_one_whole_batch);
    RUN(a_result_stands_for_its_goals);
    return test_summary("plane_batch_file");
}
