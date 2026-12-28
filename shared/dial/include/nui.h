/**
 * @file
 * @brief The bench's menu style for the touch nodes' small screens: the
 *        panel's band, hub tiles, list rows, popup lists, keypad,
 *        keyboard, buttons, reading cards and popups (shared/ui), as one
 *        set of components for the round 1.85 node and the 1.69 node.
 *        Pure C, under the host suite (test_nui); drawn with shared/gfx
 *        in the panel's dark palette (ui_theme.c).
 *
 * A screen is a page: a list of items, each a rectangle with a kind,
 * texts, colours and the action a tap on it gives (0 for none).  The same
 * page is drawn (nui_draw()) and hit-tested (nui_hit()), so what is drawn
 * is what is touched.  Builders (nui_band(), nui_strip(), nui_list() and
 * the rest) place items on the board's frame (nui_frame()): its safe shape
 * (a circle on the 1.85, a rounded rectangle on the 1.69), its smallest
 * target in pixels (7.2mm or more on the glass, the panel's UI_TAP_MIN),
 * its band, body and strip.
 *
 * Input is taps only: a tap acts on release on the target it went down on;
 * a key with NUI_F_REPEAT acts on the press, then after NUI_REPEAT_MS every
 * NUI_REPEAT_EVERY_MS; a move of more than the frame's threshold is no tap.
 * Nothing scrolls by a drag: a list longer than its room has a button for
 * its next page.
 *
 * The colours are the panel's dark theme (ui_theme.c): nui_color() by role,
 * the NUI_C_* names for the roles a node's screen draws with.  The shapes are
 * the panel's too (ui_shapes.h): a cut corner says something (nui_card(),
 * nui_tag()), a round one takes a finger (nui_key()).  What is on is red with
 * a bolt (nui_bolt()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "ui_theme.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A text's bytes with its NUL. */
#define NUI_TXT 32
/** @brief The items a page holds. */
#define NUI_ITEMS 44
/** @brief The hold-repeat's delay and period, ms (the panel's). @{ */
#define NUI_REPEAT_MS       500u
#define NUI_REPEAT_EVERY_MS 150u /**< the period */
/** @} */

/** @brief The boards' geometries. */
typedef enum {
    NUI_GEO_ROUND = 0, /**< the 1.85: 360 x 360, round */
    NUI_GEO_RECT,      /**< the 1.69: 280 x 240, rounded corners */
    NUI_GEO_N          /**< the number of geometries */
} nui_geo_t;

/** @brief A board's frame: its size, its safe shape and where the band,
 *         the body and the strip lie.  Every row of a list, every button
 *         and every key is `tap` pixels or more in both directions. */
typedef struct {
    uint8_t geo;      /**< nui_geo_t */
    int16_t w;        /**< width, px */
    int16_t h;        /**< height, px */
    int16_t px_per_mm10; /**< pixels per 10mm on the glass */
    int16_t tap;      /**< the smallest target, px */
    int16_t drag;     /**< a move this far is no tap, px */
    int16_t radius;   /**< round: the safe circle's radius about the
                           middle; rectangle: the safe corners' radius */
    int16_t inset;    /**< rectangle: the safe outline's inset from the
                           edge; 0 round */
    int16_t corner;   /**< rectangle: the glass's corner radius; 0 round */
    int16_t tag_y;    /**< the tag's top */
    int16_t tag_w;    /**< the tag's widest; 0: the band's title takes
                           the span at its rows */
    int16_t tag_h;    /**< the tag's height: tap where it is BACK's
                           target, the title's line where BACK is in the
                           strip */
    bool    back_strip; /**< BACK is the strip's first button, the bottom
                             left, not a chevron in the tag */
    int16_t state_y;  /**< the state line's top (16px) */
    int16_t body_y;   /**< the body's top */
    int16_t body_y2;  /**< one past the body's last row */
    int16_t pitch;    /**< a list row's pitch: tap and the gap */
    int16_t strip_y;  /**< the strip's top; tap tall */
    int16_t gap;      /**< between neighbours, px */
    uint8_t font;     /**< nui_font_t of labels, rows and buttons */
} nui_frame_t;

