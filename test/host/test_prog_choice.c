/**
 * @file
 * @brief The programming port chosen on the rbmod carrier (prog_choice.h,
 *        protocol 4.48), and the OUTPUTS PROG PORT entry that offers it.
 *
 * Cases:
 * - each_of_the_four_ports_is_chosen_and_kept_over_a_restart
 * - the_choice_is_locked_while_armed_or_a_programmer_holds_a_port
 * - an_older_iomcu_and_a_board_whose_pins_are_chosen_are_unchanged
 * - the_funcs_follow_the_choice_one_ask_at_a_time
 * - progp01_beside_a_bound_pwm04_is_refused_by_name
 * - servos_port_button_offers_the_carriers_ports_and_their_refusals
 * - no_pulse_without_the_prog_5v
 * - the_edges_take_no_buffer_and_ask_nothing_unread
 * - a_node_target_goes_back_to_outputs_and_each_port_on_the_carrier
 * - a_store_in_the_old_port_order_lands_on_the_same_pin
 * - a_board_whose_ports_did_not_move_keeps_the_numbers
 * - a_file_of_the_old_order_loaded_on_the_carrier_moves_once
 * - an_older_carrier_iomcu_keeps_the_old_numbers_until_4_48
 *
 * A chosen port that is not ready stays the destination: prog_link takes no
 * command for the servo outputs in its place.  The lock under an ARM asked
 * is test_kst_panel_screen's.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_screen_rig.h"

#include "prog5v_box.h"
#include "port_name.h"
#include "prog_choice.h"
#include "servo_spots.h"
#include "settings_file.h"
#include "settings_sensors.h"
#include "prog_link.h"
#include "ui_board.h"
#include "rbmod_told.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"
#include "../../shared/ui/outputs/port_view_test.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/supply/prog5v_box_test.h"
#include "../../shared/ui/supply/prog_choice_test.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)

/* The carrier's ports and their GPIO, J1 positions 1 to 4
 * (docs/Carrier.md). */
static const uint8_t k_pins[4] = { 0u, 13u, 14u, 15u };

/* ------------------------------------------------------------ the seams */

/* A settings medium in memory: what a restart loads. */
static float g_kept[SETTING_COUNT];
static bool  g_have_kept;

static bool mem_load(float *values, int count)
{
    if (!g_have_kept) {
        return false;
    }
    memcpy(values, g_kept, (size_t)count * sizeof(float));
    return true;
}

static bool mem_save(const float *values, int count)
{
    memcpy(g_kept, values, (size_t)count * sizeof(float));
    g_have_kept = true;
    return true;
}

static const settings_store_t k_mem = { mem_load, mem_save, NULL, NULL };

/* The asks prog_choice_tick(g_ms) makes, as the control task takes them. */
static int     g_asks;
static uint8_t g_ask_port;
static uint16_t g_ask_value;

static bool take_ask(uint8_t seq, uint8_t port, prog_link_ask_kind_t kind,
                     uint16_t value)
{
    (void)seq;
    CHECK_EQ(kind, PROG_LINK_ASK_FUNC);
    ++g_asks;
    g_ask_port = port;
    g_ask_value = value;
    return true;
}

static bool g_holds;

static bool hold_target(setting_id_t id)
{
    return g_holds && id == SET_SERVO_TARGET;
}

/* --------------------------------------------------------------- helpers */

/* The carrier's ports as read: every one on its GPIO, FUNC @p f[n]. */
static void view(const uint8_t *f)
{
    port_view_t v;
    port_view_unknown(&v);
    v.count = 4u;
    v.has_func = true;
    for (unsigned n = 0; n < 4u; ++n) {
        v.pin[n] = k_pins[n];
        v.func[n] = f[n];
    }
    port_view_set(&v);
}

/** @brief The clock of prog_choice_tick(), ms. */
static uint32_t g_ms;

static void all_none(void)
{
    static const uint8_t none[4] = { LINK_PG_FN_NONE, LINK_PG_FN_NONE,
                                     LINK_PG_FN_NONE, LINK_PG_FN_NONE };
    view(none);
}

/* A carrier of protocol @p minor at rest, nothing bound, PROG 5V on. */
static void carrier(uint16_t minor)
{
    fresh();
    g_have_kept = false;
    settings_set_store(&k_mem);
    settings_init();
    g_holds = false;
    settings_set_hold(hold_target);
    servo_screen_set_bench_armed(false);
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    outputs_screen_set_binding(&b);
    ui_board_set(RBMOD);
    rbmod_told();
    outputs_screen_set_prog_ports(4u, k_pins);
    all_none();
    prog_choice_reset();
    prog_choice_set_far_minor(minor);
    port_view_set_ask(take_ask);
    /* No ask left waiting from a case before. */
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
    g_asks = 0;
    prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
}

static void done(void)
{
    port_view_set_ask(NULL);
    settings_set_hold(NULL);
    settings_set_store(NULL);
    settings_init();
    prog5v_box_reset();
    port_view_t v;
    port_view_unknown(&v);
    port_view_set(&v);
    outputs_screen_set_prog_ports(OUTPUTS_PORTS_UNKNOWN, NULL);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog_choice_reset();
}

