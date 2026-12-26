/**
 * @file test_port_name.c
 * @brief The names of the bench's ports (port_name.h): connector and
 *        position on the rbmod carrier V1 and V2, the GPIO on a module, S1 to
 *        S9 on the servo node(9x)'s board, the port of an IOmcu older than
 *        protocol 4.48 by its GPIO, and the 25 and 20 cells the PORT button
 *        and a READY card hold.
 *
 * Cases:
 * - a_pin_has_the_place_of_the_version_chosen
 * - port_n_is_position_n_of_j1_on_both_versions
 * - an_old_iomcus_port_is_named_by_its_gpio
 * - a_module_names_the_gpio_and_then_the_port
 * - a_listed_port_has_the_pin_last_read
 * - the_outputs_are_j2_on_the_carrier
 * - the_places_of_several_pins_share_their_connector
 * - the_servo_line_leads_with_the_place_on_every_board
 * - every_name_fits_its_field_in_every_language
 * - no_buffer_and_no_such_port_write_nothing
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "link_pages.h"
#include "out_bind.h"
#include "port_name.h"
#include "port_ref.h"
#include "port_view.h"
#include "prog_choice.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_text.h"

#define PIN(n) ((uint64_t)1u << (n))

/** @brief The bench on @p board, the carrier of version @p rev, its IOmcu
 *         speaking link protocol 4.@p minor, 0 for none linked. */
static void bench(uint16_t board, uint8_t rev, uint16_t minor)
{
    settings_init();
    ui_text_set_language(UI_LANG_EN);
    prog_choice_reset();
    ui_board_set(board);
    outbind_rbmod_rev_set(rev);
    prog_choice_set_far_minor(minor);
}

/** @brief The carrier of version @p rev on an IOmcu of 4.61. */
static void carrier(uint8_t rev)
{
    bench(OUTBIND_BOARD_RBMOD, rev, 61u);
}

/** @brief A module, its pins chosen. */
static void module(void)
{
    bench(OUTBIND_BOARD_PICO_HEADER, OUTBIND_RBMOD_V2, 61u);
}

/** @brief Port @p port with @p gpio in @p form. */
static const char *prog(unsigned port, uint8_t gpio, port_name_form_t form)
{
    static char b[40];
    port_name_prog(port, gpio, form, b, sizeof(b));
    return b;
}

/** @brief The places of @p pins in @p cells. */
static const char *pins(uint64_t mask, unsigned cells)
{
    static char b[64];
    const size_t n = port_name_pins(b, sizeof(b), mask, cells);
    CHECK_EQ(n, strlen(b));
    CHECK(n <= cells);
    return b;
}

TEST_CASE(a_pin_has_the_place_of_the_version_chosen)
{
    static const struct {
        uint8_t     gpio;
        const char *v2;
        const char *v1;
    } k[] = { { 0u, "J1-1", "J1-2" },  { 13u, "J1-2", "J1-3" },
              { 14u, "J1-3", "J1-4" }, { 15u, "J1-4", "J1-1" },
              { 5u, "J2-1", "J2-1" },  { 4u, "J2-2", "J2-2" },
              { 2u, "J2-3", "J2-3" },  { 1u, "J2-4", "J2-4" } };
    char b[12];
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        carrier(OUTBIND_RBMOD_V2);
        CHECK_EQ(port_name_pin(k[i].gpio, b, sizeof(b)), 4u);
        CHECK_STR_EQ(b, k[i].v2);
        carrier(OUTBIND_RBMOD_V1);
        CHECK(port_name_place(OUTBIND_BOARD_RBMOD, k[i].gpio, b, sizeof(b)));
        CHECK_STR_EQ(b, k[i].v1);
    }
    /* The tap is on no signal connector: its GPIO. */
    CHECK(!port_name_place(OUTBIND_BOARD_RBMOD, 22u, b, sizeof(b)));
    CHECK_STR_EQ(b, "");
    CHECK_EQ(port_name_pin(22u, b, sizeof(b)), 7u);
    CHECK_STR_EQ(b, "GPIO 22");
    /* A connector for each output is named alone: S3 is GPIO 18. */
    CHECK(port_name_place(OUTBIND_BOARD_RSN9, 18u, b, sizeof(b)));
    CHECK_STR_EQ(b, "S3");
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
}

