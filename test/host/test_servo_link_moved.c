/*
 * servo_link_hold_sweep(): what stands on the bench once a drive was refused
 * because its target moved (shared/outputs/servo_link.c).  The IOmcu here
 * acknowledges every write; the suite reads the SERVO page's SWEEP register.
 *
 * Cases:
 * - a_refused_drive_turns_the_sweep_into_a_hold
 * - without_a_sweep_nothing_goes_out
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_host.h"
#include "link_pages.h"
#include "link_port.h"
#include "prog_link.h"
#include "servo_link.h"

static uint32_t s_now;
static unsigned s_frames;   /* exchanges                    */
static unsigned s_curves;   /* SWEEP writes that start one  */
static unsigned s_holds;    /* SWEEP writes of LINK_SV_HOLD */

static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return s_now;
}

static bool port_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    (void)ctx;
    ++s_frames;
    s_now += 1u;
    if (req->op == LINK_OP_WRITE && req->page == LINK_PAGE_SERVO
        && req->offset <= LINK_SV_SWEEP
        && req->offset + req->count > LINK_SV_SWEEP) {
        const uint16_t v = req->regs[LINK_SV_SWEEP - req->offset];
        s_holds += v == LINK_SV_HOLD ? 1u : 0u;
        s_curves += v != LINK_SV_HOLD && v != 0u ? 1u : 0u;
    }
    link_msg_t part;
    memset(&part, 0, sizeof(part));
    part.page   = req->page;
    part.offset = req->offset;
    part.op     = LINK_OP_ACK;
    part.count  = req->count;
    return link_host_accept(h, &part, s_now, reply);
}

static bool yes(void *ctx) { (void)ctx; return true; }
static bool no(void *ctx) { (void)ctx; return false; }
static void alert(void *ctx, servo_link_alert_t a) { (void)ctx; (void)a; }
static void disarm(void *ctx, bool up) { (void)ctx; (void)up; }
static uint32_t stops(void *ctx) { (void)ctx; return 0u; }
static void arm(void *ctx, uint32_t ask) { (void)ctx; (void)ask; }

static link_host_t host;
static prog_link_t prog;
static const link_port_t k_port = { port_exchange, port_now, NULL, NULL };
static const servo_link_ctx_t k_ctx = {
    .host = &host, .port = &k_port, .prog = &prog, .armed = yes,
    .stopped = no, .alert = alert, .disarm = disarm, .stop_count = stops,
    .arm_surfaces = arm,
};

/* An ARMED bench at protocol 4.52 with a surface on channel 0. */
static void up(void)
{
    s_now = 1000u;
    link_host_init(&host, s_now);
    prog_link_init(&prog);
    servo_link_init(&k_ctx);
    servo_link_came_up(52u);
    servo_link_binding(0x01u, true);
    s_frames = s_curves = s_holds = 0u;
}

/* A second of the control task's passes, 5ms each. */
static void passes(void)
{
    for (unsigned i = 0u; i < 200u; ++i) {
        s_now += 5u;
        servo_link_service(true);
    }
}

static servo_cmd_t drive(servo_cmd_kind_t kind)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof(c));
    c.kind       = kind;
    c.value_us   = 1700u;
    c.min_us     = 1000u;
    c.max_us     = 2000u;
    c.sweep_kind = 1u;
    c.sweep_mhz  = 500u;
    c.sweep_span = 300u;
    c.start_seq  = 1u;
    return c;
}

TEST_CASE(a_refused_drive_turns_the_sweep_into_a_hold)
{
    up();
    servo_link_apply(drive(SERVO_CMD_SWEEP), true, 0u);
    passes();
    CHECK(s_curves > 5u);           /* said again while it runs */
    CHECK_EQ(s_holds, 0u);
    s_curves = 0u;
    servo_link_hold_sweep();
    servo_link_service(true);       /* the next pass */
    CHECK_EQ(s_holds, 1u);
    passes();
    CHECK_EQ(s_curves, 0u);
    CHECK(s_holds > 5u);            /* and the hold is kept */
    /* The next drive ends it. */
    servo_link_apply(drive(SERVO_CMD_SWEEP), true, 0u);
    CHECK(s_curves > 0u);
}

TEST_CASE(without_a_sweep_nothing_goes_out)
{
    up();
    servo_link_hold_sweep();
    passes();
    CHECK_EQ(s_frames, 0u);
    servo_link_apply(drive(SERVO_CMD_POSITION), true, 0u);
    s_holds = 0u;
    servo_link_hold_sweep();
    passes();
    CHECK_EQ(s_holds, 0u);
    /* A link that went took the sweep: none stands to be held. */
    up();
    servo_link_apply(drive(SERVO_CMD_SWEEP), true, 0u);
    servo_link_lost();
    servo_link_hold_sweep();
    s_holds = s_curves = 0u;
    passes();
    CHECK_EQ(s_holds, 0u);
    CHECK_EQ(s_curves, 0u);
}

int main(void)
{
    RUN(a_refused_drive_turns_the_sweep_into_a_hold);
    RUN(without_a_sweep_nothing_goes_out);
    return test_summary("servo_link_moved");
}
