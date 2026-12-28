/**
 * @file
 * @brief The text editor on the viewer: EDIT, the keyboard's keys into the
 *        text, the cursor, SAVE's preparation and answer, REVERT and the
 *        question over unsaved changes (text_view.h).  text_view.c holds
 *        the state and the viewer's touch handling; text_view_int.h is
 *        what they share.
 *
 * The cursor is the text buffer's (text_buf.h): a key types at it and it
 * moves a unit with "<-" and "->".  After every key the screen follows
 * the cursor: a cursor above the top row becomes the top row, one below
 * the last row becomes the last row.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "files_screen.h"
#include "kst_file.h"
#include "text_view.h"
#include "text_view_test.h"
#include "ui_text.h"

#include "text_view_int.h"

/** @brief The first line of a KST file, up to its format number
 *         (kst_file.h). */
static const char k_kst_head[] = "KST servo configuration, format ";
/** @brief The first line of an ESC settings file (ew_file.h). */
static const char k_esc_head[] = "ESC settings backup, format ";

/** @brief What the keys leave for the host and for the save's answer,
 *         apart from tv: text_view_reset() does not take it back. */
typedef struct {
    /** @brief DISCARD on the host's question: TEXT_VIEW_LEAVE is to be
     *         taken */
    bool leave;
    bool reload;      /**< READ AGAIN was tapped: the host reads the file again */
    /** @brief The save under way took a KST file's checksum line out */
    bool kst_cut;
    /** @brief The save under way put `edited` in an ESC file's checksum
     *         line */
    bool esc_edited;
} keys_state_t;

/** @brief The keys' flags, one instance. */
static keys_state_t s_keys;

/* ------------------------------------------------------------- the rules */

bool text_view_set_rules(fm_err_t edit, fm_err_t save)
{
    if (edit == tv.edit_err && save == tv.save_err) {
        return false;
    }
    /* A note of the rule that held SAVE goes with it. */
    if (tv.note == TV_NOTE_ERR && tv.note_err == tv.save_err
        && save != tv.save_err) {
        tv.note = TV_NOTE_NONE;
    }
    tv.edit_err = edit;
    tv.save_err = save;
    ++tv.rev;
    return true;
}

bool text_view_editing(void)
{
    return tv.edit;
}

bool text_view_keyboard(void)
{
    return tv.kb.open;
}

bool text_view_dirty(void)
{
    return tv.edit && text_buf_dirty(&tv_text.tb);
}

bool text_view_saving(void)
{
    return tv.saving;
}

text_view_ask_t text_view_ask(void)
{
    return tv.ask;
}

size_t text_view_cursor(size_t *line)
{
    const size_t pos = text_buf_cursor(&tv_text.tb);
    if (line != NULL) {
        *line = text_buf_line_of(&tv_text.tb, pos);
    }
    return pos;
}

/* ------------------------------------------------------------ the cursor */

/**
 * @brief The cursor's line and its row in that line.
 * @param row   takes the row
 * @param col   takes the column in the row, 0 to the row's width
 * @return the line
 */
static size_t cursor_place(size_t *row, size_t *col)
{
    const unsigned width = text_view_cells();
    size_t line = 0u;
    size_t cell = 0u;
    text_buf_cell_of(&tv_text.tb, text_buf_cursor(&tv_text.tb), width, &line, &cell);
    size_t r = cell / width;
    /* At the end of a full row the cursor stands after its last cell. */
    if (r >= tv_rows_of(line)) {
        r = tv_rows_of(line) - 1u;
    }
    *row = r;
    *col = cell - r * width;
    return line;
}

int tv_cursor_at(int *cell)
{
    size_t row = 0u;
    size_t col = 0u;
    const size_t line = cursor_place(&row, &col);
    for (int k = 0; k < text_view_rows(); ++k) {
        size_t r = 0u;
        if (tv_line_at(k, &r) == line && r == row) {
            *cell = (int)col;
            return k;
        }
    }
    return -1;
}

