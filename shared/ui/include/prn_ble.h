/**
 * @file
 * @brief A printer file's Bluetooth LE side: the bleuart profile a parsed
 *        file (prn_spec_t) asks for, and the scan match over a list of
 *        files (prn_match()) as a bleuart match function.
 *
 * The file writes UUIDs in text order, most significant byte first; the
 * profile holds them least significant byte first, as on the air, in its
 * own storage beside the profile.  A 16-bit service goes in the Bluetooth
 * base, which the machine then searches as 16 bits (bleu_uuid16_of()).  A
 * characteristic written as a 128-bit UUID in the Bluetooth base also
 * carries its 16-bit value, so a peer that declares it in 16 bits matches.
 *
 * Roles: `rx` is the STREAM, `cmd` the CMD, `other` a NONE entry.  A `data`
 * characteristic that differs from `cmd` has no profile: the machine writes
 * one characteristic.  A file without `rx` has none either: the machine
 * needs one STREAM.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef PRN_BLE_H
#define PRN_BLE_H

#include <stdbool.h>
#include <stdint.h>

#include "bleuart.h"
#include "prn_spec.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A profile built from a printer file, with the UUIDs it points
 *         at.  It outlives the machine set up with it (bleu_setup()). */
typedef struct {
    bleu_profile_t p;                    /**< the profile */
    uint8_t svc[16];                     /**< the service, LSB first */
    uint8_t chr[BLEU_CHR_MAX][16];       /**< each entry's 128-bit UUID */
} prn_ble_profile_t;

/**
 * @brief Build the profile @p s asks for: its service, `rx` STREAM, `cmd`
 *        CMD and `other` NONE characteristics, its `cccd` rule and its
 *        `conn` parameters, with the connect's scan of BLEU_CONN_SCAN_ITVL
 *        and BLEU_CONN_SCAN_WINDOW.  The profile names no advertising: a
 *        printer's scan lists by prn_ble_match().
 * @param s   The parsed file.
 * @param out Receives the profile; cleared on false.
 * @return false for NULL, no `rx`, a `data` other than `cmd`, or a profile
 *         bleu_profile_valid() refuses.
 */
bool prn_profile_of(const prn_spec_t *s, prn_ble_profile_t *out);

/** @brief An advertisement in the matcher's form (prn_adv_t) with the
 *         UUID bytes it points at. */
typedef struct {
    prn_adv_t a;                              /**< what prn_match() reads */
    /** @brief 16-bit UUIDs, high byte first: the advertised ones and the
     *         16 bits of each base-form 128-bit one. */
    uint8_t u16[(BLEU_ADV_UUID16_MAX + BLEU_ADV_UUID128_MAX) * 2u];
    /** @brief 128-bit UUIDs in text order: the advertised ones and each
     *         16-bit one in the Bluetooth base. */
    uint8_t u128[(BLEU_ADV_UUID16_MAX + BLEU_ADV_UUID128_MAX) * 16u];
} prn_ble_adv_t;

/**
 * @brief One report as prn_match() reads it: the address most significant
 *        byte first, the name when the report named one, the UUIDs in text
 *        order, each in both its 16-bit and 128-bit form where it has
 *        both.
 * @param addr The advertiser.
 * @param adv  What the report says.
 * @param out  Receives it; its pointers name its own members, so it is not
 *             copied.
 */
void prn_ble_adv_of(const bleu_addr_t *addr, const bleu_adv_t *adv,
                    prn_ble_adv_t *out);

/** @brief The printer files a scan matches against, in the caller's order
 *         of precedence: the first of equal scores wins. */
typedef struct {
    const prn_spec_t *const *spec; /**< the files */
    uint8_t n;                     /**< their count, below BLEU_MATCH_NONE */
} prn_ble_files_t;

/**
 * @brief A bleuart match function (bleu_match_fn) over a prn_ble_files_t:
 *        the report's address, name and advertised UUIDs (bleu_adv_t) put
 *        to each file's prn_match(); the device is listed as the file with
 *        the highest score.
 * @param ctx  The prn_ble_files_t.
 * @param addr The advertiser.
 * @param adv  What the report says.
 * @param out  Receives the file's index and its score.
 * @return true when a file matches.
 */
bool prn_ble_match(void *ctx, const bleu_addr_t *addr, const bleu_adv_t *adv,
                   bleu_match_t *out);

#ifdef __cplusplus
}
#endif

#endif /* PRN_BLE_H */
