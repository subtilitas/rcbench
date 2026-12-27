/**
 * @file
 * @brief SETUP > WIRELESS' PRINTER entry, the label printer's rows, and the
 *        frame task's side of a print that the screens share.
 *
 * | Row | Value | A press |
 * | --- | --- | --- |
 * | Scan for printer | SCAN, SCANNING, FOUND n, NONE FOUND, STOPPED BY ARM | SEARCH opens and scans 10s |
 * | Bound printer | its name, else its address, or NONE | SEARCH opens on the last scan's list |
 * | Driver | `T50M PRO V1 BUILT IN`, `NIIMBOT B1 V2 CARD`, NO PRINTER FILE, `FILE ERROR E07 LINE 12` | the driver list |
 * | Address | the bound address, or -- | none |
 * | State | NOT BOUND, IDLE, LINKED, the job's phase or its last result | none |
 * | Roll | `40x30mm GAP 3mm`, NO LABEL, or -- | for a file of `roll source fixed`: its rolls |
 * | Labels left | the printer's count, or -- | none |
 * | Read printer | the bound printer's name | a QUERY job |
 * | Test label | the bound printer's name | the test label |
 *
 * The printer is bound by its public address and name in SETUP's text
 * settings `prn_ble` and `prn_name` (a random address binds nothing);
 * SEARCH's BIND writes them and the id of the printer file the scan
 * matched (`prn_drv`) and asks a save, its UNBIND (a 2s hold) clears the
 * address and the name.  SEARCH lists a device that matches a printer file
 * (prn_index.h) with the file's name; a scan that heard devices and matched
 * none says NO PRINTER FILE MATCHES with their count.
 *
 * The driver list (a tap on Driver), at most 8 rows: the files in force,
 * the one that matches the bound printer best first (a tap takes it into
 * `prn_drv`); each refused card file with its code and line (a tap puts it
 * on the band); each card file a built-in file of its id outranks; the
 * files past the 16th (E31); RESCAN FILES last, which reads the card
 * folder again (wireless_printer_set_rescan()).  A pick and RESCAN FILES
 * are refused while a job, a scan or an update runs.  A list longer than
 * 8 rows shows its first 7 and RESCAN FILES.
 *
 * Roll: a printer file of `roll source fixed` lists its rolls; a tap keeps
 * the roll in `prn_roll` as `40x30`.
 *
 * Refusals, each with its text on the band: a scan while ARMED, while a
 * job or a scan runs, while a device update runs, and when Bluetooth does
 * not come up within 10s; a bind or an unbind while a job or a device
 * update runs.  The update's start is refused while a job or a scan runs
 * (print_ctl_busy()).  Read printer and Test label are locked, the reason
 * on their help line, with no printer bound, while a job runs and while
 * an update runs; Test label also while ARMED.  The entry opened with a
 * printer bound and its roll unknown asks a QUERY.
 *
 * wireless_printer_tick() runs every frame on the frame task, whatever the
 * screen: a label of the active servo that printed marks it printed
 * (servo_active_set_printed()), a request that failed puts its error on
 * the band, a scan the controller refused says why, and SETUP repaints
 * when the view changes.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "gfx.h"
#include "print_ctl.h"
#include "wireless_pane.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The entry's rows, 9. */
#define WL_PRINTER_ROWS 9
/** @brief The ids the session keeps as printed, the oldest given up. */
#define WL_PRINTED_MAX 8u

/**
 * @brief The entry's rows, in the table's order.
 * @param out The rows, NULL to count.
 * @param max Their room.
 * @return The count, WL_PRINTER_ROWS.
 */
int wireless_printer_rows(wl_row_t *out, int max);

/**
 * @brief The entry's line on the left list: NOT BOUND, the job's phase,
 *        or the bound printer's name.
 * @param buf Takes the words.
 * @param n   Its size, bytes.
 * @param ink Takes their colour.
 * @return @p buf; "" with no buffer.
 */
const char *wireless_printer_state(char *buf, size_t n, gfx_color_t *ink);

/** @brief The entry was opened: a QUERY when a printer is bound, its roll
 *         unknown, no job runs and the bench is SAFE. */
void wireless_printer_opened(void);

/**
 * @brief A view's request in words: CONNECTING, READING ROLL, BUILDING
 *        LABEL, SENDING 3/5, PRINTING, CHECKING COUNT, PRINTED, 293 LEFT,
 *        ROLL READ, or the error's text.
 * @param v   The view.
 * @param buf Takes the words.
 * @param n   Its size, bytes.
 * @return @p buf; "" for no buffer, or for a view with no request.
 */
const char *wireless_printer_job_word(const print_view_t *v, char *buf,
                                      size_t n);

/**
 * @brief Whether a printer is bound: SETUP's address is one.
 * @return true when a printer is bound.
 */
bool wireless_printer_bound(void);

/**
 * @brief The bound printer's name, else its address; "" with none bound.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
void wireless_printer_name(char *out, size_t n);

/**
 * @brief Whether a label of @p id printed this session: one of the last
 *        WL_PRINTED_MAX ids whose label ended DONE, whichever servo was
 *        active then.
 * @param id The id; NULL is none.
 * @return true when a label of @p id printed this session.
 */
bool wireless_printer_printed(const char *id);

/** @brief Frame task, every frame: the printed mark, the band's notices
 *         and SETUP's repaint from the view's changes. */
void wireless_printer_tick(void);

/** @brief Forget what the tick saw and the printed ids (the tests). */
void wireless_printer_reset(void);

/**
 * @brief The panel's rescan of the printer files, for RESCAN FILES.
 * @param fn It: true when the rescan is taken; NULL none (RESCAN FILES
 *           then says the card is busy).
 */
void wireless_printer_set_rescan(bool (*fn)(void));

/**
 * @brief Driver's value: the file that drives the bound printer's id
 *        (`prn_drv`) with its version and place, the card file's refusal
 *        when no file of that id loads, or NO PRINTER FILE.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
void wireless_printer_driver_word(char *out, size_t n);

/**
 * @brief A file in force in words: `T50M PRO V1 BUILT IN`, `NIIMBOT B1 V2
 *        CARD`.
 * @param e   The entry.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
void wireless_printer_file_word(const prn_entry_t *e, char *out, size_t n);

/**
 * @brief A refusal in words: `FILE ERROR E07 LINE 12`, `FILE ERROR E31`.
 * @param e   The entry.
 * @param out Takes it.
 * @param n   Its size, bytes.
 */
void wireless_printer_refusal_word(const prn_entry_t *e, char *out, size_t n);

/**
 * @brief The roll `prn_roll` names.
 * @param w_mm Receives its width, mm, 0 when the setting names none.
 * @param h_mm Receives its height, mm.
 */
void wireless_printer_roll_of(uint8_t *w_mm, uint8_t *h_mm);

/** @brief Scan for printer; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_scan_row;
/** @brief Bound printer; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_bind_row;
/** @brief Driver; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_drv_row;
/** @brief Address; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_addr_row;
/** @brief State; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_state_row;
/** @brief Roll; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_roll_row;
/** @brief Labels left; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_left_row;
/** @brief Read printer; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_query_row;
/** @brief Test label; public for the tests. */
extern const ui_setlist_custom_t wireless_printer_test_row;

#ifdef __cplusplus
}
#endif
