/**
 * @file
 * @brief The carrier's programming port choice; see prog_choice.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog_choice.h"
#include "prog_choice_test.h"

#include <stdatomic.h>
#include <stdio.h>

#include "link_pages_prog.h"
#include "mstime.h"
#include "out_bind.h"
#include "out_pwm_map.h"
#include "outputs_screen.h"
#include "port_name.h"
#include "port_view.h"
#include "prog5v_box.h"
#include "prog_link.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_text.h"

/** @brief The pause before a FUNC is asked again that had no answer, or that
 *         the IOmcu refused as busy, ms. */
#define PROG_CHOICE_AGAIN_MS 2000u

/** @brief The state behind the choice. */
static struct {
    atomic_uint_least16_t minor; /**< the far end's minor, 0 with no link      */
    atomic_uint_least16_t order; /**< the minor of the last link: the ports'
                                      order stays through its loss         */
    uint8_t  asked_port;   /**< the port of the last ask made here, 1 to 4 */
    uint8_t  asked_fn;     /**< and its FUNC                              */
    uint8_t  refused_port; /**< the port of the last ask refused, 0 none  */
    uint8_t  refused_fn;   /**< and its FUNC                              */
    uint8_t  refused_for;  /**< the choice it was refused under           */
    uint32_t refused_rev;  /**< the view's revision it was refused at     */
    bool     again;        /**< the last ask had no answer, or a busy one  */
    uint32_t again_ms;     /**< and since when                            */
} s; /**< the choice's state, the UI task's alone */

void prog_choice_set_far_minor(uint16_t minor)
{
    s.minor = minor;
    if (minor != 0u) {
        s.order = minor;
    }
}

void prog_choice_reset(void)
{
    s.minor = 0u;
    s.order = 0u;
    s.asked_port = 0u;
    s.asked_fn = 0u;
    s.refused_port = 0u;
    s.refused_fn = 0u;
    s.refused_for = 0u;
    s.refused_rev = 0u;
    s.again = false;
    s.again_ms = 0u;
}

bool prog_choice_carrier(void)
{
    return ui_board_roles() != NULL;
}

bool prog_choice_rbmod(void)
{
    return ui_board() == (uint16_t)OUTBIND_BOARD_RBMOD;
}

bool prog_choice_offered(void)
{
    /* The rbmod carrier's ports are numbered by position from 4.48; a
     * board whose ports did not move offers them from 4.36 as before. */
    const uint16_t need = prog_choice_rbmod()
                              ? (uint16_t)LINK_MINOR_RBMOD_PORTS
                              : (uint16_t)LINK_MINOR_CARRIER_PWM;
    return prog_choice_carrier() && s.minor >= need;
}

bool prog_choice_old_order(void)
{
    return prog_choice_rbmod() && s.order != 0u
           && s.order < (uint16_t)LINK_MINOR_RBMOD_PORTS;
}

uint8_t prog_choice_gpio(unsigned port)
{
    /* The ports' pins on an IOmcu older than protocol 4.48. */
    static const uint8_t k_old[OUTBIND_FIXED_PROGS] = { 13u, 14u, 15u, 0u };
    const outbind_roles_t *r = ui_board_roles();
    if (r == NULL || port < 1u || port > OUTBIND_FIXED_PROGS) {
        return PORT_NAME_NO_PIN;
    }
    return prog_choice_old_order() ? k_old[port - 1u] : r->prog[port - 1u];
}

uint8_t prog_choice_port(void)
{
    const int t = settings_get_int(SET_SERVO_TARGET);
    return (t >= 1 && t <= (int)LINK_PG_PORTS_MAX) ? (uint8_t)t : 0u;
}

