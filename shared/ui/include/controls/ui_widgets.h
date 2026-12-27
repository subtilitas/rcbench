/**
 * @file
 * @brief Stateless drawing helpers shared by every screen.
 *
 * Every call takes explicit geometry and draws immediately.  There is no
 * retained widget tree: on this hardware the cost is in touching framebuffer
 * pixels, and a retained tree touches them more often.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "gfx.h"
#include "ui_shapes.h"
#include "ui_icons.h"
#include "touch_types.h"
#include "ui_theme.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Panel with a chamfered top-left / bottom-right, 1px edge, optional
 *   title.
 *
 * @param c the canvas to draw on
 * @param r the panel's rectangle
 * @param title the title; NULL for none
 * @param accent the edge's and the title's color
 */
void ui_panel(gfx_canvas_t *c, gfx_rect_t r, const char *title,
              gfx_color_t accent);

/**
 * @brief The title strip a panel draws for itself; exposed for custom
 *   headers.
 *
 * @param c the canvas to draw on
 * @param r the strip's rectangle
 * @param title the title
 * @param accent the strip's color
 */
void ui_panel_header(gfx_canvas_t *c, gfx_rect_t r, const char *title,
                     gfx_color_t accent);

/**
 * @brief Filled rounded button, its label in UI_FONT_LABEL.
 * @param c       Canvas.
 * @param r       The button.
 * @param label   Its label, centered, or NULL for none.
 * @param fill    Its colour while enabled.
 * @param pressed Lightens the fill.
 * @param enabled False draws it in ui_button_off_fill() with a dim edge and
 *                a faint label.
 */
void ui_button(gfx_canvas_t *c, gfx_rect_t r, const char *label,
               gfx_color_t fill, bool pressed, bool enabled);

/**
 * @brief A button drawn as an outline with its word: the OFF of one part of a
 *        group whose key for all of it is the full red one.
 * @param c       Canvas.
 * @param r       The button.
 * @param label   Its label, centered.
 * @param ink     The outline's and the label's colour while enabled.
 * @param pressed Lightens the ground.
 * @param enabled False dims it.
 * @param f       The label's face.
 */
void ui_button_outline(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                       gfx_color_t ink, bool pressed, bool enabled,
                       const gfx_font_t *f);

/**
 * @brief ui_button_font() with its label in @p ink: a neutral button whose
 *        label says what the press does, as NOT SAVED and DELETE in the
 *        danger colour.
 * @param c       Canvas.
 * @param r       The button.
 * @param label   Its label, centered, or NULL for none.
 * @param fill    Its colour while enabled.
 * @param ink     The label's colour while enabled; disabled it is faint.
 * @param pressed Lightens the fill.
 * @param enabled False dims it.
 * @param f       The label's face.
 */
void ui_button_ink(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                   gfx_color_t fill, gfx_color_t ink, bool pressed,
                   bool enabled, const gfx_font_t *f);

/**
 * @brief The fill of a button that takes no press: the theme's ground
 *        (UI_BG), so with its faint label it reads dimmer than an enabled
 *        button in the dark theme and in the light one, and differs from
 *        every fill an enabled button takes (UI_PANEL, UI_PANEL_HI,
 *        UI_PANEL_SUNK, UI_EDGE_HI, an accent).
 * @return the colour
 */
gfx_color_t ui_button_off_fill(void);

/**
 * @brief Draw every button as one that takes no press, until switched off.
 *        The router's, round the drawing of a screen under
 *        ui_router_guard().
 * @param on True while the screen's buttons take no press.
 */
void ui_buttons_rest(bool on);

/**
 * @brief Whether ui_buttons_rest() is on: a button that draws its label
 *        itself draws it as one that takes no press.
 * @return true meanwhile
 */
bool ui_buttons_resting(void);

/**
 * @brief The rim of a key's body: in the light theme a hairline round a
 *        neutral one, else a light line under the top edge.
 * @param c    the canvas
 * @param r    the key
 * @param fill its fill at rest, which says whether it is neutral
 * @param body the fill as drawn
 */
void ui_key_rim(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                gfx_color_t body);

/**
 * @brief ui_button() with its label in face @p f.
 * @param c       Canvas.
 * @param r       The button.
 * @param label   Its label, centered, or NULL for none.
 * @param fill    Its colour.
 * @param pressed Lightens the fill.
 * @param enabled False dims it.
 * @param f       The label's face.
 */
void ui_button_font(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                    gfx_color_t fill, bool pressed, bool enabled,
                    const gfx_font_t *f);

/** @brief The warning sign before a word, 16px, and the 6px after it. */
#define UI_WARN_SIGN_W 22

/**
 * @brief The warning sign: a triangle, 16 x 14px, with its "!".
 * @param c    the canvas
 * @param cx   its center, px
 * @param cy   its center, px
 * @param ink  the triangle's colour
 * @param mark the "!"'s colour: the ground's
 */
