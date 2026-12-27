/**
 * @file test_rio_pulse.c
 * @brief The run's pulse on a programming port of the node's IOmcu
 *        (shared/ui/node_link/rio_pulse.c) against the IOmcu's own rules
 *        (node_iomcu_rig.h): the set-up, the commands and their period, the
 *        errors at their boundary, and the bit taken off after; and OUTPUTS'
 *        port jobs (rio_bind.c), refused, lost and with the bit still on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_prog.h"
#include "node_iomcu_rig.h"

#include "rio_pulse.h"

static rio_pulse_t    s_pu;
static rio_pulse_in_t s_in;

/** @brief One pass at the clock now. */
static void pass(void)
{
    s_in.now = nio_now;
    rio_pulse_pass(&s_pu, &nio_rio, &s_in);
}

/** @brief Port 2 (index 1) on S4 with SERVO PWM, an ask of 950 to 2050us
 *         on it that is not taken yet; the clock at @p t0. */
static void asked_at(uint32_t t0)
{
    nio_fresh((uint16_t)OUTBIND_BOARD_RSN9, t0);
    const uint16_t fn = (uint16_t)LINK_PG_FN_SERVO_PWM;
    CHECK_EQ(nio_prog_put(LINK_PG_FUNC(1u), 1u, &fn), KST_LINK_ACK);
    CHECK_EQ(nio_prog_pin(1u, 4u), KST_LINK_ACK);
    nio_read_all();
    rio_pulse_init(&s_pu);
    memset(&s_in, 0, sizeof s_in);
    s_in.board = (uint8_t)OUTBIND_BOARD_RSN9;
    s_in.node_safe = true;
    s_in.ask = (rio_pulse_ask_t){ .on = true, .k = 4u, .port = 1u,
                                .min_us = 950u, .max_us = 2050u,
                                .cmd = 500u, .seq = 1u };
    nio.kept = 0u;
    nio.prog_writes = 0u;
}

/** @brief The same, set up and ARMED at the middle. */
static void driving_at(uint32_t t0)
{
    asked_at(t0);
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_READY);
    nio_arm(true);
    s_in.node_safe = false;
    s_in.ask.drive = true;
    pass();
}

TEST_CASE(a_set_up_writes_the_range_the_middle_and_the_bit)
{
    asked_at(1000u);
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_IDLE);
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_READY);
    CHECK_EQ(rio_pulse_state(&s_pu, 2u), RIO_PULSE_IDLE);
    CHECK_EQ(nio.prog.regs[LINK_PG_REG(1u, LINK_PG_SLEW)], 0u);
    CHECK_EQ(nio.prog.regs[LINK_PG_REG(1u, LINK_PG_MIN_US)], 950u);
    CHECK_EQ(nio.prog.regs[LINK_PG_REG(1u, LINK_PG_MAX_US)], 2050u);
    CHECK_EQ(prog_port_pwm(&nio.prog), 2u);
    CHECK_EQ(nio.prog_writes, 3u);
    CHECK_EQ(nio.kept, 1u);
    CHECK_EQ(nio_pulse_us(4u), 0u);         /* SAFE: no pulse */
    CHECK(!rio_held(&nio_rio));
    /* Once an ask. */
    pass();
    CHECK_EQ(nio.prog_writes, 3u);
    /* The next ask writes no register the flash keeps. */
    s_in.ask.seq = 2u;
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 2u), RIO_PULSE_READY);
    CHECK_EQ(nio.kept, 1u);
    /* A Hitec D series run's pulses. */
    s_in.ask.seq = 3u;
    s_in.ask.min_us = 850u;
    s_in.ask.max_us = 2150u;
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 3u), RIO_PULSE_READY);
    CHECK_EQ(nio.prog.regs[LINK_PG_REG(1u, LINK_PG_MAX_US)], 2150u);
    CHECK_EQ(nio.kept, 2u);
    CHECK_EQ(rio_errors(&nio_rio), 0u);
}

TEST_CASE(a_set_up_waits_for_safe_and_for_the_tunnel)
{
    asked_at(1000u);
    s_in.node_safe = false;
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_IDLE);
    s_in.node_safe = true;
    rio_hold(&nio_rio, true);
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_IDLE);
    CHECK(rio_held(&nio_rio));              /* another's hold stays */
    CHECK_EQ(nio.prog_writes, 0u);
    rio_hold(&nio_rio, false);
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_READY);
}

