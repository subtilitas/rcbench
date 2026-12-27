/**
 * @file test_servo_target.c
 * @brief The pins the servo screen says it drives: the target row, the target line
 * and the port's pulse.
 *
 * Cases:
 * - the_encoders_angle_replaces_the_dashes_in_the_measured_row
 * - an_enabled_encoder_without_a_reading_does_not_fall_back_to_the_feedback
 * - outputs_prog_port_entry_sets_what_the_tester_drives_at_rest
 * - the_servo_screen_names_the_pins_the_tester_drives
 * - the_target_line_lists_the_pins_that_fit_and_counts_the_rest
 * - the_port_line_names_the_function_bound_on_the_pins
 * - the_target_row_stays_in_sight_under_the_settings_and_a_keypad
 * - the_port_pulse_is_not_switched_off_under_a_test_or_a_sweep
 * - the_tester_target_and_pulse_stay_while_the_port_is_held
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_screen_rig.h"

#include "outputs_spots.h"

/* ------------------------------------------------- the output encoder */

/* The DUT page's rows: AS5600 on row 2 and ENC CENTER on row 3 of the left
 * column. */
TEST_CASE(the_encoders_angle_replaces_the_dashes_in_the_measured_row)
{
    fresh();
    /* ENC CENTER kept: LIVE's ZERO reads SET in every picture. */
    settings_set(SET_ENC_CENTER, 3000.0f);
    scr->render(&cv, 0);
    gfx_color_t *none = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(none);
    memcpy(none, fb, (size_t)W * H * sizeof(gfx_color_t));
    const servo_test_enc_t e = { true, 3100u, 0u, 1000u, false, false, false, false, false, 0.0f, { 0 } };

    /* AS5600 off in SETUP: the reading is ignored. */
    CHECK(!settings_get_bool(SET_ENC_EN));
    servo_screen_encoder(&e);
    scr->render(&cv, 0);
    CHECK_EQ(memcmp(none, fb, (size_t)W * H * sizeof(gfx_color_t)), 0);

    /* On: the MEASURED row shows the angle from the center count. */
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ENC_CENTER, 3000.0f);
    servo_invalidate();
    servo_screen_encoder(&e);
    scr->render(&cv, 0);
    CHECK(memcmp(none, fb, (size_t)W * H * sizeof(gfx_color_t)) != 0);
    gfx_color_t *shown = malloc((size_t)W * H * sizeof(gfx_color_t));
    REQUIRE_ALLOC(shown);
    memcpy(shown, fb, (size_t)W * H * sizeof(gfx_color_t));

    /* Another count, another angle; the same count, the same picture. */
    const servo_test_enc_t e2 = { true, 3200u, 0u, 1020u, false, false, false, false, false, 0.0f, { 0 } };
    servo_screen_encoder(&e2);
    scr->render(&cv, 0);
    CHECK(memcmp(shown, fb, (size_t)W * H * sizeof(gfx_color_t)) != 0);
    servo_screen_encoder(&e);
    scr->render(&cv, 0);
    CHECK_EQ(memcmp(shown, fb, (size_t)W * H * sizeof(gfx_color_t)), 0);

    /* A reading that is not valid is the dashes again. */
    const servo_test_enc_t gone = { false, 0u, 0u, 1040u, false, false, false, false, false, 0.0f, { 0 } };
    servo_screen_encoder(&gone);
    scr->render(&cv, 0);
    CHECK_EQ(memcmp(none, fb, (size_t)W * H * sizeof(gfx_color_t)), 0);
    servo_screen_encoder(NULL);
    free(none);
    free(shown);
}

/* LIVE's MEASURED reading, its numerals in the left card's second
 * column, copied out of the frame: 20 rows of SV_RCARD_W px from its
 * left edge. */
static void measured_row(gfx_color_t *out)
{
    for (int y = 0; y < 20; ++y) {
        memcpy(out + y * SV_RCARD_W,
               fb + (size_t)(384 + 12 + y) * W + UI_MARGIN + 12 + 198,
               SV_RCARD_W * sizeof(gfx_color_t));
    }
}

/* With the encoder on in SETUP and no valid reading, the MEASURED row shows
 * the dashes, not the angle of the pulse position. */
