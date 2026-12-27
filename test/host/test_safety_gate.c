/**
 * @file
 * @brief The IOmcu's decision to arm and the panel's answer to a link that goes
 *         or comes, each on its own and then the two ends against each other.
 *
 * The second half is a model of both main loops around the real shared
 * code -- link_dev.c, link_control.c, safety_gate.c, heartbeat.c, arming.c
 * and outputs.c -- on a 1ms clock:
 *
 *   IOmcu  one pass per millisecond: a frame served, then
 *                safety_gate_step(), then outputs_arm() with its answer.  A
 *                restart is link_dev_init() and heartbeat_mon_init() again,
 *                with a throttle channel bound as the flash would restore
 *                it and no command.
 *   panel        a pass, then a wait of 5ms plus the pass's own work.  A
 *                pass pumps the heartbeat, serves the arming policy, drains
 *                the operator's commands and polls the far end every 50ms
 *                while the link is up and every 1000ms while it is down.
 *   the wire     an exchange costs 1ms.  A request sent while the
 *                IOmcu is down is lost after LINK_HOST_TIMEOUT_MS
 *                (the controller chip acknowledged it), fails at once (the
 *                panel's controller is bus-off), or is retransmitted until
 *                the IOmcu answers.
 *
 * The model's numbers are the firmware's constants and not measurements.
 *
 * SPDX-License-Identifier: MIT
 */

#include "greatest.h"

#include <stdbool.h>
#include <stdint.h>

#include "arming.h"
#include "heartbeat.h"
#include "link_control.h"
#include "link_dev.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_outputs.h"
#include "link_pages_status.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "safety_gate.h"
#include "stop_latch.h"

/* ------------------------------------------------------- the gate alone */

static uint16_t        g_control[LINK_CT_COUNT];
static link_dev_t      g_dev;
static heartbeat_mon_t g_beat;

static void gate_init(uint32_t now)
{
    memset(g_control, 0, sizeof(g_control));
    link_dev_init(&g_dev, NULL, 0, NULL, now);
    heartbeat_mon_init(&g_beat);
}

/* Passes of 1ms from @p from to @p to, an edge every 20ms, a request
 * every pass so the link stays out of silence. */
static safety_gate_t gate_run(uint32_t from, uint32_t to)
{
    safety_gate_t g = { false, false, 0u };
    for (uint32_t t = from; t != to; ++t) {
        g_dev.last_request_ms = t;
        g_dev.heard = true;
        g = safety_gate_step(&g_beat, (t % 20u) == 0u, &g_dev, g_control, t);
    }
    return g;
}

static uint8_t gate_write(uint8_t off, uint16_t value)
{
    return safety_gate_control_write(g_control, off, 1u, &value, &g_beat,
                                     &g_dev);
}

TEST_CASE(a_start_is_latched_and_reports_no_fault)
{
    gate_init(0);
    CHECK(link_dev_arm_latched(&g_dev));
    CHECK(!g_dev.failsafe);

    /* Before the line is trusted: failsafe state, the heartbeat bit alone. */
    uint16_t state = 0xFFFFu, faults = 0xFFFFu;
    safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
    CHECK_EQ(state, LINK_STATE_FAILSAFE);
    CHECK_EQ(faults, LINK_FAULT_HEARTBEAT);
    CHECK(!safety_gate_supply_ok(&g_beat, &g_dev));

    /* With the line trusted: idle, no fault bit, the supply's ON taken --
     * and still no arm. */
    (void)gate_run(1, 200);
    CHECK(g_beat.alive);
    safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
    CHECK_EQ(state, LINK_STATE_IDLE);
    CHECK_EQ(faults, 0);
    CHECK(safety_gate_supply_ok(&g_beat, &g_dev));
    CHECK(safety_gate_line_trusted(faults));
    CHECK(!safety_gate_may_arm(&g_beat, &g_dev));
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
    CHECK_EQ(g_control[LINK_CT_ARM], 0);
    CHECK(!gate_run(200, 260).arm);
}

TEST_CASE(clear_releases_the_latch_and_the_arm_is_taken)
{
    gate_init(0);
    (void)gate_run(1, 200);
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0);
    const safety_gate_t g = gate_run(200, 260);
    CHECK(g.arm);
    CHECK(!g.off);

    uint16_t state = 0, faults = 0xFFFFu;
    safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
    CHECK_EQ(state, LINK_STATE_ARMED);
    CHECK_EQ(faults, 0);

    /* A CLEAR with the wrong value releases nothing. */
    gate_init(0);
    (void)gate_run(1, 200);
    CHECK_EQ(gate_write(LINK_CT_CLEAR, 0x1234u), LINK_NACK_BAD_VALUE);
    CHECK(link_dev_arm_latched(&g_dev));
}

TEST_CASE(a_clear_written_while_the_line_was_never_alive_releases_the_latch)
{
    /* The stop reset writes CLEAR whether or not the monitor trusts the line
     * (stop_latch.c).  Passes with the link served and no edge on the line:
     * the monitor never saw it alive. */
    gate_init(0);
    for (uint32_t t = 1; t < 200u; ++t) {
        g_dev.last_request_ms = t;
        g_dev.heard = true;
        const safety_gate_t g = safety_gate_step(&g_beat, false, &g_dev,
                                                 g_control, t);
        CHECK(!g.off);              /* no alive-to-dead edge, so no latch event */
        CHECK(!g.arm);
    }
    CHECK(!g_beat.alive);
    CHECK(link_dev_arm_latched(&g_dev));

    /* The CLEAR is taken and the latch is released. */
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK(!link_dev_arm_latched(&g_dev));

    /* The bench stays unarmed and reports the dead line. */
    uint16_t state = 0, faults = 0;
    safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
    CHECK_EQ(state, LINK_STATE_FAILSAFE);
    CHECK_EQ(faults, LINK_FAULT_HEARTBEAT);
    CHECK(!safety_gate_may_arm(&g_beat, &g_dev));

    /* The line coming alive arms nothing by itself: no ARM was written. */
    const safety_gate_t up = gate_run(200, 400);
    CHECK(g_beat.alive);
    CHECK(!up.arm);
    CHECK(!up.off);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK_EQ(g_control[LINK_CT_ARM], 0);
    CHECK(safety_gate_may_arm(&g_beat, &g_dev));

    /* The ARM that follows, with the line trusted, is taken. */
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0);
    CHECK(gate_run(400, 460).arm);
}

TEST_CASE(an_arm_written_while_the_line_was_never_alive_is_refused_and_latches)
{
    gate_init(0);
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK(!g_beat.alive);

    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
    CHECK(link_dev_arm_latched(&g_dev));
    CHECK_EQ(g_control[LINK_CT_ARM], 0);
    (void)gate_run(1, 200);
    CHECK(g_beat.alive);
    CHECK(!gate_run(200, 260).arm);
}

TEST_CASE(a_distrusted_heartbeat_latches_until_clear)
{
    gate_init(0);
    (void)gate_run(1, 200);
    (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
    (void)gate_write(LINK_CT_ARM, 1u);
    g_control[LINK_CT_THROTTLE] = 7000u;
    CHECK(gate_run(200, 301).arm);

    /* One edge 2ms after a real one: under HEARTBEAT_MIN_GAP_MS. */
    g_dev.last_request_ms = 302u;
    safety_gate_t g = safety_gate_step(&g_beat, true, &g_dev, g_control, 302u);
    CHECK(g.off);
    CHECK(!g.arm);
    CHECK(link_dev_arm_latched(&g_dev));
    CHECK(!g_dev.failsafe);                  /* the link was never silent */
    CHECK_EQ(g_control[LINK_CT_ARM], 0);
    CHECK_EQ(g_control[LINK_CT_THROTTLE], 0);

    /* The line is trusted again after four good intervals, and the ARM the
     * panel goes on writing is refused all the same. */
    g = gate_run(303, 600);
    CHECK(g_beat.alive);
    CHECK(!g.off);                           /* the edge, once */
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
    CHECK(!gate_run(600, 700).arm);
    /* The supply's gate and STATUS do not carry the latch. */
    CHECK(safety_gate_supply_ok(&g_beat, &g_dev));
    uint16_t state = 0xFFFFu, faults = 0xFFFFu;
    safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
    CHECK_EQ(state, LINK_STATE_IDLE);
    CHECK_EQ(faults, 0);

    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0);
    CHECK(gate_run(700, 760).arm);
}

/*
 * The latch is set on the edge out of trust, and a line that is not trusted
 * has no such edge: after STOP's reset the panel writes CLEAR 100 to 125ms
 * before the monitor trusts the line, and an interval under the floor or
 * 150ms without an edge in that time sets no latch.  Nothing arms from
 * it: an ARM needs a trusted line.
 */
TEST_CASE(a_line_not_yet_trusted_sets_no_latch_when_it_is_rejected)
{
    gate_init(0);
    (void)safety_gate_step(&g_beat, true, &g_dev, g_control, 100u);
    g_dev.last_request_ms = 105u;
    g_dev.heard = true;
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK(!link_dev_arm_latched(&g_dev));
    g_dev.last_request_ms = 120u;
    (void)safety_gate_step(&g_beat, true, &g_dev, g_control, 120u);
    CHECK(!g_beat.alive);
    /* One interval of 2ms. */
    g_dev.last_request_ms = 122u;
    safety_gate_t g =
        safety_gate_step(&g_beat, true, &g_dev, g_control, 122u);
    CHECK_EQ(g_beat.rejected_fast, 1);
    CHECK(!g.off);
    CHECK(!link_dev_arm_latched(&g_dev));
    /* Then 200ms without an edge, the link kept talking. */
    for (uint32_t t = 123u; t <= 322u; ++t) {
        g_dev.last_request_ms = t;
        g = safety_gate_step(&g_beat, false, &g_dev, g_control, t);
        CHECK(!g.off);
    }
    CHECK(!g_beat.alive);
    CHECK(!link_dev_arm_latched(&g_dev));
    /* And no arm comes of the open latch: the line is not trusted. */
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
    CHECK(link_dev_arm_latched(&g_dev));
}

/*
 * A flash window the loop announces: an edge sampled 19ms late and the 1ms
 * interval after it switch nothing off, set no latch, refuse no supply ON
 * and put no fault into STATUS.  The same edges with no announcement do
 * all four.
 */
TEST_CASE(an_announced_flash_window_latches_nothing_and_refuses_nothing)
{
    for (int told = 1; told >= 0; --told) {
        gate_init(0);
        (void)gate_run(1, 200);
        (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
        CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0);
        CHECK(gate_run(200, 301).arm);       /* the last edge at 300 */
        /* The window: 301 to 319.  The edge due at 320 fell at 301 on a
         * line 1ms ahead of this clock; it is sampled at 320. */
        g_dev.last_request_ms = 320u;
        if (told) {
            heartbeat_mon_window(&g_beat, 20u);
        }
        safety_gate_t g =
            safety_gate_step(&g_beat, true, &g_dev, g_control, 320u);
        CHECK(g.arm);
        /* The next edge, 20ms after the one in the window: 1ms on. */
        g_dev.last_request_ms = 321u;
        g = safety_gate_step(&g_beat, true, &g_dev, g_control, 321u);
        uint16_t state = 0u, faults = 0u;
        safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
        CHECK_EQ(g.off, told == 0);
        CHECK_EQ(g.arm, told != 0);
        CHECK_EQ(link_dev_arm_latched(&g_dev), told == 0);
        CHECK_EQ(safety_gate_supply_ok(&g_beat, &g_dev), told != 0);
        CHECK_EQ(faults, told ? 0u : (uint16_t)LINK_FAULT_HEARTBEAT);
        CHECK_EQ(state, told ? (uint16_t)LINK_STATE_ARMED
                             : (uint16_t)LINK_STATE_FAILSAFE);
    }
}

