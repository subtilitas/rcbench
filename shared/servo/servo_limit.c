/**
 * @file
 * @brief Search for a servo mechanical limit by current: the state machine.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limit.h"

#include <string.h>

#include "mstime.h"


/**
 * @brief Clamp a pulse width to the search travel and the pulse range.
 *
 * @param cfg Configuration whose center_us and max_travel_us bound the travel.
 * @param us  Pulse width to clamp, us.
 * @return the clamped width, SERVO_LIMIT_MIN_US to SERVO_LIMIT_MAX_US.
 */
static uint16_t clamp_travel(const servo_limit_cfg_t *cfg, int32_t us)
{
    const int32_t center = (int32_t)cfg->center_us;
    const int32_t span   = (int32_t)cfg->max_travel_us;
    if (us > center + span) {
        us = center + span;
    }
    if (us < center - span) {
        us = center - span;
    }
    /* A pulse width the servo takes: this also guards a configuration
     * with center below max_travel_us. */
    if (us < (int32_t)SERVO_LIMIT_MIN_US) {
        us = (int32_t)SERVO_LIMIT_MIN_US;
    }
    if (us > (int32_t)SERVO_LIMIT_MAX_US) {
        us = (int32_t)SERVO_LIMIT_MAX_US;
    }
    return (uint16_t)us;
}

void servo_limit_defaults(servo_limit_cfg_t *cfg, uint16_t center_us,
                          bool positive)
{
    if (cfg == NULL) {
        return;
    }
    memset(cfg, 0, sizeof(*cfg));
    cfg->center_us     = center_us;
    /*
     * 10us is about 1 degree on a standard servo (1000us of pulse width
     * over about 90 degrees of travel).  The step has to be small enough that
     * one step cannot carry the horn from free to hard against the stop; the
     * method depends on meeting the knee rather than arriving past it.
     */
    cfg->step_us       = positive ? 10 : -10;
    cfg->max_travel_us = 600;    /* 900..2100us from a 1500us center */
    cfg->settle_ms     = 120;    /* a slow digital servo arrives within this */
    cfg->measure_ms    = 80;
    cfg->knee_ratio    = 1.8f;
    cfg->knee_margin_a = SERVO_LIMIT_KNEE_MARGIN_A;
    cfg->hard_limit_a  = 3.0f;
    cfg->stall_above_a = 1.0f;   /* between free current and the hard limit */
    cfg->stall_ms      = 400;
    cfg->backoff_us    = 25;     /* two and a half steps clear of the bind */
    cfg->mirror_us     = 20;     /* the third position, mirrored */
    cfg->near_margin_a = SERVO_LIMIT_NEAR_MARGIN_A;
}

void servo_limit_init(servo_limit_t *lf, const servo_limit_cfg_t *cfg)
{
    if (lf == NULL || cfg == NULL) {
        return;
    }
    memset(lf, 0, sizeof(*lf));
    lf->cfg          = *cfg;
    /* The center is a command too: held within the pulse widths a servo
     * takes. */
    if (lf->cfg.center_us < SERVO_LIMIT_MIN_US) {
        lf->cfg.center_us = SERVO_LIMIT_MIN_US;
    }
    if (lf->cfg.center_us > SERVO_LIMIT_MAX_US) {
        lf->cfg.center_us = SERVO_LIMIT_MAX_US;
    }
    lf->state        = SERVO_LIMIT_RUNNING;
    lf->settle_steps = 1u;
    lf->cmd_us       = lf->cfg.center_us;
    lf->last_free_us = lf->cfg.center_us;
    lf->limit_us     = lf->cfg.center_us;
    if (cfg->step_us == 0) {
        /* A search that never moves never ends. */
        lf->state = SERVO_LIMIT_FAULT;
        lf->fault = SERVO_LIMIT_FAULT_BAD_CONFIG;
    }
}

