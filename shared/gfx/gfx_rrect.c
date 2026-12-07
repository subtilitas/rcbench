/**
 * @file
 * @brief The path of a rounded rectangle and its antialiased stroke
 *        (gfx_rrect.h).
 *
 * The path's nine pieces from the top center clockwise: half the top
 * straight, the top-right quarter circle, the right straight, the
 * bottom-right quarter, the bottom straight, the bottom-left quarter, the
 * left straight, the top-left quarter and the top straight's other half.
 * A stroke visits, row by row, only the columns of its band: the two side
 * straights, the top or bottom straight on the rows near it, and the
 * corners' columns between the band's inner and outer circle.
 *
 * SPDX-License-Identifier: MIT
 */
#include "gfx_rrect.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>

/** @brief The constant pi. */
#define PI_F 3.14159265358979f

void gfx_rrect_make(gfx_rrect_t *p, float x0, float y0, float x1, float y1,
                    float r)
{
    const float hx = (x1 - x0) / 2.0f;
    const float hy = (y1 - y0) / 2.0f;
    const float rmax = hx < hy ? hx : hy;
    if (r < 0.0f) {
        r = 0.0f;
    }
    if (r > rmax) {
        r = rmax;
    }
    p->x0 = x0;
    p->y0 = y0;
    p->x1 = x1;
    p->y1 = y1;
    p->r = r;
    p->sx = hx - r;
    p->sy = hy - r;
    p->len = 4.0f * p->sx + 4.0f * p->sy + 2.0f * PI_F * r;
}

float gfx_rrect_len(const gfx_rrect_t *p)
{
    return p->len;
}

void gfx_rrect_point(const gfx_rrect_t *p, float t, float *x, float *y)
{
    const float cx = (p->x0 + p->x1) / 2.0f;
    const float cy = (p->y0 + p->y1) / 2.0f;
    const float q = p->r * PI_F / 2.0f;
    const float sx = p->sx;
    const float sy = p->sy;
    t -= floorf(t);
    float s = t * p->len;
    /* Each piece: its length, then the point when s falls in it. */
    if (s < sx) {
        *x = cx + s;
        *y = p->y0;
        return;
    }
    s -= sx;
    if (s < q) {
        const float a = s / p->r;
        *x = cx + sx + p->r * sinf(a);
        *y = cy - sy - p->r * cosf(a);
        return;
    }
    s -= q;
    if (s < 2.0f * sy) {
        *x = p->x1;
        *y = cy - sy + s;
        return;
    }
    s -= 2.0f * sy;
    if (s < q) {
        const float a = s / p->r;
        *x = cx + sx + p->r * cosf(a);
        *y = cy + sy + p->r * sinf(a);
        return;
    }
    s -= q;
    if (s < 2.0f * sx) {
        *x = cx + sx - s;
        *y = p->y1;
        return;
    }
    s -= 2.0f * sx;
    if (s < q) {
        const float a = s / p->r;
        *x = cx - sx - p->r * sinf(a);
        *y = cy + sy + p->r * cosf(a);
        return;
    }
    s -= q;
    if (s < 2.0f * sy) {
        *x = p->x0;
        *y = cy + sy - s;
        return;
    }
    s -= 2.0f * sy;
    if (s < q) {
        const float a = s / p->r;
        *x = cx - sx - p->r * cosf(a);
        *y = cy - sy - p->r * sinf(a);
        return;
    }
    s -= q;
    *x = cx - sx + s;
    *y = p->y0;
}

