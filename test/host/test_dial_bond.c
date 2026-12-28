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
#include "store_fake.h"

/** @brief A panel's record: a random address. */
static const uint8_t k_panel[DIAL_BOND_LEN] = { 1u, 6u, 5u, 4u, 3u, 2u, 1u };

TEST_CASE(only_an_empty_store_leaves_the_dial_open_to_anyone)
{
    uint8_t v[DIAL_BOND_LEN];
    sf_reset();
    sf_rec_t *p = sf("dial", "panel");
    memcpy(p->v, k_panel, sizeof k_panel);
    p->got = NCORE_READ_NONE;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_NONE);
    p->got = NCORE_READ_ERROR;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_UNREAD);
    CHECK_EQ(dial_bond_load(NULL, v), DIAL_BOND_UNREAD);
    p->got = NCORE_READ_OK;
    memset(v, 0, sizeof v);
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    CHECK(memcmp(v, k_panel, sizeof v) == 0);
    /* An address type no panel has: the record is not one of ours. */
    p->v[0] = 2u;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_UNREAD);
    /* A Dial that did not read its store yet is closed. */
    CHECK_EQ(DIAL_BOND_UNREAD, 0);
}

TEST_CASE(a_forgotten_panel_opens_the_dial_and_the_next_is_kept)
{
    uint8_t v[DIAL_BOND_LEN];
    sf_reset();
    sf_rec_t *p = sf("dial", "panel");
    memcpy(p->v, k_panel, sizeof k_panel);
    p->got = NCORE_READ_ERROR;
    CHECK(dial_bond_store(&k_sf, NULL));
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_NONE);
    CHECK(dial_bond_store(&k_sf, k_panel));
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    /* A store that takes no erase says so. */
    g_sf.power = 0u;
    CHECK(!dial_bond_store(&k_sf, NULL));
    CHECK(!dial_bond_store(&k_sf, k_panel));
}

/* NVS drops a damaged record and answers that none is stored. */
TEST_CASE(a_bound_panel_that_is_lost_keeps_the_dial_closed)
{
    uint8_t v[DIAL_BOND_LEN];
    sf_reset();
    CHECK(dial_bond_store(&k_sf, k_panel));
    sf("dial", "panel")->got = NCORE_READ_NONE;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_UNREAD);
    /* The mark not readable as well: a panel may be bound. */
    sf("kept", "panel")->got = NCORE_READ_ERROR;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_UNREAD);
    /* Forgotten: open, and closed again only by the next bind. */
    CHECK(dial_bond_store(&k_sf, NULL));
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_NONE);
}

TEST_CASE(a_panel_bound_before_the_mark_is_valid_and_gets_it)
{
    uint8_t v[DIAL_BOND_LEN];
    sf_reset();
    memcpy(sf("dial", "panel")->v, k_panel, sizeof k_panel);
    sf("dial", "panel")->got = NCORE_READ_OK;
    /* A store that does not take the mark: valid all the same. */
    g_sf.power = 0u;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    g_sf.power = 9u;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    CHECK_EQ(g_sf.changes, 1u);
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    CHECK_EQ(g_sf.changes, 1u);             /* once */
    sf("dial", "panel")->got = NCORE_READ_NONE;
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_UNREAD);
}

/* The power goes after each number of changes: the Dial is open only as long
 * as no panel was stored, and again once it is forgotten to the end. */
TEST_CASE(a_power_cut_within_a_bind_or_a_forget_never_opens_the_dial)
{
    uint8_t v[DIAL_BOND_LEN];
    for (unsigned cut = 0u; cut <= 2u; ++cut) {
        sf_reset();
        g_sf.power = cut;
        CHECK_EQ(dial_bond_store(&k_sf, k_panel), cut == 2u);
        g_sf.power = 9u;
        CHECK_EQ(dial_bond_load(&k_sf, v),
                 cut == 0u ? DIAL_BOND_NONE : DIAL_BOND_PANEL);

        sf_reset();
        (void)dial_bond_store(&k_sf, k_panel);
        g_sf.power = cut;
        CHECK_EQ(dial_bond_store(&k_sf, NULL), cut == 2u);
        g_sf.power = 9u;
        CHECK_EQ(dial_bond_load(&k_sf, v),
                 cut == 2u ? DIAL_BOND_NONE : DIAL_BOND_PANEL);
        /* The bind still there has its mark again. */
        sf("dial", "panel")->got = NCORE_READ_NONE;
        CHECK_EQ(dial_bond_load(&k_sf, v),
                 cut == 2u ? DIAL_BOND_NONE : DIAL_BOND_UNREAD);
    }
}

/* A forget whose erase fails would bring the panel back at the next start. */
TEST_CASE(a_bind_or_forget_the_store_does_not_take_is_tried_again)
{
    uint8_t v[DIAL_BOND_LEN];
    dial_bond_way_t w = { 0 };
    uint32_t now = UINT32_MAX - 15000u;      /* across the clock's wrap */
    sf_reset();
    CHECK(!dial_bond_step(&w, &k_sf, now));
    CHECK(dial_bond_change(&w, &k_sf, k_panel, now));
    CHECK(!dial_bond_step(&w, &k_sf, now + NCORE_AGAIN_MAX_MS));
    CHECK_EQ(g_sf.changes, 2u);
    g_sf.power = 0u;
    CHECK(!dial_bond_change(&w, &k_sf, NULL, now));
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    now += NCORE_AGAIN_MS - 1u;
    g_sf.power = 1u;                         /* half of the forget */
    CHECK(!dial_bond_step(&w, &k_sf, now));
    CHECK_EQ(g_sf.power, 1u);
    CHECK(!dial_bond_step(&w, &k_sf, ++now));
    CHECK_EQ(g_sf.power, 0u);
    now += 2u * NCORE_AGAIN_MS - 1u;
    g_sf.power = 9u;
    CHECK(!dial_bond_step(&w, &k_sf, now));
    CHECK(dial_bond_step(&w, &k_sf, ++now));
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_NONE);
    CHECK(!dial_bond_step(&w, &k_sf, now + NCORE_AGAIN_MAX_MS));
    /* A bind in place of a forget still owed: the bind is what is tried. */
    g_sf.power = 0u;
    CHECK(!dial_bond_change(&w, &k_sf, NULL, now));
    CHECK(!dial_bond_change(&w, &k_sf, k_panel, now));
    g_sf.power = 9u;
    CHECK(dial_bond_step(&w, &k_sf, now + NCORE_AGAIN_MS));
    CHECK_EQ(dial_bond_load(&k_sf, v), DIAL_BOND_PANEL);
    CHECK(memcmp(v, k_panel, sizeof v) == 0);
}

int main(void)
{
    RUN(a_bind_or_forget_the_store_does_not_take_is_tried_again);
    RUN(a_bound_panel_that_is_lost_keeps_the_dial_closed);
    RUN(a_panel_bound_before_the_mark_is_valid_and_gets_it);
    RUN(a_power_cut_within_a_bind_or_a_forget_never_opens_the_dial);
    RUN(only_an_empty_store_leaves_the_dial_open_to_anyone);
    RUN(a_forgotten_panel_opens_the_dial_and_the_next_is_kept);
    return test_summary("dial_bond");
}
