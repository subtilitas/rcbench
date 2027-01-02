/**
 * @file
 * @brief A SERVO function screen's READY card and its ARM + START
 *        sequence.  See servo_ready_int.h for the layout.
 *
 * The card draws the rows the function gives (RUDDER AUTO's:
 * servo_rudder_auto_ready.c, TEST's: servo_test_ready.c, LIMIT RUN's:
 * servo_limit_ready.c, through one table of each function's calls) and
 * takes their taps.  A row's state holds 20 cells: a gate text longer
 * shows its tag (servo_ready_tag.c, ready_tag()), `YAW REFUSED` for
 * `IMU YAW DRIFTS: TURN IT, SET IMU AXIS X OR Y`, and keeps the whole text in the
 * row's `why` for the alert band and a tap.  The sequence is
 * servo_start_seq.h's steps done on the bench the way a finger does them:
 * PORT PWM on as OUTPUTS' segment sets it, PROG 5V on as its box's hold
 * asks it, the PD mini's output on as SUPPLY's OUTPUT ON, ARM as ARM's
 * hold.  A failure asks DISARM and every supply off and names the step
 * in the alert band; a leave ends the sequence and leaves the outputs to
 * the leave, which keeps the ports' 5V for another SERVO screen.
 *
 * It also draws the rail line under the card, what feeds the servo as
 * servo_power_view.c reads it (svs_feed_now()).
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "kst_panel.h"
#include "link_pages_prog.h"
#include "link_pages_status.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_registry.h"
#include "settings.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "start_clear.h"
#include "supply_refusal.h"
#include "supply_screen.h"
#include "ui_footer.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "wireless_srv.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/** @brief The card's inner column. */
#define RDY_X (RCARD_X + 12)
#define RDY_W (RCARD_W - 24) /**< Its width: 356px. */
#define DOT_DX 5 /**< The center's offset, px. */
/** @brief A tag's width past its text: the text's room each side and the
 *         slanted end, px. */
#define TAG_EXTRA (2 * READY_TAG_PAD + READY_TAG_SLANT)

_Static_assert(READY_ROW_Y + READY_ROWS_MAX * READY_ROW_H <= READY_RAIL_Y,
               "the rows end above the rail line");
_Static_assert(READY_RAIL_Y + 20 + 8 <= CARD_FLOOR,
               "the rail line ends inside the card");
_Static_assert(18 + READY_LABEL_W + READY_VALUE_W <= RDY_W,
               "the sign, the label and the value fit the column");
_Static_assert(18 + READY_LABEL_W + READY_TAG_GAP
                   + (READY_VALUE_W / SV_CELL) * SV_CELL + TAG_EXTRA
                   <= RDY_W,
               "a tag round a whole state stays clear of the labels");
_Static_assert(READY_VALUE_W / SV_CELL == READY_VALUE_CELLS,
               "a state's cells are its column's");

const char *ready_port_line(char *b, size_t n)
{
    const svs_told_t *told = svs_told();
    /* The PORT button's line, a local one in the row's cells: the button
     * names what is left out, the pin of a port whose pulse is off or the
     * last pins of the outputs. */
    const bool local = servo_node_target() == 0u;
    const bool warn =
        !local
            ? svs_port_line(b, n)
            : svs_target_line(b, n, told->drive_target, told->drive_pin,
                              told->drive_pwm,
                              told->pins, told->pin_proto, told->pins_known,
                              READY_VALUE_CELLS);
    if (!warn) {
        return NULL;
    }
    /* The bench's outputs with their pins not read: LIMIT RUN's gate
     * text, its tag on every card (servo_target_line()). */
    if (local && told->drive_target == 0u && !told->pins_known) {
        (void)ready_tag(TR(SV_TARGET_UNREAD), b, n);
        return TR(SV_TARGET_UNREAD);
    }
    return b;
}

/* ------------------------------------------------------------ the card */

/** @brief The card's and the sequence's state. */
typedef struct {
    servo_seq_t seq;        /**< ARM + START's steps                     */
    uint8_t stop_why;       /**< servo_test_abort_t that stopped them    */
    bool    stop_site;      /**< the failure's line names an error's site */
    servo_seq_need_t need;  /**< what the sequence under way needs        */
    int         pressed;    /**< the row a tap is on, -1 for none        */
    uint8_t     press_id;   /**< that contact's track id                 */
    uint32_t    drawn[2];   /**< ready_sig() as each buffer drew it      */
    const char *fail;       /**< the last failure's line, or NULL        */
    char        fail_buf[96]; /**< its text                              */
    uint32_t    fail_alert; /**< its band's number (ui_router_alert_number()),
                                 0 for none: a leave takes it back        */
    bool        clear_owed; /**< FAILSAFE CLEAR asked and not yet taken
                                 (servo_screen_take_clear())              */
} svs_ready_t;

/** @brief The one instance. */
static svs_ready_t s_rdy;

/** @brief The target a start hold, its steps or a run began on: what their
 *         ARMs and drives are for (svs_order_at()). */
typedef struct {
    order_target_t at; /**< the target                 */
    bool           on; /**< it is one under way        */
} order_state_t;

/** @brief The one instance. */
static order_state_t s_order;

void ready_reset(void)
{
    memset(&s_order, 0, sizeof(s_order));
    memset(&s_rdy, 0, sizeof(s_rdy));
    servo_seq_init(&s_rdy.seq);
    s_rdy.pressed = -1;
}

const servo_seq_t *svs_seq(void)
{
    return &s_rdy.seq;
}

const servo_seq_need_t *svs_seq_needs(void)
{
    return &s_rdy.need;
}

bool ready_pressed(void)
{
    return s_rdy.pressed >= 0;
}

bool ready_tag_pressed(void)
{
    return s_rdy.pressed == READY_PRESS_TAG;
}

