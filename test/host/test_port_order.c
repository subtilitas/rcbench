/**
 * @file
 * @brief The order of the ports and outputs in lists and in the grid
 *        (port_order.h), against GPIOs written out here.
 *
 * Under test, on the rbmod carrier V1 and V2: row n of a list of ports is
 * J1 position n, by its name, by the position a drawing lights and by the
 * GPIO the port drives; place n of the grid is J2 position n in the same
 * way.  A version not read, an IOmcu that numbers its ports otherwise and a
 * list of fewer ports keep the link's order, and so do a module and the servo
 * nodes' boards for every port and every output.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>

#include "greatest.h"

#include "link_pages_prog.h"
#include "link_version.h"
#include "out_bind.h"
#include "port_name.h"
#include "port_order.h"
#include "ports_view.h"
#include "prog_choice.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_text.h"

#include "rbmod_told.h"
#include "../../shared/ui/supply/prog_choice_test.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/** @brief The GPIO of J1's positions 1 to 4, by the version less 1. */
static const uint8_t k_j1[2][4] = { { 14u, 13u, 0u, 15u },
                                    { 15u, 14u, 13u, 0u } };
/** @brief The GPIO of J2's positions 1 to 4, on both versions. */
static const uint8_t k_j2[4] = { 1u, 2u, 4u, 5u };
/** @brief The GPIO of the link's ports 1 to 4, by the version less 1. */
static const uint8_t k_port[2][4] = { { 15u, 0u, 13u, 14u },
                                      { 0u, 13u, 14u, 15u } };

/** @brief The bench on @p board, a carrier of version @p rev, told. */
static void bench(uint16_t board, uint8_t rev, uint16_t minor)
{
    settings_init();
    ui_text_set_language(UI_LANG_EN);
    prog_choice_reset();
    ui_board_set(board);
    outbind_rbmod_rev_set(rev);
    prog_choice_set_far_minor(minor);
    rbmod_told();
}

/** @brief Every row of a list of @p count ports is the link's port. */
static void links_order(unsigned count)
{
    for (unsigned row = 0u; row < count; ++row) {
        CHECK_EQ(port_order_port(row, count), row + 1u);
    }
}

TEST_CASE(row_n_is_position_n_of_j1_and_drives_its_gpio)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        bench(RBMOD, rev, LINK_PROTOCOL_MINOR);
        unsigned seen = 0u;
        for (unsigned row = 0u; row < 4u; ++row) {
            char want[8], got[24];
            const uint8_t port = port_order_port(row, 4u);
            CHECK(port >= 1u && port <= 4u);
            if (port < 1u || port > 4u) {
                continue;       /* no index below */
            }
            seen |= 1u << port;
            (void)snprintf(want, sizeof(want), "J1-%u", row + 1u);
            port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_SHORT, got,
                                 sizeof(got));
            CHECK_STR_EQ(got, want);
            CHECK_EQ(ports_view_lit_port(port), PORTS_J1(row + 1u));
            CHECK_EQ(k_port[rev - 1u][port - 1u], k_j1[rev - 1u][row]);
            CHECK_EQ(outbind_roles(RBMOD)->prog[port - 1u],
                     k_j1[rev - 1u][row]);
        }
        CHECK_EQ(seen, 0x1Eu);          /* each port once */
        CHECK_EQ(ports_view_lit_port(0), PORTS_J2_ALL);
        CHECK_EQ(ports_view_lit_port(-1), 0u);
        CHECK_EQ(ports_view_lit_port(5), 0u);   /* a servo node's */
    }
}

TEST_CASE(place_n_is_position_n_of_j2)
{
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        bench(RBMOD, rev, LINK_PROTOCOL_MINOR);
        for (uint8_t p = 0u; p < 4u; ++p) {
            char want[8], got[24];
            const uint8_t gpio =
                outbind_pins(RBMOD)[port_order_cell(RBMOD, p)].gpio;
            CHECK_EQ(gpio, k_j2[p]);
            CHECK_EQ(port_order_rank(RBMOD, gpio), p);
            (void)snprintf(want, sizeof(want), "J2-%u", p + 1u);
            CHECK(port_name_place(RBMOD, gpio, got, sizeof(got)));
            CHECK_STR_EQ(got, want);
            CHECK_EQ(ports_view_lit_gpios((uint64_t)1u << gpio),
                     PORTS_J2(p + 1u));
        }
        CHECK_EQ(port_order_cell(RBMOD, 4u), outbind_pin_count(RBMOD));
        CHECK_EQ(port_order_rank(RBMOD, 0u), PORT_ORDER_NONE);   /* J1's */
        CHECK_EQ(port_order_rank(RBMOD, 22u), PORT_ORDER_NONE);  /* TAP */
    }
}

TEST_CASE(without_positions_a_list_has_the_links_order)
{
    /* No version read: J1 is named by its GPIOs. */
    for (uint8_t rev = OUTBIND_RBMOD_V1; rev <= OUTBIND_RBMOD_V2; ++rev) {
        bench(RBMOD, rev, LINK_PROTOCOL_MINOR);
        rbmod_untold(BOARD_REV_OLD);
        links_order(4u);
        rbmod_untold(BOARD_REV_NONE);
        links_order(4u);
    }
    /* An IOmcu older than link 4.48 has GPIO 13, 14, 15 and 0. */
    bench(RBMOD, OUTBIND_RBMOD_V2, LINK_MINOR_RBMOD_PORTS - 1u);
    links_order(4u);
    /* A list that does not hold them all, and a row past the last. */
    bench(RBMOD, OUTBIND_RBMOD_V2, LINK_PROTOCOL_MINOR);
    links_order(3u);
    CHECK_EQ(port_order_port(4u, 4u), 5u);
}

/* Wired by hand, and the servo nodes' boards: every number is the link's. */
TEST_CASE(boards_without_j1_and_j2_keep_their_numbers)
{
    for (unsigned id = 0u; id < 64u; ++id) {
        const uint16_t board = (uint16_t)id;
        if (board == RBMOD) {
            continue;
        }
        bench(board, OUTBIND_RBMOD_V2, LINK_PROTOCOL_MINOR);
        links_order(4u);
        for (uint8_t p = 0u; p <= outbind_cell_count(board); ++p) {
            CHECK_EQ(port_order_cell(board, p), outbind_cell_index(board, p));
        }
    }
    /* The servo node(9x): S1 to S9 on these GPIOs. */
    static const uint8_t k_s[9] = { 20u, 16u, 18u, 24u, 22u, 26u, 28u, 30u,
                                    32u };
    CHECK_EQ(outbind_cell_count(OUTBIND_BOARD_RSN9), 9u);
    for (uint8_t p = 0u; p < 9u; ++p) {
        char want[4], got[8];
        const uint8_t gpio = outbind_pins(OUTBIND_BOARD_RSN9)
            [port_order_cell(OUTBIND_BOARD_RSN9, p)].gpio;
        CHECK_EQ(gpio, k_s[p]);
        (void)snprintf(want, sizeof(want), "S%u", p + 1u);
        CHECK(port_name_place(OUTBIND_BOARD_RSN9, gpio, got, sizeof(got)));
        CHECK_STR_EQ(got, want);
    }
}

int main(void)
{
    RUN(row_n_is_position_n_of_j1_and_drives_its_gpio);
    RUN(place_n_is_position_n_of_j2);
    RUN(without_positions_a_list_has_the_links_order);
    RUN(boards_without_j1_and_j2_keep_their_numbers);
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
    return test_summary("port_order");
}