TEST_CASE(a_port_that_does_not_hold_the_pin_is_refused_unwritten)
{
    for (int i = 0; i < 12; ++i) {
        asked_at(1000u);
        const uint16_t none = (uint16_t)LINK_PG_FN_NONE;
        switch (i) {
        case 0: s_in.ask.k = 5u; break;           /* another pin */
        case 1: s_in.ask.port = 0u; break;        /* another port */
        case 2: s_in.ask.port = LINK_PG_PORTS_MAX; break;
        case 3: CHECK_EQ(nio_prog_put(LINK_PG_FUNC(1u), 1u, &none),
                         KST_LINK_ACK);
                break;
        case 4: s_in.stopped = true; break;
        case 5: nio_refuse = LINK_NACK_BAD_VALUE; break;
        case 6: nio_end = SRV_TUN_DROPPED; break;       /* PROG not read */
        case 7: nio.prog.count = 1u; break;     /* a port it does not have */
        case 8: prog_port_bound(&nio.prog, 0u); break;  /* held, not bound */
        case 9: s_in.ask.k = 10u; break;                /* no such output */
        case 10: s_in.board = (uint8_t)OUTBIND_BOARD_RSN; break;
        default: rio_link(&nio_rio, false, 1u); break;
        }
        const unsigned was = nio.prog_writes;
        pass();
        CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_REFUSED);
        CHECK_EQ(nio.prog_writes, was);
        CHECK(!rio_held(&nio_rio));
        CHECK_EQ(rio_pulse_errors(&s_pu), 0u);
        CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    }
}

TEST_CASE(a_command_goes_on_a_change_and_every_100ms)
{
    driving_at(0xFFFFFF00u);                /* the clock wraps under it */
    CHECK(rio_pulse_driving(&s_pu, &s_in));
    CHECK(rio_held(&nio_rio));
    CHECK_EQ(nio_pulse_us(4u), 1500u);
    unsigned n = nio.prog_writes;
    /* From when the last one was sent, its 40ms job included. */
    nio_run(RIO_PULSE_REFRESH_MS - 1u - (nio_now - s_pu.cmd_ms));
    pass();
    CHECK_EQ(nio.prog_writes, n);           /* 99ms: not yet */
    nio_run(1u);
    pass();
    CHECK_EQ(nio.prog_writes, n + 1u);
    s_in.ask.cmd = 1000u;
    pass();
    CHECK_EQ(nio.prog_writes, n + 2u);
    nio_run(20u);
    CHECK_EQ(nio_pulse_us(4u), 2050u);
    s_in.ask.cmd = 0u;
    pass();
    nio_run(20u);
    CHECK_EQ(nio_pulse_us(4u), 950u);
    /* The snapshot stays fresh under the hold. */
    for (int i = 0; i < 100; ++i) {
        nio_run(50u);
        pass();
    }
    CHECK(rio_snap_fresh(&nio_rio.snap, nio_now));
    CHECK_EQ(nio_pulse_us(4u), 950u);
    CHECK_EQ(rio_pulse_errors(&s_pu), 0u);
}

TEST_CASE(a_refused_command_is_an_error_and_drives_no_more)
{
    driving_at(1000u);
    nio_refuse = LINK_NACK_BAD_VALUE;
    s_in.ask.cmd = 600u;
    pass();
    CHECK_EQ(rio_pulse_errors(&s_pu), 1u);
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_REFUSED);
    CHECK(!rio_pulse_driving(&s_pu, &s_in));
    const unsigned jobs = nio_jobs;
    pass();
    CHECK(!rio_held(&nio_rio));
    CHECK_EQ(nio_jobs, jobs);
    CHECK_EQ(rio_pulse_errors(&s_pu), 1u);
}

TEST_CASE(a_job_cut_is_the_contexts_error_once)
{
    driving_at(1000u);
    nio_end = SRV_TUN_TIMEOUT;
    s_in.ask.cmd = 600u;
    pass();
    CHECK_EQ(rio_errors(&nio_rio), 1u);
    CHECK_EQ(rio_pulse_errors(&s_pu), 0u);
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_REFUSED);
}

/* A job that ends without an error and without an answer: 400ms without a
 * command taken is one, not 399. */