TEST_CASE(a_silent_line_latches_at_the_ceiling_and_not_before)
{
    /* The last edge at 300ms: trusted for 149ms of silence, and not at
     * HEARTBEAT_MAX_GAP_MS (150ms). */
    for (uint32_t base = 0u; base < 2u; ++base) {
        const uint32_t t0 = base == 0u ? 0u : 0xFFFFFF00u;   /* and the wrap */
        gate_init(t0);
        for (uint32_t i = 1u; i <= 300u; ++i) {
            g_dev.last_request_ms = t0 + i;
            g_dev.heard = true;
            (void)safety_gate_step(&g_beat, (i % 20u) == 0u, &g_dev,
                                   g_control, t0 + i);
        }
        (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
        (void)gate_write(LINK_CT_ARM, 1u);
        safety_gate_t g = { false, false, 0u };
        for (uint32_t i = 301u; i < 300u + HEARTBEAT_MAX_GAP_MS; ++i) {
            g_dev.last_request_ms = t0 + i;
            g = safety_gate_step(&g_beat, false, &g_dev, g_control, t0 + i);
        }
        CHECK(g.arm);                        /* 149ms: still inside */
        CHECK(!g.off);
        CHECK(!link_dev_arm_latched(&g_dev));
        g_dev.last_request_ms = t0 + 300u + HEARTBEAT_MAX_GAP_MS;
        g = safety_gate_step(&g_beat, false, &g_dev, g_control,
                             t0 + 300u + HEARTBEAT_MAX_GAP_MS);
        CHECK(g.off);                        /* 150ms */
        CHECK(!g.arm);
        CHECK(link_dev_arm_latched(&g_dev));
        g_dev.last_request_ms = t0 + 301u + HEARTBEAT_MAX_GAP_MS;
        g = safety_gate_step(&g_beat, false, &g_dev, g_control,
                             t0 + 301u + HEARTBEAT_MAX_GAP_MS);
        CHECK(!g.off);                       /* the edge, once */
    }
}

TEST_CASE(link_silence_latches_at_200_ms_across_the_wrap)
{
    for (uint32_t base = 0u; base < 2u; ++base) {
        const uint32_t t0 = base == 0u ? 1000u : 0xFFFFFFA0u;
        gate_init(t0);
        /* The line beats throughout; requests stop at t0 + 300. */
        bool armed_at_199 = false, off_at_200 = false;
        for (uint32_t i = 1u; i <= 600u; ++i) {
            if (i <= 300u) {
                g_dev.last_request_ms = t0 + i;
                g_dev.heard = true;
            }
            if (i == 250u) {
                (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
                (void)gate_write(LINK_CT_ARM, 1u);
            }
            const safety_gate_t g = safety_gate_step(&g_beat, (i % 20u) == 0u,
                                                     &g_dev, g_control,
                                                     t0 + i);
            if (i == 300u + LINK_DEV_SILENCE_MS - 1u) {
                armed_at_199 = g.arm && !g.off;
            }
            if (i == 300u + LINK_DEV_SILENCE_MS) {
                off_at_200 = g.off && !g.arm;
            }
        }
        CHECK(armed_at_199);
        CHECK(off_at_200);
        CHECK(g_dev.failsafe);
        CHECK(link_dev_arm_latched(&g_dev));
        CHECK(g_beat.alive);

        /* Traffic returns: ARM refused, and the supply's ON with it, until
         * CLEAR. */
        g_dev.last_request_ms = t0 + 600u;
        CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
        CHECK(!safety_gate_supply_ok(&g_beat, &g_dev));
        uint16_t state = 0, faults = 0;
        safety_gate_status(&g_beat, &g_dev, g_control, &state, &faults);
        CHECK_EQ(state, LINK_STATE_FAILSAFE);
        CHECK_EQ(faults, LINK_FAULT_LINK_SILENT);
        CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
        CHECK(safety_gate_supply_ok(&g_beat, &g_dev));
        CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0);
    }
}

TEST_CASE(a_refused_arm_leaves_the_latch_set)
{
    /* CLEAR acknowledged while the line is not trusted yet, then the frame
     * that arms: refused, and the line becoming trusted afterwards does not
     * leave this end open to the next ARM. */
    gate_init(0);
    (void)gate_run(1, 50);                   /* two edges: not trusted */
    CHECK(!g_beat.alive);
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
    CHECK(link_dev_arm_latched(&g_dev));
    (void)gate_run(50, 300);
    CHECK(g_beat.alive);
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), LINK_NACK_NOT_ARMED);
    CHECK(!gate_run(300, 320).arm);

    /* A frame carrying CLEAR and ARM together is refused whole and releases
     * nothing: ARM is judged before the CLEAR is acted on. */
    const uint16_t both[4] = { 1u, 0u, 0u, LINK_CLEAR_MAGIC };
    CHECK_EQ(safety_gate_control_write(g_control, 0u, 4u, both, &g_beat,
                                       &g_dev),
             LINK_NACK_NOT_ARMED);
    CHECK(link_dev_arm_latched(&g_dev));

    /* ARM = 0 is taken latched or not, and latches nothing. */
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK_EQ(gate_write(LINK_CT_ARM, 0u), 0);
    CHECK(!link_dev_arm_latched(&g_dev));
    /* Nor does a refusal for another reason. */
    CHECK_EQ(gate_write(LINK_CT_THROTTLE, LINK_THROTTLE_MAX + 1u),
             LINK_NACK_BAD_VALUE);
    CHECK(!link_dev_arm_latched(&g_dev));
}

/*
 * An arm names its roles, and the gate passes them on: the bank is armed for
 * those and no other.  Heartbeat loss and link silence take the arm away
 * whatever its roles, with ARM zeroed, so the bank is disarmed whole.
 */
TEST_CASE(a_role_arm_is_passed_on_and_every_stop_takes_it_whole)
{
    static outputs_t bank;
    gate_init(0);
    (void)gate_run(1, 200);
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK_EQ(gate_write(LINK_CT_ARM, LINK_ARM_THROTTLE), 0);
    safety_gate_t g = gate_run(200, 260);
    CHECK(g.arm);
    CHECK_EQ(g.roles, LINK_ARM_THROTTLE);

    outputs_init(&bank, 260u);
    outputs_set_role(&bank, 0, OUT_ROLE_THROTTLE);
    outputs_set_role(&bank, 1, OUT_ROLE_SURFACE);
    outputs_arm_roles(&bank, outputs_arm_roles_of(g.roles), 260u);
    CHECK(outputs_role_armed(&bank, OUT_ROLE_THROTTLE));
    CHECK(!outputs_role_armed(&bank, OUT_ROLE_SURFACE));

    /* The heartbeat: one edge 2ms after a real one. */
    g_dev.last_request_ms = 262u;
    (void)safety_gate_step(&g_beat, true, &g_dev, g_control, 261u);
    g = safety_gate_step(&g_beat, true, &g_dev, g_control, 262u);
    CHECK(g.off);
    CHECK(!g.arm);
    CHECK_EQ(g.roles, 0u);
    CHECK_EQ(g_control[LINK_CT_ARM], 0u);
    outputs_arm_roles(&bank, outputs_arm_roles_of(g.roles), 262u);
    CHECK(!outputs_armed(&bank));
    CHECK_EQ(outputs_armed_roles(&bank), 0u);

    /* Link silence, with an arm for the surfaces. */
    gate_init(1000u);
    (void)gate_run(1001u, 1200u);
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK_EQ(gate_write(LINK_CT_ARM, LINK_ARM_SURFACE), 0);
    g = gate_run(1200u, 1260u);
    CHECK_EQ(g.roles, LINK_ARM_SURFACE);
    outputs_arm_roles(&bank, outputs_arm_roles_of(g.roles), 1260u);
    CHECK(outputs_role_armed(&bank, OUT_ROLE_SURFACE));
    bool off = false;
    for (uint32_t t = 1260u; t < 1260u + 2u * LINK_DEV_SILENCE_MS; ++t) {
        g = safety_gate_step(&g_beat, (t % 20u) == 0u, &g_dev, g_control, t);
        off = off || g.off;
    }
    CHECK(off);
    CHECK(g_dev.failsafe);
    CHECK(!g.arm);
    CHECK_EQ(g.roles, 0u);
    CHECK_EQ(g_control[LINK_CT_ARM], 0u);
    outputs_arm_roles(&bank, outputs_arm_roles_of(g.roles), 1400u);
    CHECK(!outputs_armed(&bank));
}

/*
 * An ARM value that names no role is the panel's mistake, not an arm while
 * untrusted: BAD_VALUE, and the latch is left as it was.
 */
TEST_CASE(a_bad_arm_value_latches_nothing)
{
    gate_init(0);
    (void)gate_run(1, 50);                   /* not trusted yet */
    CHECK_EQ(gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC), 0);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK_EQ(gate_write(LINK_CT_ARM, 0x0008u), LINK_NACK_BAD_VALUE);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK_EQ(gate_write(LINK_CT_ARM, LINK_ARM_ALL | LINK_ARM_SURFACE),
             LINK_NACK_BAD_VALUE);
    CHECK(!link_dev_arm_latched(&g_dev));
    CHECK_EQ(g_control[LINK_CT_ARM], 0u);
    /* A role arm in the same state is an arm, and latches. */
    CHECK_EQ(gate_write(LINK_CT_ARM, LINK_ARM_SURFACE), LINK_NACK_NOT_ARMED);
    CHECK(link_dev_arm_latched(&g_dev));
}

