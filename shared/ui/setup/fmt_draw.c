/**
 * @file
 * @brief FORMAT CARD drawn: on the left what is on the card, the bar or how
 *        it ended; on the right the card, the way to download it, the hold
 *        and BACK.  See fmt_int.h for the geometry.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "files_screen.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"
#include "fmt_int.h"

/** @brief The head line's, the counts' and the size's face: 12 x 24. */
#define F_BODY  UI_FONT_BODY
/** @brief The card's name's face: 16 x 28. */
#define F_HEAD  UI_FONT_HEAD
/** @brief The notes' and the reason's face: 10 x 20. */
#define F_LABEL (&gfx_font_10x20)
/** @brief What a download by Wi-Fi carries, bytes a minute: 700kB/s. */
#define DOWNLOAD_MIN 42000000u

/** @brief Why the hold takes no press, by card_fmt_why_t. */
static const ui_text_id_t k_why[] = {
    [CARD_FMT_WHY_NONE]       = TX_COUNT,
    [CARD_FMT_WHY_NO_CARD]    = TX_COUNT,   /* the head line says it */
    [CARD_FMT_WHY_NO_START]   = TX_COUNT,
    [CARD_FMT_WHY_ARMED]      = TX_SBK_WHY_ARMED,
    [CARD_FMT_WHY_SUPPLY]     = TX_FMT_WHY_SUPPLY,
    [CARD_FMT_WHY_RUN]        = TX_FMT_WHY_RUN,
    [CARD_FMT_WHY_PROGRAMMER] = TX_FMT_WHY_PROGRAMMER,
    [CARD_FMT_WHY_UPDATE]     = TX_FMT_WHY_UPDATE,
    [CARD_FMT_WHY_JOB]        = TX_FMT_WHY_JOB,
    [CARD_FMT_WHY_HELD]       = TX_FMT_WHY_HELD,
};

/** @brief How a format ended, by card_fmt_code_t. */
static const ui_text_id_t k_end[] = {
    [CARD_FMT_OK]        = TX_COUNT,
    [CARD_FMT_IN_USE]    = TX_FMT_END_IN_USE,
    [CARD_FMT_REFUSED]   = TX_FMT_END_REFUSED,
    [CARD_FMT_GONE]      = TX_FMT_END_GONE,
    [CARD_FMT_CHANGED]   = TX_FMT_END_CHANGED,
    [CARD_FMT_SIZE]      = TX_FMT_END_SIZE,
    [CARD_FMT_MEMORY]    = TX_FMT_END_MEMORY,
    [CARD_FMT_PROTECTED] = TX_FMT_END_PROTECTED,
    [CARD_FMT_WRITE]     = TX_FMT_END_WRITE,
    [CARD_FMT_MOUNT]     = TX_FMT_END_BAD,
    [CARD_FMT_FOLDERS]   = TX_FMT_END_BAD,
};

/**
 * @brief One line of text in a box of the left or the right column.
 * @param c     the canvas
 * @param x     the column's edge, px
 * @param y     the line's top, px
 * @param w     the column's width, px
 * @param s     the text
 * @param f     the face
 * @param ink   the colour
 * @param align left or right
 */
static void line(gfx_canvas_t *c, int x, int y, int w, const char *s,
                 const gfx_font_t *f, gfx_color_t ink, gfx_align_t align)
{
    gfx_text_in(c, gfx_rect_make(x, y, w, gfx_text_height(f, 1)), s, f, ink,
                1, align);
}

/**
 * @brief A note of the left column, wrapped.
 * @param c   the canvas
 * @param y   its top, px
 * @param s   the text
 * @param ink the colour
 * @return the next note's top, px
 */
static int note(gfx_canvas_t *c, int y, const char *s, gfx_color_t ink)
{
    const int rows = ui_text_wrap(
        c, gfx_rect_make(FMT_LX, y, FMT_LW, gfx_text_height(F_LABEL, 1)),
        FMT_NOTE_P, s, F_LABEL, ink);
    return y + rows * FMT_NOTE_P + FMT_NOTE_GAP;
}

/**
 * @brief The note that the servo labels' count goes on.
 * @param c  the canvas
 * @param y  its top, px
 * @param id the highest id; "" draws nothing
 * @return the next note's top, px
 */
static int servo_note(gfx_canvas_t *c, int y, const char *id)
{
    if (id[0] == '\0') {
        return y;
    }
    char buf[128];
    (void)snprintf(buf, sizeof(buf), TR(FMT_NOTE_SERVO), id);
    return note(c, y, buf, UI_TEXT_DIM);
}

/**
 * @brief The six counts, and under them what to do and what stays.
 * @param c the canvas
 */
