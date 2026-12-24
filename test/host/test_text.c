/*
 * The string tables: every language complete, every format converting what
 * the English converts, every string inside the field it is drawn in, every
 * pin named "GPIO 13", and the language following SET_LANGUAGE.
 *
 * The widths of the strings a screenshot shows are measured on the screen
 * by tools/render_ui.py --fit; the ones no screenshot reaches carry their
 * field's width in ui_text.def, and this suite holds them to it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "busfault_screen.h"
#include "esc_profile.h"
#include "esc_stick.h"
#include "gfx.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "esc_stick_panel.h"
#include "servo_test.h"
#include "settings.h"
#include "settings_screen.h"
#include "splash_screen.h"
#include "ui_band.h"
#include "ui_card_text.h"
#include "ui_screen.h"
#include "ui_text.h"

/*
 * A format's conversions, as a string: what each one takes from the
 * argument list, in order.  Flags, widths and precisions written as digits
 * change how a value looks and not what is read, so they are left out; a
 * '*' reads an int, so it is kept.
 */
static void conversions(const char *fmt, char *out, size_t n)
{
    size_t k = 0;
    out[0] = '\0';
    for (const char *p = fmt; *p != '\0'; ++p) {
        if (*p != '%') {
            continue;
        }
        ++p;
        if (*p == '%') {
            continue;
        }
        while (*p != '\0' && strchr("-+ #0", *p) != NULL) {
            ++p;
        }
        while (*p == '*' || (*p >= '0' && *p <= '9')) {
            if (*p == '*' && k + 1 < n) {
                out[k++] = '*';
            }
            ++p;
        }
        if (*p == '.') {
            ++p;
            while (*p == '*' || (*p >= '0' && *p <= '9')) {
                if (*p == '*' && k + 1 < n) {
                    out[k++] = '*';
                }
                ++p;
            }
        }
        while (*p != '\0' && strchr("hlLzjt", *p) != NULL) {
            if (k + 1 < n) {
                out[k++] = *p;
            }
            ++p;
        }
        if (*p == '\0') {
            break;
        }
        if (k + 2 < n) {
            out[k++] = *p;
            out[k++] = ',';
        }
    }
    out[k] = '\0';
}

static void same_conversions(const char *what, const char *en,
                             const char *tr)
{
    char a[96], b[96];
    conversions(en, a, sizeof(a));
    conversions(tr, b, sizeof(b));
    if (strcmp(a, b) != 0) {
        T_FAIL("%s: \"%s\" converts [%s], its translation \"%s\" [%s]",
               what, en, a, tr, b);
    }
}

TEST_CASE(the_format_check_sees_what_is_read)
{
    char a[32];
    conversions("%d of %d", a, sizeof(a));
    CHECK_STR_EQ(a, "d,d,");
    conversions("100%% at %-6s %5.2f %lu %+d %.*f %02X", a, sizeof(a));
    CHECK_STR_EQ(a, "s,f,lu,d,*f,X,");
    conversions("none", a, sizeof(a));
    CHECK_STR_EQ(a, "");
}

TEST_CASE(german_has_every_string)
{
    for (int i = 0; i < TX_COUNT; ++i) {
        if (!ui_text_has(UI_LANG_DE, (ui_text_id_t)i)) {
            T_FAIL("no German for %s", ui_text_name((ui_text_id_t)i));
        }
    }
    const ui_language_t *de = ui_text_table(UI_LANG_DE);
    CHECK(de != NULL);
    for (int i = 0; i < SETTING_COUNT; ++i) {
        if (de->setting_label[i] == NULL || de->setting_help[i] == NULL) {
            T_FAIL("no German label or help for setting %s",
                   settings_def((setting_id_t)i)->key);
        }
    }
    for (int i = 0; i < SET_CAT_COUNT; ++i) {
        CHECK(de->category[i] != NULL);
    }
    /* The servo table: every entry the English has words in. */
    for (int i = 0; i < SERVO_STR_COUNT; ++i) {
        const char *en = servo_str((servo_str_t)i);
        if (en[0] != '\0' && de->servo[i] == NULL) {
            T_FAIL("no German for servo string %d \"%s\"", i, en);
        }
    }
}

TEST_CASE(every_translation_converts_what_the_english_does)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        for (int i = 0; i < TX_COUNT; ++i) {
            same_conversions(ui_text_name((ui_text_id_t)i),
                             ui_tr_in(UI_LANG_EN, (ui_text_id_t)i),
                             ui_tr_in((ui_lang_t)l, (ui_text_id_t)i));
        }
        const ui_language_t *t = ui_text_table((ui_lang_t)l);
        for (int i = 0; i < SERVO_STR_COUNT; ++i) {
            same_conversions("servo string", servo_str((servo_str_t)i),
                             servo_str_in(t != NULL ? t->servo : NULL,
                                          (servo_str_t)i));
        }
    }
}

/**
 * @brief Whether every code point of a string has a glyph of its own in a
 *        face: the block first..last or one of the extra letters (gfx.h).
 * A byte that starts no valid sequence decodes as '?' and draws as one;
 * it is refused here, as the text it stands in has no glyph.
 * @param f The face.
 * @param s The string, UTF-8.
 * @return True when the face holds every code point of @p s and @p s is
 *         valid UTF-8.
 */
static bool in_face(const gfx_font_t *f, const char *s)
{
    const char *p = s;
    for (;;) {
        const char *at = p;
        const uint32_t c = gfx_utf8_next(&p);
        if (c == 0u) {
            break;
        }
        if (c == (uint32_t)'?' && *at != '?') {
            return false;
        }
        bool held = c >= f->first && c <= f->last;
        for (int k = 0; !held && k < f->extra_count; ++k) {
            held = f->extra[k] == c;
        }
        if (!held) {
            return false;
        }
    }
    return true;
}

/** @brief The six text faces, which hold the same letters. */
static const gfx_font_t *const k_text_faces[] = {
    &gfx_font_6x12, &gfx_font_8x16, &gfx_font_10x20, &gfx_font_12x24,
    &gfx_font_16x28, &gfx_font_20x36,
};

/** @brief Whether every text face holds every code point of @p s. */
static bool in_text_faces(const char *s)
{
    for (size_t f = 0; f < sizeof(k_text_faces) / sizeof(k_text_faces[0]);
         ++f) {
        if (!in_face(k_text_faces[f], s)) {
            return false;
        }
    }
    return true;
}

/** @brief Fails the case when a text face lacks a letter of @p s, naming
 *  it by @p what, @p i and language @p l. */
static void drawn(const char *what, int i, int l, const char *s)
{
    if (!in_text_faces(s)) {
        T_FAIL("%s %d in language %d has a letter the fonts lack: \"%s\"",
               what, i, l, s);
    }
}

/** @brief As drawn(), for screen string @p i in language @p l. */
static void drawn_tx(int i, int l)
{
    const char *s = ui_tr_in((ui_lang_t)l, (ui_text_id_t)i);
    if (!in_text_faces(s)) {
        T_FAIL("%s in language %d has a letter the fonts lack: \"%s\"",
               ui_text_name((ui_text_id_t)i), l, s);
    }
}

