/**
 * @file
 * @brief FAILSAFE CLEAR ahead of a supply's own ON (on_clear.c), on the real
 *         SUPPLY and RECEIVER screens under the router, for the four holds:
 *         SUPPLY's OUTPUT ON and PROG 5V ON, RECEIVER's servo supply and PROG
 *         5V ON.
 *
 * The control task and the IOmcu are a stand-in that writes a CLEAR where
 * start_clear_go() lets it, takes an ON where supply_link_refused_by() names
 * no failsafe, and reports STATUS a given number of frames later.
 *
 *
 * Under test: the CLEAR is asked by the completed 2s hold only and once; the
 * ON follows it once FAULT 01 reads clear and never before; nothing is on
 * by the CLEAR; and each condition taken away, at the hold and in the wait,
 * leaves the CLEAR or the ON unsent with the reason in the band.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "analyser_supply_int.h"
#include "hitec_panel.h"
#include "link_msg.h"
#include "link_pages_status.h"
#include "on_clear.h"
#include "prog5v_box.h"
#include "prog_registry.h"
#include "prog_supply_link.h"
#include "servo_start_seq.h"
#include "settings.h"
#include "start_clear.h"
#include "supply_refusal.h"
#include "supply_screen.h"
#include "supply_spots.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

/** @brief SUPPLY's PROG 5V button, as test_prog5v_supply.c has it. */
#define P5_BTN_X (618 - PROG5V_BOX_BTN_W / 2)
#define P5_BTN_Y (126 - PROG5V_BOX_H / 2)

/** @brief The four holds. */
enum { H_OUTPUT, H_P5, H_RX_SERVO, H_RX_P5, HOLDS };

static struct {
    uint16_t faults;     /**< the IOmcu's STATUS now                     */
    bool     link_up;    /**< the link                                   */
    bool     armed;      /**< the bench                                  */
    bool     held;       /**< a latched STOP                             */
    uint8_t  port;       /**< a held programming port, 0 for none        */
    bool     dead;       /**< a CLEAR is refused                         */
    int      busy;       /**< passes the control task leaves the queue   */
    bool     queued;     /**< a CLEAR stands in it                       */
    uint32_t withdrawn;  /**< start_clear_withdrawn() as it was queued   */
    int      lag;        /**< frames from the CLEAR to STATUS shown      */
    int      in;         /**< frames left of it, or -1                   */
    bool     pd_on;      /**< the PD mini's output                       */
    bool     p5_on;      /**< the ports' 5V                              */
    unsigned clears;     /**< CLEARs asked by the screens                */
    unsigned written;    /**< and written                                */
    unsigned pd_ons;     /**< ONs of the PD mini sent                    */
    unsigned p5_ons;     /**< ONs of the ports' 5V sent                  */
    unsigned offs;       /**< OFFs sent                                  */
    unsigned refused;    /**< ONs the IOmcu refused                      */
} w;

/** @brief What the frame hands the screens. */
static void publish(void)
{
    ui_bench_status_t b = *ui_router_status();
    supply_state_t st;

    b.link_up = w.link_up;
    b.armed = w.armed;
    b.stop_latched = w.held;
    b.prog_port = w.port;
    b.faults = w.link_up ? w.faults : 0u;
    ui_router_set_status(&b);
    memset(&st, 0, sizeof(st));
    st.online = true;
    st.output = w.pd_on;
    supply_screen_set_output(w.pd_on);
    supply_screen_push(&st);
    supply_screen_set_on_coming(w.pd_on);
    prog5v_box_publish((uint8_t)(w.p5_on ? PROG_SUPPLY_ON : PROG_SUPPLY_OFF),
                       21u, (uint8_t)PROG5V_HELD_NONE);
}

