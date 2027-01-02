/**
 * @file
 * @brief The panel's end of a telemetry sensor's pages (bustel_link.h)
 *        against the IOmcu's page itself (bustel_port.c) with a simulated
 *        S.Port sensor: OPEN, the search without an ID, another port, OFF,
 *        a stop and its end, refusals, a lost link, the age of a value over
 *        the clock's wrap, and the grade at its limits.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "bustel_link.h"
#include "bustel_rig.h"
#include "link_page_ids.h"
#include "link_pages_bustel.h"
#include "link_pages_identity.h"

#define CAPS ((uint16_t)LINK_CAP_BUSTEL)
#define NONE ((uint8_t)LINK_BT_NO_ID)

static bustel_link_t l;
static bool g_silent;          /* the link answers nothing */
static bool g_unsafe;          /* the IOmcu's line is stopped */
static bool g_nack;            /* it refuses every frame */
static unsigned g_asked;       /* exchanges made */
static unsigned g_cmds[LINK_BT_OP_COUNT];

/* The carrier: straight into the page. */
static int carry(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    ++g_asked;
    if (g_silent) {
        return RX_LINK_NO_ANSWER;
    }
    if (g_nack) {
        return (int)LINK_NACK_BAD_VALUE;
    }
    if (x->write) {
        CHECK_EQ(x->page, LINK_PAGE_BUSTEL_CTL);
        ++g_cmds[x->regs[LINK_BTC_W_CMD]];
        return bustel_port_write(&pg, x->off, x->n, x->regs, now) == 0u
                   ? RX_LINK_ACK : (int)LINK_NACK_BAD_VALUE;
    }
    if (x->page == LINK_PAGE_BUSTEL_CTL) {
        bustel_port_read(&pg, x->off, x->n, regs);
    } else {
        CHECK_EQ(x->page, LINK_PAGE_BUSTEL_DATA);
        bustel_port_data(&pg, x->off, x->n, regs, now);
    }
    return RX_LINK_ACK;
}

/* Both ends for @p ms; the panel's pass runs every 5ms. */
static void both(uint32_t ms)
{
    while (ms-- != 0u) {
        ++now;
        bustel_port_step(&pg, !g_unsafe, false, now);
        if (now % 5u == 0u) {
            CHECK(bustel_link_service(&l, now, carry, NULL) <= 1u);
        }
    }
}
static bustel_feed_t feed(void)
{
    bustel_feed_t f;
    bustel_link_feed(&l, now, &f);
    return f;
}
static unsigned st(void) { return feed().state; }

static void start(uint32_t t)
{
    g_silent = g_unsafe = g_nack = false;
    g_asked = 0u;
    memset(g_cmds, 0, sizeof(g_cmds));
    rig_fresh(t);
    bustel_link_init(&l);
}
/* Linked, and ID 19 wanted on the rig's port. */
static void live(uint32_t t)
{
    start(t);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    bustel_link_want(&l, true, RIG_PORT, RIG_ID);
    both(600u);
}

TEST_CASE(a_sensor_that_is_wanted_is_read)
{
    live(100u);
    const bustel_feed_t f = feed();
    CHECK_EQ(f.state, BUSTEL_LIVE);
    CHECK_EQ(f.id, RIG_ID);
    CHECK(f.volt_ok && f.curr_ok);
    CHECK_FEQ(f.volts, 23.28f);
    CHECK_FEQ(f.amps, 36.0f);
    CHECK(f.age_ms <= 24u + BUSTEL_LINK_DATA_MS + 10u);
    CHECK_EQ(g_cmds[LINK_BT_OP_OPEN], 1u);
    CHECK_EQ(g_cmds[LINK_BT_OP_SEARCH], 0u);
}

TEST_CASE(an_iomcu_without_the_pages_is_asked_nothing)
{
    start(0u);
    bustel_link_want(&l, true, RIG_PORT, RIG_ID);
    CHECK_EQ(st(), BUSTEL_NO_LINK);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL - 1u, CAPS);
    both(100u);
    CHECK_EQ(st(), BUSTEL_TOO_OLD);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, 0u);
    both(100u);
    CHECK_EQ(st(), BUSTEL_TOO_OLD);
    CHECK_EQ(g_asked, 0u);
}

