/**
 * @file wa_zip.h
 * @brief The whole card as one ZIP archive, written as it is sent.
 *
 * Stored, not compressed (method 0): deflate would cost the panel's cores
 * and time, and log files are what the card mostly holds.  No temporary
 * file and no copy of the archive: each file is read off the card once,
 * a piece at a time, and its CRC-32 (cyclic redundancy check) is taken on
 * the way and written after it in a data descriptor (general purpose bit 3).
 * Names are UTF-8 (bit 11), paths relative to the card's root, a folder an
 * entry of its own ending in "/", times the files' own as DOS (Disk
 * Operating System) date and time, 1980-01-01 00:00:00 for anything older.
 *
 * Three walks of the card (wa_walk.h), after wa_zip_plan() has counted its
 * entries.  The first, in wa_zip_begin(), adds up the archive's length,
 * which is known before a byte is read because stored sizes are the files'
 * sizes: the response announces it, and the browser shows progress.  It
 * keeps each entry's size, time, name length and a hash of its path in a
 * slot, 24 bytes an entry.  The second sends the entries, the third the
 * central directory; both take each entry's size and time from its slot,
 * and the third the CRC the second kept there.
 *
 * A file that grows after the first walk is sent at the size the first
 * walk found, its first bytes as they are when the second walk reads them:
 * a file only added to, as a log is, is sent as it was when the download
 * started.  An entry whose name length or path hash is not the next
 * slot's, a file or folder added after the first walk, is left out of both
 * later walks.  A walk can meet one anywhere, since a folder lists its
 * entries in the card's own order.
 *
 * ZIP64 where the format runs out: an entry of 0xFFFFFFFF bytes or more, a
 * local header at or past that offset, 0xFFFF entries or more, and a central
 * directory that large or that far in.  The value itself is the format's
 * "see ZIP64" mark, so it counts as past the limit.
 *
 * A file's bytes are read into the archive's read buffer when it has one
 * (wa_zip_set_read()): each read asks for the buffer's size at an offset of
 * the file that is a multiple of it, so a card read is whole sectors into
 * the caller's aligned buffer, one transfer, and the headers between the
 * files never shift the file's reads off its sectors.  Without one, a read
 * asks for what the caller's piece has room for.
 *
 * A read error, a card pulled, a file that shrank, and an entry removed or
 * renamed after the first walk end the archive as failed; the response is
 * cut off after the bytes made up to the failure, and the browser reports
 * the download failed.
 *
 * Pure C, no ESP-IDF (Espressif Internet-of-Things Development Framework).
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_WA_ZIP_H
#define RCBENCH_WA_ZIP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "wa_walk.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The 32-bit field's mark for "see ZIP64"; a value this large or larger needs ZIP64. */
#define WA_ZIP_MAX32 0xFFFFFFFFu
#define WA_ZIP_MAX16 0xFFFFu  /**< the same for a 16-bit field */

/**
 * @brief CRC-32 as ZIP takes it, continued from @p crc (0 to start).
 *
 * @param crc The CRC so far, 0 to start.
 * @param data The bytes.
 * @param n The count.
 * @return The CRC after the bytes.
 */
uint32_t wa_crc32(uint32_t crc, const void *data, size_t n);

/**
 * @brief @p t seconds since 1970 as DOS time and date; before 1980 is
 *        1980-01-01 00:00:00, after 2107 is 2107-12-31 23:59:58.
 *
 * @param t Seconds since 1970-01-01 00:00:00.
 * @param time Receives the DOS time.
 * @param date Receives the DOS date.
 */
void wa_dos_time(int64_t t, uint16_t *time, uint16_t *date);

/* -------------------------------------------------- the pieces, by size */

/**
 * @brief Whether an entry of @p size bytes needs ZIP64 in its own headers.
 *
 * @param size The entry's size, in bytes.
 * @return true when it does.
 */
bool wa_zip_entry64(uint64_t size);
/**
 * @brief Whether the end of an archive needs the ZIP64 records.
 *
 * @param entries The entries.
 * @param cd_bytes The central directory's size, in bytes.
 * @param cd_offset The central directory's offset, in bytes.
 * @return true when it does.
 */
bool wa_zip_end64(uint64_t entries, uint64_t cd_bytes, uint64_t cd_offset);

