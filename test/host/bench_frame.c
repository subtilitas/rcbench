/**
 * @file
 * @brief Renders real frames on the host so cachegrind can model the ESP32-S3's
 *         data cache (64KiB, 8-way, 64-byte lines).
 *
 * On the board the framebuffer lives in PSRAM (pseudo-static random-access
 * memory) behind that cache, so every D1 (level-1 data cache) miss is a
 * 64-byte fetch and every dirty eviction a 64-byte write back.  The miss
 * count is the bus traffic a frame costs, which is what sets the frame rate.
 *
 * Driven by tools/frame_cost.py.  Modes:
 *   frame     steady state: the band redrawn, screen chrome cached
 *   chrome    everything repainted every frame, i.e. the cost of not caching
 *   overview  the menu, whose tiles are chrome and are never in a frame
 *   overview-focus  the menu with the M5Stack Dial linked and its focus
 *             moved one tile in every frame: the ring put back and drawn
 *             again, the tiles never repainted
 *   servo     the servo card, whose arm and grip are drawn from coverage
 *   servo-grip  the same, repainting only the breathing grip
 *   servo-rudder  SERVO's RUDDER screen with an AS5600 reading every frame
 *             whose deflection differs in the tenths shown: the readout,
 *             the state lines and the side view of the surface, each
 *             clipped to itself
 *   servo-test  SERVO's TEST screen with the arm moved and an AS5600 reading
 *             in every frame, as an automatic test or a limit run gives:
 *             nothing on the page shows either, so nothing is repainted
 *   servo-kst  SERVO > KST's session on a port in PWM, the PD
 *             mini's reading moving in every frame: the page does not show
 *             it there
 *   servo-hitec  the same on the Hitec session
 *   servo-current  the same as servo-grip with the INA3221 as the servo
 *             rail's meter and a window every frame whose current differs
 *             in the digits shown: the grip, the CURRENT row's value, the
 *             line and the plot, each clipped to itself
 *   supply    the supply screen with its output on, a sample every frame
 *   supply-chrome  the same, repainted in full every frame
 *   sim       the same steady state with the SIMULATION watermark over it,
 *             the only mode that blends rather than writes
 *   frame-idle the bench between samples: the panel refreshes at 39Hz and
 *             samples arrive at 20Hz, so about half of all frames have
 *             nothing new to plot.  `frame` pushes one sample per frame and
 *             is the worst case, which is what the ceiling guards.
 *   clear     a full-screen clear, for reference
 *   vlines    17 full-height vertical lines, the pathological case
 *   hlines    the same pixel count as horizontal lines
 *   held      the motor screen between two runs, its plot full and the
 *             bench disarmed
 *   throttle  `frame` with the throttle control changing every frame, the
 *             drag case
 *   <screen>  one steady frame of analyser, logs, settings, battery,
 *             balance, motor-stick or picker; settings is SETUP's tiles,
 *             settings-list PANEL's list, motor-stick MOTOR & ESC's
 *             ESC STICK session under the output strip, on its makers
 *   motor-wire  the ESC signal-wire session at rest on a read ESC: the outputs read
 *             again and the session fed every frame, nothing shown changing
 *   motor-wire-hold  the same on LEAVE's page, a finger on its 2s hold
 *   imu       SETUP > WIRELESS > IMU with an angle frame in every frame, X
 *             0.1° from the one before: the values that read differently
 *   imu-hold  the same with no new frame, a finger on CALIBRATE's 2s hold:
 *             its button
 *   balance-node  BALANCE with a balance node linked and a report in every
 *             frame whose magnitude, angle and rpm differ from the one
 *             before
 *   node-graph  SERVO NODE's GRAPH with a window in every frame, 20 of which
 *             close a second: nine plots of 10s, a mean current each
 *   wifi-idle WI-FI with the access point up, the idle time 1s shorter in
 *             every frame: the page shows it in minutes
 *   <screen>-chrome  the same, repainted in full every frame
 *   <screen>-sim     the same with the SIMULATION watermark
 *
 * Any other mode name runs as `frame`; no error is raised for a typo.
 *
 * The count depends on the addresses the frame touches, and the stack's
 * depends on what the kernel and valgrind place above it: argv, the
 * environment, the path of the executable and of the working directory.
 * main() therefore moves the stack to one fixed phase within STACK_SPAN,
 * copies the mode out of argv and reads 1MiB in order (g_wipe) before
 * anything is drawn, so the frames start from one cache state and the
 * count is the same from any directory and with any environment.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

#include "gfx.h"
#include "hitec_panel.h"
#include "imu_view.h"
#include "kst_panel.h"
#include "node_balance.h"
#include "out_bind.h"
#include "overview_screen.h"
#include "ui_focus.h"
#include "picker_screen.h"
#include "prog_registry.h"
#include "settings_screen.h"
#include "wireless_pane.h"
#include "esc_wire_panel.h"
#include "ew_map.h"
#include "link_pages_esc.h"
#include "link_pages_identity.h"
#include "link_pages_kst.h"
#include "servo_screen.h"
#include "servo_spots.h"
#include "srvn_screen.h"
#include "srvn_push.h"
#include "settings.h"
#include "splash_screen.h"
#include "supply.h"
#include "supply_screen.h"
#include "telemetry_sim.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "motor_screen.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "wifi_screen.h"
#include "wifi_spots.h"
#include "../../shared/ui/outputs/outputs_screen_test.h"
#include "../../shared/ui/prog_esc/esc_wire_panel_test.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/setup/settings_screen_test.h"

/* The IOmcu's board drawing, generated by tools/gen_board_drawing.py. */
extern const uint8_t  board_drawing_rp2350_can[];
extern const uint32_t board_drawing_rp2350_can_bytes;

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t fb[W * H];