/**
 * @brief Finish the search with the surface returned to center.
 *
 * @param lf    Search state to update.
 * @param state Final state to store.
 * @param fault Fault code to store.
 */
static void finish(servo_limit_t *lf, servo_limit_state_t state,
                   servo_limit_fault_t fault)
{
    lf->state  = state;
    lf->fault  = fault;
    lf->cmd_us = lf->cfg.center_us;
}

/**
 * @brief Move one step further out.
 *
 * A step that would pass the end of the permitted travel stops at that end, so
 * the end itself is measured. With the end measured free, the surface is free
 * over the whole range asked about, and that is reported as NO_LIMIT rather
 * than as a mechanical limit.
 *
 * Returns false if the search ended here.
 *
 * @param lf Search state to advance.
 * @return false if the search ended here, true if the command moved.
 */
static bool advance(servo_limit_t *lf)
{
    const int32_t next  = (int32_t)lf->cmd_us + lf->cfg.step_us;
    int32_t reach = (lf->cfg.step_us > 0)
                        ? (int32_t)lf->cfg.center_us
                              + (int32_t)lf->cfg.max_travel_us
                        : (int32_t)lf->cfg.center_us
                              - (int32_t)lf->cfg.max_travel_us;
    /* The end of the pulse range is an end of the travel too: a command
     * held there would otherwise never pass the reach. */
    if (reach < (int32_t)SERVO_LIMIT_MIN_US) {
        reach = (int32_t)SERVO_LIMIT_MIN_US;
    }
    if (reach > (int32_t)SERVO_LIMIT_MAX_US) {
        reach = (int32_t)SERVO_LIMIT_MAX_US;
    }
    const int32_t cmd = (int32_t)lf->cmd_us;
    const bool at_end = (lf->cfg.step_us > 0) ? (cmd >= reach) : (cmd <= reach);
    if (at_end) {
        lf->limit_us = lf->last_free_us;
        finish(lf, SERVO_LIMIT_FAULT, SERVO_LIMIT_FAULT_NO_LIMIT);
        return false;
    }
    /* The last step is shorter when the travel is no whole number of
     * steps. */
    const bool past = (lf->cfg.step_us > 0) ? (next > reach) : (next < reach);
    lf->cmd_us = clamp_travel(&lf->cfg, past ? reach : next);
    return true;
}

/**
 * @brief Whether a position's current lies above the knee over a free
 *        current: above both the ratio and the margin.
 *
 * @param cfg    The search's settings.
 * @param avg_a  The position's average current, A.
 * @param free_a The free current it is held to, A.
 * @return true when a position's current lies above the knee over a free
 *         current.
 */
static bool over_knee(const servo_limit_cfg_t *cfg, float avg_a, float free_a)
{
    return avg_a > free_a * cfg->knee_ratio
           && avg_a > free_a + cfg->knee_margin_a;
}

/**
 * @brief Command a pulse and wait there for as many settle times as it is
 *        steps away.
 *
 * @param lf Search state to update.
 * @param us The pulse, us.
 */
static void visit(servo_limit_t *lf, uint16_t us)
{
    const int32_t step = lf->cfg.step_us > 0 ? (int32_t)lf->cfg.step_us
                                             : -(int32_t)lf->cfg.step_us;
    int32_t way = (int32_t)us - (int32_t)lf->cmd_us;
    if (way < 0) {
        way = -way;
    }
    lf->settle_steps = way > step ? (uint16_t)((way + step - 1) / step) : 1u;
    lf->cmd_us = us;
}

/**
 * @brief The mirrored position of the one under suspicion: as far on the
 *        other side of the center, at most cfg.mirror_us.
 *
 * @param lf Search state.
 * @return the pulse, us; the center with mirror_us 0.
 */
