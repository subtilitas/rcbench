/**
 * @file
 * @brief The servo node's touch (firmware/node/main/node_srv_touch.c): the
 *        press, the tap, the 2s hold and what each does on the screen.
 *
 * The failures this is about: a hold that fires a read early or late, fires
 * twice or after the finger left, a short gap in the reads that splits one
 * press into two, a tap on a tile that opens the wrong channel, and the
 * clock's wrap inside a press.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "node_srv_touch.h"
#include "node_srv_view.h"

/**
 * @brief Hold a finger down from @p t0, read every 20ms and once more at
 *        @p t0 + @p last.
 * @param t The touch.  @param t0 The press's start.  @param last The last read.
 * @return The hold's event count.
 */
static unsigned hold_until(nss_touch_t *t, uint32_t t0, uint32_t last)
{
    unsigned holds = 0u;
    CHECK_EQ(nss_touch_step(t, true, 10, 10, t0), NSS_EV_PRESS);
    for (uint32_t ms = 20u; ms < last; ms += 20u) {
        holds += nss_touch_step(t, true, 10, 10, t0 + ms) == NSS_EV_HOLD ? 1u : 0u;
    }
    holds += nss_touch_step(t, true, 10, 10, t0 + last) == NSS_EV_HOLD ? 1u : 0u;
    return holds;
}

TEST_CASE(the_hold_fires_at_2000ms_and_not_at_1999ms)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(hold_until(&t, 1000u, 1999u), 0u);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u + 2000u), NSS_EV_HOLD);
    /* Once per press, never again while held. */
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u + 2020u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 10, 10, 1000u + 9000u), NSS_EV_NONE);
    /* The release after a hold is no tap. */
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 1000u + 9060u), NSS_EV_NONE);
    CHECK(!t.down);
}

TEST_CASE(a_release_at_1999ms_is_a_tap_and_never_a_hold)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(hold_until(&t, 0u, 1999u), 0u);
    /* The finger gone after the read at 1999ms: no read sees it at 2000. */
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2019u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2058u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2059u), NSS_EV_TAP);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 2079u), NSS_EV_NONE);
}

TEST_CASE(the_press_comes_on_the_first_read_and_a_gap_under_60ms_keeps_it)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 0u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 200, 100, 20u), NSS_EV_PRESS);
    CHECK_EQ(t.x, 200);
    CHECK_EQ(t.y, 100);
    /* Two missed reads inside 60ms: still the press, no second PRESS. */
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 40u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 60u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, true, 5, 5, 79u), NSS_EV_NONE);
    CHECK_EQ(t.x, 200);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 138u), NSS_EV_NONE);
    CHECK_EQ(nss_touch_step(&t, false, 0, 0, 139u), NSS_EV_TAP);
    CHECK_EQ(nss_touch_step(&t, true, 1, 1, 160u), NSS_EV_PRESS);
}

TEST_CASE(the_bar_fills_from_300ms_and_ends_with_the_hold)
{
    nss_touch_t t;
    nss_touch_init(&t);
    CHECK_EQ(nss_touch_progress(&t, 0u), 0u);
    (void)nss_touch_step(&t, true, 1, 1, 100u);
    CHECK_EQ(nss_touch_progress(&t, 399u), 0u);
    CHECK_EQ(nss_touch_progress(&t, 400u), 150u);
    CHECK_EQ(nss_touch_progress(&t, 1100u), 500u);
    CHECK_EQ(nss_touch_progress(&t, 2099u), 999u);
    CHECK_EQ(nss_touch_progress(&t, 5000u), 1000u);
    (void)nss_touch_step(&t, true, 1, 1, 2100u);
    CHECK_EQ(nss_touch_progress(&t, 2100u), 0u);
}

TEST_CASE(a_hold_across_the_clock_wrap_fires_on_time)
{
    nss_touch_t t;
    nss_touch_init(&t);
    const uint32_t t0 = 0xFFFFFF00u;
    CHECK_EQ(hold_until(&t, t0, 1999u), 0u);
    CHECK_EQ(nss_touch_step(&t, true, 1, 1, t0 + 2000u), NSS_EV_HOLD);
}

TEST_CASE(a_tap_opens_its_tile_and_the_band_brings_the_overview_back)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.n = 5u;
    static const uint8_t k_out[5] = { 0u, 2u, 3u, 6u, 8u };
    for (unsigned i = 0; i < m.n; ++i) {
        m.ch[i].k = k_out[i];
    }
    int k = -1;
    const gfx_rect_t r = nss_tile_rect(m.n, 4u);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, r.x + 5, r.y + 5, &k), NSS_ACT_OPEN);
    CHECK_EQ(k, 8);
    /* The press alone, the graph, and the band of the overview: nothing. */
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, r.x + 5, r.y + 5, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, 60, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, 5, &k), NSS_ACT_NONE);
    /* The hold anywhere resets the peaks, on either screen. */
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, 100, 60, &k), NSS_ACT_RESET_PEAKS);
    m.view = 8;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, 100, 200, &k), NSS_ACT_RESET_PEAKS);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, NSS_BAND_H - 1, &k), NSS_ACT_BACK);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 100, NSS_BAND_H, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_NONE, 100, 5, &k), NSS_ACT_NONE);
}

TEST_CASE(the_controller_maps_onto_the_landscape_screen)
{
    int x = -1;
    int y = -1;
    nss_touch_map(0, 0, &x, &y);
    CHECK_EQ(x, 0);
    CHECK_EQ(y, NSS_H - 1);
    nss_touch_map(239, 319, &x, &y);
    CHECK_EQ(x, NSS_W - 1);
    CHECK_EQ(y, 0);
    nss_touch_map(-5, 400, &x, &y);
    CHECK_EQ(x, NSS_W - 1);
    CHECK_EQ(y, NSS_H - 1);
}

int main(void)
{
    RUN(the_hold_fires_at_2000ms_and_not_at_1999ms);
    RUN(a_release_at_1999ms_is_a_tap_and_never_a_hold);
    RUN(the_press_comes_on_the_first_read_and_a_gap_under_60ms_keeps_it);
    RUN(the_bar_fills_from_300ms_and_ends_with_the_hold);
    RUN(a_hold_across_the_clock_wrap_fires_on_time);
    RUN(a_tap_opens_its_tile_and_the_band_brings_the_overview_back);
    RUN(the_controller_maps_onto_the_landscape_screen);
    return test_summary("node_srv_touch");
}
