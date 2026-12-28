/**
 * @file
 * @brief The SERVO hub: PLANE's wide tile, a tile for each function screen,
 * and the footer with the servo profile's SETTINGS list.
 *
 * PLANE's tile (plane_screen.h), 1004 x 96px, stands across the top at
 * y 70 on the panel.  Under it eight tiles of 328 x 96px at x 10, 348 and
 * 686, y 176, 282 and 388, in the order of use: LIVE, SWEEP, TEST, then LIMIT RUN,
 * RUDDER, RUDDER AUTO, then KST and HITEC; the ninth is SERVO NODE
 * (srvn_screen.h), with the bound node's name and its link word as its
 * line, grey with NO SERVO NODE BOUND while SETUP has none.  A
 * tile shows its function's name and a line of at most 31 cells of 10 x 20.
 * KST's and HITEC's tile is grey while the IOmcu does not report the
 * capability their port needs, or while the other programmer holds the
 * port (prog_reg_state()); a tap on a grey tile names the reason in the
 * alert band and opens nothing.
 *
 * The footer: SERVO with the port line under it -- what the tester drives,
 * in the warning colour with no target -- the middle slot empty, the hub
 * driving nothing, and SETTINGS, which opens the profile's list
 * (servo_lists.c).  The profile's editors open over the list's left part,
 * as on a function screen.
 *
 * The hub keeps the bench SAFE: a function screen's leave disarms it.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "hitec_panel.h"
#include "kst_panel.h"
#include "plane_ctl.h"
#include "plane_screen.h"
#include "prog_registry.h"
#include "settings.h"
#include "srvn_screen.h"
#include "wireless_srv.h"
#include "ui_footer.h"
#include "ui_help.h"
#include "ui_icons.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_screen_test.h"

/** @brief The hub's grid: PLANE's tile across the top, SETUP's 3 columns
 *         (settings_screen_int.h) under it. */
#define HUB_M  10   /**< the margin around and between tiles, px */
#define HUB_TW 328  /**< a tile's width, px */
#define HUB_TH 96   /**< a tile's height, px */
#define HUB_P  (HUB_TH + HUB_M) /**< the rows' pitch, px */
#define HUB_ICON 32    /**< the icon box's side, px */
#define HUB_NAME_DY 18 /**< the name's top, px */
#define HUB_LINE_DY 58 /**< the line's top, px */
/** @brief The tiles shown: eight of the nine slots. */
#define HUB_TILES SERVO_HUB_TILES
_Static_assert(HUB_TILES == SERVO_FN_COUNT - 1, "a tile per function");

_Static_assert(3 * HUB_TW + 4 * HUB_M == W, "three tiles fill the width");
_Static_assert(HUB_M + 4 * HUB_P - HUB_M <= UI_FOOTER_FLOOR,
               "the fourth row ends above the footer");

/** @brief Each tile's line, LIVE first; TEST's is its steps
 *         (servo_hub_tile_line()). */
static const ui_text_id_t k_line[HUB_TILES] = {
    TX_SVH_LIVE_LINE,   TX_SVH_SWEEP_LINE,  TX_COUNT,
    TX_SVH_LIMRUN_LINE, TX_SVH_RUDDER_LINE, TX_SVH_RAUTO_LINE,
    TX_SVH_KST_LINE,    TX_SVH_HITEC_LINE,
};

/** @brief Each tile's icon, LIVE first. */
static void (*const k_icon[HUB_TILES])(gfx_canvas_t *, int, int, int,
                                       gfx_color_t) = {
    ui_icon_servo, ui_icon_chart, ui_icon_list,  ui_icon_sliders,
    ui_icon_servo, ui_icon_record, ui_icon_chip, ui_icon_chip,
};

gfx_rect_t servo_hub_tile_rect(int i)
{
    if (i == SERVO_HUB_PLANE_TILE) {
        return (gfx_rect_t){ HUB_M, HUB_M, W - 2 * HUB_M, HUB_TH };
    }
    if (i < 0 || i > SERVO_HUB_NODE_TILE) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(HUB_M + (i % 3) * (HUB_TW + HUB_M)),
                         (int16_t)(HUB_M + (1 + i / 3) * HUB_P),
                         HUB_TW, HUB_TH };
}

