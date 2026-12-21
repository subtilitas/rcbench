/**
 * @file
 * @brief PPM sum input: a decoder for 4 to 16 channels on one wire.
 *
 * A PPM (pulse-position modulation) sum signal carries every channel of a
 * transmitter on one wire.  A frame is a run of slots.  A slot starts with a
 * mark, a short pulse of fixed width, and ends where the next slot's mark
 * starts; the slot's length is the channel's pulse width.  After the last
 * channel a longer slot, the sync slot, fills the frame to its length.
 *
 * The decoder takes one edge at a time: the level after the edge and the
 * time since the edge before it, in microseconds.  A slot is measured from
 * one rising edge to the next.  Both ends of a mark are in every slot, so
 * the length of a slot does not depend on which level the mark has, and the
 * decoder needs no setting for the polarity.  It reports the polarity it
 * found.
 *
 * Sources and chosen values are in the module's README.md.  There is no
 * specification of the signal.  Wikipedia's article "Pulse-position
 * modulation" and the EdgeTX manual give the frame length, the mark and the
 * names of the settings; every limit below that those pages do not give is
 * chosen and says so.
 *
 * A frame is shown at the edge after the rising edge that ends its sync slot,
 * when that edge is a valid one.  A rising edge may be the start of a
 * spurious pulse; its width is known only at the next edge, and nothing the
 * rising edge produced (the frame, its length, its mark, the channel-count
 * lock, the counters) is visible before that.  The frame comes out
 * the width of the first mark later in a positive signal and the width of
 * the first space later in a negative one.
 *
 * The signal has no check value.  What the decoder checks instead:
 * - the edges alternate in level and none is closer than PPMIN_GLITCH_US to
 *   the one before it;
 * - each channel slot is PPMIN_SLOT_MIN_US to PPMIN_SLOT_MAX_US long;
 * - the sync slot is at least PPMIN_SYNC_MIN_US long, and no slot lies
 *   between the two ranges;
 * - a frame has PPMIN_CH_MIN to PPMIN_CH_MAX channels;
 * - the channel count is the same in PPMIN_LOCK_FIRST frames in a row before
 *   the first frame is shown, and changes only after PPMIN_LOCK_CHANGE frames
 *   in a row with the new count.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PPMIN_H
#define RCBENCH_PPMIN_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PPMIN_CH_MIN        4u     /**< fewest channels in a frame (the owner's brief) */
#define PPMIN_CH_MAX        16u    /**< most channels in a frame (the owner's brief) */
#define PPMIN_SLOT_MIN_US   700u   /**< shortest channel slot, us (the owner's brief) */
#define PPMIN_SLOT_MAX_US   2300u  /**< longest channel slot, us (the owner's brief) */
/**
 * @brief Shortest sync slot, us.
 *
 * Chosen: PPMIN_SLOT_MAX_US plus 400us.  The margin keeps a channel slot
 * that is a little long from reading as a sync slot.  A slot from
 * PPMIN_SLOT_MAX_US + 1 to PPMIN_SYNC_MIN_US - 1 is a bad slot.
 */
#define PPMIN_SYNC_MIN_US   2700u
/**
 * @brief Shortest interval between two edges, us.
 *
 * Chosen: a mark of 100us is the shortest expected (no source gives a range
 * of the pulse length), and ringing on the line after an edge is expected to
 * last a few microseconds (not measured).  An interval under 20us is a glitch.
 */
#define PPMIN_GLITCH_US     20u
/**
 * @brief Largest interval the decoder tells apart, us.
 *
 * The caller sends it for an interval of that length or longer (a 15-bit
 * field on the link).  A longer value is cut to it.  An interval of this
 * length is a sync gap.
 */
#define PPMIN_DELTA_MAX     32767u
/** @brief Frames in a row with one channel count before the first is shown. */
#define PPMIN_LOCK_FIRST    2u
/** @brief Frames in a row with a new channel count before the lock moves. */
#define PPMIN_LOCK_CHANGE   3u

/** @brief One decoded frame. */
typedef struct {
    uint16_t slot_us[PPMIN_CH_MAX]; /**< channel slots in order, us */
    uint8_t  n;                     /**< channels, PPMIN_CH_MIN to PPMIN_CH_MAX */
    uint16_t mark_us;               /**< mean mark width over the frame, us */
    bool     negative;              /**< true: the mark is the low level */
    uint32_t frame_us;              /**< channel slots plus the sync slot, us */
} ppmin_frame_t;

