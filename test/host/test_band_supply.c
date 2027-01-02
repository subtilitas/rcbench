/**
 * @file
 * @brief The band's supply chip: what it knows of an output (band_supply.c),
 *         its facts from the links (band_supply_src.c) and its place in the
 *         band (ui_band.c).
 *
 * Under test: an output on, off and with its reads stopped; a stale read
 * never off; a programming port's power cycle without a gap, and a STOP, an
 * error or an OFF in it shown at once; the voltage in steps; one lost read
 * of the ports' 5V bridged; and in every row the band can show, in both
 * languages, the arm chip, FAULT or HWSTOP, LINK and the supply standing
 * right of the widest home tag, the run clock the first to go.  What the
 * arm chip makes of it is test_band_all_off's.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "bolt_look.h"
#include "greatest.h"

#include "band_supply_src.h"
#include "link_pages_rx.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "pack_watch.h"
#include "prog5v_box.h"
#include "rx_pass_map.h"
#include "settings.h"
#include "srvn_screen.h"
#include "supply_screen.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/frame/ui_band_test.h"
#include "../../shared/ui/supply/band_supply_src_test.h"

/** @brief A read of an output, on or off, at @p mv. */
static band_supply_in_t read_of(bool on, uint16_t mv)
{
    const band_supply_in_t in = {
        .fitted = true, .fresh = true, .due = true, .on = on,
        .has_mv = true, .mv = mv, .off_known = !on,
    };
    return in;
}

/** @brief A module online with FLAGS @p f and 7.40V, read at @p ms. */
static supply_link_t page(uint16_t f, uint32_t ms)
{
    supply_link_t l;

    memset(&l, 0, sizeof(l));
    l.want.en = true;
    l.read_any = true;
    l.read_ms = ms;
    l.sample_ms = ms;
    l.regs[LINK_SP_ENABLE] = 1u;
    l.regs[LINK_SP_FLAGS] = f;
    l.regs[LINK_SP_V_MV] = 7400u;
    return l;
}

/** @brief A read of the ports' 5V, or none answered with @p on NULL. */
static void prog_read(prog_supply_link_t *l, const bool *on, uint32_t ms)
{
    uint16_t regs[LINK_PS_COUNT] = { 0 };

    regs[LINK_PS_FLAGS] = (uint16_t)(LINK_PS_FITTED
                                     | ((on != NULL && *on) ? LINK_PS_ON : 0u));
    prog_supply_link_read(l, on != NULL ? regs : NULL, ms);
}

