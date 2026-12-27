/**
 * @file
 * @brief The write guards of the IOmcu's output pages (firmware/iomcu/src/
 *         iomcu_pages.c, iomcu_bind.c) on the module wired by hand, compiled as
 *         they stand over fake pins (iomcu_rig.h).
 *
 * Under test, with writes that reach the IOmcu in one pass of its main loop:
 * after an ARM no output, no role, no throttle channel, no prepared binding
 * and no programming port's pin changes, though the bank arms only at the end
 * of the pass; after a DISARM nothing changes until the pass has let the
 * outputs go; before an ARM the binding is taken and is what is armed.  A
 * binding the silicon refuses, one that leaves the supply's UART no room and
 * one refused half way through a commit leave the pages, the bank, the pins,
 * their rates and the store as they were.  Every refusal names its cause in
 * BIND's WHY.  An ARM is refused under an update and a programmer's session,
 * a DISARM never.  THROTTLE reaches the motors alone, and a CHANNELS frame
 * the channels it names.
 *
 * The suites test_iomcu_pages, test_iomcu_pages_rbmod and test_iomcu_supply
 * build the page files as they stand: iomcu_pages.c, iomcu_bind.c,
 * iomcu_ports.c, iomcu_sense.c and outputs_hw.c of firmware/iomcu/src, with
 * iomcu.h, over the fake pins, flash store and UART of iomcu_rig.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "iomcu_rig.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_control.h"
#include "link_pages_esc.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_supply.h"
#include "link_pages_tone.h"
#include "out_stage.h"
#include "outputs_pages.h"

#define ARM(v)  rig_put(LINK_PAGE_CONTROL, LINK_CT_ARM, (v))
#define WHY()   rig_get(LINK_PAGE_BIND, LINK_BD_WHY)
#define ROLE(c) ((uint8_t)((c) * LINK_CC_STRIDE + LINK_CC_ROLE))
#define SLEW(c) ((uint8_t)((c) * LINK_CC_STRIDE + LINK_CC_SLEW))
#define MAXUS(c) ((uint8_t)((c) * LINK_CC_STRIDE + LINK_CC_MAX_US))
/* Port 1's registers of the PROG page. */
#define PORT1(r) ((uint8_t)(LINK_PG_PORT0 + LINK_PG_STRIDE + (r)))

/** @brief A motor on GPIO 0, channel 0, and a servo on GPIO 2, channel 1. */
static void bench(void)
{
    rig_boot();
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, ROLE(0), LINK_CC_ROLE_THROTTLE), 0u);
    CHECK_EQ(rig_slot(0u, LINK_DRIVER_DSHOT, 0u, 0u, 300u), 0u);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 2u, 1u, 50u), 0u);
    CHECK(rig_bound(0u));
    CHECK(rig_bound(2u));
    CHECK_EQ(WHY(), LINK_BW_NONE);
}

/** @brief The prepared pages: the ones in force with output 3 on GPIO 4. */
static uint16_t prepare(void)
{
    const uint16_t slot[LINK_OS_STRIDE] = { LINK_DRIVER_PWM, 4u,
                                            (2u << 8) | 1u, 50u };

    CHECK_EQ(rig_write(LINK_PAGE_BIND_CFG, 0u, LINK_CC_COUNT,
                       s_state.chan_cfg), 0u);
    CHECK_EQ(rig_write(LINK_PAGE_BIND_OUT, 0u, LINK_OS_COUNT, s_state.slots),
             0u);
    CHECK_EQ(rig_write(LINK_PAGE_BIND_OUT, 2u * LINK_OS_STRIDE,
                       LINK_OS_STRIDE, slot), 0u);
    return rig_get(LINK_PAGE_BIND, LINK_BD_COMMIT);
}

