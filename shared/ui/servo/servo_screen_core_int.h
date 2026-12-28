/**
 * @file
 * @brief The SERVO screen's seam between its own six files.
 *
 * The SERVO screen's own seam, between the six files the screen itself
 * is: servo_screen.c, the shared state, the profile, the command and the
 * screen's hooks; servo_screen_arm.c, ARM and the gate; servo_screen_sweep.c, the sweep and the frame step;
 * servo_screen_link.c, what the panel reports to the screen and takes
 * from it; servo_screen_touch.c, the presses, the dial and the knob; and
 * servo_screen_draw.c, the drawing.  It holds the dial's geometry, the
 * rail's reading, and the functions one of the six calls of another,
 * prefixed svs_: among them the conversions between angle, pulse and
 * command in servo_screen.c.  Nothing outside these six files includes
 * this header but servo_rudder_panel.c, RUDDER's task, whose buttons
 * command the horn as the output card's CENTER does, and servo_guide.c,
 * whose guide pages mark the dial; the seam with the
 * screen's pages and panels is servo_screen_int.h, which this header
 * includes.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "outputs.h"
#include "servo_screen_int.h"

/**
 * @brief The output shaft, which everything on LIVE's card is drawn around.
 *
 * It sits on the top face of the case, where a servo's output is, 392px
 * into the card: the lead's left end, 298px left of it, and the +45
 * label's right edge, 200px right of it, stay inside the card.  In y it is
 * midway between the card's top and the readings' labels.
 */
#define SHAFT_X (PAD + 392)
/* Integer division on purpose: this is a pixel row. */
/* NOLINTNEXTLINE(bugprone-integer-division) */
#define SHAFT_Y ((CARD_Y + READ_LBL_Y) / 2) /**< The shaft's row, px. */
#define ARC_R   150 /**< The dial's radius, px: 22.5mm. */
#define HORN_L  98  /**< The horn's length, shaft to tip, px. */
#define BODY_W  260 /**< The case's length, px. */
#define BODY_H  88  /**< The case's width, px. */
_Static_assert(SHAFT_X - BODY_W + 24 - 62 >= PAD + 12,
               "the servo's lead starts inside LIVE's card");
_Static_assert(SHAFT_X + ARC_R + 26 + 24 <= PAD + LCARD_W - 12,
               "the dial's labels end inside LIVE's card");
/* The +90 and -90 labels sit left of their ticks, level with the arc's ends:
 * 10px above and below them, half the label's height. */
_Static_assert(SHAFT_Y - ARC_R - 10 >= CARD_Y + 4,
               "the dial's +90 label ends inside LIVE's card");
_Static_assert(SHAFT_Y + ARC_R + 10 <= READ_LBL_Y - 4,
               "the dial's -90 label ends above the readings");
_Static_assert(PAD + 10 + BOX_W <= SHAFT_X - 36,
               "the run's box stays clear of the horn and its rings");
/*
 * The mounting flanges run the full width of the case end, as on a servo.
 *
 * The three clearances are the chosen numbers.  The flange width is what
 * holds a bore with TAB_MARGIN of material outside it and TAB_INNER between
 * it and the case, and the hole positions follow from the same margin top
 * and bottom.
 */
#define TAB_HOLE_R  12                  /**< radius of a mounting bore, px */
#define TAB_MARGIN  6                   /**< material outside the bore, px */
#define TAB_INNER   8                   /**< between the bore and the case, px */
#define TAB_OVER    6                   /**< how far the case laps over the flange, px */
#define TAB_W       (TAB_MARGIN + 2 * TAB_HOLE_R + TAB_INNER + TAB_OVER)  /**< flange width, px */
#define TAB_H       BODY_H              /**< flange height: the case's width, px */
/** @brief Bore's offset from the flange's center line, px */
#define TAB_HOLE_DY (BODY_H / 2 - TAB_MARGIN - TAB_HOLE_R)

/*
 * Screen angle from servo angle.
 *
 * The case lies along the card with its output at the right-hand end; zero
 * is the arm pointing straight out, and positive is counter-clockwise, the
 * convention every other angle on the bench uses.
 */
/**
 * @brief Screen angle from servo angle @p a: the identity, as zero is the arm
 *        pointing straight out and positive is counter-clockwise.
 */
#define PHI(a) (a)

