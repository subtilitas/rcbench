/**
 * @file
 * @brief panel_sbus.c: the S.BUS page's module.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief Clears the S.BUS flag settings CH17 and CH18 and starts the S.BUS
 *         page's module; once, after the settings are read. */
void sbus_boot(void);

/** @brief One pass of the S.BUS page's module: the flags and the counts;
 *         control task, every pass.
 *  @param link_up whether the IOmcu answers */
void sbus_pass(bool link_up);

/** @brief The IOmcu answered its identity read.
 *  @param minor its protocol minor
 *  @param caps  its capability bitmap */
void sbus_came_up(uint16_t minor, uint16_t caps);

/** @brief The S.BUS frame counts last read; any task.
 *  @param frames receives the frames sent, modulo 65536
 *  @param not_sent receives the due times that found the pin busy
 *  @return true when they were read since the IOmcu came up */
bool sbus_counts(uint16_t *frames, uint16_t *not_sent);

/** @brief Whether the IOmcu sends S.BUS in the FUTABA scale although the
 *  setting asks for another (an IOmcu before 4.56); any task.
 *  @return true when the IOmcu sends S.BUS in the FUTABA scale although the
 *          setting asks for another (an IOmcu before 4.56) */
bool sbus_scale_old(void);