/** @brief Item kinds. */
typedef enum {
    NUI_K_TEXT = 0, /**< text in its rectangle, aligned by flags */
    NUI_K_TAG,      /**< the band's tag: accent, chamfered; a chevron
                         with NUI_F_BACK */
    NUI_K_MARK,     /**< the wordmark: the tag without a chevron */
    NUI_K_BTN,      /**< a button: fill, label in up to two lines */
    NUI_K_ROW,      /**< a list row: text left, val right, a chevron with
                         an action */
    NUI_K_OPT,      /**< a popup list's choice: accent with NUI_F_ON */
    NUI_K_TILE,     /**< a hub tile: text, sub under it */
    NUI_K_KEY,      /**< a keypad or keyboard key */
    NUI_K_FIELD,    /**< a sunk field: sub (label) top left, text right */
    NUI_K_HERO,     /**< a reading card: tick, text (label), sub, val (the
                         number), unit, a bar at v permille */
    NUI_K_BAR,      /**< a bar: v permille, from the middle with NUI_F_MID */
    NUI_K_STATE,    /**< a dot in ink and text */
    NUI_K_BATT,     /**< the battery: v percent, text instead when set */
    NUI_K_BARS,     /**< the link bars: v of 4 */
    NUI_K_SCROLL,   /**< a list's position bar: v first, v2 shown, v3 all;
                         not a control */
    NUI_K_STEPS,    /**< step dots: v the step, v2 the count */
    NUI_K_RIM,      /**< the safe outline stroked v px wide in ink */
    NUI_K_N         /**< the number of kinds */
} nui_kind_t;

/** @brief Item flags. @{ */
#define NUI_F_BACK   0x01u /**< the tag goes back: a chevron */
#define NUI_F_OFF    0x02u /**< takes no tap: drawn dim; nui_hit() names it */
#define NUI_F_ON     0x04u /**< chosen, focused or lit */
#define NUI_F_REPEAT 0x08u /**< acts on the press and repeats while held */
#define NUI_F_LEFT   0x10u /**< text aligned left; a card: its label and
                                its line on one row over the number */
#define NUI_F_RIGHT  0x20u /**< text aligned right */
#define NUI_F_MID    0x40u /**< a bar from the middle, v -1000 to 1000 */
#define NUI_F_NOWRAP 0x80u /**< a button's label on one line only */
/** @} */

/** @brief The fonts, smallest first. */
typedef enum {
    NUI_FONT_6 = 0, /**< 6x12 */
    NUI_FONT_8,     /**< 8x16 */
    NUI_FONT_10,    /**< 10x20 */
    NUI_FONT_12,    /**< 12x24 */
    NUI_FONT_16,    /**< 16x28 */
    NUI_FONT_20,    /**< 20x36 */
    NUI_FONT_N24,   /**< numerals 24x30: digits, + - . : and space */
    NUI_FONT_N32,   /**< numerals 32x44 */
    NUI_FONT_COUNT
} nui_font_t;

/** @brief One thing on a page. */
typedef struct {
    gfx_rect_t r;          /**< where, px */
    uint16_t   act;        /**< what a tap gives; 0 none */
    uint8_t    kind;       /**< nui_kind_t */
    uint8_t    flags;      /**< NUI_F_* */
    uint8_t    ink;        /**< ui_color_id_t of the text or the mark */
    uint8_t    fill;       /**< ui_color_id_t of the face */
    uint8_t    font;       /**< nui_font_t: the largest the text may take */
    uint8_t    sfont;      /**< nui_font_t of sub and unit */
    int16_t    v;          /**< a kind's number */
    int16_t    v2;         /**< a kind's second number */
    int16_t    v3;         /**< a kind's third number */
    char       text[NUI_TXT]; /**< the main text */
    char       sub[NUI_TXT];  /**< a second line, a label */
    char       val[NUI_TXT];  /**< a row's value, a card's number */
    char       unit[8];       /**< a card's unit */
} nui_item_t;

