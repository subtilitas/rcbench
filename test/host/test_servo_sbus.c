/**
 * @file
 * @brief The SERVO screen on an S.BUS line: the S.BUS rows of LIVE's and
 *         SWEEP's lists only while the surface pins are bound as S.BUS or S.BUS
 *         FAST and TARGET is OUTPUTS; the servo ID of a command (settings S.BUS
 *         servo 1 to 8) and none for any other output; the frame counts on the
 *         heading's line in both languages.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_screen_rig.h"

#include <string.h>

#include "out_bind.h"

/** @brief The index of the S.BUS entry called @p name. */
static uint8_t entry(const char *name)
{
    for (uint8_t i = 1; i < OUTBIND_PROTOS; ++i) {
        if (strcmp(outbind_protos()[i].name, name) == 0) {
            return i;
        }
    }
    T_FAIL("no %s", name);
    return 0u;
}

/** @brief The surface pins GP5 bound as protocol @p name. */
static void bound_as(const char *name, bool armed)
{
    if (armed) {
        fresh_armed();
    } else {
        fresh();
    }
    servo_screen_set_sweep(true);
    servo_screen_set_surfaces(true);
    servo_screen_set_pins(1ull << 5, true);
    servo_screen_set_pin_protocol(entry(name));
    servo_screen_set_sbus_counts(false, 0u, 0u);
}

static int rows_of_list(servo_fn_t fn)
{
    go(fn);
    tap_settings();
    const ui_setlist_t *sl = servo_screen_list();
    CHECK(sl->open);
    return sl->host->count();
}

TEST_CASE(the_s_bus_rows_follow_the_protocol_the_pins_are_bound_as)
{
    bound_as("SERVO PWM", false);
    const int live = rows_of_list(SERVO_FN_LIVE);
    const int sweep = rows_of_list(SERVO_FN_SWEEP);
    const char *const names[] = { "S.BUS", "S.BUS FAST" };
    for (unsigned k = 0; k < 2u; ++k) {
        bound_as(names[k], false);
        CHECK_EQ(rows_of_list(SERVO_FN_LIVE), live + 5);
        CHECK_EQ(rows_of_list(SERVO_FN_SWEEP), sweep + 5);
        const ui_setlist_t *sl = servo_screen_list();
        const int n = sl->host->count();
        CHECK_EQ(sl->host->row(n - 5).kind, (uint8_t)UI_SL_HEADING);
        CHECK_EQ(sl->host->row(n - 4).id, SET_SBUS_ID);
        CHECK_EQ(sl->host->row(n - 3).id, SET_SBUS_OUT_SCALE);
        CHECK_EQ(sl->host->row(n - 2).id, SET_SBUS_CH17);
        CHECK_EQ(sl->host->row(n - 1).id, SET_SBUS_CH18);
    }
    /* A programming port as TARGET is no S.BUS output. */
    bound_as("S.BUS", false);
    settings_set(SET_SERVO_TARGET, 1.0f);
    CHECK_EQ(rows_of_list(SERVO_FN_LIVE), live);
    settings_set(SET_SERVO_TARGET, 0.0f);
    /* Pins whose binding was not read are no S.BUS either. */
    servo_screen_set_pins(0u, false);
    CHECK_EQ(rows_of_list(SERVO_FN_LIVE), live);
    settings_cancel_save();
}

TEST_CASE(the_s_bus_heading_says_an_old_iomcu_sends_futaba_whatever_the_scale_row_holds)
{
    char line[96];

    bound_as("S.BUS", false);
    (void)rows_of_list(SERVO_FN_LIVE);
    const ui_setlist_t *sl = servo_screen_list();
    const int n = sl->host->count();
    const ui_setlist_row_t head = sl->host->row(n - 5);

    CHECK_EQ(head.kind, (uint8_t)UI_SL_HEADING);
    servo_screen_set_sbus_counts(true, 7u, 2u);
    head.custom->value_text(line, sizeof(line));
    CHECK(strstr(line, "7 frames") != NULL);
    servo_screen_set_sbus_scale_old(true);
    head.custom->value_text(line, sizeof(line));
    CHECK(strstr(line, "4.56") != NULL);
    CHECK(strstr(line, "FUTABA") != NULL);
    CHECK(strstr(line, "frames") == NULL);
    servo_screen_set_sbus_scale_old(false);
    head.custom->value_text(line, sizeof(line));
    CHECK(strstr(line, "7 frames") != NULL);
    servo_screen_set_sbus_counts(false, 0u, 0u);
    settings_cancel_save();
}

/** @brief Whether the bench is ARMED, as the test says. */
static bool g_bench_armed;
static bool bench_armed(void)
{
    return g_bench_armed;
}

