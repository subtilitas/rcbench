/**
 * @file
 * @brief The PD mini's codec and driver, against a modelled module.
 *
 * Under test: the CRC against every value the vendor's sheet prints; reply
 * framing; a driver that identifies the module before saying anything to
 * it, keeps the pins at rest between transactions, confirms every write by
 * reading it back, learns which OUTPUT_EN argument means on, never switches
 * on an output an OFF was asked for, and notices a module that goes quiet;
 * a state read asked for and what it shows; the SUPPLY page taking a
 * wiring change only on such a read showing the output off; a live output
 * switched off when its input sags under the set point on two reads; a
 * display, state and slot read that go before set points dragged faster
 * than they are written, so an output switched on or off by the module
 * itself during the drag is seen; an input no longer answered marked old,
 * its last reading kept for the caps.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "tick_wrap.h"

#include "link_msg.h"
#include "link_pages_supply.h"
#include "outputs.h"
#include "pdmini.h"
#include "supply_link.h"
#include "supply_page.h"

/* ------------------------------------------------------------- the module */

typedef struct {
    bool     powered;
    bool     attached;        /* the driver's UART on the pins           */
    uint8_t  on_arg;          /* OUTPUT_EN's argument for on             */
    bool     output;
    bool     pending;         /* an OUTPUT_EN not yet in effect          */
    bool     target;
    uint32_t settle_ms, en_at;
    int      slot;
    uint16_t mv[5], ma[5];
    uint16_t v_mv, i_ma;
    bool     input_ok;        /* PD negotiated: the output can switch on */
    uint16_t input_mv;        /* what PDMINI_READ_INPUT reports, 0: 24V   */
    bool     bad_crc;         /* answer every read with a broken CRC     */
    bool     whoami_crc;      /* end WHO_AM_I with a CRC, not 0x0A       */
    uint8_t  junk;            /* a byte the handover leaves, 0 for none  */

    /* The reply on its way: one byte a millisecond. */
    uint8_t  out[80];
    size_t   out_n, out_i;
    uint32_t out_at;

    unsigned en_writes, sends, sends_detached;
    bool     switched_on_by_off;   /* an OFF request turned it on      */
    unsigned reads[256];      /* requests by command                     */
    uint8_t  log[1024];       /* commands taken, in order, the first ones */
    unsigned log_n;
    unsigned data_writes;
    bool     ignore_data;     /* OUTPUT_DATA taken and not applied       */
    uint32_t display_delay;   /* extra ms before a display reply         */
    uint32_t reply_delay;     /* extra ms before every reply             */
    uint16_t on_at_mv;        /* the active slot's mV when it came on    */
    bool     mute;            /* takes writes, answers nothing           */
    int      id_says;         /* READ_ID answers this, -1 the slot       */
    bool     other_slot;      /* READ_DATA answers for the next slot     */
    bool     no_input;        /* firmware without PDMINI_READ_INPUT       */
    bool     no_state;        /* PDMINI_READ_STATE unanswered             */
    bool     junk_state;      /* answered with a broken CRC instead      */
    const char *who;          /* WHO_AM_I's text, NULL the module's      */
    unsigned ignore_en;       /* OUTPUT_EN writes taken and not applied  */
    uint32_t byte_gap;        /* ms between reply bytes, 0 for 1         */
    uint32_t self_off_ms;     /* goes off by itself this long after any
                                 OUTPUT_EN that left it on, 0 never      */
    unsigned resets;          /* SYSTEM_RESET taken                       */
    bool     restarting;      /* silent until back_at, after a reset      */
    uint32_t back_at;
    uint32_t self_on_ms;      /* comes on by itself this long after an
                                 OUTPUT_EN, its AUTO OUT or button; 0 never */
    uint32_t last_en_ms;
    uint32_t attach_at, attach_max;
    int      switch_to;       /* the buttons choose this slot, -1 none,  */
    uint16_t switch_mv;       /* once a READ_DATA answers with this      */
    uint32_t on_ms;           /* how long it was on, all told            */
} module_t;

static module_t m;
static pdmini_t d;
static uint32_t now;

static void m_attach(void *ctx)
{
    (void)ctx;
    m.attached  = true;
    m.attach_at = now;
    if (m.junk != 0u && m.powered) {
        m.out[0] = m.junk;        /* a framing error from the handover */
        m.out_n = 1u;
        m.out_i = 0u;
        m.out_at = now;
    }
}

static void m_detach(void *ctx)
{
    (void)ctx;
    if (m.attached && (uint32_t)(now - m.attach_at) > m.attach_max) {
        m.attach_max = (uint32_t)(now - m.attach_at);
    }
    m.attached = false;
    m.out_n = m.out_i = 0u;       /* whatever was on its way is lost */
}

static void reply(const uint8_t *p, size_t n, bool crc)
{
    memcpy(m.out, p, n);
    m.out[n] = crc ? pdmini_crc8(p, n) : 0x0Au;
    if (m.bad_crc && crc) {
        m.out[n] ^= 0x5Au;
    }
    m.out_n = n + 1u;
    m.out_i = 0u;
    m.out_at = now + 2u + m.reply_delay;
}

static void m_send(void *ctx, const uint8_t *p, size_t n)
{
    (void)ctx;
    ++m.sends;
    if (!m.attached) {
        ++m.sends_detached;
        return;
    }
    if (!m.powered || n < 2u || pdmini_crc8(p, n - 1u) != p[n - 1u]) {
        return;
    }
    ++m.reads[p[0]];
    if (m.log_n < sizeof(m.log)) {
        m.log[m.log_n++] = p[0];
    }
    if (p[0] == PDMINI_SYSTEM_RESET) {
        ++m.resets;
        m.output  = false;
        m.pending = false;
        m.restarting = true;
        m.back_at    = now + 600u;
        return;
    }
    if (m.restarting && (int32_t)(now - m.back_at) < 0) {
        return;
    }
    m.restarting = false;
    if (m.no_state && p[0] == PDMINI_READ_STATE) {
        return;
    }
    if (m.junk_state && p[0] == PDMINI_READ_STATE) {
        const uint8_t r[2] = { PDMINI_READ_STATE, 0x55u };
        reply(r, 2u, true);
        m.out[2] ^= 0x5Au;                     /* the CRC broken */
        return;
    }
    if (m.no_input && p[0] == PDMINI_READ_INPUT) {
        return;
    }
    if (m.mute && p[0] != PDMINI_OUTPUT_EN && p[0] != PDMINI_OUTPUT_DATA) {
        return;   /* its transmit line is gone, its receiver is not */
    }
    switch (p[0]) {
    case PDMINI_WHO_AM_I: {
        const char *who = (m.who != NULL) ? m.who
                                          : "WeAct Studio PD Power Mini V1 BUCK";
        const size_t len = strlen(who);
        uint8_t r[64];
        r[0] = PDMINI_WHO_AM_I;
        r[1] = (uint8_t)len;
        memcpy(&r[2], who, len);
        reply(r, 2u + len, m.whoami_crc);
        break;
    }
    case PDMINI_READ_STATE: {
        const uint8_t r[2] = { PDMINI_READ_STATE, (uint8_t)(m.output ? 1u : 0u) };
        reply(r, 2u, true);
        break;
    }
    case PDMINI_READ_ID: {
        const uint8_t r[2] = { PDMINI_READ_ID,
                               (uint8_t)(m.id_says >= 0 ? m.id_says : m.slot) };
        reply(r, 2u, true);
        break;
    }
    case PDMINI_READ_DATA: {
        const uint8_t s = p[1];
        const uint8_t r[6] = { PDMINI_READ_DATA,
                               (uint8_t)(m.other_slot ? (s + 1u) % 5u : s),
                               (uint8_t)(m.mv[s] & 0xFFu), (uint8_t)(m.mv[s] >> 8),
                               (uint8_t)(m.ma[s] & 0xFFu), (uint8_t)(m.ma[s] >> 8) };
        reply(r, 6u, true);
        if (m.switch_to >= 0 && m.mv[s] == m.switch_mv) {
            m.slot      = m.switch_to;
            m.switch_to = -1;
        }
        break;
    }
    case PDMINI_READ_DISPLAY: {
        const uint8_t r[5] = { PDMINI_READ_DISPLAY,
                               (uint8_t)(m.v_mv & 0xFFu), (uint8_t)(m.v_mv >> 8),
                               (uint8_t)(m.i_ma & 0xFFu), (uint8_t)(m.i_ma >> 8) };
        reply(r, 5u, true);
        m.out_at += m.display_delay;
        break;
    }
    case PDMINI_READ_INPUT: {
        const uint8_t r[6] = { PDMINI_READ_INPUT, m.input_ok ? 5u : 1u,
                               (uint8_t)((m.input_mv ? m.input_mv : 24000u) & 0xFFu),
                               (uint8_t)((m.input_mv ? m.input_mv : 24000u) >> 8),
                               200u, 0u };   /* 24000mV unless set, 20.0V */
        reply(r, 6u, true);
        break;
    }
    case PDMINI_OUTPUT_EN: {
        ++m.en_writes;
        m.last_en_ms = now;
        if (m.ignore_en > 0u) {
            --m.ignore_en;
            break;
        }
        /* The later write wins; one for what is already on its way
         * changes nothing. */
        const bool target = (p[1] == m.on_arg) && m.input_ok;
        if (!m.pending || target != m.target) {
            m.pending = true;
            m.target  = target;
            m.en_at   = now;
        }
        break;
    }
    case PDMINI_OUTPUT_DATA:
        ++m.data_writes;
        if (p[1] <= 4u && !m.ignore_data) {
            m.mv[p[1]] = (uint16_t)(p[2] | (p[3] << 8));
            m.ma[p[1]] = (uint16_t)(p[4] | (p[5] << 8));
        }
        break;
    default:
        break;
    }
}

static const pdmini_io_t k_io = { m_attach, m_detach, m_send, NULL };

/* The module powered and the driver started at tick @p t0. */
static void fresh_at(uint32_t t0)
{
    memset(&m, 0, sizeof(m));
    m.powered  = true;
    m.on_arg   = 1u;
    m.input_ok = true;
    m.slot     = 0;
    m.mv[0] = 5000u;
    m.ma[0] = 1000u;
    m.switch_to = -1;
    m.id_says   = -1;
    now = t0;
    pdmini_init(&d, &k_io, now);
}

static void fresh(void)
{
    fresh_at(1000u);
}

/* @p ms milliseconds: the module settles and talks, the driver steps. */
static void run(uint32_t ms, bool want_off_seen_on_check)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ++now;
        if (m.pending && (uint32_t)(now - m.en_at) >= m.settle_ms) {
            m.pending = false;
            if (want_off_seen_on_check && !m.output && m.target) {
                m.switched_on_by_off = true;
            }
            if (!m.output && m.target) {
                m.on_at_mv = m.mv[m.slot];
            }
            m.output = m.target;
        }
        if (m.self_off_ms != 0u && m.output && m.en_writes > 0u
            && (uint32_t)(now - m.last_en_ms) == m.self_off_ms) {
            m.output = false;                  /* its overcurrent protection */
        }
        if (m.self_on_ms != 0u && !m.output && m.en_writes > 0u
            && (uint32_t)(now - m.last_en_ms) == m.self_on_ms) {
            m.output = true;
            m.self_on_ms = 0u;
        }
        if (m.output) {
            ++m.on_ms;
        }
        if (m.attached && m.out_i < m.out_n
            && (int32_t)(now - m.out_at) >= 0) {
            pdmini_rx(&d, m.out[m.out_i++], now);
            m.out_at = now + ((m.byte_gap != 0u) ? m.byte_gap : 1u);
        }
        pdmini_step(&d, now);
    }
}

/* ON, OFF and ON again: the argument for on shown twice and relied on,
 * the output left on. */
