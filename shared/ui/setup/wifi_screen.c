/**
 * @file
 * @brief WI-FI: wifi_screen.h says what the screen is for.  PANEL UPDATE, the
 * screen the same header declares, is update_screen.c.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_screen.h"
#include "wifi_screen_test.h"

#include <stdio.h>
#include <string.h>

#include "supply_refusal.h"
#include "ui_cache.h"
#include "ui_text.h"
#include "ui_press.h"
#include "ui_textkey.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_c6.h"
#include "wifi_kept.h"
#include "wifi_screen_int.h"
#include "wifi_view.h"

/**
 * @brief The faces of the 1024 x 600 type scale the screen draws in:
 *        WF_FONT_LABEL (10 x 20) for the buttons, the row labels, the
 *        card's lines and the signal column; WF_FONT_BODY (12 x 24) for
 *        the lines under the rows, the network names of the list and the
 *        question's sentences; WF_FONT_HEAD (20 x 36) for the row values,
 *        the scan's heading and the question's title and versions.
 */
#define WF_FONT_LABEL (&gfx_font_10x20)
#define WF_FONT_BODY  UI_FONT_BODY            /**< 12 x 24: sentences. */
#define WF_FONT_HEAD  (&gfx_font_20x36)       /**< 20 x 36: values. */

/*
 * The scan list: two columns of eight rows of 48px, 52px apart,
 * each row 492px wide on a ground 4px larger every side, the two
 * grounds 8px apart across the body; an SSID of 32 characters is
 * 384px of the row in WF_FONT_BODY beside the signal's 80px.
 * Under it SCAN AGAIN, HIDDEN NETWORK and CANCEL, 328 x 56px each,
 * 12px apart, ending at FOOT.
 */
#define SC_X0    (UI_MARGIN + 4) /**< The left column's rows' left edge. */
#define SC_X1    (W / 2 + 8) /**< The right column's. */
#define SC_Y     (UI_MARGIN + 4) /**< The first row's top. */
#define SC_W     492         /**< A row's width, px. */
#define SC_H     48          /**< A row's height, px. */
#define SC_P     52          /**< The rows' pitch, px. */
#define SC_ROWS  8           /**< Rows a column. */
#define SC_BW    328         /**< A scan button's width, px. */
#define SC_BH    UI_BTN_H_TALL /**< Its height, px. */
#define SC_BY    (FOOT - SC_BH) /**< The scan buttons' top: body y 436. */
/** @brief Scan button @p i's left edge. */
#define SC_BX(i) (UI_MARGIN + (i) * (SC_BW + 12))

/*
 * The question: a card of 1008 x 484px over the body from
 * UI_MARGIN down to FOOT; CANCEL and HOLD 2s: INSTALL 460 x 72px
 * at its foot, 16px in; its sentences in WF_FONT_BODY, 80 cells a
 * line, 28px apart.
 */
#define Q_X      UI_MARGIN   /**< The question's left edge. */
#define Q_Y      UI_MARGIN   /**< Its top. */
#define Q_W      (W - 2 * UI_MARGIN) /**< Its width, px. */
#define Q_H      (FOOT - Q_Y) /**< Its height, px. */
#define Q_BW     460         /**< A button's width, px. */
#define Q_BH     72          /**< Its height, px. */
#define Q_BY     (Q_Y + Q_H - 16 - Q_BH) /**< The buttons' top: body y 404. */

/* Every control a finger tall and above the alert band. */
_Static_assert(BH >= UI_TAP_MIN && SC_H >= UI_TAP_MIN
               && SC_BH >= UI_TAP_MIN && Q_BH >= UI_TAP_MIN,
               "a WI-FI control under UI_TAP_MIN");
_Static_assert(BY + 6 * BPITCH + BH <= FOOT && OFF_Y + BH <= FOOT,
               "the buttons reach the alert band");
/* The most the running view holds: four rows, then the lines OPEN_ALL,
 * PLAIN or CHANNEL, IDLE, WRITES, a long code's own line and, 8px on,
 * RECEIVING. */
_Static_assert(ROW_Y + 4 * ROW_P + 4 + 5 * LINE_P + 8 + LINE_P <= OFF_Y,
               "the running view's lines reach WI-FI OFF");
_Static_assert(BX + BW + 16 <= WR_X, "the writes' button meets WI-FI OFF");
_Static_assert(SC_Y + (SC_ROWS - 1) * SC_P + SC_H + 4 + 8 <= SC_BY,
               "the scan list reaches its buttons");
_Static_assert(SC_X1 + SC_W + 4 <= W - UI_MARGIN
               && SC_BX(2) + SC_BW <= W - UI_MARGIN,
               "the scan list leaves the body");

/**
 * @brief The keyboard, over the whole body, UI_MARGIN in from its sides and
 *        top, and ending 4px above the alert band: 1008 x 484px, keys of
 *        93 x 71px.
 */
#define KEY_AREA gfx_rect_make(UI_MARGIN, UI_MARGIN, W - 2 * UI_MARGIN, \
                               FOOT - UI_MARGIN)

/** @brief The sub-views of the main view. */
typedef enum {
    SUB_MAIN = 0, /**< the buttons, or the radio on */
    SUB_SCAN,     /**< the list of networks found */
    SUB_KEY_SSID, /**< the keyboard for a hidden network's name */
    SUB_KEY_PASS, /**< the keyboard for a network's password */
    SUB_KEPT,     /**< HOTSPOT PASSWORD or ACCESS CODE's view */
    SUB_KEY_KEPT, /**< the keyboard of that view */
} sub_t;

/** @brief The control under a press. */
enum {
    HIT_NONE = UI_PRESS_NONE,    /**< no control */
    HIT_AP,          /**< ACCESS POINT */
    HIT_JOIN,        /**< JOIN HOME NETWORK, the one kept */
    HIT_CHOOSE,      /**< CHOOSE HOME NETWORK: scans and opens the list */
    HIT_FORGET,      /**< FORGET HOME NETWORK */
    HIT_CODE,        /**< ACCESS CODE on or off */
    HIT_OFF,         /**< WI-FI OFF */
    HIT_Q_CANCEL,    /**< CANCEL on the staged image's question: discards it */
    HIT_INSTALL,     /**< the 2s hold that installs the staged image */
    HIT_RESCAN,      /**< SCAN AGAIN */
    HIT_HIDDEN,      /**< HIDDEN NETWORK: its name is typed */
    HIT_SCAN_CANCEL, /**< leaves the list of networks */
    HIT_WRITES,      /**< HOLD 2s: ALLOW BROWSER WRITES */
    HIT_WRITES_OFF,  /**< BROWSER WRITES OFF */
    HIT_KEPT_PASS,   /**< HOTSPOT PASSWORD */
    HIT_KEPT_CODE,   /**< ACCESS CODE */
    HIT_KEPT_TYPE,   /**< TYPE A VALUE */
    HIT_KEPT_RANDOM, /**< BACK TO RANDOM */
    HIT_KEPT_CLOSE,  /**< CLOSE */
    HIT_ROW,         /**< HIT_ROW + i for row i */
};

