/**
 * @file
 * @brief Real S.BUS, SUMD and CRSF frames from the wire to the pulse: the PIO
 *         program of the receiver line (protocols/rxuart/rp2350/rxu_line.pio)
 *         run in the host model with a sender 3% fast, exact and 3% slow, the
 *         words it pushes read back as bytes with their stamps by the ring
 *         reader, and the bytes given to the pass-through, which commands a
 *         bank channel for each receiver channel.
 *
 * The model is the one of test_rxu_pio.c and has its limits: the host has no
 * PIO, so the chip's input synchroniser, the pad's inversion and pull, the
 * fractional divider and the DMA's handshakes are what the model says they
 * are, not measured.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "crsf.h"
#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_pass.h"
#include "rx_pass_tap.h"
#include "rxu_cfg.h"
#include "rxu_ring.h"
#include "sbus.h"
#include "sumd.h"

#include "rxu_pio_model.h"

#define SYS_HZ 150000000u

static model_t m;
static rxu_clock_t clk;
static rxu_ring_t ring;
static uint32_t words[RXU_RING_ENTRIES];
static uint32_t stamps[RXU_RING_ENTRIES];
static outputs_t bk;
static rx_pass_t ps;

static double cyc_ns(void)
{
    return (double)clk.div256 / 256.0 * 1e9 / (double)clk.sys_hz;
}

static const rxu_cfg_t *setup(unsigned bus)
{
    const rxu_cfg_t *cfg = rxu_cfg_get(bus);

    CHECK(cfg != NULL);
    CHECK(rxu_clock(SYS_HZ, cfg->baud, &clk));
    m.div256 = clk.div256;
    m.sys_hz = clk.sys_hz;
    m.rx_room = MAX_RX;
    m.n_ext = 0;
    m.ext0 = true;
    return cfg;
}

static void ext_edge(double ns, bool level)
{
    CHECK(m.n_ext < MAX_EXT);
    if (m.n_ext < MAX_EXT) {
        m.ext[m.n_ext].ns = ns;
        m.ext[m.n_ext].level = level;
        m.n_ext++;
    }
}

/* One character from @p at ns, @p bit ns a bit; returns where it ends. */
static double ext_char(const rxu_cfg_t *cfg, double at, double bit,
                       uint8_t value, bool bad_parity)
{
    unsigned ones = 0;
    double t = at;

    ext_edge(t, false);
    for (unsigned b = 0; b < 8u; ++b) {
        const bool v = ((value >> b) & 1u) != 0u;

        ones += v ? 1u : 0u;
        ext_edge(at + bit * (1 + b), v);
    }
    t = at + bit * 9;
    if (cfg->even) {
        ext_edge(t, ((ones & 1u) != 0u) != bad_parity);
        t += bit;
    }
    ext_edge(t, true);
    t += bit * (cfg->even ? 2 : 1);
    ext_edge(t, true);
    return t;
}

static size_t take(bool nine, rxu_ev_t *out, size_t max)
{
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        words[i] = 0u;
        stamps[i] = 0u;
    }
    for (unsigned i = 0; i < m.n_rx; ++i) {
        words[i] = m.rx[i];
        stamps[i] = (uint32_t)((double)m.rx_at[i] * cyc_ns() / 1000.0);
    }
    rxu_ring_init(&ring, nine, stamps);
    return rxu_ring_take(&ring, words, stamps, m.n_rx, out, max);
}

/* Frames of channel c at 1000 + 50 c + step us, @p n of them @p period_ns
 * apart, sent by a sender whose bit time is @p scale times the line's. */
