/**
 * @file panel_start.c
 * @brief Why the panel started: see panel_start.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_start.h"

#include <stdio.h>

#include "esp_attr.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_system.h"

#include "c6_link.h"
#include "panel.h"
#include "panel_main.h"
#include "rcbench_version.h"
#include "start_reason.h"

/** @brief The console tag the panel's start-up lines carry. */
static const char *TAG = "rcbench";

/** @brief The line owed to the fault log; the logger task's only. */
static start_note_t s_note;

/** @brief What this start is told by; written by app_main before the logger
 *         task exists. */
static start_info_t s_start;

/** @brief The reason until it is logged, in internal RAM that
 *         esp_restart() keeps, as the C6's retry mark is (c6_link.c). */
static __NOINIT_ATTR start_keep_t s_keep;

/**
 * @brief The chip's reset reason in start_reason.h's words.
 * @return The reason.
 */
static start_reason_t reason(void)
{
    switch (esp_reset_reason()) {
    case ESP_RST_POWERON:    return START_POWER_ON;
    case ESP_RST_EXT:        return START_RESET_PIN;
    case ESP_RST_SW:         return START_SOFTWARE;
    case ESP_RST_PANIC:      return START_PANIC;
    case ESP_RST_INT_WDT:    return START_INT_WATCHDOG;
    case ESP_RST_TASK_WDT:   return START_TASK_WATCHDOG;
    case ESP_RST_WDT:        return START_WATCHDOG;
    case ESP_RST_CPU_LOCKUP: return START_CPU_LOCKUP;
    case ESP_RST_BROWNOUT:   return START_BROWNOUT;
    case ESP_RST_PWR_GLITCH: return START_POWER_GLITCH;
    case ESP_RST_DEEPSLEEP:  return START_DEEP_SLEEP;
    case ESP_RST_USB:        return START_USB;
    case ESP_RST_JTAG:       return START_JTAG;
    case ESP_RST_EFUSE:      return START_EFUSE;
    case ESP_RST_SDIO:
    case ESP_RST_UNKNOWN:
    default:                 return START_UNKNOWN;
    }
}

void panel_start_report(void)
{
    s_start = start_keep_begin(&s_keep, reason(),
                               (uint32_t)esp_rom_get_reset_reason(0),
                               c6_link_bt_off());
    char line[START_REASON_LINE];
    start_reason_line(&s_start, RCBENCH_VERSION_STRING, now_ms() / 1000u,
                      line, sizeof(line));
    char alert[ALERT_MAX];
    if (!start_reason_alert(s_start.reason, alert, sizeof(alert))) {
        ESP_LOGI(TAG, "%s", line);
        return;
    }
    ESP_LOGW(TAG, "%s", line);
    /* A build that went back is told by the trial's line, which names the
     * builds; the reason is in the fault log either way. */
    if (s_boot_alert[0] == '\0') {
        snprintf(s_boot_alert, sizeof(s_boot_alert), "%s", alert);
    }
}

const char *panel_start_note(bool mounted)
{
    static char line[START_REASON_LINE];
    if (!start_note_due(&s_note, mounted)) {
        return NULL;
    }
    start_reason_line(&s_start, RCBENCH_VERSION_STRING, now_ms() / 1000u,
                      line, sizeof(line));
    return line;
}

void panel_start_noted(bool written, bool no_card)
{
    start_note_took(&s_note, written, no_card);
    if (written) {
        start_keep_clear(&s_keep);
    }
}