/** @brief Every write that changes what an output is, each refused. */
static void all_refused(uint16_t crc)
{
    rig_shot_t was;

    rig_shot(&was);
    /* An output bound, moved and let go. */
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_ARMED);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_NONE, 0u, 0u, 0u), LINK_NACK_BAD_VALUE);
    /* A servo made a motor, a motor made a servo, a motor's endpoint. */
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, ROLE(1), LINK_CC_ROLE_THROTTLE),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_ARMED);
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, ROLE(0), LINK_CC_ROLE_SURFACE),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, MAXUS(0), 1900u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG_HI, ROLE(0), LINK_CC_ROLE_THROTTLE),
             LINK_NACK_BAD_VALUE);
    /* The binding prepared before the ARM. */
    CHECK_EQ(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, crc),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_ARMED);
    /* A programming port's pin and its function. */
    CHECK_EQ(rig_put(LINK_PAGE_PROG, PORT1(LINK_PG_PIN), 14u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_FUNC0 + 1u, LINK_PG_FN_DSHOT300),
             LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
}

TEST_CASE(after_an_arm_in_the_same_pass_no_output_changes)
{
    bench();
    const uint16_t crc = prepare();

    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    CHECK(!outputs_driving(&s_outputs));    /* the pass has not armed yet */
    all_refused(crc);
    rig_pass();
    CHECK(outputs_driving(&s_outputs));
    all_refused(crc);
}

TEST_CASE(an_arm_of_the_servos_alone_holds_the_motors_too)
{
    bench();
    const uint16_t crc = prepare();

    CHECK_EQ(ARM(LINK_ARM_SURFACE), 0u);
    all_refused(crc);
    rig_pass();
    all_refused(crc);
}

TEST_CASE(the_binding_in_force_written_again_is_taken_while_armed)
{
    rig_shot_t was;

    bench();
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    rig_pass();
    rig_shot(&was);
    const unsigned binds = rig.binds;
    const unsigned releases = rig.releases;
    CHECK_EQ(rig_write(LINK_PAGE_OUTPUTS, 0u, LINK_OS_COUNT, s_state.slots),
             0u);
    CHECK_EQ(WHY(), LINK_BW_NONE);
    CHECK_SAME(&was);
    CHECK_EQ(rig.binds, binds);             /* no pulse is cut short */
    CHECK_EQ(rig.releases, releases);
    /* A servo's slew is the operator's while it moves. */
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, SLEW(1), 500u), 0u);
    CHECK_EQ(s_outputs.channel[1].slew_per_s, 500u);
}

TEST_CASE(after_a_disarm_an_output_changes_once_the_pins_are_at_rest)
{
    rig_shot_t was;

    bench();
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    rig_pass();
    CHECK(rig.pulse[2] != 0u);
    CHECK_EQ(ARM(0u), 0u);
    rig_shot(&was);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_ARMED);
    CHECK_SAME(&was);
    rig_pass();
    CHECK(!outputs_driving(&s_outputs));
    CHECK_EQ(rig.pulse[2], 0u);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), 0u);
    CHECK(rig_bound(4u));
    CHECK(!rig_bound(2u));
    /* An ARM taken back in its own pass holds nothing. */
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    CHECK_EQ(ARM(0u), 0u);
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 2u, 1u, 50u), 0u);
}

TEST_CASE(a_binding_before_the_arm_is_the_one_that_is_armed)
{
    bench();
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), 0u);
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    rig_pass();
    CHECK_EQ(rig.pulse[4], 1500u);          /* the servo's rest */
    CHECK_EQ(rig.pulse[2], 0u);
    CHECK(rig.dshot != 0u);
}

TEST_CASE(an_output_the_silicon_refuses_leaves_all_as_it_was)
{
    rig_shot_t was;

    bench();
    rig_shot(&was);
    rig.refuse = (uint64_t)1u << 4;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_SILICON);
    CHECK_SAME(&was);
    /* And one that moves off a pin it has. */
    CHECK_EQ(rig_slot(1u, LINK_DRIVER_PWM, 4u, 1u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
    rig.refuse = 0u;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), 0u);
    CHECK_EQ(rig.saves, was.saves + 1u);
    CHECK_EQ(memcmp(rig.saved.slots, s_state.slots, sizeof(rig.saved.slots)),
             0);
}

