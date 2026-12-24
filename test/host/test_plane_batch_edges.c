/**
 * @file test_plane_batch_edges.c
 * @brief The steps of a batch and its file at their limits: a call in another
 *        step changes nothing, a port or a position there is not is refused,
 *        and a cell with one wrong value refuses the file at its line.
 *
 * The failures this is about: a step skipped by a second tap, a servo booked
 * to a port the bench does not have, and a damaged cell read as a figure.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_rig.h"

#include <stdio.h>
#include <string.h>

#include "plane_batch.h"
#include "plane_batch_file.h"

#define AIL PLANE_K_AILERON_L1
#define AIR PLANE_K_AILERON_R1
#define OTH PLANE_K_OTHER_1

static plane_t g_p;
static plane_batch_t g_b;
static plane_batch_data_t g_d, g_e;
static char g_text[PLANE_BATCH_MAX + 64u];

/* Two ailerons on P1 and P2, one other servo on P3. */
static void plane_up(void)
{
    g_p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, AIL, "KST_X10-00001", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, AIR, "KST_X10-00002", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, OTH, "KST_X10-00003", NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&g_p, AIL, 1u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&g_p, AIR, 2u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&g_p, OTH, 3u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_goals(&g_p, PLANE_G_AILERONS, &k_goals), PLANE_OK);
    memset(&g_b, 0, sizeof(g_b));
}

/* The batch started, up to a step. */
static void at_step(plane_step_t step)
{
    plane_up();
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_LIMIT_RUN, 1u, 4u),
             PLANE_OK);
    if (step == PLANE_STEP_CENTER) {
        return;
    }
    CHECK(plane_batch_center(&g_b));
    if (step == PLANE_STEP_LOOK) {
        (void)plane_batch_centered(&g_b, PLANE_ENDED_FAIL);
    } else if (step != PLANE_STEP_CENTERING) {
        while (plane_batch_centered(&g_b, PLANE_ENDED_PASS)) { }
        if (step != PLANE_STEP_READY) {
            CHECK(plane_batch_go(&g_b));
        }
        if (step == PLANE_STEP_RESULT) {
            CHECK(plane_batch_done(&g_b, PLANE_ENDED_FREE, ""));
        }
    }
    CHECK_EQ(g_b.step, step);
}

/* Each call acts in its own step alone; in every other one, and without a
 * batch, the batch stays as it is. */
TEST_CASE(a_call_in_another_step_changes_nothing)
{
    static const plane_step_t k_step[] = {
        PLANE_STEP_CENTER, PLANE_STEP_CENTERING, PLANE_STEP_LOOK,
        PLANE_STEP_READY, PLANE_STEP_RUNNING, PLANE_STEP_RESULT,
    };
    for (size_t i = 0u; i < sizeof(k_step) / sizeof(k_step[0]); ++i) {
        for (int call = 0; call < 12; ++call) {
            at_step(k_step[i]);
            const plane_step_t s = k_step[i];
            const bool driven = s == PLANE_STEP_CENTERING
                                || s == PLANE_STEP_RUNNING;
            const plane_batch_t was = g_b;
            const plane_t had = g_p;
            bool did = false, may = false;
            switch (call) {
            case 0: did = plane_batch_center(&g_b);
                    may = s == PLANE_STEP_CENTER; break;
            case 1: did = plane_batch_leave_out(&g_b, AIL);
                    may = s == PLANE_STEP_CENTER; break;
            case 2: did = plane_batch_only(&g_b, AIL);
                    may = s == PLANE_STEP_CENTER; break;
            case 3: did = plane_batch_centered(&g_b, PLANE_ENDED_PASS);
                    may = s == PLANE_STEP_CENTERING; break;
            case 4: did = plane_batch_look_again(&g_b);
                    may = s == PLANE_STEP_LOOK; break;
            case 5: did = plane_batch_look_on(&g_b);
                    may = s == PLANE_STEP_LOOK; break;
            case 6: did = plane_batch_plugged(&g_b, 1u); break;
            case 7: did = plane_batch_laid(&g_b); break;
            case 8: did = plane_batch_go(&g_b);
                    may = s == PLANE_STEP_READY; break;
            case 9: did = plane_batch_done(&g_b, PLANE_ENDED_FREE, "");
                    may = s == PLANE_STEP_RUNNING; break;
            case 10: did = plane_batch_wired(&g_b); break;
            default: did = plane_batch_skip(&g_b); may = !driven; break;
            }
            if (did != may) {
                T_FAIL("step %d, call %d: %d", (int)s, call, did);
            }
            if (!may) {
                CHECK(memcmp(&g_b, &was, sizeof(was)) == 0);
                CHECK(memcmp(&g_p, &had, sizeof(had)) == 0);
            }
        }
    }
}

