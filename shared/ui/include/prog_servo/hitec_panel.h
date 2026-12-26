/**
 * @file hitec_panel.h
 * @brief The overlay of the programmer for servos by Hitec on SERVO: its
 *        interface.
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos this overlay works with.
 *
 * A session over the SERVO screen's left column, opened from its row on
 * SERVO > PROGRAM (prog_registry.h) one level down.  It draws hitec_prog.h's
 * model and turns touches into its calls.  Its controls are the screen's:
 * tabs, rows, the number keypad, the choice list and a page whose button is
 * held UI_HOLD_S.
 *
 * Five tabs.  SERVO: the port and the pin it drives, the series, the read,
 * the programming voltage and current, CLEAR after a stop.  MOTION, TRAVEL,
 * PROTECT and INFO: the servo's values, the rows of the series in use; a
 * decoded value shows its stored value beside it, and a stored value that
 * fits no encoding shows raw.  A writable value takes a tap: its list or
 * the keypad edits the draft, and an edit is marked `*`.  The SERVO tab's
 * WRITE n VALUES writes the edits to the servo after its own hold of
 * UI_HOLD_S; RESTORE and MORE's REPAIR CHECKSUM and FACTORY DEFAULT write
 * from a page held UI_HOLD_S (hitec_prog.h).  FILES lists the servo files of the card, saves
 * the servo under a name typed on the keyboard and loads a file into the
 * draft.
 *
 * The overlay stays open while the port is held, by this panel or by
 * another session: PWM and programming are exclusive states of the pin,
 * and the home tag asks for LEAVE, or for RELEASE PORT, first.
 *
 * The panel's control task owns the link.  It hands this a feed every frame
 * and takes the commands.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "hitec_prog.h"
#include "prog_registry.h"
#include "touch_types.h"
#include "ui_keypad.h"
#include "ui_text.h"
#include "ui_textkey.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Lines a message takes at most, and the bytes of one. */
#define HITEC_PANEL_MSG_LINES 2
/** @brief The bytes of one line of a message, a note or a page. */
#define HITEC_PANEL_LINE      128

/** @brief The tabs. */
typedef enum {
    HITEC_PANEL_SERVO = 0, /**< SERVO: the port, the read, the servo files
                                and the write */
    HITEC_PANEL_MOTION,    /**< MOTION: speed and dead band, with the soft
                                start or the resolution of the series */
    HITEC_PANEL_TRAVEL,    /**< TRAVEL: neutral, end points and direction; a
                                D-series servo has FIND and MOVE here */
    HITEC_PANEL_PROTECT,   /**< PROTECT: fail-safe and overload protection,
                                with the smart sense of the D series */
    HITEC_PANEL_INFO,      /**< INFO: model, version and other values that
                                are read and not written */
    HITEC_PANEL_PAGES      /**< the number of tabs */
} hitec_panel_page_t;

/**
 * @brief Start over: closed, nothing held, laid out in @p area.
 * @param area the overlay's area, body pixels
 */
void hitec_panel_init(gfx_rect_t area);
/** @brief The SERVO screen was entered: the options are read from the
 *         settings, and the model's write gate shuts. */
void hitec_panel_screen_entry(void);
/** @brief Opens the overlay. */
void hitec_panel_open(void);
/**
 * @brief Whether the overlay is open.
 * @return true when open
 */
bool hitec_panel_is_open(void);
/**
 * @brief Whether nothing of this programmer is under way (prog_reg_idle()).
 * @return true with the overlay closed
 */
bool hitec_panel_idle(void);
/** @brief The session's way back: closes while the port is not held; asks
 *         for LEAVE on this panel's port and for RELEASE PORT on
 *         another's. */
void hitec_panel_close(void);
/** @brief The home tag or BACK: an editor closes as its CANCEL does,
 *         otherwise as hitec_panel_close(). */
void hitec_panel_back(void);
/**
 * @brief A port is held, by this panel or another session, or a request
 *        is on its way: the overlay is shown, no other row on the port
 *        opens and the bench takes no arm.
 * @return true while held
 */
