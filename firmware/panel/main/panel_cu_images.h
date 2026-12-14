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

#include "fw_install.h"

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
