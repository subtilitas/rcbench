/**
 * @file
 * @brief LOAD RUN's curves and their evaluation: see servo_load.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_load.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

/** @brief The bins a comparison takes, by number, and the passes of each
 *         curve it leaves out. */
typedef struct {
    const servo_load_curve_t *c[2];           /**< the free, the loaded one */
    uint16_t bin[SERVO_LOAD_BINS];            /**< the bins shared          */
    unsigned n;                               /**< how many                 */
    bool     out[2][2][SERVO_LOAD_CYCLES];    /**< by curve, way and pass   */
} pair_t;

/** @brief The passes of a way over some bins: their mean and its variance. */
typedef struct {
    unsigned n;     /**< passes */
    double   mean;  /**< mA */
    double   var;   /**< of the mean: the passes' variance over n, mA^2 */
} passes_t;

/** @brief The costs over some bins, and what they show. */
typedef struct {
    float free_ma[2];       /**< the free passes' mean by way, mA */
    float load_ma[2];       /**< the loaded passes' mean by way, mA */
    float cost_ma[2];       /**< loaded less free by way, mA */
    float noise_ma[2];      /**< the noise of the cost by way, +/-mA */
    servo_load_is_t is;     /**< the finding */
    int8_t pull;            /**< as servo_load_result_t's */
} part_t;

/** @brief The largest count of passes of a way in both curves. */
#define PASSES_MAX (2u * SERVO_LOAD_CYCLES)

bool servo_load_begin(servo_load_curve_t *c, uint16_t lo, uint16_t hi)
{
    memset(c, 0, sizeof(*c));
    if (hi < lo || hi - lo < (int)SERVO_LOAD_SPAN_MIN_US
        || hi - lo > (int)SERVO_LOAD_SPAN_MAX_US) {
        return false;
    }
    c->lo_us = lo;
    c->hi_us = hi;
    c->bin0  = (uint16_t)(lo / SERVO_LOAD_BIN_US);
    c->bins  = (uint8_t)(hi / SERVO_LOAD_BIN_US - c->bin0 + 1u);
    return true;
}

/**
 * @brief The bin of a pulse.
 * @param c    The curve.
 * @param way  The way.
 * @param pass The pass.
 * @param us   The pulse, us.
 * @return it; NULL outside the range
 */
static servo_load_cell_t *cell_of(servo_load_curve_t *c, unsigned way,
                                  unsigned pass, uint16_t us)
{
    const unsigned b = us / SERVO_LOAD_BIN_US;
    if (way > 1u || pass >= SERVO_LOAD_CYCLES || b < c->bin0
        || b - c->bin0 >= c->bins) {
        return NULL;
    }
    return &c->cell[way][pass][b - c->bin0];
}

/**
 * @brief Whether the window ends a climb by a fall to half, and the climb as
 *        it stands after it.
 * @param w  The watch.
 * @param ma The window's mean, mA.
 * @return true where the servo broke loose
 */
static bool broke_loose(servo_load_watch_t *w, uint16_t ma)
{
    if (w->have && ma > w->last_ma) {
        w->climb = w->climb < SERVO_LOAD_CLIMB_N ? (uint8_t)(w->climb + 1u)
                                                 : w->climb;
    } else {
        if (w->climb >= SERVO_LOAD_CLIMB_N
            && w->last_ma >= SERVO_LOAD_STAND_MA) {
            w->top_ma = w->last_ma;
            w->left   = SERVO_LOAD_DROP_N;
        }
        w->climb = 0u;
    }
    const bool fell = w->left > 0u && 2u * ma <= w->top_ma;
    w->left = fell || w->left == 0u ? 0u : (uint8_t)(w->left - 1u);
    return fell;
}

