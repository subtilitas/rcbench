/**
 * @file
 * @brief A printer file's profile, geometry and the built-in files
 *        (print_spec.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "print_spec.h"

#include <string.h>

#include "prn_builtin.h"

_Static_assert(PRN_CHRS <= BLEU_CHR_MAX, "every role fits the profile");
_Static_assert((int)LABEL_EDGE_TOP == (int)PRN_EDGE_TOP
                   && (int)LABEL_EDGE_BOTTOM == (int)PRN_EDGE_BOTTOM
                   && (int)LABEL_EDGE_LEFT == (int)PRN_EDGE_LEFT
                   && (int)LABEL_EDGE_RIGHT == (int)PRN_EDGE_RIGHT,
               "the edges of a file are the bitmap's");
_Static_assert(PRN_LINE_BYTES <= LABEL_LINE_BYTES_MAX,
               "a file's line fits the bitmap's");

/**
 * @brief A UUID in the central's byte order: least significant first, a
 *        16-bit one in the 128 bits of the Bluetooth base.
 * @param u   the UUID in text order
 * @param out 16 bytes
 */
static void uuid_lsb(const prn_uuid_t *u, uint8_t out[16])
{
    if (u->len == 2u) {
        memcpy(out, bleu_uuid_base, 16u);
        out[12] = u->b[1];
        out[13] = u->b[0];
        return;
    }
    for (unsigned i = 0u; i < 16u; ++i) {
        out[i] = u->b[15u - i];
    }
}

/**
 * @brief The 16 bits of a UUID that is 16 bits, or 16 bits in the 128 of
 *        the Bluetooth base.
 * @param u the UUID in text order
 * @return the 16 bits, 0 for any other UUID
 */
static uint16_t uuid16_of(const prn_uuid_t *u)
{
    if (u->len == 2u) {
        return (uint16_t)((u->b[0] << 8) | u->b[1]);
    }
    uint8_t lsb[16];
    uuid_lsb(u, lsb);
    if (memcmp(lsb, bleu_uuid_base, 12u) != 0
        || memcmp(lsb + 14, bleu_uuid_base + 14, 2u) != 0) {
        return 0u;
    }
    return (uint16_t)((lsb[13] << 8) | lsb[12]);
}

/**
 * @brief Whether two UUIDs name one characteristic.
 * @param a one
 * @param b the other
 * @return true for the same 128 bits
 */
static bool uuid_same(const prn_uuid_t *a, const prn_uuid_t *b)
{
    uint8_t x[16];
    uint8_t y[16];
    uuid_lsb(a, x);
    uuid_lsb(b, y);
    return memcmp(x, y, 16u) == 0;
}

/**
 * @brief Add a role's characteristic to the profile.
 * @param out  the profile
 * @param c    the characteristic
 * @param role bleu_role_t
 */
static void chr_add(print_prof_t *out, const prn_chr_t *c, uint8_t role)
{
    const uint8_t i = out->p.chr_n;
    bleu_chr_spec_t *e = &out->p.chr[i];
    e->role = role;
    e->flags = 0u;
    e->uuid16 = uuid16_of(&c->uuid);
    if (e->uuid16 == 0u) {
        uuid_lsb(&c->uuid, out->chr[i]);
        e->uuid = out->chr[i];
    } else {
        e->uuid = NULL;
    }
    out->p.chr_n = (uint8_t)(i + 1u);
}

bool print_profile_of(const prn_spec_t *s, print_prof_t *out)
{
    memset(out, 0, sizeof(*out));
    const prn_chr_t *rx = &s->chr[PRN_CHR_RX];
    const prn_chr_t *cmd = &s->chr[PRN_CHR_CMD];
    const prn_chr_t *data = &s->chr[PRN_CHR_DATA];
    if (!rx->used || !cmd->used
        || (data->used && !uuid_same(&data->uuid, &cmd->uuid))) {
        return false;
    }
    uuid_lsb(&s->service, out->svc);
    out->p.svc = out->svc;
    chr_add(out, rx, BLEU_ROLE_STREAM);
    chr_add(out, cmd, BLEU_ROLE_CMD);
    if (s->chr[PRN_CHR_OTHER].used) {
        chr_add(out, &s->chr[PRN_CHR_OTHER], BLEU_ROLE_NONE);
    }
    out->p.conn.itvl_min = s->conn[0];
    out->p.conn.itvl_max = s->conn[1];
    out->p.conn.latency = s->conn[2];
    out->p.conn.supervision = s->conn[3];
    out->p.conn.scan_itvl = BLEU_CONN_SCAN_ITVL;
    out->p.conn.scan_window = BLEU_CONN_SCAN_WINDOW;
    for (unsigned i = 0u; i < s->nmatch && i < PRN_MATCHES; ++i) {
        if (s->match[i].kind == PRN_M_OUI) {
            memcpy(out->oui, s->match[i].b, 3u);
            out->p.adv_oui = out->oui;
            break;
        }
    }
    out->p.cccd_next = s->cccd_next;
    if (!bleu_profile_valid(&out->p)) {
        memset(out, 0, sizeof(*out));
        return false;
    }
    return true;
}

void print_geom_of(const prn_spec_t *s, label_geom_t *out)
{
    memset(out, 0, sizeof(*out));
    out->head_dots = s->head_dots;
    out->line_bytes = s->line_bytes;
    out->msb = s->line_msb;
    out->black0 = s->line_black0;
    out->reverse = s->line_reverse;
    out->feed = s->feed;
    out->dot0 = s->dot0;
    out->center = s->align_center;
    out->align = s->align_dot;
    out->mlead = s->mlead;
    out->mtrail = s->mtrail;
    out->w_min = s->roll_lim[0];
    out->w_max = s->roll_lim[1];
    out->h_min = s->roll_lim[2];
    out->h_max = s->roll_lim[3];
}

bool print_builtin_spec(const char *id, prn_spec_t *out, prn_perr_t *err)
{
    err->code = 0u;
    err->line = 0u;
    const size_t n = id != NULL ? strlen(id) : 0u;
    for (unsigned i = 0u; n > 0u && i < prn_builtin_n; ++i) {
        const prn_builtin_t *f = &prn_builtin[i];
        if (strncmp(f->name, id, n) == 0 && strcmp(f->name + n, ".prn") == 0) {
            return prn_parse(f->text, f->len, f->name, out, err);
        }
    }
    memset(out, 0, sizeof(*out));
    return false;
}