/**
 * @brief The registry's row of @p fn's programmer.
 * @param fn  KST or HITEC.
 * @param out Takes the row's index.
 * @return false for every other function, or with no such row.
 */
static bool prog_row_of(servo_fn_t fn, size_t *out)
{
    const prog_page_set_t *want = (fn == SERVO_FN_KST) ? &kst_panel_pages
                                  : (fn == SERVO_FN_HITEC)
                                      ? &hitec_panel_pages
                                      : NULL;
    size_t n = 0;
    const prog_reg_row_t *rows = prog_registry(&n);
    for (size_t i = 0; want != NULL && i < n; ++i) {
        if (rows[i].page_set == want) {
            *out = i;
            return true;
        }
    }
    return false;
}

bool servo_hub_tile_refused(int i, char *why, size_t n)
{
    if (why != NULL && n > 0u) {
        why[0] = '\0';
    }
    size_t row = 0;
    if (i < 0 || i >= HUB_TILES || !prog_row_of((servo_fn_t)(i + 1), &row)) {
        return false;
    }
    size_t count = 0;
    const prog_reg_row_t *rows = prog_registry(&count);
    const uint16_t caps = ui_router_status()->capabilities;
    if (prog_reg_state(rows, count, row, caps) == PROG_ROW_LIVE) {
        return false;
    }
    char line[64];
    (void)prog_reg_detail(rows, count, row, caps, line, sizeof(line));
    if (why != NULL && n > 0u) {
        snprintf(why, n, "%s", line);
    }
    return true;
}

const char *servo_hub_tile_line(int i, char *buf, size_t n)
{
    if (i < 0 || i >= HUB_TILES) {
        return "";
    }
    if (i + 1 != (int)SERVO_FN_TEST) {
        return ui_tr(k_line[i]);
    }
    if (buf == NULL || n == 0u) {
        return "";
    }
    float v[SERVO_TEST_STEPS_MAX];
    const uint8_t k = test_steps(v);
    const bool bo = settings_get_bool(SET_SERVO_BROWNOUT);
    if (k == 0u && !bo) {
        snprintf(buf, n, "%s", ui_servo_str(SERVO_STR_START_NO_STEPS));
    } else {
        test_steps_text(buf, n, v, k, bo);
    }
    return buf;
}

/** @brief What a tile shows. */
typedef struct {
    void (*icon)(gfx_canvas_t *, int, int, int, gfx_color_t); /**< icon */
    const char *name;     /**< the name                                 */
    const char *line;     /**< the line under it                        */
    gfx_color_t line_ink; /**< the line's colour                        */
    bool        grey;     /**< it opens nothing now                     */
    bool        on;       /**< the line says an output is on: the bolt  */
} tile_face_t;

/**
 * @brief Tile @p i's face: the icon left of the name, the line under both.
 * @param c the canvas
 * @param i the tile
 * @param t what it shows
 */
