/**
 * @file panel_plane.c
 * @brief The planes on the panel: PLANE's requests (plane_ctl.h) handed to
 *        the logger task, and the card functions it runs them with
 *        (plane_store.h).
 *
 * The hand-over is the settings backup's (panel_sbk.c): the render loop
 * calls panel_plane_frame() once a frame and never waits for the card; the
 * logger task calls panel_plane_card_serve() in its pass.  A request runs
 * under the card's job lock that FILES and the Wi-Fi page's writes share,
 * and on the volume it was taken under: a card put in since answers as no
 * card.  While FILES or the page holds the lock the request waits for the
 * logger's next pass.  The text travels in plane_ctl_buffer(), which only
 * the side that holds the request touches.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_plane.h"

#include <errno.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include "card_tree.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "panel_files.h"
#include "plane_batch_file.h"
#include "plane_ctl.h"
#include "plane_store.h"
#include "storage.h"

static const char *TAG = "rcbench";  /**< ESP-IDF log tag. */

/** @brief The request handed to the logger. */
static plane_req_t s_req;
/** @brief Its answer, the logger's until it counts s_answered up; its lists
 *         take 7KiB, in PSRAM (pseudo-static random-access memory). */
static EXT_RAM_BSS_ATTR plane_done_t s_done;
/** @brief The mount the request was taken under (storage_mount_count()). */
static unsigned    s_mount;
/** @brief Requests the render loop handed over. */
static atomic_uint s_sent;
/** @brief Requests the logger answered. */
static atomic_uint s_answered;
/** @brief A request is out: the render loop waits for its answer. */
static bool        s_req_out;
/** @brief Whether the logger holds the request's volume; set per request. */
static bool        s_held;

/* --------------------------------------------------- the card's functions */

/** @brief Room for a path on the card: mount point, folder, name.  A batch's
 *         file has the longest name. */
#define PLANE_FULL (sizeof(STORAGE_MOUNT_POINT) + PLANE_BATCH_PATH_SIZE)
_Static_assert(PLANE_BATCH_PATH_SIZE >= PLANE_PATH_SIZE,
               "a plane's own path fits too");

/**
 * @brief Write the full path of @p path under the mount point.
 * @param path a path from the card's root
 * @param out receives the terminated path
 */
static void full_of(const char *path, char out[PLANE_FULL])
{
    (void)snprintf(out, PLANE_FULL, "%s/%s", STORAGE_MOUNT_POINT, path);
}

/** @brief Free bytes under which a refused write is a full card: 128KiB, the
 *         largest cluster of a FAT32 card, 64KiB, for a folder and a file. */
#define PLANE_FREE_MIN (128u * 1024u)

/**
 * @brief An errno of a write as plane_io_res_t.  FatFs answers a folder that
 *        finds no free cluster with FR_DENIED, as it does a protected card:
 *        the free space tells the two apart.
 * @param err the failed call's errno
 * @return PLANE_IO_MISSING, _FULL, _DENIED or _ERROR, never PLANE_IO_OK
 */
static plane_io_res_t write_err(int err)
{
    switch (err) {
    case ENOENT:
        return PLANE_IO_MISSING;
    case ENOSPC:
        return PLANE_IO_FULL;
    case EACCES:
    case EPERM:
        return (storage_mounted() && storage_free_bytes() < PLANE_FREE_MIN)
                   ? PLANE_IO_FULL : PLANE_IO_DENIED;
    case EROFS:
        return PLANE_IO_DENIED;
    default:
        return PLANE_IO_ERROR;
    }
}

/**
 * @brief plane_io_t.mounted: the request's volume is held and there.
 * @param ctx unused
 * @return true when the card can be used for the request
 */
static bool io_mounted(void *ctx)
{
    (void)ctx;
    return s_held && storage_mounted();
}

/** @brief A walk's visit and its state. */
typedef struct {
    plane_visit_fn visit;  /**< the store's visit */
    void          *ctx;    /**< its state         */
} walk_t;