static const ui_bench_status_t k_status = {
    .link_up = true, .armed = true, .faults = 0,
    .run_seconds = 257, .mode = "BENCH",    /* ui_band_mode(true) */
    /* Not read in this harness; the strip prints "--". */
    .mcu_temp_c = NAN,
};

/*
 * A multiple of the way size of every cache frame_cost.py models: 32KiB
 * for the L1 data cache (64KiB, 2 ways), 16KiB for the L2 (128KiB, 8 ways),
 * 4KiB for the L1 instruction cache (16KiB, 4 ways).  Two stacks at the
 * same offset within it map every line to the same set of each cache.
 */
#define STACK_SPAN  (64u * 1024u)
/* The offset within STACK_SPAN the frames are drawn at. */
#define STACK_PHASE (32u * 1024u)
/* The longest mode name; a longer one runs as `frame`. */
#define MODE_MAX    32u

/*
 * Bytes read before the first frame to empty every cache frame_cost.py
 * models: 1MiB, twice the largest L2 the ESP32-P4 takes (512KiB).  Read in
 * order, it fills every set of an LRU cache of up to 1MiB with its own
 * lines, so the frames start from one cache state whatever start-up left.
 */
#define WIPE_BYTES  (1024u * 1024u)
/* The stride of the read: the shortest line modelled, 64 bytes. */
#define WIPE_STRIDE 64u

/* The buffer the wipe reads; never written. */
static uint8_t g_wipe[WIPE_BYTES];

/* The mode, copied out of argv: argv's strings sit above the stack, at an
 * address that moves with the environment's length. */
static char g_mode[MODE_MAX];

/** @brief The session's feed in the motor-wire modes. */
static esc_prog_feed_t s_wire;

/**
 * @brief One frame's feed of the session at rest: time moves, the outputs are read
 *        again from a stack holding other bytes, and nothing the page shows changes.
 * @param i The frame.
 */
static void wire_frame(int i)
{
    esc_wire_target_t t[2];

    memset(t, (i & 1) != 0 ? 0xAA : 0x55, sizeof(t));
    t[0].target = 0u;
    t[0].gpio = 0u;
    t[1].target = LINK_EW_TARGET_PORT | 1u;
    t[1].gpio = 14u;
    esc_wire_panel_set_targets(t, 2u, true);
    s_wire.now_ms = 1000u + (uint32_t)i * 16u;
    s_wire.rd.t_ms = (uint16_t)(400u + (unsigned)i * 16u);
    esc_wire_panel_feed(&s_wire);
}

/**
 * @brief MOTOR & ESC > PROGRAM's second row, a read ESC on the session's first tab.
 */
static void wire_open(void)
{
    ui_bench_status_t st = k_status;

    st.capabilities = (uint16_t)(st.capabilities | LINK_CAP_PROGRAM);
    ui_router_set_status(&st);
    supply_screen_put(7.4f, 1.0f);
    memset(&s_wire, 0, sizeof(s_wire));
    s_wire.rd.phase = PAGE_REQ_READY;
    s_wire.rd.minor = LINK_MINOR_ESC_WIRE;
    s_wire.rd.known = true;
    s_wire.rd.gpio = 0xFFu;
    wire_frame(0);
    static const int16_t at[2][2] = { { 181, 18 }, { 279, 83 + 56 } };

    for (int k = 0; k < 2; ++k) {
        const int16_t x = at[k][0];
        const int16_t y = (int16_t)(UI_BAND_H + at[k][1]);
        const touch_event_t tap[] = {
            { .type = TOUCH_EVENT_DOWN, .point = { .id = 1, .x = x, .y = y } },
            { .type = TOUCH_EVENT_UP,   .point = { .id = 1, .x = x, .y = y } },
        };
        ui_router_event(&tap[0]);
        ui_router_event(&tap[1]);
    }
    const uint16_t len = ew_map_len(EW_FW_AM);
    const ew_field_t *f;

    s_wire.rd.state = LINK_ESC_READY;
    s_wire.rd.held = true;
    s_wire.rd.ours = true;
    s_wire.rd.gpio = 0u;
    s_wire.rd.line = LINK_ESC_LINE_UP;
    s_wire.rd.fw = EW_FW_AM;
    s_wire.rd.layout = 3u;
    s_wire.rd.len = len;
    s_wire.rd.reads = 1u;
    s_wire.rd.read_crc = 0x1234u;
    s_wire.rd.cpu = EW_CPU_ARM;
    s_wire.rd.flags = LINK_EW_F_HAVE_READ | LINK_EW_F_IN_MODE;
    s_wire.image.gen = 1u;
    s_wire.image.reads = 1u;
    s_wire.image.read_crc = 0x1234u;
    s_wire.image.len = len;
    memset(s_wire.image.page, 0xFF, sizeof(s_wire.image.page));
    for (size_t i = 0u; (f = ew_map_nth(EW_FW_AM, 3u, i)) != NULL; ++i) {
        s_wire.image.page[f->off] = f->lo;
    }
    s_wire.image.page[0] = 1u;
    s_wire.image.page[1] = 3u;
    wire_frame(1);
    wire_frame(2);
    if (esc_wire_panel_stage() != ESC_STAGE_SESSION) {
        fprintf(stderr, "bench_frame: the session is on stage %d\n",
                (int)esc_wire_panel_stage());
        exit(1);
    }
}

