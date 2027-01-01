/**
 * @file
 * @brief The pulses RAW DATA lists for the outputs a receiver feeds
 *         (rxp_rows(), shared/ui/receiver/rx_pass_map.c), against the IOmcu
 *         that drives them: one line of bytes goes to the IOmcu's receiver page
 *         (rx_port.c), its pass-through (rx_pass.c) and its output bank
 *         (outputs.c), and through the link's pages to the panel's two modules
 *         (rx_link.c, rx_pass_link.c) and the list.
 *
 * The exchanges refuse a window past 32 registers, as link_host.c does.
 *
 *
 * Under test: the pulse in the list is the pulse of the bank for S.BUS in
 * each scale, SUMD, CRSF and PPM, reversed and not, for values inside and outside
 * 1000us to 2000us and for outputs with other endpoints; and what the list
 * shows in each state the IOmcu reports, in both languages.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "crsf.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "rx_pass.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_map.h"
#include "sbus.h"
#include "sumd.h"

static rx_pass_t ps;
static outputs_t bk;
static rx_pass_link_t pl;
static uint16_t g_map[LINK_RP_CHANNELS];
static unsigned g_cfg_reads;      /* reads of CHAN_CFG and CHAN_CFG_HI */
static uint16_t g_cfg[LINK_RP_CHANNELS][LINK_CC_STRIDE]; /* CHAN_CFG(_HI) as written */
static bool g_frames_cap;         /* the IOmcu decodes for the panel, too */
static bool g_lost_link;          /* the panel's end is told nothing answers */

static uint32_t no_stops(void)
{
    return 0u;
}

static bool line_run(void)
{
    return rx_port_state(&g_p) == LINK_RX_RUN;
}

/* The IOmcu's pages: the receiver's three and the two of the channels. */
static int pages(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (x->page == LINK_PAGE_RX_PASS) {
        const rx_pass_ctx_t c = { .armed = outputs_armed_roles(&bk) != 0u,
                                  .line_run = line_run(), .bus = g_p.bus };

        if (x->write) {
            return (int)rx_pass_write(&ps, x->off, x->n, x->regs, &c, now_ms);
        }
        rx_pass_read(&ps, x->off, x->n, regs, now_ms);
        return RX_LINK_ACK;
    }
    if (x->page == LINK_PAGE_CHAN_CFG || x->page == LINK_PAGE_CHAN_CFG_HI) {
        const unsigned base = x->page == LINK_PAGE_CHAN_CFG ? 0u : 8u;

        CHECK(!x->write);
        ++g_cfg_reads;
        for (unsigned i = 0u; i < x->n; ++i) {
            regs[i] = g_cfg[base + (x->off + i) / LINK_CC_STRIDE]
                           [(x->off + i) % LINK_CC_STRIDE];
        }
        return RX_LINK_ACK;
    }
    if (x->page == LINK_PAGE_RX_CTL && x->write) {
        const int nack = (int)rx_pass_rx_ctl_write(&ps, &g_p, x->off, x->n,
                                                   x->regs, now_ms);

        rx_frame_page_line(&g_fpage, &g_p, now_ms);
        return nack;
    }
    return xchg(ctx, x, regs);
}

/* What the UI task takes from the control task's snapshot. */
static void to_screen(void)
{
    rx_link_feed_t line;
    rx_pass_feed_t f;

    rx_link_feed(&g_l, now_ms, &line);
    rx_pass_link_feed(&pl, &f);
    rxp_ui_feed(&f);
    rxp_ui_line(&line, now_ms);
}

/* @p n ms of both ends: the IOmcu's pass each ms, the panel's every 5th. */
static void both(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        rx_pass_step(&ps, line_run(), now_ms);
        rx_frame_page_line(&g_fpage, &g_p, now_ms);
        outputs_step(&bk, now_ms);
        if (now_ms % 5u == 0u && !g_lost_link) {
            const bool armed = outputs_armed_roles(&bk) != 0u;

            rx_pass_link_set_owner(&pl, armed);
            (void)rx_link_service(&g_l, now_ms, pages, NULL);
            (void)rx_pass_link_service(
                &pl, now_ms, !armed, rx_link_running(&g_l, 1u, pl.bus), pages,
                NULL);
        }
        to_screen();
    }
}

