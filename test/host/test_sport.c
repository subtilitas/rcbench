/**
 * @file
 * @brief S.Port (protocols/sport): the poll, the answer and the two values.
 *
 * The frames with literal bytes follow the layout PX4's FrSky driver sends
 * (type, ID and value low byte first, check byte), with the check byte worked
 * out by hand, so the decoder is held to the description and not to
 * sport_answer().  The fixture is a made wire, not a recording.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "bus_capture.h"
#include "sport.h"

/* 23.28V: 10 + 10 + 02 + 18 + 09 = 43, FF - 43 = BC. */
static const uint8_t k_volt[] = { 0x10, 0x10, 0x02, 0x18, 0x09, 0, 0, 0xBC };
/* 36.0A: 10 + 00 + 02 + 68 + 01 = 7B, FF - 7B = 84. */
static const uint8_t k_amps[] = { 0x10, 0x00, 0x02, 0x68, 0x01, 0, 0, 0x84 };
/* No new value. */
static const uint8_t k_empty[] = { 0, 0, 0, 0, 0, 0, 0, 0xFF };

/* The first result that is not SPORT_MORE, with the byte it came at. */
static sport_result_t feed(const uint8_t *b, size_t n, sport_value_t *v,
                           size_t *at)
{
    sport_rx_t rx;

    sport_rx_start(&rx);
    for (size_t i = 0u; i < n; ++i) {
        const sport_result_t r = sport_rx_feed(&rx, b[i], v);

        if (r != SPORT_MORE) {
            if (at != NULL) {
                *at = i;
            }
            return r;
        }
    }
    return SPORT_MORE;
}

TEST_CASE(the_id_bytes_are_the_published_ones)
{
    /* IDs 0 to 27, from the table of physical IDs the README names. */
    static const uint8_t want[SPORT_IDS] = {
        0x00, 0xA1, 0x22, 0x83, 0xE4, 0x45, 0xC6, 0x67, 0x48, 0xE9,
        0x6A, 0xCB, 0xAC, 0x0D, 0x8E, 0x2F, 0xD0, 0x71, 0xF2, 0x53,
        0x34, 0x95, 0x16, 0xB7, 0x98, 0x39, 0xBA, 0x1B,
    };

    for (uint8_t i = 0u; i < SPORT_IDS; ++i) {
        uint8_t byte = 0xEEu;
        uint8_t back = 0xEEu;
        uint8_t poll[SPORT_POLL_BYTES];

        CHECK(sport_id_byte(i, &byte));
        CHECK_EQ(byte, want[i]);
        CHECK(sport_id_of(byte, &back));
        CHECK_EQ(back, i);
        CHECK(sport_poll(i, poll));
        CHECK_EQ(poll[0], 0x7Eu);
        CHECK_EQ(poll[1], want[i]);
    }
}

TEST_CASE(an_id_past_the_last_and_a_wrong_check_bit_are_refused)
{
    uint8_t v = 0x55u;
    uint8_t poll[SPORT_POLL_BYTES] = { 1u, 2u };
    unsigned good = 0u;

    CHECK(!sport_id_byte(SPORT_IDS, &v));
    CHECK(!sport_id_byte(0u, NULL));
    CHECK(!sport_poll(SPORT_IDS, poll));
    CHECK(!sport_poll(0u, NULL));
    CHECK(!sport_id_of(0x53u, NULL));
    CHECK_EQ(v, 0x55u);
    CHECK_EQ(poll[0], 1u);
    for (unsigned b = 0u; b < 256u; ++b) {
        good += sport_id_of((uint8_t)b, &v) ? 1u : 0u;
    }
    CHECK_EQ(good, SPORT_IDS);
}

TEST_CASE(a_voltage_a_current_and_an_empty_answer)
{
    sport_value_t v = { 0 };
    size_t at = 0u;
    uint16_t cv = 0u;
    int16_t ca = 0;

    CHECK_EQ(feed(k_volt, sizeof(k_volt), &v, &at), SPORT_VALUE);
    CHECK_EQ(at, 7u);
    CHECK_EQ(v.id, 0x0210u);
    CHECK(sport_voltage_cv(&v, &cv));
    CHECK_EQ(cv, 2328u);
    CHECK(!sport_current_ca(&v, &ca));

    CHECK_EQ(feed(k_amps, sizeof(k_amps), &v, NULL), SPORT_VALUE);
    CHECK_EQ(v.id, 0x0200u);
    CHECK(sport_current_ca(&v, &ca));
    CHECK_EQ(ca, 3600);
    CHECK(!sport_voltage_cv(&v, &cv));

    v.id = 0x1234u;
    CHECK_EQ(feed(k_empty, sizeof(k_empty), &v, NULL), SPORT_EMPTY);
    CHECK_EQ(v.id, 0x1234u);    /* an empty answer brings no value */
}

