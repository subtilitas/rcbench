/**
 * @file bench_port_glue.h
 * @brief The bench's own programming port from the SERVO screen's command to
 *        the pin, with the code of both ends: the panel's servo_link.c,
 *        prog_link.c and port_mail.c, the IOmcu's prog_port.c, outputs.c and
 *        out_render.c.  Only the PWM generator's registers are a model.
 *
 * Included before servo_rauto_kst_rig.h: that rig then takes the drive, ARMED,
 * the pulse and the position's acknowledgement from here in place of its own,
 * so a port that cannot be driven is none in the suite either.
 *
 * A pass is 10ms: the panel reads the PROG page when it is due, writes what
 * servo_link_prog_service() and servo_link_service() ask, and the IOmcu
 * renders.  Not here: the wire between them, STOP, and the pages the port has
 * no part in, which are acknowledged.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_prog.h"
#include "link_port.h"
#include "out_render.h"
#include "out_bind.h"
#include "outputs.h"
#include "port_mail.h"
#include "port_view.h"
#include "prog_link.h"
#include "prog_port.h"
#include "servo_link.h"

/** @brief The rig's switch. */
#define RA_PORT_GLUE
/** @brief A pass, ms. */
#define GLUE_PASS_MS 10u
/** @brief The GPIOs a pulse is looked for on. */
#define GLUE_PINS 48u

/** @brief Both ends and the pins. */
static struct {
    bool         on;             /* glue_up() done                        */
    uint32_t     ms;             /* the clock of both                     */
    outputs_t    bank;           /* the IOmcu's outputs                   */
    prog_port_t  page;           /* its PROG page                         */
    out_render_t hw;             /* its renderer                          */
    bool         armed;          /* the panel's ARM, as the IOmcu has it  */
    bool         quiet;          /* a programmer's session has the port   */
    uint16_t     us[GLUE_PINS];  /* the pulse on each pin, 0 none         */
    bool         bound[GLUE_PINS]; /* the generator has the pin          */
    unsigned     nacks;          /* writes of the PROG page refused       */
    prog_link_t  prog;           /* the panel's view of the page          */
    link_host_t  host;
    port_mail_t  mail;           /* its way to the screens                */
    unsigned     lose_reply;     /* so many SERVO PWM writes land, unanswered */
    unsigned     lose_write;     /* so many get lost, unanswered          */
    unsigned     busy;           /* so many are refused as busy           */
} glue;

/** @brief The carrier's programming ports, J1-1 to J1-4. */
static const uint8_t k_glue_pin[LINK_PG_PORTS_MAX] = { 0u, 13u, 14u, 15u };

/** @brief The GPIO of a SERVO PWM output the panel's view of the binding
 *         holds; 0xFF none. */
static uint8_t glue_out = 0xFFu;
/** @brief The same of the IOmcu's own binding. */
static uint8_t glue_out_iomcu = 0xFFu;

/** @brief glue_out into the panel's view of the binding.  @param b it */
static inline void glue_bind_out(outbind_t *b)
{
    for (uint8_t i = 0u; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(outbind_protos()[i].name, "SERVO PWM") == 0) {
            outbind_set_proto(b, i);
        }
    }
    CHECK(outbind_toggle(b, outbind_index_of(OUTBIND_BOARD_RBMOD, glue_out)));
}

/* ------------------------------------------------- the generator's pins */

bool out_render_hw_bind(const out_slot_t *s)
{
    glue.bound[s->pin] = true;
    return true;
}

void out_render_hw_release(const out_slot_t *s)
{
    glue.bound[s->pin] = false;
    glue.us[s->pin] = 0u;
}

bool out_render_hw_park(uint8_t pin)
{
    glue.us[pin] = 0u;
    return true;
}

void out_render_hw_unpark(uint8_t pin) { (void)pin; }

void out_render_hw_pwm(uint8_t pin, uint16_t pulse_us)
{
    CHECK(glue.bound[pin]);
    glue.us[pin] = pulse_us;
}

bool out_render_hw_pwm_stamped(uint8_t pin, uint16_t pulse_us, uint64_t *at_us)
{
    out_render_hw_pwm(pin, pulse_us);
    *at_us = (uint64_t)glue.ms * 1000u;
    return true;
}

