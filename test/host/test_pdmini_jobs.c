/**
 * @file
 * @brief The PD mini driver's order of jobs in the corners test_pdmini leaves:
 *        an output switched off while its ON waits to be confirmed, a set
 *        point overtaken by an OFF, the argument for on seen only once or
 *        changed, answers that are cut short, too long or for a current the
 *        module does not take, and a driver without hardware.
 *
 * Cases:
 * - an_on_whose_new_set_points_do_not_take_is_switched_off
 * - an_off_alone_ends_an_on_and_leaves_the_set_points
 * - a_set_point_waiting_for_its_pins_gives_way_to_an_off
 * - no_blind_off_with_an_argument_seen_once
 * - an_argument_that_changes_is_learnt_anew
 * - an_output_found_on_that_goes_off_is_no_trip
 * - an_on_over_an_off_under_way_is_no_trip
 * - the_current_alone_is_written_and_held
 * - an_on_is_dropped_when_only_its_current_changes
 * - a_live_set_point_asked_lower_goes_under_the_input
 * - an_input_reply_cut_short_is_not_an_absent_reading
 * - a_name_longer_than_the_buffer_is_no_module
 * - a_driver_without_hardware_does_nothing
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "pdmini.h"

/** @brief The module: it answers each request at once, a byte a millisecond,
 *         and takes a write as it arrives. */
static struct {
    bool     on;             /* its output                                */
    uint8_t  on_arg;         /* OUTPUT_EN's argument for on               */
    unsigned deaf_en;        /* OUTPUT_EN writes taken and not applied    */
    bool     deaf_mv, deaf_ma;  /* OUTPUT_DATA's part not applied         */
    bool     silent;         /* hears, answers nothing                    */
    bool     cut_input;      /* PDMINI_READ_INPUT ends after two bytes    */
    unsigned who_len;        /* WHO_AM_I's length, 0 for the module's     */
    uint16_t mv, ma, vin;
    uint8_t  out[260];
    size_t   out_n, out_i;
    uint8_t  log[512][3];    /* the writes: command and two bytes         */
    unsigned n;
    unsigned who;            /* WHO_AM_I asked                            */
} m;
static pdmini_t d;
static uint32_t now;

static void answer(const uint8_t *p, size_t n)
{
    memcpy(m.out, p, n);
    m.out[n] = pdmini_crc8(p, n);
    m.out_n = n + 1u;
}

static void m_send(void *ctx, const uint8_t *p, size_t n)
{
    (void)ctx;
    (void)n;
    uint8_t r[258] = { p[0] };
    m.out_n = m.out_i = 0u;
    if ((p[0] == PDMINI_OUTPUT_EN || p[0] == PDMINI_OUTPUT_DATA)
        && m.n < 512u) {
        memcpy(m.log[m.n++], p, 3u);
    }
    if (p[0] == PDMINI_OUTPUT_EN) {
        if (m.deaf_en > 0u) {
            --m.deaf_en;
        } else {
            m.on = p[1] == m.on_arg;
        }
        return;
    }
    if (p[0] == PDMINI_OUTPUT_DATA) {
        if (!m.deaf_mv) {
            m.mv = (uint16_t)(p[2] | (p[3] << 8));
        }
        if (!m.deaf_ma) {
            m.ma = (uint16_t)(p[4] | (p[5] << 8));
        }
        return;
    }
    m.who += p[0] == PDMINI_WHO_AM_I;
    if (m.silent) {
        return;
    }
    switch (p[0]) {
    case PDMINI_WHO_AM_I: {
        static const char k_who[] = "WeAct Studio PD Power Mini V1 BUCK";
        const size_t len = m.who_len != 0u ? m.who_len : sizeof k_who - 1u;
        r[1] = (uint8_t)len;
        memset(&r[2], ' ', len);
        memcpy(&r[2], k_who, sizeof k_who - 1u);
        answer(r, 2u + len);
        break;
    }
    case PDMINI_READ_STATE:
        r[1] = m.on ? 1u : 0u;
        answer(r, 2u);
        break;
    case PDMINI_READ_ID:
        answer(r, 2u);                         /* slot 0 */
        break;
    case PDMINI_READ_DATA:
        r[2] = (uint8_t)(m.mv & 0xFFu);
        r[3] = (uint8_t)(m.mv >> 8);
        r[4] = (uint8_t)(m.ma & 0xFFu);
        r[5] = (uint8_t)(m.ma >> 8);
        answer(r, 6u);
        break;
    case PDMINI_READ_DISPLAY:
        answer(r, 5u);
        break;
    case PDMINI_READ_INPUT:
        r[1] = 5u;
        r[2] = (uint8_t)(m.vin & 0xFFu);
        r[3] = (uint8_t)(m.vin >> 8);
        answer(r, 6u);
        m.out_n = m.cut_input ? 2u : m.out_n;
        break;
    default:
        break;
    }
}