TEST_CASE(an_enabled_encoder_without_a_reading_does_not_fall_back_to_the_feedback)
{
    fresh();
    gfx_color_t *a = malloc(20 * SV_RCARD_W * sizeof(gfx_color_t));
    REQUIRE_ALLOC(a);
    gfx_color_t *row_b = malloc(20 * SV_RCARD_W * sizeof(gfx_color_t));
    REQUIRE_ALLOC(row_b);

    /* Encoder off: the feedback's angle is on show and follows it. */
    servo_screen_feedback(1700u, 0.2f, true);
    scr->render(&cv, 0);
    measured_row(a);
    servo_screen_feedback(1300u, 0.2f, true);
    scr->render(&cv, 0);
    measured_row(row_b);
    CHECK(memcmp(a, row_b, 20 * SV_RCARD_W * sizeof(gfx_color_t)) != 0);

    /* Encoder on, no reading: dashes, whatever the feedback says. */
    settings_set(SET_ENC_EN, 1.0f);
    servo_invalidate();
    servo_screen_feedback(1700u, 0.2f, true);
    scr->render(&cv, 0);
    measured_row(a);
    servo_screen_feedback(1300u, 0.2f, true);
    scr->render(&cv, 0);
    measured_row(row_b);
    CHECK_EQ(memcmp(a, row_b, 20 * SV_RCARD_W * sizeof(gfx_color_t)), 0);

    /* A reading puts the encoder's angle there. */
    const servo_test_enc_t e = { true, 3100u, 0u, 1000u, false, false, false, false, false, 0.0f, { 0 } };
    servo_screen_encoder(&e);
    scr->render(&cv, 0);
    measured_row(row_b);
    CHECK(memcmp(a, row_b, 20 * SV_RCARD_W * sizeof(gfx_color_t)) != 0);
    free(a);
    free(row_b);
}

/*
 * SETUP > OUTPUTS' PROG PORT entry, which the TARGET row opens: its SERVO
 * TESTER segment (OUTPUTS | PROG PORT) and its PORT PWM segment (ON |
 * OFF), two tabs of 145px 4px apart from x 19 (outputs_spots.h).
 */
#define OSEG_X(i)      OU_SEG_X(i)

#define OSEG_TESTER_Y  OU_TESTER_Y

#define OSEG_PWM_Y     OU_PWM_Y

static void out_ev(int x, int y, touch_event_type_t type)
{
    const touch_event_t e = { .type = type,
                              .point = { .id = 2, .x = (int16_t)x,
                                         .y = (int16_t)y, .strength = 40 } };
    outputs_screen()->event(&e);
}

static void out_tap(int x, int y)
{
    out_ev(x, y, TOUCH_EVENT_DOWN);
    out_ev(x, y, TOUCH_EVENT_UP);
}

/* OUTPUTS on its PROG PORT entry, as the TARGET row opens it. */
static void out_open_port(void)
{
    outputs_screen()->reset();
    outputs_screen_set_prog_ports(1u, (const uint8_t[]){ 13u, 0xFFu, 0xFFu,
                                                         0xFFu });
    outputs_screen_open_on_port(0u);
    outputs_screen()->enter();
    CHECK_EQ(outputs_screen_port_shown(), 0);
}

/* What the tester drives is set on OUTPUTS' PROG PORT entry, on a bench at
 * rest: SERVO TESTER, the TARGET setting, and PORT PWM, which has no port
 * to switch while the tester drives the outputs. */
TEST_CASE(outputs_prog_port_entry_sets_what_the_tester_drives_at_rest)
{
    fresh();
    out_open_port();
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    /* With the outputs as target PORT PWM has no port to switch. */
    CHECK(servo_screen_port_pwm_locked());
    out_tap(OSEG_X(1), OSEG_PWM_Y);            /* OFF */
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));

    CHECK(!servo_screen_tester_target_locked());
    out_tap(OSEG_X(1), OSEG_TESTER_Y);         /* PORT 1 */
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    CHECK(settings_save_asked());
    out_tap(OSEG_X(1), OSEG_PWM_Y);            /* OFF */
    CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
    out_tap(OSEG_X(0), OSEG_PWM_Y);            /* ON */
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));

    /* Armed: the target stays. */
    servo_screen_set_armed(true);
    CHECK(servo_screen_target_locked());
    CHECK(servo_screen_tester_target_locked());
    out_tap(OSEG_X(0), OSEG_TESTER_Y);         /* OUTPUTS */
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    /* The pulse goes off under an armed bench and does not come back. */
    out_tap(OSEG_X(1), OSEG_PWM_Y);
    CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
    out_tap(OSEG_X(0), OSEG_PWM_Y);
    CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
    /* Disarmed it does, and the target goes back. */
    servo_screen_set_armed(false);
    CHECK(!servo_screen_tester_target_locked());
    out_tap(OSEG_X(0), OSEG_PWM_Y);
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));

    /* The bench ARMED for the motor, which this screen does not arm: the
     * target stays, the pulse goes off and stays off. */
    servo_screen_set_bench_armed(true);
    CHECK(!servo_screen_target_locked());
    CHECK(servo_screen_tester_target_locked());
    out_tap(OSEG_X(0), OSEG_TESTER_Y);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
    out_tap(OSEG_X(1), OSEG_PWM_Y);
    CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
    out_tap(OSEG_X(0), OSEG_PWM_Y);
    CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
    servo_screen_set_bench_armed(false);
    out_tap(OSEG_X(0), OSEG_PWM_Y);
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
    out_tap(OSEG_X(0), OSEG_TESTER_Y);
    CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 0);
    /* OUTPUTS again: PORT PWM is locked and keeps its value. */
    CHECK(servo_screen_port_pwm_locked());
    out_tap(OSEG_X(1), OSEG_PWM_Y);
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
}

