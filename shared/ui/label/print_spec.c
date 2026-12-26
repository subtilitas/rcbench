/**
 * @file
 * @brief A printer file's geometry and the built-in files (print_spec.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "print_spec.h"

#include <string.h>

#include "prn_builtin.h"

_Static_assert((int)LABEL_EDGE_TOP == (int)PRN_EDGE_TOP
                   && (int)LABEL_EDGE_BOTTOM == (int)PRN_EDGE_BOTTOM
                   && (int)LABEL_EDGE_LEFT == (int)PRN_EDGE_LEFT
                   && (int)LABEL_EDGE_RIGHT == (int)PRN_EDGE_RIGHT,
               "the edges of a file are the bitmap's");
_Static_assert(PRN_LINE_BYTES <= LABEL_LINE_BYTES_MAX,
               "a file's line fits the bitmap's");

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