TEST_CASE(null_arguments_arm_nothing)
{
    gate_init(0);
    const uint16_t one = 1u;
    CHECK(!safety_gate_may_arm(NULL, &g_dev));
    CHECK(!safety_gate_may_arm(&g_beat, NULL));
    CHECK(!safety_gate_supply_ok(NULL, NULL));
    CHECK(link_dev_arm_latched(NULL));
    link_dev_latch_arm(NULL);
    CHECK(!safety_gate_step(NULL, false, &g_dev, g_control, 0).arm);
    CHECK(!safety_gate_step(&g_beat, false, NULL, g_control, 0).arm);
    CHECK(!safety_gate_step(&g_beat, false, &g_dev, NULL, 0).arm);
    CHECK_EQ(safety_gate_control_write(NULL, 0, 1, &one, &g_beat, &g_dev),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(safety_gate_control_write(g_control, 0, 1, NULL, &g_beat, &g_dev),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(safety_gate_control_write(g_control, 0, 1, &one, &g_beat, NULL),
             LINK_NACK_BAD_RANGE);
    uint16_t state = 0, faults = 0;
    safety_gate_status(NULL, NULL, NULL, &state, &faults);
    CHECK_EQ(state, LINK_STATE_FAILSAFE);
    CHECK_EQ(faults, LINK_FAULT_LINK_SILENT | LINK_FAULT_HEARTBEAT);
    safety_gate_status(&g_beat, &g_dev, g_control, NULL, NULL);
    CHECK(!safety_gate_line_trusted(LINK_FAULT_HEARTBEAT));
    CHECK(safety_gate_line_trusted(LINK_FAULT_LINK_SILENT));
}

/*
 * The firmware's arm for the pass, every combination of its three inputs:
 *
 *     gate.arm  quiet mask  update holds  armed
 *     false     any         any           false
 *     true      0           false         true
 *     true      non-zero    false         false
 *     true      0           true          false
 *     true      non-zero    true          false
 *
 * A port is any bit of the mask: the first and the highest each hold it.
 */
TEST_CASE(the_pass_arms_only_on_the_gate_with_no_port_out_and_no_update)
{
    const uint16_t masks[] = { 0x0000u, 0x0001u, 0x8000u, 0xFFFFu };
    for (unsigned a = 0; a < 2u; ++a) {
        for (size_t m = 0; m < sizeof(masks) / sizeof(masks[0]); ++m) {
            for (unsigned u = 0; u < 2u; ++u) {
                const bool want = a != 0u && masks[m] == 0u && u == 0u;
                CHECK_EQ(safety_gate_arm_now(a != 0u, masks[m], u != 0u),
                         want);
            }
        }
    }
    /* Each input alone, against all of them clear. */
    CHECK(safety_gate_arm_now(true, 0u, false));
    CHECK(!safety_gate_arm_now(false, 0u, false));
    CHECK(!safety_gate_arm_now(true, 1u, false));
    /* An output slot the ESC_WIRE page holds (ESC_PORT_QUIET_SLOT). */
    CHECK(!safety_gate_arm_now(true, 0x10u, false));
    CHECK(!safety_gate_arm_now(true, 0u, true));
}

/*
 * An ARM written while a port is held: refused, so the page stays as it was and
 * the pass the port returns does not arm.
 */
TEST_CASE(a_hold_refuses_a_nonzero_arm_and_nothing_else)
{
    const uint16_t arm[3] = { 1u, 500u, 14u };
    const uint16_t off_[2] = { 0u, 500u };
    const uint16_t thr[1] = { 500u };

    CHECK(safety_gate_hold_refuses_arm(true, LINK_CT_ARM, 3u, arm));
    CHECK(safety_gate_hold_refuses_arm(true, LINK_CT_ARM, 1u, arm));
    /* A disarm is taken, and any frame that does not carry ARM. */
    CHECK(!safety_gate_hold_refuses_arm(true, LINK_CT_ARM, 2u, off_));
    CHECK(!safety_gate_hold_refuses_arm(true, LINK_CT_THROTTLE, 1u, thr));
    CHECK(!safety_gate_hold_refuses_arm(true, LINK_CT_ARM, 0u, arm));
    CHECK(!safety_gate_hold_refuses_arm(true, LINK_CT_ARM, 1u, NULL));
    /* With no hold it is the page's to judge. */
    CHECK(!safety_gate_hold_refuses_arm(false, LINK_CT_ARM, 3u, arm));
}

TEST_CASE(the_end_of_a_hold_leaves_no_arm_and_no_throttle)
{
    uint16_t control[LINK_CT_COUNT];

    for (unsigned i = 0u; i < LINK_CT_COUNT; ++i) {
        control[i] = (uint16_t)(0x100u + i);
    }
    safety_gate_hold_ended(control);
    CHECK_EQ(control[LINK_CT_ARM], 0u);
    CHECK_EQ(control[LINK_CT_THROTTLE], 0u);
    /* The rest of the page stays. */
    for (unsigned i = 0u; i < LINK_CT_COUNT; ++i) {
        if (i != LINK_CT_ARM && i != LINK_CT_THROTTLE) {
            CHECK_EQ(control[i], 0x100u + i);
        }
    }
    safety_gate_hold_ended(NULL);
}

TEST_CASE(a_hold_clears_the_page_on_each_edge_and_only_there)
{
    uint16_t control[LINK_CT_COUNT] = { 0 };
    bool was = false;

    /* No hold: an armed bank's page is left alone, pass after pass. */
    control[LINK_CT_ARM] = 1u;
    control[LINK_CT_THROTTLE] = 700u;
    safety_gate_hold_follow(control, &was, false);
    safety_gate_hold_follow(control, &was, false);
    CHECK(!was);
    CHECK_EQ(control[LINK_CT_ARM], 1u);
    CHECK_EQ(control[LINK_CT_THROTTLE], 700u);

    /* It begins: gone. */
    safety_gate_hold_follow(control, &was, true);
    CHECK(was);
    CHECK_EQ(control[LINK_CT_ARM], 0u);
    CHECK_EQ(control[LINK_CT_THROTTLE], 0u);

    /* A throttle-only write inside it stays for the hold... */
    control[LINK_CT_THROTTLE] = 500u;
    safety_gate_hold_follow(control, &was, true);
    CHECK_EQ(control[LINK_CT_THROTTLE], 500u);

    /* ...and it ends: gone, with no give needed. */
    safety_gate_hold_follow(control, &was, false);
    CHECK(!was);
    CHECK_EQ(control[LINK_CT_THROTTLE], 0u);

    /* An ask after the end stays. */
    control[LINK_CT_ARM] = 1u;
    safety_gate_hold_follow(control, &was, false);
    CHECK_EQ(control[LINK_CT_ARM], 1u);

    safety_gate_hold_follow(NULL, &was, true);
    safety_gate_hold_follow(control, NULL, true);
    CHECK_EQ(control[LINK_CT_ARM], 1u);
}

/* ENTER, a throttle-only write, ABORT in STOPPING, before the port had a pin:
 * no give, and a later ARM-only write finds no old throttle. */
TEST_CASE(a_throttle_written_in_a_hold_does_not_outlive_it)
{
    bool was = false;

    gate_init(0);
    (void)gate_run(1, 200);
    (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
    safety_gate_hold_follow(g_control, &was, true);
    CHECK_EQ(gate_write(LINK_CT_THROTTLE, 7000u), 0u);
    CHECK_EQ(g_control[LINK_CT_THROTTLE], 7000u);
    safety_gate_hold_follow(g_control, &was, false);
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0u);
    CHECK_EQ(g_control[LINK_CT_THROTTLE], 0u);
    CHECK(gate_run(200, 260).arm);
}

/* The finding, whole: the pass the port returns has no ARM to act on. */
TEST_CASE(a_port_returning_to_pwm_does_not_arm_on_an_old_ask)
{
    const uint16_t arm[1] = { 1u };

    gate_init(0);
    (void)gate_run(1, 200);
    (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);

    /* The ask inside the hold is refused and stores nothing. */
    CHECK(safety_gate_hold_refuses_arm(true, LINK_CT_ARM, 1u, arm));
    safety_gate_t g = gate_run(200, 260);
    CHECK(!g.arm);
    CHECK_EQ(g_control[LINK_CT_ARM], 0u);

    /* One taken just before the hold began holds the gate's arm, the hold keeps
     * the bank down, and the end of the hold drops it. */
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0u);
    g = gate_run(260, 320);
    CHECK(g.arm);
    CHECK(!safety_gate_arm_now(g.arm, 0x0001u, false));
    {
        bool was = true;

        safety_gate_hold_follow(g_control, &was, false);
    }
    g = gate_run(320, 380);
    CHECK(!g.arm);
    CHECK(!safety_gate_arm_now(g.arm, 0u, false));

    /* A new ask after it arms. */
    CHECK_EQ(gate_write(LINK_CT_ARM, 1u), 0u);
    g = gate_run(380, 440);
    CHECK(safety_gate_arm_now(g.arm, 0u, false));
}

/* --------------------------------------------------------- the two ends */

#define D_CH_THROTTLE LINK_OUT_CHANNELS   /* the IOmcu's own throttle */
#define P_CH_THROTTLE 0u

static uint32_t T;                /* the clock, 1ms                        */
static uint32_t T0;               /* where a scenario starts it            */
static bool     w_line;           /* the level of the panel's safety line  */
static uint32_t w_glitch_at;      /* 0: none.  The line reads inverted for
                                     this one millisecond                  */
static bool     w_hwstop;         /* a hardware stop button breaks the line:
                                     the IOmcu's pull-down reads it low    */
typedef enum { WIRE_LOST, WIRE_BUS_OFF, WIRE_RETX } wire_t;
static wire_t   w_wire;
static uint32_t w_unanswered;     /* exchanges that ended with no answer   */
static void     w_quiet(void);    /* counts one, and times the first       */
static void     p_stop_here(void);

/* A panel or an IOmcu without this change's rules, to show what each
 * end holds on its own. */
static bool w_panel_ignores_link_edges;
/* The panel has pages to service: three reads after each poll's write and
 * a status read after each poll.  Off, a poll is its read and its write,
 * which is what the firmware sends with nothing owed. */
static bool w_services;
static bool w_dev_starts_unlatched;

/* -- IOmcu */
static bool            d_up;
static uint16_t        d_control[LINK_CT_COUNT];
static link_dev_t      d_dev;
static heartbeat_mon_t d_beat;
static bool            d_beat_level;
static outputs_t       d_bank;
static uint32_t        d_now;
static bool            d_was_driving;
static unsigned        d_arm_edges;      /* times the bank began driving    */
static unsigned        d_beat_disarms;   /* disarms taken for the heartbeat */
static unsigned        d_arm_frames;     /* writes carrying ARM != 0        */

static bool d_line(void)
{
    if (w_hwstop) {
        return false;
    }
    return (w_glitch_at != 0u && T == w_glitch_at) ? !w_line : w_line;
}

static void d_control_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = d_control[off + i];
    }
}

static uint8_t d_control_write(void *ctx, uint8_t off, uint8_t n,
                               const uint16_t *in)
{
    (void)ctx;
    if (off == LINK_CT_ARM && in[0] != 0u) {
        ++d_arm_frames;
    }
    const uint8_t nack = safety_gate_control_write(d_control, off, n, in,
                                                   &d_beat, &d_dev);
    if (nack != 0u) {
        return nack;
    }
    const uint16_t thr = (uint16_t)(((uint32_t)d_control[LINK_CT_THROTTLE]
                                     * OUT_SPAN) / LINK_THROTTLE_MAX);
    (void)outputs_set(&d_bank, D_CH_THROTTLE, thr, d_now);
    (void)outputs_set_role_channels(&d_bank, OUT_ROLE_THROTTLE,
                                    (uint8_t)LINK_OUT_CHANNELS, thr, d_now);
    return 0u;
}

/* An IOmcu whose STATUS reads ARMED whatever its gate says: one that never
 * confirms a reset. */
static bool d_status_armed;

/* STATE and FAULTS as the firmware fills them at a read. */
static void d_status_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    uint16_t st[LINK_ST_COUNT] = { 0 };
    safety_gate_status(&d_beat, &d_dev, d_control, &st[LINK_ST_STATE],
                       &st[LINK_ST_FAULTS]);
    if (d_status_armed) {
        st[LINK_ST_STATE] = (uint16_t)LINK_STATE_ARMED;
    }
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = st[off + i];
    }
}

static const link_page_t k_pages[] = {
    { LINK_PAGE_STATUS,  LINK_ST_COUNT, d_status_read,  NULL },
    { LINK_PAGE_CONTROL, LINK_CT_COUNT, d_control_read, d_control_write },
};

/* The start: the saved binding has channel 0 as a motor; commands are not
 * restored. */
static void d_boot(void)
{
    memset(d_control, 0, sizeof(d_control));
    d_now = T;
    outputs_init(&d_bank, T);
    (void)outputs_set_role(&d_bank, D_CH_THROTTLE, OUT_ROLE_THROTTLE);
    (void)outputs_set_role(&d_bank, 0, OUT_ROLE_THROTTLE);
    link_dev_init(&d_dev, k_pages, 2, NULL, T);
    if (w_dev_starts_unlatched) {
        d_dev.arm_latched = false;
    }
    heartbeat_mon_init(&d_beat);
    d_beat_level = d_line();
    d_up = true;
    d_was_driving = false;
}

static void d_reset(void)
{
    d_up = false;
    d_was_driving = false;
}

/* One pass.  @p req is a frame the pass found waiting, or NULL. */
static bool d_pass(const link_msg_t *req, link_msg_t *reply)
{
    bool answered = false;
    d_now = T;
    if (req != NULL) {
        answered = link_dev_dispatch(&d_dev, req, reply, T);
    }
    const bool was_beating = d_beat.alive;
    const bool level = d_line();
    const bool edge = level != d_beat_level;
    d_beat_level = level;
    const bool drove = outputs_driving(&d_bank);
    const safety_gate_t g = safety_gate_step(&d_beat, edge, &d_dev,
                                             d_control, T);
    if (g.off) {
        outputs_arm(&d_bank, false, T);
        if (drove && was_beating && !d_beat.alive) {
            ++d_beat_disarms;
        }
    }
    outputs_arm(&d_bank, g.arm, T);
    outputs_step(&d_bank, T);

    const bool driving = outputs_driving(&d_bank);
    if (driving && !d_was_driving) {
        ++d_arm_edges;
    }
    d_was_driving = driving;
    return answered;
}

/* -- panel */
static heartbeat_gen_t p_gen;
static arming_t        p_arm;
static outputs_t       p_out;
static uint16_t        p_throttle;
static bool            p_link_up, p_endpoints_hold;
static uint32_t        p_last_poll, p_stops_served;
static bool            p_link_is_up;     /* s_link_is_up */
static bool            p_link_quiet;     /* s_link_quiet */
static unsigned        p_far_end_stops, p_arm_refused, p_arm_acked,
                       p_arm_gave_up, p_clear_sent, p_arm_unanswered;
/* Which exchange of an arm went unanswered: the servo release, CLEAR, the
 * frame that arms. */