/** @brief The power plot's series: the servo rail's. */
enum {
    PS_V = 0, /**< its voltage, V */
    PS_A,     /**< its current, A */
    PS_W,     /**< its power, W */
    PS_COUNT  /**< how many */
};

/*
 * SPEED as the bench's slew, in channel-span units a second.
 *
 * The horn's full travel is 180 degrees and a channel's span covers it, so
 * SPEED_FULL_SPAN_S, two spans a second, is 360 degrees a second.  Below
 * 100% the bench ramps the command at that fraction of it, and a servo
 * asked for 30% takes three times as long to cross as one asked for 90%.
 *
 * 100% is immediate rather than two spans a second, at the far end and in
 * the drawing (slew_per_ms()).  It is the value the screen starts at, so
 * anybody who never touches the slider gets the servo at its own rate,
 * with nothing in front of it.
 */
/**
 * @brief SPEED's full span: two spans of OUT_SPAN a second, which is 360
 *        degrees a second.
 */
#define SPEED_FULL_SPAN_S (2u * OUT_SPAN)

/* What the servo rail's meter reads, at the precision it is drawn with. */
/**
 * @brief What the servo rail's meter reads, at the precision it is drawn
 *        with.
 */
typedef struct {
    bool v_ok,                              /**< whether a voltage arrived                      */
         i_ok;                              /**< whether a current arrived                      */
    float   v;        /**< V                                              */
    float   i;        /**< A, signed                                      */
    float   p;        /**< W                                              */
    int32_t q_a;      /**< the current in hundredths of an amp, signed    */
    bool    clipped;  /**< a sample read an end of the meter's range      */
} rail_t;

/* What the CURRENT row shows: the dashes, or the digits and their colour. */
/** @brief The CURRENT row's key when it shows the dashes: INT32_MIN. */
#define CUR_KEY_NONE INT32_MIN

/* --- the functions one file calls of another ---------------------------- */

/* servo_screen.c */

/**
 * @brief A position from an input, refused while the value is not live.
 * @param deg the angle asked for, degrees; held to TRAVEL
 * @return true when the position was posted
 */
bool svs_command(float deg);
/** @brief A motion command still waiting is dropped as the bench stops
 *         driving; a release, an arm and a disarm stay. */
void svs_drop_motion(void);
/** @brief The angle @p deg as a pulse, us, through the profile, the trim,
 *         REVERSE and the ends; svs_deg_to_us() rounds it.
 * @param deg the angle, degrees
 * @return the pulse, us
 */
float svs_deg_to_us_f(float deg);
/**
 * @brief The pulse the output stands at, us: the one drawn, which a command
 *        under SPEED reaches later; the one commanded where a sensor draws
 *        the horn.
 * @return the pulse, us
 */
uint16_t svs_out_us(void);
/**
 * @brief The angle @p deg as a pulse, us, rounded.
 * @param deg the angle, degrees
 * @return the pulse, us
 */
uint16_t svs_deg_to_us(float deg);
/**
 * @brief The mapping in force now.
 * @return the mapping
 */
servo_map_t svs_map_now(void);
/**
 * @brief A command of @p m's range as a pulse, us.
 * @param m the mapping
 * @param cmd the command, 0 to OUT_SPAN
 * @return the pulse, us
 */
float svs_map_cmd_to_us(const servo_map_t *m, float cmd);
/**
 * @brief A pulse as @p m's angle, degrees, held to its TRAVEL.
 * @param m the mapping
 * @param us the pulse, us
 * @return the angle, degrees
 */
float svs_map_us_to_deg(const servo_map_t *m, float us);
/** @brief A pulse as the far end's command, 0..OUT_SPAN of the range a
 *         command carries, and back.
 * @param us the pulse, us
 * @return the command, 0 to OUT_SPAN
 */
float svs_us_to_cmd(float us);
/**
 * @brief A far-end command, 0 to OUT_SPAN, as a pulse, us.
 * @param cmd the command
 * @return the pulse, us
 */
float svs_cmd_to_us(float cmd);
/** @brief The angle the pin drives on an armed bench while nothing
 *         commands it: the outputs layer's rest for a surface.
 * @return the angle, degrees
 */
float svs_rest_deg(void);
/**
 * @brief SPEED as the bench's slew.
 * @param pct SPEED, %
 * @return channel-span units a second; 0 at 100%, which is no slew
 */
