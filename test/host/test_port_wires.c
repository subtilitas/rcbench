/**
 * @file
 * @brief The rbmod carrier's wires against the names of its positions: every
 *        GPIO here is written out, none is taken from the board's table.
 *
 * Under test, on V1 and V2: the ports, the outputs, the watch codes and the
 * slots of the link are on the GPIOs the IOmcu has them on; a store of an
 * older panel image keeps every number, each on its GPIO, under the name of
 * its position; a plane file with P1 to P4 is read and written with the same
 * ports; a WATCHES row reads the place of what it watches and its keys run
 * through the places in order; a report names the GPIO beside the port; the
 * band names a held port by its plug.  The
 * notice that the positions are counted from the left shows once on a panel
 * whose settings an older image kept, and never on a new panel, on a module,
 * after a reset or after a settings file.
 *
 * SPDX-License-Identifier: MIT
 */
#include "outputs_screen_rig.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "carrier_rev.h"
#include "link_pages_outputs.h"
#include "link_pages_sense_map.h"
#include "link_version.h"
#include "plane.h"
#include "plane_file.h"
#include "port_name.h"
#include "port_order.h"
#include "ports_view.h"
#include "prog_choice.h"
#include "rbmod_told.h"
#include "sensors_watch.h"
#include "settings_file.h"
#include "splash_screen.h"
#include "ui_board.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "../../shared/ui/frame/ui_band_test.h"
#include "../../shared/ui/servo_run/servo_limit_int.h"
#include "../../shared/ui/supply/prog_choice_test.h"

#define RBMOD ((uint16_t)OUTBIND_BOARD_RBMOD)
#define V1    OUTBIND_RBMOD_V1
#define V2    OUTBIND_RBMOD_V2

/** @brief What a wire of J1 is called: the GPIO of the link's port, and the
 *         position from the left. */
typedef struct {
    uint8_t gpio; /**< the wire            */
    uint8_t pos;  /**< the position, 1 to 4 */
} wire_t;

/** @brief The link's ports 1 to 4, by the version less 1. */
static const wire_t k_ports[2][4] = {
    { { 15u, 4u }, { 0u, 3u }, { 13u, 2u }, { 14u, 1u } },
    { { 0u, 4u }, { 13u, 3u }, { 14u, 2u }, { 15u, 1u } },
};
/** @brief The link's output cells 1 to 4, on both versions. */
static const wire_t k_outs[4] = { { 5u, 4u }, { 4u, 3u }, { 2u, 2u },
                                  { 1u, 1u } };

/** @brief The carrier of version @p rev beside this panel, told. */
static void link_up(uint8_t rev)
{
    ui_board_set(RBMOD);
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY, rev, true }, false);
}

/** @brief The screen's binding: the carrier's output cells in @p cells, bit n
 *         cell n + 1, SERVO PWM. */
static void bind(unsigned cells)
{
    outbind_t b;
    outbind_init(&b);
    outbind_set_board(&b, RBMOD);
    for (uint8_t i = 0u; i < OUTBIND_PROTOS; ++i) {
        if (outbind_protos()[i].name != NULL
            && strcmp(outbind_protos()[i].name, "SERVO PWM") == 0) {
            outbind_set_proto(&b, i);
        }
    }
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK((cells >> k & 1u) == 0u || outbind_toggle(&b, outbind_index_of(RBMOD, k_outs[k].gpio)));
    }
    outputs_screen_set_binding(&b);
}

