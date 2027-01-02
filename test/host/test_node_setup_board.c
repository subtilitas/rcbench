/**
 * @file
 * @brief The measuring board's rows in the display node's SETUP
 *        (firmware/node/main/screen/node_setup.c, node_board_vals.c).
 *
 * The failures this is about: a board whose pick leaves one of its three
 * values behind, a board named that the values do not give, OWN VALUES that
 * changes one, a factor taken out of range or with its point in the wrong
 * place, and a value that cannot be read shown as one.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "node_board_vals.h"
#include "node_setup.h"
#include "node_setup_rig.h"

/* SETUP shows no value it does not have: the rows say so, the choice offers
 * the parts found and nothing as in force, the keypad starts empty. */
TEST_CASE(a_shunt_or_address_that_cannot_be_read_waits_for_a_value)
{
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    s.edit.shunt = NST_SHUNT_UNREAD;
    s.edit.i228 = NST_I228_UNREAD;
    char v[32];
    ns_row_value(&s, 2, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    ns_row_value(&s, 3, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    (void)open_row(&s, 2);
    const nscan_t r = scan_result();
    ns_scan_done(&s, &r);
    CHECK_EQ(ns_chips(&s), 2);           /* the two found, no chip 0xFF */
    (void)tap(&s, NS_T_AUTO, 3000u);
    CHECK_EQ(s.edit.i228, RCNODE_I228_AUTO);
    (void)open_row(&s, 3);
    CHECK_STR_EQ(s.num, "");
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK(s.refused);
    CHECK_EQ(s.edit.shunt, NST_SHUNT_UNREAD);
    digits(&s, "500", 3000u);
    (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
    CHECK_EQ(s.edit.shunt, 500u);
}

/* BOARD writes shunt, factor and direction and is read back from them: XT90,
 * then one value changed is OWN VALUES, then MATEK.  OWN VALUES picked
 * changes nothing. */
TEST_CASE(the_board_writes_its_three_values_and_is_read_back_from_them)
{
    ns_t s;
    char v[32];
    open_setup(&s, RCNODE_LANG_EN);
    ns_row_value(&s, NS_ROW_BOARD, v, sizeof v);
    CHECK_STR_EQ(v, "MATEK");
    (void)open_row(&s, NS_ROW_BOARD);
    CHECK_EQ(s.mode, NS_PICK);
    CHECK_STR_EQ(ns_pick_title(&s), "BOARD");
    CHECK_EQ(ns_opts(&s), 3);
    CHECK_EQ(ns_opt_now(&s), INA228_BOARD_MATEK);
    CHECK_STR_EQ(ns_opt_label(&s, 2), "OWN VALUES");
    (void)tap(&s, NS_T_OPT0 + INA228_BOARD_XT90, 3000u);
    CHECK_EQ(s.mode, NS_LIST2);
    CHECK_EQ(s.edit.shunt, 500u);
    CHECK_EQ(s.edit.factor, 4030u);
    CHECK(s.edit.reversed);
    ns_row_value(&s, NS_ROW_BOARD, v, sizeof v);
    CHECK_STR_EQ(v, "XT90");
    ns_row_value(&s, NS_ROW_SHUNT, v, sizeof v);
    CHECK_STR_EQ(v, "500uΩ");
    ns_row_value(&s, NS_ROW_FACTOR, v, sizeof v);
    CHECK_STR_EQ(v, "4.030");
    ns_row_value(&s, NS_ROW_DIR, v, sizeof v);
    CHECK_STR_EQ(v, "REVERSED");
    (void)open_row(&s, NS_ROW_BOARD);
    (void)tap(&s, NS_T_OPT0 + INA228_BOARD_OWN, 3000u);
    CHECK_EQ(s.edit.factor, 4030u);
    CHECK_EQ(ns_opt_now(&s), INA228_BOARD_XT90);
    /* The direction alone turned: no board's values. */
    (void)open_row(&s, NS_ROW_DIR);
    CHECK_EQ(s.mode, NS_PICK);
    CHECK_STR_EQ(ns_pick_title(&s), "CURRENT DIRECTION");
    CHECK_EQ(ns_opts(&s), 2);
    CHECK_EQ(ns_opt_now(&s), 1);
    (void)tap(&s, NS_T_OPT0, 3000u);
    CHECK_EQ(s.mode, NS_LIST3);
    CHECK(!s.edit.reversed);
    ns_row_value(&s, NS_ROW_BOARD, v, sizeof v);
    CHECK_STR_EQ(v, "OWN VALUES");
    (void)open_row(&s, NS_ROW_BOARD);
    (void)tap(&s, NS_T_OPT0 + INA228_BOARD_MATEK, 3000u);
    CHECK_EQ(s.edit.shunt, 200u);
    CHECK_EQ(s.edit.factor, RCNODE_FACTOR_ONE);
    CHECK_EQ(tap(&s, NS_T_RIGHT, 3000u), NS_ACT_SAVE);
    open_setup(&s, RCNODE_LANG_DE);
    ns_row_value(&s, NS_ROW_DIR, v, sizeof v);
    CHECK_STR_EQ(v, "NORMAL");
    s.edit.reversed = true;
    ns_row_value(&s, NS_ROW_DIR, v, sizeof v);
    CHECK_STR_EQ(v, "UMGEKEHRT");
    ns_row_value(&s, NS_ROW_BOARD, v, sizeof v);
    CHECK_STR_EQ(v, "EIGENE WERTE");
    CHECK_STR_EQ(ns_pick_title(NULL), "");
}

/* The factor's keypad: the point three digits from the right, 1.000 to
 * 10.000, the rest refused, and the shunt untouched by it. */
TEST_CASE(the_factor_is_typed_in_thousandths_from_1_000_to_10_000)
{
    static const struct { const char *d; const char *shown; bool ok; } k[] = {
        { "999", "0.999", false }, { "1000", "1.000", true },
        { "4030", "4.030", true }, { "10000", "10.000", true },
        { "10001", "10.001", false }, { "99999", "99.999", false },
        { "65536", "65.536", false }, { "0", "0.000", false },
    };
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        ns_t s;
        open_setup(&s, RCNODE_LANG_EN);
        s.edit.factor = 2000u;
        (void)open_row(&s, NS_ROW_FACTOR);
        CHECK_EQ(s.mode, NS_SHUNT);
        CHECK_STR_EQ(s.num, "2000");
        (void)tap(&s, NS_T_KEY0 + NS_KP_CLR, 3000u);
        char v[32];
        CHECK_STR_EQ(ns_pad_text(&s, v, sizeof v), "1.000-10.000");
        CHECK_STR_EQ(v, "");
        digits(&s, k[i].d, 3000u);
        (void)ns_pad_text(&s, v, sizeof v);
        CHECK_STR_EQ(v, k[i].shown);
        (void)tap(&s, NS_T_KEY0 + NS_KP_OK, 3000u);
        CHECK_EQ(s.refused, !k[i].ok);
        CHECK_EQ(s.mode, k[i].ok ? NS_LIST2 : NS_SHUNT);
        CHECK_EQ(s.edit.factor, k[i].ok ? (unsigned)atoi(k[i].d) : 2000u);
        CHECK_EQ(s.edit.shunt, RCNODE_SHUNT_DEF_UOHM);
    }
    /* A factor that cannot be read: said so, no digits, and a board sets it. */
    ns_t s;
    open_setup(&s, RCNODE_LANG_EN);
    s.edit.factor = NST_FACTOR_UNREAD;
    char v[32];
    ns_row_value(&s, NS_ROW_FACTOR, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    ns_row_value(&s, NS_ROW_BOARD, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    (void)open_row(&s, NS_ROW_FACTOR);
    CHECK_STR_EQ(s.num, "");
    (void)tap(&s, NS_T_KEY0 + NS_KP_BACK, 3000u);
    (void)open_row(&s, NS_ROW_BOARD);
    (void)tap(&s, NS_T_OPT0 + INA228_BOARD_XT90, 3000u);
    CHECK_EQ(s.edit.factor, 4030u);
}

int main(void)
{
    RUN(a_shunt_or_address_that_cannot_be_read_waits_for_a_value);
    RUN(the_board_writes_its_three_values_and_is_read_back_from_them);
    RUN(the_factor_is_typed_in_thousandths_from_1_000_to_10_000);
    return test_summary("node_setup_board");
}
