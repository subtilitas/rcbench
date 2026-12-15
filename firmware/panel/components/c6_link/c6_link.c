/**
 * @file c6_link.c
 * @brief The SDIO (Secure Digital input/output) link to the board's
 *        ESP32-C6 through esp_hosted, for Wi-Fi and Bluetooth LE.
 *
 * See c6_link.h.
 *
 * The link: SDIO slot 1, 4 data lines at 40MHz, the pins of board_pins.h
 * (BOARD_C6_*), which esp_hosted reads from sdkconfig.defaults; the checks
 * below fail the build when the two differ.  esp_hosted sets up its 6 tasks
 * and the SDMMC (SD/MMC host) controller before app_main(); it resets and
 * talks to the C6 from the first c6_link_up() on.  Between Wi-Fi sessions
 * the C6's Wi-Fi is off (esp_wifi_deinit() on the C6); the C6 stays powered
 * and is not reset again until the panel restarts.  A link that fails, at
 * the first start or later, holds the C6 in reset.  A failure before Wi-Fi
 * first came up in a start with Bluetooth LE owes one restart of the panel
 * with Bluetooth LE off (fw_c6_on_link_fail(), the mark below); every other
 * failure holds the C6 in reset until the panel restarts.
 *
 * SPDX-License-Identifier: MIT
 */

#include "c6_link.h"

#include <stdatomic.h>

#include "board_pins.h"
#include "driver/gpio.h"
#include "esp_attr.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_hosted.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "fw_c6.h"
#include "sdkconfig.h"

_Static_assert(CONFIG_ESP_HOSTED_SDIO_SLOT == BOARD_C6_SLOT, "C6 slot");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_BUS_WIDTH == BOARD_C6_WIDTH, "C6 width");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_CLOCK_FREQ_KHZ == BOARD_C6_FREQ_KHZ,
               "C6 clock");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_PIN_CLK == BOARD_C6_PIN_CLK, "C6 CLK");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_PIN_CMD == BOARD_C6_PIN_CMD, "C6 CMD");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_PIN_D0 == BOARD_C6_PIN_D0, "C6 D0");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_PIN_D1 == BOARD_C6_PIN_D1, "C6 D1");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_PIN_D2 == BOARD_C6_PIN_D2, "C6 D2");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_PIN_D3 == BOARD_C6_PIN_D3, "C6 D3");
_Static_assert(CONFIG_ESP_HOSTED_SDIO_GPIO_RESET_SLAVE == BOARD_C6_PIN_EN,
               "C6 EN");
_Static_assert(BOARD_C6_SLOT != BOARD_SD_SLOT, "the SD card's slot");

/*
 * With this option esp_hosted creates its tasks with xTaskCreateStatic(),
 * which the wrap below does not see: its 6 tasks at priority 23 would run
 * on either core, core 1 with the control task included.
 */
#if CONFIG_ESP_HOSTED_DFLT_TASK_FROM_SPIRAM
#error "CONFIG_ESP_HOSTED_DFLT_TASK_FROM_SPIRAM: esp_hosted's tasks escape the core 0 wrap"
#endif

/**
 * @brief How long c6_link_up() waits for esp_hosted's TRANSPORT_UP event
 * after esp_hosted_connect_to_slave() has returned, in ms.  esp_hosted
 * posts the event before its connect returns on a C6 that answered, so the
 * wait covers the event loop's delivery only.
 */
#define C6_LINK_UP_WAIT_MS 1000u

/** @brief The poll period of that wait, in ms. */
#define C6_LINK_UP_POLL_MS 10u

/** @brief Log tag. */
static const char *TAG = "c6";

static atomic_bool s_failed;   /**< the link has failed since start-up */
static atomic_bool s_up;       /**< esp_hosted reported the link up */
static atomic_bool s_ver_ok;   /**< s_ver holds the C6's answer */
static bool        s_handlers; /**< under s_lock: event handlers registered */
static bool        s_once;     /**< under s_lock: the version asked for */
static c6_link_version_t s_ver; /**< the C6's version, once s_ver_ok */
static atomic_bool s_wifi_up;  /**< esp_wifi_start() succeeded once */
static atomic_bool s_retry;    /**< a failure owes the retry restart */
static atomic_int  s_why;      /**< fw_c6_link_t of the failure */
/** @brief How this start began: 0 not read yet, else fw_c6_boot_t + 1. */
static atomic_int  s_boot;

/**
 * @brief The retry restart's mark: in internal RAM that esp_restart()
 *        keeps and a power-up leaves as the cells come up
 *        (fw_c6_mark_take() reads it once per start and clears it).
 */
