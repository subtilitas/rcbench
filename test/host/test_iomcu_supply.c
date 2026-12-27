/**
 * @file
 * @brief A write of the IOmcu's SUPPLY page (supply_take(), firmware/iomcu/src/
 *         iomcu_sense.c), compiled as it stands over a fake flash store and a
 *         fake UART (universal asynchronous receiver-transmitter)
 *         (iomcu_rig.h).
 *
 * Under test: no ON of the PD mini while the flash does not hold its wiring,
 * since a restart then finds no module to switch off, neither after the new
 * wiring nor in its own frame; the UART opens at once for wiring the flash
 * holds and waits for the save otherwise; wiring no PIO (programmable
 * input/output) block can serve, and wiring on an output's pin, leaves the
 * wiring in force, its UART, the reserved pins and the store as they were.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_supply.h"

#include <string.h>

#include "iomcu_rig.h"

/** @brief The module wired to @p tx and @p rx.  @return as rig_write() */
static uint8_t wire(uint16_t tx, uint16_t rx)
{
    const uint16_t in[] = { 1u, tx, rx, 0u };

    return rig_write(LINK_PAGE_SUPPLY, LINK_SP_ENABLE, 4u, in);
}

/** @brief Whether the wiring in force is @p tx and @p rx with its UART open
 *         and both pins kept from the outputs. */
static bool wired(uint16_t tx, uint16_t rx)
{
    const uint64_t pins = ((uint64_t)1u << tx) | ((uint64_t)1u << rx);

    return s_supply.regs[LINK_SP_ENABLE] == 1u
           && s_supply.regs[LINK_SP_TX_PIN] == tx
           && s_supply.regs[LINK_SP_RX_PIN] == rx && s_pd_open
           && rig.uart_open && (s_outputs.reserved & pins) == pins;
}

/** @brief An ON with its set points, 6.00V and 1.0A.  @return as rig_write() */
static uint8_t on(void)
{
    const uint16_t in[] = { 1u, 6000u, 1000u };

    return rig_write(LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 3u, in);
}

/** @brief No module has answered on the wiring in force, so its output is not
 *         one that may be on and the wiring may change. */
static void nothing_answers(void)
{
    s_pd.who_misses = PDMINI_ABSENT_TRIES;
}

TEST_CASE(no_on_while_the_flash_does_not_hold_the_wiring)
{
    rig_boot();
    rig.store_holds = false;
    CHECK_EQ(wire(4u, 5u), 0u);
    CHECK_EQ(rig.saves, 1u);
    CHECK_EQ(rig.saved.supply[LINK_SP_TX_PIN], 4u);
    CHECK(s_supply_unsaved);
    CHECK(s_supply_attach);                 /* the UART waits for the save */
    CHECK(!s_pd_open);
    CHECK_EQ(on(), LINK_NACK_NOT_ARMED);
    CHECK_EQ(s_supply.regs[LINK_SP_OUTPUT], 0u);
    /* Set points and an OFF are taken meanwhile. */
    CHECK_EQ(rig_put(LINK_PAGE_SUPPLY, LINK_SP_SET_MV, 6000u), 0u);
    CHECK_EQ(rig_put(LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 0u), 0u);
    /* The save is done (main.c). */
    s_supply_unsaved = false;
    CHECK_EQ(on(), 0u);
    CHECK_EQ(s_supply.regs[LINK_SP_OUTPUT], 1u);
}

TEST_CASE(wiring_the_flash_holds_is_open_at_once)
{
    rig_boot();
    CHECK_EQ(wire(4u, 5u), 0u);
    CHECK(!s_supply_unsaved);
    CHECK(!s_supply_attach);
    CHECK(wired(4u, 5u));
    const unsigned tries = rig.uart_tries;
    const unsigned saves = rig.saves;
    /* Written again: no new save, and the UART is not closed. */
    CHECK_EQ(wire(4u, 5u), 0u);
    CHECK_EQ(rig.uart_tries, tries);
    CHECK_EQ(rig.saves, saves);
    /* After a save that failed it is what repeats it. */
    rig.store_failed = true;
    CHECK_EQ(wire(4u, 5u), 0u);
    CHECK_EQ(rig.saves, saves + 1u);
    CHECK(wired(4u, 5u));
}

TEST_CASE(an_on_in_the_frame_of_new_wiring_changes_nothing)
{
    const uint16_t in[] = { 1u, 6u, 7u, 0u, 1u, 6000u, 1000u };

    rig_boot();
    CHECK_EQ(wire(4u, 5u), 0u);
    nothing_answers();
    const unsigned saves = rig.saves;
    CHECK_EQ(rig_write(LINK_PAGE_SUPPLY, LINK_SP_ENABLE, 7u, in),
             LINK_NACK_NOT_ARMED);
    CHECK(wired(4u, 5u));
    CHECK_EQ(s_supply.regs[LINK_SP_OUTPUT], 0u);
    CHECK_EQ(rig.saves, saves);
}

TEST_CASE(wiring_with_no_uart_leaves_the_one_in_force)
{
    rig_boot();
    CHECK_EQ(wire(4u, 5u), 0u);
    const unsigned saves = rig.saves;
    const uint64_t reserved = s_outputs.reserved;

    nothing_answers();
    rig.refuse = (uint64_t)1u << 6;
    CHECK_EQ(wire(6u, 7u), LINK_NACK_BAD_VALUE);
    CHECK(wired(4u, 5u));
    CHECK_EQ(s_outputs.reserved, reserved);
    CHECK_EQ(rig.saves, saves);
    /* An output's pin. */
    nothing_answers();
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_PWM, 2u, 0u, 50u), 0u);
    CHECK_EQ(wire(2u, 7u), LINK_NACK_BAD_VALUE);
    CHECK(wired(4u, 5u));
    CHECK(rig_bound(2u));
}

TEST_CASE(wiring_with_no_uart_goes_on_waiting_for_the_save)
{
    rig_boot();
    rig.store_holds = false;
    CHECK_EQ(wire(4u, 5u), 0u);
    rig.refuse = (uint64_t)1u << 6;
    CHECK_EQ(wire(6u, 7u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(s_supply.regs[LINK_SP_TX_PIN], 4u);
    CHECK(s_supply_unsaved);
    CHECK(s_supply_attach);
    CHECK(!s_pd_open);
    CHECK(!rig.uart_open);
    CHECK((s_outputs.reserved & ((uint64_t)1u << 4)) != 0u);
    CHECK((s_outputs.reserved & ((uint64_t)1u << 6)) == 0u);
}

int main(void)
{
    RUN(no_on_while_the_flash_does_not_hold_the_wiring);
    RUN(wiring_the_flash_holds_is_open_at_once);
    RUN(an_on_in_the_frame_of_new_wiring_changes_nothing);
    RUN(wiring_with_no_uart_leaves_the_one_in_force);
    RUN(wiring_with_no_uart_goes_on_waiting_for_the_save);
    return test_summary("iomcu_supply");
}
