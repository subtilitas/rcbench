/**
 * @file
 * @brief A log file is made, never emptied (log_open.h): a run's CSV and a
 *         test's report are opened by it, and a file of that name that came to
 *         the card since the number was taken keeps its contents.
 *
 * SPDX-License-Identifier: MIT
 */
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "log_open.h"

#define PATH "log_open_test.txt"

/** What @p path holds, "" for nothing or no file. */
static const char *held(const char *path)
{
    static char t[64];
    memset(t, 0, sizeof(t));
    FILE *f = fopen(path, "rb");
    if (f != NULL) {
        (void)fread(t, 1u, sizeof(t) - 1u, f);
        fclose(f);
    }
    return t;
}

TEST_CASE(a_new_file_is_made_and_written)
{
    (void)remove(PATH);
    FILE *f = log_open_new(PATH);
    CHECK(f != NULL);
    if (f != NULL) {
        const int put = fputs("report\n", f);
        const int closed = fclose(f);
        CHECK(put >= 0);
        CHECK_EQ(closed, 0);
    }
    CHECK_STR_EQ(held(PATH), "report\n");
}

TEST_CASE(a_taken_name_fails_and_its_file_keeps_its_contents)
{
    (void)remove(PATH);
    FILE *f = fopen(PATH, "wb");
    CHECK(f != NULL);
    if (f != NULL) {
        const int put = fputs("older\n", f);
        const int closed = fclose(f);
        CHECK(put >= 0);
        CHECK_EQ(closed, 0);
    }
    errno = 0;
    CHECK(log_open_new(PATH) == NULL);
    CHECK_EQ(errno, EEXIST);
    CHECK_STR_EQ(held(PATH), "older\n");
    (void)remove(PATH);
}

TEST_CASE(a_folder_that_is_not_there_makes_no_file)
{
    errno = 0;
    CHECK(log_open_new("no_such_folder/" PATH) == NULL);
    CHECK_EQ(errno, ENOENT);
}

static int g_no_mem;   /**< fdopen() finds no memory for the FILE */

/* The names are the linker's (ld, --wrap=symbol), and it needs them external.
 * NOLINTBEGIN(bugprone-reserved-identifier,misc-use-internal-linkage) */
FILE *__real_fdopen(int fd, const char *mode);
FILE *__wrap_fdopen(int fd, const char *mode);

/* The linker's --wrap: log_open_new() calls this one. */
FILE *__wrap_fdopen(int fd, const char *mode)
{
    if (g_no_mem) {
        errno = ENOMEM;
        return NULL;
    }
    return __real_fdopen(fd, mode);
}
/* NOLINTEND(bugprone-reserved-identifier,misc-use-internal-linkage) */

TEST_CASE(no_memory_leaves_no_empty_file)
{
    (void)remove(PATH);
    g_no_mem = 1;
    errno = 0;
    CHECK(log_open_new(PATH) == NULL);
    CHECK_EQ(errno, ENOMEM);
    g_no_mem = 0;
    FILE *f = fopen(PATH, "rb");
    CHECK(f == NULL);
    if (f != NULL) {
        fclose(f);
    }
}

int main(void)
{
    RUN(a_new_file_is_made_and_written);
    RUN(a_taken_name_fails_and_its_file_keeps_its_contents);
    RUN(a_folder_that_is_not_there_makes_no_file);
    RUN(no_memory_leaves_no_empty_file);
    return test_summary("log_open");
}
