/**
 * @file
 * @brief Port references (port_ref.h): the node ports S1 to S9 at their
 *        limits, SET_SERVO_TARGET's values 0 to 13 both ways, each node
 *        port's GPIO on boards 3 and 4, the compact and full names in
 *        English and German at their field widths, the 25-cell PORT
 *        button line with local pins and node ports, and the setting's
 *        range.
 *
 * Cases:
 * - s1_and_s9_are_taken_0_and_10_refused
 * - every_target_value_maps_both_ways_and_14_is_none
 * - each_node_port_has_its_boards_gpio
 * - the_names_read_node_in_english_and_modul_in_german
 * - every_name_fits_its_field_in_every_language
 * - the_port_button_lists_local_pins_then_node_ports_and_counts_the_rest
 * - the_setting_keeps_13_and_takes_14_as_outputs
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "out_bind.h"
#include "port_ref.h"
#include "settings.h"
#include "ui_text.h"
#include "../../shared/ui/outputs/port_ref_test.h"

/** @brief The languages every name is checked in. */
static const ui_lang_t k_langs[] = { UI_LANG_EN, UI_LANG_DE };

/* Node ports are S1 to S9: 0 and 10 are none, and an invalid reference
 * names nothing. */
TEST_CASE(s1_and_s9_are_taken_0_and_10_refused)
{
    port_ref_t r = { 0xEEu, 0xEEu, 0xEEu };
    CHECK(!port_ref_node(0u, &r));
    CHECK_EQ(r.iomcu, 0xEEu);
    CHECK(!port_ref_node(10u, &r));
    CHECK(!port_ref_node(1u, NULL));
    CHECK(port_ref_node(1u, &r));
    CHECK_EQ(r.iomcu, (uint8_t)PORT_IOMCU_NODE);
    CHECK_EQ(r.kind, (uint8_t)PORT_KIND_NODE_S);
    CHECK_EQ(r.index, 1u);
    CHECK(port_ref_valid(&r));
    CHECK(port_ref_node(9u, &r));
    CHECK_EQ(r.index, 9u);
    CHECK(port_ref_valid(&r));
    /* A node port index out of range, a node kind on the local IOmcu, a
     * PROG port 0 or 5: none of them valid. */
    const port_ref_t bad[] = {
        { PORT_IOMCU_NODE, PORT_KIND_NODE_S, 0u },
        { PORT_IOMCU_NODE, PORT_KIND_NODE_S, 10u },
        { PORT_IOMCU_NODE, PORT_KIND_PROG, 1u },
        { PORT_IOMCU_LOCAL, PORT_KIND_NODE_S, 3u },
        { PORT_IOMCU_LOCAL, PORT_KIND_PROG, 0u },
        { PORT_IOMCU_LOCAL, PORT_KIND_PROG, 5u },
        { 2u, PORT_KIND_OUTPUT, 1u },
    };
    char name[32] = "x";
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK(!port_ref_valid(&bad[i]));
        CHECK_EQ(port_ref_to_target(&bad[i]), -1);
        CHECK_EQ(port_ref_compact(&bad[i], name, sizeof(name)), 0u);
        CHECK_STR_EQ(name, "");
    }
    CHECK(!port_ref_valid(NULL));
}

/* 0 is the local SERVO PWM pins, 1 to 4 the PROG ports, 5 to 13 NODE S1 to
 * S9; -1 and 14 are no reference.  A local output by its GPIO has no
 * target value. */
TEST_CASE(every_target_value_maps_both_ways_and_14_is_none)
{
    port_ref_t r;
    for (int t = 0; t <= PORT_REF_TARGET_NODE_LAST; ++t) {
        CHECK(port_ref_from_target(t, &r));
        CHECK(port_ref_valid(&r));
        CHECK_EQ(port_ref_to_target(&r), t);
        const bool node = t >= PORT_REF_TARGET_NODE_FIRST;
        CHECK_EQ(r.iomcu, node ? (uint8_t)PORT_IOMCU_NODE
                               : (uint8_t)PORT_IOMCU_LOCAL);
        CHECK_EQ(port_ref_target_node(t), node ? (unsigned)(t - 4) : 0u);
    }
    CHECK(port_ref_from_target(0, &r));
    CHECK_EQ(r.kind, (uint8_t)PORT_KIND_OUTPUT);
    CHECK(port_ref_from_target(4, &r));
    CHECK_EQ(r.kind, (uint8_t)PORT_KIND_PROG);
    CHECK_EQ(r.index, 4u);
    CHECK(port_ref_from_target(5, &r));
    CHECK_EQ(r.index, 1u);
    CHECK(port_ref_from_target(13, &r));
    CHECK_EQ(r.index, 9u);
    CHECK(!port_ref_from_target(14, &r));
    CHECK(!port_ref_from_target(-1, &r));
    CHECK(!port_ref_from_target(0, NULL));
    CHECK_EQ(port_ref_target_node(14), 0u);
    CHECK_EQ(port_ref_target_node(-1), 0u);
    const port_ref_t pin = { PORT_IOMCU_LOCAL, PORT_KIND_OUTPUT, 2u };
    CHECK(port_ref_valid(&pin));
    CHECK_EQ(port_ref_to_target(&pin), -1);
}

