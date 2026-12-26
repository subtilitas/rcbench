/**
 * @file kst_panel_int.h
 * @brief The seam between the files of the KST and Chaservo programmer's
 *        overlay.
 *
 * The private seam between the files of the programmer's overlay for KST
 * and Chaservo servos: kst_panel.c, the state, the rows, the helpers and
 * the caller's side; kst_panel_text.c, the texts of the messages;
 * kst_panel_warn.c, the warning pages; kst_panel_edit.c, the editors and
 * the actions; kst_panel_touch.c, the presses; kst_panel_run.c, the limit
 * run's sessions; and kst_panel_draw.c, the notes and the pages drawn.
 * The layout they draw on, the rows, the state they read and write, and
 * the functions one calls of another, prefixed kpn_.  The overlay draws
 * and takes its presses through the servo programmers' frame (sprog.h),
 * k.f: the tabs, the rows, the head, the notes, the presses and holds,
 * the keypad, the keyboard, the list and the hold page.  Nothing outside
 * these seven files includes this header; the interface is kst_panel.h.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "kst_panel.h"
#include "kst_prog.h"
#include "port_name.h"
#include "servo_orig_keep.h"
#include "sprog.h"
#include "touch_types.h"
#include "ui_card_text.h"
#include "ui_keypad.h"
#include "ui_layout.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_textkey.h"
#include "ui_widgets.h"

/* ------------------------------------------------------------------ geometry */

/** @brief WRITE n VALUES, a row with no label: 22 cells, "20 WERTE
 *         SCHREIBEN" and room, as the Hitec programmer's.  Every other
 *         size is the frame's (sprog.h). */
#define WRITE_W  220

enum {
    PG_SERVO = 0, /**< SERVO tab: PORT, SERVO, TYPE, FILES, MORE, RESTORE, WRITE */
    PG_TUNE, /**< TUNE tab: DEAD BAND, MAX. DUTY, BOOST, STRETCH, SOFT START, speed */
    PG_PULSE, /**< PULSE tab: NEUTRAL, pulse limits, angles, REVERSION */
    PG_FAILSAFE, /**< FAILSAFE tab: move on signal loss, position, delay */
    PG_LOCKED, /**< LOCKED tab: read-only rows, shown with KST EXPERT MODE ON */
    PG_COUNT
};

enum {
    K_FIELD = 0, /**< a servo field: a tap opens its editor */
    K_STEP, /**< a field with -, the value and + */
    K_LOCKED, /**< a field shown; it takes no press */
    K_ACT /**< an action button, A_* in @c what */
};

/** @brief The show bit of the rows and the tab KST EXPERT MODE ON shows:
 *         DEAD BAND, BOOST, STRETCH and the LOCKED tab (sprog_row_t.show). */
#define KST_SHOW_EXPERT 0x01u

enum {
    A_PORT = 0, /**< CONNECT or LEAVE of the port, with its head */
    A_READ, /**< reads the servo */
    A_FILES, /**< the files list on the card */
    A_RESTORE, /**< the restore sources */
    A_MORE, /**< the list of supply and edit options */
    A_WRITE, /**< WRITE n VALUES, a 2s hold */
    A_TYPE /**< the servo type list */
};

/**
 * @brief One row of the overlay: where it sits, what its control does and
 *        what it is called.
 */
typedef struct {
    uint8_t page,                           /**< page the row is on, PG_*                */
            row,                            /**< row on the page, from 0                 */
            col,                            /**< column in the row: 0 left, 1 right      */
            wide,                           /**< 1 for a row that takes both columns     */
            kind,                           /**< K_*: how the control behaves            */
            what;                           /**< kst_field_id_t of the field, or A_* for an action */
    int16_t label;                      /**< ui_text_id_t of the label, or -1 to use name */
    const char *name;                   /**< the field's name, as the vendor's tool has it */
} row_t;

/** @brief The rows of the five pages, in kst_panel.c, and their count. */
#define ROW_COUNT 33
/** @brief The overlay's rows, ROW_COUNT of them. */
extern const row_t kpn_rows[ROW_COUNT];