static unsigned run(unsigned bus, double scale, unsigned n, double period_ns,
                    unsigned bad_byte, uint16_t *seen_last)
{
    const rxu_cfg_t *cfg = setup(bus);
    const double bit = (1e9 / (double)cfg->baud) * scale;
    rxu_ev_t ev[400];
    uint8_t b[SUMD_FRAME_MAX];
    double t = 40.0 * cyc_ns();
    unsigned frames = 0;

    CHECK(assemble(RXU_LINE_PIO, cfg->even ? "rxu_rx9" : "rxu_rx8"));
    for (unsigned f = 0; f < n; ++f) {
        size_t len;
        double at = t;

        if (bus == (unsigned)RXU_BUS_SBUS) {
            sbus_frame_t sf;

            memset(&sf, 0, sizeof(sf));
            for (unsigned c = 0; c < SBUS_CHANNELS; ++c) {
                sf.channel[c] = sbus_from_us(SBUS_SCALE_FUTABA, (uint16_t)(1000u + 50u * c + f));
            }
            CHECK(sbus_encode(&sf, b));
            len = SBUS_FRAME_BYTES;
        } else if (bus == (unsigned)RXU_BUS_CRSF) {
            uint16_t ticks[CRSF_CHANNELS];
            uint8_t p[CRSF_RC_PAYLOAD];

            for (unsigned c = 0; c < CRSF_CHANNELS; ++c) {
                ticks[c] = crsf_from_us((uint16_t)(1000u + 50u * c + f));
            }
            crsf_pack_channels(ticks, p);
            len = crsf_encode(CRSF_TYPE_RC, p, sizeof(p), b, sizeof(b));
        } else {
            sumd_frame_t df;

            memset(&df, 0, sizeof(df));
            df.n = 16u;
            for (unsigned c = 0; c < 16u; ++c) {
                df.value[c] = sumd_from_us((uint16_t)(1000u + 50u * c + f));
            }
            len = sumd_encode(&df, b, sizeof(b));
        }
        for (size_t i = 0; i < len; ++i) {
            at = ext_char(cfg, at, bit, b[i], f == 1u && i == bad_byte);
        }
        t += period_ns;
    }
    model_run(&m, (uint64_t)(t / cyc_ns()) + 600u);
    const size_t got = take(cfg->even, ev, 400u);

    for (size_t i = 0; i < got; ++i) {
        const rxu_ev_t *e = &ev[i];

        rx_pass_tap(&ps, e, e->stamp_us / 1000u);
        frames = ps.frames;
    }
    if (seen_last != NULL) {
        *seen_last = (uint16_t)(RX_PASS_US_MIN + outputs_command(&bk, 15u));
    }
    return frames;
}

static void fresh(unsigned bus)
{
    outputs_init(&bk, 0u);
    for (unsigned k = 0u; k < 4u; ++k) {
        const out_slot_t s = { .driver = OUT_DRIVER_PWM,
                               .first_channel = (uint8_t)k, .channels = 1u,
                               .pin = (uint8_t)(2u + k), .rate_hz = 50u };

        CHECK(outputs_configure(&bk, (uint8_t)k, &s));
    }
    rx_pass_init(&ps, &bk);
    for (unsigned k = 0u; k < 16u; ++k) {
        const uint16_t one = (uint16_t)(k + 1u);

        const rx_pass_ctx_t mc = { .armed = false, .line_run = true,
                                  .bus = (uint8_t)bus };

        CHECK_EQ(rx_pass_write(&ps, (uint8_t)(LINK_RP_MAP + k), 1u, &one, &mc,
                               0u), 0u);
    }
    const uint16_t en = 1u;
    const rx_pass_ctx_t c = { .armed = false, .line_run = true,
                              .bus = (uint8_t)bus };

    CHECK_EQ(rx_pass_write(&ps, (uint8_t)LINK_RP_ENABLE, 1u, &en, &c, 0u), 0u);
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), 0u);
}

static const double k_scales[] = { 0.97, 1.0, 1.03 };

TEST_CASE(s_bus_frames_from_a_sender_3_percent_off_reach_the_pulse_to_1us)
{
    for (unsigned s = 0; s < 3u; ++s) {
        uint16_t last = 0u;

        fresh(RXU_BUS_SBUS);
        CHECK_EQ(run(RXU_BUS_SBUS, k_scales[s], 4u, 7e6, 99u, &last), 4u);
        CHECK_EQ(ps.bad, 0u);
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
        /* Channel 16 of frame 4 (f = 3): 1000 + 750 + 3. */
        CHECK_EQ(last, 1753u);
        for (unsigned k = 0; k < 4u; ++k) {
            CHECK_EQ(outputs_command(&bk, (uint8_t)k), 50u * k + 3u);
        }
        outputs_step(&bk, ps.last_good_ms);
        CHECK_EQ(outputs_pulse_us(&bk, 0u), 1003u);
        CHECK_EQ(outputs_pulse_us(&bk, 3u), 1153u);
    }
}