static uint16_t mirrored(const servo_limit_t *lf)
{
    const int32_t c = (int32_t)lf->cfg.center_us;
    const int32_t most = (int32_t)lf->cfg.mirror_us;
    int32_t off = (int32_t)lf->suspect_us - c;
    if (off > most) {
        off = most;
    }
    if (off < -most) {
        off = -most;
    }
    return clamp_travel(&lf->cfg, c - off);
}

/**
 * @brief One round of a check begins: to the mirrored position, over the
 *        center.
 *
 * In one move the servo would stand at a stop on the other side while the
 * settle time of the whole way runs, which with the measurement passes
 * cfg.stall_ms.
 *
 * @param lf Search state to update, the servo at the suspected position.
 */
static void go_over(servo_limit_t *lf)
{
    lf->check = SERVO_LIMIT_CHECK_OVER;
    visit(lf, lf->cfg.center_us);
}

/**
 * @brief The end found: the last free position backed off by backoff_us, and
 *        the servo to the center.
 *
 * The first rise judged ends the search.  Pushing further to confirm it
 * would hold the servo against a stop already found.  Both steps: the bound
 * position is already too far, and the last free one is only one step short
 * of binding.
 *
 * @param lf    Search state to update.
 * @param avg_a The current at the bound position, A.
 */
static void found(servo_limit_t *lf, float avg_a)
{
    lf->knee_a = avg_a;
    int32_t endpoint = (int32_t)lf->last_free_us;
    endpoint -= (lf->cfg.step_us > 0) ? (int32_t)lf->cfg.backoff_us
                                      : -(int32_t)lf->cfg.backoff_us;
    /* A bind up to 30us out backs the endpoint past center: it stays on
     * the side searched. */
    const int32_t center = (int32_t)lf->cfg.center_us;
    if ((lf->cfg.step_us > 0) ? (endpoint < center) : (endpoint > center)) {
        endpoint = center;
    }
    lf->limit_us = clamp_travel(&lf->cfg, endpoint);
    finish(lf, SERVO_LIMIT_FOUND, SERVO_LIMIT_FAULT_NONE);
}

/**
 * @brief The position is free: into the baseline while that fills, and one
 *        step on.
 *
 * @param lf    Search state to update.
 * @param avg_a Its current, A.
 */
static void take_free(servo_limit_t *lf, float avg_a)
{
    if (lf->baseline_steps < SERVO_LIMIT_BASELINE_STEPS) {
        if (lf->baseline_steps == 0u) {
            lf->center_a = avg_a;
        }
        if (lf->baseline_steps == 0u || avg_a < lf->low_a) {
            lf->low_a = avg_a;
        }
        lf->baseline_sum += (double)avg_a;
        ++lf->baseline_steps;
        lf->baseline_a =
            (float)(lf->baseline_sum / (double)lf->baseline_steps);
    }
    lf->last_free_us = lf->cmd_us;
    lf->settle_steps = 1u;
    (void)advance(lf);
}

/**
 * @brief A check is over, the servo back at the position under suspicion:
 *        a stop, or the servo's own holding current.
 *
 * @param lf    Search state to update.
 * @param sided Every reading there lay above the knee over every reading on
 *              the other side.
 * @param avg_a The last reading there, A.
 */
static void check_done(servo_limit_t *lf, bool sided, float avg_a)
{
    lf->check = SERVO_LIMIT_CHECK_NONE;
    lf->judged = true;
    const float here  = lf->here_sum / (float)lf->here_n;
    const float there = lf->there_sum / (float)lf->there_n;
    if (sided && here > there + lf->cfg.near_margin_a) {
        lf->baseline_a = lf->there_max;
        found(lf, avg_a);
        return;
    }
    /* What it holds with once it moved: its own highest reading.  Where the
     * other side reads less, and that is no rest either, the other side's:
     * a stop on one of the two sides reads more than the servo holds with,
     * and must not raise what the rest of the search is held to. */
    const bool moved = over_knee(&lf->cfg, lf->there_max, lf->low_a);
    const float hold = (moved || sided) && lf->there_max < lf->here_max
                           ? lf->there_max : lf->here_max;
    /* It counts from the first position past the center on, as if it had
     * held since then: the mean of the three is then the one of a servo
     * that holds from its first move on. */
    if (over_knee(&lf->cfg, hold, lf->low_a)) {
        lf->low_a = hold;
        lf->baseline_sum = (double)lf->center_a
                           + (double)hold * (double)(lf->baseline_steps - 1u);
    }
    take_free(lf, sided || avg_a > hold ? avg_a : hold);
}

