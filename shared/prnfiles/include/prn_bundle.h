/**
 * @file prn_bundle.h
 * @brief The printer files of a release: the signed bundle
 *        `rcbench-printers-vX.Y.Z.txt`, read strictly, and the card files
 *        it writes.
 *
 * A release carries every file of protocols/printers/ in one text asset,
 * written by `tools/printer_files.py --bundle` and signed as the images
 * are (tools/sign_images.sh).  Its form:
 *
 *     rcbench printers, bundle 1, release v0.24.0
 *     file supvan-t50m-pro 1 4089 <SHA-256 of the file, 64 hex digits>
 *     begin supvan-t50m-pro
 *     <the file's bytes>
 *     end-file
 *     end-bundle
 *
 * One `file` line per file, 1 to PRNB_FILES_MAX of them, then one
 * `begin <id>` block per file in the same order.  A block holds exactly
 * the `file` line's count of bytes, ending in a line end, then the line
 * `end-file`.  Every line of the bundle's own ends in LF (line feed) alone.
 * Nothing follows `end-bundle`.
 *
 * prnb_take() is the whole job after the download: the signature verdict
 * first, then prnb_read(), then prnb_apply().  A bundle without a
 * signature that verifies under the release key writes nothing, whatever
 * RCBENCH_SIGN_ENFORCE says.  A bundle that breaks one rule writes
 * nothing either: every file passes prn_parse() before the first write.
 *
 * prnb_apply() writes a bundle file to the card as `<id>.prn`, through
 * `<id>.NEW` and renames (the old file kept as `<id>.OLD` until the new
 * one has its name), only when the card holds no file of that id or
 * one of a lower `version`.  A card file of the same or a higher version
 * stays, and so does a card file that prn_parse() refuses: it is the
 * operator's, and the driver list names its error.  Files of other ids
 * stay.
 *
 * Pure C: the C standard headers, protocols/prnengine and
 * shared/fwupdate's SHA-256 and signature verdict.  No I/O of its own; the
 * card is the caller's prnb_io_t.  The panel's end is
 * firmware/panel/main/panel_prnfetch.c.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PRN_BUNDLE_H
#define RCBENCH_PRN_BUNDLE_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_image.h"
#include "base_sha256.h"
#include "fw_sig.h"
#include "prn_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The bundle form this reader takes. */
#define PRNB_FORMAT 1u
/** @brief The largest bundle, in bytes: the DEVICE job's slot. */
#define PRNB_BYTES_MAX 65536u
/** @brief Files of one bundle at most: the card folder's count. */
#define PRNB_FILES_MAX 16u
/** @brief The longest line of the bundle's own, before its LF. */
#define PRNB_LINE_MAX 127u
/** @brief Bytes of an asset name, the terminator included: the longest,
 *         "rcbench-printers-v65535.65535.65535-rc255.txt", has 45. */
#define PRNB_NAME_MAX 46u
/** @brief Bytes of a card file name, `<id>.prn` or `<id>.NEW`, the
 *         terminator included. */
#define PRNB_FILE_NAME_MAX (PRN_ID_MAX + 5u)

/** @brief Why a bundle is refused; PRNB_OK is none.  The panel shows the
 *         value as `B01` to `B14`. */
typedef enum {
    PRNB_OK = 0,
    PRNB_E_SIZE,      /**< B01: empty, or over PRNB_BYTES_MAX */
    PRNB_E_HEAD,      /**< B02: the first line is not the bundle header of
                           form PRNB_FORMAT */
    PRNB_E_RELEASE,   /**< B03: the header names another release */
    PRNB_E_INDEX,     /**< B04: a `file` line out of its form: the id, the
                           version 1 to 65535, the bytes 1 to PRN_FILE_MAX,
                           the SHA-256 as 64 lower-case hex digits */
    PRNB_E_COUNT,     /**< B05: no `file` line, or over PRNB_FILES_MAX */
    PRNB_E_TWICE,     /**< B06: an id on two `file` lines */
    PRNB_E_BEGIN,     /**< B07: not `begin` with the next `file` line's id */
    PRNB_E_BLOCK,     /**< B08: a block's bytes run past the bundle, do not
                           end in a line end, or no `end-file` after them */
    PRNB_E_HASH,      /**< B09: a file's SHA-256 differs from its line */
    PRNB_E_FILE,      /**< B10: prn_parse() refuses a file: its code and
                           line in prnb_res_t.perr */
    PRNB_E_VERSION,   /**< B11: the file's `version` differs from its line */
    PRNB_E_END,       /**< B12: no `end-bundle`, or bytes after it */
    PRNB_E_UNSIGNED,  /**< B13: the release has no signature for it */
    PRNB_E_SIG,       /**< B14: its signature does not verify under the
                           release key, or is not a P-256 signature */
    PRNB_E_COUNT_OF   /**< number of values, not a value */
} prnb_err_t;

