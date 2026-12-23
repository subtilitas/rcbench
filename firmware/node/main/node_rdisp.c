/**
 * @file node_rdisp.c
 * @brief The touch-face boards' screen and touch: the `disp` task that
 *        reads the touch controller, keeps the values (node_vmodel.h) and
 *        the run's totals (node_graph.h), and draws the screen the
 *        screens' state picks: on the Waveshare ESP32-S3-Touch-LCD-1.85
 *        the bench-style pages (node_bui.h) with nui_draw() at 360 x 360,
 *        their targets found under the finger (nui_touch_step()); on the
 *        Waveshare ESP32-S3-Touch-LCD-1.69 the same pages at 280 x 240.
 *
 * The 1.69 differs from the 1.85 described below in its parts: the CST816
 * sits on the board's one I2C bus (node_board_i2c(), IO11 SDA, IO10 SCL),
 * its portrait points turned into the landscape frame (NC_TP_ROTATION); a
 * whole frame has 134,400 bytes, 26.9ms on the SPI bus at 40MHz, 5MB/s
 * (arithmetic, not measured); the LED strip's data is IO44 on the pad RX;
 * and BATTERY in SETUP shows the cell in mV: read on every step while it is
 * open, the mean of each 200ms on screen.
 *
 * The `pwr` task hands every closed window to node_disp_window(), every
 * accumulator packet and its calibration to node_disp_acc() and every
 * TMP1075 read to node_disp_temp(), as on the ES3C28P (node_disp.c); the
 * values sit behind a spinlock, as `pwr` runs every 1130µs.  The LED
 * strip's task (`strip`, node_strip_rmt.c, IO44 on header J9 pin 1) takes
 * its inputs from the same model through node_disp_light().
 *
 * `disp` runs every 20ms: one touch read on the touch controller's own
 * I2C bus (IO1 SDA, IO3 SCL, 400kHz), the finger's step against the page
 * on screen, the screens' step, and a frame of the power values every
 * 200ms.  A new page, or one whose items moved, came or went (a new
 * hinge band, nb_hinge()), is drawn whole into the frame of 360 x 360
 * pixels in PSRAM (pseudo-static RAM) that node_ws185.c set up, and sent
 * whole: 259,200 bytes, about 13ms on the QSPI (quad serial peripheral
 * interface) bus at 40MHz, 20MB/s.  Otherwise only the boxes whose content
 * changed are drawn into the frame and sent, each whole before it goes
 * (nui_dirty_tick(), nui_draw_rect()): the ANGLE home's readings with every
 * angle frame, every 20ms, at most 97,352 bytes or 4.9ms on the bus (the
 * 1.69: 61,796 bytes, 12.4ms) with the hinge's q new in the STEEP band
 * (arithmetic from test_node_bui_redraw, not measured); the POWER home's
 * every 200ms; the boot screen's bar in steps
 * of 100ms.  A pressed look that changes in the same step as the readings goes
 * alone and the readings on the next step, so no step sends both.
 *
 * The CST816's coordinates are taken as the display's, 0 to 359 on each
 * axis, unturned; that they match the glass has not run on hardware.
 * A read that fails keeps the finger's last state for up to 3 reads, 60ms;
 * the next one ends the finger without a tap (touch_hold.h).
 * Its auto sleep is switched off at the start (register 0xFE = 1), so a
 * poll always finds it awake.  Its interrupt line (IO4) is not used.
 *
 * The screens' texts are the linked panel's language, else the last
 * panel's (node_set_lang()).  While SETUP is open, advertising is held
 * off (node_ble_hold_adv()), so no further panel links; a link that
 * stands stays, and SETUP stays open.  SAVE stores the values
 * (node_set_setup_save()), clears the highest and lowest and the run, and
 * a new ROLE restarts the node in it (node_role_set()).  A firmware
 * update over Bluetooth LE takes the screen while it runs: the BOOT key
 * (IO0) held 1s accepts it (devota.h).  A power message of the latch
 * shows over every screen, the update's included (nb_page_power()).  Every
 * touch read goes to the latch as activity (node_ws185_touch()); while a power
 * message stands, a tap on its OFF or KEEP ON answers the choice
 * (node_ws185_pick()) and no other tap counts. Drawing and flushing hold the
 * display's mutex (node_board_lcd_take()). A frame whose flush fails is drawn
 * and sent again on the next step.  The values in force are read every step,
 * so a NAME, an axis or a LENGTH the panel or the console wrote reaches the
 * screen.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_BOARD_TFACE && NODE_BOARD_DISPLAY

#include <stdatomic.h>
#include <string.h>

#include "driver/i2c_master.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "devota.h"
#include "node_bui.h"
#include "nc_lcd.h"
#include "nc_touch.h"
#include "ncore_policy.h"
#include "node_graph.h"
#include "node_light.h"
#include "node_rface.h"
#include "node_roles.h"
#if CONFIG_RCNODE_BOARD_WS169
#include "nc_power.h"
#include "touch_map.h"
#endif

/** @brief The task's period, ms, and its stack and priority. @{ */
#define DISP_TICK_MS 20u
#define DISP_STACK   6144u  /**< bytes */
#define DISP_PRIO    2      /**< under `pwr` and the BLE tasks */
/** @} */
/** @brief A frame of the values, ms: 5 a second. */
#define FRAME_MS 200u
/** @brief The touch bus's clock and one read's timeout. @{ */
#define TP_HZ         400000u
#define TP_TIMEOUT_MS 5
/** @} */
_Static_assert(pdMS_TO_TICKS(TP_TIMEOUT_MS) >= 1,
               "an I2C timeout under one tick ends every read");
