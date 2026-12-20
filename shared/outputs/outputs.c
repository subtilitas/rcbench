/**
 * @file
 * @brief The output bank.
 *
 * See outputs.h for the model.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs.h"

#include <stddef.h>
#include <string.h>

#if OUT_SBUS
#include "sbus.h"
#endif

/** @brief The driver table, indexed by out_driver_t. */
static const out_driver_def_t k_drivers[OUT_DRIVER_COUNT] = {
    [OUT_DRIVER_NONE]  = { "none",  0, 0, 0, false, false,   0,     0 },
    /*
     * PWM (pulse-width modulation): the 560Hz ceiling is a 760us tail
     * servo's frame rate, the fastest a servo takes; below 40Hz a servo
     * audibly steps.
     */
    [OUT_DRIVER_PWM]   = { "PWM",   1, 1, 1, false, true,   40,   560 },
    /*
     * PPM (pulse-position modulation) is the reason the channel count is a
     * range.  Eight channels in a 22.5ms frame is the convention; more fits
     * only by shortening frames.
     */
    [OUT_DRIVER_PPM]   = { "PPM",   1, 8, 1, false, true,   20,    50 },
    /*
     * DShot's rate is its bit rate in kbit/s rather than a frame rate, which
     * is why the rate range here is not a frame rate range.
     */
    [OUT_DRIVER_DSHOT] = { "DShot", 1, 1, 1, false, false, 150,  1200 },
    /*
     * Bidirectional DShot listens on the pin it drives, which is why pin
     * count and read-back are separate questions: one wire, both directions.
     */
    [OUT_DRIVER_DSHOT_BIDIR] =
                         { "DShot bidir", 1, 1, 1, true, false, 150, 1200 },
    /*
     * S.BUS: up to 16 channels in one frame.  The rate is a frame rate and
     * only two values are taken, 71 (a frame every 14ms) and 143 (every
     * 7ms); outputs_configure() refuses the values between them.
     */
    [OUT_DRIVER_SBUS]  = { "S.BUS", 1, 16, 1, false, true,   71,   143 },
};

const out_driver_def_t *out_driver(out_driver_t d)
{
    if ((unsigned)d >= (unsigned)OUT_DRIVER_COUNT) {
        return NULL;
    }
    return &k_drivers[d];
}

uint16_t outputs_role_rest(out_role_t role)
{
    return (role == OUT_ROLE_THROTTLE) ? 0u : (uint16_t)(OUT_SPAN / 2u);
}

void outputs_init(outputs_t *o, uint32_t now_ms)
{
    if (o == NULL) {
        return;
    }
    memset(o, 0, sizeof(*o));
    for (unsigned i = 0; i < OUT_MAX_CHANNELS; ++i) {
        out_channel_t *c = &o->channel[i];
        /*
         * Surface rather than throttle by default.  Getting the role wrong in
         * that direction gives an output that centers when it should stop;
         * the other way gives one that stops when it should center, and a
         * surface slamming to an endpoint is the worse of the two.
         */
        c->role   = OUT_ROLE_SURFACE;
        c->rest   = outputs_role_rest(c->role);
        c->actual = c->rest;
        c->command = c->rest;
        c->min_us = 1000u;
        c->max_us = 2000u;
        c->last_command_ms = now_ms;
    }
    o->roles        = OUT_ROLES_ALL;
    o->timeout_ms   = OUT_DEFAULT_TIMEOUT_MS;
    o->last_step_ms = now_ms;
}

void outputs_reserve_pins(outputs_t *o, uint64_t mask)
{
    if (o == NULL) {
        return;
    }
    o->reserved = mask;
}

void outputs_set_passing(outputs_t *o, uint16_t mask)
{
    if (o != NULL) {
        o->passing = mask;
    }
}

void outputs_set_fed(outputs_t *o, uint16_t mask, uint32_t now_ms)
{
    if (o == NULL) {
        return;
    }
    const uint16_t left = (uint16_t)(o->fed & ~mask);
    const uint16_t joined = (uint16_t)(mask & ~o->fed);
    for (unsigned k = 0; k < 16u; ++k) {
        if ((joined & (1u << k)) != 0u) {
            /* The bench's last command is not the receiver's: it starts at
             * rest and takes the receiver's first value. */
            out_channel_t *c = &o->channel[k];
            c->command = c->rest;
            c->slew_rem = 0u;
            c->last_command_ms = now_ms;
        }
        if ((left & (1u << k)) != 0u) {
            out_channel_t *c = &o->channel[k];
            c->command = c->rest;
            c->actual = c->rest;
            c->slew_rem = 0u;
            c->last_command_ms = now_ms;
        }
    }
    o->fed = mask;
}

