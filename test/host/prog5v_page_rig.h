/**
 * @file
 * @brief The ports' 5V of the rbmod carrier as three tasks have it, around
 *         servo_rauto_kst_rig.h: the IOmcu's PROG_SUPPLY page (prog_supply.h)
 *         under the KST port, the control task's end of it
 *         (prog_supply_link.h), a write every 10ms and a read every
 *         PROG_SUPPLY_LINK_READ_MS, and the render loop's frame every 20ms with
 *         the PROG 5V box's command and what the control task published
 *         (prog5v_box.h).
 *
 * The servo is powered by that 5V.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_rauto_kst_rig.h"
#include "overview_screen.h"
#include "prog_supply_link.h"
#include "link_pages_supply.h"

static prog_supply_t      g_p5_page;    /* the IOmcu's page              */
static prog_supply_link_t g_p5_link;    /* the control task's end        */
static unsigned g_p5_rises;             /* times the pin went off to on  */
static bool     g_p5_was;               /* the pin after the last ms     */

/* Whether a session has the port, as the control task publishes it. */
static inline bool p5_taken(void)
{
    kst_link_readout_t rd;
    kst_link_readout(&g_rig.link, &rd);
    return kst_prog_port_taken(&rd);
}

static inline void p5_publish(void)
{
    prog5v_box_publish((uint8_t)prog_supply_link_state(&g_p5_link),
                       g_p5_link.pin,
                       prog5v_box_held_port(p5_taken() ? (int)RIG_PORT : -1,
                                            -1,
                                            prog_supply_link_port(&g_p5_link)));
    prog5v_box_publish_cuts(prog_supply_link_cuts(&g_p5_link));
}

/* The control task's pass (prog_supply_service()). */
static inline void p5_control(void)
{
    uint8_t off = 0u;
    uint16_t v = 0u;
    if (prog_supply_link_next(&g_p5_link, &off, &v)) {
        const uint8_t nack = prog_supply_write(&g_p5_page, off, 1u, &v,
                                               !g_rig.no_beat);
        prog_supply_link_written(&g_p5_link, off, v, (int)nack);
    }
    if (prog_supply_link_read_due(&g_p5_link, g_rig.ms)) {
        uint16_t regs[LINK_PS_COUNT];
        prog_supply_read(&g_p5_page, 0u, (uint8_t)LINK_PS_COUNT, regs);
        prog_supply_link_read(&g_p5_link, regs, g_rig.ms);
    }
    p5_publish();
}

/* The render loop's part (forward_commands(), panel_frame.c). */
static inline void p5_frame(void)
{
    prog5v_cmd_t c;
    if (prog5v_box_poll_cmd(&c)) {
        if (c.off) {
            ra.p5_offs++;
            prog_supply_link_ask_off(&g_p5_link);
        } else {
            ra.p5_ons++;
            (void)prog_supply_link_ask_on(&g_p5_link, c.cuts);
        }
        p5_publish();
    }
    prog5v_box_set_on_coming(prog_supply_link_live(&g_p5_link, true,
                                                   p5_taken()));
}

static inline void p5_ms(uint32_t ms)
{
    for (uint32_t k = 0; k < ms; ++k) {
        ra_ms(1u);
        if (g_rig.ms % 10u == 0u) {
            p5_control();
        }
        if (g_rig.ms % 20u == 0u) {
            p5_frame();
        }
        g_p5_rises += g_p5_page.drive && !g_p5_was;
        g_p5_was = g_p5_page.drive;
    }
}

/* STOP latched or reset: the heartbeat withheld, the port's abort, the
 * PROG_SUPPLY's OFF (error_sites.h), the screens' holds and runs. */
static inline void p5_stop(bool on)
{
    rig_stop(on);
    g_rig.no_beat = on;
    if (on) {
        prog_supply_link_cut(&g_p5_link);
        p5_publish();
        ra.armed = false;
        servo_screen_cancel_arm();
        servo_screen_set_armed(false);
    }
}

/* The router on screen @p id, the rig ticking that screen. */
static inline void p5_goto(ui_screen_id_t id)
{
    ui_router_goto(id);
    if (id == SCREEN_SERVO_LIMRUN) {
        scr = servo_fn_screen(SERVO_FN_LIMRUN);
    } else if (id == SCREEN_SERVO_RAUTO) {
        scr = servo_fn_screen(SERVO_FN_RAUTO);
    } else if (id == SCREEN_SERVO_KST) {
        scr = servo_fn_screen(SERVO_FN_KST);
    } else if (id == SCREEN_SERVO_LIVE) {
        scr = servo_fn_screen(SERVO_FN_LIVE);
    } else if (id == SCREEN_SERVO) {
        scr = servo_fn_screen(SERVO_FN_HUB);
    } else {
        scr = overview_screen();
    }
}

/* The servo's PULSE LOWER and UPPER at 1000.0 and 2000.0us, the bench's
 * PULSE MIN and MAX: LIMIT RUN searches it. */
static inline void p5_servo_pulses(void)
{
    kst_image_t img = rig_servo();
    uint16_t raw = 0u;
    CHECK(kst_field_raw_from_display(KST_F_PULSE_LOWER, 10000, &raw));
    (void)kst_field_set(&img, KST_F_PULSE_LOWER, raw);
    CHECK(kst_field_raw_from_display(KST_F_PULSE_UPPER, 20000, &raw));
    (void)kst_field_set(&img, KST_F_PULSE_UPPER, raw);
    memcpy(g_rig.sim.reg, img.r, sizeof(img.r));
}

/* The carrier from SAFE, the ports' 5V off and read off, the servo on
 * PROG PORT 1 powered by it; screen @p id shown. */
static inline void p5_bench(ui_screen_id_t id)
{
    carrier_port(false);
    carrier_ports(RIG_PORT);
    g_rig.rail = true;
    g_rig.on_rail = true;
    g_rig.sup_on = false;
    g_rig.sim.needs_power_up = true;
    p5_servo_pulses();
    prog_supply_init(&g_p5_page, 21u, PROG_SUPPLY_CARRIER_MV);
    g_rig.psup = &g_p5_page;
    prog_supply_link_init(&g_p5_link, true);
    g_p5_rises = 0u;
    g_p5_was = false;
    p5_goto(id);
    p5_ms(600u);
    CHECK(!prog5v_box_on());
}

static inline void p5_done(void)
{
    g_rig.psup = NULL;
    g_rig.no_beat = false;
    p5_goto(SCREEN_OVERVIEW);
    scr = servo_fn_screen(SERVO_FN_LIVE);
    carrier_done();
}