void ready_press_tag(const touch_event_t *evt)
{
    if (s_rdy.pressed < 0 && !svs_press_held()) {
        s_rdy.pressed  = READY_PRESS_TAG;
        s_rdy.press_id = evt->point.id;
        ++s.ctrl_rev;
    }
}

bool ready_drawn(int buf, uint32_t sig)
{
    if (s_rdy.drawn[buf] == sig) {
        return false;
    }
    s_rdy.drawn[buf] = sig;
    return true;
}

void svs_seq_stop_at_site(bool site)
{
    s_rdy.stop_site = site;
}

bool svs_seq_stopped_at_site(void)
{
    return s_rdy.stop_site;
}

/** @brief What the card asks of a function: its rows, its first refusal
 *         and its row, a row's tap, what a text names when a step fails
 *         on it, the hold's press and drawing. */
typedef struct {
    int count;                               /**< its rows            */
    bool (*row)(int i, rdy_row_t *r);        /**< row @p i            */
    const char *(*blocked)(int *row);        /**< the first refusal   */
    void (*tap)(int i);                      /**< a tap on row @p i   */
    rdy_kind_t (*kind)(const char *why);     /**< what @p why names   */
    bool (*running)(void);                   /**< its run under way   */
    bool (*hold_down)(const touch_event_t *evt); /**< a DOWN on the hold */
    void (*draw_hold)(gfx_canvas_t *c);      /**< the hold drawn      */
} rdy_fn_t;

/**
 * @brief RUDDER AUTO's first refusal, as rdy_fn_t asks it.
 * @param row Receives the card's row of the refusal, RAR_COUNT for none.
 * @return The refusal's text; NULL when the hold may begin
 */
static const char *ra_blocked(int *row)
{
    rauto_row_t r = RAR_COUNT;
    const char *why = rauto_hold_blocked(&r);
    *row = (int)r;
    return why;
}

/**
 * @brief What a text of RUDDER AUTO's gate names.
 * @param why A text ra_blocked() returned.
 * @return What the text names
 */
static rdy_kind_t ra_kind(const char *why)
{
    switch (rauto_row_of(why)) {
    case RAR_SUPPLY: return RDY_K_SUPPLY;
    case RAR_PWM:    return RDY_K_PWM;
    case RAR_ARM:    return RDY_K_ARM;
    default:         return RDY_K_OTHER;
    }
}

/**
 * @brief LIMIT RUN's first refusal, as rdy_fn_t asks it.
 * @param row Receives the card's row of the refusal, LRR_COUNT for none.
 * @return The refusal's text; NULL when the hold may begin
 */
static const char *lr_blocked(int *row)
{
    limrun_row_t r = LRR_COUNT;
    const char *why = lim_hold_blocked(&r);
    *row = (int)r;
    return why;
}

/**
 * @brief TEST's first refusal, as rdy_fn_t asks it.
 * @param row Receives the card's row of the refusal, TRR_COUNT for none.
 * @return The refusal's text; NULL when the hold may begin
 */
static const char *te_blocked(int *row)
{
    test_row_t r = TRR_COUNT;
    const char *why = test_hold_blocked(&r);
    *row = (int)r;
    return why;
}

/** @brief What a text of TEST's gate names.  The steps switch the PD mini
 *         themselves, so its row names it whatever the hold switches.
 * @param why A text te_blocked() returned.
 * @return What the text names
 */
static rdy_kind_t te_kind(const char *why)
{
    switch (test_row_of(why)) {
    case TRR_PORT:
        /* The carrier's port is no part the steps switch. */
        return (why == ui_servo_str(SERVO_STR_START_PROG_STEPS))
                   ? RDY_K_OTHER : RDY_K_PWM;
    case TRR_PD:  return RDY_K_PD_MINI;
    case TRR_ARM: return RDY_K_ARM;
    default:      return RDY_K_OTHER;
    }
}

/**
 * @brief Whether RUDDER AUTO's run is under way.
 * @return true while RUDDER AUTO's run is under way
 */
static bool ra_running(void) { return svs_rauto_running(); }
/**
 * @brief Whether the limit run is under way.
 * @return true while the limit run is under way
 */
static bool lr_running(void) { return svs_lim_running(); }
/**
 * @brief Whether TEST's run is under way.
 * @return true while TEST's run is under way
 */
static bool te_running(void) { return svs_test_running(); }

/** @brief RUDDER AUTO's calls. */
static const rdy_fn_t k_rauto = {
    (int)RAR_COUNT, rauto_ready_row, ra_blocked, rauto_ready_tap, ra_kind,
    ra_running, rauto_down, rauto_draw_hold,
};
/** @brief TEST's calls. */
static const rdy_fn_t k_test = {
    (int)TRR_COUNT, test_ready_row, te_blocked, test_ready_tap, te_kind,
    te_running, test_hold_down, test_draw_hold,
};
/** @brief LIMIT RUN's calls. */
static const rdy_fn_t k_limrun = {
    (int)LRR_COUNT, lim_ready_row, lr_blocked, lim_ready_tap, lim_kind_of,
    lr_running, lim_hold_down, lim_draw_hold,
};

/** @brief The function shown's calls.  @return NULL without a card */
static const rdy_fn_t *fn_now(void)
{
    switch ((servo_fn_t)s.fn) {
    case SERVO_FN_RAUTO:  return &k_rauto;
    case SERVO_FN_TEST:   return &k_test;
    case SERVO_FN_LIMRUN: return &k_limrun;
    default:              return NULL;
    }
}

bool ready_shown(void)
{
    return fn_now() != NULL;
}

int ready_count(void)
{
    if (drive_shown()) {
        return drive_ready_count();
    }
    if (prog_ready_shown()) {
        return prog_ready_count();     /* KST's and HITEC's */
    }
    return ready_shown() ? fn_now()->count : 0;
}

