/**
 * @file
 * @brief The RECEIVER screen's lanes: one trace, bar and value a channel.
 *
 * SPDX-License-Identifier: MIT
 */

#include "analyser_lanes_int.h"

#include <stdio.h>

#include "gfx.h"
#include "ui_theme.h"

/**
 * @brief A channel's position in a frame, in tenths of a percent
 *        of travel.
 * @param us The channel's pulse width, us.
 * @return -1000 to 1000.
 */
int16_t analyser_lanes_position(uint16_t us)
{
    float f = ((float)us - 1500.0f) / 500.0f;

    if (f < -1.0f) { f = -1.0f; }
    if (f >  1.0f) { f =  1.0f; }
    return (int16_t)(f * 1000.0f);
}

/**
 * @brief The traces' colour: faint while the receiver is silent, danger in
 *        failsafe, the accent otherwise.
 * @param l What the lanes show.
 * @return The colour.
 */
static gfx_color_t live(const analyser_lanes_t *l)
{
    if (l->silent) {
        return ui_theme_color(UI_C_TEXT_FAINT);
    }
    return (l->have && l->failsafe) ? ui_theme_color(UI_C_DANGER)
                                        : ui_theme_color(UI_C_ACCENT);
}

/**
 * @brief One channel's lane: its name, its trace, and its current value.
 * @param c  The canvas.
 * @param l  What the lanes show.
 * @param ch The channel, 0 to 15: columns of eight, top down.
 */
