/**
 * @file test_outbind_regs.c
 * @brief A board as the registers of its link pages (out_bind_regs.c) at the
 *        edges a board's description can reach: a holder the page has no code
 *        for, a board without pads or a shape, and more of either than the
 *        page holds.
 *
 * The failures this is about: a held pin told to the panel as free; what an
 * earlier page held read as this board's; a write past the page.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "link_pages_pins.h"
#include "out_bind.h"

/** @brief What the registers behind a page hold before and after. */
#define GUARD 0xBEEFu

/** @brief Pages with a guard behind the longest of them. */
#define ROOM (LINK_CAT_COUNT + LINK_PAD_COUNT + LINK_SH_COUNT + 1u)

/** @brief @p regs as an earlier page left them. */
static void stale(uint16_t regs[ROOM])
{
    for (unsigned i = 0u; i < ROOM; ++i) {
        regs[i] = GUARD;
    }
}

/** @brief Whether registers 0 to @p n - 1 read 0 and the rest is as it was. */
static bool clear_to(const uint16_t regs[ROOM], unsigned n)
{
    bool ok = true;
    for (unsigned i = 0u; i < ROOM; ++i) {
        ok = ok && regs[i] == (i < n ? 0u : GUARD);
    }
    return ok;
}

/* A pin with any holder, a value no build names too, is never free. */
TEST_CASE(a_held_pin_is_never_told_as_free)
{
    for (unsigned h = 0u; h < 256u; ++h) {
        const outbind_pin_t pin = { .gpio = 7u, .pad = 10u, .reserved = true,
                                    .holder = (uint8_t)h };
        const outbind_board_t b = { .pins = &pin, .count = 1u };
        uint16_t regs[ROOM];
        stale(regs);
        outbind_board_to_regs(&b, regs);
        if (LINK_CAT_HOLD(regs[0]) == LINK_PIN_FREE) {
            T_FAIL("holder %u: free", h);
        }
        CHECK_EQ(LINK_CAT_GPIO(regs[0]), 7u);
        CHECK_EQ(LINK_CAT_PAD(regs[0]), 10u);
        CHECK_EQ(regs[1], 0u);
        CHECK_EQ(regs[LINK_CAT_COUNT], GUARD);
    }
}

/* No board, no pads, no shape: the page reads 0 whole. */
TEST_CASE(a_board_without_pads_or_a_shape_clears_the_page)
{
    static const outbind_board_t bare = { .count = 0u, .pad_count = 3u };
    static const outbind_board_t *const k_b[] = { NULL, &bare };
    for (int i = 0; i < 2; ++i) {
        uint16_t regs[ROOM];
        stale(regs);
        outbind_board_to_regs(k_b[i], regs);
        CHECK(clear_to(regs, LINK_CAT_COUNT));
        stale(regs);
        outbind_pads_to_regs(k_b[i], regs);
        CHECK(clear_to(regs, LINK_PAD_COUNT));
        stale(regs);
        outbind_shape_to_regs(k_b[i], regs);
        CHECK(clear_to(regs, LINK_SH_COUNT));
    }
    /* No registers: nothing to write to. */
    outbind_board_to_regs(&bare, NULL);
    outbind_pads_to_regs(&bare, NULL);
    outbind_shape_to_regs(&bare, NULL);
}

/* More pins and pads than the page holds: the first ones go, nothing is
 * written behind it. */
TEST_CASE(a_board_past_the_page_is_cut_at_its_end)
{
    outbind_pin_t pins[LINK_CAT_PINS + 4u];
    outbind_pad_t pads[LINK_PAD_SLOTS + 4u];
    memset(pins, 0, sizeof(pins));
    memset(pads, 0, sizeof(pads));
    for (unsigned i = 0u; i < LINK_CAT_PINS + 4u; ++i) {
        pins[i].gpio = (uint8_t)(i % 30u);
        pins[i].pad = (uint8_t)(i + 1u);
    }
    for (unsigned i = 0u; i < LINK_PAD_SLOTS + 4u; ++i) {
        pads[i].pad = (uint8_t)(i + 1u);
    }
    const outbind_board_t b = { .pins = pins, .count = LINK_CAT_PINS + 4u,
                                .pads = pads,
                                .pad_count = LINK_PAD_SLOTS + 4u };
    uint16_t regs[ROOM];
    stale(regs);
    outbind_board_to_regs(&b, regs);
    CHECK_EQ(LINK_CAT_PAD(regs[LINK_CAT_PINS - 1u]), LINK_CAT_PINS);
    CHECK_EQ(regs[LINK_CAT_COUNT], GUARD);
    stale(regs);
    outbind_pads_to_regs(&b, regs);
    CHECK_EQ(regs[LINK_PAD_SLOTS - 1u], LINK_PAD_OF(LINK_PAD_SLOTS, 0u, 0u));
    CHECK_EQ(regs[LINK_PAD_COUNT], GUARD);
}

int main(void)
{
    RUN(a_held_pin_is_never_told_as_free);
    RUN(a_board_without_pads_or_a_shape_clears_the_page);
    RUN(a_board_past_the_page_is_cut_at_its_end);
    return test_summary("outbind_regs");
}