TEST_CASE(one_bit_flipped_anywhere_is_never_a_value)
{
    for (unsigned i = 0u; i < 64u; ++i) {
        uint8_t b[8];
        sport_value_t v = { 0 };

        memcpy(b, k_volt, sizeof(b));
        b[i / 8u] ^= (uint8_t)(1u << (i % 8u));
        const sport_result_t r = feed(b, sizeof(b), &v, NULL);

        CHECK(r == SPORT_BAD_SUM || r == SPORT_MORE || r == SPORT_BAD_FORM);
        CHECK_EQ(v.value, 0u);
    }
}

TEST_CASE(a_cut_frame_is_no_answer_at_every_length)
{
    sport_value_t v = { 0 };

    for (size_t n = 0u; n < sizeof(k_amps); ++n) {
        CHECK_EQ(feed(k_amps, n, &v, NULL), SPORT_MORE);
    }
    CHECK_EQ(v.value, 0u);
}

TEST_CASE(stuffed_bytes_at_both_ends_and_everywhere)
{
    uint8_t out[SPORT_ANSWER_MAX];
    sport_value_t v = { 0 };
    size_t n;

    /* Low byte of the ID, the first stuffed byte there can be. */
    n = sport_answer(SPORT_TYPE_VALUE, 0x007Eu, 0u, out);
    CHECK_EQ(n, 9u);
    CHECK_EQ(out[1], 0x7Du);
    CHECK_EQ(out[2], 0x5Eu);
    CHECK_EQ(feed(out, n, &v, NULL), SPORT_VALUE);
    CHECK_EQ(v.id, 0x007Eu);

    /* The check byte: 10 + 00 + 02 + 6F = 81, FF - 81 = 7E. */
    n = sport_answer(SPORT_TYPE_VALUE, 0x0200u, 0x6Fu, out);
    CHECK_EQ(n, 9u);
    CHECK_EQ(out[7], 0x7Du);
    CHECK_EQ(out[8], 0x5Eu);
    CHECK_EQ(feed(out, n, &v, NULL), SPORT_VALUE);
    CHECK_EQ(v.value, 0x6Fu);
    /* And as 7D. */
    n = sport_answer(SPORT_TYPE_VALUE, 0x0200u, 0x70u, out);
    CHECK_EQ(out[8], 0x5Du);
    CHECK_EQ(feed(out, n, &v, NULL), SPORT_VALUE);

    /* Every byte of the ID and the value. */
    n = sport_answer(SPORT_TYPE_VALUE, 0x7D7Eu, 0x7E7D7E7Du, out);
    CHECK(n >= 14u && n <= SPORT_ANSWER_MAX);
    CHECK_EQ(feed(out, n, &v, NULL), SPORT_VALUE);
    CHECK_EQ(v.id, 0x7D7Eu);
    CHECK_EQ(v.value, 0x7E7D7E7Du);
}

TEST_CASE(a_start_byte_or_a_broken_stuffing_ends_the_frame_once)
{
    static const uint8_t start[] = { 0x10, 0x00, 0x7E, 0x53, 0x10 };
    static const uint8_t stuff[] = { 0x10, 0x7D, 0x41, 0x00 };
    sport_value_t v;
    size_t at = 0u;
    sport_rx_t rx;

    CHECK_EQ(feed(start, sizeof(start), &v, &at), SPORT_BAD_FORM);
    CHECK_EQ(at, 2u);
    CHECK_EQ(feed(stuff, sizeof(stuff), &v, &at), SPORT_BAD_FORM);
    CHECK_EQ(at, 2u);

    /* Behind the end nothing counts, until the next start. */
    sport_rx_start(&rx);
    for (unsigned i = 0u; i < 8u; ++i) {
        (void)sport_rx_feed(&rx, k_volt[i], &v);
    }
    for (unsigned i = 0u; i < 8u; ++i) {
        CHECK_EQ(sport_rx_feed(&rx, k_amps[i], &v), SPORT_MORE);
    }
    CHECK_EQ(v.id, 0x0210u);
}

TEST_CASE(another_type_with_a_right_check_byte_is_named_other)
{
    uint8_t out[SPORT_ANSWER_MAX];
    sport_value_t v = { 0 };
    const size_t n = sport_answer(0x32u, 0x0200u, 5u, out);

    CHECK_EQ(feed(out, n, &v, NULL), SPORT_OTHER);
    CHECK_EQ(v.value, 0u);
}