/* Whether a command reaches the servo outputs while the tester wants
 * @p target on the carrier and every port is parked at FUNC NONE: the
 * prog_link the panel runs, at 4.48. */
static bool command_taken(uint8_t target)
{
    uint16_t page[LINK_PG_REGS];
    memset(page, 0, sizeof(page));
    page[LINK_PG_COUNT] = 4u;
    for (unsigned n = 0; n < 4u; ++n) {
        page[LINK_PG_REG(n, LINK_PG_PIN)] = k_pins[n];
        page[LINK_PG_FUNC(n)] = (uint16_t)LINK_PG_FN_NONE;
        page[LINK_PG_FLAGS] |= LINK_PG_F_PARKED(n);
    }
    prog_link_t pl;
    prog_link_init(&pl);
    prog_link_came_up(&pl, LINK_MINOR_RBMOD_PORTS);
    prog_link_read(&pl, page, 0u);
    prog_link_want(&pl, target, prog_choice_want_pwm());
    CHECK_EQ(prog_link_wanted(&pl), 0u);
    CHECK_EQ(prog_link_drive(&pl).target, target);
    return prog_link_command(&pl, false);
}

/* ----------------------------------------------------------------- cases */

TEST_CASE(each_of_the_four_ports_is_chosen_and_kept_over_a_restart)
{
    char line[64];

    carrier(LINK_MINOR_RBMOD_PORTS);
    CHECK(prog_choice_offered());
    CHECK_EQ(prog_choice_port(), 0u);
    for (uint8_t port = 1u; port <= 4u; ++port) {
        CHECK(prog_choice_pick(port));
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), port);
        CHECK(settings_save_asked());
        CHECK(settings_save());
        /* A restart: the values from the medium, the far end anew. */
        settings_set(SET_SERVO_TARGET, 0.0f);
        settings_init();
        prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
        CHECK_EQ(prog_choice_port(), port);
        port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_LONG, line,
                       sizeof(line));
        char want[32];
        snprintf(want, sizeof(want), "J1-%u PROG PORT", 5u - port);
        CHECK_STR_EQ(line, want);
    }
    /* OUTPUTS again, and past the last port nothing. */
    CHECK(prog_choice_pick(0u));
    CHECK_EQ(prog_choice_port(), 0u);
    CHECK(!prog_choice_pick(5u));
    CHECK_EQ(prog_choice_port(), 0u);
    done();
}

TEST_CASE(the_choice_is_locked_while_armed_or_a_programmer_holds_a_port)
{
    char line[64];

    carrier(LINK_MINOR_RBMOD_PORTS);
    CHECK(prog_choice_pick(2u));
    CHECK(!prog_choice_lock_line(line, sizeof(line)));
    CHECK_STR_EQ(line, "");

    servo_screen_set_bench_armed(true);
    CHECK(prog_choice_locked());
    CHECK(!prog_choice_pick(3u));
    CHECK_EQ(prog_choice_port(), 2u);
    CHECK(prog_choice_lock_line(line, sizeof(line)));
    CHECK_STR_EQ(line, TR(OUT_PORT_LOCKED));
    servo_screen_set_bench_armed(false);

    g_holds = true;
    CHECK(prog_choice_locked());
    CHECK(!prog_choice_pick(1u));
    CHECK_EQ(prog_choice_port(), 2u);
    CHECK(prog_choice_lock_line(line, sizeof(line)));
    CHECK_STR_EQ(line, TR(OUT_PORT_HELD));
    g_holds = false;

    CHECK(prog_choice_pick(1u));
    CHECK_EQ(prog_choice_port(), 1u);
    done();
}

TEST_CASE(an_older_iomcu_and_a_board_whose_pins_are_chosen_are_unchanged)
{
    /* A carrier of 4.47: its ports numbered GP13 first, nothing offered,
     * and the IOmcu's TARGET stays 0 whatever the setting says. */
    carrier(LINK_MINOR_RBMOD_PORTS - 1u);
    CHECK(prog_choice_carrier());
    CHECK(!prog_choice_offered());
    CHECK(!prog_choice_pick(1u));
    settings_set(SET_SERVO_TARGET, 2.0f);
    CHECK_EQ(prog_choice_want_target(), 0u);
    CHECK(!prog_choice_want_pwm());
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 0);
    CHECK_EQ(prog_choice_text(TX_KP_NEED_TARGET_2),
             (int)TX_PC_OLD_IOMCU_RBMOD);
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    CHECK_EQ(prog_choice_text(TX_KP_NEED_TARGET_2), (int)TX_PC_NEED_PORT_2);
    CHECK_EQ(prog_choice_text(TX_KP_NEED_TARGET), (int)TX_KP_NEED_TARGET);

    /* The servo nodes' boards, whose ports did not move: offered from 4.36
     * as before 4.48, and below it the update line names 4.36. */
    static const uint16_t k_nodes[2] = { (uint16_t)OUTBIND_BOARD_RSN,
                                         (uint16_t)OUTBIND_BOARD_RSN9 };
    for (unsigned n = 0; n < 2u; ++n) {
        ui_board_set(k_nodes[n]);
        CHECK(prog_choice_carrier());
        CHECK(!prog_choice_rbmod());
        prog_choice_set_far_minor(LINK_MINOR_CARRIER_PWM);
        CHECK(prog_choice_offered());
        prog_choice_set_far_minor((uint16_t)(LINK_MINOR_CARRIER_PWM - 1u));
        CHECK(!prog_choice_offered());
        CHECK_EQ(prog_choice_text(TX_KP_NEED_TARGET_2), (int)TX_PC_OLD_IOMCU);
    }
    ui_board_set(RBMOD);
    rbmod_told();
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);

    /* The module: the settings pass through, no ask, no refusal, no 5V. */
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    prog5v_box_publish(2u, 21u, PROG5V_HELD_NONE);
    CHECK(!prog_choice_carrier());
    CHECK(!prog_choice_offered());
    settings_set(SET_SERVO_TARGET, 3.0f);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    CHECK_EQ(prog_choice_want_target(), 3u);
    CHECK(prog_choice_want_pwm());
    settings_set(SET_SERVO_PORT_PWM, 0.0f);
    CHECK(!prog_choice_want_pwm());
    CHECK(!prog_choice_needs_5v());
    CHECK(!prog_choice_refusal(4u, NULL, 0u));
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 0);
    CHECK_EQ(prog_choice_text(TX_KP_NEED_TARGET_2), (int)TX_KP_NEED_TARGET_2);
    done();
}

