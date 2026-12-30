/**
 * @file
 * @brief A plane on the rbmod carrier for the suites of a whole batch: a
 *        servo behind each position with its own horn, linkage and register
 *        values, up to four of them plugged in at PROG PORT 1 to 4, one angle
 *        node a person clips onto a surface, the card in memory, and the
 *        PLANE screen worked by its own controls.
 *
 * The bench is prog5v_page_rig.h's: the IOmcu's port, the ports' 5V and the
 * INA3221 over it.  The rig's one port is the target the settings name; its
 * servo is swapped with the target.  What a person does by hand, bp_plug()
 * and bp_clip(), is apart from what the screen is told: a rig can be wired
 * wrong.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

/** @brief The target's port, from 0, and its pin (kst_rig.h's two). */
static unsigned bp_port;
/** @brief The carrier's pins, PROG PORT 1 to 4. */
static const uint8_t k_bp_pin[4] = { 0u, 13u, 14u, 15u };
#define RIG_PORT ((uint8_t)bp_port)
#define RIG_PIN  (k_bp_pin[bp_port])

/** @brief What the other servos plugged in draw with the 5V on, A. */
static float bp_others_a;
/** @brief The meter's current now, A. */
static float bp_meter_a;
/** @brief The meter's current with it.  @param a The target's servo, A */
static inline float ra_video_amps(float a)
{
    bp_meter_a = a + bp_others_a;
    return bp_meter_a;
}
/** @brief The rail as it is.  @param mv It.  @param ma Not used. */
#define ra_video_mv(mv, ma) ((void)(ma), (mv))
#define RA_VIDEO_METER

#include "prog5v_page_rig.h"

#include "hinge_sim.h"
#include "plane_card_rig.h"
#include "servo_run.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "link_pages_kst.h"
#include "plane_screen.h"
#include "ui_focus.h"
#include "ui_help.h"
#include "wireless_ang.h"

/** @brief A position's servo and its linkage. */
typedef struct {
    uint8_t     reg[KST_REG_COUNT]; /**< what it holds                  */
    servo_sim_t sv;                 /**< where it stands                */
    bool        dead;               /**< it draws nothing and does not
                                         move: no servo to be seen      */
    bool        mute;               /**< it follows the pulse and answers no
                                         programmer                     */
    uint8_t     axis;               /**< the node's axis on its surface */
    bool        neg;                /**< raw falls toward 2000us        */
    bool        up_at_2000;         /**< where the surface goes         */
    float       tilt[3];            /**< hinge_sim(): the hinge over level,
                                         the chord off level and the node off
                                         its axis, °                    */
} bp_servo_t;

/** @brief The plane as it stands on the bench. */
static struct {
    bp_servo_t  servo[PLANE_KEYS]; /**< by position                      */
    plane_key_t at[4];             /**< whose servo is plugged in where  */
    plane_key_t node;              /**< the surface the node is on       */
    bool        node_ok;           /**< it answers                       */
    uint32_t    fed;               /**< the last angle's time, ms        */
    float       last_deg[2];       /**< the node's axes before           */
    uint32_t    still[2];          /**< each at rest since, ms           */
    float       sag_deg;           /**< the surface under its own weight with
                                        no pulse, °; back in 4s of one   */
    uint32_t    held_ms;           /**< the pulse on for so long, ms     */
    float       noise_g;           /**< the noise of a reading, g rms    */
} bp;

/** @brief The servo's horn a microsecond in the surface's degrees: DEG_PER_US
 *         with its sign on the node's axis. */
static inline float bp_raw(plane_key_t key)
{
    const bp_servo_t *s = &bp.servo[key];
    const float pos = (bp.at[bp_port] == key) ? ra.sv.position_us
                                              : s->sv.position_us;
    const float deg = (pos - 1500.0f) * DEG_PER_US;
    return s->neg ? -deg : deg;
}

/** @brief The target's servo in the rig's one place, the one before back at
 *         its own. */
