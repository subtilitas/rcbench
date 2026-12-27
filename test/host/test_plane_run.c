/**
 * @file
 * @brief The plane model (shared/plane/plane.c) and its runs: the results that
 *         end with their goals, which way up is, the supply, length and name a
 *         run takes, and the batch.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "greatest.h"

#include "plane.h"
#include "plane_rig.h"
#include "settings.h"

/* --- results and goals ------------------------------------------------------- */

/* A plane with goals for its flaps, the left one passed and the right one
 * failed in a batch of @p run. */
static plane_t passed_flaps(plane_run_t run)
{
    plane_t p = fresh(PLANE_GLIDER);

    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k_goals), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_L1, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_R1, id_of(2u), NULL), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, run, 1u), PLANE_OK);
    const char *file = (run == PLANE_RUN_RUDDER_AUTO) ? "rudder auto_001.csv"
                       : (run == PLANE_RUN_TEST) ? "automatic test_001.csv"
                                                 : "limit run_001.csv";
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_L1, PLANE_PASSED, file),
             PLANE_OK);
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_R1, PLANE_FAILED, file),
             PLANE_OK);
    return p;
}

static void expect_flaps(const plane_t *p, plane_state_t l, plane_state_t r)
{
    CHECK_EQ(p->pos[PLANE_K_FLAP_L1].state, l);
    CHECK_EQ(p->pos[PLANE_K_FLAP_R1].state, r);
}

TEST_CASE(new_goals_open_every_rudder_auto_result_of_the_group)
{
    static const struct {
        plane_goals_t g;
        bool          opens;
    } k[] = {
        { { { 200u, 120u }, 10u, 5u, 45u }, false },
        { { { 200u, 120u }, 10u, 5u, 60u }, false },   /* a length alone */
        { { { 201u, 120u }, 10u, 5u, 45u }, true },
        { { { 200u, 121u }, 10u, 5u, 45u }, true },
        { { { 200u, 120u }, 11u, 5u, 45u }, true },
        { { { 200u, 120u }, 10u, 6u, 45u }, true },
    };
    plane_t p;

    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        p = passed_flaps(PLANE_RUN_RUDDER_AUTO);
        CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k[i].g), PLANE_OK);
        expect_flaps(&p, k[i].opens ? PLANE_OPEN : PLANE_PASSED,
                     k[i].opens ? PLANE_OPEN : PLANE_FAILED);
        CHECK(same_goals(&p, PLANE_G_FLAPS, &k[i].g));
        CHECK_STR_EQ(p.pos[PLANE_K_FLAP_L1].run, "rudder auto_001.csv");
    }
    p = passed_flaps(PLANE_RUN_RUDDER_AUTO);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_AILERONS, &k_other), PLANE_OK);
    expect_flaps(&p, PLANE_PASSED, PLANE_FAILED);      /* another group */
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_R1, PLANE_SKIPPED, NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, NULL), PLANE_OK);
    expect_flaps(&p, PLANE_OPEN, PLANE_SKIPPED);
    /* A refused one leaves goals and results. */
    p = passed_flaps(PLANE_RUN_RUDDER_AUTO);
    plane_goals_t bad = k_other;
    bad.reserve_pct = 51u;
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &bad), PLANE_ERR_RESERVE);
    expect_flaps(&p, PLANE_PASSED, PLANE_FAILED);
    CHECK(same_goals(&p, PLANE_G_FLAPS, &k_goals));

    p = passed_flaps(PLANE_RUN_LIMIT_RUN);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k_other), PLANE_OK);
    expect_flaps(&p, PLANE_PASSED, PLANE_FAILED);
    p = passed_flaps(PLANE_RUN_TEST);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k_other), PLANE_OK);
    expect_flaps(&p, PLANE_PASSED, PLANE_FAILED);
}

TEST_CASE(a_hidden_result_of_the_group_opens_too)
{
    const plane_key_t k = PLANE_K_RUDDER_2;
    plane_t p = fresh(PLANE_AEROBATICS);

    CHECK_EQ(plane_set_count(&p, PLANE_ASK_RUDDERS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_RUDDERS, &k_goals), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_RUDDER_AUTO, 1u), PLANE_OK);
    CHECK_EQ(plane_next_open(&p), k);
    CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, ""), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_RUDDERS, 1u), PLANE_OK);
    CHECK_EQ(p.pos[k].state, PLANE_PASSED);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_RUDDERS, &k_other), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_RUDDERS, 2u), PLANE_OK);
    CHECK_EQ(p.pos[k].state, PLANE_OPEN);
    CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, ""), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_TEST, 2u), PLANE_OK);
    CHECK_EQ(p.pos[k].state, PLANE_OPEN);
}

