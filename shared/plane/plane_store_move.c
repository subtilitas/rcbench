/**
 * @file
 * @brief A plane renamed and deleted on the card, each with one step that
 *        counts.  See plane_store.h and plane_store_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_store_int.h"

#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "fm_crc.h"
#include "fm_rules.h"

/**
 * @brief Read the plane a rename or a deletion is for, and hold it against the
 *        one the panel has: another card may have one of the same name.
 * @param io  The card.
 * @param req The request.
 * @param buf Room for the file.
 * @return OK, CHANGED, or as pst_read_file().
 */
static plane_st_t the_one(const plane_io_t *io, const plane_req_t *req,
                          char *buf)
{
    size_t len = 0u;
    const plane_st_t st = pst_read_file(io, req->name, buf, &len);
    if (st != PLANE_ST_OK || req->force) {
        return st;
    }
    return (fm_crc32(0u, buf, len) == req->crc) ? PLANE_ST_OK
                                                : PLANE_ST_CHANGED;
}

/* ---------------------------------------------------------------- DELETE */

/** @brief Whether a file of a plane's folder is the panel's own: plane.csv,
 *         plane.new, the note of a rename, batch_NNN.csv and .new.
 *  @param name The file's name. @return true then. */
static bool own_file(const char *name)
{
    if (fm_same_path(name, PLANE_FILE_NAME)
        || fm_same_path(name, PLANE_FILE_NEW)
        || fm_same_path(name, PLANE_FILE_REN)) {
        return true;
    }
    static const char k_head[] = "batch_";
    const size_t head = sizeof(k_head) - 1u;
    if (strlen(name) != sizeof("batch_NNN.csv") - 1u) {
        return false;
    }
    for (size_t i = head; i < head + 3u; ++i) {
        if (name[i] < '0' || name[i] > '9') {
            return false;
        }
    }
    char lead[sizeof(k_head)];
    (void)snprintf(lead, sizeof(lead), "%.*s", (int)head, name);
    return fm_same_path(lead, k_head)
           && (fm_same_path(&name[head + 3u], ".csv")
               || fm_same_path(&name[head + 3u], ".new"));
}

/** @brief The plane's own files, as many as a sweep takes at once. */
typedef struct {
    char    name[PLANE_SWEEP_FILES][sizeof("batch_007.csv")]; /**< them */
    uint8_t n;       /**< how many          */
    bool    more;    /**< the folder has more */
} own_t;

/** @brief The walk of a plane's folder for own_t.  @param ctx It.
 *  @param name An entry. @param is_dir It is a folder. */
static void take_own(void *ctx, const char *name, bool is_dir)
{
    own_t *o = (own_t *)ctx;
    if (is_dir || !own_file(name)) {
        return;
    }
    if (o->n >= PLANE_SWEEP_FILES) {
        o->more = true;
        return;
    }
    (void)snprintf(o->name[o->n++], sizeof(o->name[0]), "%s", name);
}

/** @brief A file goes; one that is not there is gone.
 *  @param io The card. @param path It. @return OK, or why it does not. */
static plane_st_t drop(const plane_io_t *io, const char *path)
{
    const plane_io_res_t r = io->remove(io->ctx, path);
    return (r == PLANE_IO_MISSING) ? PLANE_ST_OK : pst_from_io(r);
}

/** @brief Whether a file is in a plane's folder.
 *  @param io The card. @param name The plane. @param file The file.
 *  @return OK for one that is, else MISSING, READ or ARG. */
static plane_st_t there(const plane_io_t *io, const char *name,
                        const char *file)
{
    char path[PLANE_PATH_SIZE], byte;
    if (!pst_path(path, name, file)) {
        return PLANE_ST_ARG;
    }
    const int32_t n = io->read(io->ctx, path, &byte, 1u);
    return (n >= 0) ? PLANE_ST_OK
                    : (n == -1) ? PLANE_ST_MISSING : PLANE_ST_READ;
}

bool pst_gone(const plane_io_t *io, const char *name)
{
    return there(io, name, PLANE_FILE_DEL) == PLANE_ST_OK;
}

plane_st_t pst_sweep(const plane_io_t *io, const char *name)
{
    /* One caller at a time (plane_store.h): off the task's stack. */
    static char dir[PLANE_DIR_SIZE], mark[PLANE_PATH_SIZE];
    static char path[PLANE_DIR_SIZE + sizeof("batch_007.csv")];
    static own_t o;
    o.n = 0u;
    o.more = false;
    if (plane_dir(dir, sizeof(dir), name) != FM_NAME_OK
        || !pst_path(mark, name, PLANE_FILE_DEL)) {
        return PLANE_ST_ARG;
    }
    if (!io->walk(io->ctx, dir, take_own, &o)) {
        return PLANE_ST_READ;
    }
    for (uint8_t i = 0u; i < o.n; ++i) {
        (void)snprintf(path, sizeof(path), "%s/%s", dir, o.name[i]);
        const plane_st_t st = drop(io, path);
        if (st != PLANE_ST_OK) {
            return st;
        }
    }
    if (o.more) {
        return PLANE_ST_MORE;
    }
    /* The mark last: while a file of the plane is there, it is deleted. */
    const plane_st_t st = drop(io, mark);
    if (st == PLANE_ST_OK) {
        /* A person's own files keep the folder. */
        (void)io->remove_dir(io->ctx, dir);
    }
    return st;
}

