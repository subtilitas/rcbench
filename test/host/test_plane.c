/**
 * @file
 * @brief The plane model (shared/plane/plane.c): every type with every
 *         combination of counts, the positions' order, sides and partners, what
 *         a position keeps through a change of counts, and every refusal.
 *
 * A type goes from each combination of its counts to each other one and
 * back, and every position holds what it held.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "hinge_sim.h"
#include "plane.h"
#include "plane_rig.h"
#include "port_ref.h"
#include "rcnode.h"
#include "rnode_view.h"
#include "servo_rudder_auto.h"
#include "settings.h"

_Static_assert(PLANE_BENCH_PORTS == PORT_REF_PROG_PORTS, "the bench's ports");
_Static_assert(PLANE_NODE_PORTS == RCNODE_SRV_CH, "a servo node's ports");
_Static_assert(PLANE_ADDR_SIZE == RNODE_ADDR_MAX, "a bound node's address");
_Static_assert(PLANE_NODE_NAME_SIZE == RNODE_NAME_MAX, "a bound node's name");
_Static_assert(RCNODE_AXIS_X == 0u && RCNODE_AXIS_Y == 1u, "learned.axis");

/* --- helpers -------------------------------------------------------------- */

typedef void (*visit_fn)(const plane_t *p, void *ctx);

/* Every combination of the counts from @p ask on. */
static void combine(plane_t *p, unsigned ask, visit_fn fn, void *ctx)
{
    plane_range_t r;

    if (ask == PLANE_ASK_COUNT) {
        fn(p, ctx);
        return;
    }
    if (!plane_ask((plane_type_t)p->type, (plane_ask_t)ask, &r)) {
        combine(p, ask + 1u, fn, ctx);
        return;
    }
    for (unsigned v = r.min; v <= r.max; ++v) {
        CHECK_EQ(plane_set_count(p, (plane_ask_t)ask, v), PLANE_OK);
        combine(p, ask + 1u, fn, ctx);
    }
}

static void every_plane(visit_fn fn, void *ctx)
{
    for (unsigned t = 0u; t < PLANE_TYPE_COUNT; ++t) {
        plane_t p;
        CHECK_EQ(plane_init(&p, (plane_type_t)t), PLANE_OK);
        combine(&p, 0u, fn, ctx);
    }
}

/* How many positions the counts ask for, by the plan's table. */
static unsigned wanted(const plane_t *p)
{
    const uint8_t *c = p->count;
    const bool v = c[PLANE_ASK_TAIL] == PLANE_TAIL_V;
    unsigned n = 2u * c[PLANE_ASK_AILERONS] + 2u * c[PLANE_ASK_FLAPS]
                 + 2u * c[PLANE_ASK_AIRBRAKES] + 2u * c[PLANE_ASK_ELEVONS]
                 + c[PLANE_ASK_SWASH] + c[PLANE_ASK_TAIL_ROTOR]
                 + c[PLANE_ASK_SERVOS] + c[PLANE_ASK_OTHERS];
    n += v ? 2u : (unsigned)c[PLANE_ASK_ELEVATORS] + c[PLANE_ASK_RUDDERS];
    return n;
}

/* --- types and positions --------------------------------------------------- */

typedef struct {
    unsigned planes;
    unsigned most[PLANE_TYPE_COUNT];
    bool     name[PLANE_NAME_COUNT];
    bool     key[PLANE_KEYS];
} tally_t;

static void check_positions(const plane_t *p, void *ctx)
{
    tally_t *t = ctx;
    plane_key_t keys[PLANE_SHOWN_MAX];
    bool named[PLANE_NAME_COUNT] = { false };
    bool listed[PLANE_KEYS] = { false };
    bool vertical = false;
    const size_t n = plane_list(p, keys);

    CHECK_EQ(n, wanted(p));
    CHECK_EQ(plane_list(p, NULL), n);
    CHECK(n >= 1u && n <= PLANE_SHOWN_MAX);
    ++t->planes;
    if (n > t->most[p->type]) {
        t->most[p->type] = (unsigned)n;
    }
    for (size_t i = 0u; i < n; ++i) {
        plane_pos_info_t a;
        plane_pos_info_t b;

        CHECK(i == 0u || keys[i] > keys[i - 1u]);
        CHECK(plane_pos_info(p, keys[i], &a));
        CHECK(plane_pos(p, keys[i]) == &p->pos[keys[i]]);
        listed[keys[i]] = true;
        t->key[keys[i]] = true;
        CHECK((unsigned)a.name < PLANE_NAME_COUNT);
        CHECK(!named[a.name]);
        named[a.name] = true;
        t->name[a.name] = true;
        /* The positions on a vertical hinge are the last ones. */
        CHECK(a.vertical || !vertical);
        vertical = a.vertical;
        CHECK_EQ(a.vertical, a.kind == PLANE_KIND_RUDDER);
        CHECK(a.hinge || !a.vertical);
        CHECK_EQ(a.hinge, a.kind != PLANE_KIND_SWASH
                               && a.kind != PLANE_KIND_TAIL_ROTOR
                               && a.kind != PLANE_KIND_OTHER);
        CHECK_EQ(a.group, plane_group(keys[i]));
        CHECK_EQ(a.group != PLANE_G_NONE, a.hinge);
        CHECK_EQ(a.side == PLANE_SIDE_NONE, a.partner == PLANE_K_NONE);
        if (a.partner != PLANE_K_NONE) {
            CHECK(plane_pos_info(p, a.partner, &b));
            CHECK_EQ(b.partner, keys[i]);
            CHECK_EQ(b.kind, a.kind);
            CHECK_EQ(b.group, a.group);
            CHECK(b.side != a.side && b.side != PLANE_SIDE_NONE);
        }
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        CHECK_EQ(plane_pos(p, (plane_key_t)k) != NULL, listed[k]);
        CHECK_EQ(plane_pos_info(p, (plane_key_t)k, NULL), listed[k]);
    }
}

TEST_CASE(every_type_with_every_count_has_its_positions)
{
    static const unsigned most[PLANE_TYPE_COUNT] = {
        [PLANE_GLIDER] = 16u, [PLANE_AEROBATICS] = 12u, [PLANE_MOTOR] = 15u,
        [PLANE_DELTA] = 10u, [PLANE_HELICOPTER] = 9u, [PLANE_SERVOS] = 4u,
    };
    tally_t t;

    memset(&t, 0, sizeof(t));
    every_plane(check_positions, &t);
    /* glider 2x3x2x3x5, aerobatics 2x2x2x5, motor 2x3x3x2x5, delta 2x3x5,
     * helicopter 2x5, servos 4 */
    CHECK_EQ(t.planes, 180u + 40u + 180u + 30u + 10u + 4u);
    for (unsigned i = 0u; i < PLANE_TYPE_COUNT; ++i) {
        CHECK_EQ(t.most[i], most[i]);
    }
    for (unsigned i = 0u; i < PLANE_KEYS; ++i) {
        CHECK(t.key[i]);
    }
    for (unsigned i = 0u; i < PLANE_NAME_COUNT; ++i) {
        CHECK(t.name[i]);
    }
}

