/*
 * The round node's bench-style screens in fixed states
 * (firmware/node/main/node_bui*.c), reached through the taps a user gives
 * where a tap reaches them: the scenes render_bnode.c draws into
 * docs/img/rnode-*.png, c6node-*.png and c6land-*.png and test_node_bui
 * checks on the glass.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdio.h>
#include <string.h>

#include "ncore_role.h"
#include "node_bui.h"
#include "node_rface.h"

/** @brief What a scene shows: a screen, a power popup or the update. */
typedef enum {
    BS_PAGE = 0, /**< nb_page() */
    BS_POWER,    /**< nb_page_power() */
    BS_UPDATE,   /**< nb_page_update() */
} bs_kind_t;

/** @brief A scene's state. */
typedef struct {
    nb_t              s;    /**< the screens' state */
    nb_live_t         l;    /**< the readings */
    ncore_latch_out_t o;    /**< BS_POWER: the latch's output */
    dial_face_view_t  v;    /**< BS_UPDATE: the update */
    uint32_t          now;  /**< the clock */
    uint8_t           kind; /**< bs_kind_t */
} bs_t;

/** @brief The 1.85's parts on its I2C bus, as node_rdisp.c names them. */
static const nscan_part_t k_bs_parts[] = {
    { 0x20u, "TCA9554" }, { 0x51u, "PCF85063" }, { 0x6Bu, "QMI8658" },
};

/** @brief The frame the scenes are built for: NUI_GEO_*. */
static uint8_t g_bs_geo = NUI_GEO_ROUND;

/** @brief ORIENTATION in the scenes' values on a portrait frame:
 *  NST_TURN_NONE or NST_TURN_BOTTOM (render_bnode's "bottom"); landscape
 *  takes NST_TURN_LEFT. */
static uint8_t g_bs_turn = NST_TURN_NONE;

/**
 * @brief A node started at 0ms in a role: shunt 125µΩ, AUTO, no name.
 * @param b    the scene
 * @param role RCNODE_ROLE_*
 * @param lang RCNODE_LANG_*
 */
static void bs_start(bs_t *b, uint8_t role, uint8_t lang)
{
    if (g_bs_geo == NUI_GEO_LAND) {
        role = RCNODE_ROLE_ANGLE;   /* the POWER role never turns */
    }
    nst_vals_t v;
    memset(b, 0, sizeof *b);
    memset(&v, 0, sizeof v);
    v.shunt = 125u;
    /* Landscape: ORIENTATION USB-C LEFT, which CALIBRATE's names follow. */
    v.turn = g_bs_geo == NUI_GEO_LAND ? NST_TURN_LEFT
             : g_bs_geo == NUI_GEO_PORT ? g_bs_turn : NST_TURN_NONE;
    nb_init(&b->s, &v, role,
            (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                      | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)),
            k_bs_parts, sizeof k_bs_parts / sizeof k_bs_parts[0],
            g_bs_geo, 0u);
    nb_turns(&b->s, g_bs_geo != NUI_GEO_ROUND);
    nb_live_t *l = &b->l;
    l->lang = lang;
    l->linked = true;
    l->rssi_ok = true;
    l->rssi = -65;
    l->batt_mv = 3950u;
    l->ble_name = role == RCNODE_ROLE_ANGLE ? "rcbench-ang-3A10"
                                            : "rcbench-pwr-3A10";
    l->version = "0.24.0";
    l->board = g_bs_geo == NUI_GEO_ROUND ? "WAVESHARE 1.85"
                                         : "WAVESHARE C6 1.47";
    b->now = 3000u;
}

/**
 * @brief A run on a 6S pack: 25.15V at rest, 68.4A at its peak, 35.2A now;
 *        1234mAh and 27.8Wh used; 71.5°C on the hottest TMP1075.
 * @param l the readings
 */
static void bs_run(nb_live_t *l)
{
    nv_stats_t st;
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
}

