/**
 * @file
 * @brief The touch nodes' redraw of what changed (shared/dial nui_dirty(),
 *         nui_draw_rect()) on the ANGLE home
 *         (firmware/node/main/screen/node_bui*.c): a new angle sample redraws
 *         its boxes only, a step without one redraws nothing, the boxes drawn
 *         alone give the frame the whole page gives, and the bytes a 20ms tick
 *         sends fit the bus of each board.
 *
 * The failures this is about: a reading that moves only every 200ms; a
 * whole frame sent every 20ms, longer on the 1.69's SPI than the tick;
 * a box redrawn over a neighbour it does not repaint; a stale or hinge
 * state that a partial redraw leaves on the screen.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "greatest.h"

#include "bui_scenes.h"
#include "ui_theme.h"

/** @brief The displays' bus rates, bytes per second: the 1.85's ST77916
 *  on QSPI at 40MHz (4 bits a clock), the 1.69's ST7789V2 on SPI at
 *  40MHz (1 bit a clock); RGB565, 2 bytes a pixel. @{ */
#define BUS_ROUND_BPS (40000000u / 2u)
#define BUS_RECT_BPS (40000000u / 8u)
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

/** @brief One run of ticks the way the display task sends them. */
typedef struct {
    unsigned long worst;  /**< the most bytes one tick sent */
    unsigned      full;   /**< ticks sent whole */
    unsigned      sent;   /**< ticks that sent anything */
    unsigned      late;   /**< ticks that held a new sample back */
} run_t;

/**
 * @brief Tick a home the way node_rdisp.c's show() does (nui_dirty_tick(),
 *        nb_hinge()) with a new sample every tick, and check each tick's
 *        frame against the page drawn whole.
 * @param b     the scene, on its home
 * @param ticks the ticks
 * @param q0    the first tick's quality, g
 * @param dq    its step a tick, g; flick: alternates q0 and q0 + dq
 * @param flick q flickers
 * @param press the finger presses ZERO, slides to SETUP and lifts, one
 *              step a tick
 * @param r     receives the run
 */
static void run_ticks(bs_t *b, int ticks, float q0, float dq, bool flick,
                      bool press, run_t *r)
{
    static const uint16_t downs[4] = { 0u, NB_A_ZERO, NB_A_SETUP, 0u };
    static nui_page_t shown;
    static nui_page_t next;
    memset(r, 0, sizeof *r);
    b->l.ang.q = q0;
    bs_page(b, &shown);
    nb_hinge(&b->s, &b->l);
    bs_page(b, &shown);
    const nui_frame_t *f = nui_frame(shown.geo);
    gfx_canvas_t cs;
    gfx_canvas_t cw;
    gfx_canvas_init(&cs, s_step, f->w, f->h, 0);
    gfx_canvas_init(&cw, s_whole, f->w, f->h, 0);
    nui_draw(&shown, &cs, 0u);
    uint16_t sdown = 0u;
    bool went = false;
    for (int t = 1; t <= ticks; ++t) {
        b->now += TICK_MS;
        b->l.ang.deg = -20.0f + 0.37f * (float)t;
        b->l.ang.q = flick ? q0 + ((t & 1) != 0 ? dq : 0.0f)
                           : q0 + dq * (float)t;
        bs_page(b, &next);
        nb_hinge(&b->s, &b->l);
        const uint16_t down = press ? downs[t % 4] : 0u;
        gfx_rect_t d[NUI_DIRTY_MAX];
        uint8_t part = NUI_PART_ALL;
        const unsigned k = nui_dirty_tick(&shown, sdown, &next, down, went,
                                          d, &part);
        CHECK(!(went && part == NUI_PART_PRESS));
        went = part == NUI_PART_PRESS;
        r->late += part == NUI_PART_PRESS ? 1u : 0u;
        if (part != NUI_PART_PRESS) {
            shown = next;
        }
        if (part != NUI_PART_CONTENT) {
            sdown = down;
        }
        if (k == 0u) {
            continue;
        }
        ++r->sent;
        unsigned long by = 0u;
        if (k == NUI_DIRTY_FULL) {
            ++r->full;
            nui_draw(&shown, &cs, sdown);
            by = (unsigned long)f->w * (unsigned long)f->h * 2u;
        } else {
            for (unsigned i = 0u; i < k; ++i) {
                nui_draw_rect(&shown, &cs, sdown, d[i]);
            }
            by = bytes_of(d, k);
        }
        r->worst = by > r->worst ? by : r->worst;
        nui_draw(&shown, &cw, sdown);
        if (memcmp(s_step, s_whole,
                   (size_t)f->w * (size_t)f->h * sizeof s_step[0]) != 0) {
            T_FAIL("frame %u tick %d: the boxes differ from the page",
                   (unsigned)shown.geo, t);
            return;
        }
    }
}