/** @brief The text faces hold printable ASCII, the degree sign and the
 * German letters; any other code point draws as '?'.  Every string of the table the panel
 * draws, in every language, keeps to them: the screens' strings, the
 * settings' words and the servo test's, which the SERVO screen shows.  The
 * Wi-Fi page is a browser's and is not held to them. */
TEST_CASE(every_drawn_string_has_its_glyphs)
{
    settings_init();
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        for (int i = 0; i < TX_COUNT; ++i) {
            drawn_tx(i, l);
        }
        for (int i = 0; i < SETTING_COUNT; ++i) {
            drawn("label", i, l, ui_setting_label((setting_id_t)i));
            drawn("help", i, l, ui_setting_help((setting_id_t)i));
            const setting_def_t *d = settings_def((setting_id_t)i);
            drawn("unit", i, l, (d->unit != NULL) ? d->unit : "");
            for (int k = 0; k < d->option_count; ++k) {
                drawn("option", i * 100 + k, l,
                      ui_setting_option((setting_id_t)i, k));
            }
        }
        for (int i = 0; i < SET_CAT_COUNT; ++i) {
            drawn("category", i, l, ui_setting_category((setting_cat_t)i));
        }
        for (int i = 0; i < SERVO_STR_COUNT; ++i) {
            drawn("servo", i, l, ui_servo_str((servo_str_t)i));
        }
    }
    ui_text_set_language(UI_LANG_EN);
    /* The check sees what is outside: a euro sign, and a byte that starts
     * no sequence, which decodes as '?' and is refused; a '?' of the text
     * is held. */
    CHECK(!in_face(&gfx_font_8x16, "5 \xe2\x82\xac"));
    CHECK(!in_face(&gfx_font_8x16, "A\x80" "B"));
    CHECK(!in_face(&gfx_font_8x16, "GR\xc3" "E"));
    CHECK(in_face(&gfx_font_8x16, "OK?"));
    CHECK(in_face(&gfx_font_8x16, "GR\xc3\x96\xc3\x9f" "E"));
    CHECK(in_text_faces("120\xce\xa9, 100.0m\xce\xa9, 2.2k\xce\xa9"));
    CHECK(in_face(&gfx_font_16x28, ""));
    CHECK(!in_text_faces("\xc3\xa9"));
}

/** @brief Fails the case when @p s spells the ohm in letters ("Ohm",
 *  "ohm"), naming it by @p what, @p i and language @p l: the panel font's
 *  O reads close to a zero, so "120Ohm" reads as "1200hm". */
static void no_ohm_letters(const char *what, int i, int l, const char *s)
{
    if (strstr(s, "Ohm") != NULL || strstr(s, "ohm") != NULL) {
        T_FAIL("%s %d in language %d spells the ohm in letters: \"%s\"",
               what, i, l, s);
    }
}

/** @brief Every string the panel draws or writes to a report writes the
 *  ohm as the sign U+03A9 (120Ω, 100.0mΩ, 2.2kΩ): the
 *  screens' strings, the settings' words and units and the servo test's
 *  report lines, in every language. */
TEST_CASE(every_string_writes_the_ohm_as_its_sign)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        for (int i = 0; i < TX_COUNT; ++i) {
            no_ohm_letters("text", i, l, ui_tr_in((ui_lang_t)l,
                                                 (ui_text_id_t)i));
        }
        ui_text_set_language((ui_lang_t)l);
        for (int i = 0; i < SETTING_COUNT; ++i) {
            const setting_def_t *d = settings_def((setting_id_t)i);
            no_ohm_letters("label", i, l, ui_setting_label((setting_id_t)i));
            no_ohm_letters("help", i, l, ui_setting_help((setting_id_t)i));
            no_ohm_letters("unit", i, l, (d->unit != NULL) ? d->unit : "");
        }
        for (int i = 0; i < SERVO_STR_COUNT; ++i) {
            no_ohm_letters("servo", i, l, ui_servo_str((servo_str_t)i));
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/** @brief Every SERVO_STR_ ID has English: an ID without its
 *  UI_SERVO_TEXT entry reads as "" in every language.  Three are "" by
 *  design: the phase and abort names of nothing, and a start that is OK. */
TEST_CASE(every_servo_word_has_its_english)
{
    for (int i = 0; i < SERVO_STR_COUNT; ++i) {
        const bool blank = i == SERVO_STR_PHASE_NONE ||
                           i == SERVO_STR_AB_NONE || i == SERVO_STR_START_OK;
        const char *s = servo_str((servo_str_t)i);
        if ((s[0] == '\0') != blank) {
            T_FAIL("SERVO_STR %d: \"%s\"", i, s);
        }
    }
}

/* Every language, English included: a string no screenshot shows is held
 * to the width ui_text.def gives its field. */
TEST_CASE(every_string_fits_its_declared_field)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        for (int i = 0; i < TX_COUNT; ++i) {
            const int cells = ui_text_cells((ui_text_id_t)i);
            const char *s = ui_tr_in((ui_lang_t)l, (ui_text_id_t)i);
            if (cells > 0 && gfx_text_cells(s) > cells) {
                T_FAIL("%s in language %d is %d cells, the field %d: \"%s\"",
                       ui_text_name((ui_text_id_t)i), l, gfx_text_cells(s),
                       cells, s);
            }
        }
    }
}

/*
 * Buffers are bytes and a German letter is two of them: an alert has to fit
 * the router's and the snapshot's UI_ALERT_MAX, terminator included, and
 * everything main.c hands the splash as a detail its SPLASH_DETAIL_MAX.
 */
TEST_CASE(alerts_and_details_fit_their_buffers)
{
    static const ui_text_id_t k_details[] = {
        TX_SPLASH_NO_PANEL, TX_SPLASH_NO_ANSWER, TX_SPLASH_NO_CARD,
        TX_SPLASH_NVS_MISSING, TX_SPLASH_NOT_OPENED, TX_SPLASH_REFUSED,
        TX_SPLASH_WRONG_REPLY, TX_SPLASH_NO_LINK,
        /* The self-test's verdict, through busfault_verdict_text(). */
        TX_CAN_OK, TX_CAN_SILENT, TX_CAN_CORRUPT, TX_CAN_LOSSY,
        TX_CAN_DROPPED, TX_CAN_RUNNING,
    };
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        for (int i = 0; i < TX_COUNT; ++i) {
            const char *name = ui_text_name((ui_text_id_t)i);
            const size_t n = strlen(ui_tr_in((ui_lang_t)l, (ui_text_id_t)i));
            if (strncmp(name, "ALERT_", 6) == 0 && n >= UI_ALERT_MAX) {
                T_FAIL("%s is %zu bytes", name, n);
            }
        }
        for (size_t k = 0; k < sizeof(k_details) / sizeof(k_details[0]);
             ++k) {
            const size_t n = strlen(ui_tr_in((ui_lang_t)l, k_details[k]));
            if (n >= SPLASH_DETAIL_MAX) {
                T_FAIL("%s is %zu bytes", ui_text_name(k_details[k]), n);
            }
        }
    }
}

