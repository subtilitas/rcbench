/*
 * The angle role's settings, travel and CALIBRATE's face names
 * (firmware/node/main/node_aface.c), and the touch-face boards' INA228
 * full scale and I2C SCAN line (node_rface.c): the rules the screens
 * (node_bui*.c) show and step through.
 *
 * The failures this is about: a travel off by a tenth of a mm; a LENGTH
 * step that skips 10mm or runs past 500mm; a stored setting outside its
 * choices that the screens show; a CALIBRATE step named for an edge the
 * board's screen does not show at that place.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>

#include "greatest.h"

#include "node_aface.h"
#include "node_rface.h"
#include "node_store.h"

/** @brief The travel is LENGTH x sin(angle), rounded to a tenth of a mm;
 *  none without a LENGTH of 10mm or more. */
TEST_CASE(the_travel_is_length_times_sine_rounded_to_a_tenth)
{
    CHECK_EQ(naf_edge_mm10(12.4f, 60u), 129);
    CHECK_EQ(naf_edge_mm10(-23.0f, 60u), -234);
    CHECK_EQ(naf_edge_mm10(90.0f, 500u), 5000);
    CHECK_EQ(naf_edge_mm10(-90.0f, 500u), -5000);
    CHECK_EQ(naf_edge_mm10(0.0f, 500u), 0);
    CHECK_EQ(naf_edge_mm10(30.0f, 10u), 50);
    CHECK_EQ(naf_edge_mm10(30.0f, 9u), 0);
    CHECK_EQ(naf_edge_mm10(30.0f, 0u), 0);
    CHECK_EQ(naf_edge_mm10(NAN, 60u), 0);
}

/** @brief LENGTH is 0 or 10 to 500mm: 1mm steps to 100mm, 5mm above. */
TEST_CASE(length_is_0_or_10_to_500mm_by_1mm_then_5mm)
{
    CHECK_EQ(naf_len_turn(0u, 1), 10u);
    CHECK_EQ(naf_len_turn(10u, -1), 0u);
    CHECK_EQ(naf_len_turn(0u, -3), 0u);
    CHECK_EQ(naf_len_turn(55u, 5), 60u);
    CHECK_EQ(naf_len_turn(99u, 1), 100u);
    CHECK_EQ(naf_len_turn(100u, 1), 105u);
    CHECK_EQ(naf_len_turn(105u, -1), 100u);
    CHECK_EQ(naf_len_turn(100u, -1), 99u);
    CHECK_EQ(naf_len_turn(103u, -1), 100u);
    CHECK_EQ(naf_len_turn(495u, 3), 500u);
    CHECK_EQ(naf_len_turn(0u, 1000), 500u);
    CHECK_EQ(naf_len_turn(500u, -1000), 0u);
}

/** @brief A stored setting outside its choices reads as the default. */
TEST_CASE(stored_settings_out_of_their_choices_read_as_the_defaults)
{
    naf_set_t a;
    naf_set_default(&a);
    CHECK_EQ(a.axis, NAF_AXIS_X);
    CHECK_EQ(a.len_mm, 0u);
    CHECK_EQ(a.arc_deg, 45u);
    CHECK_EQ(a.auto_off, 10u);
    CHECK_EQ(a.dim, 30u);
    CHECK(naf_set_mend(&a));
    a.axis = 2u;
    a.len_mm = 9u;
    a.arc_deg = 50u;
    a.auto_off = 7u;
    a.dim = 20u;
    CHECK(!naf_set_mend(&a));
    CHECK_EQ(a.axis, NAF_AXIS_X);
    CHECK_EQ(a.len_mm, 0u);
    CHECK_EQ(a.arc_deg, 45u);
    CHECK_EQ(a.auto_off, 10u);
    CHECK_EQ(a.dim, 30u);
    a.len_mm = 500u;
    a.arc_deg = 90u;
    CHECK(naf_set_mend(&a));
    CHECK(!naf_set_mend(NULL));
    CHECK_EQ(naf_arc_deg(0u), 10u);
    CHECK_EQ(naf_arc_deg(NAF_ARC_N - 1u), 90u);
    CHECK_EQ(naf_arc_deg(NAF_ARC_N), NAF_ARC_DEFAULT);
}

/** @brief CALIBRATE's edges are named seen from the screen with USB-C at
 *  the bottom on every board, upright and turned; each step's pose stays. */