plane_st_t pst_clear(const plane_io_t *io, const char *name)
{
    plane_st_t st = there(io, name, PLANE_FILE_DEL);
    if (st != PLANE_ST_OK) {
        return (st == PLANE_ST_MISSING) ? PLANE_ST_OK : st;
    }
    st = PLANE_ST_MORE;
    while (st == PLANE_ST_MORE) {
        st = pst_sweep(io, name);
    }
    return st;
}

/* ---------------------------------------------------------------- RENAME */

/** @brief The note of a rename: the two names, a line each. */
typedef struct {
    char from[FM_NAME_BUF];  /**< the old name */
    char to[FM_NAME_BUF];    /**< the new one  */
} note_t;

/** @brief Bytes of a note at most. */
#define NOTE_MAX (2u * FM_NAME_BUF)

/** @brief A note's line. @param at The text; moved behind the line.
 *  @param end Its end. @param out Receives it. @return false without one. */
static bool note_line(const char **at, const char *end, char *out)
{
    const char *nl = memchr(*at, '\n', (size_t)(end - *at));
    if (nl == NULL || nl == *at || (size_t)(nl - *at) >= FM_NAME_BUF) {
        return false;
    }
    memcpy(out, *at, (size_t)(nl - *at));
    out[nl - *at] = '\0';
    *at = nl + 1;
    return true;
}

/** @brief The note in a plane's folder. @param io The card. @param name The
 *         folder. @param out Receives it, "" for a piece of one.
 *  @return OK for a folder with one, else MISSING, READ or ARG. */
static plane_st_t read_note(const plane_io_t *io, const char *name, note_t *out)
{
    char path[PLANE_PATH_SIZE];
    static char buf[NOTE_MAX];
    memset(out, 0, sizeof(*out));
    if (!pst_path(path, name, PLANE_FILE_REN)) {
        return PLANE_ST_ARG;
    }
    const int32_t n = io->read(io->ctx, path, buf, sizeof(buf));
    if (n < 0) {
        return (n == -1) ? PLANE_ST_MISSING : PLANE_ST_READ;
    }
    const char *at = buf, *end = buf + n;
    if (!note_line(&at, end, out->from) || !note_line(&at, end, out->to)) {
        memset(out, 0, sizeof(*out));
    }
    return PLANE_ST_OK;
}

/** @brief Whether the folder of a note is on the card under its other name
 *         too: a cut in the rename left both.
 *  @param io The card. @param name The folder. @param note Its note.
 *  @return TWICE then, OK for one name, READ. */
static plane_st_t both_names(const plane_io_t *io, const char *name,
                       const note_t *note)
{
    const char *other = fm_same_path(name, note->to) ? note->from : note->to;
    static note_t twin;
    if (other[0] == '\0' || fm_same_path(name, other)) {
        return PLANE_ST_OK;
    }
    const plane_st_t st = read_note(io, other, &twin);
    if (st != PLANE_ST_OK) {
        return (st == PLANE_ST_READ) ? st : PLANE_ST_OK;
    }
    return (strcmp(twin.from, note->from) == 0
            && strcmp(twin.to, note->to) == 0) ? PLANE_ST_TWICE : PLANE_ST_OK;
}

/** @brief The note goes. @param io The card. @param name The folder. */
static void drop_note(const plane_io_t *io, const char *name)
{
    char path[PLANE_PATH_SIZE];
    if (pst_path(path, name, PLANE_FILE_REN)) {
        (void)io->remove(io->ctx, path);    /* the next list tries again */
    }
}

bool pst_listed(const plane_io_t *io, const char *name)
{
    static note_t note;
    if (read_note(io, name, &note) != PLANE_ST_OK) {
        return true;
    }
    const plane_st_t st = both_names(io, name, &note);
    if (st == PLANE_ST_OK) {
        drop_note(io, name);
    }
    return st != PLANE_ST_TWICE || fm_same_path(name, note.to);
}

/** @brief Whether a plane's folder stands in `Planes` once: a rename or a
 *         DELETE of one that stands there twice would take the files of the
 *         other name.
 *  @param io The card. @param name The plane.
 *  @return OK, TWICE, MISSING or READ. */
