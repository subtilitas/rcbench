/**
 * @file test_supply_own.c
 * @brief The supply's owner, its commands and the ports that hold it
 *        (supply_own.h), by themselves: no screen, no link.
 *
 * Under test: which ON is taken and which OFF goes out, whose the output
 * is, the OFF owed for a leave under a hold and the ways it is sent or
 * taken back, two holders at once, the offer after a LEAVE, an output on
 * after a session (its owner's, and off behind the screen left) in any order
 * of words and readings, and the rules that hold after any order of events.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "run_digest.h"
#include "supply_own.h"

/** @brief The model under test. */
static supply_own_t o;

/** @brief A panel just started. */
static void fresh(void)
{
    memset(&o, 0, sizeof(o));
}

/**
 * @brief Collects what was asked.
 * @return the command, empty with nothing asked
 */
static supply_cmd_t taken(void)
{
    supply_cmd_t c;

    memset(&c, 0, sizeof(c));
    (void)supply_own_poll(&o, false, &c);
    return c;
}

/**
 * @brief The output switched on by a screen, collected and reported.
 * @param by the screen
 */
static void on_by(supply_by_t by)
{
    fresh();
    CHECK(supply_own_ask_on(&o, by));
    CHECK(taken().on);
    CHECK(supply_own_reported(&o, true));
    CHECK_EQ(o.owner, by);
}

TEST_CASE(an_on_is_live_from_the_ask_and_owned)
{
    fresh();
    CHECK(!supply_own_live(&o));
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_STICK));
    CHECK(supply_own_live(&o));
    CHECK(!o.on);
    const supply_cmd_t c = taken();
    CHECK(c.on && !c.off && !c.reset && !c.module_reset);
    CHECK(supply_own_live(&o));
    CHECK_EQ(o.owner, SUPPLY_BY_STICK);
    CHECK(supply_own_reported(&o, true));
    CHECK(!supply_own_reported(&o, true));
    CHECK(!o.on_asked);
    CHECK(supply_own_reported(&o, false));
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK_EQ(o.off_count, 1u);
    CHECK_EQ(o.off_asks, 0u);
}

TEST_CASE(an_off_outranks_an_on_in_either_order)
{
    fresh();
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    supply_own_ask_off(&o);
    CHECK(!supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(!supply_own_live(&o));
    supply_cmd_t c = taken();
    CHECK(c.off && !c.on);
    CHECK_EQ(o.off_asks, 1u);
    /* Collected, the next ON is taken. */
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    c = taken();
    CHECK(c.on && !c.off);
}

TEST_CASE(an_on_that_waits_for_the_clear_stays_and_the_rest_goes)
{
    supply_cmd_t c;

    fresh();
    CHECK(!supply_own_poll(&o, false, &c));
    CHECK(!supply_own_poll(&o, true, &c));
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(!supply_own_poll(&o, true, &c));
    CHECK(o.pending.on);
    supply_own_ask_reset(&o);
    CHECK(supply_own_poll(&o, true, &c));
    CHECK(c.reset && !c.on);
    CHECK(o.pending.on && !o.pending.reset);
    CHECK(supply_own_poll(&o, false, NULL));
    CHECK(!o.pending.on);
    CHECK(o.on_asked);
}

TEST_CASE(reset_pd_mini_goes_with_an_off_that_ends_no_run)
{
    fresh();
    supply_own_ask_module_reset(&o);
    CHECK(!supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    const supply_cmd_t c = taken();
    CHECK(c.module_reset && c.off && !c.on);
    CHECK_EQ(o.off_asks, 0u);
    /* Not under a port's hold. */
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    supply_own_ask_module_reset(&o);
    CHECK(!o.pending.module_reset && !o.pending.off);
}

TEST_CASE(a_stop_drops_an_on_wherever_it_is)
{
    fresh();
    CHECK(!supply_own_stop(&o));
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(supply_own_stop(&o));
    CHECK(!supply_own_live(&o));
    CHECK(!taken().on);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    /* Collected already: it stops counting as live. */
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(taken().on);
    CHECK(!supply_own_stop(&o));
    CHECK(!supply_own_live(&o));
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK_EQ(o.stops, 3u);
    /* And no ON comes back by itself. */
    for (int i = 0; i < 5; ++i) {
        (void)supply_own_on_coming(&o, false);
        (void)supply_own_reported(&o, false);
        CHECK(!taken().on);
    }
}

TEST_CASE(an_error_after_the_ask_leaves_no_on_behind)
{
    /* An error switches every output off: the control task drops the ON it
     * holds, or the output reads off again, and the screen's stop runs. */
    for (int landed = 0; landed < 2; ++landed) {
        fresh();
        CHECK(supply_own_ask_on(&o, SUPPLY_BY_SERVO));
        CHECK(taken().on);
        if (landed != 0) {
            CHECK(supply_own_reported(&o, true));
            CHECK(supply_own_reported(&o, false));
        }
        CHECK_EQ(supply_own_on_coming(&o, false), landed == 0);
        CHECK(!supply_own_live(&o));
        CHECK_EQ(o.owner, SUPPLY_BY_NONE);
        CHECK(!taken().on);
        supply_own_left(&o, SUPPLY_BY_SERVO);
        CHECK(!taken().off);
    }
    /* Not collected yet, the error's stop drops it. */
    fresh();
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SERVO));
    CHECK(supply_own_stop(&o));
    CHECK(!supply_own_poll(&o, false, NULL));
}

