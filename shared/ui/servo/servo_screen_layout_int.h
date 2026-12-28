/**
 * @file
 * @brief The SERVO screen's layout: the cards, the output card's rows, LIVE's
 * readings, the panels over the left column, the pages of rows, the runs'
 * box and the faces.
 *
 * Coordinates are in px in the screen's body, 1024px wide under the band.
 * Nothing here reads the screen's state.  The dial's geometry is in
 * servo_screen_core_int.h, the run cards' in servo_workbench_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "gfx.h"
#include "prog5v_box.h"
#include "ui_footer.h"
#include "ui_layout.h"
#include "ui_slider.h"
#include "ui_theme.h"

#define W UI_PANEL_W /**< The panel's width, px: the screen's own. */
#define H UI_BODY_H  /**< The body's height under the band, px. */

#define PAD    UI_MARGIN /**< The screen's outer margin, px. */
/**
 * @brief The left card's width, px: the page area where the dial, TEST's
 *        and LIMIT RUN's run card, RUDDER's readout and a run's settings
 *        are, and the panels and the programmers' sessions over them.
 */
#define LCARD_W 620
#define RCARD_X (PAD + LCARD_W + 8) /**< The output card's left edge, px. */
#define RCARD_W (W - RCARD_X - PAD) /**< The output card's width: 380px. */
/**
 * @brief The lowest row a control that stops what the bench drives may
 *        reach, in the screen's coordinates: 4px above the alert band.
 */
#define STOP_FLOOR (UI_ALERT_Y - UI_BAND_H - 4)
/**
 * @brief The lowest row the cards reach: 8px over the footer
 *        (ui_footer.h), body y 436.  The footer holds the function's name
 *        and port line, ARM / DISARM and SETTINGS at body y 444 to 492.
 */
#define CARD_FLOOR UI_FOOTER_FLOOR
/** @brief The left card's top, px: the body's margin, level with the
 *         PORT button. */
#define SV_PAGE_Y  PAD
#define CARD_Y  SV_PAGE_Y  /**< The left card's top, px: SV_PAGE_Y. */
#define CARD_H  (CARD_FLOOR - CARD_Y) /**< The left card's height: 428px. */
/**
 * @brief The PORT button over the output card (screen 636, 68, 380, 48):
 *        PORT and the target the tester drives; a tap opens the choice of
 *        OUTPUTS and the programming ports.
 */
#define PORT_X  636
#define PORT_Y  CARD_Y              /**< Its top, px: body 8. */
#define PORT_W  380                 /**< Its width, px. */
#define PORT_H  UI_TAP_MIN          /**< Its height, px: 48. */
/** @brief The output card's top: 6px under the PORT button. */
#define RCARD_Y (PORT_Y + PORT_H + 6)
#define RCARD_H (CARD_FLOOR - RCARD_Y) /**< The output card's height, px. */
_Static_assert(PORT_X == RCARD_X && PORT_W == RCARD_W,
               "the PORT button spans the output card");

/**
 * @brief The faces of the 1024 x 600 type scale this screen draws in.
 *
 * SV_FONT_LABEL (10 x 20) for every label, button, row and value;
 * SV_FONT_BODY (12 x 24) for prose read at a distance: the warnings and
 * their lines; SV_FONT_HEAD (20 x 36) for a warning's title and the
 * question's values; SV_FONT_NUM (32 x 44, digits, sign, point and space
 * only) for LIVE's three readings.
 */
#define SV_FONT_LABEL (&gfx_font_10x20)
#define SV_FONT_BODY  UI_FONT_BODY  /**< 12 x 24: warnings, run results. */
#define SV_FONT_HEAD  (&gfx_font_20x36) /**< 20 x 36: a warning's title. */
#define SV_FONT_NUM   (&gfx_font_num_32x44) /**< 32 x 44: LIVE's readings. */
#define SV_CELL       10 /**< SV_FONT_LABEL's cell width, px. */

/*
 * The output card, top to bottom: the servo rail's live power and its
 * plot, SPEED, the type and frame rate in force, and CENTER / SWEEP /
 * RELEASE.  Every row tapped is
 * UI_TAP_MIN or taller.  No function screen draws it: LIVE, SWEEP and
 * RUDDER show READY rows in its place with a SET row, its plot, SPEED,
 * the type pill and their buttons under them (servo_drive_ready.c), RUDDER
 * AUTO, TEST, LIMIT RUN, KST and HITEC their READY card (servo_ready.c,
 * servo_prog_ready.c).  TEST draws the plot on its left card.  The macros
 * below keep the widths and the heights the cards still share.
 */