static inline void bp_swap(unsigned port)
{
    const plane_key_t old = bp.at[bp_port], now = bp.at[port];
    if (old < PLANE_KEYS) {
        memcpy(bp.servo[old].reg, g_rig.sim.reg, sizeof(g_rig.sim.reg));
        bp.servo[old].sv = ra.sv;
    }
    bp_port = port;
    if (now < PLANE_KEYS) {
        memcpy(g_rig.sim.reg, bp.servo[now].reg, sizeof(g_rig.sim.reg));
        ra.sv = bp.servo[now].sv;
    }
    ra.fixed = now >= PLANE_KEYS || bp.servo[now].dead;
    ra.fixed_a = 0.0f;
    g_rig.on_rail = now >= PLANE_KEYS || !bp.servo[now].mute;
    if (!g_rig.on_rail) {
        g_rig.sim.powered = false;
    }
}

/** @brief The angle node's reading every 50ms, as panel_ang.c hands it on. */
static inline void bp_node(void)
{
    if (g_rig.ms - bp.fed < 50u) {
        return;
    }
    bp.fed = g_rig.ms;
    float raw[2] = { 1.5f, -0.5f };     /* as it is clipped on */
    const bool on = bp.node_ok && bp.node < PLANE_KEYS;
    uint8_t steep = 0u;
    float at[2] = { 0.0f, 0.0f };
    if (on) {
        const bp_servo_t *sv = &bp.servo[bp.node];
        const float turned = sv->tilt[2] + (sv->axis == 1u ? 90.0f : 0.0f);
        bp.held_ms = ra.armed ? bp.held_ms + 50u : 0u;
        const float sag = bp.held_ms < 4000u
                              ? bp.sag_deg * (1.0f - (float)bp.held_ms / 4e3f)
                              : 0.0f;
        float g[3];
        hinge_sim_g(sv->tilt[0], sv->tilt[1] + bp_raw(bp.node) + sag, turned,
                    g);
        steep = hinge_sim_read(g, bp.noise_g, at);
        raw[0] += at[0];
        raw[1] += at[1];
    }
    const int axis = settings_get_int(SET_NOD_AXIS);
    const bool neg = settings_get_int(SET_NOD_SIGN) != 0;
    const float deg = neg ? -raw[axis == 1] : raw[axis == 1];
    uint16_t still[2];
    for (int k = 0; k < 2; ++k) {
        if (fabsf(raw[k] - bp.last_deg[k]) > 0.5f) {
            bp.last_deg[k] = raw[k];
            bp.still[k] = g_rig.ms;
        }
        const uint32_t since = g_rig.ms - bp.still[k];
        still[k] = (uint16_t)(since > 60000u ? 60000u : since);
    }
    ang_view_t av;
    memset(&av, 0, sizeof(av));
    av.link = bp.node_ok ? ANG_LINK_UP : ANG_LINK_WAITING;
    av.fresh = bp.node_ok;
    av.qx = av.qy = 10000u;
    av.flags = (uint16_t)(RCNODE_ANF_NO_YAW
                          | ((steep & 1u) != 0u ? RCNODE_ANF_STEEP_X : 0u)
                          | ((steep & 2u) != 0u ? RCNODE_ANF_STEEP_Y : 0u));
    av.bat_known = true;
    av.bat_mv = 4000u;
    wireless_pane_set_ang(&av);
    servo_angle_in_t in = {
        .valid = bp.node_ok && (steep & (1u << axis)) == 0u, .deg = deg,
        .still_ms = still[axis], .taken_ms = g_rig.ms,
    };
    if (bp.node_ok) {
        in.grav.n = 1u;
        in.grav.state = hinge_gravity(at[0], at[1], in.grav.g)
                            ? SERVO_GRAV_OK : SERVO_GRAV_UPRIGHT;
    }
    servo_test_enc_t e;
    (void)servo_angle_enc(&in, &e);
    if (settings_get_int(SET_ANGLE_SOURCE) == (int)SERVO_ANGLE_NODE) {
        servo_screen_encoder(&e);
    }
}

/** @brief What a suite runs beside the bench each ms; plane_sense_rig.h. */
#ifndef BP_EACH_MS
#define BP_EACH_MS()
#endif

