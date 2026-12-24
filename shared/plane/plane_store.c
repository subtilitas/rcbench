/**
 * @file
 * @brief The planes on the card.  See plane_store.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_store.h"

#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "base_crc32.h"
#include "fm_rules.h"

/** @brief Room to parse a file of the list: too large for a stack. */
static plane_t s_plane;
/** @brief plane_file_parse()'s own room. */
static plane_t s_work;

/** @brief Whether @p io has every function. */
static bool io_whole(const plane_io_t *io)
{
    return io != NULL && io->mounted != NULL && io->walk != NULL
           && io->read != NULL && io->write != NULL && io->rename != NULL
           && io->remove != NULL && io->make_dir != NULL;
}

/** @brief A card function's answer to a write as a request's. */
static plane_st_t from_io(plane_io_res_t r)
{
    switch (r) {
    case PLANE_IO_OK:     return PLANE_ST_OK;
    case PLANE_IO_FULL:   return PLANE_ST_FULL;
    case PLANE_IO_DENIED: return PLANE_ST_DENIED;
    default:              return PLANE_ST_WRITE;
    }
}

/**
 * @brief The paths of a plane's file and of the name a save writes first.
 * @param name The plane.
 * @param file Receives the one, PLANE_PATH_SIZE bytes.
 * @param tmp  Receives the other, PLANE_PATH_SIZE bytes.
 * @return false for a name plane_path() refuses.
 */
static bool paths_of(const char *name, char *file, char *tmp)
{
    char dir[PLANE_DIR_SIZE];
    if (plane_dir(dir, sizeof(dir), name) != FM_NAME_OK
        || plane_path(file, PLANE_PATH_SIZE, name) != FM_NAME_OK) {
        return false;
    }
    const int n = snprintf(tmp, PLANE_PATH_SIZE, "%s/%s", dir,
                           PLANE_FILE_NEW);
    return n > 0 && (size_t)n < PLANE_PATH_SIZE;
}

/**
 * @brief Read a plane's file; where a cut save left plane.new alone, that.
 * @param io  The card.
 * @param name The plane.
 * @param buf Receives the bytes, one more than PLANE_FILE_MAX at most, so a
 *            larger file is seen to be larger.
 * @param len Receives how many.
 * @return OK, ARG, MISSING or READ.
 */
static plane_st_t read_file(const plane_io_t *io, const char *name, char *buf,
                            size_t *len)
{
    char file[PLANE_PATH_SIZE], tmp[PLANE_PATH_SIZE];
    *len = 0u;
    if (!paths_of(name, file, tmp)) {
        return PLANE_ST_ARG;
    }
    int32_t n = io->read(io->ctx, file, buf, PLANE_FILE_MAX + 1u);
    if (n == -1) {
        n = io->read(io->ctx, tmp, buf, PLANE_FILE_MAX + 1u);
    }
    if (n < 0) {
        return (n == -1) ? PLANE_ST_MISSING : PLANE_ST_READ;
    }
    *len = (size_t)n;
    return PLANE_ST_OK;
}

/** @brief Two names in the list's order: ASCII letters without regard to
 *         case.  @param a A name. @param b Another. @return As strcmp(). */
static int name_order(const char *a, const char *b)
{
    for (;; ++a, ++b) {
        const int x = (*a >= 'a' && *a <= 'z') ? *a - 32 : (uint8_t)*a;
        const int y = (*b >= 'a' && *b <= 'z') ? *b - 32 : (uint8_t)*b;
        if (x != y || x == '\0') {
            return x - y;
        }
    }
}

/** @brief A walk of `Planes` for the names a LIST request looks at. */
typedef struct {
    const plane_req_t *req;    /**< where it starts and which way          */
    char     name[PLANE_LIST_LOOK][FM_NAME_BUF]; /**< the nearest first    */
    uint8_t  n;                /**< names held                             */
    uint32_t past;             /**< folders past the start, held or not    */
    uint16_t odd;              /**< folders no plane can be                */
} look_t;

