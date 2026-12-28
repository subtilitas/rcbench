/**
 * @file
 * @brief SERVO NODE > BUS's model (srvn_bus.c): the rows per binding, the
 *        skips of READ ALL 9 (a BEC, its state not known, a throttle, no
 *        switch, no programming port), and the sequence against a model of
 *        the two programmers and the node's ports: one port on at a time,
 *        KST then HITEC D, the ports on at the start switched off first,
 *        the waits at 1999/2000ms (the feed), 999/1000ms (a port's OFF) and
 *        29999/30000ms (a step), LEAVE on the press, every STOP, link loss
 *        and late end with all off, a second port on beside the one read
 *        ending it with all off, SERVO's target put back, and a wrap
 *        of the ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "rcnode.h"
#include "srvn_bus.h"
#include "../../shared/ui/servo_node/srvn_bus_test.h"

/** @brief Board 4's GPIO of S1 to S9. */
static const uint8_t k_gpio[SNB_PORTS] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };

/** @brief The model: the node's view, the snapshot, the programmers. */
static struct {
    srv_view_t v;
    rio_snap_t snap;
    uint32_t now;
    unsigned picked;       /**< SERVO's target's node port */
    bool pick_refused;     /**< every pick refused */
    const char *why;       /**< prog_node_why() */
    bool passing;          /**< that refusal may pass (no snapshot yet) */
    bool settled;          /**< the feed names the port */
    uint8_t poll;          /**< what the step reads */
    bool no_servo[2];      /**< per programmer: no servo answers */
    bool session;          /**< a session is open */
    bool leave_refused;    /**< LEAVE is refused */
    int connects[2];       /**< CONNECTs per programmer */
    int leaves;            /**< LEAVEs taken */
    int aborts;            /**< aborts */
    int ends;              /**< ends of a run per programmer, both counted */
    uint16_t offs;         /**< every OFF's mask, or-ed */
    uint16_t last_off;     /**< the last OFF's mask */
    int target;            /**< SERVO's target put back; -1 none */
    int max_on;            /**< ports on at once, at most */
    bool auto_ok;          /**< the step ends OK at the next poll */
} m;

/** @brief Ports on now. */
static int on_count(void)
{
    int n = 0;
    for (unsigned k = 0; k < SNB_PORTS; ++k) {
        n += (m.v.f.port_on & (1u << k)) != 0u ? 1 : 0;
    }
    return n;
}

static bool io_pick(void *ctx, unsigned k)
{
    (void)ctx;
    if (m.pick_refused) {
        return false;
    }
    m.picked = k;
    return true;
}

static bool io_settled(void *ctx, unsigned fam, unsigned k)
{
    (void)ctx;
    (void)fam;
    return m.settled && k == m.picked;
}

static const char *io_why(void *ctx)
{
    (void)ctx;
    return m.why;
}

static bool io_passing(void *ctx)
{
    (void)ctx;
    return m.passing;
}

static bool io_connect(void *ctx, unsigned fam)
{
    (void)ctx;
    ++m.connects[fam];
    /* The session's supply switches its port on. */
    m.v.f.port_on |= (uint16_t)(1u << (m.picked - 1u));
    m.session = true;
    m.poll = SNB_POLL_BUSY;
    if (on_count() > m.max_on) {
        m.max_on = on_count();
    }
    return true;
}

static uint8_t io_poll(void *ctx, unsigned fam)
{
    (void)ctx;
    if (m.auto_ok && m.poll == SNB_POLL_BUSY) {
        m.poll = m.no_servo[fam] ? SNB_POLL_FAILED : SNB_POLL_OK;
        if (m.no_servo[fam]) {
            m.session = false;   /* the entry gave up: the port is in PWM */
        }
    }
    return m.poll;
}

static bool io_no_servo(void *ctx, unsigned fam)
{
    (void)ctx;
    return m.no_servo[fam];
}

static void io_ident(void *ctx, unsigned fam, char *out, size_t n)
{
    (void)ctx;
    snprintf(out, n, fam == SNB_FAM_KST ? "KST V8" : "HITEC D485HW");
}

