/**
 * @file
 * @brief The browser simulator's example bench: what the screens are shown
 *        of an IOmcu on the rbmod carrier V2, its outputs, a servo node, a
 *        PD mini and a card (sim_card.c), taken from the fixtures the
 *        screenshots use (test/host/render_screen.c, render_srvn.c and
 *        render_files.c).
 *
 * The devices and their values are examples, and the page says so.  The
 * bench under them stays the panel's own without an IOmcu (sim_bench.c):
 * ARM and STOP go through the arming policy as there, and the supply's
 * readings are the panel's model (sim_supply.c).  Nothing here writes a
 * link page; the screens are handed what an answering bench would hand
 * them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_example.h"

#include <string.h>

#include "bind_link.h"
#include "carrier_rev.h"
#include "link_pages_identity.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "overview_screen.h"
#include "pdmini.h"
#include "prog_choice.h"
#include "servo_screen.h"
#include "settings.h"
#include "settings_sensors.h"
#include "sim_card.h"
#include "sim_iomcu.h"
#include "sim_supply.h"
#include "srv_node.h"
#include "srvn_push.h"
#include "srvn_screen.h"
#include "supply_link.h"
#include "supply_screen.h"
#include "ui_board.h"

/** @brief What the example IOmcu reports it can do: the overview's fixture
 *         (render_screen.c), every output and the receiver. */
#define SIM_EX_CAPS ((uint16_t)(LINK_CAP_SERVO_PWM | LINK_CAP_ESC_DRIVE \
                                | LINK_CAP_ESC_TELEM | LINK_CAP_PROGRAM \
                                | LINK_CAP_YGE | LINK_CAP_RECEIVER \
                                | LINK_CAP_RX_FRAMES | LINK_CAP_SBUS_OUT \
                                | LINK_CAP_PACK_SENSE))

/** @brief The GPIO of the servo's output: PWM03 of the carrier, J2-2. */
#define SIM_EX_SERVO_GPIO 2u

/** @brief The supply's input the PD mini reads, mV: its caps follow it. */
#define SIM_EX_VIN_MV 14950u

/** @brief The example is in force. */
static bool s_on;
/** @brief The PD mini is the supply the screens show. */
static bool s_pd;
/** @brief The servo node's view, pushed again every window. */
static srv_view_t s_node;
/** @brief The node's next window number and when the last went, ms. */
static uint16_t s_node_num = 4000u;
static uint32_t s_node_ms;   /**< see s_node_num */

/**
 * @brief A protocol by its name in outbind_protos().
 * @param name the name
 * @return its index; OUTBIND_PROTOS for none
 */
static uint8_t proto_named(const char *name)
{
    for (uint8_t i = 0; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(outbind_protos()[i].name, name) == 0) {
            return i;
        }
    }
    return OUTBIND_PROTOS;
}

/**
 * @brief The carrier and its binding, as pose_carrier_views() poses
 *        them: V2, SERVO PWM on GPIO 2 and 4, DSHOT300 on GPIO 1.
 */
static void carrier(void)
{
    const uint16_t brd = OUTBIND_BOARD_RBMOD;
    ui_board_set(brd);
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    (void)ui_board_apply_pins(NULL);
    settings_set(SET_RBMOD_REV, (float)OUTBIND_RBMOD_V2);
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, OUTBIND_RBMOD_V2,
                                         true },
                     false);
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, brd);
    outbind_set_proto(&b, proto_named("SERVO PWM"));
    (void)outbind_toggle(&b, outbind_index_of(brd, SIM_EX_SERVO_GPIO));
    (void)outbind_toggle(&b, outbind_index_of(brd, 4u));
    outbind_set_proto(&b, proto_named("DSHOT300"));
    (void)outbind_toggle(&b, outbind_index_of(brd, 1u));
    /* As read off the example IOmcu: BIND_READ_OK takes the binding. */
    static bind_reading_t r;
    memset(&r, 0, sizeof(r));
    r.bind = b;
    r.state = BIND_READ_OK;
    outputs_screen_set_reading(&r);
    outputs_screen_set_result(OUTPUTS_OK);
}

/**
 * @brief The servo node: bound on SETUP and SAFE with its rail off, as
 *        render_srvn.c's node() poses it with the rail off.
 */
