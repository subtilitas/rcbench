/**
 * @file
 * @brief A plane's batch, step by step.  See plane_batch.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch.h"

#include <string.h>

/* -------------------------------------------------------------- the order */

bool plane_batch_takes(const plane_t *p, plane_key_t key, plane_run_t run)
{
    plane_pos_info_t i;
    return plane_pos_info(p, key, &i)
           && (run != PLANE_RUN_RUDDER_AUTO || i.hinge);
}

/**
 * @brief Whether a run at a position needs the plane on its side.
 * @param p the plane
 * @param key the position
 * @param run the run
 * @return true for RUDDER AUTO on a surface that stands upright
 */
static bool on_side(const plane_t *p, plane_key_t key, plane_run_t run)
{
    plane_pos_info_t i;
    return run == PLANE_RUN_RUDDER_AUTO && plane_pos_info(p, key, &i)
           && i.vertical;
}

/**
 * @brief Whether a position has a port of those there are.
 * @param p the plane
 * @param key the position
 * @param ports how many ports the target has
 * @return false without a port, or with one past @p ports
 */
static bool has_port(const plane_t *p, plane_key_t key, unsigned ports)
{
    const unsigned port = p->pos[key].port;
    return port != PLANE_PORT_NONE && port <= ports;
}

size_t plane_batch_order(const plane_t *p, plane_run_t run, unsigned ports,
                         plane_key_t keys[PLANE_SHOWN_MAX])
{
    plane_key_t all[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, all);
    size_t k = 0u;
    for (unsigned part = 0u; part < 4u; ++part) {
        for (size_t i = 0u; i < n; ++i) {
            if (p->pos[all[i]].servo[0] == '\0'
                || on_side(p, all[i], run) != (part >= 2u)
                || has_port(p, all[i], ports) != (part % 2u == 0u)) {
                continue;
            }
            if (keys != NULL) {
                keys[k] = all[i];
            }
            ++k;
        }
    }
    return k;
}

/**
 * @brief The batch's order.
 * @param b the steps; the run and the ports are theirs
 * @param keys receives the positions
 * @return how many
 */
static size_t order(const plane_batch_t *b, plane_key_t keys[PLANE_SHOWN_MAX])
{
    return plane_batch_order(b->p, (plane_run_t)b->p->run, b->ports, keys);
}

/**
 * @brief Whether a position waits for its result.
 * @param b the steps
 * @param key the position
 * @return true for an open one that takes part in the run
 */
static bool open_at(const plane_batch_t *b, plane_key_t key)
{
    return b->p->pos[key].state == (uint8_t)PLANE_OPEN
           && plane_batch_takes(b->p, key, (plane_run_t)b->p->run);
}

/**
 * @brief Whether something is driven.
 * @param b the steps
 * @return true in CENTERING, FINING and RUNNING
 */
static bool driven(const plane_batch_t *b)
{
    return b->step == (uint8_t)PLANE_STEP_CENTERING
           || b->step == (uint8_t)PLANE_STEP_FINING
           || b->step == (uint8_t)PLANE_STEP_RUNNING;
}

/**
 * @brief The port a position's servo is plugged in at.
 * @param b the steps
 * @param key the position
 * @return the port, from 1; PLANE_PORT_NONE when it is in none
 */
static unsigned port_of(const plane_batch_t *b, plane_key_t key)
{
    for (unsigned i = 0u; i < b->ports && key < PLANE_KEYS; ++i) {
        if (b->at[i] == key) {
            return i + 1u;
        }
    }
    return PLANE_PORT_NONE;
}

/* -------------------------------------------------------------- the steps */

/**
 * @brief Ports about to be driven: those of them a person has to look at first
 *        are asked for.
 * @param b The steps.
 * @param ports Bit p - 1: port p.
 * @return whether there are any
 */
static bool look_first(plane_batch_t *b, uint16_t ports)
{
    b->due = (uint16_t)(b->wire & ports);
    if (b->due != 0u) {
        b->step = (uint8_t)PLANE_STEP_WIRE;
    }
    return b->due != 0u;
}

/**
 * @brief The bit of the port a position's servo is plugged in at; 0 without
 *        one.
 * @param b The steps.
 * @param key The position.
 * @return The bit.
 */
static uint16_t bit_of(const plane_batch_t *b, plane_key_t key)
{
    const unsigned port = port_of(b, key);
    return (uint16_t)(port != PLANE_PORT_NONE ? 1u << (port - 1u) : 0u);
}

