/**
 * @file kst_panel.h
 * @brief The KST and Chaservo programmer's overlay on SERVO: its interface.
 *
 * The programmer for KST and Chaservo servos on the SERVO screen: a
 * session over the screen's left column, opened from its row on SERVO >
 * PROGRAM (prog_registry.h) one level down.
 *
 * The overlay draws kst_prog.h's model and turns touches into its calls.  It
 * holds no rule of its own: ranges, limits and warnings come from the model,
 * which asks protocols/kst.  Its controls are the screen's: tabs, rows, the
 * number keypad, the choice list, plus and minus keys that repeat while
 * held, the keyboard for a name, and a warning page whose button is held
 * UI_HOLD_S.
 *
 * Five tabs.  SERVO: the port, read, the servo files on the card,
 * restore and the write, a 2s hold of WRITE n VALUES.  TUNE, PULSE and
 * FAILSAFE: the editable fields.
 * LOCKED: the fields that are shown and never written by an edit.
 *
 * KST EXPERT MODE (SET_KST_EXPERT, SERVO > SETTINGS > DUT), OFF by default,
 * hides DEAD BAND, BOOST and STRETCH on TUNE, RELEASE PAIRING in MORE and
 * the LOCKED tab: four tabs, TUNE closed up.  The pages that write name
 * each hidden value they change.  A change of the mode closes every editor.
 *
 * The overlay stays open while the port holds its pin: PWM and
 * programming are exclusive states of that pin, and the home tag asks for
 * the way back first.
 *
 * The panel's control task owns the link.  It hands this a feed every frame
 * and takes the commands; the files go to the card through the caller.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "kst_prog.h"
#include "prog_registry.h"
#include "touch_types.h"
#include "ui_keypad.h"
#include "ui_text.h"
#include "ui_textkey.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The highest supply voltage a standard servo is rated for, mV: a
 *  programming voltage above it needs HV SERVO and a 2s hold. */
#define KST_PANEL_STD_MV 6000u
/** @brief Characters of a file name typed on the keyboard at most.  A file with a
 *  longer name, up to 32 characters, is listed and loaded; a line that
 *  names it shows its first 14 characters and "..". */
#define KST_PANEL_NAME_TYPED 16
/** @brief Lines a message takes at most. */
#define KST_PANEL_MSG_LINES 3
/** @brief The cells a line of the overlay takes at most: two rows of the
 *         card's 58 cells, the width ui_text.def gives every KP_ text. */
#define KST_PANEL_LINE_CELLS 116
/** @brief The bytes of a line, terminator included: KST_PANEL_LINE_CELLS
 *         cells of 2 bytes each, the most a drawn cell takes in UTF-8 (the
 *         degree sign and the German letters), and 1.  Every buffer of the
 *         overlay a text is copied into, a title and a button label as
 *         well, has this size, so no text that fits its cells is cut
 *         (test_kst_panel_texts). */
#define KST_PANEL_LINE       (2 * KST_PANEL_LINE_CELLS + 1)

/**
 * @brief Start over: closed, no servo, nothing stored.  @p area is the
 *   overlay's.
 *
 * @param area the overlay's rectangle
 */
void kst_panel_init(gfx_rect_t area);

/** @brief The SERVO screen was entered: the model's write gate closes. */
void kst_panel_screen_entry(void);

/**
 * @brief Opens the overlay and reads the programmer's options from the
 *        settings.
 */
void kst_panel_open(void);
/**
 * @brief Returns whether the overlay is open.
 * @return true when open
 */
bool kst_panel_is_open(void);
/**
 * @brief Whether nothing of this programmer is under way (prog_reg_idle()).
 * @return true with the overlay closed
 */
bool kst_panel_idle(void);

/**
 * @brief The session's way back: closes while the tester has the port,
 *        asks for the way back to PWM while it is in programming mode, and
 *        does nothing while it moves.
 */
void kst_panel_close(void);

/**
 * @brief The home tag or BACK in the session: an editor open in it (keypad,
 * list, warning, keyboard) closes as its CANCEL does; otherwise as
 * kst_panel_close(), so a port in programming asks for LEAVE first.
 */
void kst_panel_back(void);

/**
 * @brief The port is in programming, or moves: the overlay is shown.
 *
 * @return true while the overlay is shown
 */
bool kst_panel_holds_port(void);

/**
 * @brief The GPIO the port the overlay works on drives, as the feed says, or
 *  PROG_REG_NO_PIN.
 *
 * @return the GPIO number, or PROG_REG_NO_PIN
 */