/** @brief A soft limit's words, by rule, in kst_panel_text.c. */
extern const int16_t kpn_rule[KST_RULE_COUNT];

/* -------------------------------------------------------------------- state */

enum {
    C_STRETCH = 0, /**< the STRETCH choices */
    C_RESTORE, /**< the restore sources, plus the forget and records entries */
    C_MORE, /**< the MORE list, MORE_* */
    C_FILES, /**< the files, FILES_SAVE and FILES_NEXT */
    C_TYPE, /**< the servo types */
    C_PORT, /**< the port to program through */
    C_RECORDS /**< the records of failed runs */
};
#define FILES_SAVE (-1)                 /**< list entry value: the entry that saves a new file */
/**
 * @brief List entry value: the entry that pages on to the files behind these
 */
#define FILES_NEXT (-2)
enum {
    MORE_VERIFY = 0, /**< VERIFY: compare the servo with the values read */
    MORE_DISCARD, /**< DISCARD EDITS */
    MORE_RELEASE, /**< RELEASE PAIRING; KST EXPERT MODE ON only */
    MORE_VOLTAGE, /**< PROGRAMMING VOLTAGE, a keypad */
    MORE_CURRENT, /**< CURRENT LIMIT, a keypad */
    MORE_WAIT, /**< WAIT BEFORE PWM, a keypad */
    MORE_FIXED /**< the carrier's fixed 5V, a line to read */
};
/** @brief List value of a restore's source list that forgets the restore. */
#define RESTORE_FORGET ((int)KST_PROG_FROM_COUNT)
/** @brief And the one that opens the list of failed runs' records. */
#define RESTORE_RECORDS (RESTORE_FORGET + 1)

enum {
    W_SOFT = 0, /**< CHECK THIS CHANGE, also a file's soft-limit warnings */
    W_RESTORE, /**< RESTORE */
    W_RELEASE, /**< RELEASE PAIRING */
    W_LEAVE, /**< LEAVE PROGRAMMING */
    W_CHECK, /**< CHECK THIS BACKUP */
    W_HV, /**< a programming voltage above a standard servo's */
    W_NODE /**< CONNECT over a servo node's port */
};