TEST_CASE(an_output_left_unbound_earlier_refuses_no_other)
{
    rig_shot_t was;

    bench();
    /* GPIO 2 is lost to its output, as after a restart. */
    rig.refuse = (uint64_t)1u << 2;
    hw_apply_only(0u);
    hw_apply();
    CHECK(!rig_bound(2u));
    /* Its pin is free again: a refused write, or a commit, is no trial of it. */
    const uint16_t crc = prepare();

    rig.refuse = (uint64_t)1u << 4;
    rig_shot(&was);
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
    CHECK_EQ(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, crc),
             LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
    rig.refuse = (uint64_t)1u << 2;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), 0u);
    CHECK(rig_bound(4u));
    /* While the supply has its UART every output is judged. */
    s_pd_open = true;
    CHECK_EQ(rig_slot(3u, LINK_DRIVER_PWM, 5u, 3u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_SILICON);
    CHECK(!rig_bound(5u));
    CHECK(rig_bound(4u));
}

TEST_CASE(an_output_that_leaves_the_supply_no_uart_is_refused)
{
    rig_shot_t was;

    bench();
    s_supply_attach = true;                 /* the wiring waits for flash */
    rig_shot(&was);
    rig.uart_refused = true;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_DSHOT, 4u, 2u, 300u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_PD_UART);
    CHECK_SAME(&was);
    rig.uart_refused = false;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_DSHOT, 4u, 2u, 300u), 0u);
    CHECK(rig.uart_tries >= 2u);
    CHECK(!rig.uart_open);                  /* tried, and let go again */
}

TEST_CASE(a_commit_refused_at_its_outputs_puts_the_roles_back)
{
    rig_shot_t was;

    bench();
    CHECK_EQ(rig_put(LINK_PAGE_CHANNELS, 1u, 700u), 0u);
    (void)prepare();
    /* Channel 1 a motor in the same binding: taken first, then undone. */
    CHECK_EQ(rig_put(LINK_PAGE_BIND_CFG, ROLE(1), LINK_CC_ROLE_THROTTLE), 0u);
    const uint16_t crc = rig_get(LINK_PAGE_BIND, LINK_BD_COMMIT);
    rig_shot(&was);
    rig.refuse = (uint64_t)1u << 4;
    CHECK_EQ(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, crc),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_SILICON);
    CHECK_SAME(&was);
    CHECK_EQ(s_outputs.channel[1].command, 700u);
    /* Another CRC than the prepared pages' judges neither. */
    CHECK(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, (uint16_t)(crc ^ 1u)) != 0u);
    CHECK_EQ(WHY(), LINK_BW_PREPARED);
    CHECK_SAME(&was);
    rig.refuse = 0u;
    CHECK_EQ(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, crc), 0u);
    CHECK(rig_bound(4u));
    CHECK_EQ(s_outputs.channel[1].role, OUT_ROLE_THROTTLE);
    CHECK_EQ(s_outputs.channel[1].command, 0u);
    CHECK_EQ(rig.saves, was.saves + 1u);    /* one record for both pages */
}

TEST_CASE(a_port_the_silicon_refuses_keeps_its_pin)
{
    rig_shot_t was;

    bench();
    CHECK(rig_bound(13u));                  /* port 0 */
    rig_shot(&was);
    rig.refuse = (uint64_t)1u << 14;
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_PORT0 + LINK_PG_PIN, 14u),
             LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
    /* A DShot port that takes the room the supply's UART waits for. */
    CHECK_EQ(rig_put(LINK_PAGE_PROG, PORT1(LINK_PG_PIN), 15u), 0u);
    s_supply_attach = true;
    s_supply.regs[LINK_SP_ENABLE] = 1u;
    s_supply.regs[LINK_SP_TX_PIN] = 6u;
    s_supply.regs[LINK_SP_RX_PIN] = 7u;
    reserve_held();
    rig.uart_refused = true;
    rig_shot(&was);
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_FUNC0 + 1u, LINK_PG_FN_DSHOT300),
             LINK_NACK_BAD_VALUE);
    CHECK_SAME(&was);
    rig.uart_refused = false;
    CHECK_EQ(rig_put(LINK_PAGE_PROG, LINK_PG_FUNC0 + 1u, LINK_PG_FN_DSHOT300),
             0u);
    CHECK(rig_bound(15u));
    CHECK_EQ(rig.saves, was.saves + 1u);
}