static void expect_list(const plane_t *p, const plane_key_t *want, size_t n)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    CHECK_EQ(plane_list(p, keys), n);
    CHECK(memcmp(keys, want, n * sizeof(*want)) == 0);
}

TEST_CASE(the_default_planes_are_the_plans)
{
    static const plane_key_t glider[] = {
        PLANE_K_AILERON_L1, PLANE_K_FLAP_L1, PLANE_K_FLAP_R1,
        PLANE_K_AILERON_R1, PLANE_K_ELEVATOR_1, PLANE_K_RUDDER_1,
    };
    static const plane_key_t aero[] = {
        PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_ELEVATOR_1,
        PLANE_K_ELEVATOR_2, PLANE_K_RUDDER_1,
    };
    static const plane_key_t delta[] = {
        PLANE_K_ELEVON_L1, PLANE_K_ELEVON_R1,
    };
    static const plane_key_t heli[] = {
        PLANE_K_SWASH_1, PLANE_K_SWASH_2, PLANE_K_SWASH_3,
        PLANE_K_TAIL_ROTOR,
    };
    static const plane_key_t servos[] = { PLANE_K_SERVO_1 };
    plane_t p = fresh(PLANE_GLIDER);

    expect_list(&p, glider, 6u);
    p = fresh(PLANE_MOTOR);
    expect_list(&p, glider, 6u);
    p = fresh(PLANE_AEROBATICS);
    expect_list(&p, aero, 5u);
    p = fresh(PLANE_DELTA);
    expect_list(&p, delta, 2u);
    p = fresh(PLANE_HELICOPTER);
    expect_list(&p, heli, 4u);
    p = fresh(PLANE_SERVOS);
    expect_list(&p, servos, 1u);
}

TEST_CASE(a_name_and_a_side_follow_the_count)
{
    plane_t p = fresh(PLANE_AEROBATICS);
    plane_pos_info_t i;

    CHECK(plane_pos_info(&p, PLANE_K_AILERON_L1, &i));
    CHECK_EQ(i.name, PLANE_NAME_AILERON_L);
    CHECK_EQ(i.side, PLANE_SIDE_LEFT);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_AILERONS, 2u), PLANE_OK);
    CHECK(plane_pos_info(&p, PLANE_K_AILERON_L1, &i));
    CHECK_EQ(i.name, PLANE_NAME_AILERON_OUTER_L);
    CHECK(plane_pos_info(&p, PLANE_K_AILERON_R2, &i));
    CHECK_EQ(i.name, PLANE_NAME_AILERON_INNER_R);
    CHECK_EQ(i.side, PLANE_SIDE_RIGHT);
    CHECK_EQ(i.partner, PLANE_K_AILERON_L2);

    CHECK(plane_pos_info(&p, PLANE_K_ELEVATOR_1, &i));
    CHECK_EQ(i.name, PLANE_NAME_ELEVATOR_L);
    CHECK_EQ(i.side, PLANE_SIDE_LEFT);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_ELEVATORS, 1u), PLANE_OK);
    CHECK(plane_pos_info(&p, PLANE_K_ELEVATOR_1, &i));
    CHECK_EQ(i.name, PLANE_NAME_ELEVATOR);
    CHECK_EQ(i.side, PLANE_SIDE_NONE);
    CHECK_EQ(i.partner, PLANE_K_NONE);
}

TEST_CASE(a_v_tail_takes_the_place_of_elevator_and_rudder)
{
    plane_t p = fresh(PLANE_MOTOR);

    CHECK(plane_asks(&p, PLANE_ASK_ELEVATORS));
    CHECK(!plane_asks(&p, PLANE_ASK_RUDDERS));   /* one value alone */
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_V), PLANE_OK);
    CHECK(!plane_asks(&p, PLANE_ASK_ELEVATORS));
    CHECK(plane_asks(&p, PLANE_ASK_FLAPS));
    CHECK(plane_pos(&p, PLANE_K_VTAIL_L) != NULL);
    CHECK(plane_pos(&p, PLANE_K_ELEVATOR_1) == NULL);
    CHECK(plane_pos(&p, PLANE_K_RUDDER_1) == NULL);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_T), PLANE_OK);
    CHECK(plane_pos(&p, PLANE_K_VTAIL_L) == NULL);
    CHECK(plane_pos(&p, PLANE_K_RUDDER_1) != NULL);
}

TEST_CASE(a_count_outside_its_range_changes_nothing)
{
    plane_range_t r = { 7u, 7u, 7u };
    for (unsigned t = 0u; t < PLANE_TYPE_COUNT; ++t) {
        plane_t p = fresh((plane_type_t)t);
        const plane_t was = p;
        for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
            const plane_ask_t ask = (plane_ask_t)a;
            if (!plane_ask((plane_type_t)t, ask, &r)) {
                CHECK_EQ(plane_set_count(&p, ask, 1u), PLANE_ERR_ASK);
                CHECK(!plane_asks(&p, ask));
                continue;
            }
            CHECK(r.min <= r.def && r.def <= r.max);
            CHECK_EQ(p.count[a], r.def);
            CHECK_EQ(plane_set_count(&p, ask, r.max + 1u), PLANE_ERR_COUNT);
            CHECK_EQ(plane_set_count(&p, ask, r.def + 256u),
                      PLANE_ERR_COUNT);
            if (r.min > 0u) {
                CHECK_EQ(plane_set_count(&p, ask, r.min - 1u),
                          PLANE_ERR_COUNT);
            }
        }
        CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    }
}