/**
 * @brief The bytes of a local header.
 *
 * @param name_len The entry's name length, in bytes (a folder's with its "/").
 * @param size The entry's size, in bytes.
 * @return The size, in bytes.
 */
uint32_t wa_zip_local_bytes(size_t name_len, uint64_t size);
/**
 * @brief The bytes of a data descriptor.
 *
 * @param size The entry's size, in bytes.
 * @return The size, in bytes.
 */
uint32_t wa_zip_desc_bytes(uint64_t size);
/**
 * @brief The bytes of a central directory header.
 *
 * @param name_len The entry's name length, in bytes (a folder's with its "/").
 * @param size The entry's size, in bytes.
 * @param offset The offset of the entry's local header, in bytes.
 * @return The size, in bytes.
 */
uint32_t wa_zip_central_bytes(size_t name_len, uint64_t size,
                              uint64_t offset);
/**
 * @brief The bytes of the end records.
 *
 * @param entries The entries.
 * @param cd_bytes The central directory's size, in bytes.
 * @param cd_offset The central directory's offset, in bytes.
 * @return The size, in bytes.
 */
uint32_t wa_zip_end_bytes(uint64_t entries, uint64_t cd_bytes,
                          uint64_t cd_offset);

/**
 * @brief Write a local header into @p out, which holds the size
 *        wa_zip_local_bytes() gives.
 *
 * @param out Receives the header.
 * @param name The entry's name.
 * @param name_len The name's length, in bytes (a folder's with its "/").
 * @param size The entry's size, in bytes.
 * @param mtime The entry's time, seconds since 1970.
 * @param dir The entry is a folder.
 * @return The bytes written.
 */
size_t wa_zip_local(uint8_t *out, const char *name, size_t name_len,
                    uint64_t size, int64_t mtime, bool dir);
/**
 * @brief Write a data descriptor into @p out, which holds the size
 *        wa_zip_desc_bytes() gives.
 *
 * @param out Receives the descriptor.
 * @param crc The CRC-32 of the entry's bytes.
 * @param size The entry's size, in bytes.
 * @return The bytes written.
 */
size_t wa_zip_desc(uint8_t *out, uint32_t crc, uint64_t size);
/**
 * @brief Write a central directory header into @p out, which holds the size
 *        wa_zip_central_bytes() gives.
 *
 * @param out Receives the header.
 * @param name The entry's name.
 * @param name_len The name's length, in bytes (a folder's with its "/").
 * @param size The entry's size, in bytes.
 * @param crc The CRC-32 of the entry's bytes.
 * @param offset The offset of the entry's local header, in bytes.
 * @param mtime The entry's time, seconds since 1970.
 * @param dir The entry is a folder.
 * @return The bytes written.
 */
size_t wa_zip_central(uint8_t *out, const char *name, size_t name_len,
                      uint64_t size, uint32_t crc, uint64_t offset,
                      int64_t mtime, bool dir);
/**
 * @brief Write the end records into @p out, which holds the size
 *        wa_zip_end_bytes() gives.
 *
 * @param out Receives the records.
 * @param entries The entries.
 * @param cd_bytes The central directory's size, in bytes.
 * @param cd_offset The central directory's offset, in bytes.
 * @return The bytes written.
 */
size_t wa_zip_end(uint8_t *out, uint64_t entries, uint64_t cd_bytes,
                  uint64_t cd_offset);

/** @brief Compression method 0: the bytes as they are. */
#define WA_ZIP_STORED   0u
#define WA_ZIP_DEFLATED 8u  /**< compression method 8: raw deflate (RFC 1951) */

/**
 * @brief Write a local header with compression method @p method into @p out,
 *        which holds the size wa_zip_local_bytes() gives.
 *
 * @param out Receives the header.
 * @param name The entry's name.
 * @param name_len The name's length, in bytes.
 * @param size The larger of the entry's two sizes, or a bound on it: it
 *             decides ZIP64 here and must decide it the same way in the
 *             data descriptor.
 * @param mtime The entry's time, seconds since 1970.
 * @param method WA_ZIP_STORED or WA_ZIP_DEFLATED.
 * @return The bytes written.
 */
size_t wa_zip_local_method(uint8_t *out, const char *name, size_t name_len,
                           uint64_t size, int64_t mtime, uint16_t method);