TEST_CASE(a_read_shows_on_with_its_voltage_and_off)
{
    band_supply_track_t t = { 0 };
    band_supply_in_t in = read_of(false, 0u);

    band_supply_step(&t, &in, 1000u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    in = read_of(true, 7404u);
    band_supply_step(&t, &in, 1100u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
    CHECK(t.out.has_mv);
    CHECK_EQ(t.out.mv, 7400u);
    in = read_of(false, 0u);
    band_supply_step(&t, &in, 1200u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    CHECK(!t.out.has_mv);
}

TEST_CASE(stopped_reads_are_unknown_and_never_off)
{
    band_supply_track_t t = { 0 };
    band_supply_in_t in = read_of(true, 7400u);

    band_supply_step(&t, &in, 1000u);
    in.fresh = false;
    in.due   = false;
    band_supply_step(&t, &in, 1100u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    CHECK(!t.out.has_mv);
    band_supply_step(&t, &in, 900000u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    in = read_of(false, 0u);
    band_supply_step(&t, &in, 900100u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    /* Last read off: not known while reads are due, off with the link
     * down, where nothing can have switched it on. */
    in.fresh = false;
    in.due   = false;
    band_supply_step(&t, &in, 900200u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    in.due = true;
    band_supply_step(&t, &in, 900300u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    in.fitted = false;
    band_supply_step(&t, &in, 900400u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
}

TEST_CASE(a_ports_power_cycle_leaves_no_gap)
{
    const uint32_t t0 = 0xFFFFF000u;   /* the cycle runs over the wrap */
    band_supply_track_t t = { 0 };
    band_supply_in_t on = read_of(true, 6000u);
    band_supply_in_t off = read_of(false, 0u);

    on.port = off.port = true;
    band_supply_step(&t, &on, t0);
    for (uint32_t ms = 100u; ms < BAND_SUPPLY_CYCLE_MS; ms += 100u) {
        band_supply_step(&t, &off, t0 + ms);
        CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
        CHECK_EQ(t.out.mv, 6000u);
    }
    band_supply_step(&t, &off, t0 + BAND_SUPPLY_CYCLE_MS);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    /* The port let go with the output off: off at once. */
    band_supply_step(&t, &on, t0 + 20000u);
    off.port = false;
    band_supply_step(&t, &off, t0 + 20100u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
}

TEST_CASE(a_stop_in_a_ports_session_shows_off_at_once)
{
    band_supply_track_t t = { 0 };
    band_supply_in_t in = read_of(true, 6000u);

    in.port = true;
    in.offs = 5u;
    band_supply_step(&t, &in, 1000u);
    /* The stop, and one read that still shows the output on. */
    in.offs = 6u;
    band_supply_step(&t, &in, 1100u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
    in.on = false;
    band_supply_step(&t, &in, 1200u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    /* Under the same hold no off read is a power cycle any more. */
    in.on = true;
    band_supply_step(&t, &in, 1300u);
    in.on = false;
    band_supply_step(&t, &in, 1400u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    /* The port let go, and the next session: its cycle is one. */
    in.port = false;
    band_supply_step(&t, &in, 1500u);
    in.port = in.on = true;
    band_supply_step(&t, &in, 1600u);
    in.on = false;
    band_supply_step(&t, &in, 1700u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
}

/* A KST CONNECT with the output on: the port takes the supply, has it off
 * for 1s and on again.  OUTPUT OFF pressed 300ms into the off time: the read
 * of that pass shows off, not one 13s later. */
TEST_CASE(an_off_in_a_connects_off_time_shows_at_once)
{
    band_supply_track_t t = { 0 };
    supply_link_t l = page(LINK_SP_ONLINE | LINK_SP_ON | LINK_SP_LIVE, 1000u);
    band_supply_in_t in;
    uint32_t offs = 40u;

    band_supply_from_page(&l, offs, 1000u, &in);
    band_supply_step(&t, &in, 1000u);
    for (uint32_t ms = 1100u; ms <= 1700u; ms += 100u) {
        l.regs[LINK_SP_FLAGS] = LINK_SP_ONLINE | LINK_SP_PORT;
        l.read_ms = l.sample_ms = ms;
        if (ms == 1400u) {
            ++offs;
        }
        band_supply_from_page(&l, offs, ms, &in);
        band_supply_step(&t, &in, ms);
        CHECK_EQ(t.out.state, ms < 1400u ? BAND_SUPPLY_ON : BAND_SUPPLY_OFF);
    }
}

TEST_CASE(an_off_ends_the_ports_5v_as_well)
{
    const bool yes = true, no = false;
    prog_supply_link_t l;
    band_supply_track_t t = { 0 };
    band_supply_in_t in;

    prog_supply_link_init(&l, true);
    prog_read(&l, &yes, 1000u);
    l.port = true;
    band_supply_from_prog(&l, 7u, true, &in);
    CHECK(in.port);
    band_supply_step(&t, &in, 1000u);
    prog_read(&l, &no, 1200u);
    l.port = true;
    band_supply_from_prog(&l, 7u, true, &in);
    band_supply_step(&t, &in, 1200u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
    band_supply_from_prog(&l, 8u, true, &in);
    band_supply_step(&t, &in, 1400u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
}

TEST_CASE(the_voltage_moves_in_steps_of_100mv)
{
    static const uint16_t reads[] = { 7451u, 7449u, 7432u, 7569u, 7570u };
    static const uint16_t shown[] = { 7500u, 7500u, 7500u, 7500u, 7600u };
    band_supply_track_t t = { 0 };

    /* 7.432V is 68mV from 7.5V: it stays; 7.43V moves it. */
    for (size_t i = 0; i < sizeof(reads) / sizeof(reads[0]); ++i) {
        const band_supply_in_t in = read_of(true, reads[i]);
        band_supply_step(&t, &in, 1000u + (uint32_t)i * 100u);
        CHECK_EQ(t.out.mv, shown[i]);
    }
}

TEST_CASE(the_supply_page_reads_as_the_iomcu_reports_it)
{
    const uint16_t on = LINK_SP_ONLINE | LINK_SP_ON | LINK_SP_LIVE;
    supply_link_t l = page(on, 1000u);
    band_supply_in_t in;

    band_supply_from_page(&l, 3u, 1100u, &in);
    CHECK(in.fitted && in.fresh && in.on && in.has_mv && !in.port);
    CHECK_EQ(in.mv, 7400u);
    CHECK_EQ(in.offs, 3u);
    /* What the panel asked is no word on the output. */
    l.on = l.page_on = true;
    l.regs[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    band_supply_from_page(&l, 3u, 1100u, &in);
    CHECK(in.fresh && !in.on);
    /* The age limit, both sides. */
    l = page(on, 1000u);
    band_supply_from_page(&l, 0u, 1000u + SUPPLY_LINK_STALE_MS - 1u, &in);
    CHECK(in.fresh && in.has_mv);
    band_supply_from_page(&l, 0u, 1000u + SUPPLY_LINK_STALE_MS, &in);
    CHECK(!in.fresh && in.due);
    /* Readings that stand still behind a page that answers. */
    l.read_ms = 5000u;
    band_supply_from_page(&l, 0u, 5100u, &in);
    CHECK(in.fresh && in.on && !in.has_mv);
    /* A module that may be on and does not answer is not known; one that
     * is off and does not answer is off. */
    l = page(LINK_SP_LIVE, 1000u);
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(!in.fresh && in.due);
    l = page(0u, 1000u);
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(in.fresh && !in.on);
    /* A port's hold. */
    l = page(on | LINK_SP_PORT, 1000u);
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(in.port);
    /* The link lost keeps the supply; no module wired has none. */
    supply_link_lost(&l);
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(in.fitted && !in.fresh && !in.due);
    supply_link_init(&l);
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(!in.fitted);
}

TEST_CASE(the_ports_5v_bridges_one_lost_read)
{
    const bool yes = true;
    prog_supply_link_t l;
    band_supply_track_t t = { 0 };
    band_supply_in_t in;

    prog_supply_link_init(&l, true);
    band_supply_from_prog(&l, 0u, true, &in);
    band_supply_step(&t, &in, 900u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    prog_read(&l, &yes, 1000u);
    band_supply_from_prog(&l, 0u, true, &in);
    band_supply_step(&t, &in, 1000u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
    CHECK(t.out.nominal);
    CHECK_EQ(t.out.mv, 5000u);
    prog_read(&l, NULL, 1200u);
    band_supply_from_prog(&l, 0u, true, &in);
    band_supply_step(&t, &in, 1200u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
    band_supply_step(&t, &in, 1000u + BAND_SUPPLY_PROG_GRACE_MS);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    /* The link lost with it on: not known until a read of the new link. */
    prog_supply_link_init(&l, false);
    band_supply_from_prog(&l, 0u, false, &in);
    band_supply_step(&t, &in, 60000u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    /* The link back, its first read of the page not answered. */
    prog_supply_link_init(&l, true);
    band_supply_from_prog(&l, 0u, true, &in);
    band_supply_step(&t, &in, 60010u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    prog_read(&l, NULL, 60020u);
    band_supply_from_prog(&l, 0u, true, &in);
    band_supply_step(&t, &in, 60020u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_UNKNOWN);
    /* An IOmcu without the page has no such supply. */
    prog_supply_link_init(&l, false);
    band_supply_from_prog(&l, 0u, true, &in);
    band_supply_step(&t, &in, 60100u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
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

TEST_CASE(the_nodes_rail_follows_its_frame)
{
    static srv_node_t c;
    band_supply_in_t in;

    memset(&c, 0, sizeof(c));
    band_supply_from_node(&c, false, 0u, 1000u, &in);
    CHECK(!in.fitted);
    band_supply_from_node(NULL, false, 0u, 1000u, &in);
    CHECK(!in.fitted);
    /* A frame with the rail at 7.38V. */
    node_linked(&c);
    c.frame.flags = RCNODE_SF_IOMCU | RCNODE_SF_RAIL;
    c.frame.rail_mv = 7380u;
    CHECK_EQ(srv_node_link(&c, 1000u), SRV_LINK_UP);
    band_supply_from_node(&c, true, 7u, 1000u, &in);
    CHECK(in.fitted && in.fresh && in.on && in.has_mv && in.port);
    CHECK(!in.nominal);
    CHECK_EQ(in.mv, 7380u);
    CHECK_EQ(in.offs, 7u);
    /* No frame for SRV_STALE_MS: not known. */
    band_supply_from_node(&c, false, 7u, 1000u + SRV_STALE_MS, &in);
    CHECK(in.fitted && !in.fresh && !in.due);
    /* A board that does not measure its rail; and the rail off. */
    c.frame.rail_mv = 0u;
    band_supply_from_node(&c, false, 7u, 1000u, &in);
    CHECK(in.on && !in.has_mv);
    c.frame.flags = RCNODE_SF_IOMCU;
    band_supply_from_node(&c, false, 7u, 1000u, &in);
    CHECK(in.fresh && !in.on);
    /* A programmer on a node port cycles port k's switch where there is
     * one, and the rail on a board without. */
    c.frame.fitted = 0x1FFu;
    band_supply_from_node(&c, true, 7u, 1000u, &in);
    CHECK(!in.port);
    c.frame.fitted = 0u;
    band_supply_from_node(&c, true, 7u, 1000u, &in);
    CHECK(in.port);

    /* The node without its IOmcu, as its frames have it: RAIL 0 and every
     * word of POWER 0.  A rail that was on is not known; one that never
     * was, on a node with no board, stays off. */
    static const uint16_t k_gone[] = { 0u, RCNODE_SF_IOMCU_LOST,
                                       RCNODE_SF_IOMCU | RCNODE_SF_IOMCU_LOST };
    for (size_t i = 0; i < sizeof(k_gone) / sizeof(k_gone[0]); ++i) {
        band_supply_track_t was_on = { 0 }, never = { 0 };
        c.frame.flags = RCNODE_SF_IOMCU | RCNODE_SF_RAIL;
        band_supply_from_node(&c, false, 7u, 1000u, &in);
        band_supply_step(&was_on, &in, 1000u);
        c.frame.flags = k_gone[i];
        band_supply_from_node(&c, false, 7u, 1100u, &in);
        band_supply_step(&was_on, &in, 1100u);
        band_supply_step(&never, &in, 1100u);
        CHECK_EQ(was_on.out.state, BAND_SUPPLY_UNKNOWN);
        CHECK_EQ(never.out.state, BAND_SUPPLY_OFF);
        /* The IOmcu back, its rail off. */
        c.frame.flags = RCNODE_SF_IOMCU;
        band_supply_from_node(&c, false, 7u, 1200u, &in);
        band_supply_step(&was_on, &in, 1200u);
        CHECK_EQ(was_on.out.state, BAND_SUPPLY_OFF);
    }
}

/* A batch by the panel's grant, on a node with port switches and on one
 * without: the band shows the rail while a port of the row runs, off between
 * two ports in the frame that says it, and off at a STOP on the node, also in
 * a programmer's session. */
TEST_CASE(a_batch_by_grant_shows_the_rail_of_each_port)
{
    static srv_node_t c;
    const uint16_t flags = RCNODE_SF_IOMCU | RCNODE_SF_BONDED
                           | RCNODE_SF_APP_MODE | RCNODE_SF_ACCEPTED
                           | RCNODE_SF_RUN_FREE;
    for (unsigned sw = 0u; sw < 2u; ++sw) {
        band_supply_track_t t = { 0 };
        band_supply_in_t in;
        node_linked(&c);
        c.frame.panel = RCNODE_SRV_LINKED;
        c.frame.fitted = sw != 0u ? 0x1FFu : 0u;
        for (unsigned k = 0u; k < 3u; ++k) {
            for (unsigned on = 0u; on < 2u; ++on) {
                c.frame_ms += 100u;
                c.frame.arm = on != 0u ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE;
                c.frame.flags = flags | (on != 0u ? RCNODE_SF_RAIL : 0u);
                c.frame.port_on = on != 0u && sw != 0u ? 1u << k : 0u;
                c.frame.rail_mv = on != 0u ? 5020u : 0u;
                band_supply_from_node(&c, false, c.stop_seq, c.frame_ms, &in);
                band_supply_step(&t, &in, c.frame_ms);
                CHECK_EQ(t.out.state, on != 0u ? BAND_SUPPLY_ON : BAND_SUPPLY_OFF);
                CHECK_EQ(t.out.mv, on != 0u ? 5000u : 0u);
            }
        }
        /* The session runs on; the panel's own STOP latches after the node's. */
        band_supply_from_node(&c, true, c.stop_seq, c.frame_ms, &in);
        band_supply_step(&t, &in, c.frame_ms);
        CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
        c.frame_ms += 100u;
        c.frame.panel = RCNODE_SRV_STOPPED;
        c.frame.arm = RCNODE_SRV_SAFE;
        c.frame.flags = flags;
        c.frame.port_on = c.frame.rail_mv = 0u;
        ++c.stop_seq;
        band_supply_from_node(&c, true, c.stop_seq, c.frame_ms, &in);
        band_supply_step(&t, &in, c.frame_ms);
        CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    }
}

TEST_CASE(a_pd_mini_switched_off_in_setup_keeps_its_live_output)
{
    supply_link_t l = page(LINK_SP_ONLINE | LINK_SP_ON | LINK_SP_LIVE, 1000u);
    supply_state_t model;
    band_supply_in_t in;

    memset(&model, 0, sizeof(model));
    model.v = 5.0f;
    l.want.en = false;
    band_supply_main(&l, false, &model, true, 4u, 1100u, &in);
    CHECK(in.fitted && in.fresh && in.on);
    CHECK_EQ(in.mv, 7400u);
    CHECK_EQ(in.offs, 4u);
    /* Not wired any more and possibly on: the page's still, and its. */
    l.regs[LINK_SP_ENABLE] = 0u;
    l.regs[LINK_SP_FLAGS] = LINK_SP_ONLINE | LINK_SP_LIVE;
    band_supply_main(&l, false, &model, true, 4u, 1100u, &in);
    CHECK(in.fitted && in.on);
    /* The link lost under it: still not the model's. */
    supply_link_lost(&l);
    model.output = true;
    band_supply_main(&l, false, &model, false, 4u, 1100u, &in);
    CHECK(in.fitted && !in.fresh);
    /* Wired and off: the page's while reads say so. */
    l = page(LINK_SP_ONLINE, 1000u);
    CHECK(band_supply_page_in_use(&l, false));
    supply_link_lost(&l);
    CHECK(!band_supply_page_in_use(&l, false));
    CHECK(band_supply_page_in_use(&l, true));
    /* Off and not wired: the model, an output in SIM alone. */
    supply_link_init(&l);
    band_supply_main(&l, false, &model, false, 4u, 1100u, &in);
    CHECK(in.fitted && in.fresh && in.on && in.has_mv);
    CHECK_EQ(in.mv, 5000u);
    band_supply_main(&l, false, &model, true, 4u, 1100u, &in);
    CHECK(!in.fitted);
    CHECK(!band_supply_page_in_use(NULL, false));
    band_supply_from_model(NULL, false, &in);
    CHECK(!in.fitted);
    band_supply_from_model(&model, false, NULL);
}

TEST_CASE(a_packed_output_reads_back)
{
    const band_supply_t s[] = {
        { .state = BAND_SUPPLY_ON, .mv = 7400u, .has_mv = true },
        { .state = BAND_SUPPLY_ON, .mv = 5000u, .has_mv = true,
          .nominal = true },
        { .state = BAND_SUPPLY_UNKNOWN, .mv = 65500u },
    };

    for (size_t i = 0; i < sizeof(s) / sizeof(s[0]); ++i) {
        const band_supply_t r = band_supply_unpack(band_supply_pack(&s[i]));
        CHECK_EQ(r.state, s[i].state);
        CHECK_EQ(r.mv, s[i].mv);
        CHECK_EQ(r.has_mv, s[i].has_mv);
        CHECK_EQ(r.nominal, s[i].nominal);
    }
    CHECK_EQ(band_supply_unpack(0u).state, BAND_SUPPLY_OFF);
    CHECK(!band_supply_unpack(0u).off_read);
    CHECK_EQ(band_supply_pack(NULL), 0u);
    const band_supply_t off = { .off_read = true };
    const band_supply_t r = band_supply_unpack(band_supply_pack(&off));
    CHECK_EQ(r.state, BAND_SUPPLY_OFF);
    CHECK(r.off_read && !r.has_mv && !r.nominal);
    CHECK_EQ(r.mv, 0u);
}

/* Off as read is more than OFF: an output no read has shown off, one whose
 * reads stopped and one that is on are not. */
TEST_CASE(only_a_read_or_no_supply_makes_an_output_off_as_read)
{
    band_supply_track_t t = { 0 };
    band_supply_in_t in = { .fitted = true };

    CHECK(!t.out.off_read);
    band_supply_step(&t, &in, 1000u);          /* fitted, never read */
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    CHECK(!t.out.off_read);
    in = read_of(false, 0u);
    in.grace_ms = 500u;
    band_supply_step(&t, &in, 1100u);
    CHECK(t.out.off_read);
    in.fresh = false;
    in.due = false;
    band_supply_step(&t, &in, 1599u);          /* one lost read bridged */
    CHECK(t.out.off_read);
    band_supply_step(&t, &in, 1600u);          /* the reads stopped */
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    CHECK(!t.out.off_read);
    in = read_of(false, 0u);
    band_supply_step(&t, &in, 1700u);
    CHECK(t.out.off_read);
    in = read_of(true, 7400u);
    band_supply_step(&t, &in, 1800u);
    CHECK(!t.out.off_read);
    in = (band_supply_in_t){ 0 };              /* unfitted, not known */
    band_supply_step(&t, &in, 1850u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    CHECK(!t.out.off_read);
    in.off_known = true;                       /* no such supply */
    band_supply_step(&t, &in, 1900u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    CHECK(t.out.off_read);
}

/** @brief One output on at @p mv. */
static band_supply_t on_at(uint16_t mv, bool nominal)
{
    const band_supply_t s = { .state = BAND_SUPPLY_ON, .nominal = nominal,
                              .mv = mv, .has_mv = true };
    return s;
}

TEST_CASE(the_text_names_every_voltage_and_the_unknown)
{
    band_supply_t s[BAND_SUPPLY_COUNT];
    char b[32];

    memset(s, 0, sizeof(s));
    band_supply_label(s, BAND_SUPPLY_FULL, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "");
    CHECK(!band_supply_shown(s));
    s[BAND_SUPPLY_MAIN] = on_at(7400u, false);
    band_supply_label(s, BAND_SUPPLY_FULL, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "7.4V ON");
    band_supply_label(s, BAND_SUPPLY_LEAST, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "7.4V");
    s[BAND_SUPPLY_PROG5V] = on_at(5000u, true);
    band_supply_label(s, BAND_SUPPLY_FULL, "EIN", b, sizeof(b));
    CHECK_STR_EQ(b, "7.4V+5V EIN");
    band_supply_label(s, BAND_SUPPLY_SHORT, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "7.4V+5V");
    s[BAND_SUPPLY_NODE] = on_at(8400u, false);
    band_supply_label(s, BAND_SUPPLY_LEAST, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "8.4V+");
    s[BAND_SUPPLY_MAIN] = (band_supply_t){ .state = BAND_SUPPLY_UNKNOWN };
    CHECK(band_supply_unknown(s));
    band_supply_label(s, BAND_SUPPLY_LEAST, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "8.4V+ ?");
    memset(&s[1], 0, 2u * sizeof(s[0]));
    band_supply_label(s, BAND_SUPPLY_FULL, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "--V ?");
}

/** @brief The run's receiver chip shown or not. */
static void rx_chip(bool on)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = f.has_page = f.enabled = on;
    f.state = (uint8_t)(on ? LINK_RXP_LIVE : LINK_RXP_OFF);
    rxp_ui_feed(&f);
}

/** @brief Whether @p st's row holds what never gives way, right of the tag. */
static bool row_holds(const ui_bench_status_t *st)
{
    gfx_rect_t r;

    for (int c = UI_BAND_CHIP_NONE + 1; c < UI_BAND_CHIP_COUNT; ++c) {
        if (ui_band_chip_rect(st, (ui_band_chip_t)c, &r) && r.x < 270) {
            return false;
        }
    }
    return ui_band_chip_rect(st, UI_BAND_CHIP_ARMED, NULL)
           && ui_band_chip_rect(st, UI_BAND_CHIP_LINK, NULL)
           && ui_band_chip_rect(st, UI_BAND_CHIP_SUPPLY, NULL)
           && (st->faults == 0u
               || ui_band_chip_rect(st, UI_BAND_CHIP_FAULT, NULL)
               || ui_band_chip_rect(st, UI_BAND_CHIP_HWSTOP, NULL));
}

TEST_CASE(every_row_keeps_the_state_the_link_and_the_supply)
{
    static const char *const ids[] = { NULL, "KST_X10-0000A",
                                       "KST_X10_MINI_PRO_8-0000A" };
    int rows = 0;

    for (int k = 0; k < 2 * 2 * 2 * 3 * 8 * 6 * 2 * 3; ++k) {
        int i = k;
        ui_bench_status_t st;
        memset(&st, 0, sizeof(st));
        ui_text_set_language((i % 2) ? UI_LANG_DE : UI_LANG_EN);  i /= 2;
        st.link_up = i % 2;                                       i /= 2;
        rx_chip(i % 2);                                           i /= 2;
        st.servo_id = ids[i % 3];                                 i /= 3;
        /* The three outputs in every combination, the widest of each. */
        for (int s = 0; s < (int)BAND_SUPPLY_COUNT; ++s) {
            if ((i % 8) & (1 << s)) {
                st.supply[s] = on_at(20000u, s == (int)BAND_SUPPLY_PROG5V);
            }
        }
        if (i % 8 == 0) {
            st.supply[0].state = BAND_SUPPLY_UNKNOWN;
        }
        i /= 8;
        st.node = (uint8_t)(i % 6);                               i /= 6;
        /* The IOmcu's bits: none with its link down. */
        st.faults = (i % 2 && st.link_up) ? 0x1FFu : 0u;           i /= 2;
        st.mode = ui_band_mode(st.link_up);
        st.run_seconds = 36000u;
        /* SAFE, ARMED MOTOR, and SAFE with a port held. */
        st.armed = i % 3 == 1;
        st.armed_roles = st.armed ? UI_ARMED_MOTOR : 0u;
        st.prog_port = (i % 3 == 2) ? 4u : 0u;
        if (!row_holds(&st)) {
            T_FAIL("row %d: link %d, armed %d, node %u, faults %x", k,
                   st.link_up, st.armed, st.node, st.faults);
        }
        ++rows;
    }
    CHECK_EQ(rows, 6912);
    rx_chip(false);
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_run_clock_gives_way_first)
{
    ui_bench_status_t st;

    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.mode = ui_band_mode(true);
    st.run_seconds = 257u;
    st.supply[0] = on_at(7400u, false);
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_CLOCK, NULL));
    st.armed = true;
    st.armed_roles = UI_ARMED_MOTOR;
    st.faults = 0x51u;
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_CLOCK, NULL));
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_MODE, NULL));
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_FAULT, NULL));
    st.supply[0].state = BAND_SUPPLY_OFF;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_CLOCK, NULL));
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_SUPPLY, NULL));
}

TEST_CASE(the_chip_is_red_and_the_band_key_moves_with_it)
{
    const ui_band_stop_t stop = { 0 };
    ui_bench_status_t st;
    gfx_color_t fill = 0, ink = 0;
    gfx_rect_t known, lost;

    memset(&st, 0, sizeof(st));
    st.link_up = true;
    const uint32_t off = ui_band_key("X", true, &st, &stop, false,
                                     UI_BAND_GUIDE_NONE);
    st.supply[0] = on_at(7400u, false);
    const uint32_t on = ui_band_key("X", true, &st, &stop, false,
                                    UI_BAND_GUIDE_NONE);
    st.supply[0].mv = 7500u;
    CHECK(on != off);
    CHECK(on != ui_band_key("X", true, &st, &stop, false,
                            UI_BAND_GUIDE_NONE));
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_SUPPLY, &fill, &ink));
    /* Red words on the band's own chip ground: ARMED and STOP are the full
     * reds. */
    CHECK_EQ(fill, ui_theme_color(UI_C_PANEL_SUNK));
    CHECK_EQ(ink, ui_theme_color(UI_C_DANGER));
    /* Its box says one paragraph more while the output is not known. */
    CHECK(ui_band_help_rect(&st, UI_BAND_CHIP_SUPPLY, &known));
    st.supply[0].state = BAND_SUPPLY_UNKNOWN;
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_SUPPLY, &fill, &ink));
    CHECK_EQ(fill, ui_theme_color(UI_C_WARN_FILL));      /* may be on */
    CHECK(ui_band_help_rect(&st, UI_BAND_CHIP_SUPPLY, &lost));
    CHECK(lost.h > known.h);
}

/* Voltage that is on: a red edge, a bolt and the words.  A port that is only
 * held is the amber of SAFE PROG, with no bolt. */
TEST_CASE(what_is_on_has_a_red_edge_and_a_bolt)
{
    static gfx_color_t px[1024 * UI_BAND_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 1024, UI_BAND_H, 1024);
    const struct {
        uint8_t node;
        uint8_t port;
        bool supply;
        bool moving;            /* MOVE SERVO on the held port */
        ui_band_chip_t chip;
        bool on;
    } k[] = {
        { UI_NODE_NONE, 0u, true, false, UI_BAND_CHIP_SUPPLY, true },
        { UI_NODE_RAIL, 0u, false, false, UI_BAND_CHIP_ARMED, true },
        /* A node's port with its rail off has no voltage on it. */
        { UI_NODE_PORT, 2u, false, false, UI_BAND_CHIP_ARMED, false },
        { UI_NODE_NONE, 2u, false, false, UI_BAND_CHIP_ARMED, false },
        { UI_NODE_NONE, 2u, false, true, UI_BAND_CHIP_ARMED, true },
        { UI_NODE_NONE, 0u, false, false, UI_BAND_CHIP_ARMED, false },
    };
    const gfx_color_t red = ui_theme_color(UI_C_DANGER);
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        ui_bench_status_t st;
        memset(&st, 0, sizeof(st));
        st.link_up = true;
        st.node = k[i].node;
        st.prog_port = k[i].port;
        st.prog_moving = k[i].moving;
        if (k[i].supply) {
            st.supply[0] = on_at(7400u, false);
        }
        ui_band_render(&c, "X", true, &st, NULL, false, UI_BAND_GUIDE_NONE);
        gfx_rect_t r;
        CHECK(ui_band_chip_rect(&st, k[i].chip, &r));
        const int mid = r.x + r.w / 2;
        CHECK_EQ(gfx_pixel_get(&c, mid, r.y) == red, k[i].on);
        CHECK_EQ(gfx_pixel_get(&c, mid, r.y + r.h - 1) == red, k[i].on);
        CHECK(gfx_pixel_get(&c, mid, r.y + 4) != red);     /* no full block */
        int bolt = 0;
        for (int y = r.y + r.h / 2 - 8; y <= r.y + r.h / 2 + 8; ++y) {
            for (int x = r.x + 8; x < r.x + 22; ++x) {
                bolt += gfx_pixel_get(&c, x, y) == red ? 1 : 0;
            }
        }
        CHECK_EQ(bolt > 50, k[i].on);
    }
}

/* Two outputs, one on and one that does not answer: the bolt of the first and
 * the amber "?" of the other. */
TEST_CASE(an_output_that_does_not_answer_hides_no_bolt)
{
    static gfx_color_t px[1024 * UI_BAND_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 1024, UI_BAND_H, 1024);
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.supply[BAND_SUPPLY_MAIN].state = BAND_SUPPLY_UNKNOWN;
    st.supply[BAND_SUPPLY_NODE] = on_at(7400u, false);
    ui_band_render(&c, "X", true, &st, NULL, false, UI_BAND_GUIDE_NONE);
    gfx_rect_t r;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_SUPPLY, &r));
    CHECK_EQ(bolts_in(&c, r), 1);
    int sign = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x + r.w - 24; x < r.x + r.w; ++x) {
            sign += gfx_pixel_get(&c, x, y) == ui_theme_color(UI_C_WARN);
        }
    }
    CHECK(sign > 10);
    st.supply[BAND_SUPPLY_NODE].state = BAND_SUPPLY_UNKNOWN;
    ui_band_render(&c, "X", true, &st, NULL, false, UI_BAND_GUIDE_NONE);
    CHECK_EQ(bolts_in(&c, r), 0);
    CHECK(!band_supply_on(NULL));
}

TEST_CASE(nothing_given_is_nothing_shown)
{
    band_supply_track_t t = { 0 };
    band_supply_in_t in = read_of(true, 7400u);
    band_supply_t s[BAND_SUPPLY_COUNT];
    prog_supply_link_t l;
    char b[8] = "x";

    band_supply_step(NULL, &in, 0u);
    band_supply_step(&t, NULL, 0u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_OFF);
    band_supply_from_page(NULL, 0u, 0u, NULL);
    band_supply_from_prog(NULL, 0u, true, NULL);
    band_supply_from_node(NULL, false, 0u, 0u, NULL);
    band_supply_from_page(NULL, 0u, 0u, &in);
    CHECK(!in.fitted);
    in.fitted = true;
    band_supply_from_prog(NULL, 0u, true, &in);
    CHECK(!in.fitted);
    /* A page read once on a board without the switch. */
    prog_supply_link_init(&l, true);
    const uint16_t none[LINK_PS_COUNT] = { 0 };
    prog_supply_link_read(&l, none, 100u);
    band_supply_from_prog(&l, 0u, true, &in);
    CHECK(!in.fitted && !in.fresh && !in.due);
    CHECK_EQ(band_supply_pack(NULL), 0u);
    CHECK(!band_supply_shown(NULL));
    CHECK(!band_supply_unknown(NULL));
    band_supply_volts(NULL, b, sizeof(b));
    CHECK_STR_EQ(b, "--V");
    memset(s, 0, sizeof(s));
    s[0] = on_at(20000u, false);
    s[1] = on_at(5000u, true);
    band_supply_label(s, BAND_SUPPLY_FULL, "ON", NULL, 8u);
    band_supply_label(s, BAND_SUPPLY_FULL, "ON", b, 0u);
    CHECK_STR_EQ(b, "--V");
    /* Cut at the buffer's end; and no word given. */
    band_supply_label(s, BAND_SUPPLY_FULL, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "20.0V+5");
    s[1].state = BAND_SUPPLY_OFF;
    band_supply_label(s, BAND_SUPPLY_FULL, NULL, b, sizeof(b));
    CHECK_STR_EQ(b, "20.0V");
    /* The highest of two where the first has no reading. */
    s[0].has_mv = false;
    s[1] = on_at(5000u, true);
    band_supply_label(s, BAND_SUPPLY_LEAST, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "5V+");
    s[0] = on_at(3300u, false);
    s[1].has_mv = false;
    band_supply_label(s, BAND_SUPPLY_LEAST, "ON", b, sizeof(b));
    CHECK_STR_EQ(b, "3.3V+");
}

TEST_CASE(on_without_a_reading_shows_no_voltage)
{
    band_supply_track_t t = { 0 };
    band_supply_in_t in = read_of(true, 7400u);

    band_supply_step(&t, &in, 100u);
    in.has_mv = false;
    band_supply_step(&t, &in, 200u);
    CHECK_EQ(t.out.state, BAND_SUPPLY_ON);
    CHECK(!t.out.has_mv);
    /* An ON sent and not read back: a 0 is the reading from before it. */
    supply_link_t l = page(LINK_SP_ONLINE | LINK_SP_LIVE, 1000u);
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(in.on && in.has_mv);
    l.regs[LINK_SP_V_MV] = 0u;
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(in.on && !in.has_mv);
    /* The page's own module, this end's wiring not enabled. */
    l.want.en = false;
    band_supply_from_page(&l, 0u, 1100u, &in);
    CHECK(in.fitted);
}

/** @brief The panel's own view of each output: on with its OFF button live,
 *         or off and held by a port, as in a session's power cycle. */
static void outputs_usable(bool yes)
{
    supply_screen_set_output(yes);
    prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u,
                       yes ? PROG5V_HELD_NONE : 1u);
    static srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.link = yes ? SRV_LINK_UP : SRV_LINK_QUIET;
    v.fresh = yes;
    v.f.flags = RCNODE_SF_IOMCU | RCNODE_SF_RAIL;
    v.f.port_on = 1u;
    srvn_screen_set_view(&v, 1000u);
}

/** @brief The box of NODE PORT ON says whether the rail is off or on its way:
 *         a port on a rail that starts gets voltage by itself. */
TEST_CASE(the_box_of_a_nodes_port_names_a_rail_that_starts)
{
    static srv_view_t v;
    memset(&v, 0, sizeof(v));
    v.link = SRV_LINK_UP;
    v.fresh = true;
    v.f.flags = RCNODE_SF_IOMCU;
    v.f.port_on = 1u;
    srvn_screen_set_view(&v, 1000u);
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.node = UI_NODE_PORT;
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_ARMED, 0),
                 TR(BH_NODE_PORT));
    v.f.flags |= RCNODE_SF_RAIL_BUSY;
    srvn_screen_set_view(&v, 1000u);
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_ARMED, 0),
                 TR(BH_NODE_PORT_START));
}