/** @brief One file of a bundle, as its `file` line names it. */
typedef struct {
    char     id[PRN_ID_MAX + 1u];    /**< the id: `a-z`, `0-9`, `-` */
    uint16_t version;                /**< its `version` */
    uint32_t off;                    /**< its first byte in the bundle */
    uint32_t len;                    /**< its bytes */
    uint8_t  sha[BASE_SHA256_BYTES];   /**< its SHA-256 */
} prnb_file_t;

/** @brief A bundle that prnb_read() took. */
typedef struct {
    fw_version_t release;            /**< the header's release */
    unsigned     n;                  /**< files, 1 to PRNB_FILES_MAX */
    prnb_file_t  f[PRNB_FILES_MAX];  /**< in the bundle's order */
} prnb_t;

/** @brief Why prnb_read() or prnb_take() refused, and where. */
typedef struct {
    prnb_err_t err;   /**< PRNB_OK when taken */
    uint32_t   line;  /**< the bundle's line, from 1; 0 for the whole */
    unsigned   file;  /**< the file it concerns, from 0; PRNB_FILES_MAX for
                           none */
    prn_perr_t perr;  /**< PRNB_E_FILE: prn_parse()'s code and line */
    char       id[PRN_ID_MAX + 1u]; /**< the file's id when its `file` line
                                         was read; empty otherwise */
} prnb_res_t;

/** @brief What the card holds of an id (prnb_io_t.card). */
typedef enum {
    PRNB_CARD_NONE = 0,  /**< no `<id>.prn` */
    PRNB_CARD_VERSION,   /**< a file prn_parse() takes, of that version */
    PRNB_CARD_REFUSED,   /**< a file prn_parse() refuses */
    PRNB_CARD_ERROR,     /**< the card did not answer */
    PRNB_CARD_BACKUP,    /**< no `<id>.prn` and an `<id>.OLD` that could not
                              be read or get its name back: the backup of a
                              cut fetch, never written over */
} prnb_card_t;

/** @brief What prnb_apply() did with one bundle file. */
typedef enum {
    PRNB_ACT_NONE = 0,  /**< not reached */
    PRNB_ACT_WRITTEN,   /**< written: the card had none or a lower version */
    PRNB_ACT_SAME,      /**< kept: the card has the same version */
    PRNB_ACT_NEWER,     /**< kept: the card has a higher version */
    PRNB_ACT_REFUSED,   /**< kept: the card's file is refused by the reader */
    PRNB_ACT_FAILED,    /**< the card refused a read or a write */
    PRNB_ACT_BACKUP,    /**< kept: an `<id>.OLD` stands that could not get
                             its name back (PRNB_CARD_BACKUP); counted as
                             failed */
} prnb_act_t;

/** @brief The card, as the caller reaches it.  Names are bare file names
 *         in the printer folder (CARD_PRINTER_CONF on the panel). */
typedef struct {
    /**
     * @brief What the card holds as `<id>.prn` (prnb_card_version() reads
     *        a file's text).
     * @param ctx     prnb_io_t.ctx
     * @param name    `<id>.prn`
     * @param version takes the file's version for PRNB_CARD_VERSION
     * @return what is there
     */
    prnb_card_t (*card)(void *ctx, const char *name, uint16_t *version);
    /**
     * @brief Write @p n bytes as the file @p name, replacing one there,
     *        flushed to the card before it returns.
     * @return true when every byte is on the card
     */
    bool (*write)(void *ctx, const char *name, const uint8_t *d, size_t n);
    /**
     * @brief Rename @p from to @p to, as FatFs does: it fails while a file
     *        named @p to exists.
     * @return true when @p to holds @p from's bytes
     */
    bool (*rename)(void *ctx, const char *from, const char *to);
    /** @brief Remove @p name; none there is not an error. */
    void (*remove)(void *ctx, const char *name);
    void *ctx;  /**< handed to each function */
} prnb_io_t;

