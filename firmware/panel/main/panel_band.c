/**
 * @file panel_band.c
 * @brief The supply outputs the status band shows.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_band.h"

#include <stdatomic.h>

#include "band_supply_src.h"
#include "panel_link.h"
#include "panel_rio_prog.h"
#include "panel_supply.h"
#include "panel_time.h"

/** @brief The outputs as last stepped, band_supply_pack()'s words. */
static atomic_uint s_band_supply[BAND_SUPPLY_COUNT];
/** @brief The trackers; MAIN and PROG5V the control task's, NODE the `blec`
 *         task's. */
static band_supply_track_t s_track[BAND_SUPPLY_COUNT];

/**
 * @brief Step one output and store it for the frame task.
 * @param id  the output
 * @param in  its facts
 * @param now the clock
 */
static void step(band_supply_id_t id, const band_supply_in_t *in,
                 uint32_t now)
{
    band_supply_step(&s_track[id], in, now);
    atomic_store(&s_band_supply[id],
                 (unsigned)band_supply_pack(&s_track[id].out));
}

/* Out of line: supply_step() can run inside an exchange's wait, deep on the
 * control task's stack. */
__attribute__((noinline)) void panel_band_supply_step(void)
{
    const uint32_t now = now_ms();
    /* What ends a programmer's session, as prog_cuts_moved() counts it, and
     * the stops. */
    const uint32_t offs = prog_offs_asked() + s_supply_stops_served
                          + (uint32_t)atomic_load(&s_errors_found);
    band_supply_in_t in;

    band_supply_main(&s_supply_link, s_supply_is_real, &s_supply, s_link_is_up,
                     offs, now, &in);
    step(BAND_SUPPLY_MAIN, &in, now);
    band_supply_from_prog(&s_psup_link, offs, s_link_is_up, &in);
    step(BAND_SUPPLY_PROG5V, &in, now);
}

void panel_band_node(const srv_node_t *c, uint32_t now)
{
    band_supply_in_t in;

    /* stop_seq: the panel's stops and errors as the node takes them. */
    band_supply_from_node(c, panel_rio_prog_held(),
                          prog_offs_asked() + c->stop_seq, now, &in);
    step(BAND_SUPPLY_NODE, &in, now);
}

void panel_band_supply(band_supply_t *out)
{
    for (int i = 0; i < (int)BAND_SUPPLY_COUNT; ++i) {
        out[i] = band_supply_unpack((uint32_t)atomic_load(&s_band_supply[i]));
    }
}