/*
 * SETUP draws a label in 32 cells of the heading face and its help in 65
 * cells, a category name in 30 of the label face (the heading face's 15
 * where it fits; 32 on its tile) and an option in 13;
 * ESC STICK's TIMING page a label in 47 and its help in 96; the SERVO
 * screen an option in a button of 12, a run's SERVO family in 15.  Translations only: tools/render_ui.py
 * --fit holds the English strings where they are drawn.
 */
TEST_CASE(translated_settings_fit_where_they_are_drawn)
{
    for (int l = UI_LANG_EN + 1; l < UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        for (int i = 0; i < SETTING_COUNT; ++i) {
            const setting_def_t *d = settings_def((setting_id_t)i);
            const int label = gfx_text_cells(ui_setting_label((setting_id_t)i));
            const int help = gfx_text_cells(ui_setting_help((setting_id_t)i));
            int label_max = 99, help_max = 99, option_max = 99;
            if (d->cat < SET_CAT_SETUP_COUNT) {
                label_max = 32;
                help_max = 65;
                option_max = 13;
            } else if (d->cat == SET_CAT_STICK) {
                label_max = 47;
                help_max = 96;
            } else if (i == SET_LIMIT_FAMILY || i == SET_RAUTO_FAMILY) {
                /* The READY cards' value column (204px) and the SERVO
                 * lists' choice rows, never a 12-cell button. */
                option_max = 15;
            } else if (d->cat == SET_CAT_SERVO) {
                option_max = 12;
            }
            if (label > label_max || help > help_max) {
                T_FAIL("%s: label %d of %d cells, help %d of %d", d->key,
                       label, label_max, help, help_max);
            }
            for (int k = 0; k < d->option_count; ++k) {
                const char *o = ui_setting_option((setting_id_t)i, k);
                if (gfx_text_cells(o) > option_max) {
                    T_FAIL("%s option %d \"%s\" over %d cells", d->key, k, o,
                           option_max);
                }
            }
        }
        for (int c = 0; c < SET_CAT_SETUP_COUNT; ++c) {
            CHECK(gfx_text_cells(ui_setting_category((setting_cat_t)c)) <= 30);
        }
        /* A tile's line under its name, in 32 cells of the label face. */
        CHECK(gfx_text_cells(ui_tr(TX_SET_HUB_OUTPUTS)) <= 32);
        CHECK(gfx_text_cells(ui_tr(TX_SET_HUB_WIFI)) <= 32);
        CHECK(gfx_text_cells(ui_tr(TX_SET_HUB_UPDATES)) <= 32);
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_missing_entry_shows_the_english)
{
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(TR(CANCEL), "ABBRECHEN");
    /* No German options for the INA228's addresses: the English ones. */
    settings_init();
    char buf[24];
    CHECK_STR_EQ(ui_setting_value(SET_INA228_ADDR, buf, sizeof(buf)), "0x45");
    CHECK_STR_EQ(ui_setting_option(SET_INA228_ADDR, 15), "0x4F");
    CHECK_STR_EQ(ui_setting_option(SET_INA228_ADDR, 16), "?");
    CHECK_STR_EQ(ui_setting_value(SET_INA3221_CH, buf, sizeof(buf)), "CH1");
    CHECK_STR_EQ(ui_setting_option(SET_THEME, 1), "HELL");
    CHECK_STR_EQ(ui_setting_value(SET_THEME, buf, sizeof(buf)), "DUNKEL");
    settings_set(SET_PLOT_PAN, 1);
    CHECK_STR_EQ(ui_setting_value(SET_PLOT_PAN, buf, sizeof(buf)), "EIN");
    CHECK_STR_EQ(ui_setting_value(SET_PACK_CELLS, buf, sizeof(buf)), "6");
    CHECK_STR_EQ(ui_setting_label(SETTING_COUNT), "");
    CHECK_STR_EQ(ui_setting_help(SETTING_COUNT), "");
    CHECK_STR_EQ(ui_setting_category(SET_CAT_COUNT), "");
    CHECK_STR_EQ(ui_on_off(0), "AUS");
    /* Out of range is nothing, and an unknown language is English. */
    CHECK_STR_EQ(ui_tr(TX_COUNT), "");
    CHECK_STR_EQ(ui_text_name(TX_COUNT), "");
    CHECK_EQ(ui_text_cells(TX_COUNT), 0);
    CHECK(!ui_text_has(UI_LANG_DE, TX_COUNT));
    CHECK(ui_text_has(UI_LANG_EN, TX_BAND_SAFE));
    ui_text_set_language((ui_lang_t)7);
    CHECK_EQ(ui_text_language(), UI_LANG_EN);
    CHECK_STR_EQ(TR(BAND_SAFE), "SAFE");
    CHECK_STR_EQ(ui_tr_in((ui_lang_t)7, TX_BAND_SAFE), "SAFE");
    CHECK(ui_text_table((ui_lang_t)7) == NULL);
    CHECK(ui_servo_table() == NULL);
    CHECK_STR_EQ(ui_servo_str(SERVO_STR_PASS), "PASS");
}

/* SETUP's LANGUAGE is applied with the theme, and the screens draw the
 * next frame in it: nothing waits for a restart. */
TEST_CASE(the_language_follows_the_setting)
{
    settings_init();
    ui_router_init();
    settings_set(SET_LANGUAGE, 1.0f);
    settings_apply_ui();
    CHECK_EQ(ui_text_language(), UI_LANG_DE);
    CHECK_STR_EQ(TR(CANCEL), "ABBRECHEN");
    CHECK_STR_EQ(ui_setting_label(SET_PACK_CELLS), "Zellen");
    CHECK_STR_EQ(ui_setting_category(SET_CAT_PDMINI), "PD MINI");
    CHECK_STR_EQ(ui_servo_str(SERVO_STR_PASS), "BESTANDEN");
    settings_set(SET_LANGUAGE, 0.0f);
    settings_apply_ui();
    CHECK_EQ(ui_text_language(), UI_LANG_EN);
    CHECK_STR_EQ(TR(CANCEL), "CANCEL");
    CHECK_STR_EQ(ui_setting_label(SET_PACK_CELLS), "Cells");
}

/* Labels that replace one another in place are padded to the longest of
 * their set, in cells and not in bytes. */
TEST_CASE(a_padded_label_is_as_wide_as_the_longest)
{
    static const ui_text_id_t k_set[] = { TX_SUP_TAG_LIVE, TX_SUP_TAG_HELD,
                                          TX_SUP_TAG_IDLE };
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        char a[48], b[48], c[48];
        ui_tr_pad(k_set, 3, 0, a, sizeof(a));
        ui_tr_pad(k_set, 3, 1, b, sizeof(b));
        ui_tr_pad(k_set, 3, 2, c, sizeof(c));
        CHECK_EQ(gfx_text_cells(a), gfx_text_cells(b));
        CHECK_EQ(gfx_text_cells(b), gfx_text_cells(c));
        CHECK(strncmp(a, ui_tr(TX_SUP_TAG_LIVE), strlen(ui_tr(TX_SUP_TAG_LIVE)))
              == 0);
    }
    char d[8];
    CHECK_STR_EQ(ui_tr_pad(NULL, 3, 0, d, sizeof(d)), "");
    CHECK_STR_EQ(ui_tr_pad(k_set, 3, 0, NULL, 0), "");
    ui_text_set_language(UI_LANG_EN);
    ui_tr_pad(k_set, 3, 9, d, sizeof(d));            /* clamped to entry 0 */
    CHECK(strncmp(d, "LIVE OU", 7) == 0);
}

