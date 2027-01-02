/**
 * @file
 * @brief What node_bui.c, node_bui_set.c, node_bui_page.c and
 *        node_bui_ang.c share: SETUP's tiles, rows, values and choices,
 *        the words, and the band's state.  Not for other files.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "dial_text.h"
#include "node_bui.h"
#include "ui_theme.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a row opens. */
typedef enum {
    NB_RK_PICK = 0, /**< a popup list */
    NB_RK_PAD,      /**< the keypad */
    NB_RK_KEYS,     /**< the keyboard */
} nb_rowkind_t;

/** @brief The keys of a keyboard page: 4, 5 and 5 in its rows. */
#define NB_KPAGE_KEYS 14u
/** @brief A text line of I2C SCAN's list, px: the answers are results, not
 *  buttons. */
#define NB_SCAN_LINE_P 22
/** @brief The most addresses I2C SCAN lists. */
#define NB_SCAN_MAX 24u
/** @brief The colour of the choice in force and of the primary button: the
 *  display node's blue (nui_color()). */
#define NB_C_SEL UI_C_ACCENT
/** @brief The keypad's longest number, digits. */
#define NB_PAD_DIGITS 5u

/**
 * @brief A word of the table in a language.
 * @param lang RCNODE_LANG_*
 * @param id   the word
 * @return the word, static text
 */
const char *nb_tx(uint8_t lang, dial_text_id_t id);

/**
 * @brief The hub's tiles in the role the node runs.
 * @param s   the state
 * @param out receives nb_tile_t values, NB_T_N at most
 * @return their count
 */
unsigned nb_tiles(const nb_t *s, uint8_t *out);

/**
 * @brief A tile's rows.
 * @param tile nb_tile_t
 * @param out  receives nrf_row_t values, NB_ROWS at most
 * @return their count; 0 for a tool's tile
 */
unsigned nb_tile_rows(uint8_t tile, uint8_t *out);

/**
 * @brief A tile's name and line.
 * @param lang RCNODE_LANG_*
 * @param tile nb_tile_t
 * @param name receives the name
 * @param line receives the line
 */
void nb_tile_text(uint8_t lang, uint8_t tile, const char **name,
                  const char **line);

/**
 * @brief A row's name.
 * @param lang RCNODE_LANG_*
 * @param row  nrf_row_t
 * @return the name, static text
 */
const char *nb_row_name(uint8_t lang, uint8_t row);

/**
 * @brief What a row opens.
 * @param row nrf_row_t
 * @return nb_rowkind_t
 */
uint8_t nb_row_kind(uint8_t row);

/**
 * @brief A row's value as SETUP edits it.
 * @param s    the state
 * @param lang RCNODE_LANG_*
 * @param row  nrf_row_t
 * @param buf  receives it
 * @param n    its size
 */
void nb_row_value(const nb_t *s, uint8_t lang, uint8_t row, char *buf,
                  size_t n);

/**
 * @brief A row's value in force, for UNSAVED CHANGES.
 * @param s    the state
 * @param lang RCNODE_LANG_*
 * @param row  nrf_row_t
 * @param buf  receives it
 * @param n    its size
 */
void nb_row_saved(const nb_t *s, uint8_t lang, uint8_t row, char *buf,
                  size_t n);

/**
 * @brief A popup list's choices.
 * @param s   the state
 * @param row nrf_row_t
 * @return their count
 */
unsigned nb_opts(const nb_t *s, uint8_t row);

/**
 * @brief A choice's label.
 * @param s    the state
 * @param lang RCNODE_LANG_*
 * @param row  nrf_row_t
 * @param i    the choice
 * @param buf  a buffer the label may be written to
 * @param n    its size
 * @return the label
 */
const char *nb_opt_label(const nb_t *s, uint8_t lang, uint8_t row,
                         unsigned i, char *buf, size_t n);

/**
 * @brief The choice SETUP's copy holds.
 * @param s   the state
 * @param row nrf_row_t
 * @return its index
 */
unsigned nb_opt_now(const nb_t *s, uint8_t row);

