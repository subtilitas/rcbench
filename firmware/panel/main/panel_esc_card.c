/**
 * @file
 * @brief The ESC programmers' files on the card: the log task runs what the
 *        render loop handed over (esc_card.h, yge_card.h, panel_esc_card.h), and
 *        replaces the record of a write of the signal wire.  One store reaches
 *        a folder: CARD_ESCW_CONF for the signal wire, CARD_YGE_CONF for
 *        programming for YGE ESCs.
 *
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include "card_tree.h"
#include "esc_card.h"
#include "openyge_file.h"
#include "panel_esc_card.h"
#include "panel_log.h"
#include "servo_store.h"
#include "storage.h"
#include "yge_card.h"

/** @brief The mount point, the longer folder, a name of the store and its
 *         separators. */
#define PATH_MAX_LEN (sizeof(STORAGE_MOUNT_POINT) + sizeof(CARD_ESCW_CONF) \
                      + STORAGE_NAME_MAX + 2u)

_Static_assert(sizeof(CARD_YGE_CONF) <= sizeof(CARD_ESCW_CONF),
               "PATH_MAX_LEN holds a path of either folder");

/** @brief The signal wire's folder, a store's context. */
static char s_escw_dir[] = CARD_ESCW_CONF;
/** @brief The folder of programming for YGE ESCs, a store's context. */
static char s_yge_dir[] = CARD_YGE_CONF;

/** @brief The request (panel_esc_card.h). */
esc_card_req_t  s_esc_card_req;
/** @brief The mount it was taken under (panel_esc_card.h). */
unsigned          s_esc_card_mount;
/** @brief The answer (panel_esc_card.h). */
esc_card_done_t s_esc_card_done;
/** @brief Requests handed over (panel_esc_card.h). */
atomic_uint       s_esc_card_sent;
/** @brief Requests answered (panel_esc_card.h). */
atomic_uint       s_esc_card_answered;

/**
 * @brief The full path of @p name inside a folder.
 *
 * @param dir      The folder, under the mount point.
 * @param name     The name; "" for the folder itself.
 * @param out      Receives the path.
 * @param out_size Bytes at @p out.
 */
static void path_of(const char *dir, const char *name, char *out,
                    size_t out_size)
{
    if (name[0] == '\0') {
        snprintf(out, out_size, "%s/%s", STORAGE_MOUNT_POINT, dir);
    } else {
        snprintf(out, out_size, "%s/%s/%s", STORAGE_MOUNT_POINT, dir, name);
    }
}

/**
 * @brief Whether a folder is there.
 *
 * @param dir The folder, under the mount point.
 * @return 1: a folder has its name; 0: nothing has it; -1: the card does
 *         not say, or a file has the name.
 */
