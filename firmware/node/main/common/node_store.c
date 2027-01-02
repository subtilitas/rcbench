/**
 * @file
 * @brief The node's own settings and their store (node_store.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_store.h"

#include <string.h>

/**
 * @brief Whether a shunt is one the node keeps.
 * @param uohm The shunt, µΩ.
 * @return true for RCNODE_SHUNT_MIN_UOHM to RCNODE_SHUNT_MAX_UOHM.
 */
static bool shunt_ok(uint32_t uohm)
{
    return uohm >= RCNODE_SHUNT_MIN_UOHM && uohm <= RCNODE_SHUNT_MAX_UOHM;
}

/**
 * @brief Read a value from the store.
 * @param io The store, or NULL.  @param k The key.
 * @param buf Receives it.  @param n Its size.
 * @return true when one was read.
 */
static bool load(const nst_io_t *io, nst_key_t k, void *buf, size_t n)
{
    return io != NULL && io->load != NULL
           && io->load(io->ctx, k, buf, n) == NCORE_READ_OK;
}

/**
 * @brief Whether the store holds something under a key that is no value to
 *        use: the read failed, or @p sound says no.
 * @param io    The store; NULL holds nothing.
 * @param k     The key.
 * @param buf   Receives the value.
 * @param n     Its size.
 * @param sound Judges the value.
 * @return NCORE_READ_NONE with nothing stored, NCORE_READ_OK for a sound value,
 *         else NCORE_READ_ERROR.
 */
static ncore_read_t look(const nst_io_t *io, nst_key_t k, void *buf, size_t n,
                         bool (*sound)(const void *buf))
{
    if (io == NULL || io->load == NULL) {
        return NCORE_READ_NONE;
    }
    const ncore_read_t got = io->load(io->ctx, k, buf, n);
    return got == NCORE_READ_OK && !sound(buf) ? NCORE_READ_ERROR : got;
}

/** @brief look()'s judge of a shunt.  @param buf It.  @return shunt_ok(). */
static bool shunt_sound(const void *buf)
{
    return shunt_ok(*(const uint16_t *)buf);
}

/** @brief look()'s judge of an address.  @param buf It.
 *  @return rcnode_i228_ok(). */
static bool i228_sound(const void *buf)
{
    return rcnode_i228_ok(*(const uint8_t *)buf);
}

/** @brief look()'s judge of NST_K_FRONT.  @param buf It.
 *  @return Whether its factor is one the node takes. */
static bool front_sound(const void *buf)
{
    return rcnode_factor_ok((uint16_t)(*(const uint16_t *)buf
                                       & ~NST_FRONT_REV));
}

/**
 * @brief Store a value; a failed write is counted.
 * @param s The settings.  @param io The store.  @param k The key.
 * @param buf The value.  @param n Its size.
 */
static void save(nst_t *s, const nst_io_t *io, nst_key_t k, const void *buf,
                 size_t n)
{
    if (io == NULL || io->save == NULL || !io->save(io->ctx, k, buf, n)) {
        ++s->failed;
    }
}