TEST_CASE(calibrate_names_the_edges_with_usb_c_down)
{
    /* Step 5 takes node +Y down (acc_cal face 3), step 6 +Y up (face 2).
     * USB-C at the bottom, node +Y is the right edge on the 1.85 and on
     * the C6-1.47: +Y down lifts the left edge. */
    CHECK_EQ(naf_cal_face(4u), 3);
    CHECK_EQ(naf_cal_face(5u), 2);
    CHECK_EQ(naf_cal_name(0u, NST_TURN_NONE), DIAL_N_FACE_SCREEN_UP);
    CHECK_EQ(naf_cal_name(1u, NST_TURN_NONE), DIAL_N_FACE_SCREEN_DOWN);
    CHECK_EQ(naf_cal_name(2u, NST_TURN_NONE), DIAL_N_FACE_USB_UP);
    CHECK_EQ(naf_cal_name(3u, NST_TURN_NONE), DIAL_N_FACE_USB_DOWN);
    CHECK_EQ(naf_cal_name(4u, NST_TURN_NONE), DIAL_N_FACE_LEFT_UP);
    CHECK_EQ(naf_cal_name(5u, NST_TURN_NONE), DIAL_N_FACE_RIGHT_UP);
    CHECK_EQ(naf_cal_name(NAF_CAL_STEPS, NST_TURN_NONE), DIAL_N_RESULT);
    CHECK_EQ(naf_cal_name(NAF_CAL_STEPS, NST_TURN_LEFT), DIAL_N_RESULT);
    /* Turned with USB-C at the left, +Y is the bottom edge: step 5 lifts
     * the top one.  With USB-C at the right, the other way round. */
    CHECK_EQ(naf_cal_name(4u, NST_TURN_LEFT), DIAL_N_FACE_TOP_UP);
    CHECK_EQ(naf_cal_name(5u, NST_TURN_LEFT), DIAL_N_FACE_BOTTOM_UP);
    CHECK_EQ(naf_cal_name(1u, NST_TURN_LEFT), DIAL_N_FACE_SCREEN_DOWN);
    CHECK_EQ(naf_cal_name(3u, NST_TURN_LEFT), DIAL_N_FACE_USB_DOWN);
    CHECK_EQ(naf_cal_name(4u, NST_TURN_RIGHT), DIAL_N_FACE_BOTTOM_UP);
    CHECK_EQ(naf_cal_name(5u, NST_TURN_RIGHT), DIAL_N_FACE_TOP_UP);
    CHECK_EQ(naf_cal_name(2u, NST_TURN_RIGHT), DIAL_N_FACE_USB_UP);
    /* USB-C at the bottom names them as PORTRAIT does: the names' own
     * frame. */
    for (unsigned k = 0u; k <= NAF_CAL_STEPS; ++k) {
        CHECK_EQ(naf_cal_name(k, NST_TURN_BOTTOM),
                 naf_cal_name(k, NST_TURN_NONE));
    }
    /* A turn out of range reads as upright. */
    CHECK_EQ(naf_cal_name(4u, NST_TURN_N), DIAL_N_FACE_LEFT_UP);
    CHECK_EQ(naf_cal_name(5u, NST_TURN_N), DIAL_N_FACE_RIGHT_UP);
    CHECK_EQ(naf_cal_name(4u, 0xFFu), DIAL_N_FACE_LEFT_UP);
}

/** @brief A direction in the plane of the screen as the viewer reads it:
 *  x to the right, y up, z out of the screen toward the viewer. */
typedef struct {
    int x;   /**< right */
    int y;   /**< up */
    int z;   /**< toward the viewer */
} vec3_t;

/** @brief a x b.  @param a one @param b the other @return the product */
static vec3_t cross(vec3_t a, vec3_t b)
{
    const vec3_t r = { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                       a.x * b.y - a.y * b.x };
    return r;
}

/**
 * @brief The edge, face or end a CALIBRATE step lifts, as the viewer of
 *        the screen sees it, derived from the node frame alone: X from the
 *        board's middle away from USB-C, Z out of the back, Y = Z x X
 *        (node_ang_policy.h), and the step's gravity check: acc_cal face
 *        2k + 0 wants node axis k up (+1g), 2k + 1 down (acc_cal.h).
 * @param step the step
 * @param usb  where USB-C points on the screen as held: { 0, 1, 0 } top,
 *             { 0, -1, 0 } bottom, { -1, 0, 0 } left, { 1, 0, 0 } right
 * @return the name of the side that points up
 */
