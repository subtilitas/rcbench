/**
 * @file node_strip_rmt.c
 * @brief The LED strip's hardware on the ES3C28P (node_strip_hw.h) and
 *        the `strip` task that updates it 25 times a second.
 *
 * The RMT (Remote Control Transceiver) TX channel drives IO44 at 20MHz
 * resolution (0.05µs a tick) with DMA (direct memory access) on: the
 * encoder writes its symbols into a DMA buffer of 1,024 symbols (4,096B),
 * and the CPU refills nothing during the frame.  A board whose RMT gives
 * no DMA channel takes one RMT memory block of 48 symbols, refilled by
 * interrupt.  The encoder sends the bytes MSB (most significant bit) first
 * with the WS2812B's bit times, then a reset:
 *
 * | Symbol | High | Low |
 * | --- | --- | --- |
 * | bit 0 | 0.40µs (8 ticks) | 0.85µs (17 ticks) |
 * | bit 1 | 0.80µs (16 ticks) | 0.45µs (9 ticks) |
 * | reset | none | 300µs (2 x 3,000 ticks) |
 *
 * A bit is 1.25µs, 800kHz; a frame of 28 LEDs is 672 bits, 840µs, plus
 * 300µs of reset: 1.14ms.  The line idles low.
 *
 * `strip` runs at priority 3: over `disp` (2), so a frame of the display
 * (up to 50.5ms of SPI) does not hold an update back, and under the BLE
 * tasks and `pwr`.  Each tick reads LIGHT (node_set_vals()), takes the
 * inputs under the values' lock (node_vals_light()), builds and sends a
 * frame; rmt_transmit() queues it and returns, so the tick does not wait
 * out the 1.14ms on the wire.  The task's stack is STRIP_STACK bytes;
 * `strip` on the console prints what is left of it.
 *
 * Going down: go_down() (CONTROL OFF and SLEEP, the console's `off` and
 * `sleep`) and every esp_restart() (the firmware update's restart, through
 * the shutdown handler) call node_strip_off() first: an all-off frame and
 * its end, up to 3 tries of at most 2 x 5ms, then IO44 let go.  When all
 * tries fail the node logs it and goes down anyway.  A panic, a watchdog
 * reset or a brownout runs no handler; the strip is dark again at the next
 * start's all-off frame.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_BOARD_DISPLAY

#include <stdlib.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/rmt_tx.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "node_light.h"
#include "node_store.h"
#include "node_strip.h"
#include "node_strip_hw.h"
#include "node_vals.h"

/** @brief The channel's clock and the bit times in its ticks. @{ */
#define RMT_HZ     20000000u
#define T0H_TICKS  8u     /**< 0.40µs */
#define T0L_TICKS 17u     /**< 0.85µs */
#define T1H_TICKS 16u     /**< 0.80µs */
#define T1L_TICKS  9u     /**< 0.45µs */
#define RES_HALF 3000u    /**< half the 300µs reset */
/** @} */
/** @brief The channel's memory: DMA buffer, else one RMT block. @{ */
#define MEM_DMA   1024u
#define MEM_BLOCK   48u
/** @} */
/** @brief How long a send waits for the frame before, ms: 1.14ms on the
 *  wire. */
#define WAIT_MS 5
/** @brief The task. @{ */
#define STRIP_STACK 3072u  /**< bytes */
#define STRIP_PRIO     3   /**< over `disp`, under the BLE tasks and `pwr` */
/** @} */
/** @brief How long node_strip_off() waits for `strip`'s update to end, ms:
 *  an update takes at most 2 waits of WAIT_MS. */
#define OFF_LOCK_MS 50

/** @brief The log's tag. */
static const char *TAG = "strip";

/** @brief The encoder: the bytes, then the reset. */
typedef struct {
    rmt_encoder_t        base;   /**< the callbacks */
    rmt_encoder_handle_t bytes;  /**< the bytes encoder */
    rmt_encoder_handle_t copy;   /**< the copy encoder for the reset */
    int                  state;  /**< 0 bytes, 1 reset */
    rmt_symbol_word_t    reset;  /**< the reset symbol */
} strip_enc_t;

static rmt_channel_handle_t s_ch;    /**< the channel, NULL when stopped */
static rmt_encoder_handle_t s_enc;   /**< its encoder */
static uint8_t s_buf[LS_FRAME_BYTES]; /**< the payload while it goes out */
static TaskHandle_t s_task;          /**< `strip` */
static SemaphoreHandle_t s_lock;     /**< one update or node_strip_off() at a time */

