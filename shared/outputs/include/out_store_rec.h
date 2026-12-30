/**
 * @file
 * @brief What a record in the IOmcu's output store carries, and how a record an
 *        earlier build wrote is read.
 *
 * firmware/iomcu/src/out_store.c puts the record in flash; this file is the
 * part of it that has no flash in it -- the configuration's layout by
 * record version, and the defaults a field an older record does not carry
 * starts at -- so the host suite holds it.
 *
 * Versions read:
 *
 *   3  the output bindings: OUTPUTS and CHAN_CFG.
 *   4  and the PD mini's wiring, SUPPLY's ENABLE to BAUD (protocol 4.3).
 *   5  and the current monitors' set-up, SENSE's registers 0 to 11
 *      (protocol 4.7).
 *   6  and the phase tap's set-up, TONE's registers 0 to 6 (protocol 4.8).
 *   7  and the programming ports' pin, slew and endpoints, 4 registers for
 *      each of the PROG page's 4 ports (protocol 4.13).  From protocol
 *      4.26 the word before them, spare until then, holds each port's
 *      function (prog_func) with no version change, in version 7 and 8
 *      records alike; 0 is every port's default function (port 0 SERVO
 *      PWM, the others NONE).  An image of 4.13 to 4.25 reads the word as
 *      spare and writes 0 back, and an image older than 4.25 reads no
 *      version 8 record at all and starts with an empty store.  A board
 *      taken to such an image and back has its ports on their default
 *      functions; from 4.25 it keeps their pins, from an older image it
 *      keeps nothing.
 *   8  and the INA3221s' map, SENSE_MAP's registers 0 to 25 and whether
 *      it is in force (protocol 4.25), and 12 per-channel current limits,
 *      0 until a page carries them.  308 bytes: the first version over
 *      one 256-byte flash page.
 *   9  and OUTPUTS_HI and CHAN_CFG_HI, slots 9 to 16 and channels 9 to 16
 *      (protocol 4.41).  436 bytes.  A version 8 or older record reads
 *      with no slot bound past slot 8 and channels 9 to 16 as CHAN_CFG_HI
 *      starts: surfaces at 1000 to 2000us.  An image older than 4.41
 *      does not read a version 9 record: it finds no valid record of the
 *      two-page layout, falls back to a one-page record of version 7 or
 *      older if the sectors still hold one, and starts with an empty store
 *      otherwise.
 *
 * Each version appends to the one before, so a record's configuration is
 * the version before's with fields after it.  A save always writes the
 * newest version.
 *
 * Slots.  Versions 8 and 9 are written into slots of two flash pages
 * (OUT_STORE_SLOT_BYTES, 512 bytes): 8 a 4KiB sector, 16 in the store.
 * Versions 3 to 7 lie in slots of one page (OUT_STORE_SLOT_BYTES_V7), 16
 * a sector, and are read from that layout while the store holds no
 * record of version 8 or 9.
 *
 * The record.  A header -- magic, the count of 0 bits from the checksum
 * on and its complement, a CRC-16 from the version on, the version and
 * the sequence number -- then the configuration, out_store_cfg_size()
 * bytes.  out_store_rec_check() takes a record only when the zero count
 * holds (out_store_intact()) and the checksum agrees, so a program or an
 * erase cut off part way, in either page, reads as no record.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_sense.h"
#include "link_pages_sense_map.h"
#include "link_pages_supply.h"
#include "link_pages_tone.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Record versions. A save writes OUT_STORE_VERSION; the older ones are
 *        read from records an earlier build wrote.
 */
#define OUT_STORE_VERSION    9u
#define OUT_STORE_VERSION_V8 8u   /**< version 8, two-page slots */
#define OUT_STORE_VERSION_V7 7u   /**< version 7, one-page slots */
#define OUT_STORE_VERSION_V6 6u   /**< version 6, one-page slots */
#define OUT_STORE_VERSION_V5 5u   /**< version 5, one-page slots */
#define OUT_STORE_VERSION_V4 4u   /**< version 4, one-page slots */
#define OUT_STORE_VERSION_V3 3u   /**< version 3, one-page slots */

/** @brief out_store_t::order of a record whose port numbers follow the
 *         rbmod carrier's J1, port n on position 5 - n. */
