/**
 * @file
 * @brief The receiver pass-through's ARM on the link (servo_link.c,
 *         servo_cmd_t.bank): for the standard outputs whatever the SERVO target
 *         is, with the profile's rate and endpoints in the order that never
 *         lets a fast rate carry wide pulses.
 *
 * Cases:
 * - a_bank_arm_configures_the_bank_and_not_the_programming_port_target
 * - no_bank_command_reaches_a_programming_ports_registers
 * - a_bank_arm_centers_every_surface_before_it_arms_and_refuses_to_arm_without
 * - every_failure_of_a_bank_arm_publishes_a_stamped_refusal
 * - a_bank_arm_lowers_the_rate_before_the_endpoints_grow_and_raises_it_after
 * - a_release_is_asked_only_by_a_disarm_or_release_that_is_not_a_banks
 * - a_context_with_an_arm_bank_hook_is_armed_through_it
 * - a_context_without_a_refusal_hook_refuses_without_publishing
 * - a_bank_command_that_is_not_an_arm_or_a_disarm_writes_nothing
 * - an_arm_on_a_binding_not_known_is_refused_for_the_link
 * - an_arm_without_a_named_range_centers_the_bank_and_writes_no_endpoints
 * - a_rate_the_page_does_not_take_refuses_the_arm_unless_it_is_the_one_in_force
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_can.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_servo.h"
#include "link_port.h"
#include "outputs.h"
#include "prog_link.h"
#include "servo_link.h"

/* ------------------------------------------------------------ the far end */

#define LOG_MAX 64u

typedef struct {
    uint8_t  page;
    uint8_t  offset;
    uint8_t  count;
    uint16_t regs[LINK_CAN_REGS_PER_FRAME];
} frame_t;

static struct {
    frame_t  log[LOG_MAX];
    unsigned n;
    uint32_t exchange_ms;   /* the clock an exchange takes                 */
    bool     quiet;         /* nothing answers                             */
    bool     quiet_rate;    /* nothing answers a FRAME_HZ write            */
    bool     quiet_channels;/* nothing answers a CHANNELS write            */
    bool     nack_rate;     /* a FRAME_HZ write of a rate is refused       */
    bool     nack_channels; /* a CHANNELS write is refused                 */
    bool     nack_cfg;      /* a CHAN_CFG write is refused                 */
    bool     nack_resume;   /* a SWEEP write of LINK_SV_RESUME is refused  */
    /* Called after the frame numbered @p n (from 1) is logged. */
    void (*after)(unsigned n);
} bus;

static uint32_t s_now;

static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return s_now;
}

static bool is_rate(const link_msg_t *req)
{
    return req->page == LINK_PAGE_SERVO && req->offset == LINK_SV_FRAME_HZ;
}

static bool port_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    (void)ctx;
    frame_t *f = &bus.log[bus.n < LOG_MAX ? bus.n : LOG_MAX - 1u];
    memset(f, 0, sizeof(*f));
    f->page   = req->page;
    f->offset = req->offset;
    f->count  = req->count;
    memcpy(f->regs, req->regs,
           (size_t)(req->count < LINK_CAN_REGS_PER_FRAME
                        ? req->count : LINK_CAN_REGS_PER_FRAME)
               * sizeof(req->regs[0]));
    ++bus.n;
    s_now += bus.exchange_ms;
    if (bus.after != NULL) {
        bus.after(bus.n);
    }
    if (bus.quiet || (bus.quiet_rate && is_rate(req))
        || (bus.quiet_channels && req->page == LINK_PAGE_CHANNELS)) {
        link_host_abandon(h);
        return false;
    }
    link_msg_t part;
    memset(&part, 0, sizeof(part));
    part.page   = req->page;
    part.offset = req->offset;
    const bool refuse =
        (bus.nack_rate && is_rate(req) && req->regs[0] != 0u)
        || (bus.nack_channels && req->page == LINK_PAGE_CHANNELS)
        || (bus.nack_cfg && req->page == LINK_PAGE_CHAN_CFG)
        || (bus.nack_resume && req->page == LINK_PAGE_SERVO
            && req->offset == LINK_SV_SWEEP && req->count == 1u
            && req->regs[0] == LINK_SV_RESUME);
    if (refuse) {
        part.op      = LINK_OP_NACK;
        part.count   = 1u;
        part.regs[0] = 1u;
    } else {
        part.op    = LINK_OP_ACK;
        part.count = req->count;
        memcpy(part.regs, req->regs,
               (size_t)req->count * sizeof(req->regs[0]));
    }
    return link_host_accept(h, &part, s_now, reply);
}

