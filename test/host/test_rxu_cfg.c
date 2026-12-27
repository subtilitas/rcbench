/**
 * @file
 * @brief The line formats of the receiver line and the divider that reads them
 *         (protocols/rxuart/rxu_cfg.c): each bus's baud and character format,
 *         the character time, the gap that ends a burst, the divider at 150MHz
 *         for every bus, and the refusals at the limits of the divider.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rxu_cfg.h"

TEST_CASE(each_bus_has_its_line_format)
{
    const rxu_cfg_t *s = rxu_cfg_get(RXU_BUS_SBUS);
    const rxu_cfg_t *i = rxu_cfg_get(RXU_BUS_IBUS);
    const rxu_cfg_t *c = rxu_cfg_get(RXU_BUS_CRSF);

    CHECK(s != NULL && i != NULL && c != NULL);
    /* S.BUS: 100000 baud, 8 data bits, even parity, 2 stop bits, inverted,
     * with the pull-down. */
    CHECK_EQ(s->baud, 100000u);
    CHECK(s->even && s->invert && !s->pull_up);
    CHECK_EQ(s->char_bits, 12u);
    /* The others: 8N1, not inverted, the pull-up. */
    for (unsigned b = RXU_BUS_IBUS; b < (unsigned)RXU_BUS_PPM; ++b) {
        const rxu_cfg_t *x = rxu_cfg_get(b);

        CHECK(x != NULL);
        CHECK(!x->even && !x->invert && x->pull_up && !x->edge);
        CHECK_EQ(x->char_bits, 10u);
    }
    CHECK(!s->edge);
    CHECK_EQ(i->baud, 115200u);
    CHECK_EQ(rxu_cfg_get(RXU_BUS_SUMD)->baud, 115200u);
    CHECK_EQ(c->baud, 416666u);
    CHECK_EQ(rxu_cfg_get(RXU_BUS_SRXL2)->baud, 115200u);
    CHECK_EQ(rxu_cfg_get(RXU_BUS_EXBUS)->baud, 125000u);
    CHECK_EQ(rxu_cfg_get(RXU_BUS_EXBUS_FAST)->baud, 250000u);
}

TEST_CASE(the_ppm_bus_is_an_edge_bus_with_a_pull_up_and_no_baud)
{
    const rxu_cfg_t *p = rxu_cfg_get(RXU_BUS_PPM);

    CHECK_EQ((unsigned)RXU_BUS_PPM, 7u);
    CHECK_EQ((unsigned)RXU_BUS_COUNT, 8u);
    CHECK(p != NULL);
    CHECK(p->edge && p->pull_up && !p->invert && !p->even);
    CHECK_EQ(p->baud, 0u);
    CHECK_EQ(p->char_bits, 0u);
    /* No character time, a fixed gap: a burst is one PPM frame, whose edges
     * are 2200us apart at most and whose sync slot is 2700us or more. */
    CHECK_EQ(rxu_char_us(p), 0u);
    CHECK_EQ(rxu_gap_us(p), RXU_EDGE_GAP_US);
    CHECK_EQ(RXU_EDGE_GAP_US, 2400u);
    /* No baud: no divider. */
    {
        rxu_clock_t c;

        CHECK(!rxu_clock(150000000u, p->baud, &c));
    }
}

TEST_CASE(a_bus_past_the_table_has_no_format)
{
    CHECK(rxu_cfg_get(RXU_BUS_COUNT) == NULL);
    CHECK(rxu_cfg_get(0xFFFFFFFFu) == NULL);
    CHECK_EQ(rxu_char_us(NULL), 0u);
    CHECK_EQ(rxu_gap_us(NULL), 0u);
}