/**
 * @brief Encode the bytes, then the reset (an rmt_encoder_t callback).
 * @param enc  The encoder.
 * @param ch   The channel.
 * @param data The bytes.
 * @param size Their count.
 * @param st   Receives the session's state.
 * @return Symbols written.
 */
static size_t enc_encode(rmt_encoder_t *enc, rmt_channel_handle_t ch,
                         const void *data, size_t size,
                         rmt_encode_state_t *st)
{
    strip_enc_t *e = __containerof(enc, strip_enc_t, base);
    rmt_encode_state_t part = RMT_ENCODING_RESET;
    unsigned out = RMT_ENCODING_RESET;
    size_t n = 0;
    if (e->state == 0) {
        n += e->bytes->encode(e->bytes, ch, data, size, &part);
        if ((part & RMT_ENCODING_COMPLETE) != 0) {
            e->state = 1;
        }
        if ((part & RMT_ENCODING_MEM_FULL) != 0) {
            *st = RMT_ENCODING_MEM_FULL;
            return n;
        }
    }
    n += e->copy->encode(e->copy, ch, &e->reset, sizeof e->reset, &part);
    if ((part & RMT_ENCODING_COMPLETE) != 0) {
        e->state = 0;
        out |= RMT_ENCODING_COMPLETE;
    }
    if ((part & RMT_ENCODING_MEM_FULL) != 0) {
        out |= RMT_ENCODING_MEM_FULL;
    }
    *st = (rmt_encode_state_t)out;
    return n;
}

/**
 * @brief Reset the encoder (an rmt_encoder_t callback).
 * @param enc The encoder.
 * @return ESP_OK.
 */
static esp_err_t enc_reset(rmt_encoder_t *enc)
{
    strip_enc_t *e = __containerof(enc, strip_enc_t, base);
    (void)rmt_encoder_reset(e->bytes);
    (void)rmt_encoder_reset(e->copy);
    e->state = 0;
    return ESP_OK;
}

/**
 * @brief Delete the encoder (an rmt_encoder_t callback).
 * @param enc The encoder.
 * @return ESP_OK.
 */
static esp_err_t enc_del(rmt_encoder_t *enc)
{
    strip_enc_t *e = __containerof(enc, strip_enc_t, base);
    if (e->bytes != NULL) {
        (void)rmt_del_encoder(e->bytes);
    }
    if (e->copy != NULL) {
        (void)rmt_del_encoder(e->copy);
    }
    free(e);
    return ESP_OK;
}

/**
 * @brief The WS2812B encoder.
 * @return The encoder, NULL without memory.
 */
static rmt_encoder_handle_t enc_new(void)
{
    strip_enc_t *e = rmt_alloc_encoder_mem(sizeof *e);
    if (e == NULL) {
        return NULL;
    }
    memset(e, 0, sizeof *e);
    e->base.encode = enc_encode;
    e->base.reset = enc_reset;
    e->base.del = enc_del;
    const rmt_bytes_encoder_config_t bc = {
        .bit0 = { .level0 = 1, .duration0 = T0H_TICKS,
                  .level1 = 0, .duration1 = T0L_TICKS },
        .bit1 = { .level0 = 1, .duration0 = T1H_TICKS,
                  .level1 = 0, .duration1 = T1L_TICKS },
        .flags.msb_first = 1,
    };
    rmt_copy_encoder_config_t cc;   /* no fields on every target */
    memset(&cc, 0, sizeof cc);
    e->reset = (rmt_symbol_word_t){ .level0 = 0, .duration0 = RES_HALF,
                                    .level1 = 0, .duration1 = RES_HALF };
    if (rmt_new_bytes_encoder(&bc, &e->bytes) != ESP_OK
        || rmt_new_copy_encoder(&cc, &e->copy) != ESP_OK) {
        (void)enc_del(&e->base);
        return NULL;
    }
    return &e->base;
}

/**
 * @brief The TX channel on IO44.
 * @param dma With DMA.
 * @return ESP_OK when the channel is made.
 */
static esp_err_t chan_new(bool dma)
{
    const rmt_tx_channel_config_t cfg = {
        .gpio_num = NODE_PIN_STRIP,
        .clk_src = RMT_CLK_SRC_DEFAULT,
        .resolution_hz = RMT_HZ,
        .mem_block_symbols = dma ? MEM_DMA : MEM_BLOCK,
        .trans_queue_depth = 2,
        .flags.with_dma = dma ? 1u : 0u,
    };
    return rmt_new_tx_channel(&cfg, &s_ch);
}