/* Frames to @p page at @p offset since the log was cleared. */
static unsigned frames_to(uint8_t page, uint8_t offset)
{
    unsigned k = 0u;
    for (unsigned i = 0; i < bus.n && i < LOG_MAX; ++i) {
        if (bus.log[i].page == page && bus.log[i].offset == offset) {
            ++k;
        }
    }
    return k;
}


static const frame_t *last_to(uint8_t page)
{
    const frame_t *found = NULL;
    for (unsigned i = 0; i < bus.n && i < LOG_MAX; ++i) {
        if (bus.log[i].page == page) {
            found = &bus.log[i];
        }
    }
    return found;
}

static void clear_log(void)
{
    bus.n = 0u;
}

/* -------------------------------------------------------------- the panel */

static struct {
    bool     armed;
    bool     stopped;
    uint32_t stops;
    unsigned alerts;
    servo_link_alert_t alert;
    unsigned disarms;
    bool     disarm_link;
    unsigned arms;
    unsigned refusals;
    uint32_t refused_ask;
    servo_link_refuse_t refused_why;
} panel;

static bool fake_armed(void *ctx)
{
    (void)ctx;
    return panel.armed;
}

static bool fake_stopped(void *ctx)
{
    (void)ctx;
    return panel.stopped;
}

static void fake_alert(void *ctx, servo_link_alert_t a)
{
    (void)ctx;
    ++panel.alerts;
    panel.alert = a;
}

static void fake_disarm(void *ctx, bool link_up)
{
    (void)ctx;
    ++panel.disarms;
    panel.disarm_link = link_up;
}

static uint32_t fake_stop_count(void *ctx)
{
    (void)ctx;
    return panel.stops;
}

static void fake_arm_surfaces(void *ctx, uint32_t ask)
{
    (void)ctx;
    (void)ask;
    ++panel.arms;
}

static void fake_refuse_arm(void *ctx, uint32_t ask, servo_link_refuse_t why)
{
    (void)ctx;
    ++panel.refusals;
    panel.refused_ask = ask;
    panel.refused_why = why;
}

static link_host_t host;
static prog_link_t prog;
static const link_port_t k_port = { port_exchange, port_now, NULL, NULL };
static const servo_link_ctx_t k_ctx = {
    .host         = &host,
    .port         = &k_port,
    .prog         = &prog,
    .ctx          = NULL,
    .armed        = fake_armed,
    .stopped      = fake_stopped,
    .alert        = fake_alert,
    .disarm       = fake_disarm,
    .stop_count   = fake_stop_count,
    .arm_surfaces = fake_arm_surfaces,
    .refuse_arm   = fake_refuse_arm,
};

/* A fresh module and far end at @p now; no link-up yet. */
static void reset_at(uint32_t now)
{
    memset(&bus, 0, sizeof(bus));
    memset(&panel, 0, sizeof(panel));
    s_now = now;
    link_host_init(&host, s_now);
    prog_link_init(&prog);
    servo_link_init(&k_ctx);
}

/* Up at protocol minor @p minor, surfaces on @p channels, log cleared. */
static void up(uint16_t minor, uint8_t channels)
{
    reset_at(1000u);
    servo_link_came_up(minor);
    servo_link_binding(channels, true);
    clear_log();
}

static servo_cmd_t pos(uint16_t us)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof(c));
    c.kind     = SERVO_CMD_POSITION;
    c.value_us = us;
    c.min_us   = 1000u;
    c.max_us   = 2000u;
    return c;
}

static servo_cmd_t bare(servo_cmd_kind_t kind)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof(c));
    c.kind = kind;
    return c;
}