static unsigned        p_quiet_release, p_quiet_clear, p_quiet_frame;
/* When a poll's write of ARM and THROTTLE first went unanswered, when any
 * exchange first did with the link up and the bank armed, and when the
 * panel first finished a far-end stop. */
static uint32_t        p_write_quiet_at, p_stop_at, p_any_quiet_at;
static bool            p_write_quiet, p_stop_seen, p_any_quiet;
static uint32_t        p_servo_next;     /* the 100ms servo refresh */
/* The heartbeat as the pump asked for it: the level last asked, when it
 * last went from edging to withheld, and how long the last withheld
 * stretch lasted. */
static bool            p_beat_was;
static uint32_t        p_beat_off_at, p_last_off_ms;
/* How late each exchange of the arm's handshake is answered, once: 1 the
 * servo release, 2 CLEAR, 3 the frame that arms.  The request reaches the
 * IOmcu on time; its answer is what takes long. */
static uint32_t        w_slow_ms[4];
static unsigned        p_arm_expired;    /* arms given up at the deadline */

static void wait_pumping(uint32_t ms);

static void p_slow(int stage_now)
{
    if (w_slow_ms[stage_now] != 0u) {
        const uint32_t ms = w_slow_ms[stage_now];
        w_slow_ms[stage_now] = 0;
        wait_pumping(ms);
    }
}
/* Which exchange that first one was: 1 the poll's read, 2 its write, 3 the
 * page services after the write, 4 the status read after the poll, 5 the
 * servo refresh ahead of the next poll. */
static int             p_poll_stage, p_any_quiet_stage;

static void w_quiet(void)
{
    ++w_unanswered;
    if (p_link_up && outputs_armed(&p_out) && !p_any_quiet) {
        p_any_quiet = true;
        p_any_quiet_at = T;
        p_any_quiet_stage = p_poll_stage;
    }
    /* exchange_unanswered() */
    if (w_panel_ignores_link_edges) {
        return;
    }
    switch (arming_exchange_unanswered(&p_arm, p_link_is_up,
                                       outputs_armed(&p_out))) {
    case ARMING_QUIET_STOP:
        p_stop_here();
        p_link_quiet = true;
        break;
    case ARMING_QUIET_LINK_DOWN:
        p_link_quiet = true;
        break;
    default:
        break;
    }
}
static uint32_t        p_extra_at, p_extra_ms;    /* one long pass, pumping */
static uint32_t        p_pass_work_ms;            /* work in every pass     */
static uint32_t        p_touch_out_at, p_touch_out_ms;
static uint32_t        p_keepalive_last, p_keepalive_gap;

static uint32_t e_reset_at, e_boot_at;
static bool     e_reset_on, e_boot_on;

static void events(void)
{
    if (e_reset_on && T == e_reset_at) {
        d_reset();
    }
    if (e_boot_on && T == e_boot_at) {
        d_boot();
    }
}

/* What every pass and every 5ms of an exchange's wait does. */
static void p_pump(void)
{
    const bool touch_out = p_touch_out_ms != 0u
                           && (uint32_t)(T - p_touch_out_at) < p_touch_out_ms;
    if (!touch_out) {
        arming_touch_seen(&p_arm, T);
    }
    arming_touch_poll(&p_arm, T);
    const bool beat = arming_heartbeat(&p_arm, T);
    if (!beat && p_beat_was) {
        p_beat_off_at = T;
    }
    if (beat && !p_beat_was) {
        p_last_off_ms = (uint32_t)(T - p_beat_off_at);
    }
    p_beat_was = beat;
    w_line = heartbeat_gen_step(&p_gen, T, beat);
}

static bool step_ms(const link_msg_t *req, link_msg_t *reply)
{
    ++T;
    events();
    return d_up ? d_pass(req, reply) : false;
}

static void wait_pumping(uint32_t ms)
{
    for (uint32_t i = 1; i <= ms; ++i) {
        (void)step_ms(NULL, NULL);
        if (i % 5u == 0u) {
            p_pump();
        }
    }
}

static void sleep_ms(uint32_t ms)
{
    for (uint32_t i = 0; i < ms; ++i) {
        (void)step_ms(NULL, NULL);
    }
}

static bool xchg(uint8_t op, uint8_t page, uint8_t off, uint8_t n,
                 const uint16_t *regs, link_msg_t *reply)
{
    link_msg_t req;
    memset(&req, 0, sizeof(req));
    memset(reply, 0, sizeof(*reply));
    req.op = op;
    req.page = page;
    req.offset = off;
    req.count = n;
    for (uint8_t i = 0; regs != NULL && i < n; ++i) {
        req.regs[i] = regs[i];
    }
    if (p_link_quiet) {
        return false;           /* exchange(): nothing is sent */
    }
    if (!d_up) {
        if (w_wire == WIRE_BUS_OFF) {
            w_quiet();
            return false;
        }
        if (w_wire == WIRE_LOST) {
            wait_pumping(LINK_HOST_TIMEOUT_MS);
            w_quiet();
            return false;
        }
        for (uint32_t i = 1; i <= LINK_HOST_TIMEOUT_MS && !d_up; ++i) {
            (void)step_ms(NULL, NULL);
            if (i % 5u == 0u) {
                p_pump();
            }
            if (i == LINK_HOST_TIMEOUT_MS) {
                w_quiet();
                return false;
            }
        }
    }
    if (!step_ms(&req, reply)) {
        w_quiet();              /* it went down under this very frame */
        return false;
    }
    return true;
}

static bool p_control_write(bool armed, link_msg_t *ack)
{
    const uint16_t regs[2] = { armed ? 1u : 0u, p_throttle };
    if (armed) {
        if (p_keepalive_last != 0u
            && (uint32_t)(T - p_keepalive_last) > p_keepalive_gap) {
            p_keepalive_gap = (uint32_t)(T - p_keepalive_last);
        }
        p_keepalive_last = T;
    }
    return xchg(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_ARM, 2, regs, ack)
           && ack->op == LINK_OP_ACK;
}

/* far_end_stop_here() */
static void p_stop_here(void)
{
    outputs_arm(&p_out, false, T);
    p_throttle = 0;
    ++p_far_end_stops;
    if (!p_stop_seen) {
        p_stop_seen = true;
        p_stop_at = T;
    }
}

/* far_line_trusted() */
static bool p_line_trusted(bool *answered)
{
    link_msg_t st;
    *answered = xchg(LINK_OP_READ, LINK_PAGE_STATUS, LINK_ST_FAULTS, 1, NULL,
                     &st);
    return *answered && st.op == LINK_OP_DATA
           && safety_gate_line_trusted(st.regs[0]);
}

/* arm_write_failed(): refused, or the link quiet under the arm. */
static void p_arm_write_failed(uint32_t quiet_before)
{
    if (w_unanswered == quiet_before && !p_link_quiet) {
        (void)arming_write_failed(&p_arm, true);
        ++p_arm_refused;
        return;
    }
    /* The exchange that went unanswered has stopped the bench where it
     * ended; what is left is the arm the policy handed out. */
    ++p_arm_unanswered;
    if (arming_link_lost(&p_arm, outputs_armed(&p_out))) {
        p_stop_here();
    }
}

/* service_arming() */
static void p_service_arming(void)
{
    const uint32_t stops = arming_stop_count(&p_arm);
    if (stops != p_stops_served) {
        p_stops_served = stops;
        p_throttle = 0;
    }
    if (!p_link_up) {
        arming_line_nobody(&p_arm);
    } else if (arming_line_wanted(&p_arm, T)) {
        bool answered = true;
        const bool trusted = p_line_trusted(&answered);
        if (answered) {
            arming_line_report(&p_arm, trusted);
        } else if (arming_link_lost(&p_arm, outputs_armed(&p_out))) {
            p_stop_here();
        }
    }
    switch (arming_step(&p_arm, T)) {
    case ARMING_ACT_DISARM:
        outputs_arm(&p_out, false, T);
        p_throttle = 0;
        if (p_link_up) {
            link_msg_t a;
            (void)p_control_write(false, &a);
        }
        break;
    case ARMING_ACT_ARM: {
        link_msg_t ack;
        const uint32_t quiet = w_unanswered;
        p_throttle = 0;
        if (!p_link_up) {
            outputs_arm(&p_out, true, T);   /* the simulator */
            break;
        }
        /* servo_link_service(): the release of a held position, one
         * exchange. */
        if (!xchg(LINK_OP_READ, LINK_PAGE_CONTROL, 0, 1, NULL, &ack)) {
            ++p_quiet_release;
            p_arm_write_failed(quiet);
            break;
        }
        p_slow(1);
        if (!arming_handshake_open(&p_arm, T, false)) {
            ++p_arm_expired;
            break;
        }
        const uint16_t magic[1] = { LINK_CLEAR_MAGIC };
        ++p_clear_sent;
        if (!(xchg(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_CLEAR, 1, magic,
                   &ack)
              && ack.op == LINK_OP_ACK)) {
            p_quiet_clear += w_unanswered != quiet;
            p_arm_write_failed(quiet);
            break;
        }
        p_slow(2);
        if (!arming_handshake_open(&p_arm, T, true)) {
            ++p_arm_expired;
            break;
        }
        const uint16_t regs[3] = { 1u, p_throttle, 0u };
        if (!(xchg(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_ARM, 3, regs,
                   &ack)
              && ack.op == LINK_OP_ACK)) {
            p_quiet_frame += w_unanswered != quiet;
            p_arm_write_failed(quiet);
        } else {
            p_slow(3);
            outputs_arm(&p_out, true, T);
            ++p_arm_acked;
        }
        break;
    }
    case ARMING_ACT_GIVE_UP:
        ++p_arm_gave_up;
        break;
    default:
        break;
    }
}

/* poll_far_end() with poll_bench() */
static void p_poll_far_end(void)
{
    /* The link is taken down on p_link_quiet and on nothing else. */
    if (!p_link_quiet
        && (uint32_t)(T - p_last_poll) < (p_link_up ? 50u : 1000u)) {
        return;
    }
    p_last_poll = T;
    link_msg_t r;
    bool answered = false;
    if (p_link_quiet) {
        /* nothing is asked */
    } else if (p_link_up) {
        p_poll_stage = 1;
        answered = xchg(LINK_OP_READ, LINK_PAGE_CONTROL, 0, LINK_CT_COUNT,
                        NULL, &r);
        if (answered) {
            p_pump();
            p_poll_stage = 2;
            const bool armed = outputs_armed(&p_out) && !p_endpoints_hold
                               && !arming_stopped(&p_arm);
            link_msg_t ack;
            const bool written = p_control_write(armed, &ack);
            if (!written && ack.op != LINK_OP_NACK && !p_write_quiet) {
                p_write_quiet = true;
                p_write_quiet_at = T;
            }
            if (p_endpoints_hold && written && !armed) {
                link_msg_t cc;
                if (xchg(LINK_OP_READ, LINK_PAGE_CONTROL, 0, LINK_CT_COUNT,
                         NULL, &cc)) {
                    p_endpoints_hold = false;
                }
            }
            if (!written && armed && ack.op == LINK_OP_NACK) {
                arming_stop_from_far_end(&p_arm);
                p_stop_here();
            }
            if (w_services) {
                /* supply_link_service(), sense_link_service() and
                 * tone_link_service(): a read each. */
                p_poll_stage = 3;
                for (int i = 0; i < 3; ++i) {
                    link_msg_t sv;
                    (void)xchg(LINK_OP_READ, LINK_PAGE_STATUS, 0, 1, NULL,
                               &sv);
                }
            }
        }
        p_poll_stage = 0;
    } else {
        answered = xchg(LINK_OP_READ, LINK_PAGE_CONTROL, 0, LINK_CT_COUNT,
                        NULL, &r);
        if (answered) {
            p_link_is_up = true;    /* link_came_up()'s exchanges included */
            if (!w_panel_ignores_link_edges
                && arming_link_found(&p_arm, outputs_armed(&p_out))) {
                p_stop_here();
            }
            /* link_came_up(): about ten exchanges, then the hold. */
            for (int i = 0; i < 10; ++i) {
                (void)xchg(LINK_OP_READ, LINK_PAGE_CONTROL, 0, LINK_CT_COUNT,
                           NULL, &r);
            }
            p_endpoints_hold = true;
        }
    }
    if (p_link_quiet) {
        answered = false;
        p_link_quiet = false;
    }
    if (!answered) {
        p_link_is_up = false;
    }
    if (!answered && p_link_up && !w_panel_ignores_link_edges
        && arming_link_lost(&p_arm, outputs_armed(&p_out))) {
        p_stop_here();
    }
    p_link_up = answered;
    if (p_link_up && w_services) {
        /* read_status_counters(), after the poll and outside it. */
        link_msg_t st;
        p_poll_stage = 4;
        (void)xchg(LINK_OP_READ, LINK_PAGE_STATUS, 0, LINK_ST_COUNT, NULL,
                   &st);
        p_poll_stage = 0;
    }
}