/**
 * @brief The step a position needs first; the batch is there.
 * @param b the steps
 * @param key the position they go to
 */
static void settle(plane_batch_t *b, plane_key_t key)
{
    b->key = key;
    if (look_first(b, bit_of(b, key))) {
        return;                     /* nothing is driven before it is done */
    }
    if (b->p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
        && on_side(b->p, key, PLANE_RUN_RUDDER_AUTO) != b->side) {
        b->step = (uint8_t)PLANE_STEP_SIDE;
    } else if (port_of(b, key) == PLANE_PORT_NONE) {
        b->step = (uint8_t)PLANE_STEP_PLUG;
    } else if (b->fine[key]) {
        b->step = (uint8_t)PLANE_STEP_FINE;
    } else if (!b->centered[key]) {
        memset(b->waits, 0, sizeof(b->waits));
        b->waits[key] = true;
        b->all = false;
        b->step = (uint8_t)PLANE_STEP_CENTER;
    } else {
        b->step = (uint8_t)PLANE_STEP_READY;
        b->node_off = false;
    }
}

/**
 * @brief To another position: how the last run ended is no longer said.
 * @param b the steps
 * @param key the position
 */
static void go_to(plane_batch_t *b, plane_key_t key)
{
    if (key != b->key) {
        b->node_off = false;    /* it goes to the next surface anyway */
    }
    b->said = false;
    settle(b, key);
}

/**
 * @brief The next open position behind @p from, this one last; NONE without
 *         one.
 * @param b the steps
 * @param from the position behind which it looks; PLANE_K_NONE starts at the
 *             first
 * @return the position, in the batch's order and round at its end
 */
static plane_key_t open_after(const plane_batch_t *b, plane_key_t from)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = order(b, keys);
    size_t at = n - 1u;             /* from none: the first one is next */
    for (size_t i = 0u; i < n; ++i) {
        at = (keys[i] == from) ? i : at;
    }
    for (size_t i = 1u; i <= n; ++i) {
        const plane_key_t key = keys[(at + i) % n];
        if (open_at(b, key)) {
            return key;
        }
    }
    return PLANE_K_NONE;
}

/**
 * @brief To the next open position; END without one.
 * @param b the steps
 * @param from the position behind which it looks; PLANE_K_NONE starts at the
 *             first
 */
static void find_next(plane_batch_t *b, plane_key_t from)
{
    const plane_key_t key = open_after(b, from);
    if (key != PLANE_K_NONE) {
        go_to(b, key);
        return;
    }
    b->said = false;
    b->node_off = false;
    b->key = PLANE_K_NONE;
    b->step = (uint8_t)PLANE_STEP_END;
}

/**
 * @brief The first servo in CENTER's row; NONE for an empty one.
 * @param b the steps
 * @return the position; PLANE_K_NONE for an empty row
 */
static plane_key_t first_waiting(const plane_batch_t *b)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = order(b, keys);
    for (size_t i = 0u; i < n; ++i) {
        if (b->waits[keys[i]]) {
            return keys[i];
        }
    }
    return PLANE_K_NONE;
}

/** @brief The first position of FINE CENTER's round: open, plugged in and
 *         centered.  @param b The steps.  @return It; NONE when the round
 *         is over. */
static plane_key_t first_fine(const plane_batch_t *b)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = order(b, keys);
    for (size_t i = 0u; i < n; ++i) {
        const plane_key_t key = keys[i];
        if (b->fine[key] && b->centered[key] && open_at(b, key)
            && port_of(b, key) != PLANE_PORT_NONE) {
            return key;
        }
    }
    return PLANE_K_NONE;
}

/**
 * @brief CENTER's row went on: the next servo waits for its hold, FINE
 *         CENTER's round, or the batch goes on to a position.
 * @param b the steps; its row has lost the servo that was centered
 */
static void row_on(plane_batch_t *b)
{
    const plane_key_t key = first_waiting(b);
    uint16_t ports = 0u;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        ports |= b->waits[k] ? bit_of(b, (plane_key_t)k) : 0u;
    }
    if (b->all && look_first(b, ports)) {
        b->key = PLANE_K_NONE;
        return;
    }
    if (key != PLANE_K_NONE) {
        b->key = key;
        b->step = (uint8_t)PLANE_STEP_CENTER;
    } else if (b->all && first_fine(b) != PLANE_K_NONE) {
        b->key = first_fine(b);
        b->step = (uint8_t)PLANE_STEP_FINE;
    } else if (b->all) {
        b->all = false;
        find_next(b, PLANE_K_NONE);
    } else {
        settle(b, b->key);
    }
}