/** @brief A screen. */
typedef struct {
    uint8_t    geo;        /**< nui_geo_t */
    uint8_t    n;          /**< items used */
    bool       full;       /**< an item did not fit: a test's failure */
    uint8_t    inset;      /**< px the builders keep further off the
                                outline: a popup's rim */
    uint16_t   back;       /**< back_strip frames: BACK's action the band
                                took, for nui_strip(); 0 none */
    char       back_word[NUI_TXT]; /**< BACK's word on the strip */
    nui_item_t it[NUI_ITEMS]; /**< the items, drawn in order */
    nui_item_t spare;      /**< what nui_add() hands out when full */
} nui_page_t;

/** @brief The link and the battery the band's state line shows. */
typedef struct {
    bool    linked;     /**< a panel is linked: PANEL, else LOCAL */
    const char *word;   /**< the link's word, "PANEL" */
    int8_t  bars;       /**< the link bars, 0 to 4; under 0 none */
    int16_t batt_pct;   /**< the cell, %; under 0 on USB */
    bool    batt_low;   /**< the cell is low: in amber */
} nui_state_t;

/** @brief A strip's or a row's button. */
typedef struct {
    const char *label;  /**< its text */
    uint16_t    act;    /**< its action */
    uint8_t     fill;   /**< ui_color_id_t; 0 for PANEL_HI */
    uint8_t     flags;  /**< NUI_F_* */
} nui_btn_t;

/** @brief A list's row. */
typedef struct {
    const char *label;  /**< the name, left */
    const char *value;  /**< the value, right; NULL none */
    uint8_t     ink;    /**< ui_color_id_t of the value; 0 for ACCENT */
    uint8_t     flags;  /**< NUI_F_* */
} nui_row_t;

/**
 * @brief A board's frame.
 * @param geo nui_geo_t; another gives the round one
 * @return the frame
 */
const nui_frame_t *nui_frame(uint8_t geo);

/**
 * @brief The widest columns a rectangle over rows y0 to y1 - 1 has
 *        inside the safe shape.
 * @param f  the frame
 * @param y0 the first row
 * @param y1 one past the last row
 * @param x0 receives the first column
 * @param x1 receives one past the last column
 * @return false when no column is inside
 */
bool nui_span(const nui_frame_t *f, int y0, int y1, int *x0, int *x1);

/**
 * @brief Whether a rectangle lies inside the safe shape: all four corners.
 * @param f the frame
 * @param r the rectangle; an empty one is inside
 * @return true when a rectangle lies inside the safe shape
 */
bool nui_inside(const nui_frame_t *f, gfx_rect_t r);

/**
 * @brief A font.
 * @param id nui_font_t; another gives 8x16
 * @return the font
 */
const gfx_font_t *nui_font(uint8_t id);

/**
 * @brief The largest text font, @p max or smaller, in which @p s fits a
 *        box: the numeral fonts fall back to the text fonts for a string
 *        they do not hold.
 * @param s   the text
 * @param w   the box's width, px
 * @param h   the box's height, px
 * @param max nui_font_t
 * @return nui_font_t; NUI_FONT_6 when none fits
 */
uint8_t nui_fit(const char *s, int w, int h, uint8_t max);

/**
 * @brief Copy a text, cut at a whole character to fit the buffer.
 * @param dst the buffer
 * @param n   its size
 * @param src the text; NULL gives ""
 */
void nui_copy(char *dst, size_t n, const char *src);

/**
 * @brief An empty page.
 * @param p   the page
 * @param geo nui_geo_t
 */
void nui_page_init(nui_page_t *p, uint8_t geo);

/**
 * @brief Add an item: ink TEXT, fill PANEL, font 8x16.
 * @param p    the page
 * @param kind nui_kind_t
 * @param r    where
 * @param act  its action, 0 none
 * @return the item; the page's spare (not drawn) and p->full when the page
 *         is full
 */
nui_item_t *nui_add(nui_page_t *p, uint8_t kind, gfx_rect_t r, uint16_t act);

/**
 * @brief Add a text across the frame's span over rows y to y + h - 1.
 * @param p     the page
 * @param y     its top
 * @param h     its height
 * @param s     the text
 * @param font  nui_font_t, the largest
 * @param ink   ui_color_id_t
 * @return the item
 */
nui_item_t *nui_line(nui_page_t *p, int y, int h, const char *s, uint8_t font,
                     uint8_t ink);

