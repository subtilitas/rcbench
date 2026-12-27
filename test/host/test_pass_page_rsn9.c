/**
 * @file
 * @brief The PASS and PASS_STAT pages on the servo node(9x) carrier (board 4,
 *         shared/outputs/pass_page.c, protocol 4.46): its channel order on the
 *         capture's pairs.
 *
 * Under test: the board's OUTBIND table a permutation of the 9 pairs, each
 * channel's output pin the table's S<k>, its input the GPIO above, named
 * `RX IN<k>` in the catalogue; board 3's table the identity; a table with
 * an odd pin, a pin off the capture, a pin past it or two channels on one
 * pair refused, the pages then refusing PASS-THROUGH and reading
 * NO_CAPTURE; each channel's figures (IN_US, OUT_US, LOST, GLITCH,
 * PERIOD, MISSED, FRAMES) read from its own pair and no other; the pins
 * held elsewhere judged on the channel's own output pin; the pads routed
 * by channel, MIRROR only while the bank is armed for the channel's role,
 * low on SAFE; a session's drop to OFF by channel; a passed throttle
 * counted as its own port's throttle for the rail.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "link_pages_pass.h"
#include "out_bind.h"
#include "pass_decode.h"
#include "pass_page.h"
#include "power_page.h"
#include "prog_port.h"
#include "rsn9_pins.h"

static pass_page_t p;
static pass_dec_t  d;

static const pass_ctx_t SAFE = { false, 0u, 0u };

/** @brief S1 to S9's pairs: GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32. */
static const uint8_t PAIR[LINK_PA_CHANNELS] = { 2, 0, 1, 4, 3, 5, 6, 7, 8 };

static const outbind_roles_t *rsn9(void)
{
    return outbind_roles((uint16_t)OUTBIND_BOARD_RSN9);
}

static void init(void)
{
    pass_page_init(&p, true, 0u);
    CHECK(pass_page_outs(&p, rsn9()->out));
}

static uint8_t src(unsigned k, uint16_t v)
{
    return pass_page_write(&p, (uint8_t)LINK_PA_SOURCE(k), 1u, &v, &SAFE);
}

static uint16_t reg(unsigned r)
{
    uint16_t v = 0xDEADu;
    pass_page_read(&p, (uint8_t)r, 1u, &v);
    return v;
}

static uint16_t stat(unsigned r)
{
    uint16_t v = 0xDEADu;
    pass_stat_read(&p, (uint8_t)r, 1u, &v);
    return v;
}

TEST_CASE(the_table_puts_each_channel_on_its_own_pair)
{
    init();
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        CHECK_EQ(pass_page_pair(&p, k), PAIR[k]);
        CHECK_EQ(pass_page_out_pin(&p, k), rsn9_out_pin(k));
        /* The input the capture reads for channel k is the GPIO above its
         * output, the catalogue's RX IN<k+1>. */
        const uint8_t in = (uint8_t)(PASS_PIN0 + PASS_IN_BIT(PAIR[k]));
        CHECK_EQ(in, rsn9_in_pin(k));
        const outbind_board_t *bd = outbind_board((uint16_t)OUTBIND_BOARD_RSN9);
        const uint8_t i = outbind_index_of((uint16_t)OUTBIND_BOARD_RSN9, in);
        CHECK(i < bd->count);
        char name[8];
        (void)snprintf(name, sizeof name, "RX IN%u", k + 1u);
        CHECK(bd->pins[i].held_by != NULL
              && strcmp(bd->pins[i].held_by, name) == 0);
    }
    CHECK_EQ(pass_page_pair(&p, 9u), PASS_NO_PAIR);
    CHECK_EQ(pass_page_out_pin(&p, 9u), 0xFFu);
    CHECK_EQ(reg(LINK_PA_FLAGS), 0u);
    CHECK_EQ(src(0, LINK_PA_SRC_PASS), 0u);
}

TEST_CASE(board_3s_table_is_the_identity)
{
    pass_page_init(&p, true, 0u);
    CHECK(pass_page_outs(&p, outbind_roles((uint16_t)OUTBIND_BOARD_RSN)->out));
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        CHECK_EQ(pass_page_pair(&p, k), k);
        CHECK_EQ(pass_page_out_pin(&p, k), 16u + 2u * k);
    }
}