bool ready_row(int i, rdy_row_t *r)
{
    if (drive_shown()) {
        return drive_ready_row(i, r);
    }
    if (prog_ready_shown()) {
        return prog_ready_row(i, r);
    }
    if (!ready_shown()) {
        return false;
    }
    return fn_now()->row(i, r);
}

int ready_rows(rdy_row_t *row)
{
    const int n = ready_count();
    for (int i = 0; i < n; ++i) {
        if (!ready_row(i, &row[i])) {
            return i;
        }
    }
    return n;
}

const char *ready_refusal(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return NULL;
    }
    if (drive_shown()) {
        int i = 0;
        const char *why = drive_hold_blocked(&i);
        rdy_row_t r;
        if (why == NULL || !drive_ready_row(i, &r)) {
            return NULL;
        }
        snprintf(buf, n, TR(RDY_BAND), r.label, why);
        return buf;
    }
    if (!ready_shown()) {
        return NULL;
    }
    int row = -1;
    const char *why = fn_now()->blocked(&row);
    if (why == NULL) {
        return NULL;
    }
    rdy_row_t r;
    if (!ready_row(row, &r)) {
        /* A refusal of no row (RUDDER AUTO's goals): the text alone. */
        snprintf(buf, n, "%s", why);
        return buf;
    }
    snprintf(buf, n, TR(RDY_BAND), r.label, why);
    return buf;
}

gfx_rect_t ready_hold_rect(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}

bool ready_hold_stops(void)
{
    return ready_shown() && (svs_seq_busy() || fn_now()->running());
}

bool ready_hold_down(const touch_event_t *evt)
{
    return ready_shown() && fn_now()->hold_down(evt);
}

void ready_draw_hold(gfx_canvas_t *c)
{
    if (ready_shown()) {
        fn_now()->draw_hold(c);
    }
}

gfx_rect_t ready_card_rect(void)
{
    /* LIVE, SWEEP and RUDDER: the title and the rows; their controls are
     * under them. */
    if (drive_shown()) {
        return (gfx_rect_t){ RCARD_X, RCARD_Y, RCARD_W,
                             (int16_t)(READY_ROW_Y + ready_count()
                                       * READY_ROW_H + 4 - RCARD_Y) };
    }
    return (gfx_rect_t){ RCARD_X, RCARD_Y, RCARD_W, RCARD_H };
}

gfx_rect_t ready_row_rect(int i)
{
    if (i < 0 || i >= READY_ROWS_MAX) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ RCARD_X + 4,
                         (int16_t)(READY_ROW_Y + i * READY_ROW_H),
                         RCARD_W - 8, READY_ROW_H };
}

/** @brief The rail line's top: under the buttons on LIVE, SWEEP and
 *         RUDDER.  @return its y in the body */
static int rail_y(void)
{
    return drive_shown() ? DRV_RAIL_Y : READY_RAIL_Y;
}

gfx_rect_t ready_rail_rect(void)
{
    /* Under the buttons the line keeps 4px above and none below: the
     * card's edge is 4px under it. */
    return (gfx_rect_t){ RDY_X, (int16_t)(rail_y() - 4), RDY_W,
                         (int16_t)(drive_shown() ? 24 : 28) };
}

/**
 * @brief A row's value as the card shows it: cut after its last whole
 *        word that fits @p cells, mid-word for a first word longer.  A
 *        tap on the row shows it whole.
 * @param value the row's value
 * @param cells the cells it may take
 * @param out receives the text
 * @param n @p out's size
 */
static void cut_value(const char *value, int cells, char *out, size_t n)
{
    size_t cut = gfx_text_prefix(value, cells);
    if (value[cut] != '\0') {
        size_t sp = cut;
        while (sp > 0u && value[sp] != ' ') {
            --sp;
        }
        cut = (sp > 0u) ? sp : cut;
    }
    snprintf(out, n, "%.*s", (int)cut, value);
}

/**
 * @brief ready_tag_left() for the rows as they were read.
 * @param row the rows, ready_rows()
 * @param n how many
 * @return its x, px
 */
static int tag_left(const rdy_row_t *row, int n)
{
    int widest = 0;
    for (int i = 0; i < n; ++i) {
        char v[64];
        cut_value(row[i].value, READY_VALUE_CELLS, v, sizeof(v));
        const int w = gfx_text_width(SV_FONT_LABEL, v, 1);
        widest = (w > widest) ? w : widest;
    }
    return RDY_X + RDY_W - TAG_EXTRA - widest;
}

int ready_tag_left(void)
{
    rdy_row_t row[READY_ROWS_MAX];
    const int n = ready_rows(row);
    return tag_left(row, n);
}

gfx_rect_t ready_tag_rect(int i)
{
    if (i < 0 || i >= ready_count()) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    const int x = ready_tag_left();
    const gfx_rect_t a = ready_row_rect(i);
    return (gfx_rect_t){ (int16_t)x,
                         (int16_t)(a.y + (READY_ROW_H - READY_TAG_H) / 2),
                         (int16_t)(RDY_X + RDY_W - x), READY_TAG_H };
}

/**
 * @brief A value's raised tag from @p x to the values' right edge, its
 *        right end slanted: the button fill, a lit top and left edge, a
 *        dark bottom edge, a dim edge along the slant and a 2px drop
 *        shadow down-right in the page's ground.
 * @param c the canvas
 * @param x its left edge
 * @param r its right edge
 * @param y its top
 * @param pressed lightens the fill, as a pressed button's
 */
