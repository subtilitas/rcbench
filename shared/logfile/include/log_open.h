/**
 * @file
 * @brief Opening a log file that is made by the call.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Create the file @p path and open it for writing.  A name that is
 *        taken fails with EEXIST, and its file keeps its contents.
 *
 * Opened by descriptor with O_EXCL, which ESP-IDF's FAT (File Allocation
 * Table) layer gives FatFs as FA_CREATE_NEW.  fopen()'s "wx" is no way to
 * it: picolibc, the C library of the panel's build, ignores the "x" and
 * empties the file.
 *
 * @param path The full path.
 * @return The file, for fclose(); NULL with errno set when it is not made.
 */
FILE *log_open_new(const char *path);

#ifdef __cplusplus
}
#endif