float gfx_rrect_t_of(const gfx_rrect_t *p, float x, float y, float *d)
{
    const float cx = (p->x0 + p->x1) / 2.0f;
    const float cy = (p->y0 + p->y1) / 2.0f;
    const float hx = (p->x1 - p->x0) / 2.0f;
    const float hy = (p->y1 - p->y0) / 2.0f;
    const float q = p->r * PI_F / 2.0f;
    const float sx = p->sx;
    const float sy = p->sy;
    const float dx = x - cx;
    const float dy = y - cy;
    const float ax = fabsf(dx);
    const float ay = fabsf(dy);
    float s;
    float dist;
    if (ax > sx && ay > sy) {
        /* A corner: the angle within its quarter, clockwise. */
        const float ex = ax - sx;
        const float ey = ay - sy;
        dist = fabsf(sqrtf(ex * ex + ey * ey) - p->r);
        if (dx >= 0.0f && dy < 0.0f) {
            s = sx + p->r * atan2f(ex, ey);
        } else if (dx >= 0.0f) {
            s = sx + q + 2.0f * sy + p->r * atan2f(ey, ex);
        } else if (dy >= 0.0f) {
            s = 3.0f * sx + 2.0f * q + 2.0f * sy + p->r * atan2f(ex, ey);
        } else {
            s = 3.0f * sx + 3.0f * q + 4.0f * sy + p->r * atan2f(ey, ex);
        }
    } else if (ax <= sx && (ay > sy || hy - ay < hx - ax)) {
        /* The top or the bottom straight. */
        dist = fabsf(ay - hy);
        if (dy < 0.0f) {
            s = dx >= 0.0f ? dx : p->len + dx;
        } else {
            s = 2.0f * sx + 2.0f * q + 2.0f * sy - dx;
        }
    } else {
        /* The right or the left straight. */
        dist = fabsf(ax - hx);
        if (dx >= 0.0f) {
            s = sx + q + sy + dy;
        } else {
            s = 3.0f * sx + 3.0f * q + 3.0f * sy - dy;
        }
    }
    if (d != NULL) {
        *d = dist;
    }
    float t = s / p->len;
    t -= floorf(t);
    return t >= 1.0f ? 0.0f : t;
}

/** @brief What a stroke lights along the path. */
typedef struct {
    bool  whole;  /**< every point */
    float s0;     /**< a span's start, pixels along */
    float span;   /**< its length */
    int   dashes; /**< dashes over the whole path, 0 for a span */
    float half;   /**< a dash's half length */
} along_t;

/**
 * @brief A point's coverage along the path.
 * @param p the path
 * @param a what the stroke lights
 * @param s the point's place, pixels from 12 o'clock
 * @return 0 to 1
 */
static float along(const gfx_rrect_t *p, const along_t *a, float s)
{
    float k;
    if (a->whole) {
        return 1.0f;
    }
    if (a->dashes > 0) {
        const float period = p->len / (float)a->dashes;
        float u = fmodf(s, period);
        u = u < period - u ? u : period - u;
        k = 0.5f + a->half - u;
    } else {
        float u = s - a->s0;
        u -= p->len * floorf(u / p->len);
        if (u <= a->span) {
            const float in = u < a->span - u ? u : a->span - u;
            k = 0.5f + in;
        } else {
            const float out1 = u - a->span;
            const float out2 = p->len - u;
            k = 0.5f - (out1 < out2 ? out1 : out2);
        }
    }
    return k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k;
}

/**
 * @brief Light the pixels of columns xa to xb of row y that the stroke
 *        covers.
 * @param c  the canvas
 * @param p  the path
 * @param a  what the stroke lights along
 * @param hw the coverage's reach: half the width plus 0.5
 * @param y  the row
 * @param xa the first column
 * @param xb the last column
 * @param color the colour
 */
static void run(gfx_canvas_t *c, const gfx_rrect_t *p, const along_t *a,
                float hw, int y, int xa, int xb, gfx_color_t color)
{
    if (xa < c->clip.x) {
        xa = c->clip.x;
    }
    if (xb > c->clip.x + c->clip.w - 1) {
        xb = c->clip.x + c->clip.w - 1;
    }
    for (int x = xa; x <= xb; ++x) {
        float d = 0.0f;
        const float t = gfx_rrect_t_of(p, (float)x + 0.5f, (float)y + 0.5f,
                                       &d);
        float k = hw - d;
        if (k <= 0.0f) {
            continue;
        }
        k = k > 1.0f ? 1.0f : k;
        k *= along(p, a, t * p->len);
        if (k <= 0.0f) {
            continue;
        }
        gfx_color_t *px = &c->pixels[(size_t)y * (size_t)c->stride
                                     + (size_t)x];
        *px = gfx_lerp(*px, color, (uint8_t)lroundf(k * 255.0f));
    }
}

