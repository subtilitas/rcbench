/**
 * @file
 * @brief The display node's strip inputs and LIGHT chip
 *         (firmware/node/main/board/node_light.c).
 *
 * The failures this is about: a stored LIGHT value read as the wrong mode,
 * the strip's power taken from an old window or its peak from no run, a
 * sensor without a reading taken as the hottest, TEMPERATURE lit without a
 * sensor, the chip's text unreadable on its face, and a chip text wider
 * than the chip.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "node_light.h"
#include "node_store.h"

static ng_t g;

/**
 * @brief A graph model with one newest window of @p w W and, with
 *        @p peak_w above 0, a run with that peak.
 */
static void model(int16_t w, int32_t peak_w)
{
    ng_init(&g);
    g.ring[0].p = 1;
    g.ring[1].p = w;
    g.head = 2;
    g.count = 2;
    g.run = peak_w > 0;
    g.p_peak = peak_w;
}

/** @brief The contrast of the chip's text on its face. */
static int chip_contrast(const ngv_chip_t *ch)
{
    const uint8_t face[3] = { (uint8_t)((ch->face >> 11) << 3),
                              (uint8_t)(((ch->face >> 5) & 0x3Fu) << 2),
                              (uint8_t)((ch->face & 0x1Fu) << 3) };
    const uint8_t ink[3] = { (uint8_t)((ch->ink >> 11) << 3),
                             (uint8_t)(((ch->ink >> 5) & 0x3Fu) << 2),
                             (uint8_t)((ch->ink & 0x1Fu) << 3) };
    return nl_contrast_x100(face, ink);
}

TEST_CASE(light_values_map_onto_the_modes_and_others_read_off)
{
    CHECK_EQ(nl_mode(NST_LIGHT_OFF), LS_MODE_OFF);
    CHECK_EQ(nl_mode(NST_LIGHT_POWER), LS_MODE_POWER);
    CHECK_EQ(nl_mode(NST_LIGHT_TEMP), LS_MODE_TEMP);
    CHECK_EQ(nl_mode(NST_LIGHT_N), LS_MODE_OFF);
    CHECK_EQ(nl_mode(0xFFu), LS_MODE_OFF);
    CHECK_STR_EQ(nl_mode_name(LS_MODE_OFF), "OFF");
    CHECK_STR_EQ(nl_mode_name(LS_MODE_POWER), "POWER");
    CHECK_STR_EQ(nl_mode_name(LS_MODE_TEMP), "TEMPERATURE");
    CHECK_STR_EQ(nl_mode_name((ls_mode_t)7), "?");
    CHECK_STR_EQ(nl_cap_name(LS_CAP_PASS), "PASS");
    CHECK_STR_EQ(nl_cap_name(LS_CAP_SCALED), "SCALED");
    CHECK_STR_EQ(nl_cap_name(LS_CAP_OFF), "OFF");
    CHECK_STR_EQ(nl_cap_name(LS_CAP_REFUSED), "REFUSED");
    CHECK_STR_EQ(nl_cap_name((ls_cap_t)9), "?");
}

TEST_CASE(power_takes_the_newest_window_and_the_runs_peak)
{
    ls_input_t in;
    model(3000, 6000);
    nl_input(&g, NULL, 0, &in);
    CHECK_EQ(in.power_mw, 3000000);
    CHECK_EQ(in.peak_mw, 6000000);
    CHECK(!in.temp_ok);
    CHECK_EQ(ls_share(LS_MODE_POWER, &in), 128);    /* 3000 / 6000 x 255 */
    /* The ring wraps: the newest is the one before head. */
    g.head = 0;
    g.count = NG_RING;
    g.ring[NG_RING - 1].p = 6000;
    nl_input(&g, NULL, 0, &in);
    CHECK_EQ(in.power_mw, 6000000);
    CHECK_EQ(ls_share(LS_MODE_POWER, &in), 255);
}

TEST_CASE(power_without_a_run_or_a_window_is_share_0)
{
    ls_input_t in;
    model(3000, 0);
    nl_input(&g, NULL, 0, &in);
    CHECK_EQ(in.peak_mw, 0);
    CHECK_EQ(ls_share(LS_MODE_POWER, &in), 0);
    ng_init(&g);
    nl_input(&g, NULL, 0, &in);
    CHECK_EQ(in.power_mw, 0);
    CHECK_EQ(ls_share(LS_MODE_POWER, &in), 0);
    nl_input(NULL, NULL, 0, &in);
    CHECK_EQ(in.power_mw, 0);
    CHECK_EQ(in.peak_mw, 0);
    /* A gap (p 0) and a negative window at the cut: share 0. */
    model(-1000, 6000);
    nl_input(&g, NULL, 0, &in);
    CHECK_EQ(ls_share(LS_MODE_POWER, &in), 0);
    nl_input(&g, NULL, 0, NULL);   /* no crash */
}