static void learn_on_twice(void)
{
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(600u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
}

/* -------------------------------------------------------------- the codec */

TEST_CASE(the_crc_matches_every_value_the_sheet_prints)
{
    static const uint8_t req[15] = { 0x81, 0x82, 0x83, 0x85, 0x86, 0x87, 0x88,
                                     0x8A, 0xC2, 0xC3, 0xC6, 0xC7, 0x40, 0x44,
                                     0x45 };
    static const uint8_t crc[15] = { 0xE7, 0xB4, 0x85, 0x23, 0x70, 0x41, 0x6F,
                                     0x0D, 0x89, 0xB8, 0x4D, 0x7C, 0x91, 0x55,
                                     0x64 };
    for (unsigned i = 0; i < 15u; ++i) {
        CHECK_EQ(pdmini_crc8(&req[i], 1u), crc[i]);
    }
}

/* The pin driver's send (pd_uart_send()) asks this before it writes the
 * transmit FIFO: a request goes in whole or not at all, and nothing waits
 * for room. */
TEST_CASE(a_request_goes_into_the_fifo_whole_or_not_at_all)
{
    /* The joined FIFO of the RP2350 driver: 8 entries, empty after an
     * attach. */
    CHECK(pdmini_tx_fits(1u, 0u, 8u));
    CHECK(pdmini_tx_fits(PDMINI_REQ_MAX, 0u, 8u));
    CHECK(!pdmini_tx_fits(PDMINI_REQ_MAX + 1u, 0u, 16u));
    CHECK(!pdmini_tx_fits(0u, 0u, 8u));
    /* Bytes still waiting: the room left is what counts. */
    CHECK(pdmini_tx_fits(3u, 5u, 8u));
    CHECK(!pdmini_tx_fits(4u, 5u, 8u));
    CHECK(!pdmini_tx_fits(1u, 8u, 8u));
    /* A level past the depth is no room, not a wrapped difference. */
    CHECK(!pdmini_tx_fits(1u, 9u, 8u));
    CHECK(!pdmini_tx_fits(1u, 0u, 0u));
    /* The longest request this core builds, with its CRC. */
    CHECK(sizeof(((pdmini_t *)0)->req) == PDMINI_REQ_MAX);
}

TEST_CASE(a_reply_is_whole_only_with_its_length_and_its_check)
{
    uint8_t r[8] = { PDMINI_READ_DISPLAY, 0xB0, 0x36, 0xE8, 0x03, 0 };
    r[5] = pdmini_crc8(r, 5u);
    CHECK_EQ(pdmini_reply_frame(PDMINI_READ_DISPLAY, r, 0u), PDMINI_MORE);
    CHECK_EQ(pdmini_reply_frame(PDMINI_READ_DISPLAY, r, 5u), PDMINI_MORE);
    CHECK_EQ(pdmini_reply_frame(PDMINI_READ_DISPLAY, r, 6u), PDMINI_DONE);
    CHECK_EQ(pdmini_reply_frame(PDMINI_READ_STATE, r, 1u), PDMINI_BAD);
    r[5] ^= 1u;
    CHECK_EQ(pdmini_reply_frame(PDMINI_READ_DISPLAY, r, 6u), PDMINI_BAD);
    CHECK_EQ(pdmini_reply_frame(0x47, r, 1u), PDMINI_BAD);

    /* WHO_AM_I: command, length, text, and 0x0A or a CRC. */
    uint8_t w[8] = { PDMINI_WHO_AM_I, 3u, 'a', 'b', 'c', 0x0Au };
    CHECK_EQ(pdmini_reply_frame(PDMINI_WHO_AM_I, w, 1u), PDMINI_MORE);
    CHECK_EQ(pdmini_reply_frame(PDMINI_WHO_AM_I, w, 5u), PDMINI_MORE);
    CHECK_EQ(pdmini_reply_frame(PDMINI_WHO_AM_I, w, 6u), PDMINI_DONE);
    w[5] = pdmini_crc8(w, 5u);
    CHECK_EQ(pdmini_reply_frame(PDMINI_WHO_AM_I, w, 6u), PDMINI_DONE);
    w[5] = 0x0Bu;
    CHECK_EQ(pdmini_reply_frame(PDMINI_WHO_AM_I, w, 6u), PDMINI_BAD);
}

/* ------------------------------------------------------------- the driver */

/* Nothing is said to the module before it has said who it is, the pins are
 * at rest between transactions, and the readings come in. */
TEST_CASE(the_module_is_identified_then_read_with_the_pins_at_rest_between)
{
    fresh();
    m.v_mv = 12050u;
    m.i_ma = 340u;
    run(50u, false);
    CHECK(pdmini_status(&d)->online);
    run(1000u, false);
    const pdmini_status_t *st = pdmini_status(&d);
    CHECK_EQ(st->v_mv, 12050u);
    CHECK_EQ(st->i_ma, 340u);
    CHECK_EQ(st->in_state, 5u);
    CHECK_EQ(st->vin_mv, 24000u);
    CHECK(st->samples >= 8u);
    CHECK_EQ(st->errors, 0u);
    CHECK_EQ(m.sends_detached, 0u);
    CHECK_EQ(m.en_writes, 0u);                 /* nothing asked, nothing written */
    /* Between transactions the pins are at rest. */
    unsigned rest = 0u;
    for (int k = 0; k < 200; ++k) {
        run(1u, false);
        rest += (d.phase == PD_GAP || d.phase == PD_IDLE) && !m.attached;
    }
    CHECK(rest > 0u);
}

/* ON and the set points: written into the active slot, each read back. */
TEST_CASE(an_output_and_its_set_points_are_written_and_read_back)
{
    fresh();
    m.slot = 2;
    run(100u, false);
    pdmini_want(&d, true, 12000u, 1500u);
    run(1500u, false);
    const pdmini_status_t *st = pdmini_status(&d);
    CHECK(m.output);
    CHECK(st->output);
    CHECK_EQ(m.mv[2], 12000u);
    CHECK_EQ(m.ma[2], 1500u);
    CHECK_EQ(st->set_mv, 12000u);
    CHECK_EQ(st->set_ma, 1500u);
    CHECK_EQ(m.en_writes, 1u);
    CHECK(!st->stuck);

    pdmini_want(&d, false, 12000u, 1500u);
    run(600u, false);
    CHECK(!m.output);
    CHECK(!pdmini_status(&d)->output);
    CHECK_EQ(m.en_writes, 2u);
}

/* Set points outside the module's range are clamped to it. */
TEST_CASE(set_points_are_clamped_to_the_module)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, false, 25000u, 10u);
    run(1000u, false);
    CHECK_EQ(m.mv[0], PDMINI_V_MAX_MV);
    CHECK_EQ(m.ma[0], PDMINI_I_MIN_MA);
}

/*
 * A module that reads OUTPUT_EN the way the sheet says: ON takes the other
 * argument after two that do not take, and is remembered, so the next OFF
 * is right first time.
 */
TEST_CASE(the_on_argument_is_learnt_from_the_module)
{
    fresh();
    m.on_arg = 0u;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(2000u, false);
    CHECK(m.output);
    CHECK_EQ(m.en_writes, 3u);                 /* 1, 1, then 0 */
    CHECK_EQ(d.on_value, 0u);
    pdmini_want(&d, false, 5000u, 1000u);
    run(600u, false);
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, 4u);
}

/* An OFF writes nothing to an output that is already off, and cannot switch
 * on one that was off, whichever way the module reads the argument. */
TEST_CASE(an_off_never_switches_an_output_on)
{
    for (uint8_t arg = 0u; arg <= 1u; ++arg) {
        fresh();
        m.on_arg = arg;
        run(100u, false);
        pdmini_want(&d, false, 5000u, 1000u);
        run(2000u, true);
        CHECK(!m.output);
        CHECK_EQ(m.en_writes, 0u);
        CHECK(!m.switched_on_by_off);

        /* And one that is on goes off, the inverted module included. */
        fresh();
        m.on_arg = arg;
        m.output = true;
        run(100u, false);
        pdmini_want(&d, false, 5000u, 1000u);
        run(2000u, true);
        CHECK(!m.output);
        CHECK(!m.switched_on_by_off);
    }
}

/* The confirming read waits until the output has settled; a write that takes
 * 200ms to show is confirmed with one write, not taken for a failure. */
TEST_CASE(the_confirming_read_waits_for_the_output_to_settle)
{
    fresh();
    m.settle_ms = 200u;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    CHECK_EQ(m.en_writes, 1u);
}

/* An input that is not ready will not switch on: four writes and the output
 * is stuck; once the input is ready it is tried again. */
TEST_CASE(an_on_that_does_not_take_is_stuck_and_tried_again)
{
    fresh();
    m.input_ok = false;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(2000u, false);
    CHECK(pdmini_status(&d)->stuck);
    CHECK_EQ(m.en_writes, 4u);
    m.input_ok = true;
    run(3000u, false);
    CHECK(m.output);
    CHECK(!pdmini_status(&d)->stuck);
}

/* A module that is not there is asked who it is, once a second, and nothing
 * else; one that goes quiet is noticed after three failures and asked
 * again; one that answers garbage counts its errors. */
TEST_CASE(a_module_that_is_not_there_or_goes_quiet_is_noticed)
{
    fresh();
    m.powered = false;
    pdmini_want(&d, true, 5000u, 1000u);
    run(3500u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK_EQ(m.en_writes, 0u);
    CHECK(m.sends >= 3u && m.sends <= 5u);

    m.powered = true;
    run(1500u, false);
    CHECK(pdmini_status(&d)->online);

    m.powered = false;
    run(2000u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK(pdmini_status(&d)->errors >= 3u);

    fresh();
    m.bad_crc = true;
    m.whoami_crc = true;
    run(3000u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK(pdmini_status(&d)->errors >= 2u);
}

/* An ON waits for the set points: the output never comes on at what the
 * active slot held before. */
TEST_CASE(an_on_waits_for_the_set_points)
{
    fresh();
    m.mv[0] = 5000u;
    run(100u, false);
    pdmini_want(&d, true, 12000u, 1500u);
    run(1500u, false);
    CHECK(m.output);
    CHECK_EQ(m.on_at_mv, 12000u);
}

/* A module slow to answer the display reads does not starve the state and
 * the input. */
TEST_CASE(slow_display_reads_do_not_starve_the_others)
{
    fresh();
    m.display_delay = 120u;
    run(4000u, false);
    CHECK(m.reads[PDMINI_READ_DISPLAY] >= 10u);
    CHECK(m.reads[PDMINI_READ_STATE] >= 4u);
    CHECK(m.reads[PDMINI_READ_INPUT] >= 4u);
}

/* The active slot and what is in it are read again: a change made on the
 * module's own buttons is put back to what is asked. */
TEST_CASE(the_slot_is_read_again_and_put_back)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, false, 9000u, 700u);
    run(1000u, false);
    CHECK_EQ(m.mv[0], 9000u);
    m.mv[0] = 3300u;                           /* turned on the module */
    run(2000u, false);
    CHECK_EQ(m.mv[0], 9000u);
    m.slot = 3;                                /* another slot chosen */
    run(2500u, false);
    CHECK_EQ(m.mv[3], 9000u);
    CHECK_EQ(m.ma[3], 700u);
}

/* Set points the module will not take: three writes and they are stuck,
 * tried again two seconds on; the readings go on meanwhile, and the ON
 * that waits on them does not come. */
TEST_CASE(set_points_that_do_not_take_are_stuck_and_bounded)
{
    fresh();
    m.ignore_data = true;
    run(100u, false);
    pdmini_want(&d, true, 12000u, 1500u);
    run(1000u, false);
    CHECK(pdmini_status(&d)->set_stuck);
    CHECK_EQ(m.data_writes, 3u);
    const uint32_t samples = pdmini_status(&d)->samples;
    run(1000u, false);
    CHECK(pdmini_status(&d)->samples > samples + 5u);
    run(3000u, false);
    CHECK(m.data_writes >= 6u && m.data_writes <= 9u);
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, 0u);
}

/* Stuck clears whenever the output is seen where it was asked, however it
 * got there. */
TEST_CASE(stuck_clears_when_the_output_is_seen_as_asked)
{
    fresh();
    m.input_ok = false;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(pdmini_status(&d)->stuck);
    m.output = true;                           /* switched on at the module */
    run(800u, false);
    CHECK(!pdmini_status(&d)->stuck);
    CHECK(pdmini_status(&d)->output);
}

/* An OFF asked for while an ON waits to be confirmed does not wait out the
 * 250ms: the state is read at once, and the output switched off the
 * moment it reads on. */
TEST_CASE(an_off_does_not_wait_behind_an_on_being_confirmed)
{
    fresh();
    m.settle_ms = 60u;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    unsigned guard = 0u;
    while (m.en_writes == 0u && guard++ < 2000u) {
        run(1u, false);
    }
    run(10u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    m.on_ms = 0u;
    run(600u, false);
    CHECK(!m.output);
    /* On for its 60ms to come on, a read or two, and its 60ms to go off:
     * waiting out the confirmation would be 250ms and the same again. */
    CHECK(m.on_ms < 150u);
    CHECK_EQ(m.en_writes, 2u);

    /* An ON that never comes is not answered with an OFF. */
    fresh();
    m.input_ok = false;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    guard = 0u;
    while (m.en_writes == 0u && guard++ < 2000u) {
        run(1u, false);
    }
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u, true);
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, 1u);
}

/* A module whose replies stop while its output is on still gets an OFF:
 * sent blind while one is asked for, with the argument a read-back showed
 * to mean on -- and none goes to a module whose polarity was never shown. */
TEST_CASE(an_off_reaches_a_module_that_stopped_answering)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(m.output);
    m.mute = true;
    run(2500u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK(m.output);                           /* nothing asked otherwise */
    pdmini_want(&d, false, 5000u, 1000u);
    run(2500u, true);
    CHECK(!m.output);
    CHECK(!m.switched_on_by_off);

    /* On from the module's own buttons: no read-back has shown which
     * argument means off, so nothing is sent blind. */
    fresh();
    m.output = true;
    run(1000u, false);
    m.mute = true;
    pdmini_want(&d, false, 5000u, 1000u);
    run(3000u, false);
    CHECK_EQ(m.en_writes, 1u);                 /* the one before it went quiet */
}

/* Run until the driver has written OUTPUT_EN @p n times, at most 3s. */
static void run_to_en_write(unsigned n)
{
    for (unsigned k = 0u; m.en_writes < n && k < 3000u; ++k) {
        run(1u, false);
    }
}

/* With the argument for off known, an OFF asked for while an ON waits to be
 * confirmed is written at once, and an ON slower than the confirmation never
 * shows; with it not yet known, the ON is watched past its 250ms. */
TEST_CASE(an_off_cancels_a_slow_on)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    learn_on_twice();
    pdmini_want(&d, false, 5000u, 1000u);
    run(600u, false);
    CHECK(!m.output);
    CHECK(d.on_confirmed);
    m.settle_ms = 300u;
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(3u);
    run(10u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    m.on_ms = 0u;
    run(1500u, false);
    CHECK(!m.output);
    CHECK_EQ(m.on_ms, 0u);
    CHECK_EQ(m.en_writes, 4u);

    fresh();
    m.settle_ms = 300u;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(1u);
    run(10u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1500u, false);
    CHECK(!m.output);
    /* Seen on as it came on, at 300ms, and its 300ms to go off. */
    CHECK(m.on_ms < 400u);
    CHECK(d.on_seen);
    CHECK_EQ(d.on_value, 1u);
}

/* A module that reads OUTPUT_EN the way the sheet says, its ON cancelled
 * while the third write is being confirmed: seen on, the argument is learnt
 * there, and the OFF is right first time. */
TEST_CASE(a_watched_on_teaches_the_argument)
{
    fresh();
    m.on_arg = 0u;
    m.settle_ms = 100u;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(3u);
    run(10u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    m.on_ms = 0u;
    run(1500u, false);
    CHECK(!m.output);
    CHECK_EQ(d.on_value, 0u);
    CHECK_EQ(m.en_writes, 4u);
    CHECK(m.on_ms < 200u);
}

/* Once a read-back has shown which argument means off, an OFF slower than
 * two confirmations is written again with that argument only: the other
 * would be an ON, and undo it. */
TEST_CASE(a_known_argument_is_not_tried_the_other_way)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    m.settle_ms = 600u;
    pdmini_want(&d, false, 5000u, 1000u);
    run(3000u, true);
    CHECK(!m.output);
    CHECK(!m.switched_on_by_off);
}

/* An ON whose pins are still being handed over when an OFF is asked for is
 * not sent. */
TEST_CASE(an_on_not_yet_sent_is_dropped_by_an_off)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    for (unsigned k = 0u; k < 3000u
         && !(d.phase == PD_ATTACH && d.cmd == PDMINI_OUTPUT_EN); ++k) {
        run(1u, false);
    }
    CHECK(d.phase == PD_ATTACH);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u, true);
    CHECK(!m.output);
    CHECK_EQ(m.on_ms, 0u);
    CHECK_EQ(m.en_writes, 0u);
}

/* A slot chosen on the module's buttons once its set points read back right
 * is not the one switched on: the slot is read again straight before the
 * ON, and the new slot given the set points first. */
TEST_CASE(the_slot_is_read_again_straight_before_an_on)
{
    fresh();
    m.mv[3] = 20000u;
    m.ma[3] = 3000u;
    m.switch_to = 3;
    m.switch_mv = 12000u;
    run(100u, false);
    pdmini_want(&d, true, 12000u, 1500u);
    run(2000u, false);
    CHECK(m.output);
    CHECK_EQ(m.slot, 3);
    CHECK_EQ(m.on_at_mv, 12000u);
}

/* A module that goes quiet straight after an ON is owed the OFF however
 * many rounds of WHO_AM_I go unanswered before it is asked for. */
TEST_CASE(an_owed_off_outlasts_the_rounds_that_find_nothing)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    pdmini_want(&d, false, 5000u, 1000u);
    run(600u, false);
    CHECK(d.on_confirmed);
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(m.en_writes + 1u);
    m.mute = true;
    run(8000u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK(m.output);
    pdmini_want(&d, false, 5000u, 1000u);
    run(2500u, true);
    CHECK(!m.output);
    CHECK(!m.switched_on_by_off);
}