/** @brief A tick's bytes in microseconds on a frame's bus.
 *  @param geo NUI_GEO_* @param by bytes @return µs */
static unsigned long bus_us(unsigned geo, unsigned long by)
{
    return by * 1000000u
           / (geo == NUI_GEO_ROUND ? BUS_ROUND_BPS : BUS_RECT_BPS);
}

/** @brief A new sample every tick, q level (0.88g to 0.98g), steep (0.60g
 *  to 0.85g, its line's two decimals new each tick) and too steep, with
 *  and without the finger pressing, sliding and lifting each tick, linked
 *  and not, calibrated and not: each tick sends part of the frame, never
 *  the whole, a press and a sample never in the same tick, each frame's
 *  worst tick under 15ms on its bus; 50 ticks without a sample send
 *  nothing. */
TEST_CASE(the_cadence_is_one_redraw_per_sample)
{
    static const struct {
        float q0;   /**< g */
        float dq;   /**< g a tick */
    } bands[] = {
        { 0.88f, 0.002f }, { 0.60f, 0.005f }, { 0.20f, 0.005f },
    };
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        unsigned long worst = 0u;
        for (unsigned v = 0u; v < 4u * 3u * 2u; ++v) {
            static bs_t b;
            home(&b, (uint8_t)g);
            b.l.ang.cal = (v & 1u) != 0u;
            b.l.linked = (v & 2u) != 0u;
            const unsigned band = v / 4u % 3u;
            const bool press = v >= 12u;
            run_t r;
            run_ticks(&b, 50, bands[band].q0, bands[band].dq, false, press,
                      &r);
            CHECK_EQ(r.full, 0u);
            CHECK_EQ(r.sent, 50u);
            CHECK(press || r.late == 0u);
            worst = r.worst > worst ? r.worst : worst;
            static nui_page_t was;
            static nui_page_t now;
            bs_page(&b, &was);
            for (int t = 1; t <= 50; ++t) {
                b.now += TICK_MS;
                bs_page(&b, &now);
                gfx_rect_t d[NUI_DIRTY_MAX];
                CHECK_EQ(nui_dirty(&was, 0u, &now, 0u, d), 0u);
            }
        }
        const unsigned long us = bus_us(g, worst);
        printf("      frame %u: worst tick %lu bytes, %lu.%02lums on the "
               "bus\n", g, worst, us / 1000u, us % 1000u / 10u);
        CHECK(us < 15000u);
    }
}

/** @brief q that flickers across 0.87g or 0.50g holds the hinge's band:
 *  no whole frame; the band changes 0.01g past the threshold, and back
 *  0.01g past it on the other side. */