/**
 * @brief The target under a point: the last added item with an action
 *        whose rectangle holds it.
 * @param p   the page
 * @param x   the column
 * @param y   the row
 * @param off receives whether it takes no tap (NUI_F_OFF); NULL allowed
 * @return its action; 0 none
 */
uint16_t nui_hit(const nui_page_t *p, int x, int y, bool *off);

/**
 * @brief The item of an action.
 * @param p   the page
 * @param act the action
 * @return the last added with it; NULL none
 */
const nui_item_t *nui_find(const nui_page_t *p, uint16_t act);

/**
 * @brief Draw a page whole: the background, then every item in order.
 * @param p    the page
 * @param c    the canvas, the frame's size
 * @param down the action under the finger, drawn pressed; 0 none
 */
void nui_draw(const nui_page_t *p, gfx_canvas_t *c, uint16_t down);

/**
 * @brief How many texts nui_draw() drew wider or taller than their box,
 *        and nui_copy() cut short, since the last call: a test's failure.
 * @return the count; the count starts again at 0
 */
unsigned nui_clipped(void);

/**
 * @brief A colour of the panel's dark palette.
 * @param id ui_color_id_t
 * @return the colour
 */
gfx_color_t nui_color(uint8_t id);

/** @brief The colours of a node's screen, by the panel's roles. @{ */
#define NUI_C_BG     nui_color(UI_C_BG)           /**< the screen */
#define NUI_C_BAND   nui_color(UI_C_PANEL)        /**< a title band */
#define NUI_C_CARD   nui_color(UI_C_PANEL)        /**< a card, a graph */
#define NUI_C_WELL   nui_color(UI_C_PANEL_SUNK)   /**< a field, SAFE's chip */
#define NUI_C_KEY    nui_color(UI_C_PANEL_HI)     /**< a key's face */
#define NUI_C_EDGE   nui_color(UI_C_EDGE)         /**< a card's edge */
#define NUI_C_LINE   nui_color(UI_C_GRID)         /**< separators, gridlines */
#define NUI_C_TEXT   nui_color(UI_C_TEXT)         /**< text */
#define NUI_C_DIM    nui_color(UI_C_TEXT_DIM)     /**< second lines, values */
#define NUI_C_INK    nui_color(UI_C_TEXT_ON_FILL) /**< a word on a fill */
#define NUI_C_ACCENT nui_color(UI_C_ACCENT)       /**< a name, a choice, a primary key */
#define NUI_C_OK     nui_color(UI_C_OK)           /**< linked, a key that switches on */
#define NUI_C_WARN   nui_color(UI_C_WARN)         /**< a refusal, look here */
#define NUI_C_ON     nui_color(UI_C_DANGER)       /**< what is on, a lost link: words, lines */
#define NUI_C_STOP   nui_color(UI_C_DANGER_FILL)  /**< ARMED, STOP and OFF: fills */
/** @} */

/**
 * @brief The ink of a word on a face: dark on a light one, else light, the
 *        one that reads better.
 * @param face The face's colour.
 * @return The ink.
 */
gfx_color_t nui_ink(gfx_color_t face);

/**
 * @brief A card: it says something, so two corners are cut.
 * @param c The canvas.  @param r The card.  @param fill Its ground.
 * @param edge Its edge.
 */
void nui_card(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
              gfx_color_t edge);

/**
 * @brief A key: it takes a finger, so its corners are round.
 * @param c The canvas.  @param r The key.  @param fill Its face.
 * @param edge Its edge; the face's colour for none.
 */
void nui_key(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
             gfx_color_t edge);

/**
 * @brief The panel's name tag: a face in the accent with the top right and
 *        the bottom left corner cut, and a word on it.
 * @param c The canvas.  @param r The tag.  @param s The word.
 * @param f Its font.  @param cut The cut, px.
 */
void nui_tag(gfx_canvas_t *c, gfx_rect_t r, const char *s,
             const gfx_font_t *f, int cut);

/** @brief The bolt's room before a word, px. */
#define NUI_BOLT_W 10