TEST_CASE(an_outputs_pin_is_no_other_holders)
{
    rig_shot_t was;

    bench();
    rig_shot(&was);
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 13u, 2u, 50u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_PORT);
    CHECK_SAME(&was);
    s_supply.regs[LINK_SP_ENABLE] = 1u;
    s_supply.regs[LINK_SP_TX_PIN] = 4u;
    s_supply.regs[LINK_SP_RX_PIN] = 5u;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_SUPPLY);
    s_supply.regs[LINK_SP_ENABLE] = 0u;
    s_sense.held = (uint64_t)1u << 6;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 6u, 2u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_SENSE);
    s_sense.held = 0u;
    s_tone.cfg[LINK_TN_ENABLE] = 1u;
    s_tone.cfg[LINK_TN_PIN] = 22u;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_DSHOT, 22u, 2u, 300u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_TONE);
    s_tone.cfg[LINK_TN_ENABLE] = 0u;
    /* A driver number no output has. */
    CHECK_EQ(rig_slot(2u, 99u, 4u, 2u, 50u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_VALUE);
    /* An endpoint longer than the frame: 2,000us at 560Hz. */
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 560u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(WHY(), LINK_BW_PULSE);
    CHECK_SAME(&was);
}

TEST_CASE(a_servo_made_a_motor_starts_at_rest_with_its_supply_off)
{
    bench();
    CHECK_EQ(rig_put(LINK_PAGE_CHANNELS, 1u, 700u), 0u);
    unsigned holds = rig.throttle_holds;
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, ROLE(1), LINK_CC_ROLE_THROTTLE), 0u);
    /* The page reads the motor's rest, not the servo's command. */
    CHECK_EQ(rig_get(LINK_PAGE_CHANNELS, 1u), 0u);
    CHECK_EQ(s_outputs.channel[1].command, 0u);
    /* On the servo node the port's supply goes off in this write, not a
     * pass later. */
    CHECK_EQ(rig.throttle_holds, holds + 1u);
    holds = rig.throttle_holds;
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 1u, 50u), 0u);
    CHECK_EQ(rig.throttle_holds, holds + 1u);
    holds = rig.throttle_holds;
    CHECK_EQ(rig_put(LINK_PAGE_PROG, PORT1(LINK_PG_PIN), 15u), 0u);
    CHECK_EQ(rig.throttle_holds, holds + 1u);
}

TEST_CASE(an_esc_session_on_an_output_holds_the_binding)
{
    rig_shot_t was;

    bench();
    const uint16_t crc = prepare();

    s_esc.state = (uint8_t)LINK_ESC_OPEN;
    s_esc.target = 0u;                      /* output 1 */
    CHECK(ports_slot_held());
    rig_shot(&was);
    CHECK_EQ(rig_slot(2u, LINK_DRIVER_PWM, 4u, 2u, 50u), LINK_NACK_BUSY);
    CHECK_EQ(WHY(), LINK_BW_ESC_WIRE);
    CHECK_EQ(rig_put(LINK_PAGE_CHAN_CFG, SLEW(1), 500u), LINK_NACK_BUSY);
    CHECK_EQ(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, crc), LINK_NACK_BUSY);
    /* An ARM kept would drive the moment the session ends. */
    CHECK_EQ(ARM(LINK_ARM_ALL), LINK_NACK_NOT_ARMED);
    CHECK_EQ(rig_get(LINK_PAGE_CONTROL, LINK_CT_ARM), 0u);
    CHECK_EQ(ARM(0u), 0u);
    CHECK_SAME(&was);
    s_esc.state = (uint8_t)LINK_ESC_FREE;
    CHECK_EQ(rig_put(LINK_PAGE_BIND, LINK_BD_COMMIT, crc), 0u);
}

