/*
 * The touch nodes' redraw of what changed (shared/dial nui_dirty(),
 * nui_draw_rect()) on the ANGLE home (firmware/node/main/node_bui*.c):
 * a new angle sample redraws its boxes only, a step without one redraws
 * nothing, the boxes drawn alone give the frame the whole page gives, and
 * the bytes a 20ms tick sends fit the bus of each board.
 *
 * The failures this is about: a reading that moves only every 200ms; a
 * whole frame sent every 20ms, longer on the C6-1.47's SPI than the tick;
 * a box redrawn over a neighbour it does not repaint; a stale or hinge
 * state that a partial redraw leaves on the screen.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>

#include "greatest.h"

#include "bui_scenes.h"

/** @brief The displays' bus rates, bytes per second: the 1.85's ST77916
 *  on QSPI at 40MHz (4 bits a clock), the C6-1.47's JD9853 on SPI at
 *  40MHz (1 bit a clock); RGB565, 2 bytes a pixel. @{ */
#define BUS_ROUND_BPS (40000000u / 2u)
#define BUS_C6_BPS    (40000000u / 8u)
/** @} */
/** @brief The display task's tick and the angle role's frame, ms. */
#define TICK_MS 20u

/** @brief Two frames: drawn in steps and drawn whole. @{ */
static gfx_color_t s_step[360 * 360];
static gfx_color_t s_whole[360 * 360];
/** @} */

/**
 * @brief An ANGLE node's home on a frame.
 * @param b   the scene
 * @param geo NUI_GEO_*
 */
static void home(bs_t *b, uint8_t geo)
{
    g_bs_geo = geo;
    bs_start(b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_angle(b);
    bs_home(b);
    g_bs_geo = NUI_GEO_ROUND;
}

/**
 * @brief Bytes the rectangles send.
 * @param r the rectangles
 * @param n their count
 * @return bytes, RGB565
 */
static unsigned long bytes_of(const gfx_rect_t *r, unsigned n)
{
    unsigned long b = 0u;
    for (unsigned i = 0u; i < n; ++i) {
        b += (unsigned long)r[i].w * (unsigned long)r[i].h * 2u;
    }
    return b;
}

/**
 * @brief Draw @p was whole, then step it to @p now with the dirty boxes;
 *        the frame must be the one @p now drawn whole gives.
 * @param was  the page on the screen
 * @param now  the next page
 * @param what the case, for the message
 * @return the dirty boxes' count, or NUI_DIRTY_FULL
 */
static unsigned step_matches_whole(const nui_page_t *was,
                                   const nui_page_t *now, const char *what)
{
    const nui_frame_t *f = nui_frame(now->geo);
    gfx_canvas_t cs;
    gfx_canvas_t cw;
    gfx_canvas_init(&cs, s_step, f->w, f->h, 0);
    gfx_canvas_init(&cw, s_whole, f->w, f->h, 0);
    nui_draw(was, &cs, 0u);
    gfx_rect_t r[NUI_DIRTY_MAX];
    const unsigned k = nui_dirty(was, 0u, now, 0u, r);
    if (k == NUI_DIRTY_FULL) {
        nui_draw(now, &cs, 0u);
    } else {
        for (unsigned i = 0u; i < k; ++i) {
            nui_draw_rect(now, &cs, 0u, r[i]);
        }
    }
    nui_draw(now, &cw, 0u);
    if (memcmp(s_step, s_whole,
               (size_t)f->w * (size_t)f->h * sizeof s_step[0]) != 0) {
        T_FAIL("%s: the boxes drawn alone differ from the whole page", what);
    }
    return k;
}

/** @brief A new sample redraws the two cards and nothing else; the same
 *  sample again redraws nothing; on every frame. */
TEST_CASE(a_new_sample_redraws_its_boxes_only)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        static bs_t b;
        static nui_page_t a;
        static nui_page_t c;
        home(&b, (uint8_t)g);
        bs_page(&b, &a);
        bs_page(&b, &c);
        gfx_rect_t r[NUI_DIRTY_MAX];
        CHECK_EQ(nui_dirty(&a, 0u, &c, 0u, r), 0u);
        b.l.ang.deg = 12.9f;
        bs_page(&b, &c);
        const unsigned k = step_matches_whole(&a, &c, "a new sample");
        CHECK(k != NUI_DIRTY_FULL && k >= 1u && k <= 2u);
        (void)nui_dirty(&a, 0u, &c, 0u, r);
        for (unsigned i = 0u; i < k && k != NUI_DIRTY_FULL; ++i) {
            /* Every box lies over a reading card, none over the band or
             * the strip. */
            const nui_frame_t *f = nui_frame((uint8_t)g);
            CHECK(r[i].y >= f->body_y - NUI_DIRTY_PAD);
            CHECK(r[i].y + r[i].h <= f->strip_y);
        }
    }
}

