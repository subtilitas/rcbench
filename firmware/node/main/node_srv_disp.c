/**
 * @file node_srv_disp.c
 * @brief The servo node's screen on the ES3C28P: the boot splash for 10s
 *        (node_srv_spl.h), then the overview; the `sdisp` task that
 *        reads the FT6336G every 20ms, takes the sense windows into the
 *        traces, and draws a frame of node_srv_draw.h every NSS_FRAME_MS
 *        (100ms) from a copy of the node's view of the IOmcu
 *        (node_srv_link_view()).
 *
 * The display is the node core's ILI9341V (nc_lcd.h).  shared/gfx draws
 * into a frame of 153,600 bytes in the PSRAM (pseudo-static RAM); a
 * gfx_damage record collects the rectangles written and only those go to
 * the display.  Without PSRAM or without the display the node runs on
 * without a screen: the link, the policy and the heartbeat are the `srv`
 * task's and wait on nothing here.
 *
 * The FT6336G sits alone on the board's I2C bus (IO16 SDA, IO15 SCL) at
 * 400kHz; the servo role has no INA228.  Its read is the node core's
 * (nc_touch.h), polled; the interrupt line is not used.
 *
 * An ARM from a central opens the ARM card (node_srv_ask.h): the screen
 * posts its 2s hold (node_srv_post_ask_hold()) or a press that ended
 * before it (node_srv_post_ask_release()), each with the card's number,
 * and arms nothing itself.
 *
 * The screen resets only what is its own, the traces' peaks, and writes
 * nothing to the IOmcu itself: its RAIL and PORT buttons go to `srv`
 * (node_srv_post_power()), an OFF on the press, an ON on the 2s hold's
 * event and on nothing else.  `srv` judges the ON and puts how it ended
 * into the view; a refused ON shows in the band for NSS_NOTE_MS.  Its
 * language is the linked panel's LANG, English without a panel.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "gfx_damage.h"
#include "nc_lcd.h"
#include "nc_touch.h"

#include "esp_system.h"
#include "nc_nvs.h"
#include "node.h"
#include "node_srv_bsec.h"
#include "node_srv_draw.h"
#include "node_srv_menu.h"
#include "node_srv_uiset.h"
#include "rcbench_version.h"
#include "node_srv_rail.h"
#include "node_srv_spl.h"
#include "node_srv_touch.h"
#include "node_srv_view.h"

/** @brief The task's period, ms, and its stack and priority. @{ */
#define SDISP_TICK_MS  20u   /**< the period */
#define SDISP_STACK  4096u   /**< bytes */
#define SDISP_PRIO      2    /**< under `srv` (10) and the BLE tasks */
/** @} */
/** @brief The touch controller's bus clock and one read's timeout. @{ */
#define TP_HZ         400000u
#define TP_TIMEOUT_MS 5        /**< one read's timeout, ms */
/** @} */
_Static_assert(pdMS_TO_TICKS(TP_TIMEOUT_MS) >= 1,
               "an I2C timeout under one tick ends every read");
/** @brief The controller's reset: low this long, then this long before the
 *         first read, as on the display node. @{ */
#define TP_RST_LOW_MS  10u
#define TP_RST_WAIT_MS 300u   /**< from the reset's end to the first read */
/** @} */

/** @brief The log's tag. */
static const char *TAG = "sdisp";

static atomic_int       s_lang;    /**< RCNODE_LANG_* from the last LANG */
static node_srv_view_t  s_v;       /**< the copy of the node's view */
static nss_trace_t      s_trace;   /**< the traces and peaks */
static nss_model_t      s_model;   /**< the model of the last frame */
static nss_view_t       s_draw;    /**< the drawing's memory */
static nss_touch_t      s_touch;   /**< the press */
static gfx_color_t     *s_fb;      /**< the frame */
static gfx_canvas_t     s_canvas;  /**< the canvas over it */
static gfx_damage_t     s_damage;  /**< what the drawing wrote */
static uint32_t         s_link_key; /**< nss_link_key() last seen */
static uint16_t         s_ask_key; /**< the ARM card's open bit and seq last seen */
static uint8_t          s_pw_seq;  /**< the view's pw_seq the screen took */
static uint32_t         s_note_ms; /**< when the shown note came */

void node_srv_disp_lang(uint8_t lang)
{
    atomic_store(&s_lang, lang == RCNODE_LANG_DE ? RCNODE_LANG_DE : RCNODE_LANG_EN);
}