static void prog_page(uint16_t t, bool bound)
{
    uint16_t page[LINK_PG_REGS];
    memset(page, 0, sizeof(page));
    page[LINK_PG_COUNT]  = 4u;
    page[LINK_PG_FLAGS]  = bound ? LINK_PG_F_BOUND(0u) : LINK_PG_F_REFUSED(0u);
    page[LINK_PG_TARGET] = t;
    for (unsigned n = 0; n < LINK_PG_PORTS_MAX; ++n) {
        page[LINK_PG_REG(n, LINK_PG_PIN)] =
            (n == 0u) ? (uint16_t)13u : (uint16_t)LINK_PG_PIN_NONE;
        page[LINK_PG_FUNC(n)] = (uint16_t)((n == 0u) ? 0u : 1u);
    }
    prog_link_read(&prog, page, s_now);
}

/* The receiver pass-through's ARM is for the standard outputs, whatever the
 * SERVO target: a programming port as the target gets nothing. */
TEST_CASE(a_bank_arm_configures_the_bank_and_not_the_programming_port_target)
{
    up(LINK_MINOR_PROG_FUNC, 0x03u);
    prog_link_came_up(&prog, LINK_MINOR_PROG_FUNC);
    prog_page(0u, true);
    prog_link_want(&prog, 1u, true);
    servo_link_prog_service();
    CHECK_EQ(prog_link_target(&prog), 1u);
    clear_log();
    servo_cmd_t c = bare(SERVO_CMD_ARM);
    c.bank = true;
    c.min_us = 660u;
    c.max_us = 860u;
    servo_link_apply(c, true, 0u);
    const frame_t *cfg = last_to(LINK_PAGE_CHAN_CFG);
    CHECK(cfg != NULL && cfg->regs[LINK_CC_MIN_US] == 660u
          && cfg->regs[LINK_CC_MAX_US] == 860u);
    CHECK_EQ(frames_to(LINK_PAGE_CHAN_CFG, LINK_CC_STRIDE), 1u);  /* 2 surfaces */
    CHECK(last_to(LINK_PAGE_PROG) == NULL);
    servo_link_apply(c, true, 1u);              /* a stop since: no arm */
    CHECK_EQ(panel.arms, 1u);
}

/* Frames written to the programming ports' page since the log was cleared. */
static unsigned prog_frames(void)
{
    unsigned k = 0u;

    for (unsigned i = 0; i < bus.n && i < LOG_MAX; ++i) {
        k += bus.log[i].page == LINK_PAGE_PROG;
    }
    return k;
}

/* What the panel does with a command of the RECEIVER screen: the release the
 * SERVO target owes is asked only for a command that is not a bank's
 * (send_cmd()), the disarm is served (disarm_here() lets go of the position
 * the SERVO screen held, which is none), and the link is serviced as
 * service_disarm() does. */
static void panel_takes(servo_cmd_t c, uint32_t stops)
{
    if (servo_cmd_asks_release(&c)) {
        servo_link_ask_release();
    }
    if (servo_link_take_release()) {
        servo_link_service(true);
    }
    if (c.kind == SERVO_CMD_DISARM) {
        servo_link_let_go();
        servo_link_service(true);
    }
    servo_link_apply(c, true, stops);
    servo_link_service(true);
}

/* A bank command is for the standard outputs whatever the SERVO target: with a
 * programming port as the target, no ARM, DISARM, refusal or timeout of it
 * writes to that port, and the release the target owes is not asked. */
TEST_CASE(no_bank_command_reaches_a_programming_ports_registers)
{
    servo_cmd_t arm = bare(SERVO_CMD_ARM);
    servo_cmd_t disarm = bare(SERVO_CMD_DISARM);

    arm.bank = true;
    arm.ask = 5u;
    arm.min_us = 1000u;
    arm.max_us = 2000u;
    arm.frame_hz = 50u;
    disarm.bank = true;
    up(LINK_MINOR_PROG_FUNC, 0x03u);
    prog_link_came_up(&prog, LINK_MINOR_PROG_FUNC);
    prog_page(0u, true);
    prog_link_want(&prog, 1u, true);
    servo_link_prog_service();
    CHECK_EQ(prog_link_target(&prog), 1u);
    CHECK(!servo_cmd_asks_release(&arm));
    CHECK(!servo_cmd_asks_release(&disarm));
    servo_cmd_t plain = bare(SERVO_CMD_DISARM);
    CHECK(servo_cmd_asks_release(&plain));
    clear_log();
    panel_takes(arm, 0u);                       /* ARM */
    CHECK_EQ(panel.arms, 1u);
    panel_takes(disarm, 0u);                    /* DISARM, OFF and leave */
    panel_takes(disarm, 0u);                    /* and again */
    bus.nack_channels = true;                   /* a refusal */
    panel_takes(arm, 0u);
    bus.nack_channels = false;
    bus.quiet = true;                           /* no answer: the timeout */
    panel_takes(arm, 0u);
    panel_takes(disarm, 0u);
    bus.quiet = false;
    panel_takes(arm, 1u);                       /* a stop since */
    CHECK_EQ(prog_frames(), 0u);
    CHECK_EQ(frames_to(LINK_PAGE_SERVO, LINK_SV_FRAME_HZ), 0u);
    /* The only writes to the bank's channels are the ARM's centering. */
    for (unsigned i = 0; i < bus.n && i < LOG_MAX; ++i) {
        if (bus.log[i].page == LINK_PAGE_CHANNELS) {
            CHECK_EQ(bus.log[i].regs[0], (unsigned)(LINK_CH_SPAN / 2u));
        }
    }
}