uint8_t kst_panel_pin(void);

/**
 * @brief Whether a press at (@p x, @p y) lands on the PORT row's button
 *  while it reads ABORT, which acts on that press (prog_page_set_t's
 *  safe_at).
 *
 * @param x the touch's x
 * @param y the touch's y
 * @return true on ABORT
 */
bool kst_panel_safe_at(int x, int y);

/** @brief The session's hooks for its row on SERVO > PROGRAM. */
extern const prog_page_set_t kst_panel_pages;

/** @brief The screen is left: presses, holds and editors go; the port stays. */
void kst_panel_leave(void);

/**
 * @brief SERVO is left for another screen: a CONNECT on its way, its read
 *        included, is aborted and its port let go, so that no supply stays
 *        on behind the screen.  An open session, a write and a LEAVE run on.
 * @return true when a CONNECT on this bench's port was on its way
 */
bool kst_panel_servo_left(void);

/** @brief A run was stopped inside its session: the port is left once
 *         nothing runs on it and no STOP is latched (kst_prog_leave_idle()).
 *         Called after kst_panel_servo_left(), which gives up a CONNECT on
 *         its way. */
void kst_panel_run_stopped(void);

/**
 * @brief SERVO is shown again: a CONNECT it was left in that still runs
 *        goes on.
 */
void kst_panel_servo_entered(void);

/** @brief Touch events were lost: the press and its hold are dropped. */
void kst_panel_cancel(void);

/**
 * @brief Advances the overlay by one frame: the warning's hold and the key
 *        repeats.
 * @param dt_s the time since the last frame, s
 */
void kst_panel_tick(float dt_s);

/**
 * @brief True while a press that began in the overlay is on the glass.
 *
 * @param id the touch's id
 * @return true while that press is on the glass
 */
bool kst_panel_has_press(uint8_t id);

/**
 * @brief Whether any finger holds a press on the KST session now: a
 *        page that covers the session waits for its release.
 * @return true while a press is held
 */
bool kst_panel_pressed(void);

/**
 * @brief A press in the overlay's area, or the rest of one it owns.
 *
 * @param evt the touch event
 */
void kst_panel_event(const touch_event_t *evt);

void kst_panel_render(gfx_canvas_t *c);

/**
 * @brief Changes whenever a render would show something else.
 *
 * @return a counter that changes whenever a render would show something else
 */
uint32_t kst_panel_revision(void);

/**
 * @brief Changes while a warning's button fills; kst_panel_apply_rect() is
 *   where.
 *
 * @return a counter that changes while a warning's button fills
 */
uint32_t kst_panel_hold_revision(void);

/* --- the control task's side ------------------------------------------------ */

/**
 * @brief Gives the model the link task's feed for this frame and updates the
 *        overlay's revision.
 * @param f the feed
 */
void kst_panel_feed(const kst_prog_feed_t *f);
/**
 * @brief HV SERVO of the SERVO screen: off, the programming voltage stays at or
 *  below KST_PANEL_STD_MV, and one set above it goes back to
 *  KST_PROG_SUPPLY_MV.  On, it allows a voltage above KST_PANEL_STD_MV
 *  through the warning page and its hold; no such voltage is stored or
 *  loaded.
 *
 * @param on true allows a voltage above KST_PANEL_STD_MV, through the warning
 *   page
 */
void kst_panel_set_hv(bool on);
/**
 * @brief The bench is armed or asked to arm: CONNECT and every operation that
 *  sends frames are refused with KST_PROG_MSG_NEED_DISARM.  No screen
 *  takes an arm while kst_panel_holds_port(): ARM on the SERVO and MOTOR
 *  screens takes no press, and the ESC stick programmer starts no run.
 *
 * @param armed true when the bench is armed or asked to arm
 */
void kst_panel_bench_armed(bool armed);
/**
 * @brief True once after the overlay was opened or one of its actions tapped
 *  with a feed: the caller, which has the card, looks at the slot, mounts
 *  a card put in or swapped and lets one taken out go.
 *
 * @return true once, after the overlay opened or one of its actions was
 *   tapped with a feed
 */
bool kst_panel_card_look(void);
/**
 * @brief The caller's look at the card slot now: true while a card is
 *        mounted.  Called at WRITE n VALUES' press and as its 2s hold
 *        completes, so a card pulled under the hold is found before the
 *        write goes.  Kept over kst_panel_init().  NULL, the default, reads
 *        the last feed's card (kst_prog_feed_t::card).
 *
 * @param fn the look; NULL for the feed's card
 */
