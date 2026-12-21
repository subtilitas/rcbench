/**
 * @file
 * @brief The SBUS_CTL page (link_pages_sbus.h): the two digital channels of
 *        the S.BUS frame and the frame counts, as the IOmcu serves them.
 *
 * Pure logic: the counts live in the renderer (out_render_sbus_frames()) and
 * the firmware passes them in; the flags are stored here and handed to the
 * renderer by the firmware (out_render_sbus_flags()).  docs/Link.md states
 * the rules and test_sbus_page pins each of them.
 *
 * The flags are not saved: the IOmcu starts with both clear, and a flag is
 * set by a write from the panel for as long as the IOmcu runs.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_SBUS_PAGE_H
#define RCBENCH_SBUS_PAGE_H

#include <stdint.h>

#include <stdbool.h>

#include "link_pages.h"
#include "outputs.h"
#include "servo_page.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The page's one stored register. */
typedef struct {
    uint16_t flags;   /**< LINK_SB_F_* */
    uint16_t servo;   /**< the S.BUS channel the sweep and hold command, 0 for
                           every surface */
} sbus_page_t;

/**
 * @brief Clear the flags.
 *
 * @param p  The page.  NULL is ignored.
 */
void sbus_page_init(sbus_page_t *p);

/**
 * @brief Read a window of the page.
 *
 * A window that runs past LINK_SB_COUNT leaves @p out alone.
 *
 * @param p        The page.
 * @param frames   The frames started since the S.BUS slot was bound.
 * @param not_sent The due times that found the pin sending.
 * @param off      First register.
 * @param n        Registers.
 * @param out      Receives them; NULL is ignored.
 */
void sbus_page_read(const sbus_page_t *p, uint16_t frames, uint16_t not_sent,
                    uint8_t off, uint8_t n, uint16_t *out);

/**
 * @brief Write a window of the page.
 *
 * LINK_SB_FLAGS and LINK_SB_SERVO take a write, each in a window of its own.
 * The whole window is judged before anything is stored.
 *
 * @param p    The page.
 * @param off  First register.
 * @param n    Registers.
 * @param in   Their values.
 * @param armed The bench is ARMED for any role.
 * @return 0; LINK_NACK_BAD_RANGE for a window past LINK_SB_COUNT or a NULL
 *         argument; LINK_NACK_READ_ONLY for a window that reaches
 *         LINK_SB_FRAMES or LINK_SB_NOT_SENT; LINK_NACK_BAD_VALUE for flags
 *         above LINK_SB_F_ALL, a scale of 3 or a SERVO above
 *         LINK_SB_SERVO_MAX; LINK_NACK_BUSY for FLAGS that change the scale
 *         while @p armed (nothing is stored).
 */
uint8_t sbus_page_write(sbus_page_t *p, uint8_t off, uint8_t n,
                        const uint16_t *in, bool armed);

/**
 * @brief The bank channel the SERVO register names.
 *
 * @param p        The page.
 * @param o        The bank, for the S.BUS slot.
 * @param channel  Receives first channel + SERVO - 1 of the S.BUS slot.
 * @return true when SERVO is 1 or more and the S.BUS slot has that channel;
 *         false for 0, a channel past the slot, no S.BUS slot and NULL.
 */
bool sbus_page_servo_channel(const sbus_page_t *p, const outputs_t *o,
                             uint8_t *channel);

/**
 * @brief Points the SERVO page's target for the standard servo ports.
 *
 * With no S.BUS slot bound the target is the standard servo ports.  With one
 * bound and SERVO naming a channel it has, the target is that bank channel
 * alone.  With one bound and SERVO 0 or a channel the slot lacks, the page
 * has no target (servo_page_block()): a sweep, a hold and a resume are
 * refused, so no servo of the line moves before the panel has said which.
 * Called wherever the firmware aims the SERVO page and no programming port is
 * the tester's target.
 *
 * @param p   The page.
 * @param o   The bank, for the slots.
 * @param sv  The SERVO page.
 */
void sbus_page_aim(const sbus_page_t *p, outputs_t *o, servo_page_t *sv);

/**
 * @brief The flags as the frame's flag byte holds them.
 *
 * @param p  The page.
 * @return SBUS_FLAG_CH17 and SBUS_FLAG_CH18 of the stored flags; 0 for NULL.
 */
uint8_t sbus_page_flag_byte(const sbus_page_t *p);

/**
 * @brief The scale FLAGS holds (4.56): bits 2 to 3, an sbus_scale_t.
 *
 * @param p  The page.
 * @return 0 FUTABA, 1 FRSKY, 2 RADIOLINK; 0 for NULL.
 */
uint8_t sbus_page_scale(const sbus_page_t *p);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_SBUS_PAGE_H */