/* The keypad edits what an ENTER asks of the supply, not a row. */
#define KP_VOLTAGE (-1)                 /**< keypad target: the supply voltage an ENTER asks for */
/** @brief Keypad target: the supply current limit an ENTER asks for */
#define KP_CURRENT (-2)
#define KP_WAIT    (-3)                 /**< keypad target: the wait before ENTER */
/* The lines a page gives to the warnings of soft limits. */
/** @brief Lines of a warning page given to the soft limits' warnings. */
#define WARN_RULES 7
/* The lines the page of a file gives to its values. */
/** @brief Lines of a file's page given to its values. */
#define FILE_VALUES 4
/** @brief The overlay's state. */
typedef struct {
    kst_prog_t prog;                    /**< the programmer's session */
    /** @brief The gate kst_panel_gate() sets; kst_panel_init() keeps it, so
     *         a start of the screens leaves it */
    kst_prog_gate_t *gate;
    gfx_rect_t area;                    /**< the overlay's area, body pixels */
    /** @brief The frame the overlay draws and takes its presses through:
     *         its open flag, its tabs (five, four with KST EXPERT MODE
     *         OFF), its view (filled by kpn_view()), the press, the
     *         CONNECT and WRITE n VALUES holds, the keypad, the keyboard,
     *         the list and the hold page */
    sprog_t    f;
    /** @brief Whether KST EXPERT MODE is ON, as kpn_mode_sync() last read
     *         SET_KST_EXPERT */
    bool       expert;
    bool       hv;                      /**< HV SERVO: above KST_PANEL_STD_MV may be set */
    bool       loaded;                  /**< whether the options were read from the settings */
    bool       card_look;               /**< whether the card in the slot is asked for */

    /** @brief Row the keypad edits, or KP_VOLTAGE, KP_CURRENT, KP_WAIT */
    int        kp_row;

    char       name[KST_PROG_NAME_MAX];  /**< the name typed */
    bool       name_wait;               /**< whether the save of that name is on its way */
    bool       files_wait;              /**< whether the files list was asked for */
    uint32_t   files_seq;               /**< files sequence number of the list asked for */
    /** @brief The file a load waits with for the servo type: the TYPE list
     *         is open for it, and the load follows the choice */
    char       type_file[KST_PROG_NAME_MAX];

    /** @brief What the hold page shown (k.f.page, its what a W_*) acts
     *         on when its hold completes */
    struct {
        bool      no_file;              /**< the page says: no card, no file */
        uint16_t  mv;                   /**< W_HV: the voltage the hold sets, mV */
        kst_prog_restore_t plan;        /**< the restore the page asks for */
    } pg;                               /**< the page's own values */

    kst_prog_state_t state_seen;        /**< the programmer's state as last drawn */
    uint32_t leaves_seen;               /**< kst_prog_leaves() as last told to the supply screen */
    uint32_t sig;                       /**< signature of the last draw */
    /** @brief Revision, counted up when the overlay's picture changes */
    uint32_t rev;
    /** @brief The model's write gate (kst_prog_enable()) is open for a
     *         write, restore or release a hold started: it closes when
     *         that operation ends (kpn_gate_follow()) */
    bool wr_on;
    /** @brief A card was in the slot at WRITE's press (kpn_write_refused()):
     *         one gone when the hold completes stops the write */
    bool wr_card;

    /* A limit run's step of the programmer (kst_panel_run_connect()). */
    struct {
        uint8_t  op;                    /**< RUN_OP_* */
        bool     kept;                  /**< whether the operator's supply values are kept */
        uint16_t keep_mv,                   /**< kept supply voltage, mV                  */
                 keep_ma;                   /**< kept supply current limit, mA            */
        kst_field_id_t want_id[2];      /**< the write's two fields */
        uint16_t want[2];               /**< and their raw values */
        unsigned writes;                /**< writes of the run that ended well */
        uint32_t said;          /**< programmer's message count at CONNECT */
    } run;                              /**< the limit run's step */
} kst_panel_state_t;

/** @brief The state, kst_panel_k, in kst_panel.c, so its .bss stays
 *         where psram_bss.lf puts kst_panel's.  The files read it as k,
 *         the name it had as the one file's static: the object's own name
 *         keeps it apart from every other screen's state. */
extern kst_panel_state_t kst_panel_k;
/** @brief Short name for kst_panel_k inside the overlay's seven files. */
#define k kst_panel_k

/* --- the functions one file calls of another ---------------------------- */

/* kst_panel.c */

/**
 * @brief The card's words for @p at, for the slot as the feed says it.
 * @param at where the card is
 * @return the text id
 */
ui_text_id_t kpn_card_text_id(ui_card_at_t at);
/**
 * @brief The same words, translated.
 * @param at where the card is
 * @return the text
 */
const char *kpn_card_tr(ui_card_at_t at);
/**
 * @brief The bits set in @p v.
 * @param v the bit set
 * @return the number of ones
 */
unsigned kpn_ones(uint64_t v);
/** @brief The programming port the overlay works on: the SERVO screen's
 *         target, and the first port while that is the servo outputs.
 * @return the port number
 */
uint8_t kpn_port_no(void);
/**
 * @brief Whether the SERVO screen's tester drives a programming port.
 * @return true when the tester drives a programming port
 */
bool kpn_on_port(void);
/**
 * @brief Whether flag @p f is set in the port's report.
 * @param f the flag
 * @return true when the flag is set
 */
bool kpn_flag(uint16_t f);
/**
 * @brief Whether the port is in programming.
 * @return true when the port is in programming
 */
bool kpn_programming(void);
/**
 * @brief Whether the session switches the servo's supply: the carrier's
 *        PROG 5V, or a PD mini that answers (LINK_KS_F_RAIL).  CONNECT is
 *        a 2s hold then, and a tap when the operator powers the servo.
 * @return true when CONNECT switches a supply on
 */
bool kpn_switches_supply(void);
/** @brief A row's label: its text, or for PORT the head's first line.
 * @param r the row
 * @return the label
 */
