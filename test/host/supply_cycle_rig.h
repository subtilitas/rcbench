/**
 * @file
 * @brief The PD mini as a programming port's power cycle moves it and as the
 *         panel follows it, for the suites that leave a screen at every instant
 *         of a cycle (test_supply_cycle_*.c).
 *
 * The IOmcu's half is the SUPPLY page itself (shared/outputs/supply_page.c)
 * with a module that does what it is asked SUP_LAG_MS late, told of the
 * port's hold and write each ms as firmware/iomcu/src/main.c does.  The
 * panel's half is supply_link.c read every 100ms, the control task's copy of
 * the output as firmware/panel/main/panel_supply.c keeps it, a sample of it
 * for the screen every 50ms, and SUPPLY's screen with the owner's rules
 * (supply_own.c) as the render loop feeds it.  Where the read and the sample
 * fall against the cycle is the case's: sup_start().
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "greatest.h"

#include "link_pages_supply.h"
#include "link_version.h"
#include "outputs.h"
#include "pdmini.h"
#include "supply_link.h"
#include "supply_page.h"
#include "supply_screen.h"
#include "../../shared/ui/supply/supply_screen_test.h"

#define SUP_LAG_MS    20u    /* the module does what it is asked this late */
#define SUP_READ_MS   100u   /* the panel's read of the page               */
#define SUP_SAMPLE_MS 50u    /* the control task's sample for the screen   */

static struct {
    /* The IOmcu. */
    outputs_t     out;
    supply_page_t pg;
    pdmini_t      drv;
    uint32_t      moved_ms;     /* when the module was last asked otherwise */
    bool          moving;
    bool          beat;
    unsigned      ons, refused; /* the port's ONs, and those not taken      */
    /* The panel's control task. */
    supply_link_t l;
    uint8_t       minor;        /* the IOmcu's protocol minor               */
    bool          on;           /* s_supply_on                              */
    uint32_t      read_at, sample_at;   /* the phases                       */
    /* On their way to the control task and to the screen. */
    supply_cmd_t  cmd;
    bool          has_cmd;
    bool          item, has_item;
    unsigned      offs;         /* OFFs the screen asked: prog_offs_asked() */
    unsigned      offs_seen;    /* ... as the programmer's link last had it */
} sup;

/* The port's view of the supply and its request (supply_page_port_view(),
 * supply_page_port_set()). */
static inline void sup_view(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    supply_page_port_view(&sup.pg, out);
}

static inline bool sup_set(bool on, uint16_t mv, uint16_t ma)
{
    const bool taken = supply_page_port_set(&sup.pg, on, mv, ma, sup.beat);

    sup.ons += on ? 1u : 0u;
    sup.refused += (on && !taken) ? 1u : 0u;
    return taken;
}

/* One ms of the IOmcu: the hold and the write told, the page's step, the
 * module SUP_LAG_MS behind it. */
static inline void sup_iomcu_ms(uint32_t ms, bool held, bool writing)
{
    supply_page_hold(&sup.pg, held);
    supply_page_port_writes(&sup.pg, writing);
    supply_page_port_frame(&sup.pg, false, ms);
    if (sup.drv.st.output != sup.drv.want_output) {
        if (!sup.moving) {
            sup.moving = true;
            sup.moved_ms = ms;
        } else if (ms - sup.moved_ms >= SUP_LAG_MS) {
            sup.moving = false;
            sup.drv.st.output = sup.drv.want_output;
        }
    } else {
        sup.moving = false;
    }
    sup.drv.st.set_mv = sup.drv.want_mv;
    sup.drv.st.set_ma = sup.drv.want_ma;
    ++sup.drv.st.samples;
    supply_page_step(&sup.pg, sup.beat, &sup.drv);
}

/* supply_switch() of the control task. */
static inline void sup_switch(bool on)
{
    if (sup.on == on) {
        return;
    }
    sup.on = on;
    supply_link_command(&sup.l, on, sup.l.mv, sup.l.ma);
}

/* supply_adopt() of the control task. */
static inline void sup_adopt(void)
{
    bool on;
    uint16_t mv, ma;

    if (supply_link_adopted(&sup.l, &on, &mv, &ma)) {
        sup_switch(on);
    }
}

/* One pass of the control task, every 5ms: the screen's command
 * (apply_supply_cmd()), the sample, the page written and read
 * (supply_link_service()). */
static inline void sup_control_pass(uint32_t ms)
{
    uint8_t off, n;
    uint16_t regs[LINK_SP_COUNT];

    if (sup.has_cmd) {
        sup.has_cmd = false;
        if (sup.cmd.off) {
            sup_switch(false);
            supply_link_ask_off(&sup.l, sup.minor);
        } else if (sup.cmd.on) {
            sup_switch(true);
        }
    }
    if ((ms + sup.sample_at) % SUP_SAMPLE_MS < 5u) {
        sup.item = sup.on;
        sup.has_item = true;
    }
    for (unsigned k = 0; k < 3u; ++k) {
        if (supply_link_next(&sup.l, &off, &n, regs) == SUPPLY_LINK_W_NONE) {
            break;
        }
        supply_link_written(&sup.l,
                            supply_page_write(&sup.pg, off, n, regs, &sup.out,
                                              sup.beat));
    }
    if ((ms + sup.read_at) % SUP_READ_MS < 5u) {
        supply_page_read(&sup.pg, 0u, LINK_SP_COUNT, regs);
        supply_link_read(&sup.l, regs, ms);
        sup_adopt();
    }
    const uint16_t seen = supply_link_events(&sup.l);
    if ((seen & (SUPPLY_LINK_EV_ON_LOST | SUPPLY_LINK_EV_TRIPPED
                 | SUPPLY_LINK_EV_SAGGED | SUPPLY_LINK_EV_ON_REFUSED)) != 0u) {
        sup_switch(false);
    }
}

