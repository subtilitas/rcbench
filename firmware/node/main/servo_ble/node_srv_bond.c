/**
 * @file
 * @brief The servo node's bond rules and pairing window (node_srv_bond.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_bond.h"

#include <stddef.h>

#include "rcnode.h"

nbd_class_t nbd_class(uint8_t op, uint8_t arg)
{
    return (nbd_class_t)rcnode_srv_bond_class(op, arg);
}

bool nbd_should_secure(bool stored, bool encrypted)
{
    return stored && !encrypted;
}

bool nbd_bonded(const nbd_sec_t *s)
{
    return s != NULL && s->encrypted && s->authenticated && s->bonded
           && s->key_size == NBD_KEY_BYTES;
}

bool nbd_allows(uint8_t op, uint8_t arg, bool bonded, bool app_mode)
{
    switch (nbd_class(op, arg)) {
    case NBD_ALWAYS:
        return true;
    case NBD_APP:
        return bonded || app_mode;
    case NBD_PANEL:
        return bonded;
    default:
        return false;
    }
}

/**
 * @brief Enter a state.
 * @param p The window.  @param st The state.  @param now_ms The clock, ms.
 */
static void enter(nbd_pair_t *p, nbd_pst_t st, uint32_t now_ms)
{
    p->st = (uint8_t)st;
    p->t = now_ms;
    if (st != NBD_P_COMPARE && st != NBD_P_WAIT) {
        p->num = 0u;
    }
}

/** @brief APP MODE's namespace and key: 1 on, 0 off. */
static const ncore_rec_t k_rec_app = { "srvbond", "app", NCORE_REC_U8, 0u };
/** @brief Its mark: a mode was stored (ncore_kept_lookup()). */
static const ncore_rec_t k_mark_app = { "kept", "app", NCORE_REC_U8, 0u };

bool nbd_app_load(const ncore_store_t *s, uint8_t *note)
{
    uint8_t v = 0u;
    const ncore_read_t got = ncore_kept_lookup(s, &k_rec_app, &k_mark_app, &v,
                                               sizeof v);
    const bool sound = got == NCORE_READ_NONE
                       || (got == NCORE_READ_OK && v <= 1u);
    *note = (uint8_t)(sound ? NBD_APP_KEPT : NBD_APP_UNREAD);
    return got == NCORE_READ_NONE || (got == NCORE_READ_OK && v == 1u);
}

/**
 * @brief Write APP MODE.
 * @param a      The way to the store.
 * @param s      The store.
 * @param on     The mode.
 * @param wait   The wait before the next write, should this one fail, ms.
 * @param now_ms The clock, ms.
 * @return true when the store took it.
 */
static bool app_write(nbd_app_t *a, const ncore_store_t *s, bool on,
                      uint32_t wait, uint32_t now_ms)
{
    const uint8_t v = on ? 1u : 0u;
    const bool ok = ncore_kept_save(s, &k_rec_app, &k_mark_app, &v, sizeof v);
    a->note = (uint8_t)(ok ? NBD_APP_KEPT : NBD_APP_UNSAVED);
    a->wait_ms = wait;
    a->from_ms = now_ms;
    return ok;
}

bool nbd_app_switch(nbd_app_t *a, const ncore_store_t *s, bool on,
                    uint32_t now_ms)
{
    return app_write(a, s, on, NBD_APP_AGAIN_MS, now_ms);
}

bool nbd_app_step(nbd_app_t *a, const ncore_store_t *s, bool on, bool quiet,
                  uint32_t now_ms)
{
    if (a->note != NBD_APP_UNSAVED || !quiet
        || now_ms - a->from_ms < a->wait_ms) {
        return false;
    }
    const uint32_t next = a->wait_ms < NBD_APP_AGAIN_MAX_MS / 2u
                              ? a->wait_ms * 2u : NBD_APP_AGAIN_MAX_MS;
    return app_write(a, s, on, next, now_ms);
}

void nbd_init(nbd_pair_t *p)
{
    p->st = NBD_P_CLOSED;
    p->t = 0u;
    p->num = 0u;
}

bool nbd_open(nbd_pair_t *p, uint32_t now_ms)
{
    if (p->st == NBD_P_COMPARE || p->st == NBD_P_WAIT) {
        return false;
    }
    enter(p, NBD_P_OPEN, now_ms);
    return true;
}