TEST_CASE(null_and_values_out_of_range_are_refused)
{
    plane_t p = fresh(PLANE_GLIDER);
    const plane_t was = p;
    plane_key_t who = PLANE_K_FLAP_L1;

    CHECK_EQ(plane_init(NULL, PLANE_GLIDER), PLANE_ERR_ARG);
    CHECK_EQ(plane_init(&p, PLANE_TYPE_COUNT), PLANE_ERR_ARG);
    CHECK(!plane_ask(PLANE_TYPE_COUNT, PLANE_ASK_FLAPS, NULL));
    CHECK(!plane_ask(PLANE_GLIDER, PLANE_ASK_COUNT, NULL));
    CHECK(!plane_asks(NULL, PLANE_ASK_FLAPS));
    CHECK_EQ(plane_set_count(NULL, PLANE_ASK_FLAPS, 1u), PLANE_ERR_ARG);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_COUNT, 1u), PLANE_ERR_ARG);
    CHECK_EQ(plane_list(NULL, NULL), 0u);
    CHECK(!plane_pos_info(NULL, PLANE_K_FLAP_L1, NULL));
    CHECK(plane_pos(&p, PLANE_K_NONE) == NULL);
    CHECK_EQ(plane_set_bench(NULL), PLANE_ERR_ARG);
    CHECK_EQ(plane_set_node(NULL, ADDR, ""), PLANE_ERR_ARG);
    CHECK_EQ(plane_set_node(&p, NULL, ""), PLANE_ERR_ARG);
    CHECK_EQ(plane_set_node(&p, ADDR, NULL), PLANE_ERR_ARG);
    CHECK_EQ(plane_ports(NULL), 0u);
    CHECK_EQ(plane_port_owner(NULL, 1u), PLANE_K_NONE);
    CHECK_EQ(plane_set_servo(NULL, PLANE_K_FLAP_L1, "", &who),
              PLANE_ERR_ARG);
    CHECK_EQ(who, PLANE_K_NONE);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_L1, NULL, NULL),
              PLANE_ERR_ARG);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_L2, id_of(1u), NULL),
              PLANE_ERR_POSITION);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L2, 1u, NULL),
              PLANE_ERR_POSITION);
    CHECK_EQ(plane_set_goals(NULL, PLANE_G_FLAPS, &k_goals), PLANE_ERR_ARG);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_NONE, &k_goals), PLANE_ERR_GROUP);
    CHECK_EQ(plane_groups(NULL, NULL), 0u);
    /* A helicopter has positions of no group: still no group. */
    plane_t heli = fresh(PLANE_HELICOPTER);
    CHECK_EQ(plane_set_goals(&heli, PLANE_G_NONE, &k_goals), PLANE_ERR_GROUP);
    CHECK(!plane_goals(&heli, PLANE_G_NONE, NULL));
    CHECK_EQ(plane_set_learned(&p, PLANE_K_FLAP_L2, NULL),
              PLANE_ERR_POSITION);
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_L2, PLANE_OPEN, NULL),
              PLANE_ERR_POSITION);
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_L1, PLANE_STATE_COUNT, NULL),
              PLANE_ERR_ARG);
    CHECK_EQ(plane_goals_check(NULL), PLANE_ERR_ARG);
    CHECK(!plane_goals(&p, PLANE_G_NONE, NULL));
    CHECK(!plane_goals(NULL, PLANE_G_FLAPS, NULL));
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
}

TEST_CASE(every_key_has_a_text_of_its_own)
{
    for (unsigned a = 0u; a < PLANE_KEYS; ++a) {
        const char *t = plane_key_text((plane_key_t)a);
        CHECK(t[0] != '\0');
        CHECK(strspn(t, "abcdefghijklmnopqrstuvwxyz_1234") == strlen(t));
        for (unsigned b = 0u; b < a; ++b) {
            CHECK(strcmp(t, plane_key_text((plane_key_t)b)) != 0);
        }
    }
    CHECK_STR_EQ(plane_key_text(PLANE_K_AILERON_L1), "aileron_l1");
    CHECK_STR_EQ(plane_key_text(PLANE_K_RUDDER_2), "rudder_2");
    CHECK_STR_EQ(plane_key_text(PLANE_K_NONE), "");
}

/* --- servos and ports -------------------------------------------------------- */

/* Goals for every group, and a servo, a port as far as they go and a result
 * at every position. */
static void fill(plane_t *p)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);

    CHECK_EQ(plane_set_node(p, ADDR, "rcbench-srv-3A10"), PLANE_OK);
    CHECK_EQ(plane_start_batch(p, PLANE_RUN_RUDDER_AUTO, 3u), PLANE_OK);
    plane_group_t groups[PLANE_GROUPS_MAX];
    const size_t g = plane_groups(p, groups);
    for (size_t i = 0u; i < g; ++i) {
        CHECK_EQ(plane_set_goals(p, groups[i], &k_goals), PLANE_OK);
    }
    for (size_t i = 0u; i < n; ++i) {
        CHECK_EQ(plane_set_servo(p, keys[i], id_of((unsigned)i), NULL),
                  PLANE_OK);
        CHECK_EQ(plane_set_port(p, keys[i],
                                 i < PLANE_NODE_PORTS ? (unsigned)i + 1u : 0u,
                                 NULL), PLANE_OK);
        CHECK_EQ(plane_set_result(p, keys[i], PLANE_PASSED,
                                  "rudder auto_001.csv"), PLANE_OK);
    }
}

typedef struct {
    plane_t  full;
    unsigned pairs;
} trip_t;

static void there_and_back(const plane_t *p, void *ctx)
{
    trip_t *t = ctx;
    plane_t q = t->full;

    if (p->type != q.type) {
        return;
    }
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        if (plane_ask((plane_type_t)q.type, (plane_ask_t)a, NULL)) {
            CHECK_EQ(plane_set_count(&q, (plane_ask_t)a, p->count[a]),
                      PLANE_OK);
        }
    }
    CHECK_EQ(plane_list(&q, NULL), wanted(p));
    for (unsigned a = 0u; a < PLANE_ASK_COUNT; ++a) {
        if (plane_ask((plane_type_t)q.type, (plane_ask_t)a, NULL)) {
            CHECK_EQ(plane_set_count(&q, (plane_ask_t)a, t->full.count[a]),
                      PLANE_OK);
        }
    }
    CHECK(memcmp(&q, &t->full, sizeof(q)) == 0);
    ++t->pairs;
}

static void fill_and_walk(const plane_t *p, void *ctx)
{
    trip_t t;
    t.full = *p;
    t.pairs = 0u;
    fill(&t.full);
    /* Every target of the same type, one combination at a time. */
    plane_t q = fresh((plane_type_t)p->type);
    combine(&q, 0u, there_and_back, &t);
    *(unsigned *)ctx += t.pairs;
}

TEST_CASE(a_count_changed_there_and_back_keeps_every_position)
{
    unsigned pairs = 0u;
    every_plane(fill_and_walk, &pairs);
    CHECK_EQ(pairs, 180u * 180u + 40u * 40u + 180u * 180u + 30u * 30u
                         + 10u * 10u + 4u * 4u);
}

TEST_CASE(a_servo_is_in_a_plane_once)
{
    plane_t p = fresh(PLANE_GLIDER);
    plane_key_t who = PLANE_K_NONE;

    CHECK_EQ(plane_set_servo(&p, PLANE_K_AILERON_L1, "kst_x10-0000a", &who),
              PLANE_OK);
    CHECK_STR_EQ(plane_pos(&p, PLANE_K_AILERON_L1)->servo, "KST_X10-0000A");
    const plane_t was = p;
    CHECK_EQ(plane_set_servo(&p, PLANE_K_RUDDER_1, "KST_X10-0000A", &who),
              PLANE_ERR_SERVO_TAKEN);
    CHECK_EQ(who, PLANE_K_AILERON_L1);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_RUDDER_1, "KST_X10-0000A", NULL),
              PLANE_ERR_SERVO_TAKEN);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_RUDDER_1, "KST_X10", &who),
              PLANE_ERR_SERVO);
    CHECK_EQ(who, PLANE_K_NONE);
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    /* Taken off there, it is free. */
    CHECK_EQ(plane_set_servo(&p, PLANE_K_AILERON_L1, "", NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_RUDDER_1, "KST_X10-0000A", &who),
              PLANE_OK);
}

