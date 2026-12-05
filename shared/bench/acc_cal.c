/**
 * @file
 * @brief The accelerometer's 6-position calibration.
 *
 * See acc_cal.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "acc_cal.h"

#include <math.h>
#include <stddef.h>

void acc_cal_identity(acc_cal_t *c)
{
    for (int a = 0; a < 3; ++a) {
        c->off[a] = 0.0f;
        c->scale[a] = 1.0f;
    }
    c->valid = false;
}

void acc_cal_apply(const acc_cal_t *c, const float in[3], float out[3])
{
    for (int a = 0; a < 3; ++a) {
        out[a] = (c != NULL && c->valid) ? (in[a] - c->off[a]) / c->scale[a]
                                         : in[a];
    }
}

/**
 * @brief Does a face's mean show the asked axis pointing the asked way?
 *
 * @param g The face's mean, g.  @param axis 0 to 2.  @param sign +1 or -1.
 * @return true when that axis reads at least ACC_CAL_FACE_MIN_G that way
 *         and more than either other axis in magnitude.
 */
static bool face_ok(const float g[3], int axis, float sign)
{
    const float v = g[axis] * sign;
    if (v < ACC_CAL_FACE_MIN_G) {
        return false;
    }
    for (int a = 0; a < 3; ++a) {
        if (a != axis && fabsf(g[a]) >= v) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Writes a fault's index where asked.
 *
 * @param bad The destination or NULL.  @param i The index.
 */
static void note_bad(int *bad, int i)
{
    if (bad != NULL) {
        *bad = i;
    }
}

acc_cal_err_t acc_cal_solve(const float face[ACC_CAL_FACES][3],
                            acc_cal_t *out, float gmag[ACC_CAL_FACES],
                            int *bad)
{
    if (face == NULL || out == NULL) {
        return ACC_CAL_E_ARG;
    }
    acc_cal_identity(out);
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        for (int a = 0; a < 3; ++a) {
            if (!isfinite(face[f][a])) {
                return ACC_CAL_E_ARG;
            }
        }
        /* Faces come in pairs: X_UP, X_DN, Y_UP, ... */
        if (!face_ok(face[f], f / 2, (f % 2) == 0 ? 1.0f : -1.0f)) {
            note_bad(bad, f);
            return ACC_CAL_E_FACE;
        }
    }
    acc_cal_t c;
    for (int a = 0; a < 3; ++a) {
        const size_t up = 2u * (size_t)a;
        const float u = face[up][a];
        const float d = face[up + 1u][a];
        c.off[a] = 0.5f * (u + d);
        c.scale[a] = 0.5f * (u - d);
        if (fabsf(c.off[a]) > ACC_CAL_OFF_MAX_G ||
            c.scale[a] < ACC_CAL_SCALE_MIN || c.scale[a] > ACC_CAL_SCALE_MAX) {
            note_bad(bad, a);
            return ACC_CAL_E_RANGE;
        }
    }
    c.valid = true;
    acc_cal_err_t e = ACC_CAL_OK;
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        float g[3];
        acc_cal_apply(&c, face[f], g);
        const float m = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
        if (gmag != NULL) {
            gmag[f] = m;
        }
        if (e == ACC_CAL_OK && fabsf(m - 1.0f) > ACC_CAL_GMAG_TOL) {
            note_bad(bad, f);
            e = ACC_CAL_E_GMAG;
        }
    }
    if (e == ACC_CAL_OK) {
        *out = c;
    }
    return e;
}

void acc_cal_face_reset(acc_cal_face_t *f)
{
    for (int a = 0; a < 3; ++a) {
        f->sum[a] = 0.0f;
        f->min[a] = 0.0f;
        f->max[a] = 0.0f;
    }
    f->n = 0u;
}

void acc_cal_face_add(acc_cal_face_t *f, const float g[3])
{
    for (int a = 0; a < 3; ++a) {
        f->sum[a] += g[a];
        if (f->n == 0u || g[a] < f->min[a]) {
            f->min[a] = g[a];
        }
        if (f->n == 0u || g[a] > f->max[a]) {
            f->max[a] = g[a];
        }
    }
    f->n++;
}

bool acc_cal_face_mean(const acc_cal_face_t *f, float mean[3])
{
    if (f->n == 0u) {
        return false;
    }
    for (int a = 0; a < 3; ++a) {
        mean[a] = f->sum[a] / (float)f->n;
    }
    return true;
}

float acc_cal_face_spread(const acc_cal_face_t *f)
{
    float s = 0.0f;
    for (int a = 0; a < 3; ++a) {
        const float d = f->max[a] - f->min[a];
        if (d > s) {
            s = d;
        }
    }
    return s;
}
