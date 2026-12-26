/**
 * @file
 * @brief A plane's folder under two names.  See fm_ren.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "fm_ren.h"

#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "fm_rules.h"

/** @brief A line of a note.  @param at The text; moved behind the line.
 *  @param end Its end. @param out Receives it. @return false without one. */
static bool line(const char **at, const char *end, char *out)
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

void fm_ren_parse(const char *text, size_t n, fm_ren_note_t *out)
{
    const char *at = text, *end = text + n;
    memset(out, 0, sizeof(*out));
    if (!line(&at, end, out->from) || !line(&at, end, out->to)) {
        memset(out, 0, sizeof(*out));
    }
}

bool fm_ren_other(const char *name, const char *folder,
                  const fm_ren_note_t *note)
{
    return !fm_same_path(name, folder)
           && (fm_same_path(name, note->from) || fm_same_path(name, note->to)
               || strchr(name, '~') != NULL);
}

/** @brief The bytes of a folder's note.
 *  @param io The card. @param name The folder. @param buf Receives them,
 *         FM_REN_MAX bytes. @param n Receives how many.
 *  @return FM_OK, FM_ERR_NOT_FOUND, or the card's failure */
static fm_err_t note_bytes(const fm_io_t *io, const char *name, uint8_t *buf,
                          size_t *n)
{
    char path[FM_PATH_SIZE + sizeof(CARD_PLANE_REN)];
    fm_stat_t st;
    *n = 0u;
    (void)snprintf(path, sizeof(path), CARD_PLANES "/%s/" CARD_PLANE_REN, name);
    fm_err_t err = io->stat(io->ctx, path, &st);
    if (err != FM_OK || st.is_dir) {
        return (err == FM_OK) ? FM_ERR_NOT_FOUND : err;
    }
    void *f = NULL;
    err = io->open(io->ctx, path, FM_OPEN_READ, &f);
    if (err != FM_OK) {
        return err;
    }
    err = io->read(io->ctx, f, buf, FM_REN_MAX, n);
    const fm_err_t closed = io->close(io->ctx, f);
    return (err != FM_OK) ? err : closed;
}

/** @brief The walk of `Planes` for the other names of a folder. */
typedef struct {
    const char          *folder; /**< the folder with the note          */
    const fm_ren_note_t *note;   /**< its note                          */
    unsigned             same;   /**< folders of its name, in any case  */
    unsigned             nth;    /**< which other one is wanted, from 0 */
    unsigned             seen;   /**< how many the walk met             */
    char                 name[FM_NAME_BUF]; /**< it; "" for none        */
} other_t;

/** @brief The walk's visit.  @param e An entry. @param vctx The other_t. */
static void take_other(const fm_dirent_t *e, void *vctx)
{
    other_t *o = (other_t *)vctx;
    if (!e->is_dir) {
        return;
    }
    if (fm_same_path(e->name, o->folder)) {
        ++o->same;
    } else if (fm_ren_other(e->name, o->folder, o->note)
               && o->seen++ == o->nth) {
        (void)snprintf(o->name, sizeof(o->name), "%s", e->name);
    }
}

/** @brief Whether a folder with a note stands under another name too.
 *  @param io The card. @param folder The folder. @param text Its note's
 *         bytes. @param n How many.
 *  @return FM_ERR_TWO_NAMES then, FM_OK, or the card's failure */
static fm_err_t twice(const fm_io_t *io, const char *folder,
                      const uint8_t *text, size_t n)
{
    fm_ren_note_t note;
    fm_ren_parse((const char *)text, n, &note);
    for (unsigned i = 0u;; ++i) {
        uint8_t twin[FM_REN_MAX];
        size_t len = 0u;
        other_t o = { .folder = folder, .note = &note, .nth = i };
        fm_err_t err = io->walk(io->ctx, CARD_PLANES, take_other, &o, NULL);
        if (err != FM_OK) {
            return err;
        }
        if (o.same > 1u) {          /* one name in two cases */
            return FM_ERR_TWO_NAMES;
        }
        /* A piece of a note was cut before the rename began. */
        if (o.name[0] == '\0' || note.to[0] == '\0') {
            return FM_OK;
        }
        err = note_bytes(io, o.name, twin, &len);
        if (err != FM_OK && err != FM_ERR_NOT_FOUND) {
            return err;
        }
        if (err == FM_OK && len == n && memcmp(twin, text, n) == 0) {
            return FM_ERR_TWO_NAMES;
        }
    }
}

fm_err_t fm_ren_check(const fm_io_t *io, const char *path)
{
    const size_t top = sizeof(CARD_PLANES) - 1u;
    if (!fm_path_within(CARD_PLANES, path) || path[top] != '/') {
        return FM_OK;
    }
    char folder[FM_NAME_BUF];
    uint8_t text[FM_REN_MAX];
    size_t n = 0u;
    const char *const at = path + top + 1u;
    const size_t len = strcspn(at, "/");
    if (len >= sizeof(folder)) {
        return FM_OK;               /* no name of a plane */
    }
    memcpy(folder, at, len);
    folder[len] = '\0';
    fm_err_t err = note_bytes(io, folder, text, &n);
    if (err != FM_OK) {
        return (err == FM_ERR_NOT_FOUND) ? FM_OK : err;
    }
    err = twice(io, folder, text, n);
    if (err != FM_OK || fm_same_path(at + len, "/" CARD_PLANE_REN)) {
        return err;                 /* the note itself: the job's own */
    }
    char note[FM_PATH_SIZE + sizeof(CARD_PLANE_REN)];
    (void)snprintf(note, sizeof(note), CARD_PLANES "/%s/" CARD_PLANE_REN,
                   folder);
    return io->unlink(io->ctx, note);
}
