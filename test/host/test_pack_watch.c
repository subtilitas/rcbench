/**
 * @file
 * @brief The 4S LiPo watch (pack_watch.c): when it warns, when the warning
 *         comes back and goes, and what it shows without a reading.
 *
 * Cases:
 * - off_says_nothing_at_any_voltage
 * - low_from_12v0_after_3s
 * - a_dip_under_3s_does_not_warn
 * - the_sign_goes_at_12v4_after_3s
 * - the_alert_comes_back_30s_after_it_left
 * - the_return_waits_for_another_alert_to_leave
 * - a_new_signs_alert_waits_for_anothers_and_follows_it
 * - an_alert_owed_goes_with_its_sign
 * - the_watchs_own_alert_makes_way_for_its_next
 * - another_alert_over_the_packs_stays_and_the_packs_returns
 * - a_held_alert_and_a_notice_are_not_covered
 * - a_missing_readings_alert_waits_and_is_dropped
 * - a_returned_reading_keeps_the_signs_alert
 * - no_number_of_an_alert_gone_is_kept
 * - no_reading_is_not_watched_and_said_once
 * - a_lost_reading_keeps_the_sign
 * - too_high_and_too_deep_are_named
 * - switched_off_while_low_takes_all_back
 * - the_splash_holds_the_alert_back
 * - the_lines_in_en_and_de
 * - the_revision_moves_with_either_figure
 * - the_input_is_the_one_published
 * - the_input_read_silent_while_the_rest_answers
 * - the_clock_may_wrap
 * - the_chip_is_red_and_its_box_names_the_volts
 * - the_sign_stands_in_every_row
 * - supply_and_the_menu_draw_the_pack
 * - prog5v_asks_6v_of_a_pack_and_15v_of_a_charger
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "link_pages_supply.h"
#include "overview_screen.h"
#include "pack_watch.h"
#include "prog5v_box.h"
#include "settings.h"
#include "splash_screen.h"
#include "supply_link.h"
#include "supply_screen.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "../../shared/ui/frame/ui_band_test.h"
#include "../../shared/ui/supply/prog5v_box_test.h"
#include "../../shared/ui/supply/supply_screen_test.h"

/** @brief The panel's frame, ms. */
#define FRAME_MS 20u

/** @brief The clock of a case, ms. */
static uint32_t s_now;

/** @brief The router past the splash, the watch at its start, English. */
static void start(uint32_t now)
{
    ui_text_set_language(UI_LANG_EN);
    settings_init();
    prog5v_box_reset();
    pack_watch_reset();
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_set_alert(NULL);
    s_now = now;
}

/** @brief Run frames for @p ms at @p vin_mv, the band's times with them. */
static void run(uint16_t vin_mv, uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += FRAME_MS) {
        s_now += FRAME_MS;
        pack_watch_tick(true, vin_mv, s_now);
        ui_router_tick((float)FRAME_MS / 1000.0f);
    }
}

/** @brief The text the band shows, "" for none.  @return it */
static const char *band(void)
{
    return ui_router_alert() != NULL ? ui_router_alert() : "";
}

/** @brief The line now.  @return it */
static const char *line(void)
{
    static char b[48];
    return pack_watch_line(b, sizeof(b));
}

TEST_CASE(off_says_nothing_at_any_voltage)
{
    start(0u);
    static const uint16_t k_mv[] = { 0u, 5000u, 12000u, 15000u, 20000u };
    for (size_t i = 0; i < sizeof(k_mv) / sizeof(k_mv[0]); ++i) {
        for (int k = 0; k < 1000; ++k) {
            s_now += FRAME_MS;
            pack_watch_tick(false, k_mv[i], s_now);
        }
        CHECK_EQ(pack_watch_state(), PACK_WATCH_OFF);
        CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
        CHECK_STR_EQ(line(), "");
        CHECK_STR_EQ(band(), "");
    }
    CHECK_EQ(pack_watch_rev(), 0u);
}