/**
 * @brief The wiring as the plane has it, every servo to be centered, and
 *         the step before the first one.
 * @param b the steps, cleared first
 * @param p the plane; its run is chosen
 * @param ports the ports there are; the target's own number holds it down
 * @return PLANE_OK, or PLANE_ERR_NO_SERVO when no position takes part
 */
static plane_err_t begin(plane_batch_t *b, plane_t *p, unsigned ports)
{
    memset(b, 0, sizeof(*b));
    b->p = p;
    b->ports = (uint8_t)((ports < plane_ports(p)) ? ports : plane_ports(p));
    b->key = PLANE_K_NONE;
    for (unsigned i = 0u; i < PLANE_NODE_PORTS; ++i) {
        b->at[i] = (i < b->ports) ? plane_port_owner(p, i + 1u)
                                  : PLANE_K_NONE;
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = order(b, keys);
    bool any = false;
    for (size_t i = 0u; i < n; ++i) {
        any = any || plane_batch_takes(p, keys[i], (plane_run_t)p->run);
        b->waits[keys[i]] = open_at(b, keys[i])
                            && port_of(b, keys[i]) != PLANE_PORT_NONE;
    }
    if (!any) {
        plane_batch_close(b);
        return PLANE_ERR_NO_SERVO;
    }
    b->all = true;
    row_on(b);
    return PLANE_OK;
}

plane_err_t plane_batch_start(plane_batch_t *b, plane_t *p, plane_run_t run,
                              unsigned number, unsigned ports)
{
    if (b == NULL || p == NULL || (unsigned)run >= PLANE_RUN_COUNT) {
        return PLANE_ERR_ARG;
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    size_t n = plane_batch_order(p, run, ports, keys);
    bool any = false;
    for (size_t i = 0u; i < n; ++i) {
        any = any || plane_batch_takes(p, keys[i], run);
    }
    if (!any) {
        return PLANE_ERR_NO_SERVO;
    }
    const plane_err_t e = plane_start_batch(p, run, number);
    if (e != PLANE_OK) {
        return e;
    }
    n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        if (!plane_batch_takes(p, keys[i], run)) {
            (void)plane_set_result(p, keys[i], PLANE_SKIPPED, NULL);
        }
    }
    return begin(b, p, ports);
}

plane_err_t plane_batch_open(plane_batch_t *b, plane_t *p, unsigned ports)
{
    if (b == NULL || p == NULL) {
        return PLANE_ERR_ARG;
    }
    if (p->run == (uint8_t)PLANE_RUN_NONE) {
        return PLANE_ERR_NO_BATCH;
    }
    return begin(b, p, ports);
}

void plane_batch_rewire(plane_batch_t *b, uint16_t ports)
{
    if (b == NULL || b->p == NULL || driven(b)) {
        return;
    }
    b->wire = 0u;
    for (unsigned i = 0u; i < b->ports; ++i) {
        if ((ports & (1u << i)) != 0u && b->at[i] != PLANE_K_NONE) {
            b->wire = (uint16_t)(b->wire | (1u << i));
        }
    }
    if (b->wire == 0u || b->step == (uint8_t)PLANE_STEP_END) {
        return;
    }
    if (b->all) {
        row_on(b);
    } else {
        settle(b, b->key);
    }
}

bool plane_batch_wired(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_WIRE) {
        return false;
    }
    b->wire = (uint16_t)(b->wire & ~(unsigned)b->due);
    b->due = 0u;
    if (b->all) {
        row_on(b);
    } else {
        settle(b, b->key);
    }
    return true;
}

void plane_batch_close(plane_batch_t *b)
{
    if (b != NULL) {
        memset(b, 0, sizeof(*b));
        b->key = PLANE_K_NONE;
    }
}

unsigned plane_batch_port(const plane_batch_t *b)
{
    return (b != NULL) ? port_of(b, b->key) : PLANE_PORT_NONE;
}

unsigned plane_batch_port_of(const plane_batch_t *b, plane_key_t key)
{
    return (b != NULL) ? port_of(b, key) : PLANE_PORT_NONE;
}

plane_key_t plane_batch_after(const plane_batch_t *b)
{
    return (b != NULL && b->p != NULL) ? open_after(b, b->key)
                                       : PLANE_K_NONE;
}

bool plane_batch_moves_on(const plane_batch_t *b)
{
    const plane_key_t key = plane_batch_after(b);
    return key != PLANE_K_NONE && b->centered[key]
           && port_of(b, key) != PLANE_PORT_NONE;
}

