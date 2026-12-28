/**
 * @file
 * @brief The test seam of coproc_update_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "coproc_update_screen.h"

/**
 * @brief Whether @p running and @p carried are the same number: all four
 *        fields equal and the rc known.  An unknown rc is never the same.
 * @param running the version the IOmcu runs
 * @param carried the version this panel carries
 * @return true when they are
 */
bool coproc_update_same_number(cu_version_t running, cu_version_t carried);

/**
 * @brief The versions the progress names: the one the IOmcu runs and the
 *        one this panel carries.  coproc_update_drive() sets them at the
 *        start; the renderer and the tests set them here.
 *
 * @param running the version the IOmcu runs
 * @param carried the version this panel carries
 */
void coproc_update_screen_versions(cu_version_t running,
                                   cu_version_t carried);

/**
 * @brief The step under way and the blocks committed of @p blocks.
 *
 * @param step the step
 * @param block the blocks committed
 * @param blocks the blocks the update has
 */
void coproc_update_screen_progress(cu_step_t step, uint16_t block,
                                   uint16_t blocks);

/** @brief Marks the whole screen to be drawn again. */
void coproc_update_screen_invalidate(void);

/**
 * @brief What keeps @p f's offer from opening UPDATES now.
 * @param f      The update as the application knows it this frame.
 * @param unsafe ARMED, an arm waiting, or the supply's output on or coming.
 * @return The first reason that holds, CU_WAIT_NONE for none.
 */
cu_wait_t coproc_update_wait(const cu_feed_t *f, bool unsafe);

/**
 * @brief The band line of an offer: that the IOmcu runs another build, and
 *        what the opening of UPDATES waits for.
 * @param w What it waits for.
 * @return The alert's text ID: ALERT_CU_OFFER for CU_WAIT_NONE.
 */
ui_text_id_t coproc_update_offer_text(cu_wait_t w);

/**
 * @brief Whether UPDATES' hold may start the update now, and if not why: the
 * first of cu_sec_t's reasons that holds.  @p unsafe: ARMED, an arm
 * waiting, or the supply's output on or coming.  A START handed over and
 * not yet taken (@p d's starts_sent against @p f's starts_taken) is BUSY.
 *
 * The hold asks for another build (CU_CHECK_DIFFERENT; the same version
 * number with another build is one) or the generic image on the rbmod
 * carrier (CU_CHECK_RBMOD, whatever the version), offered or declined, a bench that is
 * not @p unsafe, the radio wholly off and no panel install: the
 * conditions under which an offer opens UPDATES.  An older image is
 * READY.  One that runs the carried build is SAME: the check found
 * nothing to send, and the link-up offers nothing either.
 *
 * @param d the update side's state
 * @param f the control task's feed
 * @param unsafe true when the bench is ARMED, an arm waits, or the supply's
 *   output is on or coming
 * @return the first reason that holds
 */
cu_sec_t coproc_update_section(const cu_driver_t *d, const cu_feed_t *f,
                               bool unsafe);