void ui_warn_sign(gfx_canvas_t *c, int cx, int cy, gfx_color_t ink,
                  gfx_color_t mark);

/**
 * @brief A value in force that can destroy what is connected, on a button
 *        that takes a press: a red outline, the warning sign and the value in
 *        red.  Full red stays for what makes something safe.
 * @param c       the canvas
 * @param r       the button
 * @param label   the value
 * @param pressed lightens the ground
 * @param enabled false dims it
 * @param f       the value's face
 */
void ui_button_danger(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                      bool pressed, bool enabled, const gfx_font_t *f);

/** @brief The bolt before a word, 10px, and the 6px after it. */
#define UI_BOLT_W 16

/**
 * @brief The bolt of an output that is on, 10 x 17px.
 * @param c   the canvas
 * @param cx  its center, px
 * @param cy  its center, px
 * @param ink its colour: UI_DANGER beside a word that says so
 */
void ui_bolt(gfx_canvas_t *c, int cx, int cy, gfx_color_t ink);

/**
 * @brief A word that says an output is on: the bolt and the word, red.
 *        Voltage or pulses that are really on, never a port that is only held.
 * @param c    the canvas
 * @param x    the bolt's left edge, px
 * @param y    the word's top, px
 * @param text the word
 * @param f    its face
 * @return the width drawn, px
 */
int ui_text_on(gfx_canvas_t *c, int x, int y, const char *text,
               const gfx_font_t *f);

/**
 * @brief ui_text_on() inside a box; without the bolt where both do not fit it.
 * @param c     the canvas
 * @param r     the box
 * @param text  the word
 * @param f     its face
 * @param align where it stands in the box; centered in its height
 */
void ui_text_on_in(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                   const gfx_font_t *f, gfx_align_t align);

/**
 * @brief The ink on a fill: of UI_C_TEXT and UI_C_TEXT_ON_FILL the one that
 *        reads on it, with the room's light on the glass counted.  At full
 *        BRIGHTNESS dark on colour in the dark theme, white on colour in the
 *        light one, and dark on amber in both; a dimmed fill can take the
 *        other one.
 *
 * @param fill the fill
 * @return the ink
 */
gfx_color_t ui_fill_ink(gfx_color_t fill);

/**
 * @brief The fill of a tag whose edge or word is in @p col: amber and red
 *        have a colour of their own for a fill, any other colour is both.
 *
 * @param col the colour of the word or the edge
 * @return the fill
 */
gfx_color_t ui_fill_of(gfx_color_t col);

/**
 * @brief A fill while a finger is on it: lighter in the dark theme, darker in
 *        the light one, away from its ink.
 *
 * @param fill the fill
 * @return the fill pressed
 */
gfx_color_t ui_press_fill(gfx_color_t fill);

/**
 * @brief Whether @p s in face @p f fits a box @p w x @p h px with @p pad px
 *        to spare at each side.
 *
 * The overlays pick the largest face of the type scale a label fits: a key
 * of the keypad or the keyboard over a narrow host card takes a smaller
 * face rather than overflow.
 * @param f   The face; NULL fits nothing.
 * @param s   The text; NULL is the empty text.
 * @param w   The box's width, in pixels.
 * @param h   The box's height, in pixels: at least the face's cell height.
 * @param pad The room to keep left and right of the text, in pixels.
 * @return True when the text's width plus 2 * @p pad is at most @p w and
 *         the face's height at most @p h.
 */
bool ui_text_fits(const gfx_font_t *f, const char *s, int w, int h, int pad);

/**
 * @brief The face for a button label: @p big when the label keeps @p pad px
 *        at each side of a @p w x @p h px key in it, else @p small.
 * @param label The label; NULL is the empty text.
 * @param w     The key's width, in pixels.
 * @param h     The key's height, in pixels.
 * @param pad   The room to keep left and right of the label, in pixels.
 * @param big   The face used when it fits.
 * @param small The face used when @p big leaves less than @p pad px.
 * @return @p big or @p small.
 */
const gfx_font_t *ui_button_face(const char *label, int w, int h, int pad,
                                 const gfx_font_t *big,
                                 const gfx_font_t *small);

/** @brief What a text begins with while its value is changed and not yet
 *         written: ui_text_star() and the keys draw it in cyan. */
#define UI_STAR "* "

/**
 * @brief A text, a UI_STAR before it in the accent.
 * @param c    the canvas
 * @param x    its left edge, px
 * @param y    its top, px
 * @param text the text
 * @param f    its face
 * @param ink  its colour; the star has its own
 * @return the width drawn, px
 */
int ui_text_star(gfx_canvas_t *c, int x, int y, const char *text,
                 const gfx_font_t *f, gfx_color_t ink);

/**
 * @brief ui_text_star() inside @p r, centered in its height.  A text that
 *        fills the box has the star without its blank; one wider than that
 *        stands as gfx_text_in() draws it.
 * @param c     the canvas
 * @param r     the box
 * @param text  the text
 * @param f     its face
 * @param ink   its colour; the star has its own
 * @param align where it stands across the box
 */
