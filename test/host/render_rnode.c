/**
 * @file
 * @brief Renders the round node's faces from fixed states to a PPM
 *        (portable pixmap) image: the pixels the Waveshare
 *        ESP32-S3-Touch-LCD-1.85's frame holds, built by the code the node
 *        runs (firmware/node/main/node_rface.c) and drawn by
 *        dk518_render_scene() (shared/dial).  Driven by
 *        tools/render_rnode.py, whose committed images CI compares with
 *        the current render.
 *
 *     render_rnode <out.ppm> <scene> <en|de> [c6147 [left|right]]
 *
 * With c6147 the same scene is drawn by dkr_render_scene() at 172 x 320,
 * the Waveshare ESP32-C6-Touch-LCD-1.47's frame, with that board's name
 * and its parts on the I2C scan; its ANGLE SETUP offers ORIENTATION.  With
 * left or right the frame is turned to 320 x 172 landscape, USB-C at the
 * left or the right, CALIBRATE names the edges as that screen reads, and
 * the boot face is the ANGLE role's: the POWER role draws in portrait.
 *
 * Scenes: boot (3s in, no link), meter (a run on a 6S pack, linked),
 * no-sensor (no window, no link, on USB), extremes (the run's highest and
 * lowest), setup-list (SETUP on SHUNT), setup-role (ROLE's choice),
 * setup-addr (INA228 ADDRESS's choice on 0x45), setup-shunt (SHUNT at
 * 125µΩ), setup-name (NAME 4 characters into F5B-PACK), setup-scan (I2C SCAN of the
 * 1.85's bus with a MATEK INA228 board and a TMP1075), update-ask (an
 * update offered).  ANGLE role (node_aface.c), LENGTH 60mm: angle
 * (+12.4°, linked), angle-local (-23.0°, no link), angle-steep (+8.7° about
 * Y, 0.62g, not calibrated), angle-too-steep (+3.1°, 0.31g), angle-no-length,
 * zero-hold (the middle held 600ms), zero-set, zero-panel (refused while
 * linked), cal-step (step 3 at 1.2s of 2s), cal-taken, cal-result,
 * cal-edge (step 5 held still), angle-setup (the list on LENGTH),
 * angle-length (LENGTH's value face at 60mm), angle-turn (ORIENTATION's
 * choice on USB-C LEFT), battery-low (3.48V), off-warn, off-ask,
 * battery-empty, on-usb.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "dk518_face.h"
#include "dkr_face.h"
#include "ncore_role.h"
#include "node_rface.h"

/** @brief The frame: the 1.85's 360 x 360, or the C6-1.47's 172 x 320. */
static gfx_color_t s_fb[DK518_SIZE * DK518_SIZE];
/** @brief The frame's width and height, pixels. @{ */
static int s_w = DK518_SIZE;
static int s_h = DK518_SIZE; /**< height */
/** @} */
/** @brief The board's line on the boot face. */
static const char *s_board = "WAVESHARE 1.85";
/** @brief The C6-1.47's screen offers ORIENTATION. */
static bool s_turns;

/** @brief The 1.85's parts on its I2C bus, as node_rdisp.c names them. */
static const nscan_part_t k_parts[] = {
    { 0x20u, "TCA9554" }, { 0x51u, "PCF85063" }, { 0x6Bu, "QMI8658" },
};
/** @brief The C6-1.47's parts on its I2C bus, as node_rdisp.c names them. */
static const nscan_part_t k_parts_c6147[] = {
    { 0x63u, "AXS5106L" }, { 0x6Bu, "QMI8658" },
};

/**
 * @brief Write the frame as a binary PPM.
 * @param path the file
 * @return 0, or 1 when it cannot be written
 */
static int write_ppm(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        perror(path);
        return 1;
    }
    fprintf(f, "P6\n%d %d\n255\n", s_w, s_h);
    for (int i = 0; i < s_w * s_h; ++i) {
        uint8_t rgb[3];
        gfx_unpack(s_fb[i], &rgb[0], &rgb[1], &rgb[2]);
        fwrite(rgb, 1, 3, f);
    }
    return fclose(f) == 0 ? 0 : 1;
}