TEST_CASE(the_hinge_band_holds_across_its_threshold)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        static bs_t b;
        run_t r;
        home(&b, (uint8_t)g);
        run_ticks(&b, 40, 0.865f, 0.01f, true, false, &r);   /* 0.87g */
        CHECK_EQ(r.full, 0u);
        home(&b, (uint8_t)g);
        run_ticks(&b, 40, 0.495f, 0.01f, true, true, &r);    /* 0.50g */
        CHECK_EQ(r.full, 0u);
    }
    /* The band on show: OK holds to 0.86g, STEEP holds to 0.88g; STEEP
     * holds to 0.49g, TOO STEEP to 0.51g.  Calibrated, STEEP and TOO
     * STEEP add LEVEL THE HINGE: one item more than OK. */
    static const struct {
        float q;      /**< g */
        unsigned d;   /**< items more than at OK */
    } path[] = {
        { 0.98f, 0u }, { 0.865f, 0u }, { 0.859f, 1u }, { 0.875f, 1u },
        { 0.881f, 0u }, { 0.60f, 1u }, { 0.495f, 1u }, { 0.489f, 1u },
        { 0.505f, 1u }, { 0.511f, 1u }, { 0.98f, 0u },
    };
    static const bool too[] = {
        false, false, false, false, false, false, false, true, true, false,
        false,
    };
    static bs_t b;
    static nui_page_t p;
    home(&b, NUI_GEO_ROUND);
    bs_page(&b, &p);
    const unsigned n_ok = p.n;
    for (size_t i = 0u; i < sizeof path / sizeof path[0]; ++i) {
        b.l.ang.q = path[i].q;
        bs_page(&b, &p);
        nb_hinge(&b.s, &b.l);
        CHECK_EQ(p.n, n_ok + path[i].d);
        /* TOO STEEP greys the DEFLECTION card's reading. */
        const nui_item_t *hero = NULL;
        for (unsigned j = 0u; j < p.n && hero == NULL; ++j) {
            hero = p.it[j].kind == NUI_K_HERO ? &p.it[j] : NULL;
        }
        CHECK(hero != NULL
              && (hero->ink == UI_C_TEXT_FAINT) == too[i]);
    }
}

/** @brief A press and a new sample in one tick: the press goes alone, the
 *  sample on the next tick; a press alone goes at once. */
TEST_CASE(a_press_goes_before_the_sample)
{
    static bs_t b;
    static nui_page_t a;
    static nui_page_t c;
    CHECK_EQ(bs_scene("angle-local", RCNODE_LANG_EN, &b), 0);
    bs_page(&b, &a);
    gfx_rect_t r[NUI_DIRTY_MAX];
    uint8_t part = 0xFFu;
    CHECK_EQ(nui_dirty_tick(&a, 0u, &a, NB_A_ZERO, false, r, &part), 1u);
    CHECK_EQ(part, NUI_PART_ALL);
    b.l.ang.deg = 30.1f;
    bs_page(&b, &c);
    CHECK_EQ(nui_dirty_tick(&a, 0u, &c, NB_A_ZERO, false, r, &part), 1u);
    CHECK_EQ(part, NUI_PART_PRESS);
    const unsigned k = nui_dirty_tick(&a, 0u, &c, NB_A_ZERO, true, r, &part);
    CHECK(k >= 1u && k != NUI_DIRTY_FULL);
    CHECK_EQ(part, NUI_PART_CONTENT);
    CHECK_EQ(nui_dirty_tick(&a, 0u, &c, 0u, false, r, &part), k);
    CHECK_EQ(part, NUI_PART_ALL);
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
    /* The boot screen has another layout than the home: a whole redraw. */
    static bs_t boot;
    CHECK_EQ(bs_scene("boot", RCNODE_LANG_EN, &boot), 0);
    bs_page(&boot, &c);
    CHECK_EQ(nui_dirty(&a, 0u, &c, 0u, r), NUI_DIRTY_FULL);
    CHECK_EQ(nui_dirty(NULL, 0u, &c, 0u, r), NUI_DIRTY_FULL);
}


int main(void)
{
    RUN(a_new_sample_redraws_its_boxes_only);
    RUN(the_cadence_is_one_redraw_per_sample);
    RUN(the_hinge_band_holds_across_its_threshold);
    RUN(a_press_goes_before_the_sample);
    RUN(stale_and_hinge_transitions_redraw_exactly);
    RUN(a_press_and_a_new_screen);
    return test_summary("node_bui_redraw");
}