static void draw_counts(gfx_canvas_t *c)
{
    const card_fmt_count_t *n = &fmt_v.count;
    const struct { ui_text_id_t label; uint32_t n; } k[FMT_ROWS] = {
        { TX_FMT_L_SERVOS, n->servos },   { TX_FMT_L_PLANES, n->planes },
        { TX_FMT_L_LOGS, n->logs },       { TX_FMT_L_BACKUPS, n->backups },
        { TX_FMT_L_PRINTERS, n->printers }, { TX_FMT_L_FILES, n->files },
    };
    char size[16];
    files_size_text(size, sizeof(size), n->bytes);
    char buf[160];
    for (int i = 0; i < FMT_ROWS; ++i) {
        const int y = FMT_ROW_Y + i * FMT_ROW_P;
        const bool all = i == FMT_ROWS - 1;
        (void)snprintf(buf, sizeof(buf), all ? "%lu, %s" : "%lu",
                       (unsigned long)k[i].n, size);
        line(c, FMT_LX, y, FMT_LW, ui_tr(k[i].label), F_BODY, UI_TEXT_DIM,
             GFX_ALIGN_LEFT);
        line(c, FMT_LX, y, FMT_LW, buf, F_BODY,
             (k[i].n > 0u) ? UI_TEXT : UI_TEXT_DIM, GFX_ALIGN_RIGHT);
        gfx_fill_rect(c, FMT_LX, y + FMT_ROW_P - 5, FMT_LW, 1,
                      UI_EDGE);
    }
    int y = FMT_NOTE_Y;
    if (n->partial) {
        y = note(c, y, TR(FMT_PARTIAL), UI_WARN);
    }
    if (n->files > 0u) {
        (void)snprintf(buf, sizeof(buf), TR(FMT_NOTE_DOWNLOAD),
                       (unsigned long)(n->bytes / DOWNLOAD_MIN + 1u));
        y = note(c, y, buf, UI_TEXT);
    }
    y = note(c, y, TR(FMT_NOTE_KEEPS), UI_TEXT_DIM);
    y = servo_note(c, y, n->top);
    (void)snprintf(buf, sizeof(buf), TR(FMT_NOTE_BECOMES),
                   card_fmt_becomes(fmt_v.shown.sectors));
    (void)note(c, y, buf, UI_TEXT_DIM);
}

/**
 * @brief The left column before the format: the head line, and what the card
 *        holds or why the panel cannot say.
 * @param c the canvas
 */
static void draw_card(gfx_canvas_t *c)
{
    ui_text_id_t head = TX_FMT_HEAD_COUNTING;
    gfx_color_t ink = UI_TEXT;
    if (fmt_v.at == FMT_READY) {
        const card_state_t st = fmt_v.shown.state;
        head = (st == CARD_STATE_NONE)     ? TX_FMT_HEAD_NO_CARD
               : (fmt_v.shown.key == 0u)   ? TX_FMT_HEAD_NO_START
               : (st == CARD_STATE_MOUNTED) ? TX_FMT_HEAD_ERASES
                                            : TX_FMT_HEAD_UNKNOWN;
        ink = (st == CARD_STATE_NONE) ? UI_TEXT : UI_WARN;
    }
    line(c, FMT_LX, FMT_HEAD_Y, FMT_LW, ui_tr(head), F_BODY, ink,
         GFX_ALIGN_LEFT);
    if (head == TX_FMT_HEAD_ERASES) {
        draw_counts(c);
    } else if (head == TX_FMT_HEAD_UNKNOWN) {
        char buf[160];
        int y = note(c, FMT_ROW_Y, TR(FMT_NOTE_UNKNOWN), UI_TEXT);
        y = note(c, y, TR(FMT_NOTE_KEEPS), UI_TEXT_DIM);
        y = servo_note(c, y, (fmt_v.keep_key == fmt_v.shown.key) ? fmt_v.keep
                                                                 : "");
        (void)snprintf(buf, sizeof(buf), TR(FMT_NOTE_BECOMES),
                       card_fmt_becomes(fmt_v.shown.sectors));
        (void)note(c, y, buf, UI_TEXT_DIM);
    }
}

/**
 * @brief The left column while the format runs.
 * @param c the canvas
 */
static void draw_running(gfx_canvas_t *c)
{
    char buf[16];
    line(c, FMT_LX, FMT_HEAD_Y, FMT_LW, TR(FMT_RUN_HEAD), F_BODY, UI_TEXT,
         GFX_ALIGN_LEFT);
    (void)snprintf(buf, sizeof(buf), "%u%%", fmt_v.percent);
    line(c, FMT_LX, FMT_HEAD_Y, FMT_LW, buf, F_BODY, UI_TEXT,
         GFX_ALIGN_RIGHT);
    ui_bar(c, gfx_rect_make(FMT_LX, FMT_BAR_Y, FMT_LW, FMT_BAR_H),
           (float)fmt_v.percent / 100.0f, 0.0f, UI_ACCENT);
    (void)note(c, FMT_BAR_Y + FMT_BAR_H + FMT_NOTE_P, TR(FMT_RUN_KEEP),
               UI_WARN);
}

/**
 * @brief The left column after the format.
 * @param c the canvas
 */
