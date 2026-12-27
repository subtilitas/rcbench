/**
 * @file
 * @brief An output the receiver pass-through feeds is no output SERVO arms: the
 *         receiver is its only writer.
 *
 * Every SERVO mode with an ARM or a start goes through one gate
 * (servo_arm_refusal(), read by post() of an ARM, svs_arm_locked() and the
 * READY cards), and an ARM held when the receiver starts to feed ends with the
 * bench disarmed.
 *
 *
 * Cases:
 * - every_servo_mode_with_an_arm_is_listed_and_refused_with_a_fed_target
 * - a_two_second_hold_of_each_mode_arms_nothing_under_a_fed_target
 * - the_gate_is_one_text_for_every_mode_and_follows_the_feed
 * - a_receiver_that_starts_to_feed_under_an_armed_run_disarms_it
 * - the_receivers_arm_is_refused_while_a_servo_run_holds_the_role
 * - the_receivers_arm_is_refused_from_the_servo_ask_until_its_end_in_every_footer_mode
 * - the_receivers_arm_is_refused_while_an_auto_run_is_under_way
 * - a_bench_the_receiver_armed_stays_armed_under_the_servo_screen
 * - a_profile_changed_in_safe_leaves_the_receivers_arm_no_servo_command
 * - a_pass_through_not_known_to_be_off_blocks_every_servo_arm
 * - the_unfed_target_arms_as_before
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"

#include "link_pages_rx.h"
#include "rx_pass_map.h"
#include "servo_node_target.h"

bool svs_arm_locked(void);
void post(servo_cmd_kind_t kind, uint16_t us);
void reissue(void);

/** @brief @p s, or "(null)": a check that fails prints, not crashes. */
static const char *nn(const char *s)
{
    return s != NULL ? s : "(null)";
}

/** @brief ARM in the footer held for @p ms, then lifted. */
static void arm_hold(uint32_t ms)
{
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_DOWN, 1);
    ra_ms(ms);
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_UP, 1);
}

/** @brief A tap on ARM or DISARM. */
static void arm_tap(uint8_t id)
{
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_DOWN, id);
    ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_UP, id);
}

/** @brief How a SERVO mode meets the gate. */
typedef enum {
    GATE_ARM,   /**< an ARM (and a start) on the output: the gate stands */
    GATE_NONE,  /**< a programmer: a session on a port, no ARM, no start */
} gate_kind_t;

/** @brief Every servo_fn_t after the hub, and how it meets the gate.  A
 *         mode added to servo_fn_t and not listed fails the first case. */
static const struct {
    servo_fn_t  fn;
    gate_kind_t kind;
} k_modes[] = {
    { SERVO_FN_LIVE,   GATE_ARM  },
    { SERVO_FN_SWEEP,  GATE_ARM  },
    { SERVO_FN_TEST,   GATE_ARM  },
    { SERVO_FN_LIMRUN, GATE_ARM  },
    { SERVO_FN_RUDDER, GATE_ARM  },
    { SERVO_FN_RAUTO,  GATE_ARM  },
    { SERVO_FN_KST,    GATE_NONE },
    { SERVO_FN_HITEC,  GATE_NONE },
};

/** @brief The report with output 3 (bank channel 2) fed, or none. */
static void feed(bool fed)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.enabled = fed;
    f.state = fed ? (uint8_t)LINK_RXP_LIVE : (uint8_t)LINK_RXP_OFF;
    f.fed = fed ? 0x0004u : 0u;
    rxp_ui_feed(&f);
}

/** @brief The bench SAFE on the PD mini rig, on @p fn, the target OUTPUTS. */
static void setup(servo_fn_t fn)
{
    feed(false);
    settings_set(SET_SERVO_TARGET, 0.0f);
    ra_setup(true, true);
    ra.armed = false;
    servo_screen_set_armed(false);
    g_rig.sup_on = true;
    ra_pd_reading(true);
    go(fn);
    ra_ms(100u);
}

/** @brief The first refusal of mode @p fn's own *_hold_blocked(). */
static const char *own_gate(servo_fn_t fn)
{
    switch (fn) {
    case SERVO_FN_TEST:   return test_hold_blocked(NULL);
    case SERVO_FN_LIMRUN: return lim_hold_blocked(NULL);
    case SERVO_FN_RAUTO:  return rauto_hold_blocked(NULL);
    default:              return drive_hold_blocked(NULL);
    }
}