TEST_CASE(off_and_no_port_ask_nothing_of_the_wire)
{
    start(0u);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    both(1000u);
    CHECK_EQ(st(), BUSTEL_OFF);
    CHECK_EQ(g_asked, 1u);             /* the page's state, once */
    bustel_link_want(&l, true, BUSTEL_LINK_PORTS, RIG_ID);
    both(500u);
    CHECK_EQ(st(), BUSTEL_NO_PORT);
    bustel_link_search(&l);            /* no port: nothing to search */
    both(500u);
    CHECK_EQ(rig.sends, 0u);
}

TEST_CASE(without_an_id_it_searches_once_and_waits)
{
    start(0u);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    bustel_link_want(&l, true, RIG_PORT, NONE);
    both(50u);
    CHECK_EQ(st(), BUSTEL_SEARCHING);
    both(1000u);
    bustel_feed_t f = feed();
    CHECK_EQ(f.state, BUSTEL_CHOOSE);
    CHECK_EQ(f.searches, 1u);
    CHECK_EQ(f.found, 1u << RIG_ID);
    CHECK_EQ(g_cmds[LINK_BT_OP_SEARCH], 1u);
    bustel_link_want(&l, true, RIG_PORT, RIG_ID);
    both(300u);
    f = feed();
    CHECK_EQ(f.state, BUSTEL_LIVE);
    CHECK_EQ(f.found, 1u << RIG_ID);   /* the list stays */
    /* SEARCH while it reads, then back to the sensor by itself. */
    bustel_link_search(&l);
    both(50u);
    CHECK_EQ(st(), BUSTEL_SEARCHING);
    both(900u);
    CHECK_EQ(st(), BUSTEL_LIVE);
    CHECK_EQ(feed().searches, 2u);
}

TEST_CASE(a_search_that_finds_none_says_so)
{
    start(0u);
    rig.mute = true;
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    bustel_link_want(&l, true, RIG_PORT, NONE);
    both(1000u);
    CHECK_EQ(st(), BUSTEL_NONE_FOUND);
    CHECK_EQ(feed().found, 0u);
}