/* The PORT button over the output card (servo_spots.h): x 636 to 1016,
 * y 8 to 56. */
#define PB_X SV_RCARD_X
#define PB_Y 8
#define PB_W SV_RCARD_W
#define PB_H 48

static void target_box(gfx_color_t *out)
{
    for (int y = 0; y < PB_H; ++y) {
        memcpy(out + y * PB_W, fb + (PB_Y + y) * W + PB_X,
               PB_W * sizeof(gfx_color_t));
    }
}

/* One state of the target row. */
typedef struct {
    int      target;        /* SET_SERVO_TARGET */
    uint8_t  drive;         /* the drive's target: 0, 1 + n for port n,
                               SERVO_SCREEN_TARGET_UNKNOWN or _NO_LINK */
    uint64_t pins;          /* GPIOs bound as SERVO PWM */
    bool     known;
    uint8_t  prog_pin;
    bool     pwm;           /* the port renders its pulse */
    bool     warn;          /* the warning colour */
} tgt_state_t;

#define PINS_40_47 (0xFFull << 40)

#define T_UNKNOWN SERVO_SCREEN_TARGET_UNKNOWN

#define T_NO_LINK SERVO_SCREEN_TARGET_NO_LINK

static const tgt_state_t k_tgt[] = {
    { 0, 0, PIN(2),                              true,  0xFFu, false, false },
    { 0, 0, PIN(4),                              true,  0xFFu, false, false },
    { 0, 0, PIN(2) | PIN(4),                     true,  0xFFu, false, false },
    { 0, 0, PIN(2) | PIN(4) | PIN(5),            true,  0xFFu, false, false },
    { 0, 0, PIN(12) | PIN(13) | PIN(14) | PIN(15), true, 0xFFu, false, false },
    { 0, 0, PIN(2) | PIN(4) | PIN(5) | PIN(6) | PIN(7) | PIN(8), true,
      0xFFu, false, false },
    { 0, 0, PINS_40_47,                          true,  0xFFu, false, false },
    { 0, 0, 0,                                   true,  0xFFu, false, true  },
    { 0, 0, 0,                                   false, 0xFFu, false, true  },
    { 1, 1, PIN(2),                              true,  0xFFu, true,  false },
    { 1, 1, PIN(2),                              true,  13u,   true,  false },
    /* The port's pulse off: the longest values, with a two-digit pin. */
    { 1, 1, PIN(2),                              true,  63u,   false, true  },
    { 1, 1, PIN(2),                              true,  0xFFu, false, true  },
    /* Not known and no link, with GPIO 2 bound: the tester sends nothing. */
    { 1, T_UNKNOWN, PIN(2),                      true,  0xFFu, false, true  },
    { 1, T_NO_LINK, PIN(2),                      true,  0xFFu, false, true  },
};

#define TGT_N ((int)(sizeof(k_tgt) / sizeof(k_tgt[0])))

#define TGT_NONE   7        /* k_tgt: no SERVO PWM pin */

#define TGT_PORT   9        /* k_tgt: the port, its pin not known */

#define TGT_PORT_PIN 10     /* k_tgt: the port on GPIO 13, its pulse on */

#define TGT_PORT_OFF 11     /* k_tgt: the port on GPIO 63, its pulse off */

#define TGT_UNKNOWN 13      /* k_tgt: the target not known */

#define TGT_NO_LINK 14      /* k_tgt: no link */

/* The exact text of each k_tgt state's value, in English and in German,
 * written out here and not taken from servo_target_line(). */