void ui_text_star_in(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                     const gfx_font_t *f, gfx_color_t ink, gfx_align_t align);

/**
 * @brief The face a key writes its word in: the 8 x 16 face grows to 10 x 20
 *        where the word keeps 6px at each side.
 * @param label The word; NULL is the empty text.
 * @param r     The key.
 * @param f     The face asked for.
 * @return @p f, or the 10 x 20 face in place of the 8 x 16
 */
const gfx_font_t *ui_key_text_face(const char *label, gfx_rect_t r,
                                   const gfx_font_t *f);

/**
 * @brief Where the key grid of the keypad and of the keyboard ends at the
 *        latest, in body coordinates: 4px above the alert band, y 492.
 *
 * An overlay paints its whole area; its keys end here when the area
 * reaches further, so an alert covers no key on any screen.
 */
#define UI_KEYS_FOOT (UI_ALERT_Y - UI_BAND_H - 4)

/**
 * @brief @p t broken at spaces into lines as wide as @p first, each drawn left
 * aligned in a box of @p first's size, @p pitch px under the one before.
 * A word wider than a line is cut where the line ends.  Draws when @p c is
 * not NULL and returns the number of lines either way, 0 for an empty
 * @p t, so a caller measures with the code that draws.
 *
 * @param c the canvas to draw on
 * @param first the first line's box, which every line takes the size of
 * @param pitch from line to line, px
 * @param t the text
 * @param f the face
 * @param col the text's color
 * @return the lines
 */
int ui_text_wrap(gfx_canvas_t *c, gfx_rect_t first, int pitch, const char *t,
                 const gfx_font_t *f, gfx_color_t col);

/**
 * @brief Where a tile places its parts and in which faces: one look per
 *        grid, the menu's and SETUP's.  Offsets are in pixels from the
 *        tile's top edge.
 */
typedef struct {
    int16_t icon_dy;          /**< the icon box's top                     */
    int16_t icon;             /**< the icon box's side                    */
    int16_t name_dy;          /**< the name's top                         */
    int16_t line_dy;          /**< the line's top                         */
    int16_t line_pitch;       /**< a broken line's second row below the
                               *   first; 0: no second row               */
    const gfx_font_t *name_f; /**< the name's face                        */
    const gfx_font_t *line_f; /**< the line's face                        */
} ui_tile_look_t;

/** @brief A tile's name and line keep this far from its sides, px. */
#define UI_TILE_PAD 8

/**
 * @brief A tile of a grid that opens what it names: the menu's, and
 *        SETUP's.
 *
 * A rounded surface, @p icon in a square box placed by @p look, centered in
 * x, the name under it in the text colour and the line under the name in
 * the dim one, both centered and clipped to the tile less UI_TILE_PAD px on
 * either side.  A line wider than that breaks at the last space that fits
 * onto a second row look->line_pitch px lower, where line_pitch is not 0
 * and that row ends inside the tile; a line with no such space or no such
 * row is clipped.
 *
 * @param c       Canvas.
 * @param r       The tile.
 * @param look    Where its parts go and their faces.
 * @param icon    Its icon, or NULL for none.
 * @param name    Its name, or NULL for none.
 * @param line    The line under the name, or NULL for none.
 * @param pressed Lightens the surface.
 */
void ui_tile(gfx_canvas_t *c, gfx_rect_t r, const ui_tile_look_t *look,
             ui_icon_fn icon, const char *name, const char *line,
             bool pressed);

/** @brief Small status pill: a filled dot, then a label UI_PILL_INSET px from
 *  the pill's left edge, the dot centered half that from it. */
#define UI_PILL_INSET 24
/** @brief A pill's dot colour for none: the fill stands where it would be,
 *         and the label keeps its place. */
#define UI_PILL_NO_DOT ((gfx_color_t)0)
/**
 * @brief A status pill in the label face, its label UI_PILL_INSET px in.
 * @param c     The canvas.
 * @param r     The pill.
 * @param label Its label; NULL draws the dot alone.
 * @param dot   The dot's colour, or UI_PILL_NO_DOT.
 * @param fill  The pill's fill.
 */
void ui_pill(gfx_canvas_t *c, gfx_rect_t r, const char *label,
             gfx_color_t dot, gfx_color_t fill);

/**
 * @brief ui_pill() with the label in face @p f, @p inset px from the left
 *        edge and centered in the pill's height.
 * @param c     Canvas.
 * @param r     The pill.
 * @param label Its label, or NULL for none.
 * @param dot   The dot's colour, or UI_PILL_NO_DOT.
 * @param fill  The pill's colour.
 * @param inset The label's start from the pill's left edge, in pixels; the
 *              dot is centered half that from it.
 * @param f     The label's face.
 */
void ui_pill_font(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                  gfx_color_t dot, gfx_color_t fill, int inset,
                  const gfx_font_t *f);