/**
 * @brief The AS5600's reading at @p raw counts, as the panel hands it over.
 * @param raw the count, 0 to 4095
 * @param at_ms its time, ms
 */
static void rudder_reading(uint16_t raw, uint32_t at_ms)
{
    const servo_test_enc_t e = { .valid = true, .raw = raw,
                                 .taken_ms = at_ms };
    servo_screen_encoder(&e);
}

/**
 * @brief SERVO's RUDDER screen with the AS5600 on and linked, a reading on
 *        show and the MAX of both sides taken.
 */
static void rudder_open(void)
{
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ENC_CENTER, 2048.0f);
    settings_set(SET_RUDDER_LEN_MM, 120.0f);
    servo_screen_set_link(true);
    /* The leave posts a DISARM; the bench's answer is ARMED still. */
    ui_router_goto(SCREEN_SERVO_RUDDER);
    servo_screen_set_armed(true);
    rudder_reading(2048u - 280u, 100u);
    rudder_reading(2048u + 290u, 140u);
    rudder_reading(2048u + 140u, 180u);
}

/**
 * @brief SERVO's TEST screen with the AS5600 on and linked, from RUDDER's
 *        set-up: the page of the automatic test and the limit run.
 */
static void test_open(void)
{
    rudder_open();
    ui_router_goto(SCREEN_SERVO_TEST);
    servo_screen_set_armed(true);
}

/** @brief WI-FI's view in the wifi modes, as last handed over. */
static wifi_view_t s_wifi;

/**
 * @brief WI-FI's view of frame @p i: the idle time 1s shorter than in the
 *        frame before, 599s at frame 0.
 * @param i the frame
 */
static void wifi_idle(int i)
{
    s_wifi.idle_left_s = (uint32_t)(599 - i);
    wifi_screen_set(&s_wifi);
}

/**
 * @brief The programmers' feed of frame @p i: the port in PWM, the PD mini
 *        on, its reading 3mV and 1mA off the one before.
 * @param i the frame
 */
static void prog_frame(int i)
{
    static kst_prog_feed_t k;
    static hitec_prog_feed_t h;

    memset(&k, 0, sizeof(k));
    k.now_ms = 1000u + 26u * (uint32_t)i;
    k.rd.phase = KST_LINK_READY;
    k.rd.known = true;
    k.rd.port = LINK_KST_PWM;
    k.target = 1u;
    k.port_pin[0] = 13u;
    k.port_pin_known = 1u;
    k.card = true;
    k.supply_read = true;
    k.out_mv = (uint16_t)(5000 + 3 * (i % 7));
    k.out_ma = (uint16_t)(37 + i % 5);
    k.set_mv = 5000u;
    k.set_ma = 1000u;
    kst_panel_feed(&k);
    memset(&h, 0, sizeof(h));
    h.now_ms = k.now_ms;
    h.rd.phase = HITEC_LINK_READY;
    h.rd.known = true;
    h.target = 1u;
    h.port_pin[0] = 13u;
    h.port_pin_known = 1u;
    h.card = true;
    h.supply_read = true;
    h.out_mv = k.out_mv;
    h.out_ma = k.out_ma;
    hitec_panel_feed(&h);
}

/**
 * @brief SERVO's KST or HITEC screen opened, the tester on PROG PORT 1.
 * @param row 0 the KST session, 1 the Hitec one
 */
static void prog_open(int row)
{
    ui_bench_status_t st = k_status;

    st.armed = false;
    st.capabilities = (uint16_t)(st.capabilities | LINK_CAP_SERVO_PWM);
    ui_router_set_status(&st);
    prog_registry_set_ports(0u, 0u);
    servo_screen_set_drive(1u, 13u, true);
    prog_frame(0);
    ui_router_goto(row == 0 ? SCREEN_SERVO_KST : SCREEN_SERVO_HITEC);
}