/* Another module, the other way round, in place of one that went quiet
 * with its output on: it answers who it is, and is read rather than sent
 * the old one's OFF, which would be its ON. */
TEST_CASE(no_blind_off_goes_to_a_module_that_answers)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    m.mute = true;
    run(2500u, false);
    CHECK(!pdmini_status(&d)->online);
    for (unsigned k = 0u; k < 2000u && d.phase != PD_IDLE; ++k) {
        run(1u, false);                        /* changed between rounds */
    }
    m.mute   = false;                          /* the other module */
    m.output = false;
    m.on_arg = 0u;
    const unsigned writes = m.en_writes;
    pdmini_want(&d, false, 5000u, 1000u);
    run(3000u, true);
    CHECK(pdmini_status(&d)->online);
    CHECK(!m.output);
    CHECK(!m.switched_on_by_off);
    CHECK_EQ(m.en_writes, writes);
    /* And its argument for on is learnt afresh once the last one's does not
     * take four times. */
    pdmini_want(&d, true, 5000u, 1000u);
    run(6000u, false);
    CHECK(m.output);
    CHECK_EQ(d.on_value, 0u);
}

/* An OFF that does not take is written again without the pause an ON
 * waits out: four ignored, and the fifth goes straight on. */
TEST_CASE(an_off_is_not_paused_by_writes_that_did_not_take)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    const unsigned writes = m.en_writes;
    m.ignore_en = 4u;
    pdmini_want(&d, false, 5000u, 1000u);
    run(1500u, false);
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, writes + 5u);
    run(600u, false);
    CHECK(!pdmini_status(&d)->stuck);          /* seen off: not stuck */
}

/* A set point waiting for its pins when an OFF is asked for, with the
 * output on, is not sent: the OFF goes first. */
TEST_CASE(a_set_point_not_yet_sent_is_dropped_by_an_off)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    pdmini_want(&d, true, 15000u, 1000u);
    for (unsigned k = 0u; k < 3000u
         && !(d.phase == PD_ATTACH && d.cmd == PDMINI_OUTPUT_DATA); ++k) {
        run(1u, false);
    }
    CHECK(d.phase == PD_ATTACH);
    pdmini_want(&d, false, 15000u, 1000u);
    const unsigned data = m.data_writes;
    run(5u, false);
    CHECK_EQ(m.data_writes, data);
    run(600u, false);
    CHECK(!m.output);
}

/* A slot number past the module's five is no slot: nothing is written to
 * a slot taken for it, and nothing switched on. */
TEST_CASE(a_slot_past_four_is_no_slot)
{
    fresh();
    m.slot    = 2;
    m.mv[2]   = 20000u;
    m.id_says = 7;
    run(100u, false);
    pdmini_want(&d, true, 12000u, 1500u);
    run(4000u, false);
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, 0u);
    CHECK_EQ(m.data_writes, 0u);
    CHECK(pdmini_status(&d)->errors >= 3u);
}

/* Set points answered for another slot than asked fail, and do not hold
 * the driver asking for them again and again. */
TEST_CASE(set_points_for_another_slot_fail)
{
    fresh();
    m.other_slot = true;
    run(100u, false);
    pdmini_want(&d, false, 9000u, 700u);
    run(3000u, false);
    CHECK(pdmini_status(&d)->errors >= 3u);
    CHECK(m.reads[PDMINI_READ_DATA] < 20u);
    CHECK_EQ(m.data_writes, 0u);
}

/* Another device that frames a WHO_AM_I reply the same way is not taken
 * for the module, and nothing is written to it. */
TEST_CASE(another_device_is_not_the_module)
{
    fresh();
    m.who = "SOMETHING ELSE V2";
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(3000u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK_EQ(m.en_writes, 0u);
    CHECK_EQ(m.data_writes, 0u);
    CHECK_EQ(m.reads[PDMINI_READ_STATE], 0u);
}

/* A module that answers who it is with another device's text, in place of
 * one that went quiet with its output on, is not silence: it is sent no
 * blind OFF, which may be its ON. */
TEST_CASE(no_blind_off_goes_to_another_device_that_answers)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    m.mute = true;
    run(2500u, false);
    CHECK(!pdmini_status(&d)->online);
    for (unsigned k = 0u; k < 2000u && d.phase != PD_IDLE; ++k) {
        run(1u, false);
    }
    m.mute   = false;
    m.who    = "SOMETHING ELSE V2";
    m.output = false;
    m.on_arg = 0u;
    const unsigned writes = m.en_writes;
    pdmini_want(&d, false, 5000u, 1000u);
    run(3000u, true);
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, writes);
}

/* A reply that drips is not waited for past the whole transaction's time,
 * and an OFF does not wait behind a slow read. */
TEST_CASE(a_slow_reply_holds_neither_the_pins_nor_an_off)
{
    fresh();
    m.byte_gap = 59u;                          /* a 36-byte WHO_AM_I: 2.1s */
    run(3000u, false);
    CHECK(!pdmini_status(&d)->online);
    CHECK(m.attach_max <= PDMINI_ATTACH_MS + PDMINI_TXN_MS + 2u);

    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    m.display_delay = 300u;
    for (unsigned k = 0u; k < 3000u
         && !(d.phase == PD_WAIT && d.cmd == PDMINI_READ_DISPLAY); ++k) {
        run(1u, false);
    }
    const unsigned writes = m.en_writes;
    pdmini_want(&d, false, 5000u, 1000u);
    run(30u, false);
    CHECK_EQ(m.en_writes, writes + 1u);        /* the OFF, not the reply */
    run(600u, false);
    CHECK(!m.output);

    /* And with an ON still being confirmed, the watch reads at once. */
    fresh();
    run(100u, false);
    m.settle_ms = 200u;
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(1u);
    m.display_delay = 300u;
    for (unsigned k = 0u; k < 300u
         && !(d.phase == PD_WAIT && d.cmd == PDMINI_READ_DISPLAY); ++k) {
        run(1u, false);
    }
    CHECK(d.phase == PD_WAIT && d.cmd == PDMINI_READ_DISPLAY);
    const unsigned states = m.reads[PDMINI_READ_STATE];
    pdmini_want(&d, false, 5000u, 1000u);
    run(30u, false);
    CHECK(m.reads[PDMINI_READ_STATE] > states);
}

/* A module the other way round, on from its own buttons: the first OFF
 * guessed is its ON, and its overcurrent protection switches it off in the
 * meantime.  That is not taken to show which argument is which, so once
 * it is on again an OFF still tries both. */
TEST_CASE(an_output_that_went_off_by_itself_teaches_nothing)
{
    fresh();
    m.on_arg = 0u;
    m.output = true;
    m.self_off_ms = 200u;
    run(100u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1000u, false);
    CHECK(!m.output);
    CHECK(!d.on_confirmed);
    m.self_off_ms = 0u;
    m.output = true;                           /* on again from its buttons */
    run(3000u, true);
    CHECK(!m.output);
}

/* ON asked again while a slow OFF waits to be confirmed: the output still
 * reading on is not taken to show that the OFF's argument means on. */
TEST_CASE(an_on_asked_over_a_pending_off_teaches_nothing)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    m.settle_ms = 300u;
    const unsigned writes = m.en_writes;
    pdmini_want(&d, false, 5000u, 1000u);
    run_to_en_write(writes + 1u);
    run(10u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(3000u, false);
    CHECK_EQ(d.on_value, 1u);
    CHECK(m.output);
}

/* A set point dropped for an OFF that also changes the set points leaves
 * nothing stuck: the new ones are written straight after the OFF. */
TEST_CASE(a_dropped_set_point_leaves_nothing_stuck)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    pdmini_want(&d, true, 15000u, 1000u);
    for (unsigned k = 0u; k < 3000u
         && !(d.phase == PD_ATTACH && d.cmd == PDMINI_OUTPUT_DATA); ++k) {
        run(1u, false);
    }
    CHECK(d.phase == PD_ATTACH);
    pdmini_want(&d, false, 9000u, 700u);
    run(600u, false);
    CHECK(!m.output);
    CHECK(!pdmini_status(&d)->set_stuck);
    CHECK_EQ(m.mv[0], 9000u);
}

/* Set points changed while an ON read back for the old ones waits for its
 * pins: that ON is not sent, and the output comes on at the new ones. */
TEST_CASE(an_on_is_dropped_when_its_set_points_change)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 20000u, 1000u);
    for (unsigned k = 0u; k < 3000u
         && !(d.phase == PD_ATTACH && d.cmd == PDMINI_OUTPUT_EN); ++k) {
        run(1u, false);
    }
    CHECK(d.phase == PD_ATTACH);
    pdmini_want(&d, true, 5000u, 1000u);
    run(2000u, false);
    CHECK(m.output);
    CHECK_EQ(m.on_at_mv, 5000u);
    CHECK_EQ(m.en_writes, 1u);
}

/* A module swapped between two reads for one that reads OUTPUT_EN the other
 * way round, and on: the learnt argument is put in doubt after four writes
 * that do not take, and the other one switches it off. */
TEST_CASE(a_learnt_argument_that_stops_working_is_doubted)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    m.on_arg = 0u;                             /* swapped, and on */
    m.output = true;
    pdmini_want(&d, false, 5000u, 1000u);
    run(3000u, true);
    CHECK(!m.output);
}

/* Set points changed while the old ones wait for their pins, the output
 * on: the old ones are not sent. */
TEST_CASE(stale_set_points_are_not_sent)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    pdmini_want(&d, true, 20000u, 1000u);
    for (unsigned k = 0u; k < 3000u
         && !(d.phase == PD_ATTACH && d.cmd == PDMINI_OUTPUT_DATA); ++k) {
        run(1u, false);
    }
    CHECK(d.phase == PD_ATTACH);
    pdmini_want(&d, true, 6000u, 1000u);
    const unsigned data = m.data_writes;
    run(5u, false);
    CHECK_EQ(m.data_writes, data);
    run(1000u, false);
    CHECK_EQ(m.mv[0], 6000u);
}

/* Firmware that does not answer PDMINI_READ_INPUT is asked three times and
 * then only every 5s, so its 400ms windows do not hold up the rest; a
 * module that only lost those three answers is capped once it answers. */
TEST_CASE(an_unanswered_input_read_is_given_up)
{
    fresh();
    m.no_input = true;
    run(100u, false);
    run(3000u, false);
    const unsigned asked = m.reads[PDMINI_READ_INPUT];
    CHECK_EQ(asked, PDMINI_INPUT_MISSES);
    CHECK(pdmini_status(&d)->online);
    run(3000u, false);
    CHECK(m.reads[PDMINI_READ_INPUT] <= asked + 1u);

    m.no_input = false;                       /* it answers after all */
    m.input_mv = 4885u;                       /* off the 10mV grid */
    for (int k = 0; k < 700; ++k) {           /* set points all the while */
        pdmini_want(&d, false, (uint16_t)(6000u + 10u * (unsigned)(k % 50)),
                    1000u);
        run(10u, false);
    }
    pdmini_want(&d, false, 8000u, 1000u);
    run(1500u, false);
    CHECK_EQ(m.mv[0], 4180u);                 /* 4885 - 700, rounded down */
}

/*
 * A module that has answered the input read once and then stops answering
 * it: three misses do not make it firmware without the read.  With nothing
 * asked, the input is still asked once a second (PDMINI_SLOT_MS), not every
 * PDMINI_INPUT_RETRY_MS; with a set point asked, the set point waits for an
 * input reading rather than going out uncapped.
 */
TEST_CASE(an_input_read_that_stops_answering_is_asked_once_a_second)
{
    fresh();
    run(1500u, false);
    CHECK(d.input_seen);
    m.no_input = true;
    run(4000u, false);
    CHECK_EQ(d.input_misses, PDMINI_INPUT_MISSES);
    CHECK(d.input_seen);
    const unsigned asked = m.reads[PDMINI_READ_INPUT];
    run(6000u, false);
    CHECK(m.reads[PDMINI_READ_INPUT] >= asked + 5u);
    CHECK(m.reads[PDMINI_READ_INPUT] <= asked + 7u);
    CHECK(pdmini_status(&d)->online);

    fresh();
    run(100u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1500u, false);
    m.no_input = true;
    run(4000u, false);
    CHECK_EQ(d.input_misses, PDMINI_INPUT_MISSES);
    pdmini_want(&d, false, 6000u, 1000u);
    run(3000u, false);
    CHECK_EQ(m.mv[0], 5000u);                  /* held, not written blind */
    m.no_input = false;
    run(2000u, false);
    CHECK_EQ(m.mv[0], 6000u);
}

/* The same module, on, goes quiet, answers again and goes quiet again: the
 * argument it showed is kept, and an OFF still reaches it blind. */
TEST_CASE(an_argument_outlasts_a_module_that_comes_back)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    CHECK(d.on_confirmed);
    m.mute = true;
    run(2500u, false);
    CHECK(!pdmini_status(&d)->online);
    m.mute = false;
    run(1500u, false);
    CHECK(pdmini_status(&d)->online);
    CHECK(d.on_confirmed);
    m.mute = true;
    run(2500u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(2500u, true);
    CHECK(!m.output);
}

/* A module the other way round, whose output comes on by itself just after
 * the first ON guessed -- its OFF.  Seen once, the guess is not relied on:
 * the OFF that follows tries the other argument after two. */
TEST_CASE(an_output_that_came_on_by_itself_is_not_relied_on)
{
    fresh();
    m.on_arg = 0u;
    m.self_on_ms = 50u;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1000u, false);
    CHECK(m.output);
    CHECK(!d.on_confirmed);
    pdmini_want(&d, false, 5000u, 1000u);
    m.on_ms = 0u;
    run(2000u, true);
    CHECK(!m.output);
    CHECK(m.on_ms < 900u);
}

/* An ON that went out, its OFF lost, and then nothing answers: the ON is
 * owed an OFF, sent blind. */
TEST_CASE(an_on_sent_and_unsettled_is_owed_an_off)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    pdmini_want(&d, false, 5000u, 1000u);
    run(600u, false);
    CHECK(!m.output);
    m.settle_ms = 100u;
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(m.en_writes + 1u);
    m.ignore_en = 1u;                          /* the OFF is lost */
    pdmini_want(&d, false, 5000u, 1000u);
    run_to_en_write(m.en_writes + 1u);
    m.mute = true;
    run(6000u, true);
    CHECK(!m.output);
}

/* Live set points the module will not take: the output goes off rather
 * than stay at the old ones, and stays off while ON is still asked, until
 * an OFF and a new ON. */
