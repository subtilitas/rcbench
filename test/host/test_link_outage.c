/**
 * @file
 * @brief The link's outages (link_outage.h): when the link-lost screen is due,
 *         with the control task's part and the render loop's in every order.
 *
 * Cases:
 * - an_outage_opens_its_screen_once_after_its_time
 * - a_mark_that_lands_after_the_link_is_back_does_not_reach_the_next_outage
 * - every_order_of_the_two_tasks_opens_each_new_outage_once
 * - a_restart_counts_again_and_keeps_the_outage
 * - no_time_and_no_number_reads_as_none
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_outage.h"

#define AFTER 4000u

static link_outage_t g_o;
static uint32_t      g_shown;   /* the render loop's */

static void fresh(void)
{
    memset(&g_o, 0, sizeof g_o);
    g_shown = 0u;
}

/** @brief One frame: the screen opens when it is due.  @return It opened. */
static bool frame(uint32_t now)
{
    const link_outage_view_t v = link_outage_read(&g_o);
    if (!link_outage_due(&v, g_shown, now, AFTER)) {
        return false;
    }
    g_shown = v.number;
    return true;
}

TEST_CASE(an_outage_opens_its_screen_once_after_its_time)
{
    fresh();
    CHECK(!frame(100000u));             /* never up: no outage */
    link_outage_begin(&g_o, 1000u);
    CHECK(!frame(1000u + AFTER - 1u));
    CHECK(frame(1000u + AFTER));
    CHECK(!frame(1000u + AFTER));
    CHECK(!frame(900000u));             /* the same one, however long */
    link_outage_end(&g_o);
    CHECK(!frame(900000u));
    link_outage_begin(&g_o, 900100u);
    CHECK(!frame(900100u));
    CHECK(frame(900100u + AFTER));      /* a new one */
}

/* The frame has decided to show the outage; the IOmcu answers before the
 * frame marks it, and goes again before another poll. */
TEST_CASE(a_mark_that_lands_after_the_link_is_back_does_not_reach_the_next_outage)
{
    fresh();
    link_outage_begin(&g_o, 1000u);
    const link_outage_view_t v = link_outage_read(&g_o);
    CHECK(link_outage_due(&v, g_shown, 5000u, AFTER));
    link_outage_end(&g_o);
    g_shown = v.number;
    link_outage_begin(&g_o, 5010u);
    CHECK(!frame(5010u + AFTER - 1u));
    CHECK(frame(5010u + AFTER));
}

/* The control task's three steps -- the end of outage 1, the number and the
 * time of outage 2 -- at each place between the frame's: number read, time
 * read, mark kept. */
TEST_CASE(every_order_of_the_two_tasks_opens_each_new_outage_once)
{
    unsigned orders = 0u;
    for (unsigned a = 0u; a <= 3u; ++a) {
        for (unsigned b = a; b <= 3u; ++b) {
            for (unsigned c = b; c <= 3u; ++c) {
                const unsigned at[3] = { a, b, c };
                unsigned done = 0u;
                link_outage_view_t v = { 0 };
                fresh();
                link_outage_begin(&g_o, 1000u);
                for (unsigned place = 0u; place <= 3u; ++place) {
                    while (done < 3u && at[done] == place) {
                        if (done == 0u) {
                            link_outage_end(&g_o);
                        } else if (done == 1u) {
                            atomic_store(&g_o.number, 2u);
                        } else {
                            atomic_store(&g_o.since_ms, 6000u);
                        }
                        ++done;
                    }
                    if (place == 0u) {
                        v.number = (uint32_t)atomic_load(&g_o.number);
                    } else if (place == 1u) {
                        v.since_ms = (uint32_t)atomic_load(&g_o.since_ms);
                    } else if (place == 2u
                               && link_outage_due(&v, g_shown, 6000u, AFTER)) {
                        g_shown = v.number;
                    }
                }
                CHECK(g_shown != 2u);
                CHECK(!frame(6000u + AFTER - 1u));
                CHECK(frame(6000u + AFTER));
                CHECK(!frame(6000u + AFTER + 1u));
                ++orders;
            }
        }
    }
    CHECK_EQ(orders, 20u);
}

TEST_CASE(a_restart_counts_again_and_keeps_the_outage)
{
    fresh();
    link_outage_restart(&g_o, 500u);    /* the link is up: nothing */
    CHECK_EQ(link_outage_read(&g_o).since_ms, 0u);
    link_outage_begin(&g_o, 1000u);
    link_outage_restart(&g_o, 9000u);
    CHECK_EQ(link_outage_read(&g_o).number, 1u);
    CHECK(!frame(9000u + AFTER - 1u));
    CHECK(frame(9000u + AFTER));
    link_outage_restart(&g_o, 20000u);
    CHECK(!frame(20000u + AFTER));      /* it has had its screen */
}

TEST_CASE(no_time_and_no_number_reads_as_none)
{
    fresh();
    link_outage_view_t v = link_outage_read(&g_o);
    CHECK_EQ(link_outage_down_ms(&v, 7000u), 0u);
    link_outage_begin(&g_o, 0u);        /* the clock's wrap */
    v = link_outage_read(&g_o);
    CHECK_EQ(v.since_ms, 1u);
    CHECK_EQ(link_outage_down_ms(&v, 7001u), 7000u);
    link_outage_restart(&g_o, 0u);
    CHECK_EQ(link_outage_read(&g_o).since_ms, 1u);
    link_outage_begin(&g_o, 0xFFFFFF00u);
    v = link_outage_read(&g_o);
    CHECK_EQ(link_outage_down_ms(&v, 0x100u), 0x200u);
    atomic_store(&g_o.number, 0xFFFFFFFFu);
    link_outage_begin(&g_o, 10u);
    CHECK_EQ(link_outage_read(&g_o).number, 1u);
}

int main(void)
{
    RUN(an_outage_opens_its_screen_once_after_its_time);
    RUN(a_mark_that_lands_after_the_link_is_back_does_not_reach_the_next_outage);
    RUN(every_order_of_the_two_tasks_opens_each_new_outage_once);
    RUN(a_restart_counts_again_and_keeps_the_outage);
    RUN(no_time_and_no_number_reads_as_none);
    return test_summary("link_outage");
}