static plane_st_t stands_once(const plane_io_t *io, const char *name)
{
    pst_seek_t s = { .name = name };
    static note_t note;
    if (!pst_seek(io, &s)) {
        return PLANE_ST_READ;
    }
    if (s.n != 1u) {
        return (s.n == 0u) ? PLANE_ST_MISSING : PLANE_ST_TWICE;
    }
    const plane_st_t st = read_note(io, name, &note);
    return (st == PLANE_ST_OK)        ? both_names(io, name, &note)
           : (st == PLANE_ST_MISSING) ? PLANE_ST_OK : st;
}

plane_st_t pst_delete(const plane_io_t *io, const plane_req_t *req, char *buf)
{
    char mark[PLANE_PATH_SIZE];
    if (!pst_path(mark, req->name, PLANE_FILE_DEL)) {
        return PLANE_ST_ARG;
    }
    if (!pst_gone(io, req->name)) {
        plane_st_t st = stands_once(io, req->name);
        if (st == PLANE_ST_OK) {
            st = the_one(io, req, buf);
        }
        if (st != PLANE_ST_OK) {
            return st;
        }
        /* The step that counts.  An empty file takes a line of the folder
         * and no room of its own, so a full card takes it too. */
        const plane_io_res_t r = io->write(io->ctx, mark, "", 0u);
        if (r != PLANE_IO_OK) {
            (void)io->remove(io->ctx, mark);
            if (!pst_gone(io, req->name)) {
                return pst_from_io(r);
            }
        }
    }
    /* Deleted from here on.  What does not go now goes with a later list. */
    return (pst_sweep(io, req->name) == PLANE_ST_MORE) ? PLANE_ST_MORE
                                                       : PLANE_ST_OK;
}

/** @brief The new name made free: no folder has it, or one without a plane,
 *         which goes.
 *  @param io The card. @param name The name. @param buf Room for a file.
 *  @return OK, EXISTS, READ, or why the remains of a deleted plane stay. */
static plane_st_t make_free(const plane_io_t *io, const char *name, char *buf)
{
    static char dir[PLANE_DIR_SIZE], tmp[PLANE_PATH_SIZE];
    pst_seek_t s = { .name = name };
    if (!pst_seek(io, &s)) {
        return PLANE_ST_READ;
    }
    if (s.n == 0u) {
        return PLANE_ST_OK;
    }
    const plane_st_t st = pst_clear(io, s.as);
    if (st != PLANE_ST_OK) {
        return st;
    }
    if (!pst_free_folder(io, s.as, buf) || !pst_path(tmp, s.as, PLANE_FILE_NEW)
        || plane_dir(dir, sizeof(dir), s.as) != FM_NAME_OK) {
        return PLANE_ST_EXISTS;
    }
    /* Only an empty folder goes: anything else in it keeps the name. */
    const plane_io_res_t gone = io->remove_dir(io->ctx, dir);
    if (gone != PLANE_IO_OK && gone != PLANE_IO_MISSING) {
        (void)io->remove(io->ctx, tmp);
        (void)io->remove_dir(io->ctx, dir);
    }
    if (!pst_seek(io, &s)) {
        return PLANE_ST_READ;
    }
    return (s.n == 0u) ? PLANE_ST_OK : PLANE_ST_EXISTS;
}

plane_st_t pst_rename(const plane_io_t *io, const plane_req_t *req, char *buf)
{
    static char from[PLANE_DIR_SIZE], to[PLANE_DIR_SIZE], text[NOTE_MAX];
    static note_t note;
    char path[PLANE_PATH_SIZE];
    if (plane_dir(from, sizeof(from), req->name) != FM_NAME_OK
        || plane_dir(to, sizeof(to), req->to) != FM_NAME_OK
        || !pst_path(path, req->name, PLANE_FILE_REN)) {
        return PLANE_ST_ARG;
    }
    plane_st_t st = the_one(io, req, buf);
    if (st == PLANE_ST_OK) {
        st = stands_once(io, req->name);
    }
    if (st == PLANE_ST_OK && !fm_same_path(from, to)) {
        st = make_free(io, req->to, buf);
    }
    if (st != PLANE_ST_OK || strcmp(from, to) == 0) {
        return st;
    }
    const int n = snprintf(text, sizeof(text), "%s\n%s\n", req->name, req->to);
    plane_io_res_t r = io->write(io->ctx, path, text, (size_t)n);
    if (r == PLANE_IO_OK) {
        r = io->rename(io->ctx, from, to);
    }
    if (r != PLANE_IO_OK && (fm_same_path(from, to)
                             || read_note(io, req->to, &note) != PLANE_ST_OK)) {
        drop_note(io, req->name);
        return pst_from_io(r);
    }
    /* The folder has its new name.  A card that failed between the two may
     * hold the old one too: the note then stays and says which counts. */
    if (r == PLANE_IO_OK
        || read_note(io, req->name, &note) == PLANE_ST_MISSING) {
        drop_note(io, req->to);
    }
    return PLANE_ST_OK;
}