/**
 * @brief The FT6336G: its reset, the board's I2C bus, the device.
 * @return true when it was added.
 */
static bool touch_init(void)
{
    const gpio_config_t rst = {
        .pin_bit_mask = 1ull << NODE_PIN_TP_RST,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_config(&rst);
    (void)gpio_set_level(NODE_PIN_TP_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(TP_RST_LOW_MS));
    (void)gpio_set_level(NODE_PIN_TP_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(TP_RST_WAIT_MS));
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NODE_PIN_SDA;
    bc.scl_io_num = NODE_PIN_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = 0;
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bc, &bus) != ESP_OK) {
        ESP_LOGE(TAG, "touch: the I2C bus on IO%d/IO%d did not start",
                 NODE_PIN_SDA, NODE_PIN_SCL);
        return false;
    }
    switch (nc_touch_add(bus, TP_HZ, TP_TIMEOUT_MS)) {
    case NC_TOUCH_OK:
        return true;
    case NC_TOUCH_SILENT:
        ESP_LOGW(TAG, "touch: no answer at 0x%02X", (unsigned)NODE_TP_ADDR);
        return true;
    default:
        ESP_LOGE(TAG, "touch: device not added");
        return false;
    }
}

/**
 * @brief One read of the first touch point.
 * @param x Receives the screen's x.
 * @param y Receives the screen's y.
 * @return true when a finger is on the glass.
 */
static bool touch_read(int *x, int *y)
{
    uint16_t tx;
    uint16_t ty;
    if (!nc_touch_read(&tx, &ty)) {
        return false;
    }
    nss_touch_map((int)tx, (int)ty, x, y);
    if (NODE_LCD_TURN) {
        *x = NSS_W - 1 - *x;
        *y = NSS_H - 1 - *y;
    }
    return true;
}

/**
 * @brief Take a new end of the screen's ON into the note, and end the note
 *        NSS_NOTE_MS after it came.
 * @param now The clock.
 * @return true when the note changed.
 */
static bool note_step(uint32_t now)
{
    if (s_v.pw_seq != s_pw_seq) {
        s_pw_seq = s_v.pw_seq;
        char t[sizeof s_model.note];
        (void)nsr_note_text(&s_v, s_model.lang, t, sizeof t);
        if (t[0] != '\0') {
            ESP_LOGW(TAG, "%s", t);
        }
        s_note_ms = now;
        memcpy(s_model.note, t, sizeof t);
        return true;
    }
    if (s_model.note[0] != '\0' && (uint32_t)(now - s_note_ms) >= NSS_NOTE_MS) {
        s_model.note[0] = '\0';
        return true;
    }
    return false;
}

/**
 * @brief Build the model and draw what changed.
 * @param now The clock.
 */
static void show(uint32_t now)
{
    node_srv_bsec_view(&s_model.bond, now);
    /* NODE INFO's name and address, once the stack has them. */
    (void)snprintf(s_model.ui.name, sizeof s_model.ui.name, "%s", node_ble_name());
    const uint8_t *a = node_ble_addr();
    s_model.ui.addr_ok = s_model.ui.name[0] != '\0';
    memcpy(s_model.ui.addr, a, sizeof s_model.ui.addr);
    nss_build(&s_model, &s_v, &s_trace, (uint8_t)atomic_load(&s_lang));
    gfx_damage_reset(&s_damage);
    gfx_damage_attach(&s_damage);
    (void)nss_render(&s_draw, &s_canvas, &s_model, &s_trace);
    gfx_damage_attach(NULL);
    gfx_rect_t box[GFX_DAMAGE_MAX_RECTS];
    const int n = gfx_damage_rects(&s_damage, box, GFX_DAMAGE_MAX_RECTS);
    for (int i = 0; i < n; ++i) {
        (void)nc_lcd_flush_rect(s_fb, box[i].x, box[i].y, box[i].w, box[i].h);
    }
}

/**
 * @brief The BOND screen's actions (node_srv_bscr.h).
 * @param a   The action.
 * @param now The clock.
 * @return true when the screen changed.
 */
