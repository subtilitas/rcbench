/**
 * @file
 * @brief The panel's bond with the servo node (srv_bond.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_bond.h"
#include "srv_bond_test.h"

#include <stddef.h>

#include "srv_node.h"

/**
 * @brief Enter a state.
 * @param b The bond.  @param st The state.  @param now_ms The clock, ms.
 */
static void enter(srvb_t *b, srvb_st_t st, uint32_t now_ms)
{
    b->st = (uint8_t)st;
    b->t = now_ms;
    if (st != SRVB_COMPARE && st != SRVB_WAIT) {
        b->num = 0u;
    }
}

/**
 * @brief Owe an action.
 * @param b The bond.  @param a The action.
 */
static void owe(srvb_t *b, srvb_act_t a)
{
    b->due = (uint8_t)(b->due | (1u << (unsigned)a));
}

/**
 * @brief Whether a pairing runs.
 * @param b The bond.  @return true in PAIRING, COMPARE or WAIT.
 */
static bool pairing(const srvb_t *b)
{
    return b->st == SRVB_PAIRING || b->st == SRVB_COMPARE || b->st == SRVB_WAIT;
}

void srvb_init(srvb_t *b)
{
    b->st = SRVB_NONE;
    b->t = 0u;
    b->num = 0u;
    b->due = 0u;
    b->up = false;
}

void srvb_link(srvb_t *b, bool up, bool key, uint32_t now_ms)
{
    /* Nothing of the last link is answered on the next one. */
    b->due = (uint8_t)(b->due & (1u << SRVB_ACT_FORGET | 1u << SRVB_ACT_FORGET_OTHERS));
    b->up = up;
    if (!up) {
        if (pairing(b)) {
            owe(b, SRVB_ACT_FORGET);   /* no half a key stays */
        }
        enter(b, pairing(b) || b->st == SRVB_FAILED ? SRVB_FAILED : SRVB_NONE, now_ms);
        return;
    }
    if (key) {
        enter(b, SRVB_CHECKING, now_ms);
        owe(b, SRVB_ACT_SECURE);
    } else {
        enter(b, SRVB_UNBONDED, now_ms);
    }
}

void srvb_enc(srvb_t *b, int status, bool bond, uint32_t now_ms)
{
    const bool ok = status == 0 && bond;
    switch (b->st) {
    case SRVB_CHECKING:
        enter(b, ok ? SRVB_BONDED : SRVB_LOST, now_ms);
        break;
    case SRVB_WAIT:
        if (ok) {
            enter(b, SRVB_BONDED, now_ms);
            owe(b, SRVB_ACT_FORGET_OTHERS);
        } else {
            enter(b, SRVB_FAILED, now_ms);
        }
        break;
    case SRVB_PAIRING:
    case SRVB_COMPARE:
        /* Encrypted before the operator confirmed: no bond of the
         * panel's.  The keys of a failed pairing go. */
        enter(b, SRVB_FAILED, now_ms);
        owe(b, SRVB_ACT_FORGET);
        break;
    case SRVB_BONDED:
        if (!ok) {
            enter(b, SRVB_LOST, now_ms);
        }
        break;
    default:
        break;
    }
}

void srvb_number(srvb_t *b, uint32_t num, uint32_t now_ms)
{
    if (b->st != SRVB_PAIRING) {
        owe(b, SRVB_ACT_NO);
        return;
    }
    enter(b, SRVB_COMPARE, now_ms);
    b->num = num % 1000000u;
}

bool srvb_pair(srvb_t *b, uint32_t now_ms)
{
    if (b->st == SRVB_NONE || b->st == SRVB_FAILED || pairing(b)) {
        return false;
    }
    enter(b, SRVB_PAIRING, now_ms);
    owe(b, SRVB_ACT_FORGET);
    owe(b, SRVB_ACT_SECURE);
    return true;
}

bool srvb_confirm(srvb_t *b, uint32_t now_ms)
{
    if (b->st != SRVB_COMPARE || (uint32_t)(now_ms - b->t) >= SRVB_CMP_MS) {
        return false;
    }
    enter(b, SRVB_WAIT, now_ms);
    owe(b, SRVB_ACT_YES);
    return true;
}

