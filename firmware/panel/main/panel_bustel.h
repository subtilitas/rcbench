/**
 * @file
 * @brief panel_bustel.c: the telemetry sensor on a programming port.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bustel_link.h"
#include "log_bus.h"

/** @brief Starts the sensor's module; control task, once. */
void bustel_init(void);

/** @brief The IOmcu answered its identity read.
 *  @param minor its protocol minor
 *  @param caps  its capability bitmap */
void bustel_came_up(uint16_t minor, uint16_t caps);

/** @brief One pass: the settings, a search asked, a stop, one exchange;
 *         control task, every pass.
 *  @param link_up whether the IOmcu answers */
void bustel_pass(bool link_up);

/** @brief What the screens are fed; under the snapshot's lock.
 *  @param f receives the feed */
void bustel_publish(bustel_feed_t *f);

/** @brief The sensor as a log row carries it; control task.
 *  @param row receives it */
void bustel_log_row(log_bus_t *row);

/** @brief The snapshot's feed to SETUP and MOTOR & ESC, and the search
 *         asked there; render loop. */
void bustel_ui_service(void);