bool prog_choice_refusal(uint8_t port, char *buf, size_t cap)
{
    const outbind_roles_t *r = ui_board_roles();
    if (buf != NULL && cap > 0u) {
        buf[0] = '\0';
    }
    if (r == NULL || port < 1u || port > LINK_PG_PORTS_MAX) {
        return false;
    }
    const uint8_t gpio = prog_choice_gpio(port);
    const outbind_t *b = outputs_screen_binding();
    const outbind_proto_t *protos = outbind_protos();
    if (b == NULL || protos == NULL) {
        return false;
    }
    for (unsigned i = 0; i < OUTBIND_FIXED_OUTS; ++i) {
        const uint8_t out = r->out[i];
        const uint8_t g = outbind_group_of(b, outbind_index_of(ui_board(), out));
        if (g == 0u || protos[g].driver != OUT_DRIVER_PWM
            || !out_pwm_same_slice(out, gpio)) {
            continue;
        }
        if (buf != NULL && cap > 0u) {
            char name[12];
            char role[12];
            (void)port_name_bench_pin(gpio, name, sizeof(name));
            (void)port_name_bench_pin(out, role, sizeof(role));
            snprintf(buf, cap, TR(PC_SLICE), name,
                     (unsigned)out_pwm_slice_of(gpio), role, (unsigned)out);
        }
        return true;
    }
    return false;
}

bool prog_choice_locked(void)
{
    return servo_screen_tester_target_locked() || servo_screen_arm_asked()
           || servo_screen_arm_held();
}

bool prog_choice_lock_line(char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (!prog_choice_locked()) {
        return false;
    }
    snprintf(buf, cap, "%s",
             settings_held(SET_SERVO_TARGET) ? TR(OUT_PORT_HELD)
                                             : TR(OUT_PORT_LOCKED));
    return true;
}

bool prog_choice_pick(uint8_t port)
{
    if (!prog_choice_offered() || port > LINK_PG_PORTS_MAX
        || prog_choice_locked() || prog_choice_refusal(port, NULL, 0u)) {
        return false;
    }
    /* Against the stored target, not prog_choice_port(): a node target
     * (5 to 13) reads as port 0 there, and OUTPUTS from it must write. */
    if (settings_get_int(SET_SERVO_TARGET) != (int)port) {
        settings_set(SET_SERVO_TARGET, (float)port);
        settings_request_save();
    }
    return settings_get_int(SET_SERVO_TARGET) == (int)port;
}

uint8_t prog_choice_want_target(void)
{
    if (prog_choice_carrier() && !prog_choice_offered()) {
        return 0u;
    }
    return prog_choice_port();
}

bool prog_choice_needs_5v(void)
{
    return prog_choice_carrier() && prog_choice_port() != 0u
           && !prog5v_box_on();
}

bool prog_choice_want_pwm(void)
{
    const bool pwm = settings_get_bool(SET_SERVO_PORT_PWM);
    if (!prog_choice_carrier()) {
        return pwm;
    }
    return pwm && prog_choice_want_target() != 0u && !prog_choice_needs_5v()
           && !prog_choice_refusal(prog_choice_port(), NULL, 0u);
}

bool prog_choice_no_drive(uint8_t port, char *buf, size_t cap)
{
    const port_view_t *v = port_view_get();
    if (buf != NULL && cap > 0u) {
        buf[0] = '\0';
    }
    if (port < 1u || port > LINK_PG_PORTS_MAX
        || v->count == PORT_VIEW_UNKNOWN || v->count == 0u
        || port_view_ask_state(NULL, NULL) == PROG_LINK_ASK_WAITING) {
        return false;
    }
    const uint8_t i = (uint8_t)(port - 1u);
    char text[64];
    if (prog_choice_carrier()) {
        if (s.refused_port != port
            || s.refused_fn != (uint8_t)LINK_PG_FN_SERVO_PWM
            || s.refused_rev != port_view_revision() || port_view_pwm(i)) {
            return false;
        }
        char name[24];
        port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_PORT, name,
                       sizeof(name));
        snprintf(text, sizeof(text), TR(PC_REFUSED), name);
    } else if (port > v->count || v->pin[i] == PORT_VIEW_NO_PIN
               || (v->refused >> i & 1u) != 0u) {
        snprintf(text, sizeof(text), TR(PC_NO_PIN), (unsigned)port);
    } else if (v->has_func && !port_view_pwm(i)) {
        snprintf(text, sizeof(text), TR(PC_NOT_PWM), (unsigned)port);
    } else {
        return false;
    }
    if (buf != NULL && cap > 0u) {
        snprintf(buf, cap, "%s", text);
    }
    return true;
}