TEST_CASE(every_servo_mode_with_an_arm_is_listed_and_refused_with_a_fed_target)
{
    char buf[160];
    const char *want = NULL;

    /* A mode of servo_fn_t is in the table, or the table is stale. */
    for (unsigned fn = (unsigned)SERVO_FN_HUB + 1u; fn < (unsigned)SERVO_FN_COUNT;
         ++fn) {
        unsigned found = 0u;

        for (size_t i = 0u; i < sizeof(k_modes) / sizeof(k_modes[0]); ++i) {
            found += (unsigned)k_modes[i].fn == fn;
        }
        CHECK_EQ(found, 1u);
    }
    for (size_t i = 0u; i < sizeof(k_modes) / sizeof(k_modes[0]); ++i) {
        if (k_modes[i].kind != GATE_ARM) {
            continue;
        }
        setup(k_modes[i].fn);
        feed(true);
        want = rxp_servo_refusal();
        CHECK(want != NULL);
        /* The mode's own gate, the shared one and the ARM lock name it. */
        CHECK_STR_EQ(nn(own_gate(k_modes[i].fn)), nn(want));
        CHECK_STR_EQ(nn(servo_arm_refusal()), nn(want));
        CHECK(svs_arm_locked());
        /* The READY card of the mode shows it as the band's refusal. */
        CHECK(ready_refusal(buf, sizeof(buf)) != NULL);
        CHECK(strstr(buf, "OUT03") != NULL || strstr(buf, "GPIO") != NULL
              || strstr(buf, "PWM") != NULL);
        if (k_modes[i].fn != SERVO_FN_LIVE && k_modes[i].fn != SERVO_FN_SWEEP
            && k_modes[i].fn != SERVO_FN_RUDDER) {
            CHECK(ready_shown());
        }
        feed(false);
        CHECK(servo_arm_refusal() == NULL);
        if (own_gate(k_modes[i].fn) != NULL) {
            CHECK(strstr(own_gate(k_modes[i].fn), "pass-through") == NULL);
        }
    }
}

TEST_CASE(a_two_second_hold_of_each_mode_arms_nothing_under_a_fed_target)
{
    for (size_t i = 0u; i < sizeof(k_modes) / sizeof(k_modes[0]); ++i) {
        if (k_modes[i].kind != GATE_ARM) {
            continue;
        }
        setup(k_modes[i].fn);
        feed(true);
        ra_ms(50u);
        ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_DOWN, 1);
        ra_ms(2300u);
        ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_UP, 1);
        ra_ms(1500u);
        CHECK_EQ(ra.arms, 0u);
        CHECK(!ra.armed);
        CHECK(!svs_seq_busy());
        /* A tap on the ARM row does not arm either. */
        arm_tap(2);
        ra_ms(300u);
        CHECK_EQ(ra.arms, 0u);
        /* The post of an ARM is refused whoever asks. */
        post(SERVO_CMD_ARM, 0);
        ra_ms(300u);
        CHECK_EQ(ra.arms, 0u);
        feed(false);
    }
}

TEST_CASE(the_gate_is_one_text_for_every_mode_and_follows_the_feed)
{
    setup(SERVO_FN_LIVE);
    CHECK(servo_arm_refusal() == NULL);
    feed(true);
    const char *t = servo_arm_refusal();
    CHECK(t != NULL);
    CHECK(strstr(t, "driven by the receiver pass-through") != NULL);
    ui_text_set_language(UI_LANG_DE);
    CHECK(strstr(servo_arm_refusal(), "Empfängerdurchleitung") != NULL);
    ui_text_set_language(UI_LANG_EN);
    /* Off, or another target: no refusal. */
    {
        rx_pass_feed_t f;

        memset(&f, 0, sizeof(f));
        f.up = true;
        f.has_page = true;
        f.fed = 0x0004u;                       /* fed, but not enabled */
        rxp_ui_feed(&f);
        CHECK(servo_arm_refusal() == NULL);
        feed(true);
        /* A PROG port as the target: the surface role is armed bank-wide,
         * so the same refusal with the same text. */
        settings_set(SET_SERVO_TARGET, 1.0f);
        CHECK(servo_arm_refusal() != NULL);
        CHECK(strstr(servo_arm_refusal(), "driven by the receiver pass-through")
              != NULL);
        settings_set(SET_SERVO_TARGET, 0.0f);
    }
    feed(false);
}