/* The operator. */
typedef struct {
    uint32_t at;
    int      kind;
    uint16_t value;
    bool     done;
} op_t;
/* OP_HOLD: the reset's hold of STOP completes (stop_hold_take_reset()). */
enum { OP_ARM = 1, OP_STOP, OP_THROTTLE, OP_HOLD };
static op_t w_ops[8];

static void op_at(unsigned i, uint32_t at, int kind, uint16_t value)
{
    w_ops[i] = (op_t){ T0 + at, kind, value, false };
}

/* -- the reset of a pressed STOP: panel_stop.c around the real machine */
static stop_latch_t p_latch;
static uint32_t     p_press_ms;     /* stop_pressed_here()'s stamp        */
static bool         p_hold_req;     /* s_stop_reset_request               */
static uint32_t     p_hold_ms;      /* s_stop_reset_ms                    */
static unsigned     p_reset_reads, p_reset_clears, p_reset_resumes,
                    p_reset_give_ups;
static uint32_t     p_first_read_at, p_resume_at;

/* read_inputs() */
static void p_reset_in(stop_latch_in_t *in)
{
    in->now_ms   = T;
    in->pressed  = arming_pressed_count(&p_arm);
    in->press_ms = p_press_ms;
    in->held     = arming_held(&p_arm);
    in->link_up  = p_link_up;
    in->local_on = outputs_armed(&p_out);
}

static void r_refresh(void *ctx, stop_latch_in_t *in)
{
    (void)ctx;
    p_reset_in(in);
}

/* io_read(): one register over the wire. */
static bool r_read(void *ctx, uint8_t page, uint8_t reg, uint16_t *out)
{
    (void)ctx;
    if (p_reset_reads++ == 0u) {
        p_first_read_at = T;
    }
    link_msg_t m;
    if (!xchg(LINK_OP_READ, page, reg, 1, NULL, &m)
        || m.op != LINK_OP_DATA) {
        return false;
    }
    *out = m.regs[0];
    return true;
}

static void r_resume(void *ctx)
{
    (void)ctx;
    ++p_reset_resumes;
    p_resume_at = T;
    arming_stop_release(&p_arm);
}

/* io_clear(): control_clear_failsafe(). */
static void r_clear(void *ctx)
{
    (void)ctx;
    ++p_reset_clears;
    const uint16_t magic[1] = { LINK_CLEAR_MAGIC };
    link_msg_t ack;
    (void)xchg(LINK_OP_WRITE, LINK_PAGE_CONTROL, LINK_CT_CLEAR, 1, magic,
               &ack);
}

static const stop_latch_io_t k_reset_io = {
    .ctx = NULL, .read = r_read, .resume = r_resume, .clear = r_clear,
    .refresh = r_refresh,
};

/* stop_reset_service() */
static void p_stop_reset_service(void)
{
    stop_latch_in_t in;
    memset(&in, 0, sizeof(in));
    p_reset_in(&in);
    in.hold_done = p_hold_req;
    in.hold_ms   = p_hold_ms;
    p_hold_req   = false;
    if (stop_latch_run(&p_latch, &in, &k_reset_io) == STOP_LATCH_GIVE_UP) {
        ++p_reset_give_ups;
    }
}

static void p_drain_commands(void)
{
    for (unsigned i = 0; i < 8; ++i) {
        op_t *o = &w_ops[i];
        if (o->kind == 0 || o->done || (int32_t)(T - o->at) < 0) {
            continue;
        }
        o->done = true;
        if (o->kind == OP_ARM) {
            p_pump();
            /* A pressed STOP stands until its reset (stop_latch.h): the
             * operator's hold of STOP, confirmed, just before this ARM.
             * The reset's own CLEAR is not modelled; the arm writes one. */
            if (arming_held(&p_arm)) {
                arming_stop_release(&p_arm);
            }
            arming_request_arm(&p_arm, T);
        } else if (o->kind == OP_STOP) {
            arming_stop_pressed(&p_arm);
            p_press_ms = T;
            outputs_arm(&p_out, false, T);
            p_throttle = 0;
            if (p_link_up) {
                link_msg_t a;
                (void)p_control_write(false, &a);
            }
        } else if (o->kind == OP_HOLD) {
            p_hold_req = true;
            p_hold_ms  = T;
        } else {
            p_throttle = o->value;
        }
    }
}

static void world_init(uint32_t t0)
{
    T0 = t0;
    T = t0;
    w_line = false;
    w_glitch_at = 0;
    w_hwstop = false;
    w_wire = WIRE_LOST;
    e_reset_on = e_boot_on = false;
    d_up = false;
    d_arm_edges = d_beat_disarms = d_arm_frames = 0;
    heartbeat_gen_init(&p_gen);
    arming_init(&p_arm, t0, HEARTBEAT_SETTLE_MS);
    arming_set_line_wait(&p_arm, ARMING_LINE_WAIT_MS);
    outputs_init(&p_out, t0);
    {
        stop_latch_in_t in;
        memset(&in, 0, sizeof(in));
        p_reset_in(&in);
        stop_latch_init(&p_latch, &in);
    }
    p_press_ms = 0;
    p_hold_req = false;
    p_hold_ms = 0;
    p_reset_reads = p_reset_clears = p_reset_resumes = p_reset_give_ups = 0;
    p_first_read_at = p_resume_at = 0;
    d_status_armed = false;
    (void)outputs_set_role(&p_out, P_CH_THROTTLE, OUT_ROLE_THROTTLE);
    p_throttle = 0;
    p_link_up = false;
    p_endpoints_hold = false;
    p_last_poll = t0;
    w_unanswered = 0;
    p_link_is_up = p_link_quiet = false;
    p_stops_served = 0;
    p_far_end_stops = p_arm_refused = p_arm_acked = p_arm_gave_up = 0;
    p_arm_unanswered = 0;
    p_quiet_release = p_quiet_clear = p_quiet_frame = 0;
    p_write_quiet = p_stop_seen = p_any_quiet = false;
    p_poll_stage = p_any_quiet_stage = 0;
    p_servo_next = t0;
    p_beat_was = false;
    p_beat_off_at = t0;
    p_last_off_ms = 0;
    memset(w_slow_ms, 0, sizeof(w_slow_ms));
    p_arm_expired = 0;
    p_clear_sent = 0;
    p_extra_at = p_extra_ms = 0;
    p_touch_out_at = p_touch_out_ms = 0;
    p_keepalive_last = p_keepalive_gap = 0;
    memset(w_ops, 0, sizeof(w_ops));
}

static void run_until(uint32_t end)
{
    end += T0;
    while ((int32_t)(T - end) < 0) {
        p_pump();
        p_service_arming();
        p_stop_reset_service();
        p_drain_commands();
        if (p_extra_ms != 0u && (int32_t)(T - p_extra_at) >= 0) {
            const uint32_t ms = p_extra_ms;
            p_extra_ms = 0;
            wait_pumping(ms);
        }
        if (w_services && p_link_up && (int32_t)(T - p_servo_next) >= 0) {
            /* servo_link_service(): a held position, written again every
             * 100ms, ahead of the poll. */
            link_msg_t sv;
            p_servo_next = T + 100u;
            p_poll_stage = 5;
            (void)xchg(LINK_OP_READ, LINK_PAGE_CONTROL, 0, 1, NULL, &sv);
            p_poll_stage = 0;
        }
        p_poll_far_end();
        sleep_ms(5u + p_pass_work_ms);
    }
}

/* Armed at 1s, 70% at 1.5s: the run every scenario below starts from. */
static void armed_at_70(uint32_t t0, wire_t wire)
{
    world_init(t0);
    w_wire = wire;
    d_boot();
    op_at(0, 1000, OP_ARM, 0);
    op_at(1, 1500, OP_THROTTLE, 7000);
}

static bool d_drives_70(void)
{
    return outputs_driving(&d_bank) && outputs_actual(&d_bank, 0) == 700u;
}

/* The IOmcu restarts at @p reset_at for @p down_ms.  Returns true
 * when it began driving a second time. */
static bool restart_rearms(uint32_t t0, uint32_t reset_at, uint32_t down_ms,
                           wire_t wire)
{
    armed_at_70(t0, wire);
    e_reset_at = t0 + reset_at;
    e_boot_at  = t0 + reset_at + down_ms;
    e_reset_on = e_boot_on = true;
    /* Looked at 100ms ahead: a pass can run a few milliseconds past the
     * time it is asked to stop at. */
    run_until(reset_at - 100u);
    const bool ran = d_drives_70() && d_arm_edges == 1u;
    run_until(reset_at + down_ms + 6000u);
    return !ran || d_arm_edges != 1u || outputs_driving(&d_bank);
}

static const uint32_t k_downs[] = { 5, 30, 50, 60, 300, 1000, 5000 };
#define N_DOWNS (sizeof(k_downs) / sizeof(k_downs[0]))

TEST_CASE(the_power_up_arm_is_taken_on_the_first_hold)
{
    for (p_pass_work_ms = 0; p_pass_work_ms <= 4u; ++p_pass_work_ms) {
        armed_at_70(0, WIRE_LOST);
        run_until(900);
        /* Before any arm: the supply's ON is taken, STATUS is clean. */
        CHECK(safety_gate_supply_ok(&d_beat, &d_dev));
        uint16_t state = 0xFFFFu, faults = 0xFFFFu;
        safety_gate_status(&d_beat, &d_dev, d_control, &state, &faults);
        CHECK_EQ(state, LINK_STATE_IDLE);
        CHECK_EQ(faults, 0);
        CHECK(link_dev_arm_latched(&d_dev));
        run_until(3000);
        CHECK(d_drives_70());
        CHECK_EQ(d_arm_edges, 1);
        CHECK_EQ(p_clear_sent, 1);
        CHECK_EQ(p_arm_acked, 1);
        CHECK_EQ(p_arm_refused, 0);
        CHECK_EQ(p_arm_gave_up, 0);
        CHECK_EQ(p_far_end_stops, 0);
    }
    p_pass_work_ms = 0;
}

TEST_CASE(a_restarted_coprocessor_is_not_armed_again)
{
    static const wire_t wires[] = { WIRE_LOST, WIRE_BUS_OFF, WIRE_RETX };
    for (unsigned w = 0; w < 3u; ++w) {
        for (unsigned i = 0; i < N_DOWNS; ++i) {
            unsigned rearmed = 0, unlatched = 0;
            for (uint32_t ph = 0; ph < 55u; ++ph) {
                rearmed += restart_rearms(0, 3000u + ph, k_downs[i], wires[w]);
                /* And the panel holds a stop with its command at zero. */
                unlatched += !(arming_stopped(&p_arm)
                               && !outputs_armed(&p_out) && p_throttle == 0u
                               && p_far_end_stops == 1u && p_clear_sent == 1u);
            }
            if (rearmed != 0u || unlatched != 0u) {
                T_FAIL("wire %u, %u ms down: re-armed in %u of 55 reset "
                       "phases, panel not stopped in %u",
                       w, (unsigned)k_downs[i], rearmed, unlatched);
            }
        }
    }
}

