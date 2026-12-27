/**
 * @file node_srv_bind.c
 * @brief The servo node's reading of the bank's bindings (node_srv_bind.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_bind.h"

#include <stdio.h>

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "node_srv_policy.h"
#include "node_srv_poll.h"
#include "rsn9_pins.h"
#include "rsn_pins.h"

_Static_assert(NSB_OUTS == RSN9_OUT_COUNT, "board 4 has 9 servo outputs");

uint8_t nsb_pin(uint16_t board, unsigned k)
{
    if (k >= NSB_OUTS) {
        return 0xFFu;
    }
    if (board == NODE_SRV_IOMCU_BOARD) {
        return (uint8_t)RSN_PIN_OUT(k);
    }
    if (board == NODE_SRV_IOMCU_BOARD_RSN9) {
        return rsn9_out_pin(k);
    }
    return 0xFFu;
}

bool nsb_cfg_read(uint32_t read_rows)
{
    const uint32_t both = (1u << NODE_SRV_ROW_CHAN_CFG) | (1u << NODE_SRV_ROW_CHAN_CFG_HI);
    return (read_rows & both) == both;
}

/**
 * @brief The output a GPIO is on a board.
 * @param board The board.  @param pin The GPIO.
 * @return 0 to 8, -1 for none.
 */
static int out_of(uint16_t board, unsigned pin)
{
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        if (nsb_pin(board, k) == pin) {
            return (int)k;
        }
    }
    return -1;
}

uint16_t nsb_prog_outputs(uint16_t board, const uint16_t *prog)
{
    uint16_t m = 0u;
    unsigned ports = prog[LINK_PG_COUNT];
    if (ports > LINK_PG_PORTS_MAX) {
        ports = LINK_PG_PORTS_MAX;
    }
    for (unsigned q = 0; q < ports; ++q) {
        const uint16_t pin = prog[LINK_PG_REG(q, LINK_PG_PIN)];
        const int k = pin != LINK_PG_PIN_NONE ? out_of(board, pin) : -1;
        /* A refused port keeps its PIN and FUNC on the page but holds no
         * pin (prog_port_pin() of prog_port.c): not active. */
        const bool refused = (prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(q)) != 0u;
        if (k >= 0 && !refused && prog[LINK_PG_FUNC(q)] != (uint16_t)LINK_PG_FN_NONE) {
            m |= (uint16_t)(1u << (unsigned)k);
        }
    }
    return m;
}

uint16_t nsb_prog_throttles(uint16_t board, const uint16_t *prog)
{
    uint16_t m = 0u;
    unsigned ports = prog[LINK_PG_COUNT];
    if (ports > LINK_PG_PORTS_MAX) {
        ports = LINK_PG_PORTS_MAX;
    }
    for (unsigned q = 0; q < ports; ++q) {
        const uint16_t pin = prog[LINK_PG_REG(q, LINK_PG_PIN)];
        const int k = pin != LINK_PG_PIN_NONE ? out_of(board, pin) : -1;
        const bool refused = (prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(q)) != 0u;
        if (k >= 0 && !refused && LINK_PG_FN_IS_DSHOT(prog[LINK_PG_FUNC(q)])) {
            m |= (uint16_t)(1u << (unsigned)k);
        }
    }
    return m;
}

/**
 * @brief Whether a slot renders a channel whose ROLE is the throttle.
 * @param chan_cfg CHAN_CFG and CHAN_CFG_HI.
 * @param range    The slot's RANGE register.
 * @return true when any channel from its first, count of them (at least
 *         the first, none past LINK_OUT_CHANNELS_ALL), has the role.
 */
