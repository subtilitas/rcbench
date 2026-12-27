/**
 * @file
 * @brief The discovery match of a printer file (prn_spec.h): whether an
 *        advertisement meets a file's `match` lines, and its score.
 *
 * Pure C: no heap, no clock read, no I/O.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "prn_spec.h"

/**
 * @brief Whether an advertised name starts with a prefix.
 * @param name   the name
 * @param m      the match line
 * @param nocase compare without regard to case
 * @return true when an advertised name starts with a prefix
 */
static bool prefix(const char *name, const prn_match_t *m, bool nocase)
{
    if (name == NULL || strlen(name) < m->len) {
        return false;
    }
    for (unsigned i = 0; i < m->len; ++i) {
        char a = name[i];
        char b = (char)m->b[i];
        if (nocase) {
            a = (a >= 'A' && a <= 'Z') ? (char)(a + 32) : a;
            b = (b >= 'A' && b <= 'Z') ? (char)(b + 32) : b;
        }
        if (a != b) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Whether an advertisement lists a UUID.
 * @param adv the advertisement
 * @param m   the match line, 2 or 16 bytes
 * @return true when an advertisement lists a UUID
 */
static bool lists(const prn_adv_t *adv, const prn_match_t *m)
{
    const uint8_t *list = (m->len == 2u) ? adv->uuid16 : adv->uuid128;
    const unsigned n = (m->len == 2u) ? adv->n16 : adv->n128;
    for (unsigned i = 0; list != NULL && i < n; ++i) {
        if (memcmp(list + (size_t)i * m->len, m->b, m->len) == 0) {
            return true;
        }
    }
    return false;
}

unsigned prn_match(const prn_spec_t *s, const prn_adv_t *adv)
{
    return s != NULL ? prn_match_lines(s->match, s->nmatch, adv) : 0u;
}

unsigned prn_match_lines(const prn_match_t *lines, unsigned n,
                         const prn_adv_t *adv)
{
    static const uint8_t k_score[4] = { 4u, 2u, 2u, 1u };
    bool used[4] = { false, false, false, false };
    bool hit[4] = { false, false, false, false };
    if (lines == NULL || adv == NULL) {
        return 0u;
    }
    for (unsigned i = 0; i < n && i < PRN_MATCHES; ++i) {
        const prn_match_t *m = &lines[i];
        if (m->kind > PRN_M_SVC) {
            continue;
        }
        used[m->kind] = true;
        bool h;
        switch (m->kind) {
        case PRN_M_OUI:
            h = adv->addr_public && memcmp(adv->addr, m->b, 3u) == 0;
            break;
        case PRN_M_NAME:
        case PRN_M_INAME:
            h = prefix(adv->name, m, m->kind == PRN_M_INAME);
            break;
        default:
            h = lists(adv, m);
            break;
        }
        hit[m->kind] = hit[m->kind] || h;
    }
    unsigned score = 0u;
    bool any = false;
    /* name and iname are one kind for the AND rule */
    const bool names_used = used[PRN_M_NAME] || used[PRN_M_INAME];
    const bool names_hit = hit[PRN_M_NAME] || hit[PRN_M_INAME];
    if (used[PRN_M_OUI]) {
        if (!hit[PRN_M_OUI]) {
            return 0u;
        }
        score += k_score[PRN_M_OUI];
        any = true;
    }
    if (names_used) {
        if (!names_hit) {
            return 0u;
        }
        score += k_score[PRN_M_NAME];
        any = true;
    }
    if (used[PRN_M_SVC]) {
        if (!hit[PRN_M_SVC]) {
            return 0u;
        }
        score += k_score[PRN_M_SVC];
        any = true;
    }
    return any ? score : 0u;
}
