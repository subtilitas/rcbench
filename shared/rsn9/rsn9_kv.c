/**
 * @file
 * @brief The servo node(9x)'s status line (rsn9_kv.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rsn9_kv.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_power.h"

_Static_assert(RSN9_KV_POWER_REGS == LINK_PW_COUNT_RSN9,
               "the line reads POWER registers 0 to 12");
_Static_assert(RSN9_ST_FAULT == 10, "one name for each rsn9_state_t");

/** @brief The controller's states by rsn9_state_t. */
static const char *const k_states[] = {
    "OFF", "ACK", "RAMP", "F7", "F8", "F9A", "F9B", "PORTS", "RUN", "HOLD",
    "FAULT",
};

/** @brief The number of states. */
#define STATES (sizeof k_states / sizeof k_states[0])

const char *rsn9_kv_state_name(unsigned state)
{
    return state < STATES ? k_states[state] : "?";
}

void rsn9_kv_fill(const rsn9_status_t *st, const uint16_t *pw,
                  const rsn9_kv_hw_t *hw, rsn9_kv_t *out)
{
    memset(out, 0, sizeof(*out));
    out->state     = (uint8_t)st->state;
    out->reason    = (uint8_t)st->reason;
    out->kept      = (uint8_t)hw->kept;
    out->latched   = st->latched;
    out->asked     = hw->asked;
    out->set_mv    = st->set_mv;
    out->vin_mv    = st->vin_mv;
    out->rail_mv   = st->rail_mv;
    out->rail_en   = hw->rail_en;
    out->cut       = hw->cut;
    out->ports_on  = pw[LINK_PW_PORT_ON];
    out->port_want = pw[LINK_PW_PORT_WANT];
    out->fitted    = pw[LINK_PW_FITTED];
    out->bec       = pw[LINK_PW_BEC];
    out->tripped   = pw[LINK_PW_TRIPPED];
    out->hb        = hw->hb;
    out->crit_n    = hw->crit_n;
    out->tps_int_n = hw->tps_int_n;
    out->sw_fitted = st->sw_fitted;
    out->checked   = st->ports_checked;
    out->restarts  = st->restarts;
}

size_t rsn9_kv_format(const rsn9_kv_t *kv, char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return 0u;
    }
    const int n = snprintf(
        buf, cap,
        "rsn9 kv v=%u state=%s reason=%u kept=%u latch=%u ask=%u set_mv=%u "
        "vin_mv=%u rail_mv=%u en=%u cut=%X on=%X want=%X fit=%X bec=%X "
        "trip=%X hb=%u crit=%u tint=%u swf=%u chk=%u rst=%u",
        RSN9_KV_VERSION, rsn9_kv_state_name(kv->state), (unsigned)kv->reason,
        (unsigned)kv->kept, (unsigned)kv->latched, (unsigned)kv->asked,
        (unsigned)kv->set_mv, (unsigned)kv->vin_mv, (unsigned)kv->rail_mv,
        (unsigned)kv->rail_en, (unsigned)kv->cut, (unsigned)kv->ports_on,
        (unsigned)kv->port_want, (unsigned)kv->fitted, (unsigned)kv->bec,
        (unsigned)kv->tripped, (unsigned)kv->hb, (unsigned)kv->crit_n,
        (unsigned)kv->tps_int_n, (unsigned)kv->sw_fitted,
        (unsigned)kv->checked, (unsigned)kv->restarts);
    if (n < 0 || (size_t)n >= cap) {
        buf[0] = '\0';
        return 0u;
    }
    return (size_t)n;
}

/** @brief How a key's value reads. */
typedef enum {
    KV_DEC,   /**< decimal                    */
    KV_HEX,   /**< hexadecimal, no prefix     */
    KV_BOOL,  /**< 0 or 1                     */
    KV_STATE, /**< a state's name             */
} kv_kind_t;

/** @brief One key of the line. */
typedef struct {
    const char *key;  /**< as written                 */
    kv_kind_t   kind; /**< how its value reads        */
    uint32_t    max;  /**< the largest value taken    */
} kv_key_t;

/** @brief The keys of version 1 in order. */
static const kv_key_t k_keys[] = {
    { "state", KV_STATE, 0u },  { "reason", KV_DEC, 0xFFu },
    { "kept", KV_DEC, 0xFFu },  { "latch", KV_BOOL, 1u },
    { "ask", KV_BOOL, 1u },     { "set_mv", KV_DEC, 0xFFFFu },
    { "vin_mv", KV_DEC, 0xFFFFu }, { "rail_mv", KV_DEC, 0xFFFFu },
    { "en", KV_BOOL, 1u },      { "cut", KV_HEX, 0xFFu },
    { "on", KV_HEX, 0xFFFFu },  { "want", KV_HEX, 0xFFFFu },
    { "fit", KV_HEX, 0xFFFFu }, { "bec", KV_HEX, 0xFFFFu },
    { "trip", KV_HEX, 0xFFFFu }, { "hb", KV_BOOL, 1u },
    { "crit", KV_BOOL, 1u },    { "tint", KV_BOOL, 1u },
    { "swf", KV_BOOL, 1u },     { "chk", KV_BOOL, 1u },
    { "rst", KV_DEC, 0xFFFFu },
};