/** @brief The screens' frame, and the board's line. @{ */
#if CONFIG_RCNODE_BOARD_WS169
#define SCREEN_GEO NUI_GEO_RECT
#define BOARD_LINE "WAVESHARE 1.69" /**< its line */
#else
#define SCREEN_GEO NUI_GEO_ROUND
#define BOARD_LINE "WAVESHARE 1.85" /**< its line */
#endif
/** @} */
/** @brief The CST816's auto-sleep register; 1 keeps it awake. */
#define TP_REG_NO_SLEEP 0xFEu
/** @brief A pack reading at or above this sets the voltage ring's
 *         reference, mV. */
#define VREF_MIN_MV 1000

/** @brief The log's tag. */
static const char *TAG = "rdisp";

/** @brief The board's own parts on the I2C bus, named on I2C SCAN. */
static const nscan_part_t k_parts[] = {
#if CONFIG_RCNODE_BOARD_WS169
    { NC_TP_ADDR, "CST816" },
#else
    { NC_EXIO_ADDR, "TCA9554" },
#endif
    { NC_RTC_ADDR, "PCF85063" },
    { NC_IMU_ADDR, "QMI8658" },
};

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;  /**< guards the next five */
static nv_stats_t   s_stats;          /**< the values the windows give */
static ng_t         s_graph;          /**< the run's totals; the strip's inputs */
static ngv_temp_t   s_temp[NGV_TILES]; /**< the TMP1075s' readings */
static ina228_cal_t s_cal;            /**< the calibration in force */
static bool         s_have_cal;       /**< s_cal holds */
static atomic_int   s_lang;           /**< RCNODE_LANG_* from the last LANG */

/** @brief The screens' state and its calls. @{ */
typedef nb_t face_t;
#define face_cal_done  nb_cal_done    /**< CALIBRATE's result */
#define face_zero_done nb_zero_done   /**< ZERO's answer */
#define face_scan_done nb_scan_done   /**< I2C SCAN's answers */
#define face_vals      nb_vals        /**< the values in force */
#define face_aset      nb_aset        /**< the ANGLE settings in force */
#define face_cal_taken nb_cal_taken   /**< a CALIBRATE face taken */
#define face_tick      nb_tick        /**< time passes */
#define face_in_setup  nb_in_setup    /**< SETUP is open */
/** @} */
static nui_page_t     s_shown;        /**< the page the frame shows */
static nui_page_t     s_next;         /**< the page built this step */
static bool           s_drawn;        /**< s_shown is in the frame */
static uint16_t       s_down;         /**< the target drawn pressed */
static bool           s_press_went;   /**< the last step sent a pressed
                                           look alone (nui_dirty_tick()) */
