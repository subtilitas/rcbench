/**
 * @file
 * @brief The bench logic analyser's (LA) driver on the RP2350: the edge
 *        and raw programs loaded into a PIO (programmable input/output)
 *        block with room, their DMA (direct memory access), and the pads
 *        of the pins a capture takes.  The functions fill la_ops_t
 *        (la_run.h).
 *
 * The program.  la_cap_start() loads `la_edge`, `la_raw4` or `la_raw8`
 * into the first PIO block with a free state machine and room for its
 * words, through pio_claim_free_sm_and_add_program_for_gpio_range().  The
 * span is the IN pin group: IN_BASE the span's lowest pin, IN_COUNT its
 * width; the JMP pin is the level trigger's pin.  The RX FIFO (first in,
 * first out) is joined: 8 entries.  No pin's function, direction or pull
 * is changed by the program or its set-up: no pio_gpio_init(), no pin
 * direction.  A pin the bench holds keeps its function and is read as its
 * pad's input.
 *
 * Edge mode, 2 DMA channels as the pass-through capture has them: A moves
 * each state from the RX FIFO to the staging ring's states and triggers B;
 * B copies TIMER0's raw low word, the 1us timer, to the staging ring's
 * stamps and triggers A again.  The caller gives the rings' 8KiB
 * (LA_CAP_STAGE_BYTES).  Both write addresses wrap on rings of
 * LA_CAP_RING_EVENTS 32-bit words (4KiB each), aligned to their size, so
 * no write leaves them whatever the rate of edges.  The session copies the
 * staging ring into the capture buffer every pass and finds a lap by the
 * last event it read (la_run.h).  1,024 events cover a pass of 250us at
 * 4.1 million edges a second, and a 42ms flash window at 24,381.
 *
 * Raw mode, 1 DMA channel: the RX FIFO into the capture buffer, one 32-bit
 * word at a time, for capacity x sample_bits / 32 words; then it stops by
 * itself.  la_cap_head() counts the samples written from the channel's
 * transfer count.
 *
 * A stop (la_cap_halt()) disables the state machine, clears both channels'
 * enable bits (RP2350-E5), then aborts them.  la_cap_release() gives the
 * state machine, the program's words and the channels back.
 *
 * The pads.  la_cap_pad_take() makes a pad a plain SIO input: its output
 * enable off, function SIO (which sets the input enable and clears the
 * isolation latch), and the pull asked for.  la_cap_pad_save() and
 * la_cap_pad_restore() keep and write back the pad's IO_BANK0 control
 * word, its PADS_BANK0 word and the SIO output latch, so the pin returns
 * as found, an isolated pad isolated again.
 *
 * One capture at a time; core 0 only.  The DMA chain's latency and its
 * jitter on the chip are not measured (station measurement S3).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LA_CAP_H
#define RCBENCH_LA_CAP_H

#include <stdbool.h>
#include <stdint.h>

#include "la_run.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Events the edge mode's staging ring holds. */
#define LA_CAP_RING_EVENTS 1024u
/** @brief The staging rings' memory: stamps and states, 8KiB. */
#define LA_CAP_STAGE_BYTES (LA_CAP_RING_EVENTS * 8u)

/**
 * @brief The capture started on a checked plan.
 *
 * @param p     The plan: span, divider, capacity, sample bits.
 * @param r     The request: mode and trigger.
 * @param buf    Raw mode: the capture buffer, 4-byte aligned.
 * @param stage  Edge mode: the staging rings, LA_CAP_STAGE_BYTES on a 4KiB
 *               boundary, the caller's memory until la_cap_release().
 * @param ring   Edge mode: the staging ring, out.
 * @return       LA_START_OK, LA_START_NO_PIO, LA_START_NO_DMA, or
 *               LA_START_NO_RING for a missing or misaligned @p stage.
 */
la_start_t la_cap_start(const la_plan_t *p, const la_req_t *r, void *buf,
                        void *stage, la_ring_t *ring);

/**
 * @brief Edge mode: the staging slot the stamp is written to next.  Raw
 *        mode: the samples written.
 *
 * @return  The slot or the samples; 0 with no capture.
 */
uint32_t la_cap_head(void);

/**
 * @brief Whether the program dropped a state on a full FIFO since the last
 *        call (FDEBUG.RXSTALL, cleared here).
 *
 * @return  true when it did.
 */
bool la_cap_stalled(void);

/** @brief The state machine and its channels stopped; head stays readable. */
void la_cap_halt(void);

/** @brief The state machine, the program and the channels given back. */
void la_cap_release(void);

/**
 * @brief The stamps' clock: TIMER0's 1us count.
 *
 * @return  Its low 32 bits.
 */
uint32_t la_cap_now_us(void);

/**
 * @brief A pad's state, as la_cap_pad_restore() writes it back.
 *
 * @param gpio  The pin.
 * @param pad   The state, out.
 */
void la_cap_pad_save(uint8_t gpio, la_pad_t *pad);

/**
 * @brief A pad made a plain SIO input with the pull.
 *
 * @param gpio  The pin.
 * @param pull  The pull.
 */
void la_cap_pad_take(uint8_t gpio, la_pull_t pull);

/**
 * @brief Whether a pad has another function than SIO, its SIO output
 *        enable on, or its output enable overridden.
 *
 * @param gpio  The pin.
 * @return      true when it can drive.
 */
bool la_cap_pad_driven(uint8_t gpio);

/**
 * @brief A pad written back as saved.
 *
 * @param gpio  The pin.
 * @param pad   The state la_cap_pad_save() kept.
 */
void la_cap_pad_restore(uint8_t gpio, const la_pad_t *pad);

/**
 * @brief Whether a pad's input reads 0 whatever the line: its input enable
 *        off or its isolation latch set.
 *
 * @param gpio  The pin.
 * @return      true when it does.
 */
bool la_cap_pad_blind(uint8_t gpio);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_LA_CAP_H */