static const char *const k_tgt_txt[2][TGT_N] = {
    { "GPIO 2 SERVO PWM", "GPIO 4 SERVO PWM", "GPIO 2 GPIO 4 SERVO PWM",
      "GPIO 2 +2 SERVO PWM", "GPIO 12 +3 SERVO PWM",
      "GPIO 2 +5 SERVO PWM", "GPIO 40 +7 SERVO PWM",
      "NO SERVO PWM PIN",
      "PINS NOT READ", "PROG PORT 1", "GPIO 13 PROG PORT 1",
      "GPIO 63 PORT 1 PWM OFF", "PROG PORT 1 PWM OFF", "UNKNOWN", "NO LINK" },
    { "GPIO 2 SERVO PWM", "GPIO 4 SERVO PWM", "GPIO 2 GPIO 4 SERVO PWM",
      "GPIO 2 +2 SERVO PWM", "GPIO 12 +3 SERVO PWM",
      "GPIO 2 +5 SERVO PWM", "GPIO 40 +7 SERVO PWM",
      "KEIN SERVO-PWM-PIN",
      "PINS NICHT AUSGELESEN", "PROG-PORT 1", "GPIO 13 PROG-PORT 1",
      "GPIO 63 PORT 1 PWM AUS", "PROG-PORT 1 PWM AUS", "UNBEKANNT",
      "KEINE VERBINDUNG" },
};

static int warn_pixels(const gfx_color_t *bx)
{
    int n = 0;
    for (int i = 0; i < PB_W * PB_H; ++i) {
        n += (bx[i] == ui_theme_color(UI_C_WARN)) ? 1 : 0;
    }
    return n;
}

/* The active PWM target is on the PORT button in both languages: the pins
 * bound as SERVO PWM for OUTPUTS, the programming port with its pin, and
 * the warning colour for a port whose pulse is off, for no pin, for a
 * binding not read, for a target not known and for no link; a port that
 * drives is plain text.  Every state reads differently, and
 * no value runs out of the button: the longest are the protocol with two
 * one-digit pins, 23 cells, and the port on a two-digit pin with its pulse
 * off, 22, of the 28 right of PORT. */
TEST_CASE(the_servo_screen_names_the_pins_the_tester_drives)
{
    gfx_color_t *box[2 * TGT_N];
    for (int i = 0; i < 2 * TGT_N; ++i) {
        box[i] = malloc(PB_W * PB_H * sizeof(gfx_color_t));
        REQUIRE_ALLOC(box[i]);
    }
    for (int lang = 0; lang < 2; ++lang) {
        for (int i = 0; i < TGT_N; ++i) {
            const tgt_state_t *st = &k_tgt[i];
            fresh();
            ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
            settings_set(SET_SERVO_TARGET, (float)st->target);
            settings_set(SET_SERVO_PORT_PWM, st->pwm ? 1.0f : 0.0f);
            servo_screen_set_pins(st->pins, st->known);
            servo_screen_set_drive(st->drive, st->prog_pin, st->pwm);
            scr->render(&cv, 0);
            gfx_color_t *bx = box[lang * TGT_N + i];
            target_box(bx);
            CHECK_EQ(warn_pixels(bx) > 0, st->warn);
            /* The line the state must give. */
            char line[48];
            CHECK_EQ(servo_screen_port_line(line, sizeof(line)), st->warn);
            CHECK_STR_EQ(line, k_tgt_txt[lang][i]);
            /* The value fits the 28 cells right of PORT. */
            CHECK(gfx_text_cells(k_tgt_txt[lang][i]) <= 28);
        }
    }
    ui_text_set_language(UI_LANG_EN);
    for (int lang = 0; lang < 2; ++lang) {
        for (int i = 0; i < TGT_N; ++i) {
            for (int j = i + 1; j < TGT_N; ++j) {
                CHECK(memcmp(box[lang * TGT_N + i], box[lang * TGT_N + j],
                             PB_W * PB_H * sizeof(gfx_color_t)) != 0);
            }
        }
    }

    /* Rebinding GPIO 2 to GPIO 4 changes the row, without a tap; and back. */
    fresh();
    servo_screen_set_pins(PIN(2), true);
    scr->render(&cv, 0);
    static gfx_color_t a[PB_W * PB_H];
    target_box(a);
    servo_screen_set_pins(PIN(4), true);
    scr->render(&cv, 0);
    target_box(box[0]);
    CHECK(memcmp(a, box[0], PB_W * PB_H * sizeof(gfx_color_t)) != 0);
    servo_screen_set_pins(PIN(2), true);
    scr->render(&cv, 0);
    target_box(box[0]);
    CHECK_EQ(memcmp(a, box[0], PB_W * PB_H * sizeof(gfx_color_t)), 0);

    /* The row follows the drive, not the setting.  PROG PORT chosen while
     * the drive still uses the outputs shows the pins the outputs carry, as
     * GPIO 2 does; with no such pin it is the warning, as no pin does. */
    static gfx_color_t d[PB_W * PB_H];
    fresh();
    settings_set(SET_SERVO_TARGET, 1.0f);
    servo_screen_set_pins(PIN(2), true);
    servo_screen_set_drive(0u, 13u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[0], PB_W * PB_H * sizeof(gfx_color_t)), 0);
    servo_screen_set_pins(0u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_NONE], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    /* The port driven while the setting still reads OUTPUTS. */
    fresh();
    settings_set(SET_SERVO_TARGET, 0.0f);
    servo_screen_set_pins(PIN(2), true);
    servo_screen_set_drive(1u, 13u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_PORT_PIN], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    /* Only the port's pulse turned off: the row follows, without a tap. */
    servo_screen_set_drive(1u, 63u, true);
    scr->render(&cv, 0);
    servo_screen_set_drive(1u, 63u, false);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_PORT_OFF], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    /* The port driven with no pin known (none, refused, or a port the page
     * does not have): still the port, not the GPIO 2 the outputs carry. */
    servo_screen_set_drive(1u, SERVO_SCREEN_NO_PIN, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_PORT], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    CHECK(memcmp(d, box[0], PB_W * PB_H * sizeof(gfx_color_t)) != 0);
    /* Only the pin changed, port and pulse kept: the row follows. */
    servo_screen_set_drive(1u, 13u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_PORT_PIN], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    servo_screen_set_drive(1u, 14u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK(memcmp(d, box[TGT_PORT_PIN], PB_W * PB_H * sizeof(gfx_color_t))
          != 0);
    /* The link lost with the binding still held: no link, not the GPIO 2 the
     * outputs carry; then the page not known after the link comes back;
     * then the outputs once it is read. */
    servo_screen_set_drive(SERVO_SCREEN_TARGET_NO_LINK, 13u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_NO_LINK], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    servo_screen_set_drive(SERVO_SCREEN_TARGET_UNKNOWN, 13u, true);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[TGT_UNKNOWN], PB_W * PB_H * sizeof(gfx_color_t)),
             0);
    servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
    scr->render(&cv, 0);
    target_box(d);
    CHECK_EQ(memcmp(d, box[0], PB_W * PB_H * sizeof(gfx_color_t)), 0);
    for (int i = 0; i < 2 * TGT_N; ++i) {
        free(box[i]);
    }
}