/* Without a batch, or without a plane, nothing is done and nothing read. */
TEST_CASE(without_a_batch_nothing_is_done)
{
    unsigned at = 9u, left = 9u;
    plane_up();
    CHECK(!plane_batch_center(NULL) && !plane_batch_look_again(NULL)
          && !plane_batch_look_on(NULL) && !plane_batch_laid(NULL)
          && !plane_batch_go(NULL) && !plane_batch_wired(NULL)
          && !plane_batch_next(NULL) && !plane_batch_skip(NULL));
    CHECK(!plane_batch_centered(NULL, PLANE_ENDED_PASS));
    CHECK(!plane_batch_done(NULL, PLANE_ENDED_PASS, ""));
    CHECK(!plane_batch_leave_out(NULL, AIL) && !plane_batch_only(NULL, AIL));
    CHECK(!plane_batch_plugged(NULL, 1u) && !plane_batch_to(NULL, AIL));
    CHECK(!plane_batch_moves_on(NULL));
    CHECK_EQ(plane_batch_port(NULL), PLANE_PORT_NONE);
    CHECK_EQ(plane_batch_port_of(NULL, AIL), PLANE_PORT_NONE);
    CHECK_EQ(plane_batch_after(NULL), PLANE_K_NONE);
    CHECK_EQ(plane_batch_waiting(NULL), 0u);
    CHECK_EQ(plane_batch_count(NULL, &at, &left), 0u);
    CHECK_EQ(at + left, 0u);
    plane_batch_rewire(NULL, 1u);
    plane_batch_adrift(NULL);
    plane_batch_close(NULL);
    /* Closed: no plane behind it. */
    plane_batch_close(&g_b);
    CHECK(!plane_batch_next(&g_b) && !plane_batch_skip(&g_b)
          && !plane_batch_to(&g_b, AIL));
    CHECK_EQ(plane_batch_after(&g_b), PLANE_K_NONE);
    CHECK_EQ(plane_batch_count(&g_b, NULL, NULL), 0u);
    plane_batch_rewire(&g_b, 1u);
    CHECK_EQ(g_b.step, PLANE_STEP_NONE);
    CHECK_EQ(g_b.wire, 0u);
}

/* What cannot be started: nothing, no such run, no servo that takes part, a
 * number past the last.  The plane keeps its batch. */