#define OUT_STORE_ORDER_POSITIONS 1u
/** @brief out_store_t::order of a record of a V1 carrier: J1 as V1 wires it
 *         (link 4.61).  An image before 4.61 takes it for a
 *         record of the order before 4.48. */
#define OUT_STORE_ORDER_V1 2u

/**
 * @brief What is kept: the two pages that describe the outputs; the PD mini's
 *        wiring -- SUPPLY's ENABLE to BAUD -- so a module left on can be
 *        switched off after a restart before any panel has written the page;
 *        and the current monitors' set-up; and the phase tap's set-up; and
 *        where the programming ports are and how their pulse is shaped.
 *
 * The supply's command is not kept.
 */
typedef struct {
    uint16_t slots[LINK_OS_COUNT];      /**< the OUTPUTS page (version 3) */
    uint16_t chan_cfg[LINK_CC_COUNT];   /**< the CHAN_CFG page (version 3) */
    uint16_t supply[LINK_SP_OUTPUT];    /**< SUPPLY ENABLE to BAUD, version 4 */
    uint16_t sense[LINK_SN_CONFIG_COUNT];  /**< SENSE 0 to 11 (version 5) */
    uint16_t tone[LINK_TN_CONFIG_COUNT];   /**< TONE 0 to 6 (version 6) */
    /** @brief Each port's function (protocol 4.26): bits 4n to 4n + 3 hold 1 +
     *        port n's FUNC, 0 none stored (prog_port_kept_func()).
     *
     * 0 in a record of version 6, of an image older than 4.26, or written by
     * one.  Makes the set a whole number of 32-bit words.
     */
    uint16_t prog_func;
    uint16_t prog[LINK_PG_PORTS_MAX * 4u]; /**< prog_port_kept() */
    uint16_t sense_map[LINK_SM_KEPT];  /**< sense_map_kept()              */
    uint16_t sense_map_set;            /**< 1: the map is in force        */
    uint16_t sense_limit[LINK_SM_CHANNELS]; /**< mA, 0 = none (4.27)      */
    /** @brief OUT_STORE_ORDER_POSITIONS when the record numbers the rbmod
     *         carrier's programming ports in J1's position order (link
     *         4.48, rbmod_order.h) on V2, OUT_STORE_ORDER_V1 on V1; 0 in a record of an older image.  Makes
     *         the set a whole number of 32-bit words again. */
    uint16_t order;
    uint16_t slots_hi[LINK_OS_COUNT];    /**< OUTPUTS_HI (version 9)       */
    uint16_t chan_cfg_hi[LINK_CC_COUNT]; /**< CHAN_CFG_HI (version 9)      */
} out_store_t;

/** @brief The slot a record of version 8 or 9 is written into, and the
 *  one-page slot of versions 3 to 7. */
#define OUT_STORE_SLOT_BYTES    512u
#define OUT_STORE_SLOT_BYTES_V7 256u   /**< the one-page slot of versions 3 to 7 */

/** @brief Magic at the start of a record: "rcbo" in ASCII. */
#define OUT_STORE_MAGIC 0x7263626FuL

/** @brief A record's head; the configuration follows it with no padding. */
typedef struct {
    uint32_t magic;           /**< OUT_STORE_MAGIC */
    uint32_t zeros;           /**< 0 bits from crc onwards, as written */
    uint32_t zeros_inv;       /**< ~zeros; no partial write keeps the pair */
    uint16_t crc;             /**< over every byte from version onwards */
    uint16_t version;         /**< an OUT_STORE_VERSION value */
    uint32_t seq;             /**< the save's sequence number */
} out_store_hdr_t;

/** @brief A record as the newest version writes it. */
typedef struct {
    out_store_hdr_t hdr;   /**< the head */
    out_store_t     cfg;   /**< the configuration */
} out_store_record_t;

/**
 * @brief How many bytes of configuration a record of @p version carries, from
 *        the start of an out_store_t: 128 for version 3, 136 for 4, 160 for 5,
 *        176 for 6 (two of them the word prog_func), 208 for 7, 288 for 8,
 *        416 for 9.  0 for a version this build does not read.
 *
 * @param version Record version, one of the OUT_STORE_VERSION values.
 * @return Configuration size in bytes, or 0 for a version not read.
 */
size_t out_store_cfg_size(uint16_t version);