TEST_CASE(a_port_is_in_a_plane_once)
{
    plane_t p = fresh(PLANE_GLIDER);
    plane_key_t who = PLANE_K_NONE;

    CHECK_EQ(plane_ports(&p), 4u);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 4u, NULL), PLANE_OK);
    CHECK_EQ(plane_port_owner(&p, 4u), PLANE_K_FLAP_L1);
    CHECK_EQ(plane_port_owner(&p, PLANE_PORT_NONE), PLANE_K_NONE);
    CHECK_EQ(plane_port_owner(&p, 3u), PLANE_K_NONE);
    const plane_t was = p;
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_R1, 4u, &who),
              PLANE_ERR_PORT_TAKEN);
    CHECK_EQ(who, PLANE_K_FLAP_L1);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_R1, 5u, &who), PLANE_ERR_PORT);
    CHECK_EQ(who, PLANE_K_NONE);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_R1, 257u, NULL),
              PLANE_ERR_PORT);
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 4u, &who), PLANE_OK);
    CHECK_EQ(plane_pos(&p, PLANE_K_FLAP_L1)->port, 4u);
    /* Any number of positions without a port. */
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, PLANE_PORT_NONE, NULL),
              PLANE_OK);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_R1, PLANE_PORT_NONE, NULL),
              PLANE_OK);
    CHECK_EQ(plane_port_owner(&p, 4u), PLANE_K_NONE);
}

TEST_CASE(every_position_is_named_as_the_owner)
{
    plane_t p = fresh(PLANE_AEROBATICS);
    plane_key_t keys[PLANE_SHOWN_MAX];

    CHECK_EQ(plane_set_count(&p, PLANE_ASK_AILERONS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_RUDDERS, 2u), PLANE_OK);
    fill(&p);
    const plane_t was = p;
    const size_t n = plane_list(&p, keys);
    CHECK_EQ(n, 8u);
    for (size_t a = 0u; a < n; ++a) {
        for (size_t b = 0u; b < n; ++b) {
            plane_key_t who = PLANE_K_NONE;
            CHECK_EQ(plane_set_servo(&p, keys[b], id_of((unsigned)a), &who),
                     (a == b) ? PLANE_OK : PLANE_ERR_SERVO_TAKEN);
            CHECK_EQ(who, (a == b) ? PLANE_K_NONE : keys[a]);
            CHECK_EQ(plane_set_port(&p, keys[b], (unsigned)a + 1u, &who),
                     (a == b) ? PLANE_OK : PLANE_ERR_PORT_TAKEN);
            CHECK_EQ(who, (a == b) ? PLANE_K_NONE : keys[a]);
        }
    }
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    CHECK_EQ(plane_set_bench(&p), PLANE_OK);
    for (size_t a = 0u; a < n; ++a) {
        CHECK_EQ(p.pos[keys[a]].port, PLANE_PORT_NONE);
    }
    /* The last position gives them up as well once it is hidden. */
    CHECK_EQ(plane_set_port(&p, PLANE_K_RUDDER_2, 1u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_RUDDERS, 1u), PLANE_OK);
    CHECK_EQ(plane_set_port(&p, PLANE_K_RUDDER_1, 1u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_RUDDER_1, id_of(7u), NULL),
             PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_RUDDERS, 2u), PLANE_OK);
    CHECK_EQ(p.pos[PLANE_K_RUDDER_2].port, PLANE_PORT_NONE);
    CHECK_STR_EQ(p.pos[PLANE_K_RUDDER_2].servo, "");
}

TEST_CASE(a_hidden_position_gives_its_servo_and_port_up)
{
    plane_t p = fresh(PLANE_GLIDER);
    plane_key_t who = PLANE_K_FLAP_L1;

    CHECK_EQ(plane_set_servo(&p, PLANE_K_FLAP_L1, id_of(1u), NULL),
              PLANE_OK);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 2u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k_goals), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, PLANE_K_FLAP_L1, 74u), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_LIMIT_RUN, 0u), PLANE_OK);
    CHECK_EQ(plane_set_result(&p, PLANE_K_FLAP_L1, PLANE_FAILED,
                              "limit run_004.csv"), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    CHECK_EQ(plane_port_owner(&p, 2u), PLANE_K_NONE);
    CHECK_EQ(plane_set_servo(&p, PLANE_K_AILERON_L1, id_of(1u), &who),
              PLANE_OK);
    CHECK_EQ(who, PLANE_K_NONE);
    CHECK_EQ(plane_set_port(&p, PLANE_K_AILERON_R1, 2u, &who), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 1u), PLANE_OK);
    const plane_pos_t *f = plane_pos(&p, PLANE_K_FLAP_L1);
    CHECK_STR_EQ(f->servo, "");
    CHECK_STR_EQ(f->run, "");
    CHECK_EQ(f->state, PLANE_OPEN);
    CHECK_EQ(f->port, PLANE_PORT_NONE);
    CHECK_EQ(f->supply_dv, 0u);
    CHECK(plane_goals(&p, PLANE_G_FLAPS, NULL));
}

TEST_CASE(another_servo_starts_open)
{
    static const plane_learned_t l = { true, 1u, true, PLANE_THROW_DOWN };
    plane_t p = fresh(PLANE_GLIDER);
    const plane_key_t k = PLANE_K_AILERON_L1;

    CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&p, k, 3u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, k, &l), PLANE_OK);
    CHECK_EQ(plane_set_supply(&p, k, 74u), PLANE_OK);
    CHECK_EQ(plane_set_name(&p, k, "outer"), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_RUDDER_AUTO, 1u), PLANE_OK);
    CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, "Rudder Auto_012.CSV"),
              PLANE_OK);
    /* The same servo again changes nothing. */
    const plane_t was = p;
    CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    CHECK_STR_EQ(plane_pos(&p, k)->run, "rudder auto_012.csv");

    CHECK_EQ(plane_set_servo(&p, k, id_of(2u), NULL), PLANE_OK);
    const plane_pos_t *s = plane_pos(&p, k);
    CHECK_STR_EQ(s->servo, "KST_X10-00002");
    CHECK_STR_EQ(s->run, "");
    CHECK_EQ(s->state, PLANE_OPEN);
    CHECK(!s->learned.known);
    CHECK_EQ(s->supply_dv, 0u);
    CHECK_STR_EQ(s->name, "outer");
    CHECK_EQ(s->port, 3u);
}

/* --- target ------------------------------------------------------------------ */

