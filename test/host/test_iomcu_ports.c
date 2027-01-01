/**
 * @file
 * @brief The calls the IOmcu makes over its programmer families
 *         (firmware/iomcu/src/iomcu_ports.c), compiled here as they stand, on
 *         the real ports and pages.
 *
 * iomcu.h is left out for the state it declares and the board's answers, which
 * this file gives.
 *
 *
 * Under test: ports_exclusive() hands every family and the receiver page
 * each of what the bench says (a receiver session, a firmware update, a PD
 * mini not attached, a BEC, a port the rail refuses), and freezes PROG, TONE
 * and the SUPPLY wiring for the sessions that need it; ports_step() stops an
 * ESC and a YGE session, and no servo's, when an update starts, and hands on
 * the clock, the heartbeat and a stop; ports_armed() reaches every family;
 * ports_tell_supply() tells the SUPPLY page and PROG_SUPPLY the hold and the
 * write, and the node's rail once; ports_wire(), ports_slot_held() and
 * ports_quiet().
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "bustel_port.h"
#include "esc_port.h"
#include "hitec_port.h"
#include "kst_port.h"
#include "link_pages_bustel.h"
#include "link_pages_esc.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "link_pages_rx.h"
#include "link_pages_supply.h"
#include "link_pages_yge.h"
#include "prog_port.h"
#include "prog_supply.h"
#include "rx_port.h"
#include "supply_page.h"
#include "tone_page.h"
#include "wire_set.h"
#include "yge_port.h"

/* iomcu.h: the state main.c defines, and what the board answers. */
#define IOMCU_H

static uint32_t      s_now_ms = 1000u;
static kst_port_t    s_kst;
static hitec_port_t  s_hitec;
static esc_port_t    s_esc;
static yge_port_t    s_yge;
static rx_port_t     s_rx_port;
static bustel_port_t s_bustel;
static prog_port_t   s_prog;
static tone_page_t   s_tone;
static supply_page_t s_supply;
static prog_supply_t s_psup;
static bool          s_supply_attach;
static bool          s_pd_open;

/** @brief The board's answers. */
static struct {
    uint8_t  rail;
    bool     bec;
    bool     update;
    unsigned told;
} g_board;

static uint8_t rsn_prog_refused(void)
{
    return g_board.rail;
}

static bool rsn_esc_refused(void)
{
    return g_board.bec;
}

static void rsn_prog_tell(void)
{
    ++g_board.told;
}

static bool update_hw_holds_arm(void)
{
    return g_board.update;
}

/** @brief What each family's step was called with, in the order called. */
static struct {
    wire_family_t who;
    bool          safe;
    bool          stop;
    uint32_t      now;
} g_step[8];
static unsigned g_steps;

static void step_seen(wire_family_t who, bool safe, bool stop, uint32_t now)
{
    if (g_steps < 8u) {
        g_step[g_steps].who = who;
        g_step[g_steps].safe = safe;
        g_step[g_steps].stop = stop;
        g_step[g_steps].now = now;
    }
    ++g_steps;
}

#define kst_port_step(p, safe, stop, now) step_seen(WIRE_KST, safe, stop, now)
#define hitec_port_step(p, safe, stop, now) \
    step_seen(WIRE_HITEC, safe, stop, now)
#define esc_port_step(p, safe, stop, now) step_seen(WIRE_ESC, safe, stop, now)
#define yge_port_step(p, safe, stop, now) step_seen(WIRE_YGE, safe, stop, now)

static void ports_facts(wire_facts_t f[WIRE_COUNT]);
static uint8_t ports_quiet(void);
static bool ports_slot_held(void);
static uint8_t ports_wire(void);
static void ports_exclusive(void);
static void ports_armed(bool armed);
static void ports_step(bool safe, bool stop, bool update, uint32_t now);
static wire_supply_t ports_supply(void);
static void ports_tell_supply(void);

/* NOLINTNEXTLINE(bugprone-suspicious-include) */
#include "../../firmware/iomcu/src/iomcu_ports.c"

/** @brief Every port free, every page as after a start, the board quiet. */
static void fresh(void)
{
    memset(&s_kst, 0, sizeof(s_kst));
    memset(&s_hitec, 0, sizeof(s_hitec));
    memset(&s_esc, 0, sizeof(s_esc));
    memset(&s_yge, 0, sizeof(s_yge));
    memset(&s_rx_port, 0, sizeof(s_rx_port));
    memset(&s_bustel, 0, sizeof(s_bustel));
    memset(&s_prog, 0, sizeof(s_prog));
    memset(&s_tone, 0, sizeof(s_tone));
    memset(&s_supply, 0, sizeof(s_supply));
    memset(&s_psup, 0, sizeof(s_psup));
    s_psup.pin = LINK_PS_NO_PIN;
    s_supply_attach = false;
    s_pd_open = false;
    memset(&g_board, 0, sizeof(g_board));
    g_steps = 0u;
}