void kst_panel_card_check(bool (*fn)(void));
/**
 * @brief Takes the next command for the link task.
 * @param out the command
 * @return true when a command was taken
 */
bool kst_panel_take(kst_prog_cmd_t *out);
/**
 * @brief The gate the task that owns the link module claims each START at
 *  (kst_prog_gate_set()).  Kept over kst_panel_init().  NULL for none.
 *
 * @param g the gate; NULL for none
 */
void kst_panel_gate(kst_prog_gate_t *g);
/**
 * @brief The servo files: a request for the task that has the card, and what it
 *  made of it (kst_card_run()).
 *
 * @param out receives the request
 * @return true when a request was waiting
 */
bool kst_panel_card_take(kst_prog_card_req_t *out);
/**
 * @brief Gives the model the outcome of a card operation.
 * @param done the outcome
 */
void kst_panel_card_done(const kst_prog_card_done_t *done);
/**
 * @brief Takes the name of the file the card is to hold; the text itself is
 *        copied into @p out.
 * @param out buffer written to
 * @param n size of @p out, bytes
 * @return the length written
 */
size_t kst_panel_file_take(char *out, size_t n);
/**
 * @brief Gives the model the result of the file write the card made.
 * @param ok true when the card wrote the file
 */
void kst_panel_file_done(bool ok);
/**
 * @brief Loads the text of a servo file the card read into the draft.
 * @param text the file's text
 * @param len the length of @p text, bytes
 * @return true when the model took the file
 */
bool kst_panel_file_load(const char *text, size_t len);
/**
 * @brief The same for the file of a card mounted after the start.  A record the
 *  model holds already stands, before and after the read that follows the
 *  interrupted write: the text is not used then, and false is returned
 *  with nothing said.
 *
 * @param text the file's text
 * @param len the length of @p text, bytes
 * @return true when the model took the file
 */
bool kst_panel_file_late(const char *text, size_t len);

/* --- the limit run's sessions (servo_limrun.h) ------------------------------- */

/*
 * A limit run lowers LEFT ANGLE and RIGHT ANGLE through the model the
 * overlay holds, a session at a time: CONNECT with its read, one write,
 * LEAVE.  Each call starts the step and kst_panel_run_poll() says how it
 * ended.  The run's start, held for 2s, is the operator's consent: no
 * warning page is shown and the soft rules a value breaks are confirmed.
 * The rest is the model's: the hard rules, the file the first write of a
 * session saves (none for a later session of the run: kst_prog_run_hold()),
 * the journal, the read back of every write.
 */

/** @brief The state of one step of a limit run's session. */
typedef enum {
    KST_PANEL_RUN_NONE = 0,  /**< no step asked, or its end taken          */
    KST_PANEL_RUN_BUSY,      /**< the step runs: CONNECT, write or LEAVE   */
    KST_PANEL_RUN_OK,        /**< once: the step ended as asked           */
    KST_PANEL_RUN_FAILED,    /**< once: it did not                         */
} kst_panel_run_t;

/**
 * @brief The programmer's port is in PWM with no operation under way: a run's
 *  CONNECT can start.
 *
 * @return true when CONNECT can start
 */
bool kst_panel_run_ready(void);
/** @brief A run begins: no write of it yet. */
void kst_panel_run_begin(void);
/** @brief The next CONNECT is a probe (kst_prog_probe()).
 *  @param probe a silent servo is an answer */
void kst_panel_run_probe(bool probe);
/** @brief CONNECT on the SERVO screen's port.  With @p supply the session
 *         asks for @p mv and @p ma in place of the page's own;
 *         kst_panel_run_end() puts the page's back.
 *  @param supply true: the session asks for @p mv and @p ma
 *  @param mv     the programming voltage, mV
 *  @param ma     the current limit, mA
 *  @return KST_PROG_MSG_NONE when taken, else the refusal */
kst_prog_msg_id_t kst_panel_run_connect(bool supply, uint16_t mv,
                                        uint16_t ma);
/**
 * @brief Write LEFT ANGLE @p left and RIGHT ANGLE @p right and nothing else.
 *  The run's first write holds the servo as read (kst_prog_run_hold()).
 *
 * @param left LEFT ANGLE
 * @param right RIGHT ANGLE
 * @return KST_PROG_MSG_NONE when taken, else the refusal
 */
