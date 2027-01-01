/**
 * @file
 * @brief The band's word for a bench without pulses (ui_band.c): SICHER in
 *        German only while everything is off as read, else SIGNAL AUS, and
 *        SAFE in English in both cases.
 *
 * Under test: each supply on, silent and never read; no link; a fault; a
 * held port and a servo MOVE SERVO moves; the servo node's rail and ports,
 * and a node that stops answering; and the box behind each word.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "band_supply_src.h"
#include "link_pages_status.h"
#include "srv_node.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "../../shared/ui/frame/ui_band_test.h"
#include "../../shared/ui/supply/band_supply_src_test.h"

/** @brief One output on at @p mv. */
static band_supply_t on_at(uint16_t mv, bool nominal)
{
    const band_supply_t s = { .state = BAND_SUPPLY_ON, .nominal = nominal,
                              .mv = mv, .has_mv = true };
    return s;
}

/** @brief A node bound and linked, its INFO read, a frame at 1000ms.
 *  @param c Receives it. */
static void node_linked(srv_node_t *c)
{
    memset(c, 0, sizeof(*c));
    c->core.en = true;
    c->core.radio = IMU_RADIO_READY;
    c->core.b.bound = true;
    c->core.b.st = BLEU_ST_UP;
    c->core.info_read = true;
    c->info_proto = RCNODE_PROTO;
    c->info_role = RCNODE_ROLE_SERVO;
    c->info_ok = c->linked = c->have_frame = true;
    c->frame_ms = 1000u;
}

/** @brief A bench whose every part is off as read. */
static ui_bench_status_t all_off(void)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.mode = ui_band_mode(true);
    for (int i = 0; i < (int)BAND_SUPPLY_COUNT; ++i) {
        st.supply[i].off_read = true;
    }
    return st;
}

/** @brief The arm chip reads SAFE in English and @p de in German, and its box
 *         ends with the text @p box. */
static void chip_reads(const ui_bench_status_t *st, const char *en,
                       const char *de, ui_text_id_t box)
{
    char b[48];
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(ui_band_chip_text(st, UI_BAND_CHIP_ARMED, b, sizeof(b)), en);
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_band_chip_text(st, UI_BAND_CHIP_ARMED, b, sizeof(b)), de);
    const char *last = NULL;
    for (int i = 0; ui_band_help_line(st, UI_BAND_CHIP_ARMED, i) != NULL; ++i) {
        last = ui_band_help_line(st, UI_BAND_CHIP_ARMED, i);
    }
    CHECK(last != NULL && strcmp(last, ui_tr(box)) == 0);
    ui_text_set_language(UI_LANG_EN);
}

/* SICHER promises that nothing is on: it stands only while the bench reads
 * every part as off.  One part that is on, silent or not read takes it. */
TEST_CASE(the_german_band_says_sicher_only_with_everything_off_as_read)
{
    ui_bench_status_t st = all_off();
    CHECK(ui_band_all_off(&st));
    chip_reads(&st, "SAFE", "SICHER", TX_BH_SAFE);

    for (int i = 0; i < (int)BAND_SUPPLY_COUNT; ++i) {
        st = all_off();                                  /* the supply on */
        st.supply[i] = on_at(6000u, false);
        CHECK(!ui_band_all_off(&st));
        chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
        st = all_off();                                  /* it went silent */
        st.supply[i] = (band_supply_t){ .state = BAND_SUPPLY_UNKNOWN };
        CHECK(!ui_band_all_off(&st));
        chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
        st = all_off();                                  /* never read */
        st.supply[i].off_read = false;
        CHECK(!ui_band_all_off(&st));
        chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
    }
    st = all_off();                                      /* no link */
    st.link_up = false;
    chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
    st = all_off();                                      /* a fault */
    st.faults = (uint16_t)LINK_FAULT_STORE_OFF;
    chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
}

/* The states with a word of their own are not SICHER either, and their box
 * names a supply that may be on. */
