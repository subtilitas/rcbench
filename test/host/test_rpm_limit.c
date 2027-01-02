/**
 * @file
 * @brief The limit while balancing (shared/bench/rpm_limit.c): what is sent
 *        for a throttle asked, before, during and after a BASELINE run.
 *
 * Cases:
 * - without_a_baseline_the_throttle_passes
 * - the_throttle_of_the_baseline_is_the_ceiling
 * - a_cleared_baseline_holds_until_safe
 * - while_armed_the_ceiling_only_falls
 * - the_option_off_sets_none
 * - a_stick_position_takes_the_whole_travel
 * - a_baseline_without_a_throttle_sets_none
 * - the_output_is_never_over_the_throttle_asked
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rpm_limit.h"

/** @brief An ARMED bench with the option ON and no BASELINE run. */
static rpm_limit_in_t armed(uint16_t asked)
{
    return (rpm_limit_in_t){ .on = true, .armed = true, .asked = asked };
}

/** @brief A finished BASELINE run. */
static rpm_limit_ref_t ref(uint32_t seq, uint16_t throttle)
{
    return (rpm_limit_ref_t){ .seq = seq, .throttle = throttle,
                              .rpm = 6380u };
}

/** @brief One pass. */
static rpm_limit_out_t step(rpm_limit_t *l, const rpm_limit_in_t *in)
{
    rpm_limit_out_t o;
    memset(&o, 0xA5, sizeof o);
    rpm_limit_step(l, in, &o);
    return o;
}

TEST_CASE(without_a_baseline_the_throttle_passes)
{
    static const uint16_t k_asked[] = { 0u, 1u, 5200u, 9999u, 10000u };
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_init(NULL);
    for (size_t i = 0; i < sizeof k_asked / sizeof k_asked[0]; ++i) {
        const rpm_limit_in_t in = armed(k_asked[i]);
        const rpm_limit_out_t o = step(&l, &in);
        CHECK_EQ(o.out, k_asked[i]);
        CHECK_EQ(o.ceiling, 0);
        CHECK_EQ(o.rpm, 0);
        CHECK(!o.limited);
    }
}

TEST_CASE(the_throttle_of_the_baseline_is_the_ceiling)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_in_t in = armed(5200u);
    (void)step(&l, &in);
    in.ref = ref(1u, 5200u);
    rpm_limit_out_t o = step(&l, &in);
    CHECK_EQ(o.out, 5200);          /* the motor keeps its throttle */
    CHECK_EQ(o.ceiling, 5200);
    CHECK_EQ(o.rpm, 6380);
    CHECK(!o.limited);
    /* One step under, on and over it, and the end of the travel. */
    in.asked = 5199u;
    o = step(&l, &in);
    CHECK_EQ(o.out, 5199);
    CHECK(!o.limited);
    in.asked = 5201u;
    o = step(&l, &in);
    CHECK_EQ(o.out, 5200);
    CHECK(o.limited);
    in.asked = 10000u;
    CHECK_EQ(step(&l, &in).out, 5200);
    in.asked = 0u;
    CHECK_EQ(step(&l, &in).out, 0);
    /* SAFE and ARMED again: the trial runs under the same ceiling. */
    in.armed = false;
    CHECK_EQ(step(&l, &in).ceiling, 5200);
    in.armed = true;
    in.asked = 6400u;
    CHECK_EQ(step(&l, &in).out, 5200);
}

TEST_CASE(a_cleared_baseline_holds_until_safe)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_in_t in = armed(6400u);
    in.ref = ref(1u, 5200u);
    CHECK_EQ(step(&l, &in).out, 5200);
    /* CLEAR on the running motor: the bar stands at 64%, no jump. */
    in.ref = (rpm_limit_ref_t){ 0 };
    for (int i = 0; i < 1000; ++i) {
        const rpm_limit_out_t o = step(&l, &in);
        CHECK_EQ(o.out, 5200);
        CHECK(o.limited);
    }
    in.armed = false;
    in.asked = 0u;
    rpm_limit_out_t o = step(&l, &in);
    CHECK_EQ(o.ceiling, 0);
    CHECK_EQ(o.out, 0);
    in.armed = true;
    in.asked = 6400u;
    o = step(&l, &in);
    CHECK_EQ(o.out, 6400);
    CHECK_EQ(o.ceiling, 0);
}

