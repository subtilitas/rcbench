/**
 * @file
 * @brief order_target.h: whether an order's target is another one when the check runs, and
 *         which of the SERVO screen's commands and which reading of the setting
 *         name one.
 *
 * Cases:
 * - the_same_output_has_not_moved
 * - another_node_port_or_output_has_moved
 * - board_and_pin_count_where_both_sides_know_them
 * - what_lets_go_names_no_target
 * - the_setting_reads_as_the_target_it_names
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "order_target.h"
#include "port_ref.h"
#include "servo_cmd.h"
#include "servo_node_target.h"
#include "settings.h"

TEST_CASE(the_same_output_has_not_moved)
{
    for (uint8_t node = 0u; node <= 9u; ++node) {
        for (uint8_t port = 0u; port <= 4u; ++port) {
            const order_target_t a = order_target(node, port);
            const order_target_t b = order_target(node, port);
            CHECK(!order_target_moved(&a, &b));
            CHECK_EQ(a.port, node != 0u ? 0u : port);
            CHECK_EQ(a.board, 0u);
            CHECK_EQ(a.pin, ORDER_PIN_UNKNOWN);
        }
    }
}

TEST_CASE(another_node_port_or_output_has_moved)
{
    const order_target_t out = order_target(0u, 0u);
    const order_target_t p1 = order_target(0u, 1u);
    const order_target_t p2 = order_target(0u, 2u);
    const order_target_t s1 = order_target(1u, 0u);
    const order_target_t s2 = order_target(2u, 0u);
    const order_target_t *const all[] = { &out, &p1, &p2, &s1, &s2 };
    for (unsigned i = 0u; i < 5u; ++i) {
        for (unsigned k = 0u; k < 5u; ++k) {
            CHECK_EQ(order_target_moved(all[i], all[k]), i != k);
        }
        CHECK(!order_target_moved(all[i], NULL));
        CHECK(!order_target_moved(NULL, all[i]));
    }
}

TEST_CASE(board_and_pin_count_where_both_sides_know_them)
{
    order_target_t a = order_target(3u, 0u);
    order_target_t b = a;
    a.board = 4u;
    CHECK(!order_target_moved(&a, &b));
    CHECK(!order_target_moved(&b, &a));
    b.board = 5u;
    CHECK(order_target_moved(&a, &b));
    b.board = 4u;
    CHECK(!order_target_moved(&a, &b));
    a = order_target(0u, 1u);
    b = a;
    a.pin = 0u;             /* GPIO 0 is a pin */
    CHECK(!order_target_moved(&a, &b));
    b.pin = 13u;
    CHECK(order_target_moved(&a, &b));
    b.pin = 0u;
    CHECK(!order_target_moved(&a, &b));
}

/* A DISARM, a RELEASE and a HOLD are never judged, nor is the bank of the
 * RECEIVER screen, whose outputs are its own. */
TEST_CASE(what_lets_go_names_no_target)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    static const struct {
        servo_cmd_kind_t kind;
        bool targets;
    } k_kinds[] = {
        { SERVO_CMD_ARM, true },      { SERVO_CMD_POSITION, true },
        { SERVO_CMD_CENTER, true },   { SERVO_CMD_SWEEP, true },
        { SERVO_CMD_DISARM, false },  { SERVO_CMD_RELEASE, false },
        { SERVO_CMD_HOLD, false },
    };
    for (unsigned i = 0u; i < sizeof k_kinds / sizeof k_kinds[0]; ++i) {
        c.kind = k_kinds[i].kind;
        c.bank = false;
        CHECK_EQ(servo_cmd_targets(&c), k_kinds[i].targets);
        c.bank = true;
        CHECK(!servo_cmd_targets(&c));
    }
    CHECK(!servo_cmd_targets(NULL));
}

TEST_CASE(the_setting_reads_as_the_target_it_names)
{
    settings_init();
    for (int t = 0; t <= PORT_REF_TARGET_NODE_LAST; ++t) {
        settings_set(SET_SERVO_TARGET, (float)t);
        const order_target_t at = servo_order_now(4u);
        const unsigned k = port_ref_target_node(t);
        CHECK_EQ(at.node, k);
        CHECK_EQ(at.port, k == 0u ? (unsigned)t : 0u);
        CHECK_EQ(at.board, k == 0u ? 0u : 4u);  /* a node's board alone */
        CHECK_EQ(at.pin, ORDER_PIN_UNKNOWN);
    }
}

int main(void)
{
    RUN(the_same_output_has_not_moved);
    RUN(another_node_port_or_output_has_moved);
    RUN(board_and_pin_count_where_both_sides_know_them);
    RUN(what_lets_go_names_no_target);
    RUN(the_setting_reads_as_the_target_it_names);
    return test_summary("order_target");
}
