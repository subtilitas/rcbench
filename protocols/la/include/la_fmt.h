/**
 * @file
 * @brief The bench logic analyser's (LA) capture formats: the edge event
 *        layouts and the raw sample packing, as the capture writes them and
 *        a reader such as the sigrok file writer reads them.
 *
 * A capture watches a span of contiguous GPIO pins.  Bit k of a state is
 * pin span_base + k.  The pins the operator selected are a subset of the
 * span (la_plan_t's mask); the other pins in the span are read as well and
 * their edges are in the data.
 *
 * Edge layout, 5 bytes an event.  A buffer of capacity n holds n 32-bit
 * stamps at offset 0, then n 8-bit states at offset 4n.  Event i is
 * stamps[i] and states[i].  Stamps count the capture's stamp clock (for
 * example 1,000,000 ticks a second) and wrap at 2^32.
 *
 * Wide edge layout, 8 bytes an event: n 32-bit stamps, then n 32-bit
 * states.  The remote servo node's pass-through capture writes it, with
 * bit k of a state at GPIO 16 + k.
 *
 * Ring layout: the same two arrays, written round and round.  The reader
 * names the oldest slot; event i is at slot (first + i) mod n.
 *
 * Event 0 of a capture holds the state of the span at its start.  Every
 * further event holds the state after a change.
 *
 * Raw layout, span of 1 to 4 pins: 4 bits a sample, 2 samples a byte.
 * Sample k is in byte k / 2, in the low nibble when k is even and in the
 * high nibble when k is odd.  Span of 5 to 8 pins: 1 byte a sample.  The
 * bits above the span read 0.
 *
 * Pure C, no SDK (software development kit).  Host-tested in test_la_cfg.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_FMT_H
#define RCBENCH_LA_FMT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Pins one capture selects, at most. */
#define LA_MAX_PINS 4u

/** @brief Pins one span holds, at most (the PIO program's IN_COUNT). */
#define LA_SPAN_MAX 8u

/** @brief Bytes an event takes in the edge layout: 4 stamp, 1 state. */
#define LA_EVENT_BYTES 5u

/** @brief Bytes an event takes in the wide edge layout: 4 stamp, 4 state. */
#define LA_EVENT_BYTES_WIDE 8u

/**
 * @brief Events a ring holds, at most: a DMA (direct memory access) ring
 *        of 2^15 bytes a channel holds 8,192 stamps.
 */
#define LA_RING_EVENTS_MAX 8192u

/** @brief The capture modes. */
typedef enum {
    LA_MODE_EDGE = 0, /**< a stamp for every change of the span */
    LA_MODE_RAW  = 1, /**< every sample at a fixed rate */
} la_mode_t;

/** @brief A read-only view of an edge capture in memory. */
typedef struct {
    const uint32_t *stamps;  /**< the stamps, @c cap of them */
    const uint8_t  *states;  /**< the 8-bit states, NULL in the wide layout */
    const uint32_t *states32; /**< the 32-bit states, NULL in the 5-byte layout */
    uint32_t        cap;     /**< events the buffer or ring holds */
    uint32_t        first;   /**< the slot of event 0 */
    uint32_t        count;   /**< events recorded, at most @c cap */
} la_edges_t;

/**
 * @brief Events an edge buffer of @p bytes holds.
 *
 * @param bytes        The buffer's size in bytes.
 * @param event_bytes  LA_EVENT_BYTES or LA_EVENT_BYTES_WIDE.
 * @return             The capacity; 0 for an event size of 0.
 */
static inline uint32_t la_edge_capacity(uint32_t bytes, uint32_t event_bytes)
{
    return event_bytes == 0u ? 0u : bytes / event_bytes;
}

/**
 * @brief The stamps of an edge buffer: at offset 0.
 *
 * @param buf  The buffer, 4-byte aligned.
 * @return     The stamp array.
 */
static inline uint32_t *la_edge_stamps(void *buf)
{
    return (uint32_t *)buf;
}

