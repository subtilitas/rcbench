/**
 * @file
 * @brief A workbench's task strip: one device, its tasks as tabs under the
 *        band.
 *
 * A workbench is a home tile that drives an output (SERVO today; MOTOR &
 * ESC and SUPPLY reuse it).  Its tasks are LIVE, TEST, PROGRAM, RUDDER and
 * SETTINGS, always in that order; a task the device lacks is not drawn.
 * RUDDER is SERVO's alone.
 * The strip is the existing ui_tabs control, one row across the screen's
 * full width, so the output card on the right stays where it is on every
 * task.
 *
 * Rules the strip carries:
 *   - A tile opens LIVE (ui_wb_strip_open()).
 *   - A tab switch is no navigation level: the home tag never climbs from
 *     one task to another, and the screen keeps each task's own scroll and
 *     selection for the session.
 *   - Leaving the screen is the screen's: a workbench switches to SAFE in
 *     its leave(), whichever task is shown.
 *
 * Pure layout and touch logic over ui_tabs; no state outside the struct.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"
#include "ui_tabs.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A workbench's tasks, in the order the strip draws them. */
typedef enum {
    UI_WB_LIVE = 0, /**< LIVE: the output's controls and readings; every
                         strip has it and a tile opens it */
    UI_WB_TEST,     /**< TEST: the automatic tests, SERVO's */
    UI_WB_PROGRAM,  /**< PROGRAM: the device's programmers (prog_registry.h) */
    UI_WB_RUDDER,   /**< a control surface's deflection: SERVO's */
    UI_WB_SETTINGS, /**< SETTINGS: the device's settings; SUPPLY reports it
                         while the list its footer opens is shown */
    UI_WB_TASKS     /**< the number of tasks */
} ui_wb_task_t;

/**
 * @brief The task's bit in the mask ui_wb_strip_init() takes.
 * @param task a ui_wb_task_t
 * @return the bit
 */
#define UI_WB_HAS(task) (1u << (unsigned)(task))

/*
 * Geometry in the screen's own coordinates (the body under the band).  A
 * tab is 112px: PROGRAMMIEREN, the longest label, is 13 cells of 8px.
 * Four tabs take 460px, which the 488px page area of a workbench holds;
 * SERVO lays its five out at its own sizes (servo_screen_layout_int.h).
 * The page area and the output card start at UI_WB_PAGE_Y.
 */
#define UI_WB_STRIP_X 9  /**< the strip's left edge, px */
#define UI_WB_STRIP_Y 6  /**< the strip's top, px */
#define UI_WB_STRIP_H 24  /**< the strip's height, px */
#define UI_WB_TAB_W   112  /**< a tab's width, px */
#define UI_WB_TAB_GAP 4  /**< the gap between tabs, px */
#define UI_WB_PAGE_Y  38  /**< the page area's top, px */

/** @brief The task strip of a workbench screen. */
typedef struct {
    ui_tabs_t tabs;  /**< the tabs */
    /** @brief The ui_wb_task_t each tab shows, by tab index from the left. */
    uint8_t   task[UI_WB_TASKS];
} ui_wb_strip_t;

/**
 * @brief The strip for the tasks in @p tasks (UI_WB_HAS() bits), from (@p x,
 * @p y), LIVE selected.  LIVE is always there: a mask without it gets it.
 * Bits above UI_WB_SETTINGS are ignored.
 *
 * @param w the strip
 * @param tasks the tasks, UI_WB_HAS() bits
 * @param x the strip's left edge, px
 * @param y its top, px
 */
void ui_wb_strip_init(ui_wb_strip_t *w, unsigned tasks, int16_t x, int16_t y);

/**
 * @brief The task shown now.
 *
 * @param w the strip
 * @return the task
 */
ui_wb_task_t ui_wb_strip_task(const ui_wb_strip_t *w);

/**
 * @brief Whether the strip has @p task.
 *
 * @param w the strip
 * @param task the task
 * @return true when it has it
 */
bool ui_wb_strip_has(const ui_wb_strip_t *w, ui_wb_task_t task);

/**
 * @brief Show @p task.  Returns whether the task shown changed; a task the strip
 * lacks changes nothing and returns false.  A press under way is dropped.
 *
 * @param w the strip
 * @param task the task
 * @return true when the task shown changed
 */
bool ui_wb_strip_select(ui_wb_strip_t *w, ui_wb_task_t task);

/**
 * @brief What a tile does: LIVE, and no press under way.
 *
 * @param w the strip
 */
void ui_wb_strip_open(ui_wb_strip_t *w);

/**
 * @brief A touch event.  Returns true when it switched the task: the release of a
 * press that began on another tab, as a tap (touch_event_is_tap_up()), on
 * the same tab.
 *
 * @param w the strip
 * @param evt the touch event
 * @return true when it switched the task
 */
bool ui_wb_strip_event(ui_wb_strip_t *w, const touch_event_t *evt);

/**
 * @brief Whether a press on a tab is under way (the strip owns that contact).
 *
 * @param w the strip
 * @return true while one is
 */
bool ui_wb_strip_pressed(const ui_wb_strip_t *w);

/**
 * @brief Drop a press under way (ui_tabs_cancel()).
 *
 * @param w the strip
 */
void ui_wb_strip_cancel(ui_wb_strip_t *w);

/**
 * @brief The strip's row.
 * @param w the strip
 * @return the tabs, without the trough's 3px around them
 */
gfx_rect_t ui_wb_strip_rect(const ui_wb_strip_t *w);

/**
 * @brief The tab of @p task, or an empty rectangle when the strip lacks it.
 *
 * @param w the strip
 * @param task the task
 * @return the rectangle
 */
gfx_rect_t ui_wb_strip_tab_rect(const ui_wb_strip_t *w, ui_wb_task_t task);

/**
 * @brief Draw the strip's tabs.
 * @param w the strip; NULL or no tab draws nothing
 * @param c the canvas
 */
void ui_wb_strip_render(const ui_wb_strip_t *w, gfx_canvas_t *c);

#ifdef __cplusplus
}
#endif