/** @brief One frame of 20ms: the screens, then what they asked. */
static void frame(void)
{
    supply_cmd_t c;
    prog5v_cmd_t p;

    ui_router_tick(0.02f);
    if (w.in >= 0 && w.in-- == 0) {
        w.faults &= (uint16_t)~(unsigned)LINK_FAULT_LINK_SILENT;
    }
    if (on_clear_take()) {
        ++w.clears;
        w.queued = true;
        w.withdrawn = start_clear_withdrawn();
    }
    if (w.queued && w.busy-- <= 0) {
        const start_clear_t b = { .asked = { 0u, 0u, 0u, w.withdrawn },
                                  .now = { 0u, 0u, 0u,
                                           start_clear_withdrawn() },
                                  .touch = true,
                                  .link_up = w.link_up, .held = w.held,
                                  .port = w.port != 0u, .armed = w.armed,
                                  .alone = true };

        w.queued = false;
        if (start_clear_go(&b, true, w.faults)) {
            ++w.written;
            w.in = w.dead ? -1 : w.lag;
        }
        /* The CLEAR itself switches nothing on. */
        CHECK(!w.pd_on && !w.p5_on);
    }
    if (supply_screen_poll_cmd(&c)) {
        w.offs += c.off ? 1u : 0u;
        w.pd_on = w.pd_on && !c.off;
        if (c.on) {
            ++w.pd_ons;
            if (supply_link_refused_by(w.faults) == SUPPLY_LINK_SAY_REFUSED) {
                w.pd_on = true;
            } else {
                ++w.refused;
            }
        }
    }
    if (prog5v_box_poll_cmd(&p)) {
        w.offs += p.off ? 1u : 0u;
        w.p5_on = w.p5_on && !p.off;
        if (p.on) {
            ++w.p5_ons;
            if (supply_link_refused_by(w.faults) == SUPPLY_LINK_SAY_REFUSED) {
                w.p5_on = true;
            } else {
                ++w.refused;
            }
        }
    }
    publish();
}

static void frames(unsigned n)
{
    while (n-- > 0u) {
        frame();
    }
}

/** @brief The screen of hold @p h on a SAFE bench on the rbmod carrier, with
 *         STATUS's @p faults, everything off. */
static void start(int h, uint16_t faults)
{
    memset(&w, 0, sizeof(w));
    w.faults = faults;
    w.link_up = true;
    w.lag = 2;
    w.in = -1;
    ui_text_set_language(UI_LANG_EN);
    settings_set_store(NULL);
    settings_init();
    prog5v_box_reset();
    ui_router_init();
    supply_screen()->reset();
    supply_screen_set_ports_own(true);
    supply_screen_set_model(false);
    supply_screen_put(5.0f, 1.0f);
    publish();
    ui_router_goto(h < H_RX_SERVO ? SCREEN_SUPPLY : SCREEN_ANALYSER);
    frames(3u);
    ui_router_set_alert(NULL);
}

/** @brief Hold @p h's button, in the panel's coordinates. */
static void touch(int h, touch_event_type_t t)
{
    gfx_rect_t r = { SU_OUT_X, SU_OUT_Y, 0, 0 };

    if (h == H_P5) {
        r = (gfx_rect_t){ P5_BTN_X, P5_BTN_Y, 0, 0 };
    } else if (h == H_RX_SERVO) {
        r = analyser_supply_button();
    } else if (h == H_RX_P5) {
        r = (gfx_rect_t){ ANS_ROW_X + ANS_BOX_W - PROG5V_BOX_BTN_W, ANR_P5_Y,
                          PROG5V_BOX_BTN_W, PROG5V_BOX_H };
    }
    const touch_event_t e = {
        t, { 1u, (int16_t)(r.x + r.w / 2),
             (int16_t)(r.y + r.h / 2 + UI_BAND_H), 40 }, 0u };
    ui_router_event(&e);
}

static bool p5(int h) { return h == H_P5 || h == H_RX_P5; }
static unsigned ons(void) { return w.pd_ons + w.p5_ons; }
static bool on(int h) { return p5(h) ? w.p5_on : w.pd_on; }

static bool waits(int h)
{
    return on_clear_waits(p5(h) ? ON_CLEAR_P5 : ON_CLEAR_PD);
}