/** @brief What prnb_apply() did. */
typedef struct {
    uint8_t  act[PRNB_FILES_MAX]; /**< prnb_act_t of each bundle file */
    uint16_t card_ver[PRNB_FILES_MAX]; /**< the card's version, for SAME
                                            and NEWER */
    unsigned written;  /**< PRNB_ACT_WRITTEN files */
    unsigned kept;     /**< PRNB_ACT_SAME, NEWER and REFUSED files */
    unsigned failed;   /**< PRNB_ACT_FAILED files */
} prnb_sum_t;

/**
 * @brief Whether every file is on the card in the bundle's version or a
 *        higher one.  A file the reader refuses counts as kept and is not.
 * @param sum what prnb_apply() did
 * @return false with a file refused, failed or behind its backup
 */
bool prnb_sum_good(const prnb_sum_t *sum);

/**
 * @brief The printer folder's claim.  A job takes it whole: the fetch's
 *        card job, or the folder read (its recovery, its walk and its
 *        reads).  Short calls share it: the driver's read and each call of
 *        FILES and the web file manager in the folder.  A whole take
 *        refuses while anyone holds it; a share refuses while a job holds
 *        it whole.  Nothing waits: a refused caller tries again later or
 *        answers busy.
 */
typedef struct {
    atomic_int held; /**< 0 free, -1 taken whole, n > 0 shared n times */
} prnb_claim_t;

/**
 * @brief Take the printer folder whole for one job; never waits.
 * @param c the claim
 * @return false while another job or a share holds it
 */
bool prnb_claim_take(prnb_claim_t *c);

/**
 * @brief Give the printer folder back after prnb_claim_take() answered
 *        true; a second give changes nothing.
 * @param c the claim
 */
void prnb_claim_give(prnb_claim_t *c);

/**
 * @brief Share the printer folder for one short call; never waits.
 * @param c the claim
 * @return false while a job holds it whole
 */
bool prnb_claim_share(prnb_claim_t *c);

/**
 * @brief Give back one share prnb_claim_share() took.
 * @param c the claim
 */
void prnb_claim_unshare(prnb_claim_t *c);

/**
 * @brief Whether a call on @p path concerns the printer folder @p folder:
 *        the folder itself or a place in it, case folded; for a call that
 *        @p moves (rename, remove, a new folder) also a folder above it.
 *        A path has no leading `/`.
 * @param folder the printer folder, e.g. `BENCH/PRINTER/CONF`
 * @param path   the call's path
 * @param moves  the call renames or removes
 * @return true when the call needs a share of the claim
 */
bool prnb_path_in_folder(const char *folder, const char *path, bool moves);

/**
 * @brief Whether the folder read runs now: one is wanted and the folder
 *        is free.  While a fetch holds the folder the read waits whole,
 *        @p want stays set and a later call runs it; never waits.
 * @param want a read is wanted; cleared when this answers true
 * @param c the folder's claim; held by the read when this answers true,
 *        given back with prnb_claim_give() after the read
 * @return true when the read starts now
 */
bool prnb_scan_due(atomic_bool *want, prnb_claim_t *c);

/**
 * @brief The asset name of release @p v's bundle:
 *        `rcbench-printers-vMAJOR.MINOR.PATCH.txt`, or
 *        `rcbench-printers-vMAJOR.MINOR.PATCH-rcN.txt` for a release
 *        candidate.
 * @param v   the release
 * @param out takes the name
 * @param n   bytes of @p out, PRNB_NAME_MAX is enough
 * @return false when it does not fit
 */
bool prnb_asset_name(fw_version_t v, char *out, size_t n);

/**
 * @brief Read a bundle strictly: the header for release @p rel, every
 *        `file` line, every block with its SHA-256, and every file
 *        through prn_parse() as `<id>.prn` with its version held to its
 *        line.
 * @param b       the bundle
 * @param n       its bytes
 * @param rel     the release the panel runs
 * @param scratch a spec for prn_parse(), overwritten
 * @param out     takes the files; n is 0 on a refusal
 * @param res     takes the verdict
 * @return true when every rule holds
 */