static void draw_lane(gfx_canvas_t *c, const analyser_lanes_t *l, int ch)
{
    const int col = ch / ROWS;
    const int row = ch % ROWS;
    const int x0  = UI_MARGIN + 8 + col * COL_W;
    const int y   = LANE_TOP + row * LANE_H;
    const int mid = y + LANE_H / 2;

    const int tx = x0 + LAB_W;
    const int bx = tx + TRACE_W + BAR_GAP;
    const int vx = bx + BAR_W + VAL_GAP;

    const int gh   = LANE_H - 14;
    const int half = gh / 2 - 2;

    char lbl[16];
    snprintf(lbl, sizeof(lbl), "CH%02d", (ch + 1) & 0xFF);
    gfx_text(c, x0, mid - 10, lbl, AN_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);

    /*
     * The trace runs in a trough of the same sunk colour the bar sits in, so
     * the two halves of a lane read as one instrument.
     */
    gfx_fill_round_rect(c, tx, mid - gh / 2, TRACE_W, gh, 4,
                        ui_theme_color(UI_C_PANEL_SUNK));

    /*
     * The neutral line is the trace colour at 56/255 over the sunk panel
     * colour: the unlit-segment convention the numerals and the servo rings
     * use.
     */
    gfx_hline(c, tx, mid, TRACE_W,
              gfx_lerp(ui_theme_color(UI_C_PANEL_SUNK), live(l), 56));

    /* A rule under the lane, so a trace that wanders near the edge of its
     * own row cannot be read as belonging to the next one. */
    if (row < ROWS - 1) {
        gfx_hline(c, x0, y + LANE_H - 1, LANE_W,
                  gfx_lerp(ui_theme_color(UI_C_PANEL),
                           ui_theme_color(UI_C_EDGE), 130));
    }

    const gfx_color_t ink = live(l);
    /* A frame of fewer channels leaves the lanes past it empty. */
    const bool used = l->have && (unsigned)ch < l->n;
    const unsigned n = used ? l->filled : 0u;

    if (n > 0u) {
        /*
         * Clipped to the trough while the trace is drawn.  Three things put
         * ink outside it otherwise: the newest column starts at the right
         * edge and is a whole pitch wide, a span between two samples is drawn
         * 1px taller than it measures so a flat run stays visible, and the
         * trough's corners are rounded while the columns are not.
         */
        const gfx_rect_t trough = { (int16_t)tx, (int16_t)(mid - gh / 2),
                                    (int16_t)TRACE_W, (int16_t)gh };
        const gfx_rect_t was = c->clip;
        if (gfx_clip_set(c, trough)) {
            /*
             * Oldest at the left, newest at the right, so a change arrives at
             * the edge you are already looking at and walks away from it.
             */
            int prev_y = 0;
            bool joined = false;
            for (unsigned i = 0; i < n; ++i) {
                const unsigned idx = (l->head + HIST - n + i) % HIST;
                const int v  = l->hist[ch][idx];
                const int px = tx + TRACE_W - PITCH
                               - (int)((n - 1u - i) * PITCH);
                if (v == HIST_GAP) {
                    /* The dropout: the trough's height, and no span joins
                     * the samples on its two sides. */
                    gfx_fill_rect(c, px, mid - gh / 2, PITCH, gh,
                                  ui_theme_color(UI_C_TEXT_DIM));
                    joined = false;
                    continue;
                }
                const int py = mid - (v * half) / 1000;
                if (!joined) {
                    prev_y = py;
                    joined = true;
                }
                const int top = (py < prev_y) ? py : prev_y;
                const int bot = (py < prev_y) ? prev_y : py;
                gfx_fill_rect(c, px, top, PITCH, bot - top + 1, ink);
                prev_y = py;
            }
        }
        c->clip = was;
    }

    /*
     * The bar, filled from its own center.  A control channel's interesting
     * quantity is how far it is from neutral and which way, and a bar growing
     * from one end puts that sign in the number rather than in the picture.
     */
    const int bh = 16;
    gfx_fill_round_rect(c, bx, mid - bh / 2, BAR_W, bh, bh / 2,
                        ui_theme_color(UI_C_PANEL_SUNK));
    if (used) {
        const int bmid  = bx + BAR_W / 2;
        const int reach = BAR_W / 2 - 3;
        const int v     = analyser_lanes_position(l->us[ch]);
        int span = (v * reach) / 1000;
        if (span >= 0) {
            gfx_fill_round_rect(c, bmid, mid - bh / 2 + 2,
                                (span < 3) ? 3 : span, bh - 4, 2, ink);
        } else {
            gfx_fill_round_rect(c, bmid + span, mid - bh / 2 + 2,
                                (-span < 3) ? 3 : -span, bh - 4, 2, ink);
        }
        gfx_vline(c, bmid, mid - bh / 2, bh, ui_theme_color(UI_C_TEXT_DIM));
    }

    char val[16];
    if (used) {
        snprintf(val, sizeof(val), "%u", (unsigned)l->us[ch]);
    } else {
        snprintf(val, sizeof(val), "---");
    }
    /* S.BUS: the pulse over the count the receiver sent, the count in the
     * same face under it in the dim ink, so the scale in force can be
     * checked against the receiver. */
    const bool both = used && l->show_raw && l->raw != NULL;

    gfx_text_in(c, (gfx_rect_t){ (int16_t)vx, (int16_t)(both ? mid - 17 : mid - 8),
                                 (int16_t)VAL_W, 16 },
                val, AN_FONT_FINE,
                (used && !l->silent) ? ui_theme_color(UI_C_TEXT)
                                      : ui_theme_color(UI_C_TEXT_FAINT), 1,
                GFX_ALIGN_RIGHT);
    if (both) {
        char rv[8];

        snprintf(rv, sizeof(rv), "%u", (unsigned)l->raw[ch]);
        gfx_text_in(c, (gfx_rect_t){ (int16_t)vx, (int16_t)mid,
                                     (int16_t)VAL_W, 16 },
                    rv, AN_FONT_FINE, ui_theme_color(UI_C_TEXT_DIM), 1,
                    GFX_ALIGN_RIGHT);
    }
}

/**
 * @brief The sixteen lanes: columns of eight, top down.
 * @param c       The canvas.
 * @param l       What they show.
 * @param covered A rectangle drawn over them (an open list), or NULL: a lane
 *                it touches is not drawn.
 */
void analyser_lanes_draw(gfx_canvas_t *c, const analyser_lanes_t *l,
                         const gfx_rect_t *covered)
{
    for (int i = 0; i < 16; ++i) {
        if (covered != NULL) {
            const gfx_rect_t b = *covered;
            const int x0 = UI_MARGIN + 8 + (i / ROWS) * COL_W;
            const int y = LANE_TOP + (i % ROWS) * LANE_H;

            if (x0 < b.x + b.w && x0 + LANE_W > b.x && y < b.y + b.h
                && y + LANE_H > b.y) {
                continue;
            }
        }
        draw_lane(c, l, i);
    }
}