bool hitec_panel_holds_port(void);
/**
 * @brief Whether this panel's CONNECT opened the port: FILES takes a
 *        press and AFTER STOP stands beside READ ALL; SERIES stands there
 *        until then, a request on its way included.
 * @return true while the port is this panel's
 */
bool hitec_panel_files_shown(void);
/**
 * @brief The GPIO the port the overlay names drives.
 * @return the pin, or PROG_REG_NO_PIN
 */
uint8_t hitec_panel_pin(void);
/**
 * @brief Whether a press at (@p x, @p y) lands on a control of the session
 *        that stops and acts on that press: MOVE SERVO's value while the
 *        loop is on, the FIND STOP key whose side searches, or the PORT
 *        row's button while it reads ABORT (prog_page_set_t's safe_at).
 * @param x the column, px
 * @param y the row, px
 * @return true on such a control
 */
bool hitec_panel_safe_at(int x, int y);
/** @brief The session's hooks for its row on SERVO > PROGRAM. */
extern const prog_page_set_t hitec_panel_pages;
/** @brief The screen is left: presses and editors go; the port stays. */
void hitec_panel_leave(void);
/** @brief SERVO is left for another screen: a CONNECT on its way, its
 *         read included, is aborted and its port closed, so that no supply
 *         stays on behind the screen.  An open session, a write and a LEAVE
 *         run on.
 *  @return true when a CONNECT on this bench's port was on its way */
bool hitec_panel_servo_left(void);
/** @brief Touch events were lost: the press and its hold are dropped. */
void hitec_panel_cancel(void);
/**
 * @brief One frame: the hold of a page.
 * @param dt_s the time since the last frame, s
 */
void hitec_panel_tick(float dt_s);
/**
 * @brief Whether a press that began in the overlay is on the glass.
 * @param id the touch id
 * @return true for the overlay's press
 */
bool hitec_panel_has_press(uint8_t id);

/**
 * @brief Whether any finger holds a press on the HITEC session now: a
 *        page that covers the session waits for its release.
 * @return true while a press is held
 */
bool hitec_panel_pressed(void);
/**
 * @brief A press in the overlay's area, or the rest of one it owns.
 * @param evt the event
 */
void hitec_panel_event(const touch_event_t *evt);
/**
 * @brief Draws the overlay.
 * @param c the canvas
 */
void hitec_panel_render(gfx_canvas_t *c);
/**
 * @brief Changes whenever a render would show something else.
 * @return the revision
 */
uint32_t hitec_panel_revision(void);
/**
 * @brief Changes while a page's hold fills; hitec_panel_apply_rect() is
 *        where.
 * @return the hold's revision
 */
uint32_t hitec_panel_hold_revision(void);

/* --- the control task's side ------------------------------------------- */

/**
 * @brief The link task's feed for this frame.
 * @param f the feed
 */
void hitec_panel_feed(const hitec_prog_feed_t *f);
/**
 * @brief The next command for the link task.
 * @param out the command
 * @return true when one was taken
 */
bool hitec_panel_take(hitec_prog_cmd_t *out);
/**
 * @brief The gate the link task claims each command at; kept over
 *        hitec_panel_init().  NULL for none.
 * @param g the gate
 */
void hitec_panel_gate(hitec_prog_gate_t *g);
/**
 * @brief The bench is armed or asked to arm: CONNECT, READ ALL and every
 *        write are refused.
 * @param armed true while it is
 */
void hitec_panel_bench_armed(bool armed);
/**
 * @brief The record's text for the card (hitec_prog_file_take()).
 * @param out receives the text
 * @param n   bytes at @p out
 * @return its length; 0 for none
 */
size_t hitec_panel_file_take(char *out, size_t n);
/**
 * @brief How the card took it (hitec_prog_file_done()).
 * @param ok true when the card holds it whole
 */
void hitec_panel_file_done(bool ok);
/**
 * @brief The next request of the servo files for the card's side
 *        (hitec_prog_card_take()).
 * @param out receives it
 * @return true when one was taken
 */
bool hitec_panel_card_take(hitec_card_req_t *out);
/**
 * @brief The card's side's answer (hitec_prog_card_done()).
 * @param d the answer
 */