/* A write of an output's endpoints: the page keeps them as written, the bank
 * takes them. */
static void ends(unsigned k, uint16_t min_us, uint16_t max_us)
{
    g_cfg[k][LINK_CC_MIN_US] = min_us;
    g_cfg[k][LINK_CC_MAX_US] = max_us;
    CHECK(outputs_set_endpoints(&bk, (uint8_t)k, min_us, max_us));
}

/* Both ends on @p bus, S.BUS in @p scale, 16 outputs mapped: output k takes
 * receiver channel 16 - k, reversed for an odd k. */
static void fresh(rxbus_id_t bus, unsigned scale)
{
    rig_fresh(bus);
    ui_text_set_language(UI_LANG_EN);
    settings_set_armed(NULL);
    g_lost_link = false;
    g_cfg_reads = 0u;
    outputs_init(&bk, now_ms);
    rx_pass_init(&ps, &bk);
    rx_frame_page_init(&g_fpage, &ps.mem);
    rx_port_tap(&g_p, rx_frames_tap, rx_frames_tap_lost, &ps.mem);
    if (g_frames_cap) {
        rig_frames_cap();
    }
    rxbus_set_sbus_scale(&g_set, scale);
    rx_pass_link_init(&pl);
    rx_pass_told(&pl);
    rx_pass_link_set_stop_source(&pl, no_stops);
    rx_pass_link_set_scale(&pl, scale);
    rx_pass_link_came_up(&pl, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    rxp_ui_feed(NULL);
    rxp_ui_line(NULL, now_ms);
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        g_map[k] = (uint16_t)((16u - k)
                              | (k % 2u != 0u ? LINK_RP_MAP_REVERSE : 0u));
        CHECK(rxp_map_set(k, g_map[k]));
        ends(k, 1000u, 2000u);
    }
    rx_link_want(&g_l, true, 1u, g_bus);
    rx_pass_link_ask(&pl, 0u, 0u, 0u, g_map, true, now_ms);
    both(20u);
}

static void on(rxbus_id_t bus)
{
    rx_pass_link_ask(&pl, 1u, 1u, (uint8_t)bus, g_map, true, now_ms);
    both(50u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_WAIT);
}

/* The bench arms as RECEIVER's ARM does: the endpoints first, one of 4 pairs
 * for an output, the last the wrong way round, then the surface role. */
static void arm(void)
{
    static const uint16_t k_ends[4][2] = {
        { 1000u, 2000u }, { 500u, 2500u }, { 900u, 2100u }, { 2000u, 1000u }
    };

    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        ends(k, k_ends[k % 4u][0], k_ends[k % 4u][1]);
    }
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
}

/* The bytes on the line from the next ms on, @p char_us apart. */
static void say(const uint8_t *b, size_t n, uint32_t char_us)
{
    if (h.rd == h.n_ev) {
        h.rd = h.n_ev = 0u;
    }
    for (size_t i = 0u; i < n; ++i) {
        CHECK(h.n_ev < sizeof(h.ev) / sizeof(h.ev[0]));
        h.ev[h.n_ev++] = (rxu_ev_t){
            .stamp_us = h.now_us + 1u + (uint32_t)i * char_us, .byte = b[i]
        };
    }
}

static void sbus_say(const uint16_t *raw, bool failsafe, bool lost, bool cut)
{
    sbus_frame_t f;
    uint8_t b[SBUS_FRAME_BYTES];

    memset(&f, 0, sizeof(f));
    memcpy(f.channel, raw, sizeof(f.channel));
    f.failsafe = failsafe;
    f.frame_lost = lost;
    CHECK(sbus_encode(&f, b));
    if (cut) {
        b[SBUS_FRAME_BYTES - 1u] = 0x55u;       /* a wrong footer */
    }
    say(b, sizeof(b), 120u);
    both(10u);
}

