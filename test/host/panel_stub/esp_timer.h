/* ESP-IDF's clock panel.h reads: the test's own.
 * SPDX-License-Identifier: MIT */
#pragma once
#include <stdint.h>
int64_t esp_timer_get_time(void);