/** @brief @p ms of the bench, the screen and the card. */
static inline void bp_ms(uint32_t ms)
{
    for (uint32_t k = 0u; k < ms; ++k) {
        const int target = settings_get_int(SET_SERVO_TARGET);
        if (target >= 1 && target <= 4 && (unsigned)target - 1u != bp_port) {
            bp_swap((unsigned)target - 1u);
            carrier_ports((uint8_t)bp_port);
        }
        g_rig.target = (uint8_t)target;
        p5_ms(1u);
        if (ra.pd_sent && (g_rig.ms % 200u == 0u
                           || g_rig.sup_on != ra.pd_sent_on)) {
            ra_pd_reading(g_rig.sup_on);    /* the PD mini reads itself */
        }
        bp_node();
        BP_EACH_MS();
        if (g_rig.ms % 20u == 0u) {
            pcard_frame();
        }
    }
}

/* ------------------------------------------------------ what a person does */

/** @brief A servo plugged in at a port, the one there taken off. */
static inline void bp_plug(plane_key_t key, unsigned port)
{
    const unsigned was = bp_port;
    CHECK(!g_p5_page.drive && !ra.armed);
    bp_swap(was);                       /* the rig's own kept */
    for (unsigned i = 0u; i < 4u; ++i) {
        bp.at[i] = (bp.at[i] == key) ? PLANE_K_NONE : bp.at[i];
    }
    if (bp.at[was] < PLANE_KEYS) {
        memcpy(bp.servo[bp.at[was]].reg, g_rig.sim.reg,
               sizeof(g_rig.sim.reg));
        bp.servo[bp.at[was]].sv = ra.sv;
    }
    bp.at[port - 1u] = PLANE_K_NONE;
    if (port - 1u != was) {
        bp.at[port - 1u] = key;
        return;
    }
    bp_port = (was + 1u) % 4u;          /* out of the rig, then in anew */
    const plane_key_t other = bp.at[bp_port];
    bp.at[bp_port] = PLANE_K_NONE;
    bp.at[was] = key;
    bp_swap(was);
    bp.at[(was + 1u) % 4u] = other;
}

/** @brief The node onto a surface; PLANE_K_NONE off. */
static inline void bp_clip(plane_key_t key)
{
    bp.node = key;
    bp_ms(400u);
}

/** @brief Whether a control shows. */
static inline bool bp_shows(plane_ctl_id_t id, int arg)
{
    return !gfx_rect_empty(plane_screen_part(id, arg));
}

/** @brief The finger on a control. */
static inline void bp_touch(plane_ctl_id_t id, int arg, touch_event_type_t t)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    if (gfx_rect_empty(r)) {
        T_FAIL("no control %d %d in step %d", (int)id, arg, (int)pb.b.step);
        return;
    }
    ev(cx(r), cy(r), t, 1);
}

/** @brief A tap on a control. */
static inline void bp_tap(plane_ctl_id_t id, int arg)
{
    if (id == PLANE_C_AGAIN && !bp_shows(id, arg)
        && bp_shows(PLANE_C_VIEW, 1)) {
        bp_tap(PLANE_C_VIEW, 1);    /* the END opens on SUMMARY */
    }
    bp_touch(id, arg, TOUCH_EVENT_DOWN);
    bp_touch(id, arg, TOUCH_EVENT_UP);
    bp_ms(100u);
}

/** @brief The page as it shows: every control has its words for the M5Stack
 *         Dial, and the guide marks what is there and nothing in a run. */
static inline void bp_page(void)
{
    static ui_focus_list_t f;
    memset(&f, 0, sizeof(f));
    CHECK(ui_focus_collect(SCREEN_PLANE, &f));
    CHECK(f.count > 0);
    for (int i = 0; i < f.count; ++i) {
        if (f.item[i].label[0] == '\0') {
            T_FAIL("step %u: item %d without words", pb.b.step, i);
        }
    }
    const int n = scr->help_count();
    CHECK(pb_driven() ? n == 0 : n > 0);
    for (int i = 0; i < n; ++i) {
        ui_help_page_t p;
        CHECK(scr->help_page(i, &p));
        CHECK(p.count > 0u);
        for (unsigned k = 0u; k < p.count; ++k) {
            CHECK(!gfx_rect_empty(p.item[k].rect));
            CHECK(p.item[k].label[0] != '\0');
        }
    }
    scr->render(&cv, 0);
}

