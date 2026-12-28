/**
 * @file
 * @brief The shared widgets every screen draws with: panels, cards, buttons,
 * pills.
 *
 * One place for the chrome, so every screen draws the same button.  The one
 * piece of logic here is ui_fill_ink(): a button picks its label colour from
 * the luminance of its fill, so the text is legible on a dark panel, on a
 * bright accent and at every BRIGHTNESS.
 *
 * SPDX-License-Identifier: MIT
 */

/* ui_text.h first: ui_theme.h defines UI_TEXT as a colour, the table's
 * entry macro of the same name. */
#include "ui_text.h"
#include "ui_widgets.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "ui_screen.h"

void ui_panel_header(gfx_canvas_t *c, gfx_rect_t r, const char *title,
                     gfx_color_t accent)
{
    if (!title || !*title) {
        return;
    }
    /* An accent tab sitting on the panel's top edge, cut on its trailing
     * corner so it reads as a tag rather than a button. */
    int tw = gfx_text_width(UI_FONT_LABEL, title, 1);
    int tab_w = tw + 26;
    if (tab_w > r.w - 8) {
        tab_w = r.w - 8;
    }
    const gfx_color_t tab = ui_fill_of(accent);
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, tab_w, 20, 0, 0, 10, 0, tab);
    gfx_text(c, r.x + 10, r.y + 2, title, UI_FONT_LABEL, ui_fill_ink(tab), 1);
}

void ui_panel(gfx_canvas_t *c, gfx_rect_t r, const char *title,
              gfx_color_t accent)
{
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h,
                             UI_CHAMFER, 0, UI_CHAMFER, 0, UI_PANEL);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h,
                             UI_CHAMFER, 0, UI_CHAMFER, 0, UI_EDGE);
    /* A short accent stroke on the top-right corner, so a grid of identical
     * panels does not read as a spreadsheet. */
    gfx_hline(c, r.x + r.w - 34, r.y, 34, accent);
    gfx_vline(c, r.x + r.w - 1, r.y, 10, accent);
    ui_panel_header(c, r, title, accent);
}

/** @brief A 5-bit channel's light, sRGB, 0 to 65,535. */
static const uint16_t k_light5[32] = {
    0, 164, 352, 625, 992, 1461, 2040, 2734,
    3550, 4492, 5565, 6775, 8127, 9623, 11269, 13069,
    15026, 17143, 19426, 21877, 24499, 27295, 30270, 33426,
    36766, 40292, 44009, 47918, 52022, 56325, 60828, 65535,
};
/** @brief A 6-bit channel's light, sRGB, 0 to 65,535. */
static const uint16_t k_light6[64] = {
    0, 81, 161, 244, 345, 466, 609, 776,
    965, 1180, 1420, 1687, 1980, 2301, 2651, 3030,
    3439, 3879, 4349, 4851, 5386, 5953, 6554, 7189,
    7858, 8562, 9302, 10078, 10890, 11739, 12626, 13551,
    14513, 15515, 16556, 17636, 18757, 19918, 21120, 22363,
    23648, 24974, 26344, 27756, 29211, 30710, 32253, 33840,
    35471, 37148, 38870, 40638, 42452, 44312, 46219, 48173,
    50174, 52223, 54320, 56465, 58659, 60901, 63193, 65535,
};

/**
 * @brief Relative luminance of the 5-6-5 channels.
 * @param c the colour
 * @return 0 to 65,535 times 10,000
 */
static uint32_t luminance(gfx_color_t c)
{
    return 2126u * k_light5[c >> 11] + 7152u * k_light6[(c >> 5) & 0x3Fu]
           + 722u * k_light5[c & 0x1Fu];
}

/** @brief The room's light the glass gives back over every pixel: a
 *         twentieth of full white's. */
#define GLASS_LIGHT (65535u * 10000u / 20u)

gfx_color_t ui_fill_ink(gfx_color_t fill)
{
    /* The page's own ink is the light one in the dark theme and the dark one
     * in the light theme; UI_TEXT_ON_FILL is the other.  The farther one in
     * contrast, (a + k) / (b + k): the fill against the middle of both.
     * BRIGHTNESS scales a and b and not k, so on a dimmed fill the dark ink
     * loses to the light one: on the dark theme's red below about 65%. */
    const uint64_t k = GLASS_LIGHT, f = luminance(fill) + k;
    const uint32_t t = luminance(UI_TEXT), o = luminance(UI_TEXT_ON_FILL);
    const bool bright = f * f > (t + k) * (o + k);
    return bright == (t > o) ? UI_TEXT_ON_FILL : UI_TEXT;
}

gfx_color_t ui_fill_of(gfx_color_t col)
{
    return col == UI_WARN     ? UI_WARN_FILL
           : col == UI_DANGER ? UI_DANGER_FILL : col;
}