TEST_CASE(the_s_bus_scale_row_takes_no_change_while_armed_and_says_why)
{
    bound_as("S.BUS", false);
    (void)rows_of_list(SERVO_FN_LIVE);
    const ui_setlist_t *sl = servo_screen_list();

    settings_set_armed(bench_armed);
    settings_set(SET_SBUS_OUT_SCALE, 1.0f);
    /* SAFE: a change is taken and the row takes presses. */
    g_bench_armed = false;
    CHECK(sl->host->locked(SET_SBUS_OUT_SCALE) == NULL);
    settings_adjust(SET_SBUS_OUT_SCALE, 1);
    CHECK_EQ(settings_get_int(SET_SBUS_OUT_SCALE), 2);
    /* ARMED: the row is held, says so in both languages, and a press or a
     * setting changes nothing; the other S.BUS rows still take theirs. */
    g_bench_armed = true;
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        CHECK_STR_EQ(sl->host->locked(SET_SBUS_OUT_SCALE),
                     l == 0 ? "Set on a SAFE bench only"
                            : "Nur bei SERVO und MOTOR AUS");
    }
    ui_text_set_language(UI_LANG_EN);
    CHECK(sl->host->locked(SET_SBUS_ID) == NULL);
    CHECK(sl->host->locked(SET_SBUS_CH17) == NULL);
    settings_adjust(SET_SBUS_OUT_SCALE, -1);
    settings_set(SET_SBUS_OUT_SCALE, 0.0f);
    CHECK_EQ(settings_get_int(SET_SBUS_OUT_SCALE), 2);
    g_bench_armed = false;
    CHECK(sl->host->locked(SET_SBUS_OUT_SCALE) == NULL);
    settings_adjust(SET_SBUS_OUT_SCALE, -1);
    CHECK_EQ(settings_get_int(SET_SBUS_OUT_SCALE), 1);
    settings_set_armed(NULL);
    settings_cancel_save();
}

TEST_CASE(a_command_carries_the_servo_id_of_the_s_bus_output_only)
{
    for (int id = 0; id < 8; ++id) {
        bound_as("S.BUS", true);
        settings_set(SET_SBUS_ID, (float)id);
        open_sweep();
        tap(SWEEP_X, BTN_Y);
        const servo_cmd_t c = last_cmd();
        CHECK_EQ(c.kind, SERVO_CMD_SWEEP);
        CHECK_EQ(c.sbus_id, (uint8_t)(id + 1));
    }
    bound_as("SERVO PWM", true);
    settings_set(SET_SBUS_ID, 3.0f);
    open_sweep();
    tap(SWEEP_X, BTN_Y);
    const servo_cmd_t pwm = last_cmd();
    CHECK_EQ(pwm.kind, SERVO_CMD_SWEEP);
    CHECK_EQ(pwm.sbus_id, 0u);
    settings_cancel_save();
}

TEST_CASE(the_heading_line_names_the_rate_and_the_frames_in_both_languages)
{
    for (int l = 0; l < (int)UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        bound_as("S.BUS FAST", false);
        (void)rows_of_list(SERVO_FN_LIVE);
        const ui_setlist_t *sl = servo_screen_list();
        const int head = sl->host->count() - 5;
        const ui_setlist_custom_t *c = sl->host->row(head).custom;
        char line[96];
        c->value_text(line, sizeof(line));
        CHECK_STR_EQ(line, (l == 0) ? "143Hz  frames not read"
                                    : "143Hz  Rahmen nicht gelesen");
        servo_screen_set_sbus_counts(true, 65535u, 2u);
        c->value_text(line, sizeof(line));
        CHECK_STR_EQ(line, (l == 0) ? "143Hz  65535 frames  2 not sent"
                                    : "143Hz  65535 Rahmen  2 nicht gesendet");
        servo_screen_set_sbus_scale_old(true);
        c->value_text(line, sizeof(line));
        CHECK_STR_EQ(line, (l == 0) ? "FUTABA SCALE ONLY: UPDATE THE IOMCU (4.56) FOR MORE"
                                    : "NUR FUTABA-SKALA: AKTUALISIERE DEN IOMCU (4.56) FÜR MEHR");
        servo_screen_set_sbus_scale_old(false);
        servo_screen_set_sbus_counts(false, 0u, 0u);
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_s_bus_rows_follow_the_protocol_the_pins_are_bound_as);
    RUN(the_s_bus_heading_says_an_old_iomcu_sends_futaba_whatever_the_scale_row_holds);
    RUN(the_s_bus_scale_row_takes_no_change_while_armed_and_says_why);
    RUN(a_command_carries_the_servo_id_of_the_s_bus_output_only);
    RUN(the_heading_line_names_the_rate_and_the_frames_in_both_languages);
    return test_summary("servo_sbus");
}