/* The CSV is for tools and stays English; the report is the language the
 * run started in. */
TEST_CASE(the_report_is_translated_and_the_csv_is_not)
{
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(servo_str(SERVO_STR_PHASE_MOVE), "MOVE");
    CHECK_STR_EQ(servo_test_phase_name(SERVO_TEST_PH_MOVE), "MOVE");
    CHECK(strncmp(servo_test_csv_header(), "time (s);test;step;phase;", 25)
          == 0);
    static servo_test_t t;
    memset(&t, 0, sizeof(t));
    t.cfg.text = ui_servo_table();
    char line[SERVO_TEST_LINE_MAX];
    CHECK(servo_report_line(&t, 0, line, sizeof(line)));
    CHECK_STR_EQ(line, "RCBENCH SERVOTEST-BERICHT");
    /* The limit report's mode lines for a run that never searched. */
    CHECK(strstr(servo_str_in(ui_servo_table(),
                              SERVO_STR_L_R_MODE_SEARCH_NONE),
                 "nur Suche (keine Suche gelaufen), nichts ins Servo "
                 "geschrieben") != NULL);
    CHECK(strstr(servo_str_in(ui_servo_table(),
                              SERVO_STR_L_R_MODE_PROGRAM_NONE),
                 "(keine Suche gelaufen)") != NULL);
    CHECK(strstr(servo_str_in(ui_servo_table(),
                              SERVO_STR_L_R_MODE_PULSES_NONE),
                 "(keine Suche gelaufen)") != NULL);
    CHECK(strstr(servo_str_in(ui_servo_table(),
                              SERVO_STR_L_R_MODE_PULSES_SET_NONE),
                 "(keine Suche gelaufen); PULSE LOWER und PULSE UPPER "
                 "zuerst auf 1000 und 2000us gesetzt") != NULL);
    t.cfg.text = NULL;
    CHECK(servo_report_line(&t, 0, line, sizeof(line)));
    CHECK_STR_EQ(line, "RCBENCH SERVO TEST REPORT");
    CHECK_STR_EQ(servo_str_in(ui_servo_table(), SERVO_STR_COUNT), "");
    /* A line is SERVO_TEST_LINE_MAX bytes with its numbers in: each
     * template leaves 40 for them. */
    for (int i = 0; i < SERVO_STR_COUNT; ++i) {
        const size_t n = strlen(servo_str_in(ui_servo_table(),
                                             (servo_str_t)i));
        if (n + 40u >= SERVO_TEST_LINE_MAX) {
            T_FAIL("servo string %d is %zu bytes", i, n);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* How many cells @p s takes, as the 8px face draws it. */
static int cells_of(const char *s)
{
    int n = 0;
    for (uint32_t c = gfx_utf8_next(&s); c != 0u; c = gfx_utf8_next(&s)) {
        ++n;
    }
    return n;
}

/* A run's reason is a line of the SERVO screen's result box, 250px for
 * 31 cells, and the two lines that say Stall threshold cannot be reached go
 * across the settings card under START TEST, 468px for 58 cells with
 * their numbers in: in every language. */
/* The servo test's stall limit has one name: the OPTIONS row's label,
 * `Stall threshold` and `Blockierschwelle`.  The abort reason, the report's
 * line and the two notes of the AUTOMATIC TEST card carry it, in every
 * language, and none says STALL AT or BLOCKIERT AB. */
TEST_CASE(the_stall_limit_has_the_rows_name_in_every_text)
{
    static const servo_str_t k_txt[] = {
        SERVO_STR_AB_STALL, SERVO_STR_R_LIM_STALL,
        SERVO_STR_R_LIM_STALL_LIMIT, SERVO_STR_R_LIM_STALL_RANGE,
    };
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        const ui_language_t *t = ui_text_table((ui_lang_t)l);
        const char *const *table = (t != NULL) ? t->servo : NULL;
        ui_text_set_language((ui_lang_t)l);
        const char *row = ui_setting_label(SET_SERVO_STALL_A);
        CHECK(row != NULL && row[0] != '\0');
        for (size_t k = 0; k < sizeof(k_txt) / sizeof(k_txt[0]); ++k) {
            const char *s = servo_str_in(table, k_txt[k]);
            if (strstr(s, row) == NULL || strstr(s, "STALL AT") != NULL
                || strstr(s, "BLOCKIERT AB") != NULL) {
                T_FAIL("language %d: \"%s\" does not name the row \"%s\"",
                       l, s, row);
            }
        }
    }
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_setting_label(SET_SERVO_STALL_A), "Blockierschwelle");
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(ui_setting_label(SET_SERVO_STALL_A), "Stall threshold");
}

TEST_CASE(a_runs_reasons_fit_where_the_screen_draws_them)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        const ui_language_t *t = ui_text_table((ui_lang_t)l);
        const char *const *table = (t != NULL) ? t->servo : NULL;
        for (int why = SERVO_TEST_AB_NONE + 1; why < SERVO_TEST_AB_COUNT;
             ++why) {
            const char *s = servo_str_in(
                table, servo_test_abort_str((servo_test_abort_t)why));
            if (s[0] == '\0' || cells_of(s) > 31) {
                T_FAIL("language %d: reason %d \"%s\" is %d cells", l, why,
                       s, cells_of(s));
            }
        }
        char line[SERVO_TEST_LINE_MAX];
        snprintf(line, sizeof(line),
                 servo_str_in(table, SERVO_STR_R_LIM_STALL_LIMIT), 5.0, 10.0);
        CHECK(cells_of(line) <= 58);
        snprintf(line, sizeof(line),
                 servo_str_in(table, SERVO_STR_R_LIM_STALL_RANGE), 5.0,
                 32.76);
        CHECK(cells_of(line) <= 58);
    }
    /* Every reason of a limit run, in every language: SERVO_STR_L_WHY_HARD
     * to SERVO_STR_L_WHY_RANGE are the run's. */
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        const ui_language_t *t = ui_text_table((ui_lang_t)l);
        const char *const *table = (t != NULL) ? t->servo : NULL;
        for (int why = SERVO_STR_L_WHY_HARD; why <= SERVO_STR_L_WHY_RANGE;
             ++why) {
            const char *s = servo_str_in(table, (servo_str_t)why);
            if (s[0] == '\0' || cells_of(s) > 31) {
                T_FAIL("language %d: limit run reason %d \"%s\" is %d cells",
                       l, why, s, cells_of(s));
            }
        }
    }
    CHECK_STR_EQ(servo_test_abort_name(SERVO_TEST_AB_CC),
                 "constant current for 1s");
    CHECK_STR_EQ(servo_test_abort_name(SERVO_TEST_AB_INA_METER),
                 "INA3221 no longer the meter");
}