/** @brief Hold @p h to the frame that asks: the CLEAR, or the ON.  The
 *         finger lifts then.  @return the frames it took */
static unsigned hold(int h)
{
    unsigned n = 0u;

    touch(h, TOUCH_EVENT_DOWN);
    while (n < 130u && w.clears == 0u && ons() == 0u
           && ui_router_alert() == NULL) {
        frame();
        ++n;
    }
    touch(h, TOUCH_EVENT_UP);
    return n;
}

/** @brief Nothing went on or will: no ON sent, none waiting. */
static void stays_off(int h)
{
    frames(150u);
    CHECK_EQ(ons(), 0u);
    CHECK(!w.pd_on && !w.p5_on);
    CHECK(!waits(h));
    CHECK(!supply_screen_on_waits() && !prog5v_box_on_waits());
    CHECK(!supply_screen_output_live() && !prog5v_box_stops());
}

static const char *alert(void)
{
    const char *a = ui_router_alert();
    return a != NULL ? a : "(none)";
}

/** @brief The failsafe's own refusal of hold @p h's supply. */
static const char *failsafe_text(int h)
{
    return p5(h) ? TR(ALERT_P5_FAILSAFE) : TR(ALERT_SUPPLY_REFUSED_FAILSAFE);
}

/* ------------------------------------------------------------------ cases */

/* The CLEAR at the end of the 2s and not a frame before, once; the ON in the
 * frame that shows FAULT 01 gone, once, and taken. */
TEST_CASE(the_completed_hold_clears_then_switches_its_own_supply_on)
{
    for (int h = 0; h < HOLDS; ++h) {
        start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
        const unsigned n = hold(h);

        CHECK(n >= 100u && n <= 103u);
        CHECK_EQ(w.written, 1u);
        CHECK_EQ(ons(), 0u);
        CHECK(waits(h));
        for (int i = 0; i < 20 && ons() == 0u; ++i) {
            CHECK(!w.pd_on && !w.p5_on);
            frame();
        }
        CHECK_EQ(w.faults, 0u);
        frames(100u);
        CHECK_EQ(w.clears, 1u);
        CHECK_EQ(w.pd_ons, p5(h) ? 0u : 1u);
        CHECK_EQ(w.p5_ons, p5(h) ? 1u : 0u);
        CHECK_EQ(w.refused, 0u);
        CHECK(on(h));
        CHECK(ui_router_alert() == NULL);
    }
}

/* A press, a tap, a hold let go at 1.9s, and FAULT 01 on its own for 60s
 * write nothing. */
TEST_CASE(nothing_short_of_the_hold_asks_a_clear)
{
    for (int h = 0; h < HOLDS; ++h) {
        start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
        frames(3000u);
        touch(h, TOUCH_EVENT_DOWN);
        frame();
        touch(h, TOUCH_EVENT_UP);
        frames(150u);
        touch(h, TOUCH_EVENT_DOWN);
        frames(95u);
        touch(h, TOUCH_EVENT_UP);
        stays_off(h);
        CHECK_EQ(w.clears, 0u);
    }
}

/* Without FAULT 01 the ON goes in the hold's own frame, no CLEAR. */
TEST_CASE(without_the_failsafe_the_on_goes_at_once)
{
    for (int h = 0; h < HOLDS; ++h) {
        start(h, 0u);
        (void)hold(h);
        CHECK_EQ(ons(), 1u);
        CHECK_EQ(w.clears, 0u);
        CHECK(on(h));
    }
}

/* FAULT 01 with any other fault: no CLEAR, no ON, the reason shown -- the
 * heartbeat's own with FAULT 10.  FAULT 10 alone goes to the IOmcu, which
 * refuses it, with no CLEAR. */
