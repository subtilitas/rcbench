/**
 * @file
 * @brief RAW DATA of the RECEIVER screen: the layout of its blocks and their
 *        drawing.
 *
 * SPDX-License-Identifier: MIT
 */

#include "analyser_raw_int.h"

#include <stdio.h>
#include <string.h>

#include "analyser_pass.h"
#include "rx_pass_map.h"
#include "ui_text.h"
#include "ui_theme.h"

/**
 * @brief The rows the raw bytes take: four at least, so a 25-byte frame
 *        keeps its place, and a longer frame as many as it needs.
 * @param raw_len The frame's bytes.
 * @return The rows.
 */
static int raw_rows(unsigned raw_len)
{
    return (raw_len > 32u) ? (int)((raw_len + 7u) / 8u) : 4;
}

/**
 * @brief The pitch of the byte rows: RAW_PITCH_Y up to RAW_ROWS_ROOMY rows,
 *        RAW_PITCH_TIGHT beyond, so the grid of the longest frame ends
 *        above the lines under it.
 * @param rows The rows.
 * @return The pitch, px.
 */
static int raw_pitch(int rows)
{
    return rows <= RAW_ROWS_ROOMY ? RAW_PITCH_Y : RAW_PITCH_TIGHT;
}

/**
 * @brief The line of the byte count and the frame gap.
 * @param buf     Takes it.
 * @param n       Its size.
 * @param bus     The bus.
 * @param raw_len The frame's bytes.
 */
static void bytes_line(char *buf, size_t n, rxbus_id_t bus, unsigned raw_len)
{
    const uint32_t gap = rxbus_gap_us(bus);

    if (bus == RXBUS_PPM) {
        snprintf(buf, n, TR(AN_BYTES_PPM), raw_len);
    } else if (gap != 0u) {
        snprintf(buf, n, TR(AN_BYTES), raw_len, (unsigned)gap);
    } else {
        snprintf(buf, n, TR(AN_BYTES_LEN), raw_len);
    }
}

/**
 * @brief The line of the decoder's counters.
 * @param buf    Takes it.
 * @param n      Its size.
 * @param bus    The bus: its last counter's name.
 * @param resync The resynchronised bytes.
 * @param tail   The frames with a wrong tail.
 */
static void decoder_line(char *buf, size_t n, rxbus_id_t bus, uint32_t resync,
                         uint32_t tail)
{
    snprintf(buf, n, "%s %u   %s %u", TR(AN_STAT_RESYNC), (unsigned)resync,
             rxbus_tail_is_crc(bus) ? TR(AN_STAT_BAD_CRC)
                                    : TR(AN_STAT_BAD_TAIL), (unsigned)tail);
}

/**
 * @brief The two lines of line counters, as text.
 * @param l     The counters.
 * @param run   Whether the line listens; else every count reads `---`.
 * @param first Takes PARITY, FRAMING, LOST and DROPPED.
 * @param second Takes BYTES and BURSTS.
 * @param n     The size of each.
 */
static void count_lines(const analyser_line_t *l, bool run, char *first,
                        char *second, size_t n)
{
    char v[6][12];
    const uint32_t k[6] = { l->parity, l->framing, l->lost, l->dropped,
                            l->bytes, l->bursts };

    for (unsigned i = 0; i < 6u; ++i) {
        if (run) {
            snprintf(v[i], sizeof(v[i]), "%u", (unsigned)k[i]);
        } else {
            snprintf(v[i], sizeof(v[i]), "---");
        }
    }
    snprintf(first, n, "%s %s   %s %s   %s %s   %s %s", TR(AN_STAT_PARITY),
             v[0], TR(AN_STAT_FRAMING), v[1], TR(AN_STAT_LOST), v[2],
             TR(AN_STAT_DROPPED), v[3]);
    snprintf(second, n, "%s %s   %s %s", TR(AN_STAT_BYTES), v[4],
             TR(AN_STAT_BURSTS), v[5]);
}

/**
 * @brief A rectangle from ints.
 * @param x The left edge.
 * @param y The top.
 * @param w The width.
 * @param h The height.
 * @return The rectangle.
 */