const char *kpn_row_label(const row_t *r);
/**
 * @brief The name a field has on its row; NULL for one without a row.
 * @param id the field id
 * @return the name, or NULL
 */
const char *kpn_field_name(unsigned id);
/**
 * @brief Whether field @p id is in @p set.
 * @param set the set of fields
 * @param id the field id
 * @return true when the field is in the set
 */
bool kpn_in_set(kst_field_set_t set, unsigned id);
/**
 * @brief A field's unit as its value shows it; "" for none.
 * @param id the field
 * @return the unit
 */
const char *kpn_unit_of(kst_field_id_t id);
/**
 * @brief Digits after the point a field's displayed value has.
 * @param id the field
 * @return the number of digits
 */
int kpn_decimals_of(kst_field_id_t id);
/**
 * @brief A field's value as its row shows it.
 * @param id the field
 * @param raw its raw value
 * @param out the text
 * @param n the size of @p out, bytes
 * @param unit with the unit; without where a line gives it once behind two
 *        values
 */
void kpn_fmt_value(kst_field_id_t id, uint16_t raw, char *out, size_t n,
                   bool unit);
/**
 * @brief kpn_fmt_value() with the unit.
 * @param id the field
 * @param raw its raw value
 * @param out the text
 * @param n the size of @p out, bytes
 */
void kpn_fmt_field(kst_field_id_t id, uint16_t raw, char *out, size_t n);
/**
 * @brief Whether the draft holds another value of @p id than the servo.
 * @param id the field
 * @return true when the draft differs from the servo
 */
bool kpn_changed(kst_field_id_t id);
/**
 * @brief The row at (@p row, @p col) of page @p page, or NULL.
 * @param page the page
 * @param row the row on the page
 * @param col the column in the row
 * @return the row, or NULL
 */
const row_t *kpn_row_at(int page, int row, int col);
/**
 * @brief The frame's show bits now: KST_SHOW_EXPERT with KST EXPERT MODE
 *        ON, else none.
 * @return the mask
 */
uint8_t kpn_mask(void);
/**
 * @brief Line @p i of the SERVO tab's head: 0 the port and its GPIO
 *        (`GPIO 13 PROG PORT 1`, or `NO PROG PORT SET`), 1 the supply
 *        CONNECT sets (`PD MINI  5.0V 1000mA`, `5V FIXED`, `SUPPLY AS IT
 *        IS`).
 * @param i the line, 0 or 1
 * @return the line; NULL for none
 */
const char *kpn_head_line(int i);
/**
 * @brief Whether KST EXPERT MODE is ON, as kpn_mode_sync() last read it.
 * @return true while the expert rows and actions show
 */
bool kpn_expert(void);
/**
 * @brief Follows SET_KST_EXPERT: on a change every editor closes, the
 *        press ends and the tab strip is built again from the pages that
 *        keep a row (the frame's tabs of kpn_mask()), the page shown kept
 *        where it is still there and SERVO otherwise.
 */
void kpn_mode_sync(void);
/**
 * @brief The page shown, PG_*: the page of the tab selected.
 * @return the page
 */
int kpn_page(void);
/**
 * @brief Whether row @p r shows: every row with KST EXPERT MODE ON; with
 *        it OFF neither DEAD BAND, BOOST and STRETCH nor a row of the
 *        LOCKED tab.
 * @param r the row
 * @return true when the row is drawn and takes a press
 */
bool kpn_row_shown(const row_t *r);
/**
 * @brief Whether field @p id is out of sight: KST EXPERT MODE OFF and the
 *        field's row hidden, or the pairing value (register 1D), which the
 *        LOCKED tab shows.  A page that changes such a field names it.
 * @param id the field id
 * @return true when the field is hidden
 */
bool kpn_field_hidden(unsigned id);

/** @brief A file name as a line shows it: whole up to
 *         KST_PANEL_NAME_TYPED characters, else its start, ".." and its
 *         end (ui_name_cut()).
 * @param name the file name
 * @return the text, static
 */
const char *kpn_shown(const char *name);

