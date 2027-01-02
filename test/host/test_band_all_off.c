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
#include "link_pages_supply.h"
#include "out_bind.h"
#include "rcnode.h"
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

/** @brief A node bound and linked with board 4, its INFO read, a frame at
 *         1000ms.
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
    c->frame.board = (uint8_t)OUTBIND_BOARD_RSN9;
}

/** @brief A bench whose every part is off as read. */
static ui_bench_status_t all_off(void)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = st.iomcu_safe = true;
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
    st = all_off();         /* STATUS not read, or an ARM or DISARM waits */
    st.iomcu_safe = false;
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
    band_supply_step(&t, &in, 400u);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* no node bound */
    chip_reads(&st, "SAFE", "SICHER", TX_BH_SAFE);
    node_linked(&c);
    c.frame.flags = RCNODE_SF_IOMCU;
    band_supply_from_node(&c, false, 0u, 1000u, &in);
    band_supply_step(&t, &in, 1000u);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* bound: its first */
    chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
    band_supply_step(&t, &in, 1000u + BAND_SUPPLY_SETTLE_MS);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* answers, rail off */
    chip_reads(&st, "SAFE", "SICHER", TX_BH_SAFE);
    band_supply_from_node(&c, false, 0u, 1000u + SRV_STALE_MS, &in);
    band_supply_step(&t, &in, 1000u + SRV_STALE_MS);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* lost */
    CHECK(!band_supply_shown(st.supply));
    chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
    band_supply_from_node(&c, false, 0u, 1000u, &in);
    band_supply_step(&t, &in, 1100u + SRV_STALE_MS);
    st.supply[BAND_SUPPLY_NODE] = t.out;             /* its first frame */
    chip_reads(&st, "SAFE", "SIGNAL AUS", TX_BH_SIGNAL_OFF);
    band_supply_step(&t, &in, 1100u + SRV_STALE_MS + BAND_SUPPLY_SETTLE_MS);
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

/** @brief Whether the band says SICHER with one output's facts standing for
 *         1000ms and all else off.
 *  @param id The output.  @param in Its facts.  @return true for SICHER. */
static bool sicher_with(band_supply_id_t id, const band_supply_in_t *in)
{
    band_supply_track_t t = { 0 };
    ui_bench_status_t st = all_off();
    band_supply_step(&t, in, 1000u);
    band_supply_step(&t, in, 2000u);
    /* Through the word between the two tasks, as on the panel. */
    st.supply[id] = band_supply_unpack(band_supply_pack(&t.out));
    return ui_band_all_off(&st);
}

/** @brief The PD mini's page, enabled, read at 2000ms.
 *  @param l Receives it.  @param flags LINK_SP_* of FLAGS. */
static void pd_page(supply_link_t *l, uint16_t flags)
{
    supply_link_init(l);
    l->want.en = l->read_any = true;
    l->read_ms = l->sample_ms = 2000u;
    l->regs[LINK_SP_ENABLE] = 1u;
    l->regs[LINK_SP_FLAGS] = flags;
}

/* The PD mini in use: off only once it answers and says so. */
TEST_CASE(a_pd_mini_not_known_off_is_not_sicher)
{
    supply_link_t l;
    supply_state_t m;
    band_supply_in_t in;
    memset(&m, 0, sizeof(m));
    for (int i = 0; i < 9; ++i) {
        bool want = false;
        bool enabled = true;
        pd_page(&l, LINK_SP_ONLINE);
        switch (i) {
        case 0: want = true;                                     break;
        case 1: l.regs[LINK_SP_FLAGS] = 0u;                      break; /* silent */
        case 2: l.regs[LINK_SP_FLAGS] = l.regs[LINK_SP_ENABLE] = 0u; break; /* just enabled */
        case 3: l.want.en = false;      /* enabled, its wiring not taken up */
                l.regs[LINK_SP_FLAGS] = l.regs[LINK_SP_ENABLE] = 0u; break;
        case 4: l.regs[LINK_SP_OUTPUT] = 1u;                     break; /* coming on */
        case 5: l.on = true;                                     break; /* an ON waits */
        case 6: l.off_owed = true;                               break; /* an OFF waits */
        case 7: l.regs[LINK_SP_FLAGS] |= LINK_SP_WIRE_WAIT;      break; /* rewired */
        default: l.regs[LINK_SP_FLAGS] |= LINK_SP_PORT;          break; /* a port's */
        }
        band_supply_main(&l, enabled, &m, true, 0u, 2000u, &in);
        CHECK_EQ(sicher_with(BAND_SUPPLY_MAIN, &in), want);
    }
}