/*
 * The PORT button is over the output card, which a keypad over the left
 * card leaves uncovered: while RUDDER's LENGTH keypad shows the button
 * still names the pin, and a change of the drive under it still reaches
 * it.
 */
TEST_CASE(the_port_button_stays_in_sight_under_a_keypad)
{
    static gfx_color_t want[PB_W * PB_H], got[PB_W * PB_H];
    fresh();
    go(SERVO_FN_RUDDER);
    servo_screen_set_pins(PIN(4), true);
    scr->render(&cv, 0);
    target_box(want);
    tap(SV_RUD_LEN_X, SV_RUD_LEN_Y);           /* LENGTH's keypad */
    CHECK(servo_screen_keypad()->open);
    CHECK(scr->covered != NULL && scr->covered());
    scr->render(&cv, 0);
    target_box(got);
    CHECK_EQ(memcmp(want, got, sizeof(want)), 0);
    /* The drive moves to the port while the keypad is open. */
    servo_screen_set_drive(1u, 13u, true);
    scr->render(&cv, 0);
    target_box(got);
    CHECK(memcmp(want, got, sizeof(want)) != 0);
    CHECK_EQ(warn_pixels(got), 0);
    servo_screen_set_drive(1u, 13u, false);    /* its pulse off */
    scr->render(&cv, 0);
    target_box(got);
    CHECK(warn_pixels(got) > 0);
    servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
    scr->render(&cv, 0);
    target_box(got);
    CHECK_EQ(memcmp(want, got, sizeof(want)), 0);
    key(UI_KEY_CANCEL);
}

/* One value of the target row and its colour for a drive and a set of
 * pins. */
static void check_line(uint8_t target, uint8_t gpio, bool pwm, uint64_t pins,
                       bool known, const char *want, bool warn)
{
    char line[40];
    memset(line, 'x', sizeof(line));
    CHECK_EQ(servo_target_line(line, sizeof(line), target, gpio, pwm, pins,
                               0u, known),
             warn);
    CHECK_STR_EQ(line, want);
}

/* The target row's value: as many pins as the 25 cells hold, then the
 * count of the rest, the port with its pin or without and with its pulse on
 * or off, the target not known and no link, in both languages. */