TEST_CASE(no_command_taken_for_400ms_is_an_error)
{
    driving_at(1000u);
    nio_cost = 0u;
    const uint32_t from = s_pu.cmd_ms;
    s_in.ask.cmd = 600u;
    while (nio_now - from < RIO_PULSE_STALE_MS - 1u) {
        nio_run(1u);
    }
    nio_end = SRV_TUN_DROPPED;
    pass();
    CHECK_EQ(rio_errors(&nio_rio), 0u);
    CHECK_EQ(rio_pulse_errors(&s_pu), 0u);
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_READY);
    nio_run(1u);
    nio_end = SRV_TUN_DROPPED;
    pass();
    CHECK_EQ(rio_pulse_errors(&s_pu), 1u);
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_REFUSED);
}

/* A command taken, but late: 400ms after the last one taken was sent is an
 * error, 399ms is none.  The IOmcu lets the channel go after 500ms, which
 * a 600ms exchange passes: the servo left the position the run measures. */
TEST_CASE(a_command_taken_400ms_late_is_an_error)
{
    static const uint32_t k_cost[3] = { RIO_PULSE_STALE_MS - 1u,
                                        RIO_PULSE_STALE_MS, 600u };
    for (int i = 0; i < 3; ++i) {
        driving_at(0xFFFFFF00u);
        s_in.ask.cmd = 1000u;
        pass();
        CHECK_EQ(s_pu.cmd_ms, s_in.now);
        const uint32_t from = s_pu.cmd_ms;
        nio_cost = k_cost[i] - (nio_now - from);
        s_in.ask.cmd = 990u;
        pass();
        CHECK_EQ(nio_now - from, k_cost[i]);
        CHECK_EQ(nio.nack, 0u);
        CHECK_EQ(rio_pulse_errors(&s_pu), i == 0 ? 0u : 1u);
        CHECK_EQ(rio_pulse_state(&s_pu, 1u),
                 i == 0 ? RIO_PULSE_READY : RIO_PULSE_REFUSED);
        CHECK_EQ(rio_errors(&nio_rio), 0u);
    }
}

TEST_CASE(the_ask_gone_takes_the_bit_off)
{
    driving_at(1000u);
    /* While still ARMED: the pulse ends with the bit. */
    memset(&s_in.ask, 0, sizeof s_in.ask);
    pass();
    CHECK(!rio_held(&nio_rio));
    CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
    CHECK_EQ(nio_pulse_us(4u), 0u);
    const unsigned jobs = nio_jobs;
    pass();
    CHECK_EQ(nio_jobs, jobs);
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_IDLE);
}

TEST_CASE(a_bit_not_taken_off_is_tried_again_after_500ms_without_an_error)
{
    driving_at(1000u);
    memset(&s_in.ask, 0, sizeof s_in.ask);
    nio_end = SRV_TUN_TIMEOUT;
    pass();
    CHECK_EQ(prog_port_pwm(&nio.prog), 2u);
    CHECK_EQ(rio_errors(&nio_rio), 0u);
    const uint32_t at = s_pu.off_ms;
    unsigned jobs = nio_jobs;
    while (nio_now - at < RIO_PULSE_OFF_MS - 1u) {
        nio_run(1u);
    }
    pass();
    CHECK_EQ(nio_jobs, jobs);
    nio_run(1u);
    pass();
    CHECK_EQ(nio_jobs, jobs + 1u);
    CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
}

TEST_CASE(a_new_link_ends_the_ask_and_clears_the_bit_left)
{
    driving_at(1000u);
    nio_arm(false);
    rio_link(&nio_rio, false, 1u);
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_REFUSED);
    CHECK(!rio_pulse_driving(&s_pu, &s_in));
    CHECK(!rio_held(&nio_rio));
    memset(&s_in.ask, 0, sizeof s_in.ask);
    rio_link(&nio_rio, true, 2u);
    pass();
    CHECK_EQ(prog_port_pwm(&nio.prog), 2u); /* not read yet */
    nio_read_all();
    pass();
    CHECK_EQ(prog_port_pwm(&nio.prog), 2u); /* the node not SAFE */
    s_in.node_safe = true;
    pass();
    CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
}

/* The bit owed waits for a STOP's end and for another's hold of the
 * tunnel. */