/**
 * @brief ui_pill_font() with the label in colour @p ink, for a fill the
 *        theme's text colour does not read on.
 * @param c     Canvas.
 * @param r     The pill.
 * @param label Its label, or NULL for none.
 * @param dot   The dot's colour, or UI_PILL_NO_DOT.
 * @param fill  The pill's colour.
 * @param ink   The label's colour.
 * @param inset The label's start from the pill's left edge, in pixels.
 * @param f     The label's face.
 */
void ui_pill_ink(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                 gfx_color_t dot, gfx_color_t fill, gfx_color_t ink,
                 int inset, const gfx_font_t *f);

/**
 * @brief Horizontal proportional bar, @p frac in 0..1, with an optional peak
 *   tick.
 *
 * @param c the canvas to draw on
 * @param r the bar's rectangle
 * @param frac the filled share, 0 to 1
 * @param peak_frac the peak tick's place, 0 to 1
 * @param color the fill's color
 */
void ui_bar(gfx_canvas_t *c, gfx_rect_t r, float frac, float peak_frac,
            gfx_color_t color);

/**
 * @brief Right-aligned numeric readout in the hero face, with a unit suffix.
 *
 * @param c the canvas to draw on
 * @param box the readout's box
 * @param number the number
 * @param unit the unit
 * @param color the number's color
 */
void ui_value(gfx_canvas_t *c, gfx_rect_t box, const char *number,
              const char *unit, gfx_color_t color);

/**
 * @brief Format @p value with @p decimals decimal places (0 to 3); a non-finite
 *  value prints as "--".
 *
 * @param out receives the text
 * @param n its size, bytes
 * @param value the value
 * @param decimals the decimal places, 0 to 3
 */
void ui_fmt(char *out, size_t n, float value, int decimals);

/**
 * @brief Run clock as H:MM:SS, or MM:SS below an hour.
 *
 * Shared so every screen prints the same number the same way.
 *
 * @param out receives the text
 * @param n its size, bytes
 * @param seconds the time, s
 */
void ui_clock(char *out, size_t n, uint32_t seconds);

/*
 * The home tag, at the same place at the top left of every screen that has
 * one: 44px tall (6.6mm), 8px from the band's top and left edges, the
 * title in UI_FONT_TAG (20 x 36).  The router hit-tests it before the
 * screen sees the event.
 */
/** @brief The home tag's left edge: 8px. */
#define UI_TAG_X 8
/** @brief The home tag's top edge: 8px. */
#define UI_TAG_Y 8
/** @brief The home tag's height: 44px (6.6mm). */
#define UI_TAG_H 44

/**
 * @brief Where the home tag with @p title is drawn and hit.
 * @param title The screen's name.
 * @return The tag, panel coordinates: UI_TAG_X, UI_TAG_Y, UI_TAG_H tall
 *         and as wide as its chevron and title.
 */
gfx_rect_t ui_home_tag_rect(const char *title);

/**
 * @brief Draw the home tag: a chevron and @p title in UI_FONT_TAG.
 * @param c       The canvas, the panel's.
 * @param title   The screen's name.
 * @param pressed A press is on it: the fill lightens.
 */
void ui_home_tag(gfx_canvas_t *c, const char *title, bool pressed);

/**
 * @brief The home tag's shape without the chevron: an identity mark, not a
 *        control.
 * @param c    The canvas, the panel's.
 * @param text The mark's text, in UI_FONT_TAG: near-black on a light
 *             @p fill, the theme's panel colour on a dark one.
 * @param fill The mark's fill.
 */
void ui_wordmark(gfx_canvas_t *c, const char *text, gfx_color_t fill);

/**
 * @brief Left-pointing solid triangle, apex at (x, cy).
 *
 * @param c the canvas to draw on
 * @param x the apex's x
 * @param cy its y
 * @param size the triangle's height, px
 * @param color its color
 */
void ui_chevron_left(gfx_canvas_t *c, int x, int cy, int size, gfx_color_t color);

/**
 * @brief A 1px horizontal rule.
 * @param c the canvas
 * @param x its left end, px
 * @param y its row, px
 * @param w its length, px
 * @param color its colour
 */
void ui_rule(gfx_canvas_t *c, int x, int y, int w, gfx_color_t color);

/* ----------------------------------------------------------- choice list */

/*
 * A list that opens over the screen: a face that names the choice, and the
 * rows it opens into.  The chevron on the face says it opens rather than
 * steps, which is the difference between this and a settings row.  The
 * outputs screen's protocol list and the pin picker's are this one.
 *
 * A face or a row UI_CHOICE_ROW_H (56px, 8.4mm) tall or taller draws its
 * text in the type scale's head face, 20 x 36 (UI_FONT_TAG), when the text
 * fits; a shorter one, and a text that does not fit, in the 16 x 28 face
 * (UI_FONT_HEAD).  A screen takes the larger face with the row height its
 * own layout gives.  The text is centered in the face's and each row's
 * height.  A face takes 10px before its text and 33px after it for a
 * 7px chevron, 12px and 43px for an 11px one when tall; a row 12px
 * before and after its text.  Each face and row picks its own face: the
 * rows of one list can differ where one name does not fit.
 */