static struct {
    wifi_view_t  v;  /**< what the application last handed the screen */
    unsigned     req;  /**< the requests since the last take */
    sub_t        sub;  /**< the sub-view shown */
    ui_textkey_t tk;  /**< the keyboard */
    char         pick[WIFI_SSID_MAX + 1];  /**< the network picked from the scan */
    char         save_ssid[WIFI_SSID_MAX + 1];  /**< the network's name typed, kept until saved */
    char         save_pass[WIFI_PASS_MAX + 1];  /**< its password typed, kept until saved */
    char         save_kept[WIFI_PASS_MAX + 1]; /**< what wifi_screen_kept()
                                                    hands over             */
    wifi_kept_t  kept;          /**< the value SUB_KEPT is about          */
    ui_press_t   press;         /**< the press, on a HIT_*                */
    ui_hold_t    hold;          /**< the 2s hold of hold_hit              */
    int          hold_hit;      /**< the held control: HIT_INSTALL or
                                     HIT_WRITES                          */
    bool         installing;    /**< INSTALL went: leaving keeps the image */
    bool         q_cancelled;   /**< the home tag answered the question */
    ui_cache_t   drawn;         /**< the picture                        */
    uint8_t      gate_seen;     /**< the supplies the gate's line names
                                     (supply_refusal_gate_moved())      */
} s;  /**< the screen's state: the view, the keyboard, the press */

/** @brief Marks the whole screen to be drawn again. */
static void touched(void) { ui_cache_forget(&s.drawn); }

gfx_rect_t wifi_screen_key_area(void)
{
    return KEY_AREA;
}

const ui_textkey_t *wifi_screen_textkey(void)
{
    return &s.tk;
}

/** @brief Returns the screen to its initial state. */
static void reset(void)
{
    memset(&s, 0, sizeof(s));
    ui_press_drop(&s.press);
    s.hold_hit = HIT_NONE;
    ui_hold_reset(&s.hold);
}

/* ------------------------------------------------------------- the model */

/**
 * @brief Whether an image is staged.
 * @return true while an uploaded image waits for the answer
 */
static bool staged(void) { return s.v.up == WIFI_UP_STAGED; }

/**
 * @brief Whether the staged image may be installed now.
 * @return false while none is staged, it is installed already, or the bench
 *         does not allow it
 */
static bool install_allowed(void)
{
    return staged() && s.v.offer != WIFI_OFFER_INSTALLED
           && s.v.gate == WIFI_GATE_OPEN;
}

/**
 * @brief Whether the radio is on and not scanning.
 * @return true while it starts, joins or runs
 */
static bool radio_on(void)
{
    return s.v.radio != WIFI_RADIO_OFF && s.v.radio != WIFI_RADIO_SCANNING;
}

/** @brief The page is served: the access point up or the network joined.
 *  @return true while a browser can reach it */
static bool serving(void)
{
    return s.v.radio == WIFI_RADIO_AP || s.v.radio == WIFI_RADIO_JOINED;
}

/** @brief The writes' button shows: HOLD, the page served, no image
 *         waiting.  @return true while the button shows */
static bool writes_button(void)
{
    return s.v.writes == WIFI_WRITES_HOLD && serving() && !staged()
           && s.sub != SUB_SCAN;
}

/** @brief HOLD 2s: ALLOW BROWSER WRITES takes a hold.
 *  @return true while the button shows and writes are not allowed yet */
static bool writes_hold_allowed(void)
{
    return writes_button() && !s.v.writes_open;
}

/** @brief Whether the control the hold is on may still act.
 *  @return true for the INSTALL hold while an install is allowed, and the
 *          writes' hold while it is allowed */
static bool hold_allowed(void)
{
    return (s.hold_hit == HIT_WRITES) ? writes_hold_allowed()
                                      : install_allowed();
}

/**
 * @brief A press on the hold that the model took away under it ends here.
 */
static void drop_hold_if_gone(void)
{
    if (!hold_allowed() && ui_hold_left(&s.hold)
        && s.press.hit == s.hold_hit) {
        ui_press_drop(&s.press);
    }
}

void wifi_screen_set(const wifi_view_t *v)
{
    /* Kept whatever it holds; repainted when what is drawn may differ. */
    if (!wifi_view_take(&s.v, v)) {
        return;
    }
    if (!staged()) {
        s.q_cancelled = false;
    }
    drop_hold_if_gone();
    touched();
}

void wifi_screen_set_unavailable(void)
{
    if (s.v.block == WIFI_WHY_UNAVAILABLE) {
        return;
    }
    memset(&s.v, 0, sizeof(s.v));
    s.v.block = WIFI_WHY_UNAVAILABLE;
    s.v.code_on = true;
    s.sub = SUB_MAIN;
    drop_hold_if_gone();
    touched();
}

void wifi_screen_invalidate(void) { touched(); }

const wifi_view_t *wifi_screen_view(void) { return &s.v; }

unsigned wifi_screen_take(void)
{
    const unsigned r = s.req;
    s.req = 0u;
    return r;
}

void wifi_screen_net(char ssid[WIFI_SSID_MAX + 1], char pass[WIFI_PASS_MAX + 1])
{
    memcpy(ssid, s.save_ssid, sizeof(s.save_ssid));
    memcpy(pass, s.save_pass, sizeof(s.save_pass));
}

void wifi_screen_kept(char out[WIFI_PASS_MAX + 1])
{
    memcpy(out, s.save_kept, sizeof(s.save_kept));
    memset(s.save_kept, 0, sizeof(s.save_kept));
}

/**
 * @brief The value the kept view is about, as the application handed it in.
 * @return It, "" for RANDOM
 */
static const char *kept_value(void)
{
    return (s.kept == WIFI_KEPT_PASS) ? s.v.kept_pass : s.v.kept_code;
}

/* ------------------------------------------------------------ geometry */

/**
 * @brief Button @p row of the radio-off view.
 * @param row 0 ACCESS POINT to 6 ACCESS CODE.
 * @return Its rectangle, body coordinates.
 */
static gfx_rect_t btn(int row)
{
    return gfx_rect_make(BX, BY + row * BPITCH, BW, BH);
}

/** @brief WI-FI OFF.  @return Its rectangle. */
static gfx_rect_t off_rect(void) { return gfx_rect_make(BX, OFF_Y, BW, BH); }

/** @brief The question's CANCEL.  @return Its rectangle. */
static gfx_rect_t q_cancel_rect(void)
{
    return gfx_rect_make(Q_X + 16, Q_BY, Q_BW, Q_BH);
}

/** @brief The writes' button.  @return Its rectangle. */
static gfx_rect_t writes_rect(void)
{
    return gfx_rect_make(WR_X, OFF_Y, BW, BH);
}

/** @brief HOLD 2s: INSTALL.  @return Its rectangle. */
static gfx_rect_t install_rect(void)
{
    return gfx_rect_make(Q_X + Q_W - 16 - Q_BW, Q_BY, Q_BW, Q_BH);
}