bool srvb_refuse(srvb_t *b, uint32_t now_ms)
{
    if (b->st != SRVB_COMPARE) {
        return false;
    }
    enter(b, SRVB_FAILED, now_ms);
    owe(b, SRVB_ACT_NO);
    return true;
}

bool srvb_forget(srvb_t *b, uint32_t now_ms)
{
    if (b->st == SRVB_COMPARE || b->st == SRVB_WAIT) {
        return false;
    }
    owe(b, SRVB_ACT_FORGET);
    if (b->st != SRVB_NONE && b->st != SRVB_FAILED) {
        enter(b, SRVB_UNBONDED, now_ms);
    }
    return true;
}

void srvb_step(srvb_t *b, uint32_t now_ms)
{
    const uint32_t age = now_ms - b->t;
    if (b->st == SRVB_COMPARE && age >= SRVB_CMP_MS) {
        enter(b, SRVB_FAILED, now_ms);
        owe(b, SRVB_ACT_NO);
    } else if ((b->st == SRVB_PAIRING || b->st == SRVB_WAIT) && age >= SRVB_CMP_MS) {
        enter(b, SRVB_FAILED, now_ms);
        owe(b, SRVB_ACT_FORGET);
    } else if (b->st == SRVB_FAILED && age >= SRVB_NOTE_MS) {
        enter(b, b->up ? SRVB_UNBONDED : SRVB_NONE, now_ms);
    }
}

srvb_act_t srvb_take(srvb_t *b)
{
    static const srvb_act_t k_order[] = {
        SRVB_ACT_NO, SRVB_ACT_FORGET, SRVB_ACT_SECURE, SRVB_ACT_YES,
        SRVB_ACT_FORGET_OTHERS,
    };
    for (size_t i = 0; i < sizeof(k_order) / sizeof(k_order[0]); ++i) {
        const uint8_t bit = (uint8_t)(1u << (unsigned)k_order[i]);
        if ((b->due & bit) != 0u) {
            b->due = (uint8_t)(b->due & (uint8_t)~bit);
            return k_order[i];
        }
    }
    return SRVB_ACT_NONE;
}

bool srvb_writes_keys(uint8_t kind)
{
    return kind == SRV_CMD_PAIR || kind == SRV_CMD_FORGET
           || kind == SRV_CMD_UNBIND;
}

srvb_ask_t srvb_ask(srvb_t *b, uint8_t kind, bool held, bool quiet,
                    uint32_t now_ms)
{
    if (srvb_writes_keys(kind)) {
        if (held) {
            return SRVB_ASK_HELD;
        }
        if (!quiet) {
            return SRVB_ASK_LIVE;
        }
    }
    bool ok = false;
    switch (kind) {
    case SRV_CMD_PAIR:     ok = srvb_pair(b, now_ms); break;
    case SRV_CMD_SAME:     ok = srvb_confirm(b, now_ms); break;
    case SRV_CMD_NOT_SAME: ok = srvb_refuse(b, now_ms); break;
    case SRV_CMD_FORGET:   ok = srvb_forget(b, now_ms); break;
    case SRV_CMD_UNBIND:   ok = true; break;
    default:               break;
    }
    return ok ? SRVB_ASK_TAKEN : SRVB_ASK_REFUSED;
}

bool srvb_holds_keys(const srvb_t *b)
{
    return pairing(b)
           || (b->due & (1u << SRVB_ACT_FORGET | 1u << SRVB_ACT_FORGET_OTHERS)) != 0u;
}

bool srvb_bonded(const srvb_t *b)
{
    return b->st == SRVB_BONDED;
}

uint8_t srvb_secs_left(const srvb_t *b, uint32_t now_ms)
{
    if (b->st != SRVB_COMPARE) {
        return 0u;
    }
    const uint32_t age = now_ms - b->t;
    return age >= SRVB_CMP_MS ? 0u : (uint8_t)((SRVB_CMP_MS - age + 999u) / 1000u);
}
