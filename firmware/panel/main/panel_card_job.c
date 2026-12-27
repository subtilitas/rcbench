/**
 * @file panel_card_job.c
 * @brief A programmer's request to the card; see panel_card_job.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_card_job.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

#include "panel_log.h"
#include "storage.h"

/** @brief The mount point, the longest folder, a name of the store and its
 *         separators. */
#define PATH_MAX_LEN (sizeof(STORAGE_MOUNT_POINT) + CARD_JOB_DIR_MAX \
                      + STORAGE_NAME_MAX + 2u)

_Static_assert(sizeof(CARD_KST_CONF) <= CARD_JOB_DIR_MAX
                   && sizeof(CARD_ESCW_CONF) <= CARD_JOB_DIR_MAX
                   && sizeof(CARD_YGE_CONF) <= CARD_JOB_DIR_MAX,
               "PATH_MAX_LEN holds a path of each folder");

/* ------------------------------------------------------- the hand-over */

bool card_job_idle(const card_job_t *job)
{
    return !job->out;
}

void card_job_send(card_job_t *job, unsigned mount)
{
    job->mount = mount;
    job->out = true;
    atomic_fetch_add(&job->sent, 1u);
}

bool card_job_answered(card_job_t *job)
{
    if (!job->out || card_job_busy(job)) {
        return false;
    }
    job->out = false;
    return true;
}

bool card_job_busy(const card_job_t *job)
{
    return atomic_load(&job->sent) != atomic_load(&job->answered);
}

bool card_job_begin(card_job_t *job)
{
    if (!card_job_busy(job)) {
        return false;
    }
    job->held = storage_hold_mount(job->mount);
    return true;
}

void card_job_end(card_job_t *job)
{
    if (job->held) {
        storage_release();
        job->held = false;
    }
    /* One request at a time: sent stands still until this. */
    atomic_store(&job->answered, atomic_load(&job->sent));
}

/* --------------------------------------------------------- the folder */

void card_job_path(const card_job_t *job, const char *name, char *out,
                   size_t out_size)
{
    snprintf(out, out_size, "%s/%s%s%s", STORAGE_MOUNT_POINT, job->dir,
             name[0] != '\0' ? "/" : "", name);
}

/**
 * @brief Whether the job's folder is there.
 * @param job The job.
 * @return 1: a folder has its name; 0: nothing has it; -1: the card does
 *         not say, or a file has the name.
 */
static int dir_state(const card_job_t *job)
{
    char path[PATH_MAX_LEN];
    struct stat st;

    card_job_path(job, "", path, sizeof(path));
    if (stat(path, &st) == 0) {
        return S_ISDIR(st.st_mode) ? 1 : -1;
    }
    return errno == ENOENT ? 0 : -1;
}

/**
 * @brief Make the job's folder with each level that is missing.
 * @param job The job.
 * @return CARD_DIR_OK when it is there, else the answer of the first level
 *         that cannot be made.
 */
static card_dir_t make_dir(const card_job_t *job)
{
    /* The common case: one stat(). */
    return dir_state(job) > 0
               ? CARD_DIR_OK
               : card_make_dirs(job->dir, panel_card_make_dir, NULL);
}

bool card_job_replace(const card_job_t *job, const char *name_new,
                      const char *name, const char *text, size_t len)
{
    /* The logger task's own, off its stack. */
    static char path_new[PATH_MAX_LEN];
    static char path[PATH_MAX_LEN];
    bool ok = false;

    if (!job->held || make_dir(job) != CARD_DIR_OK) {
        return false;
    }
    card_job_path(job, name_new, path_new, sizeof(path_new));
    card_job_path(job, name, path, sizeof(path));
    FILE *f = fopen(path_new, "w");
    if (f != NULL) {
        ok = fwrite(text, 1, len, f) == len;
        ok = (fflush(f) == 0) && ok;
        ok = (fsync(fileno(f)) == 0) && ok;
        ok = (fclose(f) == 0) && ok;
    }
    if (ok) {
        (void)unlink(path);   /* fails where there is none */
        ok = rename(path_new, path) == 0;
    }
    return ok;
}

bool card_job_read_text(const char *path, char *buf, size_t cap, size_t *len)
{
    FILE *f = fopen(path, "rb");

    if (f == NULL) {
        return false;
    }
    const size_t n = fread(buf, 1, cap - 1u, f);
    const bool failed = ferror(f) != 0;

    fclose(f);
    buf[n] = '\0';
    *len = failed ? 0u : n;
    return true;
}

/* --------------------------------------------------- the store's card */

bool card_job_mounted(void *ctx)
{
    const card_job_t *job = ctx;

    return job->held;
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

bool card_job_walk(void *ctx, servo_store_visit_fn visit, void *visit_ctx)
{
    const card_job_t *job = ctx;
    files_walk_t w = { .visit = visit, .ctx = visit_ctx };
    const int state = dir_state(job);

    if (state <= 0) {
        /* A folder that does not exist has no entry. */
        return state == 0;
    }
    return storage_walk(job->dir, ".txt", walk_entry, &w, NULL) >= 0;
}

int32_t card_job_size(void *ctx, const char *name)
{
    const card_job_t *job = ctx;
    char path[PATH_MAX_LEN];
    storage_stat_t st;

    /* Not stat(): its 32-bit st_size reads a file of 4GiB and more as a
     * small one. */
    card_job_path(job, name, path, sizeof(path));
    if (storage_stat(path, &st) != ESP_OK || st.is_dir
        || st.size > (uint64_t)INT32_MAX) {
        return -1;
    }
    return (int32_t)st.size;
}

int32_t card_job_read(void *ctx, const char *name, char *buf, size_t cap)
{
    const card_job_t *job = ctx;
    char path[PATH_MAX_LEN];
    FILE *f;
    size_t n;
    bool failed;

    card_job_path(job, name, path, sizeof(path));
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
 * @brief Whether a failed call says that the card takes no file.
 *
 * @param err The errno.
 * @return true for a write-protected card or a refused access.
 */
static bool denied(int err)
{
    return err == EROFS || err == EACCES || err == EPERM;
}

servo_store_io_result_t card_job_create(void *ctx, const char *name,
                                        const char *data, size_t len)
{
    const card_job_t *job = ctx;
    char path[PATH_MAX_LEN];
    servo_store_io_result_t r = SERVO_STORE_IO_OK;
    size_t done = 0;
    int fd;

    const card_dir_t made = make_dir(job);
    if (made != CARD_DIR_OK) {
        /* A file holding a level's name, or a card that takes no folder,
         * is a card that takes no file until it is seen to. */
        return (made == CARD_DIR_FILE || made == CARD_DIR_DENIED)
                   ? SERVO_STORE_IO_DENIED
                   : SERVO_STORE_IO_ERROR;
    }
    card_job_path(job, name, path, sizeof(path));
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

servo_store_io_result_t card_job_remove(void *ctx, const char *name)
{
    const card_job_t *job = ctx;
    char path[PATH_MAX_LEN];

    card_job_path(job, name, path, sizeof(path));
    if (unlink(path) == 0) {
        return SERVO_STORE_IO_OK;
    }
    return denied(errno) ? SERVO_STORE_IO_DENIED : SERVO_STORE_IO_ERROR;
}