/**
 * @brief One reading of a check: the center on the way over, the mirrored
 *        position, the last free one on the way back, the position under suspicion again;
 *        SERVO_LIMIT_CHECK_ROUNDS times, fewer once a reading says that the
 *        rise has no side.
 *
 * @param lf    Search state to update.
 * @param avg_a The current at the pulse commanded, A.
 */
static void check_step(servo_limit_t *lf, float avg_a)
{
    bool sided = false;
    switch (lf->check) {
    case SERVO_LIMIT_CHECK_OVER:
        lf->check = SERVO_LIMIT_CHECK_MIRROR;
        visit(lf, mirrored(lf));
        break;
    case SERVO_LIMIT_CHECK_MIRROR:
        lf->there_sum += avg_a;
        ++lf->there_n;
        if (avg_a > lf->there_max) {
            lf->there_max = avg_a;
        }
        /* The way back leads over the last free position: one step reaches
         * the suspected one, as on the way out, so the servo stands against
         * a stop no longer than there. */
        if (lf->cmd_us != lf->last_free_us) {
            lf->check = SERVO_LIMIT_CHECK_BACK;
            visit(lf, lf->last_free_us);
            break;
        }
        lf->check = SERVO_LIMIT_CHECK_AGAIN;
        visit(lf, lf->suspect_us);
        break;
    case SERVO_LIMIT_CHECK_BACK:
        lf->check = SERVO_LIMIT_CHECK_AGAIN;
        visit(lf, lf->suspect_us);
        break;
    default:
        lf->here_sum += avg_a;
        ++lf->here_n;
        if (avg_a > lf->here_max) {
            lf->here_max = avg_a;
        }
        if (avg_a < lf->here_min) {
            lf->here_min = avg_a;
        }
        /* Every reading here over every one there: the lowest and the
         * highest so far say it. */
        sided = over_knee(&lf->cfg, lf->here_min, lf->there_max);
        if (!sided || lf->there_n >= SERVO_LIMIT_CHECK_ROUNDS) {
            check_done(lf, sided, avg_a);
            break;
        }
        go_over(lf);
        break;
    }
}

/**
 * @brief One position's averaged current has arrived; decide what it means.
 *
 * The second and the third position, 10us and 20us out at the defaults, have
 * no baseline yet to be held to.  One above the knee over the lowest reading
 * before it is a suspicion: a stop, or a servo that rests with little current
 * at the center and holds with more once it moved.  The check tells them
 * apart by the other side (servo_limit.h).
 *
 * @param lf    Search state to update.
 * @param avg_a Current averaged over the measure phase at this position, A.
 */
static void judge(servo_limit_t *lf, float avg_a)
{
    if (lf->check != SERVO_LIMIT_CHECK_NONE) {
        check_step(lf, avg_a);
        return;
    }
    if (lf->baseline_steps > 0u
        && lf->baseline_steps < SERVO_LIMIT_BASELINE_STEPS
        && over_knee(&lf->cfg, avg_a, lf->low_a)) {
        lf->suspect_us = lf->cmd_us;
        lf->here_sum = lf->here_min = lf->here_max = avg_a;
        lf->here_n = 1u;
        lf->there_sum = lf->there_max = 0.0f;
        lf->there_n = 0u;
        go_over(lf);
        return;
    }
    lf->judged = true;
    if (lf->baseline_steps >= SERVO_LIMIT_BASELINE_STEPS
        && over_knee(&lf->cfg, avg_a, lf->baseline_a)) {
        found(lf, avg_a);
        return;
    }
    take_free(lf, avg_a);
}

