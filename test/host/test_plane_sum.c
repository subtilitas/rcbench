/**
 * @file
 * @brief The summary of a batch (plane_sum.h): pairs, figures, differences and
 *         what keeps one back, the verdict of the tolerance, the counts and
 *         what comes next, and a plane that changed since.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_rig.h"

#include <stdio.h>

#include "plane_batch.h"
#include "plane_sum.h"

static plane_t g_p, g_then;
static plane_batch_data_t g_d;
static plane_sum_t g_s;

/* A motor plane of 2 ailerons, elevator, rudder and 2 other servos, each
 * position with a servo and a row that passed. */
static void batch(plane_run_t run)
{
    g_p = fresh(PLANE_MOTOR);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    CHECK_EQ(plane_set_count(&g_p, PLANE_ASK_OTHERS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_goals(&g_p, PLANE_G_AILERONS, &k_goals), PLANE_OK);
    memset(&g_d, 0, sizeof(g_d));
    g_d.number = 7u;
    g_d.run = (uint8_t)run;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&g_p, keys);
    CHECK_EQ(n, 6u);
    for (size_t i = 0; i < n; ++i) {
        CHECK_EQ(plane_set_servo(&g_p, keys[i], id_of(10u + (unsigned)i),
                                 NULL), PLANE_OK);
        plane_row_t *r = &g_d.row[keys[i]];
        memcpy(r->servo, g_p.pos[keys[i]].servo, sizeof(r->servo));
        r->state = PLANE_PASSED;
        r->line = r->throws = r->ends = r->idle = true;
        r->way = 1u;
        r->idle_ma = 50u;
    }
}

/* The summary, of the last batch or of an older one. */
static const plane_sum_row_t *sum(bool last)
{
    plane_batch_then(&g_d, &g_p, &g_then);
    plane_sum_make(&g_s, &g_d, &g_then, last ? &g_p : NULL);
    return g_s.row;
}

#define L (&g_d.row[PLANE_K_AILERON_L1])
#define R (&g_d.row[PLANE_K_AILERON_R1])

/* The ailerons' throws: 20.3° up and 12.6° down, 19.8° and 12.0°. */
static void throws(void)
{
    batch(PLANE_RUN_RUDDER_AUTO);
    L->goals_known = R->goals_known = true;
    L->goals = R->goals = (plane_goals_t){ { 200u, 120u }, 10u, 5u, 0u };
    L->throw_ddeg[0] = 203;
    L->throw_ddeg[1] = -126;
    R->throw_ddeg[0] = -120;        /* mounted mirrored */
    R->throw_ddeg[1] = 198;
}

TEST_CASE(throws_of_a_pair_up_against_up)
{
    throws();
    const plane_sum_row_t *w = sum(true);
    CHECK_EQ(g_s.rows, 3u);         /* ailerons, elevator, rudder */
    CHECK_EQ(g_s.figs, 2u);
    CHECK_EQ(g_s.apart, 2u);        /* no hinge */
    CHECK_EQ(w[0].side[0].key, PLANE_K_AILERON_L1);
    CHECK_EQ(w[0].side[1].key, PLANE_K_AILERON_R1);
    CHECK_EQ(w[0].side[0].fig[0].v, 203);
    CHECK_EQ(w[0].side[0].fig[1].v, 126);
    CHECK_EQ(w[0].side[1].fig[0].v, 198);
    CHECK_EQ(w[0].side[1].fig[1].v, 120);
    CHECK(!w[0].side[0].fig[0].out);    /* 0.3° */
    CHECK(w[0].side[0].fig[1].out);     /* 0.6° of 0.5° */
    CHECK(!w[0].side[1].fig[1].out);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_OK);
    CHECK_EQ(w[0].diff[0].v, 5);
    CHECK_EQ(w[0].diff[1].v, 6);
    CHECK_EQ(w[1].side[1].key, PLANE_K_NONE);
    CHECK_EQ(w[1].diff[0].why, PLANE_CMP_ALONE);
    /* The tolerance's edge is in it, below as above. */
    L->throw_ddeg[1] = -125;
    CHECK(!sum(true)->side[0].fig[1].out);
    L->throw_ddeg[1] = -114;
    CHECK(sum(true)->side[0].fig[1].out);
    /* Without goals nothing is out. */
    L->goals_known = false;
    CHECK(!sum(true)->side[0].fig[1].out);
}

