/**
 * @file servo_run_rig.h
 * @brief A caller of servo_run.h without a SERVO screen, for its suites:
 *        a screen whose frame ticks its own hold and servo_run_tick() and
 *        that draws nothing and takes no touch.  A suite's rig ticks it as
 *        its screen, `scr = &hl_screen`.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "greatest.h"
#include "servo_run.h"
#include "servo_run_probe.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief The caller's hold button. */
static ui_hold_t hl_hold;
/** @brief What the last completed hold's start said; -1 none completed. */
static int hl_got;
/** @brief The caller stands still: no servo_run_tick(). */
static bool hl_asleep;

/** @brief The caller's frame.  @param dt_s its time, s */
static inline void hl_tick(float dt_s)
{
    if (hl_asleep) {
        return;
    }
    if (ui_hold_tick(&hl_hold, dt_s)) {
        hl_got = (int)servo_run_start(&hl_hold);
    }
    servo_run_tick(dt_s);
}

/** @brief The caller's screen. */
static const ui_screen_t hl_screen = { .title = "CALLER", .tick = hl_tick };

/** @brief A caller with nothing pressed and no start asked. */
static inline void hl_fresh(void)
{
    memset(&hl_hold, 0, sizeof(hl_hold));
    hl_got = -1;
    hl_asleep = false;
}

/** @brief The finger on the button.  @param hv it stands on the HV
 *         warning */
static inline void hl_press(bool hv)
{
    hl_got = -1;
    servo_run_press(&hl_hold, TX_HOLD_HINT_TEST, hv);
}

/** @brief The finger off it. */
static inline void hl_lift(void)
{
    ui_hold_reset(&hl_hold);
}

/** @brief Where the run stands. */
static inline servo_run_state_t hl_state(void)
{
    servo_run_status_t st;
    servo_run_status(&st);
    return st.state;
}

/** @brief The step under way by name.  @param b where it goes
 *  @param n its size */
static inline void hl_phase(char *b, size_t n)
{
    servo_run_status_t st;
    servo_run_status(&st);
    snprintf(b, n, "%s", st.phase);
}

/** @brief How many reasons refuse the hold; the first one printed when
 *         @p say. */
static inline int hl_refusals(bool say)
{
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    CHECK(n <= SERVO_RUN_WHY_MAX);
    int bad = 0;
    for (size_t i = 0; i < n; ++i) {
        CHECK(w[i].why != NULL && w[i].why[0] != '\0');
        CHECK(w[i].part != NULL);
        if (!w[i].by_start && !w[i].warn) {
            if (say) {
                printf("refused: %s: %s\n", w[i].part, w[i].why);
            }
            ++bad;
        }
    }
    return bad;
}

/** @brief Whether @p why is on the list. */
static inline bool hl_lists(const char *why)
{
    servo_run_why_t w[SERVO_RUN_WHY_MAX];
    const size_t n = servo_run_blocked(w, SERVO_RUN_WHY_MAX);
    for (size_t i = 0; i < n; ++i) {
        if (strcmp(w[i].why, why) == 0) {
            return true;
        }
    }
    return false;
}