/**
 * @brief Row @p i of the scan list: eight a column.
 * @param i 0 to WIFI_SCAN_ROWS - 1.
 * @return Its rectangle.
 */
static gfx_rect_t row_rect(int i)
{
    return gfx_rect_make((i < SC_ROWS) ? SC_X0 : SC_X1,
                         SC_Y + (i % SC_ROWS) * SC_P, SC_W, SC_H);
}

/** @brief SCAN AGAIN.  @return Its rectangle. */
static gfx_rect_t rescan_rect(void)
{
    return gfx_rect_make(SC_BX(0), SC_BY, SC_BW, SC_BH);
}

/** @brief HIDDEN NETWORK.  @return Its rectangle. */
static gfx_rect_t hidden_rect(void)
{
    return gfx_rect_make(SC_BX(1), SC_BY, SC_BW, SC_BH);
}

/** @brief The scan list's CANCEL.  @return Its rectangle. */
static gfx_rect_t scan_cancel_rect(void)
{
    return gfx_rect_make(SC_BX(2), SC_BY, SC_BW, SC_BH);
}

/**
 * @brief Whether a point lies in a rectangle.
 * @param r the box
 * @param x the column, in the box's coordinates
 * @param y the line, in the box's coordinates
 * @return true when a point lies in a rectangle
 */
static bool in(gfx_rect_t r, int x, int y) { return gfx_rect_contains(r, x, y); }

/* ------------------------------------------------------------ the views */

/** @brief What the body shows. */
typedef enum {
    VIEW_MAIN,     /**< the buttons, the radio off */
    VIEW_RUNNING,  /**< the radio on: network, address, OFF */
    VIEW_SCAN,     /**< the list of networks */
    VIEW_QUESTION, /**< what to do with a staged image */
    VIEW_KEPT      /**< HOTSPOT PASSWORD or ACCESS CODE */
} view_t;

/**
 * @brief Gives the view the body shows.
 * @return the view; a staged image's question stands before the others
 */
static view_t view_of(void)
{
    if (staged()) {
        return VIEW_QUESTION;
    }
    if (s.sub == SUB_SCAN) {
        return VIEW_SCAN;
    }
    if (s.sub == SUB_KEPT) {
        return VIEW_KEPT;
    }
    return radio_on() ? VIEW_RUNNING : VIEW_MAIN;
}

/**
 * @brief The hit under a press, in the view showing; HIT_NONE for none.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return an HIT_* value, HIT_ROW + the row for a network
 */
static int hit_at(int x, int y)
{
    switch (view_of()) {
    case VIEW_QUESTION:
        if (in(q_cancel_rect(), x, y)) {
            return HIT_Q_CANCEL;
        }
        if (install_allowed() && in(install_rect(), x, y)) {
            return HIT_INSTALL;
        }
        return HIT_NONE;
    case VIEW_SCAN:
        if (s.v.radio != WIFI_RADIO_SCANNING) {
            for (int i = 0; i < s.v.scan_n && i < WIFI_SCAN_ROWS; ++i) {
                if (in(row_rect(i), x, y)) {
                    return HIT_ROW + i;
                }
            }
            if (s.v.block == WIFI_WHY_NONE && in(rescan_rect(), x, y)) {
                return HIT_RESCAN;
            }
            if (in(hidden_rect(), x, y)) {
                return HIT_HIDDEN;
            }
        }
        return in(scan_cancel_rect(), x, y) ? HIT_SCAN_CANCEL : HIT_NONE;
    case VIEW_KEPT:
        if (in(rescan_rect(), x, y)) {
            return HIT_KEPT_TYPE;
        }
        if (kept_value()[0] != '\0' && in(hidden_rect(), x, y)) {
            return HIT_KEPT_RANDOM;
        }
        return in(scan_cancel_rect(), x, y) ? HIT_KEPT_CLOSE : HIT_NONE;
    case VIEW_RUNNING:
        if (writes_button() && in(writes_rect(), x, y)) {
            return s.v.writes_open ? HIT_WRITES_OFF : HIT_WRITES;
        }
        return in(off_rect(), x, y) ? HIT_OFF : HIT_NONE;
    case VIEW_MAIN:
    default: {
        if (s.v.block == WIFI_WHY_UNAVAILABLE) {
            return HIT_NONE;
        }
        const bool free_ = (s.v.block == WIFI_WHY_NONE);
        if (free_ && in(btn(0), x, y)) {
            return HIT_AP;
        }
        if (free_ && s.v.have_net && in(btn(1), x, y)) {
            return HIT_JOIN;
        }
        if (free_ && in(btn(2), x, y)) {
            return HIT_CHOOSE;
        }
        if (s.v.have_net && in(btn(3), x, y)) {
            return HIT_FORGET;
        }
        if (in(btn(4), x, y)) {
            return HIT_CODE;
        }
        if (in(btn(5), x, y)) {
            return HIT_KEPT_PASS;
        }
        if (in(btn(6), x, y)) {
            return HIT_KEPT_CODE;
        }
        return HIT_NONE;
    }
    }
}

/**
 * @brief Gives the rectangle of a control.
 * @param hit the control, HIT_* or HIT_ROW + the row
 * @return its box, body pixels; an empty one for HIT_NONE
 */
static gfx_rect_t hit_rect(int hit)
{
    switch (hit) {
    case HIT_AP:          return btn(0);
    case HIT_JOIN:        return btn(1);
    case HIT_CHOOSE:      return btn(2);
    case HIT_FORGET:      return btn(3);
    case HIT_CODE:        return btn(4);
    case HIT_KEPT_PASS:   return btn(5);
    case HIT_KEPT_CODE:   return btn(6);
    case HIT_KEPT_TYPE:   return rescan_rect();
    case HIT_KEPT_RANDOM: return hidden_rect();
    case HIT_KEPT_CLOSE:  return scan_cancel_rect();
    case HIT_OFF:         return off_rect();
    case HIT_Q_CANCEL:    return q_cancel_rect();
    case HIT_INSTALL:     return install_rect();
    case HIT_RESCAN:      return rescan_rect();
    case HIT_HIDDEN:      return hidden_rect();
    case HIT_SCAN_CANCEL: return scan_cancel_rect();
    case HIT_WRITES:
    case HIT_WRITES_OFF:  return writes_rect();
    default:
        return (hit >= HIT_ROW) ? row_rect(hit - HIT_ROW)
                                : gfx_rect_make(0, 0, 0, 0);
    }
}

/**
 * @brief What the kept view asks of the application.
 * @return WIFI_REQ_KEPT_PASS or WIFI_REQ_KEPT_CODE
 */
static unsigned kept_req(void)
{
    return (s.kept == WIFI_KEPT_PASS) ? WIFI_REQ_KEPT_PASS
                                      : WIFI_REQ_KEPT_CODE;
}

/**
 * @brief Acts on a control that was tapped.
 * @param hit the control, HIT_* or HIT_ROW + the row
 */