static void draw_face(gfx_canvas_t *c, int i, const tile_face_t *t)
{
    const gfx_rect_t r = servo_hub_tile_rect(i);
    const bool down = s.fp_pressed == FP_TILE && s.fp_tile == i;
    ui_key_face(c, r, t->grey ? ui_button_off_fill()
                      : down  ? ui_theme_color(UI_C_PANEL_HI)
                              : ui_theme_color(UI_C_PANEL),
                ui_theme_color(UI_C_EDGE));
    const int nw = gfx_text_width(&gfx_font_12x24, t->name, 1);
    const int x = r.x + (r.w - nw - HUB_ICON - HUB_M) / 2;
    t->icon(c, x + HUB_ICON / 2, r.y + HUB_NAME_DY + 12, HUB_ICON,
            t->grey ? ui_theme_color(UI_C_TEXT_OFF)
                    : ui_theme_color(UI_C_ACCENT));
    const gfx_rect_t inner = { (int16_t)(r.x + 8), r.y, (int16_t)(r.w - 16),
                               r.h };
    const gfx_rect_t saved = gfx_clip_get(c);
    gfx_clip_intersect(c, inner);
    gfx_text_in(c, (gfx_rect_t){ (int16_t)(x + HUB_ICON + HUB_M),
                                 (int16_t)(r.y + HUB_NAME_DY), (int16_t)nw,
                                 24 },
                t->name, &gfx_font_12x24,
                t->grey ? ui_theme_color(UI_C_TEXT_OFF)
                        : ui_theme_color(UI_C_TEXT), 1, GFX_ALIGN_LEFT);
    const gfx_rect_t lr = { inner.x, (int16_t)(r.y + HUB_LINE_DY), inner.w,
                            20 };
    const int room = inner.w - (t->on ? UI_BOLT_W : 0);
    const gfx_font_t *lf = gfx_text_width(SV_FONT_LABEL, t->line, 1) <= room
                               ? SV_FONT_LABEL : &gfx_font_8x16;
    if (t->on) {
        ui_text_on_in(c, lr, t->line, lf, GFX_ALIGN_CENTER);
    } else {
        ui_text_star_in(c, lr, t->line, lf, t->line_ink, GFX_ALIGN_CENTER);
    }
    c->clip = saved;
}

/**
 * @brief Tile @p i, grey with the reason as its line while its function is
 *        refused.
 * @param c the canvas
 * @param i the tile
 */
static void draw_tile(gfx_canvas_t *c, int i)
{
    char why[64], line[48];
    const bool refused = servo_hub_tile_refused(i, why, sizeof(why));
    const tile_face_t t = {
        .icon = k_icon[i],
        .name = svs_fn_name((servo_fn_t)(i + 1)),
        .line = refused ? why : servo_hub_tile_line(i, line, sizeof(line)),
        .line_ink = refused ? ui_theme_color(UI_C_WARN)
                            : ui_theme_color(UI_C_TEXT_DIM),
        .grey = refused,
    };
    draw_face(c, i, &t);
}

/** @brief PLANE's tile (plane_screen.h), NOT SAVED on it while the plane held
 *         has changes the card does not have.  @param c The canvas. */
static void draw_plane_tile(gfx_canvas_t *c)
{
    const bool open = plane_ctl_dirty();
    char s_open[48];
    (void)snprintf(s_open, sizeof(s_open), UI_STAR "%s", TR(SVH_PLANE_OPEN));
    const tile_face_t t = {
        .icon = ui_icon_plane, .name = plane_screen_name(),
        .line = open ? s_open : TR(SVH_PLANE_LINE),
        .line_ink = ui_theme_color(open ? UI_C_TEXT : UI_C_TEXT_DIM),
        .grey = false,
    };
    draw_face(c, SERVO_HUB_PLANE_TILE, &t);
}

const char *servo_hub_node_line(char *buf, size_t n, bool *grey,
                                gfx_color_t *ink)
{
    gfx_color_t col = ui_theme_color(UI_C_TEXT_DIM);
    const char *name = settings_text(SET_TEXT_SNODE_NAME);
    const bool none = !settings_get_bool(SET_SNODE_EN)
                      || settings_text(SET_TEXT_SNODE_ADDR)[0] == '\0';
    if (grey != NULL) {
        *grey = none;
    }
    if (buf == NULL || n == 0u) {
        return "";
    }
    if (none) {
        snprintf(buf, n, "%s", ui_tr(TX_SVN_TILE_NONE));
        col = ui_theme_color(UI_C_WARN);
    } else {
        char word[32];
        (void)wireless_pane_srv_word(srvn_screen_view(), word, sizeof(word), &col);
        /* The name goes where both do not fit the tile in the small face:
         * the word says what is wrong. */
        snprintf(buf, n, "%s %s", name[0] != '\0' ? name : "", word);
        if (gfx_text_width(&gfx_font_8x16, buf, 1)
            > servo_hub_tile_rect(SERVO_HUB_NODE_TILE).w - 16) {
            snprintf(buf, n, "%s", word);
        }
    }
    if (ink != NULL) {
        *ink = col;
    }
    return buf;
}