servo_load_sign_t servo_load_window(servo_load_curve_t *c,
                                    servo_load_watch_t *w, unsigned way,
                                    unsigned pass, uint16_t us,
                                    uint16_t mean_ma, uint16_t peak_ma)
{
    servo_load_cell_t *cell = cell_of(c, way, pass, us);
    const bool flat = mean_ma >= SERVO_LOAD_STAND_MA
                      && 100u * (uint32_t)peak_ma
                             <= SERVO_LOAD_FLAT_PCT * (uint32_t)mean_ma;
    w->flat = !flat ? 0u
              : w->flat < SERVO_LOAD_FLAT_N ? (uint8_t)(w->flat + 1u)
                                            : w->flat;
    const bool loose = broke_loose(w, mean_ma);
    const servo_load_sign_t is = loose ? SERVO_LOAD_JERK
                                 : w->flat >= SERVO_LOAD_FLAT_N
                                     ? SERVO_LOAD_FLAT : SERVO_LOAD_MOVES;
    if (cell != NULL && cell->n < UINT8_MAX) {
        cell->sum += mean_ma;
        ++cell->n;
    }
    if (is != SERVO_LOAD_MOVES && cell != NULL) {
        cell->sign = 1u;
    }
    if (is != SERVO_LOAD_MOVES && w->last != NULL) {
        w->last->sign = 1u;     /* the window before stood as well */
    }
    w->have    = true;
    w->last_ma = mean_ma;
    w->last    = cell;
    return is;
}

servo_load_diff_t servo_load_same(const servo_load_key_t *a,
                                  const servo_load_key_t *b)
{
    if (a->read != b->read || memcmp(a->end, b->end, sizeof(a->end)) != 0) {
        return SERVO_LOAD_DIFF_ENDS;
    }
    if (memcmp(a->pulse_dus, b->pulse_dus, sizeof(a->pulse_dus)) != 0) {
        return SERVO_LOAD_DIFF_PULSES;
    }
    if (a->port != b->port || a->frame_hz != b->frame_hz) {
        return SERVO_LOAD_DIFF_PORT;
    }
    const int apart = (int)a->mv - (int)b->mv;
    return apart > (int)SERVO_LOAD_SAME_MV || apart < -(int)SERVO_LOAD_SAME_MV
               ? SERVO_LOAD_DIFF_SUPPLY : SERVO_LOAD_SAME;
}

/**
 * @brief Whether a bin lies whole between the turns of a curve.
 * @param c The curve.
 * @param b The bin's number.
 * @return true for one whole between them
 */
static bool between_turns(const servo_load_curve_t *c, unsigned b)
{
    const unsigned fifth = (unsigned)(c->hi_us - c->lo_us) / 5u;
    const unsigned turn = fifth < SERVO_LOAD_TURN_US ? fifth
                                                     : SERVO_LOAD_TURN_US;
    return b * SERVO_LOAD_BIN_US >= c->lo_us + turn
           && (b + 1u) * SERVO_LOAD_BIN_US + turn <= c->hi_us;
}

/**
 * @brief Whether every pass of a curve has a window in a bin.
 * @param c The curve, which has the bin.
 * @param b The bin's number.
 * @return true when none lacks one
 */
static bool all_crossed(const servo_load_curve_t *c, unsigned b)
{
    for (unsigned way = 0; way < 2u; ++way) {
        for (unsigned p = 0; p < SERVO_LOAD_CYCLES; ++p) {
            if (c->cell[way][p][b - c->bin0].n == 0u) {
                return false;
            }
        }
    }
    return true;
}

/**
 * @brief The mean of a pass over some bins: each bin counts the same.
 * @param c    The curve.
 * @param way  The way.
 * @param pass The pass.
 * @param bin  The bins' numbers.
 * @param n    How many, at least 1.
 * @return it, mA
 */
static double pass_mean(const servo_load_curve_t *c, unsigned way,
                        unsigned pass, const uint16_t *bin, unsigned n)
{
    double sum = 0.0;
    for (unsigned k = 0; k < n; ++k) {
        const servo_load_cell_t *e = &c->cell[way][pass][bin[k] - c->bin0];
        sum += (double)e->sum / (double)e->n;
    }
    return sum / (double)n;
}

/**
 * @brief Whether the servo stood in a shared bin of a pass.
 * @param p    The pair, its bins set.
 * @param free_ma What the free servo draws that way, mA.
 * @param cu   0 the free, 1 the loaded curve.
 * @param way  The way.
 * @param pass The pass.
 * @return true when it did
 */