void nst_load(nst_t *s, const nst_io_t *io, bool power)
{
    memset(s, 0, sizeof *s);
    s->power = power;
    s->v.i228 = RCNODE_I228_AUTO;
    s->v.shunt = RCNODE_SHUNT_DEF_UOHM;
    s->v.factor = RCNODE_FACTOR_ONE;
    s->lang = RCNODE_LANG_EN;
    char name[RCNODE_UNAME_MAX + 1u];
    memset(name, 0, sizeof name);
    if (load(io, NST_K_NAME, name, sizeof name)) {
        name[RCNODE_UNAME_MAX] = '\0';
        if (rcnode_uname_ok(name)) {
            memcpy(s->v.name, name, sizeof s->v.name);
        }
    }
    uint8_t b = 0u;
    if (load(io, NST_K_LANG, &b, sizeof b) && b == RCNODE_LANG_DE) {
        s->lang = RCNODE_LANG_DE;
    }
    if (load(io, NST_K_SCREEN, &b, sizeof b) && b < NST_SCREEN_N) {
        s->v.screen = b;
    }
    if (load(io, NST_K_LIGHT, &b, sizeof b) && b < NST_LIGHT_N) {
        s->v.light = b;
    }
    if (!power) {
        s->agreed = s->v.shunt;
        return;
    }
    const ncore_read_t a = look(io, NST_K_I228, &b, sizeof b, i228_sound);
    if (a != NCORE_READ_NONE) {
        s->v.i228 = a == NCORE_READ_OK ? b : NST_I228_UNREAD;
    }
    if (load(io, NST_K_RANGE, &b, sizeof b) && rcnode_range_ok(b)) {
        s->v.range = b;
    }
    uint16_t u = 0u;
    const ncore_read_t f = look(io, NST_K_FRONT, &u, sizeof u, front_sound);
    if (f == NCORE_READ_OK) {
        s->v.factor = (uint16_t)(u & ~NST_FRONT_REV);
        s->v.reversed = (u & NST_FRONT_REV) != 0u;
    } else if (f == NCORE_READ_ERROR) {
        s->v.factor = NST_FACTOR_UNREAD;
    }
    const ncore_read_t h = look(io, NST_K_SHUNT, &u, sizeof u, shunt_sound);
    uint16_t g = 0u;
    const ncore_read_t ag = look(io, NST_K_AGREED, &g, sizeof g, shunt_sound);
    if (h == NCORE_READ_OK) {
        s->v.shunt = u;
    } else if (h == NCORE_READ_ERROR || ag != NCORE_READ_NONE) {
        /* An agreed value is stored only after or with a shunt: one without
         * the other is a shunt that was lost (NVS drops a damaged record and
         * answers that there is none). */
        s->v.shunt = NST_SHUNT_UNREAD;
    }
    if (h != NCORE_READ_OK || ag == NCORE_READ_NONE) {
        /* No shunt to compare, or a store written before AGREED. */
        s->agreed = s->v.shunt;
    } else {
        /* An agreed value that is no shunt: SETUP stored 0 with a shunt set
         * while the one before was not readable.  Nothing is agreed on then,
         * and the panel takes the node's shunt.  The shunt in its place would
         * read as unchanged, and the panel would write its own over it. */
        s->agreed = ag == NCORE_READ_OK ? g : 0u;
    }
}

unsigned nst_unread(const nst_vals_t *v)
{
    return (v->shunt == NST_SHUNT_UNREAD ? NST_CH_SHUNT : 0u)
           | (v->i228 == NST_I228_UNREAD ? NST_CH_I228 : 0u)
           | (v->factor == NST_FACTOR_UNREAD ? NST_CH_FRONT : 0u);
}

/**
 * @brief A new name, stored when it differs.
 * @param s The settings.  @param io The store.  @param name The name, one
 *        rcnode_uname_ok() takes.
 * @return NST_CH_NAME when it changed, else 0.
 */
static unsigned set_name(nst_t *s, const nst_io_t *io, const char *name)
{
    if (strncmp(s->v.name, name, sizeof s->v.name) == 0) {
        return 0u;
    }
    memset(s->v.name, 0, sizeof s->v.name);
    memcpy(s->v.name, name, strnlen(name, RCNODE_UNAME_MAX));
    save(s, io, NST_K_NAME, s->v.name, strlen(s->v.name) + 1u);
    return NST_CH_NAME;
}

/**
 * @brief A new one-byte setting, stored when it differs.
 * @param s   The settings.  @param io The store.  @param k Its key.
 * @param cur The value in force; receives @p v.
 * @param v   The new value.  @param ch What a change reports.
 * @return @p ch when it changed, else 0.
 */
static unsigned set_byte(nst_t *s, const nst_io_t *io, nst_key_t k,
                         uint8_t *cur, uint8_t v, unsigned ch)
{
    if (*cur == v) {
        return 0u;
    }
    *cur = v;
    save(s, io, k, cur, sizeof *cur);
    return ch;
}

