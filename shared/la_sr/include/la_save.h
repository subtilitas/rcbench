/**
 * @file la_save.h
 * @brief A fetched logic analyser (LA) capture on the SD (Secure Digital)
 *        card: BENCH/LA/LAnnn.SR, the sigrok session file, and
 *        BENCH/LA/LAnnn.TXT, its sidecar.
 *
 * The number nnn is one above the highest LA<digits>.SR or LA<digits>.TXT
 * in the folder, 001 for an empty or missing folder; past
 * LA_SAVE_NUMBER_MAX the folder is full (FM_ERR_FULL).  The folder is made
 * on the way (card_make_dirs()).
 *
 * Each file is written as "<name>.NEW", then renamed.  A save is both files
 * or neither: a failure of the sidecar deletes the `.SR` again, and a card
 * that fills part way, is pulled or refuses a write leaves no file of
 * either name.  A ".NEW" a power cut left is deleted by the next save of
 * that name.
 *
 * The sidecar is text, one fact a line, `key: value`:
 *
 *     file: LA007.SR
 *     board: rbmod carrier
 *     iomcu: 0.24.0
 *     layout: edge
 *     pins: GP13,GP14
 *     stamp clock: 1000000Hz            (raw: sample rate)
 *     events: 19660                     (raw: samples)
 *     trigger: event 1811               (or none)
 *     end: full
 *     overflow: no
 *     capture: 98300 bytes, CRC-32 0x1C2D3E4F, checked
 *     file rate: 1000000Hz, divisor 1, samples 2840113
 *     changes: 19659 kept, 0 of unselected pins dropped, 0 on a shared stamp
 *     fetch: 1586 blocks, 0 asked again, 0 links lost
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework):
 * the card is fm_io.h's table of functions.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_LA_SAVE_H
#define RCBENCH_LA_SAVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fm_io.h"
#include "la_sr.h"
#include "la_sr_cap.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a file's name starts with. */
#define LA_SAVE_PREFIX "LA"
/** @brief The capture's extension. */
#define LA_SAVE_SR ".SR"
/** @brief The sidecar's extension. */
#define LA_SAVE_TXT ".TXT"
/** @brief The highest number a file takes. */
#define LA_SAVE_NUMBER_MAX 999u
/** @brief A trigger that never fired. */
#define LA_SAVE_NO_TRIG 0xFFFFFFFFu
/** @brief Room for a saved file's path: "BENCH/LA/LA999.TXT" and its end. */
#define LA_SAVE_PATH 24u

/** @brief One save: the capture, its facts, and the buffers it writes with. */
typedef struct {
    const fm_io_t      *io;        /**< the card                           */
    la_sr_cap_t         cap;       /**< the capture                        */
    const char         *board;     /**< the board's name                   */
    const char         *iomcu;     /**< the IOmcu's firmware version       */
    uint32_t            trig;      /**< event or sample of the trigger, or
                                        LA_SAVE_NO_TRIG                    */
    const char         *end;       /**< why the capture ended, one word    */
    bool                overflow;  /**< the capture dropped a state        */
    uint32_t            crc;       /**< CRC-32 of the capture's bytes      */
    uint32_t            blocks;    /**< fetch: blocks placed               */
    uint32_t            refetched; /**< fetch: blocks asked for again      */
    uint32_t            links_lost;/**< fetch: times the link was lost     */
    int64_t             mtime;     /**< the files' time, s since 1970      */
    la_sr_edge_t       *scratch;   /**< edge layouts: cap.count edges      */
    size_t              scratch_n; /**< edges @c scratch holds             */
    uint8_t            *chunk;     /**< the write buffer                   */
    size_t              chunk_size;/**< its bytes, at least 64             */
    const la_sr_comp_t *comp;      /**< the compressor, or NULL to store   */
    la_sr_t            *w;         /**< the archive's state                */
} la_save_t;

/** @brief What a save came to. */
typedef struct {
    unsigned         number;            /**< nnn of the files            */
    char             sr[LA_SAVE_PATH];  /**< the capture's path          */
    char             txt[LA_SAVE_PATH]; /**< the sidecar's path          */
    uint64_t         bytes;             /**< bytes of the `.SR`          */
    la_sr_err_t      sr_err;            /**< the archive's own failure   */
    la_sr_cap_info_t info;              /**< what the file holds         */
} la_save_out_t;

/**
 * @brief The number the next save takes.
 *
 * @param io The card.
 * @param number Receives it: one above the highest in the folder, 1 for
 *        none; LA_SAVE_NUMBER_MAX + 1 for a full folder.
 * @return FM_OK, or why the folder could not be read; no folder is FM_OK.
 */
fm_err_t la_save_next(const fm_io_t *io, unsigned *number);

/**
 * @brief Write the capture and its sidecar.  Blocks for the whole write:
 *        the card's task calls it.
 *
 * @param s The save.
 * @param out Receives what it came to; may be NULL.
 * @return FM_OK; FM_ERR_ARG; FM_ERR_NO_CARD, FM_ERR_CARD_GONE,
 *         FM_ERR_FULL (the card, or the folder past LA_SAVE_NUMBER_MAX),
 *         FM_ERR_DENIED, FM_ERR_NAME, FM_ERR_EXISTS, FM_ERR_IO; for a
 *         capture the archive refuses (out->sr_err says why) FM_ERR_TOO_BIG
 *         past 64MiB, FM_ERR_IO else.  No file of either name is left on
 *         any but FM_OK.
 */
fm_err_t la_save_run(const la_save_t *s, la_save_out_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_SAVE_H */