static const pdmini_io_t k_io = { NULL, NULL, m_send, NULL };

/** @brief One millisecond. */
static void tick(void)
{
    ++now;
    if (m.out_i < m.out_n) {
        pdmini_rx(&d, m.out[m.out_i++], now);
    }
    pdmini_step(&d, now);
}

static void run(unsigned ms)
{
    while (ms-- > 0u) {
        tick();
    }
}

/** @brief The module on an input of 24V, its slot at 5000mV and 1000mA, read. */
static void fresh(void)
{
    memset(&m, 0, sizeof m);
    m.on_arg = 1u;
    m.mv = 5000u;
    m.ma = 1000u;
    m.vin = 24000u;
    now = 1000u;
    pdmini_init(&d, &k_io, now);
    run(1100u);
}

/** @brief Until the next OUTPUT_EN has gone out, 3000ms at most.
 *  @return true when one has. */
static bool until_en(void)
{
    const unsigned from = m.n;
    for (unsigned k = 0u; k < 3000u; ++k) {
        tick();
        if (m.n > from && m.log[m.n - 1u][0] == PDMINI_OUTPUT_EN) {
            return true;
        }
    }
    return false;
}

/** @brief Until the driver hands over the pins for @p cmd, 3000ms at most.
 *  @param cmd The command.
 *  @return true when it does. */
static bool until_attach(uint8_t cmd)
{
    for (unsigned k = 0u; k < 3000u; ++k) {
        tick();
        if (d.phase == PD_ATTACH && d.cmd == cmd) {
            return true;
        }
    }
    return false;
}

/** @brief The OUTPUT_EN writes so far.  @return their count. */
static unsigned ens(void)
{
    unsigned k = 0u;
    for (unsigned i = 0u; i < m.n; ++i) {
        k += m.log[i][0] == PDMINI_OUTPUT_EN;
    }
    return k;
}

/* The ON is out and its confirming read 250ms away; new set points do not
 * take in three tries within that time.  The output may be on at set points
 * nobody asked for: off, and held off until an OFF is asked. */
TEST_CASE(an_on_whose_new_set_points_do_not_take_is_switched_off)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    CHECK(until_en());
    CHECK(m.on);
    m.deaf_mv = true;
    pdmini_want(&d, true, 9000u, 1000u);
    run(PDMINI_CONFIRM_MS - 10u);            /* not after the confirming read */
    CHECK(!m.on);
    run(1000u);
    CHECK(pdmini_status(&d)->set_stuck);
    CHECK(!m.on);
    CHECK(!pdmini_status(&d)->output);
    const unsigned n = ens();
    pdmini_want(&d, true, 9000u, 1000u);
    run(3000u);
    CHECK_EQ(ens(), n);
    CHECK(!m.on);
}

/* pdmini_want_off() over an ON: off at once, with no set point written, and
 * a new ON is taken. */
TEST_CASE(an_off_alone_ends_an_on_and_leaves_the_set_points)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u);
    CHECK(m.on);
    const unsigned n = m.n;
    pdmini_want_off(&d);
    run(100u);
    CHECK(!m.on);
    CHECK_EQ(m.n, n + 1u);
    CHECK_EQ(m.log[n][0], PDMINI_OUTPUT_EN);
    CHECK_EQ(m.mv, 5000u);
    /* Four ONs that do not take, and an OFF: nothing is stuck any more. */
    run(500u);
    m.deaf_en = 100u;
    pdmini_want(&d, true, 5000u, 1000u);
    run(2500u);
    CHECK(pdmini_status(&d)->stuck);
    pdmini_want_off(&d);
    CHECK(!pdmini_status(&d)->stuck);
}

/* An ON waits to be confirmed, a set point has its pins, and an OFF comes: the
 * set point is not sent, the OFF is the next write. */