TEST_CASE(a_table_that_is_no_permutation_refuses_pass_through)
{
    static const uint8_t bad[4][LINK_PA_CHANNELS] = {
        { 20, 16, 18, 24, 22, 26, 28, 30, 31 },   /* an input pin       */
        { 20, 16, 18, 24, 22, 26, 28, 30, 14 },   /* below the capture  */
        { 20, 16, 18, 24, 22, 26, 28, 30, 34 },   /* past it            */
        { 20, 16, 18, 24, 22, 26, 28, 30, 20 },   /* S1's pair twice    */
    };
    for (unsigned t = 0; t < 4u; ++t) {
        pass_page_init(&p, true, 0u);
        CHECK(!pass_page_outs(&p, bad[t]));
        CHECK_EQ(reg(LINK_PA_FLAGS), LINK_PA_F_NO_CAPTURE);
        CHECK_EQ(src(0, LINK_PA_SRC_PASS), LINK_NACK_BAD_VALUE);
        CHECK_EQ(src(0, LINK_PA_SRC_OFF), 0u);
        /* The order stays board 3's: every pad a pair's. */
        CHECK_EQ(pass_page_pair(&p, 0u), 0u);
        pass_dec_init(&d, 0u);
        CHECK(pass_page_tick(&p, &d, 50u));
        CHECK_EQ(reg(LINK_PA_FLAGS) & LINK_PA_F_NO_CAPTURE,
                 LINK_PA_F_NO_CAPTURE);
    }
}

/* Pair j pulsing (1000 + 10j)us on its input and 3us more on its output,
 * 3 frames of 20ms; pair 6's input silent (lost), pair 7's input with a
 * 100us glitch. */
static void figures(void)
{
    pass_dec_init(&d, 0u);
    pass_dec_event(&d, 0u, 0u);
    for (unsigned f = 0; f < 3u; ++f) {
        const uint32_t t0 = 1000u + f * 20000u;
        uint32_t lvl = 0u;
        for (unsigned j = 0; j < PASS_CHANNELS; ++j) {
            if (j != 6u) {
                lvl |= 1u << PASS_IN_BIT(j);
            }
            lvl |= 1u << PASS_OUT_BIT(j);
        }
        pass_dec_event(&d, lvl, t0);
        for (unsigned j = 0; j < PASS_CHANNELS; ++j) {
            const uint32_t w = 1000u + 10u * j;
            lvl &= ~(1u << PASS_IN_BIT(j));
            pass_dec_event(&d, lvl, t0 + w);
            lvl &= ~(1u << PASS_OUT_BIT(j));
            pass_dec_event(&d, lvl, t0 + w + 3u);
        }
    }
    /* The glitch on pair 7's input. */
    pass_dec_event(&d, 1u << PASS_IN_BIT(7), 70000u);
    pass_dec_event(&d, 0u, 70100u);
}

TEST_CASE(each_channel_reads_its_own_pair)
{
    init();
    figures();
    CHECK(pass_page_tick(&p, &d, 50u));
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        const unsigned j = PAIR[k];
        if (j == 6u) {
            CHECK_EQ(reg(LINK_PA_IN_US(k)), 0u);
            CHECK_EQ(stat(LINK_PT_FRAMES(k)), 0u);
        } else {
            CHECK_EQ(reg(LINK_PA_IN_US(k)), 1000u + 10u * j);
            CHECK_EQ(stat(LINK_PT_PERIOD(k)), 20000u);
            CHECK_EQ(stat(LINK_PT_FRAMES(k)), 3u);
            CHECK_EQ(stat(LINK_PT_MISSED(k)), 0u);
        }
    }
    /* Pair 7, S8 (k 7), glitched. */
    CHECK_EQ(reg(LINK_PA_GLITCH), 1u << 7);
    CHECK_EQ(stat(LINK_PT_GLITCHES), 1u);
    /* At 120ms pair 6, S7, has had no pulse for 100ms: lost; the others'
     * last pulse was at 41ms. */
    pass_dec_now(&d, 120000u);
    CHECK(pass_page_tick(&p, &d, 100u));
    CHECK_EQ(reg(LINK_PA_LOST), 1u << 6);
    CHECK_EQ(reg(LINK_PA_IN_US(6)), 0u);
    CHECK_EQ(reg(LINK_PA_IN_US(0)), 1020u);
}

