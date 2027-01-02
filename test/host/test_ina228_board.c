/**
 * @file
 * @brief The INA228 boards' values (ina228_board.h): each board's three
 *        values name it again, one value off names none, every board is a
 *        set-up the driver takes, and the panel's words for the rows.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ina228_board.h"
#include "ui_text.h"

TEST_CASE(a_boards_values_name_the_board)
{
    for (unsigned b = 0u; b < (unsigned)INA228_BOARD_OWN; ++b) {
        const ina228_board_values_t *v = ina228_board_values((ina228_board_t)b);
        CHECK(v != NULL);
        CHECK_EQ(ina228_board_of(v->shunt_uohm, &v->front), (int)b);
    }
    CHECK(ina228_board_values(INA228_BOARD_OWN) == NULL);
    CHECK(ina228_board_values((ina228_board_t)-1) == NULL);
}

TEST_CASE(the_values_are_the_boards)
{
    const ina228_board_values_t *m = ina228_board_values(INA228_BOARD_MATEK);
    CHECK_EQ(m->shunt_uohm, 200);
    CHECK_EQ(m->front.factor_milli, 1000);
    CHECK(!m->front.reversed);
    const ina228_board_values_t *x = ina228_board_values(INA228_BOARD_XT90);
    CHECK_EQ(x->shunt_uohm, 500);
    CHECK_EQ(x->front.factor_milli, 4030);
    CHECK(x->front.reversed);
}

TEST_CASE(one_value_off_is_no_board)
{
    for (unsigned b = 0u; b < (unsigned)INA228_BOARD_OWN; ++b) {
        const ina228_board_values_t *v = ina228_board_values((ina228_board_t)b);
        ina228_front_t f = v->front;
        CHECK_EQ(ina228_board_of(v->shunt_uohm + 1u, &f), INA228_BOARD_OWN);
        f.factor_milli += 1u;
        CHECK_EQ(ina228_board_of(v->shunt_uohm, &f), INA228_BOARD_OWN);
        f = v->front;
        f.reversed = !f.reversed;
        CHECK_EQ(ina228_board_of(v->shunt_uohm, &f), INA228_BOARD_OWN);
    }
    /* A factor of 0 is one of 1.000. */
    const ina228_front_t none = { 0u, false };
    CHECK_EQ(ina228_board_of(200u, &none), INA228_BOARD_MATEK);
    /* A shunt past 16 bits does not wrap into a board's. */
    CHECK_EQ(ina228_board_of(65536u + 200u, &none), INA228_BOARD_OWN);
}

TEST_CASE(the_driver_takes_every_board_at_the_panels_default_range)
{
    for (unsigned b = 0u; b < (unsigned)INA228_BOARD_OWN; ++b) {
        const ina228_board_values_t *v = ina228_board_values((ina228_board_t)b);
        ina228_cal_t cal;
        CHECK(ina228_factor_ok(v->front.factor_milli));
        CHECK_EQ(ina228_calibrate(v->shunt_uohm, 204800u, &cal),
                 INA228_SETUP_OK);
        /* The panel writes a board beside any range it holds. */
        CHECK_EQ(ina228_calibrate(v->shunt_uohm, 300000u, &cal),
                 INA228_SETUP_OK);
    }
}

TEST_CASE(the_rows_have_words_in_both_languages)
{
    static const ui_text_id_t k_rows[] = {
        TX_I228_BOARD, TX_I228_BOARD_HELP, TX_I228_BOARD_OWN,
        TX_I228_FACTOR, TX_I228_FACTOR_HELP,
        TX_I228_DIR, TX_I228_DIR_HELP, TX_I228_DIR_REV,
    };
    for (size_t i = 0; i < sizeof(k_rows) / sizeof(k_rows[0]); ++i) {
        const char *en = ui_tr_in(UI_LANG_EN, k_rows[i]);
        const char *de = ui_tr_in(UI_LANG_DE, k_rows[i]);
        CHECK(en[0] != '\0');
        CHECK(strcmp(en, de) != 0);
    }
}

int main(void)
{
    RUN(a_boards_values_name_the_board);
    RUN(the_values_are_the_boards);
    RUN(one_value_off_is_no_board);
    RUN(the_driver_takes_every_board_at_the_panels_default_range);
    RUN(the_rows_have_words_in_both_languages);
    return test_summary("ina228_board");
}