TEST_CASE(a_batch_that_cannot_start_leaves_the_plane)
{
    plane_up();
    const plane_t was = g_p;
    CHECK_EQ(plane_batch_start(NULL, &g_p, PLANE_RUN_TEST, 1u, 4u),
             PLANE_ERR_ARG);
    CHECK_EQ(plane_batch_start(&g_b, NULL, PLANE_RUN_TEST, 1u, 4u),
             PLANE_ERR_ARG);
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_COUNT, 1u, 4u),
             PLANE_ERR_ARG);
    CHECK_EQ(plane_batch_open(NULL, &g_p, 4u), PLANE_ERR_ARG);
    CHECK_EQ(plane_batch_open(&g_b, NULL, 4u), PLANE_ERR_ARG);
    CHECK_EQ(plane_batch_open(&g_b, &g_p, 4u), PLANE_ERR_NO_BATCH);
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_TEST,
                               PLANE_BATCH_LAST + 1u, 4u), PLANE_ERR_BATCH);
    CHECK(memcmp(&g_p, &was, sizeof(was)) == 0);
    /* RUDDER AUTO with the other servo alone. */
    CHECK_EQ(plane_set_servo(&g_p, AIL, "", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, AIR, "", NULL), PLANE_OK);
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_RUDDER_AUTO, 1u, 4u),
             PLANE_ERR_NO_SERVO);
    CHECK_EQ(g_p.run, PLANE_RUN_NONE);
    /* Its servos taken off since: the batch does not open. */
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_LIMIT_RUN, 1u, 4u),
             PLANE_OK);
    CHECK_EQ(plane_set_servo(&g_p, OTH, "", NULL), PLANE_OK);
    CHECK_EQ(plane_batch_open(&g_b, &g_p, 4u), PLANE_ERR_NO_SERVO);
    CHECK_EQ(g_b.step, PLANE_STEP_NONE);
    CHECK(g_b.p == NULL);
}

/* Fewer ports than the plane names: a servo past them has none and is asked
 * for by PLUG; a port there is not is refused. */
TEST_CASE(a_port_that_is_not_there_is_not_driven)
{
    plane_up();
    CHECK_EQ(plane_batch_start(&g_b, &g_p, PLANE_RUN_LIMIT_RUN, 1u, 2u),
             PLANE_OK);
    CHECK_EQ(g_b.ports, 2u);
    CHECK_EQ(plane_batch_waiting(&g_b), 2u);
    CHECK_EQ(plane_batch_port_of(&g_b, OTH), PLANE_PORT_NONE);
    /* It is left out and taken in as the others, and waits for no pulse. */
    CHECK(plane_batch_leave_out(&g_b, OTH));
    CHECK_EQ(g_p.pos[OTH].state, PLANE_SKIPPED);
    CHECK(plane_batch_leave_out(&g_b, OTH));
    CHECK_EQ(g_p.pos[OTH].state, PLANE_OPEN);
    CHECK_EQ(plane_batch_waiting(&g_b), 2u);
    CHECK(plane_batch_center(&g_b));
    while (plane_batch_centered(&g_b, PLANE_ENDED_PASS)) { }
    for (int i = 0; i < 2; ++i) {
        CHECK_EQ(g_b.step, PLANE_STEP_READY);
        CHECK(plane_batch_go(&g_b));
        CHECK(plane_batch_done(&g_b, PLANE_ENDED_FREE, ""));
        CHECK(plane_batch_next(&g_b));
    }
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK_EQ(g_b.key, OTH);
    CHECK(!plane_batch_plugged(&g_b, 0u));
    CHECK(!plane_batch_plugged(&g_b, 3u));
    CHECK_EQ(g_b.step, PLANE_STEP_PLUG);
    CHECK(plane_batch_plugged(&g_b, 2u));
    CHECK_EQ(plane_batch_port(&g_b), 2u);
    CHECK_EQ(plane_batch_port_of(&g_b, AIR), PLANE_PORT_NONE);
    CHECK(!g_b.centered[AIR]);
    /* A bench with more ports than a plane on it knows: its own 4. */
    CHECK_EQ(plane_batch_open(&g_b, &g_p, 9u), PLANE_OK);
    CHECK_EQ(g_b.ports, 4u);
}

/* Left out and taken in again; one with a result is neither, nor is one that
 * takes no part. */