/**
 * @brief The IMU's view of frame @p i: the sensor bound and connected at
 *        50Hz, X 0.1° further in every frame when @p move.
 * @param i the frame
 * @param move whether the angle moves
 */
static void imu_frame(int i, bool move)
{
    imu_view_t v;

    memset(&v, 0, sizeof(v));
    v.link = IMU_LINK_CONNECTED;
    strcpy(v.bound_addr, "98D3:31:F5A1B2");
    strcpy(v.bound_name, "HC-06");
    v.r.valid = true;
    v.r.taken_ms = 1000u + 20u * (uint32_t)i;
    v.r.angle[0] = 10.7f + (move ? 0.1f * (float)(i % 20) : 0.0f);
    v.r.angle[1] = 0.3f;
    v.r.angle[2] = 87.2f;
    v.r.rate_dhz = 500u;
    v.r.battery_v = 3.95f;
    v.r.temp_c = NAN;
    v.r.frames = 100u + 3u * (uint32_t)i;
    imu_view_set(&v);
}

/**
 * @brief The balance node's report @p i, fed as a fresh one: the
 *        magnitude 0.01g, the angle 1° and the rpm 10rpm from the one
 *        before, so each value shown changes.
 * @param i the report
 */
static void node_frame(int i)
{
    rcnode_bal_report_t r;

    memset(&r, 0, sizeof(r));
    r.hdr.type = RCNODE_T_BAL_REPORT;
    r.hdr.seq = (uint8_t)i;
    r.hdr.t_node = 250000u * (uint32_t)(i + 1);
    r.flags = RCNODE_BF_VALID | RCNODE_BF_INDEX_SEEN | RCNODE_BF_DC_OK
              | RCNODE_BF_QUALITY;
    r.quality = (uint8_t)(90 + i % 10);
    r.rpm = (uint16_t)(8000 + 10 * (i % 20));
    r.mag_1x = (uint16_t)(420 + 10 * (i % 20));
    r.phase_1x = (uint16_t)(2650 + 10 * (i % 20));
    node_balance_feed(true, &r, 10u);
}

/** @brief The windows GRAPH's 10s hold. */
#define NODE_WINS 200

/**
 * @brief A window of the servo node with nine mean currents, each a wave of
 *        its own.
 * @param i the window
 */
static void node_window(int i)
{
    static srv_view_t v;
    rcnode_srv_win_t x;

    memset(&x, 0, sizeof(x));
    v.link = (uint8_t)SRV_LINK_UP;
    v.fresh = v.alive = v.win_fresh = true;
    v.win_st = (uint8_t)SRV_WINS_ON;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.arm = RCNODE_SRV_ARMED;
    v.f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED
                | RCNODE_SF_RAIL;
    v.f.fitted = v.f.port_on = 0x01FFu;
    v.f.rail_mv = 6020u;
    x.num = (uint16_t)(4000 + i);
    x.state = v.f.arm;
    x.flags = RCNODE_SWF_SENSE | RCNODE_SWF_IOMCU;
    x.active = x.have_i = x.have_v = 0x01FFu;
    for (int k = 0; k < (int)RCNODE_SRV_CH; ++k) {
        const int at = (i * (k + 3)) % 80;
        x.ch[k].mean_ma = (int16_t)(100 + 20 * (at < 40 ? at : 80 - at));
        x.ch[k].max_ma = (int16_t)(x.ch[k].mean_ma + 60);
        x.ch[k].mean_mv = 6000u;
    }
    srvn_push(&v, &x, 1000u + 50u * (uint32_t)i);
    srvn_screen_set_view(&v, 1000u + 50u * (uint32_t)i);
}

/** @brief SERVO NODE's GRAPH opened, its 10s full. */
static void node_graph_open(void)
{
    for (int i = 0; i < NODE_WINS; ++i) {
        node_window(i);
    }
    const gfx_rect_t r = srvn_part_rect(SRVN_P_TAB, SRVN_TAB_GRAPH);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y + r.h / 2) } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/**
 * @brief SETUP's list dragged until CALIBRATE's row shows whole, then a
 *        finger down on its 2s hold.
 */