TEST_CASE(a_receiver_that_starts_to_feed_under_an_armed_run_disarms_it)
{
    setup(SERVO_FN_LIVE);
    arm_hold(2300u);
    ra_ms(1500u);
    CHECK(ra.armed);
    const unsigned d0 = ra.disarms;
    feed(true);                                /* cannot happen in SAFE only */
    ra_ms(300u);
    CHECK(ra.disarms > d0);
    CHECK(!ra.armed);
    CHECK(ui_router_alert() != NULL);
    CHECK(strstr(ui_router_alert(), "driven by the receiver pass-through") != NULL);
    feed(false);
}

TEST_CASE(the_receivers_arm_is_refused_while_a_servo_run_holds_the_role)
{
    servo_cmd_t c;

    setup(SERVO_FN_LIVE);
    CHECK(!servo_screen_holds_surface_role());
    arm_hold(2300u);
    ra_ms(1500u);
    CHECK(ra.armed);
    CHECK(servo_screen_holds_surface_role());
    CHECK(!servo_screen_rx_post(SERVO_CMD_ARM, 77u));
    CHECK(!servo_screen_rx_take(&c));
    CHECK(servo_screen_rx_post(SERVO_CMD_DISARM, 0u));   /* a DISARM always */
    CHECK(servo_screen_rx_take(&c));
    arm_tap(2);                                          /* SERVO disarms */
    ra_ms(300u);
    CHECK(!ra.armed);
    CHECK(!servo_screen_holds_surface_role());
    CHECK(servo_screen_rx_post(SERVO_CMD_ARM, 78u));
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
    CHECK_EQ(c.ask, 78u);
}

/* From the 2s hold's lift to the landing the ask itself holds the role, and
 * so does the bench armed by it, in each mode the footer arms. */
TEST_CASE(the_receivers_arm_is_refused_from_the_servo_ask_until_its_end_in_every_footer_mode)
{
    servo_cmd_t c;

    for (size_t i = 0u; i < sizeof(k_modes) / sizeof(k_modes[0]); ++i) {
        if (k_modes[i].fn != SERVO_FN_LIVE && k_modes[i].fn != SERVO_FN_SWEEP
            && k_modes[i].fn != SERVO_FN_RUDDER) {
            continue;                   /* the others arm with their start */
        }
        setup(k_modes[i].fn);
        CHECK(!servo_screen_holds_surface_role());
        ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_DOWN, 1);
        ra_ms(2300u);
        ev(SV_ARM_X, SV_FOOT_Y, TOUCH_EVENT_UP, 1);
        CHECK(servo_screen_holds_surface_role());        /* asked, not landed */
        CHECK(!servo_screen_rx_post(SERVO_CMD_ARM, 90u));
        for (unsigned t = 0u; t < 40u && !ra.armed; ++t) {
            ra_ms(50u);
            CHECK(servo_screen_holds_surface_role());
        }
        ra_ms(1500u);
        CHECK(servo_screen_holds_surface_role());        /* armed by SERVO */
        CHECK(!servo_screen_rx_post(SERVO_CMD_ARM, 91u));
        CHECK(!servo_screen_rx_take(&c));
        arm_tap(2);                                      /* SERVO disarms */
        ra_ms(1500u);
    }
}

/* RUDDER AUTO holds the role from its start to its end. */
TEST_CASE(the_receivers_arm_is_refused_while_an_auto_run_is_under_way)
{
    servo_cmd_t c;

    ra_setup(true, true);
    CHECK(!servo_screen_holds_surface_role());
    ra_hold_start();
    CHECK(servo_screen_rauto_running());
    CHECK(servo_screen_holds_surface_role());
    CHECK(!servo_screen_rx_post(SERVO_CMD_ARM, 92u));
    CHECK(!servo_screen_rx_take(&c));
    CHECK(!servo_screen_rx_take(NULL));
    /* Only an ARM or a DISARM is the receiver's to post. */
    CHECK(!servo_screen_rx_post(SERVO_CMD_POSITION, 0u));
    CHECK(!servo_screen_rx_post(SERVO_CMD_RELEASE, 0u));
    CHECK(!servo_screen_rx_post(SERVO_CMD_NONE, 0u));
    CHECK(servo_screen_rx_post(SERVO_CMD_DISARM, 0u));
    ra_run_out();
    CHECK(!servo_screen_rauto_running());
}

