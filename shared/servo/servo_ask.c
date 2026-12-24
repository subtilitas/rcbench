/**
 * @file
 * @brief What a servo run asks its caller before it writes; see servo_ask.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_ask.h"

#include <string.h>

#include "servo_limrun.h"

/** @brief The makers an id can name. */
typedef enum {
    MAKER_NONE = 0, /**< none of them                      */
    MAKER_KST,      /**< KST or Chaservo: one programmer   */
    MAKER_HITEC,    /**< Hitec                             */
} maker_t;

uint16_t servo_ask_move_us(uint16_t center_us, uint16_t max_us)
{
    const uint32_t half = max_us > center_us ? (uint32_t)max_us - center_us
                                             : 0u;
    uint32_t us = half * SERVO_ASK_MOVE_PCT / 100u;
    if (us > SERVO_ASK_MOVE_US) {
        us = SERVO_ASK_MOVE_US;
    }
    return (uint16_t)(center_us + us);
}

void servo_ask_center(servo_ask_t *a, float deg,
                      const servo_node_axes_t *node)
{
    a->out  = true;
    a->deg0 = deg;
    a->at0  = *node;
}

/**
 * @brief The way from one angle to another round the circle.
 * @param from the one, °
 * @param to the other, °
 * @return the change, -180° to 180°
 */
static float turn(float from, float to)
{
    float d = to - from;
    if (d > 180.0f) {
        d -= 360.0f;
    } else if (d < -180.0f) {
        d += 360.0f;
    }
    return d;
}

void servo_ask_moved(servo_ask_t *a, uint16_t from_us, uint16_t to_us,
                     float deg, const servo_node_axes_t *node,
                     uint32_t now_ms)
{
    servo_move_seen_t *m = &a->seen;
    m->taken   = true;
    m->from_us = from_us;
    m->to_us   = to_us;
    m->deg     = turn(a->deg0, deg);
    m->axes    = node->valid && a->at0.valid;
    if (m->axes) {
        m->raw_deg[0] = turn(a->at0.deg[0], node->deg[0]);
        m->raw_deg[1] = turn(a->at0.deg[1], node->deg[1]);
        m->steep      = a->at0.steep | node->steep;
        m->level      = a->at0.level && node->level;
        memcpy(m->g[0], a->at0.g, sizeof(m->g[0]));
        memcpy(m->g[1], node->g, sizeof(m->g[1]));
    }
    a->kind    = (uint8_t)SERVO_ASK_MOVE;
    a->from_ms = now_ms;
}

bool servo_ask_turn(servo_ask_t *a, uint8_t axis, bool neg, float *zero)
{
    servo_move_seen_t *m = &a->seen;
    if (a->kind != (uint8_t)SERVO_ASK_MOVE || !m->axes || axis > 1u
        || (m->steep & (SERVO_NODE_STEEP_X << axis)) != 0u) {
        return false;
    }
    *zero   = neg ? -a->at0.deg[axis] : a->at0.deg[axis];
    a->deg0 = 0.0f;
    m->deg  = neg ? -m->raw_deg[axis] : m->raw_deg[axis];
    return true;
}

/**
 * @brief The maker an id's first word names.
 * @param id the id, upper case
 * @return it
 */
static maker_t maker_of(const char *id)
{
    static const struct {
        const char *word;   /**< the word         */
        maker_t     maker;  /**< the maker        */
    } k_word[] = {
        { "KST", MAKER_KST }, { "CHASERVO", MAKER_KST },
        { "HITEC", MAKER_HITEC },
    };
    for (size_t i = 0; i < sizeof(k_word) / sizeof(k_word[0]); ++i) {
        const size_t n = strlen(k_word[i].word);
        if (strncmp(id, k_word[i].word, n) == 0
            && !(id[n] >= 'A' && id[n] <= 'Z')) {
            return k_word[i].maker;
        }
    }
    return MAKER_NONE;
}

/**
 * @brief Whether two texts are both told and differ.
 * @param a one
 * @param b the other
 * @return true then
 */
static bool differ(const char *a, const char *b)
{
    return a[0] != '\0' && b[0] != '\0' && strcmp(a, b) != 0;
}

uint8_t servo_ident_diff(const char *id, const servo_ident_t *want,
                         const servo_ident_t *is)
{
    uint8_t d = 0u;
    if (!is->known) {
        return 0u;
    }
    const maker_t maker = maker_of(id);
    const maker_t made = is->family == (uint8_t)SERVO_LIMRUN_FAM_KST
                             ? MAKER_KST : MAKER_HITEC;
    if (maker != MAKER_NONE && maker != made) {
        d |= SERVO_DIFF_MODEL;
    }
    if (!want->known) {
        return d;
    }
    if (want->family != is->family || differ(want->model, is->model)
        || (want->drive != 0u && is->drive != 0u
            && want->drive != is->drive)) {
        d |= SERVO_DIFF_MODEL;
    }
    if (differ(want->unit, is->unit)) {
        d |= SERVO_DIFF_ID;
    }
    if (want->range && is->range
        && (memcmp(want->value, is->value, sizeof(is->value)) != 0
            || memcmp(want->pulse_dus, is->pulse_dus,
                      sizeof(is->pulse_dus)) != 0
            || want->reversion != is->reversion)) {
        d |= SERVO_DIFF_RANGE;
    }
    return d;
}

bool servo_ask_servo(servo_ask_t *a, const servo_ask_cfg_t *c, const char *id,
                     const servo_ident_t *is, uint32_t now_ms)
{
    a->is = *is;
    if (!c->compare) {
        return false;
    }
    a->diff = servo_ident_diff(id, &c->want, is);
    if (a->diff == 0u) {
        return false;
    }
    a->kind    = (uint8_t)SERVO_ASK_SERVO;
    a->from_ms = now_ms;
    return true;
}

bool servo_ask_late(const servo_ask_t *a, uint32_t now_ms)
{
    return a->kind != (uint8_t)SERVO_ASK_NONE
           && (uint32_t)(now_ms - a->from_ms) >= SERVO_ASK_MS;
}

bool servo_ask_rail_off(const servo_ask_t *a, uint16_t mv, uint16_t min_mv,
                        uint32_t taken_ms, uint32_t win_ms)
{
    return a->kind == (uint8_t)SERVO_ASK_SERVO && mv < min_mv
           && (int32_t)(taken_ms - win_ms - a->from_ms) >= 0;
}

bool servo_ident_named(const char *id)
{
    return maker_of(id) != MAKER_NONE;
}

void servo_ident_order(const char *id, uint8_t order[3])
{
    const bool hitec = maker_of(id) == MAKER_HITEC;
    order[0] = (uint8_t)(hitec ? SERVO_LIMRUN_FAM_HITEC_D
                               : SERVO_LIMRUN_FAM_KST);
    order[1] = (uint8_t)(hitec ? SERVO_LIMRUN_FAM_HITEC_C
                               : SERVO_LIMRUN_FAM_HITEC_D);
    order[2] = (uint8_t)(hitec ? SERVO_LIMRUN_FAM_KST
                               : SERVO_LIMRUN_FAM_HITEC_C);
}