TEST_CASE(the_links_numbers_are_on_the_iomcus_gpios)
{
    for (uint8_t rev = V1; rev <= V2; ++rev) {
        outbind_rbmod_rev_set(rev);
        const outbind_roles_t *r = outbind_roles(RBMOD);
        for (unsigned n = 0u; n < 4u; ++n) {
            CHECK_EQ(r->prog[n], k_ports[rev - 1u][n].gpio);
            CHECK_EQ(r->out[n], k_outs[n].gpio);
            CHECK_EQ(LINK_SM_WATCH_PORT(n), 0x10u + n);
            CHECK_EQ(settings_sensors_watch_code(SENS_W_PORT_1 + (int)n),
                     0x10u + n);
            CHECK_EQ(settings_sensors_watch_code(SENS_W_OUT_1 + (int)n),
                     LINK_SM_WATCH_OUT(n));
        }
        /* All four bound: slot and channel n on cell n. */
        fresh();
        ui_board_set(RBMOD);
        outbind_rbmod_rev_set(rev);
        bind(0xFu);
        uint16_t regs[LINK_OS_COUNT];
        CHECK_EQ(outbind_to_slots(outputs_screen_binding(), regs), 4u);
        for (unsigned n = 0u; n < 4u; ++n) {
            const uint16_t *s = &regs[(size_t)n * LINK_OS_STRIDE];
            CHECK_EQ(s[LINK_OS_PIN], k_outs[n].gpio);
            CHECK_EQ(LINK_OS_FIRST(s[LINK_OS_RANGE]), n);
        }
    }
    outbind_rbmod_rev_set(V2);
}

/* ----------------------------------------------- the settings an image kept */

/** @brief NVS as an image before this one left it: no key rbmod_left. */
static float g_nvs[SETTING_COUNT];
static bool  g_nvs_empty;       /* a new panel                       */
static bool  g_nvs_has_key;     /* saved by an image that has the key */
static unsigned g_nvs_saves;

static bool nvs_load(float *values, int count)
{
    for (int i = 0; i < count && !g_nvs_empty; ++i) {
        if (i != (int)SET_RBMOD_LEFT || g_nvs_has_key) {
            values[i] = g_nvs[i];
        }
    }
    return !g_nvs_empty;
}

static bool nvs_save(const float *values, int count)
{
    memcpy(g_nvs, values, (size_t)count * sizeof(*values));
    g_nvs_empty = false;
    g_nvs_has_key = true;
    ++g_nvs_saves;
    return true;
}

static const settings_store_t k_nvs = { nvs_load, nvs_save, NULL, NULL };

/** @brief The settings of a panel with SERVO TESTER at port @p port of a
 *         carrier of version @p rev, written by an older image. */
static void older_image(uint8_t rev, unsigned port)
{
    settings_set_store(NULL);
    settings_init();
    for (int i = 0; i < SETTING_COUNT; ++i) {
        g_nvs[i] = settings_get((setting_id_t)i);
    }
    g_nvs[SET_RBMOD_PORTS] = 2.0f;
    g_nvs[SET_RBMOD_REV] = (float)rev;
    g_nvs[SET_SERVO_TARGET] = (float)port;
    g_nvs[SET_RX_PORT] = (float)(port - 1u);
    g_nvs[SET_INA_W(3)] = (float)(SENS_W_PORT_1 + (int)port - 1);
    g_nvs[SET_INA_W(4)] = (float)(SENS_W_OUT_1 + (int)port - 1);
    g_nvs_empty = false;
    g_nvs_has_key = false;
    g_nvs_saves = 0u;
}

/** @brief The panel starts on what NVS holds, its menu open. */
static void start(void)
{
    fresh();
    settings_set_store(&k_nvs);
    settings_init();
    prog_choice_reset();
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_NONE, 0u, false }, false);
    outbind_rbmod_rev_set((uint8_t)settings_get_int(SET_RBMOD_REV));
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_set_alert(NULL);
}

static void done(void)
{
    ui_router_set_alert(NULL);
    settings_set_store(NULL);
    settings_init();
    outbind_rbmod_rev_set(V2);
    ui_board_set(OUTBIND_BOARD_UNKNOWN);
    ui_text_set_language(UI_LANG_EN);
    prog_choice_reset();
}