void ui_bolt(gfx_canvas_t *c, int cx, int cy, gfx_color_t ink)
{
    gfx_fill_trapezoid(c, cy - 8, 9, cx, cx + 5, cx - 5, cx, ink);
    gfx_fill_rect(c, cx - 5, cy - 1, 10, 2, ink);
    gfx_fill_trapezoid(c, cy, 9, cx, cx + 5, cx - 4, cx - 3, ink);
}

int ui_text_on(gfx_canvas_t *c, int x, int y, const char *text,
               const gfx_font_t *f)
{
    ui_bolt(c, x + 5, y + f->height / 2, UI_DANGER);
    return UI_BOLT_W + gfx_text(c, x + UI_BOLT_W, y, text, f, UI_DANGER, 1);
}

void ui_text_on_in(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                   const gfx_font_t *f, gfx_align_t align)
{
    const int w = UI_BOLT_W + gfx_text_width(f, text, 1);
    if (w > r.w) {
        gfx_text_in(c, r, text, f, UI_DANGER, 1, align);
        return;
    }
    const int x = align == GFX_ALIGN_LEFT ? r.x
                  : align == GFX_ALIGN_RIGHT ? r.x + r.w - w
                                             : r.x + (r.w - w) / 2;
    (void)ui_text_on(c, x, r.y + (r.h - gfx_text_height(f, 1)) / 2, text, f);
}

gfx_color_t ui_press_fill(gfx_color_t fill)
{
    /* The dark theme's text is the brighter of its two inks. */
    return luminance(UI_TEXT) > luminance(UI_TEXT_ON_FILL)
               ? gfx_lerp(fill, GFX_WHITE, 110)
               : gfx_lerp(fill, GFX_BLACK, 60);
}

int ui_text_star(gfx_canvas_t *c, int x, int y, const char *text,
                 const gfx_font_t *f, gfx_color_t ink)
{
    if (strncmp(text, UI_STAR, sizeof(UI_STAR) - 1u) != 0) {
        return gfx_text(c, x, y, text, f, ink, 1);
    }
    const int w = gfx_text(c, x, y, UI_STAR, f, UI_ACCENT, 1);
    return w + gfx_text(c, x + w, y, text + sizeof(UI_STAR) - 1u, f, ink, 1);
}

void ui_text_star_in(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                     const gfx_font_t *f, gfx_color_t ink, gfx_align_t align)
{
    int free = r.w - gfx_text_width(f, text, 1);
    const int blank = gfx_text_width(f, " ", 1);
    if (strncmp(text, UI_STAR, sizeof(UI_STAR) - 1u) != 0 || free < -blank) {
        gfx_text_in(c, r, text, f, ink, 1, align);
        return;
    }
    const int y = r.y + (r.h - gfx_text_height(f, 1)) / 2;
    if (free < 0) {
        /* Room for the star and not for its blank. */
        free += blank;
        const int x = r.x + (align == GFX_ALIGN_LEFT ? 0
                             : align == GFX_ALIGN_RIGHT ? free : free / 2);
        const int w = gfx_text(c, x, y, "*", f, UI_ACCENT, 1);
        (void)gfx_text(c, x + w, y, text + sizeof(UI_STAR) - 1u, f, ink, 1);
        return;
    }
    const int x = align == GFX_ALIGN_LEFT ? 0
                  : align == GFX_ALIGN_RIGHT ? free : free / 2;
    (void)ui_text_star(c, r.x + x, y, text, f, ink);
}

/** @brief The room a key keeps at each side of a word that grows, px. */
#define KEY_TEXT_PAD 6

bool ui_text_fits(const gfx_font_t *f, const char *s, int w, int h, int pad)
{
    if (f == NULL || gfx_text_height(f, 1) > h) {
        return false;
    }
    return gfx_text_width(f, (s != NULL) ? s : "", 1) + 2 * pad <= w;
}

const gfx_font_t *ui_button_face(const char *label, int w, int h, int pad,
                                 const gfx_font_t *big,
                                 const gfx_font_t *small)
{
    return ui_text_fits(big, label, w, h, pad) ? big : small;
}

void ui_button(gfx_canvas_t *c, gfx_rect_t r, const char *label,
               gfx_color_t fill, bool pressed, bool enabled)
{
    ui_button_font(c, r, label, fill, pressed, enabled, UI_FONT_LABEL);
}

/** @brief Every button is drawn as one that takes no press. */
static bool s_rest;

void ui_buttons_rest(bool on) { s_rest = on; }

bool ui_buttons_resting(void) { return s_rest; }

/**
 * @brief Whether a key of @p fill switches nothing: a panel's own colour.
 * @param fill the key's fill at rest
 * @return true for the raised, the plain and the sunken panel colour
 */
static bool neutral(gfx_color_t fill)
{
    return fill == UI_PANEL_HI || fill == UI_PANEL || fill == UI_PANEL_SUNK;
}

