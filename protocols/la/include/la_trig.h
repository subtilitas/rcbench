/**
 * @file
 * @brief The LA's trigger over an edge stream: the events of a capture in
 *        order, as the CPU reads them from the capture's ring.
 *
 * The stream starts with event 0, the state of the span at the start
 * (la_fmt.h).  Each event is counted from 0; the trigger names the event
 * it fired on by that count.
 *
 * - NONE fires on event 0.
 * - EDGE fires on the first event whose selected pins (the plan's mask)
 *   differ from event 0.  A change of an unselected pin of the span does
 *   not fire it.
 * - LEVEL fires on the first event, event 0 included, with the pin at the
 *   level.
 * - UART fires when the last byte of the pattern ends with a high stop
 *   bit and the bytes before it, back to the pattern's first, are the
 *   pattern.  The event is the fall of the first byte's start bit and the
 *   stamp its stamp; @c end is the stamp of the last byte's stop bit's
 *   middle.  A framing error clears the bytes seen: no pattern spans it.
 *
 * Once fired, the trigger stays fired and ignores further events.
 *
 * Pure C, no SDK (software development kit).  Host-tested in test_la_trig.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_TRIG_H
#define RCBENCH_LA_TRIG_H

#include <stdbool.h>
#include <stdint.h>

#include "la_cfg.h"
#include "la_uart.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The trigger's state. */
typedef struct {
    la_trig_kind_t kind;     /**< the trigger */
    uint32_t       mask;     /**< EDGE: the selected pins' bits */
    uint8_t        bit;      /**< LEVEL, UART: the pin's bit in a state */
    uint8_t        level;    /**< LEVEL: 0 or 1 */
    uint8_t        len;      /**< UART: the pattern's bytes */
    uint8_t        pattern[LA_PATTERN_MAX]; /**< UART: the bytes */
    uint8_t        seen;     /**< UART: bytes in @c hist */
    la_uart_byte_t hist[LA_PATTERN_MAX];    /**< UART: the last bytes */
    la_uart_t      uart;     /**< UART: the decoder */
    uint32_t       baud;     /**< UART: bits a second */
    uint32_t       stamp_hz; /**< the stamps' clock */
    uint32_t       first;    /**< event 0's state */
    uint32_t       events;   /**< events fed */
    bool           fired;    /**< the trigger fired */
    uint32_t       index;    /**< the event it fired on */
    uint32_t       stamp;    /**< that event's stamp */
    uint32_t       end;      /**< UART: the last byte's stop bit middle */
} la_trig_t;

/**
 * @brief A trigger as a checked plan has it.
 *
 * @param t  The trigger, out.
 * @param d  The trigger as asked for; la_cfg_check() accepted it.
 * @param p  The plan: span base, mask, stamp clock.
 */
void la_trig_init(la_trig_t *t, const la_trigdef_t *d, const la_plan_t *p);

/**
 * @brief The next event of the stream.
 *
 * @param t      The trigger.
 * @param state  The span's state, bit k for pin span_base + k.
 * @param stamp  Its stamp.
 * @return       true when the trigger fired on this call.
 */
bool la_trig_event(la_trig_t *t, uint32_t state, uint32_t stamp);

/**
 * @brief No event up to @p now: the line held its level.  A UART byte
 *        whose stop bit's middle has passed ends here.
 *
 * @param t    The trigger.
 * @param now  The stamp the capture has reached.
 * @return     true when the trigger fired on this call.
 */
bool la_trig_idle(la_trig_t *t, uint32_t now);

/**
 * @brief Events were lost: the copy of the capture's ring fell a lap
 *        behind and goes on at @p state.
 *
 * A UART trigger drops the byte in progress and the pattern bytes seen,
 * and decodes on from the line's level in @p state: low waits for the
 * line to go high, as at the first event.  The event count stays, so the
 * index of a later trigger is still the record's.  The other kinds keep
 * their reference state; nothing happens before the first event.
 *
 * @param t      The trigger.
 * @param state  The newest state, where the copy goes on.
 */
void la_trig_lost(la_trig_t *t, uint32_t state);

/**
 * @brief @p count events of a ring in the 5-byte edge layout, from slot
 *        @p from on, across the ring's end.
 *
 * Stops at the event the trigger fires on.
 *
 * @param t       The trigger.
 * @param stamps  The ring's stamps.
 * @param states  The ring's states.
 * @param cap     The ring's slots, above 0.
 * @param from    The first slot to read.
 * @param count   Events to read, at most @p cap.
 * @return        Events read: @p count, or up to and with the one it
 *                fired on.
 */
uint32_t la_trig_ring(la_trig_t *t, const uint32_t *stamps,
                      const uint8_t *states, uint32_t cap, uint32_t from,
                      uint32_t count);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_TRIG_H */