TEST_CASE(the_box_names_the_button_that_works_now)
{
    ui_bench_status_t st;

    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.supply[0] = on_at(7400u, false);
    st.supply[1] = on_at(5000u, true);
    st.supply[2] = on_at(6000u, false);
    outputs_usable(true);
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 0),
                 "SUPPLY output: 7.4V. Off: OUTPUT OFF on SUPPLY.");
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 1),
                 "PROG ports: 5V, not measured. Off: PROG 5V OFF on SUPPLY.");
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 2),
                 "Servo node rail: 6.0V. Off: RAIL OFF on SERVO NODE.");
    CHECK(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 3) == NULL);
    /* A port of the servo node held: the bench's own 5V is not. */
    st.prog_port = UI_PROG_PORT_SOME;
    CHECK(ui_band_supply_button(BAND_SUPPLY_PROG5V));
    /* A session: no button of a screen takes the press, in CONNECT, with
     * the session open and in LEAVE alike. */
    outputs_usable(false);
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 0),
                 "SUPPLY output: 7.4V. Off: STOP.");
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 1),
                 "PROG ports: 5V, not measured. Off: STOP.");
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 2),
                 "Servo node rail: 6.0V. Off: STOP.");
    /* A servo node that brings no reading: STOP may not reach it. */
    st.supply[0].state = st.supply[1].state = BAND_SUPPLY_OFF;
    st.supply[2].state = BAND_SUPPLY_UNKNOWN;
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 0),
                 "Servo node: no rail value. It switches the rail off itself.");
    CHECK_STR_EQ(ui_band_help_line(&st, UI_BAND_CHIP_SUPPLY, 1),
                 "?: an output does not answer. It may be on.");
    /* The ports' 5V not answering: its box takes no press either. */
    prog5v_box_publish((uint8_t)PROG_SUPPLY_UNKNOWN, 21u, PROG5V_HELD_NONE);
    CHECK(!ui_band_supply_button(BAND_SUPPLY_PROG5V));
    CHECK(!ui_band_supply_button(BAND_SUPPLY_COUNT));
    CHECK(ui_band_help_line(NULL, UI_BAND_CHIP_SUPPLY, 0) == NULL);
}