void ready_draw_tag(gfx_canvas_t *c, int x, int r, int y, bool pressed)
{
    const int h = READY_TAG_H;
    const int k = READY_TAG_SLANT;
    gfx_fill_trapezoid(c, y + 2, h, x + 2, r + 2, x + 2, r + 2 - k,
                       ui_theme_color(UI_C_BG));
    gfx_fill_trapezoid(c, y, h, x, r, x, r - k, ui_theme_color(UI_C_GRID));
    gfx_color_t body = ui_theme_color(UI_C_PANEL_HI);
    if (pressed) {
        body = ui_press_fill(body);
    }
    gfx_fill_trapezoid(c, y, h, x + 1, r - 1, x + 1, r - 1 - k, body);
    const gfx_color_t lit = ui_theme_color(UI_C_BEVEL_LIT);
    gfx_hline(c, x, y, r - x, lit);
    gfx_vline(c, x, y, h - 1, lit);
    gfx_hline(c, x, y + h - 1, r - k - x, ui_theme_color(UI_C_BEVEL_DARK));
}

/**
 * @brief Row @p i drawn: its ground, sign, label and its value on a tag
 *        from @p left, the value cut to its 20 cells.
 * @param c the canvas
 * @param i its place
 * @param r the row
 * @param left the tags' shared left edge, tag_left()
 */