TEST_CASE(any_other_fault_refuses_with_its_text)
{
    for (int h = 0; h < HOLDS; ++h) {
        for (unsigned b = 0u; b < 16u; ++b) {
            const uint16_t bit = (uint16_t)(1u << b);

            if (bit == (uint16_t)LINK_FAULT_LINK_SILENT) {
                continue;
            }
            start(h, (uint16_t)(bit | (unsigned)LINK_FAULT_LINK_SILENT));
            (void)hold(h);
            CHECK_STR_EQ(alert(),
                         bit != (uint16_t)LINK_FAULT_HEARTBEAT
                             ? failsafe_text(h)
                             : p5(h) ? TR(ALERT_P5_NO_BEAT)
                                     : TR(ALERT_SUPPLY_REFUSED_BEAT));
            stays_off(h);
            CHECK_EQ(w.clears, 0u);
        }
        start(h, (uint16_t)LINK_FAULT_HEARTBEAT);
        (void)hold(h);
        CHECK_EQ(w.clears, 0u);
        CHECK_EQ(w.refused, 1u);
        CHECK(!on(h));
    }
}

/* ARMED, a held port or no link at the hold's end: no CLEAR and no ON. */
TEST_CASE(armed_a_held_port_or_no_link_refuses_at_the_hold)
{
    for (int h = 0; h < HOLDS; ++h) {
        for (int k = 0; k < 2; ++k) {
            start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
            w.armed = k == 0;
            w.port = k == 1 ? 2u : 0u;
            publish();
            (void)hold(h);
            CHECK_STR_EQ(alert(), failsafe_text(h));
            stays_off(h);
            CHECK_EQ(w.clears, 0u);
        }
        /* STATUS kept its bit from before the link went: not fresh. */
        start(h, 0u);
        touch(h, TOUCH_EVENT_DOWN);
        frames(98u);
        ui_bench_status_t b = *ui_router_status();
        b.link_up = false;
        b.faults = (uint16_t)LINK_FAULT_LINK_SILENT;
        for (int i = 0; i < 6; ++i) {
            ui_router_set_status(&b);
            ui_router_tick(0.02f);
        }
        CHECK(!on_clear_take());
        CHECK(!supply_screen_on_waits() && !prog5v_box_on_waits());
        CHECK(strstr(alert(), TR(RXP_WHY_LINK)) != NULL);
    }
}

/* What changes in the wait, at each frame of it: the ON is not sent and the
 * reason is shown. */
TEST_CASE(a_condition_lost_in_the_wait_ends_it_with_no_on)
{
    for (int h = 0; h < HOLDS; ++h) {
        for (int k = 0; k < 5; ++k) {
            for (unsigned at = 0u; at < 20u; at += 3u) {
                start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
                w.lag = 30;                    /* past the 500ms */
                (void)hold(h);
                frames(at);
                CHECK(waits(h));
                w.link_up = k != 0;
                w.armed = k == 1;
                w.port = k == 2 ? 1u : 0u;
                w.faults |= k == 3 ? (uint16_t)LINK_FAULT_HEARTBEAT : 0u;
                w.faults |= k == 4 ? (uint16_t)LINK_FAULT_WATCHDOG : 0u;
                publish();
                frame();
                CHECK(!waits(h));
                if (k == 0) {
                    CHECK(strstr(alert(), TR(RXP_WHY_LINK)) != NULL);
                } else if (k == 3) {
                    CHECK_STR_EQ(alert(), p5(h) ? TR(ALERT_P5_NO_BEAT)
                                           : TR(ALERT_SUPPLY_REFUSED_BEAT));
                } else {
                    CHECK_STR_EQ(alert(), failsafe_text(h));
                }
                w.armed = false;
                stays_off(h);
            }
        }
    }
}

/* A CLEAR refused or not answered: 500ms, then the reason, no ON; FAULT 01
 * that goes later brings none. */