/** @brief Counters, one per rule that drops something. */
typedef struct {
    uint32_t frames;    /**< frames shown */
    uint32_t pending;   /**< frames held back while the channel count locks */
    uint32_t glitch;    /**< intervals under PPMIN_GLITCH_US */
    uint32_t resync;    /**< two edges of one level in a row (a missed edge) */
    uint32_t bad_slot;  /**< channel slots outside the range, or in the gap
                             between it and the sync slot */
    uint32_t bad_count; /**< frames with too few or too many channels, or
                             another count than the lock's */
    uint32_t lost;      /**< calls of ppmin_resync() */
} ppmin_stats_t;

/** @brief Decoder state for one wire.  Treat as opaque. */
typedef struct {
    ppmin_stats_t st;                /**< the counters */
    uint16_t slot[PPMIN_CH_MAX];     /**< slots of the frame being collected */
    uint32_t sum_hi;                 /**< high intervals of those slots, us */
    uint32_t sum_lo;                 /**< low intervals of those slots, us */
    uint16_t hi;                     /**< high interval of the slot running */
    uint16_t last_stamp;             /**< stamp of the last edge */
    uint8_t  n;                      /**< slots collected */
    uint8_t  locked_n;               /**< locked channel count, 0 before */
    uint8_t  run_n;                  /**< count the run below is of */
    uint8_t  run;                    /**< frames in a row with run_n */
    bool     have_edge;              /**< a reference edge was seen */
    bool     level;                  /**< level after the last edge */
    bool     have_rise;              /**< a rising edge starts the slot running */
    bool     collecting;             /**< a sync slot was seen */
    bool     sync_pending;           /**< the sync slot ended, not yet confirmed */
    uint16_t sync_hi;                /**< high interval of that sync slot, us */
    uint16_t sync_lo;                /**< low interval of that sync slot, us */
} ppmin_t;

/**
 * @brief Clear the decoder, the lock and the counters.
 *
 * Use it on a reopen and when the line was silent so long that the lock is
 * not to be trusted.
 *
 * @param d  Decoder.
 */
void ppmin_init(ppmin_t *d);

/**
 * @brief Feed one edge.
 *
 * The first edge after ppmin_init() or ppmin_resync() only sets the
 * reference; its @p delta_us is not read.
 *
 * @param d         Decoder.
 * @param level     Level after the edge, true for high.
 * @param delta_us  Time since the edge before, us; PPMIN_DELTA_MAX or more is
 *                  cut to PPMIN_DELTA_MAX.
 * @param out       Receives the frame when the call returns true.
 * @return true when a frame was completed.  The rising edge that ends a
 *         sync slot closes the frame, but nothing is shown, counted or locked
 *         until the next edge: that edge ends the pulse the rising edge
 *         started, and the frame is shown there when the pulse is
 *         PPMIN_GLITCH_US or longer.  A shorter pulse is a glitch and the
 *         frame is dropped.
 */
bool ppmin_edge(ppmin_t *d, bool level, uint16_t delta_us, ppmin_frame_t *out);

/**
 * @brief Feed one edge with a free-running 16-bit time of 1us a count.
 *
 * It takes the difference of two stamps modulo 65536 and calls
 * ppmin_edge().  An interval of 65536us or more reads as a shorter one; the
 * caller watches for silence.  Use either this or ppmin_edge() on one
 * decoder, not both.
 *
 * @param d         Decoder.
 * @param level     Level after the edge, true for high.
 * @param stamp_us  Time of the edge, us, modulo 65536.
 * @param out       Receives the frame when the call returns true.
 * @return true when a frame was completed.
 */
bool ppmin_stamp(ppmin_t *d, bool level, uint16_t stamp_us, ppmin_frame_t *out);

/**
 * @brief Drop the frame in progress and wait for the next sync slot.
 *
 * Use it after a lost record or a loss of edges.  The channel-count lock is
 * kept.  The next edge only sets the reference.
 *
 * @param d  Decoder.
 */
void ppmin_resync(ppmin_t *d);

/**
 * @brief Read the counters.
 *
 * @param d    Decoder.
 * @param out  Receives a copy of the counters.
 */
void ppmin_stats(const ppmin_t *d, ppmin_stats_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PPMIN_H */