TEST_CASE(port_n_is_position_n_of_j1_on_both_versions)
{
    static const uint8_t revs[2] = { OUTBIND_RBMOD_V1, OUTBIND_RBMOD_V2 };
    for (unsigned r = 0u; r < 2u; ++r) {
        /* Linked, and before the first read of the IOmcu's pages. */
        for (unsigned linked = 0u; linked < 2u; ++linked) {
            bench(OUTBIND_BOARD_RBMOD, revs[r], linked ? 61u : 0u);
            for (unsigned n = 1u; n <= 4u; ++n) {
                char want[40];
                /* Whatever pin the page gives, and without one. */
                snprintf(want, sizeof(want), "J1-%u", n);
                CHECK_STR_EQ(prog(n, PORT_NAME_NO_PIN, PORT_NAME_SHORT), want);
                CHECK_STR_EQ(prog(n, 13u, PORT_NAME_SHORT), want);
                snprintf(want, sizeof(want), "J1-%u PROG PORT", n);
                CHECK_STR_EQ(prog(n, PORT_NAME_NO_PIN, PORT_NAME_PORT), want);
                CHECK_STR_EQ(prog(n, 13u, PORT_NAME_LONG), want);
                snprintf(want, sizeof(want), "J1-%u PROG PORT PWM OFF", n);
                CHECK_STR_EQ(prog(n, 13u, PORT_NAME_OFF), want);
                snprintf(want, sizeof(want), "J1-%u PWM OFF", n);
                CHECK_STR_EQ(prog(n, 13u, PORT_NAME_OFF_SHORT), want);
            }
        }
    }
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
}

TEST_CASE(an_old_iomcus_port_is_named_by_its_gpio)
{
    /* Ports 1 to 4 on GPIO 13, 14, 15 and 0. */
    static const char *const v2[4] = { "J1-2", "J1-3", "J1-4", "J1-1" };
    static const char *const v1[4] = { "J1-3", "J1-4", "J1-1", "J1-2" };
    for (unsigned n = 1u; n <= 4u; ++n) {
        bench(OUTBIND_BOARD_RBMOD, OUTBIND_RBMOD_V2,
              LINK_MINOR_RBMOD_PORTS - 1u);
        CHECK(prog_choice_old_order());
        CHECK_STR_EQ(prog(n, PORT_NAME_NO_PIN, PORT_NAME_SHORT), v2[n - 1u]);
        bench(OUTBIND_BOARD_RBMOD, OUTBIND_RBMOD_V1,
              LINK_MINOR_RBMOD_PORTS - 1u);
        CHECK_STR_EQ(prog(n, PORT_NAME_NO_PIN, PORT_NAME_SHORT), v1[n - 1u]);
    }
    bench(OUTBIND_BOARD_RBMOD, OUTBIND_RBMOD_V2, LINK_MINOR_RBMOD_PORTS);
    CHECK(!prog_choice_old_order());
    CHECK_STR_EQ(prog(1u, PORT_NAME_NO_PIN, PORT_NAME_SHORT), "J1-1");
    /* A module's ports never moved. */
    bench(OUTBIND_BOARD_PICO_HEADER, OUTBIND_RBMOD_V2, 36u);
    CHECK(!prog_choice_old_order());
}

TEST_CASE(a_module_names_the_gpio_and_then_the_port)
{
    static const uint16_t boards[2] = { OUTBIND_BOARD_PICO_HEADER,
                                        OUTBIND_BOARD_UNKNOWN };
    for (unsigned i = 0u; i < 2u; ++i) {
        bench(boards[i], OUTBIND_RBMOD_V2, 61u);
        CHECK_STR_EQ(prog(2u, 14u, PORT_NAME_SHORT), "PORT 2");
        CHECK_STR_EQ(prog(2u, 14u, PORT_NAME_PORT), "PROG PORT 2");
        CHECK_STR_EQ(prog(2u, 14u, PORT_NAME_LONG), "GPIO 14 PROG PORT 2");
        CHECK_STR_EQ(prog(2u, 14u, PORT_NAME_OFF), "GPIO 14 PORT 2 PWM OFF");
        CHECK_STR_EQ(prog(2u, 14u, PORT_NAME_OFF_SHORT), "PROG PORT 2 PWM OFF");
        CHECK_STR_EQ(prog(2u, PORT_NAME_NO_PIN, PORT_NAME_LONG), "PROG PORT 2");
        CHECK_STR_EQ(prog(2u, PORT_NAME_NO_PIN, PORT_NAME_OFF),
                     "PROG PORT 2 PWM OFF");
    }
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(prog(4u, 28u, PORT_NAME_LONG), "GPIO 28 PROG-PORT 4");
    CHECK_STR_EQ(prog(4u, 28u, PORT_NAME_OFF), "GPIO 28 PORT 4 PWM AUS");
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_listed_port_has_the_pin_last_read)
{
    char b[40];
    port_view_t v;
    module();
    port_view_unknown(&v);
    v.pin[1] = 14u;
    port_view_set(&v);
    port_name_listed(2u, b, sizeof(b));
    CHECK_STR_EQ(b, "PROG PORT 2");
    v.count = 2u;
    port_view_set(&v);
    port_name_listed(2u, b, sizeof(b));
    CHECK_STR_EQ(b, "GPIO 14 PROG PORT 2");
    port_name_listed(3u, b, sizeof(b));
    CHECK_STR_EQ(b, "PROG PORT 3");
    port_name_listed(0u, b, sizeof(b));
    CHECK_STR_EQ(b, "");
    carrier(OUTBIND_RBMOD_V1);
    port_name_listed(2u, b, sizeof(b));
    CHECK_STR_EQ(b, "J1-2 PROG PORT");
    port_view_unknown(&v);
    port_view_set(&v);
}

