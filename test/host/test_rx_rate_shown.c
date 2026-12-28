/**
 * @file
 * @brief What RECEIVER shows of a fast bus: RATE against the rate sent, with
 *         the control task's pass at 5ms, 18ms and 25ms and the screen's at
 *         20ms, 100ms and 250ms; LINE ERR 0 over 10s at 1000Hz; and the line
 *         under LIVE on an IOmcu before link 4.59 whose queue drops records.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_src.h"

#include "analyser_screen.h"
#include "gfx.h"
#include "link_pages_identity.h"
#include "settings.h"
#include "ui_text.h"
#include "../../shared/ui/receiver/analyser_screen_test.h"

static gfx_color_t g_fb[1024 * 600];
static gfx_canvas_t g_cv;
static const ui_screen_t *g_scr;

static void screen_fresh(void)
{
    settings_init();
    ui_text_set_language(UI_LANG_EN);
    g_scr = analyser_screen();
    g_scr->reset();
    gfx_canvas_init(&g_cv, g_fb, 1024, 600, 1024);
}

static void show(void)
{
    const rx_link_feed_t f = feed();

    analyser_screen_feed(&f);
}

/* @p ms of the stream with the screen's pass every @p pass; RATE, once it
 * shows, is within @p tol of @p hz at every pass.  Returns the passes that
 * showed one. */
static unsigned watch(unsigned run, unsigned pass, unsigned want, unsigned tol)
{
    unsigned seen = 0u;

    for (unsigned t = 0u; t < run; t += pass) {
        unsigned hz = 0u;

        run_ms(pass);
        show();
        if (analyser_screen_rate(&hz)) {
            ++seen;
            if (hz + tol < want || hz > want + tol) {
                printf("  %uHz for %uHz, screen pass %ums\n", hz, want, pass);
                CHECK(false);
                break;
            }
        }
    }
    return seen;
}

TEST_CASE(rate_reads_the_rate_sent_at_every_pass_of_the_screen)
{
    static const struct { src_t s; unsigned hz; } k[] = {
        { { RXBUS_CRSF, 0u, 1000u, 100000u }, 1000u },
        { { RXBUS_CRSF, 0u, 2000u, 0u }, 500u },
        { { RXBUS_CRSF, 0u, 4000u, 0u }, 250u },
        { { RXBUS_CRSF, 0u, 6667u, 0u }, 150u },
        { { RXBUS_SUMD, 32u, 10000u, 0u }, 100u },
    };
    static const unsigned k_pass[] = { 20u, 100u, 250u };
    static const unsigned k_ctl[] = { 5u, 18u, 25u };

    for (unsigned i = 0u; i < 5u; ++i) {
        for (unsigned p = 0u; p < 3u; ++p) {
            for (unsigned c = 0u; c < 3u; ++c) {
                screen_fresh();
                start(&k[i].s);
                g_panel_ms = k_ctl[c];
                CHECK(watch(5000u, k_pass[p], k[i].hz, 2u) >= 14u);
            }
        }
    }
}

TEST_CASE(line_err_stays_0_over_10s_at_1000hz)
{
    const src_t s = { RXBUS_CRSF, 0u, 1000u, 100000u };
    analyser_line_t l;

    screen_fresh();
    start(&s);
    g_panel_ms = 18u;
    CHECK(watch(10000u, 20u, 1000u, 2u) > 400u);
    analyser_screen_line(&l);
    CHECK_EQ(l.parity + l.framing + l.lost + l.dropped, 0u);
    CHECK(l.bytes > 255000u);
    CHECK(!feed().behind);
}

/* The link is lost and back between two passes of the screen, the line running
 * on: the frames of the whole session are not new ones. */
TEST_CASE(a_link_lost_and_back_does_not_raise_the_rate)
{
    static const unsigned k_gone[] = { 0u, 5u, 60u, 900u };
    const src_t s = { RXBUS_CRSF, 0u, 1000u, 0u };

    for (unsigned i = 0u; i < 4u; ++i) {
        uint32_t gen;

        screen_fresh();
        start(&s);
        CHECK(watch(3300u, 20u, 1000u, 2u) > 80u);
        gen = feed().gen;
        rx_link_lost(&g_l);
        run_ms(k_gone[i]);
        rig_frames_cap();
        run_ms(10u);
        CHECK_EQ(feed().status, RX_LINK_S_RUN);
        CHECK(feed().gen > gen);
        CHECK(feed().gen <= gen + 12u);
        CHECK(feed().stats.frames > 3000u);     /* the IOmcu's own count */
        for (unsigned t = 0u; t < 3000u; t += 20u) {
            unsigned hz = 0u;

            show();
            if (analyser_screen_rate(&hz)) {
                CHECK(hz <= 1002u);
            }
            run_ms(20u);
        }
        show();
        CHECK(watch(1000u, 20u, 1000u, 2u) > 40u);
    }
}

