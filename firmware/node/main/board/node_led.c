/**
 * @file node_led.c
 * @brief The C6-Zero's status LED, its WS2812 on GPIO8 (node_board.h):
 *        the `led` task steps the LED's rules (ncore_led.h) every
 *        NCORE_LED_STEP_MS and sends a frame when the colour changes.
 *
 * The RMT (Remote Control Transceiver) TX channel drives GPIO8 at 20MHz
 * (0.05µs a tick) from one RMT memory block of 48 symbols: a frame is 24
 * bits, 24 symbols, so the block holds it whole and nothing refills it.
 * The bit times are the LED strip's (node_strip_rmt.c):
 *
 * | Symbol | High | Low |
 * | --- | --- | --- |
 * | bit 0 | 0.40µs (8 ticks) | 0.85µs (17 ticks) |
 * | bit 1 | 0.80µs (16 ticks) | 0.45µs (9 ticks) |
 *
 * A frame is 30µs on the wire.  The line idles low; frames are at least
 * one step, 25ms, apart, far over the WS2812's reset of 280µs, so no reset
 * symbol is sent.  rmt_transmit() queues a frame and returns: the step
 * waits for nothing but the frame before it, which ended 25ms earlier.
 *
 * `led` runs at priority 1, under the `node` task, the BLE tasks and
 * `ota`, with a stack of LED_STACK bytes.  A failed send is sent again
 * at the next step.
 *
 * Going down: go_down() (CONTROL's SLEEP and OFF, the console's `sleep`
 * and `off`, the sleep policy) and every esp_restart() (the firmware
 * update's restart, through the shutdown handler) call node_led_off()
 * first: `led` ends, an all-off frame goes out, the channel is deleted
 * and GPIO8 is driven low and held through deep sleep, so the LED's data
 * input sees a steady low and no edge.  The next start lets the hold go.
 * A panic, a watchdog reset or a brownout runs no handler; the LED shows
 * its last colour until the next start's first frame.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_BOARD_LED

#include <stdatomic.h>
#include <string.h>

#include "devota.h"
#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "ncore_led.h"

/** @brief The channel's clock and the bit times in its ticks. @{ */
#define RMT_HZ     20000000u
#define T0H_TICKS  8u     /**< 0.40µs */
#define T0L_TICKS 17u     /**< 0.85µs */
#define T1H_TICKS 16u     /**< 0.80µs */
#define T1L_TICKS  9u     /**< 0.45µs */
/** @} */
/** @brief The channel's memory: one RMT block, symbols. */
#define MEM_BLOCK 48u
/** @brief How long a send waits for the frame before, ms: 30µs on the
 *  wire. */
#define WAIT_MS 5
/** @brief The task. @{ */
#define LED_STACK 2560u  /**< bytes */
#define LED_PRIO     1   /**< under `node`, the BLE tasks and `ota` */
/** @} */
/** @brief How long node_led_off() waits for a step to end, ms. */
#define OFF_LOCK_MS 100
/** @brief The WS2812 reset: a low of 280µs or more ends a frame;
 *  300µs keep the all-off frame apart from a lit one sent just
 *  before. */
#define RESET_US 300u

/** @brief The log's tag. */
static const char *TAG = "led";

static rmt_channel_handle_t s_ch;   /**< the channel, NULL when stopped */
static rmt_encoder_handle_t s_enc;  /**< the bytes encoder */
static uint8_t s_buf[3];            /**< the frame while it goes out */
static SemaphoreHandle_t s_lock;    /**< one step or node_led_off() at a time */
static atomic_bool s_down;          /**< node_led_off() ran: `led` ends */

/**
 * @brief The channel on GPIO8 and its encoder, enabled; the line low
 *        first, then the last sleep's hold let go.
 * @return true when the channel runs.
 */
