/**
 * @file test_servo_ask.c
 * @brief servo_ask.h on its own: the first move's pulse, the change of the
 *        angle round the circle and by axis, what a servo read differs in,
 *        the order of the families, and an ask's 30s over a clock wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "servo_ask.h"
#include "servo_limrun.h"

/** @brief A KST servo as read, its values known. */
static servo_ident_t kst(void)
{
    servo_ident_t i;
    memset(&i, 0, sizeof(i));
    i.known = true;
    i.family = (uint8_t)SERVO_LIMRUN_FAM_KST;
    i.range = true;
    i.value[0] = 120u;
    i.value[1] = 130u;
    i.pulse_dus[0] = 15000u;
    i.pulse_dus[1] = 10000u;
    i.pulse_dus[2] = 20000u;
    return i;
}

/** @brief A classic Hitec servo with a name and a serial number. */
static servo_ident_t hitec(void)
{
    servo_ident_t i;
    memset(&i, 0, sizeof(i));
    i.known = true;
    i.family = (uint8_t)SERVO_LIMRUN_FAM_HITEC_C;
    strcpy(i.model, "HS-5645MG");
    strcpy(i.unit, "1234567");
    return i;
}

TEST_CASE(the_first_move_is_a_fifth_of_the_way_and_100us_at_most)
{
    CHECK_EQ(servo_ask_move_us(1500u, 2000u), 1600u);
    CHECK_EQ(servo_ask_move_us(1500u, 2500u), 1600u);
    CHECK_EQ(servo_ask_move_us(760u, 860u), 780u);
    CHECK_EQ(servo_ask_move_us(1500u, 1500u), 1500u);
    CHECK_EQ(servo_ask_move_us(1500u, 1400u), 1500u);
}

TEST_CASE(the_change_goes_the_short_way_round_on_every_axis)
{
    servo_ask_t a;
    memset(&a, 0, sizeof(a));
    const servo_node_axes_t none = { 0 };
    const servo_node_axes_t from = { .valid = true, .deg = { 179.0f, -178.0f },
                                     .level = true, .g = { 0.1f, 0.2f, 0.9f } };
    const servo_node_axes_t then = { .valid = true, .deg = { -177.0f, 176.0f },
                                     .level = true, .g = { 0.3f, 0.4f, 0.8f } };
    servo_ask_center(&a, 178.0f, &from);
    CHECK(!a.seen.taken);
    CHECK_EQ(a.kind, SERVO_ASK_NONE);
    servo_ask_moved(&a, 1500u, 1600u, -179.0f, &then, 77u);
    CHECK(a.seen.taken && a.seen.axes);
    CHECK_NEAR(a.seen.deg, 3.0f, 0.001f);
    CHECK_NEAR(a.seen.raw_deg[0], 4.0f, 0.001f);
    CHECK_NEAR(a.seen.raw_deg[1], -6.0f, 0.001f);
    CHECK(a.seen.level);
    CHECK_NEAR(a.seen.g[0][1], 0.2f, 0.001f);
    CHECK_NEAR(a.seen.g[1][2], 0.8f, 0.001f);
    CHECK_EQ(a.seen.from_us, 1500u);
    CHECK_EQ(a.seen.to_us, 1600u);
    CHECK_EQ(a.kind, SERVO_ASK_MOVE);
    CHECK_EQ(a.from_ms, 77u);
    /* The axes at one end of the move alone give no change. */
    memset(&a, 0, sizeof(a));
    servo_ask_center(&a, 0.0f, &none);
    servo_ask_moved(&a, 1500u, 1600u, 5.0f, &then, 0u);
    CHECK(a.seen.taken && !a.seen.axes);
    CHECK_NEAR(a.seen.raw_deg[0], 0.0f, 0.001f);
}

/* The run changes to the node's other axis while the first move waits: the
 * change and the zero are that axis' own, with the sign. */