void outputs_set_muted(outputs_t *o, uint16_t mask)
{
    if (o != NULL) {
        o->muted = mask;
    }
}

bool outputs_feed(outputs_t *o, uint8_t ch, uint16_t command, uint32_t now_ms)
{
    if (o == NULL || ch >= 16u || (o->fed & (1u << ch)) == 0u) {
        return false;
    }
    if (command > OUT_SPAN) {
        command = OUT_SPAN;
    }
    o->channel[ch].command = command;
    o->channel[ch].last_command_ms = now_ms;
    return true;
}

bool outputs_pin_available(const outputs_t *o, uint8_t pin)
{
    if (o == NULL || pin > OUT_MAX_PIN) {
        return false;
    }
    return (o->reserved & ((uint64_t)1u << pin)) == 0u;
}

/**
 * @brief Does [a0,a0+an) meet [b0,b0+bn)?
 *
 * @param a0 First index of the first range.
 * @param an Length of the first range.
 * @param b0 First index of the second range.
 * @param bn Length of the second range.
 * @return true when the two ranges share an index, false otherwise.
 */
static bool overlaps(unsigned a0, unsigned an, unsigned b0, unsigned bn)
{
    return a0 < b0 + bn && b0 < a0 + an;
}

/**
 * @brief Whether one of two slots is an S.BUS slot and the other a PWM slot
 *        of one channel that renders a channel of it.
 *
 * Such a PWM slot is a copy: its pin carries the pulse the S.BUS frame
 * carries for that channel, through the same endpoints, slew and arming.  It
 * is the one case of two slots sharing a channel.
 *
 * @param a A slot.
 * @param b Another slot.
 * @return true when one is the S.BUS slot and the other copies one of its
 *         channels.
 */
static bool is_copy(const out_slot_t *a, const out_slot_t *b)
{
    const out_slot_t *bus = (a->driver == OUT_DRIVER_SBUS) ? a : b;
    const out_slot_t *pwm = (bus == a) ? b : a;
    return bus->driver == OUT_DRIVER_SBUS && pwm->driver == OUT_DRIVER_PWM
           && pwm->channels == 1u && pwm->first_channel >= bus->first_channel
           && (unsigned)pwm->first_channel
                  < (unsigned)bus->first_channel + bus->channels;
}

bool outputs_configure(outputs_t *o, uint8_t slot, const out_slot_t *cfg)
{
    if (o == NULL || cfg == NULL || slot >= OUT_MAX_SLOTS) {
        return false;
    }
    const out_driver_def_t *d = out_driver(cfg->driver);
    if (d == NULL) {
        return false;
    }
    if (cfg->driver == OUT_DRIVER_NONE) {
        o->slot[slot] = (out_slot_t){ 0 };
        return true;
    }
    if (cfg->channels < d->channels_min || cfg->channels > d->channels_max) {
        return false;
    }
    if ((unsigned)cfg->first_channel + cfg->channels > OUT_MAX_CHANNELS) {
        return false;
    }
    if (cfg->rate_hz < d->rate_min_hz || cfg->rate_hz > d->rate_max_hz) {
        return false;
    }
#if OUT_SBUS
    /* Two periods and no value between them. */
    if (cfg->driver == OUT_DRIVER_SBUS && sbus_period_us(cfg->rate_hz) == 0u) {
        return false;
    }
#else
    if (cfg->driver == OUT_DRIVER_SBUS) {
        return false;
    }
#endif
    /* A pin that does not exist or already carries something else.  Refused
     * here rather than at the driver, so the read-back of the OUTPUTS page
     * and the bank disagree in the one place the panel already watches. */
    if (!outputs_pin_available(o, cfg->pin)) {
        return false;
    }

    /*
     * The two checks only a shared table can make: two drivers on one pin,
     * and two slots rendering the same channel to different wires.  Both are
     * silent until something moves that should not.
     */
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        if (i == slot || o->slot[i].driver == OUT_DRIVER_NONE) {
            continue;
        }
        if (o->slot[i].pin == cfg->pin) {
            return false;
        }
        /* One S.BUS line: one state machine and one DMA channel. */
        if (cfg->driver == OUT_DRIVER_SBUS
            && o->slot[i].driver == OUT_DRIVER_SBUS) {
            return false;
        }
        if (overlaps(cfg->first_channel, cfg->channels,
                     o->slot[i].first_channel, o->slot[i].channels)
            && !is_copy(cfg, &o->slot[i])) {
            return false;
        }
    }

    o->slot[slot] = *cfg;
    return true;
}