/**
 * @brief The angle readings: +12.4° about X, LENGTH 60mm, a good hinge,
 *        calibrated.
 * @param b the scene, an ANGLE node
 */
static void bs_angle(bs_t *b)
{
    naf_set_t a;
    naf_set_default(&a);
    a.len_mm = 60u;
    nb_aset(&b->s, &a);
    b->l.ang.online = true;
    b->l.ang.have = true;
    b->l.ang.deg = 12.4f;
    b->l.ang.q = 0.98f;
    b->l.ang.cal = true;
    b->l.ang.len_mm = 60u;
}

/** @brief Past the boot screen to the home.  @param b the scene */
static void bs_home(bs_t *b)
{
    b->now = NB_BOOT_MS;
    (void)nb_tick(&b->s, b->now, false);
    /* The ANGLE home's ZERO and SETUP as after a touch (nb_touch()). */
    b->s.btn_on = true;
    b->s.btn_until = b->now + NB_BTN_MS;
}

/** @brief A tap.  @param b the scene @param act the target's action
 *  @return what the caller does */
static nrf_act_t bs_tap(bs_t *b, uint16_t act)
{
    b->now += 100u;
    return nb_tap(&b->s, act, false, b->now, b->l.linked);
}

/** @brief Unlinked at home, then SETUP's hub.  @param b the scene */
static void bs_setup(bs_t *b)
{
    b->l.linked = false;
    bs_home(b);
    (void)bs_tap(b, NB_A_SETUP);
}

/**
 * @brief A tap on a list's row by its setting.
 * @param b   the scene, on a list
 * @param row nrf_row_t
 */
static void bs_row(bs_t *b, uint8_t row)
{
    static const uint8_t k_tile_of[NRF_ROW_N] = {
        [NRF_ROW_ROLE] = NB_T_NODE, [NRF_ROW_NAME] = NB_T_NODE,
        [NRF_ROW_ADDR] = NB_T_SENSOR, [NRF_ROW_SHUNT] = NB_T_SENSOR,
        [NRF_ROW_RANGE] = NB_T_SENSOR, [NRF_ROW_LIGHT] = NB_T_LIGHT,
        [NRF_ROW_AXIS] = NB_T_MOUNT, [NRF_ROW_LEN] = NB_T_MOUNT,
        [NRF_ROW_ARC] = NB_T_MOUNT, [NRF_ROW_DIM] = NB_T_SCREEN,
        [NRF_ROW_AUTO_OFF] = NB_T_SCREEN, [NRF_ROW_TURN] = NB_T_SCREEN,
    };
    (void)bs_tap(b, (uint16_t)(NB_A_TILE + k_tile_of[row]));
    switch (row) {
    case NRF_ROW_NAME: case NRF_ROW_SHUNT: case NRF_ROW_LEN:
    case NRF_ROW_AUTO_OFF:
        (void)bs_tap(b, NB_A_ROW + 1u);
        break;
    case NRF_ROW_RANGE: case NRF_ROW_ARC: case NRF_ROW_TURN:
        (void)bs_tap(b, NB_A_ROW + 2u);
        break;
    default:
        (void)bs_tap(b, NB_A_ROW + 0u);
        break;
    }
}

/**
 * @brief Type a text on the keypad or the keyboard.
 * @param b the scene
 * @param t the text
 */
static void bs_type(bs_t *b, const char *t)
{
    if (b->s.geo != NUI_GEO_ROUND) {
        /* The C6-1.47 has no keys to type with: the text is set, the
         * cursor after it, as - + < > leave it. */
        size_t len = strlen(t);
        len = len > RCNODE_UNAME_MAX ? RCNODE_UNAME_MAX : len;
        memcpy(b->s.buf, t, len);
        b->s.buf[len] = '\0';
        b->s.cur = (uint8_t)(len < RCNODE_UNAME_MAX ? len
                                                     : RCNODE_UNAME_MAX - 1u);
        return;
    }
    for (; *t != '\0'; ++t) {
        (void)bs_tap(b, (uint16_t)(NB_A_CHAR + (uint8_t)*t));
    }
}