static touch_hold_t   s_finger;       /**< the finger over failed reads */
static nui_touch_t    s_touch;        /**< the finger's gesture */
static face_t         s_nrf;          /**< the faces' state */
static gfx_canvas_t   s_canvas;       /**< the canvas over the frame */
static nv_frame_t     s_frame;        /**< the last frame's values */
static int32_t        s_vref;         /**< the first pack reading, mV */
static bool           s_adv_held;     /**< SETUP holds advertising off */
static bool           s_ang;          /**< the angle role runs */
static uint16_t       s_cell = NCORE_BAT_ERR; /**< BATTERY's cell, mV */
static atomic_bool    s_owns;         /**< the round GUI draws the screen */

bool node_disp_owns_screen(void)
{
    return atomic_load(&s_owns);
}

void node_disp_window(const rcnode_pwr_win_t *w)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_window(&s_stats, w);
    ng_window(&s_graph, w);
    taskEXIT_CRITICAL(&s_mux);
}

void node_disp_temp(int tile, bool ok, int32_t mdeg)
{
    if (tile < 0 || tile >= NGV_TILES) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_temp[tile].ok = ok;
    s_temp[tile].mdeg = mdeg;
    taskEXIT_CRITICAL(&s_mux);
}

void node_disp_acc(const rcnode_pwr_acc_t *a, const ina228_cal_t *cal)
{
    taskENTER_CRITICAL(&s_mux);
    ng_acc(&s_graph, a, cal);
    if (cal != NULL) {
        s_cal = *cal;
        s_have_cal = true;
    }
    taskEXIT_CRITICAL(&s_mux);
}

void node_disp_light(ls_input_t *in)
{
    taskENTER_CRITICAL(&s_mux);
    nl_input(&s_graph, s_temp, NGV_TILES, in);
    taskEXIT_CRITICAL(&s_mux);
}

void node_disp_lang(uint8_t lang)
{
    atomic_store(&s_lang, lang == RCNODE_LANG_DE ? RCNODE_LANG_DE
                                                 : RCNODE_LANG_EN);
}

/**
 * @brief The I2C bus the CST816 is on: the 1.69's shared one, on the 1.85
 *        its own, opened here.
 * @return the bus; NULL when it did not open
 */
static i2c_master_bus_handle_t touch_bus(void)
{
#if NC_I2C_SHARED
    return node_board_i2c();
#else
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NC_PIN_TP_SDA;
    bc.scl_io_num = NC_PIN_TP_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = true;
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bc, &bus) != ESP_OK) {
        ESP_LOGE(TAG, "touch: the I2C bus on IO%d/IO%d did not start",
                 NC_PIN_TP_SDA, NC_PIN_TP_SCL);
        return NULL;
    }
    return bus;
#endif
}

/**
 * @brief The CST816: auto sleep off, then its device.  The board's bring-up
 *        reset it (node_ws185.c, node_ws169.c) before this runs.
 * @return true when it answered
 */