TEST_CASE(a_failsafe_still_latched_after_500ms_sends_no_on)
{
    for (int h = 0; h < HOLDS; ++h) {
        char want[128], cause[64];

        start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
        w.dead = true;
        (void)hold(h);
        frames(24u);                           /* 480ms */
        CHECK(waits(h));
        CHECK(ui_router_alert() == NULL);
        frames(2u);
        CHECK(!waits(h));
        (void)snprintf(cause, sizeof(cause), TR(SQ_STILL_LATCHED),
                       (unsigned)SERVO_SEQ_CLEAR_MS);
        (void)snprintf(want, sizeof(want), TR(SQ_FAILED), TR(SQ_CLEAR), cause);
        CHECK_STR_EQ(alert(), want);
        w.faults = 0u;
        stays_off(h);
        CHECK_EQ(w.clears, 1u);
    }
}

/* A STOP, by the control task's count or as the latched STOP the band shows,
 * at every frame of the wait: no ON, and no text over the STOP's own.  One
 * latched before the hold ends writes no CLEAR; the control task names it. */
TEST_CASE(a_stop_at_any_moment_ends_it)
{
    for (int h = 0; h < HOLDS; ++h) {
        for (int k = 0; k < 2; ++k) {
            for (unsigned at = 0u; at < 20u; ++at) {
                start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
                w.lag = (int)at;     /* it can land on the frame of the ON */
                (void)hold(h);
                for (unsigned i = 0u; i < at && waits(h); ++i) {
                    frame();
                }
                CHECK_EQ(ons(), 0u);
                if (k == 0) {
                    supply_screen_cancel_on();
                } else {
                    w.held = true;
                    publish();
                }
                w.faults = 0u;
                publish();
                stays_off(h);
                CHECK(ui_router_alert() == NULL);
            }
        }
        start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
        w.held = true;
        publish();
        (void)hold(h);
        CHECK_EQ(w.clears, 0u);
        CHECK_EQ(ons(), 1u);        /* the control task's to refuse */
        CHECK(!on(h));
    }
}

/* The screen's own ways to drop an ON end the wait too: a leave, a touch
 * loss, the button pressed again. */
TEST_CASE(a_leave_a_touch_loss_or_a_press_drops_the_waiting_on)
{
    for (int h = 0; h < HOLDS; ++h) {
        for (int k = 0; k < 3; ++k) {
            start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
            w.lag = 10;
            (void)hold(h);
            frames(3u);
            CHECK(waits(h));
            if (k == 0) {
                ui_router_goto(SCREEN_OVERVIEW);
            } else if (k == 1) {
                ui_router_cancel_gestures();
            } else {
                touch(h, TOUCH_EVENT_DOWN);
                touch(h, TOUCH_EVENT_UP);
            }
            frame();
            CHECK(!waits(h));
            stays_off(h);
        }
    }
}

/* The control task is busy for 200ms, or past the 500ms, and the ON goes
 * meanwhile, by the screen's ways or by the time: the CLEAR queued is not
 * written.  With the ON still waiting it is. */
TEST_CASE(a_clear_still_queued_goes_with_its_on)
{
    for (int h = 0; h < HOLDS; ++h) {
        for (int k = 0; k < 6; ++k) {
            start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
            w.busy = k == 3 ? 40 : 10;
            (void)hold(h);
            CHECK(w.queued);
            frames(3u);
            if (k == 0) {
                ui_router_goto(SCREEN_OVERVIEW);
            } else if (k == 1) {
                ui_router_cancel_gestures();
            } else if (k == 2) {
                touch(h, TOUCH_EVENT_DOWN);
                touch(h, TOUCH_EVENT_UP);
            } else if (k == 4) {
                supply_screen_cancel_on();
            }
            if (k == 5) {
                frames(60u);
                CHECK_EQ(w.written, 1u);
                CHECK(on(h));
            } else {
                stays_off(h);
                CHECK(!w.queued);
                CHECK_EQ(w.written, 0u);
                CHECK_EQ(w.faults, LINK_FAULT_LINK_SILENT);
            }
        }
    }
}

/* SUPPLY's model, no PD mini enabled: its ON goes in the hold's own frame,
 * and the IOmcu is asked nothing. */