kst_prog_msg_id_t kst_panel_run_write(uint16_t left, uint16_t right);
/**
 * @brief Write PULSE LOWER and PULSE UPPER and nothing else; as
 *        kst_panel_run_write() otherwise.
 * @param lower_dus PULSE LOWER, 0.1us
 * @param upper_dus PULSE UPPER, 0.1us
 * @return as kst_panel_run_write()
 */
kst_prog_msg_id_t kst_panel_run_pulses(uint16_t lower_dus, uint16_t upper_dus);
/**
 * @brief Write NEUTRAL and nothing else; as kst_panel_run_write() otherwise.
 *        NEUTRAL lies in two registers: cut between their writes, the servo
 *        holds a third value, and the journal of the write stands.
 * @param neutral_dus NEUTRAL, 0.1us
 * @return as kst_panel_run_write()
 */
kst_prog_msg_id_t kst_panel_run_neutral(uint16_t neutral_dus);
/**
 * @brief NEUTRAL as the servo holds it, by a read that stands.
 * @param raw receives the register
 * @return false without a servo read, during a write, and while the servo may
 *         hold part of a write (kst_prog_in_doubt())
 */
bool kst_panel_run_neutral_now(uint16_t *raw);
/**
 * @brief LEAVE.
 *
 * @return KST_PROG_MSG_NONE when taken, else the refusal
 */
kst_prog_msg_id_t kst_panel_run_leave(void);
kst_panel_run_t kst_panel_run_poll(void);
/**
 * @brief Whether the CONNECT of kst_panel_run_connect() ended with no servo
 *        answering.
 *
 * True when the programmer's last message is KST_SES_ERR_NO_SERVO and was
 * said after that call.  A message left from before it does not count.
 *
 * @return True for a CONNECT of a servo that is no KST or Chaservo, or not
 *         powered; false otherwise.
 */
bool kst_panel_run_no_servo(void);
/**
 * @brief The servo as read.
 * @param angle out: its two angles; filled also when false is returned,
 *        where a servo was read
 * @param lo out: the value both angles take by the hard rules, at least
 * @param hi out: and at most
 * @param reversion out: REVERSION
 * @param type out: its 20k_sel, 0 or 1, as read
 * @param pulse_dus out: NEUTRAL, PULSE LOWER and PULSE UPPER in 0.1us, 0
 *        for one not shown
 * @return false with none read, or one that is not editable (no KST or
 *         Chaservo servo, in doubt)
 */
bool kst_panel_run_servo(uint16_t angle[2], uint16_t *lo, uint16_t *hi,
                         bool *reversion, unsigned *type,
                         uint16_t pulse_dus[3]);
/**
 * @brief The file that holds the servo as the run found it; "" for none.
 *
 * @return the file name; "" for none
 */
const char *kst_panel_run_backup(void);
/** @brief The run is over: the programming voltage and current go back to the
 *  operator's.  The servo as the run found it stays held for RESTORE. */
void kst_panel_run_end(void);
/**
 * @brief The programming voltage and current a run without its own supply
 *        takes, read from the settings now as the page's opening reads
 *        them: SET_SERVO_PROG_V held to a standard servo's (at most
 *        KST_PANEL_STD_MV) and the port's lowest, SET_SERVO_PROG_I, PROG
 *        WAIT.  The model takes them unless a session holds the port.
 * @param mv Receives the voltage, mV.
 * @param ma Receives the current limit, mA.
 */
void kst_panel_run_options(uint16_t *mv, uint16_t *ma);
/**
 * @brief The programming voltage the settings hold, as
 *        kst_panel_run_options() takes it; nothing is changed.
 * @return It, mV.
 */
uint16_t kst_panel_run_mv(void);

/* --- for the tests ------------------------------------------------------------ */

kst_prog_t *kst_panel_model(void);

/**
 * @brief A message as the overlay writes it, in the language in force.  Returns
 * the lines used, 0 for no message.
 *
 * @param m the message
 * @param out receives the lines
 * @return the lines used; 0 for no message
 */
int kst_panel_message_lines(const kst_prog_msg_t *m,
                            char out[KST_PANEL_MSG_LINES][KST_PANEL_LINE]);

/**
 * @brief The rows of 10 x 20 cells a line of a message, a note or a
 *        warning page takes, wrapped at a space to the overlay's width less
 *        10px a side, one cell a row at least (before kst_panel_init(),
 *        say): 60 cells a row on SERVO's left card of 620px.
 * @param s the line
 * @return its rows, 0 for an empty line
 */