static bool touch_init(void)
{
    i2c_master_bus_handle_t bus = touch_bus();
    if (bus == NULL) {
        return false;
    }
    i2c_device_config_t dc;
    memset(&dc, 0, sizeof dc);
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = NC_TP_ADDR;
    dc.scl_speed_hz = TP_HZ;
    i2c_master_dev_handle_t dev = NULL;
    if (i2c_master_bus_add_device(bus, &dc, &dev) == ESP_OK) {
        const uint8_t b[2] = { TP_REG_NO_SLEEP, 1u };
        if (i2c_master_transmit(dev, b, sizeof b, TP_TIMEOUT_MS) != ESP_OK) {
            ESP_LOGW(TAG, "touch: auto sleep not switched off");
        }
        (void)i2c_master_bus_rm_device(dev);
    }
    switch (nc_touch_add(bus, TP_HZ, TP_TIMEOUT_MS)) {
    case NC_TOUCH_OK:
        return true;
    case NC_TOUCH_SILENT:
        ESP_LOGW(TAG, "touch: no answer at 0x%02X", (unsigned)NC_TP_ADDR);
        return true;
    default:
        ESP_LOGE(TAG, "touch: device not added");
        return false;
    }
}

/**
 * @brief One read of the first touch point in the display's frame.
 * @param x receives the column with TOUCH_RD_FINGER
 * @param y receives the row with TOUCH_RD_FINGER
 * @return TOUCH_RD_FINGER, TOUCH_RD_NONE or TOUCH_RD_FAILED
 */
static touch_rd_t touch_read(int *x, int *y)
{
    uint16_t tx;
    uint16_t ty;
    node_board_i2c_take();
    const touch_rd_t rd = nc_touch_poll(&tx, &ty);
    node_board_i2c_give();
    if (rd != TOUCH_RD_FINGER) {
        return rd;
    }
#if CONFIG_RCNODE_BOARD_WS169
    /* The controller counts on the portrait glass; the frame is turned. */
    static const touch_map_t k_map = {
        .src_w = NC_LCD_H, .src_h = NC_LCD_W, .rotation = NC_TP_ROTATION,
    };
    int16_t mx = 0;
    int16_t my = 0;
    touch_map_apply(&k_map, (int16_t)tx, (int16_t)ty, &mx, &my);
    *x = mx;
    *y = my;
#else
    *x = tx < NC_LCD_SIZE ? (int)tx : NC_LCD_SIZE - 1;
    *y = ty < NC_LCD_SIZE ? (int)ty : NC_LCD_SIZE - 1;
#endif
    return rd;
}

/** @brief The highest and lowest and the run start again. */
static void values_reset(void)
{
    taskENTER_CRITICAL(&s_mux);
    nv_stats_reset(&s_stats, NV_Q_N);
    ng_reset(&s_graph);
    for (int k = 0; k < NV_Q_N; ++k) {
        s_frame.ext[k] = s_stats.ext[k];
    }
    taskEXIT_CRITICAL(&s_mux);
}

/** @brief CALIBRATE's solve and its result on the face. */
static void cal_solve(void)
{
    uint16_t g[NAF_CAL_STEPS];
    bool saved = false;
    const bool ok = node_ang_cal_solve(g, &saved);
    face_cal_done(&s_nrf, ok, g, saved);
    node_ang_cal_end();
}

/**
 * @brief Do what the faces ask.
 * @param act what they ask
 * @param now the clock
 */
static void act_on(nrf_act_t act, uint32_t now)
{
    switch (act) {
    case NRF_ACT_ZERO:
        face_zero_done(&s_nrf, node_ang_zero_local(), now);
        break;
    case NRF_ACT_CAL:
        if (!node_ang_cal_begin(s_nrf.cal.step)) {
            ESP_LOGW(TAG, "CALIBRATE: the console's ang cal face gathers; "
                          "CALIBRATE ended");
            nb_cal_abort(&s_nrf);
        }
        break;
    case NRF_ACT_CAL_SOLVE:
        cal_solve();
        break;
    case NRF_ACT_CAL_END:
        node_ang_cal_end();
        break;
    case NRF_ACT_SCAN: {
        nscan_t r;
        node_pwr_scan(&r);
        face_scan_done(&s_nrf, &r);
        ESP_LOGI(TAG, "I2C scan: %u addresses answer", (unsigned)r.n);
        break;
    }
    case NRF_ACT_SAVE:
        (void)node_set_setup_save(&s_nrf.edit);
        if (s_ang) {
            (void)node_ang_set_save(&s_nrf.aset);
        }
        taskENTER_CRITICAL(&s_mux);
        nv_stats_init(&s_stats);
        ng_reset(&s_graph);
        taskEXIT_CRITICAL(&s_mux);
        memset(&s_frame, 0, sizeof s_frame);
        if (s_nrf.role_edit != node_role->role) {
            (void)node_role_set(s_nrf.role_edit);  /* restarts on success */
        }
        break;
    case NRF_ACT_RESET:
        ESP_LOGI(TAG, "highest and lowest and the run reset");
        values_reset();
        break;
    case NRF_ACT_LEAVE:
        ESP_LOGI(TAG, "SETUP left without saving");
        node_ang_cal_end();
        break;
    default:
        break;
    }
}