static void sumd_say(const uint16_t *word, unsigned n)
{
    sumd_frame_t f;
    uint8_t b[SUMD_FRAME_MAX] = { 0u };

    memset(&f, 0, sizeof(f));
    f.n = (uint8_t)n;
    memcpy(f.value, word, n * sizeof(word[0]));
    say(b, sumd_encode(&f, b, sizeof(b)), 87u);
    both(10u);
}

/* An edge @p after us after the one before: its interval and the level after
 * it, 2 bytes with the edge's stamp. */
static void edge(uint32_t *at, unsigned after, bool level)
{
    const uint8_t b[2] = { (uint8_t)after,
                           (uint8_t)((after >> 8) | (level ? 0x80u : 0u)) };

    *at += after;
    for (unsigned i = 0u; i < 2u; ++i) {
        CHECK(h.n_ev < sizeof(h.ev) / sizeof(h.ev[0]));
        h.ev[h.n_ev++] = (rxu_ev_t){ .stamp_us = *at, .byte = b[i] };
    }
}

/* A PPM frame of 16 slots and the sync slot, 40ms, low marks of 300us. */
static void ppm_say(const uint16_t *us)
{
    static uint32_t at;
    unsigned left = 40000u;

    if (h.rd == h.n_ev) {
        h.rd = h.n_ev = 0u;
        at = h.now_us;
    }
    for (unsigned i = 0u; i < 17u; ++i) {
        const unsigned w = i < 16u ? us[i] : left;

        left -= i < 16u ? us[i] : 0u;
        edge(&at, 300u, true);
        edge(&at, w - 300u, false);
    }
    both(40u);
}

static rxp_row_t row(unsigned out)
{
    rxp_row_t rows[16];

    CHECK_EQ(rxp_rows(rows), 16u);
    CHECK_EQ(rows[out].out, out);
    return rows[out];
}

/* Every row shows @p word and no pulse. */
static void all_show(const char *word)
{
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(row(k).us, 0u);
        CHECK_STR_EQ(row(k).word, word);
    }
}

/* Every row shows the pulse of its output, and the output drives it. */
static void all_equal_the_bank(void)
{
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK(outputs_channel_driving(&bk, (uint8_t)k));
        CHECK(row(k).us != 0u);
        CHECK_EQ(row(k).us, outputs_pulse_us(&bk, (uint8_t)k));
        if (k % 4u == 0u || k % 4u == 3u) {     /* endpoints 1000, 2000us */
            CHECK_EQ(row(k).us - 1000u, outputs_command(&bk, (uint8_t)k));
        }
    }
}

/* 25 counts of S.BUS: the ends of the word, both sides of 1000us and 2000us
 * in every scale, and the middle; shifted by one channel a round. */
static const uint16_t k_raw[] = {
    0u, 2047u, 1u, 100u, 171u, 172u, 173u, 191u, 192u, 193u, 223u, 224u, 225u,
    991u, 992u, 993u, 1024u, 1791u, 1792u, 1793u, 1811u, 1812u, 1824u, 1825u,
    2046u
};

TEST_CASE(the_list_shows_the_banks_pulse_on_sbus_in_each_scale)
{
    const unsigned n = sizeof(k_raw) / sizeof(k_raw[0]);

    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        fresh(RXBUS_SBUS, sc);
        on(RXBUS_SBUS);
        arm();
        for (unsigned r = 0u; r < n; r += 5u) {
            uint16_t raw[SBUS_CHANNELS];

            for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
                raw[i] = k_raw[(i + r) % n];
            }
            for (unsigned i = 0u; i < 15u; ++i) {
                sbus_say(raw, false, false, false);
            }
            all_equal_the_bank();
        }
    }
}

TEST_CASE(the_list_shows_the_banks_pulse_on_sumd)
{
    /* Eighths of a us: 900us to 2100us, one count off the ends and a
     * fraction. */
    static const uint16_t word[16] = {
        7200u, 16800u, 7999u, 8000u, 8001u, 8007u, 8008u, 15999u, 16000u,
        16001u, 16008u, 12000u, 12003u, 12004u, 6400u, 17600u
    };

    fresh(RXBUS_SUMD, 0u);
    on(RXBUS_SUMD);
    arm();
    for (unsigned i = 0u; i < 15u; ++i) {
        sumd_say(word, 16u);
    }
    all_equal_the_bank();
}

