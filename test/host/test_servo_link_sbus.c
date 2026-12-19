/*
 * The SERVO screen's commands onto an S.BUS slot (servo_link_sbus()): a
 * position goes to the channel of the servo ID the command names, a command
 * that names none to every surface, an ID past the run to none, and a
 * release settles the whole run.  Over a link_port_t against a modelled far
 * end that logs what it is sent.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_can.h"
#include "link_host.h"
#include "link_pages.h"
#include "link_port.h"
#include "outputs.h"
#include "prog_link.h"
#include "servo_link.h"

/* ------------------------------------------------------------ the far end */

#define LOG_MAX 64u

typedef struct {
    uint8_t page;
    uint8_t offset;
    uint8_t count;
} frame_t;

static struct {
    frame_t  log[LOG_MAX];
    unsigned n;
} bus;

static uint32_t s_now;

static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return s_now;
}

static bool port_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    (void)ctx;
    if (bus.n < LOG_MAX) {
        bus.log[bus.n] = (frame_t){ req->page, req->offset, req->count };
    }
    ++bus.n;
    s_now += 1u;
    link_msg_t part;
    memset(&part, 0, sizeof(part));
    part.page   = req->page;
    part.offset = req->offset;
    part.op     = LINK_OP_ACK;
    part.count  = req->count;
    memcpy(part.regs, req->regs, (size_t)req->count * sizeof(req->regs[0]));
    return link_host_accept(h, &part, s_now, reply);
}

static bool fake_armed(void *ctx) { (void)ctx; return true; }
static bool fake_stopped(void *ctx) { (void)ctx; return false; }
static void fake_alert(void *ctx, servo_link_alert_t a) { (void)ctx; (void)a; }
static void fake_disarm(void *ctx, bool up) { (void)ctx; (void)up; }
static uint32_t fake_stop_count(void *ctx) { (void)ctx; return 0u; }
static void fake_arm_surfaces(void *ctx, uint32_t ask) { (void)ctx; (void)ask; }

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
};

/* A fresh module at protocol minor 52 with the surfaces on @p channels. */
static void up(uint8_t channels)
{
    memset(&bus, 0, sizeof(bus));
    s_now = 1000u;
    link_host_init(&host, s_now);
    prog_link_init(&prog);
    servo_link_init(&k_ctx);
    servo_link_came_up(52u);
    servo_link_binding(channels, true);
    memset(&bus, 0, sizeof(bus));
}

static servo_cmd_t pos(uint8_t id)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof(c));
    c.kind     = SERVO_CMD_POSITION;
    c.value_us = 1500u;
    c.min_us   = 1000u;
    c.max_us   = 2000u;
    c.sbus_id  = id;
    return c;
}

/* The CHANNELS writes since the log was cleared: how many, and the first
 * channel and count of the last one. */
static unsigned channel_writes(uint8_t *first, uint8_t *count)
{
    unsigned k = 0u;
    for (unsigned i = 0; i < bus.n && i < LOG_MAX; ++i) {
        if (bus.log[i].page == LINK_PAGE_CHANNELS) {
            *first = bus.log[i].offset;
            *count = bus.log[i].count;
            ++k;
        }
    }
    return k;
}

/*
 * An S.BUS slot of 4 channels (0 to 3) carries 4 servos on one line: a
 * position goes to the channel of the servo ID the command names, a command
 * that names none to all 4, an ID past the run to none, and a release
 * settles all 4.  A binding without an S.BUS slot ignores the ID.
 */
TEST_CASE(a_position_goes_to_the_channel_of_the_servo_id)
{
    uint8_t first = 9u, count = 9u;
    up(0x0Fu);
    servo_link_sbus(0u, 4u);
    for (uint8_t id = 1; id <= 4u; ++id) {
        memset(&bus, 0, sizeof(bus));
        servo_link_apply(pos(id), true, 0u);
        CHECK_EQ(channel_writes(&first, &count), 1u);
        CHECK_EQ(first, id - 1u);
        CHECK_EQ(count, 1u);
    }
    memset(&bus, 0, sizeof(bus));
    servo_link_apply(pos(0u), true, 0u);
    CHECK_EQ(channel_writes(&first, &count), 1u);
    CHECK_EQ(first, 0u);
    CHECK_EQ(count, 4u);

    memset(&bus, 0, sizeof(bus));
    servo_link_apply(pos(5u), true, 0u);
    CHECK_EQ(channel_writes(&first, &count), 0u);

    servo_cmd_t rel;
    memset(&rel, 0, sizeof(rel));
    rel.kind    = SERVO_CMD_RELEASE;
    rel.sbus_id = 2u;
    memset(&bus, 0, sizeof(bus));
    servo_link_apply(rel, true, 0u);
    CHECK_EQ(channel_writes(&first, &count), 1u);
    CHECK_EQ(first, 0u);
    CHECK_EQ(count, 4u);
    CHECK(!servo_link_release_owed());

    /* No S.BUS slot in the binding: the ID is no ID. */
    servo_link_sbus(0u, 0u);
    memset(&bus, 0, sizeof(bus));
    servo_link_apply(pos(2u), true, 0u);
    CHECK_EQ(channel_writes(&first, &count), 1u);
    CHECK_EQ(count, 4u);
}

/*
 * An S.BUS slot of 2 channels (0 and 1) beside a servo PWM surface on
 * channel 2: a command naming servo ID 2 is written to channel 1 and to the
 * PWM surface, channels 1 and 2 as one run.  Channel 0, the slot's other
 * servo, is not written.
 */
TEST_CASE(a_pwm_surface_beside_the_s_bus_run_is_written_with_the_id_channel)
{
    uint8_t first = 9u, count = 9u;
    up(0x07u);
    servo_link_sbus(0u, 2u);
    memset(&bus, 0, sizeof(bus));
    servo_link_apply(pos(2u), true, 0u);
    CHECK_EQ(channel_writes(&first, &count), 1u);
    CHECK_EQ(first, 1u);
    CHECK_EQ(count, 2u);
}

int main(void)
{
    RUN(a_position_goes_to_the_channel_of_the_servo_id);
    RUN(a_pwm_surface_beside_the_s_bus_run_is_written_with_the_id_channel);
    return test_summary("servo_link_sbus");
}