/**
 * @brief The bolt of what is on, 7 x 11px.
 * @param c The canvas.  @param x Its center.  @param y Its center.
 * @param ink Its colour.
 */
void nui_bolt(gfx_canvas_t *c, int x, int y, gfx_color_t ink);

/** @brief The most rectangles nui_dirty() hands out; past it the
 *  cheapest join takes a slot. */
#define NUI_DIRTY_MAX 6u
/** @brief nui_dirty()'s answer when the whole page is drawn again. */
#define NUI_DIRTY_FULL 0xFFu
/** @brief Px a changed item's rectangle grows by: a framed button's
 *  outline lies 3px outside it. */
#define NUI_DIRTY_PAD 3

/**
 * @brief What of the frame changes from one page to the next: nothing,
 *        the rectangles of the items that differ (grown by NUI_DIRTY_PAD,
 *        two joined where the join holds no more pixels than the two
 *        apart), or the whole page when its items moved,
 *        came or went.  A target whose pressed look changes counts as an
 *        item that differs.
 * @param was      the page the frame shows; NULL: the whole page
 * @param was_down the target drawn pressed on it, 0 none
 * @param now      the page to show
 * @param now_down the target to draw pressed, 0 none
 * @param out      receives up to NUI_DIRTY_MAX rectangles
 * @return their count, 0 for none, or NUI_DIRTY_FULL
 */
unsigned nui_dirty(const nui_page_t *was, uint16_t was_down,
                   const nui_page_t *now, uint16_t now_down,
                   gfx_rect_t out[NUI_DIRTY_MAX]);

/** @brief What nui_dirty_tick() hands out.  @{ */
#define NUI_PART_ALL     0u /**< the next page, its pressed look */
#define NUI_PART_PRESS   1u /**< the page shown, the next pressed look */
#define NUI_PART_CONTENT 2u /**< the next page, the pressed look shown */
/** @} */

/**
 * @brief One tick's share of nui_dirty(): where a pressed look and the
 *        page's content both change, only one of them goes this tick, the
 *        press first and the content on the next, so no tick sends both.
 *        After a tick that sent the press alone, the content goes alone,
 *        so a finger that moves every tick does not hold the content back.
 * @param was        the page the frame shows; NULL: the whole page
 * @param was_down   the target drawn pressed on it, 0 none
 * @param now        the page to show
 * @param now_down   the target to draw pressed, 0 none
 * @param press_went the last tick sent NUI_PART_PRESS
 * @param out        receives up to NUI_DIRTY_MAX rectangles
 * @param part       receives NUI_PART_*: which page to draw them from
 *                   and with which pressed look; NULL ignores it
 * @return their count, 0 for none, or NUI_DIRTY_FULL
 */
unsigned nui_dirty_tick(const nui_page_t *was, uint16_t was_down,
                        const nui_page_t *now, uint16_t now_down,
                        bool press_went, gfx_rect_t out[NUI_DIRTY_MAX],
                        uint8_t *part);

/**
 * @brief Draw a page inside one rectangle only: the background and every
 *        item, clipped to it; the rest of the canvas stays.
 * @param p    the page
 * @param c    the canvas
 * @param down the target drawn pressed, 0 none
 * @param r    the rectangle
 */
void nui_draw_rect(const nui_page_t *p, gfx_canvas_t *c, uint16_t down,
                   gfx_rect_t r);

/* ------------------------------------------------------------ builders */

/**
 * @brief The band: the tag at the frame's top and the state line.  On a
 *        frame with back_strip the tag is the title alone, no target, and
 *        BACK waits for nui_strip(), which puts it first.
 * @param p     the page
 * @param title the tag's text
 * @param back  BACK's word: the tag goes back (a chevron on the round
 *              glass), the action @p act; NULL: it does not
 * @param act   the action of BACK
 * @param st    the state line; NULL none
 */
void nui_band(nui_page_t *p, const char *title, const char *back,
              uint16_t act, const nui_state_t *st);

/**
 * @brief The strip: buttons side by side at the frame's strip, BACK first
 *        where the band left it for the strip; the buttons that do not fit
 *        the strip's width at the frame's tap go into rows above it.
 * @param p the page
 * @param b the buttons; NULL with @p n 0 for BACK alone
 * @param n their count, 0 to 3
 */