TEST_CASE(live_set_points_that_will_not_take_switch_the_output_off)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 20000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    m.ignore_data = true;
    for (int k = 0; k < 40; ++k) {             /* asked every pass, as the */
        pdmini_want(&d, true, 5000u, 1000u);   /* IOmcu does         */
        run(50u, false);
    }
    CHECK(!m.output);
    CHECK(pdmini_status(&d)->set_stuck);
    m.ignore_data = false;                     /* takes them now, but ON */
    for (int k = 0; k < 60; ++k) {             /* is still only repeated */
        pdmini_want(&d, true, 5000u, 1000u);
        run(50u, false);
    }
    CHECK(!m.output);
    pdmini_want(&d, false, 5000u, 1000u);
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(2000u, false);
    CHECK(m.output);
    CHECK_EQ(m.on_at_mv, 5000u);
}

/* Only the state reads go unanswered, the rest still do, after an ON went
 * out and its OFF was lost: the module is taken for gone, and the OFF it is
 * owed goes blind. */
TEST_CASE(state_reads_that_fail_are_not_hidden_by_the_rest)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    pdmini_want(&d, false, 5000u, 1000u);
    run(600u, false);
    CHECK(!m.output);
    m.settle_ms = 100u;
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(m.en_writes + 1u);
    m.ignore_en = 1u;                          /* the OFF is lost */
    m.no_state  = true;
    pdmini_want(&d, false, 5000u, 1000u);
    run(5000u, true);
    CHECK(!m.output);
    CHECK(pdmini_status(&d)->errors >= 3u);
}

/* State reads answered with garbage are not silence: no blind OFF goes,
 * and the module is asked who it is first. */
TEST_CASE(state_reads_answered_wrongly_send_nothing_blind)
{
    fresh();
    run(100u, false);
    learn_on_twice();
    m.junk_state = true;
    m.ignore_en  = 1u;                         /* the OFF itself is lost */
    pdmini_want(&d, false, 5000u, 1000u);
    run_to_en_write(m.en_writes + 1u);         /* the ordinary OFF */
    const unsigned writes = m.en_writes;
    const unsigned asked = m.reads[PDMINI_WHO_AM_I];
    run(3000u, false);
    CHECK_EQ(m.en_writes, writes);
    CHECK(m.reads[PDMINI_WHO_AM_I] > asked);
}

/* Not knowing is not off: a module that has answered and is not read off
 * now may be on; one that never answered on these pins is not. */
TEST_CASE(an_output_not_read_may_be_on)
{
    fresh();
    m.powered = false;
    run(1500u, false);
    CHECK(!pdmini_may_be_on(&d));              /* nothing ever answered */
    m.powered = true;
    run(1500u, false);
    CHECK(pdmini_status(&d)->online);
    CHECK(!pdmini_may_be_on(&d));              /* read off */
    m.no_state = true;
    run(3000u, false);
    CHECK(pdmini_may_be_on(&d));               /* answered, not read now */
    m.no_state = false;
    run(2000u, false);
    CHECK(!pdmini_may_be_on(&d));
    CHECK(!pdmini_may_be_on(NULL));
}

/* Wiring restored after a restart: the module may be on until read off,
 * and a module that answers nothing for 10s is taken not to be there. */
TEST_CASE(a_restored_module_may_be_on_until_read)
{
    fresh();
    pdmini_restored(&d);
    CHECK(pdmini_may_be_on(&d));
    run(1500u, false);
    CHECK(!pdmini_may_be_on(&d));              /* answered and read off */

    fresh();
    m.powered = false;
    pdmini_restored(&d);
    run(5000u, false);
    CHECK(pdmini_may_be_on(&d));
    run(7000u, false);
    CHECK(!pdmini_may_be_on(&d));              /* nothing there */

    /* Silence broken by any answer starts the count again. */
    fresh();
    m.powered = false;
    pdmini_restored(&d);
    run(6000u, false);
    m.powered = true;
    m.who = "SOMETHING ELSE";                  /* answers, but wrongly */
    run(2000u, false);
    m.powered = false;
    run(6000u, false);
    CHECK(pdmini_may_be_on(&d));
    pdmini_restored(NULL);
}

/* The module's own protection switches the output off while ON is asked:
 * it is not switched on again, and stays off until an OFF and a new ON. */
TEST_CASE(an_output_the_module_switched_off_stays_off)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    const unsigned writes = m.en_writes;
    m.output = false;                          /* its overcurrent trip */
    for (int k = 0; k < 40; ++k) {             /* ON repeated every pass */
        pdmini_want(&d, true, 5000u, 1000u);
        run(50u, false);
    }
    CHECK(!m.output);
    CHECK_EQ(m.en_writes, writes);
    CHECK(pdmini_status(&d)->tripped);
    pdmini_want(&d, false, 5000u, 1000u);
    CHECK(!pdmini_status(&d)->tripped);
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
}

/* Fed 4.88V and asked for 5.88V: the module is given no more than its
 * input less PDMINI_CAP_MV, and comes on at that. */
TEST_CASE(a_set_point_over_the_input_is_kept_under_it)
{
    fresh();
    m.input_mv = 4880u;
    pdmini_want(&d, true, 5880u, 1000u);      /* asked before anything read */
    run(3000u, false);
    CHECK_EQ(m.data_writes, 1u);              /* one write, already capped */
    CHECK_EQ(m.mv[0], 4880u - PDMINI_CAP_MV);
    CHECK(m.output);
    CHECK_EQ(m.on_at_mv, 4880u - PDMINI_CAP_MV);
    CHECK(!pdmini_status(&d)->set_stuck);
    /* Under the cap, the set point is the one asked. */
    pdmini_want(&d, true, 3300u, 1000u);
    run(1500u, false);
    CHECK_EQ(m.mv[0], 3300u);
}

/* A slot already holding the voltage asked still waits for the input to be
 * read before it is switched on; and an input that can no longer be read
 * holds back the set points and the ON, not the other readings. */
TEST_CASE(nothing_is_switched_on_before_the_input_is_read)
{
    fresh();
    m.input_mv = 4880u;
    m.mv[0] = 3000u;                          /* the slot already holds it */
    m.no_input = true;
    m.input_ok = true;
    run(100u, false);
    run(400u, false);
    pdmini_want(&d, true, 3000u, 1000u);
    run(300u, false);
    CHECK_EQ(m.en_writes, 0u);               /* the input not yet given up */
    m.no_input = false;
    run(2000u, false);
    CHECK(m.output);

    /* Read once, then no more: no new set point, the readings go on. */
    fresh();
    m.input_mv = 4880u;
    run(100u, false);
    pdmini_want(&d, false, 3000u, 1000u);
    run(1500u, false);
    CHECK_EQ(m.mv[0], 3000u);
    m.no_input = true;
    run(3000u, false);
    const unsigned writes = m.data_writes;
    const uint32_t samples = pdmini_status(&d)->samples;
    pdmini_want(&d, false, 4000u, 1000u);
    run(2000u, false);
    CHECK_EQ(m.data_writes, writes);
    CHECK(pdmini_status(&d)->samples > samples + 5u);
    /* Set points read back before, the input not known now: no ON. */
    pdmini_want(&d, true, 3000u, 1000u);
    run(2000u, false);
    CHECK_EQ(m.en_writes, 0u);
    CHECK(!m.output);
}

/* Set points changed every 50ms, faster than a write goes round: the input
 * is still read every half second, and a drop in it caps the next write. */
TEST_CASE(a_dragged_slider_does_not_starve_the_input)
{
    fresh();
    m.input_mv = 12000u;
    run(100u, false);
    run(1500u, false);
    const unsigned inputs = m.reads[PDMINI_READ_INPUT];
    for (int k = 0; k < 40; ++k) {
        pdmini_want(&d, false, (uint16_t)(6000u + 100u * (unsigned)(k % 20)),
                    1000u);
        if (k == 20) {
            m.input_mv = 5000u;                /* the source sagged */
        }
        run(50u, false);
    }
    CHECK(m.reads[PDMINI_READ_INPUT] >= inputs + 3u);
    pdmini_want(&d, false, 7000u, 1000u);
    run(1500u, false);
    CHECK_EQ(m.mv[0], 5000u - PDMINI_CAP_MV);
}

/*
 * A live output, its set point changed every 50ms for 5s with the confirm
 * slide off: the write and its read-back take longer than 50ms, and a new
 * set point is waiting after each.  The display is still read at least every
 * PDMINI_DISPLAY_MS + PDMINI_POLL_LATE_MS and two transactions, so the
 * panel, reading the count of readings off the page every 50ms, never sees
 * it stand for SUPPLY_LINK_STALE_MS and never cuts the output for readings
 * stopped.
 */
TEST_CASE(a_dragged_live_set_point_does_not_starve_the_display)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 6000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    supply_link_t sl;
    supply_link_init(&sl);
    uint16_t regs[LINK_SP_COUNT];
    memset(regs, 0, sizeof(regs));
    const unsigned displays = m.reads[PDMINI_READ_DISPLAY];
    const unsigned writes = m.data_writes;
    uint32_t seen = pdmini_status(&d)->samples;
    uint32_t seen_at = now;
    uint32_t gap_most = 0u;
    for (int k = 0; k < 100; ++k) {
        pdmini_want(&d, true, (uint16_t)(6000u + 100u * (unsigned)(k % 40)),
                    1000u);
        run(50u, false);
        const uint32_t samples = pdmini_status(&d)->samples;
        if (samples != seen) {
            seen = samples;
            seen_at = now;
        }
        if ((uint32_t)(now - seen_at) > gap_most) {
            gap_most = (uint32_t)(now - seen_at);
        }
        regs[LINK_SP_SAMPLES] = (uint16_t)samples;
        supply_link_read(&sl, regs, now);
        CHECK(!supply_link_blind(&sl, now));
    }
    CHECK(m.output);                           /* still on, never cut */
    CHECK(m.data_writes > writes + 20u);       /* the drag went on writing */
    CHECK(m.reads[PDMINI_READ_DISPLAY] >= displays + 5000u / 600u);
    CHECK(gap_most < PDMINI_DISPLAY_MS + PDMINI_POLL_LATE_MS + 100u);
    CHECK(gap_most < SUPPLY_LINK_STALE_MS);
}

/*
 * OFF asked, the voltage dragged every 50ms for 5s -- live with the output
 * off, whatever the confirm slide says -- and the module switches its output
 * on by itself (its button or AUTO OUT) 500ms into the drag.  The state
 * read, overdue, goes before the next set point, and the OFF follows it
 * within 1.5s.  The set points still go out during the drag.
 */
TEST_CASE(a_drag_does_not_hold_back_the_off_for_an_output_switched_on)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1500u, false);
    CHECK(!m.output);
    const unsigned writes = m.data_writes;
    const unsigned states = m.reads[PDMINI_READ_STATE];
    unsigned en_at_on = 0u;
    uint32_t on_at = 0u;
    uint32_t off_written = 0u;
    uint32_t off_seen = 0u;
    for (int k = 0; k < 100; ++k) {
        pdmini_want(&d, false, (uint16_t)(6000u + 100u * (unsigned)(k % 40)),
                    1000u);
        if (k == 10) {
            m.output = true;                   /* AUTO OUT, or its button */
            on_at = now;
            en_at_on = m.en_writes;
        }
        for (int t = 0; t < 50; ++t) {
            run(1u, false);
            if (on_at != 0u && off_written == 0u && m.en_writes > en_at_on) {
                off_written = now;
            }
            if (on_at != 0u && off_seen == 0u && !m.output) {
                off_seen = now;
            }
        }
    }
    CHECK(off_written != 0u);
    CHECK((uint32_t)(off_written - on_at) <= 1500u);
    CHECK(off_seen != 0u);
    CHECK((uint32_t)(off_seen - on_at) <= 1500u);
    CHECK(!m.output);
    CHECK(m.reads[PDMINI_READ_STATE] >= states + 4u);
    CHECK(m.data_writes >= writes + 75u);      /* 84 in this model */
}

/*
 * A live output, its set point dragged every 50ms for 5s, and the
 * module's protection switches the output off 500ms into the drag: the
 * overdue state read goes before the next set point and shows it tripped
 * within 1.5s.  The set points still go out until then.
 */
TEST_CASE(a_drag_does_not_hide_a_tripped_output)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 6000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    CHECK(pdmini_status(&d)->output);
    const unsigned writes = m.data_writes;
    uint32_t off_at = 0u;
    uint32_t tripped_at = 0u;
    unsigned writes_at_off = 0u;
    for (int k = 0; k < 100; ++k) {
        pdmini_want(&d, true, (uint16_t)(6000u + 100u * (unsigned)(k % 40)),
                    1000u);
        if (k == 10) {
            m.output = false;                  /* its overcurrent protection */
            off_at = now;
            writes_at_off = m.data_writes;
        }
        for (int t = 0; t < 50; ++t) {
            run(1u, false);
            if (off_at != 0u && tripped_at == 0u
                && pdmini_status(&d)->tripped) {
                tripped_at = now;
            }
        }
    }
    CHECK(tripped_at != 0u);
    CHECK((uint32_t)(tripped_at - off_at) <= 1500u);
    CHECK(!pdmini_status(&d)->output);
    CHECK(!m.output);                          /* held off, not on again */
    CHECK(writes_at_off >= writes + 6u);       /* the drag was writing */
}

/*
 * A module that answers every read 180ms late, a live output dragged every
 * 50ms for 10s: the overdue readings go ahead one at a time, so the set
 * points still go out, and the display still comes round before the panel
 * cuts the output for readings stopped.
 */
TEST_CASE(a_drag_on_a_slow_module_still_writes_set_points)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 6000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    m.reply_delay = 180u;
    run(1000u, false);
    const unsigned writes = m.data_writes;
    uint32_t seen = pdmini_status(&d)->samples;
    uint32_t seen_at = now;
    uint32_t gap_most = 0u;
    for (int k = 0; k < 200; ++k) {
        pdmini_want(&d, true, (uint16_t)(6000u + 100u * (unsigned)(k % 40)),
                    1000u);
        for (int t = 0; t < 50; ++t) {
            run(1u, false);
            if (pdmini_status(&d)->samples != seen) {
                seen = pdmini_status(&d)->samples;
                seen_at = now;
            }
            if ((uint32_t)(now - seen_at) > gap_most) {
                gap_most = (uint32_t)(now - seen_at);
            }
        }
    }
    CHECK(m.output);
    CHECK(m.data_writes >= writes + 3u);
    CHECK(gap_most < SUPPLY_LINK_BLIND_MS);
}

/* The driver settled with the output @p on at 5000mV and the module
 * answering every read @p late ms late for 3s. */
static void settle_late(bool on, uint32_t late)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, on, 5000u, 1000u);
    run(1500u, false);
    CHECK_EQ(m.output, on);
    m.reply_delay = late;
    run(3000u, false);
}

/*
 * One set point changed, nothing else asked, the module answering 250ms
 * and 390ms late -- close to the 400ms reply window -- with the output off
 * and live: the set point reaches the module within 5s.
 */