/** @brief Scroll the least that shows the cursor's row. */
static void show_cursor(void)
{
    size_t row = 0u;
    size_t col = 0u;
    const size_t line = cursor_place(&row, &col);
    if (line < tv.top_line || (line == tv.top_line && row < tv.top_row)) {
        tv.top_line = line;
        tv.top_row = row;
        tv_clamp_top();
        return;
    }
    const int rows = text_view_rows();
    size_t lr = 0u;
    const size_t ll = tv_line_at(rows - 1, &lr);
    if (line < ll || (line == ll && row <= lr)) {
        return;                     /* on the screen */
    }
    tv.top_line = line;
    tv.top_row = row;
    text_view_scroll(-(long)(rows - 1));
}

/**
 * @brief A tap on the text: the cursor to the nearest cell of the row
 *        under it, or to the text's end under the last row.
 * @param x  the tap, body coordinates
 * @param y  the tap
 */
static void tap_cursor(int x, int y)
{
    const int pitch = tv_pitch();
    const int cw = text_view_small() ? 8 : 10;
    const unsigned width = text_view_cells();
    int k = (y - TV_TEXT_Y) / pitch;
    k = (k < 0) ? 0 : (k >= text_view_rows()) ? text_view_rows() - 1 : k;
    size_t row = 0u;
    const size_t line = tv_line_at(k, &row);
    if (line >= text_view_lines()) {
        text_buf_set_cursor(&tv_text.tb, text_buf_len(&tv_text.tb));
    } else {
        int col = (x - TV_TEXT_X + cw / 2) / cw;
        col = (col < 0) ? 0 : (col > (int)width) ? (int)width : col;
        text_buf_set_cursor(&tv_text.tb,
                            text_buf_pos_at(&tv_text.tb, line,
                                            row * width + (size_t)col,
                                            width));
    }
    ++tv.rev;
}

/* ------------------------------------------------------------- the editor */

/**
 * @brief Keep the text as it is now as the file on the card: what DISCARD
 *        puts back.
 */
static void keep_original(void)
{
    tv.orig_len = text_buf_read(&tv_text.tb, 0u, tv_text.orig, TEXT_BUF_FILE_MAX);
}

/** @brief Open the keyboard, the cursor's row on the smaller screen. */
static void keyboard_open(void)
{
    ui_textkey_open_editor(&tv.kb, TV_KB);
    tv_clamp_top();
    show_cursor();
    ++tv.rev;
}

bool text_view_edit(void)
{
    if (tv.state != TEXT_VIEW_SHOWN || tv.edit_err != FM_OK || tv.edit) {
        return false;
    }
    keep_original();
    tv.edit = true;
    tv.note = TV_NOTE_NONE;
    s_keys.kst_cut = false;
    /* The cursor starts on the top row when it is off the screen. */
    int cell = 0;
    if (tv_cursor_at(&cell) < 0) {
        text_buf_set_cursor(&tv_text.tb, text_buf_line_start(&tv_text.tb, tv.top_line));
    }
    keyboard_open();
    return true;
}

/**
 * @brief Say why the buffer refused a key or a REVERT.
 * @param r  the buffer's answer
 */
static void refused(text_buf_err_t r)
{
    if (r == TEXT_BUF_TOO_MANY) {
        tv_say(TX_ED_LINES_FULL);
    } else if (r == TEXT_BUF_FULL || r == TEXT_BUF_TOO_LARGE) {
        tv_say(TX_ED_FULL);
    }
}

/**
 * @brief The text back as the file on the card; the editor stays on.
 *
 * The file passed the NUL test when it was opened, so it is put back
 * without it (text_buf_restore()).  Refused, the text stays as it is and
 * the note says why, as for a key the buffer refuses.
 *
 * @return true when the text is the file's again
 */
static bool discard(void)
{
    const text_buf_err_t err = text_buf_restore(&tv_text.tb, tv_text.orig, tv.orig_len);
    if (err != TEXT_BUF_OK) {
        refused(err);
        ++tv.rev;
        return false;
    }
    text_buf_set_cursor(&tv_text.tb, text_buf_line_start(&tv_text.tb, tv.top_line));
    tv_clamp_top();
    tv.note = TV_NOTE_NONE;
    s_keys.kst_cut = false;              /* the checksum line is back */
    s_keys.esc_edited = false;
    ++tv.rev;
    return true;
}

/** @brief The editor off, the viewer on the same text. */
static void edit_leave(void)
{
    ui_textkey_close(&tv.kb);
    tv.edit = false;
    tv.note = TV_NOTE_NONE;
    tv_clamp_top();
    ++tv.rev;
}