/** @brief The row height from which a choice face or row draws in the
 *         20 x 36 face: 56px (8.4mm), the plan's choice row. */
#define UI_CHOICE_ROW_H 56

/**
 * @brief The face a choice face or row @p h px tall draws its text in.
 * @param h The face's or the row's height, in pixels.
 * @return UI_FONT_TAG (20 x 36) from UI_CHOICE_ROW_H on, UI_FONT_HEAD
 *         (16 x 28) under it.
 */
const gfx_font_t *ui_choice_font(int h);

/**
 * @brief The face a choice face or row draws @p text in.
 * @param h    The face's or the row's height, in pixels.
 * @param w    The width its text may take, in pixels.
 * @param text The text; NULL is the empty text.
 * @return ui_choice_font(@p h) when @p text fits @p w in it, else
 *         UI_FONT_HEAD (16 x 28), and UI_FONT_BODY (12 x 24) for a text too
 *         wide for that.
 */
const gfx_font_t *ui_choice_text_font(int h, int w, const char *text);

/**
 * @brief Draws a choice's face: its text and a chevron.
 *
 * @param c the canvas to draw on
 * @param r the face's rectangle
 * @param text the text
 * @param pressed a press is on it
 * @param open its list is open
 */
void ui_choice_face(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                    bool pressed, bool open);

/**
 * @brief The face of a choice that takes no press now, as ui_tabs_render_locked()
 *  draws a segment row: sunk, its text and chevron dim, no accent.
 *
 * @param c the canvas to draw on
 * @param r the face's rectangle
 * @param text the text
 */
void ui_choice_face_locked(gfx_canvas_t *c, gfx_rect_t r, const char *text);

/**
 * @brief The open list's ground: a shadow 4px down and right, then the
 *        panel.
 * @param c the canvas
 * @param r the list's box
 */
void ui_choice_list(gfx_canvas_t *c, gfx_rect_t r);

/**
 * @brief One row of the open list: @p chosen is the choice in force,
 *   accented.
 *
 * @param c the canvas to draw on
 * @param r the row's rectangle
 * @param text its text
 * @param chosen it is the choice in force
 * @param pressed a press is on it
 */
void ui_choice_row(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                   bool chosen, bool pressed);

/* ------------------------------------------------------- hold-to-confirm */

/**
 * @brief A button that is held rather than pressed, and what it looks like while it
 * is held.
 *
 * Two seconds of contact, the fill fading from where it starts to where it
 * ends across them, and the whole button flashing twice as the command goes.
 * ARM uses it because a bench should not spin a propeller on a touch that
 * could have been an elbow; the bus-fault screen uses it because an
 * acknowledgement that can be given by brushing the panel is not one.
 *
 * The timing, the colours and the rules are all here: two screens can arm
 * the bench, and a safety control that behaves differently on one of them is
 * a control the operator has to learn twice.
 */
#define UI_HOLD_S 2.0f

/**
 * @brief The most one frame can add to a hold.  A frame's duration is measured at
 * its top and applied at its end, so without a cap a single late frame
 * completes a hold that began inside that same frame.  0.25s puts at least
 * eight frames with the press standing between a press and an arm.
 */
#define UI_HOLD_MAX_CREDIT_S 0.25f

/**
 * @brief The flash as the command goes, by time: phases of
 *        UI_HOLD_FLASH_PHASE_MS (50ms) each, white, black, settled, the
 *        cycle twice, UI_HOLD_FLASH_MS (300ms) in all: 18 frames at 60Hz,
 *        3 frames a phase.
 */
#define UI_HOLD_FLASH_PHASE_MS 50
/** @brief The phases of one cycle: white, black, settled. */
#define UI_HOLD_FLASH_CYCLE    3
/** @brief The cycles of one flash. */
#define UI_HOLD_FLASH_TIMES    2
/** @brief The whole flash: 300ms. */
#define UI_HOLD_FLASH_MS \
    (UI_HOLD_FLASH_PHASE_MS * UI_HOLD_FLASH_CYCLE * UI_HOLD_FLASH_TIMES)

/**
 * @brief The fill for a button held @p held_s of UI_HOLD_S, fading @p base to
 * @p target. @p held_s of 0 is @p base; the fade previews the colour the
 * button is about to hold.
 *
 * @param base the color at 0s
 * @param target the color the hold ends on
 * @param held_s how long the button has been held, s
 * @return the color
 */
gfx_color_t ui_hold_fill(gfx_color_t base, gfx_color_t target, float held_s);

