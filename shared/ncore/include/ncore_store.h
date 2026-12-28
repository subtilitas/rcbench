/**
 * @file
 * @brief The node core's settings records: where each value lives (NVS
 *        namespace and key), its kind and size, and the checks every load
 *        and save makes before the backend sees it.  Pure C, under the
 *        host suite (test_ncore_store); the NVS (non-volatile storage)
 *        backend is firmware/nodecore's nc_nvs.c.
 *
 * A node keeps a table of its records (the power role's name, shunt and
 * screen in node_set.c; the Dial's bound panel).  ncore_load() and
 * ncore_save() refuse a buffer of the wrong size and a text without its
 * NUL, so a backend reads and writes only what the record allows.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longest NVS namespace or key, characters (NVS_KEY_NAME_MAX_SIZE - 1). */
#define NCORE_KEY_MAX 15u

/** @brief A record's kind. */
typedef enum {
    NCORE_REC_U8 = 0,  /**< one byte */
    NCORE_REC_U16,     /**< two bytes, the CPU's order */
    NCORE_REC_STR,     /**< a text of at most size characters and its NUL */
    NCORE_REC_BLOB,    /**< exactly size bytes */
} ncore_rec_kind_t;

/** @brief Where a value lives and what it is. */
typedef struct {
    const char       *ns;    /**< the NVS namespace, 1 to NCORE_KEY_MAX characters */
    const char       *key;   /**< the key, 1 to NCORE_KEY_MAX characters */
    ncore_rec_kind_t  kind;  /**< NCORE_REC_* */
    uint16_t          size;  /**< STR: the most characters; BLOB: the bytes; else unused */
} ncore_rec_t;

/** @brief What a read found. */
typedef enum {
    NCORE_READ_ERROR = 0,  /**< the read failed: a value may be stored */
    NCORE_READ_OK,         /**< a value */
    NCORE_READ_NONE,       /**< none is stored under this record */
} ncore_read_t;

/** @brief A backend: the store a record is read from and written to. */
typedef struct {
    /** @brief Read a record.  @param ctx ctx.  @param r The record.
     *  @param buf Receives it.  @param n The buffer's size, checked.
     *  @return NCORE_READ_*. */
    ncore_read_t (*get)(void *ctx, const ncore_rec_t *r, void *buf, size_t n);
    /** @brief Write a record and commit it.  @param ctx ctx.  @param r The
     *  record.  @param buf The value.  @param n Its size, checked.
     *  @return false when the write failed. */
    bool (*set)(void *ctx, const ncore_rec_t *r, const void *buf, size_t n);
    /** @brief Remove a record.  @param ctx ctx.  @param r The record.
     *  @return false when the erase failed; true when none was stored. */
    bool (*erase)(void *ctx, const ncore_rec_t *r);
    void *ctx;  /**< passed unchanged */
} ncore_store_t;

/**
 * @brief Whether a record is well formed: a namespace and a key of 1 to
 *        NCORE_KEY_MAX characters, a known kind, and a size for STR and
 *        BLOB.
 * @param r the record; NULL is not
 * @return true when a record is well formed
 */
bool ncore_rec_ok(const ncore_rec_t *r);

/**
 * @brief Whether a buffer fits a record: 1 byte for U8, 2 for U16, size
 *        for BLOB, and for STR more than 0 and at most size + 1 bytes.
 * @param r the record
 * @param n the buffer's size
 * @return true when a buffer fits a record
 */
bool ncore_rec_fits(const ncore_rec_t *r, size_t n);

/**
 * @brief Read a record through a backend, and tell a record never stored from
 *        one that cannot be read: for a setting whose value by default is not
 *        the safe one.  A text that comes back without a NUL in the buffer is
 *        an error and the buffer emptied.
 * @param s   the backend
 * @param r   the record
 * @param buf receives the value with NCORE_READ_OK
 * @param n   the buffer's size (ncore_rec_fits())
 * @return NCORE_READ_*; NCORE_READ_ERROR as well for a wrong size or no backend
 */
ncore_read_t ncore_lookup(const ncore_store_t *s, const ncore_rec_t *r,
                          void *buf, size_t n);