/**
 * @brief storage_walk()'s callback: one entry to the store.
 * @param entry the entry, borrowed for the call
 * @param ctx the walk_t with the store's visit
 */
static void walk_entry(const storage_entry_t *entry, void *ctx)
{
    const walk_t *w = (const walk_t *)ctx;
    w->visit(w->ctx, entry->name, entry->is_dir);
}

/**
 * @brief plane_io_t.walk: the entries of @p dir; none for no folder.
 * @param ctx unused
 * @param dir the folder, a path from the card's root
 * @param visit called with each name and whether it is a folder
 * @param vctx passed to @p visit
 * @return true when the folder was read to its end or is not there
 */
static bool io_walk(void *ctx, const char *dir, plane_visit_fn visit,
                    void *vctx)
{
    (void)ctx;
    walk_t w = { .visit = visit, .ctx = vctx };
    const int n = storage_walk(dir, NULL, walk_entry, &w, NULL);
    return n >= 0 || n == STORAGE_WALK_NO_DIR;
}

/**
 * @brief plane_io_t.read: up to @p cap bytes from the file's start.
 * @param ctx unused
 * @param path the file, a path from the card's root
 * @param buf receives the bytes, not terminated
 * @param cap its size in bytes
 * @return the bytes read; -1 for no such file, -2 for one that does not read
 */
static int32_t io_read(void *ctx, const char *path, char *buf, size_t cap)
{
    (void)ctx;
    char full[PLANE_FULL];
    full_of(path, full);
    FILE *f = fopen(full, "rb");
    if (f == NULL) {
        return (errno == ENOENT) ? -1 : -2;
    }
    const size_t n = fread(buf, 1, cap, f);
    const bool failed = ferror(f) != 0;
    fclose(f);
    return failed ? -2 : (int32_t)n;
}

/**
 * @brief plane_io_t.write: the file created or emptied, written, committed to
 *        the card and closed.
 * @param ctx unused
 * @param path the file, a path from the card's root
 * @param data the bytes
 * @param len how many
 * @return PLANE_IO_OK when every byte is on the card; after a failure the file
 *         can hold a part of them
 */
static plane_io_res_t io_write(void *ctx, const char *path, const char *data,
                               size_t len)
{
    (void)ctx;
    char full[PLANE_FULL];
    full_of(path, full);
    const int fd = open(full, O_WRONLY | O_CREAT | O_TRUNC, 0664);
    if (fd < 0) {
        return write_err(errno);
    }
    plane_io_res_t r = PLANE_IO_OK;
    size_t done = 0u;
    while (done < len && r == PLANE_IO_OK) {
        const ssize_t n = write(fd, data + done, len - done);
        if (n > 0) {
            done += (size_t)n;
        } else {
            /* A write that takes nothing without an error is a full card. */
            r = (n == 0) ? PLANE_IO_FULL : write_err(errno);
        }
    }
    if (r == PLANE_IO_OK && fsync(fd) != 0) {
        r = write_err(errno);
    }
    if (close(fd) != 0 && r == PLANE_IO_OK) {
        r = write_err(errno);
    }
    return r;
}

/**
 * @brief plane_io_t.rename: @p from takes the name @p to.
 * @param ctx unused
 * @param from the file or folder, a path from the card's root
 * @param to its new path
 * @return PLANE_IO_OK, or why it keeps its name
 */
static plane_io_res_t io_rename(void *ctx, const char *from, const char *to)
{
    (void)ctx;
    char a[PLANE_FULL], b[PLANE_FULL];
    full_of(from, a);
    full_of(to, b);
    return (rename(a, b) == 0) ? PLANE_IO_OK : write_err(errno);
}

/**
 * @brief plane_io_t.remove: the file goes.
 * @param ctx unused
 * @param path the file, a path from the card's root
 * @return PLANE_IO_OK, PLANE_IO_MISSING for no such file, or why it stays
 */