/**
 * @brief A run on a 6S pack: 25.15V at rest, 68.4A at its peak, 35.2A
 *        now; 1234mAh and 27.8Wh used; 71.5°C on the hottest TMP1075.
 * @param l    receives the readings
 * @param lang RCNODE_LANG_*
 */
static void live_run(nrf_live_t *l, uint8_t lang)
{
    nv_stats_t st;
    memset(l, 0, sizeof *l);
    l->lang = lang;
    nv_stats_init(&st);
    nv_stats_add(&st, 25150, 200000);
    nv_stats_add(&st, 21480, 68400000);
    nv_stats_frame(&st, &l->f);
    nv_stats_add(&st, 22180, 35240000);
    nv_stats_frame(&st, &l->f);
    l->acc = true;
    l->q_uc = 1234LL * 3600000LL;
    l->e_mj = 278LL * 360000LL;
    l->temp_ok = true;
    l->temp_mdeg = 71500;
    l->fs_ma = nrf_fs_ma(125u, 0u);
    l->v_ref_mv = 25150;
    l->linked = true;
    l->rssi_ok = true;
    l->rssi = -65;
    l->batt_mv = 3950u;
    l->ble_name = "rcbench-pwr-3A10";
    l->version = "0.23.18";
    l->board = s_board;
}

/**
 * @brief Mark an address in a scan.
 * @param r   the scan
 * @param a   the address
 * @param ina an INA228 answers there
 * @param tmp a TMP1075 answers there
 */
static void mark(nscan_t *r, uint8_t a, bool ina, bool tmp)
{
    r->answered[a / 8u] |= (uint8_t)(1u << (a & 7u));
    ++r->n;
    if (ina) {
        r->ina228[a / 8u] |= (uint8_t)(1u << (a & 7u));
        ++r->n_ina228;
    }
    if (tmp) {
        r->tmp1075[a / 8u] |= (uint8_t)(1u << (a & 7u));
        ++r->n_tmp1075;
    }
}

/**
 * @brief Open SETUP and move the list's focus to a row.
 * @param s   the state
 * @param row nrf_row_t
 */
static void setup_at(nrf_t *s, unsigned row)
{
    (void)nrf_press(s, 100u, false);
    nrf_turn(s, (int32_t)row, 200u);
}

/**
 * @brief Put a scene's state together.
 * @param name the scene
 * @param s    the state, a POWER node started at 0ms
 * @param l    the readings
 * @param now  receives the clock
 * @return 0, or 1 for an unknown scene
 */
static int state_of(const char *name, nrf_t *s, nrf_live_t *l, uint32_t *now)
{
    *now = 3000u;
    if (strcmp(name, "boot") == 0) {
        l->linked = false;
        return 0;
    }
    if (strcmp(name, "meter") == 0 || strcmp(name, "extremes") == 0
        || strcmp(name, "no-sensor") == 0) {
        (void)nrf_tick(s, NRF_BOOT_MS, false);
        *now = NRF_BOOT_MS;
        if (name[0] == 'e') {
            nrf_turn(s, 1, NRF_BOOT_MS);
        } else if (name[0] == 'n') {
            memset(&l->f, 0, sizeof l->f);
            l->acc = false;
            l->temp_ok = false;
            l->linked = false;
            l->batt_mv = 0u;
        }
        return 0;
    }
    l->linked = false;
    if (strcmp(name, "setup-list") == 0) {
        setup_at(s, NRF_ROW_SHUNT);
    } else if (strcmp(name, "setup-role") == 0) {
        setup_at(s, NRF_ROW_ROLE);
        (void)nrf_press(s, 300u, false);
    } else if (strcmp(name, "setup-addr") == 0) {
        setup_at(s, NRF_ROW_ADDR);
        (void)nrf_press(s, 300u, false);
        nrf_turn(s, 6, 400u);
    } else if (strcmp(name, "setup-shunt") == 0) {
        setup_at(s, NRF_ROW_SHUNT);
        (void)nrf_press(s, 300u, false);
        nrf_turn(s, -15, 400u);
    } else if (strcmp(name, "setup-name") == 0) {
        setup_at(s, NRF_ROW_NAME);
        strcpy(s->edit.name, "F5B-PACK");
        for (int i = 0; i < 5; ++i) {
            (void)nrf_press(s, 300u, false);
        }
    } else if (strcmp(name, "setup-scan") == 0) {
        nscan_t r;
        memset(&r, 0, sizeof r);
        r.done = true;
        if (s_turns) {                  /* the C6-1.47's own parts */
            mark(&r, 0x40u, true, false);
            mark(&r, 0x48u, false, true);
            mark(&r, 0x63u, false, false);
        } else {
            mark(&r, 0x20u, false, false);
            mark(&r, 0x40u, true, false);
            mark(&r, 0x48u, false, true);
            mark(&r, 0x51u, false, false);
        }
        mark(&r, 0x6Bu, false, false);
        setup_at(s, NRF_ROW_SCAN);
        (void)nrf_press(s, 300u, false);
        nrf_scan_done(s, &r);
        nrf_turn(s, 1, 400u);
    } else {
        return 1;
    }
    return 0;
}