TEST_CASE(the_target_decides_the_ports)
{
    plane_t p = fresh(PLANE_GLIDER);

    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 2u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_bench(&p), PLANE_OK);       /* it was the bench */
    CHECK_EQ(plane_pos(&p, PLANE_K_FLAP_L1)->port, 2u);
    CHECK_EQ(plane_set_node(&p, "a0:b1:c2:7f:3a:10 P", "rcbench-srv-3A10"),
              PLANE_OK);
    CHECK_EQ(p.target, PLANE_ON_NODE);
    CHECK_STR_EQ(p.node_addr, ADDR);
    CHECK_STR_EQ(p.node_name, "rcbench-srv-3A10");
    CHECK_EQ(plane_pos(&p, PLANE_K_FLAP_L1)->port, PLANE_PORT_NONE);
    CHECK_EQ(plane_ports(&p), 9u);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 9u, NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_R1, 10u, NULL), PLANE_ERR_PORT);
    /* Another node takes the wiring over. */
    CHECK_EQ(plane_set_node(&p, "A0:B1:C2:7F:3A:11 R", p.node_name),
              PLANE_OK);
    CHECK_STR_EQ(p.node_name, "rcbench-srv-3A10");
    CHECK_EQ(plane_pos(&p, PLANE_K_FLAP_L1)->port, 9u);
    CHECK_EQ(plane_set_bench(&p), PLANE_OK);
    CHECK_EQ(plane_pos(&p, PLANE_K_FLAP_L1)->port, PLANE_PORT_NONE);
    CHECK_EQ(p.target, PLANE_ON_BENCH);
    CHECK_EQ(plane_ports(&p), 4u);
    CHECK_STR_EQ(p.node_addr, "");
    CHECK_STR_EQ(p.node_name, "");
}

TEST_CASE(a_bad_node_changes_nothing)
{
    static const char *const names[] = {
        " A", "A ", " ", "A,B", "A\"B", "A\nB", "R\xC3\x96", "A/B", "A:B",
        "A@B", "A[B", "A`B", "A{B", "123456789012345678901234",
    };
    plane_t p = fresh(PLANE_GLIDER);

    CHECK_EQ(plane_set_port(&p, PLANE_K_FLAP_L1, 2u, NULL), PLANE_OK);
    const plane_t was = p;
    CHECK_EQ(plane_set_node(&p, "A0:B1:C2:7F:3A:10", ""), PLANE_ERR_ADDR);
    CHECK_EQ(plane_set_node(&p, "", ""), PLANE_ERR_ADDR);
    for (size_t i = 0u; i < sizeof(names) / sizeof(names[0]); ++i) {
        CHECK_EQ(plane_set_node(&p, ADDR, names[i]), PLANE_ERR_NODE_NAME);
    }
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    CHECK_EQ(plane_set_node(&p, ADDR, "12345678901234567890123"), PLANE_OK);
    CHECK_EQ(plane_set_node(&p, ADDR, "AZaz09 -_."), PLANE_OK);
}

/* --- goals ------------------------------------------------------------------- */

static void check_groups(const plane_t *p, void *ctx)
{
    plane_group_t list[PLANE_GROUPS_MAX];
    bool listed[PLANE_GROUPS] = { false };
    bool wants[PLANE_GROUPS] = { false };
    unsigned *most = ctx;
    const size_t n = plane_groups(p, list);

    CHECK_EQ(plane_groups(p, NULL), n);
    *most = (n > *most) ? (unsigned)n : *most;
    for (size_t i = 0u; i < n; ++i) {
        CHECK(i == 0u || list[i] > list[i - 1u]);
        listed[list[i]] = true;
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_group_t g = plane_group((plane_key_t)k);
        if (plane_pos(p, (plane_key_t)k) != NULL && g != PLANE_G_NONE) {
            wants[g] = true;
        }
    }
    plane_t q = *p;
    for (unsigned g = 0u; g < PLANE_GROUPS; ++g) {
        CHECK_EQ(listed[g], wants[g]);
        CHECK(!plane_goals(p, (plane_group_t)g, NULL));
        CHECK_EQ(plane_set_goals(&q, (plane_group_t)g, &k_goals),
                 wants[g] ? PLANE_OK : PLANE_ERR_GROUP);
        CHECK_EQ(same_goals(&q, (plane_group_t)g, &k_goals), wants[g]);
    }
}

TEST_CASE(every_plane_has_the_groups_of_its_positions)
{
    unsigned most = 0u;
    every_plane(check_groups, &most);
    CHECK_EQ(most, PLANE_GROUPS_MAX);
}

TEST_CASE(a_group_is_all_surfaces_of_its_kind)
{
    static const struct {
        plane_key_t   key;
        plane_group_t group;
    } k[] = {
        { PLANE_K_AILERON_L1, PLANE_G_AILERONS },
        { PLANE_K_AILERON_L2, PLANE_G_AILERONS },
        { PLANE_K_AILERON_R2, PLANE_G_AILERONS },
        { PLANE_K_AILERON_R1, PLANE_G_AILERONS },
        { PLANE_K_FLAP_L1, PLANE_G_FLAPS },
        { PLANE_K_FLAP_R2, PLANE_G_FLAPS },
        { PLANE_K_AIRBRAKE_L, PLANE_G_AIRBRAKES },
        { PLANE_K_AIRBRAKE_R, PLANE_G_AIRBRAKES },
        { PLANE_K_ELEVON_L1, PLANE_G_ELEVONS },
        { PLANE_K_ELEVON_R2, PLANE_G_ELEVONS },
        { PLANE_K_VTAIL_L, PLANE_G_VTAIL },
        { PLANE_K_VTAIL_R, PLANE_G_VTAIL },
        { PLANE_K_ELEVATOR_1, PLANE_G_ELEVATORS },
        { PLANE_K_ELEVATOR_2, PLANE_G_ELEVATORS },
        { PLANE_K_SERVO_1, PLANE_G_SERVO_1 },
        { PLANE_K_SERVO_2, PLANE_G_SERVO_2 },
        { PLANE_K_SERVO_3, PLANE_G_SERVO_3 },
        { PLANE_K_SERVO_4, PLANE_G_SERVO_4 },
        { PLANE_K_RUDDER_1, PLANE_G_RUDDERS },
        { PLANE_K_RUDDER_2, PLANE_G_RUDDERS },
        { PLANE_K_SWASH_1, PLANE_G_NONE },
        { PLANE_K_TAIL_ROTOR, PLANE_G_NONE },
        { PLANE_K_OTHER_4, PLANE_G_NONE },
        { PLANE_K_NONE, PLANE_G_NONE },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        CHECK_EQ(plane_group(k[i].key), k[i].group);
    }
    for (unsigned a = 0u; a < PLANE_GROUPS; ++a) {
        const char *text = plane_group_text((plane_group_t)a);
        CHECK(text[0] != '\0');
        for (unsigned b = 0u; b < a; ++b) {
            CHECK(strcmp(text, plane_group_text((plane_group_t)b)) != 0);
        }
    }
    CHECK_STR_EQ(plane_group_text(PLANE_G_RUDDERS), "rudders");
    CHECK_STR_EQ(plane_group_text(PLANE_G_NONE), "");
}