/* Board 4 (rsn9): S1 to S9 on GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32.
 * Board 3 (Core2350B): J1 to J9 on GPIO 16 to 32 in steps of 2.  Any other
 * board or port: no GPIO. */
TEST_CASE(each_node_port_has_its_boards_gpio)
{
    static const uint8_t k_b4[9] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };
    for (unsigned k = 1u; k <= 9u; ++k) {
        CHECK_EQ(port_ref_node_gpio(OUTBIND_BOARD_RSN9, k), k_b4[k - 1u]);
        CHECK_EQ(port_ref_node_gpio(OUTBIND_BOARD_RSN, k),
                 (uint8_t)(14u + 2u * k));
    }
    CHECK_EQ(port_ref_node_gpio(OUTBIND_BOARD_RSN9, 0u), PORT_REF_NO_GPIO);
    CHECK_EQ(port_ref_node_gpio(OUTBIND_BOARD_RSN9, 10u), PORT_REF_NO_GPIO);
    CHECK_EQ(port_ref_node_gpio(0u, 3u), PORT_REF_NO_GPIO);
    CHECK_EQ(port_ref_node_gpio(2u, 3u), PORT_REF_NO_GPIO);
    CHECK_EQ(port_ref_node_gpio(5u, 3u), PORT_REF_NO_GPIO);
}

/* NODE S3 and SERVO NODE S3 GPIO 18 in English, MODUL S3 and SERVO MODUL
 * S3 GPIO 18 in German; no GPIO with the board not known.  Local ports
 * keep their names: PROG PORT 2, GPIO 4. */
