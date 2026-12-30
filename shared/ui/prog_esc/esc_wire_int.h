/**
 * @file
 * @brief The seam between the files of the ESC signal-wire session.
 *
 * esc_wire_panel.c holds the state, the stages, the page set and the card's
 * flow; esc_wire_edit.c the rows, the draft and the editors; esc_wire_text.c the
 * words of the messages and the help lines; esc_wire_touch.c the presses;
 * esc_wire_draw.c the pages drawn.  What a YGE session has too is the frame's
 * (esc_frame_int.h).  The functions one calls of another are
 * prefixed ewp_.  Nothing outside these files and the test's seam includes this
 * header; the interface is esc_wire_panel.h.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_ESC_WIRE_INT_H
#define RCBENCH_ESC_WIRE_INT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esc_card.h"
#include "esc_frame_int.h"
#include "esc_prog.h"
#include "esc_wire_panel.h"
#include "ew_map.h"
#include "gfx.h"
#include "touch_types.h"
#include "ui_keypad.h"
#include "ui_layout.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_widgets.h"

/** @brief Rows in a column. */
#define EWP_ROWS     6
/** @brief Columns. */
#define EWP_COLS     2

/* --------------------------------------------------------------------- state */

/** @brief A row of settings: a byte's field or an ESCape32 key. */
typedef struct {
    const ew_field_t *f; /**< the field, or NULL                              */
    const ew_key_t   *k; /**< the key, or NULL                                */
    uint8_t slot;        /**< the key's place in ew_map_e32                   */
} ewp_row_t;

/** @brief The writes' steps, between the hold and the command. */
enum {
    EWP_W_NONE = 0, /**< no write waits */
    EWP_W_BACKUP, /**< the backup is on its way to the card                   */
    EWP_W_RECORD, /**< the record is on its way                               */
};

/** @brief Tabs at most: what the tab strip can select. */
#define EWP_TABS UI_TABS_MAX
/** @brief Changes on a page of the WRITE list. */
#define EWP_WRITE_PER_PAGE 12
/** @brief A value above any of a choice's own: enter a number on the keypad. */
#define EWP_CHOICE_NUMBER 0x7FFF
/** @brief A choice's value that goes to the next page of files. */
#define EWP_CHOICE_NEXT 0x7FFE
/** @brief A choice's value that turns the list of files to the one a tap deletes from. */
#define EWP_CHOICE_DELETE 0x7FFD
/** @brief Files a page of the list shows: SAVE, DELETE and NEXT fill the rest. */
#define EWP_FILES_PAGE (ESC_CARD_FILES - 1u)
/** @brief Files of this session's own the list keeps from a delete. */
#define EWP_OWN_MAX 4u

/** @brief target_gpio while the operator chose no target. */
#define EWP_GPIO_NONE 0xFFu

/** @brief The state. */
typedef struct {
    esc_frame_t t;        /**< the frame: stage, press, editors, pages, note  */
    bool       armed;     /**< the bench is armed or asked to                 */
    esc_prog_t prog;      /**< the model                                      */
    /** @brief The gate esc_wire_panel_gate() sets; the page set's init keeps
     *         it, so a start of the screens leaves it */
    esc_prog_gate_t *gate;
    /* The connect page's values. */
    esc_wire_target_t targets[ESC_WIRE_TARGETS]; /**< what can be programmed  */
    uint8_t    target_count; /**< entries of @c targets                       */
    bool       targets_known; /**< the binding was read                       */
    uint8_t    target_gpio; /**< the chosen one's GPIO; EWP_GPIO_NONE none:
                                 read ewp_target()                            */
    uint32_t   hold_ms;   /**< ENTRY HOLD                                     */
    uint16_t   off_ms;    /**< OFF TIME                                       */
    /* The session. */
    uint8_t    draft[ESC_LINK_PAGE_MAX]; /**< the edits on the read copy      */
    uint32_t   draft_gen; /**< the read copy it was made from                 */
    int        tab_set;   /**< what they were laid out for: fw x 256 + layout */
    int        tab_count; /**< tabs                                           */
    /* The WRITE page. */
    int        w_page;    /**< the WRITE list's page shown                    */
    bool       w_seen_last; /**< its last page was shown: the hold is offered */
    ewp_row_t  edit;      /**< the row in an editor                           */
    /* The card. */
    bool       card_look; /**< a tap looks for a card                         */
    bool       card_want; /**< a request waits to be taken                    */
    bool       card_out;  /**< a request is on the card's task                */
    uint32_t   card_id;   /**< the request's number                           */
    esc_card_req_t card;  /**< the request                                    */
    int        w_step;    /**< an EWP_W_*                                     */
    uint8_t    w_draft[ESC_LINK_PAGE_MAX]; /**< what the WRITE page lists: the
                                                hold writes this, not the draft */
    bool       files_for_restore; /**< the list's choice restores             */
    bool       files_delete; /**< the list's choice deletes                   */
    uint8_t    files_count; /**< names of the page held                       */
    unsigned   files_mount; /**< the volume the list was read from            */
    uint32_t   own_from;  /**< requests up to this one are of earlier sessions */
    uint8_t    own_count; /**< entries of @c own                              */
    char       own[EWP_OWN_MAX][ESC_CARD_NAME_MAX]; /**< the backups this session
                                                        saved, newest last    */
    bool       backup_unsaved; /**< a write went without the session's backup
                                    on the card: the next write saves it first */
    char       file_name[ESC_CARD_NAME_MAX]; /**< the file chosen             */
    uint16_t   files_first; /**< the list's first file                        */
    uint16_t   files_total; /**< the card's files                             */
    char       names[ESC_CARD_FILES][ESC_CARD_NAME_MAX]; /**< the list        */
    char       file_text[EW_FILE_MAX + 1u]; /**< a file loaded                */
    size_t     file_len;  /**< its bytes                                      */
    prog_msg_t msg_seen;  /**< the model's message at the last feed           */
    uint16_t   detail_seen; /**< its code                                     */
} ewp_state_t;