static inline void band_clear(void)
{
    (void)ui_router_withdraw_alert(ui_router_alert_number());
}

/** @brief The step's hold, 2.1s and off. */
static inline void bp_hold(void)
{
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bp_ms(2060u);
    /* What the hold started must not be stopped by its own release. */
    bp_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_UP);
    bp_ms(40u);
}

/** @brief The hold once READY takes it, 10s at most. */
static inline bool bp_ready(void)
{
    for (int i = 0; i < 100 && !pb_ready(); ++i) {
        bp_ms(100u);
    }
    if (!pb_ready()) {
        for (unsigned i = 0u; i < pb.rows; ++i) {
            if (pb.row[i].bad) {
                printf("refused: %s: %s\n", pb.row[i].label, pb.row[i].why);
            }
        }
    }
    return pb_ready();
}

/** @brief To the end of what is driven, the first move answered as the
 *         surface goes.  @return false after 600s. */
static inline bool bp_run_out(void)
{
    for (int i = 0; i < 12000 && pb_driven(); ++i) {
        bp_ms(50u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            const bool up = bp.servo[pb.b.key].up_at_2000;
            bp_tap(PLANE_C_WAY, up ? (int)PLANE_THROW_UP
                                   : (int)PLANE_THROW_DOWN);
        }
    }
    return !pb_driven();
}

/** @brief Every output off, and nothing that starts in the 3s after. */
static inline void bp_all_off(const char *when)
{
    bp_ms(200u);
    const unsigned arms = ra.arms, rises = g_p5_rises;
    bp_ms(3000u);
    if (ra.armed || g_p5_page.drive || ra.arms != arms
        || g_p5_rises != rises || pb_driven()
        || kst_port_state(&g_rig.port) != LINK_KST_PWM) {
        T_FAIL("%s: armed %d, 5V %d, %u ARMs and %u ONs after, driven %d, "
               "port %d", when, ra.armed, g_p5_page.drive, ra.arms - arms,
               g_p5_rises - rises, pb_driven(),
               (int)kst_port_state(&g_rig.port));
    }
}

/* ----------------------------------------------------------------- the plane */

/** @brief A position with a servo of the plane being made. */
static inline void bp_fit(plane_t *p, plane_key_t key, const char *id,
                          unsigned port, bool up_at_2000)
{
    CHECK_EQ(plane_set_servo(p, key, id, NULL), PLANE_OK);
    CHECK_EQ(plane_set_port(p, key, port, NULL), PLANE_OK);
    bp_servo_t *s = &bp.servo[key];
    memcpy(s->reg, g_rig.sim.reg, sizeof(s->reg));
    s->sv = ra.sv;
    s->up_at_2000 = up_at_2000;
    s->axis = 0u;
    if (port != 0u) {
        bp.at[port - 1u] = key;
    }
}

/** @brief A bench without the ports' own 5V: a PD mini feeds the servo. */
static inline void bp_pd_bench(void)
{
    port_view_t v;                  /* no carrier's page from before */
    port_view_unknown(&v);
    port_view_set(&v);
    ra_setup_on(true, false, false);
    ra.armed = false;
    servo_screen_set_armed(false);
    settings_set(SET_INA_W(0), (float)SENS_W_PORT_1);
    settings_set(SET_INA_W(1), (float)(SENS_W_PORT_1 + 1));
    prog_supply_init(&g_p5_page, 0xFFu, 0u);
    prog_supply_link_init(&g_p5_link, false);
    ra_ms(200u);
    supply_screen_ask_off();
    ra_ms(200u);
    CHECK(!g_rig.sup_on);
}

/** @brief The bench SAFE and the plane "Bixler" on its card: 2 ailerons on
 *         P1 and P2, the rudder on P3, an elevator without a port.
 *  @param pd The PD mini's bench in place of the carrier. */