/** @brief The walk's visit: the names nearest to the start put in order. */
static void take_plane(void *ctx, const char *name, bool is_dir)
{
    look_t *l = (look_t *)ctx;
    char dir[PLANE_DIR_SIZE];
    if (!is_dir) {
        return;
    }
    if (plane_dir(dir, sizeof(dir), name) != FM_NAME_OK) {
        if (l->odd < UINT16_MAX) {
            ++l->odd;
        }
        return;
    }
    const int way = l->req->back ? -1 : 1;
    if (l->req->name[0] != '\0') {
        const int d = way * name_order(name, l->req->name);
        if (d < 0 || (d == 0 && !l->req->incl)) {
            return;
        }
    }
    ++l->past;
    size_t at = 0u;
    while (at < l->n && way * name_order(l->name[at], name) <= 0) {
        ++at;
    }
    if (at >= PLANE_LIST_LOOK) {
        return;
    }
    const size_t held = (l->n < PLANE_LIST_LOOK) ? l->n
                                                 : PLANE_LIST_LOOK - 1u;
    memmove(l->name[at + 1u], l->name[at], (held - at) * sizeof(l->name[0]));
    (void)snprintf(l->name[at], sizeof(l->name[at]), "%s", name);
    l->n = (uint8_t)(held + 1u);
}

/**
 * @brief Fill an entry of the list from its file.
 * @param io  The card.
 * @param e   The entry, its name set.
 * @param buf Room for the file.
 * @return false for a folder without a plane's file.
 */