/** @brief The lines of the supply chip's box; 0 with no box. */
static int box_lines(const ui_bench_status_t *st)
{
    gfx_rect_t r;

    if (!ui_band_help_rect(st, UI_BAND_CHIP_SUPPLY, &r)) {
        return 0;
    }
    /* 30px over the first line, 10 under the last; a line 21, 4 between
     * two, so each output's text that wraps shows as 21 alone. */
    return (r.h - 40 + 4) % 25 == 0 ? (r.h - 40 + 4) / 25 : -1;
}

TEST_CASE(the_box_has_one_line_an_output)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_bench_status_t st;
        memset(&st, 0, sizeof(st));
        st.link_up = true;
        ui_text_set_language(lang ? UI_LANG_DE : UI_LANG_EN);
        CHECK_EQ(box_lines(&st), 0);
        for (int held = 0; held < 2; ++held) {
            outputs_usable(!held);
            st.supply[0] = on_at(20000u, false);
            st.supply[1].state = st.supply[2].state = BAND_SUPPLY_OFF;
            CHECK_EQ(box_lines(&st), 1);
            st.supply[1] = on_at(5000u, true);
            CHECK_EQ(box_lines(&st), 2);
            st.supply[2] = on_at(20000u, false);
            CHECK_EQ(box_lines(&st), 3);
            /* Not known: one line more, 4 at most. */
            st.supply[0] = (band_supply_t){ .state = BAND_SUPPLY_UNKNOWN };
            CHECK_EQ(box_lines(&st), 4);
            st.supply[2] = st.supply[0];
            CHECK_EQ(box_lines(&st), 4);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The columns of a chip that are not its face, at the height of its word. */
static void chip_ink(const gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                     int *lo, int *hi)
{
    *lo = r.w;
    *hi = -1;
    /* 3px in: the outline of what is on is 2px. */
    for (int x = 3; x < r.w - 3; ++x) {
        for (int y = r.h / 2 - 9; y < r.h / 2 + 9; ++y) {
            if (gfx_pixel_get(c, r.x + x, r.y + y) != fill) {
                *lo = x < *lo ? x : *lo;
                *hi = x;
            }
        }
    }
}

/** @brief Point 17: every chip's word, with its dot or its bolt, stands in the
 *         middle of its chip, in both languages and themes.  A letter's cell
 *         has up to 2px beside its ink on either side, so the two gaps may
 *         differ by 3px. */
TEST_CASE(every_chips_word_stands_in_its_middle)
{
    static gfx_color_t px[1024 * UI_BAND_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 1024, UI_BAND_H, 1024);
    static ui_bench_status_t st[16];
    memset(st, 0, sizeof(st));
    for (size_t i = 0; i < sizeof(st) / sizeof(st[0]); ++i) {
        st[i].link_up = i != 1u;
        st[i].mode = i == 2u ? "SIM" : "BENCH";
        st[i].run_seconds = i == 3u ? 36000u : 257u;
        st[i].node = i < 6u ? (uint8_t)i : UI_NODE_NONE;
    }
    st[6].armed = true;
    st[7].stop_latched = true;
    st[8].faults = LINK_FAULT_STORE_OFF;
    st[9].supply[0] = on_at(7400u, false);
    st[10].supply[0].state = BAND_SUPPLY_UNKNOWN;
    st[11].prog_port = 2u;
    st[12].servo_id = "KST X10";
    st[13].servo_id = "KST X10";
    st[13].servo_run = true;
    st[14].faults = LINK_FAULT_HEARTBEAT;
    st[15].armed = true;        /* RX>PWM drives */
    unsigned seen = 0u;
    for (int look = 0; look < 4; ++look) {
        ui_theme_set((look & 1) != 0 ? UI_THEME_LIGHT : UI_THEME_DARK);
        ui_text_set_language((look & 2) != 0 ? UI_LANG_DE : UI_LANG_EN);
        for (size_t i = 0; i < sizeof(st) / sizeof(st[0]); ++i) {
            rx_chip(i == 15u);
            settings_set(SET_HW_STOP, i == 14u ? 1.0f : 0.0f);
            /* The 4S LiPo watch's sign on the plain row. */
            pack_watch_reset();
            ui_router_goto(SCREEN_OVERVIEW);
            for (uint32_t t = 0u; i == 0u && t <= 3u; ++t) {
                pack_watch_tick(true, 11600u, t * 1000u);
            }
            ui_band_render(&c, "X", true, &st[i], NULL, false,
                           UI_BAND_GUIDE_NONE);
            for (int k = UI_BAND_CHIP_NONE + 1; k < UI_BAND_CHIP_COUNT; ++k) {
                gfx_rect_t r;
                gfx_color_t fill;
                if (!ui_band_chip_rect(&st[i], (ui_band_chip_t)k, &r)) {
                    continue;
                }
                CHECK(ui_band_chip_colors(&st[i], (ui_band_chip_t)k, &fill,
                                          NULL));
                seen |= 1u << k;
                int lo, hi;
                chip_ink(&c, r, fill, &lo, &hi);
                const int right = r.w - 1 - hi;
                if (hi < 0 || abs(lo - right) > 3) {
                    T_FAIL("status %d, look %d, chip %d: %dpx left, %dpx "
                           "right", (int)i, look, k, lo, right);
                }
            }
        }
    }
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    rx_chip(false);
    pack_watch_reset();
    /* None was left out. */
    for (int k = UI_BAND_CHIP_NONE + 1; k < UI_BAND_CHIP_COUNT; ++k) {
        if ((seen & 1u << k) == 0u) {
            T_FAIL("chip %d is not measured", k);
        }
    }
}

TEST_CASE(the_last_letter_stands_off_the_round_end)
{
    ui_bench_status_t st;
    gfx_rect_t r;

    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.supply[0] = on_at(7400u, false);
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_SUPPLY, &r));
    /* 22px, 7 cells of 10, 8px. */
    CHECK_EQ(r.w, 22 + 70 + 8);
}

