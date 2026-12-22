/**
 * @file test_srvn_test_link.c
 * @brief SERVO NODE > TEST's engine (srvn_test.c) through the panel's node
 *        controller (srv_node.h) and a link whose writes each take a given
 *        time: the rail, the ports, the stall rule and the commands of a
 *        run reach the model of srvn_test_sim.h when the node takes them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_ble_far.h"
#include "srvn_test_sim.h"

/** @brief When the node's IOmcu took a command last, and the longest gap
 *         between two with the servos away from their rest, ms. */
static uint32_t s_cmd_at, s_gap;
static bool     s_away;

/** @brief The run's request to the controller. */
static void link_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                     uint16_t b)
{
    (void)ctx;
    const srvn_req_t r = { (uint8_t)kind, on, a, b };
    (void)ble_req(&r);
}

/** @brief The run's commands to the controller. */
static void link_cmd(void *ctx, const uint16_t *cmd)
{
    (void)ctx;
    ble_cmd(cmd);
}

/** @brief What the node took, into the model. */
static void took(const rcnode_ctl_t *w)
{
    switch (w->op) {
    case RCNODE_OP_SRV_SOURCE:
        io_ask(&g, SRVN_REQ_SOURCE, w->src, w->src_mask, 0u);
        break;
    case RCNODE_OP_SRV_SETMV:
        io_ask(&g, SRVN_REQ_SETMV, 0u, w->mv, 0u);
        break;
    case RCNODE_OP_SRV_STALL:
        io_ask(&g, SRVN_REQ_STALL, 0u, 0u, 0u);
        break;
    case RCNODE_OP_SRV_POWER:
        if (w->pw_what == RCNODE_SPT_RAIL) {
            io_ask(&g, SRVN_REQ_RAIL, w->pw_on, 0u, 0u);
        } else {
            io_ask(&g, SRVN_REQ_PORT, w->pw_on, w->pw_what, 0u);
        }
        break;
    case RCNODE_OP_SRV_CMD:
        if (s_away && g.now - s_cmd_at > s_gap) {
            s_gap = g.now - s_cmd_at;
        }
        io_cmd(&g, w->cmd);
        s_cmd_at = g.now;
        s_away = false;
        for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
            s_away = s_away || (w->cmd[k] != RCNODE_CMD_NONE
                                && w->cmd[k] != RCNODE_CMD_MAX / 2u);
        }
        break;
    default:
        break;
    }
}

/** @brief One ms of the link, the node and, every 50ms, a window. */
static void ms(void)
{
    rio_pulse_ask_t ask;
    ++g.now;
    ble_ms(0u, (uint8_t)RIO_PULSE_IDLE, &ask);
    g.arm_asked = false;
    g.safe_owed = false;
    sim_state();
    g.v.f.arm = ble_arm();
    if (g.now % 50u == 0u) {
        sim_window();
    }
    srv_view_t v;
    ble_view(&v);
    g.v.cmd_gaps = v.cmd_gaps;
    if (g.now % 16u == 0u) {
        snt_view(&run, &g.v, g.now);
    }
}

/** @brief START with @p ports ports in @p steps steps, writes of @p w ms. */
static void begin(unsigned ports, unsigned steps, uint32_t w)
{
    sim_init();
    ble_fresh(g.now, 400u);
    ble_on_write(took);
    ble_write_ms(w);
    s_away = false;
    s_gap = 0u;
    const snt_io_t io = { link_ask, link_cmd, NULL };
    snt_init(&run, &io);
    snt_cfg_t c = cfg_short();
    c.chans = (uint16_t)((1u << ports) - 1u);
    c.move = SNT_MOVE_ALL;
    c.n_steps = (uint8_t)steps;
    c.steps_mv[1] = 5000u;
    c.steps_mv[2] = 5400u;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
}

/** @brief The same to the run's end. */
static void run_on(unsigned ports, unsigned steps, uint32_t w)
{
    begin(ports, steps, w);
    for (uint32_t t = 0u; t < 60000u && snt_running(&run); ++t) {
        ms();
    }
}

/* 1 to 9 ports in 3 steps on a link of 5 to 145ms a write: the stall rule,
 * the rail ON and every port ON go before the first command, with a
 * KEEPALIVE between, and the servos stand at their rest until then.  The
 * run completes, and off the rest no command comes 500ms after the last. */
TEST_CASE(a_test_completes_on_every_port_count_and_write_time)
{
    for (unsigned p = 1u; p <= 9u; p += 2u) {
        for (uint32_t w = 5u; w <= 145u; w += 5u) {
            run_on(p, 3u, w);
            if (run.end != (uint8_t)SNT_END_DONE) {
                T_FAIL("%u ports, %ums a write: %s", p, w,
                       snt_end_text((snt_end_t)run.end));
            }
            CHECK_EQ(run.errors, 0u);
            CHECK_EQ(ble_errors(), 0u);
            CHECK(s_gap < 500u);
        }
    }
}

/** @brief A run with the servos on their way out or held there. */
static void moving(void)
{
    begin(3u, 1u, 20u);
    for (uint32_t t = 0u; t < 20000u && !(s_away && run.st == (uint8_t)SNT_HOLD);
         ++t) {
        ms();
    }
    CHECK_EQ(run.st, (uint8_t)SNT_HOLD);
}

/* From 160ms a write no command goes between the KEEPALIVEs, and with the
 * bond gone none may: each ends the TEST as the controller's one error. */
TEST_CASE(a_test_whose_commands_stop_ends_as_the_controllers_error)
{
    for (int i = 0; i < 2; ++i) {
        moving();
        const int cmds = g.ncmd;
        const uint32_t t0 = g.now;
        if (i == 0) {
            ble_write_ms(160u);
        } else {
            ble_bond(false);
        }
        while (g.now - t0 < 2000u) {
            ms();
        }
        CHECK_EQ(run.end, (uint8_t)SNT_END_CMD);
        CHECK_EQ(run.errors, 0u);
        CHECK_EQ(ble_errors(), 1u);
        CHECK(g.ncmd <= cmds + 1);          /* one in flight */
        CHECK_EQ(ble_arm(), RCNODE_SRV_SAFE);
        ble_write_ms(20u);
        ble_bond(true);
        const int after = g.ncmd;
        for (uint32_t t = 0u; t < 1500u; ++t) {
            ms();
        }
        CHECK_EQ(g.ncmd, after);            /* no jump when it is back */
        CHECK_EQ(ble_errors(), 1u);
    }
}

int main(void)
{
    RUN(a_test_completes_on_every_port_count_and_write_time);
    RUN(a_test_whose_commands_stop_ends_as_the_controllers_error);
    return test_summary("srvn_test_link");
}
