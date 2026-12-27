/**
 * @file
 * @brief The frame of an ESC session's screen: what programming an ESC over
 *        its signal wire (esc_wire_int.h, ewp_) and a YGE ESC over its
 *        telemetry wire (yge_panel_int.h, ygp_) have in common.
 *
 * The frame holds the stage, the one press, the 2s hold, the editors, the hold
 * page, the note and the supply's values, and draws the pieces both show.
 * esc_frame.c has the state and the presses, esc_frame_draw.c the geometry and
 * the pieces.  The tabs, rows, drafts, files, words and the commands to the
 * model are the session's own.
 *
 * **A touch.** ef_event() answers what is left for the session to do: send
 * ABORT, find what a new press is on, act on a tap, take the keypad's number.
 * ABORT acts on its press and ends every other press and what is open.
 *
 * Nothing outside the two sessions and their tests includes this header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_FRAME_INT_H
#define RCBENCH_ESC_FRAME_INT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esc_stage.h"
#include "gfx.h"
#include "servo_store.h"
#include "touch_types.h"
#include "ui_keypad.h"
#include "ui_layout.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* ------------------------------------------------------------------ geometry */

/**
 * @brief The layout in body coordinates, 1024px wide, the area's top at
 *        PROG_FULL_Y: tabs and BACK 48px tall, 2 columns of rows 48px tall at
 *        a 56px pitch, a line of messages, and a row of 4 buttons whose foot
 *        is UI_KEYS_FOOT.
 */
#define EF_TAB_DY    4    /**< the tabs' top under the area's, px             */
#define EF_TAB_H     UI_TAP_MIN /**< their height                             */
#define EF_BACK_W    110  /**< BACK's width                                   */
#define EF_ROW_DY    60   /**< the first row's top under the area's           */
#define EF_PITCH     56   /**< a row's pitch                                  */
#define EF_ROW_H     UI_TAP_MIN /**< a row's height                           */
#define EF_VAL_W     232  /**< a value's width: 23 cells                      */
#define EF_ACT_H     UI_TAP_MIN /**< the button row's height                  */
#define EF_HOLD_W    420  /**< the hold's button on the left                  */
#define EF_CONNECT_W 497  /**< the left column on the CONNECT page            */
#define EF_FONT      (&gfx_font_10x20) /**< rows, values and lines            */
#define EF_LINE_H    24   /**< a text line's pitch                            */

/* --------------------------------------------------------------------- state */

/** @brief A hold page's kinds. */
enum {
    EF_PAGE_NONE = 0,   /**< no hold page */
    EF_PAGE_LEAVE,      /**< LEAVE                                            */
    EF_PAGE_READ,       /**< READ AGAIN over edits not written                */
    EF_PAGE_RELEASE,    /**< a pin another writer holds                       */
    /* The ESC wire's alone. */
    EF_PAGE_WRITE,      /**< WRITE n VALUES and its warning                   */
    EF_PAGE_NO_BACKUP,  /**< no card: write without a backup                  */
    EF_PAGE_RESTORE,    /**< RESTORE FROM BACKUP                              */
    EF_PAGE_DELETE,     /**< a file of the card goes                          */
};

/** @brief What the choice list chooses. */
enum {
    EF_CH_NONE = 0, /**< no choice list */
    EF_CH_TARGET,   /**< the output, or the programming port                  */
    EF_CH_POWER,    /**< SWITCHED or BY HAND                                  */
    EF_CH_FIELD,    /**< a value of a row                                     */
    EF_CH_FILES,    /**< a file                                               */
};

/** @brief What the keypad enters. */
enum {
    EF_KP_NONE = 0, /**< no keypad */
    EF_KP_VOLT,     /**< the supply voltage, V */
    EF_KP_AMP,      /**< the supply limit, A */
    EF_KP_ROW,      /**< a value of a row */
    EF_KP_HOLD,     /**< ESC wire: the connect page's hold time, s */
    EF_KP_OFF,      /**< ESC wire: the supply's off time, s */
    EF_KP_BOOT,     /**< YGE: the boot wait, s */
};