/* Set to OFF: the page still has to say so once on this link. */
TEST_CASE(a_pd_mini_set_to_off_is_read_once_before_sicher)
{
    supply_link_t l;
    supply_state_t m;
    band_supply_in_t in;
    memset(&m, 0, sizeof(m));
    pd_page(&l, 0u);
    l.want.en = false;
    l.regs[LINK_SP_ENABLE] = 0u;
    band_supply_main(&l, false, &m, true, 0u, 2000u, &in);
    CHECK(sicher_with(BAND_SUPPLY_MAIN, &in));
    supply_link_lost(&l);                       /* the link back, not read */
    band_supply_main(&l, false, &m, true, 0u, 2000u, &in);
    CHECK(!in.fitted);
    CHECK(!sicher_with(BAND_SUPPLY_MAIN, &in));
    band_supply_main(NULL, false, &m, true, 0u, 2000u, &in);
    CHECK(!sicher_with(BAND_SUPPLY_MAIN, &in));
}

/* The ports' 5V: not answered yet, an ON or an OFF to be written, a port's
 * hold.  A board without the switch has no such supply. */
TEST_CASE(the_ports_5v_not_known_off_is_not_sicher)
{
    for (int i = 0; i < 7; ++i) {
        prog_supply_link_t l;
        band_supply_in_t in;
        bool want = false;
        uint16_t regs[LINK_PS_COUNT] = { 0 };
        prog_supply_link_init(&l, true);
        regs[LINK_PS_FLAGS] = LINK_PS_FITTED;
        prog_supply_link_read(&l, regs, 2000u);
        switch (i) {
        case 0: want = true;                          break;
        case 1: prog_supply_link_init(&l, true);      break;    /* not read */
        case 2: l.on_owed = true;                     break;
        case 3: l.owed = true;                        break;
        case 4: l.port = true;                        break;
        case 5: l.on = true;                          break;
        default: prog_supply_link_init(&l, false); want = true; break;
        }
        band_supply_from_prog(&l, 0u, true, &in);
        CHECK_EQ(sicher_with(BAND_SUPPLY_PROG5V, &in), want);
    }
}

/* The servo node's frame: RAIL 0 alone is no off. */
TEST_CASE(a_servo_node_not_known_off_is_not_sicher)
{
    static srv_node_t c;
    for (int i = 0; i < 14; ++i) {
        band_supply_in_t in;
        bool want = false;
        bool held = false;
        node_linked(&c);
        rcnode_srv_t *f = &c.frame;
        f->flags = RCNODE_SF_IOMCU;
        f->panel = RCNODE_SRV_LINKED;
        switch (i) {
        case 0: want = true;                                      break;
        case 1: f->flags |= RCNODE_SF_RAIL_BUSY;                  break;
        case 2: f->rail_mv = 6000u;                               break; /* board 3's PD mini on */
        case 3: f->rail_mv = BAND_SUPPLY_NODE_OFF_MV;             break;
        case 4: f->rail_mv = BAND_SUPPLY_NODE_OFF_MV - 1u; want = true; break;
        case 5: f->panel = RCNODE_SRV_STOPPED;                    break;
        case 6: f->panel = RCNODE_SRV_LOST;                       break;
        case 7: f->faults = 1u;                                   break;
        case 8: f->tripped = 1u;                                  break;
        case 9: f->port_on = 1u;                                  break;
        case 10: f->arm = RCNODE_SRV_ARM_WAIT;                    break;
        case 11: f->arm = RCNODE_SRV_ARM_WRITE;                   break;
        case 12: held = true;                                     break;
        default: f->flags |= RCNODE_SF_RAIL;                      break;
        }
        band_supply_from_node(&c, held, 0u, 1000u, &in);
        CHECK_EQ(sicher_with(BAND_SUPPLY_NODE, &in), want);
    }
    band_supply_in_t in;
    band_supply_from_node(NULL, false, 0u, 1000u, &in);
    CHECK(!sicher_with(BAND_SUPPLY_NODE, &in));
}

/* Board 3's PD mini, from the bytes of the frame on: a PD mini that never
 * answered sends 0mV as one that is off does, so 0mV alone is no off there.
 * With a page unread every 0 of the frame says nothing, on both boards.  A
 * node older than the two bits leaves bytes 18 and 19 at PORT_ON. */