bool text_view_back(void)
{
    if (tv.ask != TEXT_VIEW_ASK_NONE) {
        tv.ask = TEXT_VIEW_ASK_NONE;          /* as STAY */
        ++tv.rev;
        return true;
    }
    if (tv.kb.open) {
        ui_textkey_close(&tv.kb);
        tv_clamp_top();
        ++tv.rev;
        return true;
    }
    if (!tv.edit) {
        return false;
    }
    if (tv.saving) {
        return true;                          /* the save finishes first */
    }
    if (text_buf_dirty(&tv_text.tb)) {
        tv.ask = TEXT_VIEW_ASK_BACK;
        ++tv.rev;
        return true;
    }
    edit_leave();
    return true;
}

void text_view_ask_open(void)
{
    text_view_cancel_press();
    ui_textkey_close(&tv.kb);
    tv_clamp_top();
    tv.ask = TEXT_VIEW_ASK_OPEN;
    ++tv.rev;
}

/**
 * @brief DISCARD on the question that shows.
 */
static void answer_discard(void)
{
    const text_view_ask_t ask = tv.ask;
    tv.ask = TEXT_VIEW_ASK_NONE;
    if (!discard()) {
        return;                     /* the editor stays, with the text */
    }
    if (ask == TEXT_VIEW_ASK_BACK) {
        edit_leave();
    } else if (ask == TEXT_VIEW_ASK_OPEN) {
        edit_leave();
        s_keys.leave = true;
    }
}

text_view_result_t tv_edit_take(void)
{
    if (s_keys.reload) {
        s_keys.reload = false;
        return TEXT_VIEW_RELOAD;
    }
    if (!s_keys.leave) {
        return TEXT_VIEW_NONE;
    }
    s_keys.leave = false;
    return TEXT_VIEW_LEAVE;
}

/* ------------------------------------------------------------- the keys */

/**
 * @brief A key's answer into the text.
 * @param r  the keyboard's answer
 */
static void key_acts(ui_textkey_result_t r)
{
    if (r == UI_TEXTKEY_NONE) {
        return;
    }
    if (r == UI_TEXTKEY_DONE) {
        tv_clamp_top();
        ++tv.rev;
        return;
    }
    if (tv.saving) {
        return;                     /* the text holds still while saved */
    }
    text_buf_err_t err = TEXT_BUF_OK;
    switch (r) {
    case UI_TEXTKEY_TYPED:
        err = text_buf_insert(&tv_text.tb, (uint8_t)tv.kb.typed);
        break;
    case UI_TEXTKEY_ENTER:
        err = text_buf_insert_eol(&tv_text.tb);
        break;
    case UI_TEXTKEY_BACKSPACE:
        (void)text_buf_delete_before(&tv_text.tb);
        break;
    case UI_TEXTKEY_LEFT:
        (void)text_buf_left(&tv_text.tb);
        break;
    case UI_TEXTKEY_RIGHT:
    default:
        (void)text_buf_right(&tv_text.tb);
        break;
    }
    if (err != TEXT_BUF_OK) {
        refused(err);
    } else {
        tv.note = TV_NOTE_NONE;
    }
    show_cursor();
    ++tv.rev;
}

/**
 * @brief An event on the question: STAY and DISCARD act on the release of
 *        the contact that pressed them, over them and within the slop.
 * @param e  the event
 */
