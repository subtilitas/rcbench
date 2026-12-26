/**
 * @file
 * @brief The printer files the panel knows (prn_index.h): the index
 *        filled from the files' texts, and the scan's match.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prn_index.h"

#include <stdio.h>
#include <string.h>

#include "prn_ble.h"
#include "prn_builtin.h"

_Static_assert(PRN_INDEX_MAX < BLEU_MATCH_NONE,
               "an entry's index is a bleuart match");

void prn_index_clear(prn_index_t *x)
{
    if (x != NULL) {
        memset(x, 0, sizeof(*x));
    }
}

/**
 * @brief The id a file name names: the part before a `.prn` in any letter
 *        case, else the whole name; cut to PRN_ID_MAX characters.
 * @param file The file name.
 * @param out  Receives the id.
 */
static void id_of_name(const char *file, char out[PRN_ID_MAX + 1u])
{
    size_t n = strlen(file);
    if (n >= 4u && file[n - 4u] == '.'
        && (file[n - 3u] | 0x20) == 'p' && (file[n - 2u] | 0x20) == 'r'
        && (file[n - 1u] | 0x20) == 'n') {
        n -= 4u;
    }
    if (n > PRN_ID_MAX) {
        n = PRN_ID_MAX;
    }
    memcpy(out, file, n);
    out[n] = '\0';
}

/**
 * @brief A new entry for @p file, or none when its kind's room is used.
 * @param x       The index.
 * @param file    Its file name.
 * @param builtin In the firmware.
 * @return The entry, zeroed but for its file name, id and kind; NULL when
 *         none is added.
 */
static prn_entry_t *entry_new(prn_index_t *x, const char *file, bool builtin)
{
    unsigned have = 0u;
    for (unsigned i = 0u; i < x->n; ++i) {
        have += x->e[i].builtin ? 1u : 0u;
    }
    if (builtin ? have >= PRN_INDEX_BUILTIN : x->card >= PRN_INDEX_CARD) {
        if (!builtin) {
            ++x->over;
        }
        return NULL;
    }
    if (x->n >= PRN_INDEX_MAX) {
        return NULL;
    }
    prn_entry_t *e = &x->e[x->n++];
    memset(e, 0, sizeof(*e));
    snprintf(e->file, sizeof(e->file), "%s", file);
    id_of_name(file, e->id);
    e->builtin = builtin;
    if (!builtin) {
        ++x->card;
    }
    return e;
}

int prn_index_add(prn_index_t *x, const char *file, const char *txt,
                  size_t n, bool builtin, prn_spec_t *scratch)
{
    if (x == NULL || file == NULL || scratch == NULL) {
        return -1;
    }
    prn_entry_t *e = entry_new(x, file, builtin);
    if (e == NULL) {
        return -1;
    }
    prn_perr_t err = { 0u, 0u };
    if (txt == NULL || n == 0u || n > PRN_FILE_MAX) {
        e->code = 1u;   /* E01: empty or over 8,192B */
    } else if (!prn_parse(txt, n, file, scratch, &err)) {
        e->code = err.code != 0u ? err.code : 1u;
        e->line = err.line;
    } else {
        snprintf(e->id, sizeof(e->id), "%s", scratch->id);
        snprintf(e->name, sizeof(e->name), "%s", scratch->name);
        e->version = scratch->version;
        e->nmatch = scratch->nmatch <= PRN_MATCHES ? scratch->nmatch
                                                   : (uint8_t)PRN_MATCHES;
        memcpy(e->match, scratch->match, sizeof(e->match));
    }
    return (int)(e - x->e);
}

int prn_index_add_unread(prn_index_t *x, const char *file)
{
    if (x == NULL || file == NULL) {
        return -1;
    }
    prn_entry_t *e = entry_new(x, file, false);
    if (e == NULL) {
        return -1;
    }
    e->code = PRN_INDEX_E_READ;
    return (int)(e - x->e);
}

unsigned prn_index_add_builtins(prn_index_t *x, prn_spec_t *scratch)
{
    unsigned taken = 0u;
    for (unsigned i = 0u; x != NULL && i < prn_builtin_n; ++i) {
        const int k = prn_index_add(x, prn_builtin[i].name,
                                    prn_builtin[i].text, prn_builtin[i].len,
                                    true, scratch);
        taken += (k >= 0 && x->e[k].code == 0u) ? 1u : 0u;
    }
    return taken;
}

/* cppcheck-suppress constParameterPointer ; bleu_match_fn's type */
bool prn_index_match(void *ctx, const bleu_addr_t *addr,
                     const bleu_adv_t *adv, bleu_match_t *out)
{
    const prn_index_t *x = (const prn_index_t *)ctx;
    if (x == NULL || addr == NULL || adv == NULL || out == NULL) {
        return false;
    }
    prn_ble_adv_t a;
    prn_ble_adv_of(addr, adv, &a);
    unsigned sc = 0u;
    const int win = prn_index_best(x, &a.a, &sc);
    if (win < 0) {
        return false;
    }
    out->idx = (uint8_t)win;
    out->score = (uint8_t)sc;
    return true;
}

