/**
 * @file
 * @brief The names of the files LOGS shows side by side: what tells them
 *        apart in the width there is.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "log_info.h"

/** @brief A file as log_label() looks at it. */
typedef struct {
    const char       *name;  /**< its name; NULL or "" for a place left empty */
    const log_info_t *info;  /**< its `info` cell; NULL without one           */
} log_label_file_t;

/**
 * @brief A file's name in a chip or a head.
 *
 * The first of these that no other file has too, in the cells there are:
 * DUT NAME with RUN NOTE, RUN NOTE alone, the labelled servo's id, the
 * file's name without its folder and its `.csv`.  The runs of one servo
 * have one DUT NAME and one id, so the note or the file's name is left.
 * DUT NAME as the settings start, SERVO, without a note is no name.
 *
 * @param f     The files, @p n of them.
 * @param n     1 or more.
 * @param at    The one to name.
 * @param cells The cells it may take, 8 or more.
 * @param out   Receives it, cut to @p cells.
 * @param size  Bytes at @p out.
 * @return true for a name out of the `info` cell, false for the file's.
 */
bool log_label(const log_label_file_t *f, int n, int at, int cells, char *out,
               size_t size);