TEST_CASE(an_on_still_to_collect_counts_as_coming)
{
    fresh();
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(!supply_own_on_coming(&o, false));
    CHECK(supply_own_live(&o));
    CHECK(taken().on);
    CHECK(!supply_own_on_coming(&o, true));
    CHECK(supply_own_live(&o));
    CHECK(supply_own_on_coming(&o, false));
    CHECK(!supply_own_live(&o));
}

TEST_CASE(an_on_dropped_by_its_screen_is_nobodys)
{
    fresh();
    CHECK(!supply_own_drop_on(&o));
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(supply_own_drop_on(&o));
    supply_own_settle(&o);
    CHECK(!supply_own_live(&o));
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
}

TEST_CASE(only_the_owners_leave_switches_off)
{
    on_by(SUPPLY_BY_SERVO);
    supply_own_left(&o, SUPPLY_BY_NONE);
    supply_own_left(&o, SUPPLY_BY_SUPPLY);
    supply_own_left(&o, SUPPLY_BY_STICK);
    CHECK(!taken().off);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK(taken().off);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    /* The output still reads on: no second OFF for it. */
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK(!taken().off);
    /* An ON on its way is switched off too, collected or not. */
    for (int collected = 0; collected < 2; ++collected) {
        fresh();
        CHECK(supply_own_ask_on(&o, SUPPLY_BY_RECEIVER));
        if (collected != 0) {
            CHECK(taken().on);
        }
        supply_own_left(&o, SUPPLY_BY_RECEIVER);
        const supply_cmd_t c = taken();
        CHECK(c.off && !c.on);
    }
}

TEST_CASE(a_claim_takes_only_an_output_on_that_is_nobodys)
{
    fresh();
    supply_own_claim(&o, SUPPLY_BY_SERVO);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    (void)supply_own_reported(&o, true);
    supply_own_ask_off(&o);
    supply_own_claim(&o, SUPPLY_BY_SERVO);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK(taken().off);
    supply_own_claim(&o, SUPPLY_BY_SERVO);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
    supply_own_claim(&o, SUPPLY_BY_SUPPLY);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
}

TEST_CASE(a_port_that_takes_the_supply_drops_an_on_not_collected)
{
    fresh();
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_KST, true), SUPPLY_HOLD_TAKEN);
    CHECK(!supply_own_live(&o));
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK(!supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(!taken().on);
    /* One collected is on the wire and stays asked, its owner with it. */
    fresh();
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
    CHECK(taken().on);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_KST, true), SUPPLY_HOLD_TAKEN);
    CHECK(supply_own_live(&o));
    CHECK_EQ(o.owner, SUPPLY_BY_SUPPLY);
}