static void imu_hold(void)
{
    wl_row_t rows[WL_ENTRY_ROWS_MAX];
    const int n = wireless_pane_rows(WL_ENTRY_IMU, rows, WL_ENTRY_ROWS_MAX);
    int row = 0;
    while (row < n && rows[row].custom != &wireless_pane_imu_cal_row) {
        ++row;
    }
    const gfx_rect_t pane = settings_screen_list_rect();
    for (int k = 0; k < 8; ++k) {
        const gfx_rect_t r = settings_screen_row_rect(row);
        if (r.y >= pane.y && r.y + r.h <= pane.y + pane.h) {
            break;
        }
        touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                            .point = { .id = 1, .x = (int16_t)(pane.x + 20),
                                       .y = (int16_t)(UI_BAND_H + pane.y
                                                      + pane.h / 2) } };
        ui_router_event(&e);
        e.type = TOUCH_EVENT_MOVE;
        for (int s = 0; s < 7; ++s) {
            e.point.y = (int16_t)(e.point.y - 20);
            ui_router_event(&e);
        }
        e.type = TOUCH_EVENT_UP;
        ui_router_event(&e);
    }
    const gfx_rect_t b = settings_screen_row_part(row, SETTINGS_ROW_HOLD);
    const touch_event_t e = {
        .type = TOUCH_EVENT_DOWN,
        .point = { .id = 1, .x = (int16_t)(b.x + b.w / 2),
                   .y = (int16_t)(UI_BAND_H + b.y + b.h / 2) } };
    ui_router_event(&e);
}

/**
 * @brief BACK's LEAVE page, a finger on its hold: every tick moves the fill.
 */
static void wire_hold(void)
{
    const gfx_rect_t back = esc_wire_panel_back_rect();
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(back.x + back.w / 2),
                                   .y = (int16_t)(UI_BAND_H + back.y + back.h / 2) } };

    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    const gfx_rect_t h = esc_wire_panel_hold_rect();

    e.type = TOUCH_EVENT_DOWN;
    e.point.x = (int16_t)(h.x + h.w / 2);
    e.point.y = (int16_t)(UI_BAND_H + h.y + h.h / 2);
    ui_router_event(&e);
}

/**
 * @brief Draw @p frames frames of @p mode, the bench proper.
 *
 * @param frames Frames to draw.
 * @param mode   The mode, one of the names in the header comment.
 * @return 0.
 */