static void act(int hit)
{
    switch (hit) {
    case HIT_AP:      s.req |= WIFI_REQ_AP;   break;
    case HIT_JOIN:    s.req |= WIFI_REQ_JOIN; break;
    case HIT_CHOOSE:
        s.req |= WIFI_REQ_SCAN;
        s.sub = SUB_SCAN;
        break;
    case HIT_FORGET:  s.req |= WIFI_REQ_FORGET; break;
    case HIT_CODE:
        s.req |= s.v.code_on ? WIFI_REQ_CODE_OFF : WIFI_REQ_CODE_ON;
        break;
    case HIT_OFF:     s.req |= WIFI_REQ_OFF; break;
    case HIT_WRITES_OFF: s.req |= WIFI_REQ_WRITES_OFF; break;
    case HIT_Q_CANCEL:
        s.req |= WIFI_REQ_DISCARD;
        break;
    case HIT_RESCAN:  s.req |= WIFI_REQ_SCAN; break;
    case HIT_HIDDEN:
        s.sub = SUB_KEY_SSID;
        ui_textkey_open_wifi(&s.tk, KEY_AREA, TR(WF_KEY_SSID), "", false);
        break;
    case HIT_SCAN_CANCEL:
    case HIT_KEPT_CLOSE:
        s.sub = SUB_MAIN;
        break;
    case HIT_KEPT_PASS:
    case HIT_KEPT_CODE:
        s.kept = (hit == HIT_KEPT_PASS) ? WIFI_KEPT_PASS : WIFI_KEPT_CODE;
        s.sub = SUB_KEPT;
        break;
    case HIT_KEPT_TYPE:
        s.sub = SUB_KEY_KEPT;
        ui_textkey_open_wifi(&s.tk, KEY_AREA,
                             (s.kept == WIFI_KEPT_PASS) ? TR(WF_KEY_KEPT_PASS)
                                                        : TR(WF_KEY_KEPT_CODE),
                             "", true);
        break;
    case HIT_KEPT_RANDOM:
        memset(s.save_kept, 0, sizeof(s.save_kept));
        s.req |= kept_req();
        break;
    default:
        if (hit >= HIT_ROW && hit - HIT_ROW < s.v.scan_n) {
            snprintf(s.pick, sizeof(s.pick), "%s", s.v.scan[hit - HIT_ROW]);
            char title[48];
            snprintf(title, sizeof(title), TR(WF_KEY_PASS), s.pick);
            s.sub = SUB_KEY_PASS;
            ui_textkey_open_wifi(&s.tk, KEY_AREA, title, "", true);
        }
        break;
    }
}

/* ------------------------------------------------------------ input */

/**
 * @brief Takes a touch event for the keyboard.
 * @param evt the event, body pixels
 */
static void key_event(const touch_event_t *evt)
{
    char out[WIFI_PASS_MAX + 1];
    const ui_textkey_result_t r = ui_textkey_event(&s.tk, evt, out,
                                                   sizeof(out));
    if (s.sub == SUB_KEY_KEPT) {
        if (r == UI_TEXTKEY_OK) {
            snprintf(s.save_kept, sizeof(s.save_kept), "%s", out);
            s.req |= kept_req();
        }
        if (r != UI_TEXTKEY_NONE) {
            s.sub = SUB_KEPT;
        }
    } else if (r == UI_TEXTKEY_CANCELLED) {
        s.sub = SUB_SCAN;
    } else if (r == UI_TEXTKEY_OK && s.sub == SUB_KEY_SSID) {
        /* The keyboard holds a name to 32 bytes; the copy holds it too. */
        const char *end = memchr(out, '\0', WIFI_SSID_MAX);
        const size_t n = (end != NULL) ? (size_t)(end - out) : WIFI_SSID_MAX;
        memcpy(s.pick, out, n);
        s.pick[n] = '\0';
        char title[48];
        snprintf(title, sizeof(title), TR(WF_KEY_PASS), s.pick);
        s.sub = SUB_KEY_PASS;
        ui_textkey_open_wifi(&s.tk, KEY_AREA, title, "", true);
    } else if (r == UI_TEXTKEY_OK) {
        memcpy(s.save_ssid, s.pick, sizeof(s.save_ssid));
        snprintf(s.save_pass, sizeof(s.save_pass), "%s", out);
        memset(out, 0, sizeof(out));
        s.req |= WIFI_REQ_SAVE_NET;
        s.sub = SUB_MAIN;
    }
    memset(out, 0, sizeof(out));
    touched();
}

/**
 * @brief Whether a keyboard is the level showing, a question apart.
 * @return true for any of the three
 */
static bool keys_up(void)
{
    return s.sub == SUB_KEY_SSID || s.sub == SUB_KEY_PASS
           || s.sub == SUB_KEY_KEPT;
}

/**
 * @brief Whether a control is one of the two holds, INSTALL and the writes'.
 * @param hit The control, a HIT_*.
 * @return true for HIT_INSTALL and HIT_WRITES.
 */
static bool is_hold(int hit)
{
    return hit == HIT_INSTALL || hit == HIT_WRITES;
}

/**
 * @brief One touch event: the keyboard while it shows, else the buttons of
 *        the view showing.
 * @param evt The event, in the body's coordinates.
 */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    if (keys_up()) {
        if (!staged()) {
            key_event(evt);
            return;
        }
        ui_textkey_close(&s.tk);   /* an image arrived: the question first */
        s.sub = SUB_MAIN;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!ui_press_down(&s.press, evt, hit_at(x, y))) {
            return;                /* one press at a time */
        }
        if (is_hold(s.press.hit)) {
            s.hold_hit = s.press.hit;
            ui_hold_begin(&s.hold, (s.press.hit == HIT_INSTALL)
                                       ? TX_HOLD_HINT_INSTALL
                                       : TX_HOLD_HINT_WRITES);
        }
        touched();
        return;
    }
    if (!ui_press_mine(&s.press, evt)) {
        return;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /* Sliding off the hold abandons it, as on every held control. */
        if (is_hold(s.press.hit)
            && ui_press_slid(&s.press, &s.hold, evt, hit_rect(s.press.hit))) {
            touched();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return;
    }
    const int hit = ui_press_up(&s.press);
    touched();
    if (is_hold(hit)) {
        /* The hold acts when it completes; the release only ends it. */
        (void)ui_hold_end(&s.hold, evt, hit_rect(hit));
        return;
    }
    if (touch_event_is_tap_up(evt) && in(hit_rect(hit), x, y)
        && hit_at(x, y) == hit) {
        act(hit);
    }
}

/**
 * @brief Runs the screen for one frame: the holds.
 * @param dt_s the frame's time, s
 */
static void tick(float dt_s)
{
    drop_hold_if_gone();
    if (supply_refusal_gate_moved(&s.gate_seen)) {
        touched();             /* the gate's line names another supply */
    }
    if (s.hold.down || s.hold.flash_ms > 0) {
        touched();             /* the fill follows the hold */
    }
    ui_hold_flash_step(&s.hold, dt_s);
    if (hold_allowed() && ui_hold_tick(&s.hold, dt_s)) {
        if (s.hold_hit == HIT_WRITES) {
            s.req |= WIFI_REQ_WRITES_ON;
        } else {
            s.req |= WIFI_REQ_INSTALL;
            s.installing = true;
        }
        ui_hold_reached(&s.hold);
    }
}