TEST_CASE(while_armed_the_ceiling_only_falls)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_in_t in = armed(10000u);
    in.ref = ref(1u, 5200u);
    CHECK_EQ(step(&l, &in).out, 5200);
    in.ref = ref(2u, 4000u);                    /* BASELINE taken again */
    CHECK_EQ(step(&l, &in).out, 4000);
    in.ref = ref(3u, 7000u);
    CHECK_EQ(step(&l, &in).out, 4000);
    in.on = false;                              /* no way up by the option */
    CHECK_EQ(step(&l, &in).out, 4000);
    in.on = true;
    in.armed = false;
    CHECK_EQ(step(&l, &in).ceiling, 7000);      /* SAFE: as it stands */
    in.armed = true;
    CHECK_EQ(step(&l, &in).out, 7000);
}

TEST_CASE(the_option_off_sets_none)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_in_t in = armed(6400u);
    in.on = false;
    in.ref = ref(1u, 5200u);
    CHECK_EQ(step(&l, &in).out, 6400);
    /* A ceiling from before goes on the first SAFE pass. */
    in.on = true;
    CHECK_EQ(step(&l, &in).out, 5200);
    in.on = false;
    in.armed = false;
    CHECK_EQ(step(&l, &in).ceiling, 0);
    in.armed = true;
    CHECK_EQ(step(&l, &in).out, 6400);
}

TEST_CASE(a_stick_position_takes_the_whole_travel)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_in_t in = armed(10000u);
    in.ref = ref(1u, 5200u);
    in.whole = true;
    rpm_limit_out_t o = step(&l, &in);
    CHECK_EQ(o.out, 10000);
    CHECK_EQ(o.ceiling, 0);
    CHECK(!o.limited);
    in.whole = false;
    CHECK_EQ(step(&l, &in).out, 5200);
}

TEST_CASE(a_baseline_without_a_throttle_sets_none)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    rpm_limit_in_t in = armed(6400u);
    in.ref = ref(1u, 0u);
    CHECK_EQ(step(&l, &in).out, 6400);
    in.armed = false;
    CHECK_EQ(step(&l, &in).ceiling, 0);
    /* The smallest throttle there is holds as any other. */
    in.armed = true;
    in.ref = ref(UINT32_MAX, 1u);
    CHECK_EQ(step(&l, &in).out, 1);
}

/* Every order of ARMED, ON, a run that stands and a bar that moves. */
TEST_CASE(the_output_is_never_over_the_throttle_asked)
{
    rpm_limit_t l;
    rpm_limit_init(&l);
    uint32_t x = 2463534242u;
    uint16_t ceiling = 0u;
    for (int i = 0; i < 200000; ++i) {
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        rpm_limit_in_t in = { .on = (x & 7u) != 0u,
                              .armed = (x & 0x1F0u) != 0u,
                              .asked = (uint16_t)((x >> 9) % 10001u) };
        if ((x & 0x600u) != 0u) {
            in.ref = ref(1u + (x >> 20), (uint16_t)((x >> 15) % 10001u));
        }
        const rpm_limit_out_t o = step(&l, &in);
        CHECK(o.out <= in.asked);
        CHECK(o.ceiling == 0u || o.out <= o.ceiling);
        CHECK_EQ(o.limited, o.out < in.asked);
        if (in.armed && ceiling != 0u) {
            CHECK(o.ceiling != 0u && o.ceiling <= ceiling);
        }
        ceiling = o.ceiling;
    }
}

int main(void)
{
    RUN(without_a_baseline_the_throttle_passes);
    RUN(the_throttle_of_the_baseline_is_the_ceiling);
    RUN(a_cleared_baseline_holds_until_safe);
    RUN(while_armed_the_ceiling_only_falls);
    RUN(the_option_off_sets_none);
    RUN(a_stick_position_takes_the_whole_travel);
    RUN(a_baseline_without_a_throttle_sets_none);
    RUN(the_output_is_never_over_the_throttle_asked);
    return test_summary("rpm_limit");
}
