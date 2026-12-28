/**
 * @file
 * @brief ESC STICK's private seam between esc_stick_pages.c, the page set MOTOR &
 * ESC opens from PROGRAM's list (the session's state, its tap walk and its
 * hooks), and esc_stick_panel.c, the stick programmer's pages: the layout
 * both draw on, the state both read and write, the tap walk, the text
 * helpers both draw with, and the panel's side the page set calls.
 * Nothing outside shared/ui includes this header; the interface is
 * esc_stick_panel.h.
 *
 * The helpers below are static, and marked unused for esc_stick_pages.c,
 * which draws none of them: esc_stick_panel.c has its own copy, and GCC
 * inlines them or not.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "gfx.h"
#include "prog_registry.h"
#include "touch_types.h"
#include "ui_footer.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/** @brief The panel's width, UI_PANEL_W px. */
#define W UI_PANEL_W
/** @brief The body's height under the band, UI_BODY_H px. */
#define H UI_BODY_H

/**
 * @brief The faces: SP_FONT, the type scale's LABEL face (10 x 20, cells of
 *        SP_CELL px), for every label, button, row, value and line;
 *        SP_FONT_CRUMB, the BODY face (12 x 24), for the crumb's trail;
 *        SP_FONT_HEAD (20 x 36) for a run's phase and a panel's title;
 *        SP_FONT_NUM (32 x 44) for the beeps counted.  LINE_P is the pitch
 *        of the lines a page wraps in SP_FONT.
 */
#define SP_FONT        (&gfx_font_10x20)     /**< labels, rows, lines */
#define SP_CELL        10                    /**< its cell, px        */
#define SP_FONT_CRUMB  (&gfx_font_12x24)     /**< the crumb's trail   */
#define SP_CRUMB_CELL  12                    /**< its cell, px        */
#define SP_FONT_HEAD   (&gfx_font_20x36)     /**< a phase, a title    */
#define SP_FONT_NUM    (&gfx_font_num_32x44) /**< the beeps counted   */
#define LINE_P         20                    /**< a wrapped line's pitch */

/**
 * @brief A full-width session's layout (prog_registry.h), in body pixels:
 *        MOTOR & ESC draws the output strip's line above PROG_FULL_Y and
 *        the pages lay out under it.
 *
 * From the top: the crumb row (BACK 120 x 48, the trail, SEARCH) from
 * CRUMB_Y, the cards from CARD_Y to CARD_B, the page's note in two lines
 * from NOTE_Y, and on a profile's page the footer (ui_footer.h) from
 * BTN_Y, which ends SP_FOOT, 4px above the alert band (UI_ALERT_H): ESC
 * STICK, then RUN, ABORT or OK in the middle slot and SETTINGS, body y 444
 * to 491, and an alert covers none of them.
 */
#define PAD       UI_MARGIN                      /**< the outer margin     */
#define SP_FOOT   (H - UI_ALERT_H - 4)           /**< 492: controls end    */
#define CRUMB_Y   (PROG_FULL_Y + 2)              /**< the crumb row's top  */
#define CRUMB_H   UI_TAP_MIN                     /**< its height, 48px     */
#define BACK_W    120                            /**< BACK's width         */
#define BTN_H     UI_FOOTER_H                    /**< the footer, 48px     */
/** @brief The footer's top: 4px over the alert band, BTN_H tall. */
#define BTN_Y     UI_FOOTER_Y
#define FOOT_BTN_W 168                           /**< a foot button's width */
#define CARD_Y    (CRUMB_Y + CRUMB_H + 6)        /**< 84: the cards' top    */
/** @brief The page's note: two lines of LINE_P that end on the floor
 *         over the footer. */
#define NOTE_Y    (UI_FOOTER_FLOOR - 2 * LINE_P) /**< 396                  */
#define CARD_B    (NOTE_Y - 8)                   /**< 388: the cards' foot */

