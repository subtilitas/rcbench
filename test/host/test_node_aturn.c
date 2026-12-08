/*
 * The C6-1.47 node's ORIENTATION (firmware/node/main/node_rface.c,
 * node_aface.c): the ANGLE SETUP's row, its choices and SAVE, and
 * CALIBRATE's edge names on the turned screen.
 *
 * The failures this is about: ORIENTATION offered on a board whose screen
 * does not turn or in the POWER role; a choice that reaches the values in
 * force before SAVE; a stored value out of range that opens the choice
 * off its list; a turned CALIBRATE that names the long edges LEFT and
 * RIGHT, or names the wrong one TOP; a turn out of range that renames
 * the portrait's steps.  That every turned face fits its frame is
 * test_node_aface's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "dial_text.h"
#include "ncore_role.h"
#include "node_rface.h"

/** @brief An ANGLE node past its boot face, both roles offered, LENGTH
 *  60mm, its screen turning.  @param s the state */
static void angle_face(nrf_t *s)
{
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    v.shunt = 200u;
    nrf_init(s, &v, RCNODE_ROLE_ANGLE,
             (uint8_t)(NCORE_ROLE_BIT(RCNODE_ROLE_POWER)
                       | NCORE_ROLE_BIT(RCNODE_ROLE_ANGLE)), NULL, 0u, 0u);
    naf_set_t a;
    naf_set_default(&a);
    a.len_mm = 60u;
    nrf_aset(s, &a);
    (void)nrf_tick(s, NRF_BOOT_MS, false);
}

/** @brief Unlinked readings, calibrated.  @param l receives them
 *  @param lang RCNODE_LANG_* */
static void live_angle(nrf_live_t *l, uint8_t lang)
{
    memset(l, 0, sizeof *l);
    l->lang = lang;
    l->batt_mv = 3950u;
    l->ble_name = "rcbench-ang-3A10";
    l->ang.online = true;
    l->ang.have = true;
    l->ang.q = 0.98f;
    l->ang.cal = true;
}

/** @brief The scene of a state.  @param s the state @param l the readings
 *  @param sc receives it */
static void scene(const nrf_t *s, const nrf_live_t *l, dial_scene_t *sc)
{
    nrf_scene(s, l, NRF_BOOT_MS, sc);
}

/** @brief A fresh node's ANGLE SETUP with the focus on a row.
 *  @param s the state @param row nrf_row_t */
static void angle_setup_at(nrf_t *s, uint8_t row)
{
    uint8_t rows[NRF_ROW_N];
    angle_face(s);
    nrf_turns(s, true);
    (void)nrf_press(s, 100u, false);
    const unsigned n = nrf_rows(s, rows);
    for (unsigned i = 0u; i < n; ++i) {
        if (rows[i] == row) {
            nrf_turn(s, (int32_t)i, 100u);
            return;
        }
    }
}

/** @brief CALIBRATE at step @p step (0-based) in @p lang.  @param step the
 *  step @param lang RCNODE_LANG_* @param sc receives the scene */
static void cal_step_scene(unsigned step, uint8_t lang, dial_scene_t *sc)
{
    nrf_t s;
    nrf_live_t l;
    angle_setup_at(&s, NRF_ROW_CAL);
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_CAL);
    for (unsigned i = 0u; i < step; ++i) {
        nrf_cal_taken(&s, true);
        CHECK_EQ(nrf_press(&s, 300u, false), NRF_ACT_CAL);
    }
    live_angle(&l, lang);
    scene(&s, &l, sc);
}