TEST_CASE(the_target_line_lists_the_pins_that_fit_and_counts_the_rest)
{
    ui_text_set_language(UI_LANG_EN);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(2), true,
               "GPIO 2 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(2) | PIN(4), true,
               "GPIO 2 GPIO 4 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(2) | PIN(4) | PIN(5), true,
               "GPIO 2 +2 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false,
               PIN(12) | PIN(13) | PIN(14) | PIN(15), true,
               "GPIO 12 +3 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false,
               PIN(2) | PIN(4) | PIN(5) | PIN(6) | PIN(7), true,
               "GPIO 2 +4 SERVO PWM", false);
    /* The list ends exactly at the 25 cells, the protocol's 10 and 15 of
     * pins: no count. */
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(10) | PIN(11), true,
               "GPIO 10 GPIO 11 SERVO PWM", false);
    /* One pin more overflows it: 1 pin and " +2". */
    check_line(0u, SERVO_SCREEN_NO_PIN, false,
               PIN(10) | PIN(11) | PIN(12), true,
               "GPIO 10 +2 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false,
               PIN(1) | PIN(2) | PIN(3) | PIN(4) | PIN(5), true,
               "GPIO 1 +4 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PINS_40_47, true,
               "GPIO 40 +7 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, ~0ull, true,
               "GPIO 0 +63 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(63), true,
               "GPIO 63 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, 0u, true,
               "NO SERVO PWM PIN", true);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(2), false,
               "PINS NOT READ", true);
    /* With the outputs as target a port pin names nothing. */
    check_line(0u, 13u, false, PIN(2), true, "GPIO 2 SERVO PWM", false);
    /* A port target is the port, its pin known or not, pins bound or not. */
    check_line(1u, 13u, true, PIN(2), true, "GPIO 13 PROG PORT 1", false);
    check_line(1u, SERVO_SCREEN_NO_PIN, true, PIN(2), true, "PROG PORT 1",
               false);
    check_line(2u, SERVO_SCREEN_NO_PIN, true, 0u, false, "PROG PORT 2", false);
    check_line(4u, 47u, true, 0u, false, "GPIO 47 PROG PORT 4", false);
    /* The pulse off: the port is still the target, and renders nothing.
     * Port 4 on GPIO 63 is the longest, 22 of the 25 cells the value
     * holds. */
    check_line(1u, 13u, false, PIN(2), true, "GPIO 13 PORT 1 PWM OFF", true);
    check_line(1u, 63u, false, PIN(2), true, "GPIO 63 PORT 1 PWM OFF", true);
    check_line(4u, 63u, false, PIN(2), true, "GPIO 63 PORT 4 PWM OFF", true);
    /* Without a pin the setting says whether PORT PWM is OFF. */
    settings_set(SET_SERVO_PORT_PWM, 0.0f);
    check_line(1u, SERVO_SCREEN_NO_PIN, false, PIN(2), true,
               "PROG PORT 1 PWM OFF", true);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    check_line(1u, SERVO_SCREEN_NO_PIN, false, PIN(2), true, "PROG PORT 1",
               false);
    /* Not known and no link name no pin and no port, pins bound or not;
     * a pin and a pulse passed with them are ignored. */
    check_line(SERVO_SCREEN_TARGET_UNKNOWN, 13u, true, PIN(2), true,
               "UNKNOWN", true);
    check_line(SERVO_SCREEN_TARGET_UNKNOWN, SERVO_SCREEN_NO_PIN, false, 0u,
               false, "UNKNOWN", true);
    check_line(SERVO_SCREEN_TARGET_NO_LINK, 13u, true, PIN(2), true,
               "NO LINK", true);
    check_line(SERVO_SCREEN_TARGET_NO_LINK, SERVO_SCREEN_NO_PIN, false, 0u,
               false, "NO LINK", true);
    ui_text_set_language(UI_LANG_DE);
    /* The protocol is a name: the same in German. */
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PIN(2) | PIN(4) | PIN(5), true,
               "GPIO 2 +2 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, PINS_40_47, true,
               "GPIO 40 +7 SERVO PWM", false);
    check_line(0u, SERVO_SCREEN_NO_PIN, false, 0u, true,
               "KEIN SERVO-PWM-PIN", true);
    check_line(1u, 13u, true, PIN(2), true, "GPIO 13 PROG-PORT 1", false);
    check_line(1u, SERVO_SCREEN_NO_PIN, true, PIN(2), true, "PROG-PORT 1",
               false);
    check_line(1u, 63u, false, PIN(2), true, "GPIO 63 PORT 1 PWM AUS", true);
    settings_set(SET_SERVO_PORT_PWM, 0.0f);
    check_line(3u, SERVO_SCREEN_NO_PIN, false, PIN(2), true,
               "PROG-PORT 3 PWM AUS", true);
    check_line(SERVO_SCREEN_TARGET_UNKNOWN, SERVO_SCREEN_NO_PIN, false,
               PIN(2), true, "UNBEKANNT", true);
    check_line(SERVO_SCREEN_TARGET_NO_LINK, SERVO_SCREEN_NO_PIN, false,
               PIN(2), true, "KEINE VERBINDUNG", true);
    ui_text_set_language(UI_LANG_EN);
    /* A short buffer is cut, not overrun; none is no line. */
    char small[8];
    memset(small, 'x', sizeof(small));
    CHECK(!servo_target_line(small, sizeof(small), 1u, 13u, true, 0u, 0u,
                             true));
    CHECK_STR_EQ(small, "GPIO 13");
    memset(small, 'x', sizeof(small));
    CHECK(!servo_target_line(small, sizeof(small), 0u, SERVO_SCREEN_NO_PIN,
                             false, PINS_40_47, 0u, true));
    CHECK_STR_EQ(small, "SERVO P");
    CHECK(!servo_target_line(NULL, 8u, 1u, 13u, true, 0u, 0u, true));
    CHECK(!servo_target_line(small, 0u, 1u, 13u, true, 0u, 0u, true));
    CHECK_STR_EQ(small, "SERVO P");
}

