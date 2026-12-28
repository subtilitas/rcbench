/**
 * @file
 * @brief The bench of RECEIVER's supplies as test_analyser_supply.c and
 *        test_analyser_supply_disarm.c share it: the real screen under the
 *        router, a PD mini that takes a command one or more frames after it
 *        is asked, and the IOmcu's pass-through and output bank
 *        (rx_pass_rig.h).
 *
 * Used by:
 * - test_analyser_supply.c
 * - test_analyser_supply_disarm.c
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "rx_pass_rig.h"

#include "analyser_map_int.h"
#include "analyser_pass.h"
#include "analyser_screen.h"
#include "instruments_spots.h"
#include "outputs_screen.h"
#include "rx_pick.h"
#include "analyser_supply_int.h"
#include "prog5v_box.h"
#include "prog_supply_link.h"
#include "rx_pass_map.h"
#include "servo_screen.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_footer.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/supply/prog5v_box_test.h"
#include "../../shared/ui/supply/supply_screen_test.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;

/* The PD mini and the way to it, as the control task has them. */
static struct {
    bool     on;        /* its output                                    */
    int      coming;    /* frames until an ON taken is applied, or -1    */
    int      delay;     /* the frames an ON takes                        */
    bool     lose;      /* the next ON never lands                       */
    bool     online;    /* it answers                                    */
    unsigned ons;       /* ONs taken                                     */
    unsigned offs;      /* OFFs taken                                    */
} pd;

static uint16_t g_rc[16];       /* the receiver's channels, us            */
static bool     g_enabled;      /* the pass-through is on                 */

static bool     g_asked;        /* its ON is asked, not yet in force      */
static bool     g_leaving;      /* its OFF is asked, not yet in force     */

/* What the control task sends the screens. */
static inline void publish(void)
{
    supply_state_t st;
    rx_pass_feed_t f;
    ui_bench_status_t b = *ui_router_status();

    memset(&st, 0, sizeof(st));
    st.online = pd.online;
    st.output = pd.on;
    st.ok = SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT;
    st.v = pd.on ? 6.01f : 0.0f;
    st.i = pd.on ? 0.12f : 0.0f;
    st.p = st.v * st.i;
    supply_screen_set_output(pd.on);
    supply_screen_push(&st);
    supply_screen_set_on_coming(pd.on || pd.coming >= 0);

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.enabled = g_enabled && !g_asked;
    f.want_on = g_enabled && !g_leaving;
    f.state = (uint8_t)rx_pass_state(&g_p);
    f.armed = outputs_armed_roles(&g_o) != 0u;
    f.armed_own = f.armed;
    rxp_ui_feed(&f);

    b.link_up = true;
    b.armed = f.armed;
    ui_router_set_status(&b);
}

/* One frame of 20ms: the screen's tick, its commands, the bench. */
static inline void frame(void)
{
    supply_cmd_t c;
    servo_cmd_t sv;

    ui_router_tick(0.02f);
    while (servo_screen_rx_take(&sv)) {
        if (sv.kind == SERVO_CMD_ARM) {
            arm();
        } else {
            outputs_arm_roles(&g_o, 0u, g_ms);
        }
    }
    if (ui_router_take_stop()) {
        supply_screen_cancel_on();
        pd.on = false;
        pd.coming = -1;
        outputs_arm_roles(&g_o, 0u, g_ms);
    }
    if (pd.coming >= 0 && pd.coming-- == 0) {
        pd.on = true;
    }
    if (supply_screen_poll_cmd(&c)) {
        if (c.off) {
            ++pd.offs;
            pd.on = false;
            pd.coming = -1;
        } else if (c.on) {
            ++pd.ons;
            if (!pd.lose) {
                pd.coming = pd.delay;
            }
            pd.lose = false;
        }
    }
    if (g_enabled) {
        sbus_frame(g_rc, false, false);
        sbus_frame(g_rc, false, false);
        tick(6u);
    } else {
        tick(20u);
    }
    publish();
}

static inline void frames(unsigned n)
{
    while (n-- > 0u) {
        frame();
    }
}

/* RECEIVER on top on a SAFE bench, a PD mini answering at 6.00V and 2.00A,
 * its output off; @p carrier: the rbmod carrier, PROG 5V read off. */
static inline void start(bool carrier)
{
    fresh();
    all_us(g_rc, 1500u);
    g_enabled = false;
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    ui_router_init();
    prog5v_box_reset();
    if (carrier) {
        prog5v_box_publish((uint8_t)PROG_SUPPLY_OFF, 21u,
                           (uint8_t)PROG5V_HELD_NONE);
    }
    supply_screen()->reset();
    supply_screen_set_ports_own(carrier);
    supply_screen_set_model(false);
    supply_screen_put(6.0f, 2.0f);
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    memset(&pd, 0, sizeof(pd));
    pd.online = true;
    pd.coming = -1;
    pd.delay = 1;
    publish();
    ui_router_goto(SCREEN_ANALYSER);
    frames(2u);
}

/* The pass-through on with outputs 1 to 4 mapped to channels 1 to 4, on
 * the IOmcu and in the panel's map. */
static inline void pass_on(void)
{
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK(rxp_map_set(k, (uint16_t)(k + 1u)));
    }
    g_enabled = true;
    frames(3u);
}

static inline void touch(touch_event_type_t t, int x, int y, uint8_t id)
{
    const touch_event_t e = { t, { id, (int16_t)x, (int16_t)(y + UI_BAND_H),
                                   40 }, 0u };

    ui_router_event(&e);
}

static inline void at_mid(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch(t, r.x + r.w / 2, r.y + r.h / 2, id);
}

static inline gfx_rect_t p5_button(void)
{
    return (gfx_rect_t){ ANS_ROW_X + ANS_BOX_W - PROG5V_BOX_BTN_W, ANR_P5_Y,
                         PROG5V_BOX_BTN_W, PROG5V_BOX_H };
}

/* The hold on the servo supply's ON, complete: the ON asked in the last
 * frame, not yet applied. */
static inline void hold_on(void)
{
    const unsigned was = pd.ons;

    at_mid(TOUCH_EVENT_DOWN, analyser_supply_button(), 1u);
    for (int k = 0; k < 110 && pd.ons == was; ++k) {
        frame();
    }
    CHECK_EQ(pd.ons, was + 1u);
}

/* The supply on by the hold, the finger lifted. */
static inline void supply_on(void)
{
    hold_on();
    at_mid(TOUCH_EVENT_UP, analyser_supply_button(), 1u);
    frames(4u);
    CHECK(pd.on);
    CHECK_EQ(supply_screen_owner(), SUPPLY_BY_RECEIVER);
}

static inline const char *text(int line)
{
    static char t[3][64];

    return analyser_supply_text(line, t[line], sizeof(t[line]));
}