/** @brief A column span, ends included. */
typedef struct {
    int a; /**< first */
    int b; /**< last */
} cols_t;

/**
 * @brief Add the columns whose centers may lie between x = lo and hi.
 * @param v  the spans
 * @param n  the spans in use; one more after the call
 * @param lo the left end
 * @param hi the right end
 */
static void add(cols_t *v, int *n, float lo, float hi)
{
    v[*n].a = (int)floorf(lo - 0.5f);
    v[*n].b = (int)ceilf(hi - 0.5f);
    ++*n;
}

/**
 * @brief Stroke the path where @p a lights it.
 * @param c     the canvas
 * @param p     the path
 * @param w     the width
 * @param a     what it lights along
 * @param color the colour
 */
static void stroke(gfx_canvas_t *c, const gfx_rrect_t *p, float w,
                   const along_t *a, gfx_color_t color)
{
    if (c == NULL || p == NULL || w <= 0.0f || p->len <= 0.0f) {
        return;
    }
    const float hw = w / 2.0f + 0.5f;
    const float cx = (p->x0 + p->x1) / 2.0f;
    const float cy = (p->y0 + p->y1) / 2.0f;
    const float hx = (p->x1 - p->x0) / 2.0f;
    const float hy = (p->y1 - p->y0) / 2.0f;
    int ya = (int)floorf(p->y0 - hw);
    int yb = (int)ceilf(p->y1 + hw);
    if (ya < c->clip.y) {
        ya = c->clip.y;
    }
    if (yb > c->clip.y + c->clip.h - 1) {
        yb = c->clip.y + c->clip.h - 1;
    }
    for (int y = ya; y <= yb; ++y) {
        const float ay = fabsf((float)y + 0.5f - cy);
        cols_t v[6];
        int n = 0;
        if (ay <= p->sy + hw) {
            add(v, &n, cx - hx - hw, cx - hx + hw);
            add(v, &n, cx + hx - hw, cx + hx + hw);
        }
        if (fabsf(ay - hy) < hw) {
            add(v, &n, cx - p->sx - hw, cx + p->sx + hw);
        }
        const float ey = ay - p->sy;
        if (ey > 0.0f && ey < p->r + hw) {
            const float ro = p->r + hw;
            const float ri = p->r - hw;
            const float out = sqrtf(ro * ro - ey * ey);
            const float in = ri > ey ? sqrtf(ri * ri - ey * ey) : 0.0f;
            add(v, &n, cx + p->sx + in, cx + p->sx + out);
            add(v, &n, cx - p->sx - out, cx - p->sx - in);
        }
        /* Sort the spans and merge the ones that overlap, so no pixel is
         * blended twice. */
        for (int i = 1; i < n; ++i) {
            for (int k = i; k > 0 && v[k].a < v[k - 1].a; --k) {
                const cols_t s = v[k];
                v[k] = v[k - 1];
                v[k - 1] = s;
            }
        }
        int last = -1000000;
        for (int i = 0; i < n; ++i) {
            int from = v[i].a > last + 1 ? v[i].a : last + 1;
            if (from <= v[i].b) {
                run(c, p, a, hw, y, from, v[i].b, color);
            }
            if (v[i].b > last) {
                last = v[i].b;
            }
        }
    }
}

void gfx_rrect_stroke(gfx_canvas_t *c, const gfx_rrect_t *p, float w,
                      float t0, float t1, gfx_color_t color)
{
    if (p == NULL || t1 == t0) {
        return;
    }
    along_t a = { false, 0.0f, 0.0f, 0, 0.0f };
    float f = t1 - t0;
    if (f >= 1.0f) {
        a.whole = true;
    } else {
        f -= floorf(f);
        a.s0 = (t0 - floorf(t0)) * p->len;
        a.span = f * p->len;
    }
    stroke(c, p, w, &a, color);
}

void gfx_rrect_dashes(gfx_canvas_t *c, const gfx_rrect_t *p, float w, int n,
                      float duty, gfx_color_t color)
{
    if (p == NULL || n < 1) {
        return;
    }
    const along_t a = { false, 0.0f, 0.0f, n,
                        duty * p->len / (float)n / 2.0f };
    stroke(c, p, w, &a, color);
}