TEST_CASE(the_funcs_follow_the_choice_one_ask_at_a_time)
{
    static const uint8_t on1[4] = { LINK_PG_FN_SERVO_PWM, LINK_PG_FN_NONE,
                                    LINK_PG_FN_NONE, LINK_PG_FN_NONE };
    static const uint8_t on3[4] = { LINK_PG_FN_NONE, LINK_PG_FN_NONE,
                                    LINK_PG_FN_SERVO_PWM, LINK_PG_FN_NONE };

    carrier(LINK_MINOR_RBMOD_PORTS);
    view(on1);
    CHECK(prog_choice_pick(3u));
    /* The port stays the destination while its SERVO PWM is asked for: the
     * IOmcu's TARGET waits (the port is parked, not bound) and the tester
     * takes no command but a release, so nothing reaches the outputs. */
    CHECK_EQ(prog_choice_want_target(), 3u);
    CHECK(!command_taken(prog_choice_want_target()));
    /* J1-4 back to NONE first, so no two ports hold a slice. */
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 1);
    CHECK_EQ(g_ask_port, 0u);
    CHECK_EQ(g_ask_value, LINK_PG_FN_NONE);
    prog_choice_tick(g_ms);                       /* it waits: no second ask */
    CHECK_EQ(g_asks, 1);
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
    all_none();
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 2);
    CHECK_EQ(g_ask_port, 2u);
    CHECK_EQ(g_ask_value, LINK_PG_FN_SERVO_PWM);
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
    view(on3);
    CHECK_EQ(prog_choice_want_target(), 3u);
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 2);                      /* all in line: nothing */

    /* A refused ask is not made again until the ports change. */
    CHECK(prog_choice_pick(2u));
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 3);
    CHECK_EQ(g_ask_port, 2u);
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_REFUSED);
    prog_choice_tick(g_ms);
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 3);
    view(on3);                                /* the same read */
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 3);
    all_none();                               /* the ports moved */
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 4);
    CHECK_EQ(g_ask_port, 1u);
    CHECK_EQ(g_ask_value, LINK_PG_FN_SERVO_PWM);
    done();
}

/* An ask without an answer, or refused as busy, is made again after 2s while
 * the port reads another FUNC, across the clock's wrap too; the port is not
 * refused meanwhile. */
TEST_CASE(an_ask_without_an_answer_is_made_again)
{
    static const uint8_t pwm1[4] = { LINK_PG_FN_SERVO_PWM, LINK_PG_FN_NONE,
                                     LINK_PG_FN_NONE, LINK_PG_FN_NONE };
    carrier(LINK_MINOR_RBMOD_PORTS);
    g_ms = UINT32_MAX - 500u;
    settings_set(SET_SERVO_TARGET, 1.0f);
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 1);
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_AGAIN);
    prog_choice_tick(g_ms);
    g_ms += 1999u;
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 1);
    CHECK(!prog_choice_no_drive(1u, NULL, 0u));
    g_ms += 1u;
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 2);
    CHECK_EQ(g_ask_port, 0u);
    CHECK_EQ(g_ask_value, LINK_PG_FN_SERVO_PWM);
    /* The next write landed and its reply was lost: nothing to ask. */
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_AGAIN);
    prog_choice_tick(g_ms);
    view(pwm1);
    g_ms += 2000u;
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 2);
    /* A refusal stands, but not of a port that reads SERVO PWM. */
    all_none();
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 3);
    view(pwm1);
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_REFUSED);
    prog_choice_tick(g_ms);
    CHECK(!prog_choice_no_drive(1u, NULL, 0u));
    g_ms = 0u;
    done();
}

/* A port is refused as the PROG page reads it, and not while a change of it
 * is on its way. */
