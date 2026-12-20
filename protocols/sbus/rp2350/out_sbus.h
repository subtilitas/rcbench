/**
 * @file
 * @brief S.BUS out: one pin, one frame of 25 characters at a time, driven by
 *        a PIO (programmable input/output) state machine fed by a DMA
 *        (direct memory access) channel.
 *
 * Futaba and S.BUS are names or trademarks of their respective owners; they
 * are used here only to say which devices this driver works with.
 *
 * The caller decides when a frame goes and what it holds; the driver puts it
 * on the pin.  out_sbus_send() converts the 25 bytes of a frame to 25 words
 * (sbus_frame_words()), starts one DMA transfer of them into the state
 * machine's FIFO (first in first out) and returns.  The frame takes 3000us
 * on the pin; the processor is not in the timing path.  A caller that wants
 * a frame every 14000us or 7000us calls out_sbus_send() at those times.
 *
 * The frame in flight always completes.  Nothing here stops a frame in the
 * middle: a caller that stops sending stops calling out_sbus_send(), and the
 * pad is left low, the idle level, after the last stop bit.  Only
 * out_sbus_release() cuts a frame, and only for a pin given back.
 *
 * The line is inverted in the words, not on the pad: the pad needs no
 * override, and the idle level reaches the pad from the bind on.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_OUT_SBUS_H
#define RCBENCH_OUT_SBUS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Pins that can be bound at one time.
 *
 * One line takes one state machine and one DMA channel; a project that needs
 * another number defines it for the whole build.
 */
#ifndef OUT_SBUS_MAX_PINS
#define OUT_SBUS_MAX_PINS 1u
#endif

/**
 * @brief Take @p pin for S.BUS out.
 *
 * The pad is driven low from the bind on and no frame is sent until the
 * first out_sbus_send().  A pin that is already bound stays as it is and the
 * call returns true.  The call refuses a pin no PIO block can reach beside
 * its other programs, a shortage of state machines or DMA channels, and a
 * pin when OUT_SBUS_MAX_PINS pins are bound; nothing it claimed is kept.
 *
 * @param pin  GPIO number.
 * @return true when the pin is bound, false otherwise.
 */
bool out_sbus_bind(uint8_t pin);

/**
 * @brief Give the pin, the state machine, the DMA channel and the program
 *        back.  A frame in flight is cut.
 *
 * The pin is left as an input.
 *
 * @param pin  GPIO number.  A pin that is not bound is ignored.
 */
void out_sbus_release(uint8_t pin);

/**
 * @brief Send one frame, unless the pin still holds the last one.
 *
 * Returns false and sends nothing while the DMA channel is moving words or
 * less than SBUS_FRAME_US (3000us) has passed since the last frame started:
 * a frame is never started on top of another, and the caller counts the
 * skip.
 *
 * @param pin    GPIO number, bound.
 * @param frame  SBUS_FRAME_BYTES bytes, as sbus_encode() wrote them.
 * @return true when the frame started; false for a pin that is not bound, a
 *         NULL frame or a frame still on the pin.
 */
bool out_sbus_send(uint8_t pin, const uint8_t *frame);

/**
 * @brief Whether a frame is still on the pin.
 *
 * @param pin  GPIO number.
 * @return true while the DMA channel moves words or SBUS_FRAME_US has not
 *         passed since the last frame started; false for a pin that is not
 *         bound.
 */
bool out_sbus_busy(uint8_t pin);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_OUT_SBUS_H */
