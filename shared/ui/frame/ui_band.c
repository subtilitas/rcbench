/**
 * @file
 * @brief The status band: its chips, STOP and the chips' help boxes.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_band.h"
#include "ui_band_test.h"

#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "link_pages_status.h"
#include "pack_watch.h"
#include "port_name.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "servo_active.h"
#include "settings.h"
#include "srvn_model.h"
#include "srvn_screen.h"
#include "status_poll.h"
#include "supply_screen.h"
#include "rx_pass_map.h"
#include "ui_board.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "ui_wrap.h"

/** @brief The panel's width, UI_PANEL_W px. */
#define PANEL_W UI_PANEL_W

/*
 * STOP is 168 x 48px (25.2 x 7.2mm) at the right edge of the band, from
 * x 850, sized for a thumb rather than for its label.  Its press area runs
 * to the edges of the glass above it and right of it (ui_band_stop_area()).
 */
/** @brief STOP's width: 168px. */
#define STOP_W 168
/** @brief STOP's margin to the band's top, bottom and right edges: 6px. */
#define STOP_M 6

gfx_rect_t ui_band_stop_rect(void)
{
    const gfx_rect_t r = {
        (int16_t)(PANEL_W - STOP_W - STOP_M),
        (int16_t)STOP_M,
        (int16_t)STOP_W,
        (int16_t)(UI_BAND_H - 2 * STOP_M),
    };
    return r;
}

gfx_rect_t ui_band_stop_area(void)
{
    const gfx_rect_t r = ui_band_stop_rect();
    return gfx_rect_make(r.x, 0, PANEL_W - r.x, r.y + r.h);
}

const char *ui_band_mode(bool link_up)
{
    return link_up ? "BENCH" : "SIM";
}

const char *ui_band_mode_la(void)
{
    return "LA";
}

#ifdef RCBENCH_TOUCH_INJECTOR
const char *ui_band_mode_inject(void)
{
    return "INJECT";
}
#endif

const char *ui_band_armed_label(uint8_t roles)
{
    switch (roles & (UI_ARMED_MOTOR | UI_ARMED_SERVO)) {
    case UI_ARMED_MOTOR: return TR(BAND_ARMED_MOTOR);
    case UI_ARMED_SERVO: return TR(BAND_ARMED_SERVO);
    default:             return TR(BAND_ARMED_ALL);
    }
}

bool ui_link_refused_label(const ui_bench_status_t *st, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return false;
    }
    out[0] = '\0';
    if (st == NULL || !st->link_up || st->link_refused == 0u) {
        return false;
    }
    snprintf(out, n, TR(LINK_REFUSED), (unsigned long)st->link_refused);
    return true;
}

/* ---------------------------------------------------------------- chips */

bool ui_band_hwstop(const ui_bench_status_t *st)
{
    /* The rule the panel's STATUS reads follow, so the reads go fast while
     * the chip stands and slow when it goes. */
    return st != NULL
           && status_poll_fast(settings_get_bool(SET_HW_STOP), st->faults);
}

uint8_t ui_band_prog_port(uint8_t held)
{
    if (held < 4u) {
        return (uint8_t)(held + 1u);
    }
    return (held == PROG5V_HELD_SOME) ? (uint8_t)UI_PROG_PORT_SOME : 0u;
}

bool ui_band_safe_drives(const ui_bench_status_t *st)
{
    return st != NULL && !st->armed && !st->stop_latched
           && st->node != UI_NODE_ARMED
           && (st->prog_moving || st->prog_port != 0u
               || st->node == UI_NODE_CONFIRM || st->node == UI_NODE_RAIL
               || st->node == UI_NODE_PORT);
}

/**
 * @brief Whether the arm chip is the red badge: the bench ARMED, the servo
 *        node ARMED, or a latched STOP.
 * @param st The bench status.
 * @return true when the arm chip is the red badge.
 */
static bool armed_badge(const ui_bench_status_t *st)
{
    return st->armed || st->stop_latched || st->node == UI_NODE_ARMED;
}

ui_text_id_t ui_band_arm_refused(uint16_t faults, bool hw_stop)
{
    if ((faults & (uint16_t)LINK_FAULT_HEARTBEAT) != 0u) {
        return status_poll_fast(hw_stop, faults) ? TX_ALERT_ARM_HWSTOP
                                                 : TX_ALERT_ARM_HEARTBEAT;
    }
    return (faults != 0u) ? TX_ALERT_ARM_REFUSED_FAULT : TX_ALERT_ARM_REFUSED;
}

/** @brief What a SAFE bench's arm chip names. */
typedef enum {
    SAFE_NODE,      /**< the servo node is ARMED: ARMED NODE               */
    SAFE_RAIL,      /**< the servo node's rail is on: NODE RAIL ON         */
    SAFE_MOVE,      /**< MOVE SERVO drives a servo: SAFE MOVE              */
    SAFE_CONFIRM,   /**< the node's card waits: CONFIRM ON NODE            */
    SAFE_PORT,      /**< a node's port switched on, its rail off           */
    SAFE_PROG,      /**< a programmer holds a port                         */
    SAFE_PLAIN,     /**< nothing of these: SAFE                            */
} safe_word_t;

/**
 * @brief The word of a SAFE bench's arm chip: what is on comes before
 *        everything that is not.
 * @param st the bench status, neither ARMED nor with a latched STOP
 * @return the word
 */
static safe_word_t safe_word(const ui_bench_status_t *st)
{
    return st->node == UI_NODE_ARMED     ? SAFE_NODE
           : st->node == UI_NODE_RAIL    ? SAFE_RAIL
           : st->prog_moving             ? SAFE_MOVE
           : st->node == UI_NODE_CONFIRM ? SAFE_CONFIRM
           : st->node == UI_NODE_PORT    ? SAFE_PORT
           : st->prog_port != 0u         ? SAFE_PROG : SAFE_PLAIN;
}

bool ui_band_at_rest(const ui_bench_status_t *st)
{
    return !st->armed && !st->stop_latched && st->faults == 0u
           && st->node != UI_NODE_LOST && safe_word(st) >= SAFE_PROG
           && !band_supply_on(st->supply);
}

/**
 * @brief Whether nothing has power as read: the link up, no fault, every
 *        supply off as read, the servo node's rail and ports off.
 * @param st the bench status
 * @return true while nothing has; a port a programmer holds does not count
 */
static bool power_off(const ui_bench_status_t *st)
{
    return st->link_up && st->faults == 0u
           && (st->node == UI_NODE_NONE || st->node == UI_NODE_CONFIRM)
           && band_supply_all_off(st->supply);
}

bool ui_band_all_off(const ui_bench_status_t *st)
{
    return st != NULL && !st->armed && !st->stop_latched && power_off(st)
           && safe_word(st) == SAFE_PLAIN;
}

const char *ui_band_safe_label(const ui_bench_status_t *st)
{
    return ui_band_all_off(st) ? TR(BAND_SAFE) : TR(BAND_SIGNAL_OFF);
}

/**
 * @brief The chip's label for @p st, in @p buf where it is formatted.
 * @param st the bench status
 * @param chip the chip
 * @param buf room for a formatted label
 * @param n its size, bytes
 * @return the label: @p buf, a text or a string of @p st; "" for a chip with
 *         none
 */