/** @brief What a press is on. */
enum {
    EF_P_NONE = 0,      /**< nothing */
    EF_P_TAB,           /**< a tab */
    EF_P_BACK,          /**< BACK */
    EF_P_ROW,           /**< a row's value */
    EF_P_CONNECT_ROW,   /**< a connect page's value */
    EF_P_ACT,           /**< a button of the button row */
    EF_P_HOLD,          /**< the 2s hold */
    EF_P_CANCEL,        /**< a hold page's CANCEL */
    EF_P_CHOICE,        /**< an entry of the choice list */
    EF_P_CHOICE_CANCEL, /**< the choice list's CANCEL */
    EF_P_KEYPAD,        /**< the keypad */
    EF_P_NEXT,          /**< ESC wire: the next page of the values to write */
    EF_P_PREV,          /**< ESC wire: the page before */
};

/** @brief Entries of a choice list at most: three columns of 7. */
#define EF_CHOICE_MAX 21
/** @brief Bytes of a choice's label: a file's name fits. */
#define EF_LABEL_MAX (SERVO_STORE_BASE_MAX + 9)
/** @brief Lines of a hold page at most. */
#define EF_PAGE_LINES 14
/** @brief Cells of a line at most, with the terminator. */
#define EF_LINE 121

/** @brief The frame's state. */
typedef struct {
    gfx_rect_t area;      /**< the session's area                             */
    bool       yge;       /**< YGE's session, else the ESC wire's: whose node
                               port esc_wire_node.h answers for               */
    bool       open;      /**< a row opened it                                */
    uint32_t   rev;       /**< changes when a render would show something else */
    uint32_t   hold_rev;  /**< changes while a hold fills                     */
    uint32_t   sig;       /**< what the page showed at the last feed          */
    /* The supply's values. */
    uint8_t    power;     /**< a link_esc_power_t or a link_yge_power_t       */
    bool       supply_typed; /**< the operator typed the session's values     */
    uint16_t   mv;        /**< the session's voltage, mV; SUPPLY's until typed */
    uint16_t   ma;        /**< the session's limit, mA; SUPPLY's until typed  */
    /* The presses. */
    ui_tabs_t  tabs;      /**< the tabs                                       */
    bool       have;      /**< a press is taken                               */
    uint8_t    id;        /**< its finger                                     */
    int        pressed;   /**< what it is on, an EF_P_*                       */
    int        which;     /**< its row                                        */
    int        tapped;    /**< what the tap ef_event() answered was on        */
    ui_hold_t  hold;      /**< the 2s hold                                    */
    bool       hold_down; /**< a press fills it                               */
    gfx_rect_t touched;   /**< the button a press last showed on, for hold_rev */
    /* The hold page. */
    int        page;      /**< an EF_PAGE_*                                   */
    int        page_lines; /**< its lines                                     */
    char       lines[EF_PAGE_LINES][EF_LINE]; /**< them                       */
    bool       line_warn[EF_PAGE_LINES]; /**< in the warning colour           */
    /* The editors. */
    ui_keypad_t kp;       /**< the keypad                                     */
    int        kp_what;   /**< an EF_KP_*                                     */
    int        ch_what;   /**< an EF_CH_*                                     */
    unsigned   port_names; /**< port_name_moved()'s number at the TARGET list */
    int        ch_count;  /**< entries                                        */
    int        ch_values[EF_CHOICE_MAX]; /**< their values                    */
    char       ch_labels[EF_CHOICE_MAX][EF_LABEL_MAX]; /**< their labels      */
    /* What the stages and the link were at the last feed. */
    esc_stage_t stage_seen; /**< the page's stage                             */
    bool       link_seen; /**< the link was up                                */
    bool       no_again;  /**< this hold saw a stop or a fault, or the
                               supply's latch: PIN BACK is the way on         */
    bool       held_stop; /**< of those, a stop or a fault                    */
    /* The session's own word. */
    char       note[EF_LINE]; /**< what the card or the editor said           */
    bool       note_warn; /**< in the warning colour                          */
} esc_frame_t;

/* ------------------------------------------------------- esc_frame.c: stages */

/** @brief What a stage is made of. */
typedef struct {
    bool     known;    /**< the page was read                                 */
    bool     ours;     /**< it holds the pin for this panel                   */
    bool     busy;     /**< the model has a flow or a command out             */
    bool     have;     /**< the ESC was read this session                     */
    bool     here;     /**< the read copy held is that read's                 */
    uint8_t  state;    /**< the page's state                                  */
    uint8_t  not_back; /**< the page's number for NOT_BACK                    */
    uint16_t flags;    /**< the page's flags                                  */
} ef_page_t;