TEST_CASE(the_outputs_are_j2_on_the_carrier)
{
    char b[40];
    carrier(OUTBIND_RBMOD_V2);
    port_name_outputs(b, sizeof(b));
    CHECK_STR_EQ(b, "J2 SERVO OUTPUTS");
    port_name_outputs_short(b, sizeof(b));
    CHECK_STR_EQ(b, "J2");
    ui_text_set_language(UI_LANG_DE);
    port_name_outputs(b, sizeof(b));
    CHECK_STR_EQ(b, "J2 SERVOAUSGÄNGE");
    module();
    port_name_outputs(b, sizeof(b));
    CHECK_STR_EQ(b, "OUTPUTS");
    port_name_outputs_short(b, sizeof(b));
    CHECK_STR_EQ(b, "OUTPUTS");
    /* A board with a connector for each output has none for all. */
    bench(OUTBIND_BOARD_RSN9, OUTBIND_RBMOD_V2, 61u);
    port_name_outputs(b, sizeof(b));
    CHECK_STR_EQ(b, "OUTPUTS");
}

TEST_CASE(the_places_of_several_pins_share_their_connector)
{
    carrier(OUTBIND_RBMOD_V2);
    CHECK_STR_EQ(pins(0u, 25u), "");
    CHECK_STR_EQ(pins(PIN(2), 25u), "J2-3");
    CHECK_STR_EQ(pins(PIN(1) | PIN(4) | PIN(5), 25u), "J2-1,2,4");
    CHECK_STR_EQ(pins(PIN(1) | PIN(2) | PIN(4) | PIN(5), 25u), "J2-1,2,3,4");
    CHECK_STR_EQ(pins(PIN(0) | PIN(15) | PIN(5), 25u), "J1-1,4 J2-1");
    CHECK_STR_EQ(pins(PIN(5) | PIN(22), 25u), "J2-1 GPIO 22");
    /* Less room: what is left out is counted, never a cut name. */
    CHECK_STR_EQ(pins(PIN(1) | PIN(2) | PIN(4) | PIN(5), 10u), "J2-1,2,3,4");
    CHECK_STR_EQ(pins(PIN(1) | PIN(2) | PIN(4) | PIN(5), 9u), "J2-1,2 +2");
    CHECK_STR_EQ(pins(PIN(1) | PIN(2) | PIN(4) | PIN(5), 8u), "J2-1 +3");
    CHECK_STR_EQ(pins(PIN(1) | PIN(2) | PIN(4) | PIN(5), 3u), "+4");
    CHECK_STR_EQ(pins(PIN(1) | PIN(2) | PIN(4) | PIN(5), 1u), "");
    carrier(OUTBIND_RBMOD_V1);
    CHECK_STR_EQ(pins(PIN(0) | PIN(15), 25u), "J1-1,2");
    module();
    CHECK_STR_EQ(pins(PIN(2) | PIN(4), 25u), "GPIO 2 GPIO 4");
    bench(OUTBIND_BOARD_RSN9, OUTBIND_RBMOD_V2, 61u);
    CHECK_STR_EQ(pins(PIN(16) | PIN(18), 25u), "S2 S3");
}