/* The panel's frame comes from RX_FRAME, decoded by the decoder that feeds the
 * bank. */
TEST_CASE(the_list_shows_the_banks_pulse_on_sumd_decoded_on_the_iomcu)
{
    uint16_t word[16];

    g_frames_cap = true;
    fresh(RXBUS_SUMD, 0u);
    g_frames_cap = false;
    on(RXBUS_SUMD);
    CHECK(g_p.frames);
    arm();
    for (unsigned r = 0u; r < 3u; ++r) {
        for (unsigned i = 0u; i < 16u; ++i) {
            word[i] = (uint16_t)(7200u + 640u * i + 77u * r);
        }
        for (unsigned i = 0u; i < 15u; ++i) {
            sumd_say(word, 16u);
        }
        all_equal_the_bank();
    }
    CHECK_EQ(g_p.blocks.sealed, 0u);
}

/* CRSF beside RX_FRAME as the panel opens it, frames at 100Hz: the counts at
 * the ends and around 1000us and 2000us, then the receiver gone. */
TEST_CASE(the_list_shows_the_banks_pulse_on_crsf_until_the_silence)
{
    const unsigned n = sizeof(k_raw) / sizeof(k_raw[0]);

    g_frames_cap = true;
    fresh(RXBUS_CRSF, 0u);
    g_frames_cap = false;
    on(RXBUS_CRSF);
    CHECK(g_p.frames);
    arm();
    for (unsigned r = 0u; r < n; r += 5u) {
        uint16_t t[CRSF_CHANNELS];
        uint8_t p[CRSF_RC_PAYLOAD];
        uint8_t b[CRSF_FRAME_MAX] = { 0u };

        for (unsigned i = 0u; i < CRSF_CHANNELS; ++i) {
            t[i] = k_raw[(i + r) % n];
        }
        crsf_pack_channels(t, p);
        for (unsigned i = 0u; i < 15u; ++i) {
            say(b, crsf_encode(CRSF_TYPE_RC, p, sizeof(p), b, sizeof(b)), 24u);
            both(10u);
        }
        all_equal_the_bank();
    }
    CHECK_EQ(g_p.blocks.sealed, 0u);
    both(200u);
    all_equal_the_bank();
    both(200u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_SILENT);
    CHECK(!outputs_channel_driving(&bk, 0u));
    all_show("SILENT");
}

TEST_CASE(the_list_shows_the_banks_pulse_on_ppm)
{
    static const uint16_t us[16] = {
        700u, 2300u, 999u, 1000u, 1001u, 1999u, 2000u, 2001u, 1500u, 1234u,
        1777u, 850u, 2200u, 1499u, 1501u, 1100u
    };

    fresh(RXBUS_PPM, 0u);
    on(RXBUS_PPM);
    arm();
    for (unsigned i = 0u; i < 10u; ++i) {
        ppm_say(us);
    }
    all_equal_the_bank();
}

TEST_CASE(a_channel_the_frame_lacks_shows_no_pulse)
{
    uint16_t word[16];

    for (unsigned i = 0u; i < 16u; ++i) {
        word[i] = 12000u;
    }
    fresh(RXBUS_SUMD, 0u);
    on(RXBUS_SUMD);
    arm();
    for (unsigned i = 0u; i < 15u; ++i) {
        sumd_say(word, 6u);
    }
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    CHECK_EQ(row(0u).us, 0u);                   /* channel 16 */
    CHECK_STR_EQ(row(0u).word, "--");
    CHECK_EQ(row(10u).us, 1500u);               /* channel 6 */
    CHECK_EQ(row(9u).us, 0u);                   /* channel 7 */
}