uint16_t servo_limit_step(servo_limit_t *lf, float current_a, uint32_t now_ms)
{
    if (lf == NULL) {
        return 0;
    }
    lf->judged = false;
    if (lf->state != SERVO_LIMIT_RUNNING) {
        return lf->cfg.center_us;
    }

    if (!lf->started) {
        lf->started        = true;
        lf->phase_start_ms = now_ms;
        lf->measuring      = false;
    }

    /*
     * The two protections that do not wait for a position to finish, checked
     * on every sample before anything else.  They act inside the settle
     * window: a servo that hits its stop while still travelling would
     * otherwise draw stall current for the whole settle time.
     */
    /* A reading that is not a number is not under the ceiling. */
    if (current_a >= lf->cfg.hard_limit_a || current_a != current_a) {
        finish(lf, SERVO_LIMIT_FAULT, SERVO_LIMIT_FAULT_OVERCURRENT);
        return lf->cmd_us;
    }

    /*
     * Measured continuously across positions, not within one.  A search that
     * steps past a bind because the knee test is set too high stays elevated
     * the whole way, and the duration is what this catches.  A timer reset
     * at each position never fires while settle_ms plus measure_ms is
     * shorter than stall_ms.
     */
    const bool elevated_now = current_a > lf->cfg.stall_above_a;
    if (elevated_now) {
        if (!lf->elevated) {
            lf->elevated          = true;
            lf->elevated_since_ms = now_ms;
        } else if (mstime_elapsed(now_ms, lf->elevated_since_ms,
                                  lf->cfg.stall_ms)) {
            finish(lf, SERVO_LIMIT_FAULT, SERVO_LIMIT_FAULT_STALL);
            return lf->cmd_us;
        }
    } else {
        lf->elevated = false;
    }

    if (!lf->measuring) {
        if (mstime_elapsed(now_ms, lf->phase_start_ms,
                           (uint32_t)lf->cfg.settle_ms * lf->settle_steps)) {
            lf->measuring      = true;
            lf->phase_start_ms = now_ms;
            lf->sum_a          = 0.0;
            lf->samples        = 0;
        }
        return lf->cmd_us;
    }

    lf->sum_a += (double)current_a;
    ++lf->samples;

    if (mstime_elapsed(now_ms, lf->phase_start_ms, lf->cfg.measure_ms)
        && lf->samples > 0) {
        const float avg = (float)(lf->sum_a / (double)lf->samples);
        judge(lf, avg);
        lf->measuring      = false;
        lf->phase_start_ms = now_ms;
    }
    return lf->cmd_us;
}

void servo_limit_resume(servo_limit_t *lf, uint32_t now_ms)
{
    if (lf == NULL || lf->state != SERVO_LIMIT_RUNNING) {
        return;
    }
    lf->started        = true;
    lf->measuring      = false;
    lf->phase_start_ms = now_ms;
    lf->settle_steps   = 1u;     /* the way there is behind it */
    /* The pause fed no reading: an elevated stretch before it is over, and
     * the caller's own guard watched the current meanwhile. */
    lf->elevated       = false;
}

float servo_limit_progress(const servo_limit_t *lf)
{
    if (lf == NULL) {
        return 0.0f;
    }
    if (lf->state != SERVO_LIMIT_RUNNING) {
        return 1.0f;
    }
    if (lf->cfg.max_travel_us == 0) {
        return 0.0f;
    }
    int32_t gone = (int32_t)lf->cmd_us - (int32_t)lf->cfg.center_us;
    if (gone < 0) {
        gone = -gone;
    }
    const float p = (float)gone / (float)lf->cfg.max_travel_us;
    return p > 1.0f ? 1.0f : p;
}