TEST_CASE(the_servo_line_leads_with_the_place_on_every_board)
{
    static const struct {
        uint16_t    board;
        uint8_t     rev;
        const char *outs;
        const char *port;
        const char *off;
    } k[] = {
        { OUTBIND_BOARD_RBMOD, OUTBIND_RBMOD_V2, "J2-1,2 SERVO PWM",
          "J1-1 PROG PORT", "J1-1 PROG PORT PWM OFF" },
        { OUTBIND_BOARD_RBMOD, OUTBIND_RBMOD_V1, "J2-1,2 SERVO PWM",
          "J1-1 PROG PORT", "J1-1 PROG PORT PWM OFF" },
        { OUTBIND_BOARD_PICO_HEADER, OUTBIND_RBMOD_V2,
          "GPIO 4 GPIO 5 SERVO PWM", "GPIO 13 PROG PORT 1",
          "GPIO 13 PORT 1 PWM OFF" },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        char b[48];
        bench(k[i].board, k[i].rev, 61u);
        CHECK(!servo_target_line(b, sizeof(b), 0u, SERVO_SCREEN_NO_PIN, false,
                                 PIN(4) | PIN(5), 0u, true));
        CHECK_STR_EQ(b, k[i].outs);
        (void)servo_target_line(b, sizeof(b), 1u, 13u, true, 0u, 0u, true);
        CHECK_STR_EQ(b, k[i].port);
        (void)servo_target_line(b, sizeof(b), 1u, 13u, false, 0u, 0u, true);
        CHECK_STR_EQ(b, k[i].off);
    }
    /* The servo node's ports are S1 to S9, by port_ref.h. */
    port_ref_t r;
    char b[16];
    CHECK(port_ref_node(3u, &r));
    (void)port_ref_compact(&r, b, sizeof(b));
    CHECK_STR_EQ(b, "NODE S3");
    /* A local port there reads as here. */
    carrier(OUTBIND_RBMOD_V1);
    CHECK(port_ref_from_target(1, &r));
    (void)port_ref_compact(&r, b, sizeof(b));
    CHECK_STR_EQ(b, "J1-1 PROG PORT");
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
}

TEST_CASE(every_name_fits_its_field_in_every_language)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        for (unsigned m = 0u; m < 2u; ++m) {
            if (m == 0u) {
                carrier(OUTBIND_RBMOD_V2);
            } else {
                module();
            }
            ui_text_set_language((ui_lang_t)lang);
            CHECK(strlen(prog(4u, 47u, PORT_NAME_SHORT)) <= 7u);
            CHECK(strlen(prog(4u, 47u, PORT_NAME_PORT)) <= 14u);
            CHECK(strlen(prog(4u, 47u, PORT_NAME_LONG)) <= 20u);
            CHECK(strlen(prog(4u, 47u, PORT_NAME_OFF)) <= 25u);
            CHECK(strlen(prog(4u, 47u, PORT_NAME_OFF_SHORT)) <= 20u);
        }
        carrier(OUTBIND_RBMOD_V2);
        ui_text_set_language((ui_lang_t)lang);
        char b[48];
        /* All of J2 in the READY card's 20 cells. */
        (void)servo_target_line(b, sizeof(b), 0u, SERVO_SCREEN_NO_PIN, false,
                                PIN(1) | PIN(2) | PIN(4) | PIN(5), 0u, true);
        CHECK_STR_EQ(b, "J2-1,2,3,4 SERVO PWM");
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(no_buffer_and_no_such_port_write_nothing)
{
    char b[16] = "x";
    carrier(OUTBIND_RBMOD_V2);
    CHECK(!port_name_place(OUTBIND_BOARD_RBMOD, 0u, NULL, 8u));
    CHECK(!port_name_place(OUTBIND_BOARD_RBMOD, 0u, b, 0u));
    CHECK_STR_EQ(b, "x");
    port_name_prog(1u, 0u, PORT_NAME_LONG, NULL, 8u);
    port_name_prog(1u, 0u, PORT_NAME_LONG, b, 0u);
    port_name_outputs(NULL, 8u);
    port_name_outputs(b, 0u);
    port_name_outputs_short(NULL, 8u);
    port_name_outputs_short(b, 0u);
    CHECK_EQ(port_name_pins(NULL, 8u, 1u, 8u), 0u);
    CHECK_EQ(port_name_pins(b, 0u, 1u, 8u), 0u);
    CHECK_STR_EQ(b, "x");
    port_name_prog(0u, 0u, PORT_NAME_LONG, b, sizeof(b));
    CHECK_STR_EQ(b, "");
    b[0] = 'x';
    port_name_prog(5u, 0u, PORT_NAME_LONG, b, sizeof(b));
    CHECK_STR_EQ(b, "");
    CHECK_EQ(port_name_pin(PORT_NAME_NO_PIN, b, sizeof(b)), 0u);
    CHECK_STR_EQ(b, "");
}

int main(void)
{
    RUN(a_pin_has_the_place_of_the_version_chosen);
    RUN(port_n_is_position_n_of_j1_on_both_versions);
    RUN(an_old_iomcus_port_is_named_by_its_gpio);
    RUN(a_module_names_the_gpio_and_then_the_port);
    RUN(a_listed_port_has_the_pin_last_read);
    RUN(the_outputs_are_j2_on_the_carrier);
    RUN(the_places_of_several_pins_share_their_connector);
    RUN(the_servo_line_leads_with_the_place_on_every_board);
    RUN(every_name_fits_its_field_in_every_language);
    RUN(no_buffer_and_no_such_port_write_nothing);
    return test_summary("port_name");
}
