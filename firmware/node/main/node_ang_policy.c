/**
 * @file node_ang_policy.c
 * @brief The angle role's pure decisions (node_ang_policy.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_ang_policy.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "qmi8658.h"

/* ------------------------------------------------------------- the zero */

void nang_zero_init(nang_zero_t *z)
{
    memset(z, 0, sizeof *z);
}

nang_zero_res_t nang_zero_panel(nang_zero_t *z, const hinge_t *h)
{
    if (h == NULL) {
        return NANG_ZERO_NO_FRAME;
    }
    z->zero[0] = h->ang_x;
    z->zero[1] = h->ang_y;
    z->set = true;
    return NANG_ZERO_TAKEN;
}

nang_zero_res_t nang_zero_local(nang_zero_t *z, bool linked,
                                const hinge_t *h)
{
    if (linked) {
        return NANG_ZERO_LINKED;
    }
    return nang_zero_panel(z, h);
}

float nang_shown(const nang_zero_t *z, const hinge_t *h, hinge_axis_t axis)
{
    const float a = hinge_angle(h, axis);
    if (!z->set) {
        return a;
    }
    return hinge_rel_deg(a, z->zero[axis == HINGE_AXIS_Y ? 1 : 0]);
}

/* ------------------------------------------------------------ the frame */

int8_t nang_temp(float c)
{
    if (!isfinite(c)) {
        return 0;
    }
    const float r = roundf(c);
    if (r >= 127.0f) {
        return 127;
    }
    if (r <= -128.0f) {
        return -128;
    }
    return (int8_t)r;
}

bool nang_frame(const hinge_t *h, const nang_frame_in_t *in,
                rcnode_ang_t *out)
{
    if (h == NULL || in == NULL || out == NULL || in->n == 0u
        || in->n > RCNODE_ANG_N_MAX || !isfinite(h->ang_x)
        || !isfinite(h->ang_y)) {
        return false;
    }
    memset(out, 0, sizeof *out);
    out->hdr.type = RCNODE_T_ANG;
    out->hdr.seq = in->seq;
    out->hdr.t_node = in->t_us;
    out->ang_x = hinge_cdeg(h->ang_x);
    out->ang_y = hinge_cdeg(h->ang_y);
    out->qx = hinge_q_steps(h->qx);
    out->qy = hinge_q_steps(h->qy);
    uint16_t f = RCNODE_ANF_NO_YAW;
    f |= in->cal ? 0u : RCNODE_ANF_UNCAL;
    f |= h->steep_x ? RCNODE_ANF_STEEP_X : 0u;
    f |= h->steep_y ? RCNODE_ANF_STEEP_Y : 0u;
    f |= in->clip ? RCNODE_ANF_CLIP : 0u;
    f |= in->zeroed ? RCNODE_ANF_ZEROED : 0u;
    out->flags = f;
    out->n = in->n;
    out->temp = nang_temp(in->temp_c);
    return true;
}

/* ------------------------------------------------------- the FIFO read */

void nang_rd_init(nang_rd_t *r)
{
    memset(r, 0, sizeof *r);
    r->mode = NANG_RD_FIFO_05;
}

uint8_t nang_rd_cmd(const nang_rd_t *r)
{
    switch (r->mode) {
    case NANG_RD_FIFO_05: return QMI8658_CMD_REQ_FIFO;
    case NANG_RD_FIFO_0D: return 0x0Du;
    default:              return 0u;
    }
}

bool nang_rd_result(nang_rd_t *r, bool done)
{
    if (done) {
        r->misses = 0u;
        if (r->settled) {
            return false;
        }
        r->settled = true;
        return true;
    }
    if (r->settled || r->mode == NANG_RD_REGS) {
        return false;
    }
    if (++r->misses < NANG_RD_TRIES) {
        return false;
    }
    r->misses = 0u;
    r->mode = r->mode == NANG_RD_FIFO_05 ? NANG_RD_FIFO_0D : NANG_RD_REGS;
    return true;
}

/* ----------------------------------------------------------- the sensor */

uint8_t nang_sensor_id(bool answered, uint8_t id)
{
    if (!answered) {
        return RCNODE_SENSOR_ABSENT;
    }
    return qmi8658_id_ok(id) ? RCNODE_SENSOR_ONLINE : RCNODE_SENSOR_WRONG_ID;
}