/**
 * @brief The fill while the flash runs.
 *
 * 300ms in all is short enough to read as a flash rather than an
 * animation, and a phase of 50ms is 3 frames at 60Hz.  The colour follows
 * the time the flash has run, not the frames drawn; ui_hold_flash_left()
 * keeps a late frame from skipping a phase.
 * @param settled  What the fill returns to: the settled phase and the end.
 * @param ms_left  The flash's time still to run, counting down from
 *                 UI_HOLD_FLASH_MS; 0 or less is no flash.
 * @return White, black or @p settled.
 */
gfx_color_t ui_hold_flash(gfx_color_t settled, int ms_left);

/**
 * @brief A hold in progress: how long, whether it has already fired, and the
 *        flash that follows it.
 *
 * The screen owns the touch routing -- which of its buttons a press is on --
 * and hands this the four things that happen to the gesture: it began, it left
 * the control, it ended, and time passed.  What the hold asked for arriving or
 * going away again is the fifth, and it comes from the bench rather than from
 * the finger.
 */
typedef struct {
    float held_s;      /**< how long the press has been held           */
    bool  down;        /**< a press is on the control                  */
    bool  fired;       /**< the hold completed; it does not repeat     */
    int   flash_ms;    /**< ms of the flash still to run               */
    bool  flash_new;   /**< the flash started and no step has run yet  */
    bool  flashed;     /**< this press, or the state it asked for, has
                            had its flash                                */
    /* The button as ui_hold_button() last drew it, for ui_hold_ghost(). */
    gfx_rect_t        drawn_r;      /**< where                          */
    gfx_color_t       drawn_target; /**< the fill the flash settles on  */
    const gfx_font_t *drawn_f;      /**< the label's face; NULL: never
                                         drawn                           */
    char              drawn_label[40]; /**< the label, cut to fit       */
    int   hint;        /**< ui_text_id_t of the band's hint for a release
                            before UI_HOLD_S                              */
    uint32_t nav;      /**< ui_router_navigations() at the press: a change
                            of screen ends a running hold                 */
    uint32_t node_offs; /**< ui_hold_node_off()'s count at the press: an OFF
                            pressed there ends a running hold             */
} ui_hold_t;

/**
 * @brief An OFF was pressed on the servo node: every hold that runs now ends
 *        without firing, whichever screen has it, and the band says so.  A
 *        hold of 2s begun before the press would else switch the output on
 *        again up to 2s after it.  A hold that fired and one begun after
 *        this are not touched.  UI task only.
 */
void ui_hold_node_off(void);

/**
 * @brief Nothing held, nothing fired, nothing flashing.
 *
 * @param h the hold
 */
void ui_hold_reset(ui_hold_t *h);

/**
 * @brief A press landed on the control: the hold starts from zero.
 * @param h     The hold.
 * @param hint  The ui_text_id_t of the text the alert band shows when the press lifts before
 *              UI_HOLD_S (a HOLD_HINT_ entry of ui_text.def): what the
 *              hold does.
 */
void ui_hold_begin(ui_hold_t *h, int hint);

/**
 * @brief Take the change of screen that has come for one the hold goes on
 *        over; any other ends it.  Only the band's STOP, which is on both
 *        screens.
 * @param h the hold
 */
void ui_hold_keep(ui_hold_t *h);

/**
 * @brief The press left the control, so the gesture is over: contact with the
 * control is the gesture, not contact with the panel. Sliding back on does
 * not resume it. Returns whether a hold was actually abandoned, which is
 * what tells the screen to drop its own record of the press.
 *
 * @param h the hold
 * @return true when a hold was abandoned
 */
bool ui_hold_leave(ui_hold_t *h);

/**
 * @brief The press lifted, or was dropped.
 *
 * A release before UI_HOLD_S shows the hold's hint (ui_hold_begin()) in the
 * alert band as a notice (ui_router_set_notice(): amber, UI_NOTICE_SHOW_S)
 * and sends nothing.  An alert showing keeps the band.  Only a release the
 * finger made is one: a press that left the control (ui_hold_leave()), a
 * hold the bench ended (ui_hold_left()), a release that is not a tap
 * (TOUCH_FLAG_NO_TAP: a lost touch, a contact that reached the band) and a
 * press dropped without a release show nothing, nor does a release off the
 * control.  No hint shows on a screen without the band.
 * @param h     The hold.
 * @param up    The UP event of the contact that began the press, or NULL for
 *              a press dropped without one.
 * @param rect  The control, in the coordinates of @p up.
 * @return Whether it was the press that fired, which the release consumes:
 *         a release that fired is not also a press.
 */
bool ui_hold_end(ui_hold_t *h, const touch_event_t *up, gfx_rect_t rect);

/**
 * @brief What one frame is worth to a hold: @p dt_s, capped at
 * UI_HOLD_MAX_CREDIT_S and floored at zero, so a late frame cannot complete
 * a gesture that began inside it. Used by ui_hold_tick(). A 2s hold is a
 * ui_hold_t; tools/check_holds.py names the timers that are none: the
 * repeats of a held key and the screenshot's 1s press.
 *
 * @param dt_s the frame's duration, s
 * @return the time, s
 */
float ui_hold_credit(float dt_s);