TEST_CASE(what_has_a_result_is_not_left_out)
{
    at_step(PLANE_STEP_CENTER);
    CHECK(plane_batch_leave_out(&g_b, AIR));
    CHECK_EQ(g_p.pos[AIR].state, PLANE_SKIPPED);
    CHECK(plane_batch_leave_out(&g_b, AIR));
    CHECK_EQ(g_p.pos[AIR].state, PLANE_OPEN);
    CHECK(g_b.waits[AIR]);
    CHECK(!plane_batch_leave_out(&g_b, PLANE_K_VTAIL_L));  /* no such place */
    CHECK(!plane_batch_only(&g_b, PLANE_K_VTAIL_L));
    /* A result from before the batch was opened again. */
    CHECK_EQ(plane_set_result(&g_p, AIR, PLANE_FREE, ""), PLANE_OK);
    CHECK_EQ(plane_batch_open(&g_b, &g_p, 4u), PLANE_OK);
    CHECK_EQ(g_b.step, PLANE_STEP_CENTER);
    CHECK(!plane_batch_leave_out(&g_b, AIR));
    CHECK(!plane_batch_only(&g_b, AIR));
    CHECK_EQ(g_p.pos[AIR].state, PLANE_FREE);
    /* Alone: the others are skipped, the result stays. */
    CHECK(plane_batch_only(&g_b, OTH));
    CHECK_EQ(g_p.pos[AIL].state, PLANE_SKIPPED);
    CHECK_EQ(g_p.pos[AIR].state, PLANE_FREE);
    CHECK_EQ(plane_batch_waiting(&g_b), 1u);
    /* No way on over the row that waits. */
    CHECK(!plane_batch_next(&g_b));
    CHECK(!plane_batch_to(&g_b, AIL));
}

/* A run's name the plane does not take leaves the result, not the name. */
TEST_CASE(a_result_stands_without_a_name)
{
    char name[SERVO_NAME_SIZE + 8u];
    memset(name, 'a', sizeof(name) - 1u);
    name[sizeof(name) - 1u] = '\0';
    at_step(PLANE_STEP_RUNNING);
    const plane_key_t key = g_b.key;
    CHECK(plane_batch_done(&g_b, PLANE_ENDED_BINDS, name));
    CHECK_EQ(g_p.pos[key].state, PLANE_BINDS);
    CHECK_STR_EQ(g_p.pos[key].run, "");
    CHECK(g_b.centered[key] && !g_b.node_off);
    plane_batch_adrift(&g_b);           /* cut on its way back */
    CHECK(!g_b.centered[key] && g_b.node_off);
    CHECK_EQ(g_p.pos[key].state, PLANE_BINDS);
}

/* ------------------------------------------------------------- the file */

/* One row with every cell. */
static void row_full(void)
{
    plane_up();
    CHECK_EQ(plane_start_batch(&g_p, PLANE_RUN_RUDDER_AUTO, 7u), PLANE_OK);
    memset(&g_d, 0, sizeof(g_d));
    g_d.number = 7u;
    g_d.run = PLANE_RUN_RUDDER_AUTO;
    g_d.writes = true;
    plane_row_t *r = &g_d.row[AIL];
    memcpy(r->servo, g_p.pos[AIL].servo, sizeof(r->servo));
    r->port = 1u;
    r->state = PLANE_PASSED;
    r->goals_known = r->throws = r->ends = r->idle = true;
    r->goals = (plane_goals_t){ { 200u, 180u }, 10u, 5u, 0u };
    r->throw_ddeg[0] = -181;
    r->throw_ddeg[1] = 199;
    r->end_us[0] = 1010u;
    r->end_us[1] = 1990u;
    r->bound = 2u;
    r->bind_us[0] = 1005u;
    r->idle_ma = 41u;
    r->peak_ma = 612u;
    r->maker = PLANE_MAKER_KST;
    r->ident = (servo_ident_t){ .known = true, .model = "X10", .unit = "77",
                                .range = true, .value = { 120u, 121u },
                                .pulse_dus = { 15000u, 10000u, 20000u },
                                .drive = 1u };
    (void)snprintf(r->run, sizeof(r->run), "rudder auto_003.csv");
}