TEST_CASE(two_holders_at_once_hold_until_the_last_lets_go)
{
    static const supply_hold_t k[][2] = {
        { SUPPLY_HOLD_KST, SUPPLY_HOLD_HITEC },
        { SUPPLY_HOLD_KST, SUPPLY_HOLD_PAGE },
        { SUPPLY_HOLD_HITEC, SUPPLY_HOLD_PAGE },
    };

    for (size_t n = 0; n < sizeof(k) / sizeof(k[0]); ++n) {
        for (int first = 0; first < 2; ++first) {
            on_by(SUPPLY_BY_SERVO);
            CHECK_EQ(supply_own_hold(&o, k[n][0], true), SUPPLY_HOLD_TAKEN);
            CHECK_EQ(supply_own_hold(&o, k[n][1], true), SUPPLY_HOLD_SAME);
            CHECK_EQ(supply_own_hold(&o, k[n][1], true), SUPPLY_HOLD_SAME);
            supply_own_left(&o, SUPPLY_BY_SERVO);
            CHECK(o.off_owed);
            /* One lets go: the other's session still runs, and no OFF cuts
             * it. */
            CHECK_EQ(supply_own_hold(&o, k[n][first], false),
                     SUPPLY_HOLD_SAME);
            CHECK(supply_own_port_held(&o));
            CHECK(!supply_own_ask_on(&o, SUPPLY_BY_SUPPLY));
            CHECK(!taken().off);
            CHECK(o.off_owed);
            CHECK_EQ(supply_own_hold(&o, k[n][1 - first], false),
                     SUPPLY_HOLD_LET_GO);
            CHECK(!supply_own_port_held(&o));
            CHECK(taken().off);
            CHECK(!o.off_owed);
        }
    }
}

TEST_CASE(ports_on_their_own_supply_hold_by_the_page_only)
{
    fresh();
    CHECK_EQ(supply_own_ports_own(&o, true), SUPPLY_HOLD_SAME);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_KST, true), SUPPLY_HOLD_SAME);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_HITEC, true), SUPPLY_HOLD_SAME);
    CHECK(!supply_own_port_held(&o));
    CHECK(supply_own_ask_on(&o, SUPPLY_BY_SERVO));
    CHECK(taken().on);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_PAGE, true), SUPPLY_HOLD_TAKEN);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_PAGE, false),
             SUPPLY_HOLD_LET_GO);
    /* The words still stand: back on the PD mini they hold. */
    CHECK_EQ(supply_own_ports_own(&o, false), SUPPLY_HOLD_TAKEN);
    CHECK_EQ(supply_own_ports_own(&o, true), SUPPLY_HOLD_LET_GO);
}

TEST_CASE(a_session_on_the_ports_own_supply_is_none_of_this_output)
{
    /* The programmer's session runs from the ports' own supply while an ESC
     * session has the page: SERVO left takes no output over, and one that
     * reads off is nobody's. */
    fresh();
    (void)supply_own_ports_own(&o, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    (void)supply_own_reported(&o, true);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK(!o.off_owed);
    on_by(SUPPLY_BY_STICK);
    (void)supply_own_ports_own(&o, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    (void)supply_own_reported(&o, false);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
}

TEST_CASE(an_off_owed_is_taken_back_by_its_screen_only)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    supply_own_entered(&o, SUPPLY_BY_SUPPLY);
    CHECK(o.off_owed);
    supply_own_entered(&o, SUPPLY_BY_SERVO);
    CHECK(!o.off_owed);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_KST, false), SUPPLY_HOLD_LET_GO);
    CHECK(!taken().off);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
}

TEST_CASE(a_stops_off_owed_is_nobodys_to_take_back)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    supply_own_give_up(&o);
    supply_own_off_for_good(&o, SUPPLY_BY_SERVO);
    supply_own_entered(&o, SUPPLY_BY_SERVO);
    CHECK(o.off_owed && o.gave_up);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    CHECK(taken().off);
    CHECK(!o.for_good && !o.gave_up);
    /* With no hold the OFF goes at once and nothing stays behind. */
    on_by(SUPPLY_BY_SERVO);
    supply_own_off_for_good(&o, SUPPLY_BY_SERVO);
    CHECK(taken().off);
    CHECK(!o.for_good);
}

TEST_CASE(an_off_owed_goes_in_the_gap_of_a_power_cycle_once)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    supply_own_off_for_good(&o, SUPPLY_BY_SERVO);
    supply_own_settle(&o);
    CHECK(!taken().off);
    (void)supply_own_reported(&o, false);
    CHECK(taken().off);
    CHECK(o.off_owed && o.off_cut && o.for_good);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
    (void)supply_own_reported(&o, false);
    CHECK(!taken().off);
    /* And again as the port lets go: the cycle's ON may have come first. */
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    CHECK(taken().off);
    CHECK(!o.off_cut);
}

TEST_CASE(a_connect_given_up_gets_its_off_with_the_output_on)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    supply_own_give_up(&o);
    supply_own_settle(&o);
    CHECK(o.on);
    CHECK(taken().off);
    supply_own_settle(&o);
    CHECK(!taken().off);
    /* The next session's CONNECT is its own. */
    supply_own_entered(&o, SUPPLY_BY_SERVO);
    CHECK(!o.gave_up);
}