static void question_event(const touch_event_t *e)
{
    const int x = e->point.x;
    const int y = e->point.y;
    if (e->type == TOUCH_EVENT_DOWN) {
        if (tv.tap_have && e->point.id != tv.tap_id) {
            return;
        }
        tv.tap_have = true;
        tv.tap_moved = false;
        tv.tap_id = e->point.id;
        tv.tap_x0 = e->point.x;
        tv.tap_y0 = e->point.y;
        const bool three = (tv.ask == TEXT_VIEW_ASK_CHANGED);
        tv.press = gfx_rect_contains(three ? TV_Q3_STAY : TV_Q_STAY, x, y)
                       ? TV_HIT_STAY
                   : gfx_rect_contains(three ? TV_Q3_READ : TV_Q_DISCARD, x, y)
                       ? TV_HIT_DISCARD
                       : TV_HIT_NONE;
        if (three && gfx_rect_contains(TV_Q3_OVER, x, y) && tv_over_live()) {
            tv.press = TV_HIT_OVERWRITE;
            ui_hold_begin(&tv.over, TX_HOLD_HINT_OVERWRITE);
        }
        return;
    }
    if (!tv.tap_have || e->point.id != tv.tap_id) {
        return;
    }
    const int dx = x - tv.tap_x0;
    const int dy = y - tv.tap_y0;
    if (dx > TV_SLOP || -dx > TV_SLOP || dy > TV_SLOP || -dy > TV_SLOP) {
        tv.tap_moved = true;
    }
    if (e->type != TOUCH_EVENT_UP) {
        /* Sliding off the hold abandons it, as on every held control. */
        if (tv.press == TV_HIT_OVERWRITE
            && !gfx_rect_contains(TV_Q3_OVER, x, y)
            && ui_hold_leave(&tv.over)) {
            tv.press = TV_HIT_NONE;
            tv.tap_have = false;
        }
        return;
    }
    const int hit = tv.press;
    tv.tap_have = false;
    tv.press = TV_HIT_NONE;
    if (hit == TV_HIT_OVERWRITE) {
        /* The hold acts when it completes; the release only ends it. */
        (void)ui_hold_end(&tv.over, e, TV_Q3_OVER);
        return;
    }
    if (!touch_event_is_tap_up(e) || tv.tap_moved) {
        return;
    }
    const bool three = (tv.ask == TEXT_VIEW_ASK_CHANGED);
    if (hit == TV_HIT_STAY
        && gfx_rect_contains(three ? TV_Q3_STAY : TV_Q_STAY, x, y)) {
        tv.ask = TEXT_VIEW_ASK_NONE;
        ++tv.rev;
    } else if (hit == TV_HIT_DISCARD && !tv.saving
               && gfx_rect_contains(three ? TV_Q3_READ : TV_Q_DISCARD, x, y)) {
        /* Shut while a save reads the text; text_view_saved() answers
         * the question when the save ends. */
        if (tv.ask == TEXT_VIEW_ASK_CHANGED) {
            tv.ask = TEXT_VIEW_ASK_NONE;    /* READ AGAIN: the host's */
            s_keys.reload = true;
            ++tv.rev;
        } else {
            answer_discard();
        }
    }
}

bool tv_edit_event(const touch_event_t *e)
{
    if (tv.ask != TEXT_VIEW_ASK_NONE) {
        question_event(e);
        return true;
    }
    if (!tv.kb.open) {
        return false;
    }
    const bool mine = (e->type == TOUCH_EVENT_DOWN)
                          ? gfx_rect_contains(TV_KB, e->point.x, e->point.y)
                          : (tv.kb.pressed >= 0
                             && e->point.id == tv.kb.press_id);
    if (!mine) {
        return false;
    }
    key_acts(ui_textkey_event(&tv.kb, e, NULL, 0u));
    return true;
}

void tv_edit_tap(int x, int y)
{
    tap_cursor(x, y);
}

static bool kst_cut(void);
static bool esc_edited(void);
static bool nul_ahead(void);

text_view_result_t tv_edit_button(int hit)
{
    switch (hit) {
    case TV_HIT_SMALL:                        /* SAVE */
        if (tv.saving) {
            return TEXT_VIEW_NONE;
        }
        if (!text_buf_dirty(&tv_text.tb)) {
            tv_say(TX_ED_NO_CHANGES);
            return TEXT_VIEW_NONE;
        }
        if (tv.save_err != FM_OK) {
            tv_say_err(tv.save_err);
            return TEXT_VIEW_NONE;
        }
        s_keys.kst_cut = kst_cut() || s_keys.kst_cut;   /* a refused SAVE cut it */
        s_keys.esc_edited = esc_edited() || s_keys.esc_edited;
        if (nul_ahead()) {
            tv_say(TX_ED_NUL_AHEAD);
            ++tv.rev;
            return TEXT_VIEW_NONE;
        }
        /* The text holds still from here, also while the host's save waits
         * for a request under way to end. */
        tv.saving = true;
        tv_say(TX_ED_SAVING);
        return TEXT_VIEW_SAVE;
    case TV_HIT_EDIT:                         /* REVERT */
        if (!tv.saving && text_buf_dirty(&tv_text.tb)) {
            tv.ask = TEXT_VIEW_ASK_REVERT;
            ++tv.rev;
        }
        return TEXT_VIEW_NONE;
    case TV_HIT_KEYS:
    default:
        keyboard_open();
        return TEXT_VIEW_NONE;
    }
}