TEST_CASE(the_bit_owed_waits_for_a_stop_and_for_the_tunnel)
{
    driving_at(1000u);
    nio_arm(false);
    s_in.node_safe = true;
    memset(&s_in.ask, 0, sizeof s_in.ask);
    s_in.stopped = true;
    const unsigned jobs = nio_jobs;
    pass();
    CHECK_EQ(nio_jobs, jobs);
    CHECK_EQ(nio_pulse_us(4u), 0u);         /* the bank SAFE: quiet */
    s_in.stopped = false;
    rio_hold(&nio_rio, true);
    pass();
    CHECK_EQ(nio_jobs, jobs);
    CHECK(rio_held(&nio_rio));
    rio_hold(&nio_rio, false);
    pass();
    CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
}

/* ARMED asked of a port that was not set up for this ask: no command, on
 * the module's first ask and on a later one. */
TEST_CASE(an_ask_not_set_up_drives_nothing)
{
    asked_at(1000u);
    s_in.ask.drive = true;
    CHECK(!rio_pulse_driving(&s_pu, &s_in));
    s_in.node_safe = false;
    pass();
    CHECK_EQ(nio.prog_writes, 0u);
    driving_at(1000u);
    s_in.ask.seq = 2u;
    s_in.ask.cmd = 900u;
    const unsigned n = nio.prog_writes;
    CHECK(!rio_pulse_driving(&s_pu, &s_in));
    pass();
    CHECK_EQ(nio.prog_writes, n);
    CHECK(!rio_held(&nio_rio));
    CHECK_EQ(nio_pulse_us(4u), 1500u);
}

/* A tunnel without a clock: the pass's own counts. */
TEST_CASE(a_context_without_a_clock_uses_the_passes)
{
    driving_at(1000u);
    nio_rio.tun.now_ms = NULL;
    s_in.ask.cmd = 700u;
    pass();
    CHECK_EQ(rio_pulse_state(&s_pu, 1u), RIO_PULSE_READY);
    CHECK_EQ(s_pu.cmd_ms, s_in.now);
    memset(&s_in.ask, 0, sizeof s_in.ask);
    pass();
    CHECK_EQ(s_pu.off_ms, s_in.now);
    CHECK_EQ(prog_port_pwm(&nio.prog), 0u);
}

/** @brief A port job on port @p port, its pin S4's.  @return its result. */
static rio_bind_res_t port_job(uint8_t kind, uint8_t port)
{
    rio_bind_job_t j;
    rio_bind_res_t res;
    memset(&j, 0, sizeof j);
    j.seq = 1u;
    outbind_init(&j.bind);
    outbind_set_board(&j.bind, nio.board);
    j.kind = kind;
    j.port = port;
    j.gpio = nio_gpio(4u);
    rio_bind_run(&nio_rio, &j, 1000u, 2000u, nio_now, &res);
    CHECK(!rio_held(&nio_rio));
    return res;
}

/* A job for a port the node does not have, or whose PROG page was not
 * read, sends nothing. */
TEST_CASE(a_port_job_that_does_not_fit_sends_nothing)
{
    for (int i = 0; i < 3; ++i) {
        nio_fresh((uint16_t)OUTBIND_BOARD_RSN9, 1000u);
        uint8_t port = 0u;
        switch (i) {
        case 0: nio_rio.snap.have_prog = false; break;
        case 1: port = LINK_PG_PORTS_MAX; break;
        default: nio_rio.snap.prog[LINK_PG_COUNT] = 2u; port = 2u; break;
        }
        const unsigned jobs = nio_jobs;
        const rio_bind_res_t r = port_job((uint8_t)RIO_BIND_PORT_ON, port);
        CHECK_EQ(r.gate, RIO_BIND_FIT);
        CHECK_EQ(r.result, OUTPUTS_REFUSED);
        CHECK_EQ(nio_jobs, jobs);
        CHECK_EQ(nio_owners(4u), 0u);
    }
}

/* FUNC is written before PIN: refused or lost, the port gets no pin.  PIN
 * refused leaves the port without one. */