TEST_CASE(servo_left_before_its_connects_on_owes_the_off)
{
    fresh();
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
    CHECK(o.off_owed);
    supply_own_settle(&o);
    CHECK(taken().off);
    /* Under an ESC session, which the page alone reports, SERVO has none. */
    fresh();
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK(!o.off_owed);
}

TEST_CASE(a_page_hold_owes_an_off_only_for_an_output_that_can_be_on)
{
    on_by(SUPPLY_BY_STICK);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    supply_own_left(&o, SUPPLY_BY_STICK);
    CHECK(o.off_owed);
    /* It reads off: nothing is owed any more, and nothing is sent. */
    (void)supply_own_reported(&o, false);
    CHECK(!o.off_owed);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, false);
    CHECK(!taken().off);
}

TEST_CASE(an_owned_output_that_read_off_as_the_port_let_go_is_switched_off)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    (void)supply_own_reported(&o, false);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    CHECK(o.unsure);
    /* The session's ON may not have been read: the owner stays. */
    (void)supply_own_reported(&o, false);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK(taken().off);
    CHECK(!o.unsure);
}

TEST_CASE(a_reading_on_or_a_new_hold_ends_the_doubt)
{
    for (int how = 0; how < 2; ++how) {
        on_by(SUPPLY_BY_SERVO);
        (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
        (void)supply_own_reported(&o, false);
        (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
        CHECK(o.unsure);
        if (how == 0) {
            (void)supply_own_reported(&o, true);
            CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
        } else {
            (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
            CHECK_EQ(o.owner, SUPPLY_BY_NONE);
        }
        CHECK(!o.unsure);
    }
}

TEST_CASE(after_a_panel_restart_an_output_on_goes_off_as_a_screen_is_left)
{
    /* The model starts anew, the output has stayed on. */
    fresh();
    CHECK(supply_own_reported(&o, true));
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
    CHECK(supply_own_live(&o));
    supply_own_left(&o, SUPPLY_BY_SUPPLY);
    CHECK(!taken().off);
    CHECK(supply_own_left_nobodys(&o, false));
    CHECK(taken().off);
    CHECK_EQ(o.off_asks, 1u);
    /* A port still holding it, read off in its cycle and let go: no owner,
     * so no doubt about one. */
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    (void)supply_own_reported(&o, false);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, false);
    CHECK(!o.unsure);
    /* Under a servo session SERVO's leave takes it over: its OFF goes. */
    fresh();
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    (void)supply_own_reported(&o, true);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK(o.off_owed);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    CHECK(!o.unsure);
    CHECK(taken().off);
    /* The operator's OFF works whoever owns it. */
    fresh();
    (void)supply_own_reported(&o, true);
    supply_own_ask_off(&o);
    CHECK(taken().off);
}

/** @brief An output on that nobody owns: a panel just started. */
static void on_of_nobody(void)
{
    fresh();
    (void)supply_own_reported(&o, true);
}

TEST_CASE(an_output_of_nobodys_stays_while_something_holds_it)
{
    /* A run or PASS-THROUGH; as it ends the next leave switches off. */
    on_of_nobody();
    CHECK(!supply_own_left_nobodys(&o, true));
    CHECK(!taken().off);
    CHECK(supply_own_left_nobodys(&o, false));
    CHECK(taken().off);
    /* A port of any programmer. */
    static const supply_hold_t k_who[] = { SUPPLY_HOLD_KST, SUPPLY_HOLD_HITEC,
                                           SUPPLY_HOLD_PAGE };
    for (size_t i = 0; i < sizeof(k_who) / sizeof(k_who[0]); ++i) {
        on_of_nobody();
        (void)supply_own_hold(&o, k_who[i], true);
        CHECK(!supply_own_left_nobodys(&o, false));
        CHECK(!taken().off);
        (void)supply_own_hold(&o, k_who[i], false);
        CHECK(supply_own_left_nobodys(&o, false));
        CHECK(taken().off);
    }
    /* A screen's own is that screen's, and an output off is left alone. */
    static const supply_by_t k_by[] = { SUPPLY_BY_SUPPLY, SUPPLY_BY_SERVO,
                                        SUPPLY_BY_STICK, SUPPLY_BY_RECEIVER };
    for (size_t i = 0; i < sizeof(k_by) / sizeof(k_by[0]); ++i) {
        on_by(k_by[i]);
        CHECK(!supply_own_left_nobodys(&o, false));
        CHECK(!taken().off);
        fresh();
        CHECK(supply_own_ask_on(&o, k_by[i]));
        CHECK(!supply_own_left_nobodys(&o, false));
        CHECK(taken().on);
    }
    fresh();
    CHECK(!supply_own_left_nobodys(&o, false));
    CHECK(!taken().off);
}

TEST_CASE(an_off_on_its_way_is_not_asked_again)
{
    /* The output still reads on after the owner's OFF: it has no owner, and
     * the OFF was asked for already. */
    on_by(SUPPLY_BY_SERVO);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK(!supply_own_left_nobodys(&o, false));
    CHECK(taken().off);
    CHECK(!supply_own_left_nobodys(&o, false));
    CHECK(!taken().off);
    /* Read off, and on again by nobody here. */
    (void)supply_own_reported(&o, false);
    (void)supply_own_reported(&o, true);
    CHECK(supply_own_left_nobodys(&o, false));
    CHECK(taken().off);
    /* One asked under a port's hold may not have gone: the leave after the
     * hold asks it. */
    on_of_nobody();
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    supply_own_ask_off(&o);
    CHECK(taken().off);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, false);
    CHECK(supply_own_left_nobodys(&o, false));
    CHECK(taken().off);
}

/**
 * @brief A port's hold over an output that stays on, ended by a LEAVE.
 * @param who the programmer
 */
static void left_by(supply_hold_t who)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, who, true);
    supply_own_leave_done(&o, who);
    CHECK_EQ(supply_own_hold(&o, who, false), SUPPLY_HOLD_LET_GO);
}

