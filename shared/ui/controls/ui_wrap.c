/**
 * @file
 * @brief A line of text broken after a space into centered rows, and a
 *        file's name cut to its row.
 *
 * SPDX-License-Identifier: MIT
 */
#include "ui_wrap.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "log_name.h"

/** @brief The cells of an extension without its dot. */
#define EXT_CELLS   3
/** @brief The cells a name's start keeps beside its last number. */
#define START_CELLS 3

size_t ui_wrap_len(const char *at, int cells)
{
    cells = (cells > 0) ? cells : 1;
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

/**
 * @brief Whether @p c is a decimal digit.
 * @param c the character
 * @return true for 0 to 9
 */
static bool digit(char c) { return c >= '0' && c <= '9'; }

/**
 * @brief Where the last number of a file's name starts, its extension
 *        apart: `limit run_000.csv`'s 000.
 * @param name The name.
 * @return the byte; the name's length without a number.
 */
static size_t last_number(const char *name)
{
    const char *dot = strrchr(name, '.');
    size_t at = (dot != NULL) ? (size_t)(dot - name) : strlen(name);
    while (at > 0u && !digit(name[at - 1u])) {
        --at;
    }
    if (at == 0u) {
        return strlen(name);
    }
    while (at > 0u && digit(name[at - 1u])) {
        --at;
    }
    return at;
}

void ui_name_cut(const char *name, int cells, char *out, size_t n)
{
    const int have = gfx_text_cells(name);
    if (have <= cells) {
        snprintf(out, n, "%s", name);
        return;
    }
    const int keep = cells - 2;
    const size_t run = log_name_head(name);
    if (run != 0u && keep >= (int)run) {
        const int room = keep - (int)run;
        const char *end = (room < EXT_CELLS) ? "" :
                          name + gfx_text_prefix(name, have - room);
        snprintf(out, n, "%.*s..%s", (int)run, name,
                 end + (end[0] == '.' ? 1 : 0));
        return;
    }
    /* The cells from the last number on, and those up to its end. */
    const char *last = name + last_number(name);
    const int from = gfx_text_cells(last);
    const int upto = have - gfx_text_cells(last + strspn(last, "0123456789"));
    int tail = keep / 2;
    if (from > tail && from <= keep - START_CELLS) {
        tail = from;
    } else if (from > tail && upto > keep - tail
               && upto <= keep - EXT_CELLS) {
        tail = keep - upto;
    }
    const size_t head = gfx_text_prefix(name, keep - tail);
    const size_t skip = gfx_text_prefix(name, have - tail);
    snprintf(out, n, "%.*s..%s", (int)head, name, name + skip);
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