TEST_CASE(low_from_12v0_after_3s)
{
    start(0u);
    /* One millivolt over the limit, for a minute. */
    run(PACK_WATCH_LOW_MV + 1u, 60000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_READS);
    CHECK_STR_EQ(band(), "");
    run(PACK_WATCH_LOW_MV, PACK_WATCH_HOLD_MS);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_READS);
    run(PACK_WATCH_LOW_MV, FRAME_MS);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_LOW);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    CHECK_STR_EQ(band(),
                 "Pack at 12.0V, 3.00V a cell: too low. Unplug the pack.");
}

TEST_CASE(a_dip_under_3s_does_not_warn)
{
    start(0u);
    run(13000u, 1000u);
    /* Dips of 2.9s, one after the other, and a missing reading between:
     * none adds to the next. */
    for (int i = 0; i < 10; ++i) {
        run(11000u, PACK_WATCH_HOLD_MS - 100u);
        run((i & 1) != 0 ? 13000u : 0u, FRAME_MS);
    }
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    CHECK_STR_EQ(band(), "");
    run(11000u, PACK_WATCH_HOLD_MS + FRAME_MS);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
}

TEST_CASE(the_sign_goes_at_12v4_after_3s)
{
    start(0u);
    run(11900u, 4000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    /* The voltage back up with the load gone, short of the way back. */
    run(PACK_WATCH_BACK_MV - 1u, 20000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    run(PACK_WATCH_BACK_MV, PACK_WATCH_HOLD_MS - 100u);
    run(PACK_WATCH_BACK_MV - 1u, FRAME_MS);
    run(PACK_WATCH_BACK_MV, PACK_WATCH_HOLD_MS);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    run(PACK_WATCH_BACK_MV, FRAME_MS);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_READS);
    CHECK_STR_EQ(band(), "");
}

TEST_CASE(the_alert_comes_back_30s_after_it_left)
{
    start(0u);
    run(11600u, 4000u);
    CHECK(band()[0] != '\0');
    /* Away with a tap; the pack still low. */
    ui_router_set_alert(NULL);
    run(11200u, PACK_WATCH_AGAIN_MS - 1000u);
    CHECK_STR_EQ(band(), "");
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    run(11200u, 1100u);
    /* The volts of now. */
    CHECK_STR_EQ(band(),
                 "Pack at 11.2V, 2.80V a cell: too low. Unplug the pack.");
}

TEST_CASE(the_return_waits_for_another_alert_to_leave)
{
    start(0u);
    run(11600u, 4000u);
    ui_router_set_alert("other");
    const uint32_t other = ui_router_alert_number();
    /* The other one stands as long as the band keeps it. */
    uint32_t t = 0u;
    while (ui_router_alert_number() == other && t < 200000u) {
        CHECK_STR_EQ(band(), "other");
        run(11600u, FRAME_MS);
        t += FRAME_MS;
        if (t > PACK_WATCH_AGAIN_MS + 5000u) {
            ui_router_set_alert(NULL);
        }
    }
    CHECK(t > PACK_WATCH_AGAIN_MS);
    run(11600u, 2u * FRAME_MS);
    CHECK(strncmp(band(), "Pack at", 7) == 0);
}

/** @brief Whether the band shows a low pack's alert.  @return then */
static bool band_low(void) { return strncmp(band(), "Pack at", 7) == 0; }

/* Another source's alert stands as the hold completes: it stays its whole
 * time, the sign shows meanwhile, and the pack's alert is there one frame
 * after it left, by a tap or by its time. */
TEST_CASE(a_new_signs_alert_waits_for_anothers_and_follows_it)
{
    for (int by_time = 0; by_time < 2; ++by_time) {
        start(0u);
        run(11600u, 1000u);
        ui_router_set_alert("other");
        const uint32_t other = ui_router_alert_number();
        run(11600u, 10000u);
        CHECK_STR_EQ(band(), "other");
        CHECK_EQ(ui_router_alert_number(), other);
        CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
        CHECK_EQ(pack_watch_state(), PACK_WATCH_LOW);
        if (by_time == 0) {
            ui_router_set_alert(NULL);
        } else {
            uint32_t t = 10000u;
            while (ui_router_alert_number() == other && t < 60000u) {
                run(11400u, FRAME_MS);
                t += FRAME_MS;
            }
            CHECK(ui_router_alert_was_read(other));
            CHECK(t >= 30000u && t < 31000u);
        }
        CHECK(!band_low());
        run(11400u, FRAME_MS);
        CHECK_STR_EQ(band(), "Pack at 11.4V, 2.85V a cell: too low. "
                             "Unplug the pack.");
    }
}

TEST_CASE(an_alert_owed_goes_with_its_sign)
{
    start(0u);
    ui_router_set_alert("other");
    run(11600u, 4000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    run(15000u, 4000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    CHECK_STR_EQ(band(), "other");
    ui_router_set_alert(NULL);
    run(15000u, 60000u);
    CHECK_STR_EQ(band(), "");
    /* Switched off while it is owed: dropped too, on again starts anew. */
    ui_router_set_alert("other");
    run(11600u, 4000u);
    pack_watch_tick(false, 11600u, s_now);
    CHECK_STR_EQ(band(), "other");
    ui_router_set_alert(NULL);
    run(11600u, 1000u);
    CHECK_STR_EQ(band(), "");
}

TEST_CASE(the_watchs_own_alert_makes_way_for_its_next)
{
    start(0u);
    run(11600u, 4000u);
    CHECK(band_low());
    run(20000u, PACK_WATCH_HOLD_MS + FRAME_MS);
    CHECK(strncmp(band(), "Input 20.0V", 11) == 0);
    /* Not watched, then a low pack. */
    start(0u);
    run(0u, PACK_WATCH_BLIND_MS + 100u);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
    run(11600u, PACK_WATCH_HOLD_MS + 2u * FRAME_MS);
    CHECK(band_low());
}

TEST_CASE(another_alert_over_the_packs_stays_and_the_packs_returns)
{
    start(0u);
    run(11600u, 4000u);
    ui_router_set_alert("other");
    /* A new sign, then none, each with the other's alert up. */
    run(20000u, 4000u);
    CHECK_STR_EQ(band(), "other");
    run(15000u, 4000u);
    CHECK_STR_EQ(band(), "other");
    ui_router_set_alert(NULL);
    /* The return: 30s after the pack's was last seen, not under another. */
    run(11600u, 4000u);
    CHECK(band_low());
    ui_router_set_alert("other");
    run(11600u, 5000u);
    ui_router_set_alert(NULL);
    run(11600u, PACK_WATCH_AGAIN_MS - 5000u - 100u);
    CHECK_STR_EQ(band(), "");
    run(11600u, 200u);
    CHECK(band_low());
}

TEST_CASE(a_held_alert_and_a_notice_are_not_covered)
{
    start(0u);
    ui_router_hold_alert("held");
    run(11600u, 90000u);
    CHECK_STR_EQ(band(), "held");
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    ui_router_hold_alert(NULL);
    run(11600u, FRAME_MS);
    CHECK(band_low());
    /* A notice has its 4s first, one that waited behind the pack's old
     * alert too. */
    ui_router_set_alert(NULL);
    start(0u);
    run(11600u, 4000u);
    ui_router_set_notice("notice");
    CHECK(band_low());
    run(20000u, PACK_WATCH_HOLD_MS + FRAME_MS);
    CHECK_STR_EQ(band(), "notice");
    run(20000u, 5000u);
    CHECK(strncmp(band(), "Input 20.0V", 11) == 0);
    /* The missing reading's under a held one. */
    start(0u);
    ui_router_hold_alert("held");
    run(0u, 60000u);
    CHECK_STR_EQ(band(), "held");
    ui_router_hold_alert(NULL);
    run(0u, FRAME_MS);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
}

TEST_CASE(a_missing_readings_alert_waits_and_is_dropped)
{
    start(0u);
    ui_router_set_alert("other");
    run(0u, 15000u);
    CHECK_STR_EQ(band(), "other");
    ui_router_set_alert(NULL);
    run(0u, FRAME_MS);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
    /* Another's over it: a reading leaves that one alone. */
    ui_router_set_alert("other");
    run(15000u, 1000u);
    CHECK_STR_EQ(band(), "other");
    /* The reading back before the band was free: none follows. */
    run(0u, 12000u);
    CHECK_STR_EQ(band(), "other");
    run(15000u, FRAME_MS);
    ui_router_set_alert(NULL);
    run(15000u, 30000u);
    CHECK_STR_EQ(band(), "");
}

/* The sign outlasts a gap long enough for the missing reading's alert, and
 * its own is due as the reading comes back: it stands and is not taken for
 * the missing reading's. */
TEST_CASE(a_returned_reading_keeps_the_signs_alert)
{
    start(0u);
    run(11600u, 4000u);
    ui_router_set_alert(NULL);
    run(0u, PACK_WATCH_BLIND_MS + 100u);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
    ui_router_set_alert(NULL);
    run(0u, PACK_WATCH_AGAIN_MS + 1000u);
    CHECK_STR_EQ(band(), "");
    run(11600u, FRAME_MS);
    CHECK(band_low());
    run(11600u, 1000u);
    CHECK(band_low());
}

/* The router counts from 1 again after its start: an alert of another
 * source with the number the pack's had stays as the pack recovers. */
TEST_CASE(no_number_of_an_alert_gone_is_kept)
{
    start(0u);
    run(11600u, 4000u);
    const uint32_t mine = ui_router_alert_number();
    CHECK(mine != 0u);
    ui_router_set_alert(NULL);
    run(11600u, FRAME_MS);
    ui_router_init();
    ui_router_goto(SCREEN_OVERVIEW);
    while (ui_router_alert_number() != mine) {
        ui_router_set_alert("other");
    }
    run(15000u, 4000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    CHECK_STR_EQ(band(), "other");
}

TEST_CASE(no_reading_is_not_watched_and_said_once)
{
    start(0u);
    run(0u, FRAME_MS);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_NO_READING);
    CHECK_STR_EQ(line(), "PACK NOT WATCHED");
    CHECK_STR_EQ(band(), "");
    run(0u, PACK_WATCH_BLIND_MS + 100u);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
    ui_router_set_alert(NULL);
    run(0u, 300000u);
    CHECK_STR_EQ(band(), "");                  /* once a gap */
    CHECK_STR_EQ(line(), "PACK NOT WATCHED");
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    /* A reading, and the next gap says it again; the reading then takes it
     * back. */
    run(15200u, 1000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_READS);
    run(0u, PACK_WATCH_BLIND_MS + 100u);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
    run(15200u, FRAME_MS);
    CHECK_STR_EQ(band(), "");
    /* A band taken by another alert: said once that is gone. */
    ui_router_set_alert("other");
    run(0u, FRAME_MS);
    s_now += PACK_WATCH_BLIND_MS;
    pack_watch_tick(true, 0u, s_now);
    CHECK_STR_EQ(band(), "other");
    ui_router_set_alert(NULL);
    pack_watch_tick(true, 0u, s_now);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
}

TEST_CASE(a_lost_reading_keeps_the_sign)
{
    start(0u);
    run(11600u, 4000u);
    ui_router_set_alert(NULL);
    run(0u, 1000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_NO_READING);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    char b[96] = "x";
    CHECK_STR_EQ(pack_watch_why(b, sizeof(b)), "");
    run(0u, 60000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    run(11600u, FRAME_MS);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_LOW);
}

TEST_CASE(too_high_and_too_deep_are_named)
{
    start(0u);
    run(PACK_WATCH_HIGH_MV, 10000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    run(PACK_WATCH_HIGH_MV + 1u, 4000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_NOT_4S);
    CHECK_STR_EQ(band(), "Input 17.0V: too high for a 4S pack. Unplug it, "
                         "a full one has 16.8V.");
    run(PACK_WATCH_HIGH_BACK_MV + 1u, 10000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_NOT_4S);
    run(PACK_WATCH_HIGH_BACK_MV, 4000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    /* From too high straight to low: the new word replaces the old. */
    run(20000u, 4000u);
    run(PACK_WATCH_DEEP_MV, 4000u);
    CHECK_STR_EQ(band(),
                 "Pack at 10.0V, 2.50V a cell: too low. Unplug the pack.");
    pack_watch_reset();
    ui_router_set_alert(NULL);
    run(PACK_WATCH_DEEP_MV - 1u, 4000u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    CHECK_STR_EQ(band(), "Input 9.9V: no 4S pack, or one discharged too "
                         "far. Unplug the pack.");
}

TEST_CASE(switched_off_while_low_takes_all_back)
{
    start(0u);
    run(11600u, 4000u);
    CHECK(band()[0] != '\0');
    pack_watch_tick(false, 11600u, s_now);
    CHECK_STR_EQ(band(), "");
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    CHECK_STR_EQ(line(), "");
    /* On again: the hold starts anew. */
    run(11600u, PACK_WATCH_HOLD_MS - 100u);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    /* Another's alert is left alone. */
    run(11600u, 1000u);
    ui_router_set_alert("other");
    pack_watch_tick(false, 11600u, s_now);
    CHECK_STR_EQ(band(), "other");
}

TEST_CASE(the_splash_holds_the_alert_back)
{
    start(0u);
    ui_router_init();
    CHECK_EQ(ui_router_current(), SCREEN_SPLASH);
    for (int i = 0; i < 1000; ++i) {
        s_now += FRAME_MS;
        pack_watch_tick(true, 11600u, s_now);
    }
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    CHECK_EQ(ui_router_alert_number(), 0u);
    ui_router_goto(SCREEN_OVERVIEW);
    run(11600u, 4000u);
    CHECK(strncmp(band(), "Pack at 11.6V", 13) == 0);
}

TEST_CASE(the_lines_in_en_and_de)
{
    start(0u);
    run(15200u, FRAME_MS);
    CHECK_STR_EQ(line(), "PACK 15.2V 3.80V/CELL");
    /* Rounded down: 11.999V is under 3.00V a cell and reads so. */
    run(11999u, FRAME_MS);
    CHECK_STR_EQ(line(), "PACK 11.9V 2.99V/CELL");
    const uint32_t rev = pack_watch_rev();
    run(11999u, 200u);
    CHECK_EQ(pack_watch_rev(), rev);
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(line(), "AKKU 11.9V 2.99V/ZELLE");
    run(11999u, 4000u);
    CHECK(pack_watch_rev() != rev);            /* red now */
    CHECK_STR_EQ(band(), "Akku bei 11.9V, 2.99V pro Zelle: zu niedrig. "
                         "Stecke den Akku ab.");
    run(0u, FRAME_MS);
    CHECK_STR_EQ(line(), "AKKU NICHT ÜBERWACHT");
    CHECK_STR_EQ(pack_watch_line(NULL, 4u), "");
    CHECK_STR_EQ(pack_watch_why(NULL, 4u), "");
    char b[2];
    CHECK_STR_EQ(pack_watch_line(b, 0u), "");
    CHECK_STR_EQ(pack_watch_why(b, 0u), "");
    ui_text_set_language(UI_LANG_EN);
}

/* The line's tenths of the total and its hundredths a cell step at other
 * voltages: 15.09V to 15.10V moves the first alone, 15.11V to 15.12V the
 * second. */
TEST_CASE(the_revision_moves_with_either_figure)
{
    start(0u);
    char was[48];
    run(15099u, FRAME_MS);
    (void)pack_watch_line(was, sizeof(was));
    CHECK_STR_EQ(was, "PACK 15.0V 3.77V/CELL");
    for (uint16_t mv = 15100u; mv < 15600u; ++mv) {
        const uint32_t rev = pack_watch_rev();
        run(mv, FRAME_MS);
        const bool moved = strcmp(line(), was) != 0;
        CHECK_EQ(pack_watch_rev() != rev, moved);
        (void)pack_watch_line(was, sizeof(was));
        CHECK(mv != 15100u || moved);
    }
}

TEST_CASE(the_input_is_the_one_published)
{
    start(0u);
    CHECK_EQ(pack_watch_input_mv(), 0u);
    pack_watch_publish(12345u);
    CHECK_EQ(pack_watch_input_mv(), 12345u);
    pack_watch_reset();
    CHECK_EQ(pack_watch_input_mv(), 0u);
}

/** @brief The panel's passes for @p ms, as input_publish() and the frame
 *         make them: the page read with @p flags beside ONLINE and an input
 *         of @p mv, then the box, the watch and the band. */
static void passes(supply_link_t *sl, uint16_t flags, uint16_t mv,
                   uint32_t ms)
{
    uint16_t regs[LINK_SP_COUNT] = {
        [LINK_SP_ENABLE] = 1u, [LINK_SP_TX_PIN] = 7u,
        [LINK_SP_RX_PIN] = 6u, [LINK_SP_BAUD] = 1u };
    regs[LINK_SP_FLAGS]  = (uint16_t)(LINK_SP_ONLINE | flags);
    regs[LINK_SP_VIN_MV] = mv;
    for (uint32_t t = 0u; t < ms; t += 100u) {
        supply_link_read(sl, regs, s_now);
        prog5v_box_publish_input(supply_link_input_mv(sl, s_now));
        pack_watch_publish(supply_link_input_live_mv(sl, s_now));
        run(pack_watch_input_mv(), 100u);
    }
}

/* The PD mini answers all but its input read: the page keeps the volts and
 * marks them old.  The watch says so, its alert after 10s; a low pack's sign
 * stays, and no check of the input lets more through than with the reading
 * live. */
TEST_CASE(the_input_read_silent_while_the_rest_answers)
{
    start(1000u);
    supply_link_t sl;
    supply_link_init(&sl);
    sl.page = (supply_wiring_t){ true, 7, 6, 1u };
    sl.wired = true;
    prog5v_box_publish(2u, 21u, (uint8_t)PROG5V_HELD_NONE);
    passes(&sl, 0u, 15200u, 4000u);
    CHECK_STR_EQ(line(), "PACK 15.2V 3.80V/CELL");
    passes(&sl, LINK_SP_INPUT_OLD, 15200u, PACK_WATCH_BLIND_MS - 200u);
    CHECK_STR_EQ(line(), "PACK NOT WATCHED");
    CHECK_STR_EQ(band(), "");
    passes(&sl, LINK_SP_INPUT_OLD, 15200u, 400u);
    CHECK_STR_EQ(band(), TR(ALERT_PACK_BLIND));
    /* A low pack: the sign stays. */
    passes(&sl, 0u, 11600u, 4000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_LOW);
    passes(&sl, LINK_SP_INPUT_OLD, 11600u, 20000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_NO_READING);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
    /* The input's check refuses by the last reading, old or not, for a
     * charger and for a pack. */
    CHECK_EQ(prog5v_box_input_low_mv(), 11600u);
    prog5v_box_publish_pack(true);
    passes(&sl, LINK_SP_INPUT_OLD, 5100u, 100u);
    CHECK_EQ(prog5v_box_input_low_mv(), 5100u);
    /* An IOmcu without the mark: the last reading counts as live. */
    passes(&sl, 0u, 15200u, 4000u);
    CHECK_EQ(pack_watch_state(), PACK_WATCH_READS);
}

TEST_CASE(the_clock_may_wrap)
{
    start(UINT32_MAX - 1500u);
    run(11600u, PACK_WATCH_HOLD_MS);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_OFF);
    run(11600u, FRAME_MS);
    CHECK_EQ(pack_watch_sign(), PACK_WATCH_LOW);
}

/** @brief Whether @p r of the canvas holds a pixel of @p col.  @return then */
static bool has_color(const gfx_canvas_t *c, gfx_rect_t r, gfx_color_t col)
{
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            if (gfx_pixel_get(c, x, y) == col) {
                return true;
            }
        }
    }
    return false;
}

TEST_CASE(the_chip_is_red_and_its_box_names_the_volts)
{
    start(0u);
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.mode = ui_band_mode(true);
    run(15200u, 4000u);
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_PACK, NULL));
    run(11600u, 4000u);
    gfx_rect_t r;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_PACK, &r));
    CHECK_EQ(ui_band_chip_at(&st, r.x + 4, 30), UI_BAND_CHIP_PACK);
    char b[24];
    CHECK_STR_EQ(ui_band_chip_text(&st, UI_BAND_CHIP_PACK, b, sizeof(b)),
                 "PACK LOW");
    gfx_color_t fill, ink;
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_PACK, &fill, &ink));
    CHECK_EQ(fill, ui_theme_color(UI_C_DANGER_FILL));
    CHECK(strncmp(ui_band_help_line(&st, UI_BAND_CHIP_PACK, 0),
                  "Pack at 11.6V", 13) == 0);
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_PACK, 1), TR(BH_PACK));
    CHECK(ui_band_help_line(&st, UI_BAND_CHIP_PACK, 2) == NULL);
    static gfx_color_t px[1024 * 300];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 1024, 300, 1024);
    ui_band_help_render(&c, &st, UI_BAND_CHIP_PACK);
    gfx_rect_t box;
    CHECK(ui_band_help_rect(&st, UI_BAND_CHIP_PACK, &box));
    CHECK(has_color(&c, box, ui_theme_color(UI_C_DANGER)));
    run(0u, FRAME_MS);
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_PACK, 0),
                 TR(BH_PACK_BLIND));
    run(20000u, 4000u);
    CHECK_STR_EQ(ui_band_chip_text(&st, UI_BAND_CHIP_PACK, b, sizeof(b)),
                 "NOT 4S");
}

