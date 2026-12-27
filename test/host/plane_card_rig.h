/**
 * @file
 * @brief A card in memory behind plane_store.h's plane_io_t: files by their
 *         path, folders made or implied by a file, a room for the whole card, a
 *         card that takes no file, a rename, a walk or a read that fails, a
 *         folder left under two names by a rename that was cut, and a card that
 *         fails or is pulled out after a number of calls.
 *
 * For the suites of PLANE and for the renderer's views.
 *
 *
 * Functions are `static inline` and the card is `unused`, so a file that
 * includes this and calls only some compiles clean under
 * -Werror=unused-function.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "plane_ctl.h"
#include "plane_file.h"
#include "plane_store.h"

#define PCARD_FILES 240
#define PCARD_BYTES (PLANE_STORE_BUF + 1u)
#define PCARD_DIR   (-1)     /* a file_t's len: a folder */

typedef struct {
    bool used;
    bool locked;             /* read-only: it does not go */
    char path[PLANE_PATH_SIZE + 4u];
    char data[PCARD_BYTES];
    int  len;                /* PCARD_DIR for a folder */
} pcard_file_t;

typedef struct {
    bool         mounted;
    unsigned     mount;
    pcard_file_t f[PCARD_FILES];
    size_t       room;        /* bytes the card takes in all             */
    bool         deny;        /* the card takes nothing                  */
    bool         fail_read;
    bool         fail_walk;
    int          fail_rename; /* the nth rename from now fails; 0 none   */
    bool         late_rename; /* a folder's rename is done and answers an
                                 error all the same                      */
    int          fail_after;  /* the nth call from now fails; 0 none     */
    const char  *cut_rename;  /* a folder's rename is cut half way: this
                                 name stays beside the new one; NULL none */
    char         twin[2][PLANE_PATH_SIZE + 4u]; /* a folder under two names: the
                                 one it is kept as here, and the other   */
    bool         crossed;     /* the one folder of two names was removed */
    int          pull_after;  /* the card is gone after n calls; 0 never */
    unsigned     writes;
    unsigned     reads;
} pcard_t;

static pcard_t g_card __attribute__((unused));

static inline void pcard_fresh(void)
{
    memset(&g_card, 0, sizeof(g_card));
    g_card.mounted = true;
    g_card.mount = 1u;
    g_card.room = 1u << 20;
}

/* One call more on the card; it is gone once pull_after ran out. */
static inline bool pcard_here(void)
{
    if (g_card.pull_after > 0 && --g_card.pull_after == 0) {
        g_card.mounted = false;
    }
    if (g_card.fail_after > 0 && --g_card.fail_after == 0) {
        return false;
    }
    return g_card.mounted;
}

/* FAT: a path is found without regard to case. */
static inline bool pcard_same(const char *a, const char *b)
{
    for (;; ++a, ++b) {
        const char x = (*a >= 'a' && *a <= 'z') ? (char)(*a - 32) : *a;
        const char y = (*b >= 'a' && *b <= 'z') ? (char)(*b - 32) : *b;
        if (x != y) {
            return false;
        }
        if (x == '\0') {
            return true;
        }
    }
}

/* A path under the other name of a folder that has two: the one it is kept
 * under. */
static inline const char *pcard_twin(const char *path, char *buf, size_t n)
{
    const size_t len = strlen(g_card.twin[1]);
    char head[PLANE_PATH_SIZE + 4u];
    if (len == 0u || strlen(path) < len
        || (path[len] != '/' && path[len] != '\0')) {
        return path;
    }
    (void)snprintf(head, sizeof(head), "%.*s", (int)len, path);
    if (!pcard_same(head, g_card.twin[1])) {
        return path;
    }
    (void)snprintf(buf, n, "%s%s", g_card.twin[0], path + len);
    return buf;
}

static inline pcard_file_t *pcard_find(const char *asked)
{
    char buf[3u * PLANE_PATH_SIZE];
    const char *path = pcard_twin(asked, buf, sizeof(buf));
    for (int i = 0; i < PCARD_FILES; ++i) {
        if (g_card.f[i].used && pcard_same(g_card.f[i].path, path)) {
            return &g_card.f[i];
        }
    }
    return NULL;
}