TEST_CASE(a_leave_arms_the_offer_and_no_other_end_does)
{
    left_by(SUPPLY_HOLD_KST);
    supply_own_offer_arm(&o, true);
    CHECK(supply_own_offer_stands(&o, true));
    left_by(SUPPLY_HOLD_HITEC);
    supply_own_offer_arm(&o, true);
    CHECK(supply_own_offer_stands(&o, true));
    supply_own_offer_end(&o);
    CHECK(!supply_own_offer_stands(&o, true));
    /* The set points do not fit. */
    left_by(SUPPLY_HOLD_KST);
    supply_own_offer_arm(&o, false);
    CHECK(!supply_own_offer_stands(&o, true));
    /* No LEAVE. */
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    supply_own_offer_arm(&o, true);
    CHECK(!supply_own_offer_stands(&o, true));
    /* A LEAVE before this hold, or the other programmer's. */
    on_by(SUPPLY_BY_SERVO);
    supply_own_leave_done(&o, SUPPLY_HOLD_KST);
    supply_own_leave_done(&o, SUPPLY_HOLD_HITEC);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    supply_own_offer_arm(&o, true);
    CHECK(!supply_own_offer_stands(&o, true));
    /* The page lets go after the programmer's LEAVE: it counts. */
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    supply_own_leave_done(&o, SUPPLY_HOLD_HITEC);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_HITEC, false),
             SUPPLY_HOLD_SAME);
    CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_PAGE, false),
             SUPPLY_HOLD_LET_GO);
    supply_own_offer_arm(&o, true);
    CHECK(supply_own_offer_stands(&o, true));
    /* The ports turn to their own supply: no LEAVE. */
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    supply_own_leave_done(&o, SUPPLY_HOLD_KST);
    (void)supply_own_hold(&o, SUPPLY_HOLD_KST, false);
    CHECK_EQ(supply_own_ports_own(&o, true), SUPPLY_HOLD_LET_GO);
    supply_own_offer_arm(&o, true);
    CHECK(!supply_own_offer_stands(&o, true));
}

