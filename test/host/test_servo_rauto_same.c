/**
 * @file
 * @brief RUDDER AUTO without an ask gives the outputs it gave before the
 *        asks existed: over runs with random servos, linkages, stops and
 *        disturbances, every pulse, every switch of the bench and the
 *        supply, every step of the programmer and both files are the ones
 *        whose digests are recorded here.
 *
 * The digests are those of the engine without an ask in it.  A change of
 * the run's own behaviour prints the new ones.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_rig.h"

#include "run_digest.h"

/** @brief How many runs. */
#define RUNS 48u

/** @brief Each run's digest. */
static const uint32_t k_digest[RUNS] = {
    0x2F200886u, 0xF4981CD1u, 0x49290D27u, 0x22A05E65u, 0x1A13BB5Au, 0x841FE66Au,
    0xBFC9FEF5u, 0xF03F9819u, 0x97E3CA27u, 0x37D58359u, 0xF83C3A39u, 0xDA0DE5F7u,
    0x076C947Bu, 0xB7708EF3u, 0x32EFB2A1u, 0xDC1DADD9u, 0xAA9422B9u, 0x98281963u,
    0x642CE1C3u, 0x75323AEBu, 0xEAF62064u, 0x8AEF308Fu, 0xBCE1D7EEu, 0xE2B30EF1u,
    0x127230DDu, 0x905403D6u, 0x84E7DB5Cu, 0x48F1B6FBu, 0xF6334DC5u, 0x6E2DB366u,
    0x7B1EF5EEu, 0xF06B490Cu, 0x041477CDu, 0x1659F957u, 0xDE056E50u, 0xE2B0B414u,
    0x75FBB396u, 0x3AEA9991u, 0xB66B43E8u, 0x9DCA26CDu, 0xB5A24252u, 0xBC1227CAu,
    0xB2373E3Fu, 0x8CC7586Fu, 0x23D323CFu, 0x559C9228u, 0x8044D2C0u, 0x4626FA74u,
};

/** @brief A random servo, surface and set of goals. */
static void random_rig(void)
{
    rig_init(digest_rnd(4u) == 0u ? 0u - 30000u : 1000u);
    g.cfg.from_us = digest_rnd(2u) ? RCENTER : 0u;
    g.cfg.family = (uint8_t)digest_rnd(3u);
    g.cfg.margin_pct = g.cfg.family == SERVO_RAUTO_FAM_KST
                           ? (uint8_t)(digest_rnd(4u) * 10u) : 0u;
    g.cfg.tol_ddeg = (uint16_t)(3u + digest_rnd(8u));
    g.cfg.target_deg[0] = 20.0f + (float)digest_rnd(12u);
    g.cfg.target_deg[1] = 20.0f + (float)digest_rnd(12u);
    if (digest_rnd(2u)) {
        g.pulses[1] = 10000u;
        g.pulses[2] = 20000u;
    }
    if (digest_rnd(3u) == 0u) {
        g.cfg.settle_win_ms = 1000u;
        g.cfg.settle_band_deg = 0.2f;
    }
    g.reversion = digest_rnd(2u) != 0u;
    if (digest_rnd(2u)) {
        g.map[0] = 1;
        g.map[1] = 0;
    }
    g.resp = 0.8f + (float)digest_rnd(5u) / 10.0f;
    g.back_deg = (float)digest_rnd(4u) / 10.0f;
    if (digest_rnd(4u) == 0u) {
        g.stop_us[digest_rnd(2u)] = (uint16_t)(1100u + digest_rnd(800u));
    }
}

/** @brief One disturbance, at a random time of the run.  @param kind it */
static void disturb(uint32_t kind)
{
    switch (kind) {
    case 0: servo_rauto_abort(&g.run, SERVO_TEST_AB_STOP, g.now); break;
    case 1: g.extra_ma = 3000; break;
    case 2: g.windows = false; break;
    case 3: g.lost_from = g.now; g.lost_to = g.now + 40000u; break;
    case 4: g.live = false; break;
    case 5: servo_rauto_supply_changed(&g.run, g.now); break;
    case 6: g.leave_fails = true; break;
    case 7: g.jitter = true; break;
    default: break;                 /* undisturbed */
    }
}

/** @brief The report without its section LINKAGE, a blank line and the lines
 *         up to the next one: the digests are from before it.
 *  @return the report, cut in place */
static const char *report_then(void)
{
    char *at = strstr(g.report, "\n\nLINKAGE (");
    if (at != NULL) {
        const char *end = strstr(at + 2, "\n\n");
        CHECK(end != NULL);
        memmove(at, end, strlen(end) + 1u);
    }
    return g.report;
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
    for (uint32_t k = 0; k < RAUTO_MS && servo_rauto_running(&g.run); ++k) {
        if (k == at) {
            disturb(kind);
        }
        tick();
        h = digest_add(h, g.cmd);
        h = digest_add(h, g.offs | (g.releases << 8) | (g.disarms << 16)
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
    h = digest_add(h, (uint32_t)g.v[0] | ((uint32_t)g.v[1] << 16));
    h = digest_csv(h, g.csv);
    return digest_text(h, report_then());
}

TEST_CASE(a_run_that_asks_nothing_gives_the_outputs_it_gave)
{
    unsigned why = 0u, passed = 0u;
    for (uint32_t i = 0; i < RUNS; ++i) {
        const uint32_t h = one(i);
        why |= 1u << g.run.why;
        passed += g.run.verdict == SERVO_RAUTO_PASS ? 1u : 0u;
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
    return test_summary("servo_rauto_same");
}
