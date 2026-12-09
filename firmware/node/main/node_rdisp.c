/**
 * @file node_rdisp.c
 * @brief The touch-face boards' screen and touch: the `disp` task that
 *        reads the touch controller, keeps the values (node_vmodel.h) and
 *        the run's totals (node_graph.h), and draws the screen the
 *        screens' state picks: on the Waveshare ESP32-S3-Touch-LCD-1.85
 *        the bench-style pages (node_bui.h) with nui_draw() at 360 x 360,
 *        their targets found under the finger (nui_touch_step()); on the
 *        Waveshare ESP32-C6-Touch-LCD-1.47 the round GUI's faces
 *        (node_rface.h) with dkr_render_scene() at 172 x 320, read as
 *        touch zones (dial_rtouch.h).
 *
 * The C6-1.47 differs from the 1.85 described below in its parts: the
 * AXS5106L at 0x63 on the board's one I2C bus (node_board_i2c(), GPIO18
 * SDA, GPIO19 SCL), its x mirrored onto the frame (axs5106_map()); the
 * frame of 110,080 bytes in internal RAM, about 22ms on the SPI bus at
 * 40MHz (arithmetic, not measured); the BOOT key (GPIO9) as the latch's
 * key and the update's; the touch zones' thirds of the 172px width; its
 * I2C SCAN names the AXS5106L and the QMI8658.  In the ANGLE role the
 * stored ORIENTATION (nst_vals_t's turn) turns its screen to 320 x 172
 * landscape, USB-C at the left or the right: the display's controller
 * (nc_lcd_turn()), the frame's canvas, the renderer (dkr_render_turn()),
 * the touch zones' thirds of the 320px width and the touch's points
 * (dkr_turn_point()) turn together, at the start and when a SETUP's SAVE
 * changes it; the POWER role stays in portrait.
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
 * on screen, the screens' step, and a frame of the values every 200ms.  A
 * page that changed, or whose target under the finger changed, is drawn
 * whole into the frame of 360 x 360 pixels in PSRAM (pseudo-static RAM)
 * that node_ws185.c set up, and sent whole: 259,200 bytes, about 13ms on
 * the QSPI (quad serial peripheral interface) bus at 40MHz.  The boot
 * screen's bar moves in steps of 100ms, the readings change at most 5
 * times a second.
 *
 * The CST816's coordinates are taken as the display's, 0 to 359 on each
 * axis, unturned; that they match the glass has not run on hardware.
 * Its auto sleep is switched off at the start (register 0xFE = 1), so a
 * poll always finds it awake.  Its interrupt line (IO4) is not used.
 *
 * The screens' texts are the linked panel's language, else the last
 * panel's (node_set_lang()).  While SETUP is open, advertising is held
 * off (node_ble_hold_adv()), so no panel links.  SAVE stores the values
 * (node_set_setup_save()), clears the highest and lowest and the run, and
 * a new ROLE restarts the node in it (node_role_set()).  A firmware
 * update over Bluetooth LE takes the screen while it runs: the BOOT key
 * (IO0) held 1s accepts it (devota.h).  A power message of the latch
 * shows over every screen, the update's included (nb_page_power(); the
 * C6-1.47's nrf_scene_power()).  Every touch read goes to the latch as
 * activity (node_ws185_touch()); while a power message stands, a tap on
 * its OFF or KEEP ON answers the choice (node_ws185_pick()) and no other
 * tap counts; on the C6-1.47 the touch zones move the choice's focus.
 * Drawing and flushing hold the display's mutex (node_board_lcd_take()).
 * A frame whose flush fails is drawn and sent again on the next step.  The
 * values in force are read every step, so a NAME, an axis or a LENGTH the
 * panel or the console wrote reaches the screen.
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
#if CONFIG_RCNODE_BOARD_C6147
#include "axs5106.h"
#include "dial_rtouch.h"
#include "dk518_face.h"
#include "dkr_face.h"
#else
#include "node_bui.h"
#endif
#include "nc_lcd.h"
#include "nc_touch.h"
#include "node_graph.h"
#include "node_light.h"
#include "node_rface.h"
#include "node_roles.h"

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
#if CONFIG_RCNODE_BOARD_C6147
/** @brief The renderer of the C6-1.47's rectangle. @{ */
typedef dkr_render_t rend_t;
#define REND_INIT  dkr_render_init  /**< clear it */
#define REND_SCENE dkr_render_scene /**< draw a scene */
#define REND_DRAWN DKR_DRAWN        /**< drawn in full */
/** @} */
/** @brief The board's line on the boot face. */
#define BOARD_LINE "WAVESHARE C6 1.47"
_Static_assert(NST_TURN_NONE == DKR_TURN_NONE && NST_TURN_LEFT == DKR_TURN_LEFT
               && NST_TURN_RIGHT == DKR_TURN_RIGHT && NST_TURN_N == DKR_TURN_N,
               "the stored TURN is the renderer's");