/* No case binds one of these. */
void out_render_hw_ppm(uint8_t pin, const uint16_t *us, uint8_t n)
{
    (void)pin; (void)us; (void)n;
}
void out_render_hw_ppm_stop(uint8_t pin) { (void)pin; }
bool out_render_hw_sbus_send(uint8_t pin, const uint8_t *frame)
{
    (void)pin; (void)frame;
    return false;
}
bool out_render_hw_dshot_poll(uint8_t pin, bool edt, dshot_telem_t *t)
{
    (void)pin; (void)edt; (void)t;
    return false;
}
void out_render_hw_dshot_stop(uint8_t pin) { (void)pin; }
bool out_render_hw_dshot_wake(uint8_t pin) { (void)pin; return false; }
void out_render_hw_dshot_send(uint8_t pin, uint16_t value, bool telemetry)
{
    (void)pin; (void)value; (void)telemetry;
}
uint32_t out_render_hw_us(void) { return glue.ms * 1000u; }
uint32_t out_render_hw_ms(void) { return glue.ms; }

/* ------------------------------------------------------------- the IOmcu */

/** @brief The ports' pins as the page holds them (ports_apply() of
 *         firmware/iomcu/src/iomcu_pages.c). */
static inline void glue_bind(void)
{
    uint8_t pin[LINK_PG_PORTS_MAX];
    uint16_t hz[LINK_PG_PORTS_MAX];
    for (uint8_t i = 0u; i < LINK_PG_PORTS_MAX; ++i) {
        pin[i] = prog_port_pin(&glue.page, i);
        hz[i]  = prog_port_port_hz(&glue.page, i);
    }
    out_render_ports(&glue.hw, pin, hz,
                     (uint8_t)(~prog_port_pwm_ports(&glue.page) & 0x0Fu),
                     prog_port_dshot(&glue.page), PROG_PORT_CHANNEL0);
    prog_port_bound(&glue.page, out_render_ports_bound(&glue.hw));
}

/** @brief One exchange: a write of the PROG page is the page's to take or
 *         refuse, every other one is acknowledged. */
static bool glue_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    (void)ctx;
    link_msg_t a;
    memset(&a, 0, sizeof(a));
    a.page   = req->page;
    a.offset = req->offset;
    a.op     = LINK_OP_ACK;
    a.count  = req->count;
    memcpy(a.regs, req->regs, (size_t)req->count * sizeof(req->regs[0]));
    if (req->page == LINK_PAGE_PROG) {
        const bool pwm = req->offset >= LINK_PG_FUNC(0u)
                         && req->offset < LINK_PG_FUNC(LINK_PG_PORTS_MAX)
                         && req->regs[0] == (uint16_t)LINK_PG_FN_SERVO_PWM;
        if (pwm && glue.lose_write > 0u) {
            --glue.lose_write;
            link_host_abandon(h);
            return false;
        }
        const bool busy = pwm && glue.busy > 0u;
        glue.busy -= busy ? 1u : 0u;
        const uint8_t nack = busy ? (uint8_t)LINK_NACK_BUSY
            : prog_port_write(&glue.page, req->offset, req->count, req->regs,
                              &glue.bank, 0u, glue.quiet, glue.ms);
        if (nack != 0u) {
            a.op      = LINK_OP_NACK;
            a.count   = 1u;
            a.regs[0] = nack;
            ++glue.nacks;
        } else {
            glue_bind();
        }
        if (pwm && glue.lose_reply > 0u) {
            --glue.lose_reply;
            link_host_abandon(h);
            return false;
        }
    }
    return link_host_accept(h, &a, glue.ms, reply);
}

/** @brief A pass of the IOmcu's loop as far as the port goes (main.c). */
static inline void glue_render(void)
{
    outputs_arm_roles(&glue.bank,
                      glue.armed ? (uint8_t)(1u << OUT_ROLE_SURFACE) : 0u,
                      glue.ms);
    outputs_step(&glue.bank, glue.ms);
    out_render_ports_drive(&glue.hw,
                           glue.quiet ? 0u
                                      : (uint8_t)(prog_port_pwm(&glue.page)
                                            & out_render_ports_bound(&glue.hw)));
    out_render_service(&glue.hw, &glue.bank);
}

/* ------------------------------------------------------------- the panel */

static uint32_t glue_now(void *ctx) { (void)ctx; return glue.ms; }
static bool glue_armed(void *ctx) { (void)ctx; return glue.armed; }
static bool glue_stopped(void *ctx) { (void)ctx; return false; }
static uint32_t glue_stops(void *ctx) { (void)ctx; return 0u; }
static void glue_alert(void *ctx, servo_link_alert_t a) { (void)ctx; (void)a; }

static void glue_disarm(void *ctx, bool link_up)
{
    (void)ctx; (void)link_up;
    glue.armed = false;
}