void ui_key_rim(gfx_canvas_t *c, gfx_rect_t r, gfx_color_t fill,
                gfx_color_t body)
{
    if (ui_theme_light() && neutral(fill)) {
        /* The light theme's neutral fills are close to its page and its
         * cards: the edge makes the key. */
        gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL, UI_EDGE);
        return;
    }
    /* The same hairline the cards get, so a button reads as cut from the
     * same material rather than pasted onto it. */
    gfx_hline(c, r.x + UI_R_CTL, r.y + 1, r.w - 2 * UI_R_CTL,
              gfx_lerp(body, GFX_WHITE, 38));
}

const gfx_font_t *ui_key_text_face(const char *label, gfx_rect_t r,
                                   const gfx_font_t *f)
{
    return (f == UI_FONT_FINE)
               ? ui_button_face(label, r.w, r.h, KEY_TEXT_PAD, UI_FONT_BAND, f)
               : f;
}

void ui_button_font(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                    gfx_color_t fill, bool pressed, bool enabled,
                    const gfx_font_t *f)
{
    enabled = enabled && !s_rest;
    /* A button that takes no press is ui_button_off_fill(). */
    gfx_color_t body = enabled ? fill : ui_button_off_fill();
    if (pressed && enabled) {
        body = ui_press_fill(body);
    }
    const gfx_color_t text = enabled ? ui_fill_ink(body) : UI_TEXT_OFF;

    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL, body);
    if (enabled) {
        ui_key_rim(c, r, fill, body);
    } else {
        gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL,
                            gfx_lerp(body, UI_EDGE, 160));
    }
    if (label) {
        ui_text_star_in(c, r, label, ui_key_text_face(label, r, f), text,
                        GFX_ALIGN_CENTER);
    }
}

void ui_button_ink(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                   gfx_color_t fill, gfx_color_t ink, bool pressed,
                   bool enabled, const gfx_font_t *f)
{
    ui_button_font(c, r, NULL, fill, pressed, enabled, f);
    if (label) {
        gfx_text_in(c, r, label, ui_key_text_face(label, r, f),
                    (enabled && !s_rest) ? ink : UI_TEXT_OFF, 1,
                    GFX_ALIGN_CENTER);
    }
}

void ui_button_outline(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                       gfx_color_t ink, bool pressed, bool enabled,
                       const gfx_font_t *f)
{
    const bool on = enabled && !s_rest;
    ui_button_ink(c, r, label, UI_PANEL_SUNK, ink, pressed, enabled, f);
    if (on) {
        ui_key_frame(c, r, ink);
    }
}

void ui_warn_sign(gfx_canvas_t *c, int cx, int cy, gfx_color_t ink,
                  gfx_color_t mark)
{
    gfx_fill_trapezoid(c, cy - 7, 14, cx - 1, cx + 1, cx - 8, cx + 8, ink);
    gfx_fill_rect(c, cx - 1, cy - 3, 2, 5, mark);
    gfx_fill_rect(c, cx - 1, cy + 4, 2, 2, mark);
}

void ui_button_danger(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                      bool pressed, bool enabled, const gfx_font_t *f)
{
    const gfx_color_t ink = (enabled && !s_rest) ? UI_DANGER : UI_TEXT_OFF;
    ui_button_outline(c, r, NULL, UI_DANGER, pressed, enabled, f);
    const int w = UI_WARN_SIGN_W + gfx_text_width(f, label, 1);
    const int x = r.x + (r.w - w) / 2;
    ui_warn_sign(c, x + 8, r.y + r.h / 2, ink, UI_PANEL_SUNK);
    gfx_text(c, x + UI_WARN_SIGN_W, r.y + (r.h - gfx_text_height(f, 1)) / 2,
             label, f, ink, 1);
}

gfx_color_t ui_button_off_fill(void)
{
    return UI_BG;
}

int ui_text_wrap(gfx_canvas_t *c, gfx_rect_t first, int pitch, const char *t,
                 const gfx_font_t *f, gfx_color_t col)
{
    if (t == NULL || f == NULL) {
        return 0;
    }
    const int m = gfx_text_width(f, "M", 1);
    const int cells = (m > 0) ? first.w / m : 0;
    if (cells < 1) {
        return 0;
    }
    char line[128];
    int n = 0;
    while (*t == ' ') {
        ++t;
    }
    while (*t != '\0') {
        /* The whole rest, or up to the last space inside the line, or the
         * line's cells of a word longer than it. */
        size_t len = strlen(t);
        if (gfx_text_cells(t) > cells) {
            const size_t max = gfx_text_prefix(t, cells);
            len = max;
            for (size_t i = max; i > 0u; --i) {
                if (t[i] == ' ') {
                    len = i;
                    break;
                }
            }
        }
        if (c != NULL) {
            const size_t k = (len < sizeof(line)) ? len : sizeof(line) - 1u;
            memcpy(line, t, k);
            line[k] = '\0';
            gfx_text_in(c, gfx_rect_make(first.x, first.y + n * pitch,
                                         first.w, first.h),
                        line, f, col, 1, GFX_ALIGN_LEFT);
        }
        ++n;
        t += len;
        while (*t == ' ') {
            ++t;
        }
    }
    return n;
}

