/**
 * @file
 * @brief A plane's file, `Planes/<plane>/plane.csv`: its path, its writer
 *        and its reader.
 *
 * The plane's name is its folder's and is not in the file, so a folder
 * renamed on a computer renames the plane.
 *
 * The text plane_file_format() writes, format 1:
 *
 *     rcbench plane, format 1
 *     # ...                                   4 comment lines
 *     type,glider
 *     target,node                             or bench
 *     node_address,A0:B1:C2:7F:3A:10 P        with target node only
 *     node_name,RSN9 DISCUS                   "" for none
 *     ailerons,1                              each count the type asks for
 *     ...
 *     position,servo,port,up_left_deg,...     the head of the positions
 *     aileron_l1,KST_X10-0000A,S1,20.0,12.0,10,0.5,x,+,up,passed,rudder auto_007.csv
 *     ...                                     a row per position
 *     end
 *     checksum,1A2B3C4D
 *
 * The cells of a row, separated by ",", without quotes:
 *
 * | Cell            | Value |
 * | --------------- | ----- |
 * | position        | plane_key_text() |
 * | servo           | the id; empty for none |
 * | port            | P1 to P4 on the bench, S1 to S9 on a node; empty for none |
 * | up_left_deg     | throw up, on a rudder to the left, ° |
 * | down_right_deg  | throw down, on a rudder to the right, ° |
 * | reserve_pct     | reserve, % |
 * | tolerance_deg   | tolerance, ° |
 * | axis            | x or y; empty until a run showed it |
 * | sign            | + or -; empty with the axis |
 * | at_1000us       | the throw 1000us gives: up (up_left_deg) or down (down_right_deg); empty with the axis |
 * | state           | open, passed, failed or skipped |
 * | run             | the last run's file; empty for none |
 *
 * The 4 goal cells are filled or empty together.  Empty, the position has
 * its left or right partner's goals, or none when that has none either.
 *
 * Reading, plane_file_parse():
 *
 * - Line 1 is the header; a format above PLANE_FORMAT refuses the file.
 * - A file without the line `end` is cut short and refused.
 * - The checksum is the CRC-32 (cyclic redundancy check, fm_crc32()) of the
 *   lines before it, each line end counted as one LF, 8 upper-case hex
 *   digits.  One that does not fit refuses the file.  A file without the
 *   checksum line is one a person edited and is read by the same rules.
 *   After `end` nothing but the checksum line and empty lines is taken.
 * - `#` at the start of a line makes it a comment.  Comments, empty lines,
 *   LF and CR LF, and a UTF-8 byte order mark in front of the header are
 *   taken.  Every other line is taken as spelled above, in lower case,
 *   without spaces around a cell.
 * - `type` stands first, the counts and the target before the positions, the
 *   address before the name.  The positions stand in any order, each one
 *   once, none left out.
 * - A file is read whole or refused with a reason and a line; a refusal
 *   leaves the caller's plane as it was.
 *
 * Hidden positions (plane.h) are not in the file.
 *
 * Bounded memory, no heap, no card access; the caller holds every buffer.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "card_tree.h"
#include "fm_name.h"
#include "plane.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The format plane_file_format() writes and the newest one read. */
#define PLANE_FORMAT 1u
/** @brief Bytes of a file at most.  The longest plane with CR LF line ends
 *         fits. */
#define PLANE_FILE_MAX 4096u
/** @brief The file's name in the plane's folder. */
#define PLANE_FILE_NAME "plane.csv"
/** @brief Bytes of a plane's folder, "Planes/<name>", and its
 *         terminator. */
#define PLANE_DIR_SIZE (sizeof(CARD_PLANES) + 1u + FM_NAME_MAX)
/** @brief Bytes of the path of a plane's file and its terminator. */
#define PLANE_PATH_SIZE (PLANE_DIR_SIZE + sizeof(PLANE_FILE_NAME))