/**
 * @brief A linked ANGLE node at +12.4° about X, LENGTH 60mm from the
 *        panel, a good hinge, calibrated.
 * @param s    receives the state, past its boot face
 * @param l    receives the readings
 * @param lang RCNODE_LANG_*
 */
static void angle_of(nrf_t *s, nrf_live_t *l, uint8_t lang)
{
    nst_vals_t v;
    naf_set_t a;
    memset(&v, 0, sizeof v);
    v.shunt = 200u;
    nrf_init(s, &v, RCNODE_ROLE_ANGLE,
             (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                       | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)), NULL, 0u, 0u);
    naf_set_default(&a);
    a.len_mm = 60u;
    nrf_aset(s, &a);
    nrf_turns(s, s_turns);
    (void)nrf_tick(s, NRF_BOOT_MS, false);
    memset(l, 0, sizeof *l);
    l->lang = lang;
    l->linked = true;
    l->rssi_ok = true;
    l->rssi = -55;
    l->batt_mv = 3950u;
    l->ble_name = "rcbench-ang-3A10";
    l->version = "0.24.0";
    l->board = s_board;
    l->ang.online = true;
    l->ang.have = true;
    l->ang.deg = 12.4f;
    l->ang.q = 0.98f;
    l->ang.cal = true;
    l->ang.len_mm = 60u;
}

/**
 * @brief Open the ANGLE SETUP on a row.
 * @param s   the state
 * @param row nrf_row_t
 */
static void angle_setup_at(nrf_t *s, uint8_t row)
{
    uint8_t rows[NRF_ROW_N];
    (void)nrf_press(s, NRF_BOOT_MS, false);
    const unsigned n = nrf_rows(s, rows);
    for (unsigned i = 0u; i < n; ++i) {
        if (rows[i] == row) {
            nrf_turn(s, (int32_t)i, NRF_BOOT_MS);
        }
    }
}

/**
 * @brief An ANGLE scene.
 * @param name the scene
 * @param lang RCNODE_LANG_*
 * @param sc   receives it
 * @return 0, or 1 when it is no ANGLE scene
 */