/**
 * @brief The faces' view of the node now.
 * @param l      receives it
 * @param linked a panel is linked
 * @param now    the clock
 */
static void live_of(nrf_live_t *l, bool linked, uint32_t now)
{
    memset(l, 0, sizeof *l);
    l->lang = linked ? (uint8_t)atomic_load(&s_lang) : node_set_lang();
    l->f = s_frame;
    taskENTER_CRITICAL(&s_mux);
    l->acc = s_graph.have_acc;
    l->q_uc = s_graph.q_uc;
    l->e_mj = s_graph.e_mj;
    for (int k = 0; k < NGV_TILES; ++k) {
        if (s_temp[k].ok && (!l->temp_ok || s_temp[k].mdeg > l->temp_mdeg)) {
            l->temp_ok = true;
            l->temp_mdeg = s_temp[k].mdeg;
        }
    }
    const ina228_cal_t cal = s_cal;
    const bool have_cal = s_have_cal;
    taskEXIT_CRITICAL(&s_mux);
    l->fs_ma = have_cal ? nrf_fs_ma(cal.shunt_uohm, cal.adcrange) : 0;
    l->v_ref_mv = s_vref;
    l->linked = linked;
    l->rssi_ok = linked && node_ble_rssi(&l->rssi);
    rcnode_status_t st;
    node_last_status(&st);
    l->batt_mv = st.vbat;
    l->cell_mv = s_cell;
    l->usb_any_cell = NC_USB_ANY_CELL != 0;
    l->ble_name = node_ble_name();
    l->version = esp_app_get_description()->version;
    l->board = BOARD_LINE;
    (void)node_ang_view(&l->ang);
    (void)now;
}

/**
 * @brief The update's view, when one runs.
 * @param v receives it
 * @return true while an update takes the screen
 */
static bool update_of(dial_face_view_t *v)
{
    devota_view_t u;
    devota_view(&u);
    if (u.st == BLEOTA_DEV_IDLE) {
        return false;
    }
    memset(v, 0, sizeof *v);
    v->upd = u.st <= BLEOTA_DEV_CONFIRM ? DIAL_UPD_ASK
             : u.st == BLEOTA_DEV_DONE ? DIAL_UPD_DONE : DIAL_UPD_SEND;
    v->upd_secs = u.secs;
    v->upd_pct = (uint8_t)(u.percent > 100u ? 100u : u.percent);
    memcpy(v->upd_from, u.from, sizeof v->upd_from);
    memcpy(v->upd_to, u.to, sizeof v->upd_to);
    return true;
}

/**
 * @brief Build the page and send what changed: the boxes whose content
 *        differs (nui_dirty()), or the whole frame when the layout moved
 *        or the last frame did not all go.  On the ANGLE home the readings
 *        change with every frame of the angle role, every 20ms.
 * @param now    the clock
 * @param linked a panel is linked
 */
