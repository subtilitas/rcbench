/**
 * @file
 * @brief When the IOmcu sets its CAN controller up again.
 *
 * See can_watch.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "can_watch.h"

#include <string.h>

#include "mcp2515.h"

/**
 * @brief The operating mode the controller reports.
 *
 * @param w    The watch.
 * @param cnf  Receives CNF1 to CNF3 as they read back.
 * @return The mode bits of CANSTAT (MCP2515_MODE_MASK).
 */
static uint8_t read_mode(const can_watch_t *w, uint8_t cnf[3])
{
    uint8_t canstat = 0u;
    w->ops->look(w->ops->ctx, &canstat, cnf);
    return (uint8_t)(canstat & MCP2515_MODE_MASK);
}

/**
 * @brief Whether the controller reads as this end set it up.
 *
 * The bit timing as well as the mode: a controller that is not there can
 * read as 0x00, which is normal mode.
 *
 * @param w  The watch.
 * @return true in normal mode with the bit timing written.
 */
static bool set_up(const can_watch_t *w)
{
    uint8_t cnf[3] = { 0u, 0u, 0u };
    return read_mode(w, cnf) == MCP2515_MODE_NORMAL
           && memcmp(cnf, w->cnf, sizeof(cnf)) == 0;
}

/**
 * @brief Enters @p state, its time counted from @p now_ms.
 *
 * @param w       The watch.
 * @param state   The state to enter.
 * @param now_ms  The clock, ms.
 */
static void enter(can_watch_t *w, can_watch_state_t state, uint32_t now_ms)
{
    w->state    = state;
    w->since_ms = now_ms;
}

void can_watch_init(can_watch_t *w, const can_watch_ops_t *ops,
                    const uint8_t cnf[3], bool up, uint32_t now_ms)
{
    memset(w, 0, sizeof(*w));
    w->ops = ops;
    memcpy(w->cnf, cnf, sizeof(w->cnf));
    enter(w, up ? CAN_WATCH_UP : CAN_WATCH_DOWN, now_ms);
}

bool can_watch_step(can_watch_t *w, uint32_t quiet_ms, bool driven,
                    uint32_t now_ms)
{
    if (driven) {
        return w->state == CAN_WATCH_UP;
    }
    const uint32_t since = now_ms - w->since_ms;
    uint8_t cnf[3] = { 0u, 0u, 0u };
    switch (w->state) {
    case CAN_WATCH_DOWN:
        if (since >= CAN_WATCH_RETRY_MS) {
            w->ops->reset(w->ops->ctx);
            enter(w, CAN_WATCH_RESET, now_ms);
        }
        break;
    /* The two settling times are passed, not reached: the clock counts
     * whole ms, so a difference of 10 can be 9.1ms. */
    case CAN_WATCH_RESET:
        if (since <= CAN_WATCH_RESET_MS) {
            break;
        }
        if (read_mode(w, cnf) != MCP2515_MODE_CONFIG) {
            enter(w, CAN_WATCH_DOWN, now_ms);
            break;
        }
        w->ops->configure(w->ops->ctx, w->cnf);
        enter(w, CAN_WATCH_MODE, now_ms);
        break;
    case CAN_WATCH_MODE:
        if (since <= CAN_WATCH_MODE_MS) {
            break;
        }
        if (read_mode(w, cnf) != MCP2515_MODE_NORMAL) {
            enter(w, CAN_WATCH_DOWN, now_ms);
            break;
        }
        ++w->restarts;
        enter(w, CAN_WATCH_UP, now_ms);
        break;
    case CAN_WATCH_UP:
    default:
        if (quiet_ms < CAN_WATCH_QUIET_MS || since < CAN_WATCH_LOOK_MS) {
            break;
        }
        w->since_ms = now_ms;
        /* Read twice before a restart: one transfer gone wrong on the SPI
         * bus says nothing about the controller. */
        bool there = set_up(w);
        if (!there) {
            there = set_up(w);
        }
        if (!there) {
            w->ops->reset(w->ops->ctx);
            enter(w, CAN_WATCH_RESET, now_ms);
        }
        break;
    }
    return w->state == CAN_WATCH_UP;
}