void hitec_panel_card_done(const hitec_card_done_t *d);
/**
 * @brief Whether a tap asked the panel to look at the card slot since the
 *        last call: CONNECT, FILES, RESTORE, MORE and the write row.  The
 *        ask is cleared.
 * @return true once per ask
 */
bool hitec_panel_card_look(void);
/**
 * @brief The caller's look at the card slot now: true while a card is
 *        mounted.  Called at WRITE n VALUES' press and as its 2s hold
 *        completes, so a card pulled under the hold is found before the
 *        write goes.  Kept over hitec_panel_init().  NULL, the default,
 *        reads the last feed's card (hitec_prog_feed_t::card).
 * @param fn the look; NULL for the feed's card
 */
void hitec_panel_card_check(bool (*fn)(void));
/**
 * @brief The record's text as the card held it at the start
 *        (hitec_prog_file_load()).
 * @param text the text
 * @param len  its length in bytes
 * @return false for a text that does not parse
 */
bool hitec_panel_file_load(const char *text, size_t len);

/* --- for the tests and the renderer ------------------------------------ */

/**
 * @brief The model.
 * @return the programmer's state
 */
hitec_prog_t *hitec_panel_model(void);

/**
 * @brief The HITEC settings changed elsewhere, such as in HITEC's SETTINGS
 *        list: the next CONNECT takes their series and supply.  A session
 *        that holds the port keeps its series (hitec_prog_series_set()).
 */
void hitec_panel_settings_changed(void);

/**
 * @brief The session as HITEC's screen shows it beside the session: the
 *        supply CONNECT switches, the port held, the servo read, WRITE n
 *        VALUES.
 * @param out receives it
 */
void hitec_panel_session(prog_session_t *out);

/**
 * @brief The footer's WRITE n VALUES, its 2s hold completed: what the
 *        completed hold of the session's own does, from any tab -- the
 *        write of the edits on the next tick, so that a touch loss
 *        drained before it cancels the write, or the refusal said then.
 *        Nothing while an editor or a press is in the session, or while
 *        the session takes no write.
 * @return whether the write was asked for
 */
bool hitec_panel_write_go(void);
/**
 * @brief Says in the session's message why it refuses a write of the
 *        edits now, the write gate left out: the footer's WRITE n VALUES
 *        starts no hold then.
 * @return true when the write is refused
 */
bool hitec_panel_write_refused(void);
/**
 * @brief A tab, one fifth of the row, 48px tall.
 * @param page hitec_panel_page_t
 * @return its rectangle
 */
gfx_rect_t hitec_panel_tab_rect(int page);
/**
 * @brief The control of a row: a button, or the box of a value.
 * @param page the tab
 * @param row  the row, from the top
 * @param col  the column, 0 or 1
 * @return its rectangle; empty for no row there in the series shown
 */
gfx_rect_t hitec_panel_value_rect(int page, int row, int col);
/**
 * @brief A -/+ key of a position row while MOVE SERVO is on.
 * @param page the tab
 * @param row  the row
 * @param plus true for +
 * @return its rectangle; empty for a row with no keys now
 */
gfx_rect_t hitec_panel_step_rect(int page, int row, bool plus);
/**
 * @brief A key of the FIND STOP row on TRAVEL.
 * @param right true for RIGHT END's
 * @return its rectangle; empty while the row is not shown
 */
gfx_rect_t hitec_panel_find_rect(bool right);
/**
 * @brief The band's hint the open hold page gives a release before 2s.
 * @return its ui_text_id_t; -1 with no page open
 */
int hitec_panel_page_hint(void);
/**
 * @brief The label of a row as it is drawn now.
 * @param page the tab
 * @param row  the row
 * @param col  the column
 * @return the label; NULL for no row there
 */
const char *hitec_panel_label(int page, int row, int col);
/**
 * @brief The text in the control of a row: a button's, or the value.
 * @param page the tab
 * @param row  the row
 * @param col  the column
 * @return the text; NULL for no row there
 */
const char *hitec_panel_value(int page, int row, int col);
/**
 * @brief What the port's button on the SERVO tab reads now: CONNECT, LEAVE,
 *        ABORT, WAIT or RELEASE PORT.
 * @return the text's id
 */
