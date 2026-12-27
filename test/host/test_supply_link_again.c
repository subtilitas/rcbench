/**
 * @file
 * @brief The write that asks the IOmcu for a failed save again
 *         (supply_link_again()), against the IOmcu's half of the SUPPLY page:
 *         the page's own wiring, once a press, with the settings' wiring
 *         refused, and only with the output off and no port on the page.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "link_pages_supply.h"
#include "outputs.h"
#include "pdmini.h"
#include "supply_link.h"
#include "supply_page.h"

static outputs_t     o;
static supply_page_t pg;    /* the IOmcu's end */
static pdmini_t      drv;   /* its driver, told what to say */
static supply_link_t sl;    /* the panel's end */
static uint32_t      now;

static const supply_wiring_t k_wired = { true, 8, 9, 1u };

static void fresh(void)
{
    outputs_init(&o, 0u);
    outputs_reserve_pins(&o, (uint64_t)1u << 3);
    supply_page_init(&pg);
    pdmini_init(&drv, NULL, 0u);
    supply_link_init(&sl);
    now = 1000u;
}

/* The IOmcu's pass, then a read of its page by the panel. */
static void far_step_and_read(bool beat)
{
    supply_page_step(&pg, beat, supply_page_enabled(&pg) ? &drv : NULL);
    /* A wiring change its state read cleared, taken as the IOmcu
     * takes it. */
    uint16_t w[4];
    if (supply_page_wire_ready(&pg, w)) {
        supply_page_follow(&pg, supply_page_enabled(&pg) ? &drv : NULL);
        (void)supply_page_wire_write(&pg, &o);
    }
    uint16_t regs[LINK_SP_COUNT];
    supply_page_read(&pg, 0u, LINK_SP_COUNT, regs);
    supply_link_read(&sl, regs, now);
}

/* Every write owed, as the control task makes them, and a read after each. */
static void pump(bool beat)
{
    for (int k = 0; k < 8; ++k) {
        uint8_t off = 0u;
        uint8_t n = 0u;
        uint16_t regs[LINK_SP_FLAGS];
        if (supply_link_next(&sl, &off, &n, regs) == SUPPLY_LINK_W_NONE) {
            far_step_and_read(beat);
            if (supply_link_next(&sl, &off, &n, regs) == SUPPLY_LINK_W_NONE) {
                return;
            }
        }
        /* What the driver says now, as the IOmcu takes it first. */
        supply_page_follow(&pg, supply_page_enabled(&pg) ? &drv : NULL);
        const uint8_t nack = supply_page_write(&pg, off, n, regs, &o, beat);
        supply_link_written(&sl, nack == 0u ? SUPPLY_LINK_ACK : (int)nack);
        far_step_and_read(beat);
        now += 50u;
    }
}

static uint16_t reg(unsigned i)
{
    uint16_t v = 0u;
    supply_page_read(&pg, (uint8_t)i, 1u, &v);
    return v;
}

/* The write supply_link_next() gives now, not answered here. */
static supply_link_write_t next(uint8_t *off, uint8_t *n, uint16_t *regs)
{
    return supply_link_next(&sl, off, n, regs);
}

TEST_CASE(the_pages_wiring_is_written_again_once_when_asked)
{
    fresh();
    supply_link_wire(&sl, &k_wired);
    pump(true);
    CHECK(supply_link_settled(&sl));
    uint8_t off = 0u, n = 0u;
    uint16_t regs[LINK_SP_FLAGS];
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_NONE);
    supply_link_again(&sl);
    CHECK(!supply_link_settled(&sl));
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_AGAIN);
    CHECK_EQ(off, LINK_SP_ENABLE);
    CHECK_EQ(n, 4u);
    CHECK_EQ(regs[0], 1u);
    CHECK_EQ(regs[1], 8u);
    CHECK_EQ(regs[2], 9u);
    CHECK_EQ(regs[3], 1u);
    CHECK_EQ(supply_page_write(&pg, off, n, regs, &o, true), 0u);
    supply_link_written(&sl, SUPPLY_LINK_ACK);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_NONE);
    CHECK(supply_link_settled(&sl));
    /* Not answered, or taken back with the link: over as well. */
    supply_link_again(&sl);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_AGAIN);
    supply_link_lost(&sl);
    far_step_and_read(true);
    CHECK(next(&off, &n, regs) != SUPPLY_LINK_W_AGAIN);
    supply_link_again(NULL);
}

TEST_CASE(a_refused_wiring_does_not_stop_the_write_again)
{
    fresh();
    supply_link_wire(&sl, &k_wired);
    pump(true);
    const supply_wiring_t bad = { true, 3, 9, 1u };     /* reserved */
    supply_link_wire(&sl, &bad);
    pump(true);
    CHECK((supply_link_events(&sl) & SUPPLY_LINK_EV_WIRING_REFUSED) != 0u);
    supply_link_again(&sl);
    uint8_t off = 0u, n = 0u;
    uint16_t regs[LINK_SP_FLAGS];
    /* The page's wiring, not the one it refused. */
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_AGAIN);
    CHECK_EQ(regs[1], 8u);
    CHECK_EQ(supply_page_write(&pg, off, n, regs, &o, true), 0u);
}

TEST_CASE(the_write_again_waits_for_the_output_to_be_off)
{
    fresh();
    supply_link_wire(&sl, &k_wired);
    supply_link_command(&sl, true, 9000u, 800u);
    pump(true);
    CHECK_EQ(reg(LINK_SP_OUTPUT), 1u);
    supply_link_again(&sl);
    uint8_t off = 0u, n = 0u;
    uint16_t regs[LINK_SP_FLAGS];
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_NONE);
    supply_link_command(&sl, false, 9000u, 800u);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_OFF);
    supply_link_written(&sl, (int)supply_page_write(&pg, off, n, regs, &o,
                                                    true));
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_NONE); /* the read first */
    far_step_and_read(true);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_AGAIN);
    /* A port took the page meanwhile: again once it lets go. */
    supply_link_written(&sl, (int)LINK_NACK_BUSY);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_NONE);
    far_step_and_read(true);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_AGAIN);
    supply_link_written(&sl, (int)LINK_NACK_BAD_VALUE);
    CHECK_EQ(next(&off, &n, regs), SUPPLY_LINK_W_NONE);
}

int main(void)
{
    RUN(the_pages_wiring_is_written_again_once_when_asked);
    RUN(a_refused_wiring_does_not_stop_the_write_again);
    RUN(the_write_again_waits_for_the_output_to_be_off);
    return test_summary("supply_link_again");
}
