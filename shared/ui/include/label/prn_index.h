/**
 * @file
 * @brief The printer files the panel knows: the files of the card folder
 *        BENCH/PRINTER/CONF (CARD_PRINTER_CONF) and the files built into
 *        the firmware (prn_builtin.h), each with its id, name, version and
 *        match lines, or its refusal code and line; which file drives a
 *        printer of an id; and the scan's match over them.
 *
 * The index keeps no spec: a file is parsed once to be listed, and the
 * file that drives the bound printer is parsed again when it is taken
 * (print_ctl_driver()).
 *
 * Limits:
 *
 * - PRN_INDEX_CARD (16) card files.  A `.prn` file past the 16th is not
 *   read; prn_index_t.over counts it and the driver list shows E31.
 * - A card file that cannot be read whole is E32.
 * - The built-in files, up to PRN_INDEX_BUILTIN (4).
 *
 * Which file drives a printer of id X (prn_index_driver()):
 *
 * | Case | Driver |
 * | --- | --- |
 * | card file of id X, version above the built-in file's | the card file |
 * | card file of id X, same or lower version | the built-in file |
 * | card file of id X refused | the built-in file of id X, if any |
 * | card file of a new id | the card file |
 * | no file of id X loads | none: NO PRINTER FILE |
 *
 * A scan lists a device as the driving file with the highest prn_match()
 * score.  Equal scores: a built-in file before a card file, card files by
 * their id in byte order.
 *
 * The frame task keeps its own copy (prn_index_show(), prn_index_now()),
 * as it keeps the printer's view.
 *
 * Pure C: no heap, no clock, no I/O.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bleuart.h"
#include "prn_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Card files the index reads at most. */
#define PRN_INDEX_CARD    16u
/** @brief Built-in files the index takes at most. */
#define PRN_INDEX_BUILTIN 4u
/** @brief Entries in all. */
#define PRN_INDEX_MAX     (PRN_INDEX_CARD + PRN_INDEX_BUILTIN)
/** @brief Bytes of a file name with its NUL: `<id>.prn` of 23 characters
 *         and 4 more for a longer name the index shows cut. */
#define PRN_INDEX_FILE    32u
/** @brief The code of a `.prn` file past the 16th: not read. */
#define PRN_INDEX_E_MANY  31u
/** @brief The code of a card file the panel could not read whole. */
#define PRN_INDEX_E_READ  32u

/** @brief A file the index holds. */
typedef struct {
    char        file[PRN_INDEX_FILE];      /**< its file name */
    char        id[PRN_ID_MAX + 1u];       /**< the file's id; for a
                                                refused file the name
                                                before `.prn` */
    char        name[PRN_NAME_MAX + 1u];   /**< its `name`, "" refused */
    uint16_t    version;                   /**< its `version`, 0 refused */
    bool        builtin;                   /**< in the firmware */
    uint8_t     code;                      /**< 0 taken, else E01 to E32 */
    uint16_t    line;                      /**< the refusal's line, 0 the
                                                file as a whole */
    uint8_t     nmatch;                    /**< match lines */
    prn_match_t match[PRN_MATCHES];        /**< match lines */
} prn_entry_t;

/** @brief The index. */
typedef struct {
    uint8_t     n;                    /**< entries */
    uint8_t     card;                 /**< of them card files */
    uint16_t    over;                 /**< card files not read: E31 */
    bool        card_read;            /**< the card folder was read */
    prn_entry_t e[PRN_INDEX_MAX];     /**< the entries, in the order added */
} prn_index_t;

/** @brief Empty the index. @param x The index; NULL does nothing. */
void prn_index_clear(prn_index_t *x);

/**
 * @brief Add the files built into the firmware (prn_builtin.h).
 * @param x       The index.
 * @param scratch A spec to parse into, overwritten.
 * @return The files taken.
 */
unsigned prn_index_add_builtins(prn_index_t *x, prn_spec_t *scratch);