/**
 * @brief Where the page and the model are.
 * @param p What they say.
 * @return The stage.
 */
esc_stage_t ef_stage_of(const ef_page_t *p);

/**
 * @brief Whether a stage shows ABORT, which acts on the press.
 * @param st The stage.
 * @return true when a stage shows ABORT, which acts on the press.
 */
bool ef_stage_aborts(esc_stage_t st);

/** @brief What a button of a stage with no rows does. */
typedef enum {
    EF_ACT_NONE = 0,  /**< no button there, or one the session has itself     */
    EF_ACT_HAND_DONE, /**< BY HAND: the power is connected                    */
    EF_ACT_CLEAR,     /**< clears the stop or the fault                       */
    EF_ACT_CLOSE,     /**< gives the pin back                                 */
    EF_ACT_RELEASE,   /**< asks for another writer's pin                      */
} ef_act_t;

/**
 * @brief The button row of the stages that show no rows.
 * @param st      The stage.
 * @param stopped STOP is latched at the panel: CLEAR STOP is for a page's
 *                stop, the panel's own stands until it is released, which
 *                needs ARM, refused under this hold.
 * @param i       The button.
 * @return What it does; EF_ACT_NONE for ABORT's, which acts on the press.
 */
ef_act_t ef_action_of(esc_stage_t st, bool stopped, int i);

/**
 * @brief A stage arrived at, or the link gone: what was open answers to a
 *        stage that is over, and goes.
 * @param t       The frame.
 * @param now     The page's stage.
 * @param link_up The IOmcu answers and has the page.
 * @return true when it went.
 */
bool ef_stage_follow(esc_frame_t *t, esc_stage_t now, bool link_up);

/**
 * @brief ENTER AGAIN stays for what leaves the supply free to come on.  A stop
 *        or a fault has the panel's OFF latched on the SUPPLY page until the
 *        hold ends.
 * @param t        The frame.
 * @param free     The page is known to hold no pin.
 * @param stood    A stop or a fault stands, the panel's or the page's.
 * @param off_held The page refused a supply that is latched off.
 */
void ef_held_follow(esc_frame_t *t, bool free, bool stood, bool off_held);

/**
 * @brief SUPPLY's values, never a default of this session's, until the
 *        operator types others; on a node port the node rail's range, which
 *        SUPPLY does not move (esc_wire_node_untyped()).  A hold confirms what
 *        the page shows: a value that moves under it ends it.
 * @param t The frame.
 */
void ef_supply_follow(esc_frame_t *t);

/**
 * @brief What a render shows of the page, as one number: a render is due when
 *        it moved.
 * @param t The frame.
 * @param v What is shown.
 * @param n Its count.
 */
void ef_shows(esc_frame_t *t, const uint32_t *v, size_t n);

/* -------------------------------------------- esc_frame.c: page and editors */

/**
 * @brief Sets up a frame that is cleared to 0.
 * @param t    The frame.
 * @param area The session's area.
 * @param yge  YGE's session.
 */
void ef_init(esc_frame_t *t, gfx_rect_t area, bool yge);

/**
 * @brief The row was tapped: the session shows.
 * @param t The frame.
 */
void ef_open(esc_frame_t *t);

/**
 * @brief The host is left: presses and editors go, a held pin stays.
 * @param t     The frame.
 * @param holds The session holds a pin: it stays open.
 */
void ef_leave(esc_frame_t *t, bool holds);

/**
 * @brief A note over the button row.
 * @param t    The frame.
 * @param s    The text.
 * @param warn In the warning colour.
 */
void ef_note(esc_frame_t *t, const char *s, bool warn);

/**
 * @brief Closes the editors.
 * @param t The frame.
 */
void ef_editors_close(esc_frame_t *t);

/**
 * @brief Whether an editor or a hold page is open.
 * @param t The frame.
 * @return true when an editor or a hold page is open.
 */
bool ef_covered(const esc_frame_t *t);

/**
 * @brief Adds a choice.
 * @param t     The frame.
 * @param label Its label.
 * @param value Its value.
 */