/**
 * @brief Read a record through a backend.  A text that comes back without
 *        a NUL in the buffer is refused and the buffer emptied.
 * @param s   the backend
 * @param r   the record
 * @param buf receives the value
 * @param n   the buffer's size (ncore_rec_fits())
 * @return true when a value was read; false for none stored and for a failed
 *         read alike (ncore_lookup() tells them apart)
 */
bool ncore_load(const ncore_store_t *s, const ncore_rec_t *r, void *buf,
                size_t n);

/**
 * @brief Write a record through a backend.  A text is written as its
 *        characters and NUL; one longer than the record's size is refused.
 * @param s   the backend
 * @param r   the record
 * @param buf the value
 * @param n   its size (ncore_rec_fits()); for STR the buffer's size, the
 *            text ends at its NUL
 * @return true when the backend wrote it
 */
bool ncore_save(const ncore_store_t *s, const ncore_rec_t *r, const void *buf,
                size_t n);

/**
 * @brief Remove a record through a backend.
 * @param s the backend
 * @param r the record
 * @return true when it is gone
 */
bool ncore_erase(const ncore_store_t *s, const ncore_rec_t *r);

/* A record with a mark, for a setting whose default is not the safe value.
 * NVS drops an entry whose checksum fails and answers that none is stored, so
 * a damaged record alone cannot be told from one never written.  The mark, a
 * U8 record in a namespace of its own, says that a value was stored: a lost
 * value, or a lost namespace of the value, leaves it.  With both lost, by an
 * erase of all of NVS or of the flash page that holds the two, the read is
 * NCORE_READ_NONE. */

/**
 * @brief Read a record that has a mark.  A value without a mark, stored before
 *        there was one or by a write the power cut short, is valid and gets
 *        its mark.
 * @param s    the backend
 * @param r    the record
 * @param mark its mark: U8, in another namespace than @p r
 * @param buf  receives the value with NCORE_READ_OK
 * @param n    the buffer's size (ncore_rec_fits())
 * @return NCORE_READ_NONE only without a value and without a mark; NCORE_READ_ERROR
 *         for a mark without its value
 */
ncore_read_t ncore_kept_lookup(const ncore_store_t *s, const ncore_rec_t *r,
                               const ncore_rec_t *mark, void *buf, size_t n);

/**
 * @brief Write a record that has a mark: the value, then the mark.  Between
 *        the two the value stands, which reads as valid.
 * @param s    the backend
 * @param r    the record
 * @param mark its mark
 * @param buf  the value
 * @param n    its size
 * @return true when both are stored
 */
bool ncore_kept_save(const ncore_store_t *s, const ncore_rec_t *r,
                     const ncore_rec_t *mark, const void *buf, size_t n);

/**
 * @brief Remove a record that has a mark: the mark, then the value.  Between
 *        the two the value still stands; a mark that stays keeps the value.
 * @param s    the backend
 * @param r    the record
 * @param mark its mark
 * @return true when both are gone
 */
bool ncore_kept_erase(const ncore_store_t *s, const ncore_rec_t *r,
                      const ncore_rec_t *mark);

/** @brief The waits between the tries of a change the store did not take, ms:
 *         the first, then twice the one before, up to the last.  The longest
 *         gives 24 tries a day, 8,760 a year, of 126 entries a page: 70 page
 *         erases a year of the flash's 100,000 for a one-entry record. @{ */
#define NCORE_AGAIN_MS     10000u    /**< after the change */
#define NCORE_AGAIN_MAX_MS 3600000u  /**< at most */
/** @} */

/** @brief When a change that the store did not take is tried again. */
typedef struct {
    uint32_t wait_ms; /**< the wait under way */
    uint32_t from_ms; /**< since when */
} ncore_again_t;

/**
 * @brief The first try was made: the first wait starts.
 * @param a      the waits
 * @param now_ms the clock, ms
 */
void ncore_again_start(ncore_again_t *a, uint32_t now_ms);

/**
 * @brief Whether the wait is over: the change is tried now, and the next wait,
 *        twice as long, starts.
 * @param a      the waits
 * @param now_ms the clock, ms
 * @return true when the wait is over
 */
bool ncore_again_due(ncore_again_t *a, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