/**
 * @brief SERVO NODE's tile: the hub's look, grey with NO SERVO NODE BOUND
 *        while none is bound or SETUP has it OFF.
 * @param c the canvas
 */
static void draw_node_tile(gfx_canvas_t *c)
{
    char line[64];
    tile_face_t t = { .icon = ui_icon_chart, .name = srvn_screen_name(),
                      .grey = true };
    t.line = servo_hub_node_line(line, sizeof(line), &t.grey, &t.line_ink);
    t.on = !t.grey && wireless_srv_word_on(srvn_screen_view());
    draw_face(c, SERVO_HUB_NODE_TILE, &t);
}

/**
 * @brief What the hub shows, as one number: a change repaints it.
 * @return the signature
 */
static uint32_t hub_sig(void)
{
    const svs_told_t *told = svs_told();
    uint32_t sig = s.fp_rev * 2654435761u;
    sig = sig * 31u + s.ctrl_rev;
    sig = sig * 31u + (uint32_t)told->drive_target * 257u + told->drive_pin
          + (told->drive_pwm ? 65536u : 0u) + (uint32_t)told->pins
          + (uint32_t)told->pin_proto * 4099u;
    sig = sig * 31u + ui_router_status()->capabilities;
    sig = sig * 31u + (prog_reg_servo_holds() ? 1u : 0u);
    sig = sig * 31u + (told->pins_known ? 1u : 0u);
    sig = sig * 31u + (plane_ctl_dirty() ? 1u : 0u);
    sig = sig * 31u + foot_sig();
    char node[64];
    bool grey = true;
    (void)servo_hub_node_line(node, sizeof(node), &grey, NULL);
    for (const char *p = node; *p != '\0'; ++p) {
        sig = sig * 31u + (uint8_t)*p;
    }
    /* TEST's line: its steps, HV SERVO and BROWN-OUT. */
    float v[SERVO_TEST_STEPS_MAX];
    const uint8_t k = test_steps(v);
    sig = sig * 31u + k + (s.test_hv ? 16u : 0u)
          + (settings_get_bool(SET_SERVO_BROWNOUT) ? 32u : 0u);
    for (uint8_t j = 0; j < k; ++j) {
        sig = sig * 31u + (uint32_t)lroundf(v[j] * 10.0f);
    }
    return sig;
}

/** @brief What the hub drew last, per buffer: hub_sig(), or the count of the
 *         panel or the list over it. */
static uint32_t s_drawn[2];

void hub_invalidate(void)
{
    s_drawn[0] = s_drawn[1] = UINT32_MAX;
}

void hub_render(gfx_canvas_t *c, int buf)
{
    if (modal_open()) {
        /* A profile editor over the list's left part: the keypad, the
         * choice list, the warning. */
        const uint32_t rev = s.ctrl_rev + s.kp.revision + s.tk.revision
                             + s.warn.rev + s.ask.rev + 0x5a5a5a5au;
        if (s_drawn[buf] != rev) {
            s_drawn[buf] = rev;
            gfx_clear(c, ui_theme_color(UI_C_BG));
            draw_overlay(c);
        }
        return;
    }
    if (svs_list_shown()) {
        const uint32_t rev = s.sl_rev + s.sl.kp.revision + s.sl.tk.revision
                             + s.ctrl_rev + 0x3c3c3c3cu;
        if (s_drawn[buf] != rev) {
            s_drawn[buf] = rev;
            ui_setlist_render(&s.sl, c);
        }
    } else {
        const uint32_t rev = hub_sig();
        const bool stood = svs_buffer_mark(buf);
        if (s_drawn[buf] != rev || !stood) {
            s_drawn[buf] = rev;
            gfx_clear(c, ui_theme_color(UI_C_BG));
            for (int i = 0; i < HUB_TILES; ++i) {
                draw_tile(c, i);
            }
            draw_node_tile(c);
            draw_plane_tile(c);
            draw_footer(c);
        }
    }
    /* The profile warning closes as its hold fires: HOLD TO APPLY flashes
     * where it was until the flash ends and the hub repaints whole. */
    if (!s.warn.open && ui_hold_flashing(&s.warn.hold)) {
        const gfx_rect_t saved = gfx_clip_get(c);
        gfx_clip_intersect(c, warn_apply_rect());
        draw_warn_apply(c);
        c->clip = saved;
        s_drawn[buf] = 0u;
    }
}