TEST_CASE(a_new_port_target_and_supply_keep_the_result)
{
    plane_t p = passed_flaps(PLANE_RUN_RUDDER_AUTO);

    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 1u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_node(&p, ADDR, ""), PLANE_OK);
    CHECK_EQ(plane_set_bench(&p), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, PLANE_K_FLAP_L1, 60u), PLANE_OK);
    expect_flaps(&p, PLANE_PASSED, PLANE_FAILED);
}

/* --- directions --------------------------------------------------------------- */

/* A surface: how its angle about the axis goes by the node's clip, and which
 * way 1000us moves it. */
typedef struct {
    bool up_at_1000us;
    bool turned;          /* the node clipped on turned by 180 degrees */
} surface_t;

/* The change of the node's angle for a small move of the pulse. */
static float raw_move(const surface_t *s, bool to_1000us, float deg)
{
    const bool up = s->up_at_1000us == to_1000us;
    return (up != s->turned) ? deg : -deg;
}

/* What a person sees. */
static unsigned seen(const surface_t *s, bool to_1000us)
{
    return (s->up_at_1000us == to_1000us) ? PLANE_THROW_UP
                                          : PLANE_THROW_DOWN;
}

TEST_CASE(a_persons_answer_makes_the_up_angle_positive)
{
    for (unsigned i = 0u; i < 8u; ++i) {
        const surface_t s = { (i & 1u) != 0u, (i & 2u) != 0u };
        const bool to = (i & 4u) != 0u;
        plane_learned_t l = { false, 0u, false, 0u };
        plane_t p = fresh(PLANE_GLIDER);

        CHECK(plane_learn(1u, raw_move(&s, to, 2.0f), to, seen(&s, to), &l));
        CHECK(l.known);
        CHECK_EQ(l.axis, 1u);
        CHECK_EQ(l.at_1000us, s.up_at_1000us ? PLANE_THROW_UP
                                             : PLANE_THROW_DOWN);
        /* Up, the angle after the sign is above 0. */
        const float up = raw_move(&s, s.up_at_1000us, 2.0f);
        CHECK((l.neg ? -up : up) > 0.0f);

        CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_L1, id_of(1u), NULL),
                 PLANE_OK);
        CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L1, 1u, 2.0f, to),
                 PLANE_MOVE_UNKNOWN);
        CHECK_EQ(plane_set_learned(&p, PLANE_K_FLAP_L1, &l), PLANE_OK);
        for (unsigned d = 0u; d < 2u; ++d) {
            const float raw = raw_move(&s, d == 0u, 1.0f);
            CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L1, 1u, raw, d == 0u),
                     PLANE_MOVE_OK);
            CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L1, 0u, raw, d == 0u),
                     PLANE_MOVE_AXIS);
            CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L1, 1u, raw * 0.99f,
                                      d == 0u), PLANE_MOVE_SMALL);
            /* The node turned by 180 degrees, or the servo reversed. */
            CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L1, 1u, -raw,
                                      d == 0u), PLANE_MOVE_DIRECTION);
        }
        CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L1, 1u, NAN, true),
                 PLANE_MOVE_SMALL);
        CHECK_EQ(plane_move_check(&p, PLANE_K_FLAP_L2, 1u, 2.0f, true),
                 PLANE_MOVE_UNKNOWN);
        CHECK_EQ(plane_move_check(NULL, PLANE_K_FLAP_L1, 1u, 2.0f, true),
                 PLANE_MOVE_UNKNOWN);
    }
}

TEST_CASE(a_move_that_shows_nothing_is_not_learned)
{
    plane_learned_t l = { false, 0u, false, 0u };

    CHECK(!plane_learn(0u, 0.99f, true, PLANE_THROW_UP, &l));
    CHECK(!plane_learn(0u, -0.99f, true, PLANE_THROW_UP, &l));
    CHECK(!plane_learn(0u, NAN, true, PLANE_THROW_UP, &l));
    CHECK(!plane_learn(2u, 5.0f, true, PLANE_THROW_UP, &l));
    CHECK(!plane_learn(0u, 5.0f, true, 2u, &l));
    CHECK(!plane_learn(0u, 5.0f, true, PLANE_THROW_UP, NULL));
    CHECK(!l.known);
    CHECK(plane_learn(0u, 1.0f, true, PLANE_THROW_UP, &l));
    CHECK(l.known && !l.neg);
}