void ui_pill_ink(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                 gfx_color_t dot, gfx_color_t fill, gfx_color_t ink,
                 int inset, const gfx_font_t *f)
{
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, r.h / 2, fill);
    const int cy = r.y + r.h / 2;
    if (dot != UI_PILL_NO_DOT) {
        /* A 4px dot in a 6px ring; 5 in 7 on a pill 40px tall or more. */
        const int rd = (r.h >= 40) ? 5 : 4;
        gfx_fill_circle(c, r.x + inset / 2, cy, rd, dot);
        gfx_draw_circle(c, r.x + inset / 2, cy, rd + 2,
                        gfx_lerp(dot, fill, 130));
    }
    if (label) {
        /* Without a dot there is nothing to stand right of. */
        const int x = dot != UI_PILL_NO_DOT
                          ? inset : (r.w - gfx_text_width(f, label, 1)) / 2;
        gfx_text(c, r.x + x, cy - gfx_text_height(f, 1) / 2, label, f,
                 ink, 1);
    }
}

void ui_pill_font(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                  gfx_color_t dot, gfx_color_t fill, int inset,
                  const gfx_font_t *f)
{
    ui_pill_ink(c, r, label, dot, fill, UI_TEXT, inset, f);
}

void ui_pill(gfx_canvas_t *c, gfx_rect_t r, const char *label,
             gfx_color_t dot, gfx_color_t fill)
{
    ui_pill_font(c, r, label, dot, fill, UI_PILL_INSET, UI_FONT_LABEL);
}

void ui_bar(gfx_canvas_t *c, gfx_rect_t r, float frac, float peak_frac,
            gfx_color_t color)
{
    if (frac < 0.0f) { frac = 0.0f; }
    if (frac > 1.0f) { frac = 1.0f; }

    gfx_fill_rect(c, r.x, r.y, r.w, r.h, UI_PANEL_SUNK);
    int fill_w = (int)(frac * (float)r.w + 0.5f);
    if (fill_w > 0) {
        gfx_fill_rect(c, r.x, r.y, fill_w, r.h, color);
    }
    if (peak_frac > 0.0f) {
        if (peak_frac > 1.0f) { peak_frac = 1.0f; }
        int px = r.x + (int)(peak_frac * (float)(r.w - 1) + 0.5f);
        gfx_vline(c, px, r.y - 1, r.h + 2, gfx_lerp(color, GFX_WHITE, 160));
    }
}

void ui_value(gfx_canvas_t *c, gfx_rect_t box, const char *number,
              const char *unit, gfx_color_t color)
{
    int uw = unit ? gfx_text_width(UI_FONT_LABEL, unit, 1) + 10 : 0;
    int nw = gfx_text_width(UI_FONT_NUM, number, 1);
    int x = box.x + box.w - uw - nw;
    int y = box.y + (box.h - gfx_text_height(UI_FONT_NUM, 1)) / 2;

    gfx_text(c, x, y, number, UI_FONT_NUM, color, 1);
    if (unit) {
        gfx_text(c, box.x + box.w - uw + 10,
                 y + gfx_text_height(UI_FONT_NUM, 1) - 18,
                 unit, UI_FONT_LABEL, UI_TEXT_DIM, 1);
    }
}

void ui_clock(char *out, size_t n, uint32_t seconds)
{
    if (!out || n == 0) {
        return;
    }
    unsigned h = (unsigned)(seconds / 3600u);
    unsigned m = (unsigned)((seconds / 60u) % 60u);
    unsigned sec = (unsigned)(seconds % 60u);
    if (h > 0) {
        snprintf(out, n, "%u:%02u:%02u", h, m, sec);
    } else {
        snprintf(out, n, "%02u:%02u", m, sec);
    }
}

void ui_fmt(char *out, size_t n, float value, int decimals)
{
    if (!out || n == 0) {
        return;
    }
    if (!isfinite(value)) {            /* NaN, and infinities too: "inf" has no
                                        * glyphs in the numeric face, so it
                                        * renders as blank space rather than as
                                        * the fault it is. */
        snprintf(out, n, "--");
        return;
    }
    switch (decimals) {
    case 0:  snprintf(out, n, "%.0f", (double)value); break;
    case 1:  snprintf(out, n, "%.1f", (double)value); break;
    case 2:  snprintf(out, n, "%.2f", (double)value); break;
    default: snprintf(out, n, "%.3f", (double)value); break;
    }
}

void ui_chevron_left(gfx_canvas_t *c, int x, int cy, int size, gfx_color_t color)
{
    for (int dy = -size; dy <= size; ++dy) {
        int inset = (dy < 0) ? -dy : dy;
        int span = size - inset + 1;
        if (span > 0) {
            gfx_hline(c, x + inset, cy + dy, span, color);
        }
    }
}