void ef_choice_add(esc_frame_t *t, const char *label, int value);

/**
 * @brief The PORT row's servo node ports, after the local ones
 *        (esc_wire_node.h).
 * @param t The frame.
 */
void ef_node_choices(esc_frame_t *t);

/**
 * @brief A hold page's start.
 * @param t    The frame.
 * @param kind An EF_PAGE_*.
 */
void ef_page_open(esc_frame_t *t, int kind);

/**
 * @brief A hold page's line.
 * @param t The frame.
 * @param s The text.
 */
void ef_page_add(esc_frame_t *t, const char *s);

/**
 * @brief The hold page that asks for another writer's pin.
 * @param t   The frame.
 * @param pin The pin in words.
 */
void ef_ask_release(esc_frame_t *t, const char *pin);

/**
 * @brief A value of the supply as the page says it; BY HAND has none.
 * @param t    The frame.
 * @param what EF_KP_NONE for SWITCHED or BY HAND, EF_KP_VOLT or EF_KP_AMP.
 * @param out  Takes the text.
 * @param size Bytes at @p out.
 */
void ef_supply_text(const esc_frame_t *t, int what, char *out, size_t size);

/* ------------------------------------------------------ esc_frame.c: presses */

/** @brief What an event leaves for the session to do. */
typedef enum {
    EF_DID_ALL = 0, /**< nothing */
    EF_DID_ABORT,   /**< ABORT was pressed: every other press and what was open
                         are gone; the session sends it                      */
    EF_DID_DOWN,    /**< a new press: the session finds what it is on         */
    EF_DID_TAP,     /**< a tap on what @c tapped and @c which say             */
    EF_DID_NUMBER,  /**< the keypad's number                                  */
} ef_did_t;

/**
 * @brief Whether a press at (x, y) lands on ABORT (esc_abort_at()).
 * @param t  The frame.
 * @param st The stage.
 * @param x  In body coordinates.
 * @param y  In body coordinates.
 * @return true when a press at (x, y) lands on ABORT (esc_abort_at()).
 */
bool ef_safe_at(const esc_frame_t *t, esc_stage_t st, int x, int y);

/**
 * @brief One touch event.
 * @param t    The frame, open.
 * @param evt  The event.
 * @param st   The stage.
 * @param hold The hold's button.
 * @param v    Takes the keypad's number.
 * @return What is left to do.
 */
ef_did_t ef_event(esc_frame_t *t, const touch_event_t *evt, esc_stage_t st,
                  gfx_rect_t hold, float *v);

/**
 * @brief Takes the press.
 * @param t    The frame.
 * @param evt  The DOWN.
 * @param what What it is on, an EF_P_*.
 * @param i    Its row; -1 for none.
 * @param r    The button it shows on.
 */
void ef_press(esc_frame_t *t, const touch_event_t *evt, int what, int i, gfx_rect_t r);

/**
 * @brief The press taken fills the 2s hold.
 * @param t    The frame.
 * @param hint What a hold let go early says it does.
 */
void ef_hold_begin(esc_frame_t *t, ui_text_id_t hint);

/**
 * @brief What an open editor has under a press: it takes it, or nothing does.
 * @param t    The frame.
 * @param x    In body coordinates.
 * @param y    In body coordinates.
 * @param what Receives EF_P_KEYPAD, EF_P_CHOICE, EF_P_CHOICE_CANCEL, or
 *             EF_P_NONE.
 * @param i    Receives the entry; -1 for none.
 * @return true when an editor is open.
 */
bool ef_editor_at(const esc_frame_t *t, int x, int y, int *what, int *i);

/**
 * @brief Whether a tab is at (x, y).
 * @param t The frame.
 * @param x In body coordinates.
 * @param y In body coordinates.
 * @return true when a tab is at (x, y).
 */
bool ef_tab_at(const esc_frame_t *t, int x, int y);

/**
 * @brief Time for the hold.
 * @param t    The frame.
 * @param dt_s Seconds since the last.
 * @param why  Why the hold would do nothing now, which ends it; NULL for none.
 * @return true when the hold is full: what it stands for goes.
 */
bool ef_tick(esc_frame_t *t, float dt_s, const char *why);

/**
 * @brief Touch events were lost: the press goes.
 * @param t The frame.
 */