TEST_CASE(a_port_the_iomcu_cannot_drive_is_refused_once_settled)
{
    static const uint8_t pwm1[4] = { LINK_PG_FN_SERVO_PWM, LINK_PG_FN_NONE,
                                     LINK_PG_FN_NONE, LINK_PG_FN_NONE };
    char b[64];
    /* The carrier: its FUNC is on its way until the IOmcu refuses it. */
    carrier(LINK_MINOR_RBMOD_PORTS);
    CHECK(!prog_choice_no_drive(1u, b, sizeof(b)));
    settings_set(SET_SERVO_TARGET, 1.0f);
    prog_choice_tick(g_ms);
    CHECK_EQ(port_view_ask_state(NULL, NULL), PROG_LINK_ASK_WAITING);
    CHECK(!prog_choice_no_drive(1u, b, sizeof(b)));
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_REFUSED);
    prog_choice_tick(g_ms);
    CHECK(prog_choice_no_drive(1u, b, sizeof(b)));
    CHECK_STR_EQ(b, "J1-4 PROG PORT TAKES NO SERVO PWM: CHOOSE ANOTHER PORT");
    CHECK(!prog_choice_no_drive(2u, b, sizeof(b)));
    CHECK_STR_EQ(b, "");
    view(pwm1);
    CHECK(!prog_choice_no_drive(1u, NULL, 0u));
    done();

    /* A board wired by hand: the pin and the FUNC as the page reads. */
    fresh();
    port_view_set_ask(take_ask);
    port_view_t v;
    port_view_unknown(&v);
    port_view_set(&v);
    CHECK(!prog_choice_no_drive(1u, b, sizeof(b)));     /* not read */
    v.count = 2u;
    v.has_func = true;
    v.pin[0] = PORT_VIEW_NO_PIN;
    v.pin[1] = 13u;
    v.func[0] = v.func[1] = LINK_PG_FN_SERVO_PWM;
    port_view_set(&v);
    CHECK(prog_choice_no_drive(1u, b, sizeof(b)));
    CHECK_STR_EQ(b, "PROG PORT 1 HAS NO PIN: SET ONE ON OUTPUTS");
    CHECK(!prog_choice_no_drive(2u, b, sizeof(b)));
    CHECK(prog_choice_no_drive(3u, b, sizeof(b)));      /* it has two */
    v.refused = 2u;
    port_view_set(&v);
    CHECK(prog_choice_no_drive(2u, NULL, 0u));
    v.refused = 0u;
    v.func[1] = LINK_PG_FN_NONE;
    port_view_set(&v);
    CHECK(prog_choice_no_drive(2u, b, sizeof(b)));
    CHECK_STR_EQ(b, "PROG PORT 2 IS NOT SET TO SERVO PWM: SEE OUTPUTS");
    /* Asked on OUTPUTS and not answered: not settled. */
    CHECK(port_view_ask(1u, PROG_LINK_ASK_FUNC, LINK_PG_FN_SERVO_PWM));
    CHECK(!prog_choice_no_drive(2u, b, sizeof(b)));
    port_view_set_ask_state(port_view_ask_seq(), PROG_LINK_ASK_DONE);
    CHECK(prog_choice_no_drive(2u, b, sizeof(b)));
    done();
}

TEST_CASE(progp01_beside_a_bound_pwm04_is_refused_by_name)
{
    static const uint8_t on1[4] = { LINK_PG_FN_SERVO_PWM, LINK_PG_FN_NONE,
                                    LINK_PG_FN_NONE, LINK_PG_FN_NONE };
    char line[64];

    carrier(LINK_MINOR_RBMOD_PORTS);
    CHECK(!prog_choice_refusal(1u, line, sizeof(line)));
    CHECK(prog_choice_pick(1u));
    view(on1);
    CHECK_EQ(prog_choice_want_target(), 1u);

    /* J2-1 (GPIO 1) bound as a servo output: slice 0 is the binding's. */
    choose_named("SERVO PWM");
    const int pos = 0;                       /* J2-1 */
    tap(OU_GRID_X + (pos / OU_GRID_ROWS) * (OU_CELL_W + OU_CELL_GAP) + OU_CELL_W / 2,
        OU_GRID_Y + (pos % OU_GRID_ROWS) * (OU_CELL_H + OU_ROW_GAP) + OU_CELL_H / 2);
    CHECK_EQ(s_applied, 1);
    CHECK(prog_choice_refusal(1u, line, sizeof(line)));
    CHECK_STR_EQ(line, "J1-4 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)");
    ui_text_set_language(UI_LANG_DE);
    CHECK(prog_choice_refusal(1u, line, sizeof(line)));
    CHECK_STR_EQ(line, "J1-4 TEILT PWM-SLICE 0 MIT J2-1 (GPIO 1)");
    ui_text_set_language(UI_LANG_EN);
    /* The order before 4.48: GPIO 0 is port 4, and the names say the GPIO. */
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS - 1u);
    CHECK(!prog_choice_refusal(1u, line, sizeof(line)));
    CHECK(prog_choice_refusal(4u, line, sizeof(line)));
    CHECK_STR_EQ(line, "GPIO 0 SHARES PWM SLICE 0 WITH J2-1 (GPIO 1)");
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    /* The other ports are free; J1-4 takes no choice, has no TARGET,
     * and is asked back to NONE. */
    for (uint8_t port = 2u; port <= 4u; ++port) {
        CHECK(!prog_choice_refusal(port, NULL, 0u));
    }
    CHECK(!prog_choice_pick(1u));
    /* J1-4 stays the destination, without a pulse: no command reaches
     * the outputs in its place. */
    CHECK_EQ(prog_choice_want_target(), 1u);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    CHECK(!prog_choice_want_pwm());
    CHECK(!command_taken(prog_choice_want_target()));
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 1);
    CHECK_EQ(g_ask_port, 0u);
    CHECK_EQ(g_ask_value, LINK_PG_FN_NONE);
    /* The binding is left as it was. */
    CHECK_EQ(s_applied, 1);
    done();
}

