/**
 * @file
 * @brief The TCA9554 I/O expander's register codec (tca9554.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "tca9554.h"

#include <stddef.h>

void tca9554_init(tca9554_t *t)
{
    if (t != NULL) {
        t->out = 0xFFu;
        t->cfg = 0xFFu;
    }
}

bool tca9554_outputs(tca9554_t *t, uint8_t mask, tca9554_wr_t *wr)
{
    if (t == NULL || wr == NULL) {
        return false;
    }
    t->cfg = (uint8_t)(t->cfg & (uint8_t)~mask);
    wr->reg = TCA9554_CFG;
    wr->val = t->cfg;
    return true;
}

bool tca9554_level(tca9554_t *t, unsigned pin, bool high, tca9554_wr_t *wr)
{
    if (t == NULL || wr == NULL || pin >= TCA9554_PINS) {
        return false;
    }
    const uint8_t bit = (uint8_t)(1u << pin);
    t->out = high ? (uint8_t)(t->out | bit) : (uint8_t)(t->out & (uint8_t)~bit);
    wr->reg = TCA9554_OUT;
    wr->val = t->out;
    return true;
}

bool tca9554_pin_high(uint8_t in, unsigned pin)
{
    return pin < TCA9554_PINS && (in & (1u << pin)) != 0u;
}

bool tca9554_wr_ok(const tca9554_wr_t *wr)
{
    return wr != NULL
           && (wr->reg == TCA9554_OUT || wr->reg == TCA9554_POL
               || wr->reg == TCA9554_CFG);
}
