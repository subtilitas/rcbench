/**
 * @file plane_batch_node_rig.h
 * @brief A plane on an RSN9 for the suites of a whole batch: a KST servo with
 *        its own registers behind each of up to 9 ports of the node of
 *        servo_run_prep_rig.h, the angle node beside it, the card in memory,
 *        and the PLANE screen worked by its own controls.
 *
 * The rig has one servo model: it is the target's, S@p node_k, and the others
 * keep their registers and where they stand.  The node's cards are held after
 * 2100ms unless bn.card_ms says otherwise.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_run_prep_rig.h"

#include "plane_card_rig.h"

#include "../../shared/ui/plane/plane_batch_int.h"
#include "plane_screen.h"
#include "srv_bond.h"
#include "wireless_ang.h"

/** @brief The plane's node, which np_up() binds. */
#define BN_ADDR "A0:B1:C2:7F:3A:10 P"

/** @brief The plane as it stands on the bench. */
static struct {
    struct {
        sim_t       kst;       /**< the servo's registers */
        servo_sim_t sv;        /**< where it stands       */
    } port[10];                /**< by port, 1 to 9       */
    uint8_t  src;              /**< SOURCE of each port before the batch */
    bool     halted;           /**< the node's panel state reads STOPPED */
} bn;

/** @brief The radio gone, or a new link.  The panel's session outlives a link;
 *         the rig's starts anew, and the pulse's half with it. */
static inline void bn_link(bool up)
{
    run_link(up);
    np.job_due = np.job_due && up;
    if (up) {
        rio_pulse_init(&run.ru);
        run.errors = run_errors();
    }
}

/** @brief The rig's servo is S@p k's from now on. */
static inline void bn_swap(unsigned k)
{
    bn.port[node_k].kst = run.kst;
    bn.port[node_k].sv = run.sv;
    node_k = k;
    run.kst = bn.port[k].kst;
    run.sv = bn.port[k].sv;
    run.pulse = (uint16_t)run.sv.position_us;
}

/** @brief Each frame before the screen's tick. */
static inline void bn_see(void)
{
    np_see();
    v.bond = (uint8_t)SRVB_BONDED;
    if (!run.cut) {     /* no frame says it: the next link's first ones do */
        v.f.panel = bn.halted     ? RCNODE_SRV_STOPPED
                    : np.accepted ? RCNODE_SRV_LINKED : RCNODE_SRV_LOST;
    }
    uint16_t cmd[RCNODE_SRV_CH];
    if (srvn_screen_take_cmd(cmd)) {
        ble_cmd(cmd);
    }
    const char *text = NULL;            /* TEST's files, taken by the card */
    while (srvn_screen_test_peek(&text) != SERVO_TEST_OUT_NONE) {
        srvn_screen_test_pop();
    }
    ang_view_t av;
    memset(&av, 0, sizeof(av));
    av.link = run.blind ? ANG_LINK_WAITING : ANG_LINK_UP;
    av.fresh = !run.blind;
    av.qx = av.qy = 10000u;
    av.flags = RCNODE_ANF_NO_YAW;
    av.bat_known = true;
    av.bat_mv = 4000u;
    wireless_pane_set_ang(&av);
}

/** @brief @p ms of the bench, the screen and the card. */
static inline void bn_ms(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; t += 20u) {
        const int target = settings_get_int(SET_SERVO_TARGET);
        if (target >= 5 && target <= 13 && (unsigned)target - 4u != node_k) {
            bn_swap((unsigned)target - 4u);
        }
        run_for(20u);
        pcard_frame();
    }
}

/* ------------------------------------------------------ what a person does */

/** @brief Whether a control shows. */
static inline bool bn_shows(plane_ctl_id_t id, int arg)
{
    return !gfx_rect_empty(plane_screen_part(id, arg));
}

/** @brief The finger on a control. */
static inline void bn_touch(plane_ctl_id_t id, int arg, touch_event_type_t t)
{
    const gfx_rect_t r = plane_screen_part(id, arg);
    if (gfx_rect_empty(r)) {
        T_FAIL("no control %d %d in step %d", (int)id, arg, (int)pb.b.step);
        return;
    }
    ev(r.x + r.w / 2, r.y + r.h / 2, t, 1);
}

/** @brief A tap on a control. */
static inline void bn_tap(plane_ctl_id_t id, int arg)
{
    bn_touch(id, arg, TOUCH_EVENT_DOWN);
    bn_touch(id, arg, TOUCH_EVENT_UP);
    bn_ms(100u);
}

/** @brief The step's hold, 2.1s and off where it began: a run that is over by
 *         then has no control there. */
static inline void bn_hold(void)
{
    const gfx_rect_t r = plane_screen_part(PLANE_C_HOLD, 0);
    bn_touch(PLANE_C_HOLD, 0, TOUCH_EVENT_DOWN);
    bn_ms(2120u);
    ev(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1);
    bn_ms(40u);
}

/** @brief The hold once READY takes it, 60s at most: the port before goes
 *         back first. */
static inline bool bn_ready(void)
{
    for (int i = 0; i < 600 && !pb_ready(); ++i) {
        bn_ms(100u);
    }
    for (unsigned i = 0u; !pb_ready() && i < pb.rows; ++i) {
        if (pb.row[i].bad) {
            printf("refused: %s: %s\n", pb.row[i].label, pb.row[i].why);
        }
    }
    return pb_ready();
}

/** @brief To the end of what is driven, the first move answered: 2000us is
 *         up.  @return false after 900s. */