static __attribute__((noinline)) int bench(int frames, const char *mode)
{

    gfx_canvas_t c;
    gfx_canvas_init(&c, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_router_init();
    ui_router_set_status(&k_status);

    if (strcmp(mode, "clear") == 0) {
        for (int i = 0; i < frames; ++i) {
            gfx_clear(&c, (gfx_color_t)(0x1234 + i));
        }
        return 0;
    }
    if (strcmp(mode, "vlines") == 0) {
        for (int f = 0; f < frames; ++f) {
            for (int i = 0; i < 17; ++i) {
                gfx_fill_rect(&c, i * 47, 0, 1, H, (gfx_color_t)(0x4321 + f));
            }
        }
        return 0;
    }
    if (strcmp(mode, "hlines") == 0) {
        /* The same pixel count as vlines, drawn as rows.  The difference is
         * the cost of column-major drawing. */
        for (int f = 0; f < frames; ++f) {
            for (int i = 0; i < 17; ++i) {
                gfx_fill_rect(&c, 0, i * 28, H, 1, (gfx_color_t)(0x4321 + f));
            }
        }
        return 0;
    }

    const size_t mode_len = strlen(mode);
    const bool want_sim =
        (strcmp(mode, "sim") == 0)
        || (mode_len > 4 && strcmp(mode + mode_len - 4, "-sim") == 0);
    if (want_sim) {
        ui_bench_status_t sim = k_status;
        sim.simulated = true;
        ui_router_set_status(&sim);
    }

    const bool servo = (strncmp(mode, "servo", 5) == 0);
    const bool supply = (strncmp(mode, "supply", 6) == 0);
    ui_screen_id_t start = SCREEN_MOTOR;
    /* "overview-guide": the menu with its guide open at page 1, the dock
     * drawn and the marks over the live half every frame. */
    const bool guide = (strcmp(mode, "overview-guide") == 0);
    if (strcmp(mode, "overview") == 0 || guide) {
        start = SCREEN_OVERVIEW;
    } else if (supply) {
        start = SCREEN_SUPPLY;
        supply_screen_set_model(true);
        supply_screen_set_output(true);
    } else if (servo) {
        start = SCREEN_SERVO_LIVE;
    }
    /* The screens that carry no mode of their own: what one steady frame of
     * each costs once both framebuffers hold its chrome. */
    static const struct { const char *name; ui_screen_id_t id; } k_plain[] = {
        { "analyser",   SCREEN_ANALYSER },
        { "logs",       SCREEN_LOGS },
        { "settings",   SCREEN_SETUP },
        { "settings-list", SCREEN_SETUP },
        { "balance-node", SCREEN_BALANCE },
        { "balance",    SCREEN_BALANCE },
        { "node-graph", SCREEN_SERVO_NODE },
        { "motor-stick", SCREEN_MOTOR },
        { "motor-wire-hold", SCREEN_MOTOR },
        { "motor-wire", SCREEN_MOTOR },
        /* The picker with the IOmcu's drawing of the RP2350-CAN: an
         * outline, 102 shapes and 40 pad rings on a full repaint. */
        { "picker",     SCREEN_OUTPUTS },
        /* WI-FI with the access point up; "wifi-keys" is the same
         * screen with the Wi-Fi keyboard open, a key typed every frame. */
        { "wifi-keys",  SCREEN_WIFI },
        { "wifi-idle",  SCREEN_WIFI },
        { "wifi",       SCREEN_WIFI },
        { "imu-hold",   SCREEN_SETUP },
        { "imu",        SCREEN_SETUP },
    };
    bool plain = false;
    bool plain_chrome = false;
    const bool focus = (strcmp(mode, "overview-focus") == 0);
    if (focus) {
        start = SCREEN_OVERVIEW;
        plain = true;
    }
    for (size_t k = 0; k < sizeof(k_plain) / sizeof(k_plain[0]); ++k) {
        const char *n = k_plain[k].name;
        const size_t len = strlen(n);
        if (strcmp(mode, n) == 0) {
            start = k_plain[k].id;
            plain = true;
            break;
        }
        /* "<screen>-chrome": the same screen repainting in full every frame,
         * which is what an invalidation on every frame costs. */
        if (strncmp(mode, n, len) == 0 && strcmp(mode + len, "-chrome") == 0) {
            start = k_plain[k].id;
            plain = true;
            plain_chrome = true;
            break;
        }
        /* "<screen>-sim": the same screen with the SIMULATION watermark, which
         * the panel paints over the whole canvas on every frame. */
        if (strncmp(mode, n, len) == 0 && strcmp(mode + len, "-sim") == 0) {
            start = k_plain[k].id;
            plain = true;
            break;
        }
    }
    if (start == SCREEN_OUTPUTS) {
        outbind_t b;
        outbind_init(&b);
        outbind_set_board(&b, (uint16_t)OUTBIND_BOARD_PICO_HEADER);
        outbind_set_proto(&b, 1u);                 /* SERVO PWM */
        outputs_screen_set_binding(&b);
        picker_screen_set_binding(&b);
        (void)picker_screen_set_drawing(board_drawing_rp2350_can,
                                        board_drawing_rp2350_can_bytes, NULL);
    }
    /* The node linked before BALANCE opens, as on the panel. */
    const bool bnode = strcmp(mode, "balance-node") == 0;
    if (bnode) {
        node_frame(0);
    }
    ui_router_goto(start);
    if (focus) {
        ui_focus_set_link(true, false);
    }
    const bool ngraph = strncmp(mode, "node-graph", 10) == 0;
    if (ngraph) {
        node_graph_open();
    }

    if (guide) {
        /* A tap on the band's "?". */
        const gfx_rect_t q = ui_band_guide_rect();
        touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                            .point = { .id = 1,
                                       .x = (int16_t)(q.x + q.w / 2),
                                       .y = (int16_t)(q.y + q.h / 2) } };
        ui_router_event(&e);
        e.type = TOUCH_EVENT_UP;
        ui_router_event(&e);
    }

    if (strncmp(mode, "motor-stick", 11) == 0) {
        /* PROGRAM, the strip's second tab at x 181, and its STICK MENU row
         * at (279, 65): the session opens full width. */
        static const int16_t at[2][2] = { { 181, 18 }, { 279, 65 } };
        for (int k = 0; k < 2; ++k) {
            const int16_t x = at[k][0];
            const int16_t y = (int16_t)(UI_BAND_H + at[k][1]);
            const touch_event_t tap[] = {
                { .type = TOUCH_EVENT_DOWN,
                  .point = { .id = 1, .x = x, .y = y } },
                { .type = TOUCH_EVENT_UP,
                  .point = { .id = 1, .x = x, .y = y } },
            };
            ui_router_event(&tap[0]);
            ui_router_event(&tap[1]);
        }
    }

    const bool wire = strncmp(mode, "motor-wire", 10) == 0;

    if (wire) {
        wire_open();
    }
    if (strcmp(mode, "motor-wire-hold") == 0) {
        wire_hold();
    }

    if (strncmp(mode, "settings-list", 13) == 0) {
        /* SETUP opens on its tiles: the first, PANEL, opens its list. */
        gfx_rect_t r = gfx_rect_make(0, 0, 0, 0);
        (void)settings_hub_slot(0, &r);
        const int16_t x = (int16_t)(r.x + r.w / 2);
        const int16_t y = (int16_t)(UI_BAND_H + r.y + r.h / 2);
        const touch_event_t tile[] = {
            { .type = TOUCH_EVENT_DOWN, .point = { .id = 1, .x = x, .y = y } },
            { .type = TOUCH_EVENT_UP,   .point = { .id = 1, .x = x, .y = y } },
        };
        ui_router_event(&tile[0]);
        ui_router_event(&tile[1]);
    }

    if (start == SCREEN_WIFI) {
        wifi_view_t v;
        memset(&v, 0, sizeof(v));
        v.code_on = true;
        strcpy(v.name, "rcbench-3F7A");
        strcpy(v.pass, "k7mqx3ha");
        strcpy(v.code, "r4tcw9pe");
        v.radio = WIFI_RADIO_AP;
        v.channel = 6;
        v.idle_left_s = 600;
        if (strcmp(mode, "wifi-keys") == 0) {
            /* CHOOSE HOME NETWORK, a list of one, its row: the password
             * keyboard.  Every key typed repaints the whole screen. */
            v.radio = WIFI_RADIO_OFF;
            wifi_screen_set(&v);
            const touch_event_t taps[] = {
                { .type = TOUCH_EVENT_DOWN,
                  .point = { .id = 1, .x = WF_BTN_CX(2), .y = UI_BAND_H + WF_BTN_CY(2) } },
                { .type = TOUCH_EVENT_UP,
                  .point = { .id = 1, .x = WF_BTN_CX(2), .y = UI_BAND_H + WF_BTN_CY(2) } },
            };
            ui_router_event(&taps[0]);
            ui_router_event(&taps[1]);
            v.scanned = true;
            v.scan_n = 1;
            strcpy(v.scan[0], "Workshop 2.4");
            v.rssi[0] = -43;
            wifi_screen_set(&v);
            const touch_event_t row[] = {
                { .type = TOUCH_EVENT_DOWN,
                  .point = { .id = 1, .x = WF_ROW_CX(0), .y = UI_BAND_H + WF_ROW_CY(0) } },
                { .type = TOUCH_EVENT_UP,
                  .point = { .id = 1, .x = WF_ROW_CX(0), .y = UI_BAND_H + WF_ROW_CY(0) } },
            };
            ui_router_event(&row[0]);
            ui_router_event(&row[1]);
            plain_chrome = true;
        } else {
            wifi_screen_set(&v);
        }
        s_wifi = v;
    }

    const bool imu = strcmp(mode, "imu") == 0
                     || strcmp(mode, "imu-hold") == 0;
    if (imu) {
        settings_set(SET_IMU_EN, 1.0f);
        settings_screen_open_on(SET_CAT_WIRELESS, WL_ENTRY_IMU);
        imu_frame(0, false);
        ui_router_tick(0.026f);
        if (strcmp(mode, "imu-hold") == 0) {
            imu_hold();
            ui_router_tick(0.026f);
        }
    }

    const bool prog = strcmp(mode, "servo-kst") == 0
                      || strcmp(mode, "servo-hitec") == 0;
    if (servo) {
        /* A position is taken only on an armed bench.  The arm's flash
         * repaints ARM for UI_HOLD_FLASH_MS, which is no part of a steady
         * frame: it is spent here, before the warm renders. */
        servo_screen_set_armed(!prog);
        servo_screen_set_commanded(38.0f);
        if (prog) {
            prog_open(strcmp(mode, "servo-kst") == 0 ? 0 : 1);
        }
        if (strcmp(mode, "servo-current") == 0) {
            servo_screen_source(SERVO_SOURCE_INA3221, 1u);
        }
        if (strcmp(mode, "servo-rudder") == 0) {
            rudder_open();
        }
        if (strcmp(mode, "servo-test") == 0) {
            test_open();
        }
        /* One tick a phase, and the first spends nothing. */
        for (int f = 0; f <= UI_HOLD_FLASH_MS / UI_HOLD_FLASH_PHASE_MS; ++f) {
            ui_router_tick((float)UI_HOLD_FLASH_PHASE_MS / 1000.0f);
        }
        for (int f = 0; f < 4; ++f) {
            ui_router_tick(0.0f);
            ui_router_render(&c, f & 1);
        }
    }

    /* The plot advances only while the bench is armed, and every motor mode
     * but "held" measures a running one, so the arm comes before the warm
     * renders and before the samples. */
    motor_screen_set_armed(true);

    telemetry_sim_t sim;
    bench_state_t bench;
    memset(&bench, 0, sizeof(bench));
    telemetry_sim_init(&sim, NULL);
    const bool feed = (strcmp(mode, "frame-idle") != 0);

    supply_sim_t   sup_sim;
    supply_state_t sup;
    memset(&sup, 0, sizeof(sup));
    supply_sim_init(&sup_sim);
    supply_sim_output(&sup_sim, true);

    /*
     * "held" measures the frame between two runs, so the run has to be over
     * before the first measured frame.  It is filled and ended here rather
     * than part way through the loop: this harness is invoked for 1 frame and
     * for 11, and the cost is the difference between them, so anything that
     * happens after frame 11 is never measured at all.
     */
    if (strcmp(mode, "held") == 0) {
        for (int i = 0; i < 200; ++i) {
            telemetry_sim_step(&sim, 60.0f, 0.05f, &bench);
            motor_screen_push(&bench);
        }
        motor_screen_set_armed(false);
    }

    /* Warm both framebuffers the way the panel does, before measuring. */
    ui_router_render(&c, 0);
    ui_router_render(&c, 1);

    for (int i = 0; i < frames; ++i) {
        if (plain) {
            if (plain_chrome) {
                ui_router_invalidate();
            }
            if (wire) {
                wire_frame(i);
            }
            if (strcmp(mode, "imu") == 0) {
                imu_frame(i + 1, true);
            }
            if (strcmp(mode, "wifi-idle") == 0) {
                wifi_idle(i);
            }
            if (focus) {
                (void)ui_focus_turn(1);
            }
            if (bnode) {
                node_frame(i + 1);
            }
            if (ngraph) {
                node_window(NODE_WINS + i);
            }
            ui_router_tick(0.026f);
            ui_router_render(&c, i & 1);
            continue;
        }
        if (servo) {
            /* "servo" moves the arm every frame: the drag case, and the
             * worst one.  "servo-grip" holds it still, so only the grip
             * breathes, which is the frame the clipped repaint exists for. */
            if (strcmp(mode, "servo") == 0 || strcmp(mode, "servo-test") == 0) {
                servo_screen_set_commanded(38.0f + (float)((i % 20) - 10));
            }
            if (strcmp(mode, "servo-rudder") == 0
                || strcmp(mode, "servo-test") == 0) {
                /* A reading a frame, 3 counts (0.26°) apart: the readout
                 * and the drawing change on every one. */
                rudder_reading((uint16_t)(2048u + 140u + 3u * (unsigned)(i % 16)),
                               200u + 40u * (uint32_t)i);
            }
            if (prog) {
                prog_frame(i + 1);
            }
            servo_screen_feedback(servo_screen_commanded(), 0.4f, true);
            if (strcmp(mode, "servo-current") == 0) {
                /* A window in every frame: 20 close a second and the panel
                 * draws 39 frames, into two buffers in turn, so each window
                 * is painted twice and no frame is without one. */
                const sense_link_win_t w = {
                    .number  = (uint16_t)i,
                    .current = true, .voltage = true,
                    .mean_ma = (int16_t)(300 + 37 * (i % 9)),
                    .max_ma  = 900, .min_ma = 20,
                    .mean_mv = 5980u, .min_mv = 5900u,
                };
                servo_screen_window(&w, SERVO_SOURCE_INA3221, 1u);
            }
            ui_router_tick(0.026f);
            ui_router_render(&c, i & 1);
            continue;
        }
        if (supply) {
            /* A sample every frame is the plot's worst case, as `frame` is
             * the motor bench's. */
            supply_sim_step(&sup_sim, 0.05f, &sup);
            supply_screen_push(&sup);
            if (strcmp(mode, "supply-chrome") == 0) {
                ui_router_invalidate();
            }
            ui_router_tick(0.026f);
            ui_router_render(&c, i & 1);
            continue;
        }
        if (feed) {
            telemetry_sim_step(&sim, 60.0f, 0.05f, &bench);
            motor_screen_push(&bench);
        }
        if (strcmp(mode, "throttle") == 0) {
            /* A finger on the throttle: the control revision moves on every
             * frame, which is the drag case and the screen's worst one. */
            motor_screen_set_throttle((float)(i % 100));
        }
        if (strcmp(mode, "chrome") == 0) {
            /* Nothing cached: what repainting the chrome every frame costs. */
            ui_router_invalidate();
        }
        ui_router_render(&c, i & 1);
    }
    return 0;
}