uint8_t nang_sensor_frame(uint8_t state, uint8_t *fails, bool ok)
{
    if (state != RCNODE_SENSOR_ONLINE && state != RCNODE_SENSOR_OFFLINE) {
        return state;
    }
    if (ok) {
        *fails = 0u;
        return RCNODE_SENSOR_ONLINE;
    }
    if (*fails < NANG_OFFLINE_FRAMES) {
        ++*fails;
    }
    return *fails >= NANG_OFFLINE_FRAMES ? RCNODE_SENSOR_OFFLINE : state;
}

/* ------------------------------------------------------- the node frame */

bool nang_axes_proper(const int map[3])
{
    if (map == NULL) {
        return false;
    }
    for (int k = 0; k < 3; ++k) {
        if (map[k] == 0 || map[k] < -3 || map[k] > 3) {
            return false;
        }
    }
    return NANG_AXES_DET(map[0], map[1], map[2]) == 1;
}

bool nang_axes_identity(const int map[3])
{
    return map != NULL && map[0] == 1 && map[1] == 2 && map[2] == 3;
}

void nang_axes_apply(const int map[3], const float in[3], float out[3])
{
    const float c[3] = { in[0], in[1], in[2] };
    const bool ok = nang_axes_proper(map);
    for (int k = 0; k < 3; ++k) {
        if (!ok) {
            out[k] = c[k];
            continue;
        }
        const int a = abs(map[k]) - 1;   /* 0 to 2: nang_axes_proper() */
        out[k] = map[k] < 0 ? -c[a] : c[a];
    }
}

void nang_ang_sign(hinge_t *h, int sign)
{
    if (h == NULL || sign != -1) {
        return;
    }
    h->ang_x = hinge_wrap_deg(-h->ang_x);
    h->ang_y = hinge_wrap_deg(-h->ang_y);
}

/* ------------------------------------------------------ the calibration */

/** @brief The record's mark. @{ */
#define CAL_MARK0 0x41u /**< 'A' */
#define CAL_MARK1 0x43u /**< 'C' */
/** @} */
/** @brief The record's layout: offsets of its fields. @{ */
#define CAL_O_KIND 3u   /**< the time's kind */
#define CAL_O_WHEN 4u   /**< the time, 4 bytes little-endian */
#define CAL_O_VALS 8u   /**< 6 floats: offsets, then scales */
#define CAL_O_SUM  32u  /**< Fletcher-16, 2 bytes, then 2 bytes 0 */
/** @} */

/**
 * @brief Fletcher-16 over bytes.
 * @param b the bytes
 * @param n their number
 * @return the sum
 */
static uint16_t fletcher16(const uint8_t *b, size_t n)
{
    uint32_t s1 = 0u;
    uint32_t s2 = 0u;
    for (size_t i = 0u; i < n; ++i) {
        s1 = (s1 + b[i]) % 255u;
        s2 = (s2 + s1) % 255u;
    }
    return (uint16_t)((s2 << 8) | s1);
}

bool nang_cal_pack(const acc_cal_t *c, uint32_t when, uint8_t kind,
                   uint8_t out[NANG_CAL_LEN])
{
    if (c == NULL || out == NULL || !c->valid) {
        return false;
    }
    memset(out, 0, NANG_CAL_LEN);
    out[0] = CAL_MARK0;
    out[1] = CAL_MARK1;
    out[2] = NANG_CAL_VER_NODE;
    out[CAL_O_KIND] = kind;
    for (unsigned i = 0u; i < 4u; ++i) {
        out[CAL_O_WHEN + i] = (uint8_t)((when >> (8u * i)) & 0xFFu);
    }
    memcpy(out + CAL_O_VALS, c->off, sizeof c->off);
    memcpy(out + CAL_O_VALS + sizeof c->off, c->scale, sizeof c->scale);
    const uint16_t s = fletcher16(out, CAL_O_SUM);
    out[CAL_O_SUM] = (uint8_t)(s & 0xFFu);
    out[CAL_O_SUM + 1u] = (uint8_t)(s >> 8);
    return true;
}

/**
 * @brief Whether a calibration's values are finite and in acc_cal.h's
 *        ranges.
 * @param c the calibration
 * @return true when they are
 */
static bool cal_in_range(const acc_cal_t *c)
{
    for (int k = 0; k < 3; ++k) {
        if (!isfinite(c->off[k]) || !isfinite(c->scale[k])
            || fabsf(c->off[k]) > ACC_CAL_OFF_MAX_G
            || c->scale[k] < ACC_CAL_SCALE_MIN
            || c->scale[k] > ACC_CAL_SCALE_MAX) {
            return false;
        }
    }
    return true;
}