/** @name The repeat of a held - or + key: KST's and HITEC's steps and
 *        RUDDER's step keys.  The press takes one step; the first repeat
 *        follows 0.45s after it, then 8 a second, and 30 a second from
 *        2.25s after the press.  SETUP's rows repeat at the same rates
 *        and step on the release (ui_setlist.c). */
/** @{ */
#define UI_REPEAT_DELAY_S 0.45f /**< from the press to the first repeat, s */
#define UI_REPEAT_SLOW_HZ 8.0f  /**< the rate after it, Hz                 */
#define UI_REPEAT_FAST_S  1.8f  /**< from the first repeat to the fast rate, s */
#define UI_REPEAT_FAST_HZ 30.0f /**< the rate from then on, Hz            */
/** @} */

/**
 * @brief The repeats a held key owes for one frame, its hold time moved on
 *        by the frame's credit (ui_hold_credit()).
 *
 * One repeat as UI_REPEAT_DELAY_S ends, then one on each crossing of the
 * repeat period, so the rate holds when a frame runs long: a 1s stall is
 * worth UI_HOLD_MAX_CREDIT_S and steps at most 3 times at 8Hz.  The rate of
 * a frame is the one in force at its start.  The press's own step is the
 * caller's, taken on the DOWN.
 * @param held_s The time the key is held, s: 0 at the press, moved on here.
 * @param dt_s   The frame's time, s.
 * @return The repeats to take in this frame, 0 or more; 0 for NULL.
 */
int ui_key_repeat(float *held_s, float dt_s);

/**
 * @brief Time passed for the press.
 *
 * On the one frame the hold completes the flash starts, so every hold
 * flashes as it fires, whatever the screen does with the firing: a button
 * that changes its label or a page that closes on it still flashes where
 * it was drawn (ui_hold_button()).  The screen steps the flash with
 * ui_hold_flash_step() every frame.
 *
 * A running hold whose press was made before the last ui_router_goto()
 * ends here and counts no time: a change of screen ends every hold in
 * progress, whatever the old screen's leave() does, but for one
 * ui_hold_keep() was called for.
 * @param h     The hold.
 * @param dt_s  The frame's time, in seconds, credited by ui_hold_credit().
 * @return True on the one frame the hold completes, and never again until
 *         the press is lifted and made afresh.
 */
bool ui_hold_tick(ui_hold_t *h, float dt_s);

/**
 * @brief What the hold asked for has arrived: stop filling, and flash
 *        unless this press has had its flash (ui_hold_tick() starts it as
 *        the hold fires).
 *
 * A flash that runs is not restarted, so an answer that arrives inside the
 * 300ms does not flash twice; a state that arrives with no press, from
 * another screen or after ui_hold_left(), flashes.
 *
 * `fired` is deliberately kept. It remembers that the press still under the
 * finger is the one that fired, and the application calls this between the
 * hold completing and the finger lifting; clearing it would make that
 * release look like a fresh press.
 * @param h The hold.
 */
void ui_hold_reached(ui_hold_t *h);

/**
 * @brief The press that fired is over without a release: a screen that
 *        acts on the firing and drops the press (a page that closes, a run
 *        that starts) ends it here.  Nothing is held and nothing has fired
 *        afterwards; the flash runs on, so the firing shows.
 * @param h The hold.
 */
void ui_hold_spend(ui_hold_t *h);

/**
 * @brief What the hold asked for has gone away -- a stop, a failsafe, or the far
 * end -- possibly under a finger that is still down.
 *
 * Both halves of the gesture end here. A press left standing would start a
 * fresh hold the moment the state went away and ask for it again, from a
 * contact the operator made to stop it. Returns whether such a press was
 * ended, so the screen can drop its own record of it; clearing the press
 * without `fired` would strand it, because the release consumes `fired` and
 * a release of a press that is no longer held does nothing.
 *
 * @param h the hold
 * @return true when a press was ended
 */
bool ui_hold_left(ui_hold_t *h);

/**
 * @brief Time passed for the flash.
 *
 * The first step after ui_hold_reached() spends nothing, so the frame the
 * flash starts on draws its first phase whatever the order of the reach
 * and the step in a tick.
 * @param h     The hold.
 * @param dt_s  The time, in seconds; the flash's time left falls by it as
 *              ui_hold_flash_left() spends it.
 */
void ui_hold_flash_step(ui_hold_t *h, float dt_s);

/**
 * @brief The flash's time left, @p ms_left, after @p dt_s seconds.
 *
 * One step goes no further than the start of the next phase, so every
 * phase is drawn on at least one frame at any frame rate: at 10 frames a
 * second the flash takes 6 frames, 600ms, instead of skipping phases.
 * @param ms_left The time left, in ms.
 * @param dt_s    The time passed, in seconds; under 0 counts as 0.
 * @return The time left, 0 at the least.
 */
int ui_hold_flash_left(int ms_left, float dt_s);