ui_text_id_t hitec_panel_port_text(void);
/**
 * @brief Whether the control of a row takes a tap now.
 * @param page the tab
 * @param row  the row
 * @param col  the column
 * @return true when live
 */
bool hitec_panel_row_live(int page, int row, int col);
/**
 * @brief Line @p i of the SERVO tab's head: 0 the port, the pin and the
 *        series, 1 the receive mode and the supply CONNECT asks.
 * @param i the line
 * @return the line; NULL past the last
 */
const char *hitec_panel_port_line(int i);
/**
 * @brief The notes of the tab shown, every page of them, from the top,
 *        then the bottom line's message lines.
 * @param i the line
 * @return the line; NULL past the last
 */
const char *hitec_panel_note(int i);
/**
 * @brief Where the notes page shown and the bottom line stand, from the
 *        first note row drawn to the foot (sprog_notes_shown()).
 * @return the rectangle; empty when neither is drawn
 */
gfx_rect_t hitec_panel_notes_drawn(void);
/**
 * @brief A message's lines, in the language in force.
 * @param m   the message
 * @param out receives the lines
 * @return the lines used, 0 for no message
 */
int hitec_panel_message_lines(const hitec_prog_msg_t *m,
                              char out[HITEC_PANEL_MSG_LINES]
                                      [HITEC_PANEL_LINE]);
/**
 * @brief The rows of 10 x 20 cells a line takes, wrapped at a space to the
 *        overlay's width less 10px a side: 60 cells on SERVO's left card.
 * @param s the line
 * @return its rows, 0 for an empty line
 */
int hitec_panel_text_rows(const char *s);
/**
 * @brief What is open over the page.
 * @return 0 none, 1 keypad, 2 choice list, 3 a hold page, 4 the keyboard
 */
int hitec_panel_editor(void);
/**
 * @brief The tab shown.
 * @return hitec_panel_page_t
 */
int hitec_panel_page(void);
/**
 * @brief Entry @p i of the open list, 48px tall at a 56px pitch: up to 5
 *        one to a line, more two to a line (sprog_list_rect()).
 * @param i the entry
 * @return its rectangle
 */
gfx_rect_t hitec_panel_choice_rect(int i);
/**
 * @brief The open list's entry @p i.
 * @param i the entry
 * @return its label; NULL past the last or with no list open
 */
const char *hitec_panel_choice_label(int i);
/**
 * @brief The open list's title.
 * @return the title; NULL with no list open
 */
const char *hitec_panel_choice_title(void);
/**
 * @brief A list's CANCEL, 150 x 48px at the foot's right.
 * @return its rectangle
 */
gfx_rect_t hitec_panel_choice_cancel_rect(void);
/**
 * @brief A hold page's button, 300 x 56px at the foot's left; on the LEAVE
 *        page that lists unwritten edits up to 20px left of BACK, 380px
 *        wide on a card of 620px.
 * @return its rectangle
 */
gfx_rect_t hitec_panel_apply_rect(void);
/**
 * @brief A hold page's CANCEL, 180 x 56px at the foot's right.
 * @return its rectangle
 */
gfx_rect_t hitec_panel_cancel_rect(void);
/**
 * @brief Line @p i of the open hold page, its title first.
 * @param i the line
 * @return the line; NULL past the last or with no page open
 */
const char *hitec_panel_page_line(int i);
/**
 * @brief The open hold page's button label.
 * @return the label; NULL with no page open
 */
const char *hitec_panel_apply_label(void);
/**
 * @brief The open hold page's other button: BACK on the LEAVE page that
 *        lists unwritten edits, CANCEL on every other page.
 * @return the label; NULL with no page open
 */
const char *hitec_panel_cancel_label(void);
/**
 * @brief The keypad.
 * @return the overlay's keypad
 */
ui_keypad_t *hitec_panel_keypad(void);
/**
 * @brief The keyboard of a new file's name.
 * @return the overlay's keyboard
 */
ui_textkey_t *hitec_panel_textkey(void);

#ifdef __cplusplus
}
#endif