TEST_CASE(the_axis_and_the_hinge_line_are_not_compared)
{
    throws();
    R->line = false;
    const plane_sum_row_t *w = sum(true);
    CHECK(!w[0].side[0].axis);
    CHECK(w[0].side[1].axis);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_AXIS);
    /* One out of format 1: about which is not known, whatever the other. */
    R->line_unknown = true;
    for (int i = 0; i < 2; ++i) {
        L->line = i == 0;
        w = sum(true);
        CHECK(w[0].side[1].unsure && !w[0].side[1].axis);
        CHECK_EQ(w[0].diff[0].why, PLANE_CMP_ABOUT);
        CHECK_EQ(w[0].diff[1].why, PLANE_CMP_ABOUT);
    }
    R->line_unknown = false;
    L->line = false;                /* two alike */
    CHECK_EQ(sum(true)->diff[0].why, PLANE_CMP_OK);
    R->throws = false;
    w = sum(true);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_NONE);
    CHECK(!w[0].side[1].axis);
    CHECK(!w[0].side[1].fig[0].known);
}

TEST_CASE(ends_by_the_surfaces_way_from_the_center)
{
    batch(PLANE_RUN_LIMIT_RUN);
    L->end_us[0] = 1100u;           /* up at 1000us */
    L->end_us[1] = 1950u;
    R->way = 2u;                    /* down at 1000us */
    R->end_us[0] = 1060u;
    R->end_us[1] = 1880u;
    const plane_sum_row_t *w = sum(true);
    CHECK_EQ(g_s.rows, 5u);
    CHECK_EQ(g_s.apart, 0u);
    CHECK_EQ(w[0].side[0].fig[0].v, 1100);
    CHECK_EQ(w[0].side[1].fig[0].v, 1880);
    CHECK_EQ(w[0].side[1].fig[1].v, 1060);
    CHECK_EQ(w[0].diff[0].v, 20);   /* 400us and 380us */
    CHECK_EQ(w[0].diff[1].v, 10);   /* 450us and 440us */
    g_d.pulses = PLANE_PULSES_NARROW;
    L->end_us[0] = 700u;
    R->end_us[1] = 840u;
    CHECK_EQ(sum(true)->diff[0].v, 20);     /* 60us and 80us from 760us */
    /* The direction of one side not said: no difference. */
    R->way = 0u;
    w = sum(true);
    CHECK(w[0].side[1].by_pulse);
    CHECK(!w[0].side[0].by_pulse);
    CHECK_EQ(w[0].side[1].fig[0].v, 1060);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_WAY);
}