static bool hw_init(void)
{
    const gpio_config_t io = {
        .pin_bit_mask = 1ull << NODE_PIN_LED,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_set_level(NODE_PIN_LED, 0);
    (void)gpio_config(&io);
    (void)gpio_hold_dis(NODE_PIN_LED);

    const rmt_tx_channel_config_t cfg = {
        .gpio_num = NODE_PIN_LED,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RMT_HZ,
        .mem_block_symbols = MEM_BLOCK,
        .trans_queue_depth = 1,
    };
    const rmt_bytes_encoder_config_t bc = {
        .bit0 = { .level0 = 1, .duration0 = T0H_TICKS,
                  .level1 = 0, .duration1 = T0L_TICKS },
        .bit1 = { .level0 = 1, .duration0 = T1H_TICKS,
                  .level1 = 0, .duration1 = T1L_TICKS },
        .flags.msb_first = 1,
    };
    if (rmt_new_tx_channel(&cfg, &s_ch) != ESP_OK) {
        s_ch = NULL;
    } else if (rmt_new_bytes_encoder(&bc, &s_enc) != ESP_OK
               || rmt_enable(s_ch) != ESP_OK) {
        if (s_enc != NULL) {
            (void)rmt_del_encoder(s_enc);
            s_enc = NULL;
        }
        (void)rmt_del_channel(s_ch);
        s_ch = NULL;
    }
    if (s_ch == NULL) {
        ESP_LOGE(TAG, "no RMT channel on GPIO%d: the LED stays dark",
                 NODE_PIN_LED);
        return false;
    }
    return true;
}

/**
 * @brief Send one colour.
 * @param c The colour.
 * @return true when the frame was queued.
 */
static bool hw_send(ncore_led_color_t c)
{
    uint8_t rgb[3];
    ncore_led_rgb(c, rgb);
    if (s_ch == NULL || rmt_tx_wait_all_done(s_ch, WAIT_MS) != ESP_OK) {
        return false;
    }
#if NODE_LED_GRB
    s_buf[0] = rgb[1];
    s_buf[1] = rgb[0];
#else
    s_buf[0] = rgb[0];
    s_buf[1] = rgb[1];
#endif
    s_buf[2] = rgb[2];
    const rmt_transmit_config_t tc = { .loop_count = 0 };
    return rmt_transmit(s_ch, s_enc, s_buf, sizeof s_buf, &tc) == ESP_OK;
}

/**
 * @brief `led`: a step every NCORE_LED_STEP_MS, a frame on each change;
 *        the first step sends whatever it shows, an all-off frame
 *        included.
 * @param arg Unused.
 */
static void led_task(void *arg)
{
    (void)arg;
    ncore_led_t led;
    ncore_led_init(&led);
    int last = -1;
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        devota_view_t u;
        devota_view(&u);
        const ncore_led_in_t in = {
            .linked = node_ble_linked(),
            .advertising = node_ble_advertising(),
            .key_wait = u.st == BLEOTA_DEV_CONFIRM,
        };
        const ncore_led_color_t c =
            ncore_led_step(&led, &in, (uint32_t)(node_us() / 1000u));
        (void)xSemaphoreTake(s_lock, portMAX_DELAY);
        if (atomic_load(&s_down)) {
            (void)xSemaphoreGive(s_lock);
            vTaskDelete(NULL);
        }
        if ((int)c != last) {
            last = hw_send(c) ? (int)c : -1;
        }
        (void)xSemaphoreGive(s_lock);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(NCORE_LED_STEP_MS));
    }
}

void node_led_off(void)
{
    if (s_lock == NULL) {
        return;
    }
    const bool locked = xSemaphoreTake(s_lock, pdMS_TO_TICKS(OFF_LOCK_MS))
                        == pdTRUE;
    if (atomic_exchange(&s_down, true)) {
        if (locked) {
            (void)xSemaphoreGive(s_lock);
        }
        return;   /* ran before: the line is held low already */
    }
    /* The last frame may have ended just now: the reset low first, so
     * the all-off frame is a frame of its own, not the lit one's tail. */
    if (s_ch != NULL) {
        (void)rmt_tx_wait_all_done(s_ch, WAIT_MS);
    }
    esp_rom_delay_us(RESET_US);
    const bool dark = hw_send(NCORE_LED_OFF) && s_ch != NULL
                      && rmt_tx_wait_all_done(s_ch, WAIT_MS) == ESP_OK;
    if (s_ch != NULL) {
        (void)rmt_disable(s_ch);
        (void)rmt_del_channel(s_ch);
        s_ch = NULL;
    }
    /* Driven low with no pull: a pull-up against the low would draw
     * 3.3V over the pad's pull resistor all through the sleep. */
    const gpio_config_t io = {
        .pin_bit_mask = 1ull << NODE_PIN_LED,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
    };
    (void)gpio_set_level(NODE_PIN_LED, 0);
    (void)gpio_config(&io);
    (void)gpio_set_level(NODE_PIN_LED, 0);
    (void)gpio_hold_en(NODE_PIN_LED);
    if (dark) {
        ESP_LOGI(TAG, "dark, GPIO%d held low", NODE_PIN_LED);
    } else {
        ESP_LOGW(TAG, "no all-off frame went out; GPIO%d held low",
                 NODE_PIN_LED);
    }
    /* `led` ends at its next step. */
    if (locked) {
        (void)xSemaphoreGive(s_lock);
    }
}

/** @brief esp_restart()'s shutdown handler: the LED dark first. */
static void led_shutdown(void)
{
    node_led_off();
}

void node_led_start(void)
{
    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
        ESP_LOGE(TAG, "no lock: the LED stays dark");
        return;
    }
    if (!hw_init()) {
        return;
    }
    (void)esp_register_shutdown_handler(led_shutdown);
    if (xTaskCreate(led_task, "led", LED_STACK, NULL, LED_PRIO, NULL)
        != pdPASS) {
        ESP_LOGE(TAG, "the LED task did not start");
    }
}

#endif /* NODE_BOARD_LED */