static void node_view(void)
{
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "D4:F9:8D:12:5B:20 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-5B20");
    srv_view_t *v = &s_node;
    memset(v, 0, sizeof(*v));
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->alive = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->win_fresh = true;
    v->pw_fresh = true;
    rcnode_srv_t *f = &v->f;
    f->panel = RCNODE_SRV_LINKED;
    f->arm = RCNODE_SRV_SAFE;
    f->flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    f->board = 4u;
    f->minor = LINK_PROTOCOL_MINOR;
    f->fitted = 0x01FFu;
    f->vin_mv = SIM_EX_VIN_MV;
    rcnode_srv_pw_t *p = &v->pw;
    p->set_mv = 6000u;
    p->state = LINK_PW_STATE_OFF;
    p->check = 0x01FFu | LINK_PW_CK_CHECKED | LINK_PW_CK_TESTED;
    p->bec = 0x0080u;
    v->w.per_s = 20u;
    rcnode_srv_win_t *x = &v->w.win;
    x->state = f->arm;
    x->flags = RCNODE_SWF_SENSE | RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    x->active = 0x01FFu & ~0x0080u;
    x->have_v = 0x0080u;
    x->ch[7].mean_mv = 5120u;
}

/**
 * @brief Which supply SUPPLY and the menu show, as panel_frame.c follows the
 *        control task: the PD mini with its caps while SETUP has it on, else
 *        the panel's model, named as one.
 * @param real the PD mini is the supply
 */
static void supply_kind(bool real)
{
    supply_caps_t pd = SUPPLY_CAPS_PDMINI;
    pd.v_max = (float)pdmini_cap_mv(SIM_EX_VIN_MV) / 1000.0f;
    const supply_caps_t pps = SUPPLY_CAPS_PPS_DEFAULT;
    s_pd = real;
    supply_screen_set_caps(real ? &pd : &pps);
    supply_screen_set_model(!real);
    overview_screen_set_supply_real(real);
}

void sim_example_init(void)
{
    s_on = true;
    carrier();
    node_view();
    sim_card_init();
    /* The PD mini answers: SUPPLY and SERVO show its readings, which are
     * the panel's model here (sim_supply.c). */
    supply_kind(true);
    /* The PD mini on the carrier's UART: TX GPIO 7, RX GPIO 6. */
    settings_set(SET_PDMINI_EN, 1.0f);
    settings_set(SET_PDMINI_TX, 7.0f);
    settings_set(SET_PDMINI_RX, 6.0f);
    /* The carrier's INA3221 at 0x40 fitted: the servo rail's meter. */
    settings_set(SET_INA_FIT(0), 1.0f);
    (void)settings_sensors_set_tester_rail(
        ui_board_tester_rail((uint64_t)1u << SIM_EX_SERVO_GPIO));
    sim_supply_example(true);
    sim_iomcu_init();
}

bool sim_example_on(void)
{
    return s_on;
}

void sim_example_status(ui_bench_status_t *st)
{
    if (!s_on) {
        return;
    }
    st->link_up = true;
    st->iomcu_safe = !st->armed;
    st->capabilities = SIM_EX_CAPS;
    for (int i = 0; i < (int)BAND_SUPPLY_COUNT; ++i) {
        st->supply[i].off_read = !sim_supply_live_or_coming();
    }
}

void sim_example_frame(uint32_t now_ms, bool armed)
{
    if (!s_on) {
        return;
    }
    if (sim_supply_real() != s_pd) {
        supply_kind(!s_pd);     /* SETUP switched the PD mini on or off */
    }
    supply_screen_set_pins(settings_get_int(SET_PDMINI_TX),
                           settings_get_int(SET_PDMINI_RX));
    sim_iomcu_frame(now_ms, armed);
    servo_screen_set_link(true);
    servo_screen_set_pins((uint64_t)1u << SIM_EX_SERVO_GPIO, true);
    servo_screen_rate(SERVO_RATE_IN_FORCE, 50u);
    servo_screen_set_surfaces(true);
    /* The node's windows, 20 a second, as its stream sends them. */
    if ((uint32_t)(now_ms - s_node_ms) >= 50u) {
        s_node_ms = now_ms;
        s_node.w.win.num = s_node_num++;
        const bool bound = settings_get_bool(SET_SNODE_EN);
        s_node.link = (uint8_t)(bound ? SRV_LINK_UP : SRV_LINK_OFF);
        s_node.fresh = s_node.alive = bound;
        s_node.win_fresh = s_node.pw_fresh = bound;
        srvn_push(&s_node, &s_node.w.win, now_ms);
        srvn_screen_set_view(&s_node, now_ms);
    }
}
