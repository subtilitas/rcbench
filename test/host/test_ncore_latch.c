/**
 * @file
 * @brief The power of a node board with a latch (shared/ncore/ncore_latch.c):
 *         the Waveshare 1.85 in its power and its angle role.
 *
 * The failures this is about: the key that switched the board on read as
 * a hold to switch it off, a board on its cell that never cuts off at
 * 3.30V, a cutoff on the first low reading, a linked node that switches
 * itself off when idle, a board on USB that "switched off" and shows
 * nothing, and an OFF that a board without touch can never reach.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "dialknob.h"
#include "ncore_latch.h"

#include <stdint.h>
#include <string.h>

/** The rig: the state, the values, the inputs and the last output. */
typedef struct {
    ncore_latch_t     l;
    ncore_latch_cfg_t cfg;
    ncore_latch_in_t  in;
    ncore_latch_out_t out;
    unsigned          releases;  /* steps that asked for the release */
    unsigned          ends;      /* steps that asked to end the link */
    unsigned          restarts;  /* steps that asked for a restart */
    unsigned          unbinds;   /* steps that asked to unbind */
    unsigned          steps;     /* steps since rig_init() */
} rig_t;

/** A rig at 1,000ms with a full cell, the key up, the given values. */
static void rig_init(rig_t *r, uint8_t auto_off_min, uint8_t dim_s,
                     bool touch)
{
    memset(r, 0, sizeof *r);
    ncore_latch_cfg(&r->cfg, auto_off_min, dim_s, touch);
    r->in.now_ms = 1000u;
    r->in.bat_mv = 4000u;
    ncore_latch_init(&r->l, r->in.now_ms);
}

/** One step NCORE_LATCH_STEP_MS later; a new reading every 1,000ms
 *  (every 50th step), wherever the clock stands. */
static void step(rig_t *r)
{
    r->in.now_ms += NCORE_LATCH_STEP_MS;
    r->in.bat_new = ++r->steps % (1000u / NCORE_LATCH_STEP_MS) == 0u;
    ncore_latch_step(&r->l, &r->cfg, &r->in, &r->out);
    r->releases += r->out.release ? 1u : 0u;
    r->ends += r->out.end_link ? 1u : 0u;
    r->restarts += r->out.restart ? 1u : 0u;
    r->unbinds += r->out.unbind ? 1u : 0u;
    r->in.turns = 0;
    r->in.touch = false;
    r->in.off = false;
    r->in.pick = NCORE_PICK_NONE;
}

/** Steps for @p ms. */
static void run(rig_t *r, uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += NCORE_LATCH_STEP_MS) {
        step(r);
    }
}

/** The key down for @p ms, then up for one step. */
static void press(rig_t *r, uint32_t ms)
{
    r->in.key = true;
    run(r, ms);
    r->in.key = false;
    step(r);
}

TEST_CASE(the_settings_take_their_values_only)
{
    CHECK(ncore_auto_off_ok(0u));
    CHECK(ncore_auto_off_ok(5u));
    CHECK(ncore_auto_off_ok(10u));
    CHECK(ncore_auto_off_ok(30u));
    CHECK(!ncore_auto_off_ok(1u));
    CHECK(!ncore_auto_off_ok(60u));
    CHECK(ncore_dim_ok(0u));
    CHECK(ncore_dim_ok(10u));
    CHECK(ncore_dim_ok(30u));
    CHECK(ncore_dim_ok(60u));
    CHECK(!ncore_dim_ok(20u));
    ncore_latch_cfg_t c;
    ncore_latch_cfg(&c, 10u, 30u, false);
    CHECK_EQ(c.auto_off_ms, 600000u);
    CHECK_EQ(c.dim_ms, 30000u);
    CHECK_EQ(c.full_pct, 100u);
    CHECK_EQ(c.dim_pct, 30u);
    CHECK(!c.touch);
    ncore_latch_cfg(&c, 7u, 20u, true);   /* not a choice: the default */
    CHECK_EQ(c.auto_off_ms, NCORE_AUTO_OFF_MIN_DEFAULT * 60000u);
    CHECK_EQ(c.dim_ms, NCORE_DIM_S_DEFAULT * 1000u);
    CHECK(c.touch);
    ncore_latch_cfg(&c, 0u, 0u, false);
    CHECK_EQ(c.auto_off_ms, 0u);
    CHECK_EQ(c.dim_ms, 0u);
}