static __NOINIT_ATTR fw_c6_mark_t s_mark;

/** @brief The mutex every c6_link_up() takes; created at its first call. */
static SemaphoreHandle_t s_lock;
/** @brief s_lock's memory: no heap allocation that can fail. */
static StaticSemaphore_t s_lock_mem;
/** @brief Guards the creation of s_lock against two first callers. */
static portMUX_TYPE s_lock_mux = portMUX_INITIALIZER_UNLOCKED;

/**
 * @brief The linker's name for ESP-IDF's xTaskCreatePinnedToCore().
 *
 * @param fn     The task's function.
 * @param name   Its name.
 * @param stack  Its stack in bytes.
 * @param arg    Its argument.
 * @param prio   Its priority.
 * @param handle Receives its handle; may be NULL.
 * @param core   0, 1 or tskNO_AFFINITY.
 * @return pdPASS, or what ESP-IDF returns for a task it could not create.
 */
BaseType_t __real_xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name,
                                          const uint32_t stack, void *arg,
                                          UBaseType_t prio,
                                          TaskHandle_t *handle,
                                          const BaseType_t core);

/**
 * @brief Create a task on core 0 when no core is given.
 *
 * Core 1 runs the control task, which owns STOP and the heartbeat, and the
 * run log task below it; nothing of the radio's runs there.  esp_hosted
 * creates its 6 tasks (SDIO receive buffer, read, process, write; RPC
 * (remote procedure call) receive and send) at priority 23 with no core
 * given, which on its own lets them take core 1 from the control task at
 * priority 10.  The link (CMakeLists.txt, --wrap) sends every
 * xTaskCreatePinnedToCore() of the image through here, xTaskCreate()
 * included: a task created with no core (tskNO_AFFINITY) runs on core 0,
 * and a task created for a given core stays on it.  xTaskCreateStatic() and
 * the xTaskCreate*WithCaps() calls do not come through here; esp_hosted
 * uses them only with CONFIG_ESP_HOSTED_DFLT_TASK_FROM_SPIRAM, which the
 * \#error above refuses.
 *
 * Not covered by the wrap: the SD card and the C6 share ESP-IDF's SDMMC
 * request mutex, which inherits priority.  While the run log task on
 * core 1 holds it for a card write and an esp_hosted task waits for it,
 * the run log task runs at 23 on core 1, above the control task.  The
 * control task's longest period under that load is not measured.
 *
 * @param fn     The task's function.
 * @param name   Its name.
 * @param stack  Its stack in bytes.
 * @param arg    Its argument.
 * @param prio   Its priority.
 * @param handle Receives its handle; may be NULL.
 * @param core   0, 1 or tskNO_AFFINITY.
 * @return pdPASS, or what ESP-IDF returns for a task it could not create.
 */
BaseType_t __wrap_xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name,
                                          const uint32_t stack, void *arg,
                                          UBaseType_t prio,
                                          TaskHandle_t *handle,
                                          const BaseType_t core)
{
    return __real_xTaskCreatePinnedToCore(fn, name, stack, arg, prio, handle,
                                          core == tskNO_AFFINITY ? 0 : core);
}

/**
 * @brief How this start began, read from the mark once per start.
 * @return FW_C6_BOOT_RETRY in the restart a failure owed
 */
static fw_c6_boot_t boot_mode(void)
{
    int b = atomic_load(&s_boot);
    if (b == 0) {
        static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
        taskENTER_CRITICAL(&mux);
        b = atomic_load(&s_boot);
        if (b == 0) {
            const bool sw = esp_reset_reason() == ESP_RST_SW;
            b = (int)fw_c6_mark_take(&s_mark, sw) + 1;
            atomic_store(&s_boot, b);
        }
        taskEXIT_CRITICAL(&mux);
    }
    return (fw_c6_boot_t)(b - 1);
}

/**
 * @brief Mark the link failed, once: log it and hold the C6 in reset; a
 *        failure before Wi-Fi first came up in a start with Bluetooth LE
 *        owes the retry restart (c6_link_retry_owed()).
 *
 * esp_hosted's tasks keep running after a failure.  A C6 that holds DAT1
 * (its interrupt line) low would keep esp_hosted's read task, priority 23
 * on core 0, failing and logging in a loop.  EN low holds the C6 in reset;
 * its SDIO pins let go, the 51kOhm pull-ups take DAT1 high, and the read
 * task waits.  The C6 stays in reset until the panel restarts.
 *
 * @param why  What failed, for the log.
 * @param kind Why, for the screens (c6_link_why()).
 */
