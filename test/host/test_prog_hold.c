/**
 * @file
 * @brief What the programmers hold (prog_hold.c): the ARM refusal and the
 *         band's SAFE chip read one table, so every programmer that keeps the
 *         bench from arming shows on the band, an ESC wire session included.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "esc_prog.h"
#include "link_pages_esc.h"
#include "prog5v_box.h"
#include "prog_hold.h"
#include "ui_band.h"
#include "../../shared/ui/frame/ui_band_test.h"

/** @brief A table in which nobody holds a pin. */
static void none(prog_hold_t h[PROG_HOLD_COUNT])
{
    for (unsigned i = 0u; i < (unsigned)PROG_HOLD_COUNT; ++i) {
        h[i] = (prog_hold_t){ false, -1 };
    }
}

/** @brief Whether the band says more than SAFE for @p h on a SAFE bench. */
static bool band_shows(const prog_hold_t h[PROG_HOLD_COUNT])
{
    ui_bench_status_t st;

    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.prog_port = ui_band_prog_port(prog_hold_band(h));
    return ui_band_safe_drives(&st);
}

TEST_CASE(every_programmer_that_holds_a_pin_shows_on_the_band)
{
    prog_hold_t h[PROG_HOLD_COUNT];

    none(h);
    CHECK(!prog_hold_bench(h));
    CHECK_EQ(prog_hold_band(h), PROG5V_HELD_NONE);
    CHECK(!band_shows(h));
    for (unsigned i = 0u; i < (unsigned)PROG_HOLD_COUNT; ++i) {
        none(h);
        h[i].held = true;
        CHECK(band_shows(h));
        CHECK_EQ(prog_hold_band(h), PROG5V_HELD_SOME);
        CHECK_EQ(prog_hold_bench(h), i != (unsigned)PROG_HOLD_NODE);
        h[i].port = 2;
        CHECK_EQ(prog_hold_band(h), 2u);
        h[i].port = 4;                         /* past the 4 ports */
        CHECK_EQ(prog_hold_band(h), PROG5V_HELD_SOME);
        h[i] = (prog_hold_t){ false, 2 };      /* a number, and no hold */
        CHECK_EQ(prog_hold_band(h), PROG5V_HELD_NONE);
    }
}

TEST_CASE(a_port_with_a_number_is_named_before_a_pin_without_one)
{
    prog_hold_t h[PROG_HOLD_COUNT];

    none(h);
    h[PROG_HOLD_KST] = (prog_hold_t){ true, -1 };
    h[PROG_HOLD_ESC] = (prog_hold_t){ true, 3 };
    CHECK_EQ(prog_hold_band(h), 3u);
    h[PROG_HOLD_KST].port = 1;
    CHECK_EQ(prog_hold_band(h), 1u);
}

TEST_CASE(an_esc_wire_session_names_its_port_and_no_number_for_an_output)
{
    prog_hold_t h[PROG_HOLD_COUNT];
    esc_link_readout_t rd;

    memset(&rd, 0, sizeof(rd));
    CHECK_EQ(esc_prog_taken_port(NULL), -1);
    rd.known = true;
    rd.target = LINK_EW_TARGET_PORT | 1u;
    CHECK_EQ(esc_prog_taken_port(&rd), -1);    /* no pin held */
    rd.held = true;
    CHECK_EQ(esc_prog_taken_port(&rd), 1);
    none(h);
    h[PROG_HOLD_ESC] = (prog_hold_t){ esc_prog_port_taken(&rd),
                                      esc_prog_taken_port(&rd) };
    CHECK_EQ(ui_band_prog_port(prog_hold_band(h)), 2u);   /* SAFE PROG 2 */
    rd.target = LINK_EW_TARGET_PORT | 4u;
    CHECK_EQ(esc_prog_taken_port(&rd), -1);
    rd.target = 1u;                            /* output slot 1 */
    CHECK_EQ(esc_prog_taken_port(&rd), -1);
    h[PROG_HOLD_ESC] = (prog_hold_t){ esc_prog_port_taken(&rd),
                                      esc_prog_taken_port(&rd) };
    CHECK_EQ(ui_band_prog_port(prog_hold_band(h)), UI_PROG_PORT_SOME);
}

TEST_CASE(the_prog_5v_box_names_the_esc_wires_port_and_no_node_port)
{
    prog_hold_t h[PROG_HOLD_COUNT];

    none(h);
    CHECK_EQ(prog_hold_supply(h, false), PROG5V_HELD_NONE);
    CHECK_EQ(prog_hold_supply(h, true), PROG5V_HELD_SOME);
    h[PROG_HOLD_NODE].held = true;             /* not this bench's 5V */
    CHECK_EQ(prog_hold_supply(h, false), PROG5V_HELD_NONE);
    h[PROG_HOLD_ESC] = (prog_hold_t){ true, 1 };
    CHECK_EQ(prog_hold_supply(h, true), 1u);
    h[PROG_HOLD_ESC].port = -1;
    CHECK_EQ(prog_hold_supply(h, false), PROG5V_HELD_SOME);
}

TEST_CASE(the_alert_names_an_esc_programmer_and_no_other)
{
    prog_hold_t h[PROG_HOLD_COUNT];

    none(h);
    CHECK(!prog_hold_esc(h));
    for (unsigned i = 0u; i < (unsigned)PROG_HOLD_COUNT; ++i) {
        none(h);
        h[i].held = true;
        CHECK_EQ(prog_hold_esc(h), i == (unsigned)PROG_HOLD_ESC
                                       || i == (unsigned)PROG_HOLD_YGE);
    }
    none(h);
    h[PROG_HOLD_KST].held = true;       /* both kinds at once */
    h[PROG_HOLD_YGE].held = true;
    CHECK(prog_hold_esc(h));
}

int main(void)
{
    RUN(every_programmer_that_holds_a_pin_shows_on_the_band);
    RUN(a_port_with_a_number_is_named_before_a_pin_without_one);
    RUN(an_esc_wire_session_names_its_port_and_no_number_for_an_output);
    RUN(the_prog_5v_box_names_the_esc_wires_port_and_no_node_port);
    RUN(the_alert_names_an_esc_programmer_and_no_other);
    return test_summary("prog_hold");
}