/* The row's cells before the checksum, one of them changed. */
static plane_file_res_t with_cell(int cell, const char *to)
{
    static char t[sizeof(g_text)];
    row_full();
    const size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    CHECK(n > 0u);
    const char *row = strstr(g_text, "\naileron_l1,");
    char *sum = strstr(g_text, "checksum,");
    REQUIRE_ALLOC(row);
    REQUIRE_ALLOC(sum);
    *sum = '\0';
    const char *at = row + 1;
    for (int i = 0; i < cell; ++i) {
        at = strchr(at, ',') + 1;
    }
    const size_t old = strcspn(at, ",\n");
    (void)snprintf(t, sizeof(t), "%.*s%s%s", (int)(at - g_text), g_text, to,
                   at + old);
    return plane_batch_parse(t, strlen(t), &g_p, &g_e);
}

/* The cell of a text in the row, by the columns' names. */
static int col(const char *name)
{
    row_full();
    (void)plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    const char *head = strstr(g_text, "\nposition,");
    REQUIRE_ALLOC(head);
    int n = 0;
    for (const char *p = head + 1; *p != '\n'; ++n) {
        const size_t k = strcspn(p, ",\n");
        if (k == strlen(name) && strncmp(p, name, k) == 0) {
            return n;
        }
        p += k + (p[k] == ',' ? 1u : 0u);
    }
    T_FAIL("no column %s", name);
    return 0;
}

/* One wrong cell refuses the whole file, at its row's line. */
TEST_CASE(one_wrong_cell_refuses_the_file)
{
    static const struct { const char *col, *to; } k[] = {
        { "servo", "BAD ID!" }, { "servo", "KST\x01X-00001" },
        { "servo", "KST\x7F-00001" },
        { "servo", "KST_X10-0000100000000000000000000000001" },
        { "port", "P5" }, { "port", "P0" }, { "port", "S1" }, { "port", "P" },
        { "state", "done" }, { "reason", "" }, { "reason", "70000" },
        { "reason", "1234567" }, { "reason", "-1" },
        { "up_left_deg", "" }, { "up_left_deg", "-20.0" },
        { "up_left_deg", "200.0" }, { "up_left_deg", "20.x" },
        { "up_left_deg", "x" },
        { "down_right_deg", "-1.0" }, { "down_right_deg", "y" },
        { "reserve_pct", "51" }, { "reserve_pct", "300" },
        { "reserve_pct", "z" },
        { "tolerance_deg", "-0.5" }, { "tolerance_deg", "30.0" },
        { "tolerance_deg", "q" },
        { "throw_1000us_deg", "" }, { "throw_1000us_deg", "181.0" },
        { "throw_2000us_deg", "abc" },
        { "end_1000us_us", "" }, { "end_1000us_us", "1e3" },
        { "end_2000us_us", "x" },
        { "binds", "" }, { "binds", "left" },
        { "bind_1000us_us", "x" }, { "bind_2000us_us", "x" },
        { "idle_ma", "x" }, { "peak_ma", "x" }, { "maker", "acme" },
        { "family", "other" }, { "family", "" },
        { "model", "a name far longer than any servo tells" },
        { "serial", "a number far longer than any servo tells" },
        { "value_1", "" }, { "value_1", "x" }, { "value_2", "x" },
        { "neutral_dus", "x" }, { "lower_dus", "x" }, { "upper_dus", "x" },
        { "reversed", "maybe" }, { "drive", "3" }, { "drive", "" },
        { "run", "a run's name that is far too long for a file on this "
                 "card and for its cell.csv" },
    };
    CHECK_EQ(with_cell(col("state"), "failed").err, PLANE_FILE_OK);
    CHECK_EQ(g_e.row[AIL].state, PLANE_FAILED);
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        const plane_file_res_t r = with_cell(col(k[i].col), k[i].to);
        if (r.err != PLANE_FILE_ERR_VALUE || r.line != 12u) {
            T_FAIL("%s \"%s\": %d at line %u", k[i].col, k[i].to, (int)r.err,
                   (unsigned)r.line);
        }
        CHECK_EQ(r.key, AIL);
        CHECK_EQ(g_e.number, 0u);           /* nothing of it stays */
        CHECK_STR_EQ(g_e.row[AIL].servo, "");
    }
    /* A figure that was not measured is an empty cell. */
    CHECK_EQ(with_cell(col("idle_ma"), "").err, PLANE_FILE_OK);
    CHECK(!g_e.row[AIL].idle);
    CHECK_EQ(with_cell(col("peak_ma"), "").err, PLANE_FILE_OK);
    CHECK_EQ(g_e.row[AIL].peak_ma, 0u);
    CHECK_EQ(with_cell(col("bind_1000us_us"), "").err, PLANE_FILE_OK);
    CHECK_EQ(g_e.row[AIL].bind_us[0], 0u);
    CHECK_EQ(with_cell(col("up_left_deg"), "20").err, PLANE_FILE_OK);
    CHECK_EQ(g_e.row[AIL].goals.throw_ddeg[0], 200u);
}