/**
 * @brief Add one file: parsed with its name for the id rule, listed with
 *        its facts, or with its refusal.
 * @param x       The index.
 * @param file    Its file name, `<id>.prn`.
 * @param txt     Its bytes; NULL with @p n 0 is an empty file (E01).
 * @param n       Their count; PRN_FILE_MAX + 1 read is E01.
 * @param builtin In the firmware, else on the card.
 * @param scratch A spec to parse into, overwritten.
 * @return The entry's index; -1 when no entry is added: a card file past
 *         PRN_INDEX_CARD (counted in over), a built-in past
 *         PRN_INDEX_BUILTIN, or a NULL argument.
 */
int prn_index_add(prn_index_t *x, const char *file, const char *txt,
                  size_t n, bool builtin, prn_spec_t *scratch);

/**
 * @brief Add a card file that could not be read whole: E32 LINE 0.
 * @param x    The index.
 * @param file Its file name.
 * @return The entry's index; -1 past PRN_INDEX_CARD (counted in over).
 */
int prn_index_add_unread(prn_index_t *x, const char *file);

/**
 * @brief The entry that drives a printer of @p id, by the table above.
 * @param x  The index.
 * @param id The id, as `prn_drv` holds it.
 * @return Its index, -1 when no file of that id loads.
 */
int prn_index_driver(const prn_index_t *x, const char *id);

/**
 * @brief The refused card file of @p id.
 * @param x  The index.
 * @param id The id.
 * @return Its index, -1 when none is refused.
 */
int prn_index_refused(const prn_index_t *x, const char *id);

/**
 * @brief Whether entry @p i drives the printers of its id.
 * @param x The index.
 * @param i The entry.
 * @return true then; false for a refused or a shadowed file.
 */
bool prn_index_in_force(const prn_index_t *x, int i);

/**
 * @brief The entries a scan matches against, in the order of precedence:
 *        the built-in files in force, then the card files in force by id
 *        in byte order.
 * @param x   The index.
 * @param out Receives the entries' indices.
 * @param max Room at @p out.
 * @return Their count.
 */
unsigned prn_index_order(const prn_index_t *x, uint8_t *out, unsigned max);

/**
 * @brief How well a device matches entry @p i (prn_match_lines()).
 * @param x   The index.
 * @param i   The entry.
 * @param adv The advertisement.
 * @return 0 for none, a refused entry or one out of range; else 1 to 7.
 */
unsigned prn_index_score(const prn_index_t *x, int i, const prn_adv_t *adv);

/**
 * @brief The first entry of the highest score over prn_index_order().
 * @param x   The index.
 * @param adv The advertisement.
 * @param sc  Receives the score, 0 for none.
 * @return The entry, -1 for none.
 */
int prn_index_best(const prn_index_t *x, const prn_adv_t *adv, unsigned *sc);

/**
 * @brief A bleuart match function (bleu_match_fn) over the index: the
 *        report put to every entry of prn_index_order(); the device is
 *        listed as the first entry of the highest score.
 * @param ctx  The prn_index_t.
 * @param addr The advertiser.
 * @param adv  What the report says.
 * @param out  Receives the entry's index and its score.
 * @return true when an entry matches.
 */
bool prn_index_match(void *ctx, const bleu_addr_t *addr,
                     const bleu_adv_t *adv, bleu_match_t *out);

/**
 * @brief The best entry for a bound printer as SETUP holds it: its address
 *        and the name it advertised, no UUIDs.
 * @param x    The index.
 * @param addr The address text, `A4:93:40:30:FA:71 P`.
 * @param name Its name, "" or NULL none.
 * @return The entry, -1 when none matches.
 */
int prn_index_best_for(const prn_index_t *x, const char *addr,
                       const char *name);

/**
 * @brief Keep a copy of the index for the frame task.
 * @param x The index; NULL empties the copy.
 */
void prn_index_show(const prn_index_t *x);

/**
 * @brief The copy prn_index_show() kept.
 * @return It; empty before the first.
 */
const prn_index_t *prn_index_now(void);

#ifdef __cplusplus
}
#endif