#define RC_X      (RCARD_X + 12) /**< The output card's inner column, px. */
#define RC_W      (RCARD_W - 24) /**< Its width: 356px. */
/** @brief The line over the plot: the meter's name and three readings. */
#define PWR_TXT_Y (RCARD_Y + 10)
/**
 * @brief The meter's name before the readings (k_line_w): 90px for PD
 *        MINI, 134px for "INA 0x41 CH2", 12 cells of 10px and a gap.
 */
#define PWR_LAB_W     90
#define PWR_LAB_W_INA 134 /**< The same beside an INA3221 channel's name. */
#define PWR_Y     (PWR_TXT_Y + 24) /**< The power plot's top, px. */
#define PWR_H     70               /**< The power plot's height, px. */
/** @brief The PROG 5V box in the plot's place on a board that switches
 *         the ports' 5V (prog5v_box.h); the 20px under it hold the
 *         SIMULATED pill when the panel's model stands in for the PD mini. */
#define P5_Y      (PWR_Y + 2)
_Static_assert(P5_Y + PROG5V_BOX_H + 20 <= PWR_Y + PWR_H,
               "the PROG 5V box and the pill fit the plot's place");
_Static_assert(RC_W >= PROG5V_BOX_MIN_W, "the PROG 5V box fits the card");
/** @brief SPEED's label row, px: UI_TAP_MIN + 18px under the plot. */
#define SPEED_Y   (PWR_Y + PWR_H + UI_TAP_MIN + 18)
#define SLIDER_Y  (SPEED_Y + 24)       /**< SPEED's track, px. */
#define SLIDER_H  40                   /**< SPEED's track's height, px. */
/**
 * @brief The type pill, the profile in force, clear of SPEED's thumb and
 *        its shadow, which paint UI_SLIDER_OVERHANG + 2px below the track.
 */
#define TAG_Y     (SLIDER_Y + SLIDER_H + UI_SLIDER_OVERHANG + 9)
#define TAG_H     44             /**< The type pill's height, px. */
#define BTN_Y     (TAG_Y + TAG_H + 12) /**< CENTER, SWEEP, RELEASE. */
#define BTN_H     UI_TAP_MIN           /**< Their height, px. */
#define BTN_GAP   8                    /**< Between two of them, px. */
/** @brief ARM and DISARM: the footer's middle slot, 328 x 48px. */
#define ARM_Y     UI_FOOTER_Y
#define ARM_H     UI_FOOTER_H          /**< ARM's height, px: 7.2mm. */
_Static_assert(ARM_Y + ARM_H <= STOP_FLOOR,
               "DISARM ends above the alert band");
_Static_assert(BTN_Y + BTN_H + 8 <= CARD_FLOOR,
               "CENTER, SWEEP and RELEASE end inside the output card");

/*
 * LIVE's card: the horn's angle in the bench's numerals top left, ARM
 * FIRST under it, the dial in the middle and, along the bottom, the three
 * readings in SV_FONT_NUM, each in a column of its own across the card's
 * 596px.  MEASURED's is the widest: -180.0 is 6 cells of 32px, 192px, and
 * 24px stay clear before CURRENT's numerals.
 */
#define READ_W0    192 /**< COMMANDED's column, px: SOLL-PULSBREITE and us. */
#define READ_W1    216 /**< MEASURED's column, px. */
/** @brief CURRENT's column, px: the rest of the card, 188px. */
#define READ_W2    (LCARD_W - 24 - READ_W0 - READ_W1)
/** @brief Reading @p k's column width, px (0 COMMANDED, 1 MEASURED,
 *         2 CURRENT). */
#define READ_W(k)  ((k) == 0 ? READ_W0 : (k) == 1 ? READ_W1 : READ_W2)
/** @brief Reading @p k's column (0 COMMANDED, 1 MEASURED, 2 CURRENT). */
#define READ_X(k)  (PAD + 12 + ((k) > 0 ? READ_W0 : 0) \
                    + ((k) > 1 ? READ_W1 : 0))
_Static_assert(6 * 32 + 24 <= READ_W1,
               "-180.0 in SV_FONT_NUM ends 24px before CURRENT");
#define READ_NUM_H 44                    /**< A reading's numerals, px. */
/** @brief Their top, px: they end 8px over the card's floor, 16px over
 *         the footer. */
#define READ_NUM_Y (CARD_FLOOR - 8 - READ_NUM_H)
#define READ_LBL_Y (READ_NUM_Y - 26)     /**< The label and unit row. */
#define SEG_X      (PAD + 16)            /**< The horn's angle, top left. */
#define SEG_Y      (CARD_Y + 14)         /**< Its top, px. */
#define ARM_NOTE_Y (CARD_Y + 58)         /**< ARM FIRST under it, px. */