/** @brief The number of keys of version 1. */
#define KEYS (sizeof k_keys / sizeof k_keys[0])

/**
 * @brief Whether a character ends the line: its terminating 0, a CR or an LF.
 * @param c The character.
 * @return true when a character ends the line.
 */
static bool at_end(char c)
{
    return c == '\0' || c == '\r' || c == '\n';
}

/**
 * @brief A number of digits up to the next space or the end.
 * @param p   The digits; advanced past them.
 * @param hex Hexadecimal, else decimal.
 * @param max The largest value taken.
 * @param out Receives the value.
 * @return true for 1 to 5 digits and a value up to @p max.
 */
static bool number(const char **p, bool hex, uint32_t max, uint32_t *out)
{
    uint32_t v = 0u;
    unsigned digits = 0u;
    for (const char *s = *p; *s != ' ' && !at_end(*s); ++s) {
        unsigned d;
        if (*s >= '0' && *s <= '9') {
            d = (unsigned)(*s - '0');
        } else if (hex && *s >= 'A' && *s <= 'F') {
            d = (unsigned)(*s - 'A') + 10u;
        } else {
            return false;
        }
        if (++digits > 5u) {
            return false;
        }
        v = v * (hex ? 16u : 10u) + d;
        *p = s + 1;
    }
    if (digits == 0u || v > max) {
        return false;
    }
    *out = v;
    return true;
}

/**
 * @brief A state's name up to the next space or the end.
 * @param p   The name; advanced past it.
 * @param out Receives the state.
 * @return true for one of the names.
 */
static bool state_of(const char **p, uint32_t *out)
{
    const size_t len = strcspn(*p, " \r\n");
    for (unsigned s = 0; s < STATES; ++s) {
        if (strlen(k_states[s]) == len && strncmp(*p, k_states[s], len) == 0) {
            *out = s;
            *p += len;
            return true;
        }
    }
    return false;
}

/**
 * @brief Put a key's value in its field.
 * @param kv  The values.
 * @param i   The key's index in k_keys.
 * @param v   The value.
 */
static void put(rsn9_kv_t *kv, unsigned i, uint32_t v)
{
    const bool b = v != 0u;
    switch (i) {
    case 0u:  kv->state = (uint8_t)v; break;
    case 1u:  kv->reason = (uint8_t)v; break;
    case 2u:  kv->kept = (uint8_t)v; break;
    case 3u:  kv->latched = b; break;
    case 4u:  kv->asked = b; break;
    case 5u:  kv->set_mv = (uint16_t)v; break;
    case 6u:  kv->vin_mv = (uint16_t)v; break;
    case 7u:  kv->rail_mv = (uint16_t)v; break;
    case 8u:  kv->rail_en = b; break;
    case 9u:  kv->cut = (uint8_t)v; break;
    case 10u: kv->ports_on = (uint16_t)v; break;
    case 11u: kv->port_want = (uint16_t)v; break;
    case 12u: kv->fitted = (uint16_t)v; break;
    case 13u: kv->bec = (uint16_t)v; break;
    case 14u: kv->tripped = (uint16_t)v; break;
    case 15u: kv->hb = b; break;
    case 16u: kv->crit_n = b; break;
    case 17u: kv->tps_int_n = b; break;
    case 18u: kv->sw_fitted = b; break;
    case 19u: kv->checked = b; break;
    default:  kv->restarts = (uint16_t)v; break;
    }
}

bool rsn9_kv_parse(const char *line, rsn9_kv_t *out)
{
    static const char k_head[] = "rsn9 kv v=1";
    if (line == NULL || out == NULL
        || strncmp(line, k_head, sizeof k_head - 1u) != 0) {
        return false;
    }
    /* Read in place up to the first CR, LF or 0: no length limit, so pairs
     * a later firmware adds after rst do not refuse the line. */
    const char *p = line + (sizeof k_head - 1u);
    rsn9_kv_t kv;
    memset(&kv, 0, sizeof kv);
    for (unsigned i = 0; i < KEYS; ++i) {
        const size_t klen = strlen(k_keys[i].key);
        if (*p != ' ' || strncmp(p + 1, k_keys[i].key, klen) != 0
            || p[1 + klen] != '=') {
            return false;
        }
        p += 2u + klen;
        uint32_t v = 0u;
        const bool ok = k_keys[i].kind == KV_STATE
                            ? state_of(&p, &v)
                            : number(&p, k_keys[i].kind == KV_HEX,
                                     k_keys[i].max, &v);
        if (!ok || (*p != ' ' && !at_end(*p))) {
            return false;
        }
        put(&kv, i, v);
    }
    /* Pairs after the last key are a later firmware's: taken as they are. */
    *out = kv;
    return true;
}

bool rsn9_kv_tick(rsn9_kv_tick_t *t, uint32_t now, bool host)
{
    if (!host) {
        t->open = false;
        return false;
    }
    if (!t->open || (int32_t)(now - t->next_ms) >= 0) {
        t->open = true;
        t->next_ms = now + RSN9_KV_PERIOD_MS;
        return true;
    }
    return false;
}