TEST_CASE(a_count_does_not_touch_a_groups_goals)
{
    plane_t p = fresh(PLANE_MOTOR);

    CHECK_EQ(plane_set_count(&p, PLANE_ASK_ELEVATORS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_ELEVATORS, &k_goals), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k_other), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_ELEVATORS, 1u), PLANE_OK);
    CHECK(same_goals(&p, PLANE_G_ELEVATORS, &k_goals));
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_V), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    CHECK(!plane_goals(&p, PLANE_G_ELEVATORS, NULL));
    CHECK(!plane_goals(&p, PLANE_G_VTAIL, NULL));
    CHECK(!plane_goals(&p, PLANE_G_FLAPS, NULL));
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_T), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 2u), PLANE_OK);
    CHECK(same_goals(&p, PLANE_G_ELEVATORS, &k_goals));
    CHECK(same_goals(&p, PLANE_G_FLAPS, &k_other));
    CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, NULL), PLANE_OK);
    CHECK(!plane_goals(&p, PLANE_G_FLAPS, NULL));
}

TEST_CASE(goals_are_held_to_rudder_autos_ranges)
{
    static const struct {
        plane_goals_t g;
        plane_err_t   want;
    } k[] = {
        { { { 5u, 5u }, 0u, 1u, 0u },       PLANE_OK },
        { { { 4u, 5u }, 0u, 1u, 0u },       PLANE_ERR_THROW },
        { { { 200u, 200u }, 10u, 5u, 10u }, PLANE_OK },
        { { { 200u, 200u }, 10u, 5u, 9u },  PLANE_ERR_LENGTH },
        { { { 200u, 200u }, 10u, 5u, 1u },  PLANE_ERR_LENGTH },
        { { { 900u, 900u }, 50u, 50u, 0u }, PLANE_OK },
        { { { 200u, 200u }, 10u, 5u, 500u }, PLANE_OK },
        { { { 200u, 200u }, 10u, 5u, 501u }, PLANE_ERR_LENGTH },
        { { { 0u, 200u }, 10u, 5u, 0u },    PLANE_ERR_THROW },
        { { { 200u, 0u }, 10u, 5u, 0u },    PLANE_ERR_THROW },
        { { { 901u, 200u }, 10u, 5u, 0u },  PLANE_ERR_THROW },
        { { { 200u, 901u }, 10u, 5u, 0u },  PLANE_ERR_THROW },
        { { { 200u, 200u }, 51u, 5u, 0u },  PLANE_ERR_RESERVE },
        { { { 200u, 200u }, 10u, 0u, 0u },  PLANE_ERR_TOLERANCE },
        { { { 200u, 200u }, 10u, 51u, 0u }, PLANE_ERR_TOLERANCE },
        { { { 10u, 200u }, 10u, 5u, 0u },   PLANE_ERR_THROW_SMALL },
        { { { 200u, 9u }, 10u, 5u, 0u },    PLANE_ERR_THROW_SMALL },
    };
    plane_t p = fresh(PLANE_GLIDER);
    const plane_t was = p;

    /* The settings a run takes them through have the same ranges. */
    CHECK(settings_lendable(SET_RUDDER_LEN_MM, (float)PLANE_LENGTH_MIN_MM));
    CHECK(settings_lendable(SET_RUDDER_LEN_MM, (float)PLANE_LENGTH_MAX_MM));
    CHECK(!settings_lendable(SET_RUDDER_LEN_MM,
                             (float)PLANE_LENGTH_MAX_MM + 1.0f));
    CHECK(settings_lendable(SET_RUDDER_DEFL_LO,
                            (float)PLANE_THROW_MIN_DDEG / 10.0f));
    CHECK(!settings_lendable(SET_RUDDER_DEFL_HI,
                             (float)(PLANE_THROW_MIN_DDEG - 1u) / 10.0f));
    CHECK(settings_lendable(SET_RUDDER_DEFL_HI,
                            (float)PLANE_THROW_MAX_DDEG / 10.0f));
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        CHECK_EQ(plane_goals_check(&k[i].g), k[i].want);
        if (k[i].want != PLANE_OK) {
            CHECK_EQ(plane_set_goals(&p, PLANE_G_FLAPS, &k[i].g),
                      k[i].want);
        }
    }
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
}

TEST_CASE(goals_the_plane_takes_start_a_rudder_auto)
{
    static servo_rauto_t run;
    static const plane_goals_t k[] = {
        { { 5u, 5u }, 0u, 1u, 0u }, { { 900u, 900u }, 50u, 50u, 0u },
        { { 101u, 101u }, 7u, 50u, 0u }, { { 11u, 11u }, 7u, 5u, 0u },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        servo_rauto_cfg_t c;
        memset(&c, 0, sizeof(c));
        memset(&run, 0, sizeof(run));
        CHECK_EQ(plane_goals_check(&k[i]), PLANE_OK);
        c.target_deg[0] = (float)k[i].throw_ddeg[0] / 10.0f;
        c.target_deg[1] = (float)k[i].throw_ddeg[1] / 10.0f;
        c.margin_pct = k[i].reserve_pct;
        c.tol_ddeg = k[i].tol_ddeg;
        c.family = SERVO_RAUTO_FAM_KST;
        c.center_us = 1500u;
        c.min_us = 1000u;
        c.max_us = 2000u;
        c.bench_ms = 1000u;
        c.win_stale_ms = 1000u;
        CHECK(servo_rauto_start(&run, &c, 0u));
    }
}

/* --- learned and results ----------------------------------------------------- */

TEST_CASE(what_a_run_showed_needs_a_servo_and_a_hinge)
{
    static const plane_learned_t good = { true, 1u, true, PLANE_THROW_DOWN };
    static const plane_learned_t axis = { true, 2u, false, 0u };
    static const plane_learned_t at = { true, 0u, false, 2u };
    plane_learned_t none = good;
    plane_t p = fresh(PLANE_GLIDER);
    const plane_key_t k = PLANE_K_RUDDER_1;

    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 1u), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, k, &good), PLANE_ERR_NO_SERVO);
    CHECK_EQ(plane_set_learned(&p, PLANE_K_OTHER_1, &good),
              PLANE_ERR_NO_HINGE);
    CHECK_EQ(plane_set_learned(&p, k, &axis), PLANE_ERR_ARG);
    CHECK_EQ(plane_set_learned(&p, k, &at), PLANE_ERR_ARG);
    CHECK(!plane_pos(&p, k)->learned.known);
    CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, k, &good), PLANE_OK);
    CHECK(plane_pos(&p, k)->learned.known);
    CHECK_EQ(plane_pos(&p, k)->learned.axis, 1u);
    CHECK(plane_pos(&p, k)->learned.neg);
    CHECK_EQ(plane_pos(&p, k)->learned.at_1000us, PLANE_THROW_DOWN);
    none.known = false;
    CHECK_EQ(plane_set_learned(&p, k, &none), PLANE_OK);
    CHECK_EQ(plane_pos(&p, k)->learned.axis, 0u);
    CHECK_EQ(plane_set_learned(&p, k, &good), PLANE_OK);
    CHECK_EQ(plane_set_learned(&p, k, NULL), PLANE_OK);
    CHECK(!plane_pos(&p, k)->learned.known);
}