bool prnb_read(const uint8_t *b, size_t n, fw_version_t rel,
               prn_spec_t *scratch, prnb_t *out, prnb_res_t *res);

/**
 * @brief Write the files of a bundle that prnb_read() took, by the
 *        version rule above: for each, `<id>.NEW` first, a card file of
 *        the id renamed to `<id>.OLD`, `<id>.NEW` renamed to `<id>.prn`,
 *        then `<id>.OLD` removed.  A failed step renames `<id>.OLD` back,
 *        removes `<id>.NEW` and leaves `<id>.prn` as it was; the next files
 *        are still tried.
 * @param b   the bundle prnb_read() took
 * @param bl  its files
 * @param io  the card
 * @param sum takes what was done
 */
void prnb_apply(const uint8_t *b, const prnb_t *bl, const prnb_io_t *io,
                prnb_sum_t *sum);

/**
 * @brief What the card holds of @p id after a cut is undone: with no
 *        `<id>.prn` and an `<id>.OLD` there, `<id>.OLD` takes its name
 *        back (a cut between the move aside and the new file's rename);
 *        an `<id>.NEW` is removed.  prnb_apply() calls it for each file;
 *        the card index scan calls it for each `<id>.OLD` it finds.
 * @param id      the id
 * @param io      the card
 * @param version takes the version for PRNB_CARD_VERSION
 * @return what the card holds as `<id>.prn` then; PRNB_CARD_BACKUP when
 *         an `<id>.OLD` stands that could not be read or renamed
 */
prnb_card_t prnb_recover(const char *id, const prnb_io_t *io,
                         uint16_t *version);

/**
 * @brief The id of a card file `<id>.OLD`, the name a replacement gives
 *        the old file until the new one has its name.
 * @param name the file's name; the suffix is matched in any case, as the
 *             card's walk folds it
 * @param id   takes the id
 * @param n    bytes of @p id, PRN_ID_MAX + 1 is enough
 * @return false for another suffix or a name that is no id
 */
bool prnb_old_id(const char *name, char *id, size_t n);

/**
 * @brief The job after the download: the signature verdict @p sig (only
 *        FW_SIG_OK passes), prnb_read(), then prnb_apply().  On a refusal
 *        no prnb_io_t function is called.
 * @param b       the bundle
 * @param n       its bytes
 * @param rel     the release the panel runs
 * @param sig     the release key's verdict on its `.sig`
 * @param scratch a spec for prn_parse(), overwritten
 * @param io      the card
 * @param bl      takes the files
 * @param res     takes the verdict
 * @param sum     takes what was written; zero on a refusal
 * @return true when the bundle was taken and applied
 */
bool prnb_take(const uint8_t *b, size_t n, fw_version_t rel, fw_sig_t sig,
               prn_spec_t *scratch, const prnb_io_t *io, prnb_t *bl,
               prnb_res_t *res, prnb_sum_t *sum);

/**
 * @brief What a card file's text says of its version: prn_parse() of
 *        @p n bytes as @p name.
 * @param txt     the text
 * @param n       its bytes
 * @param name    the file's name, `<id>.prn`
 * @param scratch a spec for prn_parse(), overwritten
 * @param version takes the version for PRNB_CARD_VERSION
 * @return PRNB_CARD_VERSION or PRNB_CARD_REFUSED
 */
prnb_card_t prnb_card_version(const char *txt, size_t n, const char *name,
                              prn_spec_t *scratch, uint16_t *version);

/**
 * @brief The card file names of an id.
 * @param id  the id
 * @param ext ".prn" or ".NEW"
 * @param out takes the name
 * @param n   bytes of @p out, PRNB_FILE_NAME_MAX is enough
 * @return false when it does not fit
 */
bool prnb_file_name(const char *id, const char *ext, char *out, size_t n);

/**
 * @brief The code a refusal shows: `B01` to `B14`.
 * @param e   the refusal
 * @param out takes the code, 4 bytes at least
 */
void prnb_err_code(prnb_err_t e, char out[4]);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PRN_BUNDLE_H */