TEST_CASE(a_port_whose_function_is_not_taken_gets_no_pin)
{
    nio_fresh((uint16_t)OUTBIND_BOARD_RSN9, 1000u);
    nio_refuse = LINK_NACK_BAD_VALUE;
    unsigned jobs = nio_jobs;
    CHECK_EQ(port_job((uint8_t)RIO_BIND_PORT_ON, 1u).result, OUTPUTS_REFUSED);
    CHECK_EQ(nio_jobs, jobs + 1u);
    nio_refuse = 0u;
    nio_end = SRV_TUN_TIMEOUT;
    jobs = nio_jobs;
    const rio_bind_res_t r = port_job((uint8_t)RIO_BIND_PORT_ON, 1u);
    CHECK_EQ(r.result, OUTPUTS_NO_LINK);
    CHECK_EQ(r.status, SRV_TUN_TIMEOUT);
    CHECK_EQ(nio_jobs, jobs + 1u);
    CHECK_EQ(nio_owners(4u), 0u);
    CHECK_EQ(nio_bind_servo(1u << 3), OUTPUTS_OK);  /* a slot holds S4 */
    CHECK_EQ(port_job((uint8_t)RIO_BIND_PORT_ON, 1u).result, OUTPUTS_REFUSED);
    CHECK_EQ(nio_owners(4u), 1u);
}

/* A port freed with its pulse bit on: the bit off first; that write lost,
 * the pin stays the port's. */
TEST_CASE(a_port_freed_takes_its_pulse_bit_off_first)
{
    for (int i = 0; i < 2; ++i) {
        asked_at(1000u);
        pass();
        CHECK_EQ(prog_port_pwm(&nio.prog), 2u);
        nio_read_all();
        nio.prog_writes = 0u;
        if (i == 0) {
            nio_end = SRV_TUN_TIMEOUT;
        }
        const rio_bind_res_t r = port_job((uint8_t)RIO_BIND_PORT_OFF, 1u);
        CHECK_EQ(r.result, i == 0 ? OUTPUTS_NO_LINK : OUTPUTS_OK);
        CHECK_EQ(nio.prog_writes, i == 0 ? 0u : 2u);
        CHECK_EQ(prog_port_pwm(&nio.prog), i == 0 ? 2u : 0u);
        CHECK_EQ(nio_owners(4u), i == 0 ? 1u : 0u);
    }
}

TEST_CASE(null_arguments)
{
    asked_at(1000u);
    rio_pulse_init(NULL);
    rio_pulse_pass(NULL, &nio_rio, &s_in);
    rio_pulse_pass(&s_pu, NULL, &s_in);
    rio_pulse_pass(&s_pu, &nio_rio, NULL);
    CHECK_EQ(nio.prog_writes, 0u);
    CHECK_EQ(rio_pulse_state(NULL, 1u), RIO_PULSE_IDLE);
    CHECK_EQ(rio_pulse_errors(NULL), 0u);
    CHECK(!rio_pulse_driving(NULL, &s_in));
    CHECK(!rio_pulse_driving(&s_pu, NULL));
    CHECK_EQ(rio_snap_pport(NULL, 24u), RIO_NO_PPORT);
}

int main(void)
{
    RUN(a_set_up_writes_the_range_the_middle_and_the_bit);
    RUN(a_set_up_waits_for_safe_and_for_the_tunnel);
    RUN(a_port_that_does_not_hold_the_pin_is_refused_unwritten);
    RUN(a_command_goes_on_a_change_and_every_100ms);
    RUN(a_refused_command_is_an_error_and_drives_no_more);
    RUN(a_job_cut_is_the_contexts_error_once);
    RUN(no_command_taken_for_400ms_is_an_error);
    RUN(a_command_taken_400ms_late_is_an_error);
    RUN(the_ask_gone_takes_the_bit_off);
    RUN(a_bit_not_taken_off_is_tried_again_after_500ms_without_an_error);
    RUN(a_new_link_ends_the_ask_and_clears_the_bit_left);
    RUN(the_bit_owed_waits_for_a_stop_and_for_the_tunnel);
    RUN(an_ask_not_set_up_drives_nothing);
    RUN(a_context_without_a_clock_uses_the_passes);
    RUN(a_port_job_that_does_not_fit_sends_nothing);
    RUN(a_port_whose_function_is_not_taken_gets_no_pin);
    RUN(a_port_freed_takes_its_pulse_bit_off_first);
    RUN(null_arguments);
    return test_summary("rio_pulse");
}