/** @brief A session of one family on programming port 1, writing. */
static void hold(wire_family_t who)
{
    switch (who) {
    case WIRE_KST:
        s_kst.state = (uint8_t)LINK_KST_PROGRAMMING;
        s_kst.port = 1u;
        s_kst.has_pin = 1u;
        s_kst.tail = 1u;
        break;
    case WIRE_HITEC:
        s_hitec.state = (uint8_t)LINK_HITEC_OPEN;
        s_hitec.port = 1u;
        s_hitec.has_pin = 1u;
        s_hitec.more = 1u;
        break;
    case WIRE_ESC:
        s_esc.state = (uint8_t)LINK_ESC_OPEN;
        s_esc.target = (uint16_t)LINK_EW_TARGET_PORT | 1u;
        s_esc.has_pin = true;
        s_esc.tail = true;
        break;
    case WIRE_YGE:
        s_yge.state = (uint8_t)LINK_YGE_OPEN;
        s_yge.port = 1u;
        s_yge.has_pin = true;
        s_yge.ses.wrote = true;
        s_yge.ses.state = OY_ST_WRITE;
        break;
    case WIRE_COUNT:
    default:
        break;
    }
}

/** @brief Whether every wire page refuses every programming port. */
static bool all_refused(void)
{
    return s_kst.other == 0xFFu && s_hitec.other == 0xFFu
           && s_esc.other != 0u && (s_yge.other & YGE_PORT_OTHER_ALL) != 0u;
}

/** @brief Whether none refuses any. */
static bool none_refused(void)
{
    return s_kst.other == 0u && s_hitec.other == 0u && s_esc.other == 0u
           && s_yge.other == 0u;
}

TEST_CASE(the_bench_reaches_every_familys_mask)
{
    fresh();
    ports_exclusive();
    CHECK(none_refused());
    CHECK_EQ(s_rx_port.other, 0u);
    /* A firmware update: every wire page, the receiver's too. */
    g_board.update = true;
    ports_exclusive();
    CHECK(all_refused());
    CHECK(s_rx_port.other != 0u);
    /* The receiver page holds a port: every page but its own. */
    fresh();
    s_rx_port.state = (uint8_t)LINK_RX_RUN;
    ports_exclusive();
    CHECK(all_refused());
    CHECK_EQ(s_rx_port.other, 0u);
    CHECK(s_bustel.other >= 0x10u);
    /* The telemetry sensor's page holds one: the same, the other way. */
    fresh();
    s_bustel.state = (uint8_t)LINK_BT_IDLE;
    ports_exclusive();
    CHECK(all_refused());
    CHECK(s_rx_port.other >= RX_PORT_OTHER_SERVO);
    CHECK_EQ(s_bustel.other, 0u);
    /* A PD mini wiring saved and not attached: the ESC families. */
    fresh();
    s_supply_attach = true;
    ports_exclusive();
    CHECK(s_esc.other != 0u);
    CHECK_EQ(s_yge.other, YGE_PORT_OTHER_ATTACH);
    CHECK_EQ(s_kst.other | s_hitec.other | s_rx_port.other, 0u);
    s_pd_open = true;                   /* attached */
    ports_exclusive();
    CHECK(none_refused());
    /* The rail refuses port 2: the families on programming ports. */
    fresh();
    g_board.rail = 0x04u;
    ports_exclusive();
    CHECK_EQ(s_kst.other, 0x04u);
    CHECK_EQ(s_hitec.other, 0x04u);
    CHECK_EQ(s_yge.other, 0x04u);
    CHECK_EQ(s_rx_port.other, 0x04u);
    CHECK_EQ(s_bustel.other, 0x04u);
    CHECK_EQ(s_esc.other, 0u);
    /* And a session on an output: the ESC wire's. */
    fresh();
    g_board.bec = true;
    ports_exclusive();
    CHECK(s_esc.other != 0u);
    CHECK_EQ(s_kst.other | s_hitec.other | s_yge.other, 0u);
}