void ef_cancel(esc_frame_t *t);

/**
 * @brief Home tag or BACK on what is open: an editor or a hold page closes.
 * @param t The frame.
 * @return true when one was open.
 */
bool ef_back(esc_frame_t *t);

/**
 * @brief BACK on a session on its way or a stop: its own button ends it, and
 *        the note names it.
 * @param t  The frame.
 * @param st The stage.
 */
void ef_back_says(esc_frame_t *t, esc_stage_t st);

/* ------------------------------------------------ esc_frame_draw.c: geometry */

/**
 * @brief The button row's top.
 * @return The top, in body coordinates.
 */
int ef_action_y(void);

/**
 * @brief The tabs' row.
 * @param t The frame.
 * @return Its rectangle.
 */
gfx_rect_t ef_tabs_rect(const esc_frame_t *t);

/**
 * @brief BACK.
 * @param t The frame.
 * @return Its rectangle.
 */
gfx_rect_t ef_back_rect(const esc_frame_t *t);

/**
 * @brief A row's rectangle.
 * @param t    The frame.
 * @param rows Rows in a column.
 * @param i    The row, from 0.
 * @return Its rectangle.
 */
gfx_rect_t ef_row_rect(const esc_frame_t *t, int rows, int i);

/**
 * @brief A row's value.
 * @param t    The frame.
 * @param rows Rows in a column.
 * @param i    The row, from 0.
 * @return The part that takes a tap.
 */
gfx_rect_t ef_value_rect(const esc_frame_t *t, int rows, int i);

/**
 * @brief A button of the button row.
 * @param t The frame.
 * @param i From the left, 0 to 3.
 * @return Its rectangle.
 */
gfx_rect_t ef_action_rect(const esc_frame_t *t, int i);

/**
 * @brief The hold's button on the left of the button row.
 * @param t The frame.
 * @return Its rectangle.
 */
gfx_rect_t ef_hold_rect(const esc_frame_t *t);

/**
 * @brief A choice's rectangle: two columns of 7, a third for a list longer than
 *        14.
 * @param t The frame.
 * @param i The entry.
 * @return Its rectangle.
 */
gfx_rect_t ef_choice_rect(const esc_frame_t *t, int i);

/**
 * @brief CANCEL of a hold page and of the choice list.
 * @param t The frame.
 * @return Its rectangle.
 */
gfx_rect_t ef_cancel_rect(const esc_frame_t *t);

/**
 * @brief The area an editor opens over.
 * @param t The frame.
 * @return Its rectangle.
 */
gfx_rect_t ef_editor_area(const esc_frame_t *t);

/* -------------------------------------------------- esc_frame_draw.c: pieces */

/**
 * @brief A render starts: the area cleared.
 * @param c The canvas.
 * @param t The frame.
 */
void ef_draw_begin(gfx_canvas_t *c, const esc_frame_t *t);

/**
 * @brief A render ends: a hold whose page or step went as it fired flashes
 *        where it was.
 * @param c The canvas.
 * @param t The frame.
 */
void ef_draw_end(gfx_canvas_t *c, const esc_frame_t *t);

/**
 * @brief A line of text in the session's face.
 * @param c   The canvas.
 * @param x   Its left.
 * @param y   Its top.
 * @param s   The text.
 * @param col Its colour.
 */
void ef_line(gfx_canvas_t *c, int x, int y, const char *s, ui_color_id_t col);

/**
 * @brief A title in the large face.
 * @param c   The canvas.
 * @param x   Its left.
 * @param y   Its top.
 * @param s   The text.
 * @param col Its colour.
 */
void ef_title(gfx_canvas_t *c, int x, int y, const char *s, ui_color_id_t col);

/**
 * @brief Whether a press is on a button now.
 * @param t    The frame.
 * @param what What it is on.
 * @param i    Its row; -1 for a button of no row.
 * @return true from the press to its release.
 */
bool ef_pressed(const esc_frame_t *t, int what, int i);

/**
 * @brief A button of the button row.
 * @param c      The canvas.
 * @param t      The frame.
 * @param i      Its place.
 * @param label  Its text.
 * @param danger In the danger colour.
 * @param on     It takes a tap: else dimmed.
 */
void ef_action_btn(gfx_canvas_t *c, const esc_frame_t *t, int i, const char *label,
                   bool danger, bool on);

