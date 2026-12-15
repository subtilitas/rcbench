/**
 * @file c6_link.h
 * @brief The SDIO (Secure Digital input/output) link to the board's
 *        ESP32-C6, shared by Wi-Fi and Bluetooth LE.
 *
 * The ESP32-P4 has no radio: the 7-inch display board from Waveshare
 * carries an ESP32-C6 on SDIO slot 1, and esp_hosted carries the esp_wifi
 * calls (through esp_wifi_remote) and the HCI (host controller interface)
 * packets of Bluetooth LE to it.  This component brings that link up once,
 * reports the C6's firmware version, and turns a failure of the link into a
 * failed start instead of a restart of the panel.  Every caller goes
 * through one mutex, so the first start's reset of the C6 happens once,
 * whichever task asks first.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef RCBENCH_C6_LINK_H
#define RCBENCH_C6_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "fw_c6.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The C6's esp_hosted firmware version, as the C6 reports it. */
typedef struct {
    uint8_t major; /**< major number */
    uint8_t minor; /**< minor number */
    uint8_t patch; /**< patch number */
    int32_t build; /**< the build field of its answer: FW_C6_BUILD for this
                        tree's rcbench build, -1 for esp_hosted's own */
} c6_link_version_t;

/**
 * @brief Bring the link to the C6 up.
 *
 * Wi-Fi calls it before esp_wifi_init(), Bluetooth LE before the host
 * stack starts.  The calls take one mutex: a second caller waits until the
 * first call has ended, then gets its result at once.  The first call
 * creates the default event loop when nobody has, resets the C6 (EN low
 * for 10ms, then a fixed 1,500ms, CONFIG_ESP_HOSTED_SDIO_RESET_DELAY_MS),
 * starts it as an SDIO card and waits for its start event, polling every
 * 200ms.  A C6 that starts as a card and sends no start event is reset
 * again after 50 and after 100 polls; the call returns after about 25s.  A
 * C6 that does not start as a card ends the call after the card's
 * start-up, at least 1,500ms.  Then esp_hosted's TRANSPORT_UP event is
 * awaited for at most 1,000ms.  The first call logs the internal RAM free
 * and the largest DMA-capable block before the start and after the link
 * came up.  The C6's firmware version is asked for and
 * logged once, at the first call with the link up; a C6 that does not
 * answer the request costs 1s more, once.  Later calls with the link up
 * return without a reset.
 *
 * @return ESP_OK with the link up; ESP_FAIL when the C6 did not answer,
 *         when the default event loop or the handlers of esp_hosted's
 *         events cannot be set up, and on every call once the link has
 *         failed, until the panel restarts.  A C6 that did not answer is
 *         held in reset; before Wi-Fi first came up in a start with
 *         Bluetooth LE that owes the retry restart (c6_link_retry_owed()).
 */
esp_err_t c6_link_up(void);

/**
 * @brief Whether the link has failed since the panel started.
 *
 * @return true after the C6 did not answer or esp_hosted reported a failed
 *         SDIO link; callable from any task, takes no lock.
 */
bool c6_link_failed(void);

/**
 * @brief The C6's firmware version, once c6_link_up() has asked for it.
 *
 * @param v Receives the version; untouched when the result is false.
 * @return true when the C6 answered the version request; false before the
 *         first c6_link_up() with the link up, and when the C6's firmware
 *         did not answer it.  Callable from any task.
 */
bool c6_link_version(c6_link_version_t *v);

/**
 * @brief Why the link failed (fw_c6_link_judge()).
 * @return FW_C6_LINK_OK while it has not failed; FW_C6_LINK_NO_RAM when its
 *         start found under FW_C6_LINK_RAM_MIN bytes of DMA-capable
 *         internal RAM in one block; callable from any task
 */
fw_c6_link_t c6_link_why(void);

/**
 * @brief Whether Bluetooth LE stays off in this start: the start is the
 *        restart a failed link owed (c6_link_retry_owed()).
 *
 * The first call reads the mark c6_link_retry_mark() left and clears it,
 * so the start after this one tries Bluetooth LE again.
 *
 * @return true in the retry restart's session
 */
bool c6_link_bt_off(void);

/**
 * @brief Wi-Fi's esp_wifi_start() succeeded: from here a failed link holds
 *        the C6 in reset and owes no restart.  Callable from any task.
 */
void c6_link_wifi_started(void);

/**
 * @brief Whether a failed link owes the retry restart: the link failed
 *        before Wi-Fi first came up, in a start with Bluetooth LE
 *        (fw_c6_on_link_fail()).  The C6 is held in reset meanwhile.
 * @return true from that failure on
 */
bool c6_link_retry_owed(void);

/**
 * @brief Leave the mark that makes the next start the retry restart:
 *        called right before esp_restart().
 */
void c6_link_retry_mark(void);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_C6_LINK_H */
