/**
 * @file
 * @brief The theme: named colours, and the contrast and brightness applied
 *        to them.
 *
 * Screens ask for a colour by role (background, text, accent, danger), never
 * by value, so a palette change is one table.  Contrast and brightness are
 * applied once when the palette is rebuilt rather than per pixel, because the
 * render path is bound by memory bandwidth.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_theme.h"

/** @brief A colour in 8 bits a channel. */
typedef struct {
    uint8_t r,                   /**< the red channel */
            g,                   /**< the green channel */
            b;                   /**< the blue channel */
} ui_rgb_t;

/**
 * @brief Base palettes in 8-bit RGB (red, green, blue), so brightness and contrast
 * are applied before the 5/6/5 quantisation rather than after it.
 *
 * The light theme is not the dark one inverted.  It is the theme for
 * sunshine: words, signs, series and fills are dark, the ink on a fill is
 * white, and an amber fill alone stays bright under dark ink.
 */
static const ui_rgb_t k_base[UI_THEME_COUNT][UI_C_COUNT] = {
    [UI_THEME_DARK] = {
        [UI_C_BG]            = {   2,   5,   9 },
        [UI_C_PANEL]         = {  14,  22,  33 },
        [UI_C_PANEL_HI]      = {  26,  40,  58 },
        [UI_C_PANEL_SUNK]    = {   5,   9,  15 },
        [UI_C_EDGE]          = {  58, 116, 156 },
        [UI_C_EDGE_HI]       = { 112, 190, 236 },
        [UI_C_GRID]          = {  34,  66,  90 },
        [UI_C_GRID_STRONG]   = {  70, 126, 164 },
        [UI_C_TEXT]          = { 232, 248, 255 },
        [UI_C_TEXT_DIM]      = { 132, 172, 202 },
        [UI_C_TEXT_FAINT]    = { 115, 150, 181 },
        [UI_C_TEXT_OFF]      = {  74, 105, 132 },
        [UI_C_TEXT_ON_FILL]  = {   4,   8,  14 },
        [UI_C_ACCENT]        = {   0, 240, 255 },
        [UI_C_OK]            = {   0, 255, 148 },
        [UI_C_WARN]          = { 255, 166,   0 },
        [UI_C_WARN_FILL]     = { 255, 166,   0 },
        [UI_C_DANGER]        = { 255,  77,  90 },
        [UI_C_DANGER_FILL]   = { 255,  40,  72 },
        [UI_C_VOLT]          = { 255, 243,  65 },
        [UI_C_CURR]          = { 255, 130, 198 },
        [UI_C_POWER]         = { 107, 146, 255 },
        [UI_C_RPM]           = { 148, 199,  90 },
        [UI_C_TEMP]          = { 181, 146, 123 },
        [UI_C_MEASURED]      = { 232, 248, 255 },
        [UI_C_FILE_1]        = { 232, 248, 255 },
        [UI_C_FILE_2]        = {   8, 174, 197 },
        [UI_C_FILE_3]        = { 172, 101, 255 },
        [UI_C_FILE_4]        = { 205,  97,  32 },
        [UI_C_LILAC]         = { 192, 138, 255 },
        [UI_C_TEAL]          = {  34, 244, 202 },
        [UI_C_BEVEL_LIT]     = {  74, 106, 140 },
        [UI_C_BEVEL_DARK]    = {   2,   5,   9 },
    },
    [UI_THEME_LIGHT] = {
        [UI_C_BG]            = { 231, 239, 250 },
        [UI_C_PANEL]         = { 255, 255, 255 },
        [UI_C_PANEL_HI]      = { 222, 231, 247 },
        [UI_C_PANEL_SUNK]    = { 239, 243, 247 },
        [UI_C_EDGE]          = { 115, 135, 156 },
        [UI_C_EDGE_HI]       = {  74,  97, 115 },
        [UI_C_GRID]          = { 204, 215, 228 },
        [UI_C_GRID_STRONG]   = { 140, 158, 181 },
        [UI_C_TEXT]          = {   8,  16,  24 },
        [UI_C_TEXT_DIM]      = {  32,  52,  68 },
        [UI_C_TEXT_FAINT]    = {  49,  73,  95 },
        [UI_C_TEXT_OFF]      = { 132, 150, 165 },
        [UI_C_TEXT_ON_FILL]  = { 255, 255, 255 },
        [UI_C_ACCENT]        = {   0, 105, 132 },
        [UI_C_OK]            = {   0, 109,  66 },
        [UI_C_WARN]          = { 140,  77,   0 },
        [UI_C_WARN_FILL]     = { 255, 166,   0 },
        [UI_C_DANGER]        = { 189,  16,  41 },
        [UI_C_DANGER_FILL]   = { 189,  16,  41 },
        [UI_C_VOLT]          = { 123, 105,  16 },
        [UI_C_CURR]          = { 165,  24, 132 },
        [UI_C_POWER]         = {  33,  93, 231 },
        [UI_C_RPM]           = {  41,  64,  24 },
        [UI_C_TEMP]          = { 156,  89,  90 },
        [UI_C_MEASURED]      = {   8,  16,  24 },
        [UI_C_FILE_1]        = {   8,  16,  24 },
        [UI_C_FILE_2]        = {  24, 113, 148 },
        [UI_C_FILE_3]        = {  98,  20, 213 },
        [UI_C_FILE_4]        = { 106,  40,   0 },
        [UI_C_LILAC]         = { 118,  80, 200 },
        [UI_C_TEAL]          = {   0, 110,  98 },
        [UI_C_BEVEL_LIT]     = { 255, 255, 255 },
        [UI_C_BEVEL_DARK]    = { 115, 135, 156 },
    },
};