TEST_CASE(the_first_move_turns_to_the_other_axis)
{
    const servo_node_axes_t at = { .valid = true, .deg = { 3.0f, -7.0f } };
    const servo_node_axes_t to = { .valid = true, .deg = { 3.1f, 2.0f } };
    for (int neg = 0; neg < 2; ++neg) {
        servo_ask_t a;
        memset(&a, 0, sizeof(a));
        float zero = 99.0f;
        servo_ask_center(&a, 5.0f, &at);
        CHECK(!servo_ask_turn(&a, 1u, false, &zero));   /* none waits yet */
        servo_ask_moved(&a, 1500u, 1600u, 5.1f, &to, 1u);
        CHECK(!servo_ask_turn(&a, 2u, false, &zero));
        CHECK_NEAR(a.deg0, 5.0f, 0.001f);
        CHECK(servo_ask_turn(&a, 1u, neg == 1, &zero));
        CHECK_NEAR(zero, neg == 1 ? 7.0f : -7.0f, 0.001f);
        CHECK_NEAR(a.deg0, 0.0f, 0.001f);
        CHECK_NEAR(a.seen.deg, neg == 1 ? -9.0f : 9.0f, 0.001f);
    }
    /* Too steep at either end, or without the axes: not that one. */
    for (int end = 0; end < 3; ++end) {
        servo_ask_t a;
        memset(&a, 0, sizeof(a));
        float zero = 99.0f;
        servo_node_axes_t from = at, then = to;
        from.valid = then.valid = end != 2;
        from.steep = end == 0 ? SERVO_NODE_STEEP_Y : 0u;
        then.steep = end == 1 ? SERVO_NODE_STEEP_Y : 0u;
        servo_ask_center(&a, 5.0f, &from);
        servo_ask_moved(&a, 1500u, 1600u, 5.1f, &then, 1u);
        CHECK_EQ(a.seen.steep, end == 2 ? 0u : SERVO_NODE_STEEP_Y);
        CHECK(!servo_ask_turn(&a, 1u, false, &zero));
        CHECK_NEAR(zero, 99.0f, 0.001f);
        CHECK_EQ(servo_ask_turn(&a, 0u, false, &zero), end != 2);
    }
}

TEST_CASE(what_a_servo_differs_in_is_named)
{
    servo_ident_t want = kst(), is = kst();
    CHECK_EQ(servo_ident_diff("", &want, &is), 0u);
    is.value[1] = 131u;
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_RANGE);
    is = kst();
    is.pulse_dus[2] = 20008u;
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_RANGE);
    is = kst();
    is.reversion = true;
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_RANGE);
    /* The drive setting alone: another servo.  Not told, nothing. */
    is = kst();
    want.drive = 1u;
    CHECK_EQ(servo_ident_diff("", &want, &is), 0u);
    is.drive = 2u;
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_MODEL);
    want.drive = 2u;
    CHECK_EQ(servo_ident_diff("", &want, &is), 0u);
    is.reversion = true;
    want.range = false;                     /* no values to hold it to */
    CHECK_EQ(servo_ident_diff("", &want, &is), 0u);
    /* Hitec: name and serial number, each where both tell it. */
    want = hitec();
    is = hitec();
    CHECK_EQ(servo_ident_diff("", &want, &is), 0u);
    strcpy(is.unit, "7654321");
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_ID);
    is.unit[0] = '\0';
    CHECK_EQ(servo_ident_diff("", &want, &is), 0u);
    strcpy(is.model, "HS-7955TG");
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_MODEL);
    is = kst();
    CHECK_EQ(servo_ident_diff("", &want, &is), SERVO_DIFF_MODEL);
}