/**
 * @brief The note, or the model's message, on its line over the button row.
 * @param c    The canvas.
 * @param t    The frame.
 * @param s    The model's message; "" for none.
 * @param warn It is an error.
 */
void ef_message(gfx_canvas_t *c, const esc_frame_t *t, const char *s, bool warn);

/**
 * @brief BACK.
 * @param c The canvas.
 * @param t The frame.
 */
void ef_back_btn(gfx_canvas_t *c, const esc_frame_t *t);

/**
 * @brief A name and its value.
 * @param c     The canvas.
 * @param n     The name's rectangle: the row's.
 * @param v     The value's rectangle.
 * @param name  Its name.
 * @param value Its value.
 * @param live  It takes a tap.
 * @param ink   The name's colour.
 * @param down  A press is on it.
 */
void ef_row(gfx_canvas_t *c, gfx_rect_t n, gfx_rect_t v, const char *name,
            const char *value, bool live, ui_color_id_t ink, bool down);

/**
 * @brief The 2s hold that switches the ESC's supply on, or writes the ESC
 *        from the session: an output action's colours, grey while it would do
 *        nothing.
 * @param c     The canvas.
 * @param t     The frame.
 * @param r     Its button.
 * @param label Its text.
 * @param next  What stands once it has fired.
 * @param live  It goes.
 */
void ef_action_hold(gfx_canvas_t *c, esc_frame_t *t, gfx_rect_t r,
                    const char *label, ui_action_t next, bool live);

/**
 * @brief The CONNECT page around its values: the title, BACK and the warnings
 *        on the right, the last of them dimmed.
 * @param c     The canvas.
 * @param t     The frame.
 * @param title The title.
 * @param warn  The warnings.
 * @param n     Their count.
 */
void ef_draw_connect(gfx_canvas_t *c, const esc_frame_t *t, const char *title,
                     const ui_text_id_t *warn, size_t n);

/**
 * @brief A hold page's title and lines.
 * @param c     The canvas.
 * @param t     The frame.
 * @param title The title.
 */
void ef_draw_page(gfx_canvas_t *c, const esc_frame_t *t, const char *title);

/**
 * @brief A hold page's question: its 2s hold, sunk in a red edge, which fills
 *        it.
 * @param c     The canvas.
 * @param t     The frame.
 * @param label Its text.
 */
void ef_question_hold(gfx_canvas_t *c, esc_frame_t *t, const char *label);

/**
 * @brief A hold page's way out: a question about leaving is answered STAY, any
 *        other CANCEL.
 * @param c The canvas.
 * @param t The frame.
 */
void ef_page_cancel(gfx_canvas_t *c, const esc_frame_t *t);

/**
 * @brief The list of choices.
 * @param c    The canvas.
 * @param t    The frame.
 * @param head The line above a row's values.
 */
void ef_draw_choice(gfx_canvas_t *c, const esc_frame_t *t, const char *head);

/**
 * @brief A stop, a fault, another writer or a pin not back: the words and what
 *        ends them.
 * @param c       The canvas.
 * @param t       The frame.
 * @param st      The stage.
 * @param line    The page's line in words.
 * @param stopped STOP is latched at the panel.
 */
void ef_draw_held(gfx_canvas_t *c, const esc_frame_t *t, esc_stage_t st,
                  const char *line, bool stopped);

/**
 * @brief A pin held with ENTER AGAIN: the words beside its values.
 * @param c    The canvas.
 * @param t    The frame.
 * @param line The page's line in words.
 * @param more What ENTER AGAIN does.
 */
void ef_draw_again(gfx_canvas_t *c, const esc_frame_t *t, const char *line,
                   const char *more);

/**
 * @brief PIN HELD's line on what ended the session.
 * @param t The frame.
 * @return The line; NULL for none, with the refusal's own line the only word.
 */
const char *ef_held_line(const esc_frame_t *t);

/**
 * @brief A pin held whose supply stays off: no values, as none would be sent.
 * @param c    The canvas.
 * @param t    The frame.
 * @param line The page's line in words.
 */
void ef_draw_spent(gfx_canvas_t *c, const esc_frame_t *t, const char *line);

#endif /* RCBENCH_ESC_FRAME_INT_H */