TEST_CASE(the_offer_ends_with_the_run_it_was_made_for)
{
    for (int how = 0; how < 6; ++how) {
        left_by(SUPPLY_HOLD_KST);
        supply_own_offer_arm(&o, true);
        CHECK(supply_own_offer_stands(&o, true));
        switch (how) {
        case 0:
            /* Collected before anyone asks for the offer. */
            supply_own_ask_off(&o);
            CHECK(taken().off);
            break;
        case 1:
            (void)supply_own_stop(&o);
            break;
        case 2:
            /* Off and on again between two frames. */
            (void)supply_own_reported(&o, false);
            (void)supply_own_reported(&o, true);
            break;
        case 3:
            (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
            (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, false);
            break;
        case 4:
            CHECK(!supply_own_offer_stands(&o, false));
            break;
        default:
            supply_own_ask_module_reset(&o);
            break;
        }
        CHECK(!supply_own_offer_stands(&o, true));
        /* For good. */
        (void)taken();
        CHECK(!supply_own_offer_stands(&o, true));
    }
}

TEST_CASE(a_session_counts_until_the_last_word_lets_go)
{
    static const supply_hold_t k[2] = { SUPPLY_HOLD_HITEC, SUPPLY_HOLD_KST };

    /* The programmer lets go while the output reads off from its cycle, the
     * page after it; SERVO is left at each of the three points, or at the
     * end of them. */
    for (int who = 0; who < 2; ++who) {
        for (int left = 0; left < 4; ++left) {
            on_by(SUPPLY_BY_SERVO);
            (void)supply_own_hold(&o, k[who], true);
            (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
            (void)supply_own_reported(&o, false);
            if (left == 0) {
                supply_own_left(&o, SUPPLY_BY_SERVO);
                supply_own_settle(&o);
                CHECK(taken().off);
            }
            CHECK_EQ(supply_own_hold(&o, k[who], false), SUPPLY_HOLD_SAME);
            (void)supply_own_reported(&o, false);
            CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
            if (left == 1) {
                supply_own_left(&o, SUPPLY_BY_SERVO);
                CHECK(o.off_owed);
                supply_own_settle(&o);
                CHECK(taken().off);
            }
            CHECK_EQ(supply_own_hold(&o, SUPPLY_HOLD_PAGE, false),
                     SUPPLY_HOLD_LET_GO);
            (void)supply_own_reported(&o, false);
            if (left == 2) {
                CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
                supply_own_left(&o, SUPPLY_BY_SERVO);
            }
            if (left < 3) {
                /* Once more as the last word went, or now. */
                CHECK(taken().off);
                continue;
            }
            (void)supply_own_reported(&o, true);
            CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
            supply_own_left(&o, SUPPLY_BY_SERVO);
            CHECK(taken().off);
        }
    }
    /* The next hold is no servo session. */
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, false);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    (void)supply_own_reported(&o, false);
    CHECK_EQ(o.owner, SUPPLY_BY_NONE);
}

/**
 * @brief A random power cycle that ends a session both words told of, on a
 *        supply as it is: words, readings, the OFFs and SERVO's leave come
 *        in any order they can.
 *
 * The page's word and a reading of the output come in one read, the word on
 * the screen first (hitec_publish(), then the 50ms sample).  An OFF
 * switches the output off, and refuses the session's ON until its end.
 *
 * @param by_left SERVO is left at a random step, else after the last
 * @return whether the output was on at the last step
 */
static bool session_walk(bool by_left)
{
    enum { STEPS = 60 };
    const unsigned leave_at = by_left ? digest_rnd((unsigned)STEPS) : STEPS;
    const unsigned off_at = 5u + digest_rnd(15u);
    const unsigned on_at = off_at + 1u + digest_rnd(15u);
    const unsigned end_at = on_at + 1u + digest_rnd(5u);
    bool real = true, refuse = false, page = true;
    bool read = true, told = true;

    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    for (unsigned i = 0u; i < STEPS; ++i) {
        const bool last = i + 1u == STEPS;
        const bool held = i < end_at;

        if (i == off_at) {
            real = false;
        }
        if (i == on_at) {
            real = !refuse;
        }
        if (last || digest_rnd(4u) == 0u) {
            page = held;                    /* the page read */
            read = real;
        }
        if (last || digest_rnd(2u) == 0u) {
            (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, held);
        }
        if (last || digest_rnd(2u) == 0u) {
            (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, page);
            told = read;
        }
        if (last || digest_rnd(2u) == 0u) {
            (void)supply_own_reported(&o, told);
        }
        if (i == leave_at) {
            supply_own_left(&o, SUPPLY_BY_SERVO);
        } else if (i < leave_at && supply_own_port_held(&o)) {
            supply_own_claim(&o, SUPPLY_BY_SERVO);
        }
        if (taken().off) {
            real = false;
            refuse = held;
        }
    }
    CHECK(!supply_own_port_held(&o));
    return real;
}

TEST_CASE(no_output_stays_on_nobodys_or_behind_servo_after_a_session)
{
    unsigned nobodys = 0u, left_on = 0u, on = 0u;

    digest_seed = 13281328u;
    for (unsigned i = 0u; i < 50000u; ++i) {
        if (session_walk(false)) {
            ++on;
            nobodys += o.owner != SUPPLY_BY_SERVO ? 1u : 0u;
        }
        left_on += session_walk(true) ? 1u : 0u;
    }
    CHECK_EQ(on, 50000u);
    CHECK_EQ(nobodys, 0u);
    CHECK_EQ(left_on, 0u);
}

/**
 * @brief Every order of what can come during a session SERVO switched on:
 *        the two words let go one after the other, the output read off and
 *        on, the screens settled, the module polled.
 *
 * While either word stands the output stays SERVO's and no OFF goes out:
 * an output that is on becomes nobody's in no order, and none ends the
 * session under the person.
 *
 * @param at    the model before the step
 * @param words bit 0 the programmer's word stands, bit 1 the page's
 * @param depth steps still to take
 * @return how many orders were walked
 */
static unsigned session_orders(const supply_own_t *at, unsigned words,
                               unsigned depth)
{
    if (depth == 0u || words == 0u) {
        return 1u;
    }
    unsigned n = 0u;
    for (unsigned op = 0u; op < 6u; ++op) {
        unsigned left = words;
        o = *at;
        switch (op) {
        case 0u:
            left &= ~1u;
            (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, false);
            break;
        case 1u:
            left &= ~2u;
            (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, false);
            break;
        case 2u: (void)supply_own_reported(&o, false); break;
        case 3u: (void)supply_own_reported(&o, true);  break;
        case 4u: supply_own_settle(&o);                break;
        default: break;                         /* polled alone */
        }
        CHECK(!taken().off);
        if (left != 0u) {
            CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
            CHECK(supply_own_port_held(&o));
        }
        const supply_own_t next = o;
        n += session_orders(&next, left, depth - 1u);
    }
    return n;
}

TEST_CASE(no_order_of_a_sessions_words_and_readings_switches_it_off)
{
    on_by(SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, true);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, true);
    const supply_own_t begun = o;
    CHECK(session_orders(&begun, 3u, 7u) > 100000u);

    /* The one order asked about: the programmer's word goes first, the page
     * still holds the port, the output reads off from the power cycle, the
     * page lets go, and the ON is read last.  Leaving SERVO switches it
     * off. */
    o = begun;
    (void)supply_own_hold(&o, SUPPLY_HOLD_HITEC, false);
    (void)supply_own_reported(&o, false);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
    (void)supply_own_hold(&o, SUPPLY_HOLD_PAGE, false);
    (void)supply_own_reported(&o, true);
    CHECK(!taken().off);
    CHECK_EQ(o.owner, SUPPLY_BY_SERVO);
    supply_own_left(&o, SUPPLY_BY_SERVO);
    CHECK(taken().off);
}