bool outputs_set_endpoints(outputs_t *o, uint8_t ch, uint16_t min_us,
                           uint16_t max_us)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return false;
    }
    if (min_us < OUT_FLOOR_US || min_us > OUT_CEILING_US
        || max_us < OUT_FLOOR_US || max_us > OUT_CEILING_US) {
        return false;
    }
    if (min_us > max_us) {
        const uint16_t t = min_us;
        min_us = max_us;
        max_us = t;
    }
    o->channel[ch].min_us = min_us;
    o->channel[ch].max_us = max_us;
    return true;
}

bool outputs_set_role(outputs_t *o, uint8_t ch, out_role_t role)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return false;
    }
    if (role != OUT_ROLE_THROTTLE && role != OUT_ROLE_SURFACE) {
        return false;
    }
    out_channel_t *c = &o->channel[ch];
    if (c->role == role) {
        return true;   /* setting the role it has is not a role change */
    }
    c->role = role;
    c->rest = outputs_role_rest(role);
    /*
     * A role change moves where rest is, and a channel sitting at the old
     * rest is idle, not commanded.  A channel left at a throttle's zero after
     * becoming a surface shows a surface hard over.
     */
    if (!o->armed) {
        c->actual  = c->rest;
        c->command = c->rest;
    }
    return true;
}

bool outputs_set_slew(outputs_t *o, uint8_t ch, uint16_t per_s)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return false;
    }
    o->channel[ch].slew_per_s = per_s;
    return true;
}

bool outputs_freeze(outputs_t *o, uint8_t ch)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS
        || (ch < 16u && (o->fed & (1u << ch)) != 0u)) {
        return false;
    }
    o->channel[ch].command = outputs_actual(o, ch);
    return true;
}

bool outputs_set(outputs_t *o, uint8_t ch, uint16_t command, uint32_t now_ms)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return false;
    }
    /* A channel a receiver's bus commands takes nothing from here. */
    if (ch < 16u && (o->fed & (1u << ch)) != 0u) {
        return false;
    }
    /* Clamped, not refused: see the header. */
    if (command > OUT_SPAN) {
        command = OUT_SPAN;
    }
    o->channel[ch].command         = command;
    o->channel[ch].last_command_ms = now_ms;
    return true;
}

unsigned outputs_set_role_channels(outputs_t *o, out_role_t role,
                                   uint8_t limit, uint16_t command,
                                   uint32_t now_ms)
{
    if (o == NULL) {
        return 0u;
    }
    if ((unsigned)limit > OUT_MAX_CHANNELS) {
        limit = (uint8_t)OUT_MAX_CHANNELS;
    }
    unsigned n = 0u;
    for (uint8_t ch = 0; ch < limit; ++ch) {
        if (o->channel[ch].role != role) {
            continue;
        }
        (void)outputs_set(o, ch, command, now_ms);
        ++n;
    }
    return n;
}

bool outputs_keepalive(outputs_t *o, uint8_t ch, uint32_t now_ms)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return false;
    }
    o->channel[ch].last_command_ms = now_ms;
    return true;
}

bool outputs_armed(const outputs_t *o)
{
    return o != NULL && o->armed;
}

void outputs_arm(outputs_t *o, bool armed, uint32_t now_ms)
{
    outputs_arm_roles(o, armed ? OUT_ROLES_ALL : 0u, now_ms);
}