static int angle_scene(const char *name, uint8_t lang, dial_scene_t *sc)
{
    nrf_t s;
    nrf_live_t l;
    ncore_latch_out_t o;
    angle_of(&s, &l, lang);
    memset(&o, 0, sizeof o);
    if (strcmp(name, "angle-local") == 0 || strcmp(name, "zero-hold") == 0
        || strcmp(name, "zero-set") == 0) {
        l.linked = false;
        l.ang.deg = name[0] == 'a' ? -23.0f : 3.7f;
        l.hold_ms = name[5] == 'h' ? 600u : 0u;
        if (name[5] == 's') {
            nrf_zero_done(&s, NAF_ZERO_TAKEN, NRF_BOOT_MS);
            l.ang.deg = 0.0f;
            l.ang.zeroed = true;
        }
    } else if (strcmp(name, "angle-steep") == 0) {
        naf_set_t a = s.aset;
        a.axis = NAF_AXIS_Y;
        nrf_aset(&s, &a);
        l.ang.deg = 8.7f;
        l.ang.q = 0.62f;
        l.ang.cal = false;
    } else if (strcmp(name, "angle-too-steep") == 0) {
        l.ang.deg = 3.1f;
        l.ang.q = 0.31f;
    } else if (strcmp(name, "angle-no-length") == 0) {
        l.ang.len_mm = 0u;
    } else if (strcmp(name, "zero-panel") == 0) {
        l.ang.deg = 3.7f;
        nrf_zero_done(&s, NAF_ZERO_LINKED, NRF_BOOT_MS);
    } else if (strcmp(name, "battery-low") == 0) {
        l.batt_mv = 3480u;
    } else if (strncmp(name, "cal-", 4) == 0) {
        l.linked = false;
        angle_setup_at(&s, NRF_ROW_CAL);
        (void)nrf_press(&s, NRF_BOOT_MS, false);
        for (int k = 0; k < 2; ++k) {
            nrf_cal_taken(&s, true);
            (void)nrf_press(&s, NRF_BOOT_MS, false);
        }
        l.ang.cal_ms = 1200u;
        l.ang.cal_spread_mg = 3u;
        l.ang.cal_mg = 1000u;
        if (strcmp(name, "cal-edge") == 0) {
            for (int k = 0; k < 2; ++k) {
                nrf_cal_taken(&s, true);
                (void)nrf_press(&s, NRF_BOOT_MS, false);
            }
        } else if (strcmp(name, "cal-taken") == 0) {
            nrf_cal_taken(&s, true);
        } else if (strcmp(name, "cal-result") == 0) {
            static const uint16_t g[NAF_CAL_STEPS] = { 998u, 1003u, 1001u,
                                                       999u, 1002u, 997u };
            s.cal.step = NAF_CAL_STEPS - 1u;
            nrf_cal_done(&s, true, g, true);
        } else if (strcmp(name, "cal-step") != 0) {
            return 1;
        }
    } else if (strcmp(name, "angle-turn") == 0) {
        l.linked = false;
        angle_setup_at(&s, NRF_ROW_TURN);
        (void)nrf_press(&s, NRF_BOOT_MS, false);
        nrf_turn(&s, 1, NRF_BOOT_MS);
    } else if (strcmp(name, "angle-setup") == 0
               || strcmp(name, "angle-length") == 0) {
        l.linked = false;
        angle_setup_at(&s, NRF_ROW_LEN);
        if (name[6] == 'l') {
            (void)nrf_press(&s, NRF_BOOT_MS, false);
            nrf_turn(&s, -5, NRF_BOOT_MS);
        }
    } else if (strcmp(name, "off-warn") == 0 || strcmp(name, "off-ask") == 0
               || strcmp(name, "battery-empty") == 0
               || strcmp(name, "on-usb") == 0) {
        o.msg = name[1] == 'f' ? (name[4] == 'w' ? NCORE_LM_WARN
                                                 : NCORE_LM_ASK)
                : name[0] == 'b' ? NCORE_LM_EMPTY : NCORE_LM_ON_USB;
        o.focus_off = true;
        o.secs = 8u;
        l.batt_mv = o.msg == NCORE_LM_EMPTY ? 3280u
                    : o.msg == NCORE_LM_ON_USB ? 0u : 3480u;
        l.linked = o.msg == NCORE_LM_WARN || o.msg == NCORE_LM_ASK;
        nrf_scene_power(sc, &s, &l, &o, 0u);
        return 0;
    } else if (strcmp(name, "angle-boot") == 0) {
        nst_vals_t v;
        memset(&v, 0, sizeof v);
        nrf_init(&s, &v, RCNODE_ROLE_ANGLE,
                 (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                           | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)), NULL, 0u,
                 0u);
        l.linked = false;
        l.ble_name = "rcbench-ang-3A10";
        nrf_scene(&s, &l, 3000u, sc);
        return 0;
    } else if (strcmp(name, "angle") != 0) {
        return 1;
    }
    nrf_scene(&s, &l, NRF_BOOT_MS, sc);
    return 0;
}