/* Read from a text of lines. */
static plane_file_err_t text_err(const char *text)
{
    return plane_batch_parse(text, strlen(text), &g_p, &g_e).err;
}

/* A row twice, one of no plane, one cell more or fewer; and what a
 * spreadsheet leaves: its byte order mark, its line ends, empty cells and
 * empty lines. */
TEST_CASE(the_rows_are_each_there_once)
{
    static char t[2u * sizeof(g_text)];
    row_full();
    CHECK(plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text)) > 0u);
    char *sum = strstr(g_text, "checksum,");
    const char *end = strstr(g_text, "end\n");
    const char *row = strstr(g_text, "aileron_l1,");
    REQUIRE_ALLOC(sum);
    REQUIRE_ALLOC(end);
    REQUIRE_ALLOC(row);
    *sum = '\0';
    const int head = (int)(row - g_text), len = (int)(end - row);
    (void)snprintf(t, sizeof(t), "%.*s%.*s%.*send\n", head, g_text, len, row,
                   len, row);
    CHECK_EQ(text_err(t), PLANE_FILE_ERR_TWICE);
    (void)snprintf(t, sizeof(t), "%.*swinglet%.*send\n", head, g_text,
                   len - 10, row + 10);
    CHECK_EQ(text_err(t), PLANE_FILE_ERR_KEY);
    (void)snprintf(t, sizeof(t), "%.*s%.*s,more\nend\n", head, g_text,
                   len - 1, row);
    CHECK_EQ(text_err(t), PLANE_FILE_ERR_MALFORMED);
    (void)snprintf(t, sizeof(t), "%.*saileron_l1,KST_X10-00001\nend\n", head,
                   g_text);
    CHECK_EQ(text_err(t), PLANE_FILE_ERR_MALFORMED);
    /* As a spreadsheet writes it back: no checksum of its own. */
    size_t k = (size_t)snprintf(t, sizeof(t), "\xEF\xBB\xBF");
    for (const char *p = g_text; *p != '\0' && k + 6u < sizeof(t); ++p) {
        if (*p == '\n') {
            k += (size_t)snprintf(t + k, sizeof(t) - k, ",,\r\n\r\n");
        } else {
            t[k++] = *p;
        }
    }
    t[k] = '\0';
    CHECK_EQ(text_err(t), PLANE_FILE_OK);
    CHECK_EQ(g_e.row[AIL].throw_ddeg[1], 199);
    CHECK_STR_EQ(g_e.row[AIL].run, "rudder auto_003.csv");
    /* A line after the end that is no checksum, and a second one. */
    row_full();
    CHECK(plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text)) > 0u);
    sum = strstr(g_text, "checksum,");
    REQUIRE_ALLOC(sum);
    (void)snprintf(t, sizeof(t), "%s%s", g_text, sum);
    CHECK_EQ(text_err(t), PLANE_FILE_ERR_CHECKSUM);
    (void)snprintf(t, sizeof(t), "%s\n", g_text);
    CHECK_EQ(text_err(t), PLANE_FILE_OK);
}