/**
 * @brief A new address setting, stored when it differs.
 * @param s The settings.  @param io The store.  @param a The setting.
 * @return NST_CH_I228 when it changed, else 0.
 */
static unsigned set_i228(nst_t *s, const nst_io_t *io, uint8_t a)
{
    if (s->v.i228 == a) {
        return 0u;
    }
    s->v.i228 = a;
    save(s, io, NST_K_I228, &s->v.i228, sizeof s->v.i228);
    return NST_CH_I228;
}

/**
 * @brief A new voltage factor and direction, stored in one record when either
 *        differs.
 * @param s The settings.  @param io The store.  @param factor The factor, one
 *        rcnode_factor_ok() takes.  @param reversed The direction.
 * @return NST_CH_FRONT when it changed, else 0.
 */
static unsigned set_front(nst_t *s, const nst_io_t *io, uint16_t factor,
                          bool reversed)
{
    if (s->v.factor == factor && s->v.reversed == reversed) {
        return 0u;
    }
    s->v.factor = factor;
    s->v.reversed = reversed;
    const uint16_t w = (uint16_t)(factor | (reversed ? NST_FRONT_REV : 0u));
    save(s, io, NST_K_FRONT, &w, sizeof w);
    return NST_CH_FRONT;
}

unsigned nst_setup_save(nst_t *s, const nst_io_t *io, const nst_vals_t *v,
                        uint32_t now_ms)
{
    if (s == NULL || v == NULL) {
        return 0u;
    }
    const unsigned no = nst_unread(v);   /* what v leaves as it is */
    if (strnlen(v->name, sizeof v->name) > RCNODE_UNAME_MAX
        || !rcnode_uname_ok(v->name)
        || v->screen >= NST_SCREEN_N || v->light >= NST_LIGHT_N
        || (s->power
            && (((no & NST_CH_I228) == 0u && !rcnode_i228_ok(v->i228))
                || ((no & NST_CH_SHUNT) == 0u && !shunt_ok(v->shunt))
                || ((no & NST_CH_FRONT) == 0u && !rcnode_factor_ok(v->factor))
                || !rcnode_range_ok(v->range)))) {
        return 0u;
    }
    unsigned ch = set_name(s, io, v->name);
    ch |= set_byte(s, io, NST_K_SCREEN, &s->v.screen, v->screen, NST_CH_SCREEN);
    ch |= set_byte(s, io, NST_K_LIGHT, &s->v.light, v->light, NST_CH_LIGHT);
    if (!s->power) {
        return ch;
    }
    if ((no & NST_CH_I228) == 0u) {
        ch |= set_i228(s, io, v->i228);
    }
    ch |= set_byte(s, io, NST_K_RANGE, &s->v.range, v->range, NST_CH_RANGE);
    if ((no & NST_CH_FRONT) == 0u) {
        ch |= set_front(s, io, v->factor, v->reversed);
    }
    if ((no & NST_CH_SHUNT) == 0u && v->shunt != s->v.shunt) {
        s->v.shunt = v->shunt;
        save(s, io, NST_K_SHUNT, &s->v.shunt, sizeof s->v.shunt);
        /* The agreed value is stored with it: one read back from the
         * shunt alone (a store written before AGREED) would take the new
         * shunt for the agreed one. */
        save(s, io, NST_K_AGREED, &s->agreed, sizeof s->agreed);
        s->aged = true;
        s->changed_ms = now_ms;
        ch |= NST_CH_SHUNT;
    }
    return ch;
}

