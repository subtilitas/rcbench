/**
 * @file
 * @brief The browser simulator's example bench: what the screens are shown
 *        of an IOmcu on the rbmod carrier V2, its outputs, a servo node, a
 *        PD mini and a card, taken from the fixtures the screenshots use
 *        (test/host/render_screen.c, render_srvn.c and render_files.c).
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
#include "files_host_io.h"
#include "files_screen.h"
#include "link_pages_identity.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "overview_screen.h"
#include "prog_choice.h"
#include "servo_screen.h"
#include "settings.h"
#include "srv_node.h"
#include "srvn_push.h"
#include "srvn_screen.h"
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

/** @brief The example is in force. */
static bool s_on;
/** @brief The card in memory and its task, as render_files.c runs it. */
static fh_t s_fh;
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
    f->vin_mv = 14950u;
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
 * @brief The card in the slot: render_files.c's card() without the texts,
 *        each file's bytes the fake card's pattern.
 */
static void card(void)
{
    fh_init(&s_fh);
    fk_card_t *c = &s_fh.card;
    fk_dir(c, "BENCH/LOGS");
    fk_dir(c, "BENCH/ESC/CONF");
    fk_dir(c, "BENCH/KST/CONF");
    fk_dir(c, "USER/LOGS");
    fk_file(c, "BENCH/LOGS/SERVO001.CSV", NULL, 48213u);
    fk_file(c, "BENCH/LOGS/MOTOR002.CSV", NULL, 1310720u);
    fk_file(c, "BENCH/RCBENCH.LOG", NULL, 812u);
    fk_file(c, "BENCH/KST/CONF/KST.TXT", NULL, 1200u);
    fk_file(c, "BENCH/ESC/CONF/YGE-135.JSON", NULL, 2140u);
    fk_file(c, "BENCH/KST/CONF/X10.TXT", NULL, 1873u);
    fk_file(c, "USER/LOGS/ATEST005.CSV", NULL, 15104u);
    fk_file(c, "USER/LOGS/ATEST005.TXT", NULL, 2210u);
    fk_file(c, "USER/LOGS/LIMIT006.TXT", NULL, 1873u);
    fk_file(c, "NOTES.TXT", NULL, 512u);
    fk_file(c, "THRUST.CSV", NULL, 7340032u);
    fk_file(c, "WIRING.JPG", NULL, 3355443u);
    fk_file(c, "SETUP.JSON", NULL, 914u);
    /* Every entry's time as stat() answers: 2026-12-17 20:03:00. */
    c->mtime = 1797537780;
    s_fh.volume = "RCBENCH";
    s_fh.link_up = true;
    const files_io_t io = fh_files_io(&s_fh);
    files_screen_set_io(&io);
}

void sim_example_init(void)
{
    s_on = true;
    carrier();
    node_view();
    card();
    /* The PD mini answers: SUPPLY and SERVO show its readings, which are
     * the panel's model here (sim_supply.c). */
    supply_screen_set_model(false);
    overview_screen_set_supply_real(true);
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
    st->capabilities = SIM_EX_CAPS;
}

void sim_example_frame(uint32_t now_ms, bool armed)
{
    if (!s_on) {
        return;
    }
    s_fh.armed = armed;
    servo_screen_set_link(true);
    servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
    servo_screen_set_pins((uint64_t)1u << SIM_EX_SERVO_GPIO, true);
    servo_screen_rate(SERVO_RATE_IN_FORCE, 50u);
    servo_screen_set_surfaces(true);
    /* The node's windows, 20 a second, as its stream sends them. */
    if ((uint32_t)(now_ms - s_node_ms) >= 50u) {
        s_node_ms = now_ms;
        s_node.w.win.num = s_node_num++;
        srvn_push(&s_node, &s_node.w.win, now_ms);
        srvn_screen_set_view(&s_node, now_ms);
    }
}