/** @brief The state. */
extern ewp_state_t ewp_s;

/* --------------------------------------------------- esc_wire_panel.c: stages */

/**
 * @brief Where the session is, from the page and the model.
 * @return The stage.
 */
esc_stage_t ewp_stage(void);

/**
 * @brief The session's values, as CONNECT and ENTER AGAIN send them and as their pages
 *        show them: the one place both read.  BY HAND has no voltage and no limit.
 * @param c Takes them; its target with no target to take is 0.
 */
void ewp_connect_values(esc_prog_connect_t *c);

/**
 * @brief ABORT: a write waiting for the card is given up, else the page is cut.
 */
void ewp_abort(void);

/**
 * @brief The operator acts: what the screen said goes.
 */
void ewp_words_clear(void);

/**
 * @brief Whether a request is with the card or waits to go.
 * @return true when a request is with the card or waits to go.
 */
bool ewp_card_busy(void);

/**
 * @brief The text for a write or a save with no backup to make.
 * @return The text.
 */
const char *ewp_no_backup_text(void);

/**
 * @brief Hands a request to the card's task.
 * @param op An esc_card_op_t, the rest of @c card filled in.
 */
void ewp_card_ask(uint8_t op);

/**
 * @brief The hold reached its end: what it stands for goes.
 */
void ewp_hold_apply(void);

/**
 * @brief Why CONNECT or ENTER AGAIN would do nothing now: what greys the
 *        button, ends a hold under way and shows on the press.
 * @return The reason; NULL when the hold goes, and on every other page.
 */
const char *ewp_hold_why(void);

/**
 * @brief The list of files asked of the card.
 * @param restore A choice restores, on an erased AM32.
 */
void ewp_files_open(bool restore);

/**
 * @brief The next step of the write the hold started, after the backup.
 */
void ewp_write_go(void);

/**
 * @brief The list of files as held: SAVE and DELETE, the page's names, NEXT.  The
 *        list that deletes shows the names and NEXT.
 */
void ewp_files_show(void);

/**
 * @brief Whether this session saved the file: no delete inside it takes the file.
 * @param name The base name.
 * @return true when this session saved the file.
 */
bool ewp_file_own(const char *name);

/**
 * @brief A file chosen in the list.
 * @param value The choice: a name's index, -1 to save, or the next page.
 */
void ewp_file_chosen(int value);

/* ----------------------------------------------------- esc_wire_touch.c: presses */

/**
 * @brief One touch event.
 * @param evt The event.
 */
void ewp_event(const touch_event_t *evt);

/**
 * @brief Time for the hold.
 * @param dt_s Seconds since the last.
 */
void ewp_tick(float dt_s);

/** @brief Home tag or BACK: an editor closes, a held session asks first. */
void ewp_back(void);

/**
 * @brief Whether a press at (x, y) lands on ABORT (esc_abort_at()).
 * @param x In body coordinates.
 * @param y In body coordinates.
 * @return true when a press at (x, y) lands on ABORT (esc_abort_at()).
 */
bool ewp_safe_at(int x, int y);

/* ------------------------------------------------------ esc_wire_draw.c: pages */

/**
 * @brief The session drawn.
 * @param c The canvas.
 */
void ewp_render(gfx_canvas_t *c);

/* ------------------------------------------------------ esc_wire_edit.c: rows */

/**
 * @brief The tabs for the firmware and layout the page reports; laid out once.
 */
void ewp_tabs_follow(void);

/**
 * @brief The tab's text id.
 * @param tab The tab.
 * @return Its text.
 */
ui_text_id_t ewp_tab_text(int tab);

/**
 * @brief The row of a tab.
 * @param tab The tab, from 0; tab 0 is IDENTITY and holds none.
 * @param i   The row, from 0.
 * @param out Takes it.
 * @return false past the last.
 */
bool ewp_row(int tab, int i, ewp_row_t *out);

/**
 * @brief A row's name.
 * @param r The row.
 * @return Its name, English in every language.
 */
const char *ewp_row_name(const ewp_row_t *r);