TEST_CASE(currents_above_the_rest)
{
    batch(PLANE_RUN_TEST);
    L->travel_ms = 120u;
    R->travel_ms = 131u;
    L->hold_ma = 350u;
    R->hold_ma = 420u;
    L->peak_ma = 1050u;
    R->peak_ma = 30u;               /* under its rest */
    R->idle_ma = 200u;
    const plane_sum_row_t *w = sum(true);
    CHECK_EQ(g_s.figs, 3u);
    CHECK_EQ(w[0].side[0].fig[1].v, 300);
    CHECK_EQ(w[0].side[1].fig[1].v, 220);
    CHECK_EQ(w[0].side[0].fig[2].v, 1000);
    CHECK_EQ(w[0].side[1].fig[2].v, 0);
    CHECK_EQ(w[0].side[0].amps, PLANE_AMPS_ABOVE);
    CHECK_EQ(w[0].diff[0].v, 11);
    CHECK_EQ(w[0].diff[1].v, 80);
    /* A rest over 200mA, or none: shown and not compared; the travel is. */
    R->idle_ma = 201u;
    w = sum(true);
    CHECK_EQ(w[0].side[1].amps, PLANE_AMPS_BUSY);
    CHECK_EQ(w[0].side[1].fig[1].v, 420);
    CHECK_EQ(w[0].diff[1].why, PLANE_CMP_REST);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_OK);
    R->idle = false;
    w = sum(true);
    CHECK_EQ(w[0].side[1].amps, PLANE_AMPS_RAIL);
    CHECK_EQ(w[0].side[1].fig[1].v, 420);
    CHECK_EQ(w[0].diff[1].why, PLANE_CMP_REST);
    /* Of a servo node both are their port's, nothing is subtracted. */
    L->own = R->own = true;
    w = sum(true);
    CHECK_EQ(w[0].side[0].amps, PLANE_AMPS_PORT);
    CHECK_EQ(w[0].side[0].fig[1].v, 350);
    CHECK_EQ(w[0].diff[1].v, 70);
    R->own = false;
    R->idle = true;
    R->idle_ma = 50u;
    CHECK_EQ(sum(true)->diff[1].why, PLANE_CMP_REST);
    /* Two voltages. */
    R->supply_dv = 84u;
    CHECK_EQ(sum(true)->diff[0].why, PLANE_CMP_SUPPLY);
    L->travel_ms = 0u;
    w = sum(true);
    CHECK(!w[0].side[0].fig[0].known);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_NONE);
}

TEST_CASE(what_does_not_count_is_not_compared)
{
    throws();
    static const uint8_t k_not[] = { PLANE_OPEN, PLANE_SKIPPED };
    for (size_t i = 0u; i < sizeof(k_not); ++i) {
        R->state = k_not[i];
        CHECK_EQ(sum(true)->diff[0].why, PLANE_CMP_ALONE);
    }
    R->state = PLANE_FAILED;        /* a finished run's figures count */
    CHECK_EQ(sum(true)->diff[0].why, PLANE_CMP_OK);
}

TEST_CASE(the_worst_comes_first)
{
    batch(PLANE_RUN_LIMIT_RUN);
    (void)sum(true);
    CHECK_EQ(g_s.total, 6u);
    CHECK_EQ(g_s.count[PLANE_PASSED], 6u);
    CHECK_EQ(g_s.next, PLANE_NEXT_NOTHING);
    CHECK_EQ(g_s.next_key, PLANE_K_NONE);
    static const struct { uint8_t state; plane_next_t n; } k[] = {
        { PLANE_FREE, PLANE_NEXT_NOTHING }, { PLANE_SKIPPED, PLANE_NEXT_SKIPPED },
        { PLANE_BINDS, PLANE_NEXT_BINDS }, { PLANE_OPEN, PLANE_NEXT_OPEN },
        { PLANE_FAILED, PLANE_NEXT_FAILED },
    };
    static const plane_key_t at[] = {
        PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_ELEVATOR_1,
        PLANE_K_OTHER_1, PLANE_K_RUDDER_1,
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        g_d.row[at[i]].state = k[i].state;
        (void)sum(true);
        CHECK_EQ(g_s.next, k[i].n);
        CHECK_EQ(g_s.next_key, k[i].n == PLANE_NEXT_NOTHING ? PLANE_K_NONE
                                                            : at[i]);
        CHECK_EQ(g_s.count[k[i].state], 1u);
    }
    /* A servo with a failed run's values before all of them, whatever its
     * state is. */
    L->restore[1] = 120u;
    (void)sum(true);
    CHECK_EQ(g_s.next, PLANE_NEXT_RESTORE);
    CHECK_EQ(g_s.next_key, PLANE_K_AILERON_L1);
    CHECK_EQ(g_s.total, 6u);
}