static void show(uint32_t now, bool linked)
{
    nb_live_t l;
    dial_face_view_t v;
    ncore_latch_out_t p;
    live_of(&l, linked, now);
    node_ws185_pwr_view(&p);
    if (p.msg != NCORE_LM_NONE) {
        nb_page_power(&s_nrf, &l, &p, now, &s_next);   /* first, always */
    } else if (update_of(&v)) {
        nb_page_update(s_nrf.geo, l.lang, &v, &s_next);
    } else {
        nb_page(&s_nrf, &l, now, &s_next);
        nb_hinge(&s_nrf, &l);   /* the band shown holds across 0.87g */
    }
    const uint16_t down = nui_touch_pressed(&s_touch, &s_next);
    gfx_rect_t dirty[NUI_DIRTY_MAX];
    uint8_t part = NUI_PART_ALL;
    const unsigned k = s_drawn ? nui_dirty_tick(&s_shown, s_down, &s_next,
                                                down, s_press_went, dirty,
                                                &part)
                               : NUI_DIRTY_FULL;
    if (k == 0u) {
        return;   /* nothing new: no sample, no tap, no step */
    }
    /* A press and a new sample in one step: the press goes now, the
     * sample on the next step, so one step never sends both. */
    s_press_went = part == NUI_PART_PRESS;
    if (part != NUI_PART_PRESS) {
        s_shown = s_next;
    }
    if (part != NUI_PART_CONTENT) {
        s_down = down;
    }
    node_board_lcd_take();
    atomic_store(&s_owns, true);
    if (k == NUI_DIRTY_FULL) {
        nui_draw(&s_shown, &s_canvas, s_down);
        /* A frame that did not all go is drawn and sent again next step. */
        s_drawn = nc_lcd_flush_rect(s_canvas.pixels, 0, 0, s_canvas.width,
                                    s_canvas.height);
    } else {
        /* Only the boxes that changed: each drawn whole into the frame,
         * then sent, so no box goes out half drawn. */
        bool ok = true;
        for (unsigned i = 0u; i < k; ++i) {
            nui_draw_rect(&s_shown, &s_canvas, s_down, dirty[i]);
            ok = ok && nc_lcd_flush_rect(s_canvas.pixels, dirty[i].x,
                                         dirty[i].y, dirty[i].w,
                                         dirty[i].h);
        }
        s_drawn = ok;
    }
    node_board_lcd_give();
}

/**
 * @brief The values and the ANGLE settings in force, and CALIBRATE's
 *        face, into the faces' state.
 */
static void values_step(void)
{
    nst_vals_t vals;
    node_set_vals(&vals);   /* a NAME or shunt the panel wrote */
    face_vals(&s_nrf, &vals);
    if (s_ang) {
        naf_set_t a;
        node_ang_set_get(&a);   /* an axis the console wrote */
        face_aset(&s_nrf, &a);
        face_cal_taken(&s_nrf, node_ang_cal_poll());
    }
}

/** @brief Advertising held off while SETUP is open. */
static void adv_step(void)
{
    const bool in = face_in_setup(&s_nrf);
    if (in != s_adv_held) {
        s_adv_held = in;
        node_ble_hold_adv(in);
    }
}

/**
 * @brief One step of the finger and the screens: a tap on the page on
 *        screen; while a power popup stands only its OFF and KEEP ON.  A
 *        link changes nothing here: the boot screen's SETUP and an open
 *        SETUP do not depend on it.
 * @param now the clock
 */
static void input_step(uint32_t now)
{
    int x = 0;
    int y = 0;
    nui_ev_t ev;
    const touch_rd_t rd = touch_read(&x, &y);
    const touch_hold_ev_t held = touch_hold_step(&s_finger, rd, &x, &y);
    const bool down = held == TOUCH_HOLD_DOWN;
    if (held == TOUCH_HOLD_LOST) {
        nui_touch_init(&s_touch);   /* the reads fail on: no tap */
    }
    nui_touch_step(&s_touch, &s_shown, down, x, y, now, &ev);
    node_ws185_touch(down, 0);   /* activity */
    if (node_board_power_msg()) {
        if (ev.tap == NB_A_OFF || ev.tap == NB_A_KEEP) {
            node_ws185_pick(ev.tap == NB_A_OFF);
        }
        ev.tap = 0u;
    }
    values_step();
    act_on(nb_tick(&s_nrf, now), now);
    if (ev.tap != 0u) {
        act_on(nb_tap(&s_nrf, ev.tap, ev.tap_off, now), now);
    }
    adv_step();
}

