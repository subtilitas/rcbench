/**
 * @file
 * @brief A printer file's profile and scan match (prn_ble.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "prn_ble.h"

#include <string.h>

/**
 * @brief Copy a file's UUID into on-air order: a 16-bit one into the
 *        Bluetooth base, a 128-bit one reversed.
 * @param u   The file's UUID, text order.
 * @param out Receives 16 bytes, least significant first.
 */
static void air_uuid(const prn_uuid_t *u, uint8_t out[16])
{
    if (u->len == 2u) {
        memcpy(out, bleu_uuid_base, 16u);
        out[12] = u->b[1];
        out[13] = u->b[0];
        return;
    }
    for (unsigned i = 0; i < 16u; ++i) {
        out[i] = u->b[15u - i];
    }
}

/**
 * @brief Add one characteristic entry to the profile.
 * @param o    The profile under construction.
 * @param c    The file's characteristic.
 * @param role The bleu_role_t it takes.
 */
static void add_chr(prn_ble_profile_t *o, const prn_chr_t *c, uint8_t role)
{
    const uint8_t i = o->p.chr_n;
    bleu_chr_spec_t *e = &o->p.chr[i];
    e->role = role;
    if (c->uuid.len == 2u) {
        e->uuid16 = (uint16_t)(c->uuid.b[0] << 8 | c->uuid.b[1]);
    } else {
        air_uuid(&c->uuid, o->chr[i]);
        e->uuid = o->chr[i];
        /* A UUID in the Bluetooth base also matches its 16-bit form: a
         * peer may declare it either way. */
        e->uuid16 = bleu_uuid16_of(o->chr[i]);
    }
    ++o->p.chr_n;
}

/**
 * @brief Whether two of a file's UUIDs name one UUID: compared in their
 *        128-bit on-air form, so FFE9 equals
 *        0000ffe9-0000-1000-8000-00805f9b34fb.
 * @param a One.
 * @param b The other.
 * @return true when they do.
 */
static bool uuid_eq(const prn_uuid_t *a, const prn_uuid_t *b)
{
    uint8_t x[16];
    uint8_t y[16];
    air_uuid(a, x);
    air_uuid(b, y);
    return memcmp(x, y, 16u) == 0;
}

bool prn_profile_of(const prn_spec_t *s, prn_ble_profile_t *out)
{
    if (out == NULL) {
        return false;
    }
    memset(out, 0, sizeof *out);
    if (s == NULL || !s->chr[PRN_CHR_RX].used || !s->chr[PRN_CHR_CMD].used
        || (s->service.len != 2u && s->service.len != 16u)) {
        return false;
    }
    if (s->chr[PRN_CHR_DATA].used
        && !uuid_eq(&s->chr[PRN_CHR_DATA].uuid, &s->chr[PRN_CHR_CMD].uuid)) {
        return false;
    }
    air_uuid(&s->service, out->svc);
    out->p.svc = out->svc;
    add_chr(out, &s->chr[PRN_CHR_RX], BLEU_ROLE_STREAM);
    add_chr(out, &s->chr[PRN_CHR_CMD], BLEU_ROLE_CMD);
    if (s->chr[PRN_CHR_OTHER].used) {
        add_chr(out, &s->chr[PRN_CHR_OTHER], BLEU_ROLE_NONE);
    }
    out->p.conn = (bleu_conn_params_t){
        .itvl_min = s->conn[0], .itvl_max = s->conn[1],
        .latency = s->conn[2], .supervision = s->conn[3],
        .scan_itvl = BLEU_CONN_SCAN_ITVL, .scan_window = BLEU_CONN_SCAN_WINDOW,
    };
    out->p.cccd_next = s->cccd_next;
    if (!bleu_profile_valid(&out->p)) {
        memset(out, 0, sizeof *out);
        return false;
    }
    return true;
}

/**
 * @brief Append a 16-bit UUID to a matcher list, high byte first.
 * @param list The list.
 * @param n    Its count, advanced.
 * @param v    The UUID.
 */
static void add16(uint8_t *list, size_t *n, uint16_t v)
{
    list[2u * *n] = (uint8_t)(v >> 8);
    list[2u * *n + 1u] = (uint8_t)v;
    ++*n;
}

/**
 * @brief Append a 128-bit UUID to a matcher list in text order: @p air
 *        (least significant byte first) reversed, or the 16-bit @p v in
 *        the Bluetooth base when @p air is NULL.
 * @param list The list.
 * @param n    Its count, advanced.
 * @param v    A 16-bit UUID, read when @p air is NULL.
 * @param air  A 128-bit UUID on the air's order, or NULL.
 */
static void add128(uint8_t *list, size_t *n, uint16_t v, const uint8_t *air)
{
    uint8_t b[16];
    if (air == NULL) {
        memcpy(b, bleu_uuid_base, 16u);
        b[12] = (uint8_t)v;
        b[13] = (uint8_t)(v >> 8);
        air = b;
    }
    uint8_t *o = list + 16u * *n;
    for (size_t k = 0; k < 16u; ++k) {
        o[k] = air[15u - k];
    }
    ++*n;
}

void prn_ble_adv_of(const bleu_addr_t *addr, const bleu_adv_t *adv,
                    prn_ble_adv_t *out)
{
    /* Each advertised UUID in both forms where it has both: a 16-bit one
     * also as its Bluetooth-base 128 bits, a base-form 128-bit one also
     * as its 16 bits, so a file's `match svc` matches in either form. */
    memset(out, 0, sizeof *out);
    size_t n16 = 0u;
    size_t n128 = 0u;
    for (size_t i = 0; i < adv->n16 && i < BLEU_ADV_UUID16_MAX; ++i) {
        add16(out->u16, &n16, adv->uuid16[i]);
        add128(out->u128, &n128, adv->uuid16[i], NULL);
    }
    for (size_t i = 0; i < adv->n128 && i < BLEU_ADV_UUID128_MAX; ++i) {
        add128(out->u128, &n128, 0u, adv->uuid128[i]);
        const uint16_t v = bleu_uuid16_of(adv->uuid128[i]);
        if (v != 0u) {
            add16(out->u16, &n16, v);
        }
    }
    for (unsigned i = 0; i < 6u; ++i) {
        out->a.addr[i] = addr->val[5u - i];
    }
    out->a.addr_public = addr->type == BLEU_ADDR_PUBLIC;
    out->a.name = adv->name_kind != 0u ? adv->name : NULL;
    out->a.uuid16 = out->u16;
    out->a.n16 = (uint8_t)n16;
    out->a.uuid128 = out->u128;
    out->a.n128 = (uint8_t)n128;
}

/* cppcheck-suppress constParameterPointer ; bleu_match_fn's type */
bool prn_ble_match(void *ctx, const bleu_addr_t *addr, const bleu_adv_t *adv,
                   bleu_match_t *out)
{
    const prn_ble_files_t *f = (const prn_ble_files_t *)ctx;
    if (f == NULL || f->spec == NULL || addr == NULL || adv == NULL
        || out == NULL) {
        return false;
    }
    prn_ble_adv_t a;
    prn_ble_adv_of(addr, adv, &a);
    unsigned best = 0u;
    uint8_t idx = BLEU_MATCH_NONE;
    for (uint8_t i = 0; i < f->n && i < BLEU_MATCH_NONE; ++i) {
        const unsigned sc = f->spec[i] != NULL ? prn_match(f->spec[i], &a.a)
                                               : 0u;
        if (sc > best) {
            best = sc;
            idx = i;
        }
    }
    if (best == 0u) {
        return false;
    }
    out->idx = idx;
    out->score = (uint8_t)best;
    return true;
}