/**
 * @brief The FUNC the choice wants on port @p i, from 0.
 * @param i the port
 * @return SERVO PWM on the chosen, unrefused port; NONE on every other
 */
static uint8_t func_wanted(uint8_t i)
{
    const uint8_t port = prog_choice_port();
    return (port == i + 1u && !prog_choice_refusal(port, NULL, 0u))
               ? (uint8_t)LINK_PG_FN_SERVO_PWM
               : (uint8_t)LINK_PG_FN_NONE;
}

void prog_choice_tick(uint32_t now_ms)
{
    if (!prog_choice_offered()) {
        return;
    }
    const port_view_t *v = port_view_get();
    if (v == NULL || v->count == PORT_VIEW_UNKNOWN || !v->has_func) {
        return;
    }
    uint8_t ask_port = 0u, ask_kind = 0u;
    const prog_link_ask_state_t st = port_view_ask_state(&ask_port, &ask_kind);
    if (st == PROG_LINK_ASK_WAITING) {
        return;
    }
    if (st == PROG_LINK_ASK_REFUSED && ask_kind == (uint8_t)PROG_LINK_ASK_FUNC
        && s.asked_port == ask_port + 1u) {
        s.refused_port = s.asked_port;
        s.refused_fn = s.asked_fn;
        s.refused_for = prog_choice_port();
        s.refused_rev = port_view_revision();
        s.asked_port = 0u;
    }
    if (st == PROG_LINK_ASK_AGAIN && ask_kind == (uint8_t)PROG_LINK_ASK_FUNC
        && s.asked_port == ask_port + 1u) {
        s.asked_port = 0u;
        s.again = true;
        s.again_ms = now_ms;
    }
    if (s.again && !mstime_elapsed(now_ms, s.again_ms, PROG_CHOICE_AGAIN_MS)) {
        return;
    }
    s.again = false;
    /* NONE first, so no two ports hold one slice on the way. */
    for (unsigned pass = 0; pass < 2u; ++pass) {
        for (uint8_t i = 0; i < v->count && i < LINK_PG_PORTS_MAX; ++i) {
            const uint8_t want = func_wanted(i);
            const bool none_pass = pass == 0u;
            if (v->func[i] == want
                || (want == (uint8_t)LINK_PG_FN_NONE) != none_pass) {
                continue;
            }
            if (s.refused_port == i + 1u && s.refused_fn == want
                && s.refused_for == prog_choice_port()
                && s.refused_rev == port_view_revision()) {
                return;             /* asked and refused: not again */
            }
            if (port_view_ask(i, PROG_LINK_ASK_FUNC, want)) {
                s.asked_port = (uint8_t)(i + 1u);
                s.asked_fn = want;
            }
            return;
        }
    }
}

bool prog_choice_wanted(void)
{
    return prog_choice_want_target() != 0u;
}

const char *prog_choice_no_session(void)
{
    static char line[96];
    const uint8_t port = prog_choice_port();

    if (!prog_choice_wanted()) {
        return ui_tr((ui_text_id_t)prog_choice_text((int)TX_KP_NEED_TARGET_2));
    }
    if (prog_choice_refusal(port, line, sizeof(line))
        || prog_choice_no_drive(port, line, sizeof(line))) {
        return line;
    }
    /* Its PIN or FUNC asked for and not written yet: what the ask waits on. */
    uint8_t asked = 0u;
    return port_view_get()->count != PORT_VIEW_UNKNOWN
                   && port_view_ask_state(&asked, NULL)
                          == PROG_LINK_ASK_WAITING
                   && asked == port - 1u
                   && port_view_ask_line(asked, line, sizeof(line))
               ? line : NULL;
}

int prog_choice_text(int id)
{
    if (id != (int)TX_KP_NEED_TARGET_2 || !prog_choice_carrier()) {
        return id;
    }
    if (prog_choice_offered()) {
        return (int)TX_PC_NEED_PORT_2;
    }
    return prog_choice_rbmod() ? (int)TX_PC_OLD_IOMCU_RBMOD
                               : (int)TX_PC_OLD_IOMCU;
}