uint16_t svs_slew_of(int pct);

/* servo_screen_sweep.c */

/** @brief The sweep paused where the output has got to, as PAUSE does. */
void svs_hold_sweep(void);
/** @brief The screen's start: no sweep, no pause, the clock at 0. */
void svs_sweep_reset(void);
/**
 * @brief A command of @p kind goes into s.pending (post()): its sweep
 *        fields are filled, a start counted, a curve still drawn on ended,
 *        and PAUSED follows whether it is the HOLD.
 * @param kind      the command
 * @param was_sweep the command it replaces was a sweep's
 */
void svs_sweep_posted(servo_cmd_kind_t kind, bool was_sweep);
/** @brief A command not taken is dropped.  @param ends it was to end a
 *         sweep at the far end, which the next command still does */
void svs_sweep_dropped(bool ends);
/** @brief No undo of the sweep button's last tap: its command went, or a
 *         notification came between. */
void svs_sweep_no_undo(void);
/** @brief The running sweep said again under a changed profile. */
void svs_sweep_reissue(void);
/** @brief A curve still drawn on after PAUSE stops where it is drawn: the
 *         angle held is that one. */
void svs_sweep_hold_drawn(void);
/** @brief The sweep ends with everything kept about it: no curve, no drain,
 *         no pause and no undo. */
void svs_sweep_forget(void);
/** @brief A sweep, a pause, a start on its way or a curve still drawn on.
 *  @return true while any of them stands */
bool svs_sweep_under_way(void);
/** @brief Where the output was drawn is no part of the next sweep. */
void svs_trail_clear(void);
/** @brief The sweep started over under the curve the settings give now. */
void svs_restart_sweep(void);
/** @brief SWEEP's tap: start, pause or resume, or undo a tap whose
 *         command has not left. */
void svs_toggle_sweep(void);
/**
 * @brief Whether two curves are the same: kind, rate, amplitude and dwell.
 * @param a one curve
 * @param b the other
 * @return true when all four match
 */
bool svs_same_sweep(const sweep_cfg_t *a, const sweep_cfg_t *b);
/** @brief Whether SPEED is slower than the fastest change the curve asks
 *         for, so the slew and not the curve shapes the sweep.
 * @return true when SPEED limits the sweep
 */
bool svs_speed_limits_sweep(void);
/**
 * @brief The frame step: the holds, the supply followed, the sweep drawn
 *        and the drawn output moved towards the command at SPEED.
 * @param dt_s the time since the last frame, seconds
 */
void svs_tick_body(float dt_s);

/* servo_screen_link.c */

/** @brief The screen's start: nothing told, the link up, the supply's model
 *         the meter, no node line, and both plots empty. */
void svs_told_reset(void);
/** @brief The servo rail's power plot, from its meter (svs_rail_now()).
 *  @return the plot, for its drawing */
ui_plot_t *svs_rail_plot(void);
/** @brief The rbmod carrier's PROG 5V's plot, which the box s.p5 feeds.
 *  @return the plot, for its drawing and the box */
ui_plot_t *svs_p5_plot(void);
/** @brief The node stream's period the rail plot's points are at.
 *  @return it, ms; 0 none */
uint16_t svs_plot_period_ms(void);

/**
 * @brief @p x in units of 1/@p per, rounded half away from zero, held to
 *        +-10^8.
 * @param x the reading
 * @param per the units in one of @p x's
 * @return the count
 */
int32_t svs_fixed_of(float x, float per);
/** @brief The servo rail as its meter reads it: what arrived, at the
 *         precision it is drawn with.
 * @return the meter's reading
 */
rail_t svs_rail_now(void);
/** @brief The reading of what feeds the servo: the PROG 5V's channel on the
 *         rbmod carrier's programming port (lim_fixed_supply()), no volts
 *         and no amps without its window; the rail's meter elsewhere.  What
 *         a screen shows as the servo's current is this one, not
 *         svs_rail_now().
 * @return the reading */
rail_t svs_feed_rail(void);
/** @brief The CURRENT row after the feed's meter or its reading changed:
 *         redrawn only when what it shows did, hundredths of an amp and the
 *         colour. */
void svs_cur_follow(void);

/* servo_power_view.c: what feeds the servo, drawn */

