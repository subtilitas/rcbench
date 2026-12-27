/**
 * @file
 * @brief The POWER page's values in words (shared/link/link_pw_names.c):
 *        board 4's REASON names and board 3's TRIPPED words.
 *
 * The failures this is about: a REASON that names the wrong failure, a
 * value past the table read out of bounds, a name too long for the
 * screens, and TRIPPED words that drop a bit or overrun a small buffer.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_power.h"
#include "link_pw_names.h"

TEST_CASE(every_reason_has_its_name_and_the_unknown_is_a_question_mark)
{
    static const char *const k_want[LINK_PW_REASON_COUNT] = {
        "NONE", "VIN LOW", "INA SETUP", "F7 STEP0", "NO HEARTBEAT", "CRIT",
        "NO ACK", "CONV WRITE", "REF MISMATCH", "RAIL HIGH", "RAIL NOT UP",
        "F7 GATE", "F7 DISCHARGE", "F8 HEARTBEAT", "F9A LOAD", "F9B GATE",
        "F9B DISCHARGE", "INA CLEAR", "CONV FAULT", "GATE BLOCK",
        "PORT SWITCHES NOT FITTED", "EN REFUSED", "PORT SHORT", "TEST RUNNING",
        "PORT NOT FOUND", "PORT STILL LIVE", "INA LOST",
    };
    for (unsigned r = 0; r < LINK_PW_REASON_COUNT; ++r) {
        CHECK_STR_EQ(link_pw_reason_name(r), k_want[r]);
        CHECK(strlen(link_pw_reason_name(r)) <= LINK_PW_REASON_NAME_MAX);
    }
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_CRIT), "CRIT");
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_NO_SWITCHES), "PORT SWITCHES NOT FITTED");
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_PORT_SHORT), "PORT SHORT");
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_PORT_MISSING), "PORT NOT FOUND");
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_PORT_LIVE), "PORT STILL LIVE");
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_INA_LOST), "INA LOST");
    CHECK_STR_EQ(link_pw_reason_name(LINK_PW_REASON_COUNT), "?");
    CHECK_STR_EQ(link_pw_reason_name(0xFFFFu), "?");
}

TEST_CASE(each_trip_bit_has_its_words_in_order)
{
    char b[64];
    CHECK_EQ(link_pw_trip_text(0u, b, sizeof b), 0u);
    CHECK_STR_EQ(b, "");
    (void)link_pw_trip_text(LINK_PW_TRIP_CF(2), b, sizeof b);
    CHECK_STR_EQ(b, "OVERCURRENT S3");
    (void)link_pw_trip_text(LINK_PW_TRIP_CF(8), b, sizeof b);
    CHECK_STR_EQ(b, "OVERCURRENT S9");
    (void)link_pw_trip_text((uint16_t)(LINK_PW_TRIP_CF(0) | LINK_PW_TRIP_CF(5)), b, sizeof b);
    CHECK_STR_EQ(b, "OVERCURRENT S1+");
    (void)link_pw_trip_text(LINK_PW_TRIP_CRIT_N, b, sizeof b);
    CHECK_STR_EQ(b, "CRIT ALERT");
    (void)link_pw_trip_text(LINK_PW_TRIP_THERMAL, b, sizeof b);
    CHECK_STR_EQ(b, "SWITCH THERMAL");
    (void)link_pw_trip_text(LINK_PW_TRIP_LIMIT, b, sizeof b);
    CHECK_STR_EQ(b, "SENSE LIMIT");
    (void)link_pw_trip_text(LINK_PW_TRIP_RAIL, b, sizeof b);
    CHECK_STR_EQ(b, "RAIL STOPPED");
    const size_t n = link_pw_trip_text((uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_CRIT_N
                                                  | LINK_PW_TRIP_THERMAL),
                                       b, sizeof b);
    CHECK_STR_EQ(b, "OVERCURRENT S4, CRIT ALERT, SWITCH THERMAL");
    CHECK_EQ(n, strlen(b));
    /* Bits the page does not define say nothing. */
    (void)link_pw_trip_text(0xE000u, b, sizeof b);
    CHECK_STR_EQ(b, "");
}

TEST_CASE(the_trip_words_are_cut_at_a_small_buffer)
{
    char b[12];
    memset(b, 'x', sizeof b);
    const size_t n = link_pw_trip_text((uint16_t)(LINK_PW_TRIP_CF(0) | LINK_PW_TRIP_LIMIT
                                                  | LINK_PW_TRIP_RAIL),
                                       b, sizeof b);
    CHECK_EQ(n, sizeof b - 1u);
    CHECK_EQ(b[sizeof b - 1u], '\0');
    CHECK_EQ(strncmp(b, "OVERCURREN", 10), 0);
    char one[1] = { 'x' };
    CHECK_EQ(link_pw_trip_text(LINK_PW_TRIP_RAIL, one, sizeof one), 0u);
    CHECK_EQ(one[0], '\0');
    CHECK_EQ(link_pw_trip_text(LINK_PW_TRIP_RAIL, NULL, 8u), 0u);
}

int main(void)
{
    RUN(every_reason_has_its_name_and_the_unknown_is_a_question_mark);
    RUN(each_trip_bit_has_its_words_in_order);
    RUN(the_trip_words_are_cut_at_a_small_buffer);
    return test_summary("link_pw_names");
}