/**
 * @brief The place of the session, or of the one CONNECT would begin: a
 *        servo node's port, or the bench's port with its pin.
 * @return for port_name_session()
 */
port_place_t kpn_place(void);

/* kst_panel_text.c */

/** @brief Into @p out, KST_PANEL_LINE bytes: how many values stay as they
 *         are, @p n.
 * @param out the text
 * @param n the number of values
 */
void kpn_stay_line(char *out, unsigned n);
/** @brief Into @p out: a line of the interrupted write's record, the GPIO
 *         or the port of kst_prog_journal_arg() in @p arg.
 * @param out the text
 * @param text the text id of the line
 * @param arg the journal's argument
 */
void kpn_journal_line(char *out, int text, unsigned arg);
/** @brief Into @p out: what an edited file is, with the fields it gives a
 *         value for where the card's side counted them.
 * @param out the text
 * @param text the text id of the line
 */
void kpn_kind_line(char *out, int text);
/** @brief Into @p out, @p size bytes: the title of a write of @p n
 *         values.
 * @param out the text
 * @param size the size of @p out, bytes
 * @param n the number of values
 */
void kpn_write_n(char *out, size_t size, unsigned n);

/* kst_panel_warn.c */

/**
 * @brief The page of an edit of row @p r that passes a soft limit.
 * @param r the row
 */
void kpn_warn_soft(const row_t *r);
/** @brief The page of a file whose values pass soft limits: its
 *         warnings, and the draft takes it after the hold. */
void kpn_warn_file(void);
/**
 * @brief The words for where a restore's values come from.
 * @param from the source
 * @return the text id
 */
ui_text_id_t kpn_from_text(unsigned from);
/**
 * @brief The page of a restore by @p plan.
 * @param plan the restore
 */
void kpn_warn_restore(const kst_prog_restore_t *plan);
/** @brief The page of a backup whose values pass soft limits the servo
 *         keeps: its warnings first, the restore's page after the hold.
 * @param plan the restore
 */
void kpn_warn_check(const kst_prog_restore_t *plan);
/** @brief The page of RELEASE. */
void kpn_warn_release(void);
/** @brief The page of the way back to PWM: the edits a LEAVE drops
 *         unwritten, the supply cycle after a write with a PD mini, the
 *         note of the one the values wait for without. */
void kpn_warn_leave(void);
/** @brief The page of a programming voltage @p mv, mV, above what a
 *         standard servo is rated for.
 * @param mv the voltage, mV
 */
void kpn_warn_hv(uint16_t mv);

/**
 * @brief On a servo node port, the page that asks before a CONNECT at the
 *        session's voltage switches the node's other ports off
 *        (prog_node_ask()); its hold connects.
 * @return true when the page opened: CONNECT waits for its hold
 */
bool kpn_warn_node(void);
/**
 * @brief The page's hold completed: what page @p what asked for.
 * @param what the page, W_*
 */
void kpn_warn_apply(int what);

/* kst_panel_edit.c */

/** @brief Every editor shut: the keypad, the keyboard, the list and the
 *         page; a soft limit's edit is cancelled. */
void kpn_close_editors(void);

/**
 * @brief The limits a CONNECT is held to: the SUPPLY screen's caps as they
 *        are now and the 4.8V floor, or none on a board whose ports run
 *        from their own fixed supply (the rbmod carrier's 5V), which the
 *        PD mini's caps do not bound.
 * @param p the programmer
 */
void kpn_supply_limits(kst_prog_t *p);

/**
 * @brief Why a CONNECT is refused before anything is sent: a low carrier
 *        input, a servo node port that takes no session, else
 *        kst_prog_connect_gate()'s message.  PORT's button is grey while
 *        there is one.
 * @return the line, in a buffer the next call writes; NULL with none and
 *         while the port is not in PWM
 */
const char *kpn_connect_why(void);

/**
 * @brief Whether CONNECT waits with no reason to name: a port is chosen, the
 *        IOmcu's TARGET reads 0 and nothing is known against the port, as
 *        after a failed read of its page.  The button is grey; a hold that
 *        runs goes on, and its end looks again.
 * @return true while it waits
 */