TEST_CASE(another_port_and_off_give_the_pin_back)
{
    live(0u);
    bustel_link_want(&l, true, RIG_PORT + 1u, RIG_ID);
    both(400u);
    CHECK_EQ(st(), BUSTEL_LIVE);
    CHECK_EQ(ctl(LINK_BTC_PORT), RIG_PORT + 1u);
    CHECK_EQ(rig.gives, 1u);
    bustel_link_want(&l, false, RIG_PORT + 1u, RIG_ID);
    CHECK_EQ(st(), BUSTEL_OFF);
    both(100u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
    CHECK_EQ(rig.gives, 2u);
    /* OFF with the link new and the page still held from before. */
    live(0u);
    bustel_link_lost(&l);
    bustel_link_want(&l, false, RIG_PORT, RIG_ID);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    both(100u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
}

TEST_CASE(another_id_on_the_port_is_opened)
{
    live(0u);
    rig.ids |= 1u << 3;
    bustel_link_want(&l, true, RIG_PORT, 3u);
    both(300u);
    CHECK_EQ(feed().id, 3u);
    CHECK_EQ(st(), BUSTEL_LIVE);
    CHECK_EQ(rig.gives, 0u);
}

TEST_CASE(a_stop_ends_the_polling_and_its_end_starts_it)
{
    live(0u);
    bustel_link_stop(&l);
    bustel_link_hold(&l, true);
    bustel_feed_t f = feed();
    CHECK_EQ(f.state, BUSTEL_STOPPED);
    both(10u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_STOPPED);
    const unsigned sends = rig.sends;
    both(5000u);
    CHECK_EQ(rig.sends, sends);
    f = feed();
    CHECK(!f.volt_ok && !f.curr_ok);
    CHECK_EQ(g_cmds[LINK_BT_OP_STOP], 1u);
    CHECK_EQ(g_cmds[LINK_BT_OP_RESUME], 0u);
    bustel_link_hold(&l, false);
    both(300u);
    CHECK_EQ(st(), BUSTEL_LIVE);
    CHECK_EQ(g_cmds[LINK_BT_OP_RESUME], 1u);
}

TEST_CASE(a_stop_between_two_passes_still_ends_it)
{
    live(0u);
    bustel_link_stop(&l);              /* pressed and gone again */
    g_silent = true;
    both(5u);                          /* its STOP is lost on the link */
    g_silent = false;
    both(300u);
    CHECK_EQ(g_cmds[LINK_BT_OP_STOP], 1u);
    CHECK_EQ(st(), BUSTEL_LIVE);
}

TEST_CASE(off_and_a_stop_during_a_search)
{
    start(0u);
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    bustel_link_want(&l, true, RIG_PORT, NONE);
    both(100u);
    bustel_link_hold(&l, true);
    both(50u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_STOPPED);
    CHECK_EQ(feed().searches, 0u);
    bustel_link_hold(&l, false);       /* the search is still owed */
    both(900u);
    CHECK_EQ(feed().searches, 1u);
    CHECK_EQ(st(), BUSTEL_CHOOSE);
}

TEST_CASE(a_refusal_is_named_and_tried_again)
{
    start(0u);
    g_unsafe = true;
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    bustel_link_want(&l, true, RIG_PORT, RIG_ID);
    both(900u);
    CHECK_EQ(st(), BUSTEL_REFUSED);
    CHECK_EQ(feed().ref, LINK_BT_REF_UNSAFE);
    CHECK_EQ(g_cmds[LINK_BT_OP_OPEN], 1u);
    g_unsafe = false;
    both(1000u);
    CHECK_EQ(st(), BUSTEL_LIVE);
    CHECK_EQ(g_cmds[LINK_BT_OP_OPEN], 2u);
    CHECK_EQ(feed().ref, 0u);
}

TEST_CASE(no_room_is_named_and_tried_again)
{
    start(0u);
    rig.no_room = true;
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    bustel_link_want(&l, true, RIG_PORT, RIG_ID);
    both(500u);
    CHECK_EQ(st(), BUSTEL_NO_ROOM);
    rig.no_room = false;
    both(1200u);
    CHECK_EQ(st(), BUSTEL_LIVE);
}

TEST_CASE(a_silent_sensor_is_unknown_after_300ms)
{
    live(0u);
    rig.mute = true;
    both(290u - 12u);
    both(120u);
    bustel_feed_t f = feed();
    CHECK_EQ(f.state, BUSTEL_NO_ANSWER);
    CHECK(!f.volt_ok && !f.curr_ok);
    CHECK_FEQ(f.volts, 0.0f);
    CHECK_EQ(f.grade, BUSTEL_GRADE_NONE);
    rig.mute = false;
    both(200u);
    CHECK_EQ(st(), BUSTEL_LIVE);
}

TEST_CASE(a_dead_link_ages_the_last_value_at_the_wrap)
{
    live(0xFFFFFF00u);                 /* the clock wraps on the way */
    CHECK_EQ(st(), BUSTEL_LIVE);
    live(0xFFFFFFFFu - 650u);
    const bustel_feed_t f = feed();
    CHECK_EQ(f.state, BUSTEL_LIVE);
    /* No exchange more: the age alone ends it, 300ms in and 301ms out. */
    const uint32_t left = LINK_BT_FRESH_MS - f.age_ms;
    now += left;
    CHECK(feed().volt_ok || feed().curr_ok);
    now += 1u + BUSTEL_LINK_DATA_MS;
    CHECK(!feed().volt_ok);
    CHECK(!feed().curr_ok);
}

TEST_CASE(three_exchanges_without_an_answer_lose_the_page)
{
    live(0u);
    g_silent = true;
    both(400u);
    CHECK_EQ(st(), BUSTEL_NO_LINK);
    CHECK(!feed().volt_ok);
    bustel_link_lost(&l);
    CHECK_EQ(st(), BUSTEL_NO_LINK);
    g_silent = false;
    bustel_link_came_up(&l, LINK_MINOR_BUSTEL, CAPS);
    both(400u);
    CHECK_EQ(st(), BUSTEL_LIVE);
}

TEST_CASE(a_frame_the_page_refuses_is_asked_again)
{
    live(0u);
    g_nack = true;
    bustel_link_want(&l, false, RIG_PORT, RIG_ID);
    both(50u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_RUN);
    g_nack = false;
    both(50u);
    CHECK_EQ(ctl(LINK_BTC_STATE), LINK_BT_FREE);
}

/* The module holding DATA as read, its flags set and its values new. */
static void held(uint16_t max, uint16_t n)
{
    live(0u);
    l.read_ms = now;
    l.have = true;
    l.data[LINK_BTD_FLAGS] = LINK_BTD_F_VOLT | LINK_BTD_F_CURR;
    l.data[LINK_BTD_V_AGE] = 5u;
    l.data[LINK_BTD_A_AGE] = 14u;
    l.data[LINK_BTD_IV_MEAN] = 40u;
    l.data[LINK_BTD_IV_MAX] = max;
    l.data[LINK_BTD_IV_N] = n;
}

TEST_CASE(the_grade_at_70_and_71ms_and_49_and_50_readings)
{
    held(70u, 50u);
    CHECK_EQ(feed().grade, BUSTEL_GRADE_SOURCE);
    CHECK_EQ(feed().age_ms, 14u);
    CHECK_EQ(feed().iv_mean, 40u);
    held(70u, 49u);
    CHECK_EQ(feed().grade, BUSTEL_GRADE_NONE);
    held(71u, 50u);
    CHECK_EQ(feed().grade, BUSTEL_GRADE_MEASURE);
    held(71u, 1u);
    CHECK_EQ(feed().grade, BUSTEL_GRADE_MEASURE);
    held(0u, 0u);
    CHECK_EQ(feed().grade, BUSTEL_GRADE_NONE);
}

TEST_CASE(a_current_is_signed_and_one_value_stands_alone)
{
    held(40u, 50u);
    l.data[LINK_BTD_CURR] = (uint16_t)(int16_t)-1234;
    CHECK_FEQ(feed().amps, -12.34f);
    l.data[LINK_BTD_FLAGS] = LINK_BTD_F_CURR;
    CHECK(!feed().volt_ok);
    CHECK_EQ(feed().state, BUSTEL_LIVE);
    l.data[LINK_BTD_FLAGS] = LINK_BTD_F_VOLT;
    CHECK(!feed().curr_ok);
    CHECK_EQ(feed().age_ms, 5u);
    l.data[LINK_BTD_ID] = RIG_ID + 1u;     /* of another sensor: not taken */
    CHECK(!feed().volt_ok);
}

int main(void)
{
    RUN(a_sensor_that_is_wanted_is_read);
    RUN(an_iomcu_without_the_pages_is_asked_nothing);
    RUN(off_and_no_port_ask_nothing_of_the_wire);
    RUN(without_an_id_it_searches_once_and_waits);
    RUN(a_search_that_finds_none_says_so);
    RUN(another_port_and_off_give_the_pin_back);
    RUN(another_id_on_the_port_is_opened);
    RUN(a_stop_ends_the_polling_and_its_end_starts_it);
    RUN(a_stop_between_two_passes_still_ends_it);
    RUN(off_and_a_stop_during_a_search);
    RUN(a_refusal_is_named_and_tried_again);
    RUN(no_room_is_named_and_tried_again);
    RUN(a_silent_sensor_is_unknown_after_300ms);
    RUN(a_dead_link_ages_the_last_value_at_the_wrap);
    RUN(three_exchanges_without_an_answer_lose_the_page);
    RUN(a_frame_the_page_refuses_is_asked_again);
    RUN(the_grade_at_70_and_71ms_and_49_and_50_readings);
    RUN(a_current_is_signed_and_one_value_stands_alone);
    return test_summary("bustel_link");
}