TEST_CASE(the_names_read_node_in_english_and_modul_in_german)
{
    port_ref_t r;
    char b[48];
    CHECK(port_ref_node(3u, &r));
    ui_text_set_language(UI_LANG_EN);
    CHECK_EQ(port_ref_compact(&r, b, sizeof(b)), 7u);
    CHECK_STR_EQ(b, "NODE S3");
    (void)port_ref_full(&r, OUTBIND_BOARD_RSN9, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE S3 GPIO 18");
    (void)port_ref_full(&r, OUTBIND_BOARD_RSN, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE S3 GPIO 20");
    (void)port_ref_full(&r, 0u, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO NODE S3");
    ui_text_set_language(UI_LANG_DE);
    (void)port_ref_compact(&r, b, sizeof(b));
    CHECK_STR_EQ(b, "MODUL S3");
    (void)port_ref_full(&r, OUTBIND_BOARD_RSN9, b, sizeof(b));
    CHECK_STR_EQ(b, "SERVO MODUL S3 GPIO 18");
    ui_text_set_language(UI_LANG_EN);
    const port_ref_t prog = { PORT_IOMCU_LOCAL, PORT_KIND_PROG, 2u };
    (void)port_ref_full(&prog, OUTBIND_BOARD_RSN9, b, sizeof(b));
    char want[32];
    snprintf(want, sizeof(want), TR(SV_TARGET_PN), 2u);
    CHECK_STR_EQ(b, want);
    const port_ref_t pin = { PORT_IOMCU_LOCAL, PORT_KIND_OUTPUT, 4u };
    (void)port_ref_compact(&pin, b, sizeof(b));
    CHECK_STR_EQ(b, "GPIO 4");
    CHECK(strncmp(b, "NODE", 4) != 0);
    /* A short buffer cuts the name and says how much it wrote. */
    char cut[5];
    CHECK_EQ(port_ref_compact(&r, cut, sizeof(cut)), 4u);
    CHECK_STR_EQ(cut, "NODE");
    CHECK_EQ(port_ref_compact(&r, NULL, 8u), 0u);
}

/* The compact name fits its 8 cells and the full one its 21 for every port
 * on both boards and with none, in every language. */
TEST_CASE(every_name_fits_its_field_in_every_language)
{
    static const uint8_t k_boards[] = { 0u, OUTBIND_BOARD_RSN,
                                        OUTBIND_BOARD_RSN9 };
    for (size_t l = 0; l < sizeof(k_langs) / sizeof(k_langs[0]); ++l) {
        ui_text_set_language(k_langs[l]);
        for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
            port_ref_t r;
            char b[48];
            CHECK(port_ref_node(k, &r));
            CHECK(port_ref_compact(&r, b, sizeof(b)) <= 8u);
            for (size_t i = 0; i < sizeof(k_boards); ++i) {
                CHECK(port_ref_full(&r, k_boards[i], b, sizeof(b)) <= 22u);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/** @brief port_ref_list() into a buffer, its length checked against it. */
static const char *list(const char *proto, uint64_t pins, uint16_t node,
                        unsigned cells)
{
    static char b[96];
    memset(b, 'x', sizeof(b));
    const size_t n = port_ref_list(b, sizeof(b), proto, pins, node, cells);
    return (n == strlen(b)) ? b : "LENGTH MISMATCH";
}

/** @brief Bit @p k - 1: node port S @p k. */
#define S(k) ((uint16_t)(1u << ((k) - 1u)))
/** @brief Bit @p g: GPIO @p g. */
#define G(g) ((uint64_t)1u << (g))

/* The PORT button's 25 cells: the protocol, local pins first, then node
 * ports, as many as fit with " +N" for the rest; nothing past 25 in either
 * language. */
TEST_CASE(the_port_button_lists_local_pins_then_node_ports_and_counts_the_rest)
{
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(list("SERVO PWM", G(2), S(3), 25u),
                 "SERVO PWM GPIO 2 NODE S3");
    CHECK_STR_EQ(list("SERVO PWM", G(2), S(3) | S(5), 25u),
                 "SERVO PWM GPIO 2 +2");
    CHECK_STR_EQ(list("SERVO PWM", 0u, S(3) | S(5), 25u),
                 "SERVO PWM NODE S3 NODE S5");
    CHECK_STR_EQ(list("SERVO PWM", 0u, S(3) | S(5) | S(7), 25u),
                 "SERVO PWM NODE S3 +2");
    CHECK_STR_EQ(list("", 0u, S(1) | S(9), 25u), "NODE S1 NODE S9");
    CHECK_STR_EQ(list(NULL, G(4), 0u, 25u), "GPIO 4");
    CHECK_STR_EQ(list("SERVO PWM", 0u, 0u, 25u), "SERVO PWM");
    /* No room for a name and its count: the protocol alone. */
    CHECK_STR_EQ(list("SERVO PWM", G(2), S(3), 12u), "SERVO PWM");
    /* Bits past S9 are no port. */
    CHECK_STR_EQ(list("", 0u, (uint16_t)0xFE00u, 25u), "");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(list("SERVO PWM", G(2), S(3), 25u),
                 "SERVO PWM GPIO 2 MODUL S3");
    /* Every set of up to three local pins and any node ports, in both
     * languages: at most 25 cells. */
    for (size_t l = 0; l < sizeof(k_langs) / sizeof(k_langs[0]); ++l) {
        ui_text_set_language(k_langs[l]);
        for (uint16_t node = 0u; node < 512u; node = (uint16_t)(node + 7u)) {
            for (unsigned g = 0u; g < 48u; g += 13u) {
                const uint64_t pins = G(g) | G(47 - g) | G(30);
                CHECK(strlen(list("SERVO PWM", pins, node, 25u)) <= 25u);
                CHECK(strlen(list("PPM", pins, node, 25u)) <= 25u);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
    char tiny[1] = { 'a' };
    CHECK_EQ(port_ref_list(tiny, 0u, "X", 0u, S(1), 25u), 0u);
    CHECK_EQ(tiny[0], 'a');
    CHECK_EQ(port_ref_list(NULL, 8u, "X", 0u, S(1), 25u), 0u);
}

/* SET_SERVO_TARGET takes 0 to 13: 13 (NODE S9) and 9 (NODE S5) are kept,
 * 14 and -1 are a stale word and read as OUTPUTS (0), as a panel without
 * node ports reads 5 to 13.  Its options name NODE S1 to S9 after PORT 4. */
TEST_CASE(the_setting_keeps_13_and_takes_14_as_outputs)
{
    settings_set_store(NULL);
    settings_init();
    settings_set(SET_SERVO_TARGET, 13.0f);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 13);
    settings_set(SET_SERVO_TARGET, 9.0f);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 9);
    settings_set(SET_SERVO_TARGET, 14.0f);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    settings_set(SET_SERVO_TARGET, 4.0f);
    settings_set(SET_SERVO_TARGET, -1.0f);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    const setting_def_t *d = settings_def(SET_SERVO_TARGET);
    CHECK(d != NULL);
    if (d == NULL) {
        return;
    }
    CHECK_EQ(d->option_count, PORT_REF_TARGET_NODE_LAST + 1);
    CHECK_STR_EQ(d->options[4], "PORT 4");
    CHECK_STR_EQ(d->options[PORT_REF_TARGET_NODE_FIRST], "NODE S1");
    CHECK_STR_EQ(d->options[PORT_REF_TARGET_NODE_LAST], "NODE S9");
}

int main(void)
{
    RUN(s1_and_s9_are_taken_0_and_10_refused);
    RUN(every_target_value_maps_both_ways_and_14_is_none);
    RUN(each_node_port_has_its_boards_gpio);
    RUN(the_names_read_node_in_english_and_modul_in_german);
    RUN(every_name_fits_its_field_in_every_language);
    RUN(the_port_button_lists_local_pins_then_node_ports_and_counts_the_rest);
    RUN(the_setting_keeps_13_and_takes_14_as_outputs);
    return test_summary("port_ref");
}