/**
 * @brief The 8-bit states of an edge buffer of capacity @p cap: at offset
 *        4 x @p cap.
 *
 * @param buf  The buffer.
 * @param cap  Its capacity in events.
 * @return     The state array.
 */
static inline uint8_t *la_edge_states(void *buf, uint32_t cap)
{
    return (uint8_t *)buf + (uint64_t)cap * 4u;
}

/**
 * @brief Event @p i of a view: its state and stamp.
 *
 * @param e      The view.
 * @param i      The event, 0 to count - 1.
 * @param state  The state, out.
 * @param stamp  The stamp, out.
 * @return       false when @p i is not recorded or the view is empty.
 */
static inline bool la_edges_at(const la_edges_t *e, uint32_t i,
                               uint32_t *state, uint32_t *stamp)
{
    if (e == NULL || e->cap == 0u || i >= e->count || e->stamps == NULL) {
        return false;
    }
    const uint32_t slot = (uint32_t)(((uint64_t)e->first + i) % e->cap);
    if (e->states != NULL) {
        *state = e->states[slot];
    } else if (e->states32 != NULL) {
        *state = e->states32[slot];
    } else {
        return false;
    }
    *stamp = e->stamps[slot];
    return true;
}

/**
 * @brief Bits a raw sample takes for a span of @p width pins.
 *
 * @param width  The span, 1 to LA_SPAN_MAX.
 * @return       4 for 1 to 4 pins, 8 for 5 to 8, 0 otherwise.
 */
static inline uint8_t la_raw_bits(uint32_t width)
{
    if (width == 0u || width > LA_SPAN_MAX) {
        return 0u;
    }
    return width <= 4u ? 4u : 8u;
}

/**
 * @brief Samples a raw buffer of @p bytes holds for a span of @p width.
 *
 * @param bytes  The buffer's size in bytes.
 * @param width  The span, 1 to LA_SPAN_MAX.
 * @return       2 x @p bytes for 1 to 4 pins, @p bytes for 5 to 8, 0
 *               otherwise.
 */
static inline uint32_t la_raw_capacity(uint32_t bytes, uint32_t width)
{
    const uint8_t bits = la_raw_bits(width);
    if (bits == 0u) {
        return 0u;
    }
    if (bits == 4u) {
        return bytes > 0x7FFFFFFFu ? 0xFFFFFFFFu : bytes * 2u;
    }
    return bytes;
}

/**
 * @brief Raw sample @p k of a buffer packed @p bits a sample.
 *
 * @param buf   The buffer.
 * @param bits  4 or 8.
 * @param k     The sample.
 * @return      The sample, bit j for pin span_base + j.
 */
static inline uint8_t la_raw_get(const uint8_t *buf, uint8_t bits, uint32_t k)
{
    if (bits == 8u) {
        return buf[k];
    }
    const uint8_t b = buf[k / 2u];
    return (uint8_t)(((k & 1u) != 0u ? (b >> 4) : b) & 0x0Fu);
}

/**
 * @brief Writes raw sample @p k of a buffer packed @p bits a sample.
 *
 * The host model of the capture writes with it; the other nibble of the
 * byte is kept.
 *
 * @param buf   The buffer.
 * @param bits  4 or 8.
 * @param k     The sample.
 * @param v     The sample's value; for 4 bits only the low nibble counts.
 */
static inline void la_raw_put(uint8_t *buf, uint8_t bits, uint32_t k,
                              uint8_t v)
{
    if (bits == 8u) {
        buf[k] = v;
        return;
    }
    uint8_t *byte = &buf[k / 2u];
    if ((k & 1u) != 0u) {
        *byte = (uint8_t)((*byte & 0x0Fu) | (uint8_t)((v & 0x0Fu) << 4));
    } else {
        *byte = (uint8_t)((*byte & 0xF0u) | (v & 0x0Fu));
    }
}

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_FMT_H */