bool nbd_takes(const nbd_pair_t *p)
{
    return p->st == NBD_P_OPEN || p->st == NBD_P_COMPARE
           || p->st == NBD_P_WAIT;
}

uint8_t nbd_sec_lvl(const nbd_pair_t *p)
{
    return (uint8_t)(nbd_takes(p) ? 0u : 1u);
}

nbd_ans_t nbd_number(nbd_pair_t *p, uint32_t num, uint32_t now_ms)
{
    if (p->st != NBD_P_OPEN || (uint32_t)(now_ms - p->t) >= NBD_OPEN_MS) {
        return NBD_ANS_NO;
    }
    enter(p, NBD_P_COMPARE, now_ms);
    p->num = num % 1000000u;
    return NBD_ANS_NONE;
}

nbd_ans_t nbd_confirm(nbd_pair_t *p, uint32_t now_ms)
{
    if (p->st != NBD_P_COMPARE || (uint32_t)(now_ms - p->t) >= NBD_CMP_MS) {
        return NBD_ANS_NONE;
    }
    enter(p, NBD_P_WAIT, now_ms);
    return NBD_ANS_YES;
}

nbd_ans_t nbd_refuse(nbd_pair_t *p, uint32_t now_ms)
{
    if (p->st != NBD_P_COMPARE) {
        return NBD_ANS_NONE;
    }
    enter(p, NBD_P_FAILED, now_ms);
    return NBD_ANS_NO;
}

nbd_ans_t nbd_step(nbd_pair_t *p, uint32_t now_ms)
{
    const uint32_t age = now_ms - p->t;
    switch (p->st) {
    case NBD_P_OPEN:
        if (age >= NBD_OPEN_MS) {
            enter(p, NBD_P_CLOSED, now_ms);
        }
        return NBD_ANS_NONE;
    case NBD_P_COMPARE:
        if (age >= NBD_CMP_MS) {
            enter(p, NBD_P_FAILED, now_ms);
            return NBD_ANS_NO;
        }
        return NBD_ANS_NONE;
    case NBD_P_WAIT:
        if (age >= NBD_CMP_MS) {
            enter(p, NBD_P_FAILED, now_ms);
        }
        return NBD_ANS_NONE;
    case NBD_P_PAIRED:
    case NBD_P_FAILED:
    case NBD_P_FULL:
        if (age >= NBD_NOTE_MS) {
            enter(p, NBD_P_CLOSED, now_ms);
        }
        return NBD_ANS_NONE;
    default:
        return NBD_ANS_NONE;
    }
}

nbd_res_t nbd_result(nbd_pair_t *p, int status, const nbd_sec_t *s,
                     uint32_t now_ms)
{
    const bool pairing = p->st == NBD_P_COMPARE || p->st == NBD_P_WAIT;
    const bool bond = status == 0 && nbd_bonded(s);
    if (pairing) {
        enter(p, bond && p->st == NBD_P_WAIT ? NBD_P_PAIRED : NBD_P_FAILED,
              now_ms);
    }
    /* A link encrypted without a bond is no panel: its keys go.  A failed
     * encryption leaves nothing to keep either. */
    if (status == 0 && s != NULL && s->encrypted && !bond) {
        return NBD_R_DROP;
    }
    return NBD_R_KEEP;
}

void nbd_link_end(nbd_pair_t *p, uint32_t now_ms)
{
    if (p->st == NBD_P_COMPARE || p->st == NBD_P_WAIT) {
        enter(p, NBD_P_FAILED, now_ms);
    }
}

void nbd_full(nbd_pair_t *p, uint32_t now_ms)
{
    enter(p, NBD_P_FULL, now_ms);
}

bool nbd_repeat(const nbd_pair_t *p)
{
    return nbd_takes(p);
}

uint8_t nbd_secs_left(const nbd_pair_t *p, uint32_t now_ms)
{
    /* The window and the comparison both last 30s. */
    _Static_assert(NBD_OPEN_MS == NBD_CMP_MS, "one length for both");
    const uint32_t len = NBD_OPEN_MS;
    if (p->st != NBD_P_OPEN && p->st != NBD_P_COMPARE) {
        return 0u;
    }
    const uint32_t age = now_ms - p->t;
    if (age >= len) {
        return 0u;
    }
    return (uint8_t)((len - age + 999u) / 1000u);
}