TEST_CASE(the_model_asks_no_clear)
{
    start(H_OUTPUT, (uint16_t)LINK_FAULT_LINK_SILENT);
    supply_screen_set_model(true);
    frames(2u);
    (void)hold(H_OUTPUT);
    CHECK_EQ(w.pd_ons, 1u);
    frames(60u);
    CHECK_EQ(w.clears, 0u);
    CHECK_EQ(w.pd_ons, 1u);
}

/* A programmer that holds a port by its own state, before the band has it. */
TEST_CASE(a_session_the_band_does_not_show_yet_refuses)
{
    for (int h = 0; h < HOLDS; ++h) {
        start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
        hitec_panel_model()->cmd_ready = true;
        CHECK(prog_reg_servo_holds());
        CHECK_EQ(ui_router_status()->prog_port, 0u);
        on_clear_ask(p5(h) ? ON_CLEAR_P5 : ON_CLEAR_PD);
        CHECK(!on_clear_take());
        CHECK(!waits(h));
        CHECK_STR_EQ(alert(), failsafe_text(h));
        hitec_panel_model()->cmd_ready = false;
    }
}

/* RESET PEAKS in the wait goes at once, and the ON waits on. */
TEST_CASE(another_command_in_the_wait_leaves_the_on_waiting)
{
    supply_cmd_t c;

    start(H_OUTPUT, (uint16_t)LINK_FAULT_LINK_SILENT);
    w.lag = 10;
    (void)hold(H_OUTPUT);
    const touch_event_t down = { TOUCH_EVENT_DOWN,
                                 { 1u, SU_RESET_X, SU_RESET_Y + UI_BAND_H,
                                   40 }, 0u };
    touch_event_t up = down;
    up.type = TOUCH_EVENT_UP;
    ui_router_event(&down);
    ui_router_event(&up);
    CHECK(supply_screen_poll_cmd(&c));
    CHECK(c.reset && !c.on);
    CHECK(supply_screen_on_waits());
    frames(30u);
    CHECK_EQ(w.pd_ons, 1u);
    CHECK(w.pd_on);
}

/* A PROG 5V ON that ended without going leaves nobody the owner: leaving the
 * screen afterwards sends no OFF. */
TEST_CASE(a_5v_on_that_did_not_go_has_no_owner)
{
    for (int h = H_P5; h < HOLDS; h += H_RX_P5 - H_P5) {
        start(h, (uint16_t)LINK_FAULT_LINK_SILENT);
        w.dead = true;
        (void)hold(h);
        frames(40u);
        CHECK(!waits(h));
        ui_router_goto(SCREEN_OVERVIEW);
        frames(10u);
        CHECK_EQ(w.offs, 0u);
    }
}

/* SERVO's steps and a stick run ask their ON through the same screen and
 * have their own start: no CLEAR is asked for them here. */
TEST_CASE(the_ons_of_servo_and_a_stick_run_take_no_clear_here)
{
    start(H_OUTPUT, (uint16_t)LINK_FAULT_LINK_SILENT);
    supply_screen_ask_on(SUPPLY_BY_SERVO);
    prog5v_box_ask_on(PROG5V_BY_SERVO);
    frame();
    CHECK_EQ(ons(), 2u);
    supply_screen_ask_on(SUPPLY_BY_STICK);
    frame();
    CHECK_EQ(ons(), 3u);
    CHECK_EQ(w.clears, 0u);
}

static uint16_t g_status;     /* what STATUS reads now */
static unsigned g_reads;

static uint16_t read_status(void)
{
    ++g_reads;
    return g_status;
}

/* A refusal reads STATUS once more before its text is chosen; an ON that was
 * taken, lost or not answered, and a port that holds the 5V, read nothing. */