TEST_CASE(a_set_point_waiting_for_its_pins_gives_way_to_an_off)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u);
    pdmini_want(&d, true, 5000u, 1000u);     /* the second: confirmed by it */
    run(1000u);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u);
    pdmini_want(&d, true, 5000u, 1000u);
    CHECK(until_en());
    pdmini_want(&d, true, 9000u, 1000u);
    CHECK(until_attach(PDMINI_OUTPUT_DATA));
    CHECK(d.en_pending);
    const unsigned n = m.n;
    pdmini_want(&d, false, 9000u, 1000u);
    run(30u);
    CHECK_EQ(m.n, n + 1u);
    CHECK_EQ(m.log[n][0], PDMINI_OUTPUT_EN);
    CHECK(!m.on);
}

/* One ON has come on: its argument may be the module's button.  To a module
 * gone silent no OFF is sent blind on that; it is asked who it is. */
TEST_CASE(no_blind_off_with_an_argument_seen_once)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u);
    CHECK(m.on);
    m.silent = true;
    run(3000u);
    CHECK(!pdmini_status(&d)->online);
    const unsigned n = m.n, who = m.who;
    pdmini_want_off(&d);
    run(5000u);
    CHECK_EQ(m.n, n);
    CHECK(m.who > who + 2u);
    CHECK(pdmini_may_be_on(&d));
    m.silent = false;                        /* back: read, and switched off */
    run(2000u);
    CHECK(!m.on);
    CHECK(!pdmini_may_be_on(&d));
}

/* On with 1, then only with 0: the new argument counts from its first ON, and
 * is relied on after its second. */
TEST_CASE(an_argument_that_changes_is_learnt_anew)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u);
    CHECK(d.on_seen);
    CHECK(!d.on_confirmed);
    m.on_arg = 0u;
    pdmini_want(&d, true, 5000u, 1000u);
    run(2500u);
    CHECK(m.on);
    CHECK_EQ(d.on_value, 0u);
    CHECK(!d.on_confirmed);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u);
    CHECK(!m.on);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u);
    CHECK(d.on_confirmed);
}

/* On before the driver wrote anything, ON asked, and it goes off: no trip of
 * an ON of ours, so the ON is written. */
TEST_CASE(an_output_found_on_that_goes_off_is_no_trip)
{
    fresh();
    m.on = true;
    pdmini_init(&d, &k_io, now);             /* found on, ON asked before */
    pdmini_want(&d, true, 5000u, 1000u);
    run(1100u);
    CHECK(pdmini_status(&d)->output);
    CHECK_EQ(ens(), 0u);
    m.on = false;
    run(1500u);
    CHECK(!pdmini_status(&d)->tripped);
    CHECK_EQ(ens(), 1u);
    CHECK(m.on);
}

/* The OFF is out, not yet confirmed, and ON is asked again: the read that shows
 * the output off is the OFF's own, no trip, and the ON follows. */
TEST_CASE(an_on_over_an_off_under_way_is_no_trip)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u);
    pdmini_want(&d, false, 5000u, 1000u);
    CHECK(until_en());
    pdmini_want(&d, true, 5000u, 1000u);
    run(200u);
    CHECK(d.en_pending);
    CHECK(!m.on);
    run(1000u);
    CHECK(!pdmini_status(&d)->tripped);
    CHECK(m.on);
    CHECK_EQ(ens(), 3u);
}

/* A current changed on its own is written; one the module does not take is
 * stuck, whatever its voltage reads, and no ON follows. */
TEST_CASE(the_current_alone_is_written_and_held)
{
    fresh();
    pdmini_want(&d, false, 5000u, 2000u);
    run(500u);
    CHECK_EQ(m.ma, 2000u);
    CHECK_EQ(pdmini_status(&d)->set_ma, 2000u);
    /* Another current while the write waits for its pins: only that one goes. */
    pdmini_want(&d, false, 5000u, 2500u);
    CHECK(until_attach(PDMINI_OUTPUT_DATA));
    const unsigned n = m.n;
    pdmini_want(&d, false, 5000u, 1500u);
    run(500u);
    CHECK_EQ(m.n, n + 1u);
    CHECK_EQ(m.ma, 1500u);
    m.deaf_ma = true;
    pdmini_want(&d, true, 5000u, 3000u);
    run(1500u);
    CHECK(pdmini_status(&d)->set_stuck);
    CHECK_EQ(ens(), 0u);
    CHECK(!m.on);
}

/* An ON has its pins, its set points read back; the current asked changes: it
 * is not sent before that current is in the slot. */
