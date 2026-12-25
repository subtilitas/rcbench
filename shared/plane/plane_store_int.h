/**
 * @file
 * @brief What plane_store.c and plane_store_move.c share.  Private to them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "plane_store.h"

/** @brief A card function's answer to a write as a request's.
 *  @param r The function's. @return The request's. */
plane_st_t pst_from_io(plane_io_res_t r);

/**
 * @brief The path of a file in a plane's folder.
 * @param out   Receives it, PLANE_PATH_SIZE bytes.
 * @param plane The plane.
 * @param file  The file's name, no longer than PLANE_FILE_NAME.
 * @return false for a plane's name plane_dir() refuses.
 */
bool pst_path(char *out, const char *plane, const char *file);

/**
 * @brief Read a plane's file; where a cut save left plane.new alone, that.
 * @param io   The card.
 * @param name The plane.
 * @param buf  Receives the bytes, one more than PLANE_FILE_MAX at most, so a
 *             larger file is seen to be larger.
 * @param len  Receives how many.
 * @return OK, ARG, MISSING, a deleted plane too, or READ.
 */
plane_st_t pst_read_file(const plane_io_t *io, const char *name, char *buf,
                         size_t *len);

/** @brief A folder's name looked for in `Planes`, without regard to case. */
typedef struct {
    const char *name;              /**< the name looked for                */
    unsigned    n;                 /**< how many entries have it           */
    char        as[FM_NAME_BUF];   /**< the first, as the card spells it   */
} pst_seek_t;

/**
 * @brief Look for a name in `Planes`; a file of that name counts too.
 * @param io The card.
 * @param s  @c name set, the rest is filled in.
 * @return false when the card does not read.
 */
bool pst_seek(const plane_io_t *io, pst_seek_t *s);

/**
 * @brief Whether a folder of the name holds no plane: it is empty, or a save
 *        cut short left a piece of plane.new and nothing else.  A whole
 *        plane.new is the plane, one of a newer format too.
 * @param io   The card.
 * @param name The folder.
 * @param buf  Room for a file, PLANE_FILE_MAX + 1 bytes.
 * @return true when a new plane may take it.
 */
bool pst_free_folder(const plane_io_t *io, const char *name, char *buf);

/**
 * @brief Whether a folder holds what is left of a deleted plane: plane.del
 *        and neither plane.csv nor plane.new.  With one of those the plane
 *        is whole and plane.del means nothing: the deletion did not get to
 *        them, or a person put the plane back.
 * @param io   The card.
 * @param name The folder.
 * @return OK for remains, MISSING for none, READ or ARG.
 */
plane_st_t pst_remains(const plane_io_t *io, const char *name);

/**
 * @brief Take the remains of a deleted plane off the card, up to
 *        PLANE_SWEEP_FILES files of them.
 * @param io   The card.
 * @param name The plane, pst_remains().
 * @return PLANE_ST_OK when nothing is left to do, PLANE_ST_MORE when files
 *         are left to take, PLANE_ST_LEFT when one does not go, READ, or
 *         DAMAGED for a folder that is the card's root: nothing goes.
 */
plane_st_t pst_sweep(const plane_io_t *io, const char *name);

/**
 * @brief Before a file is written into a plane's folder: the remains of a
 *        deleted plane of that name go, or its batches would be the new
 *        plane's.  A folder that is the card's root takes no file.
 * @param io   The card.
 * @param name The plane.
 * @return OK when none is left, else as pst_sweep().
 */
plane_st_t pst_clear(const plane_io_t *io, const char *name);

/**
 * @brief A plane of the list held against the note of a rename in it.  A
 *        rename that is over loses its note, a deletion that did not get to
 *        plane.csv its mark.
 * @param io   The card.
 * @param name The folder.
 * @return false for the old name of a folder the card has under both.
 */
bool pst_listed(const plane_io_t *io, const char *name);

/** @brief Folders with a short name pst_short_names() looks into. */
#define PLANE_SHORT_LOOK 8u

/**
 * @brief The folders no plane can be that a cut left under a short name, as
 *        DISCUS~1: an empty one goes; one with a plane's files under its new
 *        name too has the note of the rename, and that name has the same.
 * @param io The card.
 * @return How many of them need nothing of a person.
 */
unsigned pst_short_names(const plane_io_t *io);

/** @brief PLANE_REQ_RENAME. @param io The card. @param req It.
 *  @param buf Room for a file. @return How it ended. */
plane_st_t pst_rename(const plane_io_t *io, const plane_req_t *req,
                      char *buf);

/** @brief PLANE_REQ_DELETE. @param io The card. @param req It.
 *  @param buf Room for a file. @return How it ended, PLANE_ST_MORE when the
 *         plane is deleted and files of it are left. */
plane_st_t pst_delete(const plane_io_t *io, const plane_req_t *req,
                      char *buf);