/**
 * @brief A profile's page and TIMING: the parameter card on the left,
 *        PARM_W wide from CARD_Y to CARD_B, with ROWS_MAX rows of ROW_H
 *        at a ROW_P pitch, so 8px lie between the keys of two rows; the
 *        side column right of it (SIDE_X, SIDE_W) with the page keys' row
 *        at PAGE_Y, MANUAL INTERVENTION REQUIRED at HAND_Y, and the device
 *        lines and the help of the row picked under them.
 *
 * A row from the left: its number, the mark of a change, its name (the
 * row's own tap, up to CTRL_X - 8), the value (CTRL_X, CTRL_W: 25 cells,
 * TIMING's keypad), then "-" and "+" of UI_TAP_MIN, 8px apart.
 */
#define PARM_W    660                            /**< the parameter card   */
#define ROW_Y0    (CARD_Y + 8)                   /**< the first row's top  */
#define ROW_H     UI_TAP_MIN                     /**< a row, 48px          */
#define ROW_P     56                             /**< its pitch            */
#define ROWS_MAX  5                              /**< the rows a page holds */
#define ROW_X     (PAD + 8)                      /**< a row's left         */
#define ROW_TY    ((ROW_H - 20) / 2)             /**< its text, from its top */
#define NAME_X    (PAD + 46)                     /**< a row's name         */
#define STEP_W    UI_TAP_MIN                     /**< "-" and "+"          */
#define STEP_UP_X (PAD + PARM_W - 8 - STEP_W)    /**< 612: "+"             */
#define STEP_DN_X (STEP_UP_X - 8 - STEP_W)       /**< 556: "-"             */
#define CTRL_W    250                            /**< the value, 25 cells  */
#define CTRL_X    (STEP_DN_X - 8 - CTRL_W)       /**< 298                  */
#define SIDE_X    (PAD + PARM_W + 8)             /**< 676: the side column */
#define SIDE_W    (W - PAD - SIDE_X)             /**< 340px                */
#define SIDE_IN   (SIDE_X + 12)                  /**< its text's left      */
#define SIDE_CELLS ((SIDE_W - 24) / SP_CELL)     /**< 31 cells a line      */
#define PAGE_Y    (CARD_Y + 8)                   /**< the page keys' row   */
#define PAGE_KEY_W 48                            /**< "^" and "v"          */
#define HAND_Y    (PAGE_Y + UI_TAP_MIN + 8)      /**< MANUAL INTERVENTION  */
#define SIDE_B    (CARD_B - 6)                   /**< the side text's end  */

/**
 * @brief A run and its result: the device card across the body from
 *        DEV_Y, DEV_H tall, the run's card under it to HELP_Y - 6, and two
 *        help lines across the body from HELP_Y above the foot row.
 */
#define DEV_Y     CARD_Y                         /**< the device card      */
#define DEV_H     48                             /**< its two lines        */
#define RUN_Y     (DEV_Y + DEV_H + 4)            /**< 136: the run's card  */
#define HELP_P    22                             /**< the help lines' pitch */
#define HELP_Y    (UI_FOOTER_FLOOR - 20 - HELP_P) /**< 394                 */
#define RUN_H     (HELP_Y - 6 - RUN_Y)           /**< 252px                */
#define RUN_L0    (RUN_Y + 84)                   /**< its first line       */
#define RUN_LINES 8                              /**< the lines it holds   */

/* The panels over the pages -- the RUN warning, the manual steps and a
 * run's prompt -- from PROG_FULL_Y to the body's margin, and the buttons at
 * their foot, UI_TAP_MIN tall, which end 4px above the foot row's place
 * (body y 384 to 431): a second tap on RUN's place lands on no button of
 * the panel it opened, and the alert band covers none of them. */
#define SP_PANEL_Y  PROG_FULL_Y                /**< a panel's top        */
#define SP_PANEL_H  (H - PAD - SP_PANEL_Y)     /**< its height           */
#define SP_PBTN_H   UI_TAP_MIN                 /**< its buttons, 48px    */
/** @brief A panel's buttons' top: they end 4px over the foot row. */
#define SP_PBTN_Y   (BTN_Y - 4 - SP_PBTN_H)

_Static_assert(ROW_Y0 + (ROWS_MAX - 1) * ROW_P + ROW_H <= CARD_B - 4,
               "ROWS_MAX rows fit the parameter card");
