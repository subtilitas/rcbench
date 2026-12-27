/**
 * @file
 * @brief The pass-through on SUMD with sumd.c against the same pass-through on
 *         the decoder as its description reads (sumd_model.h): one hostile
 *         stream into both, the whole page and the bank's outputs compared
 *         after every pass.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_pass.h"
#include "sumd_model.h"

/* The two sides. */
static struct {
    outputs_t bank;
    rx_pass_t p;
} g[2];

static sumd_model_t g_m;
static uint32_t g_bad;     /* wrong CRCs of the sessions before */
static const rxbus_ops_t *g_real;
static rxbus_ops_t g_ops;

/* The bus's byte with the model as its decoder; the counters, the bytes held
 * and the newest frame go where the rest of the bus reads them. */
static bool model_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                       rxbus_frame_t *out)
{
    rxbus_sumd_t *s = (rxbus_sumd_t *)b;
    sumd_frame_t f;
    const bool got = sumd_model_byte(&g_m, byte, now_us, &f);

    s->dec.len = (uint8_t)g_m.len;
    s->dec.frames = g_m.frames;
    s->dec.resyncs = g_m.resyncs;
    s->dec.bad_crc = g_m.bad_crc;
    if (got) {
        s->raw_len = g_m.last_len;
        memcpy(s->raw, g_m.last, g_m.last_len);
        memset(out, 0, sizeof(*out));
        out->n = f.n < RXBUS_CH_MAX ? f.n : (uint8_t)RXBUS_CH_MAX;
        out->n_sent = f.n;
        for (unsigned i = 0u; i < out->n; ++i) {
            out->us[i] = sumd_to_us(f.value[i]);
        }
        out->failsafe = f.failsafe;
    }
    return got;
}

static void model_resync(rxbus_t *b)
{
    g_real->resync(b);
    g_m.len = 0u;
    g_m.have_time = false;
}

static void on(uint32_t ms)
{
    const rx_pass_ctx_t c = { .armed = false, .line_run = true,
                              .bus = (uint8_t)RXBUS_SUMD };
    const uint16_t off = 0u;
    uint16_t w[17] = { 1u };

    for (unsigned k = 0u; k < 4u; ++k) {
        w[1u + k] = (uint16_t)(1u + 5u * k);
    }
    w[2] |= LINK_RP_MAP_REVERSE;
    for (unsigned i = 0u; i < 2u; ++i) {
        CHECK_EQ(rx_pass_write(&g[i].p, (uint8_t)LINK_RP_ENABLE, 1u, &off, &c,
                               ms), 0u);
        CHECK_EQ(rx_pass_write(&g[i].p, (uint8_t)LINK_RP_ENABLE, 17u, w, &c,
                               ms), 0u);
    }
    g_bad += g_m.bad_crc;
    memset(&g_m, 0, sizeof(g_m));
    g_real = g[1].p.mem.dec->ops;
    g_ops = *g_real;
    g_ops.byte = model_byte;
    g_ops.resync = model_resync;
    g[1].p.mem.dec->ops = &g_ops;
}

TEST_CASE(the_page_and_the_outputs_are_those_of_the_described_decoder)
{
    sumd_noise_t s = { .rnd = 99u };
    unsigned seen[8] = { 0u };
    unsigned wrong = 0u;
    unsigned moved = 0u;
    uint16_t was = 0u;
    uint32_t ms = 1000u;

    for (unsigned i = 0u; i < 2u; ++i) {
        outputs_init(&g[i].bank, ms);
        for (unsigned k = 0u; k < 4u; ++k) {
            const out_slot_t o = { .driver = OUT_DRIVER_PWM,
                                   .first_channel = (uint8_t)k, .channels = 1u,
                                   .pin = (uint8_t)(2u + k), .rate_hz = 50u };

            CHECK(outputs_configure(&g[i].bank, (uint8_t)k, &o));
        }
        rx_pass_init(&g[i].p, &g[i].bank);
    }
    s.us = ms * 1000u;
    on(ms);
    for (unsigned t = 0u; t < 60000u; ++t) {
        uint16_t a[LINK_RP_COUNT], b[LINK_RP_COUNT];

        ++ms;
        while ((int32_t)(ms * 1000u - s.us) > 0) {
            const uint8_t flags = sumd_noise_roll(&s, 3000u) == 0u
                                      ? RXU_EV_FRAMING : 0u;
            const bool lost = sumd_noise_roll(&s, 5000u) == 0u;
            const uint8_t v = sumd_noise_next(&s);
            const rxu_ev_t ev = { .stamp_us = s.us, .byte = v, .flags = flags };

            for (unsigned i = 0u; i < 2u; ++i) {
                if (lost) {
                    rx_frames_tap_lost(&g[i].p.mem);
                }
                (void)rx_frames_tap(&g[i].p.mem, &ev, ms, 0u);
            }
        }
        if (t % 7000u == 6500u) {
            s.us += 150000u;            /* a silent line */
        }
        for (unsigned i = 0u; i < 2u; ++i) {
            rx_pass_step(&g[i].p, true, ms);
            if (t % 5000u == 200u) {
                outputs_arm_roles(&g[i].bank,
                                  OUT_ROLE_BIT(OUT_ROLE_SURFACE), ms);
            }
            outputs_step(&g[i].bank, ms);
        }
        rx_pass_read(&g[0].p, 0u, LINK_RP_COUNT, a, ms);
        rx_pass_read(&g[1].p, 0u, LINK_RP_COUNT, b, ms);
        wrong += memcmp(a, b, sizeof(a)) != 0;
        ++seen[a[LINK_RP_STATE] & 7u];
        for (unsigned k = 0u; k < 8u; ++k) {
            wrong += outputs_pulse_us(&g[0].bank, (uint8_t)k)
                     != outputs_pulse_us(&g[1].bank, (uint8_t)k);
        }
        moved += outputs_pulse_us(&g[0].bank, 0u) != was;
        was = outputs_pulse_us(&g[0].bank, 0u);
        if (t % 20000u == 19999u) {
            for (unsigned i = 0u; i < 2u; ++i) {
                outputs_arm_roles(&g[i].bank, 0u, ms);
            }
            on(ms);
        }
    }
    CHECK_EQ(wrong, 0u);
    CHECK(moved > 1000u);
    CHECK(seen[LINK_RXP_WAIT] > 0u);
    CHECK(seen[LINK_RXP_LIVE] > 100u);
    CHECK(seen[LINK_RXP_HOLD] > 100u);
    CHECK(seen[LINK_RXP_FAILSAFE] > 100u);
    CHECK(seen[LINK_RXP_SILENT] > 0u);
    CHECK(g_bad > 1000u);
}

int main(void)
{
    RUN(the_page_and_the_outputs_are_those_of_the_described_decoder);
    return test_summary("rx_pass_sumd");
}