int kst_panel_text_rows(const char *s);

/**
 * @brief The line a rule's refusal or warning shows.
 *
 * @param rule the rule number
 * @return the line; NULL for an unknown rule
 */
const char *kst_panel_rule_text(unsigned rule);

/**
 * @brief The session as KST's screen shows it beside the session: the
 *        supply CONNECT switches, the port held, the servo read, WRITE n
 *        VALUES.
 * @param out receives it
 */
void kst_panel_session(prog_session_t *out);

/**
 * @brief The footer's WRITE n VALUES, its 2s hold completed: what the
 *        completed hold of the session's own does, from any tab -- the
 *        write of the edits on the next tick, so that a touch loss
 *        drained before it cancels the write, or the refusal said then.
 *        Nothing while an editor or a press is in the session, or while
 *        the session takes no write.
 * @return whether the write was asked for
 */
bool kst_panel_write_go(void);

/**
 * @brief Says in the session's message why it refuses a write of the
 *        edits now, whatever the write gate: the footer's WRITE n VALUES
 *        starts no hold then.
 * @return true when the write is refused
 */
bool kst_panel_write_refused(void);

/*
 * Where things are, for a test's taps.  Rows by page, row and column, as
 * each row sits with KST EXPERT MODE ON; with it OFF a page's rows close up
 * and the rectangles follow.  A coordinate no row has, and a row KST EXPERT
 * MODE OFF hides, gives an empty rectangle (value, step), false (live) or
 * NULL (button, label).  Every control is UI_TAP_MIN (48px) tall or
 * more and a control at the foot ends 4px above the alert band.
 */
/**
 * @brief A tab, an equal share of the row, 48px tall: a
 *        fifth, a quarter with KST EXPERT MODE OFF.
 * @param page the tab, PG_SERVO to PG_LOCKED; another is the first
 * @return its rectangle; empty for LOCKED with KST EXPERT MODE OFF
 */
gfx_rect_t kst_panel_tab_rect(int page);
/**
 * @brief A row's value: 150px, a wide row's 260px less its keys.
 * @param page the tab
 * @param row the row, from the top
 * @param col the column, 0 or 1
 * @return its rectangle; empty for no such row
 */
gfx_rect_t kst_panel_value_rect(int page, int row, int col);
/**
 * @brief A stepped row's minus or plus key, 56 x 48px.
 * @param page the tab
 * @param row the row, from the top; column 0
 * @param up the plus key; else the minus key
 * @return its rectangle; empty for no such row
 */
gfx_rect_t kst_panel_step_rect(int page, int row, bool up);
/**
 * @brief A list's entry, 48px tall at a 56px pitch under the title; two
 *        to a row, in order, when one column above CANCEL does not hold
 *        the list, an entry wider than a column on a row of its own.
 * @param i the entry, from 0
 * @return its rectangle; empty for no such entry
 */
gfx_rect_t kst_panel_choice_rect(int i);
/** @brief A list's CANCEL, 150 x 48px at the foot's right.
 *  @return its rectangle */
gfx_rect_t kst_panel_choice_cancel_rect(void);
/** @brief A warning page's hold button, 300 x 56px at the foot's left;
 *         on the LEAVE page that lists unwritten edits up to 20px left of
 *         BACK, 380px wide on a card of 620px.
 *  @return its rectangle */
gfx_rect_t kst_panel_apply_rect(void);
/** @brief A warning page's CANCEL, 180 x 56px at the foot's right.
 *  @return its rectangle */
gfx_rect_t kst_panel_cancel_rect(void);
/**
 * @brief Gives the keypad of the overlay.
 *
 * @return the keypad
 */
ui_keypad_t *kst_panel_keypad(void);
/**
 * @brief Gives the keyboard of the overlay.
 *
 * @return the keyboard
 */
ui_textkey_t *kst_panel_textkey(void);

/**
 * @brief What is open over the page: 0 none, 1 keypad, 2 choice list, 3 warning,
 *  4 the keyboard for a file's name.
 *
 * @return 0, 1, 2, 3 or 4, as above
 */
int kst_panel_editor(void);

/**
 * @brief The tab shown.
 * @return 0 SERVO, 1 TUNE, 2 PULSE, 3 FAILSAFE, 4 LOCKED (with KST EXPERT
 *         MODE ON only)
 */
int kst_panel_page(void);

/**
 * @brief Line @p i of the open warning page, entry @p i of the open list; NULL
 *  past the last and while none is open.
 *
 * @param i the line or entry, from 0
 * @return the text; NULL past the last or with none open
 */