#else
/** @brief The board's line on the boot screen. */
#define BOARD_LINE "WAVESHARE 1.85"
/** @brief The CST816's auto-sleep register; 1 keeps it awake. */
#define TP_REG_NO_SLEEP 0xFEu
#endif
/** @brief A pack reading at or above this sets the voltage ring's
 *         reference, mV. */
#define VREF_MIN_MV 1000

/** @brief The log's tag. */
static const char *TAG = "rdisp";

/** @brief The board's own parts on the I2C bus, named on I2C SCAN. */
static const nscan_part_t k_parts[] = {
#if CONFIG_RCNODE_BOARD_C6147
    { NC_TP_ADDR, "AXS5106L" },
#else
    { NC_EXIO_ADDR, "TCA9554" },
    { NC_RTC_ADDR, "PCF85063" },
#endif
    { NC_IMU_ADDR, "QMI8658" },
};

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;  /**< guards the next five */
static nv_stats_t   s_stats;          /**< the values the windows give */
static ng_t         s_graph;          /**< the run's totals; the strip's inputs */
static ngv_temp_t   s_temp[NGV_TILES]; /**< the TMP1075s' readings */
static ina228_cal_t s_cal;            /**< the calibration in force */
static bool         s_have_cal;       /**< s_cal holds */
static atomic_int   s_lang;           /**< RCNODE_LANG_* from the last LANG */

#if CONFIG_RCNODE_BOARD_C6147
/** @brief The faces' state and its calls. @{ */
typedef nrf_t face_t;
#define face_cal_done  nrf_cal_done   /**< CALIBRATE's result */
#define face_zero_done nrf_zero_done  /**< ZERO's answer */
#define face_scan_done nrf_scan_done  /**< I2C SCAN's answers */
#define face_vals      nrf_vals       /**< the values in force */
#define face_aset      nrf_aset       /**< the ANGLE settings in force */
#define face_cal_taken nrf_cal_taken  /**< a CALIBRATE face taken */
#define face_tick      nrf_tick       /**< time passes */
#define face_in_setup  nrf_in_setup   /**< SETUP is open */
/** @} */
static rend_t         s_rend;         /**< what the frame shows */
static dial_rtouch_t  s_rt;           /**< the touch zones */
#else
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
static nui_touch_t    s_touch;        /**< the finger's gesture */
#endif
static face_t         s_nrf;          /**< the faces' state */
static gfx_canvas_t   s_canvas;       /**< the canvas over the frame */
static nv_frame_t     s_frame;        /**< the last frame's values */
static int32_t        s_vref;         /**< the first pack reading, mV */
static bool           s_adv_held;     /**< SETUP holds advertising off */
static bool           s_ang;          /**< the angle role runs */
static atomic_bool    s_owns;         /**< the round GUI draws the screen */
#if CONFIG_RCNODE_BOARD_C6147
static uint8_t        s_turn;         /**< DKR_TURN_* the screen reads in */
#endif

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

#if CONFIG_RCNODE_BOARD_C6147
/**
 * @brief The AXS5106L on the board's bus.  node_c6147.c reset it before
 *        this runs.
 * @return true when it was added
 */