/* Whether an OFF was asked since the last call: prog_cuts_moved(), for the
 * link's start on its way. */
static inline bool sup_off_seen(void)
{
    const bool moved = sup.offs != sup.offs_seen;

    sup.offs_seen = sup.offs;
    return moved;
}

/* The render loop's frame up to the programmers' feeds: the sample on the
 * screen, the screen's command queued, an ON's way (panel_frame.c). */
static inline void sup_frame(void)
{
    supply_cmd_t c;

    if (sup.has_item) {
        sup.has_item = false;
        supply_screen_set_output(sup.item);
    }
    if (!sup.has_cmd && supply_screen_poll_cmd(&c)) {
        sup.cmd = c;
        sup.has_cmd = true;
        sup.offs += c.off ? 1u : 0u;
    }
    supply_screen_set_on_coming(sup.on || (sup.has_cmd && sup.cmd.on));
}

/* The SERVO screen's tick while it is shown (servo_screen_sweep.c): an
 * output a port switched on is SERVO's. */
static inline void sup_servo_tick(void)
{
    if (supply_screen_port_held()) {
        supply_screen_claim(SUPPLY_BY_SERVO);
    }
}

/* The page says the output is asked on, or the module still gives it. */
static inline bool sup_out_on(void)
{
    return sup.pg.regs[LINK_SP_OUTPUT] != 0u || sup.drv.st.output;
}

/* A bench at @p ms with the PD mini wired and answering, on at @p mv and
 * @p ma from screen @p by, off for SUPPLY_BY_NONE; the page is read
 * @p read_at and the output sampled @p sample_at ms into their periods. */
static inline void sup_start(uint32_t ms, supply_by_t by, uint16_t mv, uint16_t ma,
                             uint32_t read_at, uint32_t sample_at)
{
    static const uint16_t k_wiring[4] = { 1u, 8u, 9u, 1u };
    static const supply_wiring_t k_w = { true, 8, 9, 1u };
    const bool on = by != SUPPLY_BY_NONE;

    memset(&sup, 0, sizeof(sup));
    sup.beat = true;
    sup.minor = LINK_PROTOCOL_MINOR;
    sup.read_at = read_at;
    sup.sample_at = sample_at;
    outputs_init(&sup.out, 0u);
    outputs_reserve_pins(&sup.out, (uint64_t)1u << 3);
    supply_page_init(&sup.pg);
    pdmini_init(&sup.drv, NULL, 0u);
    sup.drv.answered = true;
    sup.drv.state_known = true;
    sup.drv.st.online = true;
    sup.drv.st.vin_mv = 20000u;
    CHECK_EQ(supply_page_write(&sup.pg, LINK_SP_ENABLE, 4u, k_wiring,
                               &sup.out, true), 0u);
    supply_link_init(&sup.l);
    supply_link_wire(&sup.l, &k_w);
    supply_link_command(&sup.l, false, mv, ma);
    for (uint32_t i = 0u; i < 1000u; ++i) {
        sup_iomcu_ms(ms + i, false, false);
        if (i % 5u == 0u) {
            sup_control_pass(ms + i);
        }
        if (i % 16u == 0u) {
            sup_frame();
        }
        if (i == 500u && on) {
            supply_screen_ask_on(by);
        }
    }
    CHECK_EQ(sup_out_on(), on);
    CHECK_EQ(supply_screen_output_on(), on);
    CHECK_EQ(supply_screen_owner(), by);
}

/* What came of SERVO left, over the cases of a test. */
typedef struct {
    unsigned n;             /* leaves tried                               */
    unsigned on;            /* ... with the output on at the end          */
    unsigned again_ms;      /* the longest an output off as SERVO was left
                               came on again, ms                          */
} sup_tally_t;

/* The bench run 4s after SERVO was left, @p was the output before it. */
static inline void sup_after_left(sup_tally_t *t, bool was,
                                  void (*run)(uint32_t ms))
{
    unsigned on_ms = 0u;

    for (unsigned i = 0u; i < 4000u; ++i) {
        run(1u);
        on_ms += sup_out_on() ? 1u : 0u;
    }
    ++t->n;
    t->on += sup_out_on() ? 1u : 0u;
    if (!was && on_ms > t->again_ms) {
        t->again_ms = on_ms;
    }
}

/* A person's OUTPUT OFF at a time of a cycle and what came after it. */
typedef struct {
    unsigned n;             /* OFFs tried                                 */
    unsigned off;           /* ... with the output off as it was tapped   */
    unsigned again;         /* ... after which an ON was taken            */
    unsigned on;            /* ... with the output on at the end          */
    unsigned unsaid;        /* ... in a CONNECT whose page names no OFF   */
} sup_off_tally_t;

/* OUTPUT OFF tapped now and the bench run 6s: no ON is taken after it. */
static inline void sup_person_off(sup_off_tally_t *t, void (*run)(uint32_t ms))
{
    const bool was = sup_out_on();

    supply_screen_ask_off();
    run(30u);                           /* the OFF on its way */
    const unsigned taken = sup.ons - sup.refused;

    run(6000u);
    ++t->n;
    t->off += was ? 0u : 1u;
    /* run() goes through sup_set(), which cppcheck does not follow. */
    /* cppcheck-suppress knownConditionTrueFalse */
    t->again += sup.ons - sup.refused != taken ? 1u : 0u;
    t->on += sup_out_on() ? 1u : 0u;
}