/* The report's labelled lines start their values in one column. */
TEST_CASE(the_report_labels_line_up)
{
    static const servo_str_t k_labelled[] = {
        SERVO_STR_R_RESULT, SERVO_STR_R_RESULT_WHY, SERVO_STR_R_RESULT_UNSEEN,
        SERVO_STR_R_RESULT_BO_UNSEEN,
        SERVO_STR_R_DEVICE,
        SERVO_STR_R_FIRMWARE, SERVO_STR_R_LOG, SERVO_STR_R_SUPPLY,
        SERVO_STR_R_READINGS, SERVO_STR_R_READINGS_FEW, SERVO_STR_R_SKIPPED,
        SERVO_STR_R_RESOLUTION, SERVO_STR_R_RESOLUTION_UNKNOWN,
        SERVO_STR_R_LAG, SERVO_STR_R_REPEATS, SERVO_STR_R_UPPER_BOUND,
        SERVO_STR_R_DURATION, SERVO_STR_R_ROWS, SERVO_STR_R_TYPE,
        SERVO_STR_R_RATE, SERVO_STR_R_DANGER, SERVO_STR_R_HV,
        SERVO_STR_R_ENDS, SERVO_STR_R_BROWNOUT,
        SERVO_STR_R_BROWNOUT_NOT_RUN, SERVO_STR_R_I_LIMIT,
        SERVO_STR_R_TIMING, SERVO_STR_R_LEN_MOVES, SERVO_STR_R_LEN_TIME,
        SERVO_STR_R_LIMITS,
    };
    static const servo_str_t k_limits[] = {
        SERVO_STR_R_LIM_IDLE, SERVO_STR_R_LIM_HOLD, SERVO_STR_R_LIM_TRAVEL,
        SERVO_STR_R_LIM_TRAVEL_OFF, SERVO_STR_R_LIM_TRAVEL_BOUND,
        SERVO_STR_R_LIM_TRAVEL_NONE,
        SERVO_STR_R_LIM_STALL,
        SERVO_STR_R_LIM_LATE, SERVO_STR_R_LIM_UNSEEN,
        SERVO_STR_R_LIM_BO_SEEN, SERVO_STR_R_LIM_BO_UNSEEN,
    };
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        const ui_language_t *t = ui_text_table((ui_lang_t)l);
        const char *const *tbl = (t != NULL) ? t->servo : NULL;
        /* The value starts after the colon and its padding. */
        int column = -1;
        for (size_t k = 0; k < sizeof(k_labelled) / sizeof(k_labelled[0]);
             ++k) {
            const char *s = servo_str_in(tbl, k_labelled[k]);
            const char *colon = strchr(s, ':');
            CHECK(colon != NULL);
            if (colon == NULL) {
                continue;
            }
            const char *v = colon + 1;
            while (*v == ' ') {
                ++v;
            }
            char label[64];
            snprintf(label, sizeof(label), "%.*s", (int)(v - s), s);
            const int at = gfx_text_cells(label);
            if (column < 0) {
                column = at;
            } else if (at != column) {
                T_FAIL("language %d: \"%s\" starts its value at %d, the "
                       "others at %d", l, s, at, column);
            }
        }
        /* STEPS carries its values with a space of their own in front. */
        CHECK_EQ(gfx_text_cells(servo_str_in(tbl, SERVO_STR_R_STEPS)) + 1,
                 column);
        /* The limit lines after a label padded with spaces: the column
         * from the first, whose label is the shortest, and every line with
         * a space before it and its value at it. */
        const char *first = servo_str_in(tbl, k_limits[0]);
        const char *gap = strstr(first, "  ");
        CHECK(gap != NULL);
        if (gap == NULL) {
            continue;
        }
        while (*gap == ' ') {
            ++gap;
        }
        char label[64];
        snprintf(label, sizeof(label), "%.*s", (int)(gap - first), first);
        const int lim = gfx_text_cells(label);
        for (size_t k = 0; k < sizeof(k_limits) / sizeof(k_limits[0]); ++k) {
            const char *s = servo_str_in(tbl, k_limits[k]);
            const size_t at = gfx_text_prefix(s, lim);
            if (at == 0u || s[at - 1] != ' ' || s[at] == ' ' || s[at] == '\0') {
                T_FAIL("language %d: \"%s\" does not start at %d", l, s,
                       lim);
            }
        }
    }
}

/** @brief Each refusal of the stick engine, its words for the console and its
 *         text on the screen. */