/*
 * The panels: the keypad, keyboard, list, warnings, question and the servo
 * programmer cover the whole left column down to the card's floor.  The
 * output card -- CENTER, RELEASE and the readings -- and the footer's ARM
 * stay where they are and work.
 */
#define OV_X      PAD             /**< The left column's panels, px. */
#define OV_Y      PAD             /**< Their top, px. */
#define OV_W      LCARD_W         /**< Their width, px. */
#define OV_H      (CARD_FLOOR - OV_Y) /**< Their height, px: to the floor. */
/*
 * The pages of rows, in the page area: a run's settings, one level down
 * from its card on TEST or LIMIT RUN, and KST's EXPERT MODE, under the
 * page's name: three columns, each row its label over its value, so the
 * automatic test's 15 rows fit in 5 rows of UI_TAP_MIN.
 */
#define OV_ROW_H  UI_TAP_MIN      /**< A row's value's height, px. */
#define OV_COL_W  ((OV_W - 30) / 2) /**< A column of the choice list: 295px. */
#define NOTE_PITCH 21             /**< A note's line pitch, px. */
#define RL_ROW0   (CARD_Y + 56)   /**< A run's first row, px. */
#define RL_PITCH  70              /**< From row to row: label and value. */
#define RL_LBL_H  21              /**< A run's row's label over its value. */
#define RL_COL_W  ((OV_W - 40) / 3) /**< A column of a run's: 193px. */
#define RL_ROWS   5               /**< The rows a column holds. */
/** @brief A run's note under its rows: the automatic test's stall note,
 *         4px under the last value. */
#define RL_NOTE_Y (RL_ROW0 + RL_ROWS * RL_PITCH + 2)
_Static_assert(RL_NOTE_Y + 20 <= CARD_FLOOR,
               "a run's note ends above the footer");

/* --- the rectangles on it ------------------------------------------------ */

/**
 * @brief The panel's rectangle over the left column.
 *
 * @return the rectangle
 */
static inline gfx_rect_t overlay_area(void)
{
    return (gfx_rect_t){ OV_X, OV_Y, OV_W, OV_H };
}

/** @brief The bottom row of a warning or the question: its buttons' top,
 *         so they end 8px inside the left column, over the footer. */
#define WARN_BTN_Y (CARD_FLOOR - 8 - 56)

/**
 * @brief HOLD TO APPLY, or APPLY, bottom left of a warning or the question.
 * @return the button, 240 x 56px
 */
static inline gfx_rect_t warn_apply_rect(void)
{
    return (gfx_rect_t){ (int16_t)(OV_X + 20), WARN_BTN_Y, 240, 56 };
}

/**
 * @brief The run's box on LIVE's card, left, under the horn's angle and
 *        ARM FIRST: four lines of BOX_CELLS cells of SV_FONT_LABEL,
 *        BOX_PITCH px apart, over its one button, STOP TEST while it runs,
 *        CLOSE after.  Its right edge stays 36px left of the shaft, so the
 *        horn, its boss and its rings show at every angle while the box is
 *        up; it covers the case's left half.
 */
#define BOX_W     346
#define BOX_CELLS ((BOX_W - 20) / SV_CELL) /**< A line of the box: 32. */
#define BOX_PITCH 24                       /**< Its line pitch, px. */
#define BOX_BTN_DY 112                     /**< Its button's top, in it. */

/** @brief The run's box on TEST, under the caps button, in the screen's
 *         coordinates. */
#define BOX_Y_TEST (CARD_Y + 196)
#define BOX_H      (BOX_BTN_DY + UI_TAP_MIN + 10) /**< Its height: 170px. */
_Static_assert(BOX_Y_TEST + BOX_H <= CARD_FLOOR,
               "the run's box ends above the footer");

/** @brief The run's box. @return the box, in the screen's coordinates */
static inline gfx_rect_t test_box_rect(void)
{
    return (gfx_rect_t){ PAD + 10, (int16_t)BOX_Y_TEST, BOX_W, BOX_H };
}

/** @brief The box's button. @return STOP TEST or CLOSE, 150 x 48px */
static inline gfx_rect_t test_btn_rect(void)
{
    const gfx_rect_t b = test_box_rect();
    return (gfx_rect_t){ (int16_t)(b.x + 10), (int16_t)(b.y + BOX_BTN_DY),
                         150, UI_TAP_MIN };
}

/** @brief The PORT button. @return its rectangle, in the body */
static inline gfx_rect_t port_rect(void)
{
    return (gfx_rect_t){ PORT_X, PORT_Y, PORT_W, PORT_H };
}