/* The tag's text from its left edge: past the chevron, or 12px in. */
/** @brief A home tag's text from its left edge, past the chevron: 28px. */
#define TAG_TEXT_X_HOME 28
/** @brief The wordmark's text from the tag's left edge: 12px. */
#define TAG_TEXT_X_MARK 12
/** @brief The tag's text to its right edge: 12px. */
#define TAG_TEXT_PAD_R  12

/**
 * @brief The width of the tag @p title makes, px.
 * @param title the text; NULL counts as ""
 * @param chevron true for the home tag, whose text starts right of its chevron
 * @return the width with its padding, px
 */
static int tag_width(const char *title, bool chevron)
{
    int tw = gfx_text_width(UI_FONT_TAG, title ? title : "", 1);
    return (chevron ? TAG_TEXT_X_HOME : TAG_TEXT_X_MARK) + tw
           + TAG_TEXT_PAD_R;
}

gfx_rect_t ui_home_tag_rect(const char *title)
{
    return gfx_rect_make(UI_TAG_X, UI_TAG_Y, tag_width(title, true), UI_TAG_H);
}

void ui_tile(gfx_canvas_t *c, gfx_rect_t r, const ui_tile_look_t *look,
             ui_icon_fn icon, const char *name, const char *line,
             bool pressed)
{
    ui_key_face(c, r, pressed ? UI_PANEL_HI : UI_PANEL, UI_EDGE);
    if (look == NULL) {
        return;
    }

    if (icon != NULL) {
        /* Centered over the name and the line, its box's top at icon_dy. */
        icon(c, r.x + r.w / 2, r.y + look->icon_dy + look->icon / 2,
             look->icon, UI_ACCENT);
    }

    /* Clipped to the tile less its padding: centering a string wider than
     * its tile puts the overhang on the neighbour. */
    const int16_t tx = (int16_t)(r.x + UI_TILE_PAD);
    const int16_t tw = (int16_t)(r.w - 2 * UI_TILE_PAD);
    const gfx_font_t *nf = look->name_f;
    const gfx_rect_t nr = { tx, (int16_t)(r.y + look->name_dy), tw,
                            (int16_t)gfx_text_height(nf, 1) };
    gfx_text_in(c, nr, name ? name : "", nf, UI_TEXT, 1, GFX_ALIGN_CENTER);

    /* A line wider than the padded tile breaks at the last space that fits
     * and takes a second row line_pitch px under the first, where the tile
     * has one; a line with no such space is clipped. */
    const gfx_font_t *lf = look->line_f;
    const int lh = gfx_text_height(lf, 1);
    const char *ln = (line != NULL) ? line : "";
    const int cells = tw / gfx_text_width(lf, "M", 1);
    size_t cut = strlen(ln);
    if (gfx_text_cells(ln) > cells && look->line_pitch > 0
        && look->line_dy + look->line_pitch + lh <= r.h) {
        /* The prefix of a line that does not fit is shorter than the line:
         * i < cut keeps the scan inside it. */
        for (size_t i = gfx_text_prefix(ln, cells); i > 0u && i < cut; --i) {
            if (ln[i] == ' ') {
                cut = i;
                break;
            }
        }
    }
    char first[64];
    const size_t k = (cut < sizeof(first)) ? cut : sizeof(first) - 1u;
    memcpy(first, ln, k);
    first[k] = '\0';
    const gfx_rect_t lr = { tx, (int16_t)(r.y + look->line_dy), tw,
                            (int16_t)lh };
    gfx_text_in(c, lr, first, lf, UI_TEXT_DIM, 1, GFX_ALIGN_CENTER);
    if (ln[cut] != '\0') {
        const gfx_rect_t lr2 = { tx, (int16_t)(lr.y + look->line_pitch), tw,
                                 (int16_t)lh };
        gfx_text_in(c, lr2, ln + cut + 1, lf, UI_TEXT_DIM, 1,
                    GFX_ALIGN_CENTER);
    }
}

void ui_home_tag(gfx_canvas_t *c, const char *title, bool pressed)
{
    gfx_rect_t r = ui_home_tag_rect(title);
    const gfx_color_t fill = pressed ? ui_press_fill(UI_ACCENT) : UI_ACCENT;
    const gfx_color_t ink = ui_fill_ink(fill);

    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 0, UI_CHAMFER, 0,
                             UI_CHAMFER, fill);
    ui_chevron_left(c, r.x + 8, r.y + r.h / 2, 9, ink);
    gfx_text(c, r.x + TAG_TEXT_X_HOME,
             r.y + (r.h - gfx_text_height(UI_FONT_TAG, 1)) / 2,
             title ? title : "", UI_FONT_TAG, ink, 1);
}

void ui_wordmark(gfx_canvas_t *c, const char *text, gfx_color_t fill)
{
    int w = tag_width(text, false);
    gfx_fill_chamfer_rect_ex(c, UI_TAG_X, UI_TAG_Y, w, UI_TAG_H, 0,
                             UI_CHAMFER, 0, UI_CHAMFER, fill);
    gfx_text(c, UI_TAG_X + TAG_TEXT_X_MARK,
             UI_TAG_Y + (UI_TAG_H - gfx_text_height(UI_FONT_TAG, 1)) / 2,
             text ? text : "", UI_FONT_TAG,
             ui_fill_ink(fill), 1);
}

