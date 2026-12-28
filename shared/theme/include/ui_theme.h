/**
 * @file
 * @brief The visual language of the bench, resolved at runtime.
 *
 * Two palettes, dark and light.  In the dark palette the background is
 * near-black so the four telemetry colours run at full chroma.  The light one
 * is for sunshine: light reflected by the glass takes contrast away, so its
 * words, signs and fills are dark on near-white surfaces.
 * tools/check_palette.py holds the contrast of the pairs the screens draw.
 *
 * Colours are an array lookup rather than compile-time constants, because
 * theme, brightness and contrast are settings.  Brightness and contrast are
 * applied to the 8-bit palette before packing to RGB565 (16-bit red, green,
 * blue), so they do not quantise the way scaling packed colours would.
 *
 * No ESP-IDF (Espressif Internet-of-Things Development Framework): the whole
 * UI (user interface) renders on the host.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdint.h>

#include "gfx.h"
#include "ui_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The roles a color has in a palette. */
typedef enum {
    UI_C_BG = 0,     /**< the page's background */
    UI_C_PANEL,      /**< a card's and a panel's surface */
    UI_C_PANEL_HI,   /**< a raised surface: a key, a row while it is pressed */
    UI_C_PANEL_SUNK, /**< a sunk surface: a value field, an inset */
    UI_C_EDGE,       /**< an edge */
    UI_C_EDGE_HI,    /**< a raised edge */
    UI_C_GRID,       /**< a grid line */
    UI_C_GRID_STRONG, /**< a major grid line, such as a zero line */
    UI_C_TEXT,       /**< the text */
    UI_C_TEXT_DIM,   /**< dimmed text: a label, a hint */
    UI_C_TEXT_FAINT, /**< a note: a footnote, a peak, a scale.  A fact, so it
                          reads as well as a label */
    UI_C_TEXT_OFF,   /**< the label of a key that takes no press; never a
                          fact */
    UI_C_TEXT_ON_FILL, /**< ink on a coloured fill: near-black in the dark
                            theme, white in the light one (ui_fill_ink()) */
    UI_C_ACCENT,     /**< the accent: what is chosen or set */
    UI_C_OK,         /**< a word, a sign and a fill: met, good; on a key, a
                          press that switches on or drives */
    UI_C_WARN,       /**< a word, a sign and an edge: look here, waiting */
    UI_C_WARN_FILL,  /**< an amber fill.  Its ink is dark in both themes: the
                          dark amber white ink needs is brown */
    UI_C_DANGER,     /**< a word, a sign and an edge: an output is on, a
                          fault */
    UI_C_DANGER_FILL, /**< a red fill: STOP, OUTPUT OFF, a fault's band */
    UI_C_VOLT,       /**< volts, on every screen of the panel, the dials and
                          the nodes */
    UI_C_CURR,       /**< amperes */
    UI_C_POWER,      /**< watts */
    UI_C_RPM,        /**< revolutions per minute */
    UI_C_TEMP,       /**< a temperature.  A pulse, a target and a
                          throttle are UI_C_ACCENT */
    UI_C_MEASURED,   /**< a measured position beside its command, which is
                          UI_C_ACCENT: the angle beside the pulse */
    UI_C_FILE_1,     /**< the first of the files LOGS compares */
    UI_C_FILE_2,     /**< the second */
    UI_C_FILE_3,     /**< the third */
    UI_C_FILE_4,     /**< the fourth */
    UI_C_LILAC,      /**< a series of no quantity */
    UI_C_TEAL,       /**< a second series of no quantity */
    UI_C_BEVEL_LIT,  /**< a raised face's lit top and left edge: lighter
                          than UI_C_PANEL_HI in both themes */
    UI_C_BEVEL_DARK, /**< a raised face's bottom edge: darker than
                          UI_C_PANEL_HI in both themes */
    UI_C_COUNT
} ui_color_id_t;

/** @brief The themes a palette comes in. */
typedef enum {
    UI_THEME_DARK = 0, /**< light text on a dark page */
    UI_THEME_LIGHT,    /**< dark text on a light page */
    UI_THEME_COUNT
} ui_theme_id_t;

/** @brief The live palette, indexed by ui_color_id_t; the setters recompute it. */
extern gfx_color_t g_ui_palette[UI_C_COUNT];

/**
 * @brief Gives a role's color in the live palette.
 *
 * @param id the role
 * @return the color
 */
static inline gfx_color_t ui_theme_color(ui_color_id_t id)
{
    return (id >= 0 && id < UI_C_COUNT) ? g_ui_palette[id] : 0;
}

/**
 * @brief Recompute the palette.  Call ui_router_invalidate() after.
 *
 * @param theme the theme
 */
void ui_theme_set(ui_theme_id_t theme);
/**
 * @brief Scales the whole palette.
 * @param percent the brightness, 20..100%
 */
void ui_theme_set_brightness(int percent);
/**
 * @brief Pushes colours away from mid-grey, or pulls them toward it.
 * @param percent the contrast, 60..140%
 */
void ui_theme_set_contrast(int percent);

/** @brief The palette in force. @return the theme */
ui_theme_id_t ui_theme_get(void);

/**
 * @brief Whether the light theme is in force.
 * @return true for UI_THEME_LIGHT
 */
bool ui_theme_light(void);
/** @brief The brightness in force. @return 20 to 100, % */
int ui_theme_brightness(void);
/** @brief The contrast in force. @return 60 to 140, % */
int ui_theme_contrast(void);

/**
 * @brief A role's colour in a palette as defined, before brightness and
 *        contrast: for a page drawn elsewhere, such as the Wi-Fi page.
 * @param theme  the palette
 * @param id     the role
 * @return 0xRRGGBB; 0 for a theme or a role out of range
 */