/** @brief What feeds the servo, as the rail line and every plot of it
 *         name and read it. */
typedef struct {
    rail_t      r;         /**< its reading                                 */
    char        name[24];  /**< the meter: `PD MINI`, `0x41 CH1`, `PROG 5V 0x40 CH3` */
    const char *word;      /**< the warning after the name, or NULL         */
    ui_plot_t  *plot;      /**< its plot: svs_rail_plot() or svs_p5_plot()  */
} svs_feed_t;

/**
 * @brief What feeds the servo now.  On the rbmod carrier's programming
 *        port (lim_fixed_supply()) the PROG 5V: the INA3221 channel that
 *        watches it, `NO READING` without a window, never the PD mini's
 *        values.  Elsewhere the rail's meter: the INA3221 window, the PD
 *        mini, or the panel's model with `SIMULATED`.
 * @param f receives it; nothing for NULL
 */
void svs_feed_now(svs_feed_t *f);
/**
 * @brief The feed's volts, amps and watts as the rail line and the legend
 *        show them: `5.02V`, `0.120A`, `0.60W`; `--V`, `--A`, `--W` for
 *        one that did not arrive.
 * @param f the feed
 * @param t receives the three, 16 bytes each
 */
void svs_feed_values(const svs_feed_t *f, char t[3][16]);

/* servo_screen_touch.c */

/**
 * @brief Whether a DOWN at (x, y) lands on a control whose press stops
 *        what the bench drives.
 * @param x the press, panel px
 * @param y the press, panel px
 * @return true when the DOWN goes to that control first
 */
bool svs_safe_at(int x, int y);
/** @brief The owners the knob yields to, latched for the frame's turn. */
void svs_knob_note_owner(void);
/** @brief The screen's start: no drag and nothing of the knob's. */
void svs_touch_reset(void);
/** @brief The drag is over, its filter left to reach the finger's last
 *         angle. */
void svs_drag_release(void);
/** @brief reissue() says the held position again: the posts between are not
 *         another input's, and the drag's filter goes on.
 *  @param on true before them, false after */
void svs_drag_restate(bool on);
/** @brief The waiting command was taken: the knob's can be withdrawn no
 *         more. */
void svs_knob_taken(void);
/** @brief Nothing is driven any more, nor by what the knob found: a
 *         withdrawal puts back no drive. */
void svs_knob_no_drive(void);
/** @brief The knob's position command withdrawn, with the value it
 *         replaced put back. */
void svs_knob_withdraw(void);
/**
 * @brief The drag's frame: the filtered target moves towards the finger's
 *        by the share a frame of @p dt_s takes of SV_DRAG_TAU_MS, and is
 *        commanded; nothing while the value is not live.
 * @param dt_s the time since the last frame, seconds
 */
void svs_drag_tick(float dt_s);
/**
 * @brief The drag's filter ends where it has got to and commands nothing
 *        more.  The one way it ends: a command, a value no longer live,
 *        its arrival, and every way the drag ends (svs_drag_end()).
 */
void svs_drag_filter_end(void);
/**
 * @brief The dial's drag ends before its finger lifted -- a press, a
 *        release the router or the tracker made, a touch loss, leaving,
 *        an arm edge -- and its filter with it (svs_drag_filter_end()).
 */
void svs_drag_end(void);
/**
 * @brief A post of @p kind at @p us ends the drag's filter, unless it is
 *        the filter's own or reissue() saying the held position again.
 *        A knob command ends it even at the pulse the filter last sent.
 * @param kind the command posted
 * @param us its pulse, us
 */
void svs_drag_on_post(servo_cmd_kind_t kind, uint16_t us);
/**
 * @brief A touch event on the screen's own controls and pages.
 * @param evt the event
 */
void svs_event_body(const touch_event_t *evt);

/* servo_screen_draw.c */

/** @brief The screen's start: no buffer has drawn anything. */
void svs_drawn_reset(void);
/** @brief Buffer @p buf holds the hub, or a card drawn whole.
 *  @param buf the buffer, 0 or 1
 *  @return whether it already did, with no servo_invalidate() since */
bool svs_buffer_mark(int buf);
/**
 * @brief The frame: what changed since @p buffer_index was last drawn.
 * @param c the canvas
 * @param buffer_index the frame buffer drawn into
 */
void svs_render(gfx_canvas_t *c, int buffer_index);
