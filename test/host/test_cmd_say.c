/**
 * @file
 * @brief The band's words for an ON or an ARM the control task did not take:
 *        every cause that has no other alert names itself and the way out,
 *        an error's alert is never replaced, and what is no ARM says nothing.
 *
 * The verdicts come from cmd_judge(), as in panel_arm.c and panel_supply.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "cmd_say.h"

/** @brief The text for an ON as cmd_on_judge() judges it. */
static ui_text_id_t on_says(const cmd_on_t *c, bool prog5v)
{
    return cmd_say_on(cmd_on_judge(c), c, prog5v, false);
}

/** @brief The text for an ARM judged before the drain, and after it when it
 *         got that far. */
static ui_text_id_t arm_says(const cmd_facts_t *f, const cmd_after_t *after)
{
    const cmd_verdict_t v = cmd_judge(f, NULL);
    return v == CMD_PUMP ? cmd_say_arm(cmd_judge(f, after), f, after)
                         : cmd_say_arm(v, f, NULL);
}

TEST_CASE(an_on_names_what_overtook_it)
{
    cmd_on_t c = { 0 };
    CHECK_EQ(on_says(&c, false), TX_COUNT);
    c.now.offs = 1u;
    CHECK_EQ(on_says(&c, false), TX_ALERT_ON_AFTER_OFF);
    CHECK_EQ(on_says(&c, true), TX_ALERT_P5_AFTER_OFF);
    c.now.edits = 1u;
    CHECK_EQ(on_says(&c, false), TX_ALERT_ON_AFTER_EDIT);
    c.now.resets = 1u;
    CHECK_EQ(on_says(&c, false), TX_ALERT_ON_AFTER_STOP);
    c.now.resets = 0u;
    c.now.stops = 1u;
    c.now.pressed = 1u;
    CHECK_EQ(on_says(&c, true), TX_ALERT_ON_AFTER_STOP);
    /* The bench's own stop has raised its own alert. */
    c.now.pressed = 0u;
    CHECK_EQ(on_says(&c, true), TX_COUNT);
    c.now.pressed = 1u;
    /* The error's own alert stands in the band. */
    c.now.errors = 1u;
    CHECK_EQ(on_says(&c, false), TX_COUNT);
}

TEST_CASE(an_on_under_a_port_or_across_a_lost_touch_says_so)
{
    cmd_on_t c = { .touch = { .now_gen = 1u } };
    CHECK_EQ(on_says(&c, false), TX_ALERT_TOUCH_SWITCH_ON);
    CHECK_EQ(on_says(&c, true), TX_ALERT_P5_TOUCH);
    c.port = true;
    CHECK_EQ(on_says(&c, false), TX_SUP_HELD_REFUSED);
    CHECK_EQ(on_says(&c, true), TX_ALERT_P5_HELD);
    CHECK_EQ(cmd_say_on(cmd_on_judge(&c), &c, false, true),
             TX_SUP_HELD_REFUSED_ESC);
    /* The session an error ended: the error's alert stands. */
    c.now.errors = 1u;
    CHECK_EQ(on_says(&c, false), TX_COUNT);
    CHECK_EQ(on_says(&c, true), TX_COUNT);
    c.now.errors = 0u;
    /* So does the bench's own stop's; a pressed STOP leaves the port's. */
    c.now.stops = 1u;
    CHECK_EQ(on_says(&c, false), TX_COUNT);
    CHECK_EQ(on_says(&c, true), TX_COUNT);
    c.now.pressed = 1u;
    CHECK_EQ(on_says(&c, false), TX_SUP_HELD_REFUSED);
    CHECK_EQ(on_says(&c, true), TX_ALERT_P5_HELD);
    /* What panel_supply.c words itself has no text here. */
    c.held = true;
    CHECK_EQ(on_says(&c, false), TX_COUNT);
    CHECK_EQ(cmd_say_on(CMD_ON_STALE, NULL, false, false), TX_COUNT);
}