bool kpn_connect_waits(void);
/** @brief A file's name typed: the save, or the keyboard again for a name
 *         the card's side does not take.
 * @param name the name typed
 */
void kpn_name_done(const char *name);
/** @brief What the card's side brought: the list, the name again, a
 *         file's warnings. */
void kpn_card_moved(void);
/**
 * @brief Row @p r's editor: a toggle, the list or the keypad.
 * @param r the row
 */
void kpn_edit_field(const row_t *r);
/** @brief The programmer's options into the settings. */
void kpn_options_keep(void);
/** @brief The programmer's options from the settings. */
void kpn_options_load(void);
/**
 * @brief The keypad's value for the row or the supply it edits.
 * @param scaled the value x 10^decimals, as SPROG_R_KEYPAD gives it
 */
void kpn_keypad_done(int32_t scaled);
/**
 * @brief One step of a plus (@p up) or minus key on row @p r.
 * @param r the row
 * @param up true for plus, false for minus
 */
void kpn_step(const row_t *r, bool up);
/**
 * @brief Whether a LEAVE's wait or its supply cycle runs: an abort keeps
 *        the session after a wait, and the output off after a cycle.
 * @param p the session
 * @return true when the wait runs
 */
bool kpn_leave_waits(const kst_prog_t *p);
/**
 * @brief The action of row @p r of the SERVO page.  WRITE n VALUES is no
 *        tap: its 2s hold calls kpn_write_go().
 * @param r the row
 */
void kpn_act(const row_t *r);
/**
 * @brief Says why the session refuses a write of the edits now, the write
 *        gate left out: a servo not read, read-only, a record that asks, a
 *        STOP or ARMED.  WRITE's hold does not start then.
 * @return true when it refuses, and the message says why
 */
bool kpn_write_refused(void);
/**
 * @brief A held write: opens the model's write gate, writes the edits and
 *        leaves the gate open until the write ends (kpn_gate_follow()).
 *        A refusal closes the gate again and says why.
 * @return true when the write is on its way
 */
bool kpn_write_go(void);
/**
 * @brief A hold page's write: the gate opened for @p op (a restore by
 *        @p plan or a release), the gate closed again on a refusal.
 * @param release true for RELEASE PAIRING, false for the restore
 * @param plan the restore; unused for a release
 */
void kpn_gated(bool release, const kst_prog_restore_t *plan);
/**
 * @brief Closes the write gate a hold opened once its operation has ended:
 *        nothing in flight, or the session gone.
 */
void kpn_gate_follow(void);
/**
 * @brief The choice @p value of the list @p kind was opened for.
 * @param kind  the list, C_*
 * @param value the entry's value
 */
void kpn_choice_done(int kind, int value);
/** @brief DISMISS of a record: it goes, and the list opens again with the
 *         rest.  @param value the entry's value */
void kpn_record_drop(int value);
/**
 * @brief Whether row @p r's control takes a tap now.
 * @param r the row
 * @return true when the control takes a tap
 */
bool kpn_row_live(const row_t *r);

/**
 * @brief Whether a tap on the PORT row's label opens the list of the
 *        carrier's programming ports: a carrier of 4.36 or later
 *        (prog_choice_offered()), the SERVO tab shown, and the tester
 *        holding the port.
 * @return the PORT row, or NULL
 */
const row_t *kpn_port_pick_row(void);

/** @brief Opens the list J1-1 to J1-4 (C_PORT); nothing while the
 *         choice is locked. */
void kpn_port_list(void);

/* kst_panel_touch.c */

/** @brief The supply's own controls follow the port: while one is out of
 *         PWM they offer an OFF and nothing else.  A LEAVE ended since the
 *         last call is told first (supply_screen_leave_done()). */
void kpn_supply_sync(void);

/* kst_panel_draw.c */

/** @brief Fills the frame's view of the tab shown: the cells' values,
 *         fills and presses, the head, the notes and the last message on
 *         the bottom line.  Its texts are static: the frame draws them
 *         after this returns. */
void kpn_view(void);

