/**
 * @file
 * @brief The planes on the card.  See plane_store.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_store.h"
#include "plane_store_int.h"

#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "base_crc32.h"
#include "fm_rules.h"

/** @brief Room to parse a file of the list: too large for a stack. */
static plane_t s_plane;
/** @brief plane_file_parse()'s own room. */
static plane_t s_work;

/**
 * @brief Whether @p io has every function.
 * @param io the card's functions; NULL gives false
 * @return true when none is NULL
 */
static bool io_whole(const plane_io_t *io)
{
    return io != NULL && io->mounted != NULL && io->walk != NULL
           && io->read != NULL && io->write != NULL && io->rename != NULL
           && io->remove != NULL && io->remove_dir != NULL
           && io->make_dir != NULL;
}

plane_st_t pst_from_io(plane_io_res_t r)
{
    switch (r) {
    case PLANE_IO_OK:     return PLANE_ST_OK;
    case PLANE_IO_FULL:   return PLANE_ST_FULL;
    case PLANE_IO_DENIED: return PLANE_ST_DENIED;
    default:              return PLANE_ST_WRITE;
    }
}

bool pst_path(char *out, const char *plane, const char *file)
{
    char dir[PLANE_DIR_SIZE];
    if (plane_dir(dir, sizeof(dir), plane) != FM_NAME_OK) {
        out[0] = '\0';
        return false;
    }
    const int n = snprintf(out, PLANE_PATH_SIZE, "%s/%s", dir, file);
    return n > 0 && (size_t)n < PLANE_PATH_SIZE;
}