const char *kst_panel_warning_line(int i);
/**
 * @brief The level line @p i of the open warning page is drawn in: a
 *  kst_prog_level_t; KST_PROG_INFO past the last.
 *
 * @param i the line, from 0
 * @return the level
 */
int kst_panel_warning_level(int i);
/**
 * @brief The open warning page's hold button label.
 * @return the label; NULL with no page open
 */
const char *kst_panel_apply_label(void);
/**
 * @brief The open warning page's other button: BACK on the LEAVE page that
 *        lists unwritten edits, CANCEL on every other page.
 * @return the label; NULL with no page open
 */
const char *kst_panel_cancel_label(void);
/**
 * @brief Line @p i, 0 or 1, of what stands on the SERVO tab until it is dealt
 *  with; NULL where there is none.
 *
 * @param i 0 or 1
 * @return the line; NULL where there is none
 */
const char *kst_panel_standing_line(int i);
/**
 * @brief The control of the row at @p page, @p row, @p col takes a tap now.
 *
 * @param page the tab
 * @param row the row, from the top
 * @param col the column, 0 or 1
 * @return true when the control takes a tap
 */
bool kst_panel_row_live(int page, int row, int col);
/**
 * @brief The SERVO tab's line @p i under its rows: 0 the port's state, 1 what
 *  explains it; NULL where the tab draws none.
 *
 * @param i 0 or 1
 * @return the line; NULL where the tab draws none
 */
const char *kst_panel_status_line(int i);
/**
 * @brief The text on the button of the row at @p page, @p row, @p col.
 *
 * @param page the tab
 * @param row the row, from the top
 * @param col the column, 0 or 1
 * @return the text; NULL for no such row
 */
const char *kst_panel_button(int page, int row, int col);
/**
 * @brief What the port's button on the SERVO tab reads now: CONNECT, LEAVE
 *        or ABORT.
 *
 * @return the text's id
 */
ui_text_id_t kst_panel_port_text(void);
/**
 * @brief The label of the row at @p page, @p row, @p col as it is drawn now;
 *        for the SERVO tab's head (row 0) its first line.
 *
 * @param page the tab
 * @param row the row, from the top
 * @param col the column, 0 or 1
 * @return the label; NULL for no such row
 */
const char *kst_panel_label(int page, int row, int col);
/**
 * @brief Line @p i of the SERVO tab's head, beside CONNECT: 0 the port
 *        and its GPIO (`GPIO 13 PROG PORT 1`, `NO PROG PORT SET` while
 *        none is bound), 1 the supply CONNECT sets (`PD MINI  5.0V
 *        1000mA`, `5V FIXED` on the carrier, `SUPPLY AS IT IS` where the
 *        operator powers the servo).
 *
 * @param i the line, 0 or 1
 * @return the line; NULL for none
 */
const char *kst_panel_head_line(int i);
/**
 * @brief Gives an entry of the open list.
 *
 * @param i the entry, from 0
 * @return its label; NULL past the last or with no list open
 */
const char *kst_panel_choice_label(int i);
/**
 * @brief The open list's title; NULL while none is open.
 *
 * @return the title; NULL while none is open
 */
const char *kst_panel_choice_title(void);

/**
 * @brief The pages the open tab's notes take: 1 when they fit above the
 *  bottom line, the last message; a tap on the notes shows the next.
 *
 * @return the pages, at least 1
 */
int kst_panel_note_pages(void);

/**
 * @brief The notes' area, a tap on which shows the next page.
 * @return the area; empty while the notes take one page or the bottom line
 *         leaves them no row
 */
gfx_rect_t kst_panel_notes_rect(void);

/**
 * @brief The notes' page shown, from 0.
 *
 * @return the page, from 0
 */
int kst_panel_note_page(void);

/**
 * @brief The @p i-th note on the page shown, from the top; NULL past the
 *   last.
 *
 * @param i the note, from 0
 * @return its text; NULL past the last
 */
const char *kst_panel_shown_note(int i);

/**
 * @brief The lines of the last message drawn under the notes.
 *
 * @return the lines, 0 for none
 */
int kst_panel_shown_message_lines(void);

/**
 * @brief The rows the notes and the message of the page shown are drawn in,
 *  across the area; empty for none.
 *
 * @return the rectangle; empty for none
 */
gfx_rect_t kst_panel_notes_drawn(void);

#ifdef __cplusplus
}
#endif
