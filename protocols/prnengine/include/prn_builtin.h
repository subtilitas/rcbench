/**
 * @file
 * @brief The printer files the firmware carries: their texts, byte for
 *        byte the files of protocols/printers/ (prn_builtin_gen.c, written
 *        and checked by tools/gen_printer_builtin.py).  The firmware reads
 *        them with prn_parse(), as it reads a card file.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef PRN_BUILTIN_H
#define PRN_BUILTIN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A printer file in flash. */
typedef struct {
    const char *name; /**< its file name, `<id>.prn` */
    const char *text; /**< its bytes, not NUL-terminated for prn_parse() */
    uint16_t len;     /**< their count */
} prn_builtin_t;

/** @brief The files, prn_builtin_n of them. */
extern const prn_builtin_t prn_builtin[];

/** @brief How many prn_builtin holds. */
extern const unsigned prn_builtin_n;

#ifdef __cplusplus
}
#endif

#endif /* PRN_BUILTIN_H */
