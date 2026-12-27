/**
 * @file
 * @brief What panel_kst.c, panel_hitec.c, panel_esc.c and panel_yge.c reach of
 *         the panel, for test_panel_prog_order.c: the control task's objects.
 *
 * SPDX-License-Identifier: MIT
 */
#include "arming.h"
#include "bind_link.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "hitec_rx_link.h"
#include "link_host.h"
#include "link_port.h"
#include "outputs.h"
#include "panel_bench.h"
#include "panel_kst.h"
#include "panel_link.h"
#include "panel_outputs.h"
#include "panel_services.h"
#include "panel_snap.h"
#include "panel_supply.h"
#include "prog_link.h"
#include "prog_supply_link.h"
#include "storage.h"
#include "supply.h"
#include "supply_link.h"

arming_t s_arm;
atomic_uint s_errors_found;
hitec_rx_link_t s_hitec_rx_link;
atomic_uint s_hitec_rx_want;
link_host_t s_host;
QueueHandle_t s_kst_q;
outputs_t s_out;
bind_reading_t s_outputs_read;
prog_link_t s_prog_link;
prog_supply_link_t s_psup_link;
atomic_bool s_psup_owns;
SemaphoreHandle_t s_snap_lock;
supply_state_t s_supply;
bool s_supply_is_real;
supply_link_t s_supply_link;
panel_snap_t s_snap;
const link_port_t k_port = { 0 };

bool prog_cuts_moved(prog_cuts_t *c)
{
    (void)c;
    return false;
}
void prog_hold_look(void) { }
uint32_t prog_offs_asked(void) { return 0u; }
bool prog_start_refused_upd(void) { return false; }
card_state_t storage_card_state(void) { return CARD_STATE_NONE; }
bool storage_mounted(void) { return false; }