bool nang_cal_unpack(const uint8_t in[NANG_CAL_LEN], bool chip_is_node,
                     acc_cal_t *c, uint32_t *when, uint8_t *kind)
{
    if (c == NULL) {
        return false;
    }
    acc_cal_identity(c);
    if (in == NULL) {
        return false;
    }
    const bool ver = in[2] == NANG_CAL_VER_NODE
                     || (chip_is_node && in[2] == NANG_CAL_VER_CHIP);
    if (in[0] != CAL_MARK0 || in[1] != CAL_MARK1 || !ver
        || in[CAL_O_SUM + 2u] != 0u
        || in[CAL_O_SUM + 3u] != 0u) {
        return false;
    }
    const uint16_t s = (uint16_t)(in[CAL_O_SUM]
                                  | ((unsigned)in[CAL_O_SUM + 1u] << 8));
    if (s != fletcher16(in, CAL_O_SUM)) {
        return false;
    }
    acc_cal_t t;
    memcpy(t.off, in + CAL_O_VALS, sizeof t.off);
    memcpy(t.scale, in + CAL_O_VALS + sizeof t.off, sizeof t.scale);
    t.valid = true;
    if (!cal_in_range(&t)) {
        return false;
    }
    *c = t;
    if (when != NULL) {
        *when = (uint32_t)in[CAL_O_WHEN] | ((uint32_t)in[CAL_O_WHEN + 1u] << 8)
                | ((uint32_t)in[CAL_O_WHEN + 2u] << 16)
                | ((uint32_t)in[CAL_O_WHEN + 3u] << 24);
    }
    if (kind != NULL) {
        *kind = in[CAL_O_KIND];
    }
    return true;
}

void nang_cal_init(nang_cal_t *k)
{
    memset(k, 0, sizeof *k);
    k->face = -1;
    k->why = (uint8_t)NANG_FACE_NONE;
    acc_cal_face_reset(&k->cur);
}

/**
 * @brief Begin the face's window again at @p now: no samples, no blocks.
 * @param k   the gathering
 * @param now the time, ms
 */
static void restart(nang_cal_t *k, uint32_t now)
{
    acc_cal_face_reset(&k->cur);
    memset(k->b_sum, 0, sizeof k->b_sum);
    memset(k->m_min, 0, sizeof k->m_min);
    memset(k->m_max, 0, sizeof k->m_max);
    k->b_n = 0u;
    k->blocks = 0u;
    k->b_t0 = now;
    k->started = false;
    k->t0 = now;
    k->t_last = now;
}

bool nang_cal_begin(nang_cal_t *k, int face, uint32_t now)
{
    if (face < 0 || face >= ACC_CAL_FACES) {
        return false;
    }
    restart(k, now);
    k->face = (int8_t)face;
    k->why = (uint8_t)NANG_FACE_NONE;
    k->why_mg = 0u;
    return true;
}

/**
 * @brief Begin again at @p now and keep the reason.
 * @param k   the gathering
 * @param r   NANG_FACE_SHAKY or NANG_FACE_GAP
 * @param now the time, ms
 */
static void again(nang_cal_t *k, nang_face_res_t r, uint32_t now)
{
    const float mg = nang_cal_spread(k) * 1000.0f + 0.5f;
    k->why = (uint8_t)r;
    k->why_mg = (uint16_t)(mg > 65535.0f ? 65535.0f : mg);
    k->why_ms = now;
    restart(k, now);
}

/**
 * @brief Whether more than NANG_FACE_GAP_MS lie between two times; a
 *        @p now before @p then is no gap.
 * @param then the earlier time, ms
 * @param now  the later time, ms
 * @return true for a gap
 */
static bool gap(uint32_t then, uint32_t now)
{
    return (int32_t)(now - then) > (int32_t)NANG_FACE_GAP_MS;
}

/**
 * @brief Close the block under way: its mean into the blocks' range.
 * @param k the gathering
 */
static void close_block(nang_cal_t *k)
{
    for (int a = 0; a < 3; ++a) {
        const float m = k->b_sum[a] / (float)k->b_n;
        if (k->blocks == 0u || m < k->m_min[a]) {
            k->m_min[a] = m;
        }
        if (k->blocks == 0u || m > k->m_max[a]) {
            k->m_max[a] = m;
        }
        k->b_sum[a] = 0.0f;
    }
    k->b_n = 0u;
    if (k->blocks < UINT16_MAX) {
        k->blocks++;
    }
}