static inline pcard_file_t *pcard_make(const char *path)
{
    pcard_file_t *f = pcard_find(path);
    for (int i = 0; i < PCARD_FILES && f == NULL; ++i) {
        if (!g_card.f[i].used) {
            f = &g_card.f[i];
            f->used = true;
            f->locked = false;
            char buf[3u * PLANE_PATH_SIZE];
            (void)snprintf(f->path, sizeof(f->path), "%.*s",
                           (int)sizeof(f->path) - 1,
                           pcard_twin(path, buf, sizeof(buf)));
        }
    }
    return f;
}

static inline void pcard_dir(const char *path)
{
    pcard_file_t *f = pcard_make(path);
    if (f != NULL) {
        f->len = PCARD_DIR;
    }
}

static inline void pcard_put(const char *path, const char *text, size_t len)
{
    pcard_file_t *f = pcard_make(path);
    if (f != NULL && len <= PCARD_BYTES) {
        memcpy(f->data, text, len);
        f->len = (int)len;
    }
}

/* A plane's folder and file, as the panel writes them. */
static inline void pcard_plane(const char *name, const plane_t *p)
{
    static char text[PLANE_FILE_MAX + 1u];
    char path[PLANE_PATH_SIZE];
    const size_t n = plane_file_format(p, text, sizeof(text));
    pcard_dir("Planes");
    (void)plane_dir(path, sizeof(path), name);
    pcard_dir(path);
    (void)plane_path(path, sizeof(path), name);
    pcard_put(path, text, n);
}

static inline size_t pcard_used(void)
{
    size_t n = 0u;
    for (int i = 0; i < PCARD_FILES; ++i) {
        n += (g_card.f[i].used && g_card.f[i].len > 0)
                 ? (size_t)g_card.f[i].len : 0u;
    }
    return n;
}

static inline bool pc_mounted(void *ctx)
{
    (void)ctx;
    return g_card.mounted;
}

static inline bool pc_walk(void *ctx, const char *dir, plane_visit_fn visit,
                           void *vctx)
{
    (void)ctx;
    if (!pcard_here() || g_card.fail_walk) {
        return false;
    }
    char buf[3u * PLANE_PATH_SIZE];
    dir = pcard_twin(dir, buf, sizeof(buf));
    const size_t n = strlen(dir);
    if (g_card.twin[1][0] != '\0' && strcmp(dir, "Planes") == 0) {
        visit(vctx, g_card.twin[1] + n + 1u, true);
    }
    for (int i = 0; i < PCARD_FILES; ++i) {
        const pcard_file_t *f = &g_card.f[i];
        if (f->used && strncmp(f->path, dir, n) == 0 && f->path[n] == '/'
            && strchr(f->path + n + 1u, '/') == NULL) {
            visit(vctx, f->path + n + 1u, f->len == PCARD_DIR);
        }
    }
    return true;
}

static inline int32_t pc_read(void *ctx, const char *path, char *buf,
                              size_t cap)
{
    (void)ctx;
    ++g_card.reads;
    const pcard_file_t *f = pcard_find(path);
    if (!pcard_here() || g_card.fail_read) {
        return -2;
    }
    if (f == NULL || f->len == PCARD_DIR) {
        return -1;
    }
    const size_t n = ((size_t)f->len < cap) ? (size_t)f->len : cap;
    memcpy(buf, f->data, n);
    return (int32_t)n;
}

static inline plane_io_res_t pc_write(void *ctx, const char *path,
                                      const char *data, size_t len)
{
    (void)ctx;
    ++g_card.writes;
    if (!pcard_here()) {
        return PLANE_IO_ERROR;
    }
    if (g_card.deny) {
        return PLANE_IO_DENIED;
    }
    if (pcard_used() + len > g_card.room) {
        return PLANE_IO_FULL;
    }
    pcard_put(path, data, len);
    return PLANE_IO_OK;
}