/** @brief The words of a random walk as the walk knows them. */
typedef struct {
    bool asked;     /**< an ON taken since the last stop, OFF or poll */
    bool held;      /**< a port held the supply before the event      */
    bool owed;      /**< an OFF was owed before it                    */
} walk_t;

/**
 * @brief One random event on the model.
 * @param op which, 0 to 19
 * @param w  what the walk knows, kept
 */
static void event(unsigned op, walk_t *w)
{
    static const supply_hold_t who[] = { SUPPLY_HOLD_KST, SUPPLY_HOLD_HITEC,
                                         SUPPLY_HOLD_PAGE };
    const supply_by_t by = (supply_by_t)digest_rnd(5u);
    const uint32_t asks = o.off_asks;
    supply_cmd_t c;

    switch (op) {
    case 0: case 1: case 2: {
        const bool free_now = !w->held && !o.pending.off;
        CHECK_EQ(supply_own_ask_on(&o, by), free_now);
        w->asked = w->asked || free_now;
        break;
    }
    case 3:
        supply_own_ask_off(&o);
        CHECK(!supply_own_live(&o) || o.on);
        w->asked = false;
        break;
    case 4: case 5: case 6:
        memset(&c, 0, sizeof(c));
        (void)supply_own_poll(&o, digest_rnd(4u) == 0u, &c);
        CHECK(!(c.on && c.off));
        CHECK(!c.on || w->asked);
        w->asked = w->asked && !c.on;
        break;
    case 7: case 8:  (void)supply_own_reported(&o, true);  break;
    case 9:          (void)supply_own_reported(&o, false); break;
    case 10:
        (void)supply_own_stop(&o);
        CHECK(!o.pending.on && !o.on_asked);
        w->asked = false;
        break;
    case 11:         supply_own_left(&o, by);              break;
    case 12:         supply_own_left(&o, SUPPLY_BY_SERVO); break;
    case 13:
        supply_own_entered(&o, by);
        CHECK(!(w->owed && o.for_good) || o.off_owed);
        break;
    case 14:         supply_own_off_for_good(&o, by);      break;
    case 15:         supply_own_claim(&o, by);             break;
    case 16:         supply_own_give_up(&o);               break;
    case 17: case 18: {
        const supply_hold_change_t ch =
            supply_own_hold(&o, who[digest_rnd(3u)], digest_rnd(2u) != 0u);
        if (ch == SUPPLY_HOLD_LET_GO && w->owed) {
            CHECK_EQ(o.off_asks, asks + 1u);
            CHECK(o.pending.off);
        }
        CHECK_EQ(ch == SUPPLY_HOLD_SAME, w->held == supply_own_port_held(&o));
        break;
    }
    default:
        (void)supply_own_on_coming(&o, digest_rnd(2u) != 0u);
        break;
    }
}