static const char *chip_label(const ui_bench_status_t *st,
                              ui_band_chip_t chip, char *buf, size_t n)
{
    switch (chip) {
    case UI_BAND_CHIP_CLOCK:
        ui_clock(buf, n, st->run_seconds);
        return buf;
    case UI_BAND_CHIP_ARMED:
        if (st->stop_latched) {
            return st->node == UI_NODE_LOST ? TR(BAND_NODE_LOST) : "STOP";
        }
        if (st->armed && st->node == UI_NODE_ARMED) {
            /* Both IOmcus drive: the local roles and the node. */
            snprintf(buf, n, TR(BAND_PLUS_NODE),
                     ui_band_armed_label(st->armed_roles));
            return buf;
        }
        if (st->armed) {
            return ui_band_armed_label(st->armed_roles);
        }
        /* What a SAFE bench still drives.  SAFE GPIO 15, in German PROG
         * GPIO 15, has 12 cells, one more than ARMED MOTOR; the German
         * SIGNAL EIN and SIGNAL AUS have 10.  A word with a bolt, as the
         * German BEWEGUNG, stands 16px wider. */
        switch (safe_word(st)) {
        case SAFE_NODE:    return TR(BAND_ARMED_NODE);
        case SAFE_RAIL:    return TR(BAND_NODE_RAIL);
        case SAFE_MOVE:    return TR(BAND_SAFE_MOVE);
        case SAFE_CONFIRM: return TR(BAND_CONFIRM_NODE);
        case SAFE_PORT:    return TR(BAND_NODE_PORT);
        default:           break;
        }
        if (st->prog_port >= 1u && st->prog_port <= 4u) {
            /* By its plug or its GPIO on the carrier, as every screen names
             * it: the number is the link's, which runs the other way. */
            if (prog_choice_gpio(st->prog_port) != PORT_NAME_NO_PIN) {
                char at[12];
                port_name_bench_port(st->prog_port, PORT_NAME_NO_PIN,
                                     PORT_NAME_SHORT, at, sizeof(at));
                snprintf(buf, n, TR(BAND_SAFE_PLUG), at);
            } else {
                snprintf(buf, n, TR(BAND_SAFE_PROG), (unsigned)st->prog_port);
            }
            return buf;
        }
        if (st->prog_port == UI_PROG_PORT_SOME) {
            return TR(BAND_SAFE_PROG_ANY);
        }
        return ui_band_safe_label(st);
    case UI_BAND_CHIP_FAULT:
        snprintf(buf, n, TR(BAND_FAULT), (unsigned)st->faults);
        return buf;
    case UI_BAND_CHIP_HWSTOP:
        return TR(BAND_HWSTOP);
    case UI_BAND_CHIP_MODE:
        return (st->mode != NULL) ? st->mode : "";
    case UI_BAND_CHIP_LINK:
        return st->link_up ? "LINK" : TR(BAND_NO_LINK);
    case UI_BAND_CHIP_SERVO:
        return (st->servo_id != NULL) ? st->servo_id : "";
    case UI_BAND_CHIP_RXPWM:
        return "RX>PWM";
    case UI_BAND_CHIP_PACK:
        return (pack_watch_sign() == PACK_WATCH_LOW) ? TR(BAND_PACK_LOW)
                                                     : TR(BAND_PACK_NOT_4S);
    case UI_BAND_CHIP_SUPPLY:
        band_supply_label(st->supply, BAND_SUPPLY_FULL, TR(ON), buf, n);
        return buf;
    default:
        return "";
    }
}

const char *ui_band_chip_text(const ui_bench_status_t *st, ui_band_chip_t chip,
                              char *buf, size_t n)
{
    return chip_label(st, chip, buf, n);
}

/**
 * @brief Whether @p chip names power that is on, drawn red with a bolt: the
 *        supply's while one of its outputs is on as read, RX>PWM while the
 *        receiver's pulses go out, and on a SAFE bench the servo node's rail
 *        and the servo MOVE SERVO moves.
 * @param st   the bench status
 * @param chip the chip
 * @return true when it does; false for outputs that do not answer, for a port
 *         that is only held and for a node's port with its rail off
 */
static bool chip_power_on(const ui_bench_status_t *st, ui_band_chip_t chip)
{
    if (chip == UI_BAND_CHIP_SUPPLY) {
        return band_supply_on(st->supply);
    }
    if (chip == UI_BAND_CHIP_RXPWM) {
        /* The pulses come with the ARM of the servo role. */
        return st->armed && st->armed_roles != (uint8_t)UI_ARMED_MOTOR;
    }
    return chip == UI_BAND_CHIP_ARMED && ui_band_safe_drives(st)
           && (safe_word(st) == SAFE_RAIL || safe_word(st) == SAFE_MOVE);
}

/**
 * @brief Whether the band draws @p chip for @p st.
 * @param st the bench status
 * @param chip the chip
 * @return true when it does; whether it fits is the layout's
 */
static bool chip_shown(const ui_bench_status_t *st, ui_band_chip_t chip)
{
    switch (chip) {
    case UI_BAND_CHIP_CLOCK: return st->run_seconds > 0 || st->armed;
    case UI_BAND_CHIP_ARMED: return true;
    /* HWSTOP takes FAULT's place, the other bits with it, so the row is
     * never wider than with FAULT: HWSTOP is 6 cells, FEHLER 7F 9. */
    case UI_BAND_CHIP_FAULT: return st->faults != 0 && !ui_band_hwstop(st);
    case UI_BAND_CHIP_HWSTOP: return ui_band_hwstop(st);
    case UI_BAND_CHIP_MODE:  return st->mode != NULL;
    case UI_BAND_CHIP_LINK:  return true;
    case UI_BAND_CHIP_SERVO: return st->servo_id != NULL
                                    && st->servo_id[0] != '\0';
    case UI_BAND_CHIP_RXPWM: return rxp_ui_active();
    case UI_BAND_CHIP_PACK:  return pack_watch_sign() != PACK_WATCH_OFF;
    case UI_BAND_CHIP_SUPPLY: return band_supply_shown(st->supply);
    default:                 return false;
    }
}

/*
 * The guide's "?" chip is the first left of STOP, 8px from it: x 802 to
 * 842.  Its place is kept on every screen with the band, drawn or not, so
 * the other chips stand still when a screen without guide pages opens.
 *
 * The other chips are laid out right to left from CHIP_GAP left of "?",
 * each placed at the right edge the previous one leaves, so no chip needs
 * another's width in advance and a long mode string cannot push the clock
 * under the ARMED badge.  One layout for drawing and for hit-testing, so a
 * tap finds the chip that is drawn.  A chip is 44px tall, 8px from the
 * band's top, its label in UI_FONT_BAND.  Chips stand CHIP_GAP (4) px apart
 * and each takes the CHIP_HIT (2) px beside it for a tap, so the strips
 * meet without overlapping.  A label, with LINK's dot or a bolt before it,
 * stands in the middle of its chip.  A chip is CHIP_INSET + CHIP_PAD_R (26) px
 * wider than its label, LINK's 38px and the supply's 30px.  The widest row, a clock of 10
 * hours or more, PROG BELEGT, FEHLER 7F, BENCH and LINK in German, is 528px
 * and starts at x 270, right of MOTOR & ESC's home tag, the widest (test_nav_bubble
 * measures every screen's), which ends at x 268.  The supply chip makes the
 * row longer than that; chips_layout() has what gives way to it.
 */