static dial_text_id_t lifted(unsigned step, vec3_t usb)
{
    const vec3_t x = { -usb.x, -usb.y, 0 };
    const vec3_t z = { 0, 0, -1 };
    const vec3_t y = cross(z, x);
    const vec3_t ax[3] = { x, y, z };
    const int face = naf_cal_face(step);
    const int sg = face % 2 == 0 ? 1 : -1;
    const vec3_t up = { sg * ax[face / 2].x, sg * ax[face / 2].y,
                        sg * ax[face / 2].z };
    if (up.z != 0) {
        return up.z > 0 ? DIAL_N_FACE_SCREEN_UP : DIAL_N_FACE_SCREEN_DOWN;
    }
    if (up.x == usb.x && up.y == usb.y) {
        return DIAL_N_FACE_USB_UP;
    }
    if (up.x == -usb.x && up.y == -usb.y) {
        return DIAL_N_FACE_USB_DOWN;
    }
    return up.x < 0 ? DIAL_N_FACE_LEFT_UP : up.x > 0 ? DIAL_N_FACE_RIGHT_UP
           : up.y > 0 ? DIAL_N_FACE_TOP_UP : DIAL_N_FACE_BOTTOM_UP;
}

/** @brief Each step's name is the side the step's gravity check lifts as
 *  the screen reads: turned, the edge on top or at the bottom of the
 *  picture; in portrait, the edge left or right with USB-C at the
 *  bottom: as the picture reads with USB-C at the bottom, mirrored in the
 *  picture with USB-C at the top. */
TEST_CASE(calibrate_names_follow_the_lifted_side_per_turn)
{
    const vec3_t top = { 0, 1, 0 };
    const vec3_t bottom = { 0, -1, 0 };
    const vec3_t left = { -1, 0, 0 };
    const vec3_t right = { 1, 0, 0 };
    for (unsigned k = 0u; k < NAF_CAL_STEPS; ++k) {
        CHECK_EQ(naf_cal_name(k, NST_TURN_LEFT), lifted(k, left));
        CHECK_EQ(naf_cal_name(k, NST_TURN_RIGHT), lifted(k, right));
        CHECK_EQ(naf_cal_name(k, NST_TURN_NONE), lifted(k, bottom));
        CHECK_EQ(naf_cal_name(k, NST_TURN_BOTTOM), lifted(k, bottom));
    }
    /* Portrait as the picture reads, USB-C at the top: steps 5 and 6 lift
     * the right and the left edge, the names say LEFT and RIGHT. */
    CHECK_EQ(lifted(4u, top), DIAL_N_FACE_RIGHT_UP);
    CHECK_EQ(lifted(5u, top), DIAL_N_FACE_LEFT_UP);
    CHECK_EQ(lifted(2u, top), DIAL_N_FACE_USB_UP);
    CHECK_EQ(lifted(0u, top), DIAL_N_FACE_SCREEN_UP);
}

/** @brief The INA228's full scale follows the shunt and ADCRANGE; I2C
 *  SCAN names the board's parts, then the INA228s and TMP1075s found. */
TEST_CASE(full_scale_and_scan_lines)
{
    CHECK_EQ(nrf_fs_ma(0u, 0u), 0);
    CHECK_EQ(nrf_fs_ma(125u, 0u), 1310720);
    CHECK_EQ(nrf_fs_ma(125u, 1u), 327680);
    static const nscan_part_t k_parts[] = { { 0x20u, "TCA9554" } };
    nscan_t r;
    memset(&r, 0, sizeof r);
    char b[24];
    nrf_scan_line(k_parts, 1u, &r, 0x20u, b, sizeof b);
    CHECK_STR_EQ(b, "0x20 TCA9554");
    nrf_scan_line(k_parts, 1u, &r, 0x51u, b, sizeof b);
    CHECK_STR_EQ(b, "0x51");
}

int main(void)
{
    RUN(the_travel_is_length_times_sine_rounded_to_a_tenth);
    RUN(length_is_0_or_10_to_500mm_by_1mm_then_5mm);
    RUN(stored_settings_out_of_their_choices_read_as_the_defaults);
    RUN(calibrate_names_the_edges_with_usb_c_down);
    RUN(calibrate_names_follow_the_lifted_side_per_turn);
    RUN(full_scale_and_scan_lines);
    return test_summary("node_aface");
}