/* A touch on SERVO's LIVE screen, in its own coordinates. */
static void sv_tap(const ui_screen_t *sv, int x, int y)
{
    const touch_event_t d = { .type = TOUCH_EVENT_DOWN,
                              .point = { .id = 1, .x = (int16_t)x,
                                         .y = (int16_t)y, .strength = 40 } };
    touch_event_t u = d;
    u.type = TOUCH_EVENT_UP;
    sv->event(&d);
    sv->event(&u);
}

/** @brief Pixels of the warning colour in @p r of a panel-sized buffer.
 *  @param px the buffer @param r the rectangle @return their count */
static int warn_px_in(const gfx_color_t *px, gfx_rect_t r)
{
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += (px[(size_t)y * UI_PANEL_W + x] == ui_theme_color(UI_C_WARN));
        }
    }
    return n;
}

/* SERVO's PORT button on the carrier: each port's entry as OUTPUTS names
 * it, J1-4 beside a bound J2-1 with its refusal line and no pick, and
 * a free port picked through prog_choice_pick().  The refused entry's
 * line is drawn in the warning colour. */
TEST_CASE(servos_port_button_offers_the_carriers_ports_and_their_refusals)
{
    carrier(LINK_MINOR_RBMOD_PORTS);
    choose_named("SERVO PWM");
    const int pos = 0;                       /* J2-1 */
    tap(OU_GRID_X + (pos / OU_GRID_ROWS) * (OU_CELL_W + OU_CELL_GAP) + OU_CELL_W / 2,
        OU_GRID_Y + (pos % OU_GRID_ROWS) * (OU_CELL_H + OU_ROW_GAP) + OU_CELL_H / 2);
    CHECK_EQ(s_applied, 1);
    const ui_screen_t *sv = servo_fn_screen(SERVO_FN_LIVE);
    sv->reset();
    servo_screen_show_fn(SERVO_FN_LIVE);
    sv_tap(sv, SV_PORT_X, SV_PORT_Y);
    CHECK_EQ(servo_screen_port_choices(), 5);
    char want[64];
    bool refused = false;
    CHECK(prog_choice_refusal(1u, want, sizeof(want)));
    CHECK_STR_EQ(servo_screen_port_choice(4, &refused), want);
    CHECK(refused);
    for (int row = 1; row <= 3; ++row) {
        snprintf(want, sizeof(want), "J1-%d PROG PORT", row);
        CHECK_STR_EQ(servo_screen_port_choice(row, &refused), want);
        CHECK(!refused);
    }
    /* The version moves under the open list, a finger on its last entry:
     * the list closes and nothing is chosen. */
    const int before = settings_get_int(SET_SERVO_TARGET);
    sv->tick(0.025f);
    CHECK_EQ(servo_screen_port_choices(), 5);
    const gfx_rect_t last = servo_screen_port_choice_rect(4);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1,
                                   .x = (int16_t)(last.x + last.w / 2),
                                   .y = (int16_t)(last.y + last.h / 2),
                                   .strength = 40 } };
    sv->event(&e);
    rbmod_untold(BOARD_REV_NONE);
    sv->tick(0.025f);
    CHECK_EQ(servo_screen_port_choices(), -1);
    e.type = TOUCH_EVENT_UP;
    sv->event(&e);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), before);
    rbmod_told();
    sv->tick(0.025f);
    sv_tap(sv, SV_PORT_X, SV_PORT_Y);
    CHECK_EQ(servo_screen_port_choices(), 5);
    /* Drawn: the refused entry's line in the warning colour, a free
     * entry's without it. */
    static gfx_color_t px[UI_PANEL_W * UI_PANEL_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    sv->tick(0.025f);
    sv->render(&c, 0);
    CHECK(warn_px_in(px, servo_screen_port_choice_rect(4)) > 0);
    CHECK_EQ(warn_px_in(px, servo_screen_port_choice_rect(2)), 0);
    /* The refused entry takes no pick and leaves the list open. */
    gfx_rect_t r = servo_screen_port_choice_rect(4);
    sv_tap(sv, r.x + r.w / 2, r.y + r.h / 2);
    CHECK_EQ(prog_choice_port(), 0u);
    CHECK_EQ(servo_screen_port_choices(), 5);
    r = servo_screen_port_choice_rect(2);          /* J1-2, GPIO 14 */
    sv_tap(sv, r.x + r.w / 2, r.y + r.h / 2);
    CHECK_EQ(prog_choice_port(), 3u);
    CHECK_EQ(servo_screen_port_choices(), -1);
    done();
}