TEST_CASE(an_arm_names_what_overtook_it_before_the_drain_and_in_it)
{
    static const cmd_kind_t k_arms[] = { CMD_KIND_ARM_MOTOR,
                                         CMD_KIND_ARM_SERVO,
                                         CMD_KIND_ARM_BANK };
    static const struct {
        cmd_counts_t now;
        ui_text_id_t say;
    } k_cases[] = {
        { { .stops = 1u, .pressed = 1u }, TX_ALERT_ARM_AFTER_STOP },
        /* The bench's own: the link, a refused ARM write, a stalled loop. */
        { { .stops = 1u }, TX_COUNT },
        { { .stops = 2u, .pressed = 1u }, TX_ALERT_ARM_AFTER_STOP },
        { { .resets = 1u }, TX_ALERT_ARM_AFTER_STOP },
        { { .lets_go = 1u }, TX_ALERT_ARM_AFTER_DISARM },
        { { .stops = 1u, .pressed = 1u, .lets_go = 1u },
          TX_ALERT_ARM_AFTER_STOP },
        { { .stops = 1u, .lets_go = 1u }, TX_COUNT },
        { { .errors = 1u, .stops = 1u }, TX_COUNT },
    };
    for (size_t k = 0u; k < sizeof(k_arms) / sizeof(k_arms[0]); ++k) {
        for (size_t i = 0u; i < sizeof(k_cases) / sizeof(k_cases[0]); ++i) {
            cmd_facts_t f = { .kind = k_arms[k], .pass_ok = true };
            const cmd_after_t after = { .now = k_cases[i].now };
            CHECK_EQ(arm_says(&f, &after), k_cases[i].say);
            f.now = k_cases[i].now;
            CHECK_EQ(arm_says(&f, NULL), k_cases[i].say);
        }
    }
}

TEST_CASE(a_stop_that_stands_asks_for_its_reset_first)
{
    cmd_facts_t f = { .kind = CMD_KIND_ARM_MOTOR, .held = true,
                      .now = { .stops = 1u, .pressed = 1u } };
    CHECK_EQ(arm_says(&f, NULL), TX_ALERT_STOP_HELD);
    /* Pressed in the drain: the bench after it says so. */
    f = (cmd_facts_t){ .kind = CMD_KIND_ARM_MOTOR };
    cmd_after_t after = { .now = { .stops = 1u, .pressed = 1u },
                          .held = true };
    CHECK_EQ(arm_says(&f, &after), TX_ALERT_STOP_HELD);
    after.held = false;             /* and its reset done in it as well */
    after.now.resets = 1u;
    CHECK_EQ(arm_says(&f, &after), TX_ALERT_ARM_AFTER_STOP);
}

TEST_CASE(an_arm_across_a_lost_touch_or_ended_by_receiver_says_so)
{
    const cmd_facts_t f = { .kind = CMD_KIND_ARM_BANK, .pass_ok = true };
    cmd_after_t after = { .cancelled = true };
    CHECK_EQ(arm_says(&f, &after), TX_ALERT_ARM_CANCELLED);
    after.touch.now_gen = 1u;
    CHECK_EQ(arm_says(&f, &after), TX_ALERT_TOUCH_LOST_ARMING);
    after = (cmd_after_t){ 0 };
    CHECK_EQ(arm_says(&f, &after), TX_COUNT);
}

TEST_CASE(what_is_no_arm_says_nothing)
{
    const cmd_facts_t f = { .kind = CMD_KIND_DRIVE, .now = { .stops = 1u } };
    CHECK_EQ(cmd_judge(&f, NULL), CMD_STALE);
    CHECK_EQ(arm_says(&f, NULL), TX_COUNT);
    CHECK_EQ(cmd_say_arm(CMD_STALE, NULL, NULL), TX_COUNT);
}

int main(void)
{
    RUN(an_on_names_what_overtook_it);
    RUN(an_on_under_a_port_or_across_a_lost_touch_says_so);
    RUN(an_arm_names_what_overtook_it_before_the_drain_and_in_it);
    RUN(a_stop_that_stands_asks_for_its_reset_first);
    RUN(an_arm_across_a_lost_touch_or_ended_by_receiver_says_so);
    RUN(what_is_no_arm_says_nothing);
    return test_summary("cmd_say");
}