TEST_CASE(the_key_that_switched_the_board_on_does_not_switch_it_off)
{
    rig_t r;
    rig_init(&r, 10u, 30u, false);
    r.in.key = true;                 /* held from the start */
    run(&r, 12000u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK_EQ(r.releases, 0u);
    CHECK(!r.out.screen_off);
    r.in.key = false;
    step(&r);
    CHECK(!r.out.screen_off);        /* the release is no press */
    press(&r, 100u);
    CHECK(r.out.screen_off);         /* the next press counts */
}

TEST_CASE(a_short_press_switches_the_backlight_off_and_on)
{
    rig_t r;
    rig_init(&r, 10u, 30u, false);
    step(&r);
    CHECK_EQ(r.out.backlight, 100u);
    press(&r, 200u);
    CHECK(r.out.screen_off);
    CHECK_EQ(r.out.backlight, 0u);
    CHECK_EQ(r.releases, 0u);
    CHECK_EQ(r.ends, 0u);            /* the link stays */
    press(&r, 200u);
    CHECK(!r.out.screen_off);
    CHECK_EQ(r.out.backlight, 100u);
}

TEST_CASE(without_touch_the_choice_opens_on_off_and_a_press_takes_it)
{
    rig_t r;
    rig_init(&r, 10u, 30u, false);
    step(&r);
    r.in.key = true;
    run(&r, 4900u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    run(&r, 200u);
    CHECK_EQ(r.out.msg, NCORE_LM_WARN);
    CHECK_EQ(r.out.backlight, 100u);
    r.in.key = false;
    step(&r);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    CHECK(r.out.focus_off);
    CHECK_EQ(r.out.secs, 10u);
    CHECK_EQ(r.releases, 0u);
    press(&r, 100u);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(r.ends, 1u);
    CHECK_EQ(r.out.backlight, 0u);
    CHECK_EQ(r.out.msg, NCORE_LM_OFF);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_KEY);
}

TEST_CASE(the_choice_takes_keep_on_after_10s_or_a_hold)
{
    rig_t r;
    rig_init(&r, 10u, 30u, false);
    step(&r);
    press(&r, 5100u);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    run(&r, 10100u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK_EQ(r.releases, 0u);
    press(&r, 5100u);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    press(&r, 1100u);                /* a hold of 1s: KEEP ON */
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK_EQ(r.releases, 0u);
    CHECK(!r.out.screen_off);
}

TEST_CASE(a_10s_hold_unbinds_once_and_ends_without_a_choice)
{
    rig_t r;
    rig_init(&r, 10u, 30u, false);
    step(&r);
    r.in.key = true;
    run(&r, 9980u);
    CHECK_EQ(r.out.msg, NCORE_LM_WARN);
    CHECK_EQ(r.unbinds, 0u);
    run(&r, 120u);                   /* 10,000ms reached: once */
    CHECK_EQ(r.unbinds, 1u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    run(&r, 3000u);                  /* held on: nothing more */
    r.in.key = false;
    step(&r);
    step(&r);
    CHECK_EQ(r.unbinds, 1u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK_EQ(r.releases, 0u);
    /* A release from 5s before 10s asks, and unbinds nothing. */
    rig_init(&r, 10u, 30u, true);
    step(&r);
    press(&r, 6000u);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    CHECK_EQ(r.unbinds, 0u);
}

TEST_CASE(with_touch_the_choice_opens_on_keep_on_and_a_detent_moves_it)
{
    rig_t r;
    rig_init(&r, 10u, 30u, true);
    step(&r);
    press(&r, 5100u);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    CHECK(!r.out.focus_off);
    press(&r, 100u);                 /* KEEP ON */
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK_EQ(r.releases, 0u);
    press(&r, 5100u);
    step(&r);
    r.in.turns = 1;
    step(&r);
    CHECK(r.out.focus_off);
    press(&r, 100u);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_KEY);
}

/** A tapped KEEP ON ends the choice and keeps the node on; a tapped OFF
 *  switches it off as the key's OFF; a tap outside the choice does
 *  nothing; during an update OFF is kept. */
TEST_CASE(a_tapped_answer_ends_the_choice)
{
    rig_t r;
    rig_init(&r, 10u, 30u, true);
    step(&r);
    r.in.pick = NCORE_PICK_OFF;      /* no choice up: nothing */
    step(&r);
    CHECK_EQ(r.releases, 0u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    press(&r, 5100u);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    r.in.pick = NCORE_PICK_KEEP;
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK_EQ(r.releases, 0u);
    press(&r, 5100u);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    CHECK(!r.out.focus_off);
    r.in.pick = NCORE_PICK_OFF;
    step(&r);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_KEY);
    rig_init(&r, 10u, 30u, true);
    step(&r);
    r.in.update = true;
    press(&r, 5100u);
    step(&r);
    r.in.pick = NCORE_PICK_OFF;
    step(&r);
    CHECK_EQ(r.releases, 0u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
}

TEST_CASE(the_cutoff_shows_empty_for_2s_then_releases_the_latch)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    r.in.link = true;                /* a link does not hold it on */
    r.in.bat_mv = 3290u;
    run(&r, 2000u);                  /* two low readings */
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK(r.out.low);
    r.in.bat_mv = 3310u;             /* one above clears the count */
    run(&r, 1000u);
    r.in.bat_mv = 3290u;
    run(&r, 2000u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    run(&r, 1000u);                  /* the third in a row */
    CHECK_EQ(r.out.msg, NCORE_LM_EMPTY);
    CHECK_EQ(r.ends, 1u);
    CHECK_EQ(r.releases, 0u);
    CHECK_EQ(r.out.backlight, 100u);
    run(&r, NCORE_LATCH_EMPTY_MS - 40u);
    CHECK_EQ(r.releases, 0u);
    run(&r, 40u);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(r.out.backlight, 0u);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_CUTOFF);
}

TEST_CASE(a_failed_read_or_no_cell_never_cuts_off)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    r.in.bat_mv = 3290u;
    run(&r, 2000u);
    r.in.bat_mv = NCORE_BAT_ERR;     /* holds the count */
    run(&r, 5000u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK(!r.out.low);
    r.in.bat_mv = 3290u;
    run(&r, 1000u);
    CHECK_EQ(r.out.msg, NCORE_LM_EMPTY);

    rig_init(&r, 0u, 0u, false);
    r.in.bat_mv = 600u;              /* no cell: USB alone */
    run(&r, 10000u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    CHECK(!r.out.low);
    CHECK_EQ(r.releases, 0u);
}

TEST_CASE(the_low_flag_starts_under_3500mV)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    r.in.bat_mv = 3500u;
    run(&r, 1000u);
    CHECK(!r.out.low);
    r.in.bat_mv = 3499u;
    run(&r, 1000u);
    CHECK(r.out.low);
}

TEST_CASE(during_an_update_the_cutoff_waits_for_3000mV_and_off_is_kept)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    r.in.update = true;
    r.in.bat_mv = 3100u;
    run(&r, 5000u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    step(&r);
    press(&r, 5100u);
    step(&r);
    CHECK_EQ(r.out.msg, NCORE_LM_ASK);
    press(&r, 100u);                 /* OFF taken as KEEP ON */
    CHECK_EQ(r.releases, 0u);
    CHECK_EQ(r.out.msg, NCORE_LM_NONE);
    r.in.bat_mv = 2990u;
    run(&r, 3000u);
    CHECK_EQ(r.out.msg, NCORE_LM_EMPTY);
}

TEST_CASE(auto_off_runs_without_link_touch_key_or_hold)
{
    rig_t r;
    rig_init(&r, 5u, 0u, false);
    run(&r, 299000u);
    CHECK_EQ(r.releases, 0u);
    r.in.touch = true;               /* a touch starts the time again */
    step(&r);
    run(&r, 299000u);
    CHECK_EQ(r.releases, 0u);
    run(&r, 2000u);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_AUTO);
    CHECK_EQ(r.out.backlight, 0u);
    CHECK_EQ(r.ends, 1u);
}

TEST_CASE(a_link_a_key_or_the_console_hold_the_node_on)
{
    rig_t r;
    rig_init(&r, 5u, 0u, false);
    r.in.link = true;
    run(&r, 400000u);
    CHECK_EQ(r.releases, 0u);
    r.in.link = false;
    run(&r, 299000u);
    CHECK_EQ(r.releases, 0u);
    press(&r, 100u);                 /* a key edge: the time again */
    run(&r, 299000u);
    CHECK_EQ(r.releases, 0u);
    r.in.stay = true;
    run(&r, 400000u);
    CHECK_EQ(r.releases, 0u);

    rig_init(&r, 0u, 0u, false);     /* AUTO OFF off */
    run(&r, 3600000u);
    CHECK_EQ(r.releases, 0u);
}

TEST_CASE(the_backlight_dims_and_a_touch_brings_it_back)
{
    rig_t r;
    rig_init(&r, 0u, 30u, false);
    run(&r, 29000u);
    CHECK_EQ(r.out.backlight, 100u);
    run(&r, 2000u);
    CHECK_EQ(r.out.backlight, 30u);
    r.in.touch = true;
    step(&r);
    CHECK_EQ(r.out.backlight, 100u);
    run(&r, 31000u);
    CHECK_EQ(r.out.backlight, 30u);
    press(&r, 100u);                 /* dimmed: a press brings it back */
    CHECK_EQ(r.out.backlight, 100u);
    CHECK(!r.out.screen_off);
    press(&r, 100u);                 /* lit: a press switches it off */
    CHECK_EQ(r.out.backlight, 0u);
    press(&r, 100u);
    CHECK_EQ(r.out.backlight, 100u);

    rig_init(&r, 0u, 0u, false);     /* DIM AFTER off */
    run(&r, 120000u);
    CHECK_EQ(r.out.backlight, 100u);
}

TEST_CASE(the_panels_off_releases_at_once)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    step(&r);
    r.in.off = true;
    step(&r);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(r.ends, 1u);
    CHECK_EQ(r.out.msg, NCORE_LM_OFF);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_ASKED);
    run(&r, 200u);
    CHECK_EQ(r.releases, 1u);        /* once */
    CHECK_EQ(r.ends, 1u);
}