/** @brief A chip's top, from the band's: 8px. */
#define CHIP_Y     8
/** @brief A chip's height: 44px. */
#define CHIP_H     44
/** @brief The gap between two chips: 4px. */
#define CHIP_GAP   4
/** @brief The strip beside a chip a tap still finds it in: 2px. */
#define CHIP_HIT   (CHIP_GAP / 2)
/** @brief The label's start from the dot's pill's left edge: 22px. */
#define CHIP_INSET 22
/** @brief The left end of a dot's ring from there: 11px less its 7. */
#define CHIP_RING_X 4
/** @brief The "?" chip's width: 40px. */
#define GUIDE_W    40
/** @brief The "?" chip's distance to STOP: 8px. */
#define GUIDE_GAP  8
/** @brief A label's end from its chip's right edge: 4px. */
#define CHIP_PAD_R 4
/** @brief The supply chip's 4px more: its last letter then stands 6px from
 *         the round end's edge, as its dot does from the left one.  The
 *         other chips have no room for it: 4px on each of the four would
 *         start the widest row at x 256, under the home tag. */
#define CHIP_PAD_SUPPLY 4
/** @brief LINK's dot: 12px more right of its label. */
#define CHIP_DOT_W 12      /* more right of LINK's label */
/**
 * @brief The least left edge of a chip: 272px, right of the widest home
 *        tag (MOTOR & ESC's ends at x 268).  Only the servo chip, the
 *        last, can reach it: it shows its id's dash and 5 characters
 *        (`-0000A`, 86px) where the whole id does not fit right of it,
 *        and is left out where that does not fit either.
 */
#define CHIP_MIN_X 272
/** @brief The chips from STOP leftwards; the servo chip last. */
static const ui_band_chip_t k_order[] = {
    UI_BAND_CHIP_CLOCK, UI_BAND_CHIP_ARMED, UI_BAND_CHIP_SUPPLY,
    UI_BAND_CHIP_PACK, UI_BAND_CHIP_HWSTOP,
    UI_BAND_CHIP_FAULT, UI_BAND_CHIP_MODE, UI_BAND_CHIP_LINK,
    UI_BAND_CHIP_RXPWM, UI_BAND_CHIP_SERVO,
};

/** @brief The chips the band shows and their places. */
typedef struct {
    bool       on[UI_BAND_CHIP_COUNT];  /**< the chips the band shows   */
    gfx_rect_t r[UI_BAND_CHIP_COUNT];   /**< each one's place, panel px */
    bool       servo_short;             /**< the servo chip shows `-XXXXX` */
    band_supply_form_t supply;          /**< the supply chip's text        */
    bool       pack_short;              /**< the pack's sign shows `4S`    */
} chips_t;

/** @brief What a pass of the layout leaves out, a bit each. @{ */
#define SKIP_MODE  0x01u  /**< the mode chip */
#define SKIP_CLOCK 0x02u  /**< the run clock */
#define SKIP_PACK  0x04u  /**< the pack's sign */
#define SHORT_PACK 0x08u  /**< the pack's sign reads `4S` alone */
/** @} */

/**
 * @brief The label @p chip shows where the layout @p l placed it: the
 *        servo chip's short form, the supply chip's form, else chip_label().
 * @param st the bench status
 * @param l the layout
 * @param chip the chip
 * @param buf room for a formatted label
 * @param n its size, bytes
 * @return the label, as chip_label() gives it
 */
static const char *placed_label(const ui_bench_status_t *st,
                                const chips_t *l, ui_band_chip_t chip,
                                char *buf, size_t n)
{
    const char *label = chip_label(st, chip, buf, n);
    if (chip == UI_BAND_CHIP_SERVO && l->servo_short) {
        const size_t len = strlen(label);
        /* The dash and the 5 characters after it. */
        return (len > 6u) ? label + len - 6u : label;
    }
    if (chip == UI_BAND_CHIP_SUPPLY) {
        band_supply_label(st->supply, l->supply, TR(ON), buf, n);
        return buf;
    }
    if (chip == UI_BAND_CHIP_PACK && l->pack_short) {
        return "4S";
    }
    return label;
}

/**
 * @brief One pass of the layout from STOP leftwards.
 * @param st   The bench status.
 * @param l    The layout, filled.
 * @param skip The chips left out, SKIP_* bits.
 * @param form The supply chip's text.
 */
static void chips_pass(const ui_bench_status_t *st, chips_t *l,
                       unsigned skip, band_supply_form_t form)
{
    memset(l, 0, sizeof(*l));
    l->supply = form;
    l->pack_short = (skip & SHORT_PACK) != 0u;
    int right = ui_band_guide_rect().x - CHIP_GAP;
    for (size_t i = 0; i < sizeof(k_order) / sizeof(k_order[0]); ++i) {
        const ui_band_chip_t chip = k_order[i];
        if (!chip_shown(st, chip)
            || ((skip & SKIP_MODE) != 0u && chip == UI_BAND_CHIP_MODE)
            || ((skip & SKIP_CLOCK) != 0u && chip == UI_BAND_CHIP_CLOCK)
            || ((skip & SKIP_PACK) != 0u && chip == UI_BAND_CHIP_PACK)) {
            continue;
        }
        char buf[24];
        const char *label = placed_label(st, l, chip, buf, sizeof(buf));
        /* LINK alone carries a dot. */
        int w = CHIP_INSET + gfx_text_width(UI_FONT_BAND, label, 1)
                + CHIP_PAD_R + (chip == UI_BAND_CHIP_LINK ? CHIP_DOT_W : 0)
                + (chip == UI_BAND_CHIP_SUPPLY || chip_power_on(st, chip)
                       ? CHIP_PAD_SUPPLY : 0);
        if (chip == UI_BAND_CHIP_RXPWM && right - w < CHIP_MIN_X) {
            /* No room left of the home tag: the widest rows drop it. */
            continue;
        }
        if (chip == UI_BAND_CHIP_SERVO && right - w < CHIP_MIN_X) {
            l->servo_short = true;
            label = placed_label(st, l, chip, buf, sizeof(buf));
            w = CHIP_INSET + gfx_text_width(UI_FONT_BAND, label, 1)
                + CHIP_PAD_R;
            if (right - w < CHIP_MIN_X) {
                continue;
            }
        }
        l->on[chip] = true;
        l->r[chip]  = (gfx_rect_t){ (int16_t)(right - w), CHIP_Y,
                                    (int16_t)w, CHIP_H };
        right = right - w - CHIP_GAP;
    }
}

/**
 * @brief Whether a laid out row reaches into the home tag's place.
 * @param l The layout.
 * @return true when a chip starts more than CHIP_HIT left of CHIP_MIN_X.
 */