static inline bool bn_run_out(void)
{
    for (int i = 0; i < 18000 && pb_driven(); ++i) {
        bn_ms(60u);
        if (pb.ask && pb.asked.kind == SERVO_ASK_MOVE) {
            bn_tap(PLANE_C_WAY, (int)PLANE_THROW_UP);
        }
    }
    return !pb_driven();
}

/** @brief The node's rail and ports read off, nothing on after, and S1 to
 *         S9 as they were before the batch once the panel owes nothing. */
static inline void bn_all_off(const char *when)
{
    bn_ms(2000u);
    const unsigned ons = np.ons;
    const bool off = np_off();
    for (int i = 0; i < 600 && np.flash_n != 0u; ++i) {
        bn_ms(100u);
    }
    bn_ms(3000u);
    bool as_was = true;
    for (unsigned k = 1u; k <= 9u; ++k) {
        as_was = as_was && np_as_before(k, bn.src, 7400u);
    }
    if (!off || !np_off() || np.ons != ons || pb_driven() || np.flash_n != 0u
        || !as_was || np.hot + np.no_note != 0u) {
        T_FAIL("%s: off %d then %d, %u ONs after, driven %d, note %u, as "
               "before %d, hot %u, without a note %u", when, off, np_off(),
               np.ons - ons, pb_driven(), (unsigned)np.flash_n, as_was,
               np.hot, np.no_note);
    }
}

/* ----------------------------------------------------------------- the plane */

/** @brief The plane "Discus" with @p n servos on S1 to S9 and those past 9
 *         without a port, on the card; the link @p lat ms.
 *  @param src SOURCE of each port, RCNODE_SSRC_ */
static inline void bn_up(unsigned n, uint32_t lat, uint8_t src)
{
    static const plane_key_t k_at[] = {
        PLANE_K_AILERON_L1, PLANE_K_AILERON_R1, PLANE_K_FLAP_L1,
        PLANE_K_FLAP_R1, PLANE_K_ELEVATOR_1, PLANE_K_RUDDER_1,
        PLANE_K_AIRBRAKE_L, PLANE_K_AIRBRAKE_R, PLANE_K_OTHER_1,
        PLANE_K_OTHER_2,
    };
    static const plane_goals_t g = { { 200u, 180u }, 5u, 5u, 0u };
    static plane_t p;
    np_up(1u, src);
    memset(&bn, 0, sizeof(bn));
    bn.src = src;
    memset(np.src, src, sizeof(np.src));
    for (unsigned k = 0u; k < 10u; ++k) {
        bn.port[k].kst = run.kst;
        bn.port[k].sv = run.sv;
    }
    run_see = bn_see;
    np_lat(lat);
    settings_set(SET_ANODE_EN, 1.0f);
    settings_set(SET_LOG_USER, 1.0f);
    pcard_fresh();
    CHECK_EQ(plane_init(&p, PLANE_GLIDER), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_AIRBRAKES, 1u), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_TAIL, PLANE_TAIL_CROSS), PLANE_OK);
    CHECK_EQ(plane_set_count(&p, PLANE_ASK_OTHERS, 2u), PLANE_OK);
    CHECK_EQ(plane_set_node(&p, BN_ADDR, "rcbench-srv-3A10"), PLANE_OK);
    for (unsigned i = 0u; i < n; ++i) {
        char id[24];
        (void)snprintf(id, sizeof(id), "KST_X10-0010%u", i);
        CHECK_EQ(plane_set_servo(&p, k_at[i], id, NULL), PLANE_OK);
        CHECK_EQ(plane_set_port(&p, k_at[i], i < 9u ? i + 1u
                                                    : PLANE_PORT_NONE, NULL),
                 PLANE_OK);
    }
    for (int i = 0; i < (int)PLANE_GROUPS; ++i) {
        (void)plane_set_goals(&p, (plane_group_t)i, &g);
    }
    pcard_plane("Discus", &p);
}

/** @brief PLANE shown, its plane opened, RUNS shown. */
static inline void bn_open(void)
{
    ui_router_goto(SCREEN_PLANE);
    scr = plane_screen();
    scr->reset();
    scr->enter();
    bn_ms(300u);
    bn_tap(PLANE_C_ROW, 0);
    bn_ms(200u);
    bn_tap(PLANE_C_BATCH, 0);
    bn_ms(300u);
    CHECK_EQ(pl_v.page, PLANE_PAGE_RUNS);
}

/** @brief A new batch of a kind of run, up to CENTER. */
static inline void bn_start(plane_run_t kind, bool writes)
{
    bn_tap(PLANE_C_RUN, (int)kind);
    if (kind == PLANE_RUN_LIMIT_RUN) {
        bn_tap(PLANE_C_WRITES, writes ? 1 : 0);
    }
    bn_tap(PLANE_C_START, 0);
    bn_ms(500u);
    if (pl_v.page != PLANE_PAGE_BATCH) {
        T_FAIL("START: page %d: %s", (int)pl_v.page, ui_router_alert());
    }
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTER);
}

/** @brief A hold and what it drives, to the end. */
static inline bool bn_go(void)
{
    if (!bn_ready()) {
        return false;
    }
    bn_hold();
    return pb_driven() && bn_run_out();
}

/** @brief GO ON after a result, the plane laid on its side where a rudder
 *         asks for it. */
static inline void bn_on(void)
{
    bn_tap(PLANE_C_GO_ON, 0);
    if (pb.b.step == (uint8_t)PLANE_STEP_SIDE) {
        bn_tap(PLANE_C_GO_ON, 0);
    }
}

/** @brief The bench as other suites take it. */
static inline void bn_down(void)
{
    bn_ms(100u);
    scr->leave();
    bn_ms(1000u);
}