TEST_CASE(one_set_point_reaches_a_module_answering_late)
{
    static const uint32_t lates[] = { 250u, 390u };
    for (size_t i = 0u; i < sizeof(lates) / sizeof(lates[0]); ++i) {
        for (int on = 0; on < 2; ++on) {
            settle_late(on != 0, lates[i]);
            pdmini_want(&d, on != 0, 6000u, 1000u);
            for (unsigned k = 0u; k < 5000u && m.mv[0] != 6000u; ++k) {
                run(1u, false);
            }
            CHECK_EQ(m.mv[0], 6000u);
            CHECK_EQ(m.output, on != 0);
            CHECK(pdmini_status(&d)->online);
        }
    }
}

/*
 * An ON asked of a module answering 120ms and 180ms late: the input read
 * goes before the reads for the ON, not between them, and the ON is
 * written within 3s -- at the cap of an input read just before, which has
 * sagged since the last reading.
 */
TEST_CASE(an_on_reaches_a_module_answering_late)
{
    static const uint32_t lates[] = { 120u, 180u };
    for (size_t i = 0u; i < sizeof(lates) / sizeof(lates[0]); ++i) {
        settle_late(false, lates[i]);
        CHECK_EQ(m.mv[0], 5000u);
        m.input_mv = 5500u;                    /* sagged, unread */
        d.last_input = now - PDMINI_STATE_MS;  /* the reading is due */
        pdmini_want(&d, true, 5000u, 1000u);
        for (unsigned k = 0u; k < 3000u && !m.output; ++k) {
            run(1u, false);
        }
        CHECK(m.output);
        CHECK_EQ(m.on_at_mv, 5500u - PDMINI_CAP_MV);
    }
}

/*
 * A live output dragged every 50ms for 10s, the module answering 300ms
 * late: set points still go out during the drag, and the last one asked
 * reaches the module within 5s of the drag's end.
 */
TEST_CASE(a_drag_on_a_module_answering_300_ms_late_still_writes)
{
    settle_late(true, 300u);
    const unsigned writes = m.data_writes;
    uint16_t mv = 0u;
    for (int k = 0; k < 200; ++k) {
        mv = (uint16_t)(6000u + 100u * (unsigned)(k % 40));
        pdmini_want(&d, true, mv, 1000u);
        run(50u, false);
    }
    CHECK(m.data_writes >= writes + 2u);
    for (unsigned k = 0u; k < 5000u && m.mv[0] != mv; ++k) {
        run(1u, false);
    }
    CHECK_EQ(m.mv[0], mv);
    CHECK(m.output);
}

/*
 * A live output dragged every 50ms, the module answering 250ms and
 * 350ms late and its protection switching the output off 500ms into the
 * drag: an overdue state read goes before the set points and the next
 * display read alike, and shows the output tripped within 2s -- over 40
 * start phases 13ms apart.
 */
TEST_CASE(a_drag_on_a_slow_module_shows_a_trip_first)
{
    uint32_t worst = 0u;
    for (unsigned ph = 0u; ph < 80u; ++ph) {
        settle_late(true, (ph < 40u) ? 250u : 350u);
        run((ph % 40u) * 13u, false);
        uint32_t off_at = 0u;
        uint32_t tripped_at = 0u;
        for (int k = 0; k < 100; ++k) {
            pdmini_want(&d, true,
                        (uint16_t)(6000u + 100u * (unsigned)(k % 40)), 1000u);
            if (k == 10) {
                m.output = false;              /* its overcurrent protection */
                off_at = now;
            }
            for (int t = 0; t < 50; ++t) {
                run(1u, false);
                if (off_at != 0u && tripped_at == 0u
                    && pdmini_status(&d)->tripped) {
                    tripped_at = now;
                }
            }
        }
        CHECK(tripped_at != 0u);
        CHECK(!m.output);
        if (tripped_at != 0u && (uint32_t)(tripped_at - off_at) > worst) {
            worst = (uint32_t)(tripped_at - off_at);
        }
    }
    CHECK(worst <= 2000u);
}

/*
 * A live output at rest, the module answering 390ms late: the input read
 * that goes before a set point or an ON waits while there is none to
 * write, and the display still comes round inside SUPPLY_LINK_BLIND_MS --
 * the panel does not cut an output at rest.
 */
TEST_CASE(a_slow_module_at_rest_keeps_the_display_coming)
{
    settle_late(true, 390u);
    uint32_t seen = pdmini_status(&d)->samples;
    uint32_t seen_at = now;
    uint32_t gap_most = 0u;
    for (unsigned k = 0u; k < 10000u; ++k) {
        run(1u, false);
        if (pdmini_status(&d)->samples != seen) {
            seen = pdmini_status(&d)->samples;
            seen_at = now;
        }
        if ((uint32_t)(now - seen_at) > gap_most) {
            gap_most = (uint32_t)(now - seen_at);
        }
    }
    CHECK(m.output);
    CHECK(gap_most < SUPPLY_LINK_BLIND_MS);
    CHECK(pdmini_status(&d)->errors == 0u);
}

/*
 * The driver at rest at the bench's set point with OFF asked, every
 * reading just taken, and a new set point asked: the job chosen now, with
 * the display read @p display_ms and the state read @p state_ms ago.
 */
static uint8_t job_with_readings_aged_after(uint32_t display_ms,
                                            uint32_t state_ms,
                                            bool after_a_reading);

static uint8_t job_with_readings_aged(uint32_t display_ms, uint32_t state_ms)
{
    return job_with_readings_aged_after(display_ms, state_ms, false);
}

/* The same, with a reading that went ahead of the set point the job
 * before (@p after_a_reading) or not. */
static uint8_t job_with_readings_aged_after(uint32_t display_ms,
                                            uint32_t state_ms,
                                            bool after_a_reading)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1500u, false);
    for (unsigned k = 0u; k < 2000u; ++k) {
        run(1u, false);
        if (d.phase == PD_IDLE) {
            break;                             /* nothing was due */
        }
    }
    CHECK(d.phase == PD_IDLE);
    d.last_display = now - display_ms;
    d.last_state   = now - state_ms;
    d.last_input   = now;
    d.last_slot    = now;
    pdmini_want(&d, false, 6000u, 1000u);
    d.polled_late = after_a_reading;
    pdmini_step(&d, now);
    CHECK(d.phase == PD_ATTACH);
    return d.cmd;
}

/* A reading goes before a waiting set point from PDMINI_POLL_LATE_MS past
 * its due, not 1ms sooner: the display 500ms after the last display read,
 * the state 900ms after the last state read. */
TEST_CASE(a_reading_goes_before_a_set_point_from_400_ms_past_its_due)
{
    const uint32_t disp = PDMINI_DISPLAY_MS + PDMINI_POLL_LATE_MS;
    const uint32_t state = PDMINI_STATE_MS + PDMINI_POLL_LATE_MS;
    CHECK_EQ(disp, 500u);
    CHECK_EQ(state, 900u);
    CHECK_EQ(job_with_readings_aged(disp - 1u, 0u), PDMINI_OUTPUT_DATA);
    CHECK_EQ(job_with_readings_aged(disp, 0u), PDMINI_READ_DISPLAY);
    CHECK_EQ(job_with_readings_aged(0u, state - 1u), PDMINI_OUTPUT_DATA);
    CHECK_EQ(job_with_readings_aged(0u, state), PDMINI_READ_STATE);
    /* Both overdue: the one further past its due. */
    CHECK_EQ(job_with_readings_aged(disp + 1u, state), PDMINI_READ_DISPLAY);
    CHECK_EQ(job_with_readings_aged(disp, state + 1u), PDMINI_READ_STATE);
}

/* Straight after a reading that went ahead of a set point, the state still
 * goes first from PDMINI_STATE_MS + PDMINI_POLL_LATE_MS, 900ms, since its
 * last read, not 1ms sooner; the display waits its turn. */
TEST_CASE(a_state_read_follows_another_reading_from_900_ms)
{
    const uint32_t state = PDMINI_STATE_MS + PDMINI_POLL_LATE_MS;
    CHECK_EQ(state, 900u);
    CHECK_EQ(job_with_readings_aged_after(0u, state - 1u, true),
             PDMINI_OUTPUT_DATA);
    CHECK_EQ(job_with_readings_aged_after(0u, state, true), PDMINI_READ_STATE);
    CHECK_EQ(job_with_readings_aged_after(0u, state + 1u, true),
             PDMINI_READ_STATE);
    CHECK_EQ(job_with_readings_aged_after(PDMINI_DISPLAY_MS + 900u, state - 1u,
                                          true),
             PDMINI_OUTPUT_DATA);
}

/* Two readings equally far past their due: the display, first in the
 * table, goes first. */
TEST_CASE(a_tie_between_late_readings_goes_to_the_display)
{
    CHECK_EQ(job_with_readings_aged(PDMINI_DISPLAY_MS + 450u,
                                    PDMINI_STATE_MS + 450u),
             PDMINI_READ_DISPLAY);
}

/*
 * The driver at rest with OFF asked and nothing to write: the job chosen
 * now with the display, state, input and slot read @p disp, @p state,
 * @p input and @p slot ms ago, or 0 for none.
 */
static void rest_with_output(bool on)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, on, 5000u, 1000u);
    run(1500u, false);
    for (unsigned k = 0u; k < 2000u; ++k) {
        run(1u, false);
        if (d.phase == PD_IDLE) {
            break;
        }
    }
    CHECK(d.phase == PD_IDLE);
    CHECK(d.input_known);
    CHECK_EQ(d.st.output, on);
}

/* The readings aged @p disp, @p state, @p input and @p slot ms, and the job
 * chosen now, or 0 for none. */
static uint8_t job_aged(uint32_t disp, uint32_t state, uint32_t input,
                        uint32_t slot)
{
    d.last_display = now - disp;
    d.last_state   = now - state;
    d.last_input   = now - input;
    d.last_slot    = now - slot;
    pdmini_step(&d, now);
    return (d.phase == PD_ATTACH) ? d.cmd : 0u;
}

static uint8_t job_at_rest(uint32_t disp, uint32_t state, uint32_t input,
                           uint32_t slot)
{
    rest_with_output(false);
    return job_aged(disp, state, input, slot);
}

/* At rest, each reading starts at the millisecond it is due, not 1ms
 * before or after. */
TEST_CASE(a_reading_at_rest_starts_when_it_is_due)
{
    const uint32_t dp = PDMINI_DISPLAY_MS;
    const uint32_t sp = PDMINI_STATE_MS;
    const uint32_t lp = PDMINI_SLOT_MS;
    CHECK_EQ(job_at_rest(dp - 1u, 0u, 0u, 0u), 0u);
    CHECK_EQ(job_at_rest(dp, 0u, 0u, 0u), PDMINI_READ_DISPLAY);
    CHECK_EQ(job_at_rest(0u, sp - 1u, 0u, 0u), 0u);
    CHECK_EQ(job_at_rest(0u, sp, 0u, 0u), PDMINI_READ_STATE);
    CHECK_EQ(job_at_rest(0u, 0u, sp - 1u, 0u), 0u);
    CHECK_EQ(job_at_rest(0u, 0u, sp, 0u), PDMINI_READ_INPUT);
    CHECK_EQ(job_at_rest(0u, 0u, 0u, lp - 1u), 0u);
    CHECK_EQ(job_at_rest(0u, 0u, 0u, lp), PDMINI_READ_ID);
}

/*
 * At rest the input is a reading like the others: with nothing to write --
 * the output off or on as asked, or an ON already written and waiting for
 * its confirming read -- a display read 300ms past its due goes before an
 * input read just due.  A set point to write, the current alone too, reads
 * the input first; the slot, a read-back under way or no read-back yet go
 * before that input read.
 */
TEST_CASE(the_input_goes_first_only_with_something_to_write)
{
    const uint32_t late_display = PDMINI_DISPLAY_MS + 300u;
    for (int on = 0; on < 2; ++on) {
        rest_with_output(on != 0);
        CHECK_EQ(job_aged(late_display, 0u, PDMINI_STATE_MS, 0u),
                 PDMINI_READ_DISPLAY);
    }

    rest_with_output(false);
    pdmini_want(&d, true, 5000u, 1000u);   /* the ON written, unconfirmed */
    d.en_pending = true;
    d.en_for     = true;
    d.en_at      = now;
    CHECK_EQ(job_aged(late_display, 0u, PDMINI_STATE_MS, 0u),
             PDMINI_READ_DISPLAY);

    for (int on = 0; on < 2; ++on) {
        rest_with_output(on != 0);
        pdmini_want(&d, on != 0, 5000u, 1500u);   /* the current alone */
        CHECK_EQ(job_aged(0u, 0u, PDMINI_STATE_MS, 0u), PDMINI_READ_INPUT);
    }

    rest_with_output(false);
    pdmini_want(&d, false, 6000u, 1000u);
    d.data_pending = true;
    CHECK_EQ(job_aged(0u, 0u, PDMINI_STATE_MS, 0u), PDMINI_READ_DATA);

    rest_with_output(false);
    pdmini_want(&d, false, 6000u, 1000u);
    d.data_known = false;
    CHECK_EQ(job_aged(0u, 0u, PDMINI_STATE_MS, 0u), PDMINI_READ_DATA);

    rest_with_output(false);
    pdmini_want(&d, false, 6000u, 1000u);
    d.slot = -1;
    CHECK_EQ(job_aged(0u, 0u, PDMINI_STATE_MS, 0u), PDMINI_READ_ID);
}

/*
 * Firmware without PDMINI_READ_INPUT: once the read has gone unanswered
 * PDMINI_INPUT_MISSES times, a set point waits for it only every
 * PDMINI_INPUT_RETRY_MS, 5000ms, not 1ms sooner.
 */
TEST_CASE(an_input_never_answered_goes_before_a_set_point_every_5_s)
{
    for (uint32_t since = PDMINI_INPUT_RETRY_MS - 1u;
         since <= PDMINI_INPUT_RETRY_MS; ++since) {
        fresh();
        m.no_input = true;
        run(100u, false);
        pdmini_want(&d, false, 5000u, 1000u);
        run(9000u, false);
        CHECK(!d.input_seen);
        CHECK(d.input_misses >= PDMINI_INPUT_MISSES);
        CHECK_EQ(m.mv[0], 5000u);
        for (unsigned k = 0u; k < 2000u && d.phase != PD_IDLE; ++k) {
            run(1u, false);
        }
        CHECK(d.phase == PD_IDLE);
        pdmini_want(&d, false, 6000u, 1000u);
        CHECK_EQ(job_aged(0u, 0u, since, 0u),
                 since < PDMINI_INPUT_RETRY_MS ? PDMINI_OUTPUT_DATA
                                               : PDMINI_READ_INPUT);
    }
}

/*
 * An ON being confirmed is read only by its confirming read: straight after
 * a reading that went ahead, a state read 900ms old waits for
 * PDMINI_CONFIRM_MS.  Job by job, and on a module answering late with the
 * ON asked at the end of a drag: no state read reaches the module less
 * than PDMINI_CONFIRM_MS after an OUTPUT_EN.
 */