uint32_t ui_theme_rgb24(ui_theme_id_t theme, ui_color_id_t id);

/* ---------------------------------------------------------------- surfaces */

#define UI_BG            ui_theme_color(UI_C_BG)  /**< the page's background */
#define UI_PANEL         ui_theme_color(UI_C_PANEL)  /**< a card's and a panel's surface */
#define UI_PANEL_HI      ui_theme_color(UI_C_PANEL_HI)  /**< a raised surface */
#define UI_PANEL_SUNK    ui_theme_color(UI_C_PANEL_SUNK)  /**< a sunk surface */
#define UI_EDGE          ui_theme_color(UI_C_EDGE)  /**< an edge */
#define UI_EDGE_HI       ui_theme_color(UI_C_EDGE_HI)  /**< a raised edge */
#define UI_GRID          ui_theme_color(UI_C_GRID)  /**< a grid line */
#define UI_GRID_STRONG   ui_theme_color(UI_C_GRID_STRONG)  /**< a major grid line */

/* -------------------------------------------------------------------- text */

#define UI_TEXT          ui_theme_color(UI_C_TEXT)  /**< the text */
#define UI_TEXT_DIM      ui_theme_color(UI_C_TEXT_DIM)  /**< dimmed text */
#define UI_TEXT_FAINT    ui_theme_color(UI_C_TEXT_FAINT)  /**< a note */
#define UI_TEXT_OFF      ui_theme_color(UI_C_TEXT_OFF)  /**< the label of a key that takes no press */
#define UI_TEXT_ON_FILL  ui_theme_color(UI_C_TEXT_ON_FILL)  /**< ink on a coloured fill */

/* ------------------------------------------------------------------ accent */

#define UI_ACCENT        ui_theme_color(UI_C_ACCENT)  /**< the accent */
#define UI_OK            ui_theme_color(UI_C_OK)  /**< the OK state */
#define UI_WARN          ui_theme_color(UI_C_WARN)  /**< an amber word, sign or edge */
#define UI_WARN_FILL     ui_theme_color(UI_C_WARN_FILL)  /**< an amber fill */
#define UI_DANGER        ui_theme_color(UI_C_DANGER)  /**< a red word, sign or edge */
#define UI_DANGER_FILL   ui_theme_color(UI_C_DANGER_FILL)  /**< a red fill */

/* ------------------------------------------------------- telemetry series */

#define UI_VOLT          ui_theme_color(UI_C_VOLT)  /**< the voltage series */
#define UI_CURR          ui_theme_color(UI_C_CURR)  /**< the current series */
#define UI_POWER         ui_theme_color(UI_C_POWER)  /**< the power series */
#define UI_RPM           ui_theme_color(UI_C_RPM)  /**< the speed series */
#define UI_TEMP          ui_theme_color(UI_C_TEMP)  /**< a temperature */
#define UI_MEASURED      ui_theme_color(UI_C_MEASURED)  /**< a measured position */
#define UI_LILAC         ui_theme_color(UI_C_LILAC)  /**< a series of no quantity */
#define UI_TEAL          ui_theme_color(UI_C_TEAL)  /**< a second one */

/* ----------------------------------------------------------------- metrics */

/** @brief A card's or a button's cut corner: 10px. */
#define UI_CHAMFER       10
/** @brief A chip's or a small control's cut corner: 5px. */
#define UI_CHAMFER_SM    5

/*
 * Corner radii (UI_R_CARD, UI_R_CTL, UI_R_CHIP, in ui_layout.h) are one scale
 * for the whole interface, so a card, a button and a track read as the same
 * material.  UI_CHAMFER is the 45-degree cut ui_panel and the home tag use.
 */

/**
 * @brief The bench's numeral style, in one place: the four readings and the throttle
 * share it.  Thickness is an eighth of the height; a fatter segment makes the
 * horizontals, which only span the gap between the two verticals, shorter
 * than they are thick.  The slant of 3px is the lean of a panel meter.
 *
 * @return the style
 */
static inline gfx_seg_style_t ui_seg_hero(void)
{
    gfx_seg_style_t st = { .digit_w = 22, .digit_h = 32, .thickness = 4,
                           .gap = 5, .slant = 3, .ghost = true };
    return st;
}

/* Fonts by role rather than by size, so a face can be swapped in one place. */
#define UI_FONT_LABEL    (&gfx_font_8x16)  /**< the face of labels, buttons and rows: 8 x 16 */
#define UI_FONT_HEAD     (&gfx_font_16x28)  /**< the face of headings: 16 x 28 */
#define UI_FONT_NUM      (&gfx_font_num_24x30)  /**< the face of numbers: 24 x 30 */

/*
 * Roles of the faces of the 1024 x 600 type scale.  LABEL, HEAD and NUM
 * above are the faces the screens are laid out in, 8px cells.  The band,
 * the home tag, the help bubbles and the alert band draw with the scale's
 * faces: UI_FONT_BAND and UI_FONT_TAG.
 */
/** @brief The band's chip labels, the help bubbles' text and the alert
 *  band's text: 10 x 20. */
#define UI_FONT_BAND     (&gfx_font_10x20)
/** @brief The home tag and the wordmark: 20 x 36. */
#define UI_FONT_TAG      (&gfx_font_20x36)
/** @brief The 8x16 face for data columns: log table, analyser values, pad
 *  numbers. */
#define UI_FONT_FINE     (&gfx_font_8x16)
/** @brief The 12x24 face for prose: help text, warnings, questions, run
 *  results. */
#define UI_FONT_BODY     (&gfx_font_12x24)

#ifdef __cplusplus
}
#endif