TEST_CASE(orientation_is_a_row_only_where_the_screen_turns)
{
    static const uint8_t want[] = {
        NRF_ROW_ROLE, NRF_ROW_NAME, NRF_ROW_AXIS, NRF_ROW_LEN, NRF_ROW_ARC,
        NRF_ROW_AUTO_OFF, NRF_ROW_DIM, NRF_ROW_TURN, NRF_ROW_CAL,
        NRF_ROW_SAVE,
    };
    nrf_t s;
    nrf_live_t l;
    dial_scene_t sc;
    uint8_t rows[NRF_ROW_N];
    angle_face(&s);
    CHECK(!s.turns);                 /* nrf_init() offers none */
    nrf_turns(&s, true);
    CHECK_EQ(nrf_rows(&s, rows), sizeof want);
    CHECK(memcmp(rows, want, sizeof want) == 0);
    nrf_turns(NULL, true);           /* no state: nothing */
    /* The POWER role never offers it, turning screen or not. */
    nst_vals_t v;
    memset(&v, 0, sizeof v);
    v.shunt = 200u;
    nrf_t p;
    nrf_init(&p, &v, RCNODE_ROLE_POWER,
             (uint8_t)NCORE_ROLE_BIT(RCNODE_ROLE_POWER), NULL, 0u, 0u);
    nrf_turns(&p, true);
    const unsigned n = nrf_rows(&p, rows);
    for (unsigned i = 0u; i < n; ++i) {
        CHECK(rows[i] != NRF_ROW_TURN);
    }
    /* The list shows the value in force; the choice list its three. */
    live_angle(&l, RCNODE_LANG_EN);
    l.linked = false;
    s.vals.turn = NST_TURN_NONE;
    angle_setup_at(&s, NRF_ROW_TURN);
    CHECK_EQ(s.turns, true);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "ORIENTATION");
    CHECK_STR_EQ(sc.block[3].text, "PORTRAIT");
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_NONE);
    CHECK_EQ(s.mode, NRF_PICK);
    CHECK_EQ(s.pick, 0u);
    nrf_turn(&s, 1, 100u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "USB-C LEFT");
    nrf_turn(&s, 5, 100u);           /* clamped at the last */
    CHECK_EQ(s.pick, 2u);
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "USB-C RIGHT");
    live_angle(&l, RCNODE_LANG_DE);
    l.linked = false;
    scene(&s, &l, &sc);
    CHECK_STR_EQ(sc.block[1].text, "USB-C RECHTS");
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_NONE);
    CHECK_EQ(s.edit.turn, NST_TURN_RIGHT);
    CHECK_EQ(s.vals.turn, NST_TURN_NONE);   /* not before SAVE */
    CHECK_EQ(s.mode, NRF_LIST);
    nrf_turn(&s, 2, 100u);           /* past CALIBRATE to SAVE */
    CHECK_EQ(nrf_press(&s, 100u, false), NRF_ACT_SAVE);
    CHECK_EQ(s.vals.turn, NST_TURN_RIGHT);
    /* A stored value out of range opens the choice on PORTRAIT. */
    angle_setup_at(&s, NRF_ROW_TURN);
    s.edit.turn = 7u;
    (void)nrf_press(&s, 100u, false);
    CHECK_EQ(s.pick, 0u);
    char b[24];
    naf_value(RCNODE_LANG_EN, 't', NST_TURN_LEFT, b, sizeof b);
    CHECK_STR_EQ(b, "USB-C LEFT");
    naf_value(RCNODE_LANG_EN, 't', 9u, b, sizeof b);
    CHECK_STR_EQ(b, "PORTRAIT");
    CHECK_STR_EQ(naf_row_turn(RCNODE_LANG_DE), "AUSRICHTUNG");
}


TEST_CASE(turned_calibrate_names_the_long_edges_top_and_bottom)
{
    /* The C6-1.47 in portrait: node +Y the left edge, step 5 (+Y down)
     * RIGHT EDGE UP.  Turned with USB-C at the left the portrait's left
     * edge is the bottom one: +Y down is the top edge up.  With USB-C at
     * the right it is the top one: +Y down is the bottom edge up.  The
     * pose of each step stays; only its name follows the screen. */
    naf_cal_edges(true);
    naf_cal_turn(NST_TURN_LEFT);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_TOP_UP);
    CHECK_EQ(naf_cal_name(5u), DIAL_N_FACE_BOTTOM_UP);
    CHECK_EQ(naf_cal_name(2u), DIAL_N_FACE_USB_UP);   /* the rest stay */
    CHECK_EQ(naf_cal_name(1u), DIAL_N_FACE_SCREEN_DOWN);
    CHECK_EQ(naf_cal_name(NAF_CAL_STEPS), DIAL_N_RESULT);
    dial_scene_t sc;
    cal_step_scene(4u, RCNODE_LANG_EN, &sc);
    CHECK_STR_EQ(sc.block[1].text, "TOP EDGE UP");
    cal_step_scene(5u, RCNODE_LANG_DE, &sc);
    CHECK_STR_EQ(sc.block[1].text, "UNTERE KANTE OBEN");
    naf_cal_turn(NST_TURN_RIGHT);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_BOTTOM_UP);
    CHECK_EQ(naf_cal_name(5u), DIAL_N_FACE_TOP_UP);
    /* Without the board's swap (USB-C at the bottom in portrait) the
     * same rule holds on the portrait's names. */
    naf_cal_edges(false);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_TOP_UP);
    naf_cal_turn(NST_TURN_LEFT);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_BOTTOM_UP);
    /* A turn out of range reads as portrait. */
    naf_cal_edges(true);
    naf_cal_turn(NST_TURN_N);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_RIGHT_UP);
    CHECK_EQ(naf_cal_name(5u), DIAL_N_FACE_LEFT_UP);
    naf_cal_turn(NST_TURN_NONE);
    naf_cal_edges(false);
    CHECK_EQ(naf_cal_name(4u), DIAL_N_FACE_LEFT_UP);
}

int main(void)
{
    RUN(orientation_is_a_row_only_where_the_screen_turns);
    RUN(turned_calibrate_names_the_long_edges_top_and_bottom);
    return test_summary("node_aturn");
}
