/**
 * @file panel_la.h
 * @brief The panel's side of the logic analyser (LA) image: LA_CTL read in
 *        place of the bench page, ARM and STOP sent, a capture fetched a
 *        slice of each control pass and saved to the card by a task of its
 *        own, and SETUP > IOMCU fed and heard.
 *
 * While the IOmcu runs the LA image (IDENTITY's LINK_CAP_LA_IMAGE), the
 * poll reads LA_CTL every 50ms where it reads the bench page under the
 * normal image: the image serves IDENTITY, STATUS, CONTROL, the update's
 * pages, LA_CTL and LA_DATA, and refuses every other page.  The link-up
 * edge asks nothing of the output, sensor, supply and programmer pages.
 *
 * SAVE TO CARD and the console build's `la get` fetch the capture held
 * (la_get.h) into PSRAM (pseudo-static RAM), 15ms of each control pass,
 * and hand it to the task "lasave", which writes BENCH/LA/LAnnn.SR and
 * LAnnn.TXT (la_save.h) with the ROM's deflate (miniz tdefl) under the
 * card's job lock, and ends.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "link_msg.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Whether the IOmcu that answered last runs the LA image.  Any
 *        task.
 * @return true while IDENTITY's capabilities say so
 */
bool panel_la_image(void);

/**
 * @brief The LA image answered at a link-up edge: what was known of a
 *        capture is dropped.  Control task.
 * @param reply The identity page that found it.
 */
void panel_la_came_up(const link_msg_t *reply);

/**
 * @brief The poll's read under the LA image: LA_CTL.  Control task.
 * @return true when the IOmcu answered, data or a refusal
 */
bool panel_la_poll(void);

/**
 * @brief One pass: the command SETUP > IOMCU or the console gave, a slice
 *        of a fetch, a save's end.  Control task, after the poll.
 * @param link_up The link is up.
 */
void panel_la_pass(bool link_up);

/**
 * @brief One frame: SETUP > IOMCU's view from the control task's state,
 *        and its command to the control task.  Render task.
 * @param link_up The link is up.
 * @param arming  An ARM is on its way.
 */
void panel_la_frame(bool link_up, bool arming);

/**
 * @brief `la get` on the console: SAVE TO CARD with its progress and its
 *        end printed.  Console task.
 */
void panel_la_console_get(void);

#ifdef __cplusplus
}
#endif