/**
 * @brief A whole record of @p version, head and configuration: 436 bytes for
 *        version 9, 308 for 8, 228 for 7.  0 for a version not read.
 *
 * @param version Record version, one of the OUT_STORE_VERSION values.
 * @return Record size in bytes, the head plus out_store_cfg_size(), or 0 for
 *         a version not read.
 */
size_t out_store_rec_size(uint16_t version);

/**
 * @brief A record of @p version for @p cfg and @p seq into the @p slot bytes at
 * @p rec: the record, then 0xFF to the slot's end, as an erased slot
 * reads, so a program of the whole slot changes nothing past the record.
 * A save writes OUT_STORE_VERSION; an older version is what an earlier
 * build wrote.  False, and nothing written, for a version not read or a
 * record longer than @p slot.
 *
 * @param rec Receives the record and the 0xFF fill, @p slot bytes.
 * @param slot Size of the slot in bytes.
 * @param version Record version, one of the OUT_STORE_VERSION values.
 * @param seq Sequence number stored in the head.
 * @param cfg The configuration to store, out_store_cfg_size() bytes of it.
 * @return true when the record is written, false when @p rec or @p cfg is
 *         NULL, the version is not read, or the record is longer than @p slot.
 */
bool out_store_rec_build(uint8_t *rec, size_t slot, uint16_t version,
                         uint32_t seq, const out_store_t *cfg);

/**
 * @brief Whether the @p avail bytes at @p rec start with a whole record of a
 *        version this build reads, from @p min_version to @p max_version:
 *        magic, version, zero count and checksum.
 *
 * On true, its version and sequence number.  A record longer than @p avail is
 * no record.  The two-page layout takes versions 8 and 9 alone: a version 7
 * record that happens to start a two-page slot is the layout before's, read
 * with the rest of its slots.
 *
 * @param rec The bytes to check.
 * @param avail Number of bytes at @p rec.
 * @param min_version Lowest record version accepted.
 * @param max_version Highest record version accepted.
 * @param version Receives the record's version on true. May be NULL.
 * @param seq Receives the record's sequence number on true. May be NULL.
 * @return true when the record is whole and in range, false otherwise,
 *         including when @p rec is NULL or @p avail is below the head size.
 */
bool out_store_rec_check(const uint8_t *rec, size_t avail,
                         uint16_t min_version, uint16_t max_version,
                         uint16_t *version, uint32_t *seq);

/**
 * @brief The configuration of a board that has stored nothing: no slot, the
 *        chan_cfg page zero, chan_cfg_hi at CHAN_CFG_HI's defaults (surfaces,
 *        1000 to 2000us), and each interface as its page starts -- the
 *        supply disabled at 19200 baud, both current monitors off at their
 *        defaults, the phase tap off at its defaults, programming port 0 on
 *        PROG_PORT_DEFAULT_PIN and the other ports without a pin.
 *
 * @param out Receives the configuration. NULL is ignored.
 */
void out_store_cfg_defaults(out_store_t *out);

/**
 * @brief A record's configuration, as @p version wrote it at @p cfg
 *        (out_store_cfg_size() bytes), into @p out at the newest layout.
 *
 * A record older than version 9 is of a link with channels 1 to 8: a slot
 * in it whose RANGE reaches past channel 8 gets driver 0, because its
 * channels meant that image's bench throttle, programming ports or no page's
 * channel, and here are channels 9 to 16 or this image's throttle and ports.
 *
 * What the version does not carry starts as its page does: no slot past slot
 * 8 and channels 9 to 16 at CHAN_CFG_HI's defaults, the supply disabled
 * at the module's 19200 baud, both current monitors off at their defaults
 * (sense_page_defaults()), the phase tap off at its defaults
 * (tone_page_defaults()), programming port 0 on PROG_PORT_DEFAULT_PIN and the
 * other ports without a pin (prog_port_defaults()).
 *
 * False for a version this build does not read, and @p out is untouched.
 *
 * @param version Record version the configuration was written with.
 * @param cfg The configuration, out_store_cfg_size() bytes. Not NULL.
 * @param out Receives the configuration in the newest layout. Not NULL.
 * @return true when read, false for a version not read or a NULL pointer.
 */
bool out_store_cfg_read(uint16_t version, const void *cfg, out_store_t *out);

#ifdef __cplusplus
}
#endif