static const struct {
    esc_stick_why_t why;    /**< the refusal */
    const char     *words;  /**< esc_stick_why_text() */
    ui_text_id_t    text;   /**< what ESC STICK shows */
} k_refusals[] = {
    { ESC_STICK_WHY_NO_PROFILE, "no profile",
      TX_ESC_WHY_NO_PROFILE },
    { ESC_STICK_WHY_PERSON, "needs a person at the ESC",
      TX_ESC_WHY_PERSON },
    { ESC_STICK_WHY_NO_PROCEDURE, "no usable procedure",
      TX_ESC_WHY_NO_PROCEDURE },
    { ESC_STICK_WHY_AFTER_POWER, "entered after power-on",
      TX_ESC_WHY_AFTER_POWER },
    { ESC_STICK_WHY_MELODY, "melody menu",
      TX_ESC_WHY_MELODY },
    { ESC_STICK_WHY_YES_NO, "yes/no menu",
      TX_ESC_WHY_YES_NO },
    { ESC_STICK_WHY_POSITION, "stick-position menu",
      TX_ESC_WHY_POSITION },
    { ESC_STICK_WHY_OWN_KIND, "menu of its own kind",
      TX_ESC_WHY_OWN_KIND },
    { ESC_STICK_WHY_PITCH, "tones told apart by pitch",
      TX_ESC_WHY_PITCH },
    { ESC_STICK_WHY_NO_ITEMS, "no items",
      TX_ESC_WHY_NO_ITEMS },
    { ESC_STICK_WHY_NO_SELECT, "no select move",
      TX_ESC_WHY_NO_SELECT },
    { ESC_STICK_WHY_REST_ENTRY, "rest move, no entry time",
      TX_ESC_WHY_REST_ENTRY },
    { ESC_STICK_WHY_STORE_TWO, "store move, two stages",
      TX_ESC_WHY_STORE_TWO },
    { ESC_STICK_WHY_TWO_MOVES, "two moves, no value tones",
      TX_ESC_WHY_TWO_MOVES },
    { ESC_STICK_WHY_SELECT_REST, "select move is the rest",
      TX_ESC_WHY_SELECT_REST },
    { ESC_STICK_WHY_VALUE_SELECT, "value move = select move",
      TX_ESC_WHY_VALUE_SELECT },
    { ESC_STICK_WHY_ONE_MOVE, "item and value, one move",
      TX_ESC_WHY_ONE_MOVE },
    { ESC_STICK_WHY_MANY_ONE, "many changes, one stage",
      TX_ESC_WHY_MANY_ONE },
    { ESC_STICK_WHY_COUNTED_ONE, "items counted, one stage",
      TX_ESC_WHY_COUNTED_ONE },
    { ESC_STICK_WHY_REPEAT, "values repeat across items",
      TX_ESC_WHY_REPEAT },
    { ESC_STICK_WHY_STORE_SELECT, "store move = select move",
      TX_ESC_WHY_STORE_SELECT },
    { ESC_STICK_WHY_NO_TIMING, "no timing",
      TX_ESC_WHY_NO_TIMING },
    { ESC_STICK_WHY_NOTHING, "nothing to change",
      TX_ESC_WHY_NOTHING },
    { ESC_STICK_WHY_TOO_MANY, "too many changes",
      TX_ESC_WHY_TOO_MANY },
    { ESC_STICK_WHY_NO_ITEM, "no such item",
      TX_ESC_WHY_NO_ITEM },
    { ESC_STICK_WHY_ACTIONS, "reset and exit are actions, not settings",
      TX_ESC_WHY_ACTIONS },
    { ESC_STICK_WHY_NO_VALUE, "no such value",
      TX_ESC_WHY_NO_VALUE },
    { ESC_STICK_WHY_ZERO, "value 0 is not sounded",
      TX_ESC_WHY_ZERO },
    { ESC_STICK_WHY_ONE_PER_ITEM, "one change per item",
      TX_ESC_WHY_ONE_PER_ITEM },
    { ESC_STICK_WHY_BEEP_GAP, "BEEP MIN and GAP MIN above 0",
      TX_ESC_WHY_BEEP_GAP },
    { ESC_STICK_WHY_LONG, "LONG above BEEP MIN",
      TX_ESC_WHY_LONG },
    { ESC_STICK_WHY_LONG_MAX, "LONG MAX above LONG",
      TX_ESC_WHY_LONG_MAX },
    { ESC_STICK_WHY_GROUP_GAP, "GROUP GAP above GAP MIN",
      TX_ESC_WHY_GROUP_GAP },
    { ESC_STICK_WHY_THRESHOLD, "THRESHOLD above HYSTERESIS",
      TX_ESC_WHY_THRESHOLD },
    { ESC_STICK_WHY_ENTRY, "ENTRY above 500 ms",
      TX_ESC_WHY_ENTRY },
    { ESC_STICK_WHY_SELECT_WINDOW, "GROUP GAP misses the select window",
      TX_ESC_WHY_SELECT_WINDOW },
    { ESC_STICK_WHY_VALUE_WINDOW, "GROUP GAP misses the value window",
      TX_ESC_WHY_VALUE_WINDOW },
    { ESC_STICK_WHY_NO_RUN, "no run",
      TX_ESC_WHY_NO_RUN },
    { ESC_STICK_WHY_ONE_VALUE, "one value: nothing to choose",
      TX_ESC_WHY_ONE_VALUE },
    { ESC_STICK_WHY_HAND, "manual step",
      TX_ESC_WHY_HAND },
    { ESC_STICK_WHY_ENTRY_POS, "changes need different power-up positions",
      TX_ESC_WHY_ENTRY_POS },
    { ESC_STICK_WHY_ENTRY_TIME, "changes need different entry times",
      TX_ESC_WHY_ENTRY_TIME },
    { ESC_STICK_WHY_AFTER_TWO, "moves after the value, two stages",
      TX_ESC_WHY_AFTER_TWO },
    { ESC_STICK_WHY_AFTER_NONE, "a move after the value makes no move",
      TX_ESC_WHY_AFTER_NONE },
    { ESC_STICK_WHY_MENU_REST, "menu start, rest elsewhere",
      TX_ESC_WHY_MENU_REST },
    { ESC_STICK_WHY_NO_SOURCE, "no beep source",
      TX_ESC_WHY_NO_SOURCE },
};

/* Each refusal of the stick engine has its words for the console, and on
 * the screen a text of its own in English and in German. */
TEST_CASE(every_stick_refusal_is_translated)
{
    const char *shown[UI_LANG_COUNT][64];
    int n = 0;
    for (; n < 64; ++n) {
        const esc_stick_why_t why = (esc_stick_why_t)n;
        const char *words = esc_stick_why_text(why);
        if (strcmp(words, "?") == 0) {
            break;                              /* past the last refusal */
        }
        CHECK((words[0] == '\0') == (why == ESC_STICK_WHY_NONE));
        for (int l = 0; l < UI_LANG_COUNT; ++l) {
            ui_text_set_language((ui_lang_t)l);
            shown[l][n] = esc_stick_panel_why_text(why);
            for (int k = 0; k < n; ++k) {
                if (strcmp(shown[l][k], shown[l][n]) == 0) {
                    T_FAIL("\"%s\" stands for two refusals", shown[l][n]);
                }
            }
        }
        if (strcmp(shown[UI_LANG_EN][n], shown[UI_LANG_DE][n]) == 0) {
            T_FAIL("\"%s\" has no German", words);
        }
    }
    /* Each its own words and its own text, not another's. */
    const int listed = (int)(sizeof(k_refusals) / sizeof(k_refusals[0]));
    CHECK_EQ(n, listed + 1);                    /* and ESC_STICK_WHY_NONE */
    for (int i = 0; i < listed; ++i) {
        const esc_stick_why_t why = k_refusals[i].why;
        CHECK_EQ(why, i + 1);
        CHECK_STR_EQ(esc_stick_why_text(why), k_refusals[i].words);
        for (int l = 0; l < UI_LANG_COUNT; ++l) {
            ui_text_set_language((ui_lang_t)l);
            CHECK_STR_EQ(esc_stick_panel_why_text(why),
                         ui_tr_in((ui_lang_t)l, k_refusals[i].text));
        }
    }
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(esc_stick_panel_why_text(ESC_STICK_WHY_NONE), "abgelehnt");
    CHECK_STR_EQ(esc_stick_panel_why_text(ESC_STICK_WHY_NO_SOURCE),
                 "keine Pieptonquelle");
    CHECK_STR_EQ(esc_stick_panel_why_text((esc_stick_why_t)n), "abgelehnt");
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(esc_stick_panel_why_text(ESC_STICK_WHY_NO_SOURCE),
                 "no beep source");
}