TEST_CASE(mirrored_servos_share_goals_and_get_their_own_targets)
{
    static const plane_learned_t up = { true, 0u, false, PLANE_THROW_UP };
    static const plane_learned_t down = { true, 0u, false, PLANE_THROW_DOWN };
    const plane_key_t l = PLANE_K_AILERON_L1;
    const plane_key_t r = PLANE_K_AILERON_R1;
    plane_t p = fresh(PLANE_GLIDER);
    float deg[2] = { -1.0f, -1.0f };

    CHECK_EQ(plane_set_servo(&p, l, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, r, id_of(2u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, l, &up), PLANE_OK);
    CHECK(!plane_rauto_targets(&p, l, deg));       /* no goals */
    CHECK_EQ(plane_set_goals(&p, PLANE_G_AILERONS, &k_goals), PLANE_OK);
    CHECK(!plane_rauto_targets(&p, r, deg));       /* nothing learned */
    CHECK(!plane_rauto_targets(&p, l, NULL));
    CHECK(!plane_rauto_targets(&p, PLANE_K_FLAP_L2, deg));
    CHECK(!plane_rauto_targets(NULL, l, deg));
    CHECK_FEQ(deg[0], -1.0f);
    CHECK_FEQ(deg[1], -1.0f);
    CHECK_EQ(plane_set_learned(&p, r, &down), PLANE_OK);
    CHECK(plane_rauto_targets(&p, l, deg));
    CHECK_FEQ(deg[0], 20.0f);
    CHECK_FEQ(deg[1], 12.0f);
    CHECK(plane_rauto_targets(&p, r, deg));
    CHECK_FEQ(deg[0], 12.0f);
    CHECK_FEQ(deg[1], 20.0f);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_AILERONS, NULL), PLANE_OK);
    CHECK(!plane_rauto_targets(&p, l, deg));
}

/* --- inputs --------------------------------------------------------------------- */

TEST_CASE(a_supply_is_the_servos)
{
    plane_t p = fresh(PLANE_GLIDER);
    const plane_key_t k = PLANE_K_FLAP_L1;

    CHECK_EQ(plane_set_supply(&p, k, 0u), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, k, 60u), PLANE_ERR_NO_SERVO);
    CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, k, 47u), PLANE_ERR_SUPPLY);
    CHECK_EQ(plane_set_supply(&p, k, 85u), PLANE_ERR_SUPPLY);
    CHECK_EQ(plane_set_supply(&p, k, 256u + 60u), PLANE_ERR_SUPPLY);
    /* TEST has four steps; what it cannot run is refused here. */
    for (unsigned dv = 1u; dv < 256u; ++dv) {
        const bool step = dv == 48u || dv == 60u || dv == 74u || dv == 84u;
        CHECK_EQ(plane_set_supply(&p, k, dv),
                 step ? PLANE_OK : PLANE_ERR_SUPPLY);
    }
    CHECK_EQ(plane_set_supply(&p, k, 0u), PLANE_OK);
    CHECK_EQ(plane_pos(&p, k)->supply_dv, 0u);
    CHECK_EQ(plane_set_supply(&p, k, 48u), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, k, 84u), PLANE_OK);
    CHECK_EQ(plane_pos(&p, k)->supply_dv, 84u);
    CHECK_EQ(plane_set_supply(&p, k, 0u), PLANE_OK);
    CHECK_EQ(plane_pos(&p, k)->supply_dv, 0u);
    CHECK_EQ(plane_set_supply(&p, PLANE_K_FLAP_L2, 60u), PLANE_ERR_POSITION);
}

TEST_CASE(a_position_takes_a_name_of_its_own)
{
    static const char *const bad[] = {
        "a,b", "a/b", "a\"b", " a", "a.", "a\tb", "\xE2\x82\xAC",
        "123456789012345678901234",
    };
    plane_t p = fresh(PLANE_GLIDER);
    const plane_key_t k = PLANE_K_OTHER_1;

    CHECK_EQ(plane_set_name(&p, k, "tow hook"), PLANE_ERR_POSITION);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    CHECK_EQ(plane_set_name(&p, k, "Seglerkupplung \xC3\xBC"), PLANE_OK);
    CHECK_EQ(plane_set_name(&p, k, "12345678901234567890123"), PLANE_OK);
    CHECK_EQ(plane_set_name(&p, k, NULL), PLANE_ERR_ARG);
    for (size_t i = 0u; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(plane_set_name(&p, k, bad[i]), PLANE_ERR_NAME);
    }
    CHECK_STR_EQ(p.pos[k].name, "12345678901234567890123");
    CHECK_EQ(plane_set_name(&p, k, ""), PLANE_OK);
    CHECK_STR_EQ(p.pos[k].name, "");
}