static bool stood_in(const pair_t *p, double free_ma, unsigned cu,
                     unsigned way, unsigned pass)
{
    const servo_load_curve_t *c = p->c[cu];
    for (unsigned k = 0; k < p->n; ++k) {
        const servo_load_cell_t *e = &c->cell[way][pass][p->bin[k] - c->bin0];
        if (e->sign != 0u
            && (double)e->sum / (double)e->n
                   >= free_ma + (double)SERVO_LOAD_STAND_MA) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The bins two curves share, and the passes in which the servo stood.
 * @param p Its curves set; the rest is filled in.
 */
static void share(pair_t *p)
{
    const servo_load_curve_t *a = p->c[0], *b = p->c[1];
    for (unsigned k = a->bin0; k < (unsigned)a->bin0 + a->bins; ++k) {
        if (between_turns(a, k) && between_turns(b, k) && all_crossed(a, k)
            && all_crossed(b, k)) {
            p->bin[p->n++] = (uint16_t)k;
        }
    }
    for (unsigned way = 0; p->n > 0u && way < 2u; ++way) {
        /* The free servo's lowest pass: one in which it stood is higher. */
        double ma = pass_mean(a, way, 0u, p->bin, p->n);
        for (unsigned k = 1u; k < SERVO_LOAD_CYCLES; ++k) {
            ma = fmin(ma, pass_mean(a, way, k, p->bin, p->n));
        }
        for (unsigned k = 0; k < SERVO_LOAD_CYCLES; ++k) {
            p->out[0][way][k] = stood_in(p, ma, 0u, way, k);
            p->out[1][way][k] = stood_in(p, ma, 1u, way, k);
        }
    }
}

/**
 * @brief The passes of a way that count, over some bins.
 * @param p   The pair.
 * @param cu  0 the free, 1 the loaded curve.
 * @param way The way.
 * @param bin The bins' numbers.
 * @param n   How many.
 * @return their count, mean and variance
 */
static passes_t passes_of(const pair_t *p, unsigned cu, unsigned way,
                          const uint16_t *bin, unsigned n)
{
    passes_t s = { 0u, 0.0, 0.0 };
    double m[SERVO_LOAD_CYCLES];
    for (unsigned k = 0; k < SERVO_LOAD_CYCLES; ++k) {
        if (!p->out[cu][way][k]) {
            m[s.n] = pass_mean(p->c[cu], way, k, bin, n);
            s.mean += m[s.n++];
        }
    }
    if (s.n < SERVO_LOAD_PASS_MIN) {
        return s;
    }
    s.mean /= (double)s.n;
    for (unsigned k = 0; k < s.n; ++k) {
        s.var += (m[k] - s.mean) * (m[k] - s.mean);
    }
    s.var /= (double)(s.n - 1u) * (double)s.n;
    return s;
}

/**
 * @brief What two costs show (the header's table).
 * @param t Its costs and noises set; receives the finding and the pull.
 */
static void judge(part_t *t)
{
    const float up = t->cost_ma[SERVO_LOAD_RISING];
    const float dn = t->cost_ma[SERVO_LOAD_FALLING];
    const float n_up = t->noise_ma[SERVO_LOAD_RISING];
    const float n_dn = t->noise_ma[SERVO_LOAD_FALLING];
    const float apart = fabsf(up - dn);
    const bool differ = apart > hypotf(n_up, n_dn);
    const int8_t to = up > dn ? -1 : 1;
    t->pull = 0;
    if (up < -n_up && dn < -n_dn) {
        t->is = SERVO_LOAD_IS_FREE_MORE;
    } else if (up > n_up && dn > n_dn) {
        const bool one = differ && apart > fmaxf(up, dn) / 4.0f;
        t->is   = one ? SERVO_LOAD_IS_BOTH : SERVO_LOAD_IS_FRICTION;
        t->pull = one ? to : 0;
    } else if (up < -n_up || dn < -n_dn
               || (differ && (up > n_up || dn > n_dn))) {
        t->is   = SERVO_LOAD_IS_PULL;
        t->pull = to;
    } else {
        t->is = up > n_up || dn > n_dn ? SERVO_LOAD_IS_OPEN
                                       : SERVO_LOAD_IS_SMALL;
    }
}

/**
 * @brief The costs over some bins and what they show.
 * @param p   The pair, each way with SERVO_LOAD_PASS_MIN passes left.
 * @param bin The bins' numbers.
 * @param n   How many, at least 1.
 * @param t   Receives it.
 */
static void weigh(const pair_t *p, const uint16_t *bin, unsigned n, part_t *t)
{
    /* Student's t, two-sided, 99%, by the count of both runs' passes. */
    static const double k_t[PASSES_MAX + 1u] = {
        [4] = 9.925, [5] = 5.841, [6] = 4.604,
    };
    for (unsigned way = 0; way < 2u; ++way) {
        const passes_t f = passes_of(p, 0u, way, bin, n);
        const passes_t l = passes_of(p, 1u, way, bin, n);
        const float noise = (float)(k_t[f.n + l.n] * sqrt(f.var + l.var));
        t->free_ma[way]  = (float)f.mean;
        t->load_ma[way]  = (float)l.mean;
        t->cost_ma[way]  = (float)(l.mean - f.mean);
        t->noise_ma[way] = fmaxf(noise, SERVO_LOAD_FLOOR_MA);
    }
    judge(t);
}

void servo_load_compare(const servo_load_curve_t *loaded,
                        const servo_load_curve_t *bare,
                        servo_load_result_t *out)
{
    memset(out, 0, sizeof(*out));
    if (loaded == NULL || bare == NULL || !loaded->whole || !bare->whole) {
        return;
    }
    out->diff = servo_load_same(&loaded->key, &bare->key);
    if (out->diff != SERVO_LOAD_SAME) {
        out->is = SERVO_LOAD_IS_OTHER;
        return;
    }
    pair_t p;
    memset(&p, 0, sizeof(p));
    p.c[0] = bare;
    p.c[1] = loaded;
    share(&p);
    if (p.n < SERVO_LOAD_BINS_MIN) {
        out->is = SERVO_LOAD_IS_NARROW;
        return;
    }
    out->from_us = (uint16_t)(p.bin[0] * SERVO_LOAD_BIN_US);
    out->to_us = (uint16_t)((p.bin[p.n - 1u] + 1u) * SERVO_LOAD_BIN_US);
    bool stands = false;
    for (unsigned cu = 0; cu < 2u; ++cu) {
        for (unsigned way = 0; way < 2u; ++way) {
            for (unsigned k = 0; k < SERVO_LOAD_CYCLES; ++k) {
                if (p.out[cu][way][k]) {
                    ++out->stood[cu][way];
                }
            }
            stands = stands || SERVO_LOAD_CYCLES - out->stood[cu][way]
                                   < SERVO_LOAD_PASS_MIN;
        }
    }
    if (stands) {
        out->is = SERVO_LOAD_IS_STANDS;
        return;
    }
    part_t all, low, high;
    const unsigned third = p.n / 3u;
    weigh(&p, p.bin, p.n, &all);
    weigh(&p, p.bin, third, &low);
    weigh(&p, &p.bin[p.n - third], third, &high);
    memcpy(out->free_ma, all.free_ma, sizeof(out->free_ma));
    memcpy(out->load_ma, all.load_ma, sizeof(out->load_ma));
    memcpy(out->cost_ma, all.cost_ma, sizeof(out->cost_ma));
    memcpy(out->noise_ma, all.noise_ma, sizeof(out->noise_ma));
    /* BOTH has a pull as well: a spring in a linkage that rubs turns too. */
    const bool turns = low.pull != 0 && high.pull == -low.pull;
    out->is   = turns ? SERVO_LOAD_IS_TURNS : all.is;
    out->pull = turns ? 0 : all.pull;
}

const char *servo_load_word(servo_load_is_t is)
{
    static const char *const k_word[SERVO_LOAD_IS_COUNT] = {
        [SERVO_LOAD_IS_NOTHING]   = "not evaluated",
        [SERVO_LOAD_IS_OTHER]     = "free run does not match",
        [SERVO_LOAD_IS_NARROW]    = "range too narrow",
        [SERVO_LOAD_IS_STANDS]    = "servo stands still",
        [SERVO_LOAD_IS_FREE_MORE] = "free run draws more",
        [SERVO_LOAD_IS_SMALL]     = "too small to see",
        [SERVO_LOAD_IS_OPEN]      = "one way costs more",
        [SERVO_LOAD_IS_PULL]      = "load pulls one way",
        [SERVO_LOAD_IS_FRICTION]  = "friction",
        [SERVO_LOAD_IS_BOTH]      = "friction and a pull",
        [SERVO_LOAD_IS_TURNS]     = "pull turns round",
    };
    return (unsigned)is < (unsigned)SERVO_LOAD_IS_COUNT ? k_word[is] : "";
}
