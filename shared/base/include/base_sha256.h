/**
 * @file
 * @brief SHA-256 (Secure Hash Algorithm, 256-bit digest), as FIPS (Federal
 * Information Processing Standard) 180-4 section 6.2 states it.
 *
 * The IOmcu's update checks an image with it at both ends: the panel over the
 * image it sends, the IOmcu over what it wrote to flash.  The panel checks its
 * own image, a device's image and a printer files bundle with it, and it
 * hashes an image before the release signature is verified.  One
 * routine, so every end and the host suite compute the same function and the
 * suite holds it to the standard's test vectors.
 *
 * Fed in pieces of any length; the state is 108 bytes and no allocation.
 * Portable C, no hardware unit used on either chip.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_BASE_SHA256_H
#define RCBENCH_BASE_SHA256_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes in a digest. */
#define BASE_SHA256_BYTES 32u

/**
 * @brief The state of a SHA-256 computation in progress.
 */
typedef struct {
    uint32_t h[8];       /**< the running hash value H(i)                */
    uint64_t length;     /**< bytes fed so far                            */
    uint8_t  block[64];  /**< the message block being filled              */
} base_sha256_t;

/**
 * @brief Start a computation: set the initial hash value and clear the state.
 *
 * @param s The state to set up. NULL does nothing.
 */
void base_sha256_init(base_sha256_t *s);

/**
 * @brief Fold @p len bytes in.  @p data may be NULL when @p len is 0.
 *
 * @param s The state, from base_sha256_init().
 * @param data The bytes to fold in; may be NULL when len is 0.
 * @param len Number of bytes in data.
 */
void base_sha256_update(base_sha256_t *s, const void *data, size_t len);

/**
 * @brief Pad, finish and write the 32-byte digest.  @p s is spent afterwards.
 *
 * @param s The state, from base_sha256_init() and base_sha256_update().
 * @param out Receives the 32-byte digest.
 */
void base_sha256_final(base_sha256_t *s, uint8_t out[BASE_SHA256_BYTES]);

/**
 * @brief The digest of @p len bytes in one call.
 *
 * @param data The bytes to digest; may be NULL when len is 0.
 * @param len Number of bytes in data.
 * @param out Receives the 32-byte digest.
 */
void base_sha256(const void *data, size_t len, uint8_t out[BASE_SHA256_BYTES]);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_BASE_SHA256_H */