/** @brief The touch stream lost an event: every press under way ends here. */
static void cancel(void)
{
    if (is_hold(s.press.hit)) {
        (void)ui_hold_left(&s.hold);
    }
    ui_press_drop(&s.press);
    ui_textkey_cancel_press(&s.tk);
    touched();
}

/** @brief On the way in: the first level, no hold and no press under way. */
static void enter(void)
{
    s.sub = SUB_MAIN;
    s.installing = false;
    s.q_cancelled = false;
    s.hold_hit = HIT_NONE;
    ui_hold_reset(&s.hold);
    touched();
}

/**
 * @brief The home tag climbs one level, as CANCEL does.  Over the question about
 * a staged image it answers CANCEL, and a list or keyboard under the
 * question closes with it; a second tap while the image is still staged
 * leaves.  From a keyboard it climbs to the network list, keeping nothing
 * typed, and from the list to the buttons.
 * @return false when the screen is to be left
 */
static bool back(void)
{
    if (staged()) {
        if (s.q_cancelled) {
            return false;
        }
        ui_textkey_close(&s.tk);
        s.sub = SUB_MAIN;
        s.req |= WIFI_REQ_DISCARD;
        s.q_cancelled = true;
        touched();
        return true;
    }
    if (s.sub == SUB_KEY_KEPT) {
        ui_textkey_close(&s.tk);
        s.sub = SUB_KEPT;
    } else if (keys_up()) {
        ui_textkey_close(&s.tk);
        s.sub = SUB_SCAN;
    } else if (s.sub == SUB_SCAN || s.sub == SUB_KEPT) {
        s.sub = SUB_MAIN;
    } else {
        return false;
    }
    touched();
    return true;
}

/** @brief Leaves the screen. */
static void leave(void)
{
    /* Wi-Fi is on only while the screen is open.  An image the hold sent
     * to be written is the application's now, not a staged one to drop. */
    s.req |= WIFI_REQ_OFF;
    if (!s.installing) {
        s.req |= WIFI_REQ_DISCARD;
    }
    ui_textkey_close(&s.tk);
    s.sub = SUB_MAIN;
    ui_press_drop(&s.press);
    s.hold_hit = HIT_NONE;
    ui_hold_reset(&s.hold);
}

/* ------------------------------------------------------------ drawing */

/**
 * @brief @p t left aligned in face @p f, in a box of @p w x @p h px from
 *        (@p x, @p y), centered in its height.
 * @param c   Canvas.
 * @param x   Left edge.
 * @param y   Top edge.
 * @param w   Width.
 * @param h   Height.
 * @param t   The text.
 * @param f   The face.
 * @param col Its colour.
 */