_Static_assert(RUN_L0 + (RUN_LINES - 1) * LINE_P + 20 <= RUN_Y + RUN_H - 2,
               "a run's lines fit its card");
_Static_assert(HELP_Y + HELP_P + 20 <= UI_FOOTER_FLOOR,
               "the help lines end over the footer");
_Static_assert(NOTE_Y + 2 * LINE_P <= UI_FOOTER_FLOOR,
               "the note's two lines end over the footer");
_Static_assert(BTN_Y + BTN_H + 4 == UI_ALERT_Y - UI_BAND_H,
               "the footer ends 4px above the alert band");

/**
 * @brief Each page's drawer is its own function, so the main task's stack holds
 * the buffers of the page on screen and no other.  render() runs on the
 * panel's main task, which tools/stack_check.py holds to its stack.  GCC
 * inlines a static function called once, and inlined, every page's buffers
 * share render()'s frame: 1760 bytes at -O2.  Kept apart, render()'s frame
 * is 32 bytes and the largest page's 464.
 */
#define DRAWER __attribute__((noinline))

/** @brief Where the session is: closed (PROGRAM's list shows), on the profile
 * list (the makers, or one maker's models), or on a profile's page. */
typedef enum {
    STAGE_CLOSED = 0, /**< no session: PROGRAM's list shows */
    STAGE_LIST,       /**< the makers, or one maker's models */
    STAGE_PAGE        /**< a profile's page */
} prog_stage_t;

/*
 * A control on this screen is a tap: its press arms it and its release
 * activates it.  The release counts when the same contact makes it inside
 * the control, no further than TAP_SLOP from the press in x and in y, with
 * the screen still showing what it showed at the press, and is not an UP
 * made for the finger (TOUCH_FLAG_NO_TAP).  A finger that crosses a control
 * presses nothing.
 *
 * The controls are found by one walk, press_at(), run twice.  On the DOWN
 * it runs as PASS_PRESS: hit() notes the first control under the point and
 * answers false, so nothing acts.  On a release that counts it runs again
 * as PASS_TAP at the point of the press: hit() answers true and the control
 * acts, or does not where it has nothing to do, as a page key at the end of
 * its list.
 *
 * Three controls act on the press and are asked with hit_down(): HOLD TO
 * RUN, whose hold is the gesture; ABORT of a run, on the run's page and on
 * a manual step, which stops a motor and does so at once; and the search's
 * keyboard, whose keys follow their own press and release.
 */
#define TAP_SLOP 8  /**< the furthest a tap's release lands from its press in x and in y, px */

/** @brief A helper of this header: static, and not warned of where unused. */
#define SP_SHARED static __attribute__((unused))
/** @brief Why press_at() looks for what is under a point. */
enum {
    PASS_PRESS = 0, /**< a DOWN: a control that acts on the press takes it, a
                         tap is armed */
    PASS_TAP        /**< a tap's release, looked up at the place of its press */
};

/** @brief The state both files read and write.  The panel moves between the
 * stages and bumps the revision a render follows; it draws and takes the
 * session's controls in their places: BACK in the crumb row, WRITE in the
 * footer's middle slot (RUN, ABORT and OK), the page keys, and the rows
 * with their steppers. */
typedef struct {
    prog_stage_t stage;  /**< where the session is */

    gfx_rect_t back;      /**< BACK in the crumb row */
    gfx_rect_t write_btn; /**< RUN, ABORT or OK in the footer's middle slot */
    gfx_rect_t page_up,          /**< the page-up key */
               page_dn;          /**< the page-down key */
    gfx_rect_t row[ROWS_MAX],    /**< each row's rectangle */
               down[ROWS_MAX],   /**< each row's minus key */
               up[ROWS_MAX];     /**< each row's plus key */

    /*
     * The press that may become a tap: the contact, where it came down,
     * the control under it, and what the screen showed then.  pass says
     * which of the two walks over the controls is running (hit()).
     */
    struct {
        bool       live;  /**< the press is held */
        uint8_t    id;  /**< the contact that pressed */
        int16_t    x,            /**< where it came down, x */
                   y;            /**< where it came down, y */
        gfx_rect_t rect;  /**< the control under it */
        uint32_t   showing;  /**< what the screen showed at the press */
    } tap;  /**< The press that may become a tap. */
    int        pass;  /**< which walk over the controls runs, PASS_PRESS or PASS_TAP */
    bool       found;  /**< the first walk found a control under the point */
    gfx_rect_t found_rect;  /**< the control the first walk found */

    uint32_t rev;  /**< a count the render follows */
} stick_shared_t;