TEST_CASE(no_pulse_without_the_prog_5v)
{
    static const uint8_t on2[4] = { LINK_PG_FN_NONE, LINK_PG_FN_SERVO_PWM,
                                    LINK_PG_FN_NONE, LINK_PG_FN_NONE };

    carrier(LINK_MINOR_RBMOD_PORTS);
    CHECK(prog_choice_pick(2u));
    view(on2);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    CHECK(!prog_choice_needs_5v());
    CHECK(prog_choice_want_pwm());
    /* PROG 5V off, by hand or by a cut: the pulse is not asked for. */
    prog5v_box_publish(2u, 21u, PROG5V_HELD_NONE);
    CHECK(prog_choice_needs_5v());
    CHECK(!prog_choice_want_pwm());
    CHECK_EQ(prog_choice_want_target(), 2u);   /* the port stays chosen */
    prog5v_box_publish(1u, 21u, PROG5V_HELD_NONE);      /* not read */
    CHECK(!prog_choice_want_pwm());
    prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
    CHECK(prog_choice_want_pwm());
    /* PORT PWM OFF is OFF whatever the 5V. */
    settings_set(SET_SERVO_PORT_PWM, 0.0f);
    CHECK(!prog_choice_want_pwm());
    /* J1-3's entry with the box off, which is on SERVO and not here:
     * PORT PWM ON is taken and saved, the line says the pulse waits for
     * the box on SERVO, and no pulse is asked until the box reads ON. */
    prog5v_box_publish(2u, 21u, PROG5V_HELD_NONE);
    tap(OU_COL_X + OU_COL_W / 2, OU_DD_Y + OU_DD_H / 2);
    tap(OU_POP_X(1), OU_POP_ROW_Y(2));       /* J1-3, PROG PORT 2 */
    CHECK_EQ(outputs_screen_port_shown(), 1);
    CHECK_STR_EQ(reason(), "");
    (void)settings_save();
    tap(OU_SEG_X(0), OU_PWM_Y);              /* PORT PWM ON: taken */
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
    CHECK(settings_save_asked());
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        CHECK_STR_EQ(reason(), TR(PC_PWM_WAITS_5V));
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(reason(),
                 "PORT PWM ON: ARM ON SERVO SWITCHES PROG 5V AND PULSES ON");
    CHECK(!prog_choice_want_pwm());
    /* The FUNC stays SERVO PWM: nothing is asked of the port. */
    const int asks = g_asks;
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, asks);
    prog5v_box_publish(3u, 21u, PROG5V_HELD_NONE);
    CHECK(prog_choice_want_pwm());
    CHECK_STR_EQ(reason(), "");
    /* SERVO TESTER on the entry: OUTPUTS, then PORT 2 again. */
    tap(OU_SEG_X(0), OU_TESTER_Y);
    CHECK_EQ(prog_choice_port(), 0u);
    CHECK_STR_EQ(reason(), TR(OUT_PORT_PWM_NEEDS));
    CHECK(prog_choice_pick(1u));             /* another port */
    char on[64];
    snprintf(on, sizeof(on), TR(OUT_PORT_TESTER_ON), "J1-4 PROG PORT");
    CHECK_STR_EQ(reason(), on);
    /* The version not told: the port's GPIO. */
    rbmod_untold(BOARD_REV_OLD);
    CHECK_STR_EQ(reason(), "SERVO TESTER DRIVES GPIO 0 PROG PORT 1");
    rbmod_told();
    /* A servo node's port. */
    settings_set(SET_SERVO_TARGET, 7.0f);
    CHECK_STR_EQ(reason(), "SERVO TESTER DRIVES NODE S3");
    settings_set(SET_SERVO_TARGET, 13.0f);
    CHECK_STR_EQ(reason(), "SERVO TESTER DRIVES NODE S9");
    settings_set(SET_SERVO_TARGET, 1.0f);
    tap(OU_SEG_X(1), OU_TESTER_Y);
    CHECK_EQ(prog_choice_port(), 2u);
    /* ARMED: the segment takes nothing and the line says why. */
    servo_screen_set_bench_armed(true);
    tap(OU_SEG_X(0), OU_TESTER_Y);
    CHECK_EQ(prog_choice_port(), 2u);
    CHECK_STR_EQ(reason(), TR(OUT_PORT_LOCKED));
    servo_screen_set_bench_armed(false);
    /* OUTPUTS as the target: no 5V is needed. */
    CHECK(prog_choice_pick(0u));
    prog5v_box_publish(2u, 21u, PROG5V_HELD_NONE);
    CHECK(!prog_choice_needs_5v());
    done();
}

/* The edges: no buffer, a port past the four, ports not read yet. */
TEST_CASE(the_edges_take_no_buffer_and_ask_nothing_unread)
{
    char line[32] = "x";

    carrier(LINK_MINOR_RBMOD_PORTS);
    CHECK(!prog_choice_lock_line(NULL, 0u));
    CHECK(!prog_choice_lock_line(line, 0u));
    CHECK(!prog_choice_refusal(0u, line, sizeof(line)));
    CHECK(!prog_choice_refusal(5u, NULL, 0u));
    CHECK(prog_choice_pick(3u));
    port_view_t v;
    port_view_unknown(&v);
    port_view_set(&v);
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 0);
    v.count = 4u;
    v.has_func = false;
    port_view_set(&v);
    prog_choice_tick(g_ms);
    CHECK_EQ(g_asks, 0);
    done();
}