TEST_CASE(every_kept_choice_stays_on_its_gpio_under_the_name_of_its_position)
{
    for (uint8_t rev = V1; rev <= V2; ++rev) {
        for (unsigned port = 1u; port <= 4u; ++port) {
            const wire_t *w = &k_ports[rev - 1u][port - 1u];
            const wire_t *o = &k_outs[port - 1u];
            char want[24], got[40];
            older_image(rev, port);
            start();
            link_up(rev);
            bind(0xFu);
            for (int k = 0; k < 3; ++k) {
                (void)ui_board_apply_pins(NULL);
                (void)carrier_rev_follow(NULL);
                (void)ui_board_order_outputs(outputs_screen_binding(), true,
                                             NULL);
            }
            /* No number moved. */
            CHECK_EQ(settings_get_int(SET_SERVO_TARGET), port);
            CHECK_EQ(settings_get_int(SET_RX_PORT), port - 1u);
            CHECK_EQ(settings_get_int(SET_INA_W(3)),
                     SENS_W_PORT_1 + (int)port - 1);
            CHECK_EQ(settings_get_int(SET_INA_W(4)),
                     SENS_W_OUT_1 + (int)port - 1);
            CHECK_EQ(settings_get_int(SET_RBMOD_REV), rev);
            /* The same wire, by its place. */
            CHECK_EQ(prog_choice_port(), port);
            CHECK_EQ(prog_choice_gpio(port), w->gpio);
            (void)snprintf(want, sizeof(want), "J1-%u PROG PORT", w->pos);
            port_name_listed(port, got, sizeof(got));
            CHECK_STR_EQ(got, want);
            CHECK_EQ(port_order_port(w->pos - 1u, 4u), port);
            CHECK_EQ(ports_view_lit_port((int)port), PORTS_J1(w->pos));
            (void)snprintf(want, sizeof(want), "J1-%u", w->pos);
            CHECK(sensors_watch_value(SET_INA_W(3), got, sizeof(got)));
            CHECK_STR_EQ(got, want);
            (void)snprintf(want, sizeof(want), "J2-%u", o->pos);
            CHECK(sensors_watch_value(SET_INA_W(4), got, sizeof(got)));
            CHECK_STR_EQ(got, want);
        }
    }
    done();
}

TEST_CASE(a_plane_file_keeps_p1_to_p4_on_their_wires)
{
    static const plane_key_t k_key[4] = { PLANE_K_AILERON_L1,
                                          PLANE_K_AILERON_R1,
                                          PLANE_K_ELEVATOR_1,
                                          PLANE_K_RUDDER_1 };
    static plane_t p, back, work;
    static char text[PLANE_FILE_MAX + 1u], again[PLANE_FILE_MAX + 1u];
    CHECK_EQ(plane_init(&p, PLANE_GLIDER), PLANE_OK);
    for (unsigned n = 0u; n < 4u; ++n) {
        CHECK_EQ(plane_set_port(&p, k_key[n], n + 1u, NULL), PLANE_OK);
    }
    const size_t len = plane_file_format(&p, text, sizeof(text));
    CHECK(len > 0u);
    for (unsigned n = 0u; n < 4u; ++n) {
        char cell[8];
        (void)snprintf(cell, sizeof(cell), ",P%u,", n + 1u);
        CHECK(strstr(text, cell) != NULL);
    }
    CHECK_EQ(plane_file_parse(text, len, &back, &work).err, PLANE_FILE_OK);
    CHECK_EQ(plane_file_format(&back, again, sizeof(again)), len);
    CHECK_EQ(memcmp(text, again, len), 0);
    for (uint8_t rev = V1; rev <= V2; ++rev) {
        fresh();
        outbind_rbmod_rev_set(rev);
        link_up(rev);
        for (unsigned n = 0u; n < 4u; ++n) {
            const wire_t *w = &k_ports[rev - 1u][n];
            char want[8], got[24];
            CHECK_EQ(back.pos[k_key[n]].port, n + 1u);
            CHECK_EQ(prog_choice_gpio(back.pos[k_key[n]].port), w->gpio);
            port_name_bench_port(n + 1u, PORT_NAME_NO_PIN, PORT_NAME_SHORT,
                                 got, sizeof(got));
            (void)snprintf(want, sizeof(want), "J1-%u", w->pos);
            CHECK_STR_EQ(got, want);
        }
    }
    done();
}