/** @brief The leftmost chip's edge for @p st.  @return it, px */
static int leftmost(const ui_bench_status_t *st)
{
    int left = 1024;
    for (int k = UI_BAND_CHIP_NONE + 1; k < UI_BAND_CHIP_COUNT; ++k) {
        gfx_rect_t o;
        if (ui_band_chip_rect(st, (ui_band_chip_t)k, &o) && o.x < left) {
            left = o.x;
        }
    }
    return left;
}

/* The sign stands in every row of a bench with a link and without a servo
 * node, whatever else the band shows.  In the widest rows of the others it
 * is left out: it moves no chip under the home tag. */
TEST_CASE(the_sign_stands_in_every_row)
{
    start(0u);
    run(11600u, 4000u);
    for (int de = 0; de < 2; ++de) {
        ui_text_set_language(de != 0 ? UI_LANG_DE : UI_LANG_EN);
        for (unsigned m = 0u; m < 1024u; ++m) {
            ui_bench_status_t st;
            memset(&st, 0, sizeof(st));
            st.link_up = (m & 1u) == 0u;
            st.armed = (m & 2u) != 0u;
            st.armed_roles = UI_ARMED_MOTOR;
            st.faults = (m & 4u) != 0u ? 0x7Fu : 0u;
            st.run_seconds = (m & 8u) != 0u ? 36000u : 0u;
            st.mode = "BENCH";
            st.node = (uint8_t)((m >> 4) & 7u);
            if (st.node > UI_NODE_LOST) {
                continue;
            }
            if ((m & 128u) != 0u) {
                st.supply[0] = (band_supply_t){ .state = BAND_SUPPLY_ON,
                                                .mv = 20000u };
            }
            st.prog_port = (m & 512u) != 0u ? (uint8_t)UI_PROG_PORT_SOME : 0u;
            st.servo_id = (m & 256u) != 0u ? "KST X10" : NULL;
            const bool on = ui_band_chip_rect(&st, UI_BAND_CHIP_PACK, NULL);
            CHECK(on || !st.link_up || st.node != UI_NODE_NONE);
            CHECK(!on || leftmost(&st) >= 270);
            CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_ARMED, NULL));
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(supply_and_the_menu_draw_the_pack)
{
    start(0u);
    static gfx_color_t px[1024 * 600];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 1024, 600, 1024);
    const gfx_rect_t tile = { 516, 292, 243, 20 };   /* the pack's line */
    const gfx_rect_t head = { 8, 74, 700, 28 };
    const gfx_color_t red = ui_theme_color(UI_C_DANGER);
    const gfx_color_t amber = ui_theme_color(UI_C_WARN);
    static const struct {
        uint16_t mv;
        bool     red, amber;
    } k[] = { { 15200u, false, false }, { 11600u, true, false },
              { 0u, false, true }, { 20000u, true, false } };
    supply_screen_set_model(false);
    supply_screen_set_pins(7, 6);
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int on = 0; on < 2; ++on) {
            supply_state_t st;
            memset(&st, 0, sizeof(st));
            st.online = on != 0;
            supply_screen_push(&st);
            char t[96];
            run(k[i].mv, 4000u);
            ui_router_set_alert(NULL);
            ui_router_goto(SCREEN_SUPPLY);
            ui_router_render(&c, 0);
            CHECK_EQ(has_color(&c, head, red), k[i].red);
            CHECK_EQ(has_color(&c, head, amber), k[i].amber);
            supply_screen_header_text(t, sizeof(t));
            CHECK(strstr(t, line()) != NULL);
            CHECK_EQ(strstr(t, TR(SUP_NOT_ANSWERING)) != NULL, on == 0);
            ui_router_goto(SCREEN_OVERVIEW);
            ui_router_render(&c, 0);
            CHECK_EQ(has_color(&c, tile, red), k[i].red);
            CHECK_EQ(has_color(&c, tile, amber), k[i].amber);
        }
    }
    /* The model's line, and no pins. */
    char t[96];
    supply_screen_set_model(true);
    ui_router_goto(SCREEN_SUPPLY);
    ui_router_render(&c, 0);
    supply_screen_header_text(t, sizeof(t));
    CHECK(strstr(t, line()) != NULL);
    pack_watch_tick(false, 0u, s_now);
    supply_screen_header_text(t, sizeof(t));
    CHECK(strstr(t, "PACK") == NULL);
}