TEST_CASE(a_bench_the_receiver_armed_stays_armed_under_the_servo_screen)
{
    servo_cmd_t c;

    setup(SERVO_FN_LIVE);
    feed(true);
    CHECK(servo_screen_rx_post(SERVO_CMD_ARM, 79u));
    CHECK(servo_screen_rx_take(&c));
    servo_screen_set_armed(true);              /* as the panel reports it */
    const unsigned d0 = ra.disarms;
    ra_ms(500u);
    CHECK_EQ(ra.disarms, d0);                  /* not SERVO's ARM: not ended */
    /* SERVO still takes no ARM of its own on it. */
    CHECK(servo_arm_refusal() != NULL);
    servo_screen_set_armed(false);
    feed(false);
}

TEST_CASE(a_profile_changed_in_safe_leaves_the_receivers_arm_no_servo_command)
{
    servo_cmd_t c;
    unsigned n = 0u;

    setup(SERVO_FN_LIVE);
    settings_set(SET_SERVO_TARGET, 1.0f);      /* a programming port */
    reissue();                                 /* the profile changed in SAFE */
    feed(true);
    CHECK(servo_screen_rx_post(SERVO_CMD_ARM, 81u));
    CHECK(servo_screen_rx_take(&c));
    CHECK(c.bank);
    servo_screen_set_armed(true);              /* the RECEIVER's ARM landed */
    while (servo_screen_take(&c)) {
        ++n;                                   /* the stored target's commands */
    }
    CHECK_EQ(n, 0u);
    /* A profile change on the armed bench restates nothing either. */
    reissue();
    while (servo_screen_take(&c)) {
        ++n;
    }
    CHECK_EQ(n, 0u);
    servo_screen_set_armed(false);
    feed(false);
    settings_set(SET_SERVO_TARGET, 0.0f);
}

TEST_CASE(a_pass_through_not_known_to_be_off_blocks_every_servo_arm)
{
    rx_pass_feed_t f;

    setup(SERVO_FN_LIVE);
    /* ENABLE 1 with a mapped channel, then three status reads lost: the feed
     * shows nothing enabled, and says the state is unconfirmed. */
    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = false;
    f.unconfirmed = true;
    rxp_ui_feed(&f);
    CHECK(servo_arm_refusal() != NULL);
    CHECK_STR_EQ(nn(servo_arm_refusal()), TR(RXP_SERVO_UNCONFIRMED));
    CHECK(svs_arm_locked());
    arm_hold(2300u);
    ra_ms(1500u);
    CHECK(!ra.armed);                          /* the hold arms nothing */
    CHECK_EQ(ra.arms, 0u);
    /* A read confirms ENABLE 0: SERVO arms again. */
    feed(false);
    CHECK(servo_arm_refusal() == NULL);
    CHECK(!svs_arm_locked());
}

TEST_CASE(the_unfed_target_arms_as_before)
{
    setup(SERVO_FN_LIVE);
    arm_hold(2300u);
    ra_ms(1500u);
    CHECK(ra.armed);
    CHECK_EQ(ra.arms, 1u);
    feed(false);
    ra_ms(300u);
    CHECK(ra.armed);
}

int main(void)
{
    RUN(every_servo_mode_with_an_arm_is_listed_and_refused_with_a_fed_target);
    RUN(a_two_second_hold_of_each_mode_arms_nothing_under_a_fed_target);
    RUN(the_gate_is_one_text_for_every_mode_and_follows_the_feed);
    RUN(a_receiver_that_starts_to_feed_under_an_armed_run_disarms_it);
    RUN(the_receivers_arm_is_refused_while_a_servo_run_holds_the_role);
    RUN(the_receivers_arm_is_refused_from_the_servo_ask_until_its_end_in_every_footer_mode);
    RUN(the_receivers_arm_is_refused_while_an_auto_run_is_under_way);
    RUN(a_bench_the_receiver_armed_stays_armed_under_the_servo_screen);
    RUN(a_profile_changed_in_safe_leaves_the_receivers_arm_no_servo_command);
    RUN(a_pass_through_not_known_to_be_off_blocks_every_servo_arm);
    RUN(the_unfed_target_arms_as_before);
    return test_summary("servo_fed_gate");
}