unsigned nst_panel_op(nst_t *s, const nst_io_t *io, const rcnode_ctl_t *c)
{
    if (s == NULL || c == NULL) {
        return 0u;
    }
    if (c->op == RCNODE_OP_NAME) {
        return (strnlen(c->name, sizeof c->name) <= RCNODE_UNAME_MAX
                && rcnode_uname_ok(c->name)) ? set_name(s, io, c->name) : 0u;
    }
    if (!s->power) {
        return 0u;
    }
    if (c->op == RCNODE_OP_I228) {
        return rcnode_i228_ok(c->i228) ? set_i228(s, io, c->i228) : 0u;
    }
    if (c->op == RCNODE_OP_RANGE) {
        if (!rcnode_range_ok(c->range) || c->range == s->v.range) {
            return 0u;
        }
        s->v.range = c->range;
        save(s, io, NST_K_RANGE, &s->v.range, sizeof s->v.range);
        return NST_CH_RANGE;
    }
    if (c->op == RCNODE_OP_FRONT) {
        return rcnode_factor_ok(c->factor)
               ? set_front(s, io, c->factor,
                           (c->front_flags & RCNODE_FF_REVERSED) != 0u)
               : 0u;       /* RCNODE_FACTOR_NONE: a read */
    }
    if (c->op != RCNODE_OP_SHUNT || !shunt_ok(c->shunt_uohm)) {
        return 0u;
    }
    unsigned ch = 0u;
    if (c->shunt_uohm != s->v.shunt) {
        s->v.shunt = c->shunt_uohm;
        save(s, io, NST_K_SHUNT, &s->v.shunt, sizeof s->v.shunt);
        ch |= NST_CH_SHUNT;
    }
    if (c->shunt_uohm != s->agreed) {
        s->agreed = c->shunt_uohm;
        save(s, io, NST_K_AGREED, &s->agreed, sizeof s->agreed);
        ch |= NST_CH_AGREE;
    }
    s->aged = false;
    return ch;
}

bool nst_lang(nst_t *s, const nst_io_t *io, uint8_t lang)
{
    const uint8_t l = lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN;
    if (s == NULL || s->lang == l) {
        return false;
    }
    s->lang = l;
    save(s, io, NST_K_LANG, &s->lang, sizeof s->lang);
    return true;
}

void nst_ask(nst_t *s, bool on)
{
    if (s != NULL) {
        s->asked = on;
        s->front_asked = s->front_asked && on;
    }
}

bool nst_sends_config(const nst_t *s)
{
    return s != NULL && s->asked;
}

void nst_front_ask(nst_t *s)
{
    if (s != NULL && s->power) {
        s->front_asked = true;
    }
}

bool nst_front(nst_t *s, rcnode_pwr_front_t *out)
{
    if (s == NULL || out == NULL || !s->front_asked) {
        return false;
    }
    memset(out, 0, sizeof *out);
    out->hdr.seq = s->front_seq;
    s->front_seq = (uint8_t)(s->front_seq + 1u);
    out->flags = s->v.reversed ? RCNODE_FF_REVERSED : 0u;
    out->factor = s->v.factor;
    return true;
}

void nst_config(nst_t *s, uint32_t now_ms, rcnode_config_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL) {
        out->shunt_age_s = RCNODE_AGE_NONE;
        return;
    }
    /* CONFIG's own seq, as STATUS has: a STREAM seq would read as a lost
     * packet in the central's count of the meter's packets. */
    out->hdr.seq = s->cfg_seq;
    s->cfg_seq = (uint8_t)(s->cfg_seq + 1u);
    memcpy(out->name, s->v.name, sizeof out->name);
    out->shunt_age_s = RCNODE_AGE_NONE;
    if (!s->power) {
        return;
    }
    out->flags = (uint8_t)(RCNODE_CF_SHUNT | RCNODE_CF_RANGE
                           | (s->v.range << RCNODE_CF_RANGE_SHIFT));
    out->i228_set = s->v.i228 == NST_I228_UNREAD ? RCNODE_I228_AUTO
                                                 : s->v.i228;
    out->shunt_uohm = s->v.shunt;
    out->shunt_agreed = s->agreed;
    if (s->aged) {
        const uint32_t age = (now_ms - s->changed_ms) / 1000u;
        out->shunt_age_s = (uint16_t)(age < RCNODE_AGE_NONE ? age
                                                            : RCNODE_AGE_NONE - 1u);
    }
}