TEST_CASE(the_rules_hold_after_any_order_of_events)
{
    walk_t w = { false, false, false };
    unsigned let_go_owed = 0u;

    digest_seed = 20261224u;
    fresh();
    for (int i = 0; i < 200000; ++i) {
        w.held = supply_own_port_held(&o);
        w.owed = o.off_owed;
        event(digest_rnd(20u), &w);
        if (w.held && w.owed && !supply_own_port_held(&o)) {
            ++let_go_owed;
        }
        /* Never both, never an ON under a hold. */
        CHECK(!(o.pending.on && o.pending.off));
        CHECK(!(o.pending.on && supply_own_port_held(&o)));
        /* An ON waiting is one taken since the last stop, OFF or poll. */
        CHECK(!o.pending.on || w.asked);
        /* An OFF is owed under a hold only. */
        CHECK(!o.off_owed || supply_own_port_held(&o));
        if (!o.pending.on) {
            w.asked = false;
        }
    }
    /* The walk has been where the rules matter. */
    CHECK(let_go_owed > 100u);
}

int main(void)
{
    RUN(an_on_is_live_from_the_ask_and_owned);
    RUN(an_off_outranks_an_on_in_either_order);
    RUN(an_on_that_waits_for_the_clear_stays_and_the_rest_goes);
    RUN(reset_pd_mini_goes_with_an_off_that_ends_no_run);
    RUN(a_stop_drops_an_on_wherever_it_is);
    RUN(an_error_after_the_ask_leaves_no_on_behind);
    RUN(an_on_still_to_collect_counts_as_coming);
    RUN(an_on_dropped_by_its_screen_is_nobodys);
    RUN(only_the_owners_leave_switches_off);
    RUN(a_claim_takes_only_an_output_on_that_is_nobodys);
    RUN(a_port_that_takes_the_supply_drops_an_on_not_collected);
    RUN(two_holders_at_once_hold_until_the_last_lets_go);
    RUN(ports_on_their_own_supply_hold_by_the_page_only);
    RUN(a_session_on_the_ports_own_supply_is_none_of_this_output);
    RUN(an_off_owed_is_taken_back_by_its_screen_only);
    RUN(a_stops_off_owed_is_nobodys_to_take_back);
    RUN(an_off_owed_goes_in_the_gap_of_a_power_cycle_once);
    RUN(a_connect_given_up_gets_its_off_with_the_output_on);
    RUN(servo_left_before_its_connects_on_owes_the_off);
    RUN(a_page_hold_owes_an_off_only_for_an_output_that_can_be_on);
    RUN(an_owned_output_that_read_off_as_the_port_let_go_is_switched_off);
    RUN(a_reading_on_or_a_new_hold_ends_the_doubt);
    RUN(an_output_of_nobodys_stays_while_something_holds_it);
    RUN(an_off_on_its_way_is_not_asked_again);
    RUN(after_a_panel_restart_an_output_on_goes_off_as_a_screen_is_left);
    RUN(a_leave_arms_the_offer_and_no_other_end_does);
    RUN(the_offer_ends_with_the_run_it_was_made_for);
    RUN(a_session_counts_until_the_last_word_lets_go);
    RUN(no_output_stays_on_nobodys_or_behind_servo_after_a_session);
    RUN(no_order_of_a_sessions_words_and_readings_switches_it_off);
    RUN(the_rules_hold_after_any_order_of_events);
    return test_summary("supply_own");
}
