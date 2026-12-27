/**
 * @file
 * @brief The write guards of the IOmcu's output pages (firmware/iomcu/src/
 *         iomcu_pages.c) on a board with soldered pins, the rbmod carrier,
 *         compiled as they stand over fake pins (iomcu_rig.h).
 *
 * Under test: an output sits on a servo output and a programming port on its
 * own pin, whatever the bench does; an output that comes on beside an open
 * programming session is refused by the rail's lock and one that is on stays;
 * a SERVO PWM port gives its PWM (pulse-width modulation) slice up to an
 * output that needs it, and has its function, its TARGET, its pulse and the
 * SERVO rate back when the silicon refuses that output.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_servo.h"

#include "iomcu_rig.h"

#define WHY() rig_get(LINK_PAGE_BIND, LINK_BD_WHY)

TEST_CASE(an_output_sits_on_a_servo_output_alone)
{
    rig_shot_t was;

    rig_boot();
    rig_shot(&was);
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_PWM, 13u, 0u, 50u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_BOARD);
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_PORT0 + LINK_PG_PIN, 14u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_FUNC0, LINK_PG_FN_DSHOT300),
             LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_PWM, 5u, 0u, 50u), 0u);
    CHECK(rig_bound(5u));
}

TEST_CASE(no_output_comes_on_beside_a_session_on_the_rail)
{
    rig_shot_t was;

    rig_boot();
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_PWM, 5u, 0u, 50u), 0u);
    rig.rail_lock = 0x000Fu;                /* a session on another port */
    rig_shot(&was);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), LINK_NACK_BUSY);
    CHECK_EQ(WHY(), LINK_BW_PORT);
    CHECK_SAME(&was);
    /* The one that is on is written again, and let go. */
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_PWM, 5u, 0u, 50u), 0u);
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_NONE, 0u, 0u, 0u), 0u);
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_PWM, 5u, 0u, 50u), LINK_NACK_BUSY);
    rig.rail_lock = 0u;
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), 0u);
}

TEST_CASE(a_port_yields_its_slice_and_has_it_back_on_a_refusal)
{
    rig_shot_t was;

    /* Port 1 on GPIO 0 is the tester's TARGET at 100Hz with its pulse on;
     * GPIO 1 is the other pin of its slice. */
    rig_boot();
    CHECK_EQ(prog_port_func(&s_prog, 0u), LINK_PG_FN_SERVO_PWM);
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_PWM, 1u), 0u);
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_TARGET, 1u), 0u);
    CHECK_EQ(rig_put(LINK_PAGE_SERVO, LINK_SV_FRAME_HZ, 100u), 0u);
    CHECK_EQ(rig.rate[0], 100u);
    rig_shot(&was);
    rig.refuse = (uint64_t)1u << 1;
    CHECK_EQ(rig_slot(3u, LINK_DRIVER_PWM, 1u, 3u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_SILICON);
    CHECK_SAME(&was);
    CHECK_EQ(rig.rate[0], 100u);
    CHECK_EQ(servo_page_hz(&s_servo), 100u);
    rig.refuse = 0u;
    CHECK_EQ(rig_slot(3u, LINK_DRIVER_PWM, 1u, 3u, 50u), 0u);
    CHECK_EQ(prog_port_func(&s_prog, 0u), LINK_PG_FN_NONE);
    CHECK_EQ(prog_port_target(&s_prog), 0u);
    CHECK_EQ(prog_port_pwm(&s_prog), 0u);
    CHECK_EQ(servo_page_hz(&s_servo), 0u);
    CHECK(rig_bound(1u));
    CHECK(!rig_bound(0u));
    CHECK((rig.parked & 1u) != 0u);
}

int main(void)
{
    RUN(an_output_sits_on_a_servo_output_alone);
    RUN(no_output_comes_on_beside_a_session_on_the_rail);
    RUN(a_port_yields_its_slice_and_has_it_back_on_a_refusal);
    return test_summary("iomcu_pages_rbmod");
}
