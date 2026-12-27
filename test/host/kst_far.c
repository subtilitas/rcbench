/**
 * @file kst_far.c
 * @brief kst_far.h on kst_rig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "kst_far.h"

#include "kst_rig.h"
#include "link_pages_kst.h"
#include "link_version.h"

void kst_far_fresh(void)
{
    rig_fresh();
    g_rig.rail = true;
    g_rig.on_rail = true;
    g_rig.sim.n_faults = 1u;
    g_rig.sim.fault[0] = (sim_fault_t){ .kind = SIM_ANY, .reg = -1,
                                         .count = ~0u,
                                         .action = SIM_F_DEAF };
    (void)rig_link_up(LINK_PROTOCOL_MINOR);
}

void kst_far_ms(void)
{
    rig_frame();
}

bool kst_far_busy(void)
{
    return kst_port_state(&g_rig.port) != LINK_KST_PWM;
}

unsigned kst_far_starts(void)
{
    return g_rig.starts;
}

uint16_t kst_far_page_mv(void)
{
    return kst_prog_supply_mv(kst_panel_model());
}

uint32_t kst_far_faults(void)
{
    return kst_link_faults(&g_rig.link);
}

void kst_far_fixed(bool fixed)
{
    g_rig.fixed = fixed;
}

void kst_far_supply(bool on, uint16_t mv)
{
    g_rig.sup_on = on;
    g_rig.sup_mv = mv;
}

bool kst_far_supply_on(void)
{
    return g_rig.sup_on;
}

uint16_t kst_far_supply_mv(void)
{
    return g_rig.sup_mv;
}