static bool range_has_throttle(const uint16_t *chan_cfg, uint16_t range)
{
    const unsigned first = LINK_OS_FIRST(range);
    if (first >= LINK_OUT_CHANNELS_ALL) {
        return chan_cfg[LINK_CC_ROLE] == LINK_CC_ROLE_THROTTLE;
    }
    unsigned n = LINK_OS_CHANNELS(range);
    n = n == 0u ? 1u : n;
    for (unsigned c = first; c < first + n && c < LINK_OUT_CHANNELS_ALL; ++c) {
        if (chan_cfg[c * LINK_CC_STRIDE + LINK_CC_ROLE] == LINK_CC_ROLE_THROTTLE) {
            return true;
        }
    }
    return false;
}

void nsb_outputs(uint16_t board, const uint16_t *outputs,
                 const uint16_t *chan_cfg, bool cfg_read, nsb_out_t *out)
{
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        out[k] = (nsb_out_t){ (uint8_t)LINK_DRIVER_NONE, 0u, 0u, false };
        const uint8_t pin = nsb_pin(board, k);
        if (pin == 0xFFu) {
            continue;
        }
        for (unsigned s = 0; s < LINK_OUT_SLOTS_ALL; ++s) {
            const uint16_t *r = &outputs[(size_t)s * LINK_OS_STRIDE];
            const uint16_t drv = r[LINK_OS_DRIVER];
            if (drv == (uint16_t)LINK_DRIVER_NONE || drv > (uint16_t)LINK_DRIVER_DSHOT_BIDIR
                || r[LINK_OS_PIN] != pin) {
                continue;
            }
            const uint8_t first = LINK_OS_FIRST(r[LINK_OS_RANGE]);
            const unsigned ch = first < LINK_OUT_CHANNELS_ALL ? first : 0u;
            const bool dshot = drv == (uint16_t)LINK_DRIVER_DSHOT
                               || drv == (uint16_t)LINK_DRIVER_DSHOT_BIDIR;
            out[k].driver = (uint8_t)drv;
            out[k].channel = (uint8_t)ch;
            out[k].rate = r[LINK_OS_RATE_HZ];
            /* A PPM slot renders its whole range: a throttle anywhere in
             * it makes the output a throttle (out_render.c, service_ppm()). */
            out[k].throttle = dshot
                || (cfg_read && range_has_throttle(chan_cfg, r[LINK_OS_RANGE]));
            break;
        }
    }
}

uint16_t nsb_throttles(const nsb_out_t *out)
{
    uint16_t m = 0u;
    for (unsigned k = 0; k < NSB_OUTS; ++k) {
        if (out[k].driver != (uint8_t)LINK_DRIVER_NONE && out[k].throttle) {
            m |= (uint16_t)(1u << k);
        }
    }
    return m;
}

size_t nsb_proto(const nsb_out_t *o, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    int len = 0;
    switch (o->driver) {
    case LINK_DRIVER_DSHOT:
        len = snprintf(buf, n, "D%u", (unsigned)o->rate);
        break;
    case LINK_DRIVER_DSHOT_BIDIR:
        len = snprintf(buf, n, "BD%u", (unsigned)o->rate);
        break;
    case LINK_DRIVER_PPM:
        len = snprintf(buf, n, "PPM");
        break;
    case LINK_DRIVER_PWM:
        len = snprintf(buf, n, "PWM");
        break;
    default:
        buf[0] = '\0';
        return 0u;
    }
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

uint16_t nsb_pulse_us(const nsb_out_t *o, const uint16_t *channels,
                      const uint16_t *chan_cfg)
{
    if (o->driver != (uint8_t)LINK_DRIVER_PWM || o->channel >= LINK_OUT_CHANNELS_ALL) {
        return 0u;
    }
    const uint16_t *cc = &chan_cfg[(size_t)o->channel * LINK_CC_STRIDE];
    const uint32_t lo = cc[LINK_CC_MIN_US];
    const uint32_t hi = cc[LINK_CC_MAX_US];
    uint32_t cmd = channels[o->channel];
    if (cmd > LINK_CH_SPAN) {
        cmd = LINK_CH_SPAN;
    }
    if (hi < lo) {
        return (uint16_t)lo;
    }
    return (uint16_t)(lo + (hi - lo) * cmd / LINK_CH_SPAN);
}