plane_st_t pst_read_file(const plane_io_t *io, const char *name, char *buf,
                         size_t *len)
{
    char file[PLANE_PATH_SIZE], tmp[PLANE_PATH_SIZE];
    *len = 0u;
    if (!pst_path(file, name, PLANE_FILE_NAME)
        || !pst_path(tmp, name, PLANE_FILE_NEW)) {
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

/**
 * @brief The walk's visit: the names nearest to the start put in order.
 * @param ctx the look_t being filled
 * @param name the entry's name
 * @param is_dir whether it is a folder; a file is passed over
 */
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
 * @return false for a folder without a plane's file, and for the old name of
 *         one the card has under two.
 */
static bool list_one(const plane_io_t *io, plane_entry_t *e, char *buf)
{
    size_t len = 0u;
    const plane_st_t st = pst_read_file(io, e->name, buf, &len);
    if (st == PLANE_ST_MISSING) {
        if (pst_remains(io, e->name) == PLANE_ST_OK) {
            (void)pst_sweep(io, e->name);   /* the rest with a later list */
        }
        return false;
    }
    if (!pst_listed(io, e->name)) {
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

/**
 * @brief PLANE_REQ_LIST: the planes among the next PLANE_LIST_LOOK folders.
 *         A folder without a plane's file is looked into and left out, so
 *         an answer can be empty before the end.
 * @param io the card
 * @param req the request: where to start and which way
 * @param buf room for a plane's file
 * @param d receives the planes, the last name looked at and whether it is the
 *          end
 * @return PLANE_ST_OK, or PLANE_ST_READ
 */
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
    if (l.odd > 0u) {
        const unsigned known = pst_short_names(io);
        l.odd = (uint16_t)((known < l.odd) ? l.odd - known : 0u);
    }
    d->total = l.odd;
    return PLANE_ST_OK;
}

/**
 * @brief pst_seek()'s walk.
 * @param ctx the pst_seek_t being filled
 * @param name the entry's name
 * @param is_dir not used
 */
static void seek_plane(void *ctx, const char *name, bool is_dir)
{
    (void)is_dir;               /* a file of that name is in the way too */
    pst_seek_t *s = (pst_seek_t *)ctx;
    char dir[PLANE_DIR_SIZE];
    if (plane_dir(dir, sizeof(dir), name) == FM_NAME_OK
        && fm_same_path(name, s->name) && s->n++ == 0u) {
        (void)snprintf(s->as, sizeof(s->as), "%s", name);
    }
}

bool pst_seek(const plane_io_t *io, pst_seek_t *s)
{
    s->n = 0u;
    s->as[0] = '\0';
    return io->walk(io->ctx, CARD_PLANES, seek_plane, s);
}

bool pst_free_folder(const plane_io_t *io, const char *name, char *buf)
{
    char file[PLANE_PATH_SIZE], tmp[PLANE_PATH_SIZE], byte;
    if (!pst_path(file, name, PLANE_FILE_NAME)
        || !pst_path(tmp, name, PLANE_FILE_NEW)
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
        pst_seek_t s = { .name = req->name };
        if (!pst_seek(io, &s)) {
            return PLANE_ST_READ;
        }
        return (s.n > 0u && !pst_free_folder(io, s.as, on_card))
                   ? PLANE_ST_EXISTS : PLANE_ST_OK;
    }
    if (req->force) {
        return PLANE_ST_OK;
    }
    const plane_st_t st = pst_read_file(io, req->name, on_card, &len);
    if (st == PLANE_ST_MISSING) {
        return PLANE_ST_OK;     /* another card, or the folder removed */
    }
    if (st != PLANE_ST_OK) {
        return st;
    }
    return (base_crc32_fast(0u, on_card, len) == req->crc) ? PLANE_ST_OK
                                                    : PLANE_ST_CHANGED;
}

/**
 * @brief PLANE_REQ_SAVE: the new file beside the old one, then its name.
 * @param io the card
 * @param req the request: the name, the length, what may be written over
 * @param text the file's text
 * @return PLANE_ST_OK, or why nothing was replaced
 */
static plane_st_t run_save(const plane_io_t *io, const plane_req_t *req,
                           const char *text)
{
    /* One caller at a time: off the task's stack. */
    static char dir[PLANE_DIR_SIZE], file[PLANE_PATH_SIZE];
    static char tmp[PLANE_PATH_SIZE];
    if (req->len == 0u || req->len > PLANE_FILE_MAX
        || plane_dir(dir, sizeof(dir), req->name) != FM_NAME_OK
        || !pst_path(file, req->name, PLANE_FILE_NAME)
        || !pst_path(tmp, req->name, PLANE_FILE_NEW)) {
        return PLANE_ST_ARG;
    }
    const plane_st_t clear = pst_clear(io, req->name);
    const plane_st_t may = (clear == PLANE_ST_OK) ? may_save(io, req) : clear;
    if (may != PLANE_ST_OK) {
        return may;
    }
    plane_io_res_t r = io->make_dir(io->ctx, CARD_PLANES);
    if (r == PLANE_IO_OK) {
        r = io->make_dir(io->ctx, dir);
    }
    if (r != PLANE_IO_OK) {
        return pst_from_io(r);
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
        return pst_from_io(r);
    }
    r = io->remove(io->ctx, file);
    if (r != PLANE_IO_OK && r != PLANE_IO_MISSING) {
        (void)io->remove(io->ctx, tmp);
        return pst_from_io(r);
    }
    return pst_from_io(io->rename(io->ctx, tmp, file));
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

/**
 * @brief PLANE_REQ_BATCH_READ; where a cut save left the new file alone,
 *         that.
 * @param io the card
 * @param req the request: the plane and the batch's number
 * @param buf receives the file, PLANE_STORE_BUF bytes
 * @param len receives its length, bytes; only with PLANE_ST_OK
 * @return PLANE_ST_OK, PLANE_ST_ARG, PLANE_ST_MISSING or PLANE_ST_READ
 */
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
    if (pst_remains(io, req->name) == PLANE_ST_OK) {
        return PLANE_ST_MISSING;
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
                          : pst_read_file(io, req->name, on_card, &len);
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

/**
 * @brief PLANE_REQ_BATCH_SAVE: as PLANE_REQ_SAVE, for a batch's file.
 * @param io the card
 * @param req the request: the plane, the batch's number, the length
 * @param text the file's text
 * @return PLANE_ST_OK, or why nothing was replaced
 */
static plane_st_t save_batch(const plane_io_t *io, const plane_req_t *req,
                             const char *text)
{
    char file[PLANE_BATCH_PATH_SIZE], tmp[PLANE_BATCH_PATH_SIZE], byte;
    if (req->len == 0u || req->len > PLANE_BATCH_MAX
        || !batch_paths(req, file, tmp)) {
        return PLANE_ST_ARG;
    }
    const plane_st_t clear = pst_clear(io, req->name);
    if (clear != PLANE_ST_OK) {
        return clear;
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
        return pst_from_io(r);
    }
    /* The new file alone is the batch's after a cut: its name first. */
    if (old == -1 && left >= 0) {
        (void)io->rename(io->ctx, tmp, file);
    }
    r = io->write(io->ctx, tmp, text, req->len);
    if (r != PLANE_IO_OK) {
        (void)io->remove(io->ctx, tmp);
        return pst_from_io(r);
    }
    r = io->remove(io->ctx, file);
    if (r != PLANE_IO_OK && r != PLANE_IO_MISSING) {
        (void)io->remove(io->ctx, tmp);
        return pst_from_io(r);
    }
    return pst_from_io(io->rename(io->ctx, tmp, file));
}

/**
 * @brief The walk of `Servos`: the ids by serial, highest first.
 * @param ctx the plane_done_t being filled
 * @param name the folder's name; one that is no id is passed over
 * @param is_dir whether it is a folder
 */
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

/** @brief The walk of `Servos` for the next id. @param ctx The servo_ids_t.
 *  @param name The entry. @param is_dir Whether it is a folder. */
static void count_servo(void *ctx, const char *name, bool is_dir)
{
    servo_ids_visit((servo_ids_t *)ctx, name, is_dir);
}

/** @brief The folder of an id in `Servos`, that one before it.
 *  @param io The card. @param id The id. @return How it ended. */
static plane_st_t servo_dir(const plane_io_t *io, const char *id)
{
    char dir[CARD_RUN_DIR_MAX];
    if (!servo_id_folder(dir, sizeof(dir), id)) {
        return PLANE_ST_ARG;
    }
    const plane_io_res_t r = io->make_dir(io->ctx, CARD_SERVOS);
    return pst_from_io((r == PLANE_IO_OK) ? io->make_dir(io->ctx, dir) : r);
}

/** @brief SERVO_NEW. @param io The card. @param req The request.
 *  @param id Receives the id, FM_NAME_BUF bytes. @return How it ended. */
static plane_st_t servo_new(const plane_io_t *io, const plane_req_t *req,
                            char *id)
{
    servo_ids_t ids;
    servo_ids_begin(&ids);
    if (!io->walk(io->ctx, CARD_SERVOS, count_servo, &ids)) {
        return PLANE_ST_READ;
    }
    uint32_t next = 0u, own = 0u;
    if (!servo_id_next(ids.highest, &next)
        || !servo_id_next(req->serial, &own)) {
        return PLANE_ST_NO_ID;
    }
    if (!servo_id_build(id, SERVO_ID_SIZE, req->name,
                        (own > next) ? own : next)) {
        return PLANE_ST_ARG;
    }
    return servo_dir(io, id);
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
        st = pst_read_file(io, req->name, text, &done->len);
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
    case PLANE_REQ_RENAME:
        st = pst_rename(io, req, text);
        if (st == PLANE_ST_OK) {
            (void)snprintf(done->name, sizeof(done->name), "%s", req->to);
        }
        break;
    case PLANE_REQ_DELETE:
        st = pst_delete(io, req, text);
        break;
    case PLANE_REQ_SWEEP:
        st = pst_clear(io, req->name);
        break;
    case PLANE_REQ_SERVOS:
        st = io->walk(io->ctx, CARD_SERVOS, take_servo, done)
                 ? PLANE_ST_OK : PLANE_ST_READ;
        break;
    case PLANE_REQ_SERVO_NEW:
        st = servo_new(io, req, done->name);
        break;
    case PLANE_REQ_SERVO_DIR:
        (void)snprintf(done->name, sizeof(done->name), "%s", req->name);
        st = servo_dir(io, req->name);
        break;
    case PLANE_REQ_NONE:
    default:
        break;
    }
    if (req->op == (uint8_t)PLANE_REQ_DELETE
        || req->op == (uint8_t)PLANE_REQ_SWEEP) {
        done->end = st != PLANE_ST_MORE;
        st = done->end ? st : PLANE_ST_OK;
    }
    /* A card pulled out under the request: what failed was the card. */
    if (st != PLANE_ST_OK && !io->mounted(io->ctx)) {
        /* A deleted plane is one also when its files are still there. */
        st = (st == PLANE_ST_LEFT && req->op == (uint8_t)PLANE_REQ_DELETE)
                 ? PLANE_ST_OK
                 : (st == PLANE_ST_UNSURE) ? st : PLANE_ST_NO_CARD;
    }
    done->result = (uint8_t)st;
}