static void draw_result(gfx_canvas_t *c)
{
    char buf[160];
    const card_fmt_code_t code = fmt_v.req.code;
    if (code == CARD_FMT_OK) {
        char size[16];
        files_size_text(size, sizeof(size), (uint64_t)fmt_v.req.sectors * 512u);
        (void)snprintf(buf, sizeof(buf), TR(FMT_DONE),
                       card_fmt_name(fmt_v.req.fs_type), size);
        line(c, FMT_LX, FMT_HEAD_Y, FMT_LW, buf, F_BODY, UI_OK,
             GFX_ALIGN_LEFT);
        int y = note(c, FMT_ROW_Y, TR(FMT_DONE_NOTE), UI_TEXT);
        y = servo_note(c, y, fmt_v.req.keep);
        if (fmt_v.count.printers > 0u) {
            (void)note(c, y, TR(FMT_DONE_PRINTERS), UI_TEXT_DIM);
        }
        return;
    }
    const size_t known = sizeof(k_end) / sizeof(k_end[0]);
    const ui_text_id_t why = ((size_t)code < known) ? k_end[code]
                                                    : TX_FMT_END_BAD;
    const int rows = ui_text_wrap(
        c, gfx_rect_make(FMT_LX, FMT_HEAD_Y, FMT_LW,
                         gfx_text_height(F_BODY, 1)),
        28, ui_tr(why), F_BODY, UI_WARN);
    (void)snprintf(buf, sizeof(buf), TR(FMT_END_CODE), (unsigned)code);
    (void)note(c, FMT_HEAD_Y + rows * 28 + FMT_NOTE_GAP, buf, UI_TEXT_DIM);
}

/**
 * @brief The right column: the card, the reason, and the three buttons.
 * @param c the canvas
 */
static void draw_side(gfx_canvas_t *c)
{
    const fmt_now_t *card = (fmt_v.at == FMT_RESULT) ? &fmt_v.now
                                                     : &fmt_v.shown;
    const bool running = fmt_v.at == FMT_RUNNING;
    if (fmt_v.at != FMT_COUNTING && card->key != 0u) {
        char buf[40];
        char size[16];
        line(c, FMT_SX, FMT_NAME_Y, FMT_SW, card->name, F_HEAD, UI_ACCENT,
             GFX_ALIGN_LEFT);
        files_size_text(size, sizeof(size), (uint64_t)card->sectors * 512u);
        const char *fs = card_fmt_name(running ? 0u : card->fs_type);
        (void)snprintf(buf, sizeof(buf), "%s%s%s", size,
                       (fs[0] != '\0') ? ", " : "", fs);
        line(c, FMT_SX, FMT_SIZE_Y, FMT_SW, buf, F_BODY, UI_TEXT,
             GFX_ALIGN_LEFT);
    }
    const ui_text_id_t why = (fmt_v.at == FMT_READY)
        ? k_why[card_fmt_why(fmt_v.now.state, fmt_v.now.key,
                             &fmt_v.now.busy)]
        : TX_COUNT;
    if (why != TX_COUNT) {
        (void)ui_text_wrap(c, gfx_rect_make(FMT_SX, FMT_WHY_Y, FMT_SW,
                                            gfx_text_height(F_LABEL, 1)),
                           FMT_NOTE_P, ui_tr(why), F_LABEL, UI_WARN);
    }
    ui_button_font(c, fmt_screen_part(FMT_PART_AUX),
                   fmt_aux_wifi() ? TR(FMT_WIFI) : TR(FMT_AGAIN), UI_PANEL_HI,
                   ui_press_on(&fmt_v.press, FMT_HIT_AUX),
                   !running && fmt_v.at != FMT_COUNTING, UI_FONT_LABEL);
    ui_hold_button(c, fmt_screen_part(FMT_PART_HOLD), TR(FMT_HOLD),
                   UI_PANEL_HI, UI_DANGER_FILL, &fmt_v.hold,
                   ui_press_on(&fmt_v.press, FMT_HIT_HOLD), fmt_hold_ready(),
                   UI_FONT_LABEL);
    ui_button_font(c, fmt_screen_part(FMT_PART_BACK), TR(SBK_BACK),
                   UI_PANEL_HI, ui_press_on(&fmt_v.press, FMT_HIT_BACK),
                   !running, UI_FONT_LABEL);
}

void fmt_render(gfx_canvas_t *c, int buffer_index)
{
    if (ui_cache_holds(&fmt_v.drawn, buffer_index)) {
        return;
    }
    gfx_clear(c, UI_BG);
    if (fmt_v.at == FMT_RUNNING) {
        draw_running(c);
    } else if (fmt_v.at == FMT_RESULT) {
        draw_result(c);
    } else {
        draw_card(c);
    }
    draw_side(c);
    ui_cache_drew(&fmt_v.drawn, buffer_index, fmt_v.hold.flash_ms > 0);
}