TEST_CASE(on_usb_the_node_says_so_blanks_and_a_press_restarts_it)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    step(&r);
    r.in.off = true;
    step(&r);
    run(&r, NCORE_LATCH_GONE_MS - 40u);
    CHECK_EQ(r.out.msg, NCORE_LM_OFF);
    run(&r, 40u);
    CHECK_EQ(r.out.msg, NCORE_LM_ON_USB);
    CHECK_EQ(r.out.backlight, 30u);
    run(&r, NCORE_LATCH_USB_LIT_MS);
    CHECK_EQ(r.out.msg, NCORE_LM_ON_USB);
    CHECK_EQ(r.out.backlight, 0u);
    CHECK_EQ(r.restarts, 0u);
    r.in.bat_mv = 3000u;             /* no second cutoff on USB */
    run(&r, 5000u);
    CHECK_EQ(r.releases, 1u);
    press(&r, 100u);
    CHECK_EQ(r.restarts, 1u);
}

TEST_CASE(a_restart_takes_a_whole_press_begun_after_the_off)
{
    rig_t r;
    rig_init(&r, 0u, 0u, false);
    step(&r);
    press(&r, 5100u);
    step(&r);
    r.in.key = true;                 /* the press that takes OFF */
    step(&r);
    r.in.key = false;
    step(&r);
    CHECK_EQ(r.releases, 1u);
    r.in.key = true;                 /* still down on USB */
    run(&r, 1000u);
    CHECK_EQ(r.out.msg, NCORE_LM_ON_USB);
    CHECK_EQ(r.restarts, 0u);
    r.in.key = false;
    step(&r);
    CHECK_EQ(r.restarts, 1u);        /* the edge after the off */
}