TEST_CASE(the_ranges_of_current_and_voltage)
{
    sport_value_t v = { 0x020Fu, 3276u };
    int16_t ca = 0;
    uint16_t cv = 0u;

    CHECK(sport_current_ca(&v, &ca));
    CHECK_EQ(ca, 32760);
    v.value = 3277u;
    CHECK(!sport_current_ca(&v, &ca));
    v.value = (uint32_t)-5;             /* -0.5A: a charging pack */
    CHECK(sport_current_ca(&v, &ca));
    CHECK_EQ(ca, -50);
    v.value = (uint32_t)-3277;
    CHECK(!sport_current_ca(&v, &ca));
    v.value = 0x80000000u;
    CHECK(!sport_current_ca(&v, &ca));
    CHECK_EQ(ca, -50);

    v.id = 0x021Fu;
    v.value = 65535u;
    CHECK(sport_voltage_cv(&v, &cv));
    CHECK_EQ(cv, 65535u);
    v.value = 65536u;
    CHECK(!sport_voltage_cv(&v, &cv));

    CHECK_EQ(sport_kind(0x01FFu), SPORT_KIND_OTHER);
    CHECK_EQ(sport_kind(0x0200u), SPORT_KIND_CURRENT);
    CHECK_EQ(sport_kind(0x0220u), SPORT_KIND_OTHER);
}

TEST_CASE(null_arguments_are_taken)
{
    sport_rx_t rx;
    sport_value_t v = { 0x0200u, 1u };
    int16_t ca;
    uint16_t cv;

    sport_rx_start(NULL);
    sport_rx_start(&rx);
    CHECK_EQ(sport_rx_feed(NULL, 0u, &v), SPORT_MORE);
    CHECK_EQ(sport_rx_feed(&rx, 0u, NULL), SPORT_MORE);
    CHECK(!sport_current_ca(NULL, &ca));
    CHECK(!sport_current_ca(&v, NULL));
    CHECK(!sport_voltage_cv(NULL, &cv));
    v.id = 0x0210u;
    CHECK(!sport_voltage_cv(&v, NULL));
}

TEST_CASE(the_made_wire_reads_as_two_values_and_an_empty_answer)
{
    sport_rx_t rx = { .over = true };
    sport_value_t v[2] = { { 0u, 0u }, { 0u, 0u } };
    sport_value_t one = { 0u, 0u };
    unsigned values = 0u;
    unsigned empty = 0u;
    unsigned polls = 0u;

    CHECK(bus_capture_read(FIXTURE_DIR "/bustel_sport_made.txt"));
    for (unsigned i = 0u; i < g_cap_n; ++i) {
        uint8_t id;

        CHECK(!g_cap[i].framing && !g_cap[i].parity);
        if (g_cap[i].value == SPORT_START && i + 1u < g_cap_n) {
            CHECK(sport_id_of((uint8_t)g_cap[i + 1u].value, &id));
            CHECK_EQ(id, 19u);
            ++polls;
            ++i;
            sport_rx_start(&rx);
            continue;
        }
        const sport_result_t r = sport_rx_feed(&rx, (uint8_t)g_cap[i].value,
                                               &one);

        CHECK(r == SPORT_MORE || r == SPORT_VALUE || r == SPORT_EMPTY);
        if (r == SPORT_VALUE && values < 2u) {
            v[values++] = one;
        }
        empty += r == SPORT_EMPTY ? 1u : 0u;
    }
    CHECK_EQ(polls, 3u);
    CHECK_EQ(values, 2u);
    CHECK_EQ(empty, 1u);
    CHECK_EQ(v[0].value, 2328u);
    CHECK_EQ(v[1].value, 360u);
}

int main(void)
{
    RUN(the_id_bytes_are_the_published_ones);
    RUN(an_id_past_the_last_and_a_wrong_check_bit_are_refused);
    RUN(a_voltage_a_current_and_an_empty_answer);
    RUN(one_bit_flipped_anywhere_is_never_a_value);
    RUN(a_cut_frame_is_no_answer_at_every_length);
    RUN(stuffed_bytes_at_both_ends_and_everywhere);
    RUN(a_start_byte_or_a_broken_stuffing_ends_the_frame_once);
    RUN(another_type_with_a_right_check_byte_is_named_other);
    RUN(the_ranges_of_current_and_voltage);
    RUN(null_arguments_are_taken);
    RUN(the_made_wire_reads_as_two_values_and_an_empty_answer);
    return test_summary("sport");
}