/* -------------------------------------------------------------- the save */

/**
 * @brief Whether a line's first word, in any case, is @p word.
 * @param b    the line
 * @param len  its bytes
 * @param word the word, lower case
 * @return true when a line's first word, in any case, is @p word
 */
static bool line_word_is(const char *b, size_t len, const char *word)
{
    size_t at = 0u;
    size_t w = 0u;

    while (at < len && (b[at] == ' ' || b[at] == '\t')) {
        ++at;
    }
    for (; word[w] != '\0'; ++w, ++at) {
        if (at >= len || (b[at] | 0x20) != word[w]) {
            return false;
        }
    }
    return at == len || b[at] == ' ' || b[at] == '\t' || b[at] == '=' || b[at] == ':'
           || b[at] == '\r';
}

/**
 * @brief Whether a line holds nothing but blanks.
 * @param b   the line
 * @param len its bytes
 * @return true when a line holds nothing but blanks
 */
static bool line_blank(const char *b, size_t len)
{
    for (size_t i = 0u; i < len; ++i) {
        if (b[i] != ' ' && b[i] != '\t' && b[i] != '\r') {
            return false;
        }
    }
    return true;
}

/**
 * @brief An ESC settings file's checksum line goes and `edited` becomes its last
 *        line that is not blank (ew_file.h): lines a person added behind the checksum
 *        stay ahead of it.  A file cut at any byte has neither word and stays as it is.
 * @return true when the text is an ESC file that held either
 */
static bool esc_edited(void)
{
    static const char k_word[] = "edited";
    size_t len = 0u;
    const char *head = text_buf_line(&tv_text.tb, 0u, &len);
    const size_t hn = sizeof(k_esc_head) - 1u;

    if (head == NULL || len < hn || memcmp(head, k_esc_head, hn) != 0) {
        return false;
    }
    const size_t cur = text_buf_cursor(&tv_text.tb);
    size_t last = 0u;
    size_t marks = 0u;
    bool last_edited = false;

    for (size_t i = 1u; i < text_buf_lines(&tv_text.tb); ++i) {
        const char *b = text_buf_line(&tv_text.tb, i, &len);

        if (b == NULL || line_blank(b, len)) {
            continue;
        }
        const bool sum = line_word_is(b, len, "checksum");
        const bool ed = line_word_is(b, len, k_word);

        marks += sum || ed ? 1u : 0u;
        last = i;
        last_edited = ed;
    }
    if (marks == 0u) {
        return false;
    }
    if (marks == 1u && last_edited) {
        return true;
    }
    /* Every word out, from the bottom, so the lines above keep their numbers. */
    for (size_t i = last + 1u; i-- > 1u;) {
        const char *b = text_buf_line(&tv_text.tb, i, &len);

        if (b == NULL || (!line_word_is(b, len, "checksum")
                          && !line_word_is(b, len, k_word))) {
            continue;
        }
        const size_t end = text_buf_len(&tv_text.tb) - len;
        bool more = true;

        text_buf_set_cursor(&tv_text.tb, text_buf_line_start(&tv_text.tb, i));
        while (more && text_buf_len(&tv_text.tb) > end) {
            more = text_buf_delete_after(&tv_text.tb);
        }
        /* The line's own end, so no empty line stays where it was. */
        (void)text_buf_delete_after(&tv_text.tb);
    }
    /* Behind the last line that is left and is not blank. */
    size_t at = text_buf_lines(&tv_text.tb);

    while (at-- > 1u) {
        const char *b = text_buf_line(&tv_text.tb, at, &len);

        if (b != NULL && !line_blank(b, len)) {
            break;
        }
    }
    (void)text_buf_line(&tv_text.tb, at, &len);
    text_buf_set_cursor(&tv_text.tb, text_buf_line_start(&tv_text.tb, at) + len);
    (void)text_buf_insert_eol(&tv_text.tb);
    for (size_t k = 0u; k + 1u < sizeof(k_word); ++k) {
        (void)text_buf_insert(&tv_text.tb, (uint32_t)k_word[k]);
    }
    text_buf_set_cursor(&tv_text.tb, cur < text_buf_len(&tv_text.tb) ? cur : text_buf_len(&tv_text.tb));
    tv_clamp_top();
    return true;
}

