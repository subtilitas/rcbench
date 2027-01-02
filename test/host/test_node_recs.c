/**
 * @file
 * @brief The records of the node's own settings
 *         (firmware/node/main/common/node_recs.c).
 *
 * The failure this is about: a power node with several INA228 whose fixed
 * address is damaged in NVS reads as never set, searches by itself and
 * measures with another part.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_recs.h"
#include "store_fake.h"

/** @brief nst_io_t's load. @param ctx unused @param k the key @param buf the
 *  value @param n its size @return nrec_load() */
static ncore_read_t load(void *ctx, nst_key_t k, void *buf, size_t n)
{
    (void)ctx;
    return nrec_load(&k_sf, k, buf, n);
}

/** @brief nst_io_t's save. @param ctx unused @param k the key @param buf the
 *  value @param n its size @return nrec_save() */
static bool save(void *ctx, nst_key_t k, const void *buf, size_t n)
{
    (void)ctx;
    return nrec_save(&k_sf, k, buf, n);
}

TEST_CASE(an_address_that_is_lost_is_not_auto)
{
    const nst_io_t io = { load, save, NULL };
    uint8_t a = 0u;
    sf_reset();
    CHECK_EQ(load(NULL, NST_K_I228, &a, 1u), NCORE_READ_NONE);
    a = 0x45u;
    CHECK(save(NULL, NST_K_I228, &a, 1u));
    /* NVS drops the damaged record and answers that none is stored. */
    sf("node", "i228")->got = NCORE_READ_NONE;
    CHECK_EQ(load(NULL, NST_K_I228, &a, 1u), NCORE_READ_ERROR);
    nst_t st;
    nst_load(&st, &io, true);
    CHECK_EQ(nst_unread(&st.v), NST_CH_I228);
    /* Written again, AUTO among the choices: known. */
    a = RCNODE_I228_AUTO;
    CHECK(save(NULL, NST_K_I228, &a, 1u));
    CHECK_EQ(load(NULL, NST_K_I228, &a, 1u), NCORE_READ_OK);

    /* An address stored before there was a mark: valid, and marked. */
    sf_reset();
    sf("node", "i228")->got = NCORE_READ_OK;
    sf("node", "i228")->v[0] = 0x45u;
    CHECK_EQ(load(NULL, NST_K_I228, &a, 1u), NCORE_READ_OK);
    CHECK_EQ(a, 0x45u);
    CHECK_EQ(g_sf.changes, 1u);
    sf("node", "i228")->got = NCORE_READ_NONE;
    CHECK_EQ(load(NULL, NST_K_I228, &a, 1u), NCORE_READ_ERROR);
}

/* The factor's record has a mark of its own: a lost one is no 1.000. */
TEST_CASE(a_voltage_factor_that_is_lost_is_not_1_000)
{
    const nst_io_t io = { load, save, NULL };
    uint16_t w = 0u;
    sf_reset();
    CHECK_EQ(load(NULL, NST_K_FRONT, &w, 2u), NCORE_READ_NONE);
    w = (uint16_t)(4030u | NST_FRONT_REV);
    CHECK(save(NULL, NST_K_FRONT, &w, 2u));
    nst_t st;
    nst_load(&st, &io, true);
    CHECK_EQ(st.v.factor, 4030u);
    CHECK(st.v.reversed);
    CHECK_EQ(nst_unread(&st.v), 0u);
    sf("node", "front")->got = NCORE_READ_NONE;
    nst_load(&st, &io, true);
    CHECK_EQ(st.v.factor, NST_FACTOR_UNREAD);
    CHECK_EQ(nst_unread(&st.v), NST_CH_FRONT);
}

TEST_CASE(every_other_key_has_its_record_and_no_mark)
{
    static const struct {
        nst_key_t   k;
        const char *ns;
        const char *key;
        size_t      n;
    } k_want[] = {
        { NST_K_SHUNT, "pwr", "shunt_uohm", 2u },
        { NST_K_AGREED, "node", "shunt_agr", 2u },
        { NST_K_LANG, "node", "lang", 1u },
        { NST_K_RANGE, "node", "range", 1u },
        { NST_K_SCREEN, "node", "screen", 1u },
        { NST_K_LIGHT, "node", "light", 1u },
    };
    uint8_t v[2] = { 1u, 0u };
    for (size_t i = 0u; i < sizeof k_want / sizeof k_want[0]; ++i) {
        sf_reset();
        CHECK(save(NULL, k_want[i].k, v, k_want[i].n));
        CHECK_EQ(g_sf.changes, 1u);
        CHECK_EQ(sf(k_want[i].ns, k_want[i].key)->got, NCORE_READ_OK);
        CHECK_EQ(load(NULL, k_want[i].k, v, k_want[i].n), NCORE_READ_OK);
        CHECK_EQ(g_sf.changes, 1u);
    }
    sf_reset();
    CHECK(save(NULL, NST_K_NAME, "PACK", 5u));
    CHECK_EQ(sf("node", "name")->got, NCORE_READ_OK);
    CHECK_EQ(load(NULL, NST_K_COUNT, v, 1u), NCORE_READ_ERROR);
    CHECK(!save(NULL, NST_K_COUNT, v, 1u));
}

int main(void)
{
    RUN(an_address_that_is_lost_is_not_auto);
    RUN(a_voltage_factor_that_is_lost_is_not_1_000);
    RUN(every_other_key_has_its_record_and_no_mark);
    return test_summary("node_recs");
}
