/**
 * @file
 * @brief A YGE write and the panel's SUPPLY OFF on boards 1 and 2 (MAIN BENCH):
 *         the YGE_PROG page of shared/outputs/yge_port.c on the simulated ESC
 *         of oy_sim.h, its supply the PD mini of the SUPPLY page
 *         (shared/outputs/supply_page.c), as firmware/iomcu/src/iomcu_yge.c
 *         hooks it there (supply_page_port_view(), supply_page_port_set()) and
 *         main.c tells the page each pass (ports_tell_supply(), supply_pass()).
 *
 * The ESC has power while the page's port view reads on.
 *
 *
 * Under test: the panel's SUPPLY OFF while a YGE write runs reads OUTPUT 0
 * at once and keeps the PD mini on until the write ends, the write
 * completing with its value in the ESC; the PD mini off in the pass after
 * it; an OFF with the session READY and no write reaching the PD mini in
 * its pass; a STOP, a firmware update's hold (main.c passes it to the page
 * as a stop) and a lost heartbeat during a held write each switching the
 * PD mini off in their own pass.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_port_rig.h"
#include "prog_rail_rig.h"
#include "link_pages_supply.h"
#include "link_pages_yge.h"

static void b1_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    supply_page_port_view(&g_sp, out);
    g.v = *out;                 /* the ESC's power follows the view */
}

static bool b1_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    if (on) {
        g.ons++;
        g.on_mv = mv;
    } else {
        g.offs++;
    }
    supply_page_hold(&g_sp, yge_port_supply_hold(&g_p));
    const bool taken = supply_page_port_set(&g_sp, on, mv, ma, true);
    supply_page_port_view(&g_sp, &g.v);
    esc_follow_power();
    return taken;
}

/* The page with its supply on the PD mini, wired, answering, off. */
static void up(void)
{
    rig_up();
    g_p.hw.supply = b1_supply;
    g_p.hw.supply_set = b1_supply_set;
    rig_start(true, PROG_RAIL_NO_PORT, false);
}

/* 1ms as main.c runs it on boards 1 and 2: the page's step with
 * port_safe and port_stop (a STOP or update_hw_holds_arm()), then
 * ports_tell_supply() and supply_pass(): the hold and the write told, the
 * page's step with the heartbeat and the module. */
static void both_as(bool beat, bool stop)
{
    pass_as(beat, stop);
    supply_page_hold(&g_sp, yge_port_supply_hold(&g_p));
    supply_page_port_writes(&g_sp,
                            yge_port_writing(&g_p));
    sp_pass(beat);
    supply_page_port_view(&g_sp, &g.v);
    esc_follow_power();
}

static void both(void)
{
    both_as(true, false);
}

static void run_while_b1(link_yge_state_t st, unsigned ms)
{
    for (unsigned i = 0u; i < ms && yge_port_state(&g_p) == st; ++i) {
        both();
    }
}

/* Port 0 open, ENTER to READY, the table read. */
static void ready_read(void)
{
    up();
    open_port(0u);
    (void)cmd(LINK_YGE_OP_ENTER);
    run_while_b1(LINK_YGE_POWER_OFF, 5000u);
    run_while_b1(LINK_YGE_POWER_ON, 5000u);
    run_while_b1(LINK_YGE_RUN, 30000u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    CHECK(g.powered);
    (void)cmd(LINK_YGE_OP_READ);
    run_while_b1(LINK_YGE_RUN, 30000u);
    CHECK_EQ(result(), LINK_YGE_RESULT_DONE);
}

TEST_CASE(the_panels_supply_off_waits_for_a_yge_write)
{
    ready_read();
    draft_of(21u, 13u);
    (void)write_table(g_draft);
    for (int i = 0; i < 20000 && !yge_port_writing(&g_p); ++i) {
        both();
    }
    CHECK(yge_port_writing(&g_p));
    sp_panel_off();
    both();
    CHECK_EQ(g_sp.regs[LINK_SP_OUTPUT], 0u);    /* OUTPUT reads 0 at once */
    CHECK(supply_page_off_held(&g_sp));
    CHECK(pd_wants_on());                       /* held for the write */
    unsigned ms = 0u;
    while (ms < 20000u && yge_port_writing(&g_p)) {
        CHECK(pd_wants_on());
        CHECK(g.powered);
        both();
        ++ms;
    }
    CHECK(ms < SUPPLY_PAGE_WRITE_WAIT_MS);
    CHECK(!yge_port_writing(&g_p));
    run_while_b1(LINK_YGE_RUN, 30000u);
    CHECK_EQ(sim.table[21], 13u);
    both();
    CHECK(!pd_wants_on());                      /* off once it ended */
    CHECK(!supply_page_off_held(&g_sp));
}

TEST_CASE(the_panels_supply_off_without_a_write_is_at_once)
{
    ready_read();
    CHECK(!yge_port_writing(&g_p));
    sp_panel_off();
    both();
    CHECK(!pd_wants_on());
    CHECK(!supply_page_off_held(&g_sp));
}

/* The cuts that are not held: a STOP, a firmware update's hold, and a lost
 * heartbeat. */
typedef enum { CUT_STOP = 0, CUT_UPDATE, CUT_BEAT, CUT_KINDS } cut_kind_t;

TEST_CASE(a_stop_or_a_lost_heartbeat_ends_a_held_off_in_its_pass)
{
    for (unsigned kind = 0u; kind < (unsigned)CUT_KINDS; ++kind) {
        ready_read();
        draft_of(21u, 13u);
        (void)write_table(g_draft);
        for (int i = 0; i < 20000 && !yge_port_writing(&g_p); ++i) {
            both();
        }
        CHECK(yge_port_writing(&g_p));
        sp_panel_off();
        both();
        CHECK(supply_page_off_held(&g_sp));
        CHECK(pd_wants_on());
        /* STOP and the update's hold both reach the page as port_stop. */
        both_as(kind != (unsigned)CUT_BEAT, kind != (unsigned)CUT_BEAT);
        CHECK(!pd_wants_on());
        CHECK(!supply_page_off_held(&g_sp));
        CHECK(!yge_port_writing(&g_p));
        CHECK(flag(LINK_YP_F_STOPPED));
    }
}

int main(void)
{
    RUN(the_panels_supply_off_waits_for_a_yge_write);
    RUN(the_panels_supply_off_without_a_write_is_at_once);
    RUN(a_stop_or_a_lost_heartbeat_ends_a_held_off_in_its_pass);
    return test_summary("yge_supply_hold");
}