TEST_CASE(a_refused_on_is_named_from_a_fresh_status)
{
    const uint16_t ref = (uint16_t)SUPPLY_LINK_EV_ON_REFUSED;

    g_reads = 0u;
    g_status = (uint16_t)LINK_FAULT_LINK_SILENT;
    CHECK_STR_EQ(supply_refusal_pd_now(ref, read_status, false),
                 TR(ALERT_SUPPLY_REFUSED_FAILSAFE));
    CHECK_STR_EQ(supply_refusal_p5_now((int)LINK_NACK_NOT_ARMED, read_status),
                 TR(ALERT_P5_FAILSAFE));
    g_status = (uint16_t)LINK_FAULT_HEARTBEAT;
    CHECK_STR_EQ(supply_refusal_pd_now(ref, read_status, false),
                 TR(ALERT_SUPPLY_REFUSED_BEAT));
    CHECK_STR_EQ(supply_refusal_p5_now((int)LINK_NACK_NOT_ARMED, read_status),
                 TR(ALERT_P5_NO_BEAT));
    CHECK_EQ(g_reads, 4u);
    CHECK(supply_refusal_pd_now(0u, read_status, false) == NULL);
    CHECK_STR_EQ(supply_refusal_pd_now((uint16_t)SUPPLY_LINK_EV_ON_LOST,
                                       read_status, false),
                 TR(ALERT_SUPPLY_OFF_REMOTE));
    CHECK(supply_refusal_p5_now(PROG_SUPPLY_LINK_ACK, read_status) == NULL);
    CHECK_STR_EQ(supply_refusal_p5_now(PROG_SUPPLY_LINK_NO_ANSWER,
                                       read_status),
                 TR(ALERT_P5_NO_ANSWER));
    CHECK_STR_EQ(supply_refusal_p5_now((int)LINK_NACK_BAD_VALUE, read_status),
                 TR(ALERT_P5_HELD));
    CHECK_EQ(g_reads, 4u);
}

/* The heartbeat's refusal says HWSTOP with SETUP's Hardware stop ON, as the
 * band does, and FAULT 10 with it OFF; the other refusals keep their text,
 * and so does the ports' 5V, which names neither. */
TEST_CASE(a_heartbeat_refusal_names_what_the_band_shows)
{
    const uint16_t f10 = (uint16_t)LINK_FAULT_HEARTBEAT;
    const uint16_t ref = (uint16_t)SUPPLY_LINK_EV_ON_REFUSED;

    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (int on = 1; on >= 0; --on) {
            settings_set(SET_HW_STOP, (float)on);
            g_status = f10;
            CHECK_STR_EQ(supply_refusal_pd_now(ref, read_status, on != 0),
                         on != 0 ? TR(ALERT_SUPPLY_REFUSED_HWSTOP)
                                 : TR(ALERT_SUPPLY_REFUSED_BEAT));
            CHECK_EQ(supply_refusal_beat_line(),
                     on != 0 ? TX_KP_R_HWSTOP : TX_KP_R_NO_BEAT);
            CHECK_STR_EQ(supply_refusal_p5((int)LINK_NACK_NOT_ARMED, f10),
                         TR(ALERT_P5_NO_BEAT));
            CHECK_STR_EQ(supply_refusal_pd(SUPPLY_LINK_SAY_FAILSAFE, on != 0),
                         TR(ALERT_SUPPLY_REFUSED_FAILSAFE));
            CHECK_STR_EQ(supply_refusal_pd(SUPPLY_LINK_SAY_REFUSED, on != 0),
                         TR(ALERT_SUPPLY_REFUSED_ON));
        }
    }
    /* At each hold, FAULT 01 beside it. */
    for (int h = 0; h < HOLDS; ++h) {
        start(h, (uint16_t)(f10 | (unsigned)LINK_FAULT_LINK_SILENT));
        settings_set(SET_HW_STOP, 1.0f);
        (void)hold(h);
        CHECK_STR_EQ(alert(), p5(h) ? TR(ALERT_P5_NO_BEAT)
                                    : TR(ALERT_SUPPLY_REFUSED_HWSTOP));
        stays_off(h);
    }
    settings_set(SET_HW_STOP, 0.0f);
    ui_text_set_language(UI_LANG_EN);
}