unsigned plane_batch_count(const plane_batch_t *b, unsigned *at,
                           unsigned *left)
{
    unsigned n = 0u, here = 0u, open = 0u;
    if (b != NULL && b->p != NULL) {
        plane_key_t keys[PLANE_SHOWN_MAX];
        const size_t k = order(b, keys);
        for (size_t i = 0u; i < k; ++i) {
            if (!plane_batch_takes(b->p, keys[i], (plane_run_t)b->p->run)) {
                continue;
            }
            ++n;
            here = (keys[i] == b->key) ? n : here;
            open += open_at(b, keys[i]) ? 1u : 0u;
        }
    }
    if (at != NULL) {
        *at = here;
    }
    if (left != NULL) {
        *left = open;
    }
    return n;
}

unsigned plane_batch_waiting(const plane_batch_t *b)
{
    unsigned n = 0u;
    for (unsigned i = 0u; b != NULL && i < PLANE_KEYS; ++i) {
        n += b->waits[i] ? 1u : 0u;
    }
    return n;
}

/* ------------------------------------------------------------- the center */

bool plane_batch_center(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_CENTER) {
        return false;
    }
    b->said = false;
    b->step = (uint8_t)PLANE_STEP_CENTERING;
    return true;
}

bool plane_batch_leave_out(plane_batch_t *b, plane_key_t key)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_CENTER || !b->all
        || !plane_batch_takes(b->p, key, (plane_run_t)b->p->run)
        || b->p->pos[key].servo[0] == '\0') {
        return false;
    }
    const bool port = port_of(b, key) != PLANE_PORT_NONE;
    if (port ? b->waits[key] : open_at(b, key)) {
        (void)plane_set_result(b->p, key, PLANE_SKIPPED, NULL);
        b->waits[key] = false;
    } else if (b->p->pos[key].state == (uint8_t)PLANE_SKIPPED) {
        (void)plane_set_result(b->p, key, PLANE_OPEN, NULL);
        b->waits[key] = port && !b->centered[key];
    } else {
        return false;
    }
    b->said = false;
    row_on(b);
    return true;
}

bool plane_batch_only(plane_batch_t *b, plane_key_t only)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_CENTER || !b->all
        || !plane_batch_takes(b->p, only, (plane_run_t)b->p->run)
        || (!open_at(b, only)
            && b->p->pos[only].state != (uint8_t)PLANE_SKIPPED)) {
        return false;
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_key_t key = (plane_key_t)k;
        if (key != only && open_at(b, key)) {
            (void)plane_set_result(b->p, key, PLANE_SKIPPED, NULL);
        }
        b->waits[k] = false;
    }
    (void)plane_set_result(b->p, only, PLANE_OPEN, NULL);
    b->waits[only] = port_of(b, only) != PLANE_PORT_NONE
                     && !b->centered[only];
    b->said = false;
    row_on(b);
    return true;
}

bool plane_batch_centered(plane_batch_t *b, plane_ended_t ended)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_CENTERING) {
        return false;
    }
    if (ended != PLANE_ENDED_PASS) {
        b->ended = (uint8_t)ended;
        b->said = true;
        b->step = (uint8_t)((ended == PLANE_ENDED_FAIL) ? PLANE_STEP_LOOK
                                                        : PLANE_STEP_CENTER);
        return false;
    }
    b->centered[b->key] = true;
    b->waits[b->key] = false;
    row_on(b);
    if (b->step != (uint8_t)PLANE_STEP_CENTER) {
        return false;
    }
    b->step = (uint8_t)PLANE_STEP_CENTERING;
    return true;
}

/* ------------------------------------------------------- the fine center */

void plane_batch_fine(plane_batch_t *b, const bool want[PLANE_KEYS])
{
    if (b != NULL && b->p != NULL) {
        memcpy(b->fine, want, sizeof(b->fine));
    }
}

bool plane_batch_fining(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_FINE) {
        return false;
    }
    b->said = false;
    b->step = (uint8_t)PLANE_STEP_FINING;
    return true;
}

/** @brief The surface stands straight: on to the round's next, or to what
 *         this position needs now.  @param b The steps. */
static void fine_done(plane_batch_t *b)
{
    b->said = false;
    b->fine[b->key] = false;
    if (b->all) {
        row_on(b);
    } else {
        settle(b, b->key);
    }
}