TEST_CASE(an_on_is_dropped_when_only_its_current_changes)
{
    fresh();
    pdmini_want(&d, true, 5000u, 1000u);
    CHECK(until_attach(PDMINI_OUTPUT_EN));
    pdmini_want(&d, true, 5000u, 400u);
    CHECK(until_en());
    CHECK_EQ(m.ma, 400u);
    CHECK_EQ(ens(), 1u);
}

/* A live output's set point is not lowered to follow the input, but one asked
 * lower is written under it: 400mV below 9000mV, not the 10000mV asked. */
TEST_CASE(a_live_set_point_asked_lower_goes_under_the_input)
{
    fresh();
    pdmini_want(&d, true, 12000u, 1000u);
    run(1500u);
    CHECK(m.on);
    CHECK_EQ(m.mv, 12000u);
    /* One reading under the line, not two: no cut. */
    m.vin = 9000u;
    const uint32_t t = d.last_input;
    while (d.last_input == t || d.phase != PD_GAP) {
        tick();
    }
    CHECK_EQ(pdmini_status(&d)->vin_mv, 9000u);
    pdmini_want(&d, true, 10000u, 1000u);
    run(200u);
    CHECK_EQ(m.mv, pdmini_cap_mv(9000u));
    CHECK(m.mv < 9000u);
    CHECK(m.on);
}

/* Firmware without the input reading answers it with nothing.  A reply that
 * breaks off is not that: the input stays unknown, and no ON is made on it. */
TEST_CASE(an_input_reply_cut_short_is_not_an_absent_reading)
{
    fresh();
    memset(&m.log, 0, sizeof m.log);
    m.cut_input = true;
    pdmini_init(&d, &k_io, now);
    m.n = 0u;
    pdmini_want(&d, true, 9000u, 1000u);
    run(15000u);
    CHECK_EQ(d.input_misses, 0u);
    CHECK_EQ(m.n, 0u);
    CHECK(!m.on);
    m.cut_input = false;
    run(3000u);
    CHECK(m.on);
    CHECK_EQ(m.mv, 9000u);
}

/* A reply longer than the driver's buffer ends as a failure and writes nothing
 * past it. */
TEST_CASE(a_name_longer_than_the_buffer_is_no_module)
{
    fresh();
    m.who_len = 250u;
    pdmini_init(&d, &k_io, now);
    run(3000u);
    CHECK(!pdmini_status(&d)->online);
    CHECK(d.rx_n <= sizeof d.rx);
    CHECK(pdmini_status(&d)->errors > 0u);
    CHECK_EQ(m.n, 0u);
}

TEST_CASE(a_driver_without_hardware_does_nothing)
{
    pdmini_init(NULL, NULL, 0u);
    pdmini_want(NULL, true, 5000u, 1000u);
    pdmini_want_off(NULL);
    pdmini_hurry(NULL, true);
    pdmini_reset(NULL);
    pdmini_restored(NULL);
    pdmini_check_off(NULL);
    pdmini_rx(NULL, 0u, 0u);
    pdmini_step(NULL, 0u);
    CHECK(pdmini_status(NULL) == NULL);
    CHECK(!pdmini_may_be_on(NULL));
    CHECK_EQ(pdmini_checked(NULL), PDMINI_CHECK_NONE);
    /* No callbacks: the driver runs, and nobody ever answers. */
    memset(&m, 0, sizeof m);
    now = 0u;
    pdmini_init(&d, NULL, now);
    pdmini_want(&d, true, 5000u, 1000u);
    run(3000u);
    CHECK(!pdmini_status(&d)->online);
    CHECK(!pdmini_may_be_on(&d));
}

int main(void)
{
    RUN(an_on_whose_new_set_points_do_not_take_is_switched_off);
    RUN(an_off_alone_ends_an_on_and_leaves_the_set_points);
    RUN(a_set_point_waiting_for_its_pins_gives_way_to_an_off);
    RUN(no_blind_off_with_an_argument_seen_once);
    RUN(an_argument_that_changes_is_learnt_anew);
    RUN(an_output_found_on_that_goes_off_is_no_trip);
    RUN(an_on_over_an_off_under_way_is_no_trip);
    RUN(the_current_alone_is_written_and_held);
    RUN(an_on_is_dropped_when_only_its_current_changes);
    RUN(a_live_set_point_asked_lower_goes_under_the_input);
    RUN(an_input_reply_cut_short_is_not_an_absent_reading);
    RUN(a_name_longer_than_the_buffer_is_no_module);
    RUN(a_driver_without_hardware_does_nothing);
    return test_summary("pdmini_jobs");
}
