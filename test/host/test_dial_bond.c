/**
 * @file
 * @brief The Dial's bound panel from the store
 *         (firmware/dial/main/dial_bond.c).
 *
 * The failure this is about: a store that does not answer read as no panel
 * bound, so the Dial advertises to anyone and the next central in range
 * takes it from its bench.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "dial_bond.h"

/** @brief A panel's record: a random address. */
static const uint8_t k_panel[DIAL_BOND_LEN] = { 1u, 6u, 5u, 4u, 3u, 2u, 1u };

/** @brief The store. */
static struct {
    ncore_read_t got;              /**< what a read answers */
    bool         takes;            /**< it takes a write and an erase */
    uint8_t      v[DIAL_BOND_LEN]; /**< the record */
} g;

/** @brief A read; the bytes come with an error too: not to be used. */
static ncore_read_t get(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    (void)ctx;
    CHECK_STR_EQ(r->ns, "dial");
    CHECK_STR_EQ(r->key, "panel");
    memcpy(buf, g.v, n);
    return g.got;
}

/** @brief A write. */
static bool set(void *ctx, const ncore_rec_t *r, const void *buf, size_t n)
{
    (void)ctx;
    (void)r;
    if (g.takes) {
        memcpy(g.v, buf, n);
        g.got = NCORE_READ_OK;
    }
    return g.takes;
}

/** @brief An erase. */
static bool erase(void *ctx, const ncore_rec_t *r)
{
    (void)ctx;
    (void)r;
    if (g.takes) {
        g.got = NCORE_READ_NONE;
    }
    return g.takes;
}

static const ncore_store_t k_store = { get, set, erase, NULL };

TEST_CASE(only_an_empty_store_leaves_the_dial_open_to_anyone)
{
    uint8_t v[DIAL_BOND_LEN];
    memcpy(g.v, k_panel, sizeof g.v);
    g.got = NCORE_READ_NONE;
    CHECK_EQ(dial_bond_load(&k_store, v), DIAL_BOND_NONE);
    g.got = NCORE_READ_ERROR;
    CHECK_EQ(dial_bond_load(&k_store, v), DIAL_BOND_UNREAD);
    CHECK_EQ(dial_bond_load(NULL, v), DIAL_BOND_UNREAD);
    g.got = NCORE_READ_OK;
    memset(v, 0, sizeof v);
    CHECK_EQ(dial_bond_load(&k_store, v), DIAL_BOND_PANEL);
    CHECK(memcmp(v, k_panel, sizeof v) == 0);
    /* An address type no panel has: the record is not one of ours. */
    g.v[0] = 2u;
    CHECK_EQ(dial_bond_load(&k_store, v), DIAL_BOND_UNREAD);
    /* A Dial that did not read its store yet is closed. */
    CHECK_EQ(DIAL_BOND_UNREAD, 0);
}

TEST_CASE(a_forgotten_panel_opens_the_dial_and_the_next_is_kept)
{
    uint8_t v[DIAL_BOND_LEN];
    memcpy(g.v, k_panel, sizeof g.v);
    g.got = NCORE_READ_ERROR;
    g.takes = true;
    CHECK(dial_bond_store(&k_store, NULL));
    CHECK_EQ(dial_bond_load(&k_store, v), DIAL_BOND_NONE);
    CHECK(dial_bond_store(&k_store, k_panel));
    CHECK_EQ(dial_bond_load(&k_store, v), DIAL_BOND_PANEL);
    /* A store that takes no erase says so. */
    g.takes = false;
    CHECK(!dial_bond_store(&k_store, NULL));
    CHECK(!dial_bond_store(&k_store, k_panel));
}

int main(void)
{
    RUN(only_an_empty_store_leaves_the_dial_open_to_anyone);
    RUN(a_forgotten_panel_opens_the_dial_and_the_next_is_kept);
    return test_summary("dial_bond");
}