static inline void bp_up_on(bool pd)
{
    static plane_t p;
    static const plane_goals_t g = { { 200u, 180u }, 5u, 5u, 0u };
    bp_port = 0u;
    bp_others_a = 0.0f;
    memset(&bp, 0, sizeof(bp));
    bp.node = PLANE_K_NONE;
    bp.node_ok = true;
    for (int i = 0; i < 4; ++i) {
        bp.at[i] = PLANE_K_NONE;
    }
    if (pd) {
        bp_pd_bench();
    } else {
        p5_bench(SCREEN_SERVO);
    }
    g_rig.ports = 4u;
    memcpy(g_rig.pin_of, k_bp_pin, sizeof(g_rig.pin_of));
    rig_port_fresh();
    ra.enc = false;
    settings_set(SET_SERVO_PORT_PWM, 0.0f);
    settings_set(SET_ANODE_EN, 1.0f);
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_TARGET, 1.0f);
    pcard_fresh();
    CHECK_EQ(plane_init(&p, PLANE_MOTOR), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_FLAPS, 0u), PLANE_OK);
    bp_fit(&p, PLANE_K_AILERON_L1, "KST_X10-0000A", 1u, true);
    bp_fit(&p, PLANE_K_AILERON_R1, "KST_X10-0000B", 2u, false);
    bp_fit(&p, PLANE_K_RUDDER_1, "KST_X10-0000C", 3u, true);
    bp_fit(&p, PLANE_K_ELEVATOR_1, "KST_X10-0000D", 0u, true);
    bp.servo[PLANE_K_AILERON_R1].neg = true;
    CHECK_EQ(plane_set_goals(&p, PLANE_G_AILERONS, &g), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_ELEVATORS, &g), PLANE_OK);
    CHECK_EQ(plane_set_goals(&p, PLANE_G_RUDDERS, &g), PLANE_OK);
    pcard_plane("Bixler", &p);
}

/** @brief bp_up_on() with the carrier. */
static inline void bp_up(void)
{
    bp_up_on(false);
}

/** @brief PLANE shown, its plane opened, RUNS shown. */
static inline void bp_open(void)
{
    ui_router_goto(SCREEN_PLANE);
    scr = plane_screen();
    scr->reset();
    scr->enter();
    bp_ms(300u);
    bp_tap(PLANE_C_ROW, 0);
    bp_ms(200u);
    bp_tap(PLANE_C_BATCH, 0);
    bp_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
}

/** @brief A new batch of a kind of run, up to CENTER. */
static inline void bp_start(plane_run_t run, bool writes)
{
    bp_tap(PLANE_C_RUN, (int)run);
    if (run == PLANE_RUN_LIMIT_RUN) {
        bp_tap(PLANE_C_WRITES, writes ? 1 : 0);
    }
    bp_tap(PLANE_C_START, 0);
    bp_ms(500u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_BATCH);
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
}

/** @brief CENTER's hold and its row to the end. */
static inline void bp_center(void)
{
    CHECK(bp_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
    CHECK(bp_run_out());
}

/** @brief GO's hold on the surface the step names. */
static inline void bp_go(void)
{
    if (pb.run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        bp_clip(pb.b.key);
    }
    CHECK(bp_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_RUNNING);
}

/** @brief The bench as other suites take it. */
static inline void bp_down(void)
{
    bp_ms(100u);
    scr->leave();
    bp_ms(1000u);
    bp_port = 0u;
    p5_done();
}

/** @brief A plane's file read off the card.  @return whether it is whole */
static inline bool bp_plane(plane_t *out)
{
    static plane_t work;
    char path[PLANE_PATH_SIZE];
    (void)plane_path(path, sizeof(path), "Bixler");
    const pcard_file_t *f = pcard_find(path);
    return f != NULL
           && plane_file_parse(f->data, (size_t)f->len, out, &work).err
                  == PLANE_FILE_OK;
}

/** @brief Batch @p n's file read off the card.  @return whether it is
 *         whole */
static inline bool bp_batch(unsigned n, plane_batch_data_t *out)
{
    static plane_t p;
    char path[PLANE_BATCH_PATH_SIZE];
    (void)plane_batch_path(path, sizeof(path), "Bixler", n);
    const pcard_file_t *f = pcard_find(path);
    return f != NULL && bp_plane(&p)
           && plane_batch_parse(f->data, (size_t)f->len, &p, out).err
                  == PLANE_FILE_OK;
}
