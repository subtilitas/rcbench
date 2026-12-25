/**
 * @file
 * @brief See log_open.h.
 *
 * SPDX-License-Identifier: MIT
 */

/** @brief fdopen() and open() are POSIX's: glibc declares them with this,
 *         and its name is the standard's, not ours. */
/* NOLINTNEXTLINE(bugprone-reserved-identifier) */
#define _POSIX_C_SOURCE 200809L

#include "log_open.h"

#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

FILE *log_open_new(const char *path)
{
    const int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (fd < 0) {
        return NULL;
    }
    FILE *f = fdopen(fd, "w");
    if (f == NULL) {
        const int err = errno;   /* no memory for the FILE */
        (void)close(fd);
        (void)unlink(path);      /* made here, and empty   */
        errno = err;
    }
    return f;
}
