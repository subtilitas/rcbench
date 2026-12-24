/**
 * @file panel_band.c
 * @brief The supply outputs the status band shows.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_band.h"

#include <math.h>
#include <stdatomic.h>
#include <string.h>

#include "band_supply_src.h"
#include "panel.h"
#include "panel_rio_prog.h"

/** @brief The outputs as last stepped, band_supply_pack()'s words. */
static atomic_uint s_band_supply[BAND_SUPPLY_COUNT];
/** @brief The trackers; MAIN and PROG5V the control task's, NODE the `blec`
 *         task's. */
static band_supply_track_t s_track[BAND_SUPPLY_COUNT];
static uint32_t s_offs;       /**< the operator's OFFs, counted; control task */
static uint32_t s_node_offs;  /**< OFFs of the node's rail seen owed; `blec` */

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
    band_supply_in_t in;

    if (s_supply_is_real) {
        band_supply_from_page(&s_supply_link,
                              s_offs + s_supply_stops_served
                                  + (uint32_t)atomic_load(&s_errors_found),
                              now, &in);
    } else {
        /* The model answers at every step.  With an IOmcu on the link and
         * no PD mini set up its output is no output of the bench. */
        memset(&in, 0, sizeof(in));
        in.fitted = !s_link_is_up;
        in.fresh  = true;
        in.on     = s_supply.output;
        in.has_mv = true;
        in.mv     = (uint16_t)lroundf(fmaxf(s_supply.v, 0.0f) * 1000.0f);
    }
    step(BAND_SUPPLY_MAIN, &in, now);
    band_supply_from_prog(&s_psup_link, s_link_is_up, &in);
    step(BAND_SUPPLY_PROG5V, &in, now);
}

void panel_band_supply_off(void)
{
    ++s_offs;
}

void panel_band_node(const srv_node_t *c, uint32_t now)
{
    band_supply_in_t in;

    if (c->rail_off_due) {
        ++s_node_offs;
    }
    band_supply_from_node(c, panel_rio_prog_held(),
                          s_node_offs + c->stop_seq + c->safes, now, &in);
    step(BAND_SUPPLY_NODE, &in, now);
}

void panel_band_supply(band_supply_t *out)
{
    for (int i = 0; i < (int)BAND_SUPPLY_COUNT; ++i) {
        out[i] = band_supply_unpack((uint32_t)atomic_load(&s_band_supply[i]));
    }
}