static bool touch_init(void)
{
    switch (nc_touch_add(node_board_i2c(), TP_HZ, TP_TIMEOUT_MS)) {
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
 * @param x receives the column
 * @param y receives the row
 * @return true when a finger is on the glass
 */
static bool touch_read(int *x, int *y)
{
    uint16_t tx;
    uint16_t ty;
    if (!nc_touch_read(&tx, &ty)) {
        return false;
    }
    int px = 0;
    int py = 0;
    axs5106_map(tx, ty, NC_LCD_W, NC_LCD_H, NC_TP_MIRROR_X != 0, &px, &py);
    dkr_turn_point(s_turn, px, py, x, y);
    return true;
}

/**
 * @brief Turn the screen to the stored ORIENTATION: the display's
 *        controller, the canvas over the frame, the renderer, the touch
 *        zones' width and CALIBRATE's edge names.  The POWER role stays in
 *        portrait.  Holds the display's mutex.
 * @param turn NST_TURN_*
 */
static void turn_to(uint8_t turn)
{
    const uint8_t t = s_ang && turn < NST_TURN_N ? turn : NST_TURN_NONE;
    if (t == s_turn) {
        return;
    }
    node_board_lcd_take();
    if (nc_lcd_turn(t)) {
        int w = NC_LCD_W;
        int h = NC_LCD_H;
        nc_lcd_size(&w, &h);
        s_turn = t;
        gfx_canvas_init(&s_canvas, s_canvas.pixels, w, h, 0);
        (void)dkr_render_turn(&s_rend, t);
        (void)dial_rtouch_init(&s_rt, w);
        naf_cal_turn(t);
        ESP_LOGI(TAG, "screen turned: %s", t == NST_TURN_NONE ? "portrait"
                 : t == NST_TURN_LEFT ? "USB-C left" : "USB-C right");
    }
    node_board_lcd_give();
}
#else
/**
 * @brief The CST816 on its own bus: auto sleep off, then its device.  The
 *        expander reset it (node_ws185.c) before this runs.
 * @return true when it answered
 */
static bool touch_init(void)
{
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
 * @param x receives the column
 * @param y receives the row
 * @return true when a finger is on the glass
 */
static bool touch_read(int *x, int *y)
{
    uint16_t tx;
    uint16_t ty;
    if (!nc_touch_read(&tx, &ty)) {
        return false;
    }
    *x = tx < NC_LCD_SIZE ? (int)tx : NC_LCD_SIZE - 1;
    *y = ty < NC_LCD_SIZE ? (int)ty : NC_LCD_SIZE - 1;
    return true;
}
#endif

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
#if CONFIG_RCNODE_BOARD_C6147
            (void)nrf_hold(&s_nrf, now);   /* leaves CALIBRATE */
#else
            nb_cal_abort(&s_nrf);
#endif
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
    l->ble_name = node_ble_name();
    l->version = esp_app_get_description()->version;
    l->board = BOARD_LINE;
    (void)node_ang_view(&l->ang);
#if CONFIG_RCNODE_BOARD_C6147
    l->hold_ms = dial_rtouch_held_ms(&s_rt, now);
#else
    (void)now;
#endif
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

#if CONFIG_RCNODE_BOARD_C6147
/**
 * @brief Build the face and send it when it changed.
 * @param now    the clock
 * @param linked a panel is linked
 */
static void show(uint32_t now, bool linked)
{
    static dial_scene_t sc;
    nrf_live_t l;
    dial_face_view_t v;
    ncore_latch_out_t p;
    live_of(&l, linked, now);
    node_ws185_pwr_view(&p);
    if (p.msg != NCORE_LM_NONE) {
        nrf_scene_power(&sc, &s_nrf, &l, &p, now);   /* first, always */
    } else if (update_of(&v)) {
        nrf_scene_update(&sc, l.lang, &v);
    } else {
        nrf_scene(&s_nrf, &l, now, &sc);
    }
    node_board_lcd_take();
    atomic_store(&s_owns, true);
    if (REND_SCENE(&s_rend, &s_canvas, &sc) == REND_DRAWN
        && !nc_lcd_flush_rect(s_canvas.pixels, 0, 0, s_canvas.width,
                              s_canvas.height)) {
        s_rend.valid = false;  /* not all of it went: send it again */
    }
    node_board_lcd_give();
}
#else
/**
 * @brief Build the page and send it when it, or the target drawn pressed,
 *        changed.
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
    }
    const uint16_t down = nui_touch_pressed(&s_touch, &s_next);
    if (s_drawn && down == s_down
        && memcmp(&s_next, &s_shown, sizeof s_next) == 0) {
        return;
    }
    s_shown = s_next;
    s_down = down;
    node_board_lcd_take();
    atomic_store(&s_owns, true);
    nui_draw(&s_shown, &s_canvas, down);
    /* A frame that did not all go is drawn and sent again next step. */
    s_drawn = nc_lcd_flush_rect(s_canvas.pixels, 0, 0, s_canvas.width,
                                s_canvas.height);
    node_board_lcd_give();
}
#endif

/**
 * @brief The values and the ANGLE settings in force, and CALIBRATE's
 *        face, into the faces' state.
 */
static void values_step(void)
{
    nst_vals_t vals;
    node_set_vals(&vals);   /* a NAME or shunt the panel wrote */
    face_vals(&s_nrf, &vals);
#if CONFIG_RCNODE_BOARD_C6147
    turn_to(vals.turn);     /* an ORIENTATION SETUP saved */
#endif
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

#if CONFIG_RCNODE_BOARD_C6147
/**
 * @brief One step of the touch zones and the faces.
 * @param now    the clock
 * @param linked a panel is linked
 */
static void input_step(uint32_t now, bool linked)
{
    int x = 0;
    int y = 0;
    int32_t turns = 0;
    const bool down = touch_read(&x, &y);
    unsigned ev = dial_rtouch_step(&s_rt, down, x, y, now, &turns);
    node_ws185_touch(down, turns);   /* activity, and the choice's focus */
    if (node_board_power_msg()) {
        ev = 0u;        /* the switch-off's choice takes the touch */
        turns = 0;
    }
    values_step();
    act_on(nrf_tick(&s_nrf, now, linked), now);
    if (turns != 0) {
        nrf_turn(&s_nrf, turns, now);
    }
    if ((ev & DIAL_RT_PRESS) != 0u) {
        act_on(nrf_press(&s_nrf, now, linked), now);
    }
    if ((ev & DIAL_RT_HOLD) != 0u) {
        act_on(nrf_hold(&s_nrf, now), now);
    }
    adv_step();
}
#else
/**
 * @brief One step of the finger and the screens: a tap on the page on
 *        screen, a drag of a list's rows; while a power popup stands only
 *        its OFF and KEEP ON.
 * @param now    the clock
 * @param linked a panel is linked
 */
static void input_step(uint32_t now, bool linked)
{
    int x = 0;
    int y = 0;
    nui_ev_t ev;
    const bool down = touch_read(&x, &y);
    nui_touch_step(&s_touch, &s_shown, down, x, y, now, &ev);
    node_ws185_touch(down, 0);   /* activity */
    if (node_board_power_msg()) {
        if (ev.tap == NB_A_OFF || ev.tap == NB_A_KEEP) {
            node_ws185_pick(ev.tap == NB_A_OFF);
        }
        ev.tap = 0u;
        ev.rows = 0;
    }
    values_step();
    act_on(nb_tick(&s_nrf, now, linked), now);
    if (ev.rows != 0) {
        nb_scroll(&s_nrf, ev.rows, now);
    }
    if (ev.tap != 0u) {
        act_on(nb_tap(&s_nrf, ev.tap, ev.tap_off, now, linked), now);
    }
    adv_step();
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
#if CONFIG_RCNODE_BOARD_C6147
    (void)REND_INIT(&s_rend);
    (void)dial_rtouch_init(&s_rt, NC_LCD_W);
#else
    nui_touch_init(&s_touch);
#endif
    nst_vals_t v;
    node_set_vals(&v);
    const ncore_role_image_t *img = node_image(NODE_BOARD_ID,
                                               NODE_IMAGE_KIND);
    uint32_t now = (uint32_t)(node_us() / 1000u);
#if CONFIG_RCNODE_BOARD_C6147
    nrf_init(&s_nrf, &v, node_role->role, img != NULL ? img->offered : 0u,
             k_parts, sizeof k_parts / sizeof k_parts[0], now);
#else
    nb_init(&s_nrf, &v, node_role->role, img != NULL ? img->offered : 0u,
            k_parts, sizeof k_parts / sizeof k_parts[0], NUI_GEO_ROUND, now);
#endif
    s_ang = node_role->role == RCNODE_ROLE_ANGLE;
    if (s_ang) {
        naf_set_t a;
        node_ang_set_get(&a);
        face_aset(&s_nrf, &a);
    }
#if CONFIG_RCNODE_BOARD_C6147
    nrf_turns(&s_nrf, true);
    turn_to(v.turn);
#endif
    show(now, node_ble_linked());
    if (!touch_init()) {
        ESP_LOGW(TAG, "no touch: the faces show, SETUP cannot open");
    }
    TickType_t wake = xTaskGetTickCount();
    uint32_t next_frame = now;
    for (;;) {
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(DISP_TICK_MS));
        now = (uint32_t)(node_us() / 1000u);
        const bool linked = node_ble_linked();
        input_step(now, linked);
        if ((int32_t)(now - next_frame) >= 0) {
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