/**
 * @brief Write a data descriptor with a compressed size of its own into
 *        @p out, which holds wa_zip_desc_bytes() of the larger size.
 *
 * @param out Receives the descriptor.
 * @param crc The CRC-32 of the entry's uncompressed bytes.
 * @param csize The entry's compressed size, in bytes.
 * @param usize The entry's uncompressed size, in bytes.
 * @return The bytes written.
 */
size_t wa_zip_desc_sizes(uint8_t *out, uint32_t crc, uint64_t csize,
                         uint64_t usize);
/**
 * @brief Write a central directory header with compression method
 *        @p method and two sizes into @p out, which holds
 *        wa_zip_central_bytes() of the larger size.
 *
 * @param out Receives the header.
 * @param name The entry's name.
 * @param name_len The name's length, in bytes.
 * @param csize The entry's compressed size, in bytes.
 * @param usize The entry's uncompressed size, in bytes.
 * @param crc The CRC-32 of the entry's uncompressed bytes.
 * @param offset The offset of the entry's local header, in bytes.
 * @param mtime The entry's time, seconds since 1970.
 * @param method WA_ZIP_STORED or WA_ZIP_DEFLATED.
 * @return The bytes written.
 */
size_t wa_zip_central_method(uint8_t *out, const char *name, size_t name_len,
                             uint64_t csize, uint64_t usize, uint32_t crc,
                             uint64_t offset, int64_t mtime, uint16_t method);

/** @brief The largest any one piece is. */
#define WA_ZIP_PIECE_MAX (46u + (WA_PATH_MAX + 1u) + 28u + 56u + 20u + 22u)

/* -------------------------------------------------------- the length */

/** @brief An archive's length, an entry at a time. */
typedef struct {
    uint64_t entries;   /**< entries added */
    uint64_t at;        /**< where the next local header goes */
    uint64_t cd;        /**< bytes of central directory       */
} wa_zip_len_t;

/**
 * @brief An archive length with no entry.
 *
 * @param l The length.
 */
void wa_zip_len_init(wa_zip_len_t *l);
/**
 * @brief One entry, its name @p name_len bytes (a folder's with its "/").
 *
 * @param l The length.
 * @param name_len The name's length, in bytes.
 * @param size The entry's size, in bytes.
 */
void wa_zip_len_add(wa_zip_len_t *l, size_t name_len, uint64_t size);
/**
 * @brief The archive's length with what was added.
 *
 * @param l The length.
 * @return The length, in bytes.
 */
uint64_t wa_zip_len_total(const wa_zip_len_t *l);

/* -------------------------------------------------------- the archive */

/** @brief How an archive failed. */
typedef enum {
    WA_ZIP_OK = 0,
    WA_ZIP_NO_CARD,    /**< the card went */
    WA_ZIP_READ,       /**< a read failed, or the card changed under it */
    WA_ZIP_MEMORY,     /**< too few slots for the entries                */
} wa_zip_err_t;

/** @brief What a walk of the card finds: the page's counts. */
typedef struct {
    uint64_t      entries;     /**< files and folders               */
    uint64_t      files;       /**< files                           */
    uint64_t      file_bytes;  /**< the files' sizes added up        */
    uint64_t      bytes;       /**< the archive's length             */
    uint64_t      cd_offset;   /**< where the central directory goes */
    unsigned long left_out;    /**< see wa_walk.h                    */
} wa_zip_plan_t;

/**
 * @brief Walk the card and add up the archive it makes, keeping nothing per
 *        entry: the counts the page shows, and the slots wa_zip_begin()
 *        needs.
 * @param fs  the card
 * @param out the plan, filled
 * @return WA_ZIP_OK with @p out filled, WA_ZIP_NO_CARD or WA_ZIP_READ.
 */
wa_zip_err_t wa_zip_plan(const wa_fs_t *fs, wa_zip_plan_t *out);

/** @brief One entry as the first walk found it, 24 bytes. */
typedef struct {
    uint64_t size;    /**< bytes it is sent with; 0 for a folder          */
    uint32_t crc;     /**< CRC-32 of the bytes sent, kept by the second walk */
    uint32_t path;    /**< FNV-1a hash of its path, a folder's with "/"   */
    uint32_t mtime;   /**< seconds since 1980-01-01, in the DOS range     */
    uint16_t len;     /**< bytes of its name, a folder's with "/"         */
    uint16_t spare;   /**< unused; pads the slot to 24 bytes            */
} wa_zip_slot_t;