void ui_rule(gfx_canvas_t *c, int x, int y, int w, gfx_color_t color)
{
    gfx_hline(c, x, y, w, color);
}

const gfx_font_t *ui_choice_font(int h)
{
    return (h >= UI_CHOICE_ROW_H) ? UI_FONT_TAG : UI_FONT_HEAD;
}

const gfx_font_t *ui_choice_text_font(int h, int w, const char *text)
{
    const gfx_font_t *f = ui_choice_font(h);
    if (ui_text_fits(f, text, w, h, 0)) {
        return f;
    }
    return ui_text_fits(UI_FONT_HEAD, text, w, h, 0) ? UI_FONT_HEAD
                                                     : UI_FONT_BODY;
}

/**
 * @brief A choice face's text and chevron, as tall a face takes them.
 * @param c    Canvas.
 * @param r    The face.
 * @param text Its text, or NULL for none.
 * @param ink  The text's colour.
 * @param mark The chevron's colour.
 */
static void choice_face_ink(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                            gfx_color_t ink, gfx_color_t mark)
{
    const bool tall = r.h >= UI_CHOICE_ROW_H;
    /* A 7px chevron 22px from the right edge; 11px and 28px when tall.
     * The text ends 4px before the chevron's first column. */
    const int span = tall ? 11 : 7;
    const int inset = tall ? 12 : 10;
    const int room = r.w - inset - (tall ? 28 : 22) - span - 4;
    const gfx_font_t *f = ui_choice_text_font(r.h, room, text);
    gfx_text(c, r.x + inset, r.y + (r.h - gfx_text_height(f, 1)) / 2,
             text ? text : "", f, ink, 1);
    const int cx = r.x + r.w - (tall ? 28 : 22), cy = r.y + r.h / 2;
    const int half = span / 2;
    for (int i = 0; i < span; ++i) {
        const int dy = (i <= half) ? i : span - 1 - i;
        gfx_fill_rect(c, cx - span + 1 + i, cy - half + dy, 1, tall ? 3 : 2,
                      mark);
    }
}

void ui_choice_face(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                    bool pressed, bool open)
{
    ui_key_face(c, r, pressed ? UI_PANEL_HI : UI_PANEL,
                open ? UI_ACCENT : UI_EDGE);
    choice_face_ink(c, r, text, UI_TEXT, UI_TEXT_DIM);
}

void ui_choice_face_locked(gfx_canvas_t *c, gfx_rect_t r, const char *text)
{
    ui_key_face(c, r, UI_PANEL_SUNK, UI_EDGE);
    choice_face_ink(c, r, text, UI_TEXT_DIM, UI_EDGE);
}

void ui_choice_list(gfx_canvas_t *c, gfx_rect_t r)
{
    /* A shadow rather than a border, so the list reads as being over what
     * it covers rather than beside it. */
    gfx_fill_chamfer_rect_ex(c, r.x + 4, r.y + 4, r.w, r.h, 10, 0, 10, 0,
                             UI_PANEL_SUNK);
    gfx_fill_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 10, 0, 10, 0, UI_PANEL);
    gfx_draw_chamfer_rect_ex(c, r.x, r.y, r.w, r.h, 10, 0, 10, 0, UI_ACCENT);
}

void ui_choice_row(gfx_canvas_t *c, gfx_rect_t r, const char *text,
                   bool chosen, bool pressed)
{
    if (chosen || pressed) {
        ui_key_shade(c, r, chosen ? UI_ACCENT : UI_PANEL_HI);
    }
    const gfx_font_t *f = ui_choice_text_font(r.h, r.w - 24, text);
    gfx_text(c, r.x + 12, r.y + (r.h - gfx_text_height(f, 1)) / 2,
             text ? text : "", f, ui_fill_ink(chosen ? UI_ACCENT : pressed ? UI_PANEL_HI : UI_PANEL),
             1);
}

gfx_color_t ui_hold_fill(gfx_color_t base, gfx_color_t target, float held_s)
{
    if (held_s <= 0.0f) {
        return base;
    }
    if (held_s >= UI_HOLD_S) {
        return target;
    }
    const uint8_t t = (uint8_t)(held_s / UI_HOLD_S * 255.0f + 0.5f);
    return gfx_lerp(base, target, t);
}

void ui_hold_reset(ui_hold_t *h)
{
    if (h == NULL) {
        return;
    }
    h->held_s = 0.0f;
    h->down = false;
    h->fired = false;
    h->flash_ms = 0;
    h->flash_new = false;
    h->flashed = false;
}