bool plane_batch_fined(plane_batch_t *b, plane_ended_t ended)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_FINING) {
        return false;
    }
    /* Ended otherwise it stands up to 40us off its center. */
    b->centered[b->key] = ended == PLANE_ENDED_PASS;
    if (ended == PLANE_ENDED_PASS) {
        fine_done(b);
        return true;
    }
    b->ended = (uint8_t)ended;
    b->said = true;
    b->step = (uint8_t)PLANE_STEP_FINE;
    return true;
}

bool plane_batch_straight(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_FINE) {
        return false;
    }
    fine_done(b);
    return true;
}

bool plane_batch_look_again(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_LOOK) {
        return false;
    }
    b->said = false;
    b->step = (uint8_t)PLANE_STEP_CENTER;
    return true;
}

bool plane_batch_look_on(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_LOOK) {
        return false;
    }
    b->said = false;
    b->centered[b->key] = true;
    b->waits[b->key] = false;
    row_on(b);
    return true;
}

/* -------------------------------------------------------------- by hand */

bool plane_batch_plugged(plane_batch_t *b, unsigned port)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_PLUG || port == 0u
        || port > b->ports) {
        return false;
    }
    if (b->at[port - 1u] != PLANE_K_NONE) {
        b->centered[b->at[port - 1u]] = false;
    }
    b->at[port - 1u] = b->key;      /* a person says so: known */
    b->wire = (uint16_t)(b->wire & ~(1u << (port - 1u)));
    b->centered[b->key] = false;
    settle(b, b->key);
    return true;
}

bool plane_batch_laid(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_SIDE) {
        return false;
    }
    b->side = !b->side;
    settle(b, b->key);
    return true;
}

/* ---------------------------------------------------------------- the run */

bool plane_batch_go(plane_batch_t *b)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_READY) {
        return false;
    }
    b->said = false;
    (void)plane_set_result(b->p, b->key, PLANE_OPEN, NULL);
    b->step = (uint8_t)PLANE_STEP_RUNNING;
    return true;
}

bool plane_batch_done(plane_batch_t *b, plane_ended_t ended, const char *run)
{
    if (b == NULL || b->step != (uint8_t)PLANE_STEP_RUNNING) {
        return false;
    }
    const plane_state_t st = ended == PLANE_ENDED_PASS    ? PLANE_PASSED
                             : ended == PLANE_ENDED_FREE  ? PLANE_FREE
                             : ended == PLANE_ENDED_BINDS ? PLANE_BINDS
                             : ended == PLANE_ENDED_FAIL  ? PLANE_FAILED
                                                          : PLANE_OPEN;
    const bool done = st != PLANE_OPEN && st != PLANE_FAILED;
    if (plane_set_result(b->p, b->key, st, run) != PLANE_OK) {
        (void)plane_set_result(b->p, b->key, st, "");   /* no name it takes */
    }
    b->ended = (uint8_t)ended;
    b->said = true;
    b->centered[b->key] = done;
    b->node_off = !done;
    b->step = (uint8_t)PLANE_STEP_RESULT;
    return true;
}

void plane_batch_adrift(plane_batch_t *b)
{
    if (b != NULL && b->step == (uint8_t)PLANE_STEP_RESULT) {
        b->centered[b->key] = false;
        b->node_off = true;
    }
}

bool plane_batch_next(plane_batch_t *b)
{
    if (b == NULL || b->p == NULL || driven(b)
        || b->step == (uint8_t)PLANE_STEP_WIRE) {
        return false;
    }
    if (b->all && (plane_batch_waiting(b) > 0u
                   || b->step == (uint8_t)PLANE_STEP_FINE)) {
        return false;               /* the row before the first servo */
    }
    find_next(b, b->key);
    return true;
}

bool plane_batch_skip(plane_batch_t *b)
{
    if (b == NULL || b->p == NULL || driven(b) || b->key >= PLANE_KEYS
        || b->step == (uint8_t)PLANE_STEP_WIRE) {
        return false;
    }
    if (open_at(b, b->key)) {           /* a result stays */
        (void)plane_set_result(b->p, b->key, PLANE_SKIPPED, NULL);
    }
    b->said = false;
    b->waits[b->key] = false;
    if (b->all) {
        row_on(b);
    } else {
        find_next(b, b->key);
    }
    return true;
}

bool plane_batch_to(plane_batch_t *b, plane_key_t key)
{
    if (b == NULL || b->p == NULL || driven(b) || b->all
        || b->step == (uint8_t)PLANE_STEP_WIRE
        || !plane_batch_takes(b->p, key, (plane_run_t)b->p->run)
        || b->p->pos[key].servo[0] == '\0') {
        return false;
    }
    go_to(b, key);
    return true;
}