static int dir_state(const char *dir)
{
    char path[PATH_MAX_LEN];
    struct stat st;

    path_of(dir, "", path, sizeof(path));
    if (stat(path, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 1 : -1;
    }
    return errno == ENOENT ? 0 : -1;
}

/**
 * @brief Whether a failed call says that the card takes no file.
 *
 * @param err The errno.
 * @return true for a write-protected card or a refused access.
 */
static bool denied(int err)
{
    return err == EROFS || err == EACCES || err == EPERM;
}

/** @brief Whether the logger holds the volume for the request. */
static bool s_held;

/**
 * @brief servo_store_io_t.mounted: the volume held for the request.
 *
 * @param ctx Unused.
 * @return true when held.
 */
static bool io_mounted(void *ctx)
{
    (void)ctx;
    return s_held;
}

/** @brief A walk handed to storage_walk(). */
typedef struct {
    servo_store_visit_fn visit;  /**< the store's visit */
    void *ctx;                   /**< its context       */
} files_walk_t;

/**
 * @brief One entry of the walk to the store's visit.
 *
 * @param entry The entry.
 * @param ctx   The files_walk_t.
 */
static void walk_entry(const storage_entry_t *entry, void *ctx)
{
    const files_walk_t *w = ctx;

    w->visit(entry->name, entry->is_dir, w->ctx);
}

/**
 * @brief servo_store_io_t.walk over the folder's ".txt" files.
 *
 * @param ctx       The folder.
 * @param visit     The store's visit.
 * @param visit_ctx Its context.
 * @return false when the folder does not read to its end.
 */
static bool io_walk(void *ctx, servo_store_visit_fn visit, void *visit_ctx)
{
    files_walk_t w = { .visit = visit, .ctx = visit_ctx };
    const int state = dir_state(ctx);

    if (state <= 0) {
        /* A folder that does not exist has no entry. */
        return state == 0;
    }
    return storage_walk(ctx, ".txt", walk_entry, &w, NULL) >= 0;
}

/**
 * @brief servo_store_io_t.size, by storage_stat(): stat()'s 32-bit st_size
 *        reads a file of 4GiB and more as a small one.
 *
 * @param ctx  The folder.
 * @param name The file.
 * @return Its size; -1 for none.
 */
static int32_t io_size(void *ctx, const char *name)
{
    char path[PATH_MAX_LEN];
    storage_stat_t st;

    path_of(ctx, name, path, sizeof(path));
    if (storage_stat(path, &st) != ESP_OK || st.is_dir
        || st.size > (uint64_t)INT32_MAX) {
        return -1;
    }
    return (int32_t)st.size;
}

/**
 * @brief servo_store_io_t.read.
 *
 * @param ctx  The folder.
 * @param name The file.
 * @param buf  Receives up to @p cap bytes.
 * @param cap  Bytes at @p buf.
 * @return The count; -1 on a failure.
 */
static int32_t io_read(void *ctx, const char *name, char *buf, size_t cap)
{
    char path[PATH_MAX_LEN];
    FILE *f;
    size_t n;
    bool failed;

    path_of(ctx, name, path, sizeof(path));
    f = fopen(path, "rb");
    if (f == NULL) {
        return -1;
    }
    n = fread(buf, 1, cap, f);
    failed = ferror(f) != 0;
    fclose(f);
    return failed ? -1 : (int32_t)n;
}

/**
 * @brief servo_store_io_t.create: the folder made where it is missing, the
 *        file created new, written, committed and closed.
 *
 * @param ctx  The folder.
 * @param name The file.
 * @param data Its bytes.
 * @param len  Their count.
 * @return servo_store_io_result_t.
 */
static servo_store_io_result_t io_create(void *ctx, const char *name,
                                         const char *data, size_t len)
{
    char path[PATH_MAX_LEN];
    servo_store_io_result_t r = SERVO_STORE_IO_OK;
    size_t done = 0;
    card_dir_t made;
    int fd;

    made = dir_state(ctx) > 0 ? CARD_DIR_OK
                              : card_make_dirs(ctx, panel_card_make_dir, NULL);
    if (made != CARD_DIR_OK) {
        /* A file holding a level's name, or a card that takes no folder,
         * is a card that takes no file until it is seen to. */
        return (made == CARD_DIR_FILE || made == CARD_DIR_DENIED)
                   ? SERVO_STORE_IO_DENIED
                   : SERVO_STORE_IO_ERROR;
    }
    path_of(ctx, name, path, sizeof(path));
    fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0664);
    if (fd < 0) {
        return errno == EEXIST   ? SERVO_STORE_IO_EXISTS
               : errno == ENOSPC ? SERVO_STORE_IO_FULL
               : denied(errno)   ? SERVO_STORE_IO_DENIED
                                 : SERVO_STORE_IO_ERROR;
    }
    while (done < len && r == SERVO_STORE_IO_OK) {
        const ssize_t n = write(fd, data + done, len - done);

        if (n > 0) {
            done += (size_t)n;
        } else {
            /* A write that takes nothing without an error is a full card. */
            r = (n == 0 || errno == ENOSPC) ? SERVO_STORE_IO_FULL
                                            : SERVO_STORE_IO_ERROR;
        }
    }
    if (r == SERVO_STORE_IO_OK && fsync(fd) != 0) {
        r = errno == ENOSPC ? SERVO_STORE_IO_FULL : SERVO_STORE_IO_ERROR;
    }
    if (close(fd) != 0 && r == SERVO_STORE_IO_OK) {
        r = errno == ENOSPC ? SERVO_STORE_IO_FULL : SERVO_STORE_IO_ERROR;
    }
    if (r != SERVO_STORE_IO_OK) {
        (void)remove(path);
    }
    return r;
}

/**
 * @brief servo_store_io_t.remove.
 *
 * @param ctx  The folder.
 * @param name The file.
 * @return SERVO_STORE_IO_OK, SERVO_STORE_IO_DENIED for a card that takes no
 *         change, else SERVO_STORE_IO_ERROR.
 */
static servo_store_io_result_t io_remove(void *ctx, const char *name)
{
    char path[PATH_MAX_LEN];

    path_of(ctx, name, path, sizeof(path));
    if (unlink(path) == 0) {
        return SERVO_STORE_IO_OK;
    }
    return denied(errno) ? SERVO_STORE_IO_DENIED : SERVO_STORE_IO_ERROR;
}

/** @brief The card for esc_card_run(). */
static const servo_store_io_t k_io = {
    .ctx = s_escw_dir,
    .stem = EW_FILE_STEM,
    .mounted = io_mounted,
    .walk = io_walk,
    .size = io_size,
    .read = io_read,
    .create = io_create,
    .tagged = true,
    .remove = io_remove,
};