/** @brief In esc_stick_pages.c. */
extern stick_shared_t pg;

/**
 * @brief Whether a control lies under a point: in the second walk it answers
 *         for the control, in the first it notes the first one found and
 *         answers false.
 *
 * @param r the control's rectangle
 * @param px the point's x
 * @param py the point's y
 * @return true in the second walk with the point inside the rectangle
 */
SP_SHARED bool hit(gfx_rect_t r, int px, int py)
{
    if (!gfx_rect_contains(r, px, py)) {
        return false;
    }
    if (pg.pass == PASS_TAP) {
        return true;
    }
    if (!pg.found) {
        pg.found = true;
        pg.found_rect = r;
    }
    return false;
}

/**
 * @brief The crumb row: BACK, and @p trail in SP_FONT_CRUMB beside it.
 * @param c The canvas.
 * @param trail The trail, cut to its room by the caller.
 */
SP_SHARED void draw_crumb(gfx_canvas_t *c, const char *trail)
{
    ui_button_font(c, pg.back, TR(LOG_BACK), ui_theme_color(UI_C_PANEL_HI),
                   false, true, SP_FONT);
    gfx_text(c, pg.back.x + pg.back.w + 16, CRUMB_Y + (CRUMB_H - 24) / 2,
             trail, SP_FONT_CRUMB, ui_theme_color(UI_C_TEXT_DIM), 1);
}

/**
 * @brief A row's value, right-aligned in the value column.  The star of a
 *        change may stand in the cell left of the column, so a value of 25
 *        cells stays whole.
 * @param c The canvas.
 * @param y The row's top.
 * @param text The value.
 * @param ink Its colour.
 */
SP_SHARED void widget_enum(gfx_canvas_t *c, int y, const char *text,
                        gfx_color_t ink)
{
    ui_text_star_in(c, (gfx_rect_t){ CTRL_X - SP_CELL, (int16_t)(y + ROW_TY),
                                     CTRL_W + SP_CELL, 20 },
                    text, SP_FONT, ink, GFX_ALIGN_RIGHT);
}

/* --- text in cells ------------------------------------------------------- */

/**
 * @brief @p buf cut to @p max_chars cells, with ".." in place of what did not fit.
 * Cut between characters, never inside one: a cell is a code point and a
 * German letter is two bytes.
 *
 * @param buf the text, cut in place
 * @param n the buffer's size, bytes
 * @param max_chars the cells it may take
 */
SP_SHARED void sp_cut(char *buf, size_t n, int max_chars)
{
    if (max_chars < 3 || gfx_text_cells(buf) <= max_chars) {
        return;
    }
    const size_t at = gfx_text_prefix(buf, max_chars - 2);
    if (at + 3u <= n) {
        buf[at] = '.';
        buf[at + 1u] = '.';
        buf[at + 2u] = '\0';
    }
}

/**
 * @brief @p src into @p dst, as much as fits with its terminator.  The copy every
 * row and line makes, without snprintf(): whatever the format, a call to
 * snprintf() reaches picolibc's float conversion, and the panel's call graph
 * puts 1136 bytes of stack from snprintf() down (tools/stack_check.py -v).
 *
 * @param dst receives the text
 * @param n its size, bytes
 * @param src the text
 */