/* The surfaces the map leaves alone may still hold a command from before a
 * panel restart: the ARM centers every surface of the bank, under the range
 * it wrote, before it arms, and a centering that is refused or unanswered
 * arms nothing. */
TEST_CASE(a_bank_arm_centers_every_surface_before_it_arms_and_refuses_to_arm_without)
{
    up(1u, 0x03u);
    servo_cmd_t held = pos(900u);               /* what the far end holds */
    servo_link_apply(held, true, 0u);
    clear_log();
    servo_cmd_t c = bare(SERVO_CMD_ARM);
    c.bank = true;
    c.min_us = 1000u;
    c.max_us = 2000u;
    servo_link_apply(c, true, 0u);
    const frame_t *ch = last_to(LINK_PAGE_CHANNELS);
    CHECK(ch != NULL);
    if (ch != NULL) {
        CHECK_EQ(ch->count, 2u);
        CHECK_EQ(ch->regs[0], (unsigned)(LINK_CH_SPAN / 2u));
        CHECK_EQ(ch->regs[1], (unsigned)(LINK_CH_SPAN / 2u));
    }
    CHECK_EQ(panel.arms, 1u);
    /* The centering write is refused: nothing arms. */
    clear_log();
    bus.nack_channels = true;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(panel.arms, 1u);
    /* And unanswered. */
    bus.nack_channels = false;
    bus.quiet_channels = true;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(panel.arms, 1u);
    bus.quiet_channels = false;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(panel.arms, 2u);
}


/* Every way the preparation of a bank ARM ends without arming publishes the
 * ARM's stamp as refused, with its reason, so the screen's ownership ends. */
TEST_CASE(every_failure_of_a_bank_arm_publishes_a_stamped_refusal)
{
    servo_cmd_t c = bare(SERVO_CMD_ARM);

    c.bank = true;
    c.ask = 77u;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.frame_hz = 50u;
    /* No link. */
    up(1u, 0x03u);
    servo_link_apply(c, false, 0u);
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ(panel.refused_ask, 77u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_LINK);
    /* The range is refused. */
    up(1u, 0x03u);
    bus.nack_cfg = true;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_CONFIG);
    /* The centering is refused. */
    up(1u, 0x03u);
    bus.nack_channels = true;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_CENTER);
    CHECK_EQ(panel.refused_ask, 77u);
    /* The rate is unanswered. */
    up(1u, 0x03u);
    bus.quiet_rate = true;
    c.frame_hz = 560u;                          /* a rate going up follows */
    servo_link_apply(c, true, 0u);
    c.frame_hz = 50u;
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_RATE);
    /* A stop came while it was prepared. */
    up(1u, 0x03u);
    servo_link_apply(c, true, 1u);
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_STOP);
    CHECK_EQ(panel.arms, 0u);
    /* A DISARM publishes none, and nor does an ARM that arms. */
    up(1u, 0x03u);
    servo_link_apply(c, true, 0u);
    CHECK_EQ(panel.refusals, 0u);
    CHECK_EQ(panel.arms, 1u);
}

