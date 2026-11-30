/**
 * @file panel_prnfetch.h
 * @brief PRINTER FILES on UPDATES' devices' page: the release's signed
 *        bundle of label printer files fetched through wifi_access's
 *        DEVICE job and written to the SD card (shared/prnfiles).
 *
 * The row's hold starts the fetch: a DEVICE job for
 * `rcbench-printers-vX.Y.Z.txt` of the release the panel runs, at most
 * PRNB_BYTES_MAX bytes, with its `.sig` verified under the pinned release
 * key.  The gate is a device image's (upd_dev_gate()): refused while
 * ARMED, while a log run is open or another update runs.  The card's part
 * runs on the task `prnfetch`, made for the one job and gone after it:
 * prnb_take() with the card folder CARD_PRINTER_CONF, then the printer
 * files are read again.  The row shows the result; the band says it once.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>

/**
 * @brief Once a frame: the row's view, its hold, the download's end and
 *        the card's job.
 * @param armed ARMED, an arm waiting or an ARM queued
 */
void prnfetch_service(bool armed);

/**
 * @brief Start a read of CARD_PRINTER_CONF when one is wanted and no fetch
 *        works in the folder (prnb_scan_due()); never waits.  While a
 *        fetch holds the folder the whole read waits and @p want stays
 *        set.
 * @param want a read is wanted; cleared when the read starts
 * @return true when the read starts: the caller reads the folder, then
 *         calls panel_prnfetch_scan_end()
 */
bool panel_prnfetch_scan_begin(atomic_bool *want);

/** @brief End the read panel_prnfetch_scan_begin() started: a fetch may
 *         work in the folder again. */
void panel_prnfetch_scan_end(void);

/**
 * @brief Share the printer folder for one short call on @p path: the
 *        driver's read, or a FILES or web file manager call
 *        (prnb_path_in_folder()); never waits.
 * @param path  the call's path from the card's root, no leading `/`
 * @param moves the call renames or removes
 * @param held  takes whether a share was taken: give it back with
 *              panel_prnfetch_unshare() after the call
 * @return false while a fetch or the folder read holds the folder: the
 *         call answers busy or tries again later
 */
bool panel_prnfetch_share(const char *path, bool moves, bool *held);

/** @brief Give back a share panel_prnfetch_share() took. */
void panel_prnfetch_unshare(void);

/**
 * @brief Undo a fetch's cut on the card: each `<id>.OLD` in
 *        CARD_PRINTER_CONF without its `<id>.prn` gets its name back, and
 *        an `<id>.NEW` beside it goes (prnb_recover()).  The caller holds
 *        the card and the read panel_prnfetch_scan_begin() started;
 *        panel_prnfiles.c calls it before each walk of the folder.
 */
void panel_prnfetch_recover(void);

/** @brief Whether a fetch runs. @return true from the hold to the card's
 *         end */
bool panel_prnfetch_busy(void);