/** @brief 50 ticks with a new sample each: one partial redraw a tick, the
 *  latest sample shown; 50 ticks without one: no redraw.  The bytes of a
 *  tick fit the bus in under half the tick on both boards. */
TEST_CASE(the_cadence_is_one_redraw_per_sample)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        static bs_t b;
        static nui_page_t was;
        static nui_page_t now;
        home(&b, (uint8_t)g);
        bs_page(&b, &was);
        unsigned long worst = 0u;
        unsigned redraws = 0u;
        for (int t = 1; t <= 50; ++t) {
            b.now += TICK_MS;
            b.l.ang.deg = -40.0f + 1.7f * (float)t;   /* a sweep */
            b.l.ang.q = 0.88f + 0.002f * (float)(t % 5);
            bs_page(&b, &now);
            gfx_rect_t r[NUI_DIRTY_MAX];
            const unsigned k = nui_dirty(&was, 0u, &now, 0u, r);
            CHECK(k != NUI_DIRTY_FULL);
            if (k != 0u && k != NUI_DIRTY_FULL) {
                ++redraws;
                const unsigned long by = bytes_of(r, k);
                worst = by > worst ? by : worst;
            }
            was = now;
        }
        CHECK_EQ(redraws, 50u);
        for (int t = 1; t <= 50; ++t) {
            b.now += TICK_MS;
            bs_page(&b, &now);
            gfx_rect_t r[NUI_DIRTY_MAX];
            CHECK_EQ(nui_dirty(&was, 0u, &now, 0u, r), 0u);
        }
        const unsigned long bps = g == NUI_GEO_ROUND ? BUS_ROUND_BPS
                                                     : BUS_C6_BPS;
        const unsigned long us = worst * 1000000u / bps;
        printf("      frame %u: worst tick %lu bytes, %lu.%02lums on the "
               "bus\n", g, worst, us / 1000u, us % 1000u / 10u);
        CHECK(us <= TICK_MS * 1000u / 2u);
    }
}

/** @brief The stale and hinge states change the page exactly as a whole
 *  redraw would: NO SENSOR when the frames stop, the hinge's lines when q
 *  falls under 0.87g and 0.50g, and back. */
TEST_CASE(stale_and_hinge_transitions_redraw_exactly)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        static bs_t b;
        static nui_page_t a;
        static nui_page_t c;
        home(&b, (uint8_t)g);
        bs_page(&b, &a);
        b.l.ang.have = false;                 /* no frame for 100ms */
        bs_page(&b, &c);
        CHECK(step_matches_whole(&a, &c, "stale") != 0u);
        a = c;
        b.l.ang.have = true;
        bs_page(&b, &c);
        CHECK(step_matches_whole(&a, &c, "fresh again") != 0u);
        a = c;
        b.l.ang.q = 0.62f;                    /* steep */
        bs_page(&b, &c);
        CHECK(step_matches_whole(&a, &c, "steep") != 0u);
        a = c;
        b.l.ang.q = 0.31f;                    /* too steep */
        bs_page(&b, &c);
        CHECK(step_matches_whole(&a, &c, "too steep") != 0u);
        a = c;
        b.l.ang.q = 0.98f;
        bs_page(&b, &c);
        CHECK(step_matches_whole(&a, &c, "level again") != 0u);
    }
}

/** @brief A tap's pressed look redraws its button only; another layout is
 *  a whole redraw. */
TEST_CASE(a_press_and_a_new_screen)
{
    static bs_t b;
    static nui_page_t a;
    static nui_page_t c;
    CHECK_EQ(bs_scene("angle-local", RCNODE_LANG_EN, &b), 0);   /* unlinked */
    bs_page(&b, &a);
    gfx_rect_t r[NUI_DIRTY_MAX];
    const unsigned k = nui_dirty(&a, 0u, &a, NB_A_ZERO, r);
    const nui_item_t *z = nui_find(&a, NB_A_ZERO);
    CHECK(k == 1u && z != NULL);
    if (k == 1u && z != NULL) {
        CHECK(r[0].x == z->r.x - NUI_DIRTY_PAD
              && r[0].w == z->r.w + 2 * NUI_DIRTY_PAD);
    }
    (void)bs_tap(&b, NB_A_SETUP);
    bs_page(&b, &c);
    CHECK_EQ(nui_dirty(&a, 0u, &c, 0u, r), NUI_DIRTY_FULL);
    CHECK_EQ(nui_dirty(NULL, 0u, &c, 0u, r), NUI_DIRTY_FULL);
}

int main(void)
{
    RUN(a_new_sample_redraws_its_boxes_only);
    RUN(the_cadence_is_one_redraw_per_sample);
    RUN(stale_and_hinge_transitions_redraw_exactly);
    RUN(a_press_and_a_new_screen);
    return test_summary("node_bui_redraw");
}