/* An owed release refuses the ARM (ARMING_ACT_ARM, panel_arm.c). */
static void glue_arm(void *ctx, uint32_t ask)
{
    (void)ctx; (void)ask;
    glue.armed = !servo_link_release_owed();
}

static const link_port_t k_glue_port = { glue_exchange, glue_now, NULL, NULL };
static const servo_link_ctx_t k_glue_ctx = {
    .host = &glue.host, .port = &k_glue_port, .prog = &glue.prog,
    .armed = glue_armed, .stopped = glue_stopped, .alert = glue_alert,
    .disarm = glue_disarm, .stop_count = glue_stops,
    .arm_surfaces = glue_arm,
};

static bool glue_post(uint8_t seq, uint8_t port, prog_link_ask_kind_t kind,
                      uint16_t value)
{
    return port_mail_post(&glue.mail, seq, port, kind, value);
}

/** @brief The carrier's IOmcu after its start, and the panel's link to it.
 *         The ports are at FUNC NONE; a SERVO PWM output of the binding is on
 *         channel 0.
 *  @param now   The clock, ms. */
static inline void glue_up(uint32_t now)
{
    const uint8_t out = glue_out_iomcu;
    memset(&glue, 0, sizeof(glue));
    glue.on = true;
    glue.ms = now;
    outputs_init(&glue.bank, now);
    out_render_init(&glue.hw);
    if (out != 0xFFu) {
        const out_slot_t s = { .driver = OUT_DRIVER_PWM, .first_channel = 0u,
                               .channels = 1u, .pin = out, .rate_hz = 50u };
        CHECK(outputs_configure(&glue.bank, 0u, &s));
        static const uint16_t rate[OUT_MAX_SLOTS] = { 50u };
        out_render_apply(&glue.hw, &glue.bank, rate, 0xFFFFu);
    }
    prog_port_init(&glue.page, LINK_PG_PORTS_MAX);
    for (unsigned n = 0u; n < LINK_PG_PORTS_MAX; ++n) {
        const uint16_t none = (uint16_t)LINK_PG_FN_NONE, pin = k_glue_pin[n];
        CHECK_EQ(prog_port_write(&glue.page, LINK_PG_FUNC(n), 1u, &none,
                                 &glue.bank, 0u, false, now), 0u);
        CHECK_EQ(prog_port_write(&glue.page, LINK_PG_REG(n, LINK_PG_PIN), 1u,
                                 &pin, &glue.bank, 0u, false, now), 0u);
    }
    glue_bind();
    link_host_init(&glue.host, now);
    prog_link_init(&glue.prog);
    servo_link_init(&k_glue_ctx);
    servo_link_came_up(LINK_MINOR_RBMOD_PORTS);
    servo_link_binding(out != 0xFFu ? 1u : 0u, true);
    prog_link_came_up(&glue.prog, LINK_MINOR_RBMOD_PORTS);
    port_view_set_ask(glue_post);
}

/** @brief What the control task and the IOmcu do up to @p now.
 *  @param now    The clock, ms.
 *  @param target What the screen wants: 1 + the port.
 *  @param pwm    And its pulse.
 *  @param held   A programmer's session has the port. */
static inline void glue_run(uint32_t now, uint8_t target, bool pwm, bool held)
{
    if (!glue.on || (int32_t)(now - glue.ms) < 0) {
        glue_up(now);
    }
    glue.quiet = held;
    prog_link_hold(&glue.prog, held);
    while ((int32_t)(now - glue.ms) >= (int32_t)GLUE_PASS_MS) {
        glue.ms += GLUE_PASS_MS;
        prog_link_want(&glue.prog, target, pwm);
        if (prog_link_read_due(&glue.prog, glue.ms)) {
            uint16_t r[LINK_PG_REGS];
            prog_port_read(&glue.page, 0u, (uint8_t)LINK_PG_REGS, r);
            prog_link_read(&glue.prog, r, glue.ms);
        }
        servo_link_prog_service();
        servo_link_service(true);
        port_mail_publish(&glue.mail, &glue.prog);
        glue_render();
    }
    port_mail_to_view(&glue.mail);
}

/** @brief The pins that carry a pulse.  @return bit n: GPIO n */
static inline uint64_t glue_pulsing(void)
{
    uint64_t m = 0u;
    for (unsigned n = 0u; n < GLUE_PINS; ++n) {
        m |= glue.us[n] != 0u ? (uint64_t)1u << n : 0u;
    }
    return m;
}