TEST_CASE(an_update_refuses_the_arm_and_takes_the_disarm)
{
    bench();
    rig.update_refuses = true;
    CHECK_EQ(ARM(LINK_ARM_ALL), LINK_NACK_NOT_ARMED);
    CHECK_EQ(rig_get(LINK_PAGE_CONTROL, LINK_CT_ARM), 0u);
    CHECK_EQ(ARM(0u), 0u);
    rig_pass();
    CHECK(!outputs_driving(&s_outputs));
    rig.update_refuses = false;
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
}

TEST_CASE(the_throttle_reaches_the_motors_and_no_servo)
{
    bench();
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    CHECK_EQ(rig_put(LINK_PAGE_CONTROL, LINK_CT_THROTTLE,
                     LINK_THROTTLE_MAX / 2u), 0u);
    CHECK_EQ(s_outputs.channel[0].command, OUT_SPAN / 2u);
    CHECK_EQ(s_outputs.channel[CH_THROTTLE].command, OUT_SPAN / 2u);
    CHECK_EQ(s_outputs.channel[1].command, OUT_SPAN / 2u);  /* its rest */
    CHECK_EQ(rig_put(LINK_PAGE_CONTROL, LINK_CT_THROTTLE, 0u), 0u);
    CHECK_EQ(s_outputs.channel[0].command, 0u);
    CHECK_EQ(s_outputs.channel[1].command, OUT_SPAN / 2u);
}

TEST_CASE(a_channels_frame_keeps_only_its_channels_alive)
{
    bench();
    CHECK_EQ(ARM(LINK_ARM_ALL), 0u);
    rig_pass();
    const uint32_t then = s_outputs.channel[2].last_command_ms;

    for (unsigned i = 0u; i < 20u; ++i) {
        rig_pass();
    }
    CHECK_EQ(rig_put(LINK_PAGE_CHANNELS, 1u, 900u), 0u);
    CHECK_EQ(s_outputs.channel[1].command, 900u);
    CHECK_EQ(s_outputs.channel[1].last_command_ms, s_now_ms);
    CHECK_EQ(s_outputs.channel[2].last_command_ms, then);
    CHECK_EQ(rig_put(LINK_PAGE_CHANNELS_HI, 3u, 800u), 0u);
    CHECK_EQ(s_outputs.channel[LINK_CH_COUNT + 3u].command, 800u);
    CHECK_EQ(s_outputs.channel[LINK_CH_COUNT + 2u].last_command_ms, then);
}

int main(void)
{
    RUN(after_an_arm_in_the_same_pass_no_output_changes);
    RUN(an_arm_of_the_servos_alone_holds_the_motors_too);
    RUN(the_binding_in_force_written_again_is_taken_while_armed);
    RUN(after_a_disarm_an_output_changes_once_the_pins_are_at_rest);
    RUN(a_binding_before_the_arm_is_the_one_that_is_armed);
    RUN(an_output_the_silicon_refuses_leaves_all_as_it_was);
    RUN(an_output_left_unbound_earlier_refuses_no_other);
    RUN(an_output_that_leaves_the_supply_no_uart_is_refused);
    RUN(a_commit_refused_at_its_outputs_puts_the_roles_back);
    RUN(a_port_the_silicon_refuses_keeps_its_pin);
    RUN(an_outputs_pin_is_no_other_holders);
    RUN(a_servo_made_a_motor_starts_at_rest_with_its_supply_off);
    RUN(an_esc_session_on_an_output_holds_the_binding);
    RUN(an_update_refuses_the_arm_and_takes_the_disarm);
    RUN(the_throttle_reaches_the_motors_and_no_servo);
    RUN(a_channels_frame_keeps_only_its_channels_alive);
    return test_summary("iomcu_pages");
}