void nui_strip(nui_page_t *p, const nui_btn_t *b, unsigned n);

/**
 * @brief Buttons side by side across the span over rows y to y + tap - 1;
 *        where they would be narrower than tap, as many as fit in that
 *        row and the rest in rows above it, a pitch apart.
 * @param p the page
 * @param y the lowest row's top
 * @param b the buttons
 * @param n their count, 1 to 4
 */
void nui_buttons(nui_page_t *p, int y, const nui_btn_t *b, unsigned n);

/**
 * @brief A list in the rows y0 to y1 - 1: whole rows from @p top on, as
 *        many as fit, and a position bar when not all do (the caller gives
 *        the next page a button).  Row i's action is act0 + i, none for
 *        act0 0.
 * @param p    the page
 * @param y0   the first row
 * @param y1   one past the last row
 * @param rows the rows
 * @param n    their count
 * @param top  the first shown, clamped
 * @param act0 the first row's action; 0 none
 * @param kind NUI_K_ROW or NUI_K_OPT
 * @return the rows shown
 */
unsigned nui_list(nui_page_t *p, int y0, int y1, const nui_row_t *rows,
                  unsigned n, unsigned top, uint16_t act0, uint8_t kind);

/**
 * @brief The targets the strip holds side by side, each the frame's
 *        smallest target wide or more.
 * @param f the frame; NULL gives 0
 * @return their count: 2 on the round 1.85, 3 on the 1.69
 */
unsigned nui_strip_max(const nui_frame_t *f);

/**
 * @brief How many whole rows of the frame's pitch rows y0 to y1 - 1 hold.
 * @param f  the frame
 * @param y0 the first row
 * @param y1 one past the last
 * @return the count
 */
unsigned nui_rows_fit(const nui_frame_t *f, int y0, int y1);

/**
 * @brief A row of keys across the span over rows y to y + h - 1, equal
 *        widths; a key with an empty label is a gap.
 * @param p    the page
 * @param y    its top
 * @param h    its height
 * @param keys the keys
 * @param n    their count, 1 to 6
 */
void nui_keys(nui_page_t *p, int y, int h, const nui_btn_t *keys,
              unsigned n);

/**
 * @brief The state line's items centered over rows y to y + 15.
 * @param p  the page
 * @param y  its top
 * @param st the state
 */
void nui_state(nui_page_t *p, int y, const nui_state_t *st);

/* ---------------------------------------------------------------- touch */

/** @brief A finger's gesture. */
typedef struct {
    bool     down;     /**< a finger is on the glass */
    bool     drag;     /**< the finger moved past the threshold: no tap */
    bool     off;      /**< the target takes no tap */
    uint16_t act;      /**< the target it went down on */
    uint8_t  flags;    /**< the target's flags */
    int16_t  x0;       /**< where it went down */
    int16_t  y0;       /**< where it went down */
    int16_t  x;        /**< the last point */
    int16_t  y;        /**< the last point */
    uint32_t t_rep;    /**< the next repeat, ms */
} nui_touch_t;

/** @brief What a step gives. */
typedef struct {
    uint16_t tap;      /**< a target's action: a tap or a repeat */
    bool     tap_off;  /**< the tap was on a target that takes none */
} nui_ev_t;

/**
 * @brief No finger.
 * @param t the gesture
 */
void nui_touch_init(nui_touch_t *t);

/**
 * @brief One read of the glass against the page on screen.
 * @param t    the gesture
 * @param p    the page on screen
 * @param down a finger is on the glass
 * @param x    its column
 * @param y    its row
 * @param now  the clock, ms
 * @param ev   receives what it gave
 */
void nui_touch_step(nui_touch_t *t, const nui_page_t *p, bool down, int x,
                    int y, uint32_t now, nui_ev_t *ev);

/**
 * @brief The action under the finger, drawn pressed: none during a drag or
 *        off the target.
 * @param t the gesture
 * @param p the page on screen
 * @return the action; 0 none
 */
uint16_t nui_touch_pressed(const nui_touch_t *t, const nui_page_t *p);

#ifdef __cplusplus
}
#endif
