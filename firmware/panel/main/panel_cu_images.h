/**
 * @file panel_cu_images.h
 * @brief The IOmcu images this panel build carries, normal and logic
 *        analyser, one per board (panel_cu_images.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "fw_cu.h"
#include "fw_install.h"
#include "link_msg.h"
#include "panel_snap.h"

/**
 * @brief The images this build carries, one entry per board.  Any task.
 *
 * Built when it is asked for, because an image's length is the difference
 * of two linker symbols and no constant initialiser.
 *
 * @param tab Receives 2 entries: the module's, then the carrier's; an
 *            image not carried has a NULL image and length 0.
 * @param la  The logic analyser images (true) or the normal ones.
 * @return The entries written, 2.
 */
size_t panel_cu_images(fw_coproc_image_t tab[2], bool la);

/**
 * @brief Whether this build carries a normal IOmcu image at all.  Any task.
 * @return true when at least one board's image is carried
 */
bool panel_cu_any_image(void);

/**
 * @brief The rbmod carrier's image for an IOmcu that runs the generic image
 *        on the carrier (fw_carrier_generic_on_rbmod()): board @p board, the
 *        logic analyser image or not, and the SENSE and SUPPLY pages as the
 *        panel last read them.  Control task: it reads s_sense_link and
 *        s_supply_link.
 *
 * @param board The board the IOmcu reports (LINK_ID_HARDWARE).
 * @param la    It runs the logic analyser image.
 * @param img   Receives the rbmod image when the answer is true; else
 *              untouched.
 * @return true when the rule holds and this build carries the rbmod image.
 */
bool panel_cu_rbmod_offer(uint16_t board, bool la, fw_coproc_image_t *img);

/**
 * @brief The question IS THE MODULE ON THE RBMOD CARRIER? (board_ask.h),
 *        once a frame, before the reminder and the IOmcu's offer.  Render
 *        side.  A stored YES makes panel_cu_rbmod_offer() true for a
 *        board-1 IOmcu on its normal image; it starts nothing.
 *
 * @param link_up The link is up.
 * @param cs      The update as the snapshot holds it.
 * @param idle    screen_dim_idle() of the frame's facts.
 * @return true while the IOmcu's offer waits for the question.
 */
bool panel_cu_ask(bool link_up, const cu_snap_t *cs, bool idle);

/**
 * @brief A YES given since the last call, once.  Control task: it makes the
 *        offer anew where an earlier one of the carrier's image was
 *        declined, so UPDATES shows the step.
 * @return true on the first call after a YES.
 */
bool panel_cu_take_said(void);

/**
 * @brief The stored YES went since the last call, once: by NO, ASK AGAIN or
 *        settings loaded without it.  Control task.
 * @return true on the first call after it went.
 */
bool panel_cu_take_unsaid(void);

/**
 * @brief The version of the IOmcu images this build carries.  Any task.
 * @return The version, the panel's own.
 */
cu_version_t panel_cu_carried(void);

/**
 * @brief Whether this panel carries an IOmcu image for @p board.  Any task.
 * @param board The board, LINK_ID_HARDWARE.
 * @param la    The logic analyser image (true) or the normal one.
 * @return true when the build carries it.
 */
bool panel_cu_carries(uint16_t board, bool la);

/**
 * @brief The version of the IOmcu that answered @p reply, rc included: reads
 *        IDENTITY register 9 when its protocol serves it.  Control task;
 *        bring-up before the task starts.
 * @param reply The identity page that said who answered.
 * @return The version; its rc is CU_RC_UNKNOWN when it is not reported.
 */
cu_version_t cu_read_running(const link_msg_t *reply);