/* The bus-fault verdicts, as the screen heads them. */
TEST_CASE(every_bus_verdict_has_a_heading)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        ui_text_set_language((ui_lang_t)l);
        for (int v = CAN_SELFTEST_RUNNING; v <= CAN_SELFTEST_DROPPED; ++v) {
            CHECK(busfault_verdict_text((can_selftest_verdict_t)v)[0]
                  != '\0');
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The row of the programmer for servos by Hitec names the maker and a
 * noun, never the maker alone, in every language. */
TEST_CASE(a_makers_row_names_the_product)
{
    for (int l = 0; l < UI_LANG_COUNT; ++l) {
        const char *s = ui_tr_in((ui_lang_t)l, TX_PL_HITEC);
        CHECK(strncmp(s, "Hitec", 5) == 0);
        CHECK(s[5] == ' ' || s[5] == '-');
        CHECK(strlen(s) > 6u);
        CHECK(strlen(s) <= 53u);
    }
}

/*
 * The refused-frames label: hidden at 0 and with the link down, shown above
 * 0 in the language in force, the whole 32-bit count included.
 */
TEST_CASE(the_refused_frames_label_shows_only_a_count_above_zero)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    char out[48] = "x";
    ui_text_set_language(UI_LANG_EN);

    CHECK(!ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "");

    st.link_refused = 1u;
    CHECK(ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "Rejected link frames: 1");
    st.link_refused = 0xFFFFFFFFu;
    CHECK(ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "Rejected link frames: 4294967295");

    ui_text_set_language(UI_LANG_DE);
    st.link_refused = 37u;
    CHECK(ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "Abgelehnte Verbindungsframes: 37");
    st.link_refused = 0xFFFFFFFFu;
    CHECK(ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "Abgelehnte Verbindungsframes: 4294967295");
    st.link_refused = 0u;
    CHECK(!ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "");
    ui_text_set_language(UI_LANG_EN);

    /* A count from before the link went down is not shown. */
    st.link_refused = 5u;
    st.link_up = false;
    CHECK(!ui_link_refused_label(&st, out, sizeof(out)));
    CHECK_STR_EQ(out, "");

    st.link_up = true;
    CHECK(!ui_link_refused_label(NULL, out, sizeof(out)));
    CHECK(!ui_link_refused_label(&st, NULL, sizeof(out)));
    CHECK(!ui_link_refused_label(&st, out, 0u));
}

/*
 * The card slot's words (ui_card_text.h): at every place, no card, a card
 * not formatted as FAT32 or exFAT and an unreadable card are three
 * different texts in each language; a mounted slot, and a state or place
 * out of range, take the no-card text.  The no-FAT texts name FAT32 and
 * exFAT in every language, and the no-card texts are the ones each place
 * said before.
 */
TEST_CASE(the_card_slot_has_three_words_at_every_place)
{
    static const ui_text_id_t k_none[UI_CARD_AT_COUNT] = {
        TX_LOG_NO_CARD, TX_SPLASH_NO_CARD, TX_ALERT_NO_CARD_RUN,
        TX_ALERT_CARD_SERVO, TX_KP_WRITE_NO_CARD, TX_KP_NO_FILE_1,
        TX_KP_NO_BACKUP_FILE, TX_KP_M_CARD_NONE,
    };
    for (int at = 0; at < (int)UI_CARD_AT_COUNT; ++at) {
        const ui_card_at_t w = (ui_card_at_t)at;
        const ui_text_id_t none = ui_card_text_id(CARD_STATE_NONE, w);
        const ui_text_id_t fat = ui_card_text_id(CARD_STATE_NO_FAT, w);
        const ui_text_id_t bad = ui_card_text_id(CARD_STATE_UNREADABLE, w);
        CHECK_EQ(none, k_none[at]);
        CHECK_EQ(ui_card_text_id(CARD_STATE_MOUNTED, w), none);
        CHECK_EQ(ui_card_text_id((card_state_t)99, w), none);
        CHECK(none != fat && fat != bad && none != bad);
        for (int l = UI_LANG_EN; l <= UI_LANG_DE; ++l) {
            const char *n = ui_tr_in((ui_lang_t)l, none);
            const char *f = ui_tr_in((ui_lang_t)l, fat);
            const char *b = ui_tr_in((ui_lang_t)l, bad);
            CHECK(strcmp(n, f) != 0 && strcmp(f, b) != 0
                  && strcmp(n, b) != 0);
            CHECK(strstr(f, "FAT32") != NULL);
            CHECK(strstr(f, "exFAT") != NULL);
            CHECK(strchr(f, '%') == NULL && strchr(b, '%') == NULL);
        }
    }
    CHECK_EQ(ui_card_text_id(CARD_STATE_NO_FAT, UI_CARD_AT_COUNT),
             TX_LOG_NO_CARD);
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(ui_card_text(CARD_STATE_NO_FAT, UI_CARD_AT_SPLASH),
                 "nicht FAT32/exFAT");
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(ui_card_text(CARD_STATE_UNREADABLE, UI_CARD_AT_SPLASH),
                 "unreadable");
}

/* A unit symbol joins its number, a word keeps its space, and no unit
 * takes none: at the empty unit, a word, a symbol, a compound and the
 * two bytes of the ohm sign. */
TEST_CASE(a_number_joins_a_unit_symbol_and_spaces_a_word)
{
    static const char *const k_symbol[] = {
        "V", "mV", "A", "mA", "W", "Hz", "kHz", "ms", "us", "s", "%", "deg",
        "\xC2\xB0", "m\xCE\xA9", "\xCE\xA9", "mAh", "rpm", "rpm/V", "%/s",
        "kbit/s", "min", "S",
    };
    for (size_t i = 0; i < sizeof(k_symbol) / sizeof(k_symbol[0]); ++i) {
        if (!ui_unit_is_symbol(k_symbol[i])
            || strcmp(ui_unit_gap(k_symbol[i]), "") != 0) {
            T_FAIL("\"%s\" is no symbol", k_symbol[i]);
        }
    }
    static const char *const k_word[] = {
        "GPIO", "SV", "Volt", "v", "ms/", "/s", "/", "rpm/Volt", "m\xCE",
        "\xCE\xA9x", "V ", " V", "cells",
    };
    for (size_t i = 0; i < sizeof(k_word) / sizeof(k_word[0]); ++i) {
        if (ui_unit_is_symbol(k_word[i])
            || strcmp(ui_unit_gap(k_word[i]), " ") != 0) {
            T_FAIL("\"%s\" is a symbol", k_word[i]);
        }
    }
    CHECK(!ui_unit_is_symbol(""));
    CHECK(!ui_unit_is_symbol(NULL));
    CHECK_STR_EQ(ui_unit_gap(""), "");
    CHECK_STR_EQ(ui_unit_gap(NULL), "");
}

/** @brief One entry of a text table: its macro, its ID and its columns. */
typedef struct {
    const char *table;   /**< the macro: "UI_TEXT", "UI_OPTION", ...      */
    const char *id;      /**< the entry's ID; "" for an option            */
    const char *en;      /**< the English                                  */
    const char *de;      /**< the German; NULL shows the English           */
} text_entry_t;

/** @brief Every entry of every table of ui_text.def, read here from the
 *  file itself: the screens', the settings' labels, help lines,
 *  categories and options, the servo test's, the Wi-Fi page's and the
 *  Dial's. */