TEST_CASE(a_result_names_a_run_of_the_batch)
{
    static const char *const bad[] = {
        "servo run_001.csv", "load run_001.csv", "limit run_001.txt",
        "limit run_1.csv",
        "notes.csv", "../limit run_001.csv",
    };
    plane_t p = fresh(PLANE_GLIDER);
    const plane_key_t k = PLANE_K_FLAP_R1;

    CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, NULL),
              PLANE_ERR_NO_SERVO);
    CHECK_EQ(plane_set_result(&p, k, PLANE_FAILED, ""), PLANE_ERR_NO_SERVO);
    CHECK_EQ(plane_set_result(&p, k, PLANE_SKIPPED, "limit run_001.csv"),
              PLANE_ERR_NO_SERVO);
    CHECK_EQ(plane_set_result(&p, k, PLANE_SKIPPED, NULL), PLANE_OK);
    CHECK_EQ(plane_pos(&p, k)->state, PLANE_SKIPPED);
    CHECK_EQ(plane_set_result(&p, k, PLANE_OPEN, ""), PLANE_OK);
    CHECK_EQ(plane_set_servo(&p, k, id_of(1u), NULL), PLANE_OK);
    CHECK_EQ(plane_start_batch(&p, PLANE_RUN_TEST, 1u), PLANE_OK);
    CHECK_EQ(plane_set_result(&p, k, PLANE_FAILED, "automatic test_999.csv"),
              PLANE_OK);
    const plane_t was = p;
    for (size_t i = 0u; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, bad[i]),
                 PLANE_ERR_RUN);
        CHECK_EQ(plane_set_result(&p, k, PLANE_SKIPPED, bad[i]),
                 PLANE_ERR_RUN);
    }
    CHECK(memcmp(&p, &was, sizeof(p)) == 0);
    /* NULL keeps the last run, "" takes it off. */
    CHECK_EQ(plane_set_result(&p, k, PLANE_SKIPPED, NULL), PLANE_OK);
    CHECK_STR_EQ(plane_pos(&p, k)->run, "automatic test_999.csv");
    CHECK_EQ(plane_set_result(&p, k, PLANE_PASSED, ""), PLANE_OK);
    CHECK_STR_EQ(plane_pos(&p, k)->run, "");
}

/* The first move of a surface as the driver hands it on, for throws of 20°
 * and a reach of 25°; rms is a reading's noise, g, n the readings of a mean. */
static plane_turn_t turned(float up, float chord, float node, float move,
                           float rms, unsigned n)
{
    float g[2][3], sum[2][3] = { { 0.0f } };
    plane_turn_t t = { .reach_deg = 25.0f };
    for (int i = 0; i < 2; ++i) {
        hinge_sim_g(up, chord + (float)i * move, node, g[i]);
        for (unsigned k = 0u; k < n; ++k) {
            float a[2], m[3];
            (void)hinge_sim_read(g[i], rms, a);
            if (!hinge_gravity(a[0], a[1], m)) {
                t.tilt_deg = 90.0f;
                return t;
            }
            for (int j = 0; j < 3; ++j) {
                sum[i][j] += m[j] / (float)n;
            }
        }
        const float tilt = acosf(fabsf(g[i][2])) * 57.29578f;
        t.tilt_deg = tilt > t.tilt_deg ? tilt : t.tilt_deg;
    }
    hinge_line_t h;
    hinge_line(sum[0], n, sum[1], n, &h);
    t.line = h.known;
    t.off_deg = h.off_deg;
    t.up_deg = h.up_deg;
    t.turn_deg = h.turn_deg;
    t.chord_deg = h.chord_deg;
    t.miss_pct = 5.0f * hinge_line_miss(&h, 20.0f);
    return t;
}

/* Every hinge, chord and way round the node can stand in, on a first move of
 * 2° to 12°: a move that is taken is about the axis next to the hinge line and
 * less than 28° off it, with the hinge under 61° and the whole way under 87°.
 * A node along the hinge of a wing or a V tail is taken. */
TEST_CASE(the_axis_of_a_first_move_is_the_hinges)
{
    unsigned taken = 0u;
    for (int up = 0; up <= 88; up += 2) {
        for (int chord = -85; chord <= 85; chord += 5) {
            for (int node = 0; node <= 90; node += 3) {
                for (int move = 2; move <= 12; move += 5) {
                    const plane_turn_t t = turned((float)up, (float)chord,
                                                  (float)node, (float)move,
                                                  0.0f, 9u);
                    uint8_t axis = 9u;
                    const plane_move_t m = plane_move_axis(&t, &axis);
                    const int off = node > 45 ? 90 - node : node;
                    const bool ok = m == PLANE_MOVE_OK;
                    if (ok && (axis != (node > 45 ? 1u : 0u) || off > 27
                               || up > 60 || abs(chord) > 62)) {
                        T_FAIL("hinge %d, chord %d, node %d, move %d: axis %u",
                               up, chord, node, move, axis);
                    }
                    taken += ok ? 1u : 0u;
                    if (off <= 24 && up <= 58 && abs(chord) <= 15 && move > 2
                        && !ok) {
                        T_FAIL("hinge %d, chord %d, node %d: %d", up, chord,
                               node, (int)m);
                    }
                    if (off >= 30 && up <= 58 && abs(chord) <= 30) {
                        CHECK_EQ(m, PLANE_MOVE_ASKEW_NODE);
                    }
                    if (up >= 62 && m != PLANE_MOVE_STEEP) {
                        T_FAIL("hinge %d, chord %d, node %d: %d", up, chord,
                               node, (int)m);
                    }
                    /* A level hinge with the surface near upright: not "too
                     * little movement". */
                    if (abs(chord) >= 70 && m != PLANE_MOVE_STEEP) {
                        T_FAIL("hinge %d, chord %d, node %d: %d", up, chord,
                               node, (int)m);
                    }
                }
            }
        }
    }
    CHECK(taken > 10000u);
}

/* The smallest move that counts, a surface of little throw: a straight node
 * with a reading's noise, 0.034° rms at 1g, and its 0.01° steps is never taken
 * for an askew one, nor for one on the other axis, up to the steepest hinge.
 * One at 45° is never taken for a straight one. */