/* The index of protocol @p name in outbind_protos(). */
static uint8_t proto_index(const char *name)
{
    const outbind_proto_t *p = outbind_protos();
    for (uint8_t i = 1u; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(p[i].name, name) == 0) {
            return i;
        }
    }
    CHECK(false);
    return 0u;
}

/* The line names the function the pins are bound as, not always SERVO PWM:
 * PPM on GPIO 20 reads "GPIO 20 PPM" on the PORT button and the footer in
 * both languages (the name is the catalogue's, the same in German), SERVO
 * PWM stays "GPIO 20 SERVO PWM", pins bound as both read MIXED, and no
 * protocol known keeps SERVO PWM.  Each fits the 25 cells of the line. */
TEST_CASE(the_port_line_names_the_function_bound_on_the_pins)
{
    const uint8_t pwm = proto_index("SERVO PWM");
    const uint8_t ppm = proto_index("PPM");
    static const struct {
        const char *proto;     /* a catalogue name, or NULL for none known */
        bool mixed;
        const char *en, *de;
    } k[] = {
        { "PPM",       false, "GPIO 20 PPM",       "GPIO 20 PPM" },
        { "SERVO PWM", false, "GPIO 20 SERVO PWM", "GPIO 20 SERVO PWM" },
        { NULL,        true,  "GPIO 20 MIXED",     "GPIO 20 GEMISCHT" },
        { NULL,        false, "GPIO 20 SERVO PWM", "GPIO 20 SERVO PWM" },
    };
    CHECK(pwm != ppm);
    for (int lang = 0; lang < 2; ++lang) {
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            const uint8_t proto = k[i].mixed ? SERVO_PROTO_MIXED
                                  : (k[i].proto != NULL)
                                        ? proto_index(k[i].proto) : 0u;
            const char *want = (lang == 0) ? k[i].en : k[i].de;
            fresh();
            ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
            servo_screen_set_pins(PIN(20), true);
            servo_screen_set_pin_protocol(proto);
            servo_screen_set_drive(0u, SERVO_SCREEN_NO_PIN, false);
            scr->render(&cv, 0);
            char line[48];
            CHECK(!servo_screen_port_line(line, sizeof(line)));
            CHECK_STR_EQ(line, want);
            CHECK(gfx_text_cells(line) <= 25);
            char direct[48];
            CHECK(!servo_target_line(direct, sizeof(direct), 0u,
                                     SERVO_SCREEN_NO_PIN, false, PIN(20),
                                     proto, true));
            CHECK_STR_EQ(direct, want);
        }
    }
    ui_text_set_language(UI_LANG_EN);

    /* A change of protocol alone repaints the PORT button, without a tap. */
    static gfx_color_t a[PB_W * PB_H], b[PB_W * PB_H];
    fresh();
    servo_screen_set_pins(PIN(20), true);
    servo_screen_set_pin_protocol(pwm);
    scr->render(&cv, 0);
    target_box(a);
    servo_screen_set_pin_protocol(ppm);
    scr->render(&cv, 0);
    target_box(b);
    CHECK(memcmp(a, b, sizeof(a)) != 0);
    /* No pin: the line says so, whatever protocol was last named. */
    servo_screen_set_pins(0u, true);
    char none[48];
    CHECK(servo_screen_port_line(none, sizeof(none)));
    CHECK_STR_EQ(none, "NO SERVO PWM PIN");
}

/* A test or a sweep under way keeps the port's pulse: switched off, the run
 * would go on stepping and recording a servo that gets no pulse. */
