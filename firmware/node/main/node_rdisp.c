/**
 * @file node_rdisp.c
 * @brief The touch-face boards' screen and touch: the `disp` task that
 *        reads the touch controller, keeps the values (node_vmodel.h) and
 *        the run's totals (node_graph.h), and draws the screen the
 *        screens' state picks: on the Waveshare ESP32-S3-Touch-LCD-1.85
 *        the bench-style pages (node_bui.h) with nui_draw() at 360 x 360,
 *        their targets found under the finger (nui_touch_step()); on the
 *        Waveshare ESP32-C6-Touch-LCD-1.47 the same pages at 172 x 320,
 *        and turned at 320 x 172.
 *
 * The C6-1.47 differs from the 1.85 described below in its parts: the
 * AXS5106L at 0x63 on the board's one I2C bus (node_board_i2c(), GPIO18
 * SDA, GPIO19 SCL), its x mirrored onto the frame (axs5106_map()); the
 * frame of 110,080 bytes in internal RAM, about 22ms on the SPI bus at
 * 40MHz (arithmetic, not measured); the BOOT key (GPIO9) as the latch's
 * key and the update's; the pages on the 172 x 320 frame (NUI_GEO_PORT);
 * its I2C SCAN names the AXS5106L and the QMI8658.  In the ANGLE role the
 * stored ORIENTATION (nst_vals_t's turn) turns the boot screen and the
 * home to 320 x 172 landscape (NUI_GEO_LAND), USB-C at the left or the
 * right, or by 180° in portrait (NUI_GEO_PORT), USB-C at the bottom: the
 * display's controller (nc_lcd_turn()), the frame's canvas,
 * the pages' frame (nb_frame()) and the touch's points (nui_turn_point())
 * turn together.  CALIBRATE turns as well, in the turn held from its
 * start (nb_turn()); SETUP's hub, lists, popups and keys draw upright:
 * the screen turns back while they are open (nb_turnable()).  The POWER
 * role stays in portrait.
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
 * angle frame, every 20ms, at most 97,352 bytes or 4.9ms on the bus with
 * the hinge's q new in the STEEP band (53,584 bytes or 10.7ms upright and
 * 50,832 bytes or 10.2ms turned on the C6-1.47's SPI bus at 40MHz, 5MB/s;
 * arithmetic from test_node_bui_redraw, not measured); the POWER home's
 * every 200ms; the boot screen's bar in steps of 100ms.  A pressed look
 * that changes in the same step as the readings goes alone and the
 * readings on the next step, so no step sends both.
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
 * on the C6-1.47 too).  Every touch read goes to the latch as
 * activity (node_ws185_touch()); while a power message stands, a tap on
 * its OFF or KEEP ON answers the choice (node_ws185_pick()) and no other
 * tap counts.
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
#endif
#include "node_bui.h"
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
/** @brief The screens' frame upright. */
#define SCREEN_GEO NUI_GEO_PORT
/** @brief The board's line on the boot screen. */
#define BOARD_LINE "WAVESHARE C6 1.47"
_Static_assert(NST_TURN_NONE == NUI_TURN_NONE
               && NST_TURN_LEFT == NUI_TURN_LEFT
               && NST_TURN_RIGHT == NUI_TURN_RIGHT
               && NST_TURN_BOTTOM == NUI_TURN_BOTTOM,
               "the stored TURN is the screens'");
#else
/** @brief The screens' frame. */
#define SCREEN_GEO NUI_GEO_ROUND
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
static nui_touch_t    s_touch;        /**< the finger's gesture */
static face_t         s_nrf;          /**< the faces' state */
static gfx_canvas_t   s_canvas;       /**< the canvas over the frame */
static nv_frame_t     s_frame;        /**< the last frame's values */
static int32_t        s_vref;         /**< the first pack reading, mV */
static bool           s_adv_held;     /**< SETUP holds advertising off */
static bool           s_ang;          /**< the angle role runs */
static atomic_bool    s_owns;         /**< the round GUI draws the screen */
#if CONFIG_RCNODE_BOARD_C6147
static uint8_t        s_turn;         /**< NUI_TURN_* the screen reads in */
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
    nui_turn_point(s_turn, NC_LCD_W, NC_LCD_H, px, py, x, y);
    return true;
}

/**
 * @brief Turn the screen: the display's controller, the canvas over the
 *        frame, the screens' frame (nb_frame()) and the touch's points.
 *        CALIBRATE's edge names follow its held turn (nb_turn()).  The
 *        POWER role stays in portrait.  Holds the display's mutex.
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
        const bool land = t == NST_TURN_LEFT || t == NST_TURN_RIGHT;
        nb_frame(&s_nrf, land ? NUI_GEO_LAND : NUI_GEO_PORT);
        s_drawn = false;   /* the frame is drawn anew */
        ESP_LOGI(TAG, "screen turned: %s", t == NST_TURN_NONE ? "portrait"
                 : t == NST_TURN_LEFT ? "USB-C left"
                 : t == NST_TURN_RIGHT ? "USB-C right" : "USB-C bottom");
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
    /* The ANGLE home's hidden ZERO and SETUP: the touch that shows them,
     * or a hold, presses nothing.  A power popup or the update's screen
     * over the home takes its touches itself (show()). */
    dial_face_view_t uv;
    const bool covered = node_board_power_msg() || update_of(&uv);
    if (nb_touch(&s_nrf, down, covered, now)) {
        ev.tap = 0u;
    }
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
#if CONFIG_RCNODE_BOARD_C6147
    /* ORIENTATION turns the boot screen, the home and CALIBRATE (in the
     * turn held from its start); SETUP's other screens draw upright. */
    turn_to(nb_turn(&s_nrf));
#endif
}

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
#if CONFIG_RCNODE_BOARD_C6147
    nb_turns(&s_nrf, s_ang);
    turn_to(nb_turn(&s_nrf));   /* the boot screen turns */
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