static const text_entry_t k_entries[] = {
#define UI_TEXT(id, cells, en, de) { "UI_TEXT", #id, (en), (de) },
#define UI_SETTING_LABEL(id, en, de) { "UI_SETTING_LABEL", #id, (en), (de) },
#define UI_SETTING_HELP(id, en, de) { "UI_SETTING_HELP", #id, (en), (de) },
#define UI_SETTING_CATEGORY(id, en, de) \
    { "UI_SETTING_CATEGORY", #id, (en), (de) },
#define UI_OPTION(en, de) { "UI_OPTION", "", (en), (de) },
#define UI_SERVO_TEXT(id, en, de) { "UI_SERVO_TEXT", #id, (en), (de) },
#define UI_WEB_TEXT(id, en, de) { "UI_WEB_TEXT", #id, (en), (de) },
#define UI_DIAL_TEXT(id, en, de) { "UI_DIAL_TEXT", #id, (en), (de) },
#include "ui_text.def"
};

/**
 * @brief Where @p s names a pin the old way: "GP" directly followed by a
 *        digit or by a conversion ("GP13", "GP%u", "GP%d").  "GPIO 13",
 *        "GPIO %u" and "GPS" are not.
 * @param s  the string, or NULL
 * @return the "GP" found, or NULL
 */
static const char *old_pin_name(const char *s)
{
    for (const char *p = s; p != NULL && (p = strstr(p, "GP")) != NULL;
         ++p) {
        if ((p[2] >= '0' && p[2] <= '9') || p[2] == '%') {
            return p;
        }
    }
    return NULL;
}

/** @brief The entries allowed to write a pin as "GPn", by ID, each with
 *  its reason.  None: every entry names a pin "GPIO n". */
static const struct {
    const char *id;
    const char *why;
} k_old_pin_allowed[] = {
    { NULL, NULL },
};

/**
 * @brief Whether entry @p id is listed in k_old_pin_allowed with a reason.
 * @param id  the entry's ID
 * @return true for a listed entry whose reason is written
 */
static bool old_pin_allowed(const char *id)
{
    for (size_t k = 0; k_old_pin_allowed[k].id != NULL; ++k) {
        if (strcmp(k_old_pin_allowed[k].id, id) == 0) {
            return k_old_pin_allowed[k].why != NULL
                   && k_old_pin_allowed[k].why[0] != '\0';
        }
    }
    return false;
}

/* Every entry of every text table, English and German, names a pin as
 * ui_pin_name() does, "GPIO 13", and a conversion as "GPIO %u": no "GP"
 * directly followed by a digit or a conversion.  The walk reads ui_text.def
 * itself, so a new table entry is held as soon as it is written. */
TEST_CASE(every_text_names_a_pin_gpio_and_its_number)
{
    CHECK(old_pin_name("GP13") != NULL);
    CHECK(old_pin_name("PIN GP%u") != NULL);
    CHECK(old_pin_name("TX GP%d RX GP%d") != NULL);
    CHECK(old_pin_name("SLICE OF GPIO 4, GP0") != NULL);
    CHECK(old_pin_name("GPIO 13") == NULL);
    CHECK(old_pin_name("GPIO %u: SAME PWM CHANNEL AS GPIO %u") == NULL);
    CHECK(old_pin_name("GPS_ GP") == NULL);
    CHECK(old_pin_name(NULL) == NULL);
    const size_t n = sizeof(k_entries) / sizeof(k_entries[0]);
    CHECK(n > (size_t)TX_COUNT);
    for (size_t i = 0; i < n; ++i) {
        const text_entry_t *e = &k_entries[i];
        if (old_pin_allowed(e->id)) {
            continue;
        }
        if (old_pin_name(e->en) != NULL) {
            T_FAIL("%s(%s) English names a pin GPn: \"%s\"", e->table,
                   e->id, e->en);
        }
        if (old_pin_name(e->de) != NULL) {
            T_FAIL("%s(%s) German names a pin GPn: \"%s\"", e->table,
                   e->id, e->de);
        }
    }
}

/* A pin word leads its number ("GPIO 4"); no other unit does, and no unit
 * that is not the exact word. */
TEST_CASE(only_the_pin_word_leads_its_number)
{
    CHECK(ui_unit_is_prefix("GPIO"));
    CHECK(!ui_unit_is_prefix("gpio"));
    CHECK(!ui_unit_is_prefix("GPIO "));
    CHECK(!ui_unit_is_prefix("GPIOs"));
    CHECK(!ui_unit_is_prefix("V"));
    CHECK(!ui_unit_is_prefix("cells"));
    CHECK(!ui_unit_is_prefix(""));
    CHECK(!ui_unit_is_prefix(NULL));
}

/* A reserved pin's holder: its kind's text, in German where German differs;
 * a named signal and the CAN lines by their name as it is; no name as the
 * empty text. */
TEST_CASE(a_pin_holder_is_named_in_the_language_showing)
{
    static const struct {
        outbind_holder_t holder;
        const char *held_by, *en, *de;
    } k[] = {
        { OUTBIND_HOLD_NONE,      NULL,        "",          "" },
        { OUTBIND_HOLD_NAMED,     "RX IN3",    "RX IN3",    "RX IN3" },
        { OUTBIND_HOLD_NAMED,     "in use",    "in use",    "in use" },
        { OUTBIND_HOLD_NAMED,     NULL,        "",          "" },
        { OUTBIND_HOLD_HEARTBEAT, "heartbeat", "HEARTBEAT", "HEARTBEAT" },
        { OUTBIND_HOLD_CAN,       "CAN INT",   "CAN INT",   "CAN INT" },
        { OUTBIND_HOLD_CAN,       "CAN",       "CAN",       "CAN" },
        { OUTBIND_HOLD_FLASH,     "flash",     "FLASH",     "FLASH" },
        { OUTBIND_HOLD_DEBUG,     "debug",     "DEBUG",     "DEBUG" },
        { OUTBIND_HOLD_SENSOR,    "sensor",    "SENSOR",    "SENSOR" },
        { OUTBIND_HOLD_IN_USE,    "in use",    "IN USE",    "BELEGT" },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const outbind_pin_t pin = { 3u, 5u, k[i].holder != OUTBIND_HOLD_NONE,
                                    (uint8_t)k[i].holder, k[i].held_by };
        ui_text_set_language(UI_LANG_EN);
        CHECK_STR_EQ(outputs_holder_name(&pin), k[i].en);
        ui_text_set_language(UI_LANG_DE);
        CHECK_STR_EQ(outputs_holder_name(&pin), k[i].de);
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_format_check_sees_what_is_read);
    RUN(german_has_every_string);
    RUN(every_translation_converts_what_the_english_does);
    RUN(every_string_fits_its_declared_field);
    RUN(every_drawn_string_has_its_glyphs);
    RUN(every_string_writes_the_ohm_as_its_sign);
    RUN(every_servo_word_has_its_english);
    RUN(alerts_and_details_fit_their_buffers);
    RUN(translated_settings_fit_where_they_are_drawn);
    RUN(a_missing_entry_shows_the_english);
    RUN(the_language_follows_the_setting);
    RUN(a_padded_label_is_as_wide_as_the_longest);
    RUN(the_report_is_translated_and_the_csv_is_not);
    RUN(a_runs_reasons_fit_where_the_screen_draws_them);
    RUN(the_stall_limit_has_the_rows_name_in_every_text);
    RUN(the_report_labels_line_up);
    RUN(every_stick_refusal_is_translated);
    RUN(every_bus_verdict_has_a_heading);
    RUN(a_makers_row_names_the_product);
    RUN(the_refused_frames_label_shows_only_a_count_above_zero);
    RUN(the_card_slot_has_three_words_at_every_place);
    RUN(a_number_joins_a_unit_symbol_and_spaces_a_word);
    RUN(every_text_names_a_pin_gpio_and_its_number);
    RUN(only_the_pin_word_leads_its_number);
    RUN(a_pin_holder_is_named_in_the_language_showing);
    return test_summary("text");
}