TEST_CASE(noise_makes_no_askew_node)
{
    hinge_noise_seed(7u);
    unsigned taken = 0u, small = 0u;
    for (int n = 0; n < 60000; ++n) {
        const float up = (float)(n % 6) * 11.6f;
        const float chord = (float)(n % 7) * 5.0f - 15.0f;
        const float move = 0.8f + (float)(n % 13) * 0.1f;
        plane_turn_t t = turned(up, chord, 0.0f, move, HINGE_NOISE_G, 1u);
        uint8_t axis = 9u;
        plane_move_t m = plane_move_axis(&t, &axis);
        if (m != PLANE_MOVE_SMALL && !(m == PLANE_MOVE_OK && axis == 0u)) {
            T_FAIL("%d: hinge %.0f, chord %.0f, move %.1f: %d, line %.1f", n,
                   (double)up, (double)chord, (double)move, (int)m,
                   (double)t.off_deg);
        }
        taken += m == PLANE_MOVE_OK ? 1u : 0u;
        small += m == PLANE_MOVE_SMALL ? 1u : 0u;
        t = turned(up, chord, 45.0f, move, HINGE_NOISE_G, 1u);
        m = plane_move_axis(&t, &axis);
        if (m == PLANE_MOVE_OK && move > 1.5f) {
            T_FAIL("%d: askew, move %.1f taken, line %.1f", n, (double)move,
                   (double)t.off_deg);
        }
    }
    CHECK(taken > 15000u && small > 3000u);
}

/* A move that is taken reads a throw of 20° within 2% of the surface's own,
 * whatever the node's way round, its noise and its 0.01° steps say. */
TEST_CASE(a_throw_about_the_line_is_the_surfaces)
{
    hinge_noise_seed(3u);
    unsigned taken = 0u, off2 = 0u;
    float worst = 0.0f;
    for (int n = 0; n < 40000; ++n) {
        const float up = (float)(n % 5) * 14.0f;
        const float chord = (float)(n % 9) * 5.0f - 20.0f;
        const float node = (float)(n % 27) * (n % 2 == 0 ? 1.0f : -1.0f);
        const float move = 1.0f + (float)(n % 8);
        const plane_turn_t t = turned(up, chord, node, move, HINGE_NOISE_G,
                                      9u);
        uint8_t axis = 9u;
        if (plane_move_axis(&t, &axis) != PLANE_MOVE_OK) {
            continue;
        }
        ++taken;
        for (int way = -1; way <= 1; way += 2) {
            float g[2][3], a[2], at[2];
            hinge_sim_g(up, chord, node, g[0]);
            hinge_sim_g(up, chord + 20.0f * (float)way, node, g[1]);
            for (int i = 0; i < 2; ++i) {
                float m[3];
                (void)hinge_sim_read(g[i], 0.0f, a);
                CHECK(hinge_gravity(a[0], a[1], m));
                CHECK(hinge_about(m, t.off_deg, &at[i]));
            }
            const float miss = fabsf(fabsf(at[1] - at[0]) - 20.0f) * 5.0f;
            worst = miss > worst ? miss : worst;
            off2 += miss > 1.0f ? 1u : 0u;
        }
    }
    printf("throws: %u taken, worst %.2f%%, %u over 1%%\n", taken,
           (double)worst, off2);
    CHECK(taken > 25000u);
    CHECK(worst <= 2.0f);
    CHECK(off2 * 20u < taken * 2u);     /* 1% at 95% */
}

TEST_CASE(what_ends_a_first_move_in_its_order)
{
    uint8_t axis = 9u;
    const plane_turn_t ok = { .tilt_deg = 10.0f, .line = true,
                              .off_deg = 85.0f, .up_deg = 10.0f,
                              .turn_deg = -5.0f, .chord_deg = 3.0f,
                              .reach_deg = 50.0f, .miss_pct = 0.9f };
    plane_turn_t t = ok;
    t.up_deg = 60.5f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_STEEP);
    t = ok;
    t.off_deg = 62.9f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_ASKEW_NODE);
    t.off_deg = -27.1f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_ASKEW_NODE);
    t = ok;
    t.line = false;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_SMALL);
    t.tilt_deg = 60.5f;                 /* near upright no turn shows it */
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_STEEP);
    t = ok;
    t.turn_deg = -0.9f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_SMALL);
    t.turn_deg = NAN;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_SMALL);
    t = ok;
    t.miss_pct = 1.1f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_SMALL);
    t.miss_pct = NAN;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_SMALL);
    /* Too near to upright somewhere on the run's way, on either side. */
    t = ok;
    t.up_deg = 0.0f;
    for (int k = 0; k < 2; ++k) {
        float room[2];
        t.chord_deg = k == 0 ? 50.0f : -50.0f;
        t.reach_deg = 35.9f;
        CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_OK);
        axis = 9u;
        t.reach_deg = 36.1f;
        CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_STEEP);
        plane_turn_room(&t, room);
        CHECK_NEAR(room[k == 0 ? 1 : 0], k == 0 ? 36.56f : -36.56f, 0.01f);
        CHECK_NEAR(room[k == 0 ? 0 : 1], k == 0 ? -136.56f : 136.56f, 0.01f);
    }
    t = ok;
    t.reach_deg = 88.0f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_STEEP);
    t.up_deg = 59.0f;
    t.reach_deg = 80.0f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_STEEP);
    CHECK_EQ(axis, 9u);
    CHECK_EQ(plane_move_axis(&ok, &axis), PLANE_MOVE_OK);
    CHECK_EQ(axis, 1u);
    t = ok;
    t.off_deg = -20.0f;
    CHECK_EQ(plane_move_axis(&t, &axis), PLANE_MOVE_OK);
    CHECK_EQ(axis, 0u);
}

int main(void)
{
    RUN(every_type_with_every_count_has_its_positions);
    RUN(the_default_planes_are_the_plans);
    RUN(a_name_and_a_side_follow_the_count);
    RUN(a_v_tail_takes_the_place_of_elevator_and_rudder);
    RUN(a_count_outside_its_range_changes_nothing);
    RUN(null_and_values_out_of_range_are_refused);
    RUN(every_key_has_a_text_of_its_own);
    RUN(a_count_changed_there_and_back_keeps_every_position);
    RUN(a_servo_is_in_a_plane_once);
    RUN(a_port_is_in_a_plane_once);
    RUN(every_position_is_named_as_the_owner);
    RUN(a_hidden_position_gives_its_servo_and_port_up);
    RUN(another_servo_starts_open);
    RUN(the_target_decides_the_ports);
    RUN(a_bad_node_changes_nothing);
    RUN(every_plane_has_the_groups_of_its_positions);
    RUN(a_group_is_all_surfaces_of_its_kind);
    RUN(a_count_does_not_touch_a_groups_goals);
    RUN(goals_are_held_to_rudder_autos_ranges);
    RUN(goals_the_plane_takes_start_a_rudder_auto);
    RUN(what_a_run_showed_needs_a_servo_and_a_hinge);
    RUN(a_result_names_a_run_of_the_batch);
    RUN(the_axis_of_a_first_move_is_the_hinges);
    RUN(noise_makes_no_askew_node);
    RUN(a_throw_about_the_line_is_the_surfaces);
    RUN(what_ends_a_first_move_in_its_order);
    return test_summary("plane");
}