/** @brief Why a file is refused.  The numbers are stable. */
typedef enum {
    PLANE_FILE_OK = 0,
    PLANE_FILE_ERR_ARG = 1,       /**< a NULL argument                    */
    PLANE_FILE_ERR_OVERSIZED = 2, /**< more than PLANE_FILE_MAX bytes     */
    PLANE_FILE_ERR_NOT_PLANE = 3, /**< line 1 is not the header           */
    PLANE_FILE_ERR_VERSION = 4,   /**< the format is no number 1 to 999   */
    PLANE_FILE_ERR_NEWER = 5,     /**< a format above PLANE_FORMAT        */
    PLANE_FILE_ERR_TRUNCATED = 6, /**< no line `end`                      */
    PLANE_FILE_ERR_CHECKSUM = 7,  /**< the checksum does not fit, or
                                       something else follows `end`       */
    PLANE_FILE_ERR_MALFORMED = 8, /**< a wrong number of cells, or goal or
                                       axis cells filled in part          */
    PLANE_FILE_ERR_KEY = 9,       /**< an unknown first cell, or one this
                                       plane does not have there          */
    PLANE_FILE_ERR_TWICE = 10,    /**< a first cell that stood before     */
    PLANE_FILE_ERR_VALUE = 11,    /**< a cell that is no value of its kind */
    PLANE_FILE_ERR_MISSING = 12,  /**< a line that has to stand before this
                                       one is missing                     */
    PLANE_FILE_ERR_RULE = 13,     /**< plane.h refuses the value: rule    */
} plane_file_err_t;

/** @brief Where and why a file is refused. */
typedef struct {
    plane_file_err_t err;  /**< PLANE_FILE_OK for a file read              */
    unsigned         line; /**< the line, from 1; 0 for OK, ARG and
                                OVERSIZED                                  */
    plane_err_t      rule; /**< for PLANE_FILE_ERR_RULE, else PLANE_OK     */
    plane_key_t      key;  /**< the position of the line, or the one
                                missing; PLANE_K_NONE without one          */
    plane_key_t      who;  /**< the position that has the servo or port;
                                PLANE_K_NONE without one                   */
} plane_file_res_t;

/**
 * @brief The folder of a plane: "Planes/<name>".
 * @param out  Receives the path; "" when refused.
 * @param n    Size of @p out, bytes; PLANE_DIR_SIZE holds every folder.
 * @param name The plane's name.
 * @return FM_NAME_OK, or the rule of the card's names @p name breaks
 *         (fm_name_check()); FM_NAME_LONG also for an @p out too small,
 *         FM_NAME_EMPTY for a NULL.
 */
fm_name_t plane_dir(char *out, size_t n, const char *name);

/**
 * @brief The path of a plane's file: "Planes/<name>/plane.csv".
 * @param out  Receives the path; "" when refused.
 * @param n    Size of @p out, bytes; PLANE_PATH_SIZE holds every path.
 * @param name The plane's name.
 * @return As plane_dir().
 */
fm_name_t plane_path(char *out, size_t n, const char *name);

/**
 * @brief Write a plane as text.
 * @param p   The plane.
 * @param out Receives the text and its terminator; "" when 0.
 * @param cap Size of @p out, bytes; PLANE_FILE_MAX + 1 holds every plane.
 * @return The text's length, bytes; 0 for a NULL or an @p out too small.
 */
size_t plane_file_format(const plane_t *p, char *out, size_t cap);

/**
 * @brief Read a file.
 * @param text The file's bytes; no terminator is needed.
 * @param len  How many.
 * @param out  Receives the plane for PLANE_FILE_OK; else unchanged.
 * @param work Room to read into, other than @p out; its content is of no
 *             use afterwards.  A plane_t is too large for a task's stack.
 * @return Why and where the file is refused, or PLANE_FILE_OK.
 */
plane_file_res_t plane_file_parse(const char *text, size_t len, plane_t *out,
                                  plane_t *work);

#ifdef __cplusplus
}
#endif