/**
 * @brief Whether line @p line is a checksum line, by the programmer's own
 *        test (kst_file_checksum_line()).
 * @param line  the line
 * @return true for a checksum line
 */
static bool is_sum_line(size_t line)
{
    size_t len = 0u;
    const char *b = text_buf_line(&tv_text.tb, line, &len);
    return b != NULL && kst_file_checksum_line(b, len);
}

/**
 * @brief Take every checksum line out of a KST file, each with its line
 *        end: kst_file_parse() reads a file with one as VERIFIED.
 * @return true when the text is a KST file that held one
 */
static bool kst_cut(void)
{
    size_t len = 0u;
    const char *head = text_buf_line(&tv_text.tb, 0u, &len);
    const size_t hn = sizeof(k_kst_head) - 1u;
    if (head == NULL || len < hn || memcmp(head, k_kst_head, hn) != 0) {
        return false;
    }
    bool cut = false;
    size_t i = 1u;
    while (i < text_buf_lines(&tv_text.tb)) {
        if (!is_sum_line(i)) {
            ++i;
            continue;
        }
        const size_t lines = text_buf_lines(&tv_text.tb);
        const size_t from = text_buf_line_start(&tv_text.tb, i);
        const size_t to = (i + 1u < lines) ? text_buf_line_start(&tv_text.tb, i + 1u)
                                           : text_buf_len(&tv_text.tb);
        size_t cur = text_buf_cursor(&tv_text.tb);
        const size_t end = text_buf_len(&tv_text.tb) - (to - from);
        text_buf_set_cursor(&tv_text.tb, from);
        bool more = true;
        while (more && text_buf_len(&tv_text.tb) > end) {
            more = text_buf_delete_after(&tv_text.tb);   /* one unit a call */
        }
        cur = (cur >= to) ? cur - (to - from) : (cur > from) ? from : cur;
        text_buf_set_cursor(&tv_text.tb, cur);
        cut = true;
        if (!more) {
            break;                  /* nothing more to take: never spins */
        }
    }
    if (cut) {
        tv_clamp_top();
    }
    return cut;
}

bool tv_over_live(void)
{
    return tv.ask == TEXT_VIEW_ASK_CHANGED && tv.over_ok && !tv.saving
           && tv.save_err == FM_OK;
}

void text_view_offer_overwrite(bool can)
{
    tv.over_ok = can;
}

text_view_result_t text_view_tick(float dt_s)
{
    /* OVERWRITE's flash: the question closes as the hold fires, and the
     * button flashes where it was (text_view_render()). */
    const bool flashed = ui_hold_flashing(&tv.over);
    if (flashed) {
        ui_hold_flash_step(&tv.over, dt_s);
        ++tv.rev;
    }
    if (tv.press != TV_HIT_OVERWRITE) {
        return flashed ? TEXT_VIEW_CHANGED : TEXT_VIEW_NONE;
    }
    if (!tv_over_live()) {
        (void)ui_hold_left(&tv.over);    /* the question or the rule ended it */
        tv.press = TV_HIT_NONE;
        tv.tap_have = false;
        ++tv.rev;
        return TEXT_VIEW_CHANGED;
    }
    if (!ui_hold_tick(&tv.over, dt_s)) {
        return TEXT_VIEW_CHANGED;        /* the fill follows the hold */
    }
    ui_hold_spend(&tv.over);             /* its flash runs on */
    tv.press = TV_HIT_NONE;
    tv.tap_have = false;                 /* the release acts on nothing */
    tv.ask = TEXT_VIEW_ASK_NONE;
    ++tv.rev;
    return (tv_edit_button(TV_HIT_SMALL) == TEXT_VIEW_SAVE)
               ? TEXT_VIEW_OVERWRITE
               : TEXT_VIEW_CHANGED;
}

/**
 * @brief Whether the file as saved would hold a NUL in its first
 *        TEXT_BUF_PROBE bytes: FILES would not open it again.
 * @return true for such a text
 */