static void text_in(gfx_canvas_t *c, int x, int y, int w, int h,
                    const char *t, const gfx_font_t *f, gfx_color_t col)
{
    gfx_text_in(c, gfx_rect_make(x, y, w, h), t, f, col, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief @p t in the card from @p y, broken into lines of its 49 cells
 *        CARD_P px apart.
 * @param c   Canvas, or NULL to count the lines only.
 * @param y   The first line's top.
 * @param t   The text.
 * @param col Its colour.
 * @return The y under its last line.
 */
static int para(gfx_canvas_t *c, int y, const char *t, gfx_color_t col)
{
    return y + CARD_P * ui_text_wrap(c, gfx_rect_make(RX + 16, y, RW - 32,
                                                      CARD_P),
                                     CARD_P, t, WF_FONT_LABEL, col);
}

/**
 * @brief What the page is for: one sentence, given in two parts, wrapped
 *        once.
 * @param out Where it goes.
 * @param n   The bytes at @p out.
 */
static void jobs_text(char *out, size_t n)
{
    snprintf(out, n, "%s %s", TR(WF_JOBS_1), TR(WF_JOBS_2));
}

int wifi_screen_jobs_lines(void)
{
    char jobs[128];

    jobs_text(jobs, sizeof(jobs));
    return ui_text_wrap(NULL, gfx_rect_make(RX + 16, 0, RW - 32, CARD_P),
                        CARD_P, jobs, WF_FONT_LABEL, UI_TEXT);
}

/**
 * @brief Gives the text of why the radio went off.
 * @return the reason in the language in force
 */
static const char *why_text(void)
{
    switch (s.v.off) {
    case WIFI_WHY_ARMED:   return TR(WF_OFF_ARMED);
    case WIFI_WHY_SUPPLY:  return TR(WF_OFF_SUPPLY);
    case WIFI_WHY_RUN:     return TR(WF_OFF_RUN);
    case WIFI_WHY_STOP:    return TR(WF_OFF_STOP);
    case WIFI_WHY_IDLE:    return TR(WF_OFF_IDLE);
    case WIFI_WHY_GUESSES: return TR(WF_OFF_GUESSES);
    case WIFI_WHY_UPDATE:  return TR(WF_OFF_UPDATE);
    case WIFI_WHY_FAILED:
        return upd_c6_no_ram() ? TR(WF_OFF_NO_RAM) : TR(WF_OFF_FAILED);
    case WIFI_WHY_JOIN:
        switch (s.v.join) {
        case WIFI_JOIN_PASSWORD:   return TR(WF_JOIN_PASSWORD);
        case WIFI_JOIN_NO_ADDRESS: return TR(WF_JOIN_NO_ADDRESS);
        case WIFI_JOIN_LOST:       return TR(WF_JOIN_LOST);
        case WIFI_JOIN_NOT_FOUND:
        case WIFI_JOIN_OK:
        default:                   return TR(WF_JOIN_NOT_FOUND);
        }
    case WIFI_WHY_NONE:
    case WIFI_WHY_ASKED:
    case WIFI_WHY_INSTALL:
    default:
        return NULL;
    }
}

/**
 * @brief A button in WF_FONT_LABEL.
 * @param c       Canvas.
 * @param r       Where.
 * @param label   Its text.
 * @param fill    Its fill.
 * @param hit     The hit it answers, drawn pressed while held.
 * @param enabled Whether it takes a press.
 */
static void button(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                   gfx_color_t fill, int hit, bool enabled)
{
    ui_button_font(c, r, label, fill, ui_press_on(&s.press, hit), enabled,
                   WF_FONT_LABEL);
}

/**
 * @brief The radio-off view: the buttons and the card.
 * @param c Canvas.
 */
static void draw_main(gfx_canvas_t *c)
{
    const bool free_ = (s.v.block == WIFI_WHY_NONE);
    const char *labels[7] = {
        TR(WF_AP), TR(WF_JOIN), TR(WF_CHOOSE), TR(WF_FORGET),
        s.v.code_on ? TR(WF_CODE_ON) : TR(WF_CODE_OFF),
        (s.v.kept_pass[0] != '\0') ? TR(WF_KEPT_PASS_SET)
                                   : TR(WF_KEPT_PASS_RANDOM),
        (s.v.kept_code[0] != '\0') ? TR(WF_KEPT_CODE_SET)
                                   : TR(WF_KEPT_CODE_RANDOM),
    };
    const bool here = (s.v.block != WIFI_WHY_UNAVAILABLE);
    const bool on[7] = { free_, free_ && s.v.have_net, free_,
                         here && s.v.have_net, here, here, here };
    const int hits[7] = { HIT_AP, HIT_JOIN, HIT_CHOOSE, HIT_FORGET, HIT_CODE,
                          HIT_KEPT_PASS, HIT_KEPT_CODE };
    for (int i = 0; i < 7; ++i) {
        button(c, btn(i), labels[i], (i == 0) ? UI_ACCENT : UI_PANEL_HI,
               hits[i], on[i]);
    }

    ui_card(c, gfx_rect_make(RX, RY, RW, RH), UI_PANEL);
    int y = RY + 16;
    {
        char jobs[128];

        jobs_text(jobs, sizeof(jobs));
        y = para(c, y, jobs, UI_TEXT) + 16;
    }
    if (here) {
        /* Without Wi-Fi set up the kept network was never read. */
        char line[80];
        if (s.v.have_net) {
            snprintf(line, sizeof(line), TR(WF_HOME_IS), s.v.net);
        } else {
            snprintf(line, sizeof(line), "%s", TR(WF_HOME_NONE));
        }
        y = para(c, y, line, UI_TEXT_DIM) + 12;
    }
    if (!here) {
        y = para(c, y, TR(WF_UNAVAIL_1), UI_WARN);
        y = para(c, y, TR(WF_UNAVAIL_2), UI_WARN) + 12;
    } else if (s.v.block == WIFI_WHY_UPDATE) {
        y = para(c, y, TR(WF_NEEDS_UPDATE), UI_WARN) + 12;
    } else if (!free_) {
        y = para(c, y, supply_refusal_gate(SUPPLY_GATE_WIFI), UI_WARN);
        y = para(c, y, TR(WF_NEEDS_2), UI_WARN) + 12;
    }
    if (s.v.save_failed) {
        y = para(c, y, TR(WF_SAVE_FAILED_1), UI_WARN);
        y = para(c, y, TR(WF_SAVE_FAILED_2), UI_WARN) + 12;
    }
    const char *why = why_text();
    if (why != NULL) {
        y = para(c, y, why, UI_WARN);
        if (s.v.off == WIFI_WHY_JOIN) {
            y = para(c, y, TR(WF_TRY_AP), UI_TEXT_DIM);
        }
        y += 12;
    }
    if (!s.v.code_on) {
        y = para(c, y, TR(WF_OPEN_1), UI_WARN);
        (void)para(c, y, TR(WF_OPEN_2), UI_WARN);
    }
}

/**
 * @brief Row @p i of the running view: its label and its value.
 * @param c     Canvas.
 * @param i     The row, 0 at the top.
 * @param label The label, WF_FONT_LABEL.
 * @param value The value, WF_FONT_HEAD.
 */
static void row(gfx_canvas_t *c, int i, const char *label, const char *value)
{
    const int y = ROW_Y + i * ROW_P;
    text_in(c, LBL_X, y, LBL_W, ROW_P, label, WF_FONT_LABEL, UI_TEXT_DIM);
    /* 37 characters take the column in WF_FONT_HEAD, a kept value's 63 in
     * WF_FONT_LABEL. */
    text_in(c, VAL_X, y, VAL_W, ROW_P, value,
            (gfx_text_width(WF_FONT_HEAD, value, 1) <= VAL_W) ? WF_FONT_HEAD
                                                              : WF_FONT_LABEL,
            UI_TEXT);
}

/**
 * @brief A line under the rows of the running view, WF_FONT_BODY across
 *        the body.
 * @param c   Canvas.
 * @param y   Its top.
 * @param t   The text.
 * @param col Its colour.
 * @return The y of the next line.
 */
static int line_at(gfx_canvas_t *c, int y, const char *t, gfx_color_t col)
{
    text_in(c, LBL_X, y, W - 2 * LBL_X, LINE_P, t, WF_FONT_BODY, col);
    return y + LINE_P;
}

/**
 * @brief A held button's fill: the hold's colour while held, its flash once
 *        it completes.
 * @return The fill.
 */
static gfx_color_t hold_fill(void)
{
    return ui_hold_button_fill(UI_PANEL_HI, UI_OK, &s.hold);
}

void wifi_screen_writes_text(char *out, size_t n, unsigned written)
{
    if (written == 1u) {
        snprintf(out, n, "%s", TR(WF_WR_OPEN_ONE));
    } else {
        snprintf(out, n, TR(WF_WR_OPEN), written);
    }
}

/**
 * @brief What a browser needs to write to the card, as a line under the
 *        rows: allowed with the count of writes, the access code it needs,
 *        the hold it needs, or off.
 * @param c Canvas.
 * @param y Its top.
 * @return The y of the next line.
 */
static int writes_line(gfx_canvas_t *c, int y)
{
    char v[112];
    gfx_color_t col = UI_TEXT;
    if (s.v.writes == WIFI_WRITES_OFF) {
        snprintf(v, sizeof(v), "%s", TR(WF_WR_OFF));
        col = UI_TEXT_DIM;
    } else if (s.v.writes == WIFI_WRITES_HOLD && !s.v.writes_open) {
        snprintf(v, sizeof(v), "%s", TR(WF_WR_HOLD));
    } else if (s.v.writes == WIFI_WRITES_CODE && !s.v.code_on) {
        snprintf(v, sizeof(v), TR(WF_WR_CODE), s.v.code);
        if (gfx_text_width(WF_FONT_BODY, v, 1) > W - 2 * LBL_X) {
            /* A kept code too long for the sentence has its own line. */
            y = line_at(c, y, TR(WF_WR_CODE_LONG), col);
            snprintf(v, sizeof(v), "%s", s.v.code);
        }
    } else {
        wifi_screen_writes_text(v, sizeof(v), (unsigned)s.v.written);
    }
    return line_at(c, y, v, col);
}

/**
 * @brief The radio-on view: the rows, the lines under them, WI-FI OFF.
 * @param c Canvas.
 */
static void draw_running(gfx_canvas_t *c)
{
    char v[96];
    const bool ap = (s.v.radio == WIFI_RADIO_STARTING
                     || s.v.radio == WIFI_RADIO_AP);
    int n = 0;
    if (s.v.radio == WIFI_RADIO_STARTING) {
        text_in(c, LBL_X, ROW_Y, W - 2 * LBL_X, ROW_P, TR(WF_STARTING),
                WF_FONT_BODY, UI_TEXT);
        n = 1;
    } else if (s.v.radio == WIFI_RADIO_JOINING
               || s.v.radio == WIFI_RADIO_ADDRESS) {
        snprintf(v, sizeof(v), TR(WF_JOINING), s.v.net);
        text_in(c, LBL_X, ROW_Y, W - 2 * LBL_X, ROW_P, v, WF_FONT_BODY,
                UI_TEXT);
        if (s.v.radio == WIFI_RADIO_ADDRESS) {
            text_in(c, LBL_X, ROW_Y + ROW_P, W - 2 * LBL_X, ROW_P,
                    TR(WF_WAIT_ADDRESS), WF_FONT_BODY, UI_TEXT_DIM);
        }
        n = 2;
    } else if (ap) {
        row(c, 0, TR(WF_NETWORK), s.v.name);
        row(c, 1, TR(WF_PASSWORD), s.v.pass);
        row(c, 2, TR(WF_ADDRESS), "http://192.168.4.1/");
        n = 3;
    } else {
        row(c, 0, TR(WF_NETWORK), s.v.net);
        snprintf(v, sizeof(v), "http://%u.%u.%u.%u/", s.v.ip[0], s.v.ip[1],
                 s.v.ip[2], s.v.ip[3]);
        row(c, 1, TR(WF_ADDRESS), v);
        snprintf(v, sizeof(v), "http://%s.local/", s.v.name);
        row(c, 2, TR(WF_NAME), v);
        n = 3;
    }
    if (s.v.radio == WIFI_RADIO_AP || s.v.radio == WIFI_RADIO_JOINED) {
        row(c, n, TR(WF_CODE), s.v.code_on ? s.v.code : TR(OFF));
        int y = ROW_Y + (n + 1) * ROW_P + 4;
        if (!s.v.code_on) {
            y = line_at(c, y, TR(WF_OPEN_ALL), UI_WARN);
        }
        if (!ap) {
            y = line_at(c, y, TR(WF_PLAIN), UI_WARN);
        }
        if (ap && s.v.channel != 0u) {
            snprintf(v, sizeof(v), TR(WF_CHANNEL), (unsigned)s.v.channel);
            y = line_at(c, y, v, UI_TEXT_DIM);
        }
        snprintf(v, sizeof(v), TR(WF_IDLE),
                 (unsigned)wifi_view_idle_min(s.v.idle_left_s));
        y = line_at(c, y, v, UI_TEXT_DIM);
        y = writes_line(c, y) + 8;
        if (s.v.up == WIFI_UP_RECEIVING) {
            const unsigned pct = (s.v.total > 0u)
                ? (unsigned)((uint64_t)s.v.received * 100u / s.v.total) : 0u;
            snprintf(v, sizeof(v), TR(WF_RECEIVING),
                     (unsigned long)s.v.received, (unsigned long)s.v.total,
                     pct);
            (void)line_at(c, y, v, UI_TEXT);
        } else if (s.v.up == WIFI_UP_FAILED) {
            (void)line_at(c, y, TR(WF_UP_REFUSED), UI_WARN);
        }
    }
    button(c, off_rect(), TR(WF_OFF), UI_PANEL_HI, HIT_OFF, true);
    if (writes_button() && s.v.writes_open) {
        button(c, writes_rect(), TR(WF_WRITES_STOP), UI_PANEL_HI,
               HIT_WRITES_OFF, true);
    } else if (writes_button()) {
        ui_button_font(c, writes_rect(), TR(WF_HOLD_WRITES),
                       (s.hold_hit == HIT_WRITES) ? hold_fill() : UI_PANEL_HI,
                       false, true, WF_FONT_LABEL);
    }
}

/**
 * @brief The scan: the heading or the list, and its buttons.
 * @param c Canvas.
 */
static void draw_scan(gfx_canvas_t *c)
{
    if (s.v.radio == WIFI_RADIO_SCANNING) {
        text_in(c, 16, SC_Y, W - 32, ROW_P, TR(WF_SCANNING), WF_FONT_HEAD,
                UI_TEXT);
    } else if (s.v.scan_n == 0) {
        /* A scan that ended without a list says why the radio went off:
         * a failure is not an empty list. */
        const char *why = s.v.scanned ? NULL : why_text();
        if (why != NULL) {
            text_in(c, 16, SC_Y, W - 32, ROW_P, why, WF_FONT_LABEL, UI_WARN);
        } else {
            text_in(c, 16, SC_Y, W - 32, ROW_P,
                    s.v.scanned ? TR(WF_SCAN_NONE) : TR(WF_SCANNING),
                    WF_FONT_BODY, UI_TEXT_DIM);
        }
    }
    if (s.v.radio != WIFI_RADIO_SCANNING) {
        /* The list's ground under each column that has rows. */
        for (int col = 0; col * SC_ROWS < s.v.scan_n && col < 2; ++col) {
            const int rows = (s.v.scan_n - col * SC_ROWS < SC_ROWS)
                                 ? s.v.scan_n - col * SC_ROWS : SC_ROWS;
            ui_choice_list(c, gfx_rect_make(((col == 0) ? SC_X0 : SC_X1) - 4,
                                            SC_Y - 4, SC_W + 8,
                                            (rows - 1) * SC_P + SC_H + 8));
        }
        for (int i = 0; i < s.v.scan_n && i < WIFI_SCAN_ROWS; ++i) {
            const gfx_rect_t r = row_rect(i);
            const bool pressed = ui_press_on(&s.press, HIT_ROW + i);
            ui_choice_row(c, r, "", false, pressed);
            /* A name of 32 bytes takes 384px in the body face, 12px in;
             * the signal 8 cells of the label face, 12px from the right. */
            gfx_text_in(c, gfx_rect_make(r.x + 12, r.y, r.w - 108, r.h),
                        s.v.scan[i], WF_FONT_BODY, UI_TEXT, 1,
                        GFX_ALIGN_LEFT);
            char dbm[16];
            snprintf(dbm, sizeof(dbm), "%ddBm", (int)s.v.rssi[i]);
            gfx_text_in(c, gfx_rect_make(r.x + r.w - 92, r.y, 80, r.h), dbm,
                        WF_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_RIGHT);
        }
        button(c, rescan_rect(), TR(WF_RESCAN), UI_PANEL_HI, HIT_RESCAN,
               s.v.block == WIFI_WHY_NONE);
        button(c, hidden_rect(), TR(WF_HIDDEN), UI_PANEL_HI, HIT_HIDDEN,
               true);
    }
    button(c, scan_cancel_rect(), TR(CANCEL), UI_PANEL_HI, HIT_SCAN_CANCEL,
           true);
}

/**
 * @brief @p t in the question from @p y, broken into lines of its 80
 *        cells LINE_P px apart.
 * @param c   Canvas.
 * @param y   The first line's top.
 * @param t   The text.
 * @param col Its colour.
 * @return The y under its last line.
 */
static int q_para(gfx_canvas_t *c, int y, const char *t, gfx_color_t col)
{
    return y + LINE_P * ui_text_wrap(c, gfx_rect_make(Q_X + 24, y, Q_W - 48,
                                                      LINE_P),
                                     LINE_P, t, WF_FONT_BODY, col);
}

/**
 * @brief The question about a staged image.
 * @param c Canvas.
 */
static void draw_question(gfx_canvas_t *c)
{
    ui_card(c, gfx_rect_make(Q_X, Q_Y, Q_W, Q_H), UI_PANEL);
    const int x = Q_X + 24, w = Q_W - 48;
    text_in(c, x, Q_Y + 16, w, 44, TR(WF_Q_TITLE), WF_FONT_HEAD, UI_TEXT);
    char line[96];
    snprintf(line, sizeof(line), TR(WF_Q_NEW), s.v.new_ver);
    text_in(c, x, Q_Y + 72, w, 44, line, WF_FONT_HEAD, UI_TEXT);
    snprintf(line, sizeof(line), TR(WF_Q_RUN), s.v.run_ver);
    text_in(c, x, Q_Y + 120, w, 44, line, WF_FONT_HEAD, UI_TEXT_DIM);
    int y = Q_Y + 176;
    switch (s.v.offer) {
    case WIFI_OFFER_OLDER:
        snprintf(line, sizeof(line), TR(WF_Q_OLDER), s.v.new_ver,
                 s.v.run_ver);
        y = q_para(c, y, line, UI_WARN) + 8;
        break;
    case WIFI_OFFER_REBUILD:
        y = q_para(c, y, TR(WF_Q_REBUILD), UI_WARN) + 8;
        break;
    case WIFI_OFFER_INSTALLED:
        y = q_para(c, y, TR(WF_Q_INSTALLED), UI_WARN) + 8;
        break;
    case WIFI_OFFER_NEWER:
    default:
        break;
    }
    char sig[160];      /* what the release key says, one line */
    update_sig_text(s.v.sig, sig, sizeof(sig));
    y = q_para(c, y, sig, fw_sig_signed(s.v.sig) ? UI_OK : UI_WARN) + 8;
    y = q_para(c, y, TR(WF_Q_NOTE_1), UI_TEXT_DIM);
    y = q_para(c, y, TR(WF_Q_NOTE_2), UI_TEXT_DIM) + 16;
    if (s.v.offer != WIFI_OFFER_INSTALLED && s.v.gate != WIFI_GATE_OPEN) {
        if (s.v.gate == WIFI_GATE_DRAWING) {
            (void)q_para(c, y, TR(WF_Q_DRAWING), UI_WARN);
        } else if (s.v.gate == WIFI_GATE_COPROC) {
            (void)q_para(c, y, TR(WF_Q_COPROC), UI_WARN);
        } else {
            y = q_para(c, y, supply_refusal_gate(SUPPLY_GATE_WIFI), UI_WARN);
            (void)q_para(c, y, TR(WF_NEEDS_2), UI_WARN);
        }
    }
    button(c, q_cancel_rect(), TR(CANCEL), UI_PANEL_HI, HIT_Q_CANCEL, true);
    ui_button_font(c, install_rect(), TR(WF_HOLD_INSTALL),
                   (s.hold_hit == HIT_INSTALL) ? hold_fill() : UI_PANEL_HI,
                   false, install_allowed(), WF_FONT_LABEL);
}

/**
 * @brief The buttons of the kept view; its card is wifi_kept.c's.
 * @param c Canvas.
 */
static void draw_kept(gfx_canvas_t *c)
{
    wifi_kept_draw(c, gfx_rect_make(Q_X, Q_Y, Q_W, SC_BY - 8 - Q_Y), s.kept,
                   &s.v);
    button(c, rescan_rect(), TR(WF_KEPT_TYPE), UI_ACCENT, HIT_KEPT_TYPE, true);
    button(c, hidden_rect(), TR(WF_KEPT_TO_RANDOM), UI_PANEL_HI,
           HIT_KEPT_RANDOM, kept_value()[0] != '\0');
    button(c, scan_cancel_rect(), TR(FM_CLOSE), UI_PANEL_HI, HIT_KEPT_CLOSE,
           true);
}

/**
 * @brief The view showing.
 * @param c            Canvas.
 * @param buffer_index The framebuffer, whose cache it follows.
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    const bool keys = keys_up() && !staged();
    if (ui_cache_holds(&s.drawn, buffer_index)) {
        return;            /* every event and every change forgets it */
    }
    if (keys) {
        /* The keyboard fills its area: only the margin around it is
         * cleared, which saves a whole-screen fill on every key. */
        const gfx_rect_t k = s.tk.area;
        gfx_fill_rect(c, 0, 0, c->width, k.y, UI_BG);
        gfx_fill_rect(c, 0, k.y + k.h, c->width, c->height - k.y - k.h,
                      UI_BG);
        gfx_fill_rect(c, 0, k.y, k.x, k.h, UI_BG);
        gfx_fill_rect(c, k.x + k.w, k.y, c->width - k.x - k.w, k.h, UI_BG);
        ui_textkey_render(&s.tk, c);
    } else {
        gfx_clear(c, UI_BG);
        switch (view_of()) {
        case VIEW_QUESTION: draw_question(c); break;
        case VIEW_SCAN:     draw_scan(c);     break;
        case VIEW_RUNNING:  draw_running(c);  break;
        case VIEW_KEPT:     draw_kept(c);     break;
        case VIEW_MAIN:
        default:            draw_main(c);     break;
        }
    }
    ui_cache_drew(&s.drawn, buffer_index, s.hold.flash_ms > 0);
}