TEST_CASE(every_message_fits_the_boot_face_lines)
{
    static const uint8_t k_lang[2] = { DK_LANG_EN, DK_LANG_DE };
    static const ncore_lmsg_t k_msgs[] = {
        NCORE_LM_WARN, NCORE_LM_ASK, NCORE_LM_EMPTY, NCORE_LM_OFF,
        NCORE_LM_ON_USB,
    };
    ncore_latch_out_t o;
    ncore_latch_text_t t;
    memset(&o, 0, sizeof o);
    CHECK(!ncore_latch_text(&o, false, DK_LANG_EN, &t));     /* NONE: the role's face */
    for (size_t k = 0u; k < sizeof k_msgs / sizeof k_msgs[0]; ++k) {
        for (int n = 0; n < 4; ++n) {
            const bool touch = (n & 1) != 0;
            o.msg = k_msgs[k];
            o.secs = 10u;
            o.focus_off = touch;
            CHECK(ncore_latch_text(&o, touch, k_lang[n / 2], &t));
            CHECK(t.title != NULL && t.line1 != NULL);
            /* Bytes, not characters: the face cuts at both. */
            CHECK(strlen(t.title) <= NCORE_LATCH_TITLE_MAX);
            CHECK(strlen(t.line1) <= NCORE_LATCH_LINE_MAX);
            CHECK(strlen(t.line2) <= NCORE_LATCH_LINE_MAX);
        }
    }
    o.msg = NCORE_LM_EMPTY;
    CHECK(ncore_latch_text(&o, false, DK_LANG_EN, &t));
    CHECK_STR_EQ(t.line1, "BATTERY EMPTY");
    o.msg = NCORE_LM_ON_USB;
    CHECK(ncore_latch_text(&o, false, DK_LANG_EN, &t));
    CHECK_STR_EQ(t.line1, "ON USB: UNPLUG");
    CHECK_STR_EQ(t.line2, "TO SWITCH OFF");
    o.msg = NCORE_LM_WARN;
    CHECK(ncore_latch_text(&o, false, DK_LANG_EN, &t));
    CHECK_STR_EQ(t.line1, "RELEASE NOW");
    o.msg = NCORE_LM_ASK;
    o.secs = 7u;
    o.focus_off = true;
    CHECK(ncore_latch_text(&o, false, DK_LANG_EN, &t));
    CHECK_STR_EQ(t.line1, "PRESS PWR: OFF");
    CHECK_STR_EQ(t.line2, "KEEP ON IN 7s");
    CHECK(ncore_latch_text(&o, true, DK_LANG_EN, &t));
    CHECK_STR_EQ(t.line1, "[OFF] KEEP ON");
    o.focus_off = false;
    CHECK(ncore_latch_text(&o, true, DK_LANG_EN, &t));
    CHECK_STR_EQ(t.line1, "OFF [KEEP ON]");
}

