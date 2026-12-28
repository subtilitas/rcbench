/**
 * @file
 * @brief The printer files the panel knows (prn_index.h): which file drives
 *        an id, the order of precedence, the scores, the frame task's
 *        copy.  The index is filled by prn_index_build.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prn_index.h"
#include "prn_index_test.h"

#include <string.h>


/** @brief The frame task's copy. */
static prn_index_t s_now;

int prn_index_driver(const prn_index_t *x, const char *id)
{
    if (x == NULL || id == NULL || id[0] == '\0') {
        return -1;
    }
    int built = -1;
    int card = -1;
    for (unsigned i = 0u; i < x->n; ++i) {
        const prn_entry_t *e = &x->e[i];
        if (e->code != 0u || strcmp(e->id, id) != 0) {
            continue;
        }
        int *slot = e->builtin ? &built : &card;
        if (*slot < 0 || e->version > x->e[*slot].version) {
            *slot = (int)i;
        }
    }
    if (card >= 0 && (built < 0
                      || x->e[card].version > x->e[built].version)) {
        return card;
    }
    return built;
}

int prn_index_refused(const prn_index_t *x, const char *id)
{
    for (unsigned i = 0u; x != NULL && id != NULL && i < x->n; ++i) {
        const prn_entry_t *e = &x->e[i];
        if (!e->builtin && e->code != 0u && strcmp(e->id, id) == 0) {
            return (int)i;
        }
    }
    return -1;
}

bool prn_index_in_force(const prn_index_t *x, int i)
{
    return x != NULL && i >= 0 && (unsigned)i < x->n && x->e[i].code == 0u
           && prn_index_driver(x, x->e[i].id) == i;
}

/**
 * @brief Whether entry @p a goes before entry @p b in prn_index_order().
 * @param x The index.
 * @param a One entry.
 * @param b The other.
 * @return true when entry @p a goes before entry @p b in prn_index_order().
 */
static bool before(const prn_index_t *x, uint8_t a, uint8_t b)
{
    const prn_entry_t *ea = &x->e[a];
    const prn_entry_t *eb = &x->e[b];
    if (ea->builtin != eb->builtin) {
        return ea->builtin;
    }
    if (ea->builtin) {
        return a < b;
    }
    return strcmp(ea->id, eb->id) < 0;
}

unsigned prn_index_order(const prn_index_t *x, uint8_t *out, unsigned max)
{
    unsigned n = 0u;
    for (unsigned i = 0u; x != NULL && out != NULL && i < x->n; ++i) {
        if (n >= max || !prn_index_in_force(x, (int)i)) {
            continue;
        }
        /* Insertion: at most PRN_INDEX_MAX entries. */
        unsigned k = n;
        while (k > 0u && before(x, (uint8_t)i, out[k - 1u])) {
            out[k] = out[k - 1u];
            --k;
        }
        out[k] = (uint8_t)i;
        ++n;
    }
    return n;
}

unsigned prn_index_score(const prn_index_t *x, int i, const prn_adv_t *adv)
{
    if (x == NULL || i < 0 || (unsigned)i >= x->n || x->e[i].code != 0u) {
        return 0u;
    }
    return prn_match_lines(x->e[i].match, x->e[i].nmatch, adv);
}

int prn_index_best(const prn_index_t *x, const prn_adv_t *adv, unsigned *sc)
{
    uint8_t order[PRN_INDEX_MAX];
    const unsigned n = prn_index_order(x, order, PRN_INDEX_MAX);
    int win = -1;
    unsigned top = 0u;
    for (unsigned k = 0u; k < n; ++k) {
        const unsigned s = prn_index_score(x, order[k], adv);
        if (s > top) {
            top = s;
            win = order[k];
        }
    }
    *sc = top;
    return win;
}

int prn_index_best_for(const prn_index_t *x, const char *addr,
                       const char *name)
{
    bleu_addr_t a;
    if (x == NULL || !bleu_addr_parse(addr, &a)) {
        return -1;
    }
    prn_adv_t adv;
    memset(&adv, 0, sizeof(adv));
    for (unsigned i = 0u; i < 6u; ++i) {
        adv.addr[i] = a.val[5u - i];
    }
    adv.addr_public = a.type == BLEU_ADDR_PUBLIC;
    adv.name = (name != NULL && name[0] != '\0') ? name : NULL;
    unsigned sc = 0u;
    return prn_index_best(x, &adv, &sc);
}

void prn_index_show(const prn_index_t *x)
{
    if (x == NULL) {
        memset(&s_now, 0, sizeof(s_now));
    } else if (x != &s_now) {
        s_now = *x;
    }
}

const prn_index_t *prn_index_now(void)
{
    return &s_now;
}