TEST_CASE(goals_set_anew_open_the_position)
{
    throws();
    plane_goals_t g = k_goals;
    g.throw_ddeg[0] = 250u;
    CHECK_EQ(plane_set_goals(&g_p, PLANE_G_AILERONS, &g), PLANE_OK);
    const plane_sum_row_t *w = sum(true);
    CHECK_EQ(w[0].side[0].mark, PLANE_MARK_OLD_GOALS);
    CHECK_EQ(w[0].side[0].state, PLANE_OPEN);
    CHECK_EQ(w[0].side[0].fig[0].v, 203);       /* the figure stays */
    CHECK(!w[0].side[0].fig[0].out);            /* of the goals it had */
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_ALONE);
    CHECK_EQ(g_s.count[PLANE_OPEN], 2u);
    CHECK_EQ(g_s.next, PLANE_NEXT_OPEN);
    /* An older batch keeps its verdict. */
    w = sum(false);
    CHECK_EQ(w[0].side[0].mark, PLANE_MARK_NONE);
    CHECK_EQ(w[0].side[0].state, PLANE_PASSED);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_OK);
    CHECK_EQ(g_s.next, PLANE_NEXT_NOTHING);
}

/* A servo less, another servo, other surfaces, another type: out of the rows
 * alone, no pair of what is none. */
TEST_CASE(a_plane_changed_since)
{
    throws();
    (void)sum(true);
    g_d.shape.known = true;
    g_d.shape.type = g_p.type;
    memcpy(g_d.shape.count, g_p.count, sizeof(g_p.count));
    (void)sum(true);
    CHECK(!g_s.changed);
    /* Another servo on the right. */
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_AILERON_R1, "ACME-00001", NULL),
             PLANE_OK);
    const plane_sum_row_t *w = sum(true);
    CHECK(g_s.changed);
    CHECK_EQ(w[0].side[1].mark, PLANE_MARK_OTHER_SERVO);
    CHECK_EQ(w[0].side[1].fig[0].v, 198);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_ALONE);
    CHECK_EQ(g_s.total, 4u);        /* it has no result: open, and next */
    CHECK_EQ(g_s.count[PLANE_PASSED], 3u);
    CHECK_EQ(g_s.count[PLANE_OPEN], 1u);
    CHECK_EQ(g_s.next, PLANE_NEXT_OPEN);
    CHECK_EQ(g_s.next_key, PLANE_K_AILERON_R1);
    R->state = PLANE_FAILED;                    /* of a servo that went */
    R->restore[0] = 120u;
    (void)sum(true);
    CHECK_EQ(g_s.next, PLANE_NEXT_OPEN);
    CHECK_EQ(g_s.count[PLANE_FAILED], 0u);
    /* None there now. */
    CHECK_EQ(plane_set_servo(&g_p, PLANE_K_AILERON_R1, "", NULL), PLANE_OK);
    CHECK_EQ(sum(true)->side[1].mark, PLANE_MARK_OTHER_SERVO);
    CHECK(g_s.changed);
    CHECK_EQ(g_s.total, 3u);
    CHECK_EQ(g_s.next, PLANE_NEXT_NOTHING);
    /* None there then: the pair has one side. */
    memset(R, 0, sizeof(*R));
    w = sum(true);
    CHECK_EQ(g_s.rows, 3u);
    CHECK_EQ(w[0].side[1].mark, PLANE_MARK_NO_SERVO);
    CHECK_EQ(w[0].side[1].key, PLANE_K_AILERON_R1);
    CHECK_EQ(w[0].diff[0].why, PLANE_CMP_ALONE);
    CHECK(!g_s.changed);
    /* Neither: no row. */
    memset(L, 0, sizeof(*L));
    (void)sum(true);
    CHECK_EQ(g_s.rows, 2u);
    CHECK(g_s.changed);                         /* the plane has the left */
    CHECK_EQ(g_s.next, PLANE_NEXT_OPEN);
    CHECK_EQ(g_s.next_key, PLANE_K_AILERON_L1);
    CHECK_EQ(g_s.total, 3u);
    /* The type and the surfaces of the file, not of now. */
    throws();
    g_d.shape.known = true;
    g_d.shape.type = g_p.type;
    memcpy(g_d.shape.count, g_p.count, sizeof(g_p.count));
    g_p = fresh(PLANE_HELICOPTER);
    w = sum(true);
    CHECK(g_s.changed);
    CHECK_EQ(g_s.rows, 3u);
    CHECK_EQ(w[0].side[1].key, PLANE_K_AILERON_R1);
    CHECK_EQ(w[0].side[0].mark, PLANE_MARK_OTHER_SERVO);
    CHECK_EQ(g_s.total, 0u);
    w = sum(false);                             /* as an older batch */
    CHECK_EQ(w[0].diff[0].v, 5);
    CHECK_EQ(g_s.total, 4u);
    CHECK(!g_s.changed);
}