TEST_CASE(sumd_frames_from_a_sender_3_percent_off_reach_the_pulse_to_1us)
{
    for (unsigned s = 0; s < 3u; ++s) {
        uint16_t last = 0u;

        fresh(RXU_BUS_SUMD);
        CHECK_EQ(run(RXU_BUS_SUMD, k_scales[s], 4u, 10e6, 99u, &last), 4u);
        CHECK_EQ(ps.bad, 0u);
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
        CHECK_EQ(last, 1753u);
        outputs_step(&bk, ps.last_good_ms);
        CHECK_EQ(outputs_pulse_us(&bk, 0u), 1003u);
        CHECK_EQ(outputs_pulse_us(&bk, 3u), 1153u);
    }
}

/* The line is set to 416666 baud; ExpressLRS sends 420000. */
TEST_CASE(crsf_frames_at_420000_baud_and_3_percent_off_reach_the_pulse_to_1us)
{
    static const double k_crsf[] = { 0.97, 416666.0 / 420000.0, 1.0, 1.03 };

    for (unsigned s = 0; s < 4u; ++s) {
        uint16_t last = 0u;

        fresh(RXU_BUS_CRSF);
        CHECK_EQ(run(RXU_BUS_CRSF, k_crsf[s], 4u, 2e6, 99u, &last), 4u);
        CHECK_EQ(ps.bad, 0u);
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
        CHECK_EQ(last, 1753u);
        outputs_step(&bk, ps.last_good_ms);
        CHECK_EQ(outputs_pulse_us(&bk, 0u), 1003u);
        CHECK_EQ(outputs_pulse_us(&bk, 3u), 1153u);
    }
}

TEST_CASE(a_wrong_parity_bit_in_an_sbus_frame_drops_that_frame_only)
{
    for (unsigned s = 0; s < 3u; ++s) {
        fresh(RXU_BUS_SBUS);
        CHECK_EQ(run(RXU_BUS_SBUS, k_scales[s], 5u, 7e6, 7u, NULL), 4u);
        CHECK_EQ(ps.bad, 1u);
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    }
}

TEST_CASE(a_wrong_crc_byte_in_a_sumd_frame_drops_that_frame_only)
{
    fresh(RXU_BUS_SUMD);
    /* The model flips a parity bit only on 8E2; SUMD is 8N1.  A spoilt
     * frame is made with the check byte of the CRC wrong instead. */
    {
        const rxu_cfg_t *cfg = setup(RXU_BUS_SUMD);
        const double bit = 1e9 / (double)cfg->baud;
        rxu_ev_t ev[400];
        uint8_t b[SUMD_FRAME_MAX];
        sumd_frame_t df;
        double t = 40.0 * cyc_ns();
        size_t len;

        memset(&df, 0, sizeof(df));
        df.n = 16u;
        for (unsigned c = 0; c < 16u; ++c) {
            df.value[c] = sumd_from_us((uint16_t)(1100u + 50u * c));
        }
        len = sumd_encode(&df, b, sizeof(b));
        CHECK(assemble(RXU_LINE_PIO, "rxu_rx8"));
        for (unsigned f = 0; f < 6u; ++f) {
            const unsigned flip = (f == 2u) ? 1u : 0u;
            double at = t;

            for (size_t i = 0; i < len; ++i) {
                at = ext_char(cfg, at, bit, (uint8_t)(b[i] ^ (i == len - 1u ? flip : 0u)),
                              false);
            }
            t += 10e6;
        }
        model_run(&m, (uint64_t)(t / cyc_ns()) + 600u);
        const size_t got = take(false, ev, 400u);

        for (size_t i = 0; i < got; ++i) {
            rx_pass_tap(&ps, &ev[i], ev[i].stamp_us / 1000u);
        }
    }
    CHECK_EQ(ps.frames, 5u);
    CHECK_EQ(ps.bad, 1u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
}

int main(void)
{
    RUN(s_bus_frames_from_a_sender_3_percent_off_reach_the_pulse_to_1us);
    RUN(sumd_frames_from_a_sender_3_percent_off_reach_the_pulse_to_1us);
    RUN(crsf_frames_at_420000_baud_and_3_percent_off_reach_the_pulse_to_1us);
    RUN(a_wrong_parity_bit_in_an_sbus_frame_drops_that_frame_only);
    RUN(a_wrong_crc_byte_in_a_sumd_frame_drops_that_frame_only);
    return test_summary("rx_pass_pio");
}