SP_SHARED void sp_copy(char *dst, size_t n, const char *src)
{
    size_t i = 0;
    while (src != NULL && i + 1u < n && src[i] != '\0') {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

/**
 * @brief The bytes of the next line of @p at that fit @p cells: up to the last
 * space in it, or the whole width where no space falls after its start.
 * A line holds one cell at least, so every line ends.
 *
 * @param at the text
 * @param cells the line's width in cells
 * @return the bytes of the line
 */
SP_SHARED size_t sp_line_len(const char *at, int cells)
{
    cells = (cells > 0) ? cells : 1;
    if (gfx_text_cells(at) <= cells) {
        return strlen(at);
    }
    const size_t len = gfx_text_prefix(at, cells);
    size_t cut = len;
    while (cut > 0u && at[cut] != ' ') {
        --cut;
    }
    return (cut > 0u) ? cut : len;
}

/**
 * @brief @p text in lines of at most @p cells, broken after a space where one
 * falls in the line and inside a word where none does, from (x, y) down by
 * @p pitch.  At most @p max_lines lines; the last of them ends in ".." when
 * the text goes on.  Returns the lines drawn.  A manual step is the
 * profile's own text and can be up to ESC_MANUAL_ACTION_MAX bytes, so it is
 * wrapped, not cut to one line.
 *
 * @param c the canvas to draw on
 * @param x the first line's left edge, px
 * @param y the first line's top, px
 * @param pitch from line to line, px
 * @param text the text
 * @param cells a line's width in cells
 * @param max_lines the lines at most
 * @param ink the text's colour
 * @return the lines drawn
 */
SP_SHARED int sp_wrap(gfx_canvas_t *c, int x, int y, int pitch,
                   const char *text, int cells, int max_lines,
                   gfx_color_t ink)
{
    int lines = 0;
    const char *at = (text != NULL) ? text : "";
    while (*at == ' ') {
        ++at;
    }
    while (*at != '\0' && lines < max_lines) {
        char buf[192];
        ++lines;
        if (lines == max_lines) {
            /* The last line takes the rest, cut with ".." if it is more
             * than fits. */
            sp_copy(buf, sizeof(buf), at);
            sp_cut(buf, sizeof(buf), cells);
            at += strlen(at);
        } else {
            /* The line, no further than the text's end; the copy no
             * longer than the buffer. */
            const size_t rest = strlen(at);
            size_t len = sp_line_len(at, cells);
            len = (len < rest) ? len : rest;
            const size_t n = (len < sizeof(buf)) ? len : sizeof(buf) - 1u;
            memcpy(buf, at, n);
            buf[n] = '\0';
            at += len;
            /* len is at most strlen(at): at stops on the terminator. */
            /* NOLINTNEXTLINE(clang-analyzer-security.ArrayBound) */
            while (*at == ' ') {
                ++at;
            }
        }
        gfx_text(c, x, y, buf, SP_FONT, ink, 1);
        y += pitch;
    }
    return lines;
}

/**
 * @brief The lines sp_wrap() would draw, without drawing them.
 *
 * @param text the text
 * @param cells a line's width in cells
 * @param max_lines the lines at most
 * @return the lines it takes
 */
static inline int sp_wrap_lines(const char *text, int cells, int max_lines)
{
    int lines = 0;
    const char *at = (text != NULL) ? text : "";
    while (*at == ' ') {
        ++at;
    }
    while (*at != '\0' && lines < max_lines) {
        at += sp_line_len(at, cells);
        while (*at == ' ') {
            ++at;
        }
        ++lines;
    }
    return lines;
}

/**
 * @brief A note at the foot of a page, from @p x to @p right, over the
 *        footer: on the lower of its two lines, or where it needs more, on
 *        both from NOTE_Y.
 * @param c The canvas.
 * @param x Its left.
 * @param right Where it ends.
 * @param text The note.
 * @param ink Its colour.
 */
SP_SHARED void sp_note(gfx_canvas_t *c, int x, int right, const char *text,
                    gfx_color_t ink)
{
    const int cells = (right - x) / SP_CELL;
    const int y = (sp_wrap_lines(text, cells, 2) > 1) ? NOTE_Y
                                                      : NOTE_Y + LINE_P;
    (void)sp_wrap(c, x, y, LINE_P, text, cells, 2, ink);
}

/* --- the SETTINGS list, in esc_stick_settings.c ------------------------ */

/** @brief The list closed, at its top, no press. */
void sp_set_reset(void);
/** @brief The list shown at its top over the session. */
void sp_set_open(void);
/** @brief The list closed; what is unsaved stays unsaved. */
void sp_set_close(void);
/** @brief Whether the list shows. @return True while it does. */
bool sp_set_shown(void);
/**
 * @brief The home tag over the list: its keypad, a choice list or the leave
 *        warning first, else the list closes.
 * @return True while the list was shown.
 */
bool sp_set_back(void);
/** @brief Every touch event while the list shows. @param evt The event. */
void sp_set_event(const touch_event_t *evt);
/** @brief Touch events were lost: the list's press drops. */
void sp_set_cancel(void);
/** @brief A frame of the list. @param dt_s The frame's time, s. */
void sp_set_tick(float dt_s);
/** @brief The list over the whole body. @param c The canvas. */
void sp_set_render(gfx_canvas_t *c);
/**
 * @brief Whether contact @p id holds a press of the list.
 * @param id The contact.
 * @return True when contact @p id holds a press of the list.
 */
bool sp_set_holds(uint8_t id);

/* --- the panel's side, in esc_stick_panel.c ----------------------------- */

/**
 * @brief The page set's init: the panel's state cleared and its controls
 *        laid out, the SETTINGS list closed.
 */
void esc_stick_panel_reset(void);

/** @brief The host's entry. */
void esc_stick_panel_enter(void);
/**
 * @brief The host is left: a run ends, the warning, the search's keyboard
 *        and the SETTINGS list close; what the list changed stays unsaved.
 */
void esc_stick_panel_leave(void);
/**
 * @brief A frame.
 * @param dt_s The frame's time, s.
 */
void esc_stick_panel_tick(float dt_s);
/**
 * @brief Touches were lost: a press that may become a tap ends, a hold
 *        ends, a key held on the keyboard or the keypad is let go with what
 *        was typed kept, and a run whose arm is not yet in force ends.
 */
void esc_stick_panel_cancel(void);

/**
 * @brief A DOWN on the session's pages, in the walk of hit().
 * @param evt The DOWN, or the press a tap replays.
 * @return True: the pages take every DOWN.
 */
bool esc_stick_panel_down(const touch_event_t *evt);

/**
 * @brief A DOWN at (x, y) lands on the ABORT of a run under way, which
 *  esc_stick_panel_down() acts on at the press.
 *
 * @param px the DOWN's x
 * @param py the DOWN's y
 * @return true when it lands on ABORT
 */
bool esc_stick_panel_safe_at(int px, int py);

/**
 * @brief The home tag in the session: the SETTINGS list's own level
 *        first (sp_set_back()); otherwise what covers the page closes, a
 *        run ends or the session climbs a level, as BACK does; from the
 *        makers it closes the session (STAGE_CLOSED).
 * @return True: it always acts.
 */
bool esc_stick_panel_back(void);

/**
 * @brief A MOVE or an UP: the search's keys and the warning's hold
 *        follow it.
 * @param evt The event.
 */
void esc_stick_panel_follow(const touch_event_t *evt);

/**
 * @brief Whether contact @p id holds the warning's hold, DONE's or a key
 *        of the search's keyboard.
 * @param id The contact.
 * @return True when contact @p id holds the warning's hold, DONE's or a key of
 *         the search's keyboard.
 */
bool esc_stick_panel_holds_press(uint8_t id);

/**
 * @brief The session opens on the makers, from the top, the search as
 *        typed; the SETTINGS list closed.
 */
void esc_stick_panel_open(void);

/**
 * @brief The panel's part of what decides which control lies under a
 *        point: the level, the pages' scrolls, what covers the page and
 *        the keyboard.
 * @param h The hash so far.
 * @return @p h hashed on with the panel's part.
 */
uint32_t esc_stick_panel_showing(uint32_t h);

/* The session's pages, on a revision not yet drawn: everything under
 * PROG_FULL_Y. */
void esc_stick_panel_render(gfx_canvas_t *c);