void outputs_arm_roles(outputs_t *o, uint8_t roles, uint32_t now_ms)
{
    if (o == NULL) {
        return;
    }
    roles &= OUT_ROLES_ALL;
    const bool armed = roles != 0u;
    if (o->armed == armed && (!armed || o->roles == roles)) {
        return;   /* re-asserting a state is not an event; see the header */
    }
    if (!armed) {
        outputs_all_off(o);
        o->armed = false;
        /* The set an arm covered is kept for the record; a disarmed bank
         * drives nothing whatever it says. */
        return;
    }
    const uint8_t was = o->armed ? o->roles : 0u;
    o->armed = true;
    o->roles = roles;
    for (unsigned i = 0; i < OUT_MAX_CHANNELS; ++i) {
        out_channel_t *c = &o->channel[i];
        const uint8_t bit = OUT_ROLE_BIT(c->role);
        if ((roles & bit) == 0u) {
            /* Not armed for this role: at rest with no ramp, as a disarm
             * leaves it. */
            c->actual   = c->rest;
            c->slew_rem = 0u;
        } else if ((was & bit) == 0u) {
            /* Arming is activity, so nothing is stale the instant it
             * happens.  A bank armed after a quiet minute must not go to
             * rest on its first step, before anybody has commanded it. */
            c->last_command_ms = now_ms;
        }
    }
}

uint8_t outputs_armed_roles(const outputs_t *o)
{
    return (o != NULL && o->armed) ? o->roles : 0u;
}

bool outputs_role_armed(const outputs_t *o, out_role_t role)
{
    return (outputs_armed_roles(o) & OUT_ROLE_BIT(role)) != 0u;
}

bool outputs_channel_driving(const outputs_t *o, uint8_t ch)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return false;
    }
    if (ch < 16u && (o->muted & (1u << ch)) != 0u) {
        return false;
    }
    return (outputs_armed_roles(o) & OUT_ROLE_BIT(o->channel[ch].role)) != 0u;
}

bool outputs_slot_driving(const outputs_t *o, uint8_t slot)
{
    if (o == NULL || slot >= OUT_MAX_SLOTS) {
        return false;
    }
    const out_slot_t *s = &o->slot[slot];
    if (s->driver == OUT_DRIVER_NONE) {
        return false;
    }
    for (unsigned k = 0; k < s->channels; ++k) {
        const unsigned ch = (unsigned)s->first_channel + k;
        if (ch < OUT_MAX_CHANNELS && outputs_channel_driving(o, (uint8_t)ch)) {
            return true;
        }
    }
    return false;
}

bool outputs_overdue(const outputs_t *o, uint8_t ch, uint32_t now_ms)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return true;
    }
    /* Wrap-safe: the difference is compared, never the order.  The deadline
     * is inclusive: a timeout of 500ms is overdue at 500ms and not at
     * 499ms. */
    return (uint32_t)(now_ms - o->channel[ch].last_command_ms)
           >= o->timeout_ms;
}

void outputs_all_off(outputs_t *o)
{
    if (o == NULL) {
        return;
    }
    for (unsigned i = 0; i < OUT_MAX_CHANNELS; ++i) {
        o->channel[i].actual = o->channel[i].rest;
        /* And the part-unit the slew was carrying: a run starts from a whole
         * unit, not from wherever the last one stopped. */
        o->channel[i].slew_rem = 0u;
    }
}