static gfx_rect_t rect_of(int x, int y, int w, int h)
{
    return (gfx_rect_t){ (int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h };
}

void analyser_screen_raw_layout(rxbus_id_t bus, unsigned raw_len, bool have,
                                unsigned n_out, analyser_raw_layout_t *out)
{
    /* The widest each line can read: every count at its largest. */
    const analyser_line_t big = { .bytes = UINT32_MAX, .bursts = 65535u,
                                  .parity = 65535u, .framing = 65535u,
                                  .lost = 65535u, .dropped = 65535u };
    const int x = UI_MARGIN + 14;
    char text[96];
    char second[96];
    int w[RAW_LINES];

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (raw_len > RXBUS_RAW_MAX) {
        raw_len = RXBUS_RAW_MAX;
    }
    out->card = rect_of(UI_MARGIN + 1, ANL_LCARD_Y + 1, ANL_LCARD_W - 2, ANR_LCARD_H - 2);
    out->label = rect_of(x, ANL_LCARD_Y + 14,
                         gfx_text_width(AN_FONT_LABEL, TR(AN_LAST_FRAME), 1),
                         20);
    if (have) {
        const int rows = raw_rows(raw_len);

        out->grid = rect_of(x, RAW_Y, 8 * RAW_PITCH_X - 16,
                            (rows - 1) * raw_pitch(rows) + 16);
        bytes_line(text, sizeof(text), bus, raw_len);
        w[0] = gfx_text_width(AN_FONT_FINE, text, 1);
        decoder_line(text, sizeof(text), bus, UINT32_MAX, UINT32_MAX);
        w[1] = gfx_text_width(AN_FONT_FINE, text, 1);
    } else {
        out->grid = rect_of(x, ANL_LCARD_Y + 48,
                            gfx_text_width(AN_FONT_LABEL, TR(AN_NOTHING_YET), 1),
                            20);
        w[0] = 0;
        w[1] = 0;
    }
    count_lines(&big, true, text, second, sizeof(text));
    w[2] = gfx_text_width(AN_FONT_FINE, text, 1);
    w[3] = gfx_text_width(AN_FONT_FINE, second, 1);
    for (int i = 0; i < RAW_LINES; ++i) {
        out->lines[i] = rect_of(x, RAW_BAND_Y + i * RAW_BAND_PITCH, w[i],
                                w[i] > 0 ? 16 : 0);
    }
    out->list = analyser_pass_list_rect(RAW_LIST_X, RAW_LIST_Y, n_out);
    out->box = rect_of(UI_MARGIN, ANR_P5_Y, ANL_LCARD_W, PROG5V_BOX_H);
}

void analyser_raw_draw(gfx_canvas_t *c, const analyser_raw_view_t *v)
{
    rxp_row_t rows[16];
    analyser_raw_layout_t l;
    char first[96];
    char second[96];

    analyser_screen_raw_layout(v->bus, v->raw_len, v->have, rxp_rows(rows),
                               &l);
    gfx_text(c, l.label.x, l.label.y, TR(AN_LAST_FRAME), AN_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    analyser_pass_draw_list(c, l.list.x, l.list.y);
    count_lines(&v->line, v->run, first, second, sizeof(first));
    if (!v->have) {
        gfx_text(c, l.grid.x, l.grid.y, TR(AN_NOTHING_YET), AN_FONT_LABEL,
                 ui_theme_color(UI_C_TEXT_FAINT), 1);
    } else {
        /* Header and footer called out, because those are the two bytes
         * that decide whether the twenty-three between them meant
         * anything. */
        const int pitch = raw_pitch(raw_rows(v->raw_len));
        char line[96];

        for (unsigned i = 0; i < v->raw_len; ++i) {
            const int col = (int)(i % 8u), row = (int)(i / 8u);
            char hex[8];
            snprintf(hex, sizeof(hex), "%02X", v->raw[i]);
            const bool ends = (i == 0u) || (i + 1u == v->raw_len);
            gfx_text(c, l.grid.x + col * RAW_PITCH_X, l.grid.y + row * pitch,
                     hex, AN_FONT_FINE,
                     ends ? ui_theme_color(UI_C_ACCENT)
                          : ui_theme_color(UI_C_TEXT), 1);
        }
        bytes_line(line, sizeof(line), v->bus, v->raw_len);
        gfx_text(c, l.lines[0].x, l.lines[0].y, line, AN_FONT_FINE,
                 ui_theme_color(UI_C_TEXT_DIM), 1);
        decoder_line(line, sizeof(line), v->bus, v->stats.resyncs,
                     v->stats.bad_tail);
        gfx_text(c, l.lines[1].x, l.lines[1].y, line, AN_FONT_FINE,
                 ui_theme_color(UI_C_TEXT_FAINT), 1);
    }
    gfx_text(c, l.lines[2].x, l.lines[2].y, first, AN_FONT_FINE,
             ui_theme_color(UI_C_TEXT_FAINT), 1);
    gfx_text(c, l.lines[3].x, l.lines[3].y, second, AN_FONT_FINE,
             ui_theme_color(UI_C_TEXT_FAINT), 1);
}
