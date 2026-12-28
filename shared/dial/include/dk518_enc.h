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
 * Each line is decoded alone.  The first fall after the line was high for
 * DK518_HIGH_US without an edge opens a detent.  It counts, once, when the
 * line was low for DK518_LOW_US in total since, its bounce left out, so it
 * is felt as it happens; it is dropped when the line was high for
 * DK518_HIGH_US again before that.  So a spike counts nothing, however
 * many come.  After a count every fall counts nothing until the line was
 * high that long again, and how long it stays low does not matter.
 *
 * - A line that stays low counted its one detent.  The other line goes on.
 * - Both lines low at once: each counts its own detent, so the two cancel.
 * - A line that is low at the start counts from its first fall after
 *   DK518_HIGH_US high.
 *
 * The firmware takes an interrupt on every edge, reads both levels and the
 * time, and hands them to dk518_enc_edge(); a line that stays low has no
 * further edge, so dk518_enc_poll() counts it.  A pair is (GPIO8 << 1) |
 * GPIO7, 1 for a high line.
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

/** @brief A line's next fall opens a detent once it was high this long
 *         without an edge, us. */
#define DK518_HIGH_US 3000u
/** @brief A detent counts once its line was low this long in total, us. */
#define DK518_LOW_US 300u

/** @brief The encoder's lines. */
typedef enum {
    DK518_LINE_CCW = 0, /**< GPIO7, bit 0 of a pair: anticlockwise */
    DK518_LINE_CW,      /**< GPIO8, bit 1 of a pair: clockwise */
    DK518_LINES,        /**< their count */
} dk518_line_t;

/** @brief One line. */
typedef struct {
    bool     raw;    /**< the level after its last edge, true for high */
    uint64_t since;  /**< its last edge, us */
    bool     open;   /**< a detent is open: not counted, not dropped */
    uint32_t low;    /**< how long the line was low in it, up to its last
                          rise, us */
    uint32_t count;  /**< its detents */
    uint32_t bounce; /**< falls that opened none */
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
 * @brief Count the detents of lines that stay low, after the edges.
 * @param e  the decode
 * @param us the time, us: every edge before it was handed in
 * @return the detents counted, clockwise positive: -1, 0 or 1
 */
int dk518_enc_poll(dk518_enc_t *e, uint64_t us);

/**
 * @brief Go on after lost edges: the levels start to last now, and an
 *        open detent is dropped.  An edge handed in later with a time
 *        before @p us changes nothing.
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

/**
 * @brief The lines whose low wakes the K518 from its deep sleep: those that
 *        are high as it goes.  A line that is low then, the ring resting
 *        halfway or a stuck contact, would wake it at once, and again after
 *        each 120s; a turn the other way still pulls the high one low.  With
 *        both low there is none: the K518 sleeps until the slide switch
 *        cuts the power and gives it back.
 * @param pair the levels as it goes to sleep; higher bits are ignored
 * @return the lines, as the bits of a pair; 0 for none
 */
uint8_t dk518_enc_wake(uint8_t pair);

/**
 * @brief Read both lines as they rest: again every 10ms until both are
 *        high, at most @p most_ms.  A detent under way ends within that
 *        time; a line that is low after it stays low.
 * @param levels  both lines now, as a pair
 * @param wait    waits that many ms
 * @param most_ms the longest wait, ms
 * @return the last pair read
 */
uint8_t dk518_enc_rest(uint8_t (*levels)(void), void (*wait)(uint32_t ms),
                       uint32_t most_ms);

#ifdef __cplusplus
}
#endif

#endif /* DK518_ENC_H */