TEST_CASE(an_on_being_confirmed_gets_no_early_state_read)
{
    rest_with_output(false);
    pdmini_want(&d, true, 5000u, 1000u);
    d.en_pending  = true;
    d.en_for      = true;
    d.en_at       = now;
    d.polled_late = true;
    CHECK_EQ(job_aged(0u, PDMINI_STATE_MS + PDMINI_POLL_LATE_MS, 0u, 0u), 0u);

    static const uint32_t lates[] = { 100u, 200u, 300u, 390u };
    unsigned ons = 0u;
    for (size_t i = 0u; i < sizeof(lates) / sizeof(lates[0]); ++i) {
        for (unsigned ph = 0u; ph < 40u; ++ph) {
            settle_late(false, lates[i]);
            run(ph * 13u, false);
            for (unsigned k = 0u; k < 40u; ++k) {   /* a drag, 2s */
                pdmini_want(&d, false,
                            (uint16_t)(6000u + 10u * (k % 20u)), 1000u);
                run(50u, false);
            }
            pdmini_want(&d, true, 6190u, 1000u);
            unsigned writes = m.en_writes;
            unsigned states = m.reads[PDMINI_READ_STATE];
            for (unsigned t = 0u; t < 8000u; ++t) {
                run(1u, false);
                if (m.en_writes != writes) {
                    writes = m.en_writes;
                    ++ons;
                }
                if (m.reads[PDMINI_READ_STATE] != states) {
                    states = m.reads[PDMINI_READ_STATE];
                    CHECK(m.en_writes == 0u
                          || (uint32_t)(now - m.last_en_ms)
                                 >= PDMINI_CONFIRM_MS);
                }
            }
            CHECK(m.output);
        }
    }
    CHECK(ons >= 160u);
}

/*
 * While an OFF waits to be confirmed, a state read asked for by
 * pdmini_check_off() and a restart owed both wait for the confirming read
 * at PDMINI_CONFIRM_MS: neither goes to the module in between.
 */
TEST_CASE(a_check_or_restart_waits_while_an_off_is_unconfirmed)
{
    rest_with_output(false);
    d.check      = (uint8_t)PDMINI_CHECK_ASKED;
    d.en_pending = true;
    d.en_for     = false;
    d.en_at      = now;
    CHECK_EQ(job_aged(0u, 0u, 0u, 0u), 0u);

    rest_with_output(false);
    pdmini_want_off(&d);
    d.reset_owed = true;
    d.en_pending = true;
    d.en_for     = false;
    d.en_at      = now;
    CHECK(job_aged(0u, 0u, 0u, 0u) != PDMINI_SYSTEM_RESET);
}

/* An ON is not started while the input is unknown and its read is not yet
 * due: the ON reads wait for the input read, a second after the last. */
TEST_CASE(an_on_waits_for_the_input_when_it_is_unknown)
{
    rest_with_output(false);
    pdmini_want(&d, true, 5000u, 1000u);
    d.input_known  = false;
    d.input_seen   = true;
    d.input_misses = 0u;
    CHECK_EQ(job_aged(0u, 0u, 500u, 0u), 0u);
}

/* Firmware that never answers the input read gets its ON: the unknown
 * input and a reading of 0mV do not hold it as a sagging source. */
TEST_CASE(an_on_goes_ahead_when_the_firmware_has_no_input_read)
{
    rest_with_output(false);
    d.input_known  = false;
    d.input_seen   = false;
    d.input_misses = PDMINI_INPUT_MISSES;
    d.st.vin_mv    = 0u;
    pdmini_want(&d, true, 5000u, 1000u);
    CHECK_EQ(job_aged(0u, 0u, 0u, 0u), PDMINI_READ_DATA);
    CHECK(d.want_output);
}

/* An unidentified module is asked WHO_AM_I when PDMINI_IDENTIFY_MS have
 * passed since the last ask, not 1ms before. */
TEST_CASE(who_am_i_is_asked_when_the_identify_interval_is_up)
{
    rest_with_output(false);
    d.identified    = false;
    d.last_identify = now - (PDMINI_IDENTIFY_MS - 1u);
    CHECK_EQ(job_aged(0u, 0u, 0u, 0u), 0u);

    rest_with_output(false);
    d.identified    = false;
    d.last_identify = now - PDMINI_IDENTIFY_MS;
    CHECK_EQ(job_aged(0u, 0u, 0u, 0u), PDMINI_WHO_AM_I);
}

/* The next command the module is sent. */
static uint8_t next_command(void)
{
    const unsigned n = m.log_n;
    for (unsigned k = 0u; k < 1000u && m.log_n == n; ++k) {
        run(1u, false);
    }
    CHECK(m.log_n > n);
    return m.log_n > n ? m.log[n] : 0u;
}

/*
 * The reads before an ON -- the set points, then the slot -- and the ON go
 * one straight after the other: a display and a state read 600ms and
 * 1000ms past their due wait until the ON is written.
 */
TEST_CASE(no_overdue_reading_splits_the_reads_before_an_on)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, false, 5000u, 1000u);
    run(1500u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    for (unsigned k = 0u; k < 1000u && d.on_step != 2u; ++k) {
        run(1u, false);
    }
    CHECK_EQ(d.on_step, 2u);           /* the set points read back */
    d.last_display = now - 700u;
    d.last_state   = now - 1500u;
    d.last_input   = now;
    m.log_n = 0u;
    CHECK_EQ(next_command(), PDMINI_READ_ID);
    for (unsigned k = 0u; k < 1000u && d.on_step != 4u; ++k) {
        run(1u, false);
    }
    CHECK_EQ(d.on_step, 4u);           /* the slot read back */
    d.last_display = now - 700u;
    d.last_state   = now - 1500u;
    d.last_input   = now;
    CHECK_EQ(next_command(), PDMINI_OUTPUT_EN);
    run(1000u, false);
    CHECK(m.output);
}

/* An ON after a pause is judged on a fresh input: the source sagged since
 * the last reading, and the slot already holds the voltage asked. */
TEST_CASE(an_on_after_a_pause_reads_the_input_first)
{
    fresh();
    m.input_mv = 12000u;
    m.mv[0] = 8000u;
    run(100u, false);
    pdmini_want(&d, false, 8000u, 1000u);
    run(1500u, false);
    m.input_mv = 6000u;                       /* sagged, unread */
    d.last_input = now - PDMINI_STATE_MS;     /* the reading is due */
    pdmini_want(&d, true, 8000u, 1000u);
    run(2000u, false);
    CHECK_EQ(m.on_at_mv, 6000u - PDMINI_CAP_MV);
}

/* A restart waits for the output to be off, goes alone, and the module is
 * asked who it is again once it is back. */
TEST_CASE(a_restart_goes_with_the_output_off_and_is_followed)
{
    fresh();
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(1500u, false);
    CHECK(m.output);
    pdmini_reset(&d);
    run(500u, false);
    CHECK_EQ(m.resets, 0u);                    /* ON still asked */
    pdmini_want(&d, false, 5000u, 1000u);
    run(800u, false);
    CHECK(!m.output);
    CHECK_EQ(m.resets, 1u);
    const unsigned asked = m.reads[PDMINI_WHO_AM_I];
    run(2500u, false);
    CHECK(m.reads[PDMINI_WHO_AM_I] > asked);
    CHECK(pdmini_status(&d)->online);
    CHECK_EQ(m.resets, 1u);
    pdmini_reset(NULL);
}

/* Readings start on time when the millisecond count is past 2^31. */
TEST_CASE(readings_are_taken_past_half_the_clock)
{
    fresh();
    now = 0x80001000u;
    pdmini_init(&d, &k_io, now);
    m.v_mv = 12050u;
    run(1500u, false);
    CHECK(pdmini_status(&d)->online);
    CHECK(pdmini_status(&d)->samples >= 8u);
    CHECK_EQ(pdmini_status(&d)->v_mv, 12050u);
    CHECK_EQ(pdmini_status(&d)->in_state, 5u);
}

/* A byte left on the line by the pin handover is not taken for the start of
 * the reply. */
TEST_CASE(a_byte_from_the_handover_is_not_the_reply)
{
    fresh();
    m.junk = 0x55u;
    run(1000u, false);
    CHECK(pdmini_status(&d)->online);
    CHECK_EQ(pdmini_status(&d)->errors, 0u);
}

/* ------------------------------------------------- a state read asked for */

/* Asked, a state read is sent after the asking and says off; the module on
 * says not off; a read that fails says not off; a module not identified is
 * not read and says not off. */
TEST_CASE(a_state_read_asked_for_says_whether_the_output_is_off)
{
    fresh();
    run(1500u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_NONE);
    pdmini_check_off(&d);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_ASKED);
    const unsigned reads = m.reads[PDMINI_READ_STATE];
    run(1300u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_OFF);
    CHECK(m.reads[PDMINI_READ_STATE] > reads);

    /* On by its own button since the last read. */
    m.output = true;
    pdmini_check_off(&d);
    run(1300u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_NOT_OFF);
    run(1500u, false);
    CHECK(!m.output);                          /* and switched off: OFF asked */
    pdmini_check_off(&d);
    run(1300u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_OFF);

    /* The read unanswered. */
    m.no_state = true;
    pdmini_check_off(&d);
    run(1300u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_NOT_OFF);

    /* Nothing identified: no read to show it off. */
    fresh();
    m.powered = false;
    run(1500u, false);
    pdmini_check_off(&d);
    run(1300u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_NOT_OFF);
    pdmini_check_off(NULL);
    CHECK_EQ(pdmini_checked(NULL), PDMINI_CHECK_NONE);
}

/* An answer already on its way when the read is asked for is not its
 * answer: only a read sent after the asking settles it. */
TEST_CASE(a_read_under_way_does_not_answer_a_later_asking)
{
    fresh();
    run(1500u, false);
    /* Run to a state read sent and not yet answered. */
    const unsigned reads = m.reads[PDMINI_READ_STATE];
    while (m.reads[PDMINI_READ_STATE] == reads) {
        run(1u, false);
    }
    pdmini_check_off(&d);
    m.output = true;                           /* comes on after that read */
    run(30u, false);                           /* its answer, off, taken */
    CHECK(pdmini_checked(&d) != PDMINI_CHECK_OFF);
    run(1300u, false);
    CHECK_EQ(pdmini_checked(&d), PDMINI_CHECK_NOT_OFF);
}

/* The SUPPLY page and this driver on the modelled module: a pass of the
 * IOmcu's loop, one millisecond at a time. */
static outputs_t     po;
static supply_page_t pg;

static void page_fresh(void)
{
    fresh();
    outputs_init(&po, 0u);
    supply_page_init(&pg);
    const uint16_t w[4] = { 1u, 8u, 9u, 1u };
    supply_page_follow(&pg, &d);
    CHECK_EQ(supply_page_write(&pg, LINK_SP_ENABLE, 4u, w, &po, true), 0u);
    const uint16_t off[3] = { 0u, 5000u, 1000u };
    CHECK_EQ(supply_page_write(&pg, LINK_SP_OUTPUT, 3u, off, &po, true), 0u);
}

static void page_run(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        supply_page_step(&pg, true, &d);
        uint16_t w[4];
        if (supply_page_wire_ready(&pg, w)) {
            supply_page_follow(&pg, &d);
            (void)supply_page_wire_write(&pg, &po);
        }
        run(1u, false);
    }
}

static uint8_t page_wire(uint16_t tx, uint16_t rx)
{
    const uint16_t w[4] = { 1u, tx, rx, 1u };
    supply_page_follow(&pg, &d);
    return supply_page_write(&pg, LINK_SP_ENABLE, 4u, w, &po, true);
}

static uint16_t page_reg(unsigned i)
{
    uint16_t v = 0xFFFFu;
    supply_page_read(&pg, (uint8_t)i, 1u, &v);
    return v;
}

/** @brief The page read by a panel's link every 100ms for @p ms. */
static void panel_reads(supply_link_t *sl, uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += 100u) {
        page_run(100u);
        uint16_t regs[LINK_SP_COUNT];
        supply_page_read(&pg, 0u, LINK_SP_COUNT, regs);
        supply_link_read(sl, regs, now);
    }
}

/* A module that goes on answering all but the input read: its input is
 * marked old 1500ms after the last answer and not 1ms before.  A watch gets
 * no reading then.  VIN_MV stays, so the caps the programming ports check
 * (supply_page_port_view()) and the low-input check stand as before; 0 would
 * lift them.  The next answer clears the mark. */
TEST_CASE(an_input_no_longer_answered_is_marked_old_and_keeps_its_caps)
{
    page_fresh();
    supply_link_t sl;
    supply_link_init(&sl);
    const supply_wiring_t w = { true, 8, 9, 1u };
    supply_link_wire(&sl, &w);
    m.input_mv = 12100u;
    panel_reads(&sl, 3000u);
    sl.page  = w;                             /* as its write left it */
    sl.wired = true;
    CHECK_EQ(supply_link_input_mv(&sl, now), 12100u);
    CHECK_EQ(supply_link_input_live_mv(&sl, now), 12100u);
    CHECK_EQ(page_reg(LINK_SP_FLAGS) & LINK_SP_INPUT_OLD, 0u);

    m.no_input = true;
    page_run(600u);                           /* what was on its way */
    const uint32_t left = d.input_at + PDMINI_INPUT_OLD_MS - now;
    CHECK(left > 2u && left < PDMINI_INPUT_OLD_MS);
    page_run(left - 1u);
    CHECK(!pdmini_status(&d)->input_old);     /* 1ms before */
    page_run(1u);
    CHECK(pdmini_status(&d)->input_old);
    panel_reads(&sl, 5000u);
    CHECK(pdmini_status(&d)->online);
    CHECK((page_reg(LINK_SP_FLAGS) & LINK_SP_ONLINE) != 0u);
    CHECK((page_reg(LINK_SP_FLAGS) & LINK_SP_INPUT_OLD) != 0u);
    CHECK_EQ(supply_link_input_live_mv(&sl, now), 0u);
    CHECK_EQ(supply_link_input_mv(&sl, now), 12100u);
    CHECK_EQ(page_reg(LINK_SP_VIN_MV), 12100u);
    supply_port_view_t v;
    supply_page_port_view(&pg, &v);
    CHECK(v.online);
    CHECK_EQ(v.vin_mv, 12100u);

    m.no_input = false;
    panel_reads(&sl, 1500u);
    CHECK_EQ(supply_link_input_live_mv(&sl, now), 12100u);
    CHECK_EQ(supply_link_input_live_mv(NULL, now), 0u);

    /* An IOmcu that does not know the mark: the last reading. */
    m.no_input = true;
    page_run(2500u);
    uint16_t regs[LINK_SP_COUNT];
    supply_page_read(&pg, 0u, LINK_SP_COUNT, regs);
    CHECK((regs[LINK_SP_FLAGS] & LINK_SP_INPUT_OLD) != 0u);
    regs[LINK_SP_FLAGS] &= (uint16_t)~LINK_SP_INPUT_OLD;
    supply_link_read(&sl, regs, now);
    CHECK_EQ(supply_link_input_live_mv(&sl, now), 12100u);

    /* Another module: none read, so none old. */
    fresh();
    m.no_input = true;
    run(5000u, false);
    CHECK(pdmini_status(&d)->online);
    CHECK_EQ(pdmini_status(&d)->vin_mv, 0u);
    CHECK(!pdmini_status(&d)->input_old);
}