float ui_hold_credit(float dt_s)
{
    /*
     * A frame is credited with the time it took, and a late frame took a
     * long time.  The duration is measured at the top of the frame and
     * applied at the end of it, so a frame that dispatched the press it is
     * now crediting would hand a hold begun this frame the whole of that
     * frame's stall -- an arm two seconds after a press milliseconds old.
     *
     * UI_HOLD_MAX_CREDIT_S caps what one frame is worth, so a hold spans at
     * least UI_HOLD_S / UI_HOLD_MAX_CREDIT_S frames with the press standing.
     * A bench drawing at its ordinary rate is far below the cap.
     *
     * Every hold of a ui_hold_t goes through here, and so do the timers
     * that are none (HAND_MADE in tools/check_holds.py).
     */
    if (dt_s > UI_HOLD_MAX_CREDIT_S) {
        return UI_HOLD_MAX_CREDIT_S;
    }
    return (dt_s < 0.0f) ? 0.0f : dt_s;
}

int ui_key_repeat(float *held_s, float dt_s)
{
    if (held_s == NULL) {
        return 0;
    }
    const float before = *held_s;
    const float hz = (before > UI_REPEAT_DELAY_S + UI_REPEAT_FAST_S)
                         ? UI_REPEAT_FAST_HZ : UI_REPEAT_SLOW_HZ;
    *held_s += ui_hold_credit(dt_s);
    if (*held_s < UI_REPEAT_DELAY_S) {
        return 0;
    }
    const int fired_before =
        (before < UI_REPEAT_DELAY_S)
            ? 0 : 1 + (int)((before - UI_REPEAT_DELAY_S) * hz);
    const int fired_now = 1 + (int)((*held_s - UI_REPEAT_DELAY_S) * hz);
    return (fired_now > fired_before) ? fired_now - fired_before : 0;
}

/** @brief The OFFs pressed on the servo node that ui_hold_node_off() told. */
static uint32_t s_node_offs;

/**
 * @brief End a running hold whose press was made before the last change of
 *        screen (ui_router_goto()): the contact is nobody's from there on,
 *        whether or not the screen's leave() reset the hold; or before the
 *        last OFF pressed on the servo node (ui_hold_node_off()), which the
 *        band says.  A hold that fired keeps waiting for its release.
 * @param h The hold, not NULL.
 */
static void hold_drop_stale(ui_hold_t *h)
{
    if (!h->down || h->fired) {
        return;
    }
    const bool off = h->node_offs != s_node_offs;
    if (off) {
        ui_router_set_notice(ui_tr(TX_HOLD_NODE_OFF));
    }
    if (off || h->nav != ui_router_navigations()) {
        h->down = false;
        h->held_s = 0.0f;
    }
}

void ui_hold_node_off(void)
{
    ++s_node_offs;
}

void ui_hold_begin(ui_hold_t *h, int hint)
{
    if (h == NULL) {
        return;
    }
    h->down = true;
    h->held_s = 0.0f;
    h->hint = hint;
    h->nav = ui_router_navigations();
    h->node_offs = s_node_offs;
    /* A fresh press is a fresh gesture: its firing flashes. */
    h->flashed = false;
}

void ui_hold_keep(ui_hold_t *h)
{
    if (h != NULL && h->down) {
        h->nav = ui_router_navigations();
    }
}

bool ui_hold_leave(ui_hold_t *h)
{
    /* Only while the hold is running.  Once it has fired, the press is
     * waiting for the release that consumes it. */
    if (h == NULL || !h->down || h->fired) {
        return false;
    }
    h->down = false;
    h->held_s = 0.0f;
    return true;
}

bool ui_hold_end(ui_hold_t *h, const touch_event_t *up, gfx_rect_t rect)
{
    if (h == NULL) {
        return false;
    }
    const bool fired = h->fired;
    hold_drop_stale(h);
    /* A press still on the control that lifted before it completed.  The
     * band is the router's: a screen without one shows no alert, and an
     * alert set there would show once the next screen has it. */
    if (h->down && !fired && up != NULL && touch_event_is_tap_up(up)
        && gfx_rect_contains(rect, up->point.x, up->point.y)
        && ui_router_stop_live()) {
        ui_router_set_notice(ui_tr((ui_text_id_t)h->hint));
    }
    h->down = false;
    h->held_s = 0.0f;
    h->fired = false;
    return fired;
}

bool ui_hold_tick(ui_hold_t *h, float dt_s)
{
    if (h == NULL) {
        return false;
    }
    hold_drop_stale(h);
    if (!h->down || h->fired) {
        return false;
    }
    h->held_s += ui_hold_credit(dt_s);
    if (h->held_s < UI_HOLD_S) {
        return false;
    }
    /* The hold is the gesture: it completes here, not on the release, so
     * letting go early asks for nothing. */
    h->held_s = UI_HOLD_S;
    h->fired = true;
    /* The flash starts with the firing, so no screen can leave it out. */
    h->flash_ms = UI_HOLD_FLASH_MS;
    h->flash_new = true;
    h->flashed = true;
    return true;
}