/**
 * @brief Mark an address in a scan.
 * @param r   the scan
 * @param a   the address
 * @param ina an INA228 answers there
 * @param tmp a TMP1075 answers there
 */
static void bs_mark(nscan_t *r, uint8_t a, bool ina, bool tmp)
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

/** @brief The scenes, in the order the images are written. */
static const char *const k_bs_names[] = {
    "boot", "meter", "no-sensor", "extremes", "angle", "angle-local",
    "angle-steep", "angle-too-steep", "angle-no-length", "angle-warming",
    "angle-hidden", "angle-hold", "angle-remote",
    "zero-set", "zero-panel", "zero-warming", "battery-low", "setup-hub", "setup-hub-dirty",
    "setup-angle-hub", "setup-node", "setup-sensor", "setup-light",
    "setup-mount", "setup-screen", "setup-role", "setup-addr",
    "setup-range", "setup-light-pick", "setup-axis", "setup-arc",
    "setup-dim", "setup-turn", "setup-shunt", "setup-shunt-refused", "setup-length",
    "setup-name", "setup-name-digits", "setup-scan", "setup-leave",
    "setup-panel", "cal-step", "cal-moved", "cal-warming", "cal-taken",
    "cal-edge", "cal-result",
    "cal-refused",
    "off-warn", "off-ask", "battery-empty", "on-usb", "switching-off",
    "update-ask", "update-send",
};

/** @brief The scenes' count. */
#define BS_N (sizeof k_bs_names / sizeof k_bs_names[0])

/**
 * @brief Whether a scene is drawn on a frame: the round glass (but
 *        ORIENTATION's popup, which it does not offer) and the
 *        C6-1.47 upright draw every scene but the keyboard's pages and a
 *        typed value out of range (the C6-1.47 steps, it does not type),
 *        and ON USB and SWITCHING OFF, which the C6-1.47 sleeps through;
 *        the C6-1.47 turned draws the ANGLE home, the boot screen, the
 *        popups and CALIBRATE only.
 * @param name the scene
 * @param geo  nui_geo_t
 * @return true when it is drawn
 */