static bool chips_past(const chips_t *l)
{
    for (int c = UI_BAND_CHIP_NONE + 1; c < UI_BAND_CHIP_COUNT; ++c) {
        if (l->on[c] && l->r[c].x < CHIP_MIN_X - CHIP_HIT) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Lay out a row with the supply chip or the pack's in it.
 *
 * The run clock gives way first, as soon as the row does not hold every
 * chip whole.  The servo chip's id is shortened next, then RX>PWM and the
 * servo chip go, then the mode chip, and last the supply chip's own text:
 * its word ON, then every voltage but the highest.  The pack's sign is
 * shortened to `4S` after that, and left out where that does not fit
 * either; its alert still comes back.  The arm chip, FAULT or HWSTOP, LINK
 * and the supply's voltage always stand.
 * @param st The bench status.
 * @param l  The layout, filled.
 */
static void supply_layout(const ui_bench_status_t *st, chips_t *l)
{
    chips_pass(st, l, 0u, BAND_SUPPLY_FULL);
    if (!chips_past(l) && !l->servo_short
        && l->on[UI_BAND_CHIP_RXPWM] == chip_shown(st, UI_BAND_CHIP_RXPWM)) {
        return;
    }
    chips_pass(st, l, SKIP_CLOCK, BAND_SUPPLY_FULL);
    if (!chips_past(l)
        && l->on[UI_BAND_CHIP_SERVO] == chip_shown(st, UI_BAND_CHIP_SERVO)) {
        return;
    }
    chips_t without;
    chips_pass(st, &without, SKIP_CLOCK | SKIP_MODE, BAND_SUPPLY_FULL);
    if (chips_past(l) || without.on[UI_BAND_CHIP_SERVO]) {
        *l = without;
    }
    for (int f = (int)BAND_SUPPLY_SHORT;
         f < (int)BAND_SUPPLY_FORMS && chips_past(l); ++f) {
        chips_pass(st, l, SKIP_CLOCK | SKIP_MODE, (band_supply_form_t)f);
    }
    static const unsigned k_pack[] = { SHORT_PACK, SKIP_PACK };
    for (int i = 0; i < 2 && l->on[UI_BAND_CHIP_PACK] && chips_past(l); ++i) {
        chips_pass(st, l, SKIP_CLOCK | SKIP_MODE | k_pack[i], l->supply);
    }
}

/**
 * @brief Lay out the chips @p st shows, from STOP leftwards.
 *
 * Where the servo chip does not fit even in its short form, the mode chip
 * makes room for it: LINK still tells BENCH from SIM, and SIMULATION
 * still covers a simulated bench.  In the widest row of all, a clock of
 * 10 hours or more, ARMED SERVO, FEHLER and LINK in German, the servo chip
 * is left out.  A row whose arm chip names the servo node (`ARMED MOTOR +
 * NODE`) and would start left of the home tag's 2px drops the mode chip
 * too.  A row with the supply chip or the pack's follows supply_layout().
 * @param st The bench status.
 * @param l The layout, filled.
 */
static void chips_layout(const ui_bench_status_t *st, chips_t *l)
{
    if (chip_shown(st, UI_BAND_CHIP_SUPPLY)
        || chip_shown(st, UI_BAND_CHIP_PACK)) {
        supply_layout(st, l);
        return;
    }
    chips_pass(st, l, 0u, BAND_SUPPLY_FULL);
    /* A row the servo node's words widen past CHIP_MIN_X drops the mode
     * chip as well. */
    const bool past = st->node != UI_NODE_NONE && chips_past(l);
    if (((chip_shown(st, UI_BAND_CHIP_SERVO) && !l->on[UI_BAND_CHIP_SERVO])
         || past)
        && l->on[UI_BAND_CHIP_MODE]) {
        chips_t without;
        chips_pass(st, &without, SKIP_MODE, BAND_SUPPLY_FULL);
        if (past || without.on[UI_BAND_CHIP_SERVO]) {
            *l = without;
        }
    }
}

gfx_rect_t ui_band_guide_rect(void)
{
    return (gfx_rect_t){ (int16_t)(PANEL_W - STOP_W - STOP_M - GUIDE_GAP
                                   - GUIDE_W),
                         CHIP_Y, GUIDE_W, CHIP_H };
}

bool ui_band_guide_at(int x, int y)
{
    const gfx_rect_t r = ui_band_guide_rect();
    return y >= 0 && y < UI_BAND_H && x >= r.x - CHIP_HIT
           && x < r.x + r.w + CHIP_HIT;
}

/**
 * @brief Draw the "?" chip: an accent "?" on the chips' sunk fill, and the
 *        dark text of the bright fills on the accent while the guide is
 *        open.
 * @param c     The panel's canvas.
 * @param guide What the band shows of the guide.
 */
static void guide_render(gfx_canvas_t *c, ui_band_guide_t guide)
{
    if (guide == UI_BAND_GUIDE_NONE) {
        return;
    }
    const gfx_rect_t r = ui_band_guide_rect();
    const bool open = guide == UI_BAND_GUIDE_OPEN;
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, r.h / 2,
                        open ? ui_theme_color(UI_C_ACCENT)
                             : ui_theme_color(UI_C_PANEL_SUNK));
    gfx_text_in(c, r, "?", UI_FONT_TAG,
                open ? ui_fill_ink(ui_theme_color(UI_C_ACCENT))
                     : ui_theme_color(UI_C_ACCENT),
                1, GFX_ALIGN_CENTER);
}

bool ui_band_chip_rect(const ui_bench_status_t *st, ui_band_chip_t chip,
                       gfx_rect_t *out)
{
    if (st == NULL || chip <= UI_BAND_CHIP_NONE
        || chip >= UI_BAND_CHIP_COUNT) {
        return false;
    }
    chips_t l;
    chips_layout(st, &l);
    if (l.on[chip] && out != NULL) {
        *out = l.r[chip];
    }
    return l.on[chip];
}

ui_band_chip_t ui_band_chip_at(const ui_bench_status_t *st, int x, int y)
{
    if (st == NULL || y < 0 || y >= UI_BAND_H) {
        return UI_BAND_CHIP_NONE;
    }
    chips_t l;
    chips_layout(st, &l);
    for (int chip = UI_BAND_CHIP_NONE + 1; chip < UI_BAND_CHIP_COUNT; ++chip) {
        if (l.on[chip] && x >= l.r[chip].x - CHIP_HIT
            && x < l.r[chip].x + l.r[chip].w + CHIP_HIT) {
            return (ui_band_chip_t)chip;
        }
    }
    return UI_BAND_CHIP_NONE;
}

/* ----------------------------------------------------------- the bubble */

/*
 * The bubble is the DELETE question's box of LOGS: a panel with its border
 * and a title tab, the text in UI_FONT_BAND (10 x 20).  It opens 4px under
 * the band, 8px in from the panel's edges at most.  A bubble is 640px
 * wide, 60 cells of text; FAULT's and HWSTOP's span the panel less 8px
 * each side and the text's 16px padding: 976px, 97 cells on the 1024px
 * panel, so the seven bits and their advice fit above the alert band in
 * either language.
 */
/** @brief A help bubble's width: 640px, 60 cells of text. */
#define HELP_W       640
/** @brief A bubble's least distance to the panel's edges: 8px. */
#define HELP_M       8
/** @brief A bubble's top under the band: 4px. */
#define HELP_GAP     4
#define HELP_PAD     16     /**< text from the bubble's sides            */
#define HELP_TOP     30     /**< the first line from the top: tab and 10 */
/** @brief The last line to the bubble's bottom edge: 10px. */
#define HELP_BOTTOM  10
/** @brief A bubble line to the next: 21px. */
#define HELP_PITCH   21
/** @brief More between two paragraphs: 4px. */
#define HELP_PARA    4      /* more between two paragraphs             */

/** @brief One paragraph, and one line of it.  Static: the bubble is drawn
 *         by the render loop alone, and the render task's stack is
 *         budgeted. */
typedef struct {
    char para[640];  /**< the paragraph */
    char line[400];  /**< one line of it */
} bubble_buf_t;

/** @brief The bubble's buffers. */
static bubble_buf_t s_bubble;

/* The link_fault_t bits by name.  `never` marks a bit no firmware of this
 * release sets: STATUS's bitmap is written in one place on the
 * IOmcu, from safety_gate_status(), the flash store and the loop's
 * watchdog (loop_watch_fault()), which set LINK_SILENT, HEARTBEAT,
 * STORE_OFF and WATCHDOG and nothing else. */
static const struct {
    uint16_t     bit;  /**< the fault bit */
    const char  *name;  /**< the bit's name */
    ui_text_id_t text;  /**< the text that says what it means */
    bool         never;  /**< no firmware of this release sets the bit */
} k_bits[] = {
    { LINK_FAULT_LINK_SILENT, "LINK_SILENT", TX_BH_F_LINK_SILENT, false },
    { LINK_FAULT_OVERCURRENT, "OVERCURRENT", TX_BH_F_OVERCURRENT, true  },
    { LINK_FAULT_OVERTEMP,    "OVERTEMP",    TX_BH_F_OVERTEMP,    true  },
    { LINK_FAULT_STALL,       "STALL",       TX_BH_F_STALL,       true  },
    { LINK_FAULT_HEARTBEAT,   "HEARTBEAT",   TX_BH_F_HEARTBEAT,   false },
    { LINK_FAULT_VERSION,     "VERSION",     TX_BH_F_VERSION,     true  },
    { LINK_FAULT_STORE_OFF,   "STORE_OFF",   TX_BH_F_STORE_OFF,   false },
    { LINK_FAULT_WATCHDOG,    "WATCHDOG",    TX_BH_F_WATCHDOG,    false },
};  /**< the link_fault_t bits by name, in bit order */

/**
 * @brief Paragraph @p i of the FAULT bubble into s_bubble.para: one per bit that is set,
 * in bit order, then the bits this panel has no name for, then the advice
 * when a bit no firmware of this release sets is among them.
 * @param faults the fault bits, LINK_FAULT_*
 * @param i the paragraph, from 0
 * @return false past the last
 */
static bool fault_para(uint16_t faults, int i)
{
    int  n    = 0;
    bool odd  = false;
    uint16_t known = 0u;
    for (size_t b = 0; b < sizeof(k_bits) / sizeof(k_bits[0]); ++b) {
        known = (uint16_t)(known | k_bits[b].bit);
        if ((faults & k_bits[b].bit) == 0u) {
            continue;
        }
        odd = odd || k_bits[b].never;
        if (n++ == i) {
            snprintf(s_bubble.para, sizeof(s_bubble.para), "%s (%02X): %s%s%s",
                     k_bits[b].name, (unsigned)k_bits[b].bit,
                     ui_tr(k_bits[b].text), k_bits[b].never ? " " : "",
                     k_bits[b].never ? TR(BH_F_NEVER) : "");
            return true;
        }
    }
    const uint16_t other = (uint16_t)(faults & (uint16_t)~known);
    if (other != 0u) {
        odd = true;
        if (n++ == i) {
            snprintf(s_bubble.para, sizeof(s_bubble.para), TR(BH_F_OTHER),
                     (unsigned)other);
            return true;
        }
    }
    if (odd && n == i) {
        snprintf(s_bubble.para, sizeof(s_bubble.para), "%s", TR(BH_F_FLASH));
        return true;
    }
    return false;
}

bool ui_band_supply_button(band_supply_id_t o)
{
    switch (o) {
    case BAND_SUPPLY_MAIN:
        return supply_screen_output_live();
    case BAND_SUPPLY_PROG5V:
        return prog5v_box_live() && prog5v_box_stops();
    case BAND_SUPPLY_NODE: {
        const srvn_rail_t r = srvn_rail(srvn_screen_view());
        return r == SRVN_RAIL_ON || r == SRVN_RAIL_STARTING;
    }
    case BAND_SUPPLY_COUNT:
    default:
        return false;
    }
}

/**
 * @brief The line of an output that is on, into s_bubble.para.
 * @param o   The output.
 * @param v   Its voltage.
 * @param off What switches it off.
 */
static void supply_line(band_supply_id_t o, const char *v, const char *off)
{
    char *p = s_bubble.para;
    const size_t n = sizeof(s_bubble.para);

    if (o == BAND_SUPPLY_MAIN) {
        snprintf(p, n, TR(BH_SUPPLY_MAIN), v, off);
    } else if (o == BAND_SUPPLY_PROG5V) {
        snprintf(p, n, TR(BH_SUPPLY_PROG5V), v, off);
    } else {
        snprintf(p, n, TR(BH_SUPPLY_NODE), v, off);
    }
}

/**
 * @brief Line @p i of the supply chip's bubble into s_bubble.para: one for
 *        each output that is on or not known, with its voltage and what
 *        switches it off now, then one while an output is not known.
 *
 * That is the button of the output's screen while it takes a press
 * (ui_band_supply_button()), else STOP, which acts in every phase of a
 * programmer's session.  A servo node without a reading of its rail may be
 * out of reach of both: it switches the rail off itself, 300ms after the
 * last KEEPALIVE and at the link's end (NODE_SRV_KA_MS), and its IOmcu does
 * once the node's heartbeat stops.
 * @param s The outputs, BAND_SUPPLY_COUNT of them.
 * @param i The line.
 * @return false past the last.
 */
static bool supply_para(const band_supply_t *s, int i)
{
    static const struct {
        ui_text_id_t off;   /**< the button that switches it off */
        ui_screen_id_t on;  /**< the screen the button is on */
    } k_out[BAND_SUPPLY_COUNT] = {
        [BAND_SUPPLY_MAIN]   = { TX_SUP_OUTPUT_OFF, SCREEN_SUPPLY },
        [BAND_SUPPLY_PROG5V] = { TX_P5_OFF, SCREEN_SUPPLY },
        [BAND_SUPPLY_NODE]   = { TX_SVN_RAIL_OFF, SCREEN_SERVO_NODE },
    };
    int n = 0;
    for (int o = 0; o < (int)BAND_SUPPLY_COUNT; ++o) {
        if (s[o].state != (uint8_t)BAND_SUPPLY_OFF && n++ == i) {
            if (o == (int)BAND_SUPPLY_NODE
                && s[o].state == (uint8_t)BAND_SUPPLY_UNKNOWN) {
                snprintf(s_bubble.para, sizeof(s_bubble.para), "%s",
                         TR(BH_SUPPLY_NODE_LOST));
                return true;
            }
            char v[12];
            char off[48] = "STOP";
            band_supply_volts(&s[o], v, sizeof(v));
            if (ui_band_supply_button((band_supply_id_t)o)) {
                snprintf(off, sizeof(off), TR(BH_SUPPLY_AT),
                         ui_tr(k_out[o].off), ui_router_title(k_out[o].on));
            }
            supply_line((band_supply_id_t)o, v, off);
            return true;
        }
    }
    if (band_supply_unknown(s) && n == i) {
        snprintf(s_bubble.para, sizeof(s_bubble.para), "%s",
                 TR(BH_SUPPLY_LOST));
        return true;
    }
    return false;
}

/**
 * @brief Paragraph @p i of @p chip's bubble into s_bubble.para.
 * @param st the bench status; not NULL
 * @param chip the chip
 * @param i the paragraph, from 0
 * @return false past the last
 */
static bool help_para(const ui_bench_status_t *st, ui_band_chip_t chip,
                      int i)
{
    ui_text_id_t ids[4];
    int n = 0;
    switch (chip) {
    case UI_BAND_CHIP_FAULT:
        return fault_para(st->faults, i);
    case UI_BAND_CHIP_HWSTOP:
        /* What it is and how it clears, then the bits beside it as the
         * FAULT box has them. */
        if (i >= 2) {
            return fault_para((uint16_t)(st->faults
                                         & (uint16_t)~LINK_FAULT_HEARTBEAT),
                              i - 2);
        }
        ids[n++] = TX_BH_HWSTOP;
        ids[n++] = TX_BH_HWSTOP_CLEAR;
        break;
    case UI_BAND_CHIP_LINK:
        ids[n++] = st->link_up ? TX_BH_LINK_UP : TX_BH_NO_LINK;
        /* The frames the IOmcu refused, as MOTOR & ESC's header strip
         * has them, while the link is up and there are any. */
        if (i == n && ui_link_refused_label(st, s_bubble.para, sizeof(s_bubble.para))) {
            return true;
        }
        break;
    case UI_BAND_CHIP_MODE:
        /* The two modes ui_band_mode() names, LA and INJECT; another
         * string has no text, and its bubble is its title. */
        if (st->mode != NULL && strcmp(st->mode, ui_band_mode(true)) == 0) {
            ids[n++] = TX_BH_MODE_BENCH;
        } else if (st->mode != NULL
                   && strcmp(st->mode, ui_band_mode(false)) == 0) {
            ids[n++] = TX_BH_MODE_SIM;
        } else if (st->mode != NULL
                   && strcmp(st->mode, ui_band_mode_la()) == 0) {
            ids[n++] = TX_BH_MODE_LA;
        }
#ifdef RCBENCH_TOUCH_INJECTOR
        else if (st->mode != NULL
                 && strcmp(st->mode, ui_band_mode_inject()) == 0) {
            ids[n++] = TX_BH_MODE_INJECT;
            ids[n++] = TX_BH_MODE_INJECT_LOST;
        }
#endif
        break;
    case UI_BAND_CHIP_ARMED:
        if (st->stop_latched) {
            if (st->node == UI_NODE_LOST) {
                ids[n++] = TX_BH_NODE_LOST;
            }
            ids[n++] = TX_BH_STOP;
            ids[n++] = TX_BH_STOP_RESET;
            break;
        }
        if (!st->armed) {
            const safe_word_t w = safe_word(st);
            switch (w) {
            case SAFE_NODE:    ids[n++] = TX_BH_NODE_ARMED;   break;
            case SAFE_RAIL:    ids[n++] = TX_BH_NODE_POWER;   break;
            case SAFE_MOVE:    ids[n++] = TX_BH_SAFE_MOVE;    break;
            case SAFE_CONFIRM: ids[n++] = TX_BH_NODE_CONFIRM; break;
            case SAFE_PORT:    ids[n++] = srvn_rail(srvn_screen_view()) == SRVN_RAIL_STARTING
                                              ? TX_BH_NODE_PORT_START : TX_BH_NODE_PORT;
                break;
            case SAFE_PROG:    ids[n++] = TX_BH_SAFE_PROG;    break;
            default:           break;
            }
            ids[n++] = w == SAFE_NODE  ? TX_BH_NODE_SAFE
                       : power_off(st) && !st->prog_moving
                           ? TX_BH_SAFE : TX_BH_SIGNAL_OFF;
            break;
        }
        switch (st->armed_roles & (UI_ARMED_MOTOR | UI_ARMED_SERVO)) {
        case UI_ARMED_MOTOR: ids[n++] = TX_BH_ARMED_MOTOR; break;
        case UI_ARMED_SERVO: ids[n++] = TX_BH_ARMED_SERVO; break;
        default:             ids[n++] = TX_BH_ARMED_ALL;   break;
        }
        ids[n++] = TX_BH_ARMED_REST;
        if (st->node == UI_NODE_ARMED) {
            ids[n++] = TX_BH_NODE_ARMED;
        }
        if (!st->link_up) {
            ids[n++] = TX_BH_ARMED_SIM;
        }
        break;
    case UI_BAND_CHIP_CLOCK:
        ids[n++] = TX_BH_CLOCK;
        break;
    case UI_BAND_CHIP_RXPWM:
        ids[n++] = TX_BH_RXPWM;
        ids[n++] = TX_BH_RXPWM_OFF;
        break;
    case UI_BAND_CHIP_SUPPLY:
        return supply_para(st->supply, i);
    case UI_BAND_CHIP_PACK:
        /* The alert's words with the volts of now, or that there are none. */
        if (i == 0 && pack_watch_why(s_bubble.para,
                                     sizeof(s_bubble.para))[0] != '\0') {
            return true;
        }
        ids[n++] = TX_BH_PACK_BLIND;
        ids[n++] = TX_BH_PACK;
        break;
    case UI_BAND_CHIP_SERVO:
        ids[n++] = (st->servo_from == (uint8_t)SERVO_ACTIVE_NEW)
                       ? TX_BH_SERVO_NEW
                   : (st->servo_from == (uint8_t)SERVO_ACTIVE_PICK)
                       ? TX_BH_SERVO_PICK
                   : (st->servo_from == (uint8_t)SERVO_ACTIVE_TYPED)
                       ? TX_BH_SERVO_TYPED
                       : TX_BH_SERVO_SCAN;
        if (st->servo_run) {
            ids[n++] = TX_BH_SERVO_RUN;
        }
        ids[n++] = TX_BH_SERVO_GOES;
        break;
    default:
        break;
    }
    if (i < 0 || i >= n) {
        return false;
    }
    snprintf(s_bubble.para, sizeof(s_bubble.para), "%s", ui_tr(ids[i]));
    return true;
}

/**
 * @brief The bubble's text from (@p x, @p y), each paragraph broken into
 *        lines of @p cells.
 *
 * Draws when @p c is not NULL and measures either way, so the bubble is
 * measured by the code that draws it.
 * @param c     The canvas, or NULL to measure.
 * @param st    The bench status the text follows.
 * @param chip  The chip whose bubble it is.
 * @param x     The text's left edge.
 * @param y     Its top.
 * @param cells The cells of a line.
 * @return The text's height in pixels.
 */
static int help_body(gfx_canvas_t *c, const ui_bench_status_t *st,
                     ui_band_chip_t chip, int x, int y, int cells)
{
    int h = 0;
    for (int i = 0; help_para(st, chip, i); ++i) {
        if (i > 0) {
            h += HELP_PARA;
        }
        const char *at = s_bubble.para;
        while (*at == ' ') {
            ++at;
        }
        while (*at != '\0') {
            const size_t len = ui_wrap_len(at, cells);
            if (c != NULL) {
                const size_t k = (len < sizeof(s_bubble.line)) ? len
                                                        : sizeof(s_bubble.line) - 1u;
                memcpy(s_bubble.line, at, k);
                s_bubble.line[k] = '\0';
                gfx_text(c, x, y + h, s_bubble.line, UI_FONT_BAND, UI_TEXT, 1);
            }
            h += HELP_PITCH;
            at += len;
            while (*at == ' ') {
                ++at;
            }
        }
    }
    return h;
}

/**
 * @brief The cells of a line of a bubble @p w px wide.
 * @param w The bubble's width.
 * @return Its width less the padding, in cells of UI_FONT_BAND.
 */
static int help_cells(int w)
{
    return (w - 2 * HELP_PAD) / gfx_text_width(UI_FONT_BAND, "M", 1);
}

const char *ui_band_help_line(const ui_bench_status_t *st, ui_band_chip_t chip,
                              int i)
{
    return st != NULL && help_para(st, chip, i) ? s_bubble.para : NULL;
}

bool ui_band_help_rect(const ui_bench_status_t *st, ui_band_chip_t chip,
                       gfx_rect_t *out)
{
    gfx_rect_t at;
    if (!ui_band_chip_rect(st, chip, &at)) {
        return false;
    }
    const int w = (chip == UI_BAND_CHIP_FAULT || chip == UI_BAND_CHIP_HWSTOP)
                      ? PANEL_W - 2 * HELP_M
                      : HELP_W;
    int x = at.x;
    if (x + w > PANEL_W - HELP_M) {
        x = PANEL_W - HELP_M - w;
    }
    if (x < HELP_M) {
        x = HELP_M;
    }
    const int h = HELP_TOP + help_body(NULL, st, chip, 0, 0, help_cells(w))
                  + HELP_BOTTOM;
    if (out != NULL) {
        *out = (gfx_rect_t){ (int16_t)x, (int16_t)(UI_BAND_H + HELP_GAP),
                             (int16_t)w, (int16_t)h };
    }
    return true;
}

void ui_band_help_render(gfx_canvas_t *c, const ui_bench_status_t *st,
                         ui_band_chip_t chip)
{
    gfx_rect_t r;
    if (c == NULL || !ui_band_help_rect(st, chip, &r)) {
        return;
    }
    gfx_color_t accent = ui_theme_color(UI_C_ACCENT);
    if (chip_power_on(st, chip)) {
        accent = ui_theme_color(UI_C_DANGER_FILL);
    } else if (chip == UI_BAND_CHIP_FAULT || chip == UI_BAND_CHIP_SUPPLY
        || (chip == UI_BAND_CHIP_ARMED && ui_band_safe_drives(st))) {
        accent = ui_theme_color(UI_C_WARN);
    } else if (chip == UI_BAND_CHIP_LINK) {
        accent = st->link_up ? ui_theme_color(UI_C_OK)
                             : ui_theme_color(UI_C_DANGER);
    } else if (chip == UI_BAND_CHIP_HWSTOP || chip == UI_BAND_CHIP_PACK
               || (chip == UI_BAND_CHIP_ARMED && armed_badge(st))) {
        accent = ui_theme_color(UI_C_DANGER);
    }
    char buf[24];
    ui_panel(c, r, chip_label(st, chip, buf, sizeof(buf)), accent);
    (void)help_body(c, st, chip, r.x + HELP_PAD, r.y + HELP_TOP,
                    help_cells(r.w));
}

/* ----------------------------------------------------------- the band */

/**
 * @brief How @p chip is drawn for @p st: its dot, 0 for none, its fill and
 *        its text.
 * @param st the bench's status
 * @param chip the chip
 * @param dot its dot's colour, UI_PILL_NO_DOT for none
 * @param fill its fill
 * @param ink its text colour: the theme's text, the ink of a fill on
 *        FAULT's warning, HWSTOP and the armed badge, and red for power that
 *        is on
 */
static void chip_look(const ui_bench_status_t *st, ui_band_chip_t chip,
                      gfx_color_t *dot, gfx_color_t *fill, gfx_color_t *ink)
{
    *dot  = UI_PILL_NO_DOT;
    *fill = ui_theme_color(UI_C_PANEL_SUNK);
    *ink  = ui_theme_color(UI_C_TEXT);
    if (chip_power_on(st, chip)) {
        /* An outline (power_chip()): ARMED and STOP stay the full reds. */
        *ink = ui_theme_color(UI_C_DANGER);
        return;
    }
    switch (chip) {
    case UI_BAND_CHIP_ARMED:
        /* ARMED is a filled badge rather than a coloured dot, so the
         * armed state is readable by shape at arm's length, not by
         * colour alone.  It names the role an arm covers when it
         * covers one: an arm on MOTOR leaves the servos without a
         * pulse, and one on SERVO the motor.  A latched stop reads STOP
         * on the same red badge. */
        if (armed_badge(st)) {
            *fill = ui_theme_color(UI_C_DANGER_FILL);
            *ink  = ui_fill_ink(*fill);
        } else if (ui_band_safe_drives(st)) {
            /* SAFE with a port held, or a node's port on without its rail:
             * the warning's amber, as FAULT's. */
            *fill = ui_theme_color(UI_C_WARN_FILL);
            *ink  = ui_fill_ink(*fill);
        }
        break;
    case UI_BAND_CHIP_FAULT:
    case UI_BAND_CHIP_SUPPLY:
        /* A fault, or an output that does not answer: look here.  Power that
         * is on is chip_power_on()'s. */
        *fill = ui_theme_color(UI_C_WARN_FILL);
        *ink  = ui_fill_ink(*fill);
        break;
    case UI_BAND_CHIP_PACK:
        /* The red badge: unplug the pack. */
    case UI_BAND_CHIP_HWSTOP:
        /* The latched STOP's red badge: the bench is stopped. */
        *fill = ui_theme_color(UI_C_DANGER_FILL);
        *ink  = ui_fill_ink(*fill);
        break;
    case UI_BAND_CHIP_LINK:
        *dot = st->link_up ? ui_theme_color(UI_C_OK)
                           : ui_theme_color(UI_C_DANGER);
        break;
    case UI_BAND_CHIP_RXPWM:
        /* Mapped and heard, no pulses yet: a fact, no colour.  Driving is
         * chip_power_on()'s. */
        break;
    case UI_BAND_CHIP_SERVO:
        /* A run holds the servo: the accent's fill, fixed to its end. */
        if (st->servo_run) {
            *fill = ui_theme_color(UI_C_ACCENT);
            *ink  = ui_fill_ink(*fill);
        }
        break;
    default:
        break;
    }
}

bool ui_band_chip_colors(const ui_bench_status_t *st, ui_band_chip_t chip,
                         gfx_color_t *fill, gfx_color_t *ink)
{
    if (st == NULL || chip <= UI_BAND_CHIP_NONE
        || chip >= UI_BAND_CHIP_COUNT) {
        return false;
    }
    gfx_color_t dot, f, i;
    chip_look(st, chip, &dot, &f, &i);
    if (fill != NULL) {
        *fill = f;
    }
    if (ink != NULL) {
        *ink = i;
    }
    return true;
}

/** @brief The latched STOP's frame: 3px. */
#define STOP_RING 3

/**
 * @brief STOP's fill: red, lighter while pressed unlatched; latched, red
 *        fading to the frame's colour across the reset's hold.  The hold's
 *        flash over either.
 * @param latched a stop is latched
 * @param stop    the press and the hold, or NULL
 * @return the fill
 */
static gfx_color_t stop_body(bool latched, const ui_band_stop_t *stop)
{
    const gfx_color_t red = ui_theme_color(UI_C_DANGER_FILL);
    const bool pressed = stop != NULL && stop->pressed;
    const int flash = (stop != NULL) ? stop->flash_ms : 0;
    if (!latched) {
        return ui_hold_flash(pressed ? ui_press_fill(red) : red,
                             flash);
    }
    return ui_hold_flash(ui_hold_fill(red, ui_theme_color(UI_C_TEXT),
                                      (stop != NULL) ? stop->held_s : 0.0f),
                         flash);
}

/**
 * @brief Draw STOP: the red button, its word 2.9mm tall, or latched the red button in a frame of
 *        the text's colour with STOPPED over HOLD 2s TO RESET.
 * @param c       the canvas
 * @param latched a stop is latched
 * @param stop    the press and the hold, or NULL
 */
static void stop_render(gfx_canvas_t *c, bool latched,
                        const ui_band_stop_t *stop)
{
    const gfx_rect_t r = ui_band_stop_rect();
    const gfx_color_t body = stop_body(latched, stop);
    if (!latched) {
        /* The press lightens the fill in the button; the flash is a fill
         * of its own. */
        const bool flashing = stop != NULL && stop->flash_ms > 0;
        ui_button_font(c, r, "STOP",
                       flashing ? body : ui_theme_color(UI_C_DANGER_FILL),
                       !flashing && stop != NULL && stop->pressed, true,
                       UI_FONT_HEAD);
        return;
    }
    /* Not yellow: red on yellow marks a hardware emergency stop. */
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CTL,
                        ui_theme_color(UI_C_TEXT));
    gfx_fill_round_rect(c, r.x + STOP_RING, r.y + STOP_RING,
                        r.w - 2 * STOP_RING, r.h - 2 * STOP_RING,
                        UI_R_CTL - STOP_RING, body);
    const gfx_color_t ink = ui_fill_ink(body);
    /* Two lines inside the frame's 42px: 20px of UI_FONT_BAND, 2px, 16px
     * of UI_FONT_LABEL. */
    const int top = r.y + STOP_RING + 2;
    const gfx_rect_t l1 = { r.x, (int16_t)top, r.w, 20 };
    const gfx_rect_t l2 = { r.x, (int16_t)(top + 22), r.w, 16 };
    gfx_text_in(c, l1, TR(STOP_LATCHED_1), UI_FONT_BAND, ink, 1,
                GFX_ALIGN_CENTER);
    gfx_text_in(c, l2, TR(STOP_LATCHED_2), UI_FONT_LABEL, ink, 1,
                GFX_ALIGN_CENTER);
}

