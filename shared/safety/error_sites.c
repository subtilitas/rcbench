/**
 * @file
 * @brief Where the panel's control task finds an error, and what it does
 *        there.
 *
 * See error_sites.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "error_sites.h"

#include <stddef.h>
#include <string.h>

#include "link_pages_supply.h"

bool error_port_defers(bool supply_page, uint16_t far_minor)
{
    return supply_page && far_minor >= LINK_MINOR_PORT_CUT;
}

/**
 * @brief Whether a programming port holds the supply for error_stop(): a
 *        port holds the PD mini's output, and never the panel's model.
 *
 * @param b The bench.
 * @return true when a port holds the supply and the PD mini is in use.
 */
static bool port_holds(const error_bench_t *b)
{
    return b->port_holds && b->supply_real;
}

/**
 * @brief error_stop()'s answer as the steps the control task takes: DISARM,
 *        the output off, to an IOmcu of 4.31 with the PD mini in use the
 *        page's OFF whatever the panel reads of the output, and with the
 *        programming ports' own supply fitted that page's OFF.  Called for
 *        an error only.
 *
 * @param b The bench the answer was judged on.
 * @param e The answer.
 * @return The act, with no OFF first.
 */
static error_act_t act_of(const error_bench_t *b, error_stop_t e)
{
    error_act_t a = { false, false, false, false, false };

    a.disarm = e.disarm;
    a.supply_off = e.supply_off;
    a.cut = e.supply_off && b->supply_real
            && error_port_defers(b->supply_page, b->far_minor);
    /* Every error, whoever holds it: the IOmcu holds the OFF for a port's
     * write, so no write is cut. */
    a.prog_off = b->prog_supply;
    return a;
}

bool error_sites_keeps(const error_bench_t *b)
{
    return b != NULL && b->supply_on && port_holds(b)
           && !error_port_defers(b->supply_page, b->far_minor);
}

error_act_t error_sites_stop(const error_bench_t *b)
{
    const error_act_t none = { false, false, false, false, false };

    if (b == NULL) {
        return none;
    }
    return act_of(b, error_stop(b->live, b->supply_on, port_holds(b),
                                error_port_defers(b->supply_page,
                                                  b->far_minor)));
}

error_act_t error_sites_follow(error_watch_t *watch, uint32_t count,
                               const error_bench_t *b)
{
    const error_act_t none = { false, false, false, false, false };

    if (watch == NULL || b == NULL || watch->seen == count) {
        return none;
    }
    return act_of(b, error_stop_take(watch, count, b->live, b->supply_on,
                                     port_holds(b),
                                     error_port_defers(b->supply_page,
                                                       b->far_minor)));
}

error_remote_t error_sites_remote(error_watch_t *watch, uint32_t count,
                                  const error_bench_t *b)
{
    error_remote_t r;
    memset(&r, 0, sizeof r);
    if (watch == NULL || b == NULL || watch->seen == count) {
        return r;
    }
    r.act = error_sites_follow(watch, count, b);
    r.stop = true;
    error_step_t steps[ERROR_STEPS_MAX];
    r.log = error_act_steps(&r.act, steps) == 0u;
    return r;
}

error_act_t error_sites_cut(const error_bench_t *b)
{
    const error_act_t none = { false, false, false, false, false };

    if (b == NULL) {
        return none;
    }
    /* The rule on the bench as the OFF leaves it. */
    error_bench_t off = *b;
    off.supply_on = false;
    error_act_t a = error_sites_stop(&off);
    a.off_first = true;
    return a;
}

error_reading_t error_sites_reading(const error_bench_t *b, bool online,
                                    bool blind, error_reading_t *told,
                                    error_act_t *act)
{
    const error_act_t none = { false, false, false, false, false };

    if (act != NULL) {
        *act = none;
    }
    if (b == NULL || told == NULL || act == NULL) {
        return ERROR_READING_NONE;
    }
    /* The model always answers, and a blind reading is the PD mini's. */
    error_reading_t r = ERROR_READING_NONE;
    if (!online && b->supply_on) {
        r = ERROR_READING_SILENT;
    } else if (b->supply_real && b->supply_on && blind) {
        r = ERROR_READING_BLIND;
    }
    /* A fault a port's supply keeps stands from pass to pass: acted on and
     * named once, and again when the port lets go. */
    if (r == ERROR_READING_NONE
        || (r == *told && error_sites_keeps(b))) {
        *told = r;
        return ERROR_READING_NONE;
    }
    *told = r;
    *act = error_sites_stop(b);
    return r;
}

bool error_sites_page_keeps(const error_bench_t *b, bool far_off)
{
    if (b == NULL || far_off) {
        return false;
    }
    /* Judged on the page's command, which the panel may not have taken
     * yet: the output as the panel reads it is not asked. */
    error_bench_t on = *b;
    on.supply_on = true;
    return error_sites_keeps(&on);
}

uint8_t error_act_steps(const error_act_t *a,
                        error_step_t steps[ERROR_STEPS_MAX])
{
    if (a == NULL || steps == NULL) {
        return 0u;
    }
    uint8_t n = 0u;
    if (a->off_first || a->disarm || a->supply_off || a->cut
        || a->prog_off) {
        steps[n++] = ERROR_STEP_STOP_LATCH;
    }
    if (a->off_first) {
        steps[n++] = ERROR_STEP_SUPPLY_OFF;
    }
    if (a->disarm) {
        steps[n++] = ERROR_STEP_DISARM;
    }
    if (a->supply_off) {
        steps[n++] = ERROR_STEP_SUPPLY_OFF;
    }
    if (a->cut) {
        steps[n++] = ERROR_STEP_CUT;
    }
    if (a->prog_off) {
        steps[n++] = ERROR_STEP_PROG_OFF;
    }
    return n;
}

bool error_card_rows_edge(bool open, bool was_failed, bool failed)
{
    return open && !was_failed && failed;
}

bool error_card_csv_edge(bool bad, bool failed_before, bool txt)
{
    return bad && !failed_before && !txt;
}

bool error_card_close_edge(bool bad, bool failed_before, bool report)
{
    return bad && !failed_before && !report;
}