TEST_CASE(each_state_of_the_iomcu_shows_its_word_and_no_pulse)
{
    static const struct { ui_lang_t lang; const char *off, *wait, *hold, *safe; } k[] = {
        { UI_LANG_EN, "OFF", "WAIT", "HOLD", "SAFE" },
        { UI_LANG_DE, "AUS", "WARTEN", "HALTEN", "AUS" },
    };
    uint16_t raw[SBUS_CHANNELS];

    for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
        raw[i] = 1024u;
    }
    for (unsigned lg = 0u; lg < 2u; ++lg) {
        fresh(RXBUS_SBUS, 0u);
        ui_text_set_language(k[lg].lang);
        /* Off, with good frames on the line. */
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, false, false, false);
        }
        all_show(k[lg].off);
        /* On, before the frames. */
        both(150u);
        on(RXBUS_SBUS);
        all_show(k[lg].wait);
        /* LIVE at SAFE: the outputs do not pulse. */
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, false, false, false);
        }
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
        CHECK(!outputs_channel_driving(&bk, 0u));
        all_show(k[lg].safe);
        arm();
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, false, false, false);
        }
        all_equal_the_bank();
        CHECK_EQ(row(0u).us, 1500u);
        /* HOLD, for less than the silence timeout at a time: a good frame,
         * then 8 that are not (a wrong footer, the frame-lost flag), until
         * a status read has met it. */
        for (unsigned i = 0u; i < 90u
             && rxp_ui_state()->state != (uint8_t)LINK_RXP_HOLD; ++i) {
            sbus_say(raw, false, i % 9u != 0u && i % 2u == 0u,
                     i % 9u != 0u && i % 2u != 0u);
        }
        CHECK_EQ(rxp_ui_state()->state, (uint8_t)LINK_RXP_HOLD);
        all_show(k[lg].hold);
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, true, false, false);
        }
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_FAILSAFE);
        all_show("FAILSAFE");
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, false, false, false);
        }
        CHECK_EQ(row(0u).us, 1500u);
        both(250u);
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_SILENT);
        all_show("SILENT");
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, false, false, false);
        }
        CHECK_EQ(row(0u).us, 1500u);
        /* A stop parks the line: ENABLE reads 0. */
        g_stop = true;
        both(1u);
        g_stop = false;
        for (unsigned i = 0u; i < 15u; ++i) {
            sbus_say(raw, false, false, false);
        }
        CHECK_EQ(rx_pass_state(&ps), LINK_RXP_OFF);
        all_show(k[lg].off);
        /* The link goes. */
        rx_link_lost(&g_l);
        rx_pass_link_lost(&pl);
        g_lost_link = true;
        both(1u);
        all_show("--");
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_endpoints_are_read_while_the_list_is_shown_and_enable_reads_1)
{
    static const uint16_t raw[SBUS_CHANNELS] = { 0u };

    fresh(RXBUS_SBUS, 0u);
    both(700u);
    CHECK_EQ(g_cfg_reads, 0u);                  /* off: none */
    on(RXBUS_SBUS);
    CHECK_EQ(g_cfg_reads, 2u);                  /* both pages at once */
    for (unsigned i = 0u; i < 200u; ++i) {
        sbus_say(raw, false, false, false);
    }
    CHECK_EQ(g_cfg_reads, 10u);                 /* 2 every 500ms for 2050ms */
    arm();
    both(5u);
    CHECK_EQ(g_cfg_reads, 12u);                 /* at once as it arms */
    rx_pass_link_ask(&pl, 0u, 0u, 0u, NULL, false, now_ms);
    both(1000u);
    CHECK_EQ(g_cfg_reads, 12u);
}

int main(void)
{
    RUN(the_list_shows_the_banks_pulse_on_sbus_in_each_scale);
    RUN(the_list_shows_the_banks_pulse_on_sumd);
    RUN(the_list_shows_the_banks_pulse_on_sumd_decoded_on_the_iomcu);
    RUN(the_list_shows_the_banks_pulse_on_crsf_until_the_silence);
    RUN(the_list_shows_the_banks_pulse_on_ppm);
    RUN(a_channel_the_frame_lacks_shows_no_pulse);
    RUN(each_state_of_the_iomcu_shows_its_word_and_no_pulse);
    RUN(the_endpoints_are_read_while_the_list_is_shown_and_enable_reads_1);
    return test_summary("rx_pass_shown");
}