TEST_CASE(the_keys_of_a_watches_row_run_through_the_places)
{
    /* 0x41's CH1; the binding has J2-1 and J2-3 alone, channels 1 and 0. */
    static const char *const k_want[13] = {
        "J2-1", "J2-3", "", "", "", "", "", "",     /* OUT 3 to OUT 8 */
        "J1-1", "J1-2", "J1-3", "J1-4", "" };       /* SUPPLY */
    for (uint8_t rev = V1; rev <= V2; ++rev) {
        fresh();
        outbind_rbmod_rev_set(rev);
        link_up(rev);
        bind(1u << 1 | 1u << 3);
        const setting_id_t id = SET_INA_W(3);
        settings_set(id, (float)SENS_W_NONE);
        unsigned seen = 0u;
        for (unsigned k = 0u; k < 13u; ++k) {
            char got[16] = "";
            CHECK(sensors_watch_step(id, 1));
            seen |= 1u << settings_get_int(id);
            (void)sensors_watch_value(id, got, sizeof(got));
            CHECK_STR_EQ(got, k_want[k]);
            /* What is kept and sent is the link's number of that wire. */
            if (got[0] == 'J' && got[1] == '1') {
                const unsigned port = (unsigned)settings_get_int(id)
                                      - (unsigned)SENS_W_PORT_1;
                CHECK_EQ(k_ports[rev - 1u][port].pos,
                         (unsigned)(got[3] - '0'));
            }
        }
        CHECK_EQ(seen, 0x3FFEu);        /* every option once */
        CHECK(sensors_watch_step(id, 1));
        CHECK_EQ(settings_get_int(id), SENS_W_NONE);    /* a ring */
        CHECK(sensors_watch_step(id, -1));
        CHECK_EQ(settings_get_int(id), SENS_W_SUPPLY);
        /* Another row is the schema's. */
        char got[16];
        CHECK(!sensors_watch_step(SET_SERVO_TARGET, 1));
        CHECK(!sensors_watch_value(SET_SERVO_TARGET, got, sizeof(got)));
    }
    /* Wired by hand: OUT n and PORT n as the schema has them. */
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    CHECK(!sensors_watch_step(SET_INA_W(3), 1));
    for (int k = 0; k < (int)SENS_W_COUNT; ++k) {
        char got[16];
        CHECK(!sensors_watch_place(k, got, sizeof(got)));
        CHECK_STR_EQ(got, "");
    }
    CHECK(!sensors_watch_place(SENS_W_PORT_1, NULL, 0u));
    done();
}

TEST_CASE(a_report_names_the_gpio_beside_the_port)
{
    for (uint8_t rev = V1; rev <= V2; ++rev) {
        fresh();
        outbind_rbmod_rev_set(rev);
        link_up(rev);
        for (unsigned n = 0u; n < 4u; ++n) {
            const wire_t *w = &k_ports[rev - 1u][n];
            char want[40], got[28];
            servo_screen_set_drive((uint8_t)(n + 1u), w->gpio, true);
            nr_run_lines(got, sizeof(got), NULL, 0u, NULL);
            nr_report_gpio(got, sizeof(got));
            (void)snprintf(want, sizeof(want), "J1-%u PROG PORT, GPIO %u",
                           w->pos, w->gpio);
            CHECK_STR_EQ(got, want);
            /* No room: the line as it is. */
            char tight[18] = "J1-1 PROG PORT";
            nr_report_gpio(tight, sizeof(tight));
            CHECK_STR_EQ(tight, "J1-1 PROG PORT");
        }
    }
    /* A module's line names its GPIO itself, and the outputs are no port. */
    char got[28];
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    servo_screen_set_drive(1u, 13u, true);
    nr_run_lines(got, sizeof(got), NULL, 0u, NULL);
    nr_report_gpio(got, sizeof(got));
    CHECK_STR_EQ(got, "GPIO 13 PROG PORT 1");
    servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
    (void)snprintf(got, sizeof(got), "%s", "J2-1 SERVO PWM");
    nr_report_gpio(got, sizeof(got));
    CHECK_STR_EQ(got, "J2-1 SERVO PWM");
    done();
}