static bool bond_act(nss_act_t a, uint32_t now)
{
    switch (a) {
    case NSS_ACT_BOND_PAIR:
        ESP_LOGI(TAG, "hold: PAIR");
        node_srv_bsec_pair(now);
        return true;
    case NSS_ACT_BOND_FORGET:
        ESP_LOGI(TAG, "hold: FORGET ALL");
        node_srv_bsec_forget();
        return true;
    case NSS_ACT_BOND_APP:
        ESP_LOGI(TAG, "hold: APP MODE");
        node_srv_bsec_app_toggle();
        return true;
    case NSS_ACT_BOND_SAME:
        ESP_LOGI(TAG, "hold: SAME NUMBER");
        node_srv_bsec_confirm(now);
        return true;
    case NSS_ACT_BOND_NO:
        ESP_LOGI(TAG, "press: NO");
        node_srv_bsec_refuse(now);
        return true;
    case NSS_ACT_ALL_OFF:
        ESP_LOGI(TAG, "press: ALL OFF on the BOND screen");
        node_srv_post_power(false, (uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL));
        return true;
    default:
        return false;
    }
}

/**
 * @brief Act on a touch event.
 * @param ev  The event.
 * @param now The clock.
 * @return true when the screen changed.
 */
static bool act(nss_ev_t ev, uint32_t now)
{
    int k = -1;
    const nss_act_t a = nss_act(&s_model, ev, s_touch.x, s_touch.y, &k);
    switch (a) {
    case NSS_ACT_OPEN:
        s_model.view = (int8_t)k;
        return true;
    case NSS_ACT_BACK:
        s_model.view = -1;
        return true;
    case NSS_ACT_GO:
        s_model.ui.page = (uint8_t)k;
        s_model.view = -1;
        return true;
    case NSS_ACT_LANG:
        ESP_LOGI(TAG, "tap: LANGUAGE %d", k);
        s_model.ui.lang_set = (uint8_t)k;
        if (!nsu_save_lang(&nc_nvs, (uint8_t)k)) {
            ESP_LOGW(TAG, "LANGUAGE not saved");
        }
        return true;
    case NSS_ACT_BRIGHT:
        ESP_LOGI(TAG, "tap: BRIGHTNESS %d%%", k);
        s_model.ui.bright = (uint8_t)k;
        nc_lcd_backlight((unsigned)k);
        if (!nsu_save_bright(&nc_nvs, (uint8_t)k)) {
            ESP_LOGW(TAG, "BRIGHTNESS not saved");
        }
        return true;
    case NSS_ACT_RESTART:
        /* The `srv` task judges the live state and restarts the node
         * (node_srv_post_restart()); the screen's model only offered it. */
        ESP_LOGW(TAG, "hold: RESTART");
        node_srv_post_restart();
        return true;
    case NSS_ACT_RESET_PEAKS:
        ESP_LOGI(TAG, "hold: every peak reset");
        nss_trace_reset_peaks(&s_trace);
        return true;
    case NSS_ACT_RAIL_OFF:
        ESP_LOGI(TAG, "press: RAIL OFF");
        node_srv_post_power(false, NODE_SRV_PW_RAIL);
        return true;
    case NSS_ACT_RAIL_ON:
        ESP_LOGI(TAG, "hold: RAIL ON");
        node_srv_post_power(true, NODE_SRV_PW_RAIL);
        return true;
    case NSS_ACT_PORT_OFF:
        ESP_LOGI(TAG, "press: PORT S%d OFF", k + 1);
        node_srv_post_power(false, (uint16_t)(1u << (unsigned)k));
        return true;
    case NSS_ACT_PORT_ON:
        ESP_LOGI(TAG, "hold: PORT S%d ON", k + 1);
        node_srv_post_power(true, (uint16_t)(1u << (unsigned)k));
        return true;
    case NSS_ACT_STOP:
        ESP_LOGW(TAG, "press: STOP on the RUN page");
        node_srv_post_stop_here();
        return true;
    case NSS_ACT_ASK_ARM:
        ESP_LOGI(TAG, "hold: ARM card %u", (unsigned)s_model.hold_seq);
        node_srv_post_ask_hold(s_model.hold_seq);
        return true;
    case NSS_ACT_ASK_CANCEL:
        ESP_LOGI(TAG, "release: ARM card %u closed", (unsigned)s_model.hold_seq);
        node_srv_post_ask_release(s_model.hold_seq);
        return true;
    default:
        return bond_act(a, now);
    }
}

/**
 * @brief `sdisp`: the display's set-up, then the touch and the frames.
 * @param arg Unused.
 */