gfx_color_t g_ui_palette[UI_C_COUNT];

static struct {
    ui_theme_id_t theme;  /**< the theme set */
    int brightness;  /**< the brightness set, percent */
    int contrast;  /**< the contrast set, percent */
    bool built;  /**< the palette is built */
} s = { UI_THEME_DARK, 100, 100, false }; /**< the theme, brightness and
                                               contrast set, and whether
                                               the palette is built */

/**
 * @brief @p v held to @p lo to @p hi.
 * @param v   the value
 * @param lo  the lowest
 * @param hi  the highest
 * @return the value held
 */
static int clampi(int v, int lo, int hi)
{
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

/**
 * @brief One channel with contrast and brightness applied.
 * @param value       the channel, 0 to 255
 * @param contrast    the contrast, %
 * @param brightness  the brightness, %
 * @return the channel, 0 to 255
 */
static uint8_t apply_one(uint8_t value, int contrast, int brightness)
{
    /* Contrast pivots on mid-grey: above 100 pushes away from it, below 100
     * pulls toward it.  Then brightness scales what is left. */
    int v = (int)value;
    v = 128 + ((v - 128) * contrast) / 100;
    v = (v * brightness) / 100;
    return (uint8_t)clampi(v, 0, 255);
}

/** @brief Build g_ui_palette from the theme, contrast and brightness set. */
static void rebuild(void)
{
    const ui_rgb_t *base = k_base[s.theme];
    for (int i = 0; i < UI_C_COUNT; ++i) {
        g_ui_palette[i] = GFX_RGB(apply_one(base[i].r, s.contrast, s.brightness),
                                  apply_one(base[i].g, s.contrast, s.brightness),
                                  apply_one(base[i].b, s.contrast, s.brightness));
    }
    s.built = true;
}

/**
 * @brief Build the palette once: it has to exist before the first draw
 *        even if nobody called a setter, so every accessor makes sure.
 */
static void ensure(void)
{
    if (!s.built) {
        rebuild();
    }
}

void ui_theme_set(ui_theme_id_t theme)
{
    if (theme < 0 || theme >= UI_THEME_COUNT) {
        return;
    }
    s.theme = theme;
    rebuild();
}

void ui_theme_set_brightness(int percent)
{
    s.brightness = clampi(percent, 20, 100);
    rebuild();
}

void ui_theme_set_contrast(int percent)
{
    s.contrast = clampi(percent, 60, 140);
    rebuild();
}

uint32_t ui_theme_rgb24(ui_theme_id_t theme, ui_color_id_t id)
{
    if (theme < 0 || theme >= UI_THEME_COUNT || id < 0 || id >= UI_C_COUNT) {
        return 0u;
    }
    const ui_rgb_t c = k_base[theme][id];
    return ((uint32_t)c.r << 16) | ((uint32_t)c.g << 8) | (uint32_t)c.b;
}

ui_theme_id_t ui_theme_get(void)
{
    ensure();
    return s.theme;
}

bool ui_theme_light(void) { return ui_theme_get() == UI_THEME_LIGHT; }

int ui_theme_brightness(void)
{
    ensure();
    return s.brightness;
}

int ui_theme_contrast(void)
{
    ensure();
    return s.contrast;
}

/**
 * @brief Built at load time on the host and at startup on the device, so
 *        no draw can ever read a zeroed palette.
 */
__attribute__((constructor))
static void ui_theme_ctor(void)
{
    rebuild();
}