/* --- the batch ------------------------------------------------------------------- */

TEST_CASE(a_batch_starts_open_and_goes_on_at_the_first_open_one)
{
    plane_t p = passed_flaps(PLANE_RUN_LIMIT_RUN);

    CHECK_EQ(plane_next_open(&p), PLANE_K_NONE);   /* the others have none */
    const plane_t was = p;
    CHECK_EQ(plane_start_batch(NULL, PLANE_RUN_TEST, 1u), PLANE_ERR_ARG);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_NONE, 1u), PLANE_ERR_ARG);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_COUNT, 1u), PLANE_ERR_ARG);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_TEST, 1000u), PLANE_ERR_BATCH);
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);

    CHECK_EQ(plane_set_result(&p, PLANE_K_RUDDER_1, PLANE_SKIPPED, NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_TEST, 999u), PLANE_OK);
    CHECK_EQ(plane_next_open(&p), PLANE_K_NONE);   /* hidden ones wait */
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 1u), PLANE_OK);
    CHECK_EQ(p.run, PLANE_RUN_TEST);
    CHECK_EQ(p.batch, 999u);
    CHECK_EQ(p.pos[PLANE_K_RUDDER_1].state, PLANE_OPEN);
    expect_flaps(&p, PLANE_OPEN, PLANE_OPEN);
    CHECK_STR_EQ(p.pos[PLANE_K_FLAP_L1].run, "limit run_001.csv");

    CHECK_EQ(plane_next_open(&p), PLANE_K_FLAP_L1);
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_L1, PLANE_SKIPPED, NULL),
             PLANE_OK);
    CHECK_EQ(plane_next_open(&p), PLANE_K_FLAP_R1);
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_R1, PLANE_PASSED, ""),
             PLANE_OK);
    CHECK_EQ(plane_next_open(&p), PLANE_K_NONE);
    CHECK_EQ(plane_next_open(NULL), PLANE_K_NONE);

    p = fresh(PLANE_GLIDER);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_L1, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_next_open(&p), PLANE_K_NONE);   /* no batch */
}

TEST_CASE(a_result_is_of_the_batchs_kind_of_run)
{
    static const char *const files[] = {
        "rudder auto_002.csv", "limit run_002.csv", "automatic test_002.csv",
    };
    const plane_key_t k = PLANE_K_FLAP_L1;

    for (unsigned r = PLANE_RUN_RUDDER_AUTO; r < PLANE_RUN_COUNT; ++r) {
        for (unsigned f = 0u; f < 3u; ++f) {
            plane_t p = fresh(PLANE_GLIDER);
            const plane_err_t want =
                (f + 1u == r) ? PLANE_OK : PLANE_ERR_RUN;

            CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
            CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, files[f]),
                     PLANE_ERR_NO_BATCH);
            CHECK_EQ(plane_start_batch(&p, (plane_run_t)r, 1u), PLANE_OK);
            CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, files[f]), want);
            CHECK_EQ(plane_set_result(&p, k, PLANE_FAILED, files[f]), want);
            /* An older file stays named at an open or a skipped one, and
             * is no file of a result. */
            CHECK_EQ(plane_set_result(&p, k, PLANE_OPEN, files[f]), PLANE_OK);
            CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, NULL), want);
            CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, ""), PLANE_OK);
        }
    }
}

int main(void)
{
    RUN(new_goals_open_every_rudder_auto_result_of_the_group);
    RUN(a_hidden_result_of_the_group_opens_too);
    RUN(a_new_port_target_and_supply_keep_the_result);
    RUN(a_persons_answer_makes_the_up_angle_positive);
    RUN(a_move_that_shows_nothing_is_not_learned);
    RUN(mirrored_servos_share_goals_and_get_their_own_targets);
    RUN(a_supply_is_the_servos);
    RUN(a_position_takes_a_name_of_its_own);
    RUN(a_batch_starts_open_and_goes_on_at_the_first_open_one);
    RUN(a_result_is_of_the_batchs_kind_of_run);
    return test_summary("plane_run");
}