TEST_CASE(the_port_pulse_is_not_switched_off_under_a_test_or_a_sweep)
{
    /* A sweep. */
    fresh();
    out_open_port();
    settings_set(SET_SERVO_TARGET, 1.0f);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    servo_screen_set_armed(true);
    servo_screen_set_sweep(true);
    go(SERVO_FN_SWEEP);
    tap(SWEEP_X, BTN_Y);
    CHECK(servo_screen_sweeping());
    CHECK(servo_screen_port_pwm_locked());
    out_tap(OSEG_X(1), OSEG_PWM_Y);            /* PORT PWM OFF */
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
    CHECK(servo_screen_sweeping());

    /* A test. */
    bench_fresh();
    out_open_port();
    settings_set(SET_SERVO_TARGET, 1.0f);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
    servo_screen_set_drive(1u, 13u, true);     /* the port's pulse read back */
    hold_start(2.3f);
    CHECK(servo_screen_testing());
    out_tap(OSEG_X(1), OSEG_PWM_Y);
    CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
    CHECK(servo_screen_testing());
    /* The run over, SAFE: the pulse goes off. */
    open_test();
    tap(START_X, START_Y);                     /* STOP TEST */
    CHECK(!servo_screen_testing());
    out_tap(OSEG_X(1), OSEG_PWM_Y);
    CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_SERVO_PORT_PWM, 1.0f);
}

static bool s_port_held;

static bool port_hold(setting_id_t id)
{
    return s_port_held
        && (id == SET_SERVO_TARGET || id == SET_SERVO_PORT_PWM);
}

/* While the programmer has the port, neither OUTPUTS' SERVO TESTER nor its
 * PORT PWM changes what the tester drives or the port's pulse -- the pulse
 * is not switched off either -- and a press begun before the hold takes no
 * choice on its release.  The PORT button opens nothing. */
TEST_CASE(the_tester_target_and_pulse_stay_while_the_port_is_held)
{
    for (int pwm = 0; pwm < 2; ++pwm) {
        for (int target = 0; target < 2; ++target) {
            fresh();
            out_open_port();
            settings_set_hold(port_hold);
            s_port_held = false;
            settings_set(SET_SERVO_TARGET, (float)target);
            settings_set(SET_SERVO_PORT_PWM, (float)pwm);
            s_port_held = true;
            CHECK(servo_screen_target_locked());
            CHECK(servo_screen_tester_target_locked());
            CHECK(servo_screen_port_pwm_locked());
            char why[96];
            CHECK(outputs_screen_port_reason(why, sizeof(why)));
            CHECK_STR_EQ(why, TR(OUT_PORT_HELD));
            out_tap(OSEG_X(1 - target), OSEG_TESTER_Y);
            out_tap(OSEG_X(pwm), OSEG_PWM_Y);  /* the other value */
            CHECK_EQ(settings_get_int(SET_SERVO_TARGET), target);
            CHECK_EQ((int)settings_get_bool(SET_SERVO_PORT_PWM), pwm);
            /* A press begun before the port was taken. */
            s_port_held = false;
            out_ev(OSEG_X(1 - target), OSEG_TESTER_Y, TOUCH_EVENT_DOWN);
            s_port_held = true;
            out_ev(OSEG_X(1 - target), OSEG_TESTER_Y, TOUCH_EVENT_UP);
            CHECK_EQ(settings_get_int(SET_SERVO_TARGET), target);
            /* The hold over, both take their taps. */
            s_port_held = false;
            CHECK(!servo_screen_target_locked());
            /* The hold's line goes; another may stand in its place. */
            CHECK(!outputs_screen_port_reason(why, sizeof(why))
                  || strcmp(why, TR(OUT_PORT_HELD)) != 0);
            out_tap(OSEG_X(1), OSEG_TESTER_Y);
            CHECK_EQ(settings_get_int(SET_SERVO_TARGET), 1);
            out_tap(OSEG_X(pwm), OSEG_PWM_Y);
            CHECK_EQ((int)settings_get_bool(SET_SERVO_PORT_PWM), 1 - pwm);
            settings_set_hold(NULL);
        }
    }
}

int main(void)
{
    RUN(the_encoders_angle_replaces_the_dashes_in_the_measured_row);
    RUN(an_enabled_encoder_without_a_reading_does_not_fall_back_to_the_feedback);
    RUN(outputs_prog_port_entry_sets_what_the_tester_drives_at_rest);
    RUN(the_servo_screen_names_the_pins_the_tester_drives);
    RUN(the_target_line_lists_the_pins_that_fit_and_counts_the_rest);
    RUN(the_port_line_names_the_function_bound_on_the_pins);
    RUN(the_port_button_stays_in_sight_under_a_keypad);
    RUN(the_port_pulse_is_not_switched_off_under_a_test_or_a_sweep);
    RUN(the_tester_target_and_pulse_stay_while_the_port_is_held);
    return test_summary("servo_target");
}