/* Every plane there is, its positions full or every second one empty: each
 * servo of the run is in one row, a pair is left and right of one kind, and
 * no figure comes from a row that has none. */
static void check_shape(plane_run_t run, unsigned gap)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&g_p, keys);
    memset(&g_d, 0, sizeof(g_d));
    g_d.run = (uint8_t)run;
    unsigned want = 0u, have = 0u;
    for (size_t i = 0u; i < n; ++i) {
        if (gap == 0u || i % 2u == gap - 1u) {
            (void)snprintf(g_d.row[keys[i]].servo, SERVO_ID_SIZE, "%s",
                           id_of((unsigned)i));
            want += plane_batch_takes(&g_p, keys[i], run) ? 1u : 0u;
        }
    }
    const plane_sum_row_t *w = sum(false);
    CHECK_EQ(g_s.total, want);
    for (unsigned i = 0u; i < g_s.rows; ++i) {
        plane_pos_info_t a, b;
        CHECK(plane_pos_info(&g_p, w[i].side[0].key, &a));
        have += w[i].side[0].mark == PLANE_MARK_NONE ? 1u : 0u;
        if (w[i].side[1].key != PLANE_K_NONE) {
            CHECK(plane_pos_info(&g_p, w[i].side[1].key, &b));
            CHECK_EQ(a.kind, b.kind);
            CHECK_EQ(a.side, PLANE_SIDE_LEFT);
            CHECK_EQ(b.side, PLANE_SIDE_RIGHT);
            CHECK_EQ(a.partner, w[i].side[1].key);
            have += w[i].side[1].mark == PLANE_MARK_NONE ? 1u : 0u;
        }
    }
    CHECK_EQ(have, want);
}

TEST_CASE(every_plane_has_its_rows)
{
    for (unsigned t = 0u; t < PLANE_TYPE_COUNT; ++t) {
        for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
            plane_range_t r;
            if (!plane_ask((plane_type_t)t, (plane_ask_t)a, &r)) {
                continue;
            }
            for (unsigned v = r.min; v <= r.max; ++v) {
                g_p = fresh((plane_type_t)t);
                CHECK_EQ(plane_set_count(&g_p, (plane_ask_t)a, v), PLANE_OK);
                for (unsigned gap = 0u; gap < 3u; ++gap) {
                    check_shape(PLANE_RUN_RUDDER_AUTO, gap);
                    check_shape(PLANE_RUN_TEST, gap);
                }
            }
        }
    }
}

TEST_CASE(nothing_to_sum)
{
    batch(PLANE_RUN_TEST);
    plane_sum_make(NULL, &g_d, &g_p, NULL);
    memset(&g_s, 0xFF, sizeof(g_s));
    plane_sum_make(&g_s, NULL, &g_p, NULL);
    CHECK_EQ(g_s.rows, 0u);
    CHECK_EQ(g_s.next_key, PLANE_K_NONE);
    memset(&g_s, 0xFF, sizeof(g_s));
    plane_sum_make(&g_s, &g_d, NULL, NULL);
    CHECK_EQ(g_s.rows, 0u);
}

int main(void)
{
    RUN(throws_of_a_pair_up_against_up);
    RUN(the_axis_and_the_hinge_line_are_not_compared);
    RUN(ends_by_the_surfaces_way_from_the_center);
    RUN(currents_above_the_rest);
    RUN(what_does_not_count_is_not_compared);
    RUN(the_worst_comes_first);
    RUN(goals_set_anew_open_the_position);
    RUN(a_plane_changed_since);
    RUN(every_plane_has_its_rows);
    RUN(nothing_to_sum);
    return test_summary("plane_sum");
}