bool strip_hw_init(void)
{
    static bool s_told;   /**< a failure is logged once */
    if (s_ch != NULL) {
        return true;
    }
    const bool dma = chan_new(true) == ESP_OK;
    if (!dma && chan_new(false) != ESP_OK) {
        s_ch = NULL;
    }
    if (s_ch != NULL && s_enc == NULL) {
        s_enc = enc_new();
    }
    if (s_ch == NULL || s_enc == NULL || rmt_enable(s_ch) != ESP_OK) {
        if (!s_told) {
            ESP_LOGE(TAG, "no RMT channel on IO%d", NODE_PIN_STRIP);
            s_told = true;
        }
        if (s_ch != NULL) {
            (void)rmt_del_channel(s_ch);
            s_ch = NULL;
        }
        return false;
    }
    ESP_LOGI(TAG, "IO%d: RMT channel %s", NODE_PIN_STRIP,
             dma ? "with DMA" : "without DMA");
    return true;
}

bool strip_hw_send(const uint8_t *grb, size_t len)
{
    if (s_ch == NULL || s_enc == NULL || len != sizeof s_buf
        || rmt_tx_wait_all_done(s_ch, WAIT_MS) != ESP_OK) {
        return false;
    }
    memcpy(s_buf, grb, sizeof s_buf);
    const rmt_transmit_config_t tc = { .loop_count = 0 };
    return rmt_transmit(s_ch, s_enc, s_buf, sizeof s_buf, &tc) == ESP_OK;
}

bool strip_hw_flush(void)
{
    return s_ch != NULL && rmt_tx_wait_all_done(s_ch, WAIT_MS) == ESP_OK;
}

void strip_hw_stop(void)
{
    if (s_ch == NULL) {
        return;
    }
    (void)rmt_tx_wait_all_done(s_ch, WAIT_MS);
    (void)rmt_disable(s_ch);
    (void)rmt_del_channel(s_ch);
    s_ch = NULL;
    (void)gpio_reset_pin(NODE_PIN_STRIP);
    (void)gpio_set_direction(NODE_PIN_STRIP, GPIO_MODE_INPUT);
    (void)gpio_set_pull_mode(NODE_PIN_STRIP, GPIO_PULLDOWN_ONLY);
    ESP_LOGI(TAG, "IO%d let go: LIGHT OFF", NODE_PIN_STRIP);
}

/**
 * @brief `strip`: the all-off frame, then an update every NL_TICK_MS.
 * @param arg Unused.
 */
static void strip_task(void *arg)
{
    (void)arg;
    (void)node_strip_begin();
    TickType_t wake = xTaskGetTickCount();
    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(NL_TICK_MS));
        nst_vals_t v;
        node_set_vals(&v);
        ls_input_t in;
        node_vals_light(&in);
        (void)xSemaphoreTake(s_lock, portMAX_DELAY);
        node_strip_tick(v.light, &in, (uint32_t)(node_us() / 1000u));
        (void)xSemaphoreGive(s_lock);
    }
}

void node_strip_off(void)
{
    /* The lock is kept: `strip` waits on it until the sleep or the
     * restart, and node_strip_quiesce() stops its updates anyway. */
    if (s_lock != NULL
        && xSemaphoreTake(s_lock, pdMS_TO_TICKS(OFF_LOCK_MS)) != pdTRUE) {
        ESP_LOGW(TAG, "update still running; going dark anyway");
    }
    if (node_strip_quiesce()) {
        ESP_LOGI(TAG, "dark, IO%d let go", NODE_PIN_STRIP);
    } else {
        ESP_LOGE(TAG, "no all-off frame went out in %u tries; the strip may "
                 "stay lit until its 5V goes", (unsigned)NS_DOWN_TRIES);
    }
}

/** @brief esp_restart()'s shutdown handler: the strip dark first. */
static void strip_shutdown(void)
{
    node_strip_off();
}

void node_strip_start(void)
{
    s_lock = xSemaphoreCreateMutex();
    if (s_lock == NULL) {
        ESP_LOGE(TAG, "no lock: the strip stays off");
        return;
    }
    (void)esp_register_shutdown_handler(strip_shutdown);
    if (xTaskCreate(strip_task, "strip", STRIP_STACK, NULL, STRIP_PRIO,
                    &s_task) != pdPASS) {
        s_task = NULL;
        ESP_LOGE(TAG, "the strip task did not start");
    }
}

unsigned node_strip_stack_free(void)
{
    return s_task != NULL ? (unsigned)uxTaskGetStackHighWaterMark(s_task) : 0u;
}

#endif /* NODE_BOARD_DISPLAY */