static inline bool bs_on_frame(const char *name, uint8_t geo)
{
    static const char *const k_land[] = {
        "boot", "angle", "zero-", "battery-", "off-", "update-", "cal-",
    };
    if (geo == NUI_GEO_ROUND) {
        /* A tap shows them; the round glass does not turn. */
        return strcmp(name, "angle-hold") != 0
               && strcmp(name, "setup-turn") != 0;
    }
    if (geo == NUI_GEO_PORT) {
        /* The C6-1.47 sleeps in the latch's OFF step: no ON USB, no
         * SWITCHING OFF. */
        return strcmp(name, "setup-name-digits") != 0
               && strcmp(name, "setup-shunt-refused") != 0
               && strcmp(name, "on-usb") != 0
               && strcmp(name, "switching-off") != 0;
    }
    for (size_t i = 0u; i < sizeof k_land / sizeof k_land[0]; ++i) {
        if (strncmp(name, k_land[i], strlen(k_land[i])) == 0) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The power popups' scenes.
 * @param name the scene
 * @param b    the scene's state
 * @return true when it is one
 */
static bool bs_power(const char *name, bs_t *b)
{
    static const struct { const char *n; uint8_t m; } k[] = {
        { "off-warn", NCORE_LM_WARN }, { "off-ask", NCORE_LM_ASK },
        { "battery-empty", NCORE_LM_EMPTY }, { "on-usb", NCORE_LM_ON_USB },
        { "switching-off", NCORE_LM_OFF },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        if (strcmp(name, k[i].n) == 0) {
            bs_home(b);
            b->kind = BS_POWER;
            b->o.msg = k[i].m;
            b->o.secs = 7u;
            b->o.focus_off = false;
            b->now = 12000u;
            if (k[i].m == NCORE_LM_EMPTY) {
                b->l.batt_mv = 3280u;
            }
            return true;
        }
    }
    return false;
}

/**
 * @brief Put a scene together.
 * @param name the scene
 * @param lang RCNODE_LANG_*
 * @param b    receives it
 * @return 0, or 1 for an unknown scene
 */
static int bs_scene(const char *name, uint8_t lang, bs_t *b)
{
    const bool ang = strncmp(name, "angle", 5) == 0
                     || strncmp(name, "zero", 4) == 0
                     || strncmp(name, "cal", 3) == 0
                     || strcmp(name, "battery-low") == 0
                     || strcmp(name, "setup-angle-hub") == 0
                     || strcmp(name, "setup-mount") == 0
                     || strcmp(name, "setup-screen") == 0
                     || strcmp(name, "setup-axis") == 0
                     || strcmp(name, "setup-arc") == 0
                     || strcmp(name, "setup-dim") == 0
                     || strcmp(name, "setup-turn") == 0
                     || strcmp(name, "setup-length") == 0;
    bs_start(b, ang ? RCNODE_ROLE_ANGLE : RCNODE_ROLE_POWER, lang);
    if (ang) {
        bs_angle(b);
    } else {
        bs_run(&b->l);
    }
    if (strcmp(name, "boot") == 0) {
        b->l.linked = false;
        return 0;
    }
    if (bs_power(name, b)) {
        return 0;
    }
    if (strncmp(name, "update", 6) == 0) {
        b->kind = BS_UPDATE;
        b->v.upd = strcmp(name, "update-ask") == 0 ? DIAL_UPD_ASK
                                                   : DIAL_UPD_SEND;
        b->v.upd_secs = 24u;
        b->v.upd_pct = 42u;
        b->v.upd_from[1] = 23u;
        b->v.upd_from[2] = 18u;
        b->v.upd_to[1] = 24u;
        return 0;
    }
    if (strcmp(name, "meter") == 0 || strcmp(name, "angle") == 0) {
        bs_home(b);
        return 0;
    }
    if (strcmp(name, "no-sensor") == 0) {
        bs_home(b);
        memset(&b->l.f, 0, sizeof b->l.f);
        b->l.acc = false;
        b->l.temp_ok = false;
        b->l.linked = false;
        b->l.batt_mv = 0u;
        return 0;
    }
    if (strcmp(name, "extremes") == 0) {
        bs_home(b);
        (void)bs_tap(b, NB_A_PEAKS);
        return 0;
    }
    if (strncmp(name, "angle-", 6) == 0 || strncmp(name, "zero", 4) == 0
        || strcmp(name, "battery-low") == 0) {
        bs_home(b);
        nb_live_t *l = &b->l;
        if (strcmp(name, "angle-local") == 0) {
            l->linked = false;
            l->ang.deg = -23.0f;
        } else if (strcmp(name, "angle-steep") == 0) {
            b->s.aset.axis = NAF_AXIS_Y;
            l->ang.deg = 8.7f;
            l->ang.q = 0.62f;
            l->ang.cal = false;
        } else if (strcmp(name, "angle-too-steep") == 0) {
            l->ang.deg = 3.1f;
            l->ang.q = 0.31f;
        } else if (strcmp(name, "angle-no-length") == 0) {
            l->linked = false;
            l->ang.len_mm = 0u;
        } else if (strcmp(name, "zero-set") == 0) {
            l->linked = false;
            l->ang.deg = 0.0f;
            nb_zero_done(&b->s, NAF_ZERO_TAKEN, b->now);
        } else if (strcmp(name, "zero-panel") == 0) {
            nb_zero_done(&b->s, NAF_ZERO_LINKED, b->now);
        } else if (strcmp(name, "angle-hidden") == 0
                   || strcmp(name, "angle-hold") == 0) {
            /* 5s after the last touch; the C6-1.47 2.4s into its hold. */
            b->now += NB_BTN_MS;
            (void)nb_touch(&b->s, false, false, b->now);
            if (strcmp(name, "angle-hold") == 0) {
                (void)nb_touch(&b->s, true, false, b->now);
                b->now += 2400u;
                (void)nb_touch(&b->s, true, false, b->now);
            }
        } else if (strcmp(name, "angle-remote") == 0) {
            l->ang.remote_cal = true;   /* linked: a central calibrates */
        } else if (strcmp(name, "angle-warming") == 0
                   || strcmp(name, "zero-warming") == 0) {
            l->linked = false;
            l->ang.warming = true;
            l->ang.warm_rated = true;
            l->ang.warm = 4;
            if (name[0] == 'z') {
                nb_zero_done(&b->s, NAF_ZERO_WARMING, b->now);
            }
        } else if (strcmp(name, "battery-low") == 0) {
            l->batt_mv = 3480u;
        }
        return 0;
    }
    if (strcmp(name, "setup-panel") == 0) {
        bs_home(b);
        b->now += 100u;
        (void)nb_tap(&b->s, NB_A_SETUP, true, b->now, true);
        return 0;
    }
    if (strncmp(name, "cal-", 4) == 0) {
        bs_setup(b);
        (void)bs_tap(b, NB_A_TILE + NB_T_CAL);
        b->l.ang.cal_ms = 1200u;
        b->l.ang.cal_spread_mg = 3u;
        b->s.cal.step = 2u;
        if (strcmp(name, "cal-moved") == 0) {
            b->l.ang.cal_ms = 300u;
            b->l.ang.cal_spread_mg = 0u;
            b->l.ang.cal_why = NAF_WHY_MOVED;
            b->l.ang.cal_why_mg = 11u;
        } else if (strcmp(name, "cal-warming") == 0) {
            b->l.ang.cal_ms = 0u;
            b->l.ang.cal_spread_mg = 0u;
            b->l.ang.cal_why = NAF_WHY_WARMING;
            b->l.ang.warming = true;
            b->l.ang.warm_rated = true;
            b->l.ang.warm = 3;
        } else if (strcmp(name, "cal-taken") == 0) {
            nb_cal_taken(&b->s, true);
            b->l.ang.cal_mg = 1002u;
        } else if (strcmp(name, "cal-edge") == 0) {
            b->s.cal.step = 4u;   /* step 5: the first edge */
            nb_cal_taken(&b->s, true);
            b->l.ang.cal_mg = 998u;
        } else if (strcmp(name, "cal-result") == 0
                   || strcmp(name, "cal-refused") == 0) {
            static const uint16_t g[NAF_CAL_STEPS] = { 1001u, 999u, 1000u,
                                                       1002u, 998u, 1000u };
            const bool ok = strcmp(name, "cal-result") == 0;
            nb_cal_done(&b->s, ok, ok ? g : NULL, ok);
        }
        return 0;
    }
    bs_setup(b);
    if (strcmp(name, "setup-hub") == 0 || strcmp(name, "setup-angle-hub") == 0) {
        return 0;
    }
    if (strcmp(name, "setup-hub-dirty") == 0 || strcmp(name, "setup-leave") == 0) {
        bs_row(b, NRF_ROW_RANGE);
        (void)bs_tap(b, NB_A_OPT + 1u);
        (void)bs_tap(b, NB_A_BACK);
        (void)bs_tap(b, NB_A_TILE + NB_T_NODE);
        (void)bs_tap(b, NB_A_ROW + 1u);
        bs_type(b, "XT90 MAIN");
        (void)bs_tap(b, NB_A_OK);
        (void)bs_tap(b, NB_A_BACK);
        if (name[6] == 'l') {
            (void)bs_tap(b, NB_A_BACK);
        }
        return 0;
    }
    static const struct { const char *n; uint8_t tile; } k_lists[] = {
        { "setup-node", NB_T_NODE }, { "setup-sensor", NB_T_SENSOR },
        { "setup-light", NB_T_LIGHT }, { "setup-mount", NB_T_MOUNT },
        { "setup-screen", NB_T_SCREEN },
    };
    for (size_t i = 0u; i < sizeof k_lists / sizeof k_lists[0]; ++i) {
        if (strcmp(name, k_lists[i].n) == 0) {
            (void)bs_tap(b, (uint16_t)(NB_A_TILE + k_lists[i].tile));
            return 0;
        }
    }
    static const struct { const char *n; uint8_t row; } k_rows[] = {
        { "setup-role", NRF_ROW_ROLE }, { "setup-addr", NRF_ROW_ADDR },
        { "setup-range", NRF_ROW_RANGE }, { "setup-light-pick", NRF_ROW_LIGHT },
        { "setup-axis", NRF_ROW_AXIS }, { "setup-arc", NRF_ROW_ARC },
        { "setup-dim", NRF_ROW_DIM }, { "setup-turn", NRF_ROW_TURN },
        { "setup-shunt", NRF_ROW_SHUNT },
        { "setup-shunt-refused", NRF_ROW_SHUNT },
        { "setup-length", NRF_ROW_LEN }, { "setup-name", NRF_ROW_NAME },
        { "setup-name-digits", NRF_ROW_NAME },
    };
    for (size_t i = 0u; i < sizeof k_rows / sizeof k_rows[0]; ++i) {
        if (strcmp(name, k_rows[i].n) != 0) {
            continue;
        }
        if (k_rows[i].row == NRF_ROW_ADDR) {
            b->s.vals.i228 = 0x45u;
            b->s.edit.i228 = 0x45u;
        }
        bs_row(b, k_rows[i].row);
        if (strcmp(name, "setup-shunt") == 0) {
            bs_type(b, "125");
        } else if (strcmp(name, "setup-shunt-refused") == 0) {
            bs_type(b, "20");
            (void)bs_tap(b, NB_A_OK);
        } else if (strcmp(name, "setup-length") == 0) {
            bs_type(b, "55");
        } else if (strcmp(name, "setup-name") == 0) {
            bs_type(b, "F5B-");
        } else if (strcmp(name, "setup-turn") == 0) {
            nb_scroll(&b->s, 2, b->now);   /* down to USB-C BOTTOM */
        } else if (strcmp(name, "setup-name-digits") == 0) {
            bs_type(b, "F5B-PACK");
            (void)bs_tap(b, NB_A_PAGE);
            (void)bs_tap(b, NB_A_PAGE);
        }
        return 0;
    }
    if (strcmp(name, "setup-scan") == 0) {
        nscan_t r;
        memset(&r, 0, sizeof r);
        r.done = true;
        bs_mark(&r, 0x20u, false, false);
        bs_mark(&r, 0x40u, true, false);
        bs_mark(&r, 0x48u, false, true);
        bs_mark(&r, 0x51u, false, false);
        bs_mark(&r, 0x6Bu, false, false);
        (void)bs_tap(b, NB_A_TILE + NB_T_SCAN);
        nb_scan_done(&b->s, &r);
        return 0;
    }
    return 1;
}

/**
 * @brief A scene's page.
 * @param b the scene
 * @param p receives the page
 */
static void bs_page(const bs_t *b, nui_page_t *p)
{
    switch (b->kind) {
    case BS_POWER:
        nb_page_power(&b->s, &b->l, &b->o, b->now, p);
        break;
    case BS_UPDATE:
        nb_page_update(b->s.geo, b->l.lang, &b->v, p);
        break;
    default:
        nb_page(&b->s, &b->l, b->now, p);
        break;
    }
}