TEST_CASE(a_session_reaches_the_others_and_freezes_what_it_needs_back)
{
    for (unsigned who = 0u; who < (unsigned)WIRE_COUNT; ++who) {
        const bool esc = who == (unsigned)WIRE_ESC || who == (unsigned)WIRE_YGE;

        fresh();
        hold((wire_family_t)who);
        ports_exclusive();
        CHECK_EQ(s_kst.other, who == (unsigned)WIRE_KST ? 0u
                              : esc                     ? 0xFFu : 0x02u);
        CHECK_EQ(s_hitec.other, who == (unsigned)WIRE_HITEC ? 0u
                                : esc                       ? 0xFFu : 0x02u);
        CHECK_EQ(s_esc.other != 0u, who != (unsigned)WIRE_ESC);
        CHECK_EQ(s_yge.other != 0u, who != (unsigned)WIRE_YGE);
        CHECK(s_rx_port.other != 0u);
        CHECK(s_bustel.other != 0u);
        CHECK_EQ(s_prog.frozen, who == (unsigned)WIRE_ESC);
        CHECK_EQ(s_tone.frozen, who == (unsigned)WIRE_ESC);
        CHECK_EQ(s_supply.wire_frozen, esc);
        CHECK_EQ(ports_slot_held(), who == (unsigned)WIRE_ESC);
        CHECK_EQ(ports_quiet(), 0x02u);
        CHECK_EQ(ports_wire(), 0x02u);
        /* And let go again. */
        s_kst.state = (uint8_t)LINK_KST_PWM;
        s_hitec.state = (uint8_t)LINK_HITEC_FREE;
        s_esc.state = (uint8_t)LINK_ESC_FREE;
        s_yge.state = (uint8_t)LINK_YGE_FREE;
        ports_exclusive();
        CHECK(none_refused());
        CHECK(!s_prog.frozen);
        CHECK(!s_tone.frozen);
        CHECK(!s_supply.wire_frozen);
        CHECK_EQ(ports_quiet(), 0u);
        CHECK_EQ(ports_wire(), 0x02u);  /* the driver still has the pin */
    }
    /* The receiver's line: its pin and no quiet port. */
    fresh();
    s_rx_port.port = 3u;
    s_rx_port.has_pin = true;
    CHECK_EQ(ports_wire(), 0x08u);
    CHECK_EQ(ports_quiet(), 0u);
    /* And the telemetry sensor's. */
    fresh();
    s_bustel.port = 2u;
    s_bustel.has_pin = true;
    CHECK_EQ(ports_wire(), 0x04u);
    CHECK_EQ(ports_quiet(), 0u);
}

TEST_CASE(an_update_that_starts_stops_the_esc_families_alone)
{
    for (unsigned c = 0u; c < 8u; ++c) {
        const bool safe = (c & 1u) != 0u;
        const bool stop = (c & 2u) != 0u;
        const bool update = (c & 4u) != 0u;

        fresh();
        ports_step(safe, stop, update, 77u);
        CHECK_EQ(g_steps, (unsigned)WIRE_COUNT);
        for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
            const bool esc = i == (unsigned)WIRE_ESC || i == (unsigned)WIRE_YGE;

            CHECK_EQ(g_step[i].who, i);
            CHECK_EQ(g_step[i].safe, safe);
            CHECK_EQ(g_step[i].stop, stop || (update && esc));
            CHECK_EQ(g_step[i].now, 77u);
        }
    }
}

TEST_CASE(the_arm_reaches_every_family)
{
    fresh();
    ports_armed(true);
    CHECK(s_kst.armed != 0u);
    CHECK(s_hitec.armed != 0u);
    CHECK(s_esc.armed);
    CHECK(s_yge.armed);
    ports_armed(false);
    CHECK(s_kst.armed == 0u);
    CHECK(s_hitec.armed == 0u);
    CHECK(!s_esc.armed);
    CHECK(!s_yge.armed);
}

TEST_CASE(the_supplies_hear_of_the_hold_and_of_the_write)
{
    for (unsigned who = 0u; who <= (unsigned)WIRE_COUNT; ++who) {
        const bool one = who < (unsigned)WIRE_COUNT;
        const bool esc = who == (unsigned)WIRE_ESC || who == (unsigned)WIRE_YGE;

        /* The ports run from the PD mini. */
        fresh();
        hold((wire_family_t)who);
        ports_tell_supply();
        CHECK_EQ(s_supply.held, one);
        CHECK_EQ(s_supply.writing, one);
        CHECK_EQ(s_psup.held, esc);
        CHECK(!s_psup.writing);
        CHECK_EQ(g_board.told, 1u);
        /* And from a supply of their own. */
        fresh();
        s_psup.pin = 5u;
        hold((wire_family_t)who);
        ports_tell_supply();
        CHECK_EQ(s_supply.held, esc);
        CHECK_EQ(s_supply.writing, esc);
        CHECK_EQ(s_psup.held, one);
        CHECK_EQ(s_psup.writing, one && !esc);
    }
}

int main(void)
{
    RUN(the_bench_reaches_every_familys_mask);
    RUN(a_session_reaches_the_others_and_freezes_what_it_needs_back);
    RUN(an_update_that_starts_stops_the_esc_families_alone);
    RUN(the_arm_reaches_every_family);
    RUN(the_supplies_hear_of_the_hold_and_of_the_write);
    return test_summary("iomcu_ports");
}