static bool nul_ahead(void)
{
    const size_t bom = text_buf_bom(&tv_text.tb) ? TEXT_BUF_BOM_LEN : 0u;
    const size_t len = text_buf_len(&tv_text.tb);
    const size_t n = (len < TEXT_BUF_PROBE - bom) ? len : TEXT_BUF_PROBE - bom;
    for (size_t i = 0u; i < n; ++i) {
        if (text_buf_byte(&tv_text.tb, i) == 0u) {
            return true;
        }
    }
    return false;
}

size_t text_view_save_len(void)
{
    /* The card's task reads the text while this task draws it: no line
     * read may move the gap from here on. */
    text_buf_settle(&tv_text.tb);
    tv.saving = true;
    tv_say(TX_ED_SAVING);
    return text_buf_size(&tv_text.tb);
}

size_t text_view_fill(void *ctx, uint64_t at, uint8_t *dst, size_t cap)
{
    (void)ctx;
    if (at >= (uint64_t)text_buf_size(&tv_text.tb)) {
        return 0u;
    }
    return text_buf_read(&tv_text.tb, (size_t)at, dst, cap);
}

text_view_result_t text_view_saved(fm_err_t err, bool stopped,
                                   bool restart)
{
    tv.saving = false;
    text_view_result_t out = TEXT_VIEW_NONE;
    if (err == FM_OK) {
        text_buf_saved(&tv_text.tb);
        tv.size = text_buf_size(&tv_text.tb);    /* the header: as saved */
        keep_original();
        tv_say(s_keys.kst_cut ? TX_ED_SAVED_KST
               : s_keys.esc_edited ? TX_ED_SAVED_EW
               : restart ? TX_ED_SAVED_ESC
                         : TX_ED_SAVED);
        s_keys.kst_cut = false;          /* a failed save keeps it for the next */
        s_keys.esc_edited = false;
        /* A question asked while it saved has no changes left to lose:
         * what it held goes on. */
        const text_view_ask_t ask = tv.ask;
        tv.ask = TEXT_VIEW_ASK_NONE;
        if (ask == TEXT_VIEW_ASK_OPEN) {
            edit_leave();
            out = TEXT_VIEW_LEAVE;
        } else if (ask == TEXT_VIEW_ASK_BACK) {
            edit_leave();
        }
    } else if (stopped && err == FM_ERR_ARMED) {
        tv_say(TX_FM_E_STOP_ARMED);
    } else if (stopped && err == FM_ERR_LOGGING) {
        tv_say(TX_FM_E_STOP_LOGGING);
    } else if (err == FM_ERR_CARD_GONE) {
        tv_say(TX_ED_NOT_SAVED_CARD);
    } else if (err == FM_ERR_CHANGED) {
        tv_say_err(err);
        if (tv.ask == TEXT_VIEW_ASK_NONE) {
            /* STAY, READ AGAIN, or OVERWRITE behind its hold */
            tv.ask = TEXT_VIEW_ASK_CHANGED;
        }
    } else {
        tv_say_err(err);
    }
    ++tv.rev;
    return out;
}

const char *text_view_note(char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return "";
    }
    out[0] = '\0';
    if (tv.note == TV_NOTE_ERR && tv.note_err == FM_ERR_EXISTS) {
        /* A save finds "<name>.NEW" there: a save cut short, kept. */
        char tmp[FM_NAME_BUF + 4];
        snprintf(tmp, sizeof(tmp), "%s.NEW", tv.name);
        files_err_text(FM_ERR_EXISTS, tmp, out, n);
    } else if (tv.note == TV_NOTE_ERR) {
        files_err_text(tv.note_err, tv.name, out, n);
    } else if (tv.note == TV_NOTE_TEXT) {
        /* Each format by its own ID, so tools/check_formats.py sees it. */
        if (tv.note_id == TX_ED_SAVED) {
            snprintf(out, n, TR(ED_SAVED), tv.name);
        } else if (tv.note_id == TX_ED_LINES_FULL) {
            snprintf(out, n, TR(ED_LINES_FULL), (unsigned)TEXT_BUF_ENDS_MAX);
        } else {
            snprintf(out, n, "%s", ui_tr(tv.note_id));
        }
    } else if (tv.edit && tv.save_err != FM_OK && text_buf_dirty(&tv_text.tb)) {
        files_err_text(tv.save_err, tv.name, out, n);   /* why SAVE is shut */
    }
    return out;
}