/* The alert of each ending of an ON, as the control task shows it. */
TEST_CASE(each_ending_of_an_on_has_its_text)
{
    const uint16_t f01 = (uint16_t)LINK_FAULT_LINK_SILENT;
    const uint16_t f10 = (uint16_t)LINK_FAULT_HEARTBEAT;
    const uint16_t ref = (uint16_t)SUPPLY_LINK_EV_ON_REFUSED;

    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        CHECK(supply_refusal_pd(supply_link_on_ended(0u, f01), false) == NULL);
        CHECK_STR_EQ(supply_refusal_pd(supply_link_on_ended(ref, f01), false),
                     TR(ALERT_SUPPLY_REFUSED_FAILSAFE));
        CHECK_STR_EQ(supply_refusal_pd(supply_link_on_ended(ref, f10), false),
                     TR(ALERT_SUPPLY_REFUSED_BEAT));
        CHECK_STR_EQ(supply_refusal_pd(supply_link_on_ended(ref, 0u), false),
                     TR(ALERT_SUPPLY_REFUSED_ON));
        CHECK_STR_EQ(supply_refusal_pd(supply_link_on_ended(
                         (uint16_t)SUPPLY_LINK_EV_ON_LOST, f01), false),
                     TR(ALERT_SUPPLY_OFF_REMOTE));
        CHECK_STR_EQ(supply_refusal_pd(supply_link_on_ended(
                         (uint16_t)SUPPLY_LINK_EV_TRIPPED, 0u), false),
                     TR(ALERT_PDMINI_OFF));

        CHECK(supply_refusal_p5(PROG_SUPPLY_LINK_NONE, f01) == NULL);
        CHECK(supply_refusal_p5(PROG_SUPPLY_LINK_ACK, f01) == NULL);
        CHECK_STR_EQ(supply_refusal_p5(PROG_SUPPLY_LINK_NO_ANSWER, 0u),
                     TR(ALERT_P5_NO_ANSWER));
        CHECK_STR_EQ(supply_refusal_p5((int)LINK_NACK_NOT_ARMED, f01),
                     TR(ALERT_P5_FAILSAFE));
        CHECK_STR_EQ(supply_refusal_p5((int)LINK_NACK_NOT_ARMED, f10),
                     TR(ALERT_P5_NO_BEAT));
        CHECK_STR_EQ(supply_refusal_p5((int)LINK_NACK_NOT_ARMED,
                                       (uint16_t)(f01 | f10)),
                     TR(ALERT_P5_NO_BEAT));
        CHECK_STR_EQ(supply_refusal_p5((int)LINK_NACK_BAD_VALUE, f01),
                     TR(ALERT_P5_HELD));
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_completed_hold_clears_then_switches_its_own_supply_on);
    RUN(nothing_short_of_the_hold_asks_a_clear);
    RUN(without_the_failsafe_the_on_goes_at_once);
    RUN(any_other_fault_refuses_with_its_text);
    RUN(armed_a_held_port_or_no_link_refuses_at_the_hold);
    RUN(a_condition_lost_in_the_wait_ends_it_with_no_on);
    RUN(a_failsafe_still_latched_after_500ms_sends_no_on);
    RUN(a_stop_at_any_moment_ends_it);
    RUN(a_leave_a_touch_loss_or_a_press_drops_the_waiting_on);
    RUN(a_clear_still_queued_goes_with_its_on);
    RUN(the_model_asks_no_clear);
    RUN(a_session_the_band_does_not_show_yet_refuses);
    RUN(another_command_in_the_wait_leaves_the_on_waiting);
    RUN(a_5v_on_that_did_not_go_has_no_owner);
    RUN(a_refused_on_is_named_from_a_fresh_status);
    RUN(the_ons_of_servo_and_a_stick_run_take_no_clear_here);
    RUN(a_heartbeat_refusal_names_what_the_band_shows);
    RUN(each_ending_of_an_on_has_its_text);
    return test_summary("on_clear");
}
