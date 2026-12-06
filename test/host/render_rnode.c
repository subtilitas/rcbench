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
 *     render_rnode <out.ppm> <scene> <en|de>
 *
 * Scenes: boot (3s in, no link), meter (a run on a 6S pack, linked),
 * no-sensor (no window, no link, on USB), extremes (the run's highest and
 * lowest), setup-list (SETUP on SHUNT), setup-role (ROLE's choice),
 * setup-addr (INA228 ADDRESS's choice on 0x45), setup-shunt (SHUNT at
 * 125µΩ), setup-name (NAME 4 characters into F5B-PACK), setup-scan (I2C SCAN of the
 * 1.85's bus with a MATEK INA228 board and a TMP1075), update-ask (an
 * update offered).
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "dk518_face.h"
#include "ncore_role.h"
#include "node_rface.h"

/** @brief The frame. */
static gfx_color_t s_fb[DK518_SIZE * DK518_SIZE];

/** @brief The 1.85's parts on its I2C bus, as node_rdisp.c names them. */
static const nscan_part_t k_parts[] = {
    { 0x20u, "TCA9554" }, { 0x51u, "PCF85063" }, { 0x6Bu, "QMI8658" },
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
    fprintf(f, "P6\n%d %d\n255\n", DK518_SIZE, DK518_SIZE);
    for (int i = 0; i < DK518_SIZE * DK518_SIZE; ++i) {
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
    l->board = "WAVESHARE 1.85";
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
        mark(&r, 0x20u, false, false);
        mark(&r, 0x40u, true, false);
        mark(&r, 0x48u, false, true);
        mark(&r, 0x51u, false, false);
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

int main(int argc, char **argv)
{
    nrf_t s;
    nrf_live_t l;
    nst_vals_t v;
    dial_scene_t sc;
    dk518_render_t r;
    gfx_canvas_t c;
    uint32_t now = 0u;
    if (argc != 4) {
        fprintf(stderr, "usage: render_rnode <out.ppm> <scene> <en|de>\n");
        return 1;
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
             k_parts, sizeof k_parts / sizeof k_parts[0], 0u);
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
    } else if (state_of(argv[2], &s, &l, &now) == 0) {
        nrf_scene(&s, &l, now, &sc);
    } else {
        fprintf(stderr, "unknown scene %s\n", argv[2]);
        return 1;
    }
    dk518_render_init(&r);
    gfx_canvas_init(&c, s_fb, DK518_SIZE, DK518_SIZE, 0);
    if (dk518_render_scene(&r, &c, &sc) != DK518_DRAWN) {
        fprintf(stderr, "scene %s not drawn\n", argv[2]);
        return 1;
    }
    return write_ppm(argv[1]);
}