static void link_failed(const char *why, fw_c6_link_t kind)
{
    if (atomic_exchange(&s_failed, true)) {
        return;
    }
    atomic_store(&s_why, (int)kind);
    (void)gpio_set_level(BOARD_C6_PIN_EN, 0);
    (void)gpio_set_direction(BOARD_C6_PIN_EN, GPIO_MODE_OUTPUT);
    const fw_c6_boot_t boot = boot_mode();
    if (fw_c6_on_link_fail(boot, atomic_load(&s_wifi_up))
        == FW_C6_FAIL_RETRY) {
        atomic_store(&s_retry, true);
        ESP_LOGE(TAG, "C6 %s before Wi-Fi came up: C6 held in reset; the "
                      "panel restarts once with Bluetooth off", why);
    } else {
        ESP_LOGE(TAG, "C6 %s%s: C6 held in reset, Wi-Fi and Bluetooth are "
                      "off until the panel restarts", why,
                 boot == FW_C6_BOOT_RETRY ? " in the restart with Bluetooth "
                                            "off" : "");
    }
}

/**
 * @brief esp_hosted's events: the link up, and a link that failed for good.
 *
 * esp_hosted posts ESP_HOSTED_EVENT_TRANSPORT_UP once, when the C6 has
 * sent its start event, and ESP_HOSTED_EVENT_TRANSPORT_FAILURE when the
 * SDIO transfers to the C6 have failed for good.  With
 * CONFIG_ESP_HOSTED_TRANSPORT_RESTART_ON_FAILURE off it does not restart
 * the panel; the users of the link see c6_link_failed() and end what they
 * run, and later starts fail at c6_link_up().
 *
 * @param arg  Unused.
 * @param base ESP_HOSTED_EVENT.
 * @param id   The event.
 * @param data Unused.
 */
static void on_hosted(void *arg, esp_event_base_t base, int32_t id,
                      void *data)
{
    (void)arg;
    (void)base;
    (void)data;
    if (id == ESP_HOSTED_EVENT_TRANSPORT_UP) {
        atomic_store(&s_up, true);
    } else if (id == ESP_HOSTED_EVENT_TRANSPORT_FAILURE) {
        link_failed("link failed", FW_C6_LINK_LOST);
    }
}

/**
 * @brief The default event loop, and on_hosted() for the two events,
 *        before the first connect.  Called under s_lock.
 * @return true when the loop runs and both handlers are registered.
 */
static bool handlers_once(void)
{
    if (s_handlers) {
        return true;
    }
    /* Wi-Fi creates the loop too; whoever comes second gets
     * ESP_ERR_INVALID_STATE, the loop being there. */
    const esp_err_t e = esp_event_loop_create_default();
    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "C6: no event loop: %s", esp_err_to_name(e));
        return false;
    }
    if (esp_event_handler_register(ESP_HOSTED_EVENT,
                                   ESP_HOSTED_EVENT_TRANSPORT_UP, on_hosted,
                                   NULL) != ESP_OK
        || esp_event_handler_register(ESP_HOSTED_EVENT,
                                      ESP_HOSTED_EVENT_TRANSPORT_FAILURE,
                                      on_hosted, NULL) != ESP_OK) {
        (void)esp_event_handler_unregister(ESP_HOSTED_EVENT,
                                           ESP_HOSTED_EVENT_TRANSPORT_UP,
                                           on_hosted);
        return false;
    }
    s_handlers = true;
    return true;
}

/**
 * @brief Wait for the TRANSPORT_UP event, at most C6_LINK_UP_WAIT_MS.
 * @return true when the link is up.
 */
static bool wait_up(void)
{
    for (uint32_t t = 0; t < C6_LINK_UP_WAIT_MS; t += C6_LINK_UP_POLL_MS) {
        if (atomic_load(&s_up)) {
            return true;
        }
        vTaskDelay(pdMS_TO_TICKS(C6_LINK_UP_POLL_MS));
    }
    return atomic_load(&s_up);
}

/**
 * @brief Once, at the first start with the link up: the C6's version.
 *        Called under s_lock.
 *
 * A C6 firmware that predates the version request answers it with an
 * error or not at all; the request then ends after esp_hosted's time-out
 * for it, 1s (GET_FWVERSION_TIMEOUT_SEC in rpc_wrap.c), once.
 */