TEST_CASE(a_restart_across_the_tick_wrap_is_not_armed_again)
{
    /* The reset at 3000ms after a start 2800ms before the wrap: the
     * outage, the panel's 1000ms timeout and its 1Hz probe all span it. */
    for (unsigned i = 0; i < N_DOWNS; ++i) {
        unsigned rearmed = 0;
        for (uint32_t ph = 0; ph < 55u; ph += 6u) {
            rearmed += restart_rearms(0u - 2800u, 3000u + ph, k_downs[i],
                                      WIRE_LOST);
            rearmed += restart_rearms(0u - 3400u, 3000u + ph, k_downs[i],
                                      WIRE_RETX);
        }
        CHECK_EQ(rearmed, 0);
    }
}

TEST_CASE(either_end_alone_holds_a_restart_it_can_see)
{
    /* A panel without the link-edge rule: the IOmcu's start latch
     * refuses the ARM written again, at every outage and wire. */
    w_panel_ignores_link_edges = true;
    unsigned rearmed = 0;
    for (unsigned i = 0; i < N_DOWNS; ++i) {
        for (uint32_t ph = 0; ph < 55u; ph += 2u) {
            rearmed += restart_rearms(0, 3000u + ph, k_downs[i], WIRE_LOST);
            rearmed += restart_rearms(0, 3000u + ph, k_downs[i], WIRE_RETX);
        }
    }
    CHECK_EQ(rearmed, 0);
    w_panel_ignores_link_edges = false;

    /* An IOmcu that starts unlatched: the panel's stop on the
     * link-down edge holds every outage the panel notices -- 60ms and
     * longer with a lost or failed request. */
    w_dev_starts_unlatched = true;
    rearmed = 0;
    for (unsigned i = 3; i < N_DOWNS; ++i) {
        for (uint32_t ph = 0; ph < 55u; ph += 2u) {
            rearmed += restart_rearms(0, 3000u + ph, k_downs[i], WIRE_LOST);
            rearmed += restart_rearms(0, 3000u + ph, k_downs[i], WIRE_BUS_OFF);
        }
    }
    CHECK_EQ(rearmed, 0);
    w_dev_starts_unlatched = false;
}

/* Armed with no link at 1s and at 70% from 1.5s; an IOmcu is
 * powered at 4s. */
static void sim_then_power(void)
{
    world_init(0);
    w_wire = WIRE_BUS_OFF;
    op_at(0, 1000, OP_ARM, 0);
    op_at(1, 1500, OP_THROTTLE, 7000);
    e_boot_at = 4000;
    e_boot_on = true;
    run_until(3900);
}

TEST_CASE(a_bank_armed_with_no_link_arms_no_far_end_that_appears)
{
    sim_then_power();
    CHECK(outputs_armed(&p_out));            /* the simulator runs */
    CHECK_EQ(p_throttle, 7000);
    run_until(9000);
    CHECK(p_link_up);
    CHECK_EQ(d_arm_edges, 0);
    CHECK_EQ(d_arm_frames, 0);               /* never even asked */
    CHECK_EQ(p_clear_sent, 0);
    CHECK(!outputs_armed(&p_out));
    CHECK_EQ(p_throttle, 0);
    CHECK(arming_stopped(&p_arm));
    CHECK_EQ(p_far_end_stops, 1);

    /* The panel's rule off: asked once, refused by the start latch. */
    w_panel_ignores_link_edges = true;
    sim_then_power();
    run_until(9000);
    w_panel_ignores_link_edges = false;
    CHECK_EQ(d_arm_edges, 0);
    CHECK_EQ(d_arm_frames, 1);
    CHECK(arming_stopped(&p_arm));
    CHECK(!outputs_armed(&p_out));

    /* The IOmcu's latch off: the panel's rule alone. */
    w_dev_starts_unlatched = true;
    sim_then_power();
    run_until(9000);
    w_dev_starts_unlatched = false;
    CHECK_EQ(d_arm_edges, 0);
    CHECK_EQ(d_arm_frames, 0);

    /* And an operator's arm afterwards is taken: CLEAR, then ARM. */
    sim_then_power();
    op_at(2, 9000, OP_ARM, 0);
    run_until(10000);
    CHECK_EQ(d_arm_edges, 1);
    CHECK_EQ(p_clear_sent, 1);
    CHECK(outputs_driving(&d_bank));
    CHECK_EQ(outputs_actual(&d_bank, 0), 0);  /* from nothing */
}

TEST_CASE(a_pulled_cable_stops_the_panel_and_arms_nothing_on_return)
{
    /* The IOmcu keeps running; the panel's sends fail for 300ms. */
    armed_at_70(0, WIRE_BUS_OFF);
    run_until(3000);
    CHECK(d_drives_70());
    d_up = false;                            /* frames stop arriving... */
    uint32_t until = T + 300u;
    while ((int32_t)(T - until) < 0) {
        p_pump();
        p_service_arming();
        p_poll_far_end();
        for (unsigned i = 0; i < 5u; ++i) {  /* ...and its passes go on */
            ++T;
            (void)d_pass(NULL, NULL);
        }
    }
    CHECK(d_dev.failsafe);
    CHECK(!outputs_driving(&d_bank));
    CHECK(arming_stopped(&p_arm));           /* on the link-down edge */
    CHECK(!outputs_armed(&p_out));
    CHECK_EQ(p_throttle, 0);
    CHECK(!arming_heartbeat(&p_arm, T));
    d_up = true;
    const unsigned frames = d_arm_frames;
    run_until(8000);
    CHECK(p_link_up);
    CHECK_EQ(d_arm_edges, 1);
    CHECK_EQ(d_arm_frames, frames);          /* no ARM = 1 after the return */
    CHECK_EQ(p_far_end_stops, 1);
}

TEST_CASE(a_heartbeat_glitch_stays_disarmed_until_clear)
{
    /* One panel pass at 3000ms made longer, which stretches the interval
     * between two writes of ARM = 1 to 52, 98 and 123ms. */
    static const uint32_t extra[]    = { 0, 76, 101 };
    static const uint32_t interval[] = { 52, 98, 123 };
    for (unsigned i = 0; i < 3u; ++i) {
        unsigned rearmed = 0, disarmed = 0, unlatched = 0;
        uint32_t gap = 0;
        for (uint32_t at = 2900u; at < 3100u; ++at) {
            armed_at_70(0, WIRE_LOST);
            w_glitch_at = at;
            p_extra_at = 3000u;
            p_extra_ms = extra[i];
            run_until(2800);
            const bool ran = d_drives_70();
            run_until(5000);
            if (p_keepalive_gap > gap) {
                gap = p_keepalive_gap;
            }
            if (d_beat_disarms == 0u) {
                /* The inverted sample closed two good intervals. */
                rearmed += !(ran && d_drives_70() && d_arm_edges == 1u);
                continue;
            }
            ++disarmed;
            rearmed += !ran || d_arm_edges != 1u || outputs_driving(&d_bank);
            unlatched += !(arming_stopped(&p_arm) && !outputs_armed(&p_out)
                           && p_throttle == 0u && p_clear_sent == 1u);
        }
        CHECK_EQ(gap, interval[i]);
        CHECK(disarmed >= 150u);
        CHECK_EQ(rearmed, 0);
        CHECK_EQ(unlatched, 0);
    }

    /* And the operator's next arm is taken. */
    armed_at_70(0, WIRE_LOST);
    w_glitch_at = 3012u;
    p_extra_at = 3000u;
    p_extra_ms = 101u;
    op_at(2, 6000, OP_ARM, 0);
    run_until(5900);
    CHECK_EQ(d_beat_disarms, 1);
    CHECK(!outputs_driving(&d_bank));
    CHECK(link_dev_arm_latched(&d_dev));
    run_until(7000);
    CHECK_EQ(d_arm_edges, 2);
    CHECK_EQ(p_clear_sent, 2);
    CHECK_EQ(p_arm_refused, 0);
    CHECK(outputs_driving(&d_bank));
    CHECK_EQ(outputs_actual(&d_bank, 0), 0);
}

TEST_CASE(the_first_arm_after_a_stop_is_taken)
{
    /* A pass of 5 to 9ms, the hold completing at each of 110 phases. */
    for (p_pass_work_ms = 0; p_pass_work_ms <= 4u; ++p_pass_work_ms) {
        unsigned refused = 0, not_armed = 0;
        uint32_t slowest = 0;
        for (uint32_t ph = 0; ph < 110u; ++ph) {
            armed_at_70(0, WIRE_LOST);
            op_at(2, 3000, OP_STOP, 0);
            op_at(3, 6000u + ph, OP_ARM, 0);
            run_until(5990);
            const bool stopped = !outputs_driving(&d_bank)
                                 && link_dev_arm_latched(&d_dev);
            uint32_t took = 0;
            while (!outputs_driving(&d_bank) && took < 1000u) {
                run_until(6000u + ph + took);
                took += 5u;
            }
            if (took > slowest) {
                slowest = took;
            }
            refused += p_arm_refused + p_arm_gave_up;
            not_armed += !(stopped && outputs_driving(&d_bank)
                           && d_arm_edges == 2u && p_arm_acked == 2u
                           && p_clear_sent == 2u);
        }
        if (refused != 0u || not_armed != 0u) {
            T_FAIL("pass %u ms: refused %u, not armed %u of 110",
                   (unsigned)(5u + p_pass_work_ms), refused, not_armed);
        }
        /* Inside the bound, with room: settle plus wait is 300ms. */
        CHECK(slowest <= 200u);
    }
    p_pass_work_ms = 0;
}

TEST_CASE(a_link_that_goes_while_an_arm_waits_is_a_stop)
{
    /* STOP at 3s, the hold completes at 6s, and the IOmcu goes down
     * for 3s somewhere between 100ms before the hold and the end of the
     * wait: every 5ms, and every millisecond from 6090 to 6150ms, where
     * the question about the line, the CLEAR and the frame that arms are
     * on the wire.  An exchange nobody answers has waited 1000ms, past
     * the bound: that is a link lost, not an arm given up or refused. */
    static const wire_t wires[] = { WIRE_LOST, WIRE_BUS_OFF, WIRE_RETX };
    for (unsigned w = 0; w < 3u; ++w) {
        unsigned gave_up = 0, not_stopped = 0, armed = 0, unanswered = 0;
        unsigned release = 0, clear = 0, frame = 0;
        for (uint32_t at = 5900u; at <= 6300u;
             at += (at >= 6090u && at < 6150u) ? 1u : 5u) {
            armed_at_70(0, wires[w]);
            op_at(2, 3000, OP_STOP, 0);
            op_at(3, 6000, OP_ARM, 0);
            e_reset_at = at;
            e_boot_at = at + 3000u;
            e_reset_on = e_boot_on = true;
            run_until(at + 2500u);
            gave_up += p_arm_gave_up;
            /*
             * Two ends, by which pass found the link gone.  The poll,
             * before the hold completed: the panel arms its own bank with
             * no link, the simulated bench.  Anything later -- the question
             * about the line, the CLEAR, the frame that arms, the poll
             * after the arm was taken: a stop, the heartbeat withheld.
             * The IOmcu refuses nothing here, so no arm ends refused.
             */
            const bool idle = !outputs_armed(&p_out) && !p_arm.arming
                              && !p_arm.armed;
            const bool sim = outputs_armed(&p_out) && !p_link_up
                             && p_clear_sent == 1u;
            const bool stopped = idle && arming_stopped(&p_arm)
                                 && !arming_heartbeat(&p_arm, T);
            not_stopped += !(sim || stopped) || p_arm_refused != 0u;
            unanswered += p_arm_unanswered;
            release += p_quiet_release;
            clear += p_quiet_clear;
            frame += p_quiet_frame;
            /* And when the IOmcu is back, neither end is armed. */
            const unsigned edges = d_arm_edges;
            run_until(at + 9000u);
            armed += d_arm_edges != edges || outputs_driving(&d_bank)
                     || outputs_armed(&p_out);
        }
        if (gave_up != 0u || not_stopped != 0u || armed != 0u) {
            T_FAIL("wire %u: given up %u, not stopped %u, armed after the "
                   "return %u", w, gave_up, not_stopped, armed);
        }
        /* The sweep did put the reset under each exchange of the arm, and
         * each of them ended in the stop counted above. */
        CHECK(release >= 1u);
        CHECK(clear >= 1u);
        CHECK(frame >= 1u);
        CHECK_EQ(unanswered, release + clear + frame);
    }
}

