/**
 * @file
 * @brief AUTO while the receiver pass-through holds the line
 *         (rx_auto_pass_on()): the search stands still on its find, or ends
 *         when the pass-through runs on another bus or port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_auto_rig.h"

/* The pass-through runs on the bus AUTO found: the find stands, whatever the
 * receiver does meanwhile, and its end leaves the line as it is. */
TEST_CASE(the_pass_through_keeps_what_auto_found)
{
    for (unsigned stop = 0u; stop < 2u; ++stop) {
        unsigned cmds;

        (void)find(RXBUS_CRSF, 3000u);
        auto_ms(100u);
        cmds = h.n_take;
        g_pass_bus = (uint8_t)RXBUS_CRSF;
        auto_ms(100u);
        /* Another receiver comes: the pass-through stays on its bus. */
        g_stream = RXBUS_SUMD;
        auto_ms(5000u);
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
        CHECK_EQ(feed().bus, RXBUS_CRSF);
        if (stop != 0u) {
            g_inject_stop = true;
            auto_ms(10u);
            CHECK(rx_link_parked(&g_l));
        }
        g_pass_bus = 0xFFu;
        auto_ms(1500u);
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_FOUND);
        CHECK_EQ(h.n_take, cmds);
        CHECK_EQ(rx_link_parked(&g_l), stop != 0u);
        /* Off, a lost bus is searched for as always, on a line that runs. */
        auto_ms(5000u);
        CHECK_EQ(h.n_take != cmds, stop == 0u);
        CHECK_EQ(feed().bus, stop == 0u ? RXBUS_SUMD : RXBUS_CRSF);
        CHECK_EQ(g_ev_bad, 0u);
    }
}

TEST_CASE(a_pass_through_on_another_bus_or_port_ends_the_search)
{
    for (unsigned k = 0u; k < 4u; ++k) {
        (void)find(RXBUS_SUMD, 3000u);
        if (k == 1u) {
            g_port ^= 1u;
        } else if (k == 2u) {
            g_ask = (uint8_t)RXBUS_SUMD;
        } else if (k == 3u) {
            g_sending = false;                  /* lost: searching again */
            auto_ms(2600u);
            g_sending = true;
        }
        g_pass_bus = (uint8_t)(k == 0u ? RXBUS_SBUS : RXBUS_SUMD);
        auto_ms(20u);
        CHECK_EQ(rx_auto_state(&g_a), RXBUS_AUTO_OFF);
        auto_ms(100u);
        CHECK_EQ(feed().open_bus, g_pass_bus);
        g_pass_bus = 0xFFu;
        g_ask = RXBUS_AUTO_ASK;
    }
    rx_auto_pass_on(NULL, &g_l, &g_set, 0u, 0u, 0u);
    rx_auto_pass_on(&g_a, NULL, &g_set, 0u, 0u, 0u);
    rx_auto_pass_on(&g_a, &g_l, NULL, 0u, 0u, 0u);
}

int main(void)
{
    RUN(the_pass_through_keeps_what_auto_found);
    RUN(a_pass_through_on_another_bus_or_port_ends_the_search);
    return test_summary("rx_auto_pass");
}