uint32_t ui_band_key(const char *title, bool show_home,
                     const ui_bench_status_t *st, const ui_band_stop_t *stop,
                     bool home_pressed, ui_band_guide_t guide)
{
    uint32_t h = GFX_KEY_SEED;
    const bool latched = st != NULL && st->stop_latched;
    const uint8_t flags[6] = {
        (uint8_t)(title != NULL), (uint8_t)show_home,
        (uint8_t)(stop != NULL && stop->pressed), (uint8_t)home_pressed,
        (uint8_t)guide, (uint8_t)latched,
    };
    h = gfx_key_bytes(h, flags, sizeof(flags));
    /* STOP's fill as drawn, the hold's fade and flash included. */
    const gfx_color_t stop_fill = stop_body(latched, stop);
    h = gfx_key_bytes(h, &stop_fill, sizeof(stop_fill));
    const int theme = (int)ui_theme_get();
    h = gfx_key_bytes(h, &theme, sizeof(theme));
    if (title != NULL) {
        h = gfx_key_bytes(h, title, strlen(title) + 1u);
    }
    if (st == NULL) {
        return h;
    }
    chips_t l;
    chips_layout(st, &l);
    for (size_t i = 0; i < sizeof(k_order) / sizeof(k_order[0]); ++i) {
        const ui_band_chip_t chip = k_order[i];
        if (!l.on[chip]) {
            continue;
        }
        char buf[24];
        const char *label = placed_label(st, &l, chip, buf, sizeof(buf));
        gfx_color_t look[3];
        chip_look(st, chip, &look[0], &look[1], &look[2]);
        const int16_t box[5] = { (int16_t)chip, l.r[chip].x, l.r[chip].y,
                                 l.r[chip].w, l.r[chip].h };
        h = gfx_key_bytes(h, box, sizeof(box));
        h = gfx_key_bytes(h, look, sizeof(look));
        h = gfx_key_bytes(h, label, strlen(label) + 1u);
    }
    return h;
}

