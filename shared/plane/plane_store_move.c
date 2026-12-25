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

#include "base_crc32.h"
#include "card_tree.h"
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
    return (base_crc32_fast(0u, buf, len) == req->crc) ? PLANE_ST_OK
                                                : PLANE_ST_CHANGED;
}

/** @brief The walk of a plane's folder for `Planes`, which the card's root
 *         has.  @param ctx The bool that receives it. @param name An entry.
 *  @param is_dir It is a folder. */
static void take_root(void *ctx, const char *name, bool is_dir)
{
    if (is_dir && fm_same_path(name, CARD_PLANES)) {
        *(bool *)ctx = true;
    }
}

/**
 * @brief Whether a plane's folder is one of its own.
 *
 * A repair of the card can leave a folder's name without a place on it, first
 * cluster 0.  FatFs opens the root of the card under that name, so what is
 * written and removed there would be the root's.
 *
 * @param io   The card.
 * @param name The plane.
 * @return OK, for a folder that is not there too, else DAMAGED, READ or ARG.
 */
static plane_st_t own_folder(const plane_io_t *io, const char *name)
{
    static char dir[PLANE_DIR_SIZE];
    bool root = false;
    if (plane_dir(dir, sizeof(dir), name) != FM_NAME_OK) {
        return PLANE_ST_ARG;
    }
    if (!io->walk(io->ctx, dir, take_root, &root)) {
        return PLANE_ST_READ;
    }
    return root ? PLANE_ST_DAMAGED : PLANE_ST_OK;
}

/* ---------------------------------------------------------------- DELETE */

/**
 * @brief Whether a name is what a cut removal leaves of a batch's file.
 *
 * "batch_007.csv" has a long name on the card and a short one, which FatFs
 * makes of the first letters, "~" and a hexadecimal number: BATCH_~1.CSV,
 * BAT~E77D.CSV.  The long one goes first, so a cut can leave the short one,
 * and the card lists that.
 *
 * @param name The file's name.
 * @return true for one of that form, in capitals as the card spells it.
 */
static bool batch_piece(const char *name)
{
    static const char k_head[] = "BATCH_";
    if (strlen(name) != sizeof("BATCH_~1.CSV") - 1u
        || (strcmp(&name[8], ".CSV") != 0 && strcmp(&name[8], ".NEW") != 0)) {
        return false;
    }
    size_t at = 0u;
    while (k_head[at] != '\0' && name[at] == k_head[at]) {
        ++at;
    }
    /* gen_numname() of FatFs writes four digits at most. */
    if (at < 8u - sizeof("~E77D") + 1u || name[at] != '~') {
        return false;
    }
    for (++at; at < 8u; ++at) {
        if (strchr("0123456789ABCDEF", name[at]) == NULL) {
            return false;
        }
    }
    return true;
}

/** @brief Whether a file of a deleted plane's folder is the panel's own:
 *         the note of a rename, batch_NNN.csv and .new, and what a cut
 *         removal left of one.
 *  @param name The file's name. @return true then. */
static bool own_file(const char *name)
{
    static const char k_head[] = "batch_";
    const size_t head = sizeof(k_head) - 1u;
    if (fm_same_path(name, PLANE_FILE_REN) || batch_piece(name)) {
        return true;
    }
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
    bool    root;    /**< it is the card's root, own_folder() */
} own_t;

/** @brief The walk of a plane's folder for own_t.  @param ctx It.
 *  @param name An entry. @param is_dir It is a folder. */
