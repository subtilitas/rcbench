/**
 * @file
 * @brief The TMP1075's codec and its two reads (shared/sense/tmp1075.c),
 *         against a modelled part (fake_ina.h).
 *
 * The failures this is about: a sign lost below 0C, a step of 0.0625C read
 * as a whole degree, bits 3-0 taken for temperature, another part's DIEID
 * taken for a TMP1075, a NACK of a missing sensor counted as a bus error,
 * and a write to a part this code only reads.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "fake_ina.h"
#include "tmp1075.h"

TEST_CASE(the_codes_of_table_7_1_read_as_their_temperatures)
{
    CHECK_EQ(tmp1075_steps(0x7FF0u), 2047);
    CHECK_EQ(tmp1075_mdegc(0x7FF0u), 127938);   /* 127.9375C */
    CHECK_EQ(tmp1075_mdegc(0x6400u), 100000);
    CHECK_EQ(tmp1075_mdegc(0x1900u), 25000);
    CHECK_EQ(tmp1075_mdegc(0x0040u), 250);
    CHECK_EQ(tmp1075_mdegc(0x0010u), 63);       /* 0.0625C */
    CHECK_EQ(tmp1075_mdegc(0x0000u), 0);
    CHECK_EQ(tmp1075_steps(0xFFF0u), -1);
    CHECK_EQ(tmp1075_mdegc(0xFFF0u), -63);      /* -0.0625C */
    CHECK_EQ(tmp1075_mdegc(0xFFC0u), -250);
    CHECK_EQ(tmp1075_mdegc(0xE700u), -25000);
    CHECK_EQ(tmp1075_mdegc(0xC000u), -64000);
    CHECK_EQ(tmp1075_mdegc(0x8000u), -128000);
    /* Bits 3-0 read 0; set, they change nothing. */
    CHECK_EQ(tmp1075_mdegc(0x190Fu), 25000);
    CHECK_EQ(tmp1075_mdegc(0xFFFFu), -63);
}

TEST_CASE(only_dieid_7500h_is_a_tmp1075)
{
    CHECK(tmp1075_id_ok(0x7500u));
    CHECK(!tmp1075_id_ok(0x7501u));
    CHECK(!tmp1075_id_ok(0x0075u));
    CHECK(!tmp1075_id_ok(0x0000u));
    CHECK(!tmp1075_id_ok(0xFFFFu));
}

TEST_CASE(check_and_read_go_over_the_bus_and_write_nothing)
{
    fake_bus_t fb;
    sense_bus_t bus;
    fake_bus_init(&fb, &bus);
    fake_part_t *t = fake_add(&fb, FAKE_TMP1075, 0x4Cu, 0.0);
    t->reg[TMP1075_TEMP] = 0xE700u;
    fake_part_t *other = fake_add(&fb, FAKE_TMP1075, 0x48u, 0.0);
    other->reg[TMP1075_DIEID] = 0x8583u;
    bool is = false;
    CHECK_EQ(tmp1075_check(&bus, 0x4Cu, &is), SENSE_OK);
    CHECK(is);
    CHECK_EQ(tmp1075_check(&bus, 0x48u, &is), SENSE_OK);
    CHECK(!is);
    CHECK_EQ(tmp1075_check(&bus, 0x49u, &is), SENSE_NACK);
    CHECK(!is);
    CHECK_EQ(bus.errors, 0u);
    int32_t m = 0;
    CHECK_EQ(tmp1075_read(&bus, 0x4Cu, &m), SENSE_OK);
    CHECK_EQ(m, -25000);
    CHECK_EQ(tmp1075_read(&bus, 0x4Du, &m), SENSE_NACK);
    CHECK_EQ(m, -25000);
    CHECK_EQ(fb.bad_width, 0u);
    for (int r = 0; r < 256; ++r) {
        CHECK_EQ(t->writes[r], 0u);
    }
    CHECK_EQ(t->reg[TMP1075_CFGR], TMP1075_CFGR_RESET);
    /* A stuck bus sends nothing. */
    fb.fail_with = SENSE_TIMEOUT;
    fb.fail_count = SENSE_STUCK_TIMEOUTS;
    (void)tmp1075_read(&bus, 0x4Cu, &m);
    (void)tmp1075_read(&bus, 0x4Cu, &m);
    CHECK(bus.stuck);
    const unsigned before = fb.transactions;
    CHECK_EQ(tmp1075_read(&bus, 0x4Cu, &m), SENSE_STUCK);
    CHECK_EQ(fb.transactions, before);
    CHECK_EQ(tmp1075_check(NULL, 0x4Cu, &is), SENSE_NACK);
}

int main(void)
{
    RUN(the_codes_of_table_7_1_read_as_their_temperatures);
    RUN(only_dieid_7500h_is_a_tmp1075);
    RUN(check_and_read_go_over_the_bus_and_write_nothing);
    return test_summary("tmp1075");
}