/**
 * @brief A row's value in the draft.
 * @param r    The row.
 * @param out  Takes the text.
 * @param size Bytes at @p out.
 */
void ewp_row_text(const ewp_row_t *r, char *out, size_t size);

/**
 * @brief A unit as the screen writes it: `deg` is ° and `C` is °C.  The map's
 *        own spelling is the settings files', which hold ASCII.
 * @param unit The map's unit.
 * @return The unit to draw.
 */
const char *ewp_unit_shown(const char *unit);

/**
 * @brief A value's text with its unit as the screen writes it: a number
 *        followed by `deg` ends in °, one followed by `C` in °C.
 * @param text The text of ew_field_text() or ew_key_text(), changed in place.
 * @param size Bytes at @p text.
 */
void ewp_units_shown(char *text, size_t size);

/**
 * @brief Whether a row's draft differs from the read copy.
 * @param r The row.
 * @return true when a row's draft differs from the read copy.
 */
bool ewp_row_changed(const ewp_row_t *r);

/**
 * @brief Whether a row takes an edit.
 * @param r The row.
 * @return true on a page that is written, for an editable field.
 */
bool ewp_row_live(const ewp_row_t *r);

/**
 * @brief The fields the draft changes.
 * @return Their count.
 */
int ewp_changed_count(void);

/**
 * @brief Whether the session's firmware has rows at all: else the hex page.
 * @return true when the session's firmware has rows at all.
 */
bool ewp_has_rows(void);

/**
 * @brief Opens the row's editor: a list of its values, or the keypad.
 * @param r The row.
 */
void ewp_edit_open(const ewp_row_t *r);

/**
 * @brief A choice taken.
 * @param i The entry.
 */
void ewp_choice_done(int i);

/**
 * @brief The keypad's value taken.
 * @param v The value.
 */
void ewp_keypad_done(float v);

/**
 * @brief The target the session takes: the chosen one, or the first of the list
 *        while the operator chose none.  A chosen output that is no target
 *        now is none, and one again when it comes back.
 * @return its index in ewp_s.targets; target_count or above for none
 */
unsigned ewp_target(void);

/**
 * @brief The connect page's row tapped.
 * @param row Its index: 0 TARGET, 1 POWER, 2 voltage, 3 limit, 4 ENTRY HOLD, 5 OFF
 *            TIME.
 */
void ewp_connect_row(int row);

/**
 * @brief The hold page of WRITE n VALUES: takes the draft as the snapshot the hold
 *        writes and lists its changes, second-look fields first, in the warning
 *        colour with the word CHECK, EWP_WRITE_PER_PAGE to a page.
 */
void ewp_page_write(void);

/**
 * @brief How many pages the WRITE list has.
 * @return Their count, at least 1.
 */
int ewp_write_pages(void);

/**
 * @brief The WRITE list's NEXT or PREV.
 * @param delta +1 or -1.
 */
void ewp_write_turn(int delta);

/* -------------------------------------------------- esc_wire_text.c: messages */

/**
 * @brief The model's last message in words.
 * @return The text; "" for none.
 */
const char *ewp_message_text(void);

/**
 * @brief A message of the model in words.
 * @param m The message.
 * @param d Its detail.
 * @return The text; "" for none.
 */
const char *ewp_msg_text(prog_msg_t m, uint16_t d);

/**
 * @brief Whether the model's last message is an error.
 * @return true when the model's last message is an error.
 */
bool ewp_message_warns(void);

/**
 * @brief Why the page is not written.
 * @param why An ew_why_t.
 * @param out Takes the text.
 * @param size Bytes at @p out.
 */
void ewp_why_text(uint8_t why, char *out, size_t size);

/**
 * @brief A firmware's name.
 * @param fw An ew_fw_t.
 * @return Its name; English in every language.
 */
const char *ewp_fw_name(uint8_t fw);

/**
 * @brief The line of the page as the screen says it: `GPIO 13 HIGH`.
 * @param out  Takes the text.
 * @param size Bytes at @p out.
 */
void ewp_line_text(char *out, size_t size);

/**
 * @brief The page's state in words.
 * @param state A link_esc_state_t.
 * @return The text.
 */
const char *ewp_state_text(uint8_t state);

/**
 * @brief A row's help line.
 * @param r The row.
 * @return The text; "" for none.
 */
const char *ewp_help_text(const ewp_row_t *r);

/* ----------------------------------------------------- esc_wire_help.c: lines */

/**
 * @brief The help line of a byte.
 * @param fw     An ew_fw_t.
 * @param layout The layout or revision the page reports: a byte that holds
 *               another field in another layout has that field's line.
 * @param off    The byte.
 * @return The text; "" for none.
 */
const char *esc_wire_help_field(uint8_t fw, uint8_t layout, uint8_t off);

/**
 * @brief The help line of an ESCape32 key.
 * @param slot Its place in ew_map_e32.
 * @return The text; "" past the last.
 */
const char *esc_wire_help_key(size_t slot);

/* ------------------------------------------------ esc_wire_draw.c: geometry */

#endif /* RCBENCH_ESC_WIRE_INT_H */