/**
 * @brief The record of a write: ESCW.NEW, then the name ESCW.TXT.  FAT has no rename
 *        over a file, so the old name goes between the two.
 */
static void record_write(void)
{
    char path[PATH_MAX_LEN];
    char path_new[PATH_MAX_LEN];
    bool ok = false;

    s_esc_card_done.op = (uint8_t)ESC_CARD_RECORD;
    s_esc_card_done.id = s_esc_card_req.id;
    s_esc_card_done.count = 0u;
    s_esc_card_done.total = 0u;
    s_esc_card_done.len = 0u;
    s_esc_card_done.name[0] = '\0';
    if (!s_held) {
        s_esc_card_done.result = (uint8_t)ESC_CARD_DONE_NO_CARD;
        return;
    }
    if (card_make_dirs(CARD_ESCW_CONF, panel_card_make_dir, NULL) == CARD_DIR_OK) {
        path_of(s_escw_dir, EW_FILE_STEM ".NEW", path_new, sizeof(path_new));
        path_of(s_escw_dir, EW_FILE_STEM SERVO_STORE_EXT, path, sizeof(path));
        FILE *f = fopen(path_new, "w");

        if (f != NULL) {
            ok = fwrite(s_esc_card_req.text, 1, s_esc_card_req.len, f)
                 == s_esc_card_req.len;
            ok = (fflush(f) == 0) && ok;
            ok = (fsync(fileno(f)) == 0) && ok;
            ok = (fclose(f) == 0) && ok;
        }
        if (ok) {
            (void)unlink(path);   /* fails where there is none */
            ok = rename(path_new, path) == 0;
        }
    }
    s_esc_card_done.result = (uint8_t)(ok ? ESC_CARD_DONE_OK : ESC_CARD_DONE_WRITE);
}

/**
 * @brief Run the request the render loop handed over (panel_esc_card.h).
 */
void esc_card_serve(void)
{
    const unsigned sent = atomic_load(&s_esc_card_sent);

    if (sent == atomic_load(&s_esc_card_answered)) {
        return;
    }
    /* Held across the request's card calls, on the volume it was taken
     * under: a card mounted in its place since holds other files under
     * the same names, and the request finds no card. */
    s_held = storage_hold_mount(s_esc_card_mount);
    if (s_esc_card_req.op == (uint8_t)ESC_CARD_RECORD) {
        record_write();
    } else if (esc_card_volume_check(&s_esc_card_req, s_esc_card_mount,
                                     &s_esc_card_done)) {
        esc_card_run(&k_io, &s_esc_card_req, &s_esc_card_done);
    }
    s_esc_card_done.mount = s_esc_card_mount;
    if (s_held) {
        storage_release();
        s_held = false;
    }
    atomic_store(&s_esc_card_answered, sent);
}

bool esc_card_busy(void)
{
    return atomic_load(&s_esc_card_sent) != atomic_load(&s_esc_card_answered);
}

/* ---------------------------------------------- programming for YGE ESCs */

/** @brief The request (panel_esc_card.h). */
yge_card_req_t  s_yge_card_req;
/** @brief The mount it was taken under (panel_esc_card.h). */
unsigned        s_yge_card_mount;
/** @brief The answer (panel_esc_card.h). */
yge_card_done_t s_yge_card_done;
/** @brief Requests handed over (panel_esc_card.h). */
atomic_uint     s_yge_card_sent;
/** @brief Requests answered (panel_esc_card.h). */
atomic_uint     s_yge_card_answered;

/** @brief The card for yge_card_run(): BENCH/YGE/CONF, YGE001 to YGE999. */
static const servo_store_io_t k_yge_io = {
    .ctx = s_yge_dir,
    .stem = OY_FILE_STEM,
    .mounted = io_mounted,
    .walk = io_walk,
    .size = io_size,
    .read = io_read,
    .create = io_create,
    .tagged = true,
    .remove = io_remove,
};

/**
 * @brief Run the request of programming for YGE ESCs the render loop handed
 *        over (panel_esc_card.h).
 */
void yge_card_serve(void)
{
    const unsigned sent = atomic_load(&s_yge_card_sent);

    if (sent == atomic_load(&s_yge_card_answered)) {
        return;
    }
    /* Held across the request's card calls, on the volume it was taken
     * under: a card mounted in its place since is no card to it. */
    s_held = storage_hold_mount(s_yge_card_mount);
    yge_card_run(&k_yge_io, &s_yge_card_req, &s_yge_card_done);
    if (s_held) {
        storage_release();
        s_held = false;
    }
    atomic_store(&s_yge_card_answered, sent);
}

bool yge_card_busy(void)
{
    return atomic_load(&s_yge_card_sent) != atomic_load(&s_yge_card_answered);
}