/* The state line's rows of the state card. */
static uint32_t why_picture(void)
{
    uint32_t sum = 2166136261u;

    analyser_invalidate();
    g_scr->render(&g_cv, 0);
    for (int y = 60; y < 150; ++y) {
        for (int x = 770; x < 1000; ++x) {
            sum = (sum ^ g_fb[y * 1024 + x]) * 16777619u;
        }
    }
    return sum;
}

/* CRSF at 500Hz through an IOmcu that does not decode it: records are dropped
 * and the line says so, until 3000ms after the last one. */
TEST_CASE(an_older_iomcu_that_drops_records_is_named_until_3000ms_after_the_last)
{
    static const struct { uint16_t minor, caps; } k[] = {
        { 58u, LINK_CAP_RECEIVER },
        { 59u, LINK_CAP_RECEIVER },             /* SENSE_TRACE */
    };
    const src_t s = { RXBUS_CRSF, 0u, 2000u, 0u };

    for (unsigned i = 0u; i < 2u; ++i) {
        uint32_t live, skipped, at;
        unsigned hz = 0u;

        screen_fresh();
        start_with(&s, k[i].minor, k[i].caps);
        g_panel_ms = 18u;
        run_ms(60u);
        show();
        CHECK(!feed().behind);
        live = why_picture();
        run_ms(2500u);
        show();
        CHECK(feed().behind);
        CHECK(feed().dropped > 100u);
        skipped = why_picture();
        CHECK(skipped != live);
        CHECK(analyser_screen_rate(&hz));
        CHECK(hz < 400u);
        /* A slower stream: the queue empties, and 3000ms later the line is
         * LIVE's own again. */
        g_src.period_us = 20000u;
        g_next_us = h.now_us + 2000u;
        run_ms(400u);
        CHECK(feed().behind);
        at = g_l.drop_ms;
        CHECK((uint32_t)(now_ms - at) > 100u);
        g_panel_ms = 1u;
        while ((uint32_t)(now_ms - at) < RX_LINK_BEHIND_MS - 1u) {
            run_ms(1u);
        }
        CHECK_EQ(g_l.drop_ms, at);
        CHECK(feed().behind);
        show();
        CHECK_EQ(why_picture(), skipped);
        run_ms(1u);
        CHECK(!feed().behind);
        show();
        CHECK_EQ(why_picture(), live);
    }
}

/* The flag is of the two buses and the IOmcu's age only, and of one session;
 * the lines of FAILSAFE and FRAME LOST go before it. */
TEST_CASE(no_other_bus_and_no_newer_iomcu_is_named)
{
    const src_t s = { RXBUS_CRSF, 0u, 2000u, 0u };
    rx_link_feed_t f;
    uint32_t failsafe, lost;

    start_with(&s, 58u, LINK_CAP_RECEIVER);
    g_panel_ms = 18u;
    run_ms(1000u);
    CHECK(feed().behind);
    g_l.want_bus = (uint8_t)RXBUS_SBUS;
    CHECK(!feed().behind);
    g_l.want_bus = (uint8_t)RXBUS_SUMD;
    CHECK(feed().behind);
    g_l.has_frames = true;
    CHECK(!feed().behind);
    g_l.has_frames = false;
    g_l.want_bus = (uint8_t)RXBUS_CRSF;
    /* A lost link forgets it. */
    rx_link_lost(&g_l);
    CHECK(!feed().behind);

    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.bus = RXBUS_SUMD;
    f.have = true;
    f.gen = 1u;
    f.frame.failsafe = true;
    analyser_screen_feed(&f);
    failsafe = why_picture();
    f.behind = true;
    analyser_screen_feed(&f);
    CHECK_EQ(why_picture(), failsafe);
    /* So does FRAME LOST's. */
    f.frame.failsafe = false;
    f.frame.frame_lost = true;
    f.behind = false;
    ++f.gen;
    analyser_screen_feed(&f);
    lost = why_picture();
    CHECK(lost != failsafe);
    f.behind = true;
    analyser_screen_feed(&f);
    CHECK_EQ(why_picture(), lost);
}

int main(void)
{
    RUN(rate_reads_the_rate_sent_at_every_pass_of_the_screen);
    RUN(line_err_stays_0_over_10s_at_1000hz);
    RUN(a_link_lost_and_back_does_not_raise_the_rate);
    RUN(an_older_iomcu_that_drops_records_is_named_until_3000ms_after_the_last);
    RUN(no_other_bus_and_no_newer_iomcu_is_named);
    return test_summary("rx_rate_shown");
}