/* No text for what is no batch, and none cut short for want of room. */
TEST_CASE(what_is_no_batch_gives_no_text)
{
    char small[64], path[PLANE_BATCH_PATH_SIZE];
    row_full();
    CHECK_EQ(plane_batch_format(&g_p, &g_d, NULL, 10u), 0u);
    CHECK_EQ(plane_batch_format(&g_p, &g_d, g_text, 0u), 0u);
    CHECK_EQ(plane_batch_format(NULL, &g_d, g_text, sizeof(g_text)), 0u);
    CHECK_EQ(plane_batch_format(&g_p, NULL, g_text, sizeof(g_text)), 0u);
    for (int i = 0; i < 4; ++i) {
        plane_batch_data_t d = g_d;
        d.run = i == 0 ? 0u : i == 1 ? (uint8_t)PLANE_RUN_COUNT : d.run;
        d.pulses = i == 2   ? (uint8_t)PLANE_PULSES_COUNT
                   : i == 3 ? (uint8_t)PLANE_PULSES_NARROW : d.pulses;
        g_text[0] = 'x';
        CHECK_EQ(plane_batch_format(&g_p, &d, g_text, sizeof(g_text)), 0u);
        CHECK_EQ(g_text[0], '\0');
    }
    for (size_t cap = 1u; cap <= sizeof(small); cap += 21u) {
        CHECK_EQ(plane_batch_format(&g_p, &g_d, small, cap), 0u);
        CHECK_EQ(small[0], '\0');
    }
    /* A model with a letter the file does not take. */
    (void)snprintf(g_d.row[AIL].ident.model,
                   sizeof(g_d.row[AIL].ident.model), "X\x01Y\xFFZ,");
    const size_t n = plane_batch_format(&g_p, &g_d, g_text, sizeof(g_text));
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, &g_e).err, PLANE_FILE_OK);
    CHECK_STR_EQ(g_e.row[AIL].ident.model, "X_Y_Z_");
    /* The path: no name of a folder, a number too high, no room. */
    CHECK(plane_batch_path(path, sizeof(path), "a/b", 1u) != FM_NAME_OK);
    CHECK_EQ(plane_batch_path(path, sizeof(path), "Discus",
                              PLANE_BATCH_LAST + 1u), FM_NAME_LONG);
    CHECK_STR_EQ(path, "");
    CHECK_EQ(plane_batch_path(path, 20u, "Discus", 7u), FM_NAME_LONG);
    CHECK_STR_EQ(path, "");
    CHECK_EQ(plane_batch_path(path, sizeof(path), "Discus", 7u), FM_NAME_OK);
    CHECK_STR_EQ(path, "Planes/Discus/batch_007.csv");
    /* No plane: the file is read alone, as LOGS does. */
    CHECK_EQ(plane_batch_parse(g_text, n, NULL, &g_e).err, PLANE_FILE_OK);
    CHECK_STR_EQ(g_e.row[AIL].ident.model, "X_Y_Z_");
    CHECK_EQ(plane_batch_parse(g_text, n, &g_p, NULL).err,
             PLANE_FILE_ERR_ARG);
}

/* Any goal changed since keeps a pass off the plane; without the rows' goals
 * too.  A row that is open again takes the direction with it. */
