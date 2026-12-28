/**
 * @file
 * @brief The angle node's remote CALIBRATE (node_ang_rcal.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_ang_rcal.h"

#include <math.h>
#include <string.h>

_Static_assert(ACC_CAL_FACES == RCNODE_FACES, "one dg a face");

/** @brief No face. */
#define NO_FACE 0xFFu

/**
 * @brief |g| less 1000mg as the report's byte.
 * @param g |g|, g
 * @return mg - 1000, held to -127 to 127
 */
static int8_t dg_of(float g)
{
    if (!isfinite(g)) {
        return (int8_t)RCNODE_DG_NONE;
    }
    float d = roundf(g * 1000.0f - 1000.0f);
    d = d > 127.0f ? 127.0f : d < -127.0f ? -127.0f : d;
    return (int8_t)d;
}

void nrc_init(nrc_t *r)
{
    memset(r, 0, sizeof *r);
    r->state = RCNODE_ACS_IDLE;
    r->face = NO_FACE;
    r->bad = NO_FACE;
    for (unsigned i = 0u; i < RCNODE_FACES; ++i) {
        r->dg[i] = (int8_t)RCNODE_DG_NONE;
    }
}

uint8_t nrc_start(nrc_t *r, nang_cal_t *k, bool busy)
{
    if (busy) {
        r->why = RCNODE_ACW_BUSY;
        return r->why;
    }
    nrc_init(r);
    nang_cal_init(k);
    r->active = true;
    r->state = RCNODE_ACS_READY;
    return RCNODE_ACW_NONE;
}

uint8_t nrc_face(nrc_t *r, nang_cal_t *k, uint8_t face, uint32_t now,
                 bool warming, bool online)
{
    uint8_t why = RCNODE_ACW_NONE;
    if (!r->active) {
        why = RCNODE_ACW_NO_SESSION;
    } else if (!online) {
        why = RCNODE_ACW_NO_SENSOR;
    } else if (warming) {
        why = RCNODE_ACW_WARMING;
    } else if (!nang_cal_begin(k, face, now)) {
        why = RCNODE_ACW_NO_SESSION;   /* the decoder takes 0 to 5 only */
    }
    r->why = why;
    if (why != RCNODE_ACW_NONE) {
        return why;
    }
    r->face = face;
    r->why_mg = 0u;
    r->agains = k->agains;
    r->state = RCNODE_ACS_GATHER;
    k->have = (uint8_t)(k->have & ~(1u << face));
    r->dg[face] = (int8_t)RCNODE_DG_NONE;
    return why;
}

bool nrc_step(nrc_t *r, nang_cal_t *k, uint32_t now, bool warming)
{
    if (!r->active || r->state != RCNODE_ACS_GATHER || k->face < 0) {
        return false;
    }
    const uint8_t was_why = r->why;
    const uint16_t was_mg = r->why_mg;
    nang_face_res_t res = nang_cal_step(k, now, warming);
    if (res != NANG_FACE_TAKEN && k->agains != r->agains) {
        res = (nang_face_res_t)k->why;   /* the newest begin-again */
    }
    r->agains = k->agains;
    switch (res) {
    case NANG_FACE_TAKEN: {
        const float *m = k->mean[r->face];
        r->dg[r->face] = dg_of(sqrtf(m[0] * m[0] + m[1] * m[1]
                                     + m[2] * m[2]));
        r->state = RCNODE_ACS_TAKEN;
        r->why = RCNODE_ACW_NONE;
        r->why_mg = 0u;
        return true;
    }
    case NANG_FACE_SHAKY:
        r->why = RCNODE_ACW_MOVED;
        r->why_mg = k->why_mg;
        break;
    case NANG_FACE_GAP:
        r->why = RCNODE_ACW_NO_SAMPLES;
        r->why_mg = 0u;
        break;
    case NANG_FACE_WARMING:
        r->why = RCNODE_ACW_WARMING;
        r->why_mg = 0u;
        break;
    default:
        break;
    }
    return r->why != was_why || r->why_mg != was_mg;
}

acc_cal_err_t nrc_solve(nrc_t *r, nang_cal_t *k, acc_cal_t *out)
{
    if (!r->active) {
        r->why = RCNODE_ACW_NO_SESSION;
        return ACC_CAL_E_ARG;
    }
    float gmag[ACC_CAL_FACES];
    int bad = -1;
    const acc_cal_err_t e = nang_cal_solve(k, out, gmag, &bad);
    r->result = (uint8_t)e;
    r->bad = bad >= 0 && bad < 256 ? (uint8_t)bad : NO_FACE;
    r->why = RCNODE_ACW_NONE;
    r->saved = false;
    if (e != ACC_CAL_OK) {
        r->state = RCNODE_ACS_REFUSED;
        return e;
    }
    k->face = -1;
    r->state = RCNODE_ACS_SOLVED;
    r->bad = NO_FACE;
    for (unsigned i = 0u; i < RCNODE_FACES; ++i) {
        r->dg[i] = dg_of(gmag[i]);
    }
    return e;
}

void nrc_saved(nrc_t *r, bool saved)
{
    r->saved = saved;
}

void nrc_cancel(nrc_t *r, nang_cal_t *k)
{
    if (r->active) {
        k->face = -1;
    }
    nrc_init(r);
}

void nrc_report(const nrc_t *r, const nang_cal_t *k, const nrc_node_t *n,
                uint32_t now, rcnode_ang_set_t *out)
{
    memset(out, 0, sizeof *out);
    out->hdr.type = RCNODE_T_ANG_SET;
    out->axis = (uint8_t)nang_axis_used(n->axis);
    out->arc_deg = n->arc_deg;
    out->len_mm = n->len_mm;
    out->state = r->state;
    out->face = r->face;
    out->have = r->active ? k->have : 0u;
    out->why = r->why;
    out->why_mg = r->why_mg;
    out->result = r->result;
    out->bad = r->bad;
    out->flags = (uint8_t)((r->saved ? RCNODE_ASF_SAVED : 0u)
                           | (nang_cal_holds(n->cal, n->axis) ? RCNODE_ASF_CAL : 0u)
                           | (r->active ? RCNODE_ASF_SESSION : 0u)
                           | (n->warming ? RCNODE_ASF_WARMING : 0u));
    memcpy(out->dg, r->dg, sizeof out->dg);
    if (r->active && r->state == RCNODE_ACS_GATHER && k->face >= 0
        && k->started) {
        const uint32_t t = now - k->t0;
        out->held_ms = (uint16_t)(t < NANG_FACE_MS ? t : NANG_FACE_MS);
        const float mg = nang_cal_spread(k) * 1000.0f + 0.5f;
        out->spread_mg = (uint16_t)(mg > 65535.0f ? 65535.0f : mg);
    }
}