TEST_CASE(temperature_takes_the_hottest_tile_with_a_reading)
{
    ngv_temp_t t[NGV_TILES];
    memset(t, 0, sizeof t);
    t[0] = (ngv_temp_t){ true, 30000 };
    t[3] = (ngv_temp_t){ true, 47000 };
    t[5] = (ngv_temp_t){ false, 99000 };   /* lost: its old value is no reading */
    ls_input_t in;
    nl_input(NULL, t, NGV_TILES, &in);
    CHECK(in.temp_ok);
    CHECK_EQ(in.temp_x16, 47 * 16);
    CHECK_EQ(ls_share(LS_MODE_TEMP, &in), 128);    /* 23 of 46C: 127.5 */
    /* Below 0C: the hottest is the least cold, rounded half away. */
    memset(t, 0, sizeof t);
    t[1] = (ngv_temp_t){ true, -5000 };
    t[2] = (ngv_temp_t){ true, -1000 };
    nl_input(NULL, t, NGV_TILES, &in);
    CHECK_EQ(in.temp_x16, -16);
    t[2].mdeg = -1032;                     /* -16.512: -17 */
    nl_input(NULL, t, NGV_TILES, &in);
    CHECK_EQ(in.temp_x16, -17);
    t[2].mdeg = 71031;                     /* 1136.496: 1136 */
    nl_input(NULL, t, NGV_TILES, &in);
    CHECK_EQ(in.temp_x16, 1136);
    CHECK_EQ(ls_share(LS_MODE_TEMP, &in), 255);
}

TEST_CASE(temperature_without_a_sensor_is_dark)
{
    ngv_temp_t t[NGV_TILES];
    memset(t, 0, sizeof t);
    t[4].mdeg = 80000;                     /* no reading */
    ls_input_t in;
    nl_input(NULL, t, NGV_TILES, &in);
    CHECK(!in.temp_ok);
    CHECK_EQ(ls_share(LS_MODE_TEMP, &in), -1);
    ls_frame_t f;
    (void)ls_build(&f, LS_MODE_TEMP, &in);
    for (size_t i = 0; i < sizeof f.grb; ++i) {
        CHECK_EQ(f.grb[i], 0u);
    }
    nl_input(NULL, NULL, NGV_TILES, &in);
    CHECK_EQ(ls_share(LS_MODE_TEMP, &in), -1);
}

TEST_CASE(contrast_ratios_match_wcag)
{
    static const uint8_t black[3] = { 0, 0, 0 };
    static const uint8_t white[3] = { 255, 255, 255 };
    static const uint8_t grey[3] = { 119, 119, 119 };
    CHECK_EQ(nl_contrast_x100(black, white), 2100);
    CHECK_EQ(nl_contrast_x100(white, black), 2100);
    CHECK_EQ(nl_contrast_x100(grey, grey), 100);
    CHECK_EQ(nl_contrast_x100(grey, white), 448);  /* #777 on white: 4.48 */
    CHECK(!nl_ink_dark(black));
    CHECK(nl_ink_dark(white));
}

TEST_CASE(the_chip_is_grey_with_white_text_for_off)
{
    ngv_chip_t ch;
    nl_chip(NST_LIGHT_OFF, RCNODE_LANG_EN, NULL, &ch);
    CHECK(ch.show);
    CHECK_STR_EQ(ch.text, "LIGHT:OFF");
    CHECK_EQ(ch.face, GFX_RGB(NL_OFF_R, NL_OFF_G, NL_OFF_B));
    CHECK_EQ(ch.ink, GFX_RGB(NL_INK_LIGHT_R, NL_INK_LIGHT_G, NL_INK_LIGHT_B));
    CHECK(chip_contrast(&ch) >= 450);
    nl_chip(9u, RCNODE_LANG_EN, NULL, &ch);                 /* out of range: OFF */
    CHECK_STR_EQ(ch.text, "LIGHT:OFF");
    nl_chip(NST_LIGHT_OFF, RCNODE_LANG_EN, NULL, NULL);     /* no crash */
}

TEST_CASE(the_chip_text_follows_the_language)
{
    ngv_chip_t ch;
    nl_chip(NST_LIGHT_OFF, RCNODE_LANG_DE, NULL, &ch);
    CHECK_STR_EQ(ch.text, "LICHT:AUS");
    nl_chip(NST_LIGHT_POWER, RCNODE_LANG_DE, NULL, &ch);
    CHECK_STR_EQ(ch.text, "LICHT:PWR");
    nl_chip(NST_LIGHT_TEMP, RCNODE_LANG_DE, NULL, &ch);
    CHECK_STR_EQ(ch.text, "LICHT:TEMP");
    nl_chip(NST_LIGHT_TEMP, RCNODE_LANG_EN, NULL, &ch);
    CHECK_STR_EQ(ch.text, "LIGHT:TEMP");
    nl_chip(NST_LIGHT_OFF, 7u, NULL, &ch);   /* another value: English */
    CHECK_STR_EQ(ch.text, "LIGHT:OFF");
}