TEST_CASE(prog5v_asks_6v_of_a_pack_and_15v_of_a_charger)
{
    start(0u);
    char t[24];
    prog5v_box_publish(2u, 21u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_publish_input(12000u);
    CHECK_EQ(prog5v_box_input_low_mv(), 12000u);
    prog5v_box_publish_pack(true);
    CHECK_EQ(prog5v_box_input_low_mv(), 0u);
    CHECK(prog5v_box_input_why() == NULL);
    prog5v_box_publish_input(PROG5V_PACK_MIN_MV);
    CHECK_EQ(prog5v_box_input_low_mv(), 0u);
    prog5v_box_publish_input(PROG5V_PACK_MIN_MV - 1u);
    CHECK_STR_EQ(prog5v_box_input_why(),
                 "INPUT 5.9V: NEEDS 6V. CHECK THE SUPPLY VOLTAGE");
    CHECK_STR_EQ(prog5v_box_input_tag(t, sizeof(t)), "INPUT 5.9V < 6V");
    char l[48];
    CHECK_STR_EQ(prog5v_box_text(1, l, sizeof(l)), "INPUT 5.9V: NEEDS 6V");
    prog5v_box_publish_pack(false);
    CHECK_STR_EQ(prog5v_box_input_tag(t, sizeof(t)), "INPUT 5.9V < 15V");
    prog5v_box_reset();
}

int main(void)
{
    RUN(off_says_nothing_at_any_voltage);
    RUN(low_from_12v0_after_3s);
    RUN(a_dip_under_3s_does_not_warn);
    RUN(the_sign_goes_at_12v4_after_3s);
    RUN(the_alert_comes_back_30s_after_it_left);
    RUN(the_return_waits_for_another_alert_to_leave);
    RUN(a_new_signs_alert_waits_for_anothers_and_follows_it);
    RUN(an_alert_owed_goes_with_its_sign);
    RUN(the_watchs_own_alert_makes_way_for_its_next);
    RUN(another_alert_over_the_packs_stays_and_the_packs_returns);
    RUN(a_held_alert_and_a_notice_are_not_covered);
    RUN(a_missing_readings_alert_waits_and_is_dropped);
    RUN(a_returned_reading_keeps_the_signs_alert);
    RUN(no_number_of_an_alert_gone_is_kept);
    RUN(no_reading_is_not_watched_and_said_once);
    RUN(a_lost_reading_keeps_the_sign);
    RUN(too_high_and_too_deep_are_named);
    RUN(switched_off_while_low_takes_all_back);
    RUN(the_splash_holds_the_alert_back);
    RUN(the_lines_in_en_and_de);
    RUN(the_revision_moves_with_either_figure);
    RUN(the_input_is_the_one_published);
    RUN(the_input_read_silent_while_the_rest_answers);
    RUN(the_clock_may_wrap);
    RUN(the_chip_is_red_and_its_box_names_the_volts);
    RUN(the_sign_stands_in_every_row);
    RUN(supply_and_the_menu_draw_the_pack);
    RUN(prog5v_asks_6v_of_a_pack_and_15v_of_a_charger);
    return test_summary("pack_watch");
}
