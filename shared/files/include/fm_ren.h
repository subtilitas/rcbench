/**
 * @file
 * @brief A plane's folder that a cut RENAME left under two names, and the
 *        note that tells it (CARD_PLANE_REN).
 *
 * The note stands in the folder from before a rename until after it, with the
 * old name and the new one.  Two folders of `Planes` with the same note are
 * one folder under two names.  A note without such a second folder is stale:
 * the rename ended or never began.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "fm_io.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The note of a rename: the two names. */
typedef struct {
    char from[FM_NAME_BUF];  /**< the old name */
    char to[FM_NAME_BUF];    /**< the new one  */
} fm_ren_note_t;

/** @brief Bytes of a note at most: the two names, a line each. */
#define FM_REN_MAX ((size_t)2u * FM_NAME_BUF)

/**
 * @brief A note's text.
 * @param text Its bytes.
 * @param n    How many.
 * @param out  Receives the names, both "" for a piece of a note.
 */
void fm_ren_parse(const char *text, size_t n, fm_ren_note_t *out);

/**
 * @brief Whether a folder of `Planes` can be another name of one that has a
 *        note: a name of the note, or one with a "~", the short name a cut
 *        removal leaves of a long one.
 * @param name   The folder asked about.
 * @param folder The one with the note.
 * @param note   The note.
 * @return false for @p folder itself, in any case
 */
bool fm_ren_other(const char *name, const char *folder,
                  const fm_ren_note_t *note);

/**
 * @brief Whether a path is in, or is, a plane's folder that stands under two
 *        names.  A stale note is taken off the card on the way.
 * @param io   The card, held.
 * @param path The path.
 * @return FM_ERR_TWO_NAMES then, FM_OK, or the card's failure
 */
fm_err_t fm_ren_check(const fm_io_t *io, const char *path);

#ifdef __cplusplus
}
#endif