TEST_CASE(the_chip_takes_the_ramp_colour_before_brightness)
{
    ngv_chip_t ch;
    ls_input_t in;
    memset(&in, 0, sizeof in);
    nl_chip(NST_LIGHT_POWER, RCNODE_LANG_EN, &in, &ch);     /* share 0: teal */
    CHECK_STR_EQ(ch.text, "LIGHT:PWR");
    CHECK_EQ(ch.face, GFX_RGB(26, 217, 242));
    CHECK_EQ(ch.ink, GFX_RGB(NL_INK_DARK_R, NL_INK_DARK_G, NL_INK_DARK_B));
    in.power_mw = 6000000;
    in.peak_mw = 6000000;
    nl_chip(NST_LIGHT_POWER, RCNODE_LANG_EN, &in, &ch);     /* share 255: orange */
    CHECK_EQ(ch.face, GFX_RGB(255, 89, 20));
    CHECK_EQ(ch.ink, GFX_RGB(NL_INK_DARK_R, NL_INK_DARK_G, NL_INK_DARK_B));
    nl_chip(NST_LIGHT_TEMP, RCNODE_LANG_EN, &in, &ch);      /* no sensor: share 0's teal */
    CHECK_STR_EQ(ch.text, "LIGHT:TEMP");
    CHECK_EQ(ch.face, GFX_RGB(26, 217, 242));
    in.temp_ok = true;
    in.temp_x16 = 70 * 16;
    nl_chip(NST_LIGHT_TEMP, RCNODE_LANG_EN, &in, &ch);
    CHECK_EQ(ch.face, GFX_RGB(255, 89, 20));
}

TEST_CASE(every_chip_face_takes_the_text_colour_with_the_higher_contrast)
{
    static const uint8_t dark[3] = { NL_INK_DARK_R, NL_INK_DARK_G,
                                     NL_INK_DARK_B };
    static const uint8_t light[3] = { NL_INK_LIGHT_R, NL_INK_LIGHT_G,
                                      NL_INK_LIGHT_B };
    int lowest = 2100;
    for (int s = 0; s < 256; ++s) {
        uint8_t rgb[3];
        ls_ramp((uint8_t)s, rgb);
        const int cd = nl_contrast_x100(rgb, dark);
        const int cl = nl_contrast_x100(rgb, light);
        const int chosen = nl_ink_dark(rgb) ? cd : cl;
        CHECK_EQ(chosen, cd > cl ? cd : cl);
        lowest = chosen < lowest ? chosen : lowest;
    }
    /* WCAG AA for normal text is 4.5:1; the ramp's worst face clears it. */
    CHECK(lowest >= 450);
    const uint8_t off[3] = { NL_OFF_R, NL_OFF_G, NL_OFF_B };
    CHECK(!nl_ink_dark(off));
    CHECK(nl_contrast_x100(off, light) > nl_contrast_x100(off, dark));
}

TEST_CASE(every_chip_text_fits_the_chip)
{
    static const uint8_t lights[] = { NST_LIGHT_OFF, NST_LIGHT_POWER,
                                      NST_LIGHT_TEMP };
    for (uint8_t lang = RCNODE_LANG_EN; lang <= RCNODE_LANG_DE; ++lang) {
        for (size_t k = 0; k < sizeof lights; ++k) {
            ngv_chip_t ch;
            nl_chip(lights[k], lang, NULL, &ch);
            CHECK(gfx_text_width(&gfx_font_6x12, ch.text, 1) <= NGV_CHIP_W);
            CHECK(strlen(ch.text) < sizeof ch.text);
        }
    }
}

int main(void)
{
    RUN(light_values_map_onto_the_modes_and_others_read_off);
    RUN(power_takes_the_newest_window_and_the_runs_peak);
    RUN(power_without_a_run_or_a_window_is_share_0);
    RUN(temperature_takes_the_hottest_tile_with_a_reading);
    RUN(temperature_without_a_sensor_is_dark);
    RUN(contrast_ratios_match_wcag);
    RUN(the_chip_is_grey_with_white_text_for_off);
    RUN(the_chip_takes_the_ramp_colour_before_brightness);
    RUN(every_chip_face_takes_the_text_colour_with_the_higher_contrast);
    RUN(the_chip_text_follows_the_language);
    RUN(every_chip_text_fits_the_chip);
    return test_summary("node_light");
}