#if CONFIG_RCNODE_BOARD_WS169
/**
 * @brief BATTERY's cell: one reading a step while the page is open, the
 *        mean of a frame's steps handed to the page.  The page opens on
 *        its first reading.
 * @param frame a frame's 200ms are over
 */
static void cell_step(bool frame)
{
    static uint32_t sum;
    static uint32_t n;
    if (!nb_on_batt(&s_nrf)) {
        sum = n = 0u;
        s_cell = NCORE_BAT_ERR;
        return;
    }
    const uint16_t mv = nc_bat_read();
    if (mv != NCORE_BAT_ERR) {
        sum += mv;
        ++n;
    }
    if (frame || s_cell == NCORE_BAT_ERR) {
        s_cell = n > 0u ? (uint16_t)((sum + n / 2u) / n) : NCORE_BAT_ERR;
        sum = n = 0u;
    }
}
#endif

/**
 * @brief `disp`: the faces' start, then the touch and the frames.
 * @param arg unused
 */
static void disp_task(void *arg)
{
    (void)arg;
    gfx_color_t *fb = node_board_frame();
    if (fb == NULL) {
        ESP_LOGE(TAG, "no display: the faces do not run");
        vTaskDelete(NULL);
        return;
    }
    gfx_canvas_init(&s_canvas, fb, NC_LCD_W, NC_LCD_H, 0);
    touch_hold_init(&s_finger);
    nui_touch_init(&s_touch);
    nst_vals_t v;
    node_set_vals(&v);
    const ncore_role_image_t *img = node_image(NODE_BOARD_ID,
                                               NODE_IMAGE_KIND);
    uint32_t now = (uint32_t)(node_us() / 1000u);
    nb_init(&s_nrf, &v, node_role->role, img != NULL ? img->offered : 0u,
            k_parts, sizeof k_parts / sizeof k_parts[0], SCREEN_GEO, now);
    s_ang = node_role->role == RCNODE_ROLE_ANGLE;
    if (s_ang) {
        naf_set_t a;
        node_ang_set_get(&a);
        face_aset(&s_nrf, &a);
    }
    show(now, node_ble_linked());
    node_board_i2c_take();
    const bool touch = touch_init();
    node_board_i2c_give();
    if (!touch) {
        ESP_LOGW(TAG, "no touch: the faces show, SETUP cannot open");
    }
    TickType_t wake = xTaskGetTickCount();
    uint32_t next_frame = now;
    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(DISP_TICK_MS));
        now = (uint32_t)(node_us() / 1000u);
        const bool linked = node_ble_linked();
        input_step(now);
        const bool frame = (int32_t)(now - next_frame) >= 0;
#if CONFIG_RCNODE_BOARD_WS169
        cell_step(frame);
#endif
        if (frame) {
            next_frame = now + FRAME_MS;
            taskENTER_CRITICAL(&s_mux);
            nv_stats_frame(&s_stats, &s_frame);
            taskEXIT_CRITICAL(&s_mux);
            if (s_vref == 0 && s_frame.ok
                && s_frame.val[NV_Q_V] >= VREF_MIN_MV) {
                s_vref = s_frame.val[NV_Q_V];
            }
        }
        show(now, linked && node_ble_subscribed());
    }
}

void node_disp_start(void)
{
    nv_stats_init(&s_stats);
    ng_init(&s_graph);
    if (xTaskCreate(disp_task, "disp", DISP_STACK, NULL, DISP_PRIO, NULL)
        != pdPASS) {
        ESP_LOGE(TAG, "the display task did not start");
    }
}

#endif /* NODE_BOARD_TFACE && NODE_BOARD_DISPLAY */
