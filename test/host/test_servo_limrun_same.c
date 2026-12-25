/**
 * @file test_servo_limrun_same.c
 * @brief LIMIT RUN without an ask gives the outputs it gave before the
 *        asks existed: over runs with random servos, pulse ranges, stops and
 *        disturbances, every pulse, every switch of the bench and the
 *        supply, every step of the programmer and both files are the ones
 *        whose digests are recorded here.
 *
 * The digests are those of the engine without an ask in it.  A change of
 * the run's own behaviour prints the new ones.  The OFF of a run that ended
 * well is counted apart (offs_then()).
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

#include "run_digest.h"

/** @brief How many runs. */
#define RUNS 48u

/** @brief Each run's digest. */
static const uint32_t k_digest[RUNS] = {
    0x03515F43u, 0x81601F2Bu, 0x85336547u, 0x8E45FAE8u, 0x8EE12C7Bu, 0x79FDC21Du,
    0x01157EF6u, 0x0ED5551Eu, 0x18055627u, 0x94D29B0Au, 0x24EE94FDu, 0x01157EF6u,
    0x03515F43u, 0xF3A5CE89u, 0x30509B44u, 0x8774379Eu, 0x855DE386u, 0x1ED818C8u,
    0xD4F9ECCAu, 0xB57C57D8u, 0x8774379Eu, 0x932D9A4Au, 0x1BB41A98u, 0x2FDFA3BFu,
    0x97819074u, 0xDB00AA52u, 0x81601F2Bu, 0x1ED818C8u, 0xA1B03BEFu, 0x01157EF6u,
    0x8E45FAE8u, 0xA93BE172u, 0x0407CE61u, 0x85336547u, 0x2C8EA768u, 0x64610D93u,
    0xFE73A909u, 0xA1B03BEFu, 0xB28B11A0u, 0x8F2D1CB3u, 0xFC243FB3u, 0xB4654724u,
    0xA1B03BEFu, 0x654C30D5u, 0x86CB2AB6u, 0xDEC35698u, 0x97819074u, 0x03515F43u,
};

/** @brief A random servo, linkage and mode. */
static void random_rig(void)
{
    rig_init(digest_rnd(4u) == 0u ? 0u - 60000u : 1000u,
             digest_rnd(2u) != 0u);
    if (digest_rnd(4u) == 0u) {
        rig_pin();
    } else {
        g.cfg.program = digest_rnd(4u) != 0u;
        g.cfg.set_pulses = digest_rnd(3u) == 0u;
    }
    g.cfg.from_us = digest_rnd(2u) ? CENTER : 0u;
    g.square = digest_rnd(4u) == 0u;
    g.enc = digest_rnd(2u) != 0u;
    if (digest_rnd(3u) == 0u) {
        g.upc = 2.0f;               /* neither stop in reach */
    }
}

/** @brief One disturbance, at a random time of the run.  @param kind it */
static void disturb(uint32_t kind)
{
    switch (kind) {
    case 0: servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now); break;
    case 1: g.extra_ma = 3000; break;
    case 2: g.windows = false; break;
    case 3: g.sup.set_v = 5.5f; break;
    case 4: g.live = false; break;
    case 5: g.rail_mv = 2000u; break;
    case 6: g.leave_fails = true; break;
    case 7: g.clip = 1u; break;
    default: break;                 /* undisturbed */
    }
}

/** @brief The supply's OFFs as the digests have them: from before a run that
 *         ended well asked one at its end.  @return how many */
static unsigned offs_then(void)
{
    const bool well = g.run.state == SERVO_LIMRUN_DONE && !g.run.return_cut
                      && (g.run.verdict == SERVO_LIMRUN_PASS
                          || g.run.verdict == SERVO_LIMRUN_FREE
                          || g.run.verdict == SERVO_LIMRUN_FOUND);
    CHECK(!well || g.offs == 1u);
    return g.offs - (well ? 1u : 0u);
}

/** @brief Run @p i to its end.  @return its digest */
static uint32_t one(uint32_t i)
{
    digest_seed = 7919u * (i + 1u);
    random_rig();
    const uint32_t at = 500u + digest_rnd(90000u);
    const uint32_t kind = digest_rnd(16u);
    uint32_t h = DIGEST_START;
    h = digest_add(h, start() ? 1u : 0u);
    for (uint32_t k = 0; k < RUN_MS && servo_limrun_running(&g.run); ++k) {
        if (k == at) {
            disturb(kind);
        }
        tick();
        h = digest_add(h, g.cmd);
        h = digest_add(h, offs_then() | (g.releases << 8) | (g.disarms << 16)
                              | (g.arms << 24));
        h = digest_add(h, (uint32_t)g.op | ((uint32_t)g.run.phase << 8)
                              | ((uint32_t)g.want[0] << 16));
    }
    for (int k = 0; k < 100; ++k) {
        tick();
        h = digest_add(h, g.cmd | ((uint32_t)g.op << 16));
    }
    h = digest_add(h, (uint32_t)g.run.verdict | ((uint32_t)g.run.why << 8)
                          | ((uint32_t)g.run.test_why << 16));
    h = digest_add(h, (uint32_t)reg_get(KST_F_LEFT_ANGLE)
                          | ((uint32_t)reg_get(KST_F_RIGHT_ANGLE) << 16));
    h = digest_text(h, g.csv);
    return digest_text(h, g.report);
}

TEST_CASE(a_run_that_asks_nothing_gives_the_outputs_it_gave)
{
    unsigned why = 0u, passed = 0u;
    for (uint32_t i = 0; i < RUNS; ++i) {
        const uint32_t h = one(i);
        why |= 1u << g.run.why;
        passed += g.run.verdict == SERVO_LIMRUN_PASS ? 1u : 0u;
        if (h != k_digest[i]) {
            printf("    0x%08Xu,    run %u\n", (unsigned)h, (unsigned)i);
        }
        CHECK_EQ(h, k_digest[i]);
    }
    /* The runs reach what they are for. */
    CHECK(passed >= 5u);
    unsigned kinds = 0u;
    for (unsigned b = why; b != 0u; b &= b - 1u) {
        ++kinds;
    }
    CHECK(kinds >= 6u);
}

int main(void)
{
    RUN(a_run_that_asks_nothing_gives_the_outputs_it_gave);
    return test_summary("servo_limrun_same");
}