TEST_CASE(a_bank_arm_lowers_the_rate_before_the_endpoints_grow_and_raises_it_after)
{
    up(1u, 0x03u);
    /* A narrow profile at 560Hz in force. */
    servo_cmd_t p = pos(760u);
    p.min_us = 660u;
    p.max_us = 860u;
    p.frame_hz = 560u;
    servo_link_apply(p, true, 0u);
    clear_log();
    /* STANDARD at 50Hz: the rate first, then 1000 to 2000us. */
    servo_cmd_t c = bare(SERVO_CMD_ARM);
    c.bank = true;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.frame_hz = 50u;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(frames_to(LINK_PAGE_SERVO, LINK_SV_FRAME_HZ), 1u);
    CHECK_EQ(frames_to(LINK_PAGE_CHAN_CFG, 0u), 1u);
    CHECK_EQ(bus.log[0].page, LINK_PAGE_SERVO);          /* the rate leads */
    CHECK_EQ(bus.log[0].regs[0], 50u);
    CHECK_EQ(bus.log[1].page, LINK_PAGE_CHAN_CFG);
    CHECK_EQ(bus.log[1].regs[LINK_CC_MAX_US], 2000u);
    CHECK_EQ(panel.arms, 1u);
    /* And back to the narrow profile at 560Hz: the endpoints, then the rate. */
    clear_log();
    c.min_us = 660u;
    c.max_us = 860u;
    c.frame_hz = 560u;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(bus.log[0].page, LINK_PAGE_CHAN_CFG);       /* the rate follows */
    CHECK_EQ(bus.log[bus.n - 1u].page, LINK_PAGE_SERVO);
    CHECK_EQ(bus.log[bus.n - 1u].regs[0], 560u);
    CHECK_EQ(panel.arms, 2u);
}

static unsigned g_bank_arms;
static uint32_t g_bank_ask;

static void fake_arm_bank(void *ctx, uint32_t ask)
{
    (void)ctx;
    ++g_bank_arms;
    g_bank_ask = ask;
}

static servo_cmd_t bank_arm(uint32_t ask)
{
    servo_cmd_t c = bare(SERVO_CMD_ARM);

    c.bank = true;
    c.ask = ask;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.frame_hz = 50u;
    return c;
}

TEST_CASE(a_release_is_asked_only_by_a_disarm_or_release_that_is_not_a_banks)
{
    servo_cmd_t c = bare(SERVO_CMD_RELEASE);

    CHECK(!servo_cmd_asks_release(NULL));
    CHECK(servo_cmd_asks_release(&c));
    c = bare(SERVO_CMD_DISARM);
    CHECK(servo_cmd_asks_release(&c));
    c.bank = true;
    CHECK(!servo_cmd_asks_release(&c));
    c = bare(SERVO_CMD_RELEASE);
    c.bank = true;
    CHECK(!servo_cmd_asks_release(&c));
    c = pos(1500u);
    CHECK(!servo_cmd_asks_release(&c));
}

TEST_CASE(a_context_with_an_arm_bank_hook_is_armed_through_it)
{
    servo_link_ctx_t ctx = k_ctx;

    ctx.arm_bank = fake_arm_bank;
    up(1u, 0x03u);
    servo_link_init(&ctx);
    servo_link_came_up(1u);
    servo_link_binding(0x03u, true);
    g_bank_arms = 0u;
    servo_link_apply(bank_arm(41u), true, 0u);
    CHECK_EQ(g_bank_arms, 1u);
    CHECK_EQ(g_bank_ask, 41u);
    CHECK_EQ(panel.arms, 0u);                   /* not the surfaces' hook */
    servo_link_apply(bank_arm(42u), true, 1u);  /* a stop since: no arm */
    CHECK_EQ(g_bank_arms, 1u);
    CHECK_EQ(panel.refusals, 1u);
}

TEST_CASE(a_context_without_a_refusal_hook_refuses_without_publishing)
{
    servo_link_ctx_t ctx = k_ctx;

    ctx.refuse_arm = NULL;
    up(1u, 0x03u);
    servo_link_init(&ctx);
    servo_link_came_up(1u);
    servo_link_binding(0x03u, true);
    servo_link_apply(bank_arm(5u), false, 0u);  /* no link */
    bus.nack_channels = true;
    servo_link_apply(bank_arm(6u), true, 0u);   /* the centering refused */
    CHECK_EQ(panel.arms, 0u);
    CHECK_EQ(panel.refusals, 0u);
    bus.nack_channels = false;
    servo_link_apply(bank_arm(7u), true, 0u);
    CHECK_EQ(panel.arms, 1u);
}