static plane_io_res_t io_remove(void *ctx, const char *path)
{
    (void)ctx;
    char full[PLANE_FULL];
    full_of(path, full);
    return (unlink(full) == 0) ? PLANE_IO_OK : write_err(errno);
}

/** @brief plane_io_t.remove_dir: the empty folder goes.  FatFs removes a
 *         file by the same call, so what the path is comes first.
 *  @param ctx Not used. @param dir It. @return How it ended. */
static plane_io_res_t io_remove_dir(void *ctx, const char *dir)
{
    (void)ctx;
    char full[PLANE_FULL];
    struct stat st;
    full_of(dir, full);
    if (stat(full, &st) != 0) {
        return write_err(errno);
    }
    if (!S_ISDIR(st.st_mode)) {
        return PLANE_IO_ERROR;
    }
    return (rmdir(full) == 0) ? PLANE_IO_OK : write_err(errno);
}

/**
 * @brief plane_io_t.make_dir: the folder made, or there before.
 * @param ctx unused
 * @param dir the folder, a path from the card's root, whose parent is there
 * @return PLANE_IO_OK when it is a folder now; PLANE_IO_ERROR for a missing
 *         parent; else why it is not made
 */
static plane_io_res_t io_make_dir(void *ctx, const char *dir)
{
    (void)ctx;
    char full[PLANE_FULL];
    full_of(dir, full);
    if (mkdir(full, 0775) == 0) {
        return PLANE_IO_OK;
    }
    const int err = errno;
    struct stat st;
    if (stat(full, &st) == 0 && S_ISDIR(st.st_mode)) {
        return PLANE_IO_OK;
    }
    const plane_io_res_t r = write_err(err);
    return (r == PLANE_IO_MISSING) ? PLANE_IO_ERROR : r;
}

/** @brief The card's functions. */
static const plane_io_t k_io = {
    .ctx = NULL,
    .mounted = io_mounted,
    .walk = io_walk,
    .read = io_read,
    .write = io_write,
    .rename = io_rename,
    .remove = io_remove,
    .remove_dir = io_remove_dir,
    .make_dir = io_make_dir,
};

/* ------------------------------------------------------- the two tasks */

void panel_plane_card_serve(void)
{
    const unsigned sent = atomic_load(&s_sent);
    if (sent == atomic_load(&s_answered) || !panel_files_lock(0u)) {
        return;
    }
    s_held = storage_hold_mount(s_mount);
    plane_store_run(&k_io, &s_req, plane_ctl_buffer(),
                    plane_ctl_buffer_size(), &s_done);
    if (s_held) {
        storage_release();
    }
    s_held = false;
    /* Planes holds no log: the logs' numbering stays as it is.  A servo's
     * folder made has SERVO's list of ids read again. */
    panel_files_unlock(s_req.op == (uint8_t)PLANE_REQ_SERVO_NEW
                       || s_req.op == (uint8_t)PLANE_REQ_SERVO_DIR);
    if (s_done.result != PLANE_ST_OK) {
        ESP_LOGW(TAG, "plane: request %u ended %u", (unsigned)s_req.op,
                 (unsigned)s_done.result);
    }
    atomic_store(&s_answered, sent);
}

void panel_plane_frame(void)
{
    if (s_req_out && atomic_load(&s_answered) == atomic_load(&s_sent)) {
        s_req_out = false;
        plane_ctl_done(&s_done);
    }
    const plane_feed_t feed = {
        .mounted = storage_mounted(),
        .mount = storage_mount_count(),
    };
    /* Every frame, so a card pulled out is seen while a request is out; the
     * driver hands out none until it has the answer. */
    plane_req_t req;
    if (plane_ctl_tick(&feed, &req) && !s_req_out) {
        s_req = req;
        /* Before the count, which hands the request and the buffer over. */
        s_mount = feed.mount;
        s_req_out = true;
        atomic_fetch_add(&s_sent, 1u);
    }
}

bool panel_plane_busy(void)
{
    return atomic_load(&s_sent) != atomic_load(&s_answered);
}