int main(void)
{
    settings_init();
    ui_theme_set(UI_THEME_DARK);
    RUN(a_read_shows_on_with_its_voltage_and_off);
    RUN(stopped_reads_are_unknown_and_never_off);
    RUN(a_ports_power_cycle_leaves_no_gap);
    RUN(a_stop_in_a_ports_session_shows_off_at_once);
    RUN(an_off_in_a_connects_off_time_shows_at_once);
    RUN(an_off_ends_the_ports_5v_as_well);
    RUN(the_voltage_moves_in_steps_of_100mv);
    RUN(the_supply_page_reads_as_the_iomcu_reports_it);
    RUN(the_ports_5v_bridges_one_lost_read);
    RUN(the_nodes_rail_follows_its_frame);
    RUN(a_batch_by_grant_shows_the_rail_of_each_port);
    RUN(a_pd_mini_switched_off_in_setup_keeps_its_live_output);
    RUN(a_packed_output_reads_back);
    RUN(only_a_read_or_no_supply_makes_an_output_off_as_read);
    RUN(the_text_names_every_voltage_and_the_unknown);
    RUN(every_row_keeps_the_state_the_link_and_the_supply);
    RUN(the_run_clock_gives_way_first);
    RUN(the_chip_is_red_and_the_band_key_moves_with_it);
    RUN(what_is_on_has_a_red_edge_and_a_bolt);
    RUN(an_output_that_does_not_answer_hides_no_bolt);
    RUN(nothing_given_is_nothing_shown);
    RUN(on_without_a_reading_shows_no_voltage);
    RUN(the_box_of_a_nodes_port_names_a_rail_that_starts);
    RUN(the_box_names_the_button_that_works_now);
    RUN(the_box_has_one_line_an_output);
    RUN(every_chips_word_stands_in_its_middle);
    RUN(the_last_letter_stands_off_the_round_end);
    return test_summary("band_supply");
}
