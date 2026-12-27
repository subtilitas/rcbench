/**
 * @file
 * @brief The display node's 8 TMP1075s (firmware/node/main/sensor/node_temp.c),
 *         over the modelled bus of fake_ina.h.
 *
 * The failures this is about: a tile fed by the wrong address, a part
 * that is no TMP1075 read for temperature, a sensor dropped at its first
 * failed read or kept past three, a lost sensor never found again, a
 * write to a sensor, and MAX taken from a sensor without a reading.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "fake_ina.h"
#include "node_temp.h"
#include "rcnode.h"

static fake_bus_t  fb;
static sense_bus_t bus;
static nt_t        t;

/** @brief Each sensor once: NT_N steps. */
static void round_once(void)
{
    for (int k = 0; k < NT_N; ++k) {
        (void)nt_step(&t);
    }
}

TEST_CASE(the_tiles_take_0x48_to_0x4f_in_the_mockups_order)
{
    static const char *const names[NT_N] = { "IN+", "IN-", "OUT+", "OUT-",
                                             "SHUNT", "FET", "BAND", "BUCK" };
    for (int k = 0; k < NT_N; ++k) {
        CHECK_EQ(nt_addr(k), 0x48 + k);
        CHECK_STR_EQ(nt_name(RCNODE_LANG_EN, k), names[k]);
    }
    CHECK_EQ(nt_addr(-1), 0u);
    CHECK_EQ(nt_addr(NT_N), 0u);
    CHECK_STR_EQ(nt_name(RCNODE_LANG_EN, NT_N), "");
    /* 55 ticks of 1130µs: each sensor every 8 x 62.15ms = 497.2ms. */
    CHECK_EQ(NT_EVERY_TICKS * 1130u * NT_N, 497200u);
}

TEST_CASE(a_sensor_is_checked_by_dieid_then_read_one_a_step)
{
    fake_bus_init(&fb, &bus);
    fake_part_t *p[NT_N];
    for (int k = 0; k < NT_N; ++k) {
        p[k] = fake_add(&fb, FAKE_TMP1075, (uint8_t)(0x48 + k), 0.0);
        p[k]->reg[TMP1075_TEMP] = (uint16_t)((24 + k) << 8);
    }
    p[0]->reg[TMP1075_DIEID] = 0x8583u;      /* an ADS1115 at 0x48, say */
    nt_init(&t, &bus);
    for (int k = 0; k < NT_N; ++k) {
        const unsigned before = fb.transactions;
        CHECK_EQ(nt_step(&t), k);
        CHECK_EQ(fb.transactions - before, 1u);
    }
    for (int k = 0; k < NT_N; ++k) {
        CHECK_EQ(p[k]->reads[TMP1075_DIEID], 1u);
        CHECK(!t.s[k].ok);
    }
    round_once();
    CHECK(!t.s[0].ok);
    CHECK_EQ(p[0]->reads[TMP1075_TEMP], 0u);
    CHECK_EQ(p[0]->reads[TMP1075_DIEID], 2u);
    for (int k = 1; k < NT_N; ++k) {
        CHECK(t.s[k].ok);
        CHECK_EQ(t.s[k].mdeg, (24 + k) * 1000);
    }
    int32_t m = 0;
    CHECK(nt_max(&t, &m));
    CHECK_EQ(m, 31000);
    for (int k = 0; k < NT_N; ++k) {
        for (int r = 0; r < 256; ++r) {
            CHECK_EQ(p[k]->writes[r], 0u);
        }
    }
    CHECK_EQ(bus.errors, 0u);
}

TEST_CASE(a_sensor_holds_through_two_failed_reads_and_is_lost_at_three)
{
    fake_bus_init(&fb, &bus);
    fake_part_t *p = fake_add(&fb, FAKE_TMP1075, 0x4Cu, 0.0);
    p->reg[TMP1075_TEMP] = 0x3200u;          /* 50C */
    nt_init(&t, &bus);
    round_once();
    round_once();
    CHECK(t.s[4].ok);
    CHECK_EQ(t.s[4].mdeg, 50000);
    p->present = false;
    round_once();
    CHECK(t.s[4].ok);
    round_once();
    CHECK(t.s[4].ok);
    CHECK_EQ(t.s[4].mdeg, 50000);
    round_once();
    CHECK(!t.s[4].ok);
    int32_t m = 0;
    CHECK(!nt_max(&t, &m));
    /* Back: DIEID first, then the reading. */
    p->present = true;
    p->reg[TMP1075_TEMP] = 0x1900u;
    const unsigned die = p->reads[TMP1075_DIEID];
    round_once();
    CHECK_EQ(p->reads[TMP1075_DIEID], die + 1u);
    CHECK(!t.s[4].ok);
    round_once();
    CHECK(t.s[4].ok);
    CHECK_EQ(t.s[4].mdeg, 25000);
    /* No sensor at all: every tile "--", no bus error. */
    fake_bus_init(&fb, &bus);
    nt_init(&t, &bus);
    for (int i = 0; i < 10; ++i) {
        round_once();
    }
    CHECK(!nt_max(&t, &m));
    CHECK_EQ(bus.errors, 0u);
    CHECK_EQ(nt_step(NULL), -1);
}

TEST_CASE(a_stuck_bus_sends_nothing_and_ages_the_readings_to_lost)
{
    fake_bus_init(&fb, &bus);
    fake_part_t *p = fake_add(&fb, FAKE_TMP1075, 0x48u, 0.0);
    p->reg[TMP1075_TEMP] = 0x3200u;          /* 50C */
    nt_init(&t, &bus);
    round_once();
    round_once();
    CHECK(t.s[0].ok);
    bus.stuck = true;
    bus.trial = false;
    const unsigned before = fb.transactions;
    /* Each step still names its tile, so the screen gets its state. */
    CHECK_EQ(nt_step(&t), 0);
    for (int k = 1; k < NT_N; ++k) {
        CHECK_EQ(nt_step(&t), k);
    }
    CHECK(t.s[0].ok);                        /* 1 missed read */
    round_once();
    CHECK(t.s[0].ok);                        /* 2 */
    round_once();
    CHECK(!t.s[0].ok);                       /* 3: lost, 1.5s */
    int32_t m = 0;
    CHECK(!nt_max(&t, &m));
    CHECK_EQ(fb.transactions, before);
}

int main(void)
{
    RUN(the_tiles_take_0x48_to_0x4f_in_the_mockups_order);
    RUN(a_sensor_is_checked_by_dieid_then_read_one_a_step);
    RUN(a_sensor_holds_through_two_failed_reads_and_is_lost_at_three);
    RUN(a_stuck_bus_sends_nothing_and_ages_the_readings_to_lost);
    return test_summary("node_temp");
}