/* From a stored servo node target (NODE S1 to S9, 5 to 13) the carrier's
 * choice writes the setting again: OUTPUTS is 0 and port n is n, both
 * through prog_choice_pick() and through the PORT list's entries, though
 * prog_choice_port() reads every node target as 0. */
TEST_CASE(a_node_target_goes_back_to_outputs_and_each_port_on_the_carrier)
{
    for (uint8_t want = 0u; want <= LINK_PG_PORTS_MAX; ++want) {
        carrier(LINK_MINOR_RBMOD_PORTS);
        settings_set(SET_SERVO_TARGET, 7.0f);           /* NODE S3 */
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 7);
        CHECK_EQ(prog_choice_port(), 0u);
        (void)settings_save();
        CHECK(prog_choice_pick(want));
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), (int)want);
        CHECK(settings_save_asked());
        done();
    }
    for (int entry = 0; entry <= (int)LINK_PG_PORTS_MAX; ++entry) {
        carrier(LINK_MINOR_RBMOD_PORTS);
        settings_set(SET_SERVO_TARGET, 13.0f);          /* NODE S9 */
        const ui_screen_t *sv = servo_fn_screen(SERVO_FN_LIVE);
        sv->reset();
        servo_screen_show_fn(SERVO_FN_LIVE);
        sv_tap(sv, SV_PORT_X, SV_PORT_Y);
        CHECK_EQ(servo_screen_port_choices(), 1 + (int)LINK_PG_PORTS_MAX);
        const gfx_rect_t r = servo_screen_port_choice_rect(entry);
        sv_tap(sv, r.x + r.w / 2, r.y + r.h / 2);
        /* J2, then J1-1 to J1-4: GPIO 15, 14, 13 and 0, ports 4 to 1. */
        static const int k_port[5] = { 0, 4, 3, 2, 1 };
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), k_port[entry]);
        CHECK_EQ(servo_screen_port_choices(), -1);
        done();
    }
}

/* ----------------------------------------------- the port order of 4.48 */

/* Port n in the order before 4.48: GPIO 13, 14, 15, 0. */
static const uint8_t k_old_pins[4] = { 13u, 14u, 15u, 0u };

/* What ui_board_apply_pins() reports moved. */
static int g_moved_target;

static void moved(setting_id_t id)
{
    if (id == SET_SERVO_TARGET) {
        ++g_moved_target;
    }
}

/* A store written in the order before 4.48: SERVO TESTER at port @p old,
 * 0x41 CH1 watching port @p old, no rbmod_ports (0); then a restart with
 * no board recorded yet. */
static void old_store(int old)
{
    fresh();
    g_have_kept = false;
    settings_set_store(&k_mem);
    settings_init();
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    (void)ui_board_apply_pins(NULL);
    settings_set(SET_SERVO_TARGET, (float)old);
    settings_set(SET_INA_W(3), (float)(SENS_W_PORT_1 + old - 1));
    settings_set(SET_RBMOD_PORTS, 0.0f);
    CHECK(settings_save());
    settings_init();
    g_moved_target = 0;
    /* An IOmcu of 4.48, which numbers its ports by position. */
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
}

TEST_CASE(a_store_in_the_old_port_order_lands_on_the_same_pin)
{
    for (int old = 1; old <= 4; ++old) {
        old_store(old);
        /* No board yet: nothing moves. */
        (void)ui_board_apply_pins(moved);
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), old);
        CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 0);
        /* The carrier: the same GPIO under its position number. */
        ui_board_set(RBMOD);
        rbmod_told();
        CHECK(ui_board_apply_pins(moved));
        const int now = settings_get_int(SET_SERVO_TARGET);
        CHECK(now >= 1 && now <= 4);
        CHECK_EQ(k_pins[now - 1], k_old_pins[old - 1]);
        CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1 + now - 1);
        CHECK_EQ(g_moved_target, 1);
        CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 1);
        CHECK(settings_save_asked());
        CHECK(settings_save());
        /* A restart and the carrier again: moved once only. */
        settings_init();
        ui_board_set(OUTBIND_BOARD_UNKNOWN);
        (void)ui_board_apply_pins(NULL);
        ui_board_set(RBMOD);
        rbmod_told();
        CHECK(ui_board_apply_pins(moved));
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), now);
        CHECK_EQ(g_moved_target, 1);
        done();
    }
    /* The outputs (0) and a node port (5) are no programming port. */
    static const int k_other[2] = { 0, 5 };
    for (unsigned k = 0; k < 2u; ++k) {
        old_store(k_other[k]);
        ui_board_set(RBMOD);
        rbmod_told();
        CHECK(ui_board_apply_pins(moved));
        CHECK_EQ(settings_get_int(SET_SERVO_TARGET), k_other[k]);
        CHECK_EQ(g_moved_target, 0);
        CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 1);
        done();
    }
}