TEST_CASE(a_servo_node_is_sicher_only_with_its_zeros_read)
{
    static srv_node_t c;
    static const struct {
        uint8_t board, hi; uint16_t mv, flags; bool want;
    } k[] = {
        { 3u, 0x40u, 0u, RCNODE_SF_IOMCU, true },        /* answered off */
        { 3u, 0x00u, 0u, RCNODE_SF_IOMCU, false },       /* never answered, or an older node */
        { 3u, 0x00u, 6000u, RCNODE_SF_IOMCU, false },    /* answered on */
        { 3u, 0x40u, 6000u, RCNODE_SF_IOMCU, false },    /* off, its voltage still there */
        { 3u, 0x40u, 0u, RCNODE_SF_IOMCU | RCNODE_SF_IOMCU_LOST, false },
        { 4u, 0x00u, 0u, RCNODE_SF_IOMCU, true },        /* no PD mini */
        { 4u, 0x00u, 6000u, RCNODE_SF_IOMCU, false },
        { 0u, 0x00u, 0u, RCNODE_SF_IOMCU, false },       /* a board not named */
        { 3u, 0xC0u, 0u, RCNODE_SF_IOMCU, false },       /* STATUS or POWER unread */
        { 4u, 0x80u, 0u, RCNODE_SF_IOMCU, false },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        band_supply_in_t in;
        uint8_t b[RCNODE_SRV_LEN];
        rcnode_pkt_t p;
        node_linked(&c);
        rcnode_srv_t f = c.frame;
        f.panel = RCNODE_SRV_LINKED;
        f.board = k[i].board;
        f.flags = k[i].flags;
        f.rail_mv = k[i].mv;
        CHECK_EQ(rcnode_enc_srv(&f, b, sizeof(b)), RCNODE_SRV_LEN);
        b[19] = k[i].hi;
        CHECK_EQ(rcnode_decode(b, sizeof(b), &p), RCNODE_OK);
        c.frame = p.u.srv;
        band_supply_from_node(&c, false, 0u, 1000u, &in);
        CHECK_EQ(sicher_with(BAND_SUPPLY_NODE, &in), k[i].want);
        /* The frame too old: what it said last is no off. */
        band_supply_from_node(&c, false, 0u, 1000u + SRV_STALE_MS, &in);
        CHECK(!sicher_with(BAND_SUPPLY_NODE, &in));
    }
}

/* A node that has its IOmcu's IDENTITY and not yet its pages sends 0 for
 * them: off for BAND_SUPPLY_SETTLE_MS without a break first. */
TEST_CASE(a_servo_nodes_first_frames_are_not_sicher)
{
    static srv_node_t c;
    band_supply_track_t t = { 0 };
    band_supply_in_t off, busy;
    node_linked(&c);
    c.frame.flags = RCNODE_SF_IOMCU;
    band_supply_from_node(&c, false, 0u, 1000u, &off);
    c.frame.flags |= RCNODE_SF_RAIL_BUSY;
    band_supply_from_node(&c, false, 0u, 1000u, &busy);
    band_supply_step(&t, &off, 1000u);
    band_supply_step(&t, &off, 999u + BAND_SUPPLY_SETTLE_MS);
    CHECK(!t.out.off_read);
    band_supply_step(&t, &off, 1000u + BAND_SUPPLY_SETTLE_MS);
    CHECK(t.out.off_read);
    band_supply_step(&t, &busy, 1600u);          /* starts again */
    CHECK(!t.out.off_read);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);      /* the chip as before */
    band_supply_step(&t, &off, 1700u);
    band_supply_step(&t, &off, 1699u + BAND_SUPPLY_SETTLE_MS);
    CHECK(!t.out.off_read);
    band_supply_step(&t, &off, 1700u + BAND_SUPPLY_SETTLE_MS);
    CHECK(t.out.off_read);
}

int main(void)
{
    RUN(the_german_band_says_sicher_only_with_everything_off_as_read);
    RUN(a_held_port_a_moving_servo_and_the_node_are_not_sicher);
    RUN(a_servo_node_lost_with_its_rail_off_is_not_sicher);
    RUN(the_radio_takes_sicher_only_with_a_servo_node_bound);
    RUN(a_pd_mini_not_known_off_is_not_sicher);
    RUN(a_pd_mini_set_to_off_is_read_once_before_sicher);
    RUN(the_ports_5v_not_known_off_is_not_sicher);
    RUN(a_servo_node_not_known_off_is_not_sicher);
    RUN(a_servo_node_is_sicher_only_with_its_zeros_read);
    RUN(a_servo_nodes_first_frames_are_not_sicher);
    return test_summary("band_all_off");
}