TEST_CASE(a_pass_for_other_goals_is_not_caught_up)
{
    row_full();
    const plane_t was = g_p;
    CHECK_EQ(plane_batch_catch_up(NULL, &g_d), 0u);
    CHECK_EQ(plane_batch_catch_up(&g_p, NULL), 0u);
    for (int i = 0; i < 7; ++i) {
        g_p = was;
        plane_batch_data_t d = g_d;
        plane_goals_t *g = &d.row[AIL].goals;
        CHECK_EQ(plane_set_goals(&g_p, PLANE_G_AILERONS,
                                 &g_d.row[AIL].goals), PLANE_OK);
        g->throw_ddeg[0] = (uint16_t)(g->throw_ddeg[0] + (i == 1 ? 1u : 0u));
        g->throw_ddeg[1] = (uint16_t)(g->throw_ddeg[1] + (i == 2 ? 1u : 0u));
        g->reserve_pct = (uint8_t)(g->reserve_pct + (i == 3 ? 1u : 0u));
        g->tol_ddeg = (uint8_t)(g->tol_ddeg + (i == 4 ? 1u : 0u));
        d.row[AIL].goals_known = i != 5;
        d.run = i == 6 ? (uint8_t)PLANE_RUN_TEST : d.run;
        CHECK_EQ(plane_batch_catch_up(&g_p, &d), i == 0 ? 1u : 0u);
        CHECK_EQ(g_p.pos[AIL].state, i == 0 ? PLANE_PASSED : PLANE_OPEN);
    }
    g_p = was;
    CHECK_EQ(plane_set_goals(&g_p, PLANE_G_AILERONS, &g_d.row[AIL].goals),
             PLANE_OK);
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 1u);
    const plane_learned_t l = { .known = true };
    CHECK_EQ(plane_set_learned(&g_p, AIL, &l), PLANE_OK);
    CHECK_EQ(plane_set_result(&g_p, AIL, PLANE_PASSED, ""), PLANE_OK);
    g_d.row[AIL].state = PLANE_OPEN;
    CHECK_EQ(plane_batch_catch_up(&g_p, &g_d), 1u);
    CHECK_EQ(g_p.pos[AIL].state, PLANE_OPEN);
    CHECK(!g_p.pos[AIL].learned.known);
}

/* A port or a position there is not is not kept for a check. */
TEST_CASE(a_plug_at_no_port_is_not_kept)
{
    row_full();
    const plane_batch_data_t was = g_d;
    plane_batch_plug_at(NULL, &g_p, AIL, 1u);
    plane_batch_plug_at(&g_d, NULL, AIL, 1u);
    plane_batch_plug_at(&g_d, &g_p, PLANE_K_NONE, 1u);
    plane_batch_plug_at(&g_d, &g_p, AIL, 0u);
    plane_batch_plug_at(&g_d, &g_p, AIL, PLANE_NODE_PORTS + 1u);
    plane_batch_as_drawn(NULL, &g_p, 1u);
    plane_batch_as_drawn(&g_d, NULL, 1u);
    CHECK(memcmp(&g_d, &was, sizeof(was)) == 0);
    plane_batch_plug_at(&g_d, &g_p, AIL, 4u);
    CHECK_EQ(g_d.row[AIL].port, 4u);
    CHECK_EQ(g_d.check, 0x9u);          /* P4, and P1 that it left */
}

int main(void)
{
    RUN(a_call_in_another_step_changes_nothing);
    RUN(without_a_batch_nothing_is_done);
    RUN(a_batch_that_cannot_start_leaves_the_plane);
    RUN(a_port_that_is_not_there_is_not_driven);
    RUN(what_has_a_result_is_not_left_out);
    RUN(a_result_stands_without_a_name);
    RUN(one_wrong_cell_refuses_the_file);
    RUN(the_rows_are_each_there_once);
    RUN(what_is_no_batch_gives_no_text);
    RUN(a_pass_for_other_goals_is_not_caught_up);
    RUN(a_plug_at_no_port_is_not_kept);
    return test_summary("plane_batch_edges");
}
