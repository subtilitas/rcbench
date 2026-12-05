/**
 * @file node_light.c
 * @brief The strip's inputs and the LIGHT chip, without hardware
 *        (node_light.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_light.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "node_store.h"

_Static_assert(NST_LIGHT_OFF == (unsigned)LS_MODE_OFF
               && NST_LIGHT_POWER == (unsigned)LS_MODE_POWER
               && NST_LIGHT_TEMP == (unsigned)LS_MODE_TEMP,
               "the stored LIGHT values are the light modes");

ls_mode_t nl_mode(uint8_t light)
{
    switch (light) {
    case NST_LIGHT_POWER: return LS_MODE_POWER;
    case NST_LIGHT_TEMP:  return LS_MODE_TEMP;
    default:              return LS_MODE_OFF;
    }
}

/**
 * @brief m°C to 1/16C, rounded half away from zero.
 * @param mdeg m°C.
 * @return 1/16C.
 */
static int32_t x16_of(int32_t mdeg)
{
    const int64_t num = (int64_t)mdeg * 16;
    return (int32_t)(num >= 0 ? (num + 500) / 1000 : -((-num + 500) / 1000));
}

void nl_input(const ng_t *g, const ngv_temp_t *temp, int n, ls_input_t *in)
{
    if (in == NULL) {
        return;
    }
    memset(in, 0, sizeof *in);
    if (g != NULL && g->count > 0u) {
        const ng_win_t *w = &g->ring[(g->head + NG_RING - 1u) % NG_RING];
        in->power_mw = (int32_t)w->p * 1000;
    }
    const int32_t peak_w = ng_peak_w(g);
    in->peak_mw = peak_w > INT32_MAX / 1000 ? INT32_MAX : peak_w * 1000;
    int32_t hot = 0;
    for (int k = 0; temp != NULL && k < n; ++k) {
        if (temp[k].ok && (!in->temp_ok || temp[k].mdeg > hot)) {
            in->temp_ok = true;
            hot = temp[k].mdeg;
        }
    }
    in->temp_x16 = in->temp_ok ? x16_of(hot) : 0;
}

/**
 * @brief The relative luminance of an sRGB channel, linearised.
 * @param c 0 to 255.
 * @return 0 to 1.
 */
static double lin(uint8_t c)
{
    const double s = (double)c / 255.0;
    return s <= 0.04045 ? s / 12.92 : pow((s + 0.055) / 1.055, 2.4);
}

/**
 * @brief The relative luminance of a colour, WCAG 2.x.
 * @param rgb R, G, B.
 * @return 0 to 1.
 */
static double luma(const uint8_t rgb[3])
{
    return 0.2126 * lin(rgb[0]) + 0.7152 * lin(rgb[1]) + 0.0722 * lin(rgb[2]);
}

int nl_contrast_x100(const uint8_t a[3], const uint8_t b[3])
{
    const double la = luma(a);
    const double lb = luma(b);
    const double hi = la > lb ? la : lb;
    const double lo = la > lb ? lb : la;
    return (int)lround((hi + 0.05) / (lo + 0.05) * 100.0);
}

bool nl_ink_dark(const uint8_t face[3])
{
    static const uint8_t dark[3] = { NL_INK_DARK_R, NL_INK_DARK_G,
                                     NL_INK_DARK_B };
    static const uint8_t light[3] = { NL_INK_LIGHT_R, NL_INK_LIGHT_G,
                                      NL_INK_LIGHT_B };
    return nl_contrast_x100(face, dark) >= nl_contrast_x100(face, light);
}

void nl_chip(uint8_t light, uint8_t lang, const ls_input_t *in,
             ngv_chip_t *ch)
{
    if (ch == NULL) {
        return;
    }
    memset(ch, 0, sizeof *ch);
    const ls_mode_t mode = nl_mode(light);
    uint8_t rgb[3] = { NL_OFF_R, NL_OFF_G, NL_OFF_B };
    (void)ls_chip_rgb(mode, in, rgb);
    ch->show = true;
    ch->face = GFX_RGB(rgb[0], rgb[1], rgb[2]);
    ch->ink = nl_ink_dark(rgb)
              ? GFX_RGB(NL_INK_DARK_R, NL_INK_DARK_G, NL_INK_DARK_B)
              : GFX_RGB(NL_INK_LIGHT_R, NL_INK_LIGHT_G, NL_INK_LIGHT_B);
    const bool de = lang == RCNODE_LANG_DE;
    const char *t = mode == LS_MODE_POWER ? (de ? "LICHT:PWR" : "LIGHT:PWR")
                    : mode == LS_MODE_TEMP ? (de ? "LICHT:TEMP" : "LIGHT:TEMP")
                    : (de ? "LICHT:AUS" : "LIGHT:OFF");
    (void)snprintf(ch->text, sizeof ch->text, "%s", t);
}

const char *nl_cap_name(ls_cap_t r)
{
    switch (r) {
    case LS_CAP_PASS:    return "PASS";
    case LS_CAP_SCALED:  return "SCALED";
    case LS_CAP_OFF:     return "OFF";
    case LS_CAP_REFUSED: return "REFUSED";
    default:             return "?";
    }
}

const char *nl_mode_name(ls_mode_t m)
{
    switch (m) {
    case LS_MODE_OFF:   return "OFF";
    case LS_MODE_POWER: return "POWER";
    case LS_MODE_TEMP:  return "TEMPERATURE";
    default:            return "?";
    }
}