int main(int argc, char **argv)
{
    nrf_t s;
    nrf_live_t l;
    nst_vals_t v;
    dial_scene_t sc;
    dk518_render_t r;
    dkr_render_t rr;
    gfx_canvas_t c;
    uint32_t now = 0u;
    uint8_t turn = DKR_TURN_NONE;
    if (argc == 6 && strcmp(argv[5], "left") == 0) {
        turn = DKR_TURN_LEFT;
    } else if (argc == 6 && strcmp(argv[5], "right") == 0) {
        turn = DKR_TURN_RIGHT;
    }
    if ((argc != 4 && argc != 5 && argc != 6)
        || (argc >= 5 && strcmp(argv[4], "c6147") != 0)
        || (argc == 6 && turn == DKR_TURN_NONE)) {
        fprintf(stderr, "usage: render_rnode <out.ppm> <scene> <en|de> "
                        "[c6147 [left|right]]\n");
        return 1;
    }
    const bool rect = argc >= 5;
    const nscan_part_t *parts = k_parts;
    size_t n_parts = sizeof k_parts / sizeof k_parts[0];
    if (rect) {
        dkr_frame_size(turn, &s_w, &s_h);
        s_turns = true;
        s_board = "WAVESHARE C6 1.47";
        naf_cal_edges(true);
        naf_cal_turn(turn);
        parts = k_parts_c6147;
        n_parts = sizeof k_parts_c6147 / sizeof k_parts_c6147[0];
    }
    uint8_t lang = RCNODE_LANG_EN;
    if (strcmp(argv[3], "de") == 0) {
        lang = RCNODE_LANG_DE;
    } else if (strcmp(argv[3], "en") != 0) {
        fprintf(stderr, "unknown language %s\n", argv[3]);
        return 1;
    }
    memset(&v, 0, sizeof v);
    v.i228 = RCNODE_I228_AUTO;
    v.shunt = 200u;
    v.range = RCNODE_RANGE_AUTO;
    v.light = NST_LIGHT_OFF;
    nrf_init(&s, &v, RCNODE_ROLE_POWER,
             (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                       | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)),
             parts, n_parts, 0u);
    live_run(&l, lang);
    if (strcmp(argv[2], "update-ask") == 0) {
        dial_face_view_t u;
        memset(&u, 0, sizeof u);
        u.upd = DIAL_UPD_ASK;
        u.upd_secs = 27u;
        u.upd_from[1] = 23u;
        u.upd_from[2] = 18u;
        u.upd_to[1] = 24u;
        nrf_scene_update(&sc, lang, &u);
    } else if (angle_scene(argv[2], lang, &sc) == 0) {
        /* an ANGLE scene */
    } else if (state_of(argv[2], &s, &l, &now) == 0) {
        nrf_scene(&s, &l, now, &sc);
    } else {
        fprintf(stderr, "unknown scene %s\n", argv[2]);
        return 1;
    }
    if (rect) {
        dkr_render_init(&rr);
        (void)dkr_render_turn(&rr, turn);
        gfx_canvas_init(&c, s_fb, s_w, s_h, 0);
        if (dkr_render_scene(&rr, &c, &sc) != DKR_DRAWN) {
            fprintf(stderr, "scene %s not drawn\n", argv[2]);
            return 1;
        }
        return write_ppm(argv[1]);
    }
    dk518_render_init(&r);
    gfx_canvas_init(&c, s_fb, DK518_SIZE, DK518_SIZE, 0);
    if (dk518_render_scene(&r, &c, &sc) != DK518_DRAWN) {
        fprintf(stderr, "scene %s not drawn\n", argv[2]);
        return 1;
    }
    return write_ppm(argv[1]);
}