TEST_CASE(an_arm_the_far_end_never_trusts_is_given_up_latched)
{
    /* The line is cut at the IOmcu: it reads low whatever the panel
     * drives. */
    armed_at_70(0, WIRE_LOST);
    op_at(2, 3000, OP_STOP, 0);
    run_until(5000);
    CHECK(link_dev_arm_latched(&d_dev));
    /* The STOP's reset first, as p_drain_commands() models it. */
    arming_stop_release(&p_arm);
    arming_request_arm(&p_arm, T);
    const uint32_t asked = T;
    while (p_arm_gave_up == 0u && (uint32_t)(T - asked) < 2000u) {
        p_pump();
        w_line = false;                      /* the cut */
        p_service_arming();
        p_poll_far_end();
        sleep_ms(5);
    }
    CHECK_EQ(p_arm_gave_up, 1);
    CHECK((uint32_t)(T - asked) >= HEARTBEAT_SETTLE_MS + ARMING_LINE_WAIT_MS);
    CHECK((uint32_t)(T - asked) < HEARTBEAT_SETTLE_MS + ARMING_LINE_WAIT_MS
                                  + 20u);
    CHECK_EQ(p_clear_sent, 1);               /* the first arm's, no second */
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK(!p_arm.armed);
    CHECK(!outputs_armed(&p_out));
    CHECK_EQ(d_arm_edges, 1);
}

TEST_CASE(a_touch_outage_disarms_and_the_next_arm_is_taken)
{
    static const uint32_t outs[] = { 499, 500, 501, 600, 1000 };
    for (unsigned i = 0; i < 5u; ++i) {
        armed_at_70(0, WIRE_LOST);
        p_touch_out_at = 3000u;
        p_touch_out_ms = outs[i];
        op_at(2, 6000, OP_ARM, 0);
        run_until(5900);
        /* ARMING_TOUCH_DEAD_MS is counted from the last answer, which is
         * the pump before the outage: up to 5ms earlier. */
        const bool disarmed = !outputs_driving(&d_bank);
        if (outs[i] >= 501u) {
            CHECK(disarmed);
            CHECK(!outputs_armed(&p_out));
            CHECK_EQ(p_throttle, 0);
        }
        if (outs[i] <= 494u) {
            CHECK(!disarmed);
        }
        /* The supply's ON is taken again with no arm in between. */
        CHECK(safety_gate_supply_ok(&d_beat, &d_dev));
        run_until(7000);
        CHECK(outputs_driving(&d_bank));
        CHECK_EQ(p_arm_refused, 0);
        CHECK_EQ(p_arm_gave_up, 0);
        CHECK_EQ(p_far_end_stops, 0);
        if (disarmed) {
            CHECK_EQ(d_arm_edges, 2);
            CHECK_EQ(outputs_actual(&d_bank, 0), 0);
        }
    }
}

TEST_CASE(a_keep_alive_nobody_answers_stops_the_panel_in_that_poll)
{
    /* Armed at 70%.  The poll's read is answered and the IOmcu goes
     * down under the write of ARM and THROTTLE that follows it.  That poll
     * has failed: the stop is latched in it, not at the next poll's
     * timeout a second later. */
    static const wire_t wires[] = { WIRE_LOST, WIRE_BUS_OFF, WIRE_RETX };
    for (unsigned w = 0; w < 3u; ++w) {
        unsigned hit = 0, late = 0, armed = 0;
        for (uint32_t ph = 0; ph < 110u; ++ph) {
            armed_at_70(0, wires[w]);
            e_reset_at = 3000u + ph;
            e_boot_at = e_reset_at + 3000u;
            e_reset_on = e_boot_on = true;
            run_until(3000u + ph + 2500u);
            if (p_write_quiet) {
                ++hit;
                late += !(p_stop_seen
                          && (uint32_t)(p_stop_at - p_write_quiet_at) <= 5u
                          && arming_stopped(&p_arm) && !outputs_armed(&p_out)
                          && p_throttle == 0u
                          && !arming_heartbeat(&p_arm, T));
            }
            run_until(3000u + ph + 9000u);
            armed += d_arm_edges != 1u || outputs_driving(&d_bank)
                     || outputs_armed(&p_out);
        }
        CHECK(hit >= 1u);
        CHECK_EQ(late, 0);
        CHECK_EQ(armed, 0);
    }
}

TEST_CASE(any_exchange_nobody_answers_stops_an_armed_panel_at_once)
{
    /* Armed at 70%; the IOmcu goes down at each millisecond of two
     * poll periods.  Whichever exchange is the first to end unanswered --
     * the poll's read, its write, a page service after the write, the
     * status read after the poll, the servo refresh ahead of the next --
     * the stop is latched as that exchange ends: not a pass later, behind
     * whatever else the pass sends, and not at the next poll's timeout. */
    static const wire_t wires[] = { WIRE_LOST, WIRE_BUS_OFF, WIRE_RETX };
    w_services = true;
    for (unsigned w = 0; w < 3u; ++w) {
        unsigned late = 0, armed = 0, missed = 0;
        unsigned stage[6] = { 0, 0, 0, 0, 0, 0 };
        for (uint32_t ph = 0; ph < 110u; ++ph) {
            armed_at_70(0, wires[w]);
            e_reset_at = 3000u + ph;
            e_boot_at = e_reset_at + 3000u;
            e_reset_on = e_boot_on = true;
            run_until(3000u + ph + 2500u);
            missed += !p_any_quiet;
            ++stage[p_any_quiet_stage];
            late += !(p_stop_seen
                      && p_stop_at == p_any_quiet_at
                      && arming_stopped(&p_arm) && !outputs_armed(&p_out)
                      && p_throttle == 0u && !arming_heartbeat(&p_arm, T));
            run_until(3000u + ph + 9000u);
            armed += d_arm_edges != 1u || outputs_driving(&d_bank)
                     || outputs_armed(&p_out);
        }
        CHECK_EQ(missed, 0);
        CHECK_EQ(late, 0);
        CHECK_EQ(armed, 0);
        /* Each of the four was the first in some phase. */
        CHECK(stage[1] >= 1u);
        CHECK(stage[2] >= 1u);
        CHECK(stage[3] >= 1u);
        CHECK(stage[4] >= 1u);
        CHECK(stage[5] >= 1u);
    }
    w_services = false;
}

/* STOP at 3s, the hold completes at 6s, and the answers to the servo
 * release, the CLEAR and the frame that arms come that many ms late. */
static void slow_handshake(uint32_t release_ms, uint32_t clear_ms,
                           uint32_t frame_ms)
{
    armed_at_70(0, WIRE_LOST);
    op_at(2, 3000, OP_STOP, 0);
    op_at(3, 6000, OP_ARM, 0);
    run_until(5990);
    w_slow_ms[1] = release_ms;
    w_slow_ms[2] = clear_ms;
    w_slow_ms[3] = frame_ms;
}

TEST_CASE(a_slow_handshake_is_given_up_at_the_deadline_and_left_latched)
{
    /* Answered 20ms late: inside the deadline, and the arm is taken. */
    for (int st = 1; st <= 3; ++st) {
        slow_handshake(st == 1 ? 20u : 0u, st == 2 ? 20u : 0u,
                       st == 3 ? 20u : 0u);
        run_until(7000);
        CHECK_EQ(p_arm_expired, 0);
        CHECK_EQ(p_arm_acked, 2);
        CHECK(outputs_driving(&d_bank));
    }

    /* The servo release answered 250ms late: past the deadline before
     * CLEAR.  No CLEAR, no frame; the IOmcu's latch was never
     * released; the panel is disarmed with no stop, and the next hold
     * arms. */
    slow_handshake(250u, 0u, 0u);
    op_at(4, 9000, OP_ARM, 0);
    run_until(8000);
    CHECK_EQ(p_arm_expired, 1);
    CHECK_EQ(p_clear_sent, 1);
    CHECK_EQ(d_arm_edges, 1);
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK(!outputs_armed(&p_out));
    CHECK(!p_arm.armed);
    CHECK(!arming_stopped(&p_arm));
    CHECK_EQ(p_arm_refused, 0);
    run_until(10000);
    CHECK_EQ(d_arm_edges, 2);
    CHECK(outputs_driving(&d_bank));

    /* The release answered 100ms late and the CLEAR 150ms: past the
     * deadline before the frame, with the IOmcu's link watchdog not
     * yet at its 200ms.  No frame is written.  The CLEAR released the IOmcu's latch; the
     * panel's stop withholds the heartbeat and the IOmcu sets it
     * again within HEARTBEAT_MAX_GAP_MS of the last edge. */
    slow_handshake(100u, 150u, 0u);
    op_at(4, 9000, OP_ARM, 0);
    const unsigned frames = d_arm_frames;
    while (p_arm_expired == 0u && (int32_t)(T - (T0 + 8000u)) < 0) {
        run_until((T - T0) + 1u);
    }
    CHECK_EQ(p_arm_expired, 1);
    CHECK_EQ(p_clear_sent, 2);
    CHECK_EQ(d_arm_frames, frames);
    CHECK(!link_dev_arm_latched(&d_dev));        /* released by the CLEAR */
    CHECK(arming_stopped(&p_arm));
    CHECK(!arming_heartbeat(&p_arm, T));
    CHECK(!outputs_armed(&p_out));
    const uint32_t gave_up = T;
    while (!link_dev_arm_latched(&d_dev)
           && (uint32_t)(T - gave_up) < 1000u) {
        run_until((T - T0) + 1u);
    }
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK((uint32_t)(T - gave_up) <= HEARTBEAT_MAX_GAP_MS + 10u);
    CHECK_EQ(d_arm_edges, 1);
    CHECK(!outputs_driving(&d_bank));
    run_until(10000);
    CHECK_EQ(d_arm_edges, 2);                    /* the next hold */
    CHECK(outputs_driving(&d_bank));

    /* The release answered 100ms late and the frame that arms 150ms:
     * written inside the deadline, acknowledged past it.  The bound does
     * not reach that: the IOmcu has taken the frame and the bench is
     * armed, at rest. */
    slow_handshake(100u, 0u, 150u);
    run_until(7000);
    CHECK_EQ(p_arm_expired, 0);
    CHECK_EQ(p_arm_acked, 2);
    CHECK(outputs_driving(&d_bank));
    CHECK_EQ(outputs_actual(&d_bank, 0), 0);
    CHECK_EQ(p_throttle, 0);
}

/*
 * A role ARM in the register with the gate unable to arm reports no roles:
 * the answer to the outputs is "none", not what the register says.
 */
/* Armed at 70%, STOP pressed at 3s, its reset's hold completing at 5s. */
static void stop_then_hold(uint32_t t0)
{
    armed_at_70(t0, WIRE_LOST);
    op_at(2, 3000, OP_STOP, 0);
    op_at(3, 5000, OP_HOLD, 0);
}

TEST_CASE(a_reset_over_the_wire_completes_on_an_iomcu_that_confirms)
{
    stop_then_hold(0);
    run_until(2900);
    CHECK(d_drives_70());
    /* The STOP: the line withheld, the IOmcu off and latched. */
    run_until(4990);
    CHECK(!outputs_driving(&d_bank));
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK(!d_beat.alive);
    CHECK(arming_held(&p_arm));
    CHECK_EQ(p_reset_reads, 0u);
    run_until(8000);
    /* The reset ran to its end with the link up all along. */
    CHECK(p_link_up);
    CHECK_EQ(stop_latch_state(&p_latch), STOP_LATCH_UNLATCHED);
    CHECK_EQ(stop_latch_resets(&p_latch), 1u);
    CHECK(!arming_held(&p_arm));
    CHECK(!arming_stopped(&p_arm));
    /* Read before the heartbeat went again, and 500ms or more after the
     * STOP; CLEAR once, after it. */
    CHECK(p_reset_reads >= 1u);
    CHECK_EQ(p_reset_resumes, 1u);
    CHECK((int32_t)(p_resume_at - p_first_read_at) > 0);
    CHECK((uint32_t)(p_resume_at - T0) >= 3000u + STOP_LATCH_FLOOR_MS);
    CHECK_EQ(p_reset_clears, 1u);
    /* The IOmcu trusts the line again and its latch is released; nothing
     * drives and nothing is armed. */
    CHECK(d_beat.alive);
    CHECK(!link_dev_arm_latched(&d_dev));
    CHECK(!outputs_driving(&d_bank));
    CHECK(!outputs_armed(&p_out));
    CHECK_EQ(d_arm_edges, 1u);
    CHECK_EQ(p_reset_give_ups, 0u);
}