static bool io_leave(void *ctx, unsigned fam)
{
    (void)ctx;
    (void)fam;
    if (!m.session || m.leave_refused) {
        return false;
    }
    ++m.leaves;
    m.session = false;
    m.poll = SNB_POLL_BUSY;
    return true;
}

static void io_abort(void *ctx, unsigned fam)
{
    (void)ctx;
    (void)fam;
    ++m.aborts;
    m.session = false;
}

static void io_end(void *ctx, unsigned fam)
{
    (void)ctx;
    (void)fam;
    ++m.ends;
}

static void io_ports_off(void *ctx, uint16_t mask)
{
    (void)ctx;
    m.offs |= mask;
    m.last_off = mask;
}

static void io_target(void *ctx, int target)
{
    (void)ctx;
    m.target = target;
}

static snb_t run;

/** @brief The node SAFE on board 4, every port switched and off, no BEC;
 *         a programming port on S1 to S4's pins, a SERVO PWM slot on S5. */
static void setup(void)
{
    memset(&m, 0, sizeof(m));
    m.now = 50000u;
    m.target = -1;
    m.settled = true;
    m.auto_ok = true;
    srv_view_t *v = &m.v;
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->pw_fresh = true;
    v->f.board = OUTBIND_BOARD_RSN9;
    v->f.fitted = SNB_ALL;
    rio_snap_t *s = &m.snap;
    s->complete = true;
    s->have_out = s->have_cfg = s->have_prog = s->have_id = true;
    s->id[LINK_ID_PROTOCOL_MINOR] = 47u;
    s->prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (unsigned p = 0; p < LINK_PG_PORTS_MAX; ++p) {
        s->prog[LINK_PG_REG(p, LINK_PG_PIN)] = k_gpio[p];
        s->prog[LINK_PG_FUNC(p)] = LINK_PG_FN_SERVO_PWM;
    }
    uint16_t *o = &s->out[0];
    o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = k_gpio[4];
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    s->cfg[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    s->cfg[LINK_CC_MIN_US] = 1000u;
    s->cfg[LINK_CC_MAX_US] = 2000u;
    const snb_io_t io = {
        io_pick, io_settled, io_why, io_passing, io_connect, io_poll, io_no_servo, io_ident,
        io_leave, io_abort, io_end, io_ports_off, io_target, NULL,
    };
    snb_init(&run, &io);
}

/** @brief What the rows read. */
static snb_in_t in_now(void)
{
    snb_in_t in = { &m.v, &m.snap, true, 0u, 0u };
    return in;
}

/** @brief A step at the clock, the node's OFFs taken. */
static void step(void)
{
    m.v.f.port_on &= (uint16_t)~m.last_off;
    m.last_off = 0u;
    const snb_in_t in = in_now();
    snb_step(&run, &in, m.now);
    if (on_count() > m.max_on) {
        m.max_on = on_count();
    }
}

/** @brief Steps of 10ms until the run ends, at most @p ms. */
static void run_for(uint32_t ms)
{
    for (uint32_t t = 0; t < ms && snb_running(&run); t += 10u) {
        m.now += 10u;
        step();
    }
}

/* ------------------------------------------------------------- the rows */

TEST_CASE(a_row_names_what_drives_the_ports_pin)
{
    setup();
    snb_in_t in = in_now();
    snb_row_t r;
    snb_row(&in, 5u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_SERVO_PWM);
    CHECK(!r.throttle);
    CHECK_EQ(r.rate, 50u);
    CHECK_EQ(r.min_us, 1000u);
    CHECK_EQ(r.max_us, 2000u);
    snb_row(&in, 2u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_PROG);
    CHECK(r.prog);
    CHECK_EQ(r.pport, 1u);
    snb_row(&in, 9u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_NONE);
    /* The throttle role and every DShot driver are throttles. */
    m.snap.cfg[LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    snb_row(&in, 5u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_MOTOR_PWM);
    CHECK(r.throttle);
    static const struct { uint16_t drv; uint8_t wire; } k_drv[] = {
        { LINK_DRIVER_PPM, SNB_WIRE_PPM }, { LINK_DRIVER_DSHOT, SNB_WIRE_DSHOT },
        { LINK_DRIVER_DSHOT_BIDIR, SNB_WIRE_DSHOT_BIDIR },
    };
    for (size_t i = 0; i < sizeof(k_drv) / sizeof(k_drv[0]); ++i) {
        m.snap.out[LINK_OS_DRIVER] = k_drv[i].drv;
        snb_row(&in, 5u, &r);
        CHECK_EQ(r.wire, k_drv[i].wire);
        CHECK(r.throttle);
    }
    /* A programming port rendering DShot is a throttle. */
    m.snap.prog[LINK_PG_FUNC(2)] = LINK_PG_FN_DSHOT600;
    snb_row(&in, 3u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_PROG_DSHOT);
    CHECK(r.throttle);
    CHECK_EQ(r.rate, 600u);
    /* Before 4.26 a programming port has no FUNC. */
    m.snap.id[LINK_ID_PROTOCOL_MINOR] = 25u;
    snb_row(&in, 3u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_PROG);
    /* A session names its programmer. */
    in.sess_k = 2u;
    in.sess_wire = SNB_WIRE_KST;
    snb_row(&in, 2u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_KST);
    /* No current snapshot, no board, no port: not known. */
    in.snap_ok = false;
    snb_row(&in, 4u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_UNKNOWN);
    in.snap_ok = true;
    snb_row(&in, 0u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_UNKNOWN);
    snb_row(&in, 10u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_UNKNOWN);
    snb_row(NULL, 1u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_UNKNOWN);
    m.v.f.board = 0u;
    snb_row(&in, 1u, &r);
    CHECK_EQ(r.wire, SNB_WIRE_UNKNOWN);
}

TEST_CASE(read_all_skips_a_bec_a_throttle_no_switch_and_no_port)
{
    setup();
    snb_in_t in = in_now();
    CHECK_EQ(snb_skip(&in, 1u), SNB_RES_NONE);
    m.v.pw.bec = 0x0001u;
    CHECK_EQ(snb_skip(&in, 1u), SNB_RES_SKIP_BEC);
    m.v.pw.bec = 0u;
    m.v.pw_fresh = false;
    CHECK_EQ(snb_skip(&in, 1u), SNB_RES_SKIP_BEC_UNKNOWN);
    m.v.pw_fresh = true;
    m.snap.prog[LINK_PG_FUNC(0)] = LINK_PG_FN_DSHOT300;
    CHECK_EQ(snb_skip(&in, 1u), SNB_RES_SKIP_THROTTLE);
    m.snap.prog[LINK_PG_FUNC(0)] = LINK_PG_FN_SERVO_PWM;
    m.v.f.fitted = (uint16_t)(SNB_ALL & ~1u);
    CHECK_EQ(snb_skip(&in, 1u), SNB_RES_SKIP_NO_SWITCH);
    CHECK_EQ(snb_skip(&in, 5u), SNB_RES_SKIP_NO_PORT);
    CHECK_EQ(snb_skip(&in, 0u), SNB_RES_SKIP_NO_PORT);
    CHECK_EQ(snb_skip(NULL, 1u), SNB_RES_SKIP_NO_PORT);
}

/* --------------------------------------------------------- the sequence */

TEST_CASE(read_all_reads_each_port_with_one_port_on_at_a_time)
{
    setup();
    m.v.pw.bec = 0x0004u;                  /* S3: a BEC */
    m.snap.prog[LINK_PG_FUNC(3)] = LINK_PG_FN_DSHOT600;   /* S4: a throttle */
    m.no_servo[SNB_FAM_KST] = true;        /* no KST servo anywhere */
    CHECK(snb_start(&run, 0, 0u, m.now));
    CHECK(!snb_start(&run, 0, 0u, m.now));   /* runs already */
    run_for(60000u);
    CHECK(!snb_running(&run));
    CHECK_EQ(run.end, SNB_END_DONE);
    CHECK_EQ(run.res[0], SNB_RES_HITEC);
    CHECK_EQ(run.res[1], SNB_RES_HITEC);
    CHECK_EQ(run.res[2], SNB_RES_SKIP_BEC);
    CHECK_EQ(run.res[3], SNB_RES_SKIP_THROTTLE);
    for (unsigned i = 4; i < SNB_PORTS; ++i) {
        CHECK_EQ(run.res[i], SNB_RES_SKIP_NO_PORT);
    }
    CHECK_STR_EQ(run.ident[0], "HITEC D485HW");
    CHECK_EQ(m.connects[SNB_FAM_KST], 2);   /* KST first on S1 and S2 */
    CHECK_EQ(m.connects[SNB_FAM_HITEC], 2);
    CHECK_EQ(m.max_on, 1);
    CHECK_EQ(m.v.f.port_on, 0u);
    CHECK_EQ(m.target, 0);
    unsigned rd = 0u, sk = 0u;
    snb_counts(&run, &rd, &sk);
    CHECK_EQ(rd, 2u);
    CHECK_EQ(sk, 7u);
    snb_counts(NULL, &rd, NULL);
    CHECK_EQ(rd, 0u);
}

TEST_CASE(a_kst_servo_is_read_left_and_its_port_switched_off)
{
    setup();
    m.snap.prog[LINK_PG_REG(1, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    m.snap.prog[LINK_PG_REG(2, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    m.snap.prog[LINK_PG_REG(3, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    CHECK(snb_start(&run, 7, 0u, m.now));
    run_for(60000u);
    CHECK_EQ(run.res[0], SNB_RES_KST);
    CHECK_STR_EQ(run.ident[0], "KST V8");
    CHECK_EQ(m.connects[SNB_FAM_HITEC], 0);
    CHECK_EQ(m.leaves, 1);
    CHECK_EQ(m.offs & 0x0001u, 0x0001u);
    CHECK_EQ(m.target, 7);
    CHECK_EQ(m.ends, 2);
}

TEST_CASE(no_servo_on_kst_or_hitec_is_said)
{
    setup();
    m.no_servo[SNB_FAM_KST] = true;
    m.no_servo[SNB_FAM_HITEC] = true;
    CHECK(snb_start(&run, 0, 0u, m.now));
    run_for(60000u);
    CHECK_EQ(run.res[0], SNB_RES_NO_SERVO);
    CHECK_EQ(run.end, SNB_END_DONE);
}

TEST_CASE(a_connect_that_fails_otherwise_is_left_and_said)
{
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_CONNECT);
    m.poll = SNB_POLL_FAILED;              /* a session open, a read failed */
    m.now += 10u;
    step();
    CHECK_EQ(run.res[0], SNB_RES_FAILED);
    CHECK_EQ(run.st, SNB_ST_LEAVE);
    m.poll = SNB_POLL_OK;
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_OFF);
}

TEST_CASE(ports_on_at_the_start_go_off_first_within_1000ms)
{
    setup();
    m.v.f.port_on = 0x0006u;
    CHECK(snb_start(&run, 0, m.v.f.port_on, m.now));
    CHECK_EQ(m.last_off, 0x0006u);
    m.last_off = 0u;            /* the node holds them on */
    const uint32_t t0 = m.now;
    m.now = t0 + 999u;
    step();
    CHECK(snb_running(&run));
    CHECK_EQ(m.connects[SNB_FAM_KST], 0);
    m.now = t0 + 1000u;
    step();
    CHECK(!snb_running(&run));
    CHECK_EQ(run.end, SNB_END_OFF_LATE);
    CHECK_EQ(m.offs, SNB_ALL);
    /* Taken in time, the first CONNECT follows them off. */
    setup();
    m.v.f.port_on = 0x0006u;
    CHECK(snb_start(&run, 0, m.v.f.port_on, m.now));
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    CHECK_EQ(m.v.f.port_on, 0u);
}

TEST_CASE(a_port_not_off_in_1000ms_ends_with_all_off)
{
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();                                /* S1's turn */
    m.now += 10u;
    step();                                /* CONNECT */
    m.poll = SNB_POLL_OK;
    m.now += 10u;
    step();                                /* read: LEAVE */
    m.poll = SNB_POLL_OK;
    m.now += 10u;
    step();                                /* left: S1 OFF */
    CHECK_EQ(run.st, SNB_ST_OFF);
    m.last_off = 0u;                       /* the node holds S1 on */
    m.v.f.port_on = 0x0001u;
    const uint32_t t0 = m.now;
    m.now = t0 + 999u;
    m.last_off = 0u;
    {
        const snb_in_t in = in_now();
        snb_step(&run, &in, m.now);
    }
    CHECK(snb_running(&run));
    m.now = t0 + 1000u;
    {
        const snb_in_t in = in_now();
        snb_step(&run, &in, m.now);
    }
    CHECK(!snb_running(&run));
    CHECK_EQ(run.end, SNB_END_OFF_LATE);
    CHECK_EQ(run.end_k, 1u);
    CHECK_EQ(m.last_off, SNB_ALL);
}

TEST_CASE(the_feed_names_the_port_within_2000ms_or_not_ready)
{
    setup();
    m.settled = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    const uint32_t t0 = m.now;
    m.now = t0 + 1999u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    CHECK_EQ(m.connects[SNB_FAM_KST], 0);
    m.now = t0 + 2000u;
    step();
    CHECK_EQ(run.res[0], SNB_RES_NOT_READY);
    CHECK_EQ(run.st, SNB_ST_OFF);
}

TEST_CASE(a_refused_connect_or_pick_is_said_and_the_next_port_follows)
{
    setup();
    m.why = "NODE S1: THE SERVO NODE IS NOT SAFE";
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    CHECK_EQ(run.res[0], SNB_RES_REFUSED);
    CHECK_STR_EQ(run.why, "NODE S1: THE SERVO NODE IS NOT SAFE");
    CHECK_EQ(m.connects[SNB_FAM_KST], 0);
    setup();
    m.pick_refused = true;
    CHECK(snb_start(&run, 0, 0u, m.now));
    run_for(1000u);
    CHECK_EQ(run.end, SNB_END_DONE);
    CHECK_EQ(run.res[0], SNB_RES_REFUSED);
    CHECK_EQ(run.res[3], SNB_RES_REFUSED);
    CHECK_EQ(run.res[4], SNB_RES_SKIP_NO_PORT);
}

TEST_CASE(a_step_without_end_in_30000ms_ends_with_all_off)
{
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_CONNECT);
    const uint32_t t0 = run.t0;
    m.now = t0 + 29999u;
    step();
    CHECK(snb_running(&run));
    m.now = t0 + 30000u;
    step();
    CHECK(!snb_running(&run));
    CHECK_EQ(run.end, SNB_END_STEP_LATE);
    CHECK_EQ(m.aborts, 1);
    CHECK_EQ(m.offs, SNB_ALL);
    CHECK_EQ(run.res[0], SNB_RES_CUT);
    /* The same for a LEAVE that does not end. */
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    m.poll = SNB_POLL_OK;
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_LEAVE);
    m.poll = SNB_POLL_BUSY;
    const uint32_t t1 = m.now;
    m.now = t1 + 29999u;
    step();
    CHECK(snb_running(&run));
    m.now = t1 + 30000u;
    step();
    CHECK_EQ(run.end, SNB_END_STEP_LATE);
}

TEST_CASE(leave_on_the_press_ends_the_sequence_and_the_port_goes_off)
{
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 3, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_CONNECT);
    m.v.f.port_on = 0x0001u;
    /* During CONNECT the session is left (it is open), S1 switched off. */
    snb_leave(&run, SNB_END_LEFT);
    CHECK(!snb_running(&run));
    CHECK_EQ(run.end, SNB_END_LEFT);
    CHECK_EQ(run.end_k, 1u);
    CHECK_EQ(m.leaves, 1);
    CHECK_EQ(m.aborts, 0);
    CHECK_EQ(m.last_off, 0x0001u);
    CHECK_EQ(m.target, 3);
    CHECK_EQ(run.res[0], SNB_RES_CUT);
    /* An entry not open to leave is aborted. */
    setup();
    m.auto_ok = false;
    m.leave_refused = true;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    snb_leave(&run, SNB_END_SCREEN);
    CHECK_EQ(m.aborts, 1);
    CHECK_EQ(run.end, SNB_END_SCREEN);
    /* A LEAVE on its way goes on; nothing more is sent. */
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    m.poll = SNB_POLL_OK;
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_LEAVE);
    snb_leave(&run, SNB_END_LEFT);
    CHECK_EQ(m.leaves, 1);
    CHECK_EQ(m.aborts, 0);
    /* Before the first port's turn nothing is switched. */
    setup();
    m.v.f.port_on = 0x0002u;
    CHECK(snb_start(&run, 0, 0x0002u, m.now));
    m.last_off = 0u;
    snb_leave(&run, SNB_END_LEFT);
    CHECK_EQ(m.last_off, 0u);
    snb_leave(&run, SNB_END_LEFT);         /* idle: nothing */
    snb_leave(NULL, SNB_END_LEFT);
    CHECK(!snb_running(NULL));
}

TEST_CASE(a_stop_or_the_links_end_aborts_with_all_off)
{
    for (int c = 0; c < 4; ++c) {
        setup();
        m.auto_ok = false;
        m.v.stops = 0xFFFFFFFFu;           /* errors before the start */
        step();
        CHECK(snb_start(&run, 0, 0u, m.now));
        m.now += 10u;
        step();
        m.now += 10u;
        step();
        CHECK_EQ(run.st, SNB_ST_CONNECT);
        if (c == 0) {
            m.v.stopped = true;            /* the panel's STOP */
        } else if (c == 3) {
            ++m.v.stops;                   /* an error, no STOP latched */
        } else if (c == 1) {
            m.v.fresh = false;             /* the node's frame 500ms old */
        } else {
            m.v.link = (uint8_t)SRV_LINK_NONE;
        }
        m.now += 10u;
        step();
        CHECK(!snb_running(&run));
        CHECK_EQ(run.end, c == 0 || c == 3 ? SNB_END_STOP : SNB_END_LINK);
        CHECK_EQ(m.aborts, 1);
        CHECK_EQ(m.last_off, SNB_ALL);
        CHECK_EQ(run.res[0], SNB_RES_CUT);
    }
    setup();
    CHECK(snb_start(&run, 0, 0u, m.now));
    snb_step(&run, NULL, m.now);
    CHECK_EQ(run.end, SNB_END_LINK);
}

TEST_CASE(the_waits_hold_across_a_wrap_of_the_clock)
{
    setup();
    m.settled = false;
    m.now = 0xFFFFFFF0u;
    CHECK(snb_start(&run, 0, 0u, m.now));
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    const uint32_t t0 = m.now;
    m.now = t0 + 1999u;                    /* past the wrap */
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    m.now = t0 + 2000u;
    step();
    CHECK_EQ(run.res[0], SNB_RES_NOT_READY);
}

TEST_CASE(null_arguments_do_nothing)
{
    snb_init(NULL, NULL);
    CHECK(!snb_start(NULL, 0, 0u, 0u));
    snb_step(NULL, NULL, 0u);
    snb_t s;
    snb_init(&s, NULL);
    CHECK(!snb_running(&s));
    CHECK_EQ(s.end, SNB_END_NONE);
}

TEST_CASE(a_second_port_on_beside_the_one_read_ends_with_all_off)
{
    setup();
    m.auto_ok = false;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_CONNECT);
    m.v.f.port_on |= 0x0001u;              /* its own port: fine */
    m.now += 10u;
    step();
    CHECK(snb_running(&run));
    m.v.f.port_on |= 0x0100u;              /* S9 switched on beside it */
    m.now += 10u;
    step();
    CHECK(!snb_running(&run));
    CHECK_EQ(run.end, SNB_END_SECOND);
    CHECK_EQ(m.aborts, 1);
    CHECK_EQ(m.offs & SNB_ALL, SNB_ALL);
}

TEST_CASE(a_snapshot_not_yet_renewed_is_waited_out_up_to_3500ms)
{
    /* After a session of 3000ms the snapshot is stale: the next port's
     * refusal passes once a pass renews it, within the wait. */
    setup();
    m.auto_ok = false;
    m.why = "NODE S1: THE NODE'S IOMCU IS NOT READ YET";
    m.passing = true;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    const uint32_t t0 = run.t0;
    m.now = t0 + 3000u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    CHECK_EQ(run.res[0], SNB_RES_NONE);
    m.why = NULL;                          /* renewed */
    m.passing = false;
    m.now += 10u;
    step();
    CHECK_EQ(run.st, SNB_ST_CONNECT);
    CHECK_EQ(m.connects[SNB_FAM_KST], 1);
    /* Never renewed: refused at 3500ms, not at 3499ms. */
    setup();
    m.why = "NODE S1: THE NODE'S IOMCU IS NOT READ YET";
    m.passing = true;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    const uint32_t t1 = run.t0;
    m.now = t1 + SNB_SNAP_MS - 1u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    CHECK_EQ(run.res[0], SNB_RES_NONE);
    m.now = t1 + SNB_SNAP_MS;
    step();
    CHECK_EQ(run.res[0], SNB_RES_REFUSED);
    CHECK_STR_EQ(run.why, "NODE S1: THE NODE'S IOMCU IS NOT READ YET");
    CHECK_EQ(m.connects[SNB_FAM_KST], 0);
    /* The switch from KST to HITEC D starts the wait again. */
    setup();
    m.no_servo[SNB_FAM_KST] = true;
    CHECK(snb_start(&run, 0, 0u, m.now));
    m.now += 10u;
    step();
    m.now += 10u;
    step();                                /* KST CONNECT */
    m.now += 10u;
    step();                                /* KST: no servo */
    CHECK_EQ(run.fam, SNB_FAM_HITEC);
    m.why = "NODE S1: THE NODE'S IOMCU IS NOT READ YET";
    m.passing = true;
    const uint32_t t2 = run.t0;
    m.now = t2 + SNB_SNAP_MS - 1u;
    step();
    CHECK_EQ(run.st, SNB_ST_SETTLE);
    m.why = NULL;
    m.passing = false;
    m.now += 1u;
    step();
    CHECK_EQ(m.connects[SNB_FAM_HITEC], 1);
}

/* An OFF pressed on the node ends READ ALL 9 as one on SERVO NODE does, at
 * each 10ms of a port: its port off, no CONNECT after it. */
TEST_CASE(an_off_pressed_on_the_node_ends_the_sequence)
{
    for (uint32_t at = 0u; at < 600u; at += 10u) {
        setup();
        m.v.node_offs = 7u;         /* counted before the start */
        step();
        CHECK(snb_start(&run, 0, 0u, m.now));
        run_for(at);
        if (!snb_running(&run)) {
            break;
        }
        ++m.v.node_offs;
        m.offs = 0u;
        step();
        CHECK(!snb_running(&run));
        CHECK_EQ(run.end, SNB_END_LEFT);
        /* The port under way; before the first the start's own OFFs went. */
        CHECK_EQ(m.offs, run.end_k == 0u ? 0u : 1u << (run.end_k - 1u));
        step();
        CHECK_EQ(on_count(), 0);
    }
}

int main(void)
{
    RUN(an_off_pressed_on_the_node_ends_the_sequence);
    RUN(a_row_names_what_drives_the_ports_pin);
    RUN(read_all_skips_a_bec_a_throttle_no_switch_and_no_port);
    RUN(read_all_reads_each_port_with_one_port_on_at_a_time);
    RUN(a_kst_servo_is_read_left_and_its_port_switched_off);
    RUN(no_servo_on_kst_or_hitec_is_said);
    RUN(a_connect_that_fails_otherwise_is_left_and_said);
    RUN(ports_on_at_the_start_go_off_first_within_1000ms);
    RUN(a_port_not_off_in_1000ms_ends_with_all_off);
    RUN(the_feed_names_the_port_within_2000ms_or_not_ready);
    RUN(a_refused_connect_or_pick_is_said_and_the_next_port_follows);
    RUN(a_step_without_end_in_30000ms_ends_with_all_off);
    RUN(leave_on_the_press_ends_the_sequence_and_the_port_goes_off);
    RUN(a_stop_or_the_links_end_aborts_with_all_off);
    RUN(the_waits_hold_across_a_wrap_of_the_clock);
    RUN(null_arguments_do_nothing);
    RUN(a_second_port_on_beside_the_one_read_ends_with_all_off);
    RUN(a_snapshot_not_yet_renewed_is_waited_out_up_to_3500ms);
    return test_summary("srvn_bus");
}