TEST_CASE(s1_reads_pair_2_and_not_pair_0)
{
    init();
    pass_dec_init(&d, 0u);
    pass_dec_event(&d, 0u, 0u);
    /* Pair 2 (GPIO 21 in, GPIO 20 out) 1200us; pair 0 (GPIO 17, 16)
     * 1800us. */
    for (unsigned f = 0; f < 3u; ++f) {
        const uint32_t t0 = 1000u + f * 20000u;
        const uint32_t a = (1u << PASS_IN_BIT(2)) | (1u << PASS_OUT_BIT(2));
        const uint32_t b = (1u << PASS_IN_BIT(0)) | (1u << PASS_OUT_BIT(0));
        pass_dec_event(&d, a | b, t0);
        pass_dec_event(&d, b, t0 + 1200u);
        pass_dec_event(&d, 0u, t0 + 1800u);
    }
    CHECK(pass_page_tick(&p, &d, 50u));
    CHECK_EQ(reg(LINK_PA_IN_US(0)), 1200u);   /* S1 */
    CHECK_EQ(reg(LINK_PA_OUT_US(0)), 1200u);
    CHECK_EQ(reg(LINK_PA_IN_US(1)), 1800u);   /* S2 */
    CHECK_EQ(reg(LINK_PA_IN_US(2)), 0u);      /* S3, pair 1: silent */
}

TEST_CASE(a_pin_held_elsewhere_is_judged_on_the_channels_own_output)
{
    init();
    outputs_t o;
    outputs_init(&o, 0u);
    /* A slot on S1, GPIO 20: channel 0 busy, not channel 2 (pair 2's
     * board 3 owner). */
    const out_slot_t pwm = { .driver = OUT_DRIVER_PWM, .first_channel = 0,
                             .channels = 1, .pin = 20u, .rate_hz = 50 };
    CHECK(outputs_configure(&o, 0, &pwm));
    CHECK_EQ(pass_page_busy(&p, &o, NULL, 0u), 1u << 0);
    /* GPIO 16 held elsewhere: S2, channel 1. */
    CHECK_EQ(pass_page_busy(&p, NULL, NULL, 1ull << 16), 1u << 1);
    /* GPIO 32: S9. */
    CHECK_EQ(pass_page_busy(&p, NULL, NULL, 1ull << 32), 1u << 8);
    const pass_ctx_t c = { false, pass_page_busy(&p, &o, NULL, 0u), 0u };
    uint16_t v = (uint16_t)LINK_PA_SRC_PASS;
    CHECK_EQ(pass_page_write(&p, (uint8_t)LINK_PA_SOURCE(0), 1u, &v, &c),
             LINK_NACK_BUSY);
    CHECK_EQ(pass_page_write(&p, (uint8_t)LINK_PA_SOURCE(2), 1u, &v, &c), 0u);
}

static unsigned pads[LINK_PA_CHANNELS];
enum { PAD_UNSET = 0, PAD_LOW = 1, PAD_MIRROR = 2 };

static void pad_set(void *ctx, unsigned k, bool mirror)
{
    (void)ctx;
    /* What iomcu_pass.c's pad() routes: the channel's pair. */
    pads[pass_page_pair(&p, k)] = mirror ? PAD_MIRROR : PAD_LOW;
}

TEST_CASE(pads_follow_the_channel_and_its_role)
{
    init();
    outputs_t o;
    outputs_init(&o, 0u);
    CHECK(outputs_set_role(&o, 0u, OUT_ROLE_SURFACE));
    CHECK(outputs_set_role(&o, 3u, OUT_ROLE_THROTTLE));
    CHECK_EQ(src(0, LINK_PA_SRC_PASS), 0u);   /* S1, pair 2 */
    CHECK_EQ(src(3, LINK_PA_SRC_PASS), 0u);   /* S4, pair 4 */
    CHECK_EQ(src(1, LINK_PA_SRC_OFF), 0u);    /* S2, pair 0 */
    memset(pads, 0, sizeof pads);
    /* SAFE: every held pad low. */
    CHECK_EQ(pass_page_route(&p, &o, pad_set, NULL), 0u);
    CHECK_EQ(pads[2], (unsigned)PAD_LOW);
    CHECK_EQ(pads[4], (unsigned)PAD_LOW);
    CHECK_EQ(pads[0], (unsigned)PAD_LOW);
    CHECK_EQ(pads[1], (unsigned)PAD_UNSET);   /* S3 on BENCH: untouched */
    /* Surfaces armed: S1's pad MIRROR's, S4 (a throttle) low. */
    outputs_arm_roles(&o, OUT_ROLE_BIT(OUT_ROLE_SURFACE), 0u);
    CHECK_EQ(pass_page_route(&p, &o, pad_set, NULL), 1u << 0);
    CHECK_EQ(pads[2], (unsigned)PAD_MIRROR);
    CHECK_EQ(pads[4], (unsigned)PAD_LOW);
    /* Both armed, then SAFE again: low from that route on. */
    outputs_arm_roles(&o, OUT_ROLES_ALL, 1u);
    CHECK_EQ(pass_page_route(&p, &o, pad_set, NULL), (1u << 0) | (1u << 3));
    CHECK_EQ(pads[4], (unsigned)PAD_MIRROR);
    outputs_arm_roles(&o, 0u, 2u);
    CHECK_EQ(pass_page_route(&p, &o, pad_set, NULL), 0u);
    CHECK_EQ(pads[2], (unsigned)PAD_LOW);
    CHECK_EQ(pads[4], (unsigned)PAD_LOW);
    /* A session drops S1: OFF, its pad still the page's and low. */
    CHECK_EQ(pass_page_force_off(&p, 1u << 0, 0u), 1u << 0);
    CHECK_EQ(reg(LINK_PA_SOURCE(0)), LINK_PA_SRC_OFF);
    CHECK_EQ(pass_page_active(&p), 1u << 3);
}