/**
 * @brief The chip of what is on: a 2px outline, the bolt and the words
 *        in red.  STOP and ARMED beside it are full red.
 * @param c     the canvas
 * @param r     the chip
 * @param label its words
 * @param fill  its face
 * @param ink   the red
 */
static void power_chip(gfx_canvas_t *c, gfx_rect_t r, const char *label,
                       gfx_color_t fill, gfx_color_t ink)
{
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, r.h / 2, ink);
    gfx_fill_round_rect(c, r.x + 2, r.y + 2, r.w - 4, r.h - 4, r.h / 2 - 2,
                        fill);
    const int w = UI_BOLT_W + gfx_text_width(UI_FONT_BAND, label, 1);
    const int x = r.x + (r.w - w) / 2;
    ui_bolt(c, x + 5, r.y + r.h / 2, ink);
    const int y = r.y + (r.h - UI_FONT_BAND->height) / 2;
    gfx_text(c, x + UI_BOLT_W, y, label, UI_FONT_BAND, ink, 1);
    const size_t n = strlen(label);
    if (n > 0u && label[n - 1u] == '?') {
        /* Another output does not answer: its sign in the warning's colour. */
        gfx_text(c, x + w - gfx_text_width(UI_FONT_BAND, "?", 1), y, "?",
                 UI_FONT_BAND, ui_theme_color(UI_C_WARN), 1);
    }
}