/**
 * @brief Take a choice into SETUP's copy.
 * @param s   the state
 * @param row nrf_row_t
 * @param i   the choice
 */
void nb_opt_take(nb_t *s, uint8_t row, unsigned i);

/**
 * @brief The rows whose value SETUP's copy changed, in the hub's order.
 * @param s   the state
 * @param out receives nrf_row_t values, NRF_ROW_N at most
 * @return their count
 */
unsigned nb_changed(const nb_t *s, uint8_t *out);

/**
 * @brief The keypad's range: "50 TO 10000µΩ", "0, 10 TO 500mm".
 * @param lang RCNODE_LANG_*
 * @param row  nrf_row_t
 * @param buf  receives it
 * @param n    its size
 */
void nb_pad_range(uint8_t lang, uint8_t row, char *buf, size_t n);

/**
 * @brief The keypad's field: the digits with the unit, "500µΩ", or VOLTAGE
 *        FACTOR's number, "4.030" of the digits 4030.
 * @param s   the state: the row and the digits
 * @param buf receives it
 * @param n   its size
 */
void nb_pad_text(const nb_t *s, char *buf, size_t n);

/**
 * @brief The number the 1.69's stepper starts from: the row's value, or its
 *        default while it cannot be read.
 * @param s the state: the row and SETUP's copy
 * @return the number, as the keypad's digits name it
 */
unsigned nb_pad_now(const nb_t *s);

/**
 * @brief Take the keypad's number into SETUP's copy.
 * @param s the state
 * @return false when it is out of range: nothing taken
 */
bool nb_pad_take(nb_t *s);

/**
 * @brief Take the keyboard's NAME into SETUP's copy: the spaces at either
 *        end dropped, "" for none.
 * @param s the state
 * @return false when the node's rule refuses it
 */
bool nb_name_take(nb_t *s);

/**
 * @brief The 1.69's - and + on the stepper: SHUNT by the step of the value
 *        (5, 10, 50, 100µΩ), LENGTH by naf_len_turn(), inside the range;
 *        the number in s->buf.
 * @param s the state
 * @param n -1 or +1
 */
void nb_pad_step(nb_t *s, int n);

/**
 * @brief The 1.69's - and + on NAME: the character at the cursor through
 *        the keyboard's characters (nb_kpage()'s pages in order), wrapping;
 *        at the end of the name a new character.
 * @param s the state
 * @param n -1 or +1
 */
void nb_name_step(nb_t *s, int n);

/**
 * @brief The keyboard's characters on a page, in its rows' order.
 * @param page 0 to NB_KPAGES - 1
 * @return NB_KPAGE_KEYS characters or fewer, NUL ended
 */
const char *nb_kpage(unsigned page);

/**
 * @brief The band's state line from the readings.
 * @param l    the readings
 * @param word receives the link's word
 * @param st   receives the state
 */
void nb_state_of(const nb_live_t *l, const char **word, nui_state_t *st);

/**
 * @brief The role's word: "POWER", "ANGLE".
 * @param lang RCNODE_LANG_*
 * @param role RCNODE_ROLE_*
 * @return the word, static text
 */
const char *nb_role_word(uint8_t lang, uint8_t role);

/**
 * @brief The home's page: the POWER home, the ANGLE home, the boot screen
 *        in another role (node_bui_ang.c, node_bui_page.c).
 * @param s   the state
 * @param l   the readings
 * @param p   the page
 */
void nb_page_angle(const nb_t *s, const nb_live_t *l, nui_page_t *p);

/**
 * @brief CALIBRATE's step screen or its result (node_bui_ang.c).
 * @param s the state
 * @param l the readings
 * @param p the page
 */
void nb_page_cal(const nb_t *s, const nb_live_t *l, nui_page_t *p);

/**
 * @brief The keypad and the keyboard (node_bui_keys.c).
 * @param s the state
 * @param l the readings
 * @param p the page
 */
void nb_page_keys(const nb_t *s, const nb_live_t *l, nui_page_t *p);

#ifdef __cplusplus
}
#endif