void nang_cal_add(nang_cal_t *k, const float g[3], uint32_t now)
{
    if (k->face < 0) {
        return;
    }
    if (k->started && gap(k->t_last, now)) {
        again(k, NANG_FACE_GAP, now);
    }
    if (!k->started) {
        k->started = true;
        k->t0 = now;
        k->b_t0 = now;
    }
    if (k->b_n > 0u && (int32_t)(now - k->b_t0) >= (int32_t)NANG_BLOCK_MS) {
        close_block(k);
        k->b_t0 = now;
    }
    acc_cal_face_add(&k->cur, g);
    for (int a = 0; a < 3; ++a) {
        k->b_sum[a] += g[a];
    }
    if (k->b_n < UINT16_MAX) {
        k->b_n++;
    }
    k->t_last = now;
}

/**
 * @brief The block means' spread, the block under way's mean with them
 *        when @p open.
 * @param k    the gathering
 * @param open the block under way joins
 * @return g; 0 before 2 means
 */
static float spread_of(const nang_cal_t *k, bool open)
{
    const unsigned n = (unsigned)k->blocks + (open ? 1u : 0u);
    float s = 0.0f;
    if (n < 2u) {
        return s;
    }
    for (int a = 0; a < 3; ++a) {
        float lo = k->m_min[a];
        float hi = k->m_max[a];
        if (open) {
            const float m = k->b_sum[a] / (float)k->b_n;
            lo = m < lo ? m : lo;
            hi = m > hi ? m : hi;
        }
        if (hi - lo > s) {
            s = hi - lo;
        }
    }
    return s;
}

float nang_cal_spread(const nang_cal_t *k)
{
    return spread_of(k, false);
}

nang_face_res_t nang_cal_take(nang_cal_t *k, uint32_t now)
{
    if (k->face < 0) {
        return NANG_FACE_NONE;
    }
    if (gap(k->t_last, now)) {
        again(k, NANG_FACE_GAP, now);
        return NANG_FACE_GAP;
    }
    if (nang_cal_spread(k) >= NANG_STILL_G) {
        again(k, NANG_FACE_SHAKY, now);
        return NANG_FACE_SHAKY;
    }
    float mean[3];
    if (!k->started || (int32_t)(now - k->t0) < (int32_t)NANG_FACE_MS
        || k->cur.n < NANG_FACE_MIN || !acc_cal_face_mean(&k->cur, mean)) {
        return NANG_FACE_BUSY;
    }
    /* Every sample of the mean lies in a block the stillness sees: the
     * block under way joins once it holds half a finished block's
     * samples on average; a shorter one waits for the next batch. */
    if (k->b_n > 0u) {
        const uint32_t closed = k->cur.n - k->b_n;
        if (2u * (uint32_t)k->b_n * (uint32_t)k->blocks < closed) {
            return NANG_FACE_BUSY;
        }
        if (spread_of(k, true) >= NANG_STILL_G) {
            again(k, NANG_FACE_SHAKY, now);
            return NANG_FACE_SHAKY;
        }
    }
    memcpy(k->mean[k->face], mean, sizeof mean);
    k->have = (uint8_t)(k->have | (1u << (unsigned)k->face));
    k->face = -1;
    return NANG_FACE_TAKEN;
}

nang_face_res_t nang_cal_why(const nang_cal_t *k, uint32_t now,
                             uint16_t *mg)
{
    const nang_face_res_t r = (nang_face_res_t)k->why;
    if (k->face < 0 || (r != NANG_FACE_SHAKY && r != NANG_FACE_GAP)
        || (int32_t)(now - k->why_ms) >= (int32_t)NANG_WHY_MS) {
        return NANG_FACE_NONE;
    }
    if (mg != NULL) {
        *mg = k->why_mg;
    }
    return r;
}

bool nang_frame_fresh(bool have, uint32_t frame_ms, uint32_t now)
{
    return have && now - frame_ms <= NANG_FRAME_STALE_MS;
}

acc_cal_err_t nang_cal_solve(const nang_cal_t *k, acc_cal_t *out,
                             float gmag[ACC_CAL_FACES], int *bad)
{
    for (int f = 0; f < ACC_CAL_FACES; ++f) {
        if ((k->have & (1u << (unsigned)f)) == 0u) {
            if (bad != NULL) {
                *bad = f;
            }
            return ACC_CAL_E_ARG;
        }
    }
    return acc_cal_solve(k->mean, out, gmag, bad);
}