void ui_band_render(gfx_canvas_t *c, const char *title, bool show_home,
                    const ui_bench_status_t *st, const ui_band_stop_t *stop,
                    bool home_pressed, ui_band_guide_t guide)
{
    gfx_fill_rect(c, 0, 0, PANEL_W, UI_BAND_H, ui_theme_color(UI_C_PANEL));
    ui_rule(c, 0, UI_BAND_H - 1, PANEL_W, ui_theme_color(UI_C_EDGE));

    if (guide == UI_BAND_GUIDE_OPEN) {
        /* The guide's PREV and NEXT take the tag's place (ui_help.h); the
         * router draws them. */
    } else if (show_home && title != NULL) {
        ui_home_tag(c, title, home_pressed);
    } else if (title != NULL) {
        ui_wordmark(c, title, ui_theme_color(UI_C_TEXT));
    }

    /* STOP is drawn on every screen that carries the band and is always
     * live. */
    stop_render(c, st != NULL && st->stop_latched, stop);
    guide_render(c, guide);

    if (st == NULL) {
        return;
    }

    chips_t l;
    chips_layout(st, &l);
    for (size_t i = 0; i < sizeof(k_order) / sizeof(k_order[0]); ++i) {
        const ui_band_chip_t chip = k_order[i];
        if (!l.on[chip]) {
            continue;
        }
        char buf[24];
        const char *label = placed_label(st, &l, chip, buf, sizeof(buf));
        gfx_color_t dot, fill, ink;
        chip_look(st, chip, &dot, &fill, &ink);
        if (chip_power_on(st, chip)) {
            power_chip(c, l.r[chip], label, fill, ink);
            continue;
        }
        gfx_rect_t r = l.r[chip];
        if (dot != UI_PILL_NO_DOT) {
            /* The dot's ring and the word stand in the middle together: the
             * face whole, then a pill in it, moved right by half the room
             * over. */
            ui_pill_ink(c, r, NULL, UI_PILL_NO_DOT, fill, ink, CHIP_INSET,
                        UI_FONT_BAND);
            const int in = (r.w - gfx_text_width(UI_FONT_BAND, label, 1)
                            - CHIP_INSET - CHIP_RING_X) / 2;
            r.x = (int16_t)(r.x + in);
            r.w = (int16_t)(r.w - 2 * in);
        }
        ui_pill_ink(c, r, label, dot, fill, ink, CHIP_INSET, UI_FONT_BAND);
    }
}
