/**
 * @file
 * @brief A current backwards through the INA228: BENCH's mark of it, and the
 *        hint after 1s (bench_state_current_rev(), bench_rev_step()).
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "bench_rev.h"
#include "bench_state.h"
#include "link_pages_bench.h"

/* From -0.5A on the page marks its 0, and the state then has no current: not
 * a reading, not counted, not a peak. */
TEST_CASE(a_current_backwards_is_no_reading_of_0)
{
    static const struct { float a; bool rev; } k[] = {
        { 3.0f, false }, { 0.0f, false }, { -0.49f, false }, { -0.5f, true },
        { -75.0f, true },
    };
    const uint16_t all = LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                         | LINK_BN_SENSED;
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        bench_state_t in;
        memset(&in, 0, sizeof(in));
        in.voltage = 11.1f;
        in.current = k[i].a;
        in.power   = 11.1f * k[i].a;
        in.flags   = all;
        CHECK_EQ(bench_state_current_rev(&in), k[i].rev);
        uint16_t regs[LINK_BN_COUNT];
        bench_state_to_regs(&in, regs);
        CHECK_EQ(regs[LINK_BN_FLAGS],
                 all | (k[i].rev ? LINK_BN_CURRENT_REV : 0));
        bench_state_t b;
        memset(&b, 0, sizeof(b));
        bench_state_from_regs(&b, regs, 0, LINK_BN_COUNT);
        CHECK_EQ(bench_state_current_rev(&b), k[i].rev);
        CHECK_EQ((b.flags & LINK_BN_CURRENT_OK) != 0u, !k[i].rev);
        CHECK((b.flags & LINK_BN_VOLTAGE_OK) != 0u);
        float ina = 0.0f;
        CHECK_EQ(bench_state_ina_current(&b, &ina), !k[i].rev);
        bench_totals_t t;
        bench_totals_reset(&t);
        bench_totals_count(&t, &b, 1.0f, true);
        CHECK_EQ(t.counted != 0u, !k[i].rev);
    }
    /* Nothing measured the current: nothing flows backwards. */
    bench_state_t none;
    memset(&none, 0, sizeof(none));
    none.current = -5.0f;
    CHECK(!bench_state_current_rev(&none));
    CHECK(!bench_state_current_rev(NULL));
    /* A stale bit in the state does not go out with a good reading. */
    none.current = 5.0f;
    none.flags = LINK_BN_CURRENT_OK;
    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&none, regs);
    CHECK_EQ(regs[LINK_BN_FLAGS], LINK_BN_CURRENT_OK);
}

/* A driven sample: @p thr % and @p a from a part that answers. */
static bench_state_t driven(float thr, float a)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.valid = true;
    b.flags = LINK_BN_CURRENT_OK | LINK_BN_SENSED;
    b.current = a;
    bench_state_set_throttle(&b, thr);
    return b;
}

/* The samples of @p ms at 50ms from @p t0 on, all alike.  Returns how many
 * gave the hint. */
static unsigned rev_run(bench_rev_t *r, const bench_state_t *b, uint32_t t0,
                        uint32_t ms)
{
    unsigned hints = 0u;
    for (uint32_t t = 0u; t <= ms; t += 50u) {
        hints += bench_rev_step(r, b, true, t0 + t) ? 1u : 0u;
    }
    return hints;
}

TEST_CASE(the_hint_comes_once_an_arm_after_1s_backwards)
{
    bench_rev_t r;
    memset(&r, 0, sizeof(r));
    const bench_state_t back = driven(30.0f, -0.5f);
    /* 32-bit ms wrap 300ms into it. */
    const uint32_t t0 = (uint32_t)0u - 300u;
    CHECK_EQ(rev_run(&r, &back, t0, 950u), 0u);
    CHECK(bench_rev_step(&r, &back, true, t0 + 1000u));
    CHECK_EQ(rev_run(&r, &back, t0 + 1050u, 5000u), 0u);
    /* The next ARM says it again. */
    CHECK(!bench_rev_step(&r, &back, false, 9000u));
    CHECK_EQ(rev_run(&r, &back, 10000u, 2000u), 1u);
}

TEST_CASE(braking_and_an_undriven_motor_give_no_hint)
{
    bench_rev_t r;
    /* SAFE, throttle 0, no throttle, current forward, no reading, the
     * panel's model. */
    bench_state_t b = driven(30.0f, -5.0f);
    memset(&r, 0, sizeof(r));
    for (uint32_t t = 0u; t < 3000u; t += 50u) {
        CHECK(!bench_rev_step(&r, &b, false, t));
    }
    b = driven(0.0f, -5.0f);
    CHECK_EQ(rev_run(&r, &b, 0u, 3000u), 0u);
    b.throttle_ok = false;
    b.throttle_pct = 30.0f;
    CHECK_EQ(rev_run(&r, &b, 0u, 3000u), 0u);
    b = driven(30.0f, -0.49f);
    CHECK_EQ(rev_run(&r, &b, 0u, 3000u), 0u);
    b = driven(30.0f, -5.0f);
    b.flags = LINK_BN_SENSED;
    CHECK_EQ(rev_run(&r, &b, 0u, 3000u), 0u);
    b = driven(30.0f, -5.0f);
    b.flags |= LINK_BN_SIMULATED;
    CHECK_EQ(rev_run(&r, &b, 0u, 3000u), 0u);
    b = driven(30.0f, -5.0f);
    b.valid = false;
    CHECK_EQ(rev_run(&r, &b, 0u, 3000u), 0u);
    /* A throttle that falls with every sample: a brake. */
    memset(&r, 0, sizeof(r));
    for (unsigned k = 0u; k < 60u; ++k) {
        b = driven(90.0f - (float)k, -5.0f);
        CHECK(!bench_rev_step(&r, &b, true, k * 50u));
    }
    /* One sample forward starts the second again. */
    memset(&r, 0, sizeof(r));
    b = driven(30.0f, -5.0f);
    CHECK_EQ(rev_run(&r, &b, 0u, 900u), 0u);
    const bench_state_t fwd = driven(30.0f, 1.0f);
    CHECK(!bench_rev_step(&r, &fwd, true, 950u));
    CHECK_EQ(rev_run(&r, &b, 1000u, 950u), 0u);
    CHECK(bench_rev_step(&r, &b, true, 2000u));
}

int main(void)
{
    RUN(a_current_backwards_is_no_reading_of_0);
    RUN(the_hint_comes_once_an_arm_after_1s_backwards);
    RUN(braking_and_an_undriven_motor_give_no_hint);
    return test_summary("bench_rev");
}
