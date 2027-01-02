/**
 * @file
 * @brief See card_fmt.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "card_fmt.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

/** @brief The programmers' folders: what a servo or an ESC held. */
static const char *const k_backup_dirs[] = {
    CARD_KST_CONF, CARD_HITEC_CONF, CARD_ESCW_CONF, CARD_YGE_CONF,
};

card_fmt_why_t card_fmt_why(card_state_t state, uint32_t key,
                            const card_fmt_busy_t *busy)
{
    const struct { bool is; card_fmt_why_t why; } k[] = {
        { state == CARD_STATE_NONE, CARD_FMT_WHY_NO_CARD },
        { key == 0u,                CARD_FMT_WHY_NO_START },
        { busy->armed,              CARD_FMT_WHY_ARMED },
        { busy->supply,             CARD_FMT_WHY_SUPPLY },
        { busy->run,                CARD_FMT_WHY_RUN },
        { busy->programmer,         CARD_FMT_WHY_PROGRAMMER },
        { busy->update,             CARD_FMT_WHY_UPDATE },
        { busy->job,                CARD_FMT_WHY_JOB },
        { busy->held,               CARD_FMT_WHY_HELD },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        if (k[i].is) {
            return k[i].why;
        }
    }
    return CARD_FMT_WHY_NONE;
}

const char *card_fmt_name(uint8_t fs_type)
{
    static const char *const k_name[] = { "", "FAT12", "FAT16", "FAT32",
                                          "exFAT" };
    return (fs_type < sizeof(k_name) / sizeof(k_name[0])) ? k_name[fs_type]
                                                          : "";
}

const char *card_fmt_becomes(uint32_t sectors)
{
    return card_fmt_name((sectors >= CARD_FMT_EXFAT_SECTORS) ? 4u : 3u);
}

/* ------------------------------------------------------------ the count */

/** @brief The count under way: the folder being read and those to come. */
typedef struct {
    card_fmt_count_t *out;   /**< the counts                              */
    servo_ids_t ids;         /**< the servos                              */
    char  *work;             /**< the paths to come, each terminated      */
    size_t size;             /**< its bytes                               */
    size_t used;             /**< the bytes in use                        */
    char   dir[FM_PATH_SIZE]; /**< the folder being read                  */
} count_t;

/**
 * @brief What is left of @p path behind @p head, case folded as FAT does for
 *        ASCII names.
 * @param path a path
 * @param head what it has to start with
 * @return the rest, "" for the same path; NULL when it starts otherwise
 */
static const char *rest_of(const char *path, const char *head)
{
    for (; *head != '\0'; ++path, ++head) {
        if (tolower((unsigned char)*path) != tolower((unsigned char)*head)) {
            return NULL;
        }
    }
    return path;
}

/**
 * @brief Whether two names are one on the card.
 * @param a a name
 * @param b another
 * @return true when they differ in case at most
 */
static bool same_name(const char *a, const char *b)
{
    const char *rest = rest_of(a, b);
    return rest != NULL && *rest == '\0';
}

/**
 * @brief Whether a name ends in .CSV, case folded.
 * @param name the name
 * @return true for a name that ends in .CSV
 */
static bool is_csv(const char *name)
{
    const size_t n = strlen(name);
    return n > 4u && same_name(name + n - 4u, ".CSV");
}

/**
 * @brief Count a file by its folder.
 * @param c the count
 * @param e the file
 */
static void take_file(count_t *c, const fm_dirent_t *e)
{
    ++c->out->files;
    c->out->bytes += e->size;
    for (size_t i = 0u; i < sizeof(k_backup_dirs) / sizeof(k_backup_dirs[0]);
         ++i) {
        if (same_name(c->dir, k_backup_dirs[i])) {
            ++c->out->backups;
            return;
        }
    }
    const char *in = rest_of(c->dir, CARD_PLANES);
    const bool plane = in != NULL && (*in == '\0' || *in == '/');
    if (same_name(c->dir, CARD_PRINTER_CONF)) {
        ++c->out->printers;
    } else if (!plane && is_csv(e->name)) {
        ++c->out->logs;
    }
}

/**
 * @brief fm_visit_fn: count an entry; a folder is kept for later.
 * @param e    the entry
 * @param vctx the count_t that goes on counting
 */
static void take(const fm_dirent_t *e, void *vctx)
{
    count_t *c = vctx;
    if (!e->is_dir) {
        take_file(c, e);
        return;
    }
    if (same_name(c->dir, CARD_SERVOS)) {
        servo_ids_visit(&c->ids, e->name, true);
    }
    if (same_name(c->dir, CARD_PLANES)) {
        ++c->out->planes;
    }
    const size_t room = c->size - c->used;
    const int n = snprintf(c->work + c->used, room, "%s%s%s", c->dir,
                           (c->dir[0] != '\0') ? "/" : "", e->name);
    if (n < 0 || (size_t)n >= room || (size_t)n >= sizeof(c->dir)) {
        c->out->partial = true;
        return;
    }
    c->used += (size_t)n + 1u;
}