TEST_CASE(the_labels_maker_is_held_against_the_servo)
{
    servo_ident_t want;
    memset(&want, 0, sizeof(want));
    const servo_ident_t k = kst(), h = hitec();
    static const struct {
        const char *id;     /* the label            */
        uint8_t k, h;       /* a KST, a Hitec servo */
    } t[] = {
        { "KST_X10-0000A", 0u, SERVO_DIFF_MODEL },
        { "KST X10-0000A", 0u, SERVO_DIFF_MODEL },
        { "CHASERVO DS06-00001", 0u, SERVO_DIFF_MODEL },
        { "HITEC_D485HW-00001", SERVO_DIFF_MODEL, 0u },
        { "KSTAR-00001", 0u, 0u },          /* another word */
        { "FLAP LEFT-00001", 0u, 0u },
        { "", 0u, 0u },
    };
    for (size_t i = 0; i < sizeof(t) / sizeof(t[0]); ++i) {
        CHECK_EQ(servo_ident_diff(t[i].id, &want, &k), t[i].k);
        CHECK_EQ(servo_ident_diff(t[i].id, &want, &h), t[i].h);
    }
    CHECK_EQ(servo_ident_diff("KST-00001", &want, &want), 0u);
}

TEST_CASE(the_labels_maker_is_tried_first)
{
    uint8_t o[3];
    servo_ident_order("KST_X10-0000A", o);
    CHECK(o[0] == SERVO_LIMRUN_FAM_KST && o[1] == SERVO_LIMRUN_FAM_HITEC_D
          && o[2] == SERVO_LIMRUN_FAM_HITEC_C);
    servo_ident_order("", o);
    CHECK_EQ(o[0], SERVO_LIMRUN_FAM_KST);
    servo_ident_order("HITEC D485HW-00001", o);
    CHECK(o[0] == SERVO_LIMRUN_FAM_HITEC_D && o[1] == SERVO_LIMRUN_FAM_HITEC_C
          && o[2] == SERVO_LIMRUN_FAM_KST);
}

TEST_CASE(a_label_without_a_maker_is_known_as_such)
{
    CHECK(servo_ident_named("KST_X10-0000A"));
    CHECK(servo_ident_named("CHASERVO_LV06-00001"));
    CHECK(servo_ident_named("HITEC D485HW-00001"));
    CHECK(!servo_ident_named("ACME-00001"));
    CHECK(!servo_ident_named(""));
}

TEST_CASE(an_ask_is_late_after_30s_over_a_clock_wrap)
{
    servo_ask_t a;
    memset(&a, 0, sizeof(a));
    CHECK(!servo_ask_late(&a, 1000000u));
    servo_ask_cfg_t c;
    memset(&c, 0, sizeof(c));
    servo_ident_t is = hitec();
    const uint32_t at = 0u - 100u;
    CHECK(!servo_ask_servo(&a, &c, "KST-00001", &is, at));  /* not asked */
    CHECK_STR_EQ(a.is.model, "HS-5645MG");
    c.compare = true;
    CHECK(!servo_ask_servo(&a, &c, "HITEC-00001", &is, at));
    CHECK_EQ(a.kind, SERVO_ASK_NONE);
    CHECK(servo_ask_servo(&a, &c, "KST-00001", &is, at));
    CHECK_EQ(a.kind, SERVO_ASK_SERVO);
    CHECK_EQ(a.diff, SERVO_DIFF_MODEL);
    CHECK(!servo_ask_late(&a, at + SERVO_ASK_MS - 1u));
    CHECK(servo_ask_late(&a, at + SERVO_ASK_MS));
}

int main(void)
{
    RUN(the_first_move_is_a_fifth_of_the_way_and_100us_at_most);
    RUN(the_change_goes_the_short_way_round_on_every_axis);
    RUN(the_first_move_turns_to_the_other_axis);
    RUN(what_a_servo_differs_in_is_named);
    RUN(the_labels_maker_is_held_against_the_servo);
    RUN(the_labels_maker_is_tried_first);
    RUN(a_label_without_a_maker_is_known_as_such);
    RUN(an_ask_is_late_after_30s_over_a_clock_wrap);
    return test_summary("servo_ask");
}