TEST_CASE(the_band_names_the_held_port_by_its_plug)
{
    char want[16], got[24];
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    for (uint8_t rev = V1; rev <= V2; ++rev) {
        fresh();
        outbind_rbmod_rev_set(rev);
        link_up(rev);
        for (unsigned n = 0u; n < 4u; ++n) {
            st.prog_port = (uint8_t)(n + 1u);
            (void)snprintf(want, sizeof(want), "SAFE J1-%u",
                           k_ports[rev - 1u][n].pos);
            CHECK_STR_EQ(ui_band_chip_text(&st, UI_BAND_CHIP_ARMED, got,
                                           sizeof(got)), want);
        }
    }
    /* No version read: the wire, never the link's number. */
    rbmod_untold(BOARD_REV_NONE);
    static const uint8_t k_gpio[4] = { 0u, 13u, 14u, 15u };
    for (unsigned n = 0u; n < 4u; ++n) {
        st.prog_port = (uint8_t)(n + 1u);
        (void)snprintf(want, sizeof(want), "SAFE GPIO %u", k_gpio[n]);
        CHECK_STR_EQ(ui_band_chip_text(&st, UI_BAND_CHIP_ARMED, got,
                                       sizeof(got)), want);
    }
    /* A module: the number, as PORT names it. */
    ui_board_set(OUTBIND_BOARD_PICO_HEADER);
    CHECK_STR_EQ(ui_band_chip_text(&st, UI_BAND_CHIP_ARMED, got, sizeof(got)),
                 "SAFE PROG 4");
    done();
}

/* ------------------------------------------------------------- the notice */

/** @brief One frame of the panel. */
static void frame(void)
{
    (void)carrier_rev_follow(NULL);
}

/** @brief The band shows the notice, amber, or nothing. */
static void band(bool notice)
{
    if (notice) {
        const char *say = ui_router_alert();
        CHECK_STR_EQ(say != NULL ? say : "", TR(CREV_FROM_LEFT));
        CHECK(ui_router_alert_is_notice());
    } else {
        CHECK(ui_router_alert() == NULL);
    }
}

/** @brief @p s seconds of the panel, a frame each 50ms. */
static void run_for(float s)
{
    for (int k = 0; (float)k * 0.05f < s; ++k) {
        ui_router_tick(0.05f);
        frame();
    }
}

/** @brief A panel an older image kept, on its carrier, the notice up. */
static void notice_up(void)
{
    older_image(V2, 1u);
    start();
    link_up(V2);
    frame();
    band(true);
}

/** @brief A contact on the notice's line, down and up. */
static void tap_band(void)
{
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = 300,
                                   .y = (int16_t)(UI_PANEL_H - 20),
                                   .strength = 40 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

TEST_CASE(a_notice_cut_short_shows_again)
{
    /* An alert 50ms after it: the notice waits for the band and is shown
     * its whole time. */
    notice_up();
    run_for(0.05f);
    ui_router_set_alert("X");
    run_for(1.0f);
    CHECK_STR_EQ(ui_router_alert() != NULL ? ui_router_alert() : "", "X");
    CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 0);
    ui_router_set_alert(NULL);
    frame();
    band(true);
    /* The power goes: the next start shows it. */
    settings_save();
    start();
    link_up(V2);
    frame();
    band(true);
    /* An alert that is held: the notice waits behind it. */
    ui_router_hold_alert("H");
    run_for(6.0f);
    CHECK_STR_EQ(ui_router_alert() != NULL ? ui_router_alert() : "", "H");
    CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 0);
    ui_router_hold_alert(NULL);
    frame();
    band(true);
    /* A tap on the band has read it. */
    run_for(0.5f);
    tap_band();
    frame();
    band(false);
    CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 1);
    run_for(10.0f);
    band(false);
    done();
}

TEST_CASE(the_notice_stands_over_a_bench_at_rest_alone)
{
    ui_bench_status_t rest;
    memset(&rest, 0, sizeof(rest));
    rest.link_up = true;
    for (unsigned k = 0u; k < 8u; ++k) {
        notice_up();
        run_for(1.0f);
        ui_bench_status_t st = rest;
        st.armed = k == 0u;
        st.stop_latched = k == 1u;
        st.prog_moving = k == 2u;
        st.node = k == 3u   ? UI_NODE_RAIL
                  : k == 6u ? UI_NODE_LOST : UI_NODE_NONE;
        st.faults = k == 7u ? 1u : 0u;
        st.supply[BAND_SUPPLY_MAIN].state =
            k == 4u ? BAND_SUPPLY_ON : BAND_SUPPLY_OFF;
        st.supply[BAND_SUPPLY_PROG5V].state =
            k == 5u ? BAND_SUPPLY_ON : BAND_SUPPLY_OFF;
        ui_router_set_status(&st);
        frame();
        band(false);
        run_for(6.0f);
        band(false);
        CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 0);
        ui_router_set_status(&rest);
        frame();
        band(true);
        run_for(4.2f);
        band(false);
        CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 1);
    }
    done();
}