/**
 * @brief Whether the hold's flash runs.
 * @param h The hold; NULL has none.
 * @return True while ui_hold_flash() draws anything but the settled fill.
 */
bool ui_hold_flashing(const ui_hold_t *h);

/**
 * @brief The fill of a hold button now: the fade from @p base to
 *        @p target across the hold while a press holds it, and the flash
 *        over it while it runs, settling on @p target.  With no press down
 *        and no flash it is @p base, whatever time the hold kept.
 * @param base   The fill with nothing held: the button's state now.
 * @param target The fill the hold fades to and the flash settles on: the
 *               state the hold asks for.
 * @param h      The hold; NULL is @p base.
 * @return The colour.
 */
gfx_color_t ui_hold_button_fill(gfx_color_t base, gfx_color_t target,
                                const ui_hold_t *h);

/**
 * @brief A hold button: ui_button_font() in ui_hold_button_fill().
 *
 * The one draw of every 2s hold in the bench, so each one fades the same
 * way and flashes as it fires.  While the flash runs the button is drawn
 * enabled whatever @p enabled says: the press that fired it is what the
 * flash shows, and the state it asked for can refuse the next one.
 * @param c       Canvas.
 * @param r       The button.
 * @param label   Its label, centered, or NULL for none.
 * @param base    The fill with nothing held.
 * @param target  The fill the hold fades to and the flash settles on.
 * @param h       The hold; it keeps where and how the button was drawn,
 *                for ui_hold_ghost().
 * @param pressed Lightens the fill, except while the flash runs.
 * @param enabled False draws it as ui_button_font() does a disabled one.
 * @param f       The label's face.
 */
void ui_hold_button(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                    gfx_color_t base, gfx_color_t target, ui_hold_t *h,
                    bool pressed, bool enabled, const gfx_font_t *f);

/**
 * @brief The flash of a hold whose button went as it fired -- a page or a
 *        question that closes, a step that moves on -- drawn where
 *        ui_hold_button() last drew it, with its label.
 *
 * A screen calls it last in its render while the button is not drawn
 * otherwise, and repaints the place whole once the flash ends.  Nothing
 * is drawn when no flash runs or the button was never drawn.
 * @param c Canvas.
 * @param h The hold.
 */
void ui_hold_ghost(gfx_canvas_t *c, const ui_hold_t *h);

/* -------------------------------------------------------- button colours */

/**
 * @brief What a press on an output-action button does now: the four
 *        states of the class (docs/Screens.md, "Button colours").
 *
 * An output action switches an output on, arms the bench, starts a run or
 * writes a servo.  Edit and navigation controls are not output actions:
 * they keep UI_C_PANEL_HI, a selected tab UI_C_ACCENT.
 */
typedef enum {
    UI_ACTION_AVAILABLE = 0, /**< a press starts or switches on: green   */
    UI_ACTION_ACTIVE,        /**< it drives an output now, holds ARMED or
                                  writes; a press stops: red             */
    UI_ACTION_WAITING,       /**< under way, nothing live yet, or paused:
                                  amber                                  */
    UI_ACTION_REFUSED,       /**< takes no press now: grey, its reason in
                                  the alert band on a tap                */
    UI_ACTION_COUNT
} ui_action_t;

/**
 * @brief The fill of an output-action button in state @p a, in the theme
 *        in force.
 * @param a The state; a value outside the enum is UI_ACTION_REFUSED.
 * @return UI_C_OK, UI_C_DANGER_FILL, UI_C_WARN_FILL or ui_button_off_fill().
 */
gfx_color_t ui_action_fill(ui_action_t a);

/**
 * @brief The hold button of an output action: every 2s hold that switches
 *        an output on, arms or starts a run is drawn by this call, so the
 *        same action has the same fill and the same fade on every screen
 *        (docs/Screens.md, "Button colours").  ui_hold_button() with
 *        ui_action_fill() of @p now, fading to that of @p next.
 *
 * tools/check_holds.py fails on a hold drawn another way unless its list
 * names the hold and its class.
 *
 * @param c       the canvas
 * @param r       the button
 * @param label   its label
 * @param now     what a press does now: the fill
 * @param next    what the button holds once the hold has fired: the fade's
 *                end and the flash's settled colour
 * @param h       the hold; keeps what was drawn, for ui_hold_ghost()
 * @param pressed a finger is on it
 * @param enabled it takes a press; false draws it grey
 * @param f       the label's face
 */
void ui_action_hold(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                    ui_action_t now, ui_action_t next, ui_hold_t *h,
                    bool pressed, bool enabled, const gfx_font_t *f);

/**
 * @brief A tap on a refused output-action button: its reason in the alert
 *        band as a notice (amber, UI_NOTICE_SHOW_S), as a hold's hint.
 *        An alert showing keeps the band; a screen without the band shows
 *        nothing.
 * @param why The reason, as the screen says it; NULL or empty shows
 *            nothing.
 */
void ui_action_refused(const char *why);

#ifdef __cplusplus
}
#endif