TEST_CASE(a_bank_command_that_is_not_an_arm_or_a_disarm_writes_nothing)
{
    servo_cmd_t c = pos(1500u);

    up(1u, 0x03u);
    c.bank = true;
    c.ask = 3u;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(bus.n, 0u);
    CHECK_EQ(panel.arms, 0u);
    CHECK_EQ(panel.refusals, 0u);
}

TEST_CASE(an_arm_on_a_binding_not_known_is_refused_for_the_link)
{
    up(1u, 0x03u);
    servo_link_binding(0x03u, false);           /* the far end's table is unread */
    servo_link_apply(bank_arm(21u), true, 0u);
    CHECK_EQ(panel.arms, 0u);
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_LINK);
    CHECK_EQ(panel.refused_ask, 21u);
    CHECK_EQ(bus.n, 0u);
}

TEST_CASE(an_arm_without_a_named_range_centers_the_bank_and_writes_no_endpoints)
{
    servo_cmd_t c = bank_arm(22u);

    up(1u, 0x03u);
    c.min_us = 0u;
    c.max_us = 0u;
    servo_link_apply(c, true, 0u);
    CHECK_EQ(frames_to(LINK_PAGE_CHAN_CFG, LINK_CC_MIN_US), 0u);
    CHECK(last_to(LINK_PAGE_CHAN_CFG) == NULL);
    CHECK(last_to(LINK_PAGE_CHANNELS) != NULL);
    CHECK_EQ(panel.arms, 1u);
}

TEST_CASE(a_rate_the_page_does_not_take_refuses_the_arm_unless_it_is_the_one_in_force)
{
    servo_cmd_t p = pos(760u);

    /* 560Hz in force, 50Hz asked and refused: the pins keep the faster rate
     * under the wide pulses to come, so nothing arms. */
    up(1u, 0x03u);
    p.frame_hz = 560u;
    servo_link_apply(p, true, 0u);
    bus.nack_rate = true;
    servo_link_apply(bank_arm(8u), true, 0u);
    CHECK_EQ(panel.arms, 0u);
    CHECK_EQ(panel.refusals, 1u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_RATE);
    CHECK_EQ(panel.refused_ask, 8u);
    /* The rate in force is not known: the same. */
    reset_at(1000u);
    bus.quiet_rate = true;
    servo_link_came_up(1u);
    servo_link_binding(0x03u, true);
    CHECK_EQ(servo_link_hz_sent(), (unsigned)SERVO_HZ_UNKNOWN);
    clear_log();
    servo_link_apply(bank_arm(9u), true, 0u);
    CHECK_EQ(panel.arms, 0u);
    CHECK_EQ((int)panel.refused_why, (int)SERVO_LINK_REFUSE_RATE);
    CHECK_EQ(panel.refused_ask, 9u);
    /* The rate asked is the one in force and the write is lost: it stands. */
    up(1u, 0x03u);
    CHECK_EQ(servo_link_hz_sent(), 0u);         /* each slot at its own 50Hz */
    bus.quiet_rate = true;
    servo_link_apply(bank_arm(10u), true, 0u);
    CHECK_EQ(panel.arms, 1u);
    CHECK_EQ(panel.refusals, 0u);
}

int main(void)
{
    RUN(a_bank_arm_configures_the_bank_and_not_the_programming_port_target);
    RUN(a_bank_arm_centers_every_surface_before_it_arms_and_refuses_to_arm_without);
    RUN(no_bank_command_reaches_a_programming_ports_registers);
    RUN(every_failure_of_a_bank_arm_publishes_a_stamped_refusal);
    RUN(a_bank_arm_lowers_the_rate_before_the_endpoints_grow_and_raises_it_after);
    RUN(a_release_is_asked_only_by_a_disarm_or_release_that_is_not_a_banks);
    RUN(a_context_with_an_arm_bank_hook_is_armed_through_it);
    RUN(a_context_without_a_refusal_hook_refuses_without_publishing);
    RUN(a_bank_command_that_is_not_an_arm_or_a_disarm_writes_nothing);
    RUN(an_arm_on_a_binding_not_known_is_refused_for_the_link);
    RUN(an_arm_without_a_named_range_centers_the_bank_and_writes_no_endpoints);
    RUN(a_rate_the_page_does_not_take_refuses_the_arm_unless_it_is_the_one_in_force);
    return test_summary("servo_link_bank");
}