TEST_CASE(the_messages_are_german_on_a_german_node)
{
    ncore_latch_out_t o;
    ncore_latch_text_t t;
    memset(&o, 0, sizeof o);
    o.msg = NCORE_LM_EMPTY;
    CHECK(ncore_latch_text(&o, false, DK_LANG_DE, &t));
    CHECK_STR_EQ(t.title, "LEER");
    CHECK_STR_EQ(t.line1, "AKKU LEER");
    CHECK_STR_EQ(t.line2, "SCHALTET AUS");
    o.msg = NCORE_LM_ASK;
    o.secs = 7u;
    o.focus_off = true;
    CHECK(ncore_latch_text(&o, true, DK_LANG_DE, &t));
    CHECK_STR_EQ(t.title, "AUS?");
    CHECK_STR_EQ(t.line1, "[AUS] AN LASSEN");
    CHECK_STR_EQ(t.line2, "BLEIBT AN IN 7s");
}

TEST_CASE(dimming_and_auto_off_run_across_the_ms_clocks_wrap)
{
    rig_t r;
    rig_init(&r, 5u, 30u, false);
    r.in.now_ms = 0xFFFFF000u;                          /* 4096ms before */
    ncore_latch_init(&r.l, r.in.now_ms);
    run(&r, 29000u);
    CHECK_EQ(r.out.backlight, 100u);
    run(&r, 2000u);
    CHECK_EQ(r.out.backlight, 30u);
    run(&r, 268000u);                                   /* 299s in all */
    CHECK_EQ(r.releases, 0u);
    run(&r, 2000u);
    CHECK_EQ(r.releases, 1u);
    CHECK_EQ(ncore_latch_cause(&r.l), NCORE_LC_AUTO);
}

int main(void)
{
    RUN(the_settings_take_their_values_only);
    RUN(the_key_that_switched_the_board_on_does_not_switch_it_off);
    RUN(a_short_press_switches_the_backlight_off_and_on);
    RUN(without_touch_the_choice_opens_on_off_and_a_press_takes_it);
    RUN(the_choice_takes_keep_on_after_10s_or_a_hold);
    RUN(a_10s_hold_unbinds_once_and_ends_without_a_choice);
    RUN(with_touch_the_choice_opens_on_keep_on_and_a_detent_moves_it);
    RUN(a_tapped_answer_ends_the_choice);
    RUN(the_cutoff_shows_empty_for_2s_then_releases_the_latch);
    RUN(a_failed_read_or_no_cell_never_cuts_off);
    RUN(the_low_flag_starts_under_3500mV);
    RUN(during_an_update_the_cutoff_waits_for_3000mV_and_off_is_kept);
    RUN(auto_off_runs_without_link_touch_key_or_hold);
    RUN(a_link_a_key_or_the_console_hold_the_node_on);
    RUN(the_backlight_dims_and_a_touch_brings_it_back);
    RUN(the_panels_off_releases_at_once);
    RUN(on_usb_the_node_says_so_blanks_and_a_press_restarts_it);
    RUN(a_restart_takes_a_whole_press_begun_after_the_off);
    RUN(every_message_fits_the_boot_face_lines);
    RUN(the_messages_are_german_on_a_german_node);
    RUN(dimming_and_auto_off_run_across_the_ms_clocks_wrap);
    return test_summary("ncore_latch");
}