TEST_CASE(a_board_whose_ports_did_not_move_keeps_the_numbers)
{
    /* The module: its ports are on the pins chosen for them. */
    old_store(3);
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    CHECK(ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 3);
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1 + 2);
    /* Off the carrier no output channel moves either. */
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 2);
    /* The carrier after it: the numbers are taken as they are. */
    ui_board_set(RBMOD);
    rbmod_told();
    CHECK(ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 3);
    CHECK_EQ(g_moved_target, 0);
    done();
    /* A store of 4.48 or later (rbmod_ports 1) on the carrier. */
    old_store(2);
    settings_set(SET_RBMOD_PORTS, 1.0f);
    ui_board_set(RBMOD);
    rbmod_told();
    CHECK(ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
    CHECK_EQ(g_moved_target, 0);
    done();
}

TEST_CASE(a_file_of_the_old_order_loaded_on_the_carrier_moves_once)
{
    /* The carrier linked, its numbers moved; then LOAD SETTINGS of a
     * backup written before 4.48: PORT 1 (GPIO 13), 0x41 CH1 at PORT 4
     * (GPIO 0), no rbmod_ports. */
    old_store(3);
    ui_board_set(RBMOD);
    rbmod_told();
    CHECK(ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 1);
    static const char k_file[] =
        "rcbench settings, format 1\n"
        "Panel: 0.23.15\n"
        "Written: not known\n"
        "srv_target = PORT 1\n"
        "end\n";
    static sf_load_t l;
    CHECK_EQ(sf_parse(k_file, sizeof(k_file) - 1u, &l, NULL), SF_OK);
    (void)sf_apply(&l);
    settings_set(SET_INA_W(3), (float)(SENS_W_PORT_1 + 3));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 0);
    /* The next frame, the board unchanged: GPIO 13 is PORT 2, GPIO 0
     * PORT 1. */
    g_moved_target = 0;
    CHECK(ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1);
    CHECK_EQ(g_moved_target, 1);
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 1);
    /* Once per file: the frames after it move nothing. */
    CHECK(!ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
    CHECK_EQ(g_moved_target, 1);
    /* A file of 4.48 or later carries the key and is taken as it is. */
    static const char k_new[] =
        "rcbench settings, format 1\n"
        "Panel: 0.23.15\n"
        "Written: not known\n"
        "srv_target = PORT 1\n"
        "rbmod_ports = 2\n"
        "end\n";
    CHECK_EQ(sf_parse(k_new, sizeof(k_new) - 1u, &l, NULL), SF_OK);
    (void)sf_apply(&l);
    CHECK(!ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    done();
}

TEST_CASE(an_older_carrier_iomcu_keeps_the_old_numbers_until_4_48)
{
    /* Only the panel updated: the carrier's IOmcu speaks 4.47 and numbers
     * GPIO 13 as port 1.  The stored PORT 1 and the watch at PORT 1 stay
     * as they are, and what the panel sends names GPIO 13. */
    old_store(1);
    prog_choice_set_far_minor((uint16_t)(LINK_MINOR_RBMOD_PORTS - 1u));
    ui_board_set(RBMOD);
    rbmod_told();
    (void)ui_board_apply_pins(moved);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    CHECK_EQ(settings_get_int(SET_INA_W(3)), SENS_W_PORT_1);
    CHECK_EQ(settings_sensors_watch_code(settings_get_int(SET_INA_W(3))),
             (uint16_t)LINK_SM_WATCH_PORT(0u));
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 0);
    CHECK_EQ(g_moved_target, 0);
    /* Every frame asks again; with no link nothing moves either. */
    prog_choice_set_far_minor(0u);
    CHECK(!ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    /* The IOmcu updated to 4.48: GPIO 13 is port 2 now, and moves. */
    prog_choice_set_far_minor(LINK_MINOR_RBMOD_PORTS);
    CHECK(ui_board_apply_pins(moved));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 2);
    CHECK_EQ(settings_sensors_watch_code(settings_get_int(SET_INA_W(3))),
             (uint16_t)LINK_SM_WATCH_PORT(1u));
    CHECK_EQ(settings_get_int(SET_RBMOD_PORTS), 1);
    done();
}

int main(void)
{
    RUN(each_of_the_four_ports_is_chosen_and_kept_over_a_restart);
    RUN(the_choice_is_locked_while_armed_or_a_programmer_holds_a_port);
    RUN(an_older_iomcu_and_a_board_whose_pins_are_chosen_are_unchanged);
    RUN(the_funcs_follow_the_choice_one_ask_at_a_time);
    RUN(an_ask_without_an_answer_is_made_again);
    RUN(a_port_the_iomcu_cannot_drive_is_refused_once_settled);
    RUN(progp01_beside_a_bound_pwm04_is_refused_by_name);
    RUN(a_store_in_the_old_port_order_lands_on_the_same_pin);
    RUN(a_board_whose_ports_did_not_move_keeps_the_numbers);
    RUN(a_file_of_the_old_order_loaded_on_the_carrier_moves_once);
    RUN(an_older_carrier_iomcu_keeps_the_old_numbers_until_4_48);
    RUN(servos_port_button_offers_the_carriers_ports_and_their_refusals);
    RUN(no_pulse_without_the_prog_5v);
    RUN(the_edges_take_no_buffer_and_ask_nothing_unread);
    RUN(a_node_target_goes_back_to_outputs_and_each_port_on_the_carrier);
    return test_summary("prog_choice");
}