TEST_CASE(the_character_time_and_the_gap)
{
    /* 12 bits at 100000 baud: 120us, the figure protocols/sbus states. */
    CHECK_EQ(rxu_char_us(rxu_cfg_get(RXU_BUS_SBUS)), 120u);
    CHECK_EQ(rxu_gap_us(rxu_cfg_get(RXU_BUS_SBUS)), 480u);
    /* 10 bits at 115200 baud: 86.8us, rounded up. */
    CHECK_EQ(rxu_char_us(rxu_cfg_get(RXU_BUS_IBUS)), 87u);
    CHECK_EQ(rxu_gap_us(rxu_cfg_get(RXU_BUS_IBUS)), 348u);
    /* 10 bits at 416666 baud: 24.00004us, rounded up. */
    CHECK_EQ(rxu_char_us(rxu_cfg_get(RXU_BUS_CRSF)), 25u);
    CHECK_EQ(rxu_char_us(rxu_cfg_get(RXU_BUS_EXBUS)), 80u);
    CHECK_EQ(rxu_char_us(rxu_cfg_get(RXU_BUS_EXBUS_FAST)), 40u);
}

TEST_CASE(the_divider_at_150mhz_for_each_bus)
{
    rxu_clock_t c;
    /* The divider times 256 at 16 cycles a bit, and the figure in words. */
    const struct {
        unsigned bus;
        uint32_t div256;
    } want[] = {
        { RXU_BUS_SBUS, 24000u },        /* 93.75 */
        { RXU_BUS_IBUS, 20833u },        /* 81.379 */
        { RXU_BUS_CRSF, 5760u },         /* 22.5 */
        { RXU_BUS_EXBUS, 19200u },       /* 75 */
        { RXU_BUS_EXBUS_FAST, 9600u },   /* 37.5 */
    };

    for (unsigned i = 0; i < sizeof(want) / sizeof(want[0]); ++i) {
        CHECK(rxu_clock(150000000u, rxu_cfg_get(want[i].bus)->baud, &c));
        CHECK_EQ(c.div256, want[i].div256);
        CHECK_EQ(c.sys_hz, 150000000u);
        CHECK(c.err_ppm <= RXU_MAX_ERROR_PPM);
        CHECK(c.div256 >= RXU_MIN_DIV * 256u);
    }
    CHECK(rxu_clock(150000000u, 100000u, &c));
    CHECK_EQ(c.err_ppm, 0u);
    CHECK_EQ(rxu_bit_ns(&c), 10000u);
    /* 115200 baud: 8680ns, the divider 16ppm off. */
    CHECK(rxu_clock(150000000u, 115200u, &c));
    CHECK_EQ(rxu_bit_ns(&c), 8680u);
    CHECK_EQ(c.err_ppm, 16u);
    CHECK(rxu_clock(150000000u, 416666u, &c));
    CHECK_EQ(rxu_bit_ns(&c), 2400u);
}

TEST_CASE(the_divider_at_its_limits)
{
    rxu_clock_t c;
    rxu_clock_t kept = { 1u, 2u, 3u, 4u };

    /* 4 x 16 cycles x 115200 baud: the least divider, no error. */
    CHECK(rxu_clock(7372800u, 115200u, &c));
    CHECK_EQ(c.div256, 1024u);
    CHECK_EQ(c.err_ppm, 0u);
    /* A little less is a divider under 4, and the output is left alone. */
    CHECK(!rxu_clock(7369000u, 115200u, &kept));
    CHECK_EQ(kept.div256, 3u);
    /* The top of the clock's type. */
    CHECK(rxu_clock(0xFFFFFFFFu, 115200u, &c));
    CHECK(c.err_ppm <= RXU_MAX_ERROR_PPM);
    CHECK_NEAR((double)rxu_bit_ns(&c), 1e9 / 115200.0, 1.0);
    /* Arguments. */
    CHECK(!rxu_clock(0u, 115200u, &c));
    CHECK(!rxu_clock(150000000u, 0u, &c));
    CHECK(!rxu_clock(150000000u, 115200u, NULL));
    CHECK_EQ(rxu_bit_ns(NULL), 0u);
    kept.sys_hz = 0u;
    CHECK_EQ(rxu_bit_ns(&kept), 0u);
    /* A baud too high for any divider. */
    CHECK(!rxu_clock(150000000u, 3000000u, &c));
}

int main(void)
{
    RUN(each_bus_has_its_line_format);
    RUN(the_ppm_bus_is_an_edge_bus_with_a_pull_up_and_no_baud);
    RUN(a_bus_past_the_table_has_no_format);
    RUN(the_character_time_and_the_gap);
    RUN(the_divider_at_150mhz_for_each_bus);
    RUN(the_divider_at_its_limits);
    return test_summary("rxu_cfg");
}
