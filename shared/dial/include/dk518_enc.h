/**
 * @file
 * @brief The Guition JC3636K518C's encoder, pure: the edges of its two
 *        lines in, detents out.
 *
 * Both lines idle high on their pull-ups, and each belongs to one
 * direction: a detent clockwise pulls GPIO8 low and lets it rise again, a
 * detent anticlockwise GPIO7; the other line stays high.  They are no
 * quadrature pair.  Measured at one detent a second: a line is low for more
 * than 30ms and bounces at its fall, up to 9 edges within 6ms.
 *
 * Each line is debounced alone: it takes a level that lasted
 * DK518_QUIET_US without an edge.  One detent counts when a line goes low
 * that way, so it is felt while the knob is still in it; the rise counts
 * nothing.
 *
 * - A line that stays low counted its one detent.  The other line goes on.
 * - Both lines low at once: each counts its own detent, so the two cancel.
 * - A line that is low at the start counts from its next fall on.
 *
 * The firmware takes an interrupt on every edge, reads both levels and the
 * time, and hands them to dk518_enc_edge(); dk518_enc_poll() counts a fall
 * no edge follows.  A pair is (GPIO8 << 1) | GPIO7, 1 for a high line.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef DK518_ENC_H
#define DK518_ENC_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A line's level counts once it lasted this long without an edge,
 *         us.  Guition's firmware polls the lines at this period. */
#define DK518_QUIET_US 3000u

/** @brief The encoder's lines. */
typedef enum {
    DK518_LINE_CCW = 0, /**< GPIO7, bit 0 of a pair: anticlockwise */
    DK518_LINE_CW,      /**< GPIO8, bit 1 of a pair: clockwise */
    DK518_LINES,        /**< their count */
} dk518_line_t;

/** @brief One line. */
typedef struct {
    bool     raw;    /**< the level after its last edge, true for high */
    bool     level;  /**< the debounced level */
    uint64_t since;  /**< its last edge, us */
    uint32_t count;  /**< its detents */
    uint32_t bounce; /**< levels that ended before DK518_QUIET_US */
} dk518_enc_line_t;

/** @brief The decode. */
typedef struct {
    dk518_enc_line_t line[DK518_LINES]; /**< by dk518_line_t */
} dk518_enc_t;

/**
 * @brief Start at the levels the lines have, every count at 0.
 * @param e    the decode
 * @param pair the levels now; higher bits are ignored
 * @param us   the time, us since the start of the firmware
 */
void dk518_enc_init(dk518_enc_t *e, uint8_t pair, uint64_t us);

/**
 * @brief One edge.
 * @param e    the decode
 * @param pair both levels after it; higher bits are ignored
 * @param us   its time, us
 * @return the detents counted, clockwise positive: -1, 0 or 1
 */
int dk518_enc_edge(dk518_enc_t *e, uint8_t pair, uint64_t us);

/**
 * @brief The time passed: a level that lasted DK518_QUIET_US counts.
 * @param e  the decode
 * @param us the time, us; one before the last edge changes nothing
 * @return the detents counted, clockwise positive: -1, 0 or 1
 */
int dk518_enc_poll(dk518_enc_t *e, uint64_t us);

/**
 * @brief Go on after lost edges: the levels start to last now.
 * @param e    the decode
 * @param pair the levels now
 * @param us   the time, us
 */
void dk518_enc_resync(dk518_enc_t *e, uint8_t pair, uint64_t us);

/**
 * @brief The levels after the last edge.
 * @param e the decode
 * @return the pair, 0 to 3
 */
uint8_t dk518_enc_pair(const dk518_enc_t *e);

#ifdef __cplusplus
}
#endif

#endif /* DK518_ENC_H */