/**
 * @brief The tile under a point.
 * @param x the point's x @param y its y
 * @return the tile, -1 off every tile
 */
static int tile_at(int x, int y)
{
    for (int i = 0; i <= SERVO_HUB_PLANE_TILE; ++i) {
        if (gfx_rect_contains(servo_hub_tile_rect(i), x, y)) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief A tap released on tile @p i: its function screen, or the reason
 *        it is grey in the alert band.
 * @param i the tile
 */
static void tile_open(int i)
{
    char why[64];
    if (i == SERVO_HUB_PLANE_TILE) {
        ui_router_goto(SCREEN_PLANE);
        return;
    }
    if (i == SERVO_HUB_NODE_TILE) {
        bool grey = true;
        (void)servo_hub_node_line(why, sizeof(why), &grey, NULL);
        if (grey) {
            ui_action_refused(ui_tr(TX_SVN_NO_NODE));
        } else {
            ui_router_goto(SCREEN_SERVO_NODE);
        }
        return;
    }
    if (servo_hub_tile_refused(i, why, sizeof(why))) {
        ui_action_refused(why);
        return;
    }
    if (i < 0 || i + 1 >= (int)SERVO_FN_COUNT) {
        return;   /* no function behind it */
    }
    ui_router_goto(servo_fn_screen_id((servo_fn_t)(i + 1)));
}

void hub_event(const touch_event_t *evt)
{
    const int x = evt->point.x, y = evt->point.y;
    /* A profile editor over the left part: as on a function screen. */
    if (s.ov_have && evt->point.id == s.ov_id
        && evt->type != TOUCH_EVENT_DOWN) {
        ov_rest(evt);
        return;
    }
    if (modal_open()) {
        if (evt->type == TOUCH_EVENT_DOWN && !s.ov_have
            && gfx_rect_contains(overlay_area(), x, y)) {
            ov_down(evt);
        }
        return;
    }
    if (svs_list_shown()) {
        ui_setlist_event(&s.sl, evt);
        return;
    }
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (s.fp_pressed != FP_NONE) {
            return;             /* one contact at a time */
        }
        const int t = tile_at(x, y);
        if (t >= 0) {
            s.fp_pressed = FP_TILE;
            s.fp_tile = (int16_t)t;
        } else if (gfx_rect_contains(ui_footer_rect(UI_FOOTER_SETTINGS), x,
                                     y)) {
            s.fp_pressed = FP_SETTINGS;
        } else {
            return;
        }
        s.fp_id = evt->point.id;
        ++s.fp_rev;
        return;
    }
    if (s.fp_pressed == FP_NONE || evt->point.id != s.fp_id
        || evt->type != TOUCH_EVENT_UP) {
        return;
    }
    const uint8_t was = s.fp_pressed;
    const int tile = s.fp_tile;
    s.fp_pressed = FP_NONE;
    s.fp_tile = -1;
    ++s.fp_rev;
    if (!touch_event_is_tap_up(evt)) {
        return;
    }
    if (was == FP_TILE && tile_at(x, y) == tile) {
        tile_open(tile);
    } else if (was == FP_SETTINGS
               && gfx_rect_contains(ui_footer_rect(UI_FOOTER_SETTINGS), x,
                                    y)) {
        svs_list_open();
    }
}

bool servo_hub_focus(ui_focus_list_t *out)
{
    if (out == NULL || s.fn != SERVO_FN_HUB || modal_open() || s.ov_have) {
        return false;
    }
    if (svs_list_shown()) {
        out->list = 0x5348u;
        return ui_focus_add_setlist(out, &s.sl);
    }
    out->list = 0x5354u;
    (void)ui_focus_add(out, servo_hub_tile_rect(SERVO_HUB_PLANE_TILE),
                       plane_screen_name());
    for (int i = 0; i < HUB_TILES; ++i) {
        (void)ui_focus_add(out, servo_hub_tile_rect(i),
                           svs_fn_name((servo_fn_t)(i + 1)));
    }
    (void)ui_focus_add(out, servo_hub_tile_rect(SERVO_HUB_NODE_TILE),
                       srvn_screen_name());
    (void)ui_focus_add(out, ui_footer_rect(UI_FOOTER_SETTINGS),
                       TR(FOOT_SETTINGS));
    return true;
}

/* ------------------------------------------------------------ the guide */

/** @brief The tiles' page: the dock on the right over the third column,
 *         the first column's tiles and the port line in view.
 *  @param p The page. */
static void page_tiles(ui_help_page_t *p)
{
    p->title = TX_HG_SVH_TITLE_TILES;
    p->side = UI_HELP_DOCK_RIGHT;
    p->armed_ok = true;
    (void)ui_help_add(p, svs_fn_name(SERVO_FN_LIVE), TX_HG_SVH_DRIVE,
                      servo_hub_tile_rect(0));
    (void)ui_help_add(p, svs_fn_name(SERVO_FN_LIMRUN), TX_HG_SVH_MEASURE,
                      servo_hub_tile_rect(3));
    (void)ui_help_add(p, svs_fn_name(SERVO_FN_RUDDER), TX_HG_SVH_SURFACE,
                      servo_hub_tile_rect(4));
    (void)ui_help_add(p, svs_fn_name(SERVO_FN_KST), TX_HG_SVH_PROGRAM,
                      servo_hub_tile_rect(6));
    (void)ui_help_add(p, "SERVO", TX_HG_SVH_PORT,
                      ui_footer_rect(UI_FOOTER_NAME));
}

/** @brief The second page: PLANE, a tile's states and SETTINGS, the dock on
 *         the left; of PLANE's wide tile the part right of the dock.
 *  @param p The page. */
static void page_footer(ui_help_page_t *p)
{
    p->title = TX_HG_SVH_TITLE_FOOTER;
    p->side = UI_HELP_DOCK_LEFT;
    p->armed_ok = true;
    gfx_rect_t wide = servo_hub_tile_rect(SERVO_HUB_PLANE_TILE);
    const gfx_rect_t last = servo_hub_tile_rect(2);
    wide.w = (int16_t)(last.x + last.w - servo_hub_tile_rect(1).x);
    wide.x = servo_hub_tile_rect(1).x;
    (void)ui_help_add(p, plane_screen_name(), TX_HG_SVH_PLANE, wide);
    (void)ui_help_add(p, TR(HG_SVH_TILE_NAME), TX_HG_SVH_TILE,
                      servo_hub_tile_rect(5));
    (void)ui_help_add(p, TR(FOOT_SETTINGS), TX_HG_SVH_SETTINGS,
                      ui_footer_rect(UI_FOOTER_SETTINGS));
}

int hub_help_count(void)
{
    if (modal_open()) {
        return 0;
    }
    if (svs_list_shown()) {
        return ui_setlist_help_count(&s.sl);
    }
    return 2;
}

bool hub_help_page(int i, ui_help_page_t *out)
{
    if (svs_list_shown()) {
        return ui_setlist_help_page(&s.sl, i, out);
    }
    if (i < 0 || i >= hub_help_count()) {
        return false;
    }
    memset(out, 0, sizeof(*out));
    if (i == 0) {
        page_tiles(out);
    } else {
        page_footer(out);
    }
    return true;
}
