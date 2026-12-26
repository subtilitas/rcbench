/**
 * @file test_supply_on_grey.c
 * @brief SUPPLY's OUTPUT ON is green only where its press begins a hold: with
 *        no reading of the PD mini, or a programming port holding the supply,
 *        it is grey, the press puts the reason in the alert band and no ON is
 *        asked.  OUTPUT OFF stays red and acts on the press either way.
 *
 * Cases:
 * - no_green_output_on_whose_first_check_fails
 * - a_supply_gone_quiet_under_the_hold_ends_it_with_the_reason
 * - output_off_acts_on_the_press_with_no_reading
 * - the_button_alone_is_drawn_again_as_the_reading_goes_and_comes
 *
 * SPDX-License-Identifier: MIT
 */

#include "supply_screen_rig.h"

#include "band_rig.h"

/** @brief A sample arrives.  @param online whether the supply answers */
static void sample(bool online)
{
    supply_state_t st = reading(0.0f, 0.0f);

    st.online = online;
    supply_screen_push(&st);
}

/** @brief The fill of the output button in buffer 0 as an ordinary frame
 *         leaves it, at its left edge.  @return the pixel */
static gfx_color_t out_px(void)
{
    const size_t row = (size_t)(OUT_Y - 16) * W;    /* over the label */
    int x = OUT_X;

    scr->render(&cv, 0);
    /* Left from the middle to the footer's ground, then 6px back in: the
     * fill, clear of the label and the corner. */
    const gfx_color_t ground = fb[row + 2];
    while (x > 2 && fb[row + (size_t)x] != ground) {
        --x;
    }
    return fb[row + (size_t)(x + 6)];
}

/** @brief Whether an ON was asked since the last poll.  @return then */
static bool asked_on(void)
{
    supply_cmd_t c;
    bool on = false;

    while (supply_screen_poll_cmd(&c)) {
        on = on || c.on;
    }
    return on;
}

TEST_CASE(no_green_output_on_whose_first_check_fails)
{
    static const struct {
        bool online, held;
        ui_text_id_t said;
    } k[] = {
        { true, false, TX_SUP_ONLINE },
        { false, false, TX_SUP_ON_NOT_ANSWERING },
        { true, true, TX_SUP_HELD_REFUSED },
    };

    band_live();
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const bool takes = k[i].online && !k[i].held;

        fresh();
        sample(k[i].online);
        supply_screen_set_held(SUPPLY_HOLD_KST, k[i].held);
        ui_router_set_alert(NULL);
        CHECK_EQ(out_px() == ui_action_fill(UI_ACTION_AVAILABLE), takes);
        ev(OUT_X, OUT_Y, TOUCH_EVENT_DOWN, 1);
        CHECK_EQ(supply_screen_output_held(), takes);
        CHECK_STR_EQ(band(), takes ? "" : ui_tr(k[i].said));
        tick_for(HOLD_TICKS);
        ev(OUT_X, OUT_Y, TOUCH_EVENT_UP, 1);
        CHECK_EQ(asked_on(), takes);
        supply_screen_set_held(SUPPLY_HOLD_KST, false);
    }
}

TEST_CASE(a_supply_gone_quiet_under_the_hold_ends_it_with_the_reason)
{
    band_live();
    fresh();
    sample(true);
    ui_router_set_alert(NULL);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_DOWN, 1);
    tick_for(HOLD_TICKS / 2);
    CHECK(supply_screen_output_held());
    sample(false);
    tick_for(1);
    CHECK(!supply_screen_output_held());
    CHECK_STR_EQ(band(), TR(SUP_ON_NOT_ANSWERING));
    /* Back with the finger still down: a new press is needed. */
    sample(true);
    tick_for(HOLD_TICKS);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_UP, 1);
    CHECK(!asked_on());
}

TEST_CASE(output_off_acts_on_the_press_with_no_reading)
{
    fresh();
    sample(true);
    hold_on();
    drain();
    supply_screen_set_output(true);
    tick_for(20);                       /* the hold's flash is over */
    sample(false);
    CHECK_EQ(out_px(), ui_action_fill(UI_ACTION_ACTIVE));
    ev(OUT_X, OUT_Y, TOUCH_EVENT_DOWN, 1);
    supply_cmd_t c;
    CHECK(supply_screen_poll_cmd(&c));
    CHECK(c.off);
    ev(OUT_X, OUT_Y, TOUCH_EVENT_UP, 1);
}

TEST_CASE(the_button_alone_is_drawn_again_as_the_reading_goes_and_comes)
{
    fresh();
    sample(true);
    supply_invalidate();
    CHECK_EQ(out_px(), ui_action_fill(UI_ACTION_AVAILABLE));
    sample(false);
    CHECK(out_px() != ui_action_fill(UI_ACTION_AVAILABLE));
    sample(true);
    CHECK_EQ(out_px(), ui_action_fill(UI_ACTION_AVAILABLE));
}

int main(void)
{
    RUN(no_green_output_on_whose_first_check_fails);
    RUN(a_supply_gone_quiet_under_the_hold_ends_it_with_the_reason);
    RUN(output_off_acts_on_the_press_with_no_reading);
    RUN(the_button_alone_is_drawn_again_as_the_reading_goes_and_comes);
    free(fb);
    free(fb2);
    return test_summary("supply_on_grey");
}
