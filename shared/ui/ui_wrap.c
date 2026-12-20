/**
 * @file
 * @brief A line of text broken after a space into centered rows.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ui_wrap.h"

#include <string.h>

size_t ui_wrap_len(const char *at, int cells)
{
    if (gfx_text_cells(at) <= cells) {
        return strlen(at);
    }
    const size_t len = gfx_text_prefix(at, cells);
    size_t cut = len;
    while (cut > 0u && at[cut] != ' ') {
        --cut;
    }
    return (cut > 0u) ? cut : len;
}

int ui_wrap_center(gfx_canvas_t *c, int x, int y, int width, int pitch,
                   int max_rows, const char *text, const gfx_font_t *font,
                   gfx_color_t ink)
{
    const int cells = width / gfx_text_width(font, "M", 1);
    int n = 0;
    if (text == NULL) {
        return 0;
    }
    const char *at = text;
    while (*at != '\0') {
        char row[64];
        const size_t len = ui_wrap_len(at, cells);
        const size_t k = (len < sizeof(row)) ? len : sizeof(row) - 1u;
        memcpy(row, at, k);
        row[k] = '\0';
        if (c != NULL && n < max_rows) {
            gfx_text_in(c, (gfx_rect_t){ (int16_t)x,
                                         (int16_t)(y + n * pitch),
                                         (int16_t)width, 24 },
                        row, font, ink, 1, GFX_ALIGN_CENTER);
        }
        ++n;
        at += len;
        while (*at == ' ') {
            ++at;
        }
    }
    return n;
}