/* A module answered and read off: a wiring change waits for a state read
 * sent after it, and is taken when that read shows the output off. */
TEST_CASE(a_wiring_change_is_taken_on_a_fresh_read_showing_off)
{
    page_fresh();
    page_run(1500u);
    CHECK(d.answered);
    CHECK(!pdmini_may_be_on(&d));
    const unsigned reads = m.reads[PDMINI_READ_STATE];
    CHECK_EQ(page_wire(10u, 11u), 0u);
    CHECK_EQ(page_reg(LINK_SP_TX_PIN), 8u);              /* not yet */
    page_run(1u);
    CHECK((page_reg(LINK_SP_FLAGS) & LINK_SP_WIRE_WAIT) != 0u);
    page_run(1300u);
    CHECK(m.reads[PDMINI_READ_STATE] > reads);
    CHECK_EQ(page_reg(LINK_SP_TX_PIN), 10u);
    CHECK_EQ(page_reg(LINK_SP_RX_PIN), 11u);
    CHECK_EQ(page_reg(LINK_SP_FLAGS)
                 & (LINK_SP_WIRE_WAIT | LINK_SP_WIRE_REFUSED), 0u);
}

/* The module switches itself on between two state reads -- its button, its
 * AUTO OUT -- and a wiring change comes in that window: the read sent after
 * it shows the output on, the change is refused, and the old wiring keeps
 * the module's OFF path, which switches it off. */
TEST_CASE(a_module_on_by_itself_between_reads_keeps_its_wiring)
{
    page_fresh();
    page_run(1500u);
    m.output = true;                           /* on at the module */
    CHECK(!pdmini_may_be_on(&d));              /* not read since */
    CHECK_EQ(page_wire(10u, 11u), 0u);
    page_run(1300u);
    CHECK_EQ(page_reg(LINK_SP_TX_PIN), 8u);
    CHECK((page_reg(LINK_SP_FLAGS) & LINK_SP_WIRE_REFUSED) != 0u);
    CHECK_EQ(page_reg(LINK_SP_FLAGS) & LINK_SP_WIRE_WAIT, 0u);
    page_run(1500u);
    CHECK(!m.output);                          /* switched off on its pins */
    /* Written again, with the module off: taken. */
    CHECK_EQ(page_wire(10u, 11u), 0u);
    CHECK_EQ(page_reg(LINK_SP_FLAGS) & LINK_SP_WIRE_REFUSED, 0u);
    page_run(1300u);
    CHECK_EQ(page_reg(LINK_SP_TX_PIN), 10u);
}

/* The state read sent for a wiring change fails: refused, as for an output
 * read on. */
TEST_CASE(a_failed_read_refuses_the_wiring_change)
{
    page_fresh();
    page_run(1500u);
    m.no_state = true;
    CHECK_EQ(page_wire(10u, 11u), 0u);
    page_run(1300u);
    CHECK_EQ(page_reg(LINK_SP_TX_PIN), 8u);
    CHECK((page_reg(LINK_SP_FLAGS) & LINK_SP_WIRE_REFUSED) != 0u);
}

/* --------------------------------------------------------- a sagging input */

/* @p k more input readings taken, and their answers in. */
static void input_reads(unsigned k)
{
    const unsigned target = m.reads[PDMINI_READ_INPUT] + k;
    while (m.reads[PDMINI_READ_INPUT] < target) {
        run(1u, false);
    }
    run(20u, false);
}

/* On at 6.00V from a 12V input, then the input as given. */
static void on_at_6v(void)
{
    fresh();
    m.input_mv = 12000u;
    pdmini_want(&d, true, 6000u, 1000u);
    run(3000u, false);
    CHECK(m.output);
    CHECK_EQ(m.mv[0], 6000u);
}

/* One reading under the set point and the headroom: still on, and the set
 * point is not lowered under the live output. */
TEST_CASE(one_sagging_input_reading_leaves_the_output_on)
{
    on_at_6v();
    m.input_mv = 6200u;                        /* under 6.00 + 0.50V */
    input_reads(1u);
    run(200u, false);
    CHECK(m.output);
    CHECK_EQ(m.mv[0], 6000u);                  /* not lowered to 5.70V */
    m.input_mv = 12000u;
    input_reads(1u);
    run(1000u, false);
    CHECK(m.output);
    CHECK(!pdmini_status(&d)->sagged);
    CHECK_EQ(m.mv[0], 6000u);
    /* Recovered between: a later low reading is a first one again. */
    m.input_mv = 6200u;
    input_reads(1u);
    CHECK(m.output);
    CHECK_EQ(m.mv[0], 6000u);
}

/* Two in a row: off, held off with ON still asked, and said; an OFF asked
 * clears it, and a new ON on a good input comes on. */
TEST_CASE(two_sagging_input_readings_switch_the_output_off)
{
    on_at_6v();
    m.input_mv = 6200u;
    input_reads(2u);
    run(600u, false);
    CHECK(!m.output);
    CHECK(pdmini_status(&d)->sagged);
    CHECK(!pdmini_status(&d)->tripped);
    for (int k = 0; k < 20; ++k) {             /* ON asked every pass */
        pdmini_want(&d, true, 6000u, 1000u);
        run(50u, false);
    }
    CHECK(!m.output);
    pdmini_want(&d, false, 6000u, 1000u);
    CHECK(!pdmini_status(&d)->sagged);
    m.input_mv = 12000u;
    run(1000u, false);
    pdmini_want(&d, true, 6000u, 1000u);
    run(2000u, false);
    CHECK(m.output);
}

/* A read that fails between two low readings is no reading: it neither
 * counts nor clears, so the second low one switches the output off. */
TEST_CASE(a_failed_input_read_neither_counts_nor_clears_a_sag)
{
    on_at_6v();
    m.input_mv = 6200u;
    input_reads(1u);
    m.no_input = true;
    input_reads(1u);
    run(450u, false);                          /* unanswered */
    CHECK(m.output);
    m.no_input = false;
    input_reads(1u);
    run(600u, false);
    CHECK(!m.output);
    CHECK(pdmini_status(&d)->sagged);
}

/* An input that cannot be read is not taken for a sag: the output stays on
 * however low the input is in fact. */
TEST_CASE(an_unknown_input_switches_nothing_off)
{
    on_at_6v();
    m.no_input = true;
    m.input_mv = 5000u;
    run(5000u, false);
    CHECK(m.output);
    CHECK(!pdmini_status(&d)->sagged);
}

/* On at the cap: 20000mV asked from a 19990mV input gives 19290mV,
 * PDMINI_CAP_MV under it on the 10mV grid.  The cut line is 19790mV. */
static void on_at_cap(void)
{
    fresh();
    m.input_mv = 19990u;
    pdmini_want(&d, true, 20000u, 1000u);
    run(3000u, false);
    CHECK(m.output);
    CHECK_EQ(m.mv[0], 19290u);
}

/* A 10mV dip on the input readings at the cap is not a sag: the output
 * stays on. */
TEST_CASE(a_10_mv_dip_at_the_cap_leaves_the_output_on)
{
    on_at_cap();
    m.input_mv = 19980u;
    input_reads(4u);
    run(600u, false);
    CHECK(m.output);
    CHECK(!pdmini_status(&d)->sagged);
    CHECK_EQ(m.mv[0], 19290u);                 /* not lowered either */
}

/* The cut line at the cap, exactly and 1mV over: on; 1mV under, on
 * PDMINI_SAG_READS readings, off within PDMINI_SAG_READS input periods and
 * one transaction of the input falling. */
TEST_CASE(a_sag_at_the_cap_cuts_only_under_the_line)
{
    static const uint16_t kept[2] = {
        19290u + PDMINI_HEADROOM_MV, 19290u + PDMINI_HEADROOM_MV + 1u,
    };
    for (unsigned k = 0; k < 2u; ++k) {
        on_at_cap();
        m.input_mv = kept[k];
        input_reads(4u);
        run(600u, false);
        CHECK(m.output);
        CHECK(!pdmini_status(&d)->sagged);
    }
    on_at_cap();
    m.input_mv = 19290u + PDMINI_HEADROOM_MV - 1u;
    const uint32_t t0 = now;
    while (m.output && (uint32_t)(now - t0) < 5000u) {
        run(1u, false);
    }
    CHECK(!m.output);
    CHECK(pdmini_status(&d)->sagged);
    CHECK((uint32_t)(now - t0)
          <= PDMINI_SAG_READS * PDMINI_STATE_MS + PDMINI_TXN_MS);
}

/* The set point given for @p want mV from an input reading @p vin mV, the
 * output off. */
static uint16_t set_from(uint16_t vin, uint16_t want)
{
    fresh();
    m.input_mv = vin;
    pdmini_want(&d, false, want, 1000u);
    run(1500u, false);
    return m.mv[0];
}

/* The cap: PDMINI_CAP_MV under the input, rounded down to 10mV, and no
 * lower than PDMINI_V_MIN_MV, however low the input reads. */
TEST_CASE(the_cap_holds_at_its_line_and_its_floor)
{
    CHECK_EQ(set_from(6000u + PDMINI_CAP_MV - 1u, 6000u), 5990u);
    CHECK_EQ(set_from(6000u + PDMINI_CAP_MV, 6000u), 6000u);
    CHECK_EQ(set_from(6000u + PDMINI_CAP_MV + 1u, 6000u), 6000u);
    CHECK_EQ(set_from(PDMINI_V_MIN_MV + PDMINI_CAP_MV + 10u, 6000u), 1010u);
    CHECK_EQ(set_from(PDMINI_V_MIN_MV + PDMINI_CAP_MV + 9u, 6000u), 1000u);
    CHECK_EQ(set_from(PDMINI_V_MIN_MV + PDMINI_CAP_MV + 1u, 6000u), 1000u);
    CHECK_EQ(set_from(PDMINI_V_MIN_MV + PDMINI_CAP_MV, 6000u), 1000u);
    CHECK_EQ(set_from(PDMINI_V_MIN_MV + PDMINI_CAP_MV - 1u, 6000u), 1000u);
    CHECK_EQ(set_from(1499u, 20000u), PDMINI_V_MIN_MV);
    CHECK_EQ(set_from(1u, 20000u), PDMINI_V_MIN_MV);
}

/* The cap the panel shows is the function the driver writes with: every
 * edge of the input range, and the set point written for it. */
TEST_CASE(the_shown_cap_is_the_one_written)
{
    static const struct { uint32_t vin, cap; } e[] = {
        { 0u, 1000u }, { 1u, 1000u }, { 1499u, 1000u }, { 1500u, 1000u },
        { 1501u, 1000u }, { 1700u, 1000u }, { 1701u, 1000u },
        { 1709u, 1000u }, { 1710u, 1010u }, { 20700u, 20000u },
        { 65535u, 20000u },
    };
    for (size_t i = 0; i < sizeof e / sizeof e[0]; i++) {
        CHECK_EQ(pdmini_cap_mv(e[i].vin), e[i].cap);
        if (e[i].vin != 0u) {
            CHECK_EQ(set_from((uint16_t)e[i].vin, 20000u), e[i].cap);
        }
    }
}

/* An input under 1500mV leaves no room for the lowest set point: an ON is
 * not written, and the output is held off as for a sag until an OFF is
 * asked.  At 1500mV and 1mV over, the ON is written and stays. */