/** @brief The panel's read buffer, bytes: 32 sectors of 512 bytes, inside
 *  one cluster of 16KiB or more, so one card transfer a read. */
#define WA_ZIP_READ_BYTES 16384u

/** @brief Slots to allocate beyond the entries wa_zip_plan() counted: entries
 *  added to the card before wa_zip_begin() walks it again. */
#define WA_ZIP_SPARE 16u

/** @brief One archive being sent.  The fields are wa_zip.c's. */
typedef struct {
    const wa_fs_t *fs;        /**< the card                               */
    wa_zip_plan_t  plan;      /**< what the first walk counted            */
    wa_zip_slot_t *slot;      /**< one an entry, in walk order            */
    uint64_t       index;     /**< the entry being sent                   */
    uint64_t       at;        /**< bytes of archive produced              */
    uint64_t       cd_at;     /**< the third walk's local header offset   */
    uint64_t       cd_bytes;  /**< bytes of the central directory sent    */
    int            phase;     /**< the part of the archive being sent     */
    bool           in_file;   /**< a file is open and being sent          */
    void          *file;      /**< the open file                          */
    uint64_t       left;      /**< bytes of the open file still to send   */
    uint64_t       size;      /**< bytes the open file is sent with       */
    uint32_t       file_crc;  /**< CRC-32 of the open file's bytes read   */
    uint8_t       *rbuf;      /**< the read buffer, or NULL               */
    uint32_t       rcap;      /**< bytes @c rbuf holds                    */
    uint32_t       roff;      /**< bytes of @c rbuf sent                  */
    uint32_t       rlen;      /**< bytes in @c rbuf                       */
    uint8_t        piece[WA_ZIP_PIECE_MAX]; /**< a header or descriptor */
    size_t         piece_len; /**< bytes in @c piece                      */
    size_t         piece_off; /**< bytes of @c piece sent                 */
    wa_zip_err_t   err;       /**< the failure the archive ended with     */
    wa_walk_t      walk;      /**< the walk of the card under way         */
} wa_zip_t;

/**
 * @brief Begin the archive: the first walk, which fills @p z->plan and a
 *        slot for each entry.  Nothing is sent; the response announces
 *        @p z->plan.bytes.
 * @param z     the archive
 * @param fs    the card
 * @param slot  @p slots slots, or NULL for none
 * @param slots how many @p slot holds
 * @return WA_ZIP_OK; WA_ZIP_MEMORY when the card has more entries than
 *         @p slots; WA_ZIP_NO_CARD or WA_ZIP_READ when the walk fails.  On
 *         anything but WA_ZIP_OK nothing is left open and wa_zip_next()
 *         returns -1.
 */
wa_zip_err_t wa_zip_begin(wa_zip_t *z, const wa_fs_t *fs, wa_zip_slot_t *slot,
                          uint64_t slots);

/**
 * @brief Read the files through @p buf, @p cap bytes a read, each at an
 *        offset of the file that is a multiple of @p cap.  After
 *        wa_zip_begin() and before the first wa_zip_next().
 * @param z    the archive
 * @param buf  the buffer, aligned as the card's transfers want it; NULL
 *             for none
 * @param cap  bytes @p buf holds; 0 for none
 */
void wa_zip_set_read(wa_zip_t *z, uint8_t *buf, uint32_t cap);

/**
 * @brief A failure's name for the log: "no card", "card read failed" or
 *        "no memory"; "done" for WA_ZIP_OK.
 * @param e  the failure
 * @return a constant string; "?" outside the enum
 */
const char *wa_zip_err_name(wa_zip_err_t e);

/**
 * @brief The next bytes of the archive.
 * @param z   the archive
 * @param buf where they go
 * @param cap how many @p buf holds
 * @return How many, 0 when the archive is whole, -1 when it failed
 *         (wa_zip_t.err).  A failure part way through @p buf returns the
 *         bytes before it first, and -1 on the next call.  The bytes add
 *         up to plan.bytes exactly, or the archive fails.
 */
int32_t wa_zip_next(wa_zip_t *z, uint8_t *buf, uint32_t cap);

/**
 * @brief Close what is open; for an archive given up part way.
 *
 * @param z The archive.
 */
void wa_zip_end_early(wa_zip_t *z);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_WA_ZIP_H */