static void take_own(void *ctx, const char *name, bool is_dir)
{
    own_t *o = (own_t *)ctx;
    take_root(&o->root, name, is_dir);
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

/** @brief A file of a plane's folder goes. @param io The card. @param name
 *         The plane. @param file The file. @return As drop(), or ARG. */
static plane_st_t drop_in(const plane_io_t *io, const char *name,
                          const char *file)
{
    char path[PLANE_PATH_SIZE];
    return pst_path(path, name, file) ? drop(io, path) : PLANE_ST_ARG;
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

/** @brief Whether a folder holds a plane: plane.csv or plane.new stands.
 *  @param io The card. @param name The folder.
 *  @return OK, MISSING, READ or ARG. */
static plane_st_t whole(const plane_io_t *io, const char *name)
{
    const plane_st_t st = there(io, name, PLANE_FILE_NAME);
    return (st == PLANE_ST_MISSING) ? there(io, name, PLANE_FILE_NEW) : st;
}

plane_st_t pst_remains(const plane_io_t *io, const char *name)
{
    const plane_st_t mark = there(io, name, PLANE_FILE_DEL);
    if (mark != PLANE_ST_OK) {
        return mark;
    }
    const plane_st_t st = whole(io, name);
    return (st == PLANE_ST_OK)        ? PLANE_ST_MISSING
           : (st == PLANE_ST_MISSING) ? PLANE_ST_OK : st;
}

plane_st_t pst_sweep(const plane_io_t *io, const char *name)
{
    /* One caller at a time (plane_store.h): off the task's stack. */
    static char dir[PLANE_DIR_SIZE];
    static char path[PLANE_DIR_SIZE + sizeof("batch_007.csv")];
    static own_t o;
    uint8_t gone = 0u;
    o.n = 0u;
    o.more = false;
    o.root = false;
    if (plane_dir(dir, sizeof(dir), name) != FM_NAME_OK) {
        return PLANE_ST_ARG;
    }
    if (!io->walk(io->ctx, dir, take_own, &o)) {
        return PLANE_ST_READ;
    }
    if (o.root) {
        return PLANE_ST_DAMAGED;
    }
    for (uint8_t i = 0u; i < o.n; ++i) {
        (void)snprintf(path, sizeof(path), "%s/%s", dir, o.name[i]);
        /* One that stays holds the others back no longer. */
        if (drop(io, path) == PLANE_ST_OK) {
            ++gone;
        }
    }
    if (o.more && gone > 0u) {
        return PLANE_ST_MORE;
    }
    /* The mark last: it says that what is left is of a deleted plane. */
    if (gone < o.n || drop_in(io, name, PLANE_FILE_DEL) != PLANE_ST_OK) {
        return PLANE_ST_LEFT;
    }
    /* A person's own files keep the folder. */
    (void)io->remove_dir(io->ctx, dir);
    return PLANE_ST_OK;
}

plane_st_t pst_clear(const plane_io_t *io, const char *name)
{
    plane_st_t st = own_folder(io, name);
    if (st != PLANE_ST_OK) {
        return st;
    }
    st = pst_remains(io, name);
    return (st == PLANE_ST_OK)        ? pst_sweep(io, name)
           : (st == PLANE_ST_MISSING) ? PLANE_ST_OK : st;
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

/** @brief The note in a folder of `Planes`, whatever the folder's name.
 *  @param io The card. @param name The folder. @param out Receives it, ""
 *         for a piece of one.
 *  @return OK for a folder with one, else MISSING, READ or ARG. */
static plane_st_t read_note(const plane_io_t *io, const char *name, note_t *out)
{
    static char path[PLANE_PATH_SIZE], buf[NOTE_MAX];
    memset(out, 0, sizeof(*out));
    const int len = snprintf(path, sizeof(path), CARD_PLANES "/%s/"
                             PLANE_FILE_REN, name);
    if (len < 0 || (size_t)len >= sizeof(path)) {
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

/** @brief Whether two notes are of one rename.
 *  @param a One, with a new name. @param b The other. @return true then. */
static bool same_note(const note_t *a, const note_t *b)
{
    return a->to[0] != '\0' && strcmp(a->from, b->from) == 0
           && strcmp(a->to, b->to) == 0;
}

/** @brief Folders of `Planes` that may be another name of one: the nth. */
typedef struct {
    const char   *not;       /**< the folder itself                        */
    const note_t *note;      /**< its note; NULL for short names alone     */
    unsigned      nth;       /**< which, from 0                            */
    unsigned      seen;      /**< how many the walk met                    */
    char          name[FM_NAME_BUF]; /**< it; "" for none                  */
} other_t;

/** @brief The walk of `Planes` for other_t: the names of the note, and every
 *         one with a "~", the short name a cut removal leaves of a long one.
 *  @param ctx It. @param name An entry. @param is_dir It is a folder. */
static void take_other(void *ctx, const char *name, bool is_dir)
{
    other_t *o = (other_t *)ctx;
    if (!is_dir || strlen(name) > FM_NAME_MAX
        || (o->not != NULL && fm_same_path(name, o->not))) {
        return;
    }
    const bool named = o->note != NULL && (fm_same_path(name, o->note->from)
                                           || fm_same_path(name, o->note->to));
    if ((named || strchr(name, '~') != NULL) && o->seen++ == o->nth) {
        (void)snprintf(o->name, sizeof(o->name), "%s", name);
    }
}

/** @brief Whether the folder of a note is on the card under another name
 *         too: a cut in the rename left both, the old one whole or as its
 *         short name (dir_remove() of FatFs takes the long one first).
 *  @param io The card. @param name The folder. @param note Its note.
 *  @return TWICE then, OK for one name, READ. */
static plane_st_t both_names(const plane_io_t *io, const char *name,
                             const note_t *note)
{
    static note_t twin;
    static other_t o;
    static pst_seek_t s;
    s.name = name;
    if (!pst_seek(io, &s)) {
        return PLANE_ST_READ;
    }
    if (s.n > 1u) {             /* one name in two cases */
        return PLANE_ST_TWICE;
    }
    for (unsigned i = 0u;; ++i) {
        memset(&o, 0, sizeof(o));
        o.not = name;
        o.note = note;
        o.nth = i;
        if (!io->walk(io->ctx, CARD_PLANES, take_other, &o)) {
            return PLANE_ST_READ;
        }
        if (o.name[0] == '\0') {
            return PLANE_ST_OK;
        }
        const plane_st_t st = read_note(io, o.name, &twin);
        if (st == PLANE_ST_READ) {
            return st;
        }
        if (st == PLANE_ST_OK && same_note(note, &twin)) {
            return PLANE_ST_TWICE;
        }
    }
}

bool pst_listed(const plane_io_t *io, const char *name)
{
    static note_t note;
    const bool mark = there(io, name, PLANE_FILE_DEL) == PLANE_ST_OK;
    const bool noted = read_note(io, name, &note) == PLANE_ST_OK;
    if ((!mark && !noted) || own_folder(io, name) != PLANE_ST_OK) {
        return true;
    }
    if (mark) {
        /* A deletion that did not get to plane.csv, or a plane put back. */
        (void)drop_in(io, name, PLANE_FILE_DEL);
    }
    if (!noted) {
        return true;
    }
    const plane_st_t st = both_names(io, name, &note);
    if (st == PLANE_ST_OK) {
        (void)drop_in(io, name, PLANE_FILE_REN);
    }
    if (st != PLANE_ST_TWICE) {
        return true;
    }
    return fm_same_path(note.from, note.to) ? strcmp(name, note.to) == 0
                                            : fm_same_path(name, note.to);
}

unsigned pst_short_names(const plane_io_t *io)
{
    static note_t note, twin;
    static other_t o;
    char path[sizeof(CARD_PLANES) + FM_NAME_BUF], dir[PLANE_DIR_SIZE];
    unsigned known = 0u;
    for (unsigned i = 0u, at = 0u; i < PLANE_SHORT_LOOK; ++i) {
        memset(&o, 0, sizeof(o));
        o.nth = at;
        if (!io->walk(io->ctx, CARD_PLANES, take_other, &o)
            || o.name[0] == '\0') {
            break;
        }
        ++at;
        if (plane_dir(dir, sizeof(dir), o.name) == FM_NAME_OK) {
            continue;           /* a name a plane can have: in the list */
        }
        if (read_note(io, o.name, &note) == PLANE_ST_OK) {
            /* In the list under its new name, while that leads here too:
             * after a repair this folder alone can have the files. */
            if (plane_dir(dir, sizeof(dir), note.to) == FM_NAME_OK
                && read_note(io, note.to, &twin) == PLANE_ST_OK
                && same_note(&note, &twin)) {
                ++known;
            }
            continue;
        }
        if (strpbrk(o.name, "abcdefghijklmnopqrstuvwxyz") == NULL) {
            /* What a cut left of a deleted plane's folder is empty. */
            (void)snprintf(path, sizeof(path), CARD_PLANES "/%s", o.name);
            if (io->remove_dir(io->ctx, path) == PLANE_IO_OK) {
                ++known;
                --at;
            }
        }
    }
    return known;
}

/** @brief Whether a plane's folder stands in `Planes` once: a rename or a
 *         DELETE of one that stands there twice would take the files of the
 *         other name.
 *  @param io The card. @param name The plane.
 *  @return OK, TWICE, MISSING, READ or DAMAGED, own_folder(). */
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
    plane_st_t st = own_folder(io, name);
    if (st != PLANE_ST_OK) {
        return st;
    }
    st = read_note(io, name, &note);
    return (st == PLANE_ST_OK)        ? both_names(io, name, &note)
           : (st == PLANE_ST_MISSING) ? PLANE_ST_OK : st;
}

/** @brief The step of a deletion that counts: plane.csv goes, plane.new
 *         before it.  Both have a short name alone, one entry of the folder
 *         in one sector, so neither stays in part.
 *  @param io The card. @param name The plane.
 *  @return OK for a deleted plane, UNSURE when the card does not say, else
 *          why it is whole. */
static plane_st_t end_plane(const plane_io_t *io, const char *name)
{
    plane_st_t st = drop_in(io, name, PLANE_FILE_NEW);
    if (st == PLANE_ST_OK) {
        st = drop_in(io, name, PLANE_FILE_NAME);
    }
    if (st == PLANE_ST_OK) {
        return st;
    }
    const plane_st_t now = whole(io, name);
    if (now != PLANE_ST_OK) {
        return (now == PLANE_ST_MISSING) ? PLANE_ST_OK : PLANE_ST_UNSURE;
    }
    (void)drop_in(io, name, PLANE_FILE_DEL);
    return st;
}

plane_st_t pst_delete(const plane_io_t *io, const plane_req_t *req, char *buf)
{
    static char mark[PLANE_PATH_SIZE];
    if (!pst_path(mark, req->name, PLANE_FILE_DEL)) {
        return PLANE_ST_ARG;
    }
    plane_st_t st = the_one(io, req, buf);
    if (st == PLANE_ST_MISSING && pst_remains(io, req->name) == PLANE_ST_OK) {
        return pst_sweep(io, req->name);
    }
    if (st == PLANE_ST_OK) {
        st = stands_once(io, req->name);
    }
    if (st != PLANE_ST_OK) {
        return st;
    }
    /* An empty file takes a line of the folder and no room of its own, so a
     * full card takes it too. */
    const plane_io_res_t r = io->write(io->ctx, mark, "", 0u);
    if (r != PLANE_IO_OK) {
        (void)io->remove(io->ctx, mark);
        return pst_from_io(r);
    }
    st = end_plane(io, req->name);
    if (st != PLANE_ST_OK) {
        return st;
    }
    /* Deleted from here on.  What does not go now goes with a later list. */
    st = pst_sweep(io, req->name);
    return (st == PLANE_ST_OK || st == PLANE_ST_MORE) ? st : PLANE_ST_LEFT;
}

/** @brief The new name made free: no folder has it, or one without a plane,
 *         which goes.
 *  @param io The card. @param name The name. @param buf Room for a file.
 *  @return OK, EXISTS, READ, DAMAGED, or MORE and LEFT for the remains of a
 *          deleted plane. */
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
    if (r != PLANE_IO_OK) {
        (void)drop_in(io, req->name, PLANE_FILE_REN);
        return pst_from_io(r);
    }
    r = io->rename(io->ctx, from, to);
    if (r != PLANE_IO_OK) {
        /* The card says no; what it holds counts. */
        pst_seek_t s = { .name = req->to };
        if (!pst_seek(io, &s)) {
            return PLANE_ST_UNSURE;
        }
        if (s.n == 0u || (s.n == 1u && fm_same_path(from, to)
                          && strcmp(s.as, req->to) != 0)) {
            (void)drop_in(io, req->name, PLANE_FILE_REN);
            return pst_from_io(r);
        }
        /* It has the new name.  With the old one beside it the note stays
         * and says which counts. */
        if (read_note(io, req->to, &note) != PLANE_ST_OK
            || both_names(io, req->to, &note) != PLANE_ST_OK) {
            return PLANE_ST_OK;
        }
    }
    (void)drop_in(io, req->to, PLANE_FILE_REN);
    return PLANE_ST_OK;
}