static void draw_row(gfx_canvas_t *c, int i, const rdy_row_t *r, int left)
{
    const gfx_rect_t a = ready_row_rect(i);
    gfx_fill_rect(c, a.x, a.y, a.w, a.h,
                  ui_theme_color(s_rdy.pressed == i ? UI_C_PANEL_HI
                                                    : UI_C_PANEL));
    const int ty = a.y + (READY_ROW_H - 20) / 2;
    ready_sign_draw(c, RDY_X + DOT_DX, a.y + READY_ROW_H / 2, r->st);
    gfx_text(c, RDY_X + 18, ty, r->label, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    ready_draw_tag(c, left, RDY_X + RDY_W,
                   a.y + (READY_ROW_H - READY_TAG_H) / 2, s_rdy.pressed == i);
    char v[64];
    cut_value(r->value, READY_VALUE_CELLS, v, sizeof(v));
    gfx_text(c, left + READY_TAG_PAD, ty, v, SV_FONT_LABEL,
             ui_theme_color((ui_color_id_t)ready_look(r->st)->value), 1);
}

/**
 * @brief The first line: white behind a cross while something is missing,
 *        so that it reads without its colour, red behind a bolt while
 *        the bench is ARMED, else the card's title tag.
 * @param c the canvas
 * @param row the rows, ready_rows()
 * @param n how many
 */
static void draw_head(gfx_canvas_t *c, const rdy_row_t *row, int n)
{
    ready_head_t h;
    char line[64];
    ready_head(row, n, &h);
    const bool missing = h.say == (uint8_t)READY_SAY_MISSING;
    if (missing) {
        ready_sign_draw(c, RDY_X + DOT_DX, READY_TITLE_Y + 10,
                        (uint8_t)RDY_BAD);
    }
    const bool armed = h.say == (uint8_t)READY_SAY_ARMED;
    if (armed) {
        ready_sign_draw(c, RDY_X + DOT_DX, READY_TITLE_Y + 10,
                        (uint8_t)RDY_LIVE);
    }
    const char *t = ready_head_text(&h, line, sizeof(line));
    if (!missing && !armed) {
        ui_panel_header(c, ready_card_rect(), t, ui_theme_color(UI_C_ACCENT));
        return;
    }
    /* No tag: the card's corner and its top edge, which the tag covered. */
    const gfx_rect_t a = { RCARD_X, RCARD_Y, RCARD_W, RCARD_H };
    const gfx_rect_t old = gfx_clip_get(c);
    gfx_clip_intersect(c, gfx_rect_make(a.x, a.y, a.w, UI_CHAMFER * 2));
    ui_card_corners(c, a);
    ui_card_frame(c, a, ui_theme_color(UI_C_EDGE), 1);
    gfx_clip_set(c, old);
    gfx_text(c, RDY_X + 18, READY_TITLE_Y, t, SV_FONT_LABEL,
             ui_theme_color(missing ? UI_C_TEXT : UI_C_DANGER), 1);
}

/* ------------------------------------------------------- the rail line */

void ready_render_rail(gfx_canvas_t *c)
{
    const gfx_rect_t a = ready_rail_rect();
    const int y = rail_y();
    gfx_fill_rect(c, a.x, a.y, a.w, a.h, ui_theme_color(UI_C_PANEL));
    svs_feed_t f;
    svs_feed_now(&f);
    char t[3][16];
    svs_feed_values(&f, t);
    gfx_text(c, RDY_X, y, f.name, SV_FONT_LABEL,
             ui_theme_color(UI_C_TEXT_DIM), 1);
    if (f.word != NULL) {
        gfx_text(c, RDY_X + gfx_text_width(SV_FONT_LABEL, f.name, 1) + SV_CELL,
                 y, f.word, SV_FONT_LABEL, ui_theme_color(UI_C_WARN), 1);
    }
    /* The amperes at the right edge, the volts two cells before them. */
    int x = RDY_X + RDY_W - gfx_text_width(SV_FONT_LABEL, t[1], 1);
    gfx_text(c, x, y, t[1], SV_FONT_LABEL, ui_theme_color(UI_C_CURR), 1);
    x -= gfx_text_width(SV_FONT_LABEL, t[0], 1) + 2 * SV_CELL;
    gfx_text(c, x, y, t[0], SV_FONT_LABEL, ui_theme_color(UI_C_VOLT), 1);
}

void ready_render(gfx_canvas_t *c)
{
    if (lk_shown()) {
        lk_render(c);
        return;
    }
    /* Its part of the output card, the card's cut corners left alone. */
    const gfx_rect_t a = ready_card_rect();
    const gfx_rect_t old = gfx_clip_get(c);
    gfx_clip_intersect(c, (gfx_rect_t){ (int16_t)(a.x + 1), (int16_t)(a.y + 1),
                                        (int16_t)(a.w - 2),
                                        (int16_t)(a.h - 2) });
    ui_card_clear(c, (gfx_rect_t){ RCARD_X, RCARD_Y, RCARD_W, RCARD_H },
                  ui_theme_color(UI_C_PANEL));
    gfx_clip_set(c, old);
    rdy_row_t row[READY_ROWS_MAX];
    const int n = ready_rows(row);
    draw_head(c, row, n);
    /* One left edge for every tag: the widest value's. */
    const int left = tag_left(row, n);
    for (int i = 0; i < n; ++i) {
        draw_row(c, i, &row[i], left);
    }
    /* KST and HITEC: the plot under their rows. */
    if (prog_ready_shown()) {
        svs_draw_power(c);
    }
    /* On LIVE, SWEEP and RUDDER the card's controls are under the rows
     * and the rail line is drawn with them. */
    if (!drive_shown()) {
        ready_render_rail(c);
    }
}

uint32_t ready_sig(void)
{
    uint32_t h = s.fn == SERVO_FN_RAUTO ? lk_sig() : GFX_KEY_SEED;
    rdy_row_t row[READY_ROWS_MAX];
    const int n = ready_rows(row);
    for (int i = 0; i < n; ++i) {
        const rdy_row_t *r = &row[i];
        h = gfx_key_word(h, r->st);
        h = gfx_key_text(h, r->value);
        h = gfx_key_text(h, r->label);
    }
    ready_head_t head;
    ready_head(row, n, &head);
    h = gfx_key_word(h, head.say);
    h = gfx_key_word(h, head.missing ^ (head.tap ? 0x100u : 0u));
    h = gfx_key_text(h, head.name);
    h = gfx_key_word(h, (uint32_t)(s_rdy.pressed + 1));
    return h;
}

bool ready_down(const touch_event_t *evt)
{
    if (evt == NULL
        || !(ready_shown() || drive_shown() || prog_ready_shown())
        || !gfx_rect_contains(ready_card_rect(), evt->point.x,
                              evt->point.y)) {
        return false;
    }
    if (lk_down(evt)) {
        return true;        /* TRAVEL USED in the card's place */
    }
    /* A stop counts on the press, whatever other fingers hold: KST's and
     * HITEC's supply row while it reads ON asks OFF at once. */
    if (prog_ready_shown()
        && prog_ready_stops_at(evt->point.x, evt->point.y)) {
        prog_ready_tap(prog_ready_at(PRR_SUPPLY));
        ++s.ctrl_rev;
        return true;
    }
    /* A row's fix opens a list, a warning or another screen: none under
     * a press held anywhere, whose release it would take. */
    if (s_rdy.pressed >= 0 || svs_press_held()) {
        return true;
    }
    for (int i = 0; i < ready_count(); ++i) {
        if (gfx_rect_contains(ready_row_rect(i), evt->point.x,
                              evt->point.y)) {
            s_rdy.pressed  = i;
            s_rdy.press_id = evt->point.id;
            ++s.ctrl_rev;
            break;
        }
    }
    return true;
}

bool ready_rest(const touch_event_t *evt)
{
    if (prog_write_rest(evt)) {
        return true;            /* KST's and HITEC's WRITE */
    }
    if (evt == NULL || s_rdy.pressed < 0
        || evt->point.id != s_rdy.press_id) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    const int i = s_rdy.pressed;
    s_rdy.pressed = -1;
    ++s.ctrl_rev;
    const gfx_rect_t at = (i == READY_PRESS_TAG) ? drive_tag_rect()
                                                 : ready_row_rect(i);
    if (!touch_event_is_tap_up(evt)
        || !gfx_rect_contains(at, evt->point.x, evt->point.y)) {
        return true;
    }
    /* A press that came down elsewhere while the finger was on the row
     * keeps its release: the fix opens nothing over it. */
    if (svs_press_held()) {
        ui_action_refused(TR(FOOT_PRESS_HELD));
    } else if (i == READY_PRESS_TAG) {
        drive_tag_tap();
    } else if (drive_shown()) {
        drive_ready_tap(i);
    } else if (prog_ready_shown()) {
        prog_ready_tap(i);
    } else if (ready_shown()) {
        fn_now()->tap(i);
    }
    return true;
}

void ready_cancel(void)
{
    prog_ready_reset();
    if (s_rdy.pressed >= 0) {
        s_rdy.pressed = -1;
        ++s.ctrl_rev;
    }
}

/* -------------------------------------------------------- the sequence */

servo_seq_need_t svs_seq_need(void)
{
    const svs_told_t *told = svs_told();
    servo_seq_need_t n;
    memset(&n, 0, sizeof(n));
    const int target = settings_get_int(SET_SERVO_TARGET);
    n.port_pwm = target >= 1 && target <= (int)LINK_PG_PORTS_MAX;
    n.prog_5v  = prog_choice_carrier() && prog_choice_port() != 0u
                 && prog5v_box_shown();
    /* The PD mini only where it is the rail's feed: on, or off on a rail
     * that reads no 3.0V.  One off beside a rail fed from elsewhere stays
     * off (on a PROG PORT the gate refuses it, SV_LIM_PROG_PD_OFF). */
    const bool pd_on = told->have_sup && told->sup.online && told->sup.output;
    const bool rail_live = told->have_win && told->win.voltage
                           && told->win.mean_mv
                                  >= (uint16_t)SERVO_LIMRUN_RAIL_MIN_MV;
    n.pd_mini  = lim_pd_feeds() && (pd_on || !rail_live);
    /* TEST's steps set the PD mini and switch its output themselves, at
     * each step's voltage: the hold switches only the port's pulse. */
    if (s.fn == SERVO_FN_TEST) {
        n.prog_5v = false;
        n.pd_mini = false;
    }
    /* A node port: no pulse, PROG 5V or PD mini to switch (the node's
     * rail and the port are SERVO NODE's), and ARMED after the node's
     * card (servo_node_runs.c). */
    if (nr_on()) {
        n.port_pwm = false;
        n.prog_5v  = false;
        n.pd_mini  = false;
        uint32_t stale = 0u;
        nr_times(&n.arm_ms, &stale);
    }
    /* A supply switched on: the INA3221's window under way still holds
     * the rail as it was, so the checks wait for one begun after it. */
    n.settle   = n.prog_5v || n.pd_mini;
    return n;
}

/**
 * @brief The part a refusal of the function shown names: the supply for a
 *        supply row's text, PORT PWM for its row's, ARM for ARM's.
 * @param why the refusal, or NULL
 * @return the part; SERVO_SEQ_PART_NONE for the step's own
 */
static servo_seq_part_t part_of(const char *why)
{
    if (why != NULL && drive_shown()) {
        return drive_part_of(why);
    }
    if (why == NULL || !ready_shown()) {
        return SERVO_SEQ_PART_NONE;
    }
    switch (fn_now()->kind(why)) {
    case RDY_K_SUPPLY:
        return s_rdy.need.prog_5v   ? SERVO_SEQ_PART_PROG_5V
               : s_rdy.need.pd_mini ? SERVO_SEQ_PART_PD_MINI
                                    : SERVO_SEQ_PART_NONE;
    case RDY_K_PD_MINI:
        return SERVO_SEQ_PART_PD_MINI;
    case RDY_K_PWM:
        return SERVO_SEQ_PART_PWM;
    case RDY_K_ARM:
        return SERVO_SEQ_PART_ARM;
    default:
        return SERVO_SEQ_PART_NONE;
    }
}

/**
 * @brief The time the sequence runs on: the screen's clock.
 * @return The screen's clock, ms
 */
static uint32_t seq_now(void)
{
    return svs_told()->now_ms;
}

/**
 * @brief The target as SERVO shows it now, with the node's board while its
 *        frame is current, and a programming port's GPIO as the bench's feed
 *        of the KST page names it.
 * @return The target.
 */
static order_target_t shown_now(void)
{
    const srv_view_t *v = wireless_srv_view();
    order_target_t at = servo_order_now(v != NULL && v->fresh ? v->f.board
                                                              : (uint8_t)0u);
    const kst_prog_feed_t *f = &kst_panel_model()->f;
    if (at.port != 0u && f->node == 0u
        && (f->port_pin_known & (1u << (at.port - 1u))) != 0u) {
        at.pin = f->port_pin[at.port - 1u];
    }
    return at;
}

void svs_order_follow(void)
{
    const bool busy = svs_arm_down() || test_hold_is_down() || svs_start_pending()
                      || svs_test_running()
                      || svs_lim_running()
                      || svs_rauto_running();
    if (busy && !s_order.on) {
        s_order.at = shown_now();
    }
    s_order.on = busy;
}

order_target_t svs_order_at(void)
{
    return s_order.on ? s_order.at : shown_now();
}

/* Every output the sequence may have switched, off; the bench to SAFE.
 * The run's own end does the same (ra_apply()). */
void svs_all_off(void)
{
    if (svs_arm_stops() || s.pending.kind == SERVO_CMD_ARM) {
        svs_ask_disarm();
    } else {
        post(SERVO_CMD_DISARM, 0);
    }
    ++s.arm_rev;
    svs_supplies_off();
}

/* The supplies the sequence may have switched on, off: the carrier's PROG
 * 5V and the PD mini's output; for LIMIT RUN and RUDDER AUTO on a node
 * port the node's SAFE, the port and the rail, and no local supply. */
void svs_supplies_off(void)
{
    if (nr_on() && (s.fn == SERVO_FN_LIMRUN || s.fn == SERVO_FN_RAUTO)) {
        svs_run_off();
        return;
    }
    if (prog5v_box_shown()
        && (prog5v_box_on() || s_rdy.need.prog_5v)) {
        prog5v_box_ask_off(PROG5V_BY_SERVO);
    }
    if (s_rdy.need.pd_mini || supply_screen_output_live()) {
        supply_screen_ask_off();
    }
}

/**
 * @brief The step a failure names, as its text.
 * @param p The step that failed.
 * @return Its name, shown as the failure's site
 */
static const char *part_name(servo_seq_part_t p)
{
    switch (p) {
    case SERVO_SEQ_PART_CLEAR:   return TR(SQ_CLEAR);
    case SERVO_SEQ_PART_PWM:     return TR(RDY_PWM);
    case SERVO_SEQ_PART_PROG_5V: return "PROG 5V";
    case SERVO_SEQ_PART_PD_MINI: return "PD MINI";
    case SERVO_SEQ_PART_ARM:     return TR(SQ_ARM);
    default:                     return "START";
    }
}

/**
 * @brief Whether the IOmcu does not trust the heartbeat: its STATUS bit
 *        LINK_FAULT_HEARTBEAT, as the band's FAULT 10.  No CLEAR lifts it.
 * @return true when the IOmcu does not trust the heartbeat
 */
static bool far_line_out(void)
{
    return (ui_router_status()->faults & (uint16_t)LINK_FAULT_HEARTBEAT)
           != 0u;
}

/**
 * @brief The failure's line and the band: `PROG 5V FAILED: NO READ-BACK
 *        IN 1000ms`, the caller's refusal, STOP, `FAILSAFE CLEAR FAILED:
 *        STILL LATCHED AFTER 500ms`, or for a supply in the IOmcu's
 *        failsafe the supply's own refusal text.
 * @param refused the caller's text that refused, or NULL
 */
static void name_failure(const char *refused)
{
    const servo_seq_part_t p = servo_seq_part(&s_rdy.seq);
    char cause[72];
    if (servo_seq_why(&s_rdy.seq) == SERVO_SEQ_WHY_FAILSAFE
        && p != SERVO_SEQ_PART_CLEAR) {
        /* The words the control task gives the IOmcu's refusal of the
         * supply's ON (supply_link_on_ended()). */
        snprintf(s_rdy.fail_buf, sizeof(s_rdy.fail_buf), "%s",
                 supply_refusal_pd(far_line_out()
                                       ? SUPPLY_LINK_SAY_HEARTBEAT
                                       : SUPPLY_LINK_SAY_FAILSAFE,
                                   settings_get_bool(SET_HW_STOP)));
        s_rdy.fail = s_rdy.fail_buf;
        ui_router_set_alert(s_rdy.fail);
        s_rdy.fail_alert = ui_router_alert_number();
        return;
    }
    switch (servo_seq_why(&s_rdy.seq)) {
    case SERVO_SEQ_WHY_FAILSAFE:
        snprintf(cause, sizeof(cause), TR(SQ_STILL_LATCHED),
                 (unsigned)SERVO_SEQ_CLEAR_MS);
        break;
    case SERVO_SEQ_WHY_TIMEOUT:
        if (p == SERVO_SEQ_PART_ARM) {
            snprintf(cause, sizeof(cause), TR(SQ_NOT_ARMED),
                     (unsigned)(s_rdy.need.arm_ms != 0u ? s_rdy.need.arm_ms
                                                        : SERVO_SEQ_ARMED_MS));
        } else {
            snprintf(cause, sizeof(cause), TR(SQ_NO_READBACK),
                     (unsigned)SERVO_SEQ_READBACK_MS);
        }
        break;
    case SERVO_SEQ_WHY_REFUSED:
        snprintf(cause, sizeof(cause), "%s",
                 refused != NULL ? refused : TR(RA_REFUSED));
        break;
    default:
        snprintf(cause, sizeof(cause), "%s", svs_error_cause());
        break;
    }
    snprintf(s_rdy.fail_buf, sizeof(s_rdy.fail_buf), TR(SQ_FAILED),
             part_name(p), cause);
    s_rdy.fail = s_rdy.fail_buf;
    ui_router_set_alert(s_rdy.fail);
    s_rdy.fail_alert = ui_router_alert_number();
}

/** @brief The failure's line and its band go: a screen left takes its
 *         steps' failure with it, and the next screen opens clean.  A band
 *         another alert replaced stays (ui_router_withdraw_alert()). */
static void drop_failure(void)
{
    s_rdy.fail = NULL;
    (void)ui_router_withdraw_alert(s_rdy.fail_alert);
    s_rdy.fail_alert = 0u;
}

/**
 * @brief What a step asked, done the way a finger does it.
 * @param d the asks
 * @param refused the caller's text that refused, for a failure's line
 */
static void apply(const servo_seq_do_t *d, const char *refused)
{
    if (d->clear) {
        s_rdy.clear_owed = true;
    }
    if (d->set_pwm && !target_locked_by_bench(SET_SERVO_PORT_PWM)) {
        svs_run_port_pwm();
    }
    if (d->p5_on) {
        prog5v_box_ask_on(PROG5V_BY_SERVO);
        ++s.power_rev;
    }
    /* Never past a standard servo's rating: that ON is the HV warning's
     * alone (TEST's check refuses the hold; the read-back then fails).
     * LIMIT RUN and RUDDER AUTO set the PD mini to 5.0V at the hold
     * (servo_run_supply.c). */
    if (d->pd_on && !hv_set_point()) {
        supply_screen_ask_on(SUPPLY_BY_SERVO);
        ++s.sup_rev;
    }
    if (d->arm) {
        post(SERVO_CMD_ARM, 0);
        ++s.arm_rev;
    }
    if (d->all_off) {
        s_rdy.clear_owed = false;
        start_clear_withdraw();     /* one still queued is not written */
        svs_all_off();
        name_failure(refused);
    }
    /* In this frame, whose commands go out after it. */
    test_tell();
    ++s.ctrl_rev;
}

/**
 * @brief Whether the IOmcu reports its failsafe latched: its STATUS bit
 *        LINK_FAULT_LINK_SILENT, as the band's FAULT 01.
 * @return true when the IOmcu reports its failsafe latched
 */
static bool far_latched(void)
{
    return (ui_router_status()->faults & (uint16_t)LINK_FAULT_LINK_SILENT)
           != 0u;
}

bool servo_screen_take_clear(void)
{
    const bool owed = s_rdy.clear_owed;
    s_rdy.clear_owed = false;
    return owed;
}

bool svs_seq_begin(void)
{
    if (svs_seq_busy()) {
        return false;
    }
    s_rdy.need = drive_shown() ? drive_seq_need() : svs_seq_need();
    /* The failsafe latched at the hold: the steps write CLEAR first, as
     * ARM does.  Not while the heartbeat is distrusted: ARM writes its
     * CLEAR only once the IOmcu trusts the line, and no CLEAR lifts that
     * fault. */
    s_rdy.need.clear = !nr_on() && far_latched() && !far_line_out();
    s_rdy.fail = NULL;
    s_rdy.clear_owed = false;
    if (!servo_seq_begin(&s_rdy.seq, &s_rdy.need, seq_now())) {
        return false;
    }
    ++s.ctrl_rev;
    ++s.arm_rev;
    return true;
}

/**
 * @brief Whether @p why is a gate text of the servo rail read low: under
 *        3.0V (SV_LIM_RAIL_LOW), or under the 4.8V a session asks
 *        (SV_LIM_PROG_RAIL).
 * @param why a gate text, or NULL
 * @return true when @p why is a gate text of the servo rail read low
 */
static bool rail_low_text(const char *why)
{
    return why != NULL
           && (why == TR(SV_LIM_RAIL_LOW) || why == TR(SV_LIM_PROG_RAIL));
}

bool svs_seq_rail_waits(const char *why)
{
    return rail_low_text(why) && svs_seq_busy() && s_rdy.need.settle
           && servo_seq_step_now(&s_rdy.seq) == SERVO_SEQ_READBACK;
}

bool svs_seq_frame(const char *refused)
{
    const svs_told_t *told = svs_told();
    if (!svs_seq_busy()) {
        return false;
    }
    srn_go_word();
    /* The PD mini was judged at the hold.  Until the steps ask its ON, a
     * rail fed from elsewhere since then refuses them, so the PD mini is
     * never switched on beside another supply. */
    if (refused == NULL && s_rdy.need.pd_mini
        && servo_seq_step_now(&s_rdy.seq) < SERVO_SEQ_READBACK
        && !(drive_shown() ? drive_seq_need() : svs_seq_need()).pd_mini) {
        refused = TR(RDY_FED_WHY);
    }
    /* The carrier's PROG 5V: an input gone low since the hold ends the
     * steps at once, up to and in the read-back, which would otherwise
     * judge a refusal only on its reading.  An ON asked goes off with the
     * rest. */
    const char *low = prog5v_box_input_why();
    if (low != NULL && s_rdy.need.prog_5v
        && servo_seq_step_now(&s_rdy.seq) <= SERVO_SEQ_READBACK) {
        servo_seq_do_t d;
        servo_seq_abort(&s_rdy.seq, SERVO_SEQ_WHY_REFUSED, &d);
        apply(&d, low);
        ++s.arm_rev;
        return false;
    }
    const servo_seq_in_t in = {
        .pwm_set = settings_get_bool(SET_SERVO_PORT_PWM),
        .pwm_on  = told->drive_pwm && !prog_reg_servo_holds(),
        .p5_on   = prog5v_box_on(),
        /* LIMIT RUN and RUDDER AUTO: on at the run's 5.0V. */
        .pd_on   = told->have_sup && told->sup.online && told->sup.output
                   && rsup_read_back(told->sup.set_v),
        .armed   = value_live(),
        .refused = refused != NULL,
        /* The supply reads back ON before its output has risen. */
        .rail_low = rail_low_text(refused),
        .refused_part = (uint8_t)part_of(refused),
        /* The latest window's start: the end it closed by, less its
         * length. */
        .reading = told->have_win && told->win.stamped && told->win.voltage,
        .reading_from_ms = told->win.taken_ms - (uint32_t)SENSE_LINK_WINDOW_MS,
        .latched = far_latched(),
        .line_out = far_line_out(),
    };
    const servo_seq_step_t was = servo_seq_step_now(&s_rdy.seq);
    servo_seq_do_t d;
    servo_seq_step(&s_rdy.seq, seq_now(), &in, &d);
    apply(&d, refused);
    if (servo_seq_step_now(&s_rdy.seq) != was) {
        ++s.arm_rev;
    }
    return d.start;
}

void svs_seq_started(bool ok, const char *why)
{
    servo_seq_do_t d;
    servo_seq_started(&s_rdy.seq, ok, &d);
    apply(&d, why);
    ++s.arm_rev;
}

void svs_seq_end(servo_test_abort_t why)
{
    if (!svs_seq_busy()) {
        if (why == SERVO_TEST_AB_LEFT) {
            drop_failure();         /* a screen entered again starts clean */
        }
        return;
    }
    servo_seq_do_t d;
    s_rdy.stop_why = (uint8_t)why;
    servo_seq_abort(&s_rdy.seq, SERVO_SEQ_WHY_STOP, &d);
    s_rdy.clear_owed = false;
    start_clear_withdraw();
    if (why == SERVO_TEST_AB_LEFT) {
        /* The leave switches the outputs itself: SAFE, and the ports' 5V
         * kept for another SERVO screen. */
        drop_failure();
        test_tell();
        ++s.arm_rev;
        return;
    }
    apply(&d, NULL);
    ++s.arm_rev;
}

bool svs_seq_busy(void)
{
    return servo_seq_busy(&s_rdy.seq);
}

/**
 * @brief The step under way, by name.
 * @param st The step.
 * @return Its name
 */
static const char *step_name(servo_seq_step_t st)
{
    switch (st) {
    case SERVO_SEQ_CLEAR:
        return TR(SQ_CLEAR);
    case SERVO_SEQ_PWM:
        return TR(RDY_PWM);
    case SERVO_SEQ_SUPPLY:
        return s_rdy.need.prog_5v ? "PROG 5V" : "PD MINI";
    case SERVO_SEQ_READBACK:
        return TR(SQ_READBACK);
    case SERVO_SEQ_ARM:
        return TR(SQ_ARM);
    default:
        return "START";
    }
}

const char *svs_seq_line(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const servo_seq_step_t st = servo_seq_step_now(&s_rdy.seq);
    if (st == SERVO_SEQ_IDLE) {
        return buf;
    }
    int count = 0;
    const int at = servo_seq_number(&s_rdy.need, st, &count);
    snprintf(buf, n, TR(SQ_LINE), (unsigned)at, (unsigned)count,
             step_name(st));
    return buf;
}

const char *svs_seq_label(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const servo_seq_step_t st = servo_seq_step_now(&s_rdy.seq);
    if (st != SERVO_SEQ_IDLE) {
        snprintf(buf, n, "%s ...", step_name(st));
    }
    return buf;
}

const char *svs_seq_failure(void)
{
    return s_rdy.fail;
}

servo_test_abort_t svs_seq_stop_why(void)
{
    return (servo_test_abort_t)s_rdy.stop_why;
}