static void version_once(void)
{
    esp_hosted_coprocessor_fwver_t v = { 0 };
    if (esp_hosted_get_coprocessor_fwversion(&v) == ESP_OK) {
        s_ver.major = (uint8_t)v.major1;
        s_ver.minor = (uint8_t)v.minor1;
        s_ver.patch = (uint8_t)v.patch1;
        s_ver.build = v.build;
        atomic_store(&s_ver_ok, true);
        ESP_LOGI(TAG, "C6: esp_hosted firmware %u.%u.%u build %ld (rcbench "
                      "build %d), host %u.%u.%u",
                 (unsigned)v.major1, (unsigned)v.minor1, (unsigned)v.patch1,
                 (long)v.build, FW_C6_BUILD,
                 (unsigned)ESP_HOSTED_VERSION_MAJOR_1,
                 (unsigned)ESP_HOSTED_VERSION_MINOR_1,
                 (unsigned)ESP_HOSTED_VERSION_PATCH_1);
    } else {
        ESP_LOGW(TAG, "C6: firmware version not reported, host %u.%u.%u",
                 (unsigned)ESP_HOSTED_VERSION_MAJOR_1,
                 (unsigned)ESP_HOSTED_VERSION_MINOR_1,
                 (unsigned)ESP_HOSTED_VERSION_PATCH_1);
    }
}

/**
 * @brief The link's mutex, created once whichever task comes first.
 * @return The mutex; never NULL (its memory is static).
 */
static SemaphoreHandle_t lock_once(void)
{
    taskENTER_CRITICAL(&s_lock_mux);
    if (s_lock == NULL) {
        s_lock = xSemaphoreCreateMutexStatic(&s_lock_mem);
    }
    taskEXIT_CRITICAL(&s_lock_mux);
    return s_lock;
}

/**
 * @brief c6_link_up()'s steps, under the mutex.
 * @return As c6_link_up().
 */
static esp_err_t link_up_locked(void)
{
    if (atomic_load(&s_failed)) {
        return ESP_FAIL;
    }
    if (!handlers_once()) {
        ESP_LOGE(TAG, "C6: no handler for the link's events");
        return ESP_FAIL;
    }
    const bool first = !atomic_load(&s_up);
    size_t dma0 = 0;
    if (first) {
        /* The card's start takes DMA-capable internal RAM (fw_c6.h,
         * FW_C6_LINK_RAM_MIN): what is there now goes to the console. */
        dma0 = heap_caps_get_largest_free_block(MALLOC_CAP_DMA
                                                | MALLOC_CAP_INTERNAL);
        ESP_LOGI(TAG, "C6: link start; internal RAM %u B free, largest "
                      "DMA block %u B",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                 (unsigned)dma0);
        if (dma0 < FW_C6_LINK_RAM_MIN) {
            ESP_LOGW(TAG, "C6: under %uB of DMA-capable internal RAM in "
                          "one block: the card's start may fail",
                     (unsigned)FW_C6_LINK_RAM_MIN);
        }
    }
    /* Its answer is ESP_OK whether or not the C6 came up; the event is
     * what tells. */
    (void)esp_hosted_connect_to_slave();
    if (!wait_up()) {
        const size_t dma1 = heap_caps_get_largest_free_block(
            MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
        const size_t low = (first && dma0 < dma1) ? dma0 : dma1;
        const fw_c6_link_t kind = fw_c6_link_judge(true, (uint32_t)low);
        link_failed(kind == FW_C6_LINK_NO_RAM
                        ? "start failed: not enough internal RAM"
                        : "did not answer", kind);
        return ESP_FAIL;
    }
    if (first) {
        ESP_LOGI(TAG, "C6: link up; internal RAM %u B free, largest DMA "
                      "block %u B",
                 (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                 (unsigned)heap_caps_get_largest_free_block(
                     MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    }
    if (!s_once) {
        s_once = true;
        version_once();
    }
    return atomic_load(&s_failed) ? ESP_FAIL : ESP_OK;
}

esp_err_t c6_link_up(void)
{
    SemaphoreHandle_t lock = lock_once();
    (void)xSemaphoreTake(lock, portMAX_DELAY);
    const esp_err_t e = link_up_locked();
    (void)xSemaphoreGive(lock);
    return e;
}

bool c6_link_failed(void)
{
    return atomic_load(&s_failed);
}

bool c6_link_version(c6_link_version_t *v)
{
    if (v == NULL || !atomic_load(&s_ver_ok)) {
        return false;
    }
    *v = s_ver;
    return true;
}

fw_c6_link_t c6_link_why(void)
{
    return (fw_c6_link_t)atomic_load(&s_why);
}

bool c6_link_bt_off(void)
{
    return boot_mode() == FW_C6_BOOT_RETRY;
}

void c6_link_wifi_started(void)
{
    atomic_store(&s_wifi_up, true);
}

bool c6_link_retry_owed(void)
{
    return atomic_load(&s_retry);
}

void c6_link_retry_mark(void)
{
    fw_c6_mark_set(&s_mark);
}
