/**
 * @file
 * @brief The node core's settings records (ncore_store.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "ncore_store.h"

#include <string.h>

/**
 * @brief Whether a namespace or key has 1 to NCORE_KEY_MAX characters.
 * @param s the name; NULL is not
 * @return true when a namespace or key has 1 to NCORE_KEY_MAX characters
 */
static bool name_ok(const char *s)
{
    if (s == NULL) {
        return false;
    }
    size_t n = 0u;
    while (n <= NCORE_KEY_MAX && s[n] != '\0') {
        ++n;
    }
    return n > 0u && n <= NCORE_KEY_MAX;
}

bool ncore_rec_ok(const ncore_rec_t *r)
{
    if (r == NULL || !name_ok(r->ns) || !name_ok(r->key)) {
        return false;
    }
    switch (r->kind) {
    case NCORE_REC_U8:
    case NCORE_REC_U16:
        return true;
    case NCORE_REC_STR:
    case NCORE_REC_BLOB:
        return r->size > 0u;
    default:
        return false;
    }
}

bool ncore_rec_fits(const ncore_rec_t *r, size_t n)
{
    if (!ncore_rec_ok(r)) {
        return false;
    }
    switch (r->kind) {
    case NCORE_REC_U8:   return n == 1u;
    case NCORE_REC_U16:  return n == 2u;
    case NCORE_REC_STR:  return n > 0u && n <= (size_t)r->size + 1u;
    default:             return n == r->size;
    }
}

ncore_read_t ncore_lookup(const ncore_store_t *s, const ncore_rec_t *r,
                          void *buf, size_t n)
{
    if (s == NULL || s->get == NULL || buf == NULL || !ncore_rec_fits(r, n)) {
        return NCORE_READ_ERROR;
    }
    const ncore_read_t got = s->get(s->ctx, r, buf, n);
    if (got != NCORE_READ_OK) {
        return got;
    }
    if (r->kind == NCORE_REC_STR && memchr(buf, '\0', n) == NULL) {
        ((char *)buf)[0] = '\0';
        return NCORE_READ_ERROR;
    }
    return NCORE_READ_OK;
}

bool ncore_load(const ncore_store_t *s, const ncore_rec_t *r, void *buf,
                size_t n)
{
    return ncore_lookup(s, r, buf, n) == NCORE_READ_OK;
}

bool ncore_save(const ncore_store_t *s, const ncore_rec_t *r, const void *buf,
                size_t n)
{
    if (s == NULL || s->set == NULL || buf == NULL || !ncore_rec_fits(r, n)) {
        return false;
    }
    if (r->kind == NCORE_REC_STR) {
        const char *t = memchr(buf, '\0', n);
        if (t == NULL) {
            return false;
        }
        n = (size_t)(t - (const char *)buf) + 1u;
    }
    return s->set(s->ctx, r, buf, n);
}

bool ncore_erase(const ncore_store_t *s, const ncore_rec_t *r)
{
    if (s == NULL || s->erase == NULL || !ncore_rec_ok(r)) {
        return false;
    }
    return s->erase(s->ctx, r);
}

/**
 * @brief Set a record's mark unless it is set.
 * @param s    the backend
 * @param mark the mark
 * @return true when it is set
 */
static bool mark_set(const ncore_store_t *s, const ncore_rec_t *mark)
{
    uint8_t m = 0u;
    if (ncore_lookup(s, mark, &m, sizeof m) == NCORE_READ_OK) {
        return true;
    }
    m = 1u;
    return ncore_save(s, mark, &m, sizeof m);
}

ncore_read_t ncore_kept_lookup(const ncore_store_t *s, const ncore_rec_t *r,
                               const ncore_rec_t *mark, void *buf, size_t n)
{
    const ncore_read_t got = ncore_lookup(s, r, buf, n);
    if (got == NCORE_READ_OK) {
        (void)mark_set(s, mark);    /* not taken: at the next start again */
        return got;
    }
    uint8_t m = 0u;
    return got == NCORE_READ_NONE
                   && ncore_lookup(s, mark, &m, sizeof m) == NCORE_READ_NONE
               ? NCORE_READ_NONE : NCORE_READ_ERROR;
}

bool ncore_kept_save(const ncore_store_t *s, const ncore_rec_t *r,
                     const ncore_rec_t *mark, const void *buf, size_t n)
{
    return ncore_save(s, r, buf, n) && mark_set(s, mark);
}

bool ncore_kept_erase(const ncore_store_t *s, const ncore_rec_t *r,
                      const ncore_rec_t *mark)
{
    return ncore_erase(s, mark) && ncore_erase(s, r);
}

void ncore_again_start(ncore_again_t *a, uint32_t now_ms)
{
    a->wait_ms = NCORE_AGAIN_MS;
    a->from_ms = now_ms;
}

bool ncore_again_due(ncore_again_t *a, uint32_t now_ms)
{
    if (now_ms - a->from_ms < a->wait_ms) {
        return false;
    }
    a->wait_ms = a->wait_ms < NCORE_AGAIN_MAX_MS / 2u ? a->wait_ms * 2u
                                                      : NCORE_AGAIN_MAX_MS;
    a->from_ms = now_ms;
    return true;
}