/**
 * @brief Draw from a stack at a fixed phase within STACK_SPAN.
 *
 * argv is (frames, mode).  frame_cost.py measures the difference between a
 * 1-frame run and an 11-frame run, so process start-up, the first paint into
 * each buffer and the cachegrind harness cancel out.  The frame count is
 * therefore honoured exactly, and frame_cost.py writes it in three digits,
 * so both runs start from stacks laid out alike.  The gap the array leaves
 * is never touched.
 *
 * @param argc The argument count.
 * @param argv The program, the frame count and the mode.
 * @return 0.
 */
int main(int argc, char **argv)
{
    const int frames = (argc > 1) ? atoi(argv[1]) : 1;
    const char *arg = (argc > 2) ? argv[2] : "frame";
    if (strlen(arg) < MODE_MAX) {
        strcpy(g_mode, arg);
    } else {
        strcpy(g_mode, "frame");
    }
    char here;
    const uintptr_t sp = (uintptr_t)&here;
    /* The stack grows down: drop it by its distance above the phase. */
    const size_t drop = (size_t)((sp - STACK_PHASE) & (STACK_SPAN - 1u));
    char gap[drop + 1u];
    __asm__ volatile("" : : "r"(gap) : "memory");
    /* Start-up's lines sit at addresses that move with the path and the
     * environment, and where they share a set with a frame's lines they
     * can move a fill between the 1-frame and the 11-frame run.  Reading
     * g_wipe in order evicts them, from both runs alike. */
    for (size_t i = 0u; i < WIPE_BYTES; i += WIPE_STRIDE) {
        (void)*(volatile const uint8_t *)&g_wipe[i];
    }
    return bench(frames, g_mode);
}