TEST_CASE(a_held_port_a_moving_servo_and_the_node_are_not_sicher)
{
    static const uint8_t k_node[] = { UI_NODE_CONFIRM, UI_NODE_ARMED,
                                      UI_NODE_LOST, UI_NODE_RAIL,
                                      UI_NODE_PORT };
    ui_bench_status_t st = all_off();
    for (size_t i = 0; i < sizeof(k_node); ++i) {
        st.node = k_node[i];
        CHECK(!ui_band_all_off(&st));
    }
    static const struct { uint8_t node; ui_text_id_t word; } k_box[] = {
        { UI_NODE_RAIL, TX_BAND_NODE_RAIL },        /* the rail on */
        { UI_NODE_CONFIRM, TX_BAND_CONFIRM_NODE },  /* its card waits */
        { UI_NODE_PORT, TX_BAND_NODE_PORT },        /* a port switched on */
    };
    for (size_t i = 0; i < sizeof(k_box) / sizeof(k_box[0]); ++i) {
        st = all_off();
        st.node = k_box[i].node;
        chip_reads(&st, ui_tr_in(UI_LANG_EN, k_box[i].word),
                   ui_tr_in(UI_LANG_DE, k_box[i].word), TX_BH_SIGNAL_OFF);
    }
    st = all_off();
    st.prog_port = UI_PROG_PORT_SOME;                /* a port held */
    CHECK(!ui_band_all_off(&st));
    chip_reads(&st, "SAFE PROG", "PROG BELEGT", TX_BH_SIGNAL_OFF);
    st = all_off();
    st.prog_moving = true;                           /* a servo moves */
    CHECK(!ui_band_all_off(&st));
    chip_reads(&st, "SAFE MOVE", "BEWEGUNG", TX_BH_SIGNAL_OFF);
    st = all_off();
    st.armed = true;
    CHECK(!ui_band_all_off(&st));
    st = all_off();
    st.stop_latched = true;
    CHECK(!ui_band_all_off(&st));
    CHECK(!ui_band_all_off(NULL));
}

/* A bound servo node that stops answering, its rail last read off: the
 * supply chip has nothing to show, and the band says SIGNAL AUS. */
TEST_CASE(a_servo_node_lost_with_its_rail_off_is_not_sicher)
{
    static srv_node_t c;
    band_supply_track_t t = { 0 };
    band_supply_in_t in;
    ui_bench_status_t st = all_off();

    memset(&c, 0, sizeof(c));
    band_supply_from_node(&c, false, 0u, 1000u, &in);
    band_supply_step(&t, &in, 1000u);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* no node bound */
    chip_reads(&st, "SAFE", "SICHER", TX_BH_SAFE);
    node_linked(&c);
    c.frame.flags = RCNODE_SF_IOMCU;
    band_supply_from_node(&c, false, 0u, 1000u, &in);
    band_supply_step(&t, &in, 1000u);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* answers, rail off */
    chip_reads(&st, "SAFE", "SICHER", TX_BH_SAFE);
    band_supply_from_node(&c, false, 0u, 1000u + SRV_STALE_MS, &in);
    band_supply_step(&t, &in, 1000u + SRV_STALE_MS);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* lost */
    CHECK(!band_supply_shown(st.supply));
    chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
    band_supply_from_node(&c, false, 0u, 1000u, &in);
    band_supply_step(&t, &in, 1100u + SRV_STALE_MS);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* back */
    chip_reads(&st, "SAFE", "SICHER", TX_BH_SAFE);
}

/* A radio scan, a C6 that failed or does not answer yet: with no servo node
 * bound nothing of one can be on, and the band keeps SICHER.  With one bound
 * its rail is not known. */
TEST_CASE(the_radio_takes_sicher_only_with_a_servo_node_bound)
{
    static srv_node_t c;
    static const struct { uint8_t radio; bool scan; srv_link_t link; } k[] = {
        { IMU_RADIO_READY, true, SRV_LINK_SCANNING },
        { IMU_RADIO_NO_LINK, false, SRV_LINK_C6_FAILED },
        { IMU_RADIO_NO_SYNC, false, SRV_LINK_NO_BT },
        { IMU_RADIO_STARTING, false, SRV_LINK_STARTING },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int bound = 0; bound < 2; ++bound) {
            band_supply_track_t t = { 0 };
            band_supply_in_t in;
            ui_bench_status_t st = all_off();
            memset(&c, 0, sizeof(c));
            c.core.en = true;
            c.core.radio = k[i].radio;
            c.core.b.scanning = k[i].scan;
            c.core.b.bound = bound != 0;
            CHECK_EQ(srv_node_link(&c, 1000u), k[i].link);
            band_supply_from_node(&c, false, 0u, 1000u, &in);
            band_supply_step(&t, &in, 1000u);
            st.supply[BAND_SUPPLY_NODE] = t.out;
            chip_reads(&st, "SAFE", bound != 0 ? "SIGNAL AUS" : "SICHER",
                       bound != 0 ? TX_BH_SIGNAL_OFF : TX_BH_SAFE);
        }
    }
}

int main(void)
{
    RUN(the_german_band_says_sicher_only_with_everything_off_as_read);
    RUN(a_held_port_a_moving_servo_and_the_node_are_not_sicher);
    RUN(a_servo_node_lost_with_its_rail_off_is_not_sicher);
    RUN(the_radio_takes_sicher_only_with_a_servo_node_bound);
    return test_summary("band_all_off");
}