void ui_hold_reached(ui_hold_t *h)
{
    if (h == NULL) {
        return;
    }
    h->held_s = 0.0f;
    if (h->flash_ms > 0 || h->flashed) {
        return;         /* this press has its flash, or has had it */
    }
    h->flash_ms = UI_HOLD_FLASH_MS;
    h->flash_new = true;
    h->flashed = true;
}

void ui_hold_spend(ui_hold_t *h)
{
    if (h == NULL) {
        return;
    }
    h->down = false;
    h->held_s = 0.0f;
    h->fired = false;
}

bool ui_hold_left(ui_hold_t *h)
{
    if (h == NULL) {
        return false;
    }
    h->held_s = 0.0f;
    /* The state went away: its next arrival is a new one, and flashes. */
    h->flashed = false;
    if (!h->down) {
        return false;
    }
    h->down = false;
    h->fired = false;
    return true;
}

int ui_hold_flash_left(int ms_left, float dt_s)
{
    if (ms_left <= 0) {
        return 0;
    }
    /* Rounded to the ms; a NaN or a negative step spends nothing. */
    const float ms = dt_s * 1000.0f + 0.5f;
    if (!(ms > 0.0f)) {
        return ms_left;
    }
    /* No further than the start of the next phase: the phase now drawn
     * ends at the next multiple of UI_HOLD_FLASH_PHASE_MS run. */
    const int run = UI_HOLD_FLASH_MS - ms_left;
    const int to_next = (run < 0) ? ms_left
        : UI_HOLD_FLASH_PHASE_MS - run % UI_HOLD_FLASH_PHASE_MS;
    const int spend = (ms >= (float)to_next) ? to_next : (int)ms;
    return (spend >= ms_left) ? 0 : ms_left - spend;
}

void ui_hold_flash_step(ui_hold_t *h, float dt_s)
{
    if (h == NULL) {
        return;
    }
    if (h->flash_new) {
        h->flash_new = false;
        return;
    }
    h->flash_ms = ui_hold_flash_left(h->flash_ms, dt_s);
}

gfx_color_t ui_hold_flash(gfx_color_t settled, int ms_left)
{
    if (ms_left <= 0 || ms_left > UI_HOLD_FLASH_MS) {
        return settled;
    }
    const int run = UI_HOLD_FLASH_MS - ms_left;
    switch ((run / UI_HOLD_FLASH_PHASE_MS) % UI_HOLD_FLASH_CYCLE) {
    case 0:  return GFX_WHITE;
    case 1:  return GFX_BLACK;
    default: return settled;
    }
}

bool ui_hold_flashing(const ui_hold_t *h)
{
    return h != NULL && h->flash_ms > 0;
}

gfx_color_t ui_hold_button_fill(gfx_color_t base, gfx_color_t target,
                                const ui_hold_t *h)
{
    if (h == NULL) {
        return base;
    }
    if (h->flash_ms > 0) {
        return ui_hold_flash(target, h->flash_ms);
    }
    /* The fade is the press's: a hold no finger holds draws its base. */
    return h->down ? ui_hold_fill(base, target, h->held_s) : base;
}

void ui_hold_button(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                    gfx_color_t base, gfx_color_t target, ui_hold_t *h,
                    bool pressed, bool enabled, const gfx_font_t *f)
{
    const bool flashing = ui_hold_flashing(h);
    if (h != NULL) {
        h->drawn_r = r;
        h->drawn_target = target;
        h->drawn_f = f;
        snprintf(h->drawn_label, sizeof(h->drawn_label), "%s",
                 label != NULL ? label : "");
    }
    /* A lightened black is no black: the flash draws its phases as they
     * are. */
    ui_button_font(c, r, label, ui_hold_button_fill(base, target, h),
                   pressed && !flashing, enabled || flashing, f);
}

void ui_action_refused(const char *why)
{
    /* As a hold's hint: a notice, on a screen with the band only. */
    if (why != NULL && why[0] != '\0' && ui_router_stop_live()) {
        ui_router_set_notice(why);
    }
}

void ui_hold_ghost(gfx_canvas_t *c, const ui_hold_t *h)
{
    if (c == NULL || !ui_hold_flashing(h) || h->drawn_f == NULL) {
        return;
    }
    ui_button_font(c, h->drawn_r, h->drawn_label,
                   ui_hold_flash(h->drawn_target, h->flash_ms), false, true,
                   h->drawn_f);
}

gfx_color_t ui_action_fill(ui_action_t a)
{
    switch (a) {
    case UI_ACTION_AVAILABLE: return ui_theme_color(UI_C_OK);
    case UI_ACTION_ACTIVE:    return ui_theme_color(UI_C_DANGER_FILL);
    case UI_ACTION_WAITING:   return ui_theme_color(UI_C_WARN_FILL);
    default:                  return ui_button_off_fill();
    }
}

void ui_action_hold(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                    ui_action_t now, ui_action_t next, ui_hold_t *h,
                    bool pressed, bool enabled, const gfx_font_t *f)
{
    ui_hold_button(c, r, label, ui_action_fill(now), ui_action_fill(next), h,
                   pressed, enabled, f);
}