static inline plane_io_res_t pc_rename(void *ctx, const char *from,
                                       const char *to)
{
    (void)ctx;
    pcard_file_t *f = pcard_find(from);
    if (!pcard_here()
        || (g_card.fail_rename > 0 && --g_card.fail_rename == 0)) {
        return PLANE_IO_ERROR;
    }
    if (g_card.deny) {
        return PLANE_IO_DENIED;
    }
    if (f == NULL) {
        return PLANE_IO_MISSING;
    }
    if (pcard_find(to) != NULL && pcard_find(to) != f) {
        return PLANE_IO_ERROR;      /* FAT renames onto no file */
    }
    if (f->len == PCARD_DIR) {      /* what is in it goes along */
        char old[sizeof(f->path)];
        (void)snprintf(old, sizeof(old), "%s", f->path);
        const size_t n = strlen(old);
        for (int i = 0; i < PCARD_FILES; ++i) {
            pcard_file_t *in = &g_card.f[i];
            if (in->used && strncmp(in->path, old, n) == 0
                && in->path[n] == '/') {
                char rest[sizeof(in->path)];
                (void)snprintf(rest, sizeof(rest), "%s", in->path + n);
                (void)snprintf(in->path, sizeof(in->path), "%s%s", to, rest);
            }
        }
        if (g_card.cut_rename != NULL) {
            (void)snprintf(g_card.twin[0], sizeof(g_card.twin[0]), "%s", to);
            (void)snprintf(g_card.twin[1], sizeof(g_card.twin[1]), "%s",
                           g_card.cut_rename);
            g_card.mounted = false;
        }
    }
    (void)snprintf(f->path, sizeof(f->path), "%s", to);
    return (g_card.mounted && !g_card.late_rename) ? PLANE_IO_OK
                                                   : PLANE_IO_ERROR;
}

static inline plane_io_res_t pc_remove(void *ctx, const char *path)
{
    (void)ctx;
    pcard_file_t *f = pcard_find(path);
    if (!pcard_here()) {
        return PLANE_IO_ERROR;
    }
    if (f == NULL) {
        return PLANE_IO_MISSING;
    }
    if (g_card.deny || f->locked) {
        return PLANE_IO_DENIED;
    }
    f->used = false;
    return PLANE_IO_OK;
}

static inline plane_io_res_t pc_remove_dir(void *ctx, const char *dir)
{
    (void)ctx;
    pcard_file_t *f = pcard_find(dir);
    if (!pcard_here()) {
        return PLANE_IO_ERROR;
    }
    if (f == NULL) {
        return PLANE_IO_MISSING;
    }
    if (g_card.deny || f->len != PCARD_DIR) {
        return PLANE_IO_DENIED;
    }
    const size_t n = strlen(f->path);
    for (int i = 0; i < PCARD_FILES; ++i) {
        if (g_card.f[i].used && strncmp(g_card.f[i].path, f->path, n) == 0
            && g_card.f[i].path[n] == '/') {
            return PLANE_IO_DENIED;     /* not empty */
        }
    }
    g_card.crossed = g_card.crossed || g_card.twin[1][0] != '\0';
    f->used = false;
    return PLANE_IO_OK;
}

static inline plane_io_res_t pc_make_dir(void *ctx, const char *dir)
{
    (void)ctx;
    if (!pcard_here()) {
        return PLANE_IO_ERROR;
    }
    if (g_card.deny) {
        return PLANE_IO_DENIED;
    }
    if (pcard_find(dir) == NULL) {
        pcard_dir(dir);
    }
    return PLANE_IO_OK;
}

static const plane_io_t k_card_io __attribute__((unused)) = {
    .ctx = NULL, .mounted = pc_mounted, .walk = pc_walk, .read = pc_read,
    .write = pc_write, .rename = pc_rename, .remove = pc_remove,
    .remove_dir = pc_remove_dir,
    .make_dir = pc_make_dir,
};

/* A frame of the panel's: the driver ticked and its request run on the
 * card, as the logger task runs it. */
static inline void pcard_frame(void)
{
    static plane_done_t done;
    const plane_feed_t feed = { g_card.mounted, g_card.mount };
    plane_req_t req;
    if (plane_ctl_tick(&feed, &req)) {
        plane_store_run(&k_card_io, &req, plane_ctl_buffer(),
                        plane_ctl_buffer_size(), &done);
        plane_ctl_done(&done);
    }
}