TEST_CASE(an_on_under_the_line_is_not_written)
{
    fresh();
    m.input_mv = PDMINI_V_MIN_MV + PDMINI_HEADROOM_MV - 1u;
    pdmini_want(&d, true, 5000u, 1000u);
    run(3000u, false);
    CHECK_EQ(m.mv[0], PDMINI_V_MIN_MV);
    CHECK_EQ(m.en_writes, 0u);
    CHECK(!m.output);
    CHECK(pdmini_status(&d)->sagged);
    CHECK(!pdmini_may_be_on(&d));
    for (int k = 0; k < 20; ++k) {             /* ON asked every pass */
        pdmini_want(&d, true, 5000u, 1000u);
        run(50u, false);
    }
    CHECK_EQ(m.en_writes, 0u);
    pdmini_want(&d, false, 5000u, 1000u);
    CHECK(!pdmini_status(&d)->sagged);
    m.input_mv = 12000u;
    run(1000u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(2000u, false);
    CHECK(m.output);
    CHECK_EQ(m.mv[0], 5000u);

    static const uint16_t room[2] = {
        PDMINI_V_MIN_MV + PDMINI_HEADROOM_MV,
        PDMINI_V_MIN_MV + PDMINI_HEADROOM_MV + 1u,
    };
    for (unsigned k = 0; k < 2u; ++k) {
        fresh();
        m.input_mv = room[k];
        pdmini_want(&d, true, 5000u, 1000u);
        run(3000u, false);
        CHECK(m.output);
        CHECK_EQ(m.on_at_mv, PDMINI_V_MIN_MV);
        input_reads(4u);
        run(600u, false);
        CHECK(m.output);
        CHECK(!pdmini_status(&d)->sagged);
    }
}

/* An ON stuck on an input not ready, and the input then read under the
 * line: the output is held off for the input, sagged and no longer stuck,
 * and no further ON is written. */
TEST_CASE(a_stuck_on_held_for_the_input_is_no_longer_stuck)
{
    fresh();
    m.input_ok = false;
    run(100u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run(2000u, false);
    CHECK(pdmini_status(&d)->stuck);
    CHECK_EQ(m.en_writes, 4u);
    m.input_mv = PDMINI_V_MIN_MV + PDMINI_HEADROOM_MV - 1u;
    unsigned ms = 0u;
    while (!pdmini_status(&d)->sagged && ms < 3000u) {
        run(1u, false);
        ++ms;
    }
    CHECK(pdmini_status(&d)->sagged);
    CHECK(!pdmini_status(&d)->stuck);          /* from the hold on */
    run(3000u, false);
    CHECK(pdmini_status(&d)->sagged);
    CHECK(!pdmini_status(&d)->stuck);
    CHECK_EQ(m.en_writes, 4u);
    CHECK(!m.output);
}

/* who_failed is a count compared for a change: at 65535, the next WHO_AM_I
 * without an answer takes it to 0, and the SUPPLY page's AUTO scan still
 * steps to the next rate. */
TEST_CASE(the_who_failed_count_wraps_and_still_steps_the_scan)
{
    fresh();
    m.powered = false;
    outputs_init(&po, 0u);
    supply_page_init(&pg);
    const uint16_t w[4] = { 1u, 8u, 9u, SUPPLY_BAUD_AUTO };
    CHECK_EQ(supply_page_write(&pg, LINK_SP_ENABLE, 4u, w, &po, true), 0u);
    d.who_failed = UINT16_MAX;
    const uint8_t before = supply_page_rate(&pg, &d);
    CHECK_EQ(supply_page_rate(&pg, &d), before);    /* no change, no step */
    const uint32_t t0 = now;
    while (d.who_failed == UINT16_MAX && (uint32_t)(now - t0) < 3000u) {
        run(1u, false);
    }
    CHECK_EQ(d.who_failed, 0u);
    CHECK_EQ(supply_page_rate(&pg, &d),
             (uint8_t)((before + 1u) % SUPPLY_BAUD_COUNT));
}

/* The output off, or an OFF asked: low readings switch nothing. */
TEST_CASE(a_sag_under_an_output_not_live_is_not_counted)
{
    fresh();
    m.input_mv = 6200u;
    pdmini_want(&d, false, 6000u, 1000u);
    run(3000u, false);
    CHECK(!pdmini_status(&d)->sagged);
    CHECK_EQ(d.sag_reads, 0u);
}

/*
 * A write of the output is read back PDMINI_CONFIRM_MS after it went out
 * and not 1ms later: the state read that confirms it is on the wire
 * PDMINI_CONFIRM_MS and the PDMINI_ATTACH_MS of its own hand-over after the
 * write, with nothing else on the line at that time.
 */
TEST_CASE(the_confirming_read_goes_out_250_ms_after_the_write)
{
    fresh();
    run(1260u, false);
    pdmini_want(&d, true, 5000u, 1000u);
    run_to_en_write(1u);
    CHECK_EQ(m.en_writes, 1u);
    const uint32_t wrote = now;
    CHECK_EQ(d.en_at, wrote);
    const unsigned states = m.reads[PDMINI_READ_STATE];
    while (m.reads[PDMINI_READ_STATE] == states && now - wrote < 2000u) {
        run(1u, false);
    }
    CHECK_EQ(now - wrote, PDMINI_CONFIRM_MS + PDMINI_ATTACH_MS);
    run(50u, false);
    CHECK(pdmini_status(&d)->output);
}

/* --------------------------------------------------- across the wrap */

/* What a session did, as the module and the driver's status count it. */
typedef struct {
    unsigned sends, en_writes, data_writes;
    unsigned whos, states, displays, inputs, ids, datas;
    uint32_t on_ms, attach_max;
    uint32_t may_ms;          /* how long pdmini_may_be_on() said so */
    uint16_t samples;
    bool     online, output, stuck;
} session_t;

static uint32_t g_may_ms;

/* @p ms of run(), counting the milliseconds the output may be on. */
static void srun(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        run(1u, false);
        g_may_ms += pdmini_may_be_on(&d) ? 1u : 0u;
    }
}

/* srun() until the driver has written OUTPUT_EN once more, at most 3s. */
static void srun_to_en_write(void)
{
    const unsigned n = m.en_writes + 1u;
    for (unsigned k = 0u; m.en_writes < n && k < 3000u; ++k) {
        srun(1u);
    }
}

/*
 * A session with every timer of the driver in it:
 *   a WHO_AM_I that drips at 40ms a byte and is given up at PDMINI_TXN_MS;
 *   one at 12ms a byte, which outlasts PDMINI_REPLY_MS and is waited for a
 *   byte at a time; an ON confirmed after the module's 200ms; display,
 *   state, input and slot reads at their intervals; an OFF; an ON the
 *   module loses, cancelled before its argument is known and watched for
 *   PDMINI_WATCH_MS; the argument learnt a second time; an ON the module
 *   loses, cancelled and settled by the read PDMINI_CONFIRM_MS after the
 *   OFF; a module that goes quiet and is identified again.
 */
static session_t session(uint32_t t0)
{
    fresh_at(t0);
    /* pdmini_init() leaves the four poll stamps at tick 0, so the first
     * poll of each is due by the tick itself: at once for a driver started
     * late on the clock, up to its period after tick 0 for one started
     * there.  Stamped with the start, the session depends on differences
     * alone, which is what is compared. */
    d.last_display = d.last_state = d.last_input = d.last_slot = t0;
    g_may_ms = 0u;
    m.settle_ms = 200u;
    m.v_mv = 5010u;
    m.i_ma = 250u;
    m.byte_gap = 40u;
    srun(700u);
    m.byte_gap = 12u;
    srun(900u);
    m.byte_gap = 0u;
    pdmini_want(&d, true, 5000u, 1000u);
    srun(1700u);
    pdmini_want(&d, false, 5000u, 1000u);
    srun(700u);

    m.ignore_en = 1u;
    pdmini_want(&d, true, 5000u, 1000u);
    srun_to_en_write();
    pdmini_want(&d, false, 5000u, 1000u);
    srun(1500u);

    pdmini_want(&d, true, 5000u, 1000u);
    srun(1500u);
    pdmini_want(&d, false, 5000u, 1000u);
    srun(700u);

    m.ignore_en = 1u;
    pdmini_want(&d, true, 5000u, 1000u);
    srun_to_en_write();
    pdmini_want(&d, false, 5000u, 1000u);
    srun(900u);

    m.powered = false;
    srun(1500u);
    m.powered = true;
    srun(1500u);
    const pdmini_status_t *st = pdmini_status(&d);
    const session_t k = {
        .sends = m.sends, .en_writes = m.en_writes,
        .data_writes = m.data_writes,
        .whos = m.reads[PDMINI_WHO_AM_I], .states = m.reads[PDMINI_READ_STATE],
        .displays = m.reads[PDMINI_READ_DISPLAY],
        .inputs = m.reads[PDMINI_READ_INPUT], .ids = m.reads[PDMINI_READ_ID],
        .datas = m.reads[PDMINI_READ_DATA],
        .on_ms = m.on_ms, .attach_max = m.attach_max, .may_ms = g_may_ms,
        .samples = (uint16_t)st->samples, .online = st->online, .output = st->output,
        .stuck = st->stuck,
    };
    return k;
}

static session_t g_session;
static uint32_t  g_session_ms;
static bool      g_session_have;

static void a_session_counts_the_same(uint32_t t0)
{
    if (t0 == 0u && g_session_have) {
        return;                         /* the session at tick 0 is kept */
    }
    const session_t k = session(t0);
    if (t0 == 0u) {
        g_session      = k;
        g_session_ms   = now;
        g_session_have = true;
        /* The session is one that does what its comment says. */
        CHECK(k.online);
        CHECK(!k.output);
        CHECK(k.whos >= 3u);
        CHECK_EQ(k.attach_max, PDMINI_ATTACH_MS + PDMINI_TXN_MS);
        CHECK_EQ(k.en_writes, 7u);
        CHECK(k.on_ms > 2000u);
        CHECK(k.may_ms > k.on_ms);
        CHECK(k.samples >= 40u);
        return;
    }
    CHECK_EQ(k.sends, g_session.sends);
    CHECK_EQ(k.en_writes, g_session.en_writes);
    CHECK_EQ(k.data_writes, g_session.data_writes);
    CHECK_EQ(k.whos, g_session.whos);
    CHECK_EQ(k.states, g_session.states);
    CHECK_EQ(k.displays, g_session.displays);
    CHECK_EQ(k.inputs, g_session.inputs);
    CHECK_EQ(k.ids, g_session.ids);
    CHECK_EQ(k.datas, g_session.datas);
    CHECK_EQ(k.on_ms, g_session.on_ms);
    CHECK_EQ(k.attach_max, g_session.attach_max);
    CHECK_EQ(k.may_ms, g_session.may_ms);
    CHECK_EQ(k.samples, g_session.samples);
    CHECK_EQ(k.online, g_session.online);
    CHECK_EQ(k.output, g_session.output);
    CHECK_EQ(k.stuck, g_session.stuck);
    CHECK_EQ(now - t0, g_session_ms);
}

/* The 2^32ms wrap at every 11ms of the session: no timer of the driver
 * fires earlier or later for it. */
TEST_CASE(a_session_is_the_same_wherever_the_tick_wraps_in_it)
{
    g_session_have = false;
    at_tick_0_and_before_the_wrap(a_session_counts_the_same, 1u);
    for (uint32_t k = 5u; k < g_session_ms && !t_case_failed; k += 11u) {
        at_tick_0_and_before_the_wrap(a_session_counts_the_same, k);
    }
}


int main(void)
{
    RUN(the_crc_matches_every_value_the_sheet_prints);
    RUN(a_request_goes_into_the_fifo_whole_or_not_at_all);
    RUN(a_reply_is_whole_only_with_its_length_and_its_check);
    RUN(the_module_is_identified_then_read_with_the_pins_at_rest_between);
    RUN(an_output_and_its_set_points_are_written_and_read_back);
    RUN(set_points_are_clamped_to_the_module);
    RUN(the_on_argument_is_learnt_from_the_module);
    RUN(an_off_never_switches_an_output_on);
    RUN(the_confirming_read_waits_for_the_output_to_settle);
    RUN(an_on_that_does_not_take_is_stuck_and_tried_again);
    RUN(a_module_that_is_not_there_or_goes_quiet_is_noticed);
    RUN(a_byte_from_the_handover_is_not_the_reply);
    RUN(an_on_waits_for_the_set_points);
    RUN(slow_display_reads_do_not_starve_the_others);
    RUN(the_slot_is_read_again_and_put_back);
    RUN(set_points_that_do_not_take_are_stuck_and_bounded);
    RUN(stuck_clears_when_the_output_is_seen_as_asked);
    RUN(an_off_does_not_wait_behind_an_on_being_confirmed);
    RUN(an_off_reaches_a_module_that_stopped_answering);
    RUN(an_off_cancels_a_slow_on);
    RUN(a_watched_on_teaches_the_argument);
    RUN(a_known_argument_is_not_tried_the_other_way);
    RUN(an_on_not_yet_sent_is_dropped_by_an_off);
    RUN(the_slot_is_read_again_straight_before_an_on);
    RUN(an_owed_off_outlasts_the_rounds_that_find_nothing);
    RUN(no_blind_off_goes_to_a_module_that_answers);
    RUN(readings_are_taken_past_half_the_clock);
    RUN(an_off_is_not_paused_by_writes_that_did_not_take);
    RUN(a_set_point_not_yet_sent_is_dropped_by_an_off);
    RUN(a_slot_past_four_is_no_slot);
    RUN(set_points_for_another_slot_fail);
    RUN(another_device_is_not_the_module);
    RUN(no_blind_off_goes_to_another_device_that_answers);
    RUN(a_slow_reply_holds_neither_the_pins_nor_an_off);
    RUN(an_output_that_went_off_by_itself_teaches_nothing);
    RUN(an_on_asked_over_a_pending_off_teaches_nothing);
    RUN(a_dropped_set_point_leaves_nothing_stuck);
    RUN(an_on_is_dropped_when_its_set_points_change);
    RUN(a_learnt_argument_that_stops_working_is_doubted);
    RUN(stale_set_points_are_not_sent);
    RUN(an_unanswered_input_read_is_given_up);
    RUN(an_input_read_that_stops_answering_is_asked_once_a_second);
    RUN(a_set_point_over_the_input_is_kept_under_it);
    RUN(nothing_is_switched_on_before_the_input_is_read);
    RUN(a_dragged_slider_does_not_starve_the_input);
    RUN(a_dragged_live_set_point_does_not_starve_the_display);
    RUN(a_drag_does_not_hold_back_the_off_for_an_output_switched_on);
    RUN(a_drag_does_not_hide_a_tripped_output);
    RUN(a_drag_on_a_slow_module_still_writes_set_points);
    RUN(one_set_point_reaches_a_module_answering_late);
    RUN(an_on_reaches_a_module_answering_late);
    RUN(a_drag_on_a_module_answering_300_ms_late_still_writes);
    RUN(a_drag_on_a_slow_module_shows_a_trip_first);
    RUN(a_slow_module_at_rest_keeps_the_display_coming);
    RUN(a_reading_goes_before_a_set_point_from_400_ms_past_its_due);
    RUN(a_state_read_follows_another_reading_from_900_ms);
    RUN(a_tie_between_late_readings_goes_to_the_display);
    RUN(a_reading_at_rest_starts_when_it_is_due);
    RUN(the_input_goes_first_only_with_something_to_write);
    RUN(an_input_never_answered_goes_before_a_set_point_every_5_s);
    RUN(an_on_being_confirmed_gets_no_early_state_read);
    RUN(a_check_or_restart_waits_while_an_off_is_unconfirmed);
    RUN(an_on_waits_for_the_input_when_it_is_unknown);
    RUN(an_on_goes_ahead_when_the_firmware_has_no_input_read);
    RUN(who_am_i_is_asked_when_the_identify_interval_is_up);
    RUN(no_overdue_reading_splits_the_reads_before_an_on);
    RUN(an_on_after_a_pause_reads_the_input_first);
    RUN(a_restart_goes_with_the_output_off_and_is_followed);
    RUN(an_argument_outlasts_a_module_that_comes_back);
    RUN(an_output_that_came_on_by_itself_is_not_relied_on);
    RUN(an_on_sent_and_unsettled_is_owed_an_off);
    RUN(live_set_points_that_will_not_take_switch_the_output_off);
    RUN(state_reads_that_fail_are_not_hidden_by_the_rest);
    RUN(state_reads_answered_wrongly_send_nothing_blind);
    RUN(an_output_not_read_may_be_on);
    RUN(a_restored_module_may_be_on_until_read);
    RUN(an_output_the_module_switched_off_stays_off);
    RUN(a_state_read_asked_for_says_whether_the_output_is_off);
    RUN(a_read_under_way_does_not_answer_a_later_asking);
    RUN(an_input_no_longer_answered_is_marked_old_and_keeps_its_caps);
    RUN(a_wiring_change_is_taken_on_a_fresh_read_showing_off);
    RUN(a_module_on_by_itself_between_reads_keeps_its_wiring);
    RUN(a_failed_read_refuses_the_wiring_change);
    RUN(one_sagging_input_reading_leaves_the_output_on);
    RUN(two_sagging_input_readings_switch_the_output_off);
    RUN(a_failed_input_read_neither_counts_nor_clears_a_sag);
    RUN(an_unknown_input_switches_nothing_off);
    RUN(a_sag_under_an_output_not_live_is_not_counted);
    RUN(a_10_mv_dip_at_the_cap_leaves_the_output_on);
    RUN(a_sag_at_the_cap_cuts_only_under_the_line);
    RUN(the_cap_holds_at_its_line_and_its_floor);
    RUN(the_shown_cap_is_the_one_written);
    RUN(an_on_under_the_line_is_not_written);
    RUN(a_stuck_on_held_for_the_input_is_no_longer_stuck);
    RUN(the_who_failed_count_wraps_and_still_steps_the_scan);
    RUN(the_confirming_read_goes_out_250_ms_after_the_write);
    RUN(a_session_is_the_same_wherever_the_tick_wraps_in_it);
    return test_summary("pdmini");
}