/**
 * @brief The last folder kept, taken off.
 * @param c the count; its @c dir takes the path
 * @return false with none left
 */
static bool next_dir(count_t *c)
{
    if (c->used == 0u) {
        return false;
    }
    size_t at = c->used - 1u;                   /* its terminator */
    while (at > 0u && c->work[at - 1u] != '\0') {
        --at;
    }
    memcpy(c->dir, c->work + at, c->used - at);
    c->used = at;
    return true;
}

fm_err_t card_fmt_count(const fm_io_t *io, unsigned mount,
                        card_fmt_count_t *out, char *work, size_t work_size,
                        bool (*stop)(void *ctx), void *ctx)
{
    memset(out, 0, sizeof(*out));
    if (work == NULL || work_size < FM_PATH_SIZE) {
        return FM_ERR_ARG;
    }
    count_t c = { .out = out, .work = work, .size = work_size };
    servo_ids_begin(&c.ids);
    do {
        if (stop(ctx)) {
            return FM_ERR_CANCELLED;
        }
        if (!io->hold(io->ctx, mount)) {
            return FM_ERR_CARD_GONE;
        }
        unsigned unlisted = 0u;
        const fm_err_t err = io->walk(io->ctx, c.dir, take, &c, &unlisted);
        io->release(io->ctx);
        out->files += unlisted;
        if (err == FM_ERR_CARD_GONE || err == FM_ERR_NO_CARD) {
            return FM_ERR_CARD_GONE;
        }
        out->partial = out->partial || err != FM_OK;
    } while (next_dir(&c));
    out->servos = c.ids.count;
    if (c.ids.recent_n > 0u) {
        memcpy(out->top, c.ids.recent[0], sizeof(out->top));
    }
    return FM_OK;
}

/* ----------------------------------------------------------- the format */

/**
 * @brief fm_visit_fn: count a servo's folder.
 * @param e    the entry
 * @param vctx the servo_ids_t that keeps the highest
 */
static void take_servo(const fm_dirent_t *e, void *vctx)
{
    servo_ids_visit(vctx, e->name, e->is_dir);
}

/**
 * @brief card_make_fn: one level of a folder made.
 * @param ctx   the card, an fm_io_t
 * @param level the path so far
 * @return CARD_DIR_OK when it is there now
 */
static card_dir_t fmt_level(void *ctx, const char *level)
{
    const fm_io_t *io = ctx;
    const fm_err_t err = io->mkdir(io->ctx, level);
    return (err == FM_OK || err == FM_ERR_EXISTS) ? CARD_DIR_OK
                                                  : CARD_DIR_FAILED;
}

/**
 * @brief The folders of the new volume: the two for logs and the servo's.
 * @param io  the card, held
 * @param req the request
 * @return true when all are there
 */
static bool make_folders(const fm_io_t *io, const card_fmt_req_t *req)
{
    fm_io_t card = *io;
    void *const io_ctx = &card;
    const char *const logs[] = {
        (req->auto_logs[0] != '\0') ? req->auto_logs : CARD_AUTO_LOGS,
        (req->user_logs[0] != '\0') ? req->user_logs : CARD_USER_LOGS,
    };
    bool ok = true;
    for (size_t i = 0u; i < sizeof(logs) / sizeof(logs[0]); ++i) {
        ok = card_make_dirs(logs[i], fmt_level, io_ctx) == CARD_DIR_OK
             && ok;
    }
    /* `Servos/<id>` is longer than card_make_dirs() takes. */
    char servo[CARD_RUN_DIR_MAX];
    if (servo_id_folder(servo, sizeof(servo), req->keep)) {
        ok = fmt_level(io_ctx, CARD_SERVOS) == CARD_DIR_OK
             && fmt_level(io_ctx, servo) == CARD_DIR_OK && ok;
    }
    return ok;
}

void card_fmt_run(const fm_io_t *io, card_fmt_req_t *req, card_fmt_fn format,
                  void *ctx)
{
    /* The higher of the id known and the one the card holds now: a servo can
     * have been made since the screen counted, and a card that no longer
     * reads, or one a format failed on, names none. */
    if (io->mounted(io->ctx)) {
        if (!io->hold(io->ctx, req->mount)) {
            req->code = CARD_FMT_CHANGED;
            return;
        }
        servo_ids_t ids;
        servo_ids_begin(&ids);
        /* A walk that fails has handed over what it read. */
        (void)io->walk(io->ctx, CARD_SERVOS, take_servo, &ids, NULL);
        io->release(io->ctx);
        servo_id_t known;
        if (ids.recent_n > 0u
            && (!servo_id_parse(req->keep, &known)
                || ids.highest >= known.serial)) {
            memcpy(req->keep, ids.recent[0], sizeof(req->keep));
        }
    }
    req->code = format(req, ctx);
    if (req->code != CARD_FMT_OK) {
        return;
    }
    bool ok = io->hold(io->ctx, io->mounts(io->ctx));
    if (ok) {
        ok = make_folders(io, req);
        io->release(io->ctx);
    }
    req->code = ok ? CARD_FMT_OK : CARD_FMT_FOLDERS;
}