TEST_CASE(the_notice_shows_once_after_an_update)
{
    static const char *const k_text[2] = {
        "J1 and J2 now count 1 to 4 from the left. No setting changed.",
        "J1 und J2 zählen jetzt von links 1 bis 4. Keine Einstellung geändert.",
    };
    for (int de = 0; de < 2; ++de) {
        for (uint8_t rev = V1; rev <= V2; ++rev) {
            older_image(rev, 1u);
            start();
            ui_text_set_language(de != 0 ? UI_LANG_DE : UI_LANG_EN);
            CHECK_STR_EQ(TR(CREV_FROM_LEFT), k_text[de]);
            /* No board yet, and a bench wired by hand: not said. */
            frame();
            band(false);
            ui_board_set(OUTBIND_BOARD_PICO_HEADER);
            frame();
            band(false);
            CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 0);
            /* The carrier, an alert in the band: it waits for the band. */
            link_up(rev);
            ui_router_set_alert("X");
            frame();
            CHECK_STR_EQ(ui_router_alert(), "X");
            CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 0);
            ui_router_set_alert(NULL);
            frame();
            band(true);
            /* Told once it stood its whole 4s, and not before. */
            run_for(3.8f);
            band(true);
            CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 0);
            run_for(0.4f);
            band(false);
            CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 1);
            CHECK(settings_save_asked());
            settings_save();
            CHECK_EQ(g_nvs_saves, 1u);
            /* No later frame brings it back. */
            run_for(10.0f);
            band(false);
            /* Nor another start. */
            start();
            link_up(rev);
            frame();
            band(false);
        }
    }
    done();
}

TEST_CASE(a_new_panel_a_reset_and_a_file_bring_no_notice)
{
    static sf_load_t l;
    static const char k_file[] = "rcbench settings, format 1\n"
                                 "Panel: 0.24.1\n"
                                 "Written: not known\n"
                                 "%s"
                                 "end\n";
    char text[160];
    /* A new panel: nothing kept. */
    older_image(V2, 1u);
    g_nvs_empty = true;
    start();
    CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 1);
    link_up(V2);
    frame();
    band(false);
    /* Saved and started again, and without any store. */
    settings_set(SET_SERVO_TARGET, 2.0f);
    settings_save();
    CHECK_EQ(g_nvs_saves, 1u);
    start();
    link_up(V2);
    frame();
    band(false);
    /* Every setting to its default, and a file of an older image, with the
     * key in it too: what this panel has said stays. */
    settings_reset_all();
    frame();
    band(false);
    for (int k = 0; k < 2; ++k) {
        const int n = snprintf(text, sizeof(text), k_file,
                               k == 0 ? "" : "rbmod_left = 0\n");
        CHECK_EQ(sf_parse(text, (size_t)n, &l, NULL), SF_OK);
        (void)sf_apply(&l);
        CHECK_EQ(settings_get_int(SET_RBMOD_LEFT), 1);
        frame();
        band(false);
    }
    static char out[SF_FILE_MAX + 1u];
    CHECK(sf_format(out, sizeof(out), "0.24.2", NULL) > 0u);
    CHECK(strstr(out, "rbmod_rev") != NULL);
    CHECK(strstr(out, "rbmod_left") == NULL);
    /* An updated panel reset before it met its carrier still says it. */
    older_image(V2, 1u);
    start();
    settings_reset_all();
    link_up(V2);
    frame();
    band(true);
    done();
}

int main(void)
{
    RUN(the_links_numbers_are_on_the_iomcus_gpios);
    RUN(every_kept_choice_stays_on_its_gpio_under_the_name_of_its_position);
    RUN(a_plane_file_keeps_p1_to_p4_on_their_wires);
    RUN(the_keys_of_a_watches_row_run_through_the_places);
    RUN(a_report_names_the_gpio_beside_the_port);
    RUN(the_band_names_the_held_port_by_its_plug);
    RUN(the_notice_shows_once_after_an_update);
    RUN(a_notice_cut_short_shows_again);
    RUN(the_notice_stands_over_a_bench_at_rest_alone);
    RUN(a_new_panel_a_reset_and_a_file_bring_no_notice);
    return test_summary("port_wires");
}