TEST_CASE(a_reset_over_the_wire_gives_up_on_an_iomcu_that_never_confirms)
{
    stop_then_hold(0);
    run_until(4990);
    CHECK(link_dev_arm_latched(&d_dev));
    d_status_armed = true;
    run_until(10000);
    CHECK(p_link_up);
    CHECK_EQ(p_reset_give_ups, 1u);
    CHECK_EQ(stop_latch_state(&p_latch), STOP_LATCH_LATCHED);
    /* Asked every 50ms for 2000ms, then left: the latch and the withheld
     * line stand, and no CLEAR went. */
    CHECK(p_reset_reads >= 35u && p_reset_reads <= 45u);
    CHECK_EQ(p_reset_resumes, 0u);
    CHECK_EQ(p_reset_clears, 0u);
    CHECK(arming_held(&p_arm));
    CHECK(!d_beat.alive);
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK(!outputs_driving(&d_bank));
}

TEST_CASE(a_gate_that_may_not_arm_reports_no_roles)
{
    gate_init(0);
    g_control[LINK_CT_ARM] = LINK_ARM_THROTTLE;
    g_dev.last_request_ms = 1u;
    g_dev.heard = true;
    safety_gate_t g = safety_gate_step(&g_beat, false, &g_dev, g_control, 1u);
    CHECK(!g.arm);
    CHECK_EQ(g.roles, 0u);

    gate_init(0);
    (void)gate_run(1, 200);
    (void)gate_write(LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
    CHECK_EQ(gate_write(LINK_CT_ARM, LINK_ARM_SURFACE), 0u);
    g = gate_run(200, 301);
    CHECK(g.arm);
    CHECK_EQ(g.roles, LINK_ARM_SURFACE);
}

/* The STATUS fault bitmap as the IOmcu would answer a read now. */
static uint16_t d_faults(void)
{
    uint16_t state = 0u, faults = 0u;
    safety_gate_status(&d_beat, &d_dev, d_control, &state, &faults);
    return faults;
}

/* Runs on from @p from, a pass at a time, up to @p end, and returns the
 * first time the IOmcu's STATUS reads without LINK_FAULT_HEARTBEAT, or 0. */
static uint32_t heartbeat_fault_clears(uint32_t from, uint32_t end)
{
    run_until(from);
    for (uint32_t t = from; t <= end; ++t) {
        run_until(t);
        if ((d_faults() & (uint16_t)LINK_FAULT_HEARTBEAT) == 0u) {
            return (uint32_t)(T - T0);
        }
    }
    return 0u;
}

TEST_CASE(a_hardware_stop_pressed_while_armed_clears_on_release)
{
    /* Armed at 70%; the button is pressed at 3s and released at 4s. */
    armed_at_70(0, WIRE_LOST);
    run_until(2990);
    CHECK(d_drives_70());
    run_until(3000);
    w_hwstop = true;
    run_until(3990);
    /* The IOmcu has failed safe and latched; the panel finished a stop
     * from the far end: its bank disarmed, the command at zero, no
     * operator's STOP standing. */
    CHECK(!outputs_driving(&d_bank));
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK((d_faults() & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u);
    CHECK_EQ(d_beat_disarms, 1u);
    CHECK_EQ(p_far_end_stops, 1u);
    CHECK(!outputs_armed(&p_out));
    CHECK_EQ(p_throttle, 0u);
    CHECK(arming_stopped(&p_arm));
    CHECK(!arming_held(&p_arm));
    /* The panel's line goes again after the window, under the button. */
    CHECK(p_beat_was);
    CHECK(p_last_off_ms >= ARMING_STOP_WITHHOLD_MS);
    CHECK(p_last_off_ms < ARMING_STOP_WITHHOLD_MS + 10u);
    const unsigned frames = d_arm_frames;   /* none after the stop */

    /* Released: the IOmcu trusts the line within five edges. */
    run_until(4000);
    w_hwstop = false;
    const uint32_t cleared = heartbeat_fault_clears(4000, 6000);
    CHECK(cleared != 0u);
    CHECK(cleared <= 4000u + HEARTBEAT_PERIOD_MS + HEARTBEAT_SETTLE_MS);
    /* And the bench stays SAFE: nothing armed again, no ARM = 1 written,
     * the IOmcu's latch and the panel's stop both stand. */
    run_until(6000);
    CHECK(d_beat.alive);
    CHECK_EQ(d_faults(), 0u);
    CHECK(!outputs_driving(&d_bank));
    CHECK_EQ(d_arm_edges, 1u);
    CHECK_EQ(d_arm_frames, frames);
    CHECK(link_dev_arm_latched(&d_dev));
    CHECK(arming_stopped(&p_arm));
    CHECK(!outputs_armed(&p_out));

    /* An ARM hold of its own arms from nothing: CLEAR, then ARM. */
    op_at(2, 6000, OP_ARM, 0);
    run_until(7000);
    CHECK_EQ(d_arm_edges, 2u);
    CHECK_EQ(p_clear_sent, 2u);
    CHECK_EQ(p_arm_refused + p_arm_gave_up, 0u);
    CHECK(outputs_driving(&d_bank));
    CHECK_EQ(outputs_actual(&d_bank, 0), 0);
}

TEST_CASE(a_hardware_stop_clears_on_release_at_every_phase_and_length)
{
    /* Pressed at each of 55 phases of the poll, held for 200ms to 2s.  The
     * fault clears within the IOmcu's five edges of the release, or of
     * the end of the panel's window when the release came inside it;
     * nothing arms again. */
    static const uint32_t holds[] = { 200, 299, 300, 301, 500, 2000 };
    unsigned late = 0, never = 0, armed = 0, not_safe = 0;
    for (unsigned h = 0; h < sizeof(holds) / sizeof(holds[0]); ++h) {
        for (uint32_t ph = 0; ph < 55u; ++ph) {
            armed_at_70(0, WIRE_LOST);
            const uint32_t press = 3000u + ph;
            const uint32_t release = press + holds[h];
            run_until(press);
            w_hwstop = true;
            run_until(release);
            w_hwstop = false;
            const uint32_t cleared =
                heartbeat_fault_clears(release, release + 3000u);
            /* The IOmcu doubts the line HEARTBEAT_MAX_GAP_MS after the
             * last edge before the press and the far-end stop lands at the
             * poll after that; the line edges again
             * ARMING_STOP_WITHHOLD_MS after the stop, a pass later at
             * most.  The IOmcu trusts it at the fifth edge after that or
             * after the release, whichever is later: one period for the
             * first edge and HEARTBEAT_SETTLE_MS for the rest. */
            const uint32_t stop_at = (uint32_t)(p_stop_at - T0);
            const uint32_t back = stop_at + ARMING_STOP_WITHHOLD_MS + 5u;
            const uint32_t from = (release > back) ? release : back;
            never += cleared == 0u || !p_stop_seen;
            late += cleared != 0u
                    && cleared > from + HEARTBEAT_PERIOD_MS
                                 + HEARTBEAT_SETTLE_MS;
            /* The stop itself: the ceiling and one poll after the press. */
            late += p_stop_seen
                    && stop_at > press + HEARTBEAT_MAX_GAP_MS + 60u;
            run_until(release + 4000u);
            armed += d_arm_edges != 1u || outputs_driving(&d_bank)
                     || outputs_armed(&p_out);
            not_safe += !(arming_stopped(&p_arm) && !arming_held(&p_arm)
                          && p_throttle == 0u);
        }
    }
    CHECK_EQ(never, 0u);
    CHECK_EQ(late, 0u);
    CHECK_EQ(armed, 0u);
    CHECK_EQ(not_safe, 0u);
}

TEST_CASE(a_hardware_stop_pressed_while_safe_clears_on_release)
{
    world_init(0);
    w_wire = WIRE_LOST;
    d_boot();
    run_until(2000);
    CHECK(p_link_up);
    CHECK_EQ(d_faults(), 0u);
    w_hwstop = true;
    run_until(3000);
    CHECK((d_faults() & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u);
    /* Nothing was armed, so the panel has nothing to stop: its line edges
     * all along. */
    CHECK_EQ(p_far_end_stops, 0u);
    CHECK(!arming_stopped(&p_arm));
    CHECK(p_beat_was);
    w_hwstop = false;
    const uint32_t cleared = heartbeat_fault_clears(3000, 4000);
    CHECK(cleared != 0u);
    CHECK(cleared <= 3000u + HEARTBEAT_PERIOD_MS + HEARTBEAT_SETTLE_MS);
    run_until(4000);
    CHECK_EQ(d_faults(), 0u);
    CHECK_EQ(d_arm_edges, 0u);
    CHECK(!outputs_driving(&d_bank));
}

int main(void)
{
    RUN(a_hold_refuses_a_nonzero_arm_and_nothing_else);
    RUN(the_end_of_a_hold_leaves_no_arm_and_no_throttle);
    RUN(a_hold_clears_the_page_on_each_edge_and_only_there);
    RUN(a_throttle_written_in_a_hold_does_not_outlive_it);
    RUN(a_port_returning_to_pwm_does_not_arm_on_an_old_ask);
    RUN(a_start_is_latched_and_reports_no_fault);
    RUN(clear_releases_the_latch_and_the_arm_is_taken);
    RUN(a_clear_written_while_the_line_was_never_alive_releases_the_latch);
    RUN(an_arm_written_while_the_line_was_never_alive_is_refused_and_latches);
    RUN(a_distrusted_heartbeat_latches_until_clear);
    RUN(a_line_not_yet_trusted_sets_no_latch_when_it_is_rejected);
    RUN(an_announced_flash_window_latches_nothing_and_refuses_nothing);
    RUN(a_silent_line_latches_at_the_ceiling_and_not_before);
    RUN(link_silence_latches_at_200_ms_across_the_wrap);
    RUN(a_refused_arm_leaves_the_latch_set);
    RUN(null_arguments_arm_nothing);
    RUN(the_pass_arms_only_on_the_gate_with_no_port_out_and_no_update);
    RUN(a_role_arm_is_passed_on_and_every_stop_takes_it_whole);
    RUN(a_bad_arm_value_latches_nothing);
    RUN(the_power_up_arm_is_taken_on_the_first_hold);
    RUN(a_restarted_coprocessor_is_not_armed_again);
    RUN(a_restart_across_the_tick_wrap_is_not_armed_again);
    RUN(either_end_alone_holds_a_restart_it_can_see);
    RUN(a_bank_armed_with_no_link_arms_no_far_end_that_appears);
    RUN(a_pulled_cable_stops_the_panel_and_arms_nothing_on_return);
    RUN(a_heartbeat_glitch_stays_disarmed_until_clear);
    RUN(the_first_arm_after_a_stop_is_taken);
    RUN(a_link_that_goes_while_an_arm_waits_is_a_stop);
    RUN(an_arm_the_far_end_never_trusts_is_given_up_latched);
    RUN(a_touch_outage_disarms_and_the_next_arm_is_taken);
    RUN(a_gate_that_may_not_arm_reports_no_roles);
    RUN(a_reset_over_the_wire_completes_on_an_iomcu_that_confirms);
    RUN(a_reset_over_the_wire_gives_up_on_an_iomcu_that_never_confirms);
    RUN(a_keep_alive_nobody_answers_stops_the_panel_in_that_poll);
    RUN(any_exchange_nobody_answers_stops_an_armed_panel_at_once);
    RUN(a_slow_handshake_is_given_up_at_the_deadline_and_left_latched);
    RUN(a_hardware_stop_pressed_while_armed_clears_on_release);
    RUN(a_hardware_stop_clears_on_release_at_every_phase_and_length);
    RUN(a_hardware_stop_pressed_while_safe_clears_on_release);
    return test_summary("safety_gate");
}