void outputs_step(outputs_t *o, uint32_t now_ms)
{
    if (o == NULL) {
        return;
    }
    const uint32_t dt_ms = (uint32_t)(now_ms - o->last_step_ms);
    o->last_step_ms = now_ms;

    if (!o->armed) {
        outputs_all_off(o);
        return;
    }

    for (unsigned i = 0; i < OUT_MAX_CHANNELS; ++i) {
        out_channel_t *c = &o->channel[i];
        /* A channel nobody is commanding goes to rest on its own account,
         * and takes none of the others with it.  So does one of a role the
         * arm does not cover, and a muted one. */
        if ((o->roles & OUT_ROLE_BIT(c->role)) == 0u
            || (i < 16u && (o->muted & (1u << i)) != 0u)
            || outputs_overdue(o, (uint8_t)i, now_ms)) {
            c->actual = c->rest;
            /* And the part-unit with it: a channel that timed out and is
             * commanded again starts from a whole unit, the same as one that
             * was standing at its command. */
            c->slew_rem = 0u;
            continue;
        }
        /* Immediate means immediate.  Testing the elapsed time first would
         * make an unslewed channel wait 1ms before it followed, which is an
         * unstated slew limit. */
        if (c->slew_per_s == 0u) {
            c->actual = c->command;
            continue;
        }
        /*
         * The remainder is carried, not rounded away and not rounded up.
         *
         * Truncating each step on its own stops a slew slower than one unit
         * a step from ever moving.  Rounding each step up instead delivers at
         * least one unit per call whatever slew_per_s says, and the
         * IOmcu's loop steps about once a millisecond, so every rate
         * under 1000 units a second rendered as 1000 -- SPEED on the servo
         * screen is 2 * OUT_SPAN * pct / 100, so every setting from 1% to 49%
         * moved the horn at the same rate as 50%.
         *
         * Carrying the thousandths does both: the rate the caller asked for,
         * and a slow slew that always arrives.
         *
         * A channel already at its command earns nothing.  Time spent
         * standing still is not credit towards the next command: keeping it
         * would let a channel sit for a second at 1 unit a second and then
         * move a whole unit on the first millisecond of the next command,
         * which is the rate limit not being one.
         */
        if (c->command == c->actual) {
            c->slew_rem = 0u;
            continue;
        }
        /*
         * A throttle coming down is not ramped, and not waited for either.
         * Reducing throttle is the safe direction, so it happens on the pass
         * the command arrives whatever the elapsed time would have
         * contributed -- below, a step that rounds to zero returns early, and
         * putting the drop after that would delay it by up to
         * 1000 / slew_per_s ms.  A surface has no safe direction and is
         * ramped both ways.
         */
        if (c->command < c->actual && c->role == OUT_ROLE_THROTTLE) {
            c->actual = c->command;
            c->slew_rem = 0u;
            continue;
        }
        if (dt_ms == 0u) {
            continue;
        }
        /*
         * The elapsed time is capped where capping it can discard nothing.
         *
         * A step of OUT_SPAN covers any distance a channel can be from its
         * command, so any longer interval than that arrives all the same, and
         * the remainder is cleared on arrival by the branch above.  What the
         * cap buys is a product that stays inside a uint32_t without a 64-bit
         * divide in the IOmcu's loop: slew_per_s * cap is at most
         * 1000 * OUT_SPAN + slew_per_s.
         */
        const uint32_t cap = (1000u * (uint32_t)OUT_SPAN) / c->slew_per_s + 1u;
        const uint32_t span_ms = (dt_ms > cap) ? cap : dt_ms;
        const uint32_t num = (uint32_t)c->slew_per_s * span_ms
                             + (uint32_t)c->slew_rem;
        const uint32_t step = num / 1000u;
        c->slew_rem = (uint16_t)(num - step * 1000u);
        if (step == 0u) {
            continue;
        }

        if (c->command > c->actual) {
            const uint32_t next = (uint32_t)c->actual + step;
            c->actual = (next > c->command) ? c->command : (uint16_t)next;
        } else {
            /* Below the command, and a surface: the throttle's own case
             * returned above.  Equal returned above too, so this is a ramp
             * down and not a no-op. */
            const uint32_t back = (uint32_t)c->actual - step;
            c->actual = (c->actual < step || back < c->command)
                        ? c->command : (uint16_t)back;
        }
    }
}

uint16_t outputs_actual(const outputs_t *o, uint8_t ch)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return 0u;
    }
    return o->channel[ch].actual;
}

uint16_t outputs_command(const outputs_t *o, uint8_t ch)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return 0u;
    }
    return o->channel[ch].command;
}

uint16_t outputs_pulse_us(const outputs_t *o, uint8_t ch)
{
    if (o == NULL || ch >= OUT_MAX_CHANNELS) {
        return 0u;
    }
    const out_channel_t *c = &o->channel[ch];
    const uint32_t span = (uint32_t)(c->max_us - c->min_us);
    return (uint16_t)(c->min_us
                      + (span * (uint32_t)c->actual + OUT_SPAN / 2u) / OUT_SPAN);
}

bool outputs_driving(const outputs_t *o)
{
    return o != NULL && o->armed;
}