/**
 * @brief ui_screen_t's covered: the scan, a keyboard or a staged image's question.
 * @return true while one is up
 */
static bool covered(void) { return s.sub != SUB_MAIN || staged(); }

wifi_guide_view_t wifi_guide_view(void)
{
    if (covered()) {
        return WIFI_GUIDE_NONE;
    }
    return (view_of() == VIEW_RUNNING) ? WIFI_GUIDE_ON : WIFI_GUIDE_OFF;
}

bool wifi_guide_writes(void) { return writes_button(); }

bool wifi_guide_kept(bool pass)
{
    return (pass ? s.v.kept_pass[0] : s.v.kept_code[0]) != '\0';
}

/**
 * @brief ui_screen_t's no_shot: a kept value on the glass, its keyboard, or
 *        the rows of a running radio with one kept.  A picture on the card can
 *        be read from the browser.
 * @return true while a screenshot is refused
 */
static bool no_shot(void)
{
    if (staged()) {
        return false;      /* the question hides what is under it */
    }
    if (s.sub == SUB_KEY_KEPT) {
        return true;
    }
    switch (view_of()) {
    case VIEW_KEPT:
        return kept_value()[0] != '\0';
    case VIEW_RUNNING:
        return s.v.kept_pass[0] != '\0' || s.v.kept_code[0] != '\0';
    case VIEW_MAIN:
    case VIEW_SCAN:
    case VIEW_QUESTION:
    default:
        return false;
    }
}

/** @brief The screen's table. */
static const ui_screen_t k_screen = {
    .covered = covered,
    .no_shot = no_shot,
    .title  = "WI-FI",
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .tick   = tick,
    .event  = event,
    .cancel = cancel,
    .render = render,
    .back   = back,
    .help_count = wifi_help_count,
    .help_page  = wifi_help_page,
    .invalidate = wifi_screen_invalidate,
    .parent = SCREEN_SETUP,
    .la_ok = true,
};

const ui_screen_t *wifi_screen(void) { return &k_screen; }