static bool list_one(const plane_io_t *io, plane_entry_t *e, char *buf)
{
    size_t len = 0u;
    const plane_st_t st = read_file(io, e->name, buf, &len);
    if (st == PLANE_ST_MISSING) {
        return false;
    }
    if (st != PLANE_ST_OK) {
        e->err = (uint8_t)PLANE_FILE_ERR_ARG;   /* it does not read */
        return true;
    }
    const plane_file_res_t r = plane_file_parse(buf, len, &s_plane, &s_work);
    e->err = (uint8_t)r.err;
    if (r.err != PLANE_FILE_OK) {
        e->line = (r.line < UINT16_MAX) ? (uint16_t)r.line : UINT16_MAX;
        return true;
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(&s_plane, keys);
    e->type = s_plane.type;
    e->positions = (uint8_t)n;
    for (size_t i = 0u; i < n; ++i) {
        const plane_pos_t *pos = plane_pos(&s_plane, keys[i]);
        if (pos != NULL && pos->servo[0] != '\0') {
            ++e->servos;
        }
    }
    e->on_node = s_plane.target == (uint8_t)PLANE_ON_NODE;
    memcpy(e->node, s_plane.node_name, sizeof(e->node));
    return true;
}

/** @brief PLANE_REQ_LIST: the planes among the next PLANE_LIST_LOOK folders.
 *         A folder without a plane's file is looked into and left out, so
 *         an answer can be empty before the end. */
static plane_st_t run_list(const plane_io_t *io, const plane_req_t *req,
                           char *buf, plane_done_t *d)
{
    static look_t l;
    memset(&l, 0, sizeof(l));
    l.req = req;
    if (!io->walk(io->ctx, CARD_PLANES, take_plane, &l)) {
        return PLANE_ST_READ;
    }
    for (uint8_t i = 0u; i < l.n; ++i) {
        plane_entry_t *e = &d->plane[d->count];
        memset(e, 0, sizeof(*e));
        memcpy(e->name, l.name[i], sizeof(e->name));
        if (list_one(io, e, buf)) {
            ++d->count;
        }
    }
    if (l.n > 0u) {
        memcpy(d->name, l.name[l.n - 1u], sizeof(d->name));
    }
    d->end = l.past <= PLANE_LIST_LOOK;
    d->total = l.odd;
    return PLANE_ST_OK;
}

/** @brief A name looked for in a walk, without regard to case. */
typedef struct {
    const char *path;   /**< the folder looked for */
    bool        there;  /**< seen                  */
    char        name[FM_NAME_BUF]; /**< as the card spells it */
} seek_t;

/** @brief The walk of `Planes` for one name. */
static void seek_plane(void *ctx, const char *name, bool is_dir)
{
    (void)is_dir;               /* a file of that name is in the way too */
    seek_t *s = (seek_t *)ctx;
    char dir[PLANE_DIR_SIZE];
    if (!s->there && plane_dir(dir, sizeof(dir), name) == FM_NAME_OK
        && fm_same_path(dir, s->path)) {
        s->there = true;
        (void)snprintf(s->name, sizeof(s->name), "%s", name);
    }
}

/**
 * @brief Whether a folder of the name holds no plane: it is empty, or a save
 *        cut short left a piece of plane.new and nothing else.  A whole
 *        plane.new is the plane, one of a newer format too.
 * @param io   The card.
 * @param name The folder.
 * @param buf  Room for a file.
 * @return true when a new plane may take it.
 */
static bool free_folder(const plane_io_t *io, const char *name, char *buf)
{
    char file[PLANE_PATH_SIZE], tmp[PLANE_PATH_SIZE], byte;
    if (!paths_of(name, file, tmp)
        || io->read(io->ctx, file, &byte, 1u) != -1) {
        return false;
    }
    const int32_t n = io->read(io->ctx, tmp, buf, PLANE_FILE_MAX + 1u);
    if (n < 0) {
        return n == -1;
    }
    const plane_file_err_t e = plane_file_parse(buf, (size_t)n, &s_plane,
                                                &s_work).err;
    return e != PLANE_FILE_OK && e != PLANE_FILE_ERR_NEWER;
}

/** @brief The plane's file on the card, to be held against the one read. */
static char on_card[PLANE_FILE_MAX + 1u];

/**
 * @brief Whether a save may write: a fresh name is free, a known file is
 *        the one read.
 * @param io  The card.
 * @param req The save.
 * @return OK, EXISTS, CHANGED or READ.
 */
static plane_st_t may_save(const plane_io_t *io, const plane_req_t *req)
{
    size_t len = 0u;
    if (req->fresh) {
        char dir[PLANE_DIR_SIZE];
        (void)plane_dir(dir, sizeof(dir), req->name);
        seek_t s = { .path = dir, .there = false, .name = "" };
        if (!io->walk(io->ctx, CARD_PLANES, seek_plane, &s)) {
            return PLANE_ST_READ;
        }
        return (s.there && !free_folder(io, s.name, on_card))
                   ? PLANE_ST_EXISTS : PLANE_ST_OK;
    }
    if (req->force) {
        return PLANE_ST_OK;
    }
    const plane_st_t st = read_file(io, req->name, on_card, &len);
    if (st == PLANE_ST_MISSING) {
        return PLANE_ST_OK;     /* another card, or the folder removed */
    }
    if (st != PLANE_ST_OK) {
        return st;
    }
    return (base_crc32_fast(0u, on_card, len) == req->crc) ? PLANE_ST_OK
                                                    : PLANE_ST_CHANGED;
}

/** @brief PLANE_REQ_SAVE. */
static plane_st_t run_save(const plane_io_t *io, const plane_req_t *req,
                           const char *text)
{
    char dir[PLANE_DIR_SIZE], file[PLANE_PATH_SIZE], tmp[PLANE_PATH_SIZE];
    if (req->len == 0u || req->len > PLANE_FILE_MAX
        || plane_dir(dir, sizeof(dir), req->name) != FM_NAME_OK
        || !paths_of(req->name, file, tmp)) {
        return PLANE_ST_ARG;
    }
    const plane_st_t may = may_save(io, req);
    if (may != PLANE_ST_OK) {
        return may;
    }
    plane_io_res_t r = io->make_dir(io->ctx, CARD_PLANES);
    if (r == PLANE_IO_OK) {
        r = io->make_dir(io->ctx, dir);
    }
    if (r != PLANE_IO_OK) {
        return from_io(r);
    }
    /* plane.new alone is the plane: a cut in between left it, and writing
     * over it would leave none for a moment.  It takes its name first. */
    char byte;
    if (io->read(io->ctx, file, &byte, 1u) == -1
        && io->read(io->ctx, tmp, &byte, 1u) >= 0) {
        (void)io->rename(io->ctx, tmp, file);
    }
    r = io->write(io->ctx, tmp, text, req->len);
    if (r != PLANE_IO_OK) {
        (void)io->remove(io->ctx, tmp);
        return from_io(r);
    }
    r = io->remove(io->ctx, file);
    if (r != PLANE_IO_OK && r != PLANE_IO_MISSING) {
        (void)io->remove(io->ctx, tmp);
        return from_io(r);
    }
    return from_io(io->rename(io->ctx, tmp, file));
}

/**
 * @brief The paths of a batch's file and of the name a save writes first.
 * @param req  The request.
 * @param file Receives the one, PLANE_BATCH_PATH_SIZE bytes.
 * @param tmp  Receives the other, PLANE_BATCH_PATH_SIZE bytes.
 * @return false for a name or a number plane_batch_path() refuses.
 */
static bool batch_paths(const plane_req_t *req, char *file, char *tmp)
{
    if (plane_batch_path(file, PLANE_BATCH_PATH_SIZE, req->name, req->batch)
        != FM_NAME_OK) {
        return false;
    }
    const size_t n = strlen(file);
    /* "batch_007.csv" becomes "batch_007.new". */
    return snprintf(tmp, PLANE_BATCH_PATH_SIZE, "%.*snew", (int)(n - 3u),
                    file) == (int)n;
}

/** @brief PLANE_REQ_BATCH_READ; where a cut save left the new file alone,
 *         that. */
static plane_st_t read_batch(const plane_io_t *io, const plane_req_t *req,
                             char *buf, size_t *len)
{
    char file[PLANE_BATCH_PATH_SIZE], tmp[PLANE_BATCH_PATH_SIZE];
    if (!batch_paths(req, file, tmp)) {
        return PLANE_ST_ARG;
    }
    int32_t n = io->read(io->ctx, file, buf, PLANE_STORE_BUF);
    if (n == -1) {
        n = io->read(io->ctx, tmp, buf, PLANE_STORE_BUF);
    }
    if (n < 0) {
        return (n == -1) ? PLANE_ST_MISSING : PLANE_ST_READ;
    }
    *len = (size_t)n;
    return PLANE_ST_OK;
}

/**
 * @brief Whether a batch's rows are this card's: its plane is the one read,
 *        and a card without the plane has no such batch.
 * @param io   The card.
 * @param req  The save.
 * @param have The batch's file is there.
 * @return OK, EXISTS, CHANGED or READ.
 */
static plane_st_t may_save_rows(const plane_io_t *io, const plane_req_t *req,
                                bool have)
{
    size_t len = 0u;
    const plane_st_t st = req->force ? PLANE_ST_OK
                          : read_file(io, req->name, on_card, &len);
    if (req->force || (st == PLANE_ST_MISSING && !have)) {
        return PLANE_ST_OK;
    }
    if (st == PLANE_ST_MISSING) {   /* a new batch takes the next number */
        return req->fresh ? PLANE_ST_EXISTS : PLANE_ST_CHANGED;
    }
    if (st != PLANE_ST_OK) {
        return st;
    }
    return (base_crc32_fast(0u, on_card, len) == req->crc) ? PLANE_ST_OK
                                                    : PLANE_ST_CHANGED;
}

/** @brief PLANE_REQ_BATCH_SAVE. */
static plane_st_t save_batch(const plane_io_t *io, const plane_req_t *req,
                             const char *text)
{
    char file[PLANE_BATCH_PATH_SIZE], tmp[PLANE_BATCH_PATH_SIZE], byte;
    if (req->len == 0u || req->len > PLANE_BATCH_MAX
        || !batch_paths(req, file, tmp)) {
        return PLANE_ST_ARG;
    }
    const int32_t old = io->read(io->ctx, file, &byte, 1u);
    const int32_t left = io->read(io->ctx, tmp, &byte, 1u);
    if (old == -2 || left == -2) {
        return PLANE_ST_READ;
    }
    const plane_st_t may = may_save_rows(io, req, old >= 0 || left >= 0);
    if (may != PLANE_ST_OK) {
        return may;
    }
    if (req->fresh && (old >= 0 || left >= 0)) {
        return PLANE_ST_EXISTS;
    }
    /* The card may be another than the one the plane came from. */
    plane_io_res_t r = io->make_dir(io->ctx, CARD_PLANES);
    if (r == PLANE_IO_OK) {
        char dir[PLANE_DIR_SIZE];
        (void)plane_dir(dir, sizeof(dir), req->name);
        r = io->make_dir(io->ctx, dir);
    }
    if (r != PLANE_IO_OK) {
        return from_io(r);
    }
    /* The new file alone is the batch's after a cut: its name first. */
    if (old == -1 && left >= 0) {
        (void)io->rename(io->ctx, tmp, file);
    }
    r = io->write(io->ctx, tmp, text, req->len);
    if (r != PLANE_IO_OK) {
        (void)io->remove(io->ctx, tmp);
        return from_io(r);
    }
    r = io->remove(io->ctx, file);
    if (r != PLANE_IO_OK && r != PLANE_IO_MISSING) {
        (void)io->remove(io->ctx, tmp);
        return from_io(r);
    }
    return from_io(io->rename(io->ctx, tmp, file));
}

/** @brief The walk of `Servos`: the ids by serial, highest first. */
static void take_servo(void *ctx, const char *name, bool is_dir)
{
    plane_done_t *d = (plane_done_t *)ctx;
    servo_id_t id;
    if (!is_dir || !servo_id_parse(name, &id)) {
        return;
    }
    if (d->total < UINT16_MAX) {
        ++d->total;
    }
    size_t at = 0u;
    for (; at < d->count; ++at) {
        servo_id_t have;
        if (!servo_id_parse(d->servo[at], &have)
            || have.serial < id.serial) {
            break;
        }
    }
    if (at >= PLANE_SERVOS_MAX) {
        return;
    }
    const size_t held = (d->count < PLANE_SERVOS_MAX) ? d->count
                                                      : PLANE_SERVOS_MAX - 1u;
    memmove(d->servo[at + 1u], d->servo[at],
            (held - at) * sizeof(d->servo[0]));
    memcpy(d->servo[at], id.text, sizeof(d->servo[at]));
    d->count = (uint8_t)(held + 1u);
}

void plane_store_run(const plane_io_t *io, const plane_req_t *req, char *text,
                     size_t cap, plane_done_t *done)
{
    if (done == NULL) {
        return;
    }
    memset(done, 0, sizeof(*done));
    done->result = (uint8_t)PLANE_ST_ARG;
    if (!io_whole(io) || req == NULL || text == NULL
        || cap < PLANE_STORE_BUF) {
        return;
    }
    done->op = req->op;
    done->batch = req->batch;
    (void)snprintf(done->name, sizeof(done->name), "%s", req->name);
    if (!io->mounted(io->ctx)) {
        done->result = (uint8_t)PLANE_ST_NO_CARD;
        return;
    }
    plane_st_t st = PLANE_ST_ARG;
    switch ((plane_req_op_t)req->op) {
    case PLANE_REQ_LIST:
        st = run_list(io, req, text, done);
        break;
    case PLANE_REQ_READ:
        st = read_file(io, req->name, text, &done->len);
        done->crc = base_crc32_fast(0u, text, done->len);
        break;
    case PLANE_REQ_SAVE:
        st = run_save(io, req, text);
        done->crc = base_crc32_fast(0u, text,
                                    (st == PLANE_ST_OK) ? req->len : 0u);
        break;
    case PLANE_REQ_BATCH_READ:
        st = read_batch(io, req, text, &done->len);
        break;
    case PLANE_REQ_BATCH_SAVE:
        st = save_batch(io, req, text);
        break;
    case PLANE_REQ_SERVOS:
        st = io->walk(io->ctx, CARD_SERVOS, take_servo, done)
                 ? PLANE_ST_OK : PLANE_ST_READ;
        break;
    case PLANE_REQ_NONE:
    default:
        break;
    }
    /* A card pulled out under the request: what failed was the card. */
    if (st != PLANE_ST_OK && !io->mounted(io->ctx)) {
        st = PLANE_ST_NO_CARD;
    }
    done->result = (uint8_t)st;
}