static void sdisp_task(void *arg)
{
    (void)arg;
    s_fb = heap_caps_malloc((size_t)NSS_W * NSS_H * sizeof(gfx_color_t),
                            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_fb == NULL || !nc_lcd_init(NULL)) {
        ESP_LOGE(TAG, "no display: %s", s_fb == NULL ? "no PSRAM for the frame"
                                                     : "the set-up failed");
        vTaskDelete(NULL);
        return;
    }
    gfx_canvas_init(&s_canvas, s_fb, NSS_W, NSS_H, 0);
    gfx_damage_init(&s_damage, &s_canvas);
    nss_trace_init(&s_trace);
    nss_view_init(&s_draw);
    nss_touch_init(&s_touch);
    memset(&s_model, 0, sizeof s_model);
    s_model.view = -1;
    s_model.hold_k = -1;
    nsu_t u;
    nsu_load(&nc_nvs, &u);
    s_model.ui.lang_set = u.lang_set;
    s_model.ui.bright = u.bright;
    (void)snprintf(s_model.ui.fw, sizeof s_model.ui.fw, "%s", RCBENCH_VERSION_STRING);
    ESP_LOGI(TAG, "LANGUAGE %u, BRIGHTNESS %u%%", (unsigned)u.lang_set, (unsigned)u.bright);
    node_srv_link_view(&s_v);
    s_pw_seq = s_v.pw_seq;
    s_link_key = nss_link_key(&s_v);
    s_ask_key = (uint16_t)((s_v.ask.open ? 0x100u : 0u) | s_v.ask.seq);
    nsp_start(&s_model, (uint32_t)(node_us() / 1000u));
    show((uint32_t)(node_us() / 1000u));
    nc_lcd_backlight(s_model.ui.bright);
    if (!touch_init()) {
        ESP_LOGW(TAG, "no touch: the screen shows, the taps and the hold do not work");
    }
    TickType_t wake = xTaskGetTickCount();
    uint32_t next_frame = 0u;
    uint16_t shown_pm = 0u;
    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(SDISP_TICK_MS));
        const uint32_t now = (uint32_t)(node_us() / 1000u);
        int x = 0;
        int y = 0;
        const bool down = touch_read(&x, &y);
        const nss_ev_t ev = nss_touch_step(&s_touch, down, x, y, now);
        node_srv_link_view(&s_v);
        node_srv_bsec_step(now);
        (void)nss_trace_take(&s_trace, &s_v);
        if (node_srv_link_take_peaks()) {
            ESP_LOGI(TAG, "central: every peak reset");
            nss_trace_reset_peaks(&s_trace);
        }
        const uint32_t key = nss_link_key(&s_v);
        const uint16_t ask_key = (uint16_t)((s_v.ask.open ? 0x100u : 0u) | s_v.ask.seq
                                            | ((unsigned)s_model.bond.st << 9)
                                            | (s_v.run_port != 0u ? 0x8000u : 0u));
        if (key != s_link_key || ask_key != s_ask_key) {
            /* A loss, a STOP, a new link, the ARM card opening or closing:
             * a hold running across it never completes. */
            s_link_key = key;
            s_ask_key = ask_key;
            nss_touch_cancel(&s_touch);
            s_model.hold_on = NSS_HOLD_NONE;
            s_model.hold_k = -1;
        }
        if (ev == NSS_EV_PRESS) {
            nss_press_capture(&s_model, s_touch.x, s_touch.y);
        }
        const bool noted = note_step(now);
        bool acted = act(ev, now) || noted;
        acted = nsp_step(&s_model, now) || acted;
        /* BACK shows pressed from the press on it to its release, unless
         * the finger moves. */
        const bool back_down = s_touch.down && !s_touch.fired && !s_touch.moved
                               && nss_back_hit(&s_model, s_touch.x, s_touch.y);
        if (back_down != s_model.ui.back_down) {
            s_model.ui.back_down = back_down;
            acted = true;
        }
        const uint16_t pm = nss_touch_progress(&s_touch, now);
        const bool due = (int32_t)(now - next_frame) >= 0;
        if (due) {
            next_frame = now + NSS_FRAME_MS;
        }
        if (due || acted || pm != shown_pm) {
            shown_pm = pm;
            s_model.hold_pm = pm;
            show(now);
        }
    }
}

void node_srv_disp_start(void)
{
    if (xTaskCreate(sdisp_task, "sdisp", SDISP_STACK, NULL, SDISP_PRIO, NULL)
        != pdPASS) {
        ESP_LOGE(TAG, "the display task did not start");
    }
}