TEST_CASE(a_passed_throttle_is_its_own_ports_throttle)
{
    init();
    outputs_t o;
    outputs_init(&o, 0u);
    CHECK(outputs_set_role(&o, 3u, OUT_ROLE_THROTTLE));
    CHECK(outputs_set_role(&o, 0u, OUT_ROLE_SURFACE));
    CHECK_EQ(src(3, LINK_PA_SRC_PASS), 0u);   /* S4, GPIO 24 */
    CHECK_EQ(src(0, LINK_PA_SRC_PASS), 0u);   /* S1, GPIO 20 */
    outputs_set_passing(&o, pass_page_active(&p));
    /* Port 4 (bit 3) carries an ESC; S1's surface is no throttle. */
    CHECK_EQ(power_throttle(&o, NULL, rsn9()), 1u << 3);
}

/** @brief Board 4's start: every free channel PASS-THROUGH, a channel a
 *  kept slot or port holds stays BENCH, nothing without the capture, and a
 *  channel already off BENCH untouched.  The panel switches to BENCH
 *  again while SAFE; MIRROR passes nothing until an ARM. */
TEST_CASE(board_4_starts_in_pass_through_but_where_a_pin_is_held)
{
    init();
    CHECK_EQ(pass_page_default(&p, 0u), 0x01FFu);
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        CHECK_EQ(reg(LINK_PA_SOURCE(k)), LINK_PA_SRC_PASS);
    }
    CHECK_EQ(pass_page_active(&p), 0x01FFu);
    CHECK_EQ(pass_page_held(&p), 0x01FFu);
    CHECK_EQ(pass_page_mirror(&p, NULL), 0u);
    /* A second call changes nothing. */
    CHECK_EQ(pass_page_default(&p, 0u), 0u);
    /* Back to BENCH by a write while SAFE, one channel at a time. */
    CHECK_EQ(src(0, LINK_PA_SRC_BENCH), 0u);
    CHECK_EQ(reg(LINK_PA_SOURCE(0)), LINK_PA_SRC_BENCH);
    /* S1 and S9 held by kept slots: they stay BENCH. */
    init();
    CHECK_EQ(pass_page_default(&p, 0x0101u), 0x00FEu);
    CHECK_EQ(reg(LINK_PA_SOURCE(0)), LINK_PA_SRC_BENCH);
    CHECK_EQ(reg(LINK_PA_SOURCE(8)), LINK_PA_SRC_BENCH);
    CHECK_EQ(reg(LINK_PA_SOURCE(1)), LINK_PA_SRC_PASS);
    /* Every pin held: nothing changes. */
    init();
    CHECK_EQ(pass_page_default(&p, 0x01FFu), 0u);
    /* An OFF stays OFF. */
    init();
    CHECK_EQ(src(4, LINK_PA_SRC_OFF), 0u);
    CHECK_EQ(pass_page_default(&p, 0u), 0x01EFu);
    CHECK_EQ(reg(LINK_PA_SOURCE(4)), LINK_PA_SRC_OFF);
    /* Without the capture: BENCH everywhere. */
    pass_page_init(&p, false, 0u);
    CHECK_EQ(pass_page_default(&p, 0u), 0u);
    CHECK_EQ(reg(LINK_PA_SOURCE(3)), LINK_PA_SRC_BENCH);
}

int main(void)
{
    RUN(the_table_puts_each_channel_on_its_own_pair);
    RUN(board_3s_table_is_the_identity);
    RUN(a_table_that_is_no_permutation_refuses_pass_through);
    RUN(each_channel_reads_its_own_pair);
    RUN(s1_reads_pair_2_and_not_pair_0);
    RUN(a_pin_held_elsewhere_is_judged_on_the_channels_own_output);
    RUN(pads_follow_the_channel_and_its_role);
    RUN(a_passed_throttle_is_its_own_ports_throttle);
    RUN(board_4_starts_in_pass_through_but_where_a_pin_is_held);
    return test_summary("pass_page_rsn9");
}
