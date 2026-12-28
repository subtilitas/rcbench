/**
 * @file
 * @brief Screen router.
 *
 * The router owns the top 60px of the panel, the status band with STOP, and
 * hands each screen a sub-canvas of the remaining 1024 x 540px through
 * gfx_canvas_sub, so a screen cannot draw over STOP.  The band is horizontal
 * because horizontal spans are the cheap direction on a panel whose frame
 * rate is bound by PSRAM (pseudo-static random-access memory) bandwidth.
 *
 * Pure C with no ESP-IDF (Espressif Internet-of-Things Development
 * Framework), so the whole navigation model renders on the host.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "band_supply.h"
#include "gfx.h"
#include "touch_types.h"
#include "ui_layout.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The screens the router knows. */
typedef enum {
    SCREEN_SPLASH = 0,   /**< the start-up report, the first screen
                              (splash_screen.h) */
    SCREEN_OVERVIEW,     /**< the menu's tiles; the parent of every screen
                              no other one opens */
    SCREEN_MOTOR,        /**< MOTOR & ESC: throttle, readings and ESC
                              programmers */
    SCREEN_SERVO,        /**< the SERVO hub: a tile for each servo function */
    SCREEN_ANALYSER,     /**< RECEIVER: the channels a receiver sends */
    SCREEN_LOGS,         /**< LOGS: the card's log files, as a list and as
                              plots */
    SCREEN_SETUP,        /**< SETUP: the settings, behind a hub of tiles */
    SCREEN_BALANCE,      /**< BALANCE: the correction for an unbalanced
                              rotor */
    SCREEN_OUTPUTS,      /**< OUTPUTS: which pin carries which protocol;
                              from SETUP, MOTOR & ESC, RECEIVER and SERVO's
                              functions */
    SCREEN_SUPPLY,       /**< SUPPLY: the supply's set points and its output
                              switch */
    /**
     * @brief The link's fault screen, opened by the panel and not reachable
     *        from the menu: the start-up echo test failed, or a link that was
     *        up has been down for 4000ms on a bench that is SAFE with the
     *        supply off (busfault_screen.h).  It carries no band.
     */
    SCREEN_BUSFAULT,
    /**
     * @brief WI-FI, from SETUP's tile and the buttons of LOGS and UPDATES: the
     *        panel's Wi-Fi for card downloads and firmware uploads.
     */
    SCREEN_WIFI,
    /**
     * @brief PANEL UPDATE, not reachable from the menu: the download of the
     *        panel's image and the write of its own flash.  Nothing on the
     *        bench runs meanwhile, so it carries no band.
     */
    SCREEN_UPDATE,
    /**
     * @brief The progress of an IOmcu update, not reachable from the menu: a
     *        completed hold on UPDATES or IOMCU opens it, and its end leads to
     *        UPDATES.  It carries no band: the IOmcu refuses ARM until the
     *        update ends.
     */
    SCREEN_COPROC_UPDATE,
    /**
     * @brief UPDATES, from SETUP: the check for a newer release on GitHub, the
     *        reminder's switch, the download, and the updates of the IOmcu and
     *        the wireless devices.
     */
    SCREEN_UPDATES,
    /**
     * @brief The reminder, not reachable from the menu: the panel opens it on
     *        OVERVIEW when the start-up check found a newer release.
     */
    SCREEN_UPD_REMIND,
    /**
     * @brief FILES, a tab of the LOGS tile's strip (logs_strip.h): the card's
     *        folders and files in two panes.
     */
    SCREEN_FILES,
    /**
     * @brief LAYOUT, from SETUP on a board with soldered pins: its connectors
     *        and the role of each position.
     */
    SCREEN_LAYOUT,
    /* SERVO's function screens, each from a tile of the SERVO hub
     * (SCREEN_SERVO, servo_screen.h); their home tag returns to the hub. */
    SCREEN_SERVO_LIVE,   /**< LIVE: the dial, CENTER and RELEASE */
    SCREEN_SERVO_SWEEP,  /**< SWEEP: a curve that moves the servo until
                              PAUSE */
    SCREEN_SERVO_TEST,   /**< TEST: the automatic test */
    SCREEN_SERVO_LIMRUN, /**< LIMIT RUN: the search for the pulse at which
                              the servo binds, each side */
    SCREEN_SERVO_RUDDER, /**< RUDDER: a control surface's deflection */
    SCREEN_SERVO_RAUTO,  /**< RUDDER AUTO: end points set to a deflection */
    SCREEN_SERVO_KST,    /**< KST: the programmer for KST and Chaservo
                              servos */
    SCREEN_SERVO_HITEC,  /**< HITEC: the programmer for Hitec servos */
    /**
     * @brief SEARCH, from SETUP > WIRELESS' scan and bound rows of the IMU,
     *        the Dial and the nodes: the found devices and the bind
     *        (wl_search.h); its home tag returns to WIRELESS on the device's
     *        entry.
     */
    SCREEN_WL_SEARCH,
    /**
     * @brief BACKUP, from SETUP > SD CARD's row LOAD SETTINGS and, as the
     *        restore offer, over OVERVIEW at start (sbk_screen.h): the card's
     *        settings files and the hold that loads one.
     */
    SCREEN_SET_LOAD,
    /**
     * @brief SETUP CODE, from SETUP > SENSORS > SCANNER's Show setup code and
     *        Factory reset (scanner_code.h): the scanner's setup code and the
     *        factory reset's hold.
     */
    SCREEN_SCAN_CODE,
    /**
     * @brief ABOUT, from SETUP > PANEL's row About rcbench (about_screen.h):
     *        the versions, the designer, the licences, the trademark notice
     *        and the third-party components with their notice texts.
     */
    SCREEN_ABOUT,
    /**
     * @brief IOMCU, from SETUP's tile of that name (iomcu_screen.h): the
     *        IOmcu's image, the switch to the logic analyser image and back,
     *        and the logic analyser's capture while that image runs.
     */
    SCREEN_IOMCU,
    /**
     * @brief SERVO NODE, from the last tile of the SERVO hub (srvn_screen.h):
     *        the servo node's 9 channels, its rail and its ports; its home tag
     *        returns to the hub.
     */
    SCREEN_SERVO_NODE,
    /**
     * @brief PLANE, from the wide tile of the SERVO hub (plane_screen.h): the
     *        planes on the card and each servo's id, port and angles; its home
     *        tag climbs its pages, then returns to the hub.
     */
    SCREEN_PLANE,
    /**
     * @brief The question whether the module sits on the rbmod carrier
     *        (board_ask.h), not reachable from the menu: the panel opens it on
     *        OVERVIEW at the first link to a board-1 IOmcu, and ASK AGAIN on
     *        IOMCU does.
     */
    SCREEN_BOARD_ASK,
    SCREEN_COUNT
} ui_screen_id_t;

struct ui_help_page;

/** @brief One screen's title and callbacks. */
typedef struct {
    const char *title;   /**< shown in the band                            */
    /**
     * @brief The title in the language showing, for a screen whose name is
     *        translated; NULL shows title as it is.  ui_router_title()
     *        returns it.
     */
    const char *(*title_now)(void);
    /**
     * @brief Return the screen to its initial state.  ui_router_init() calls
     *        this on every screen, because selection and scroll position are
     *        static state.
     */
    void (*reset)(void);
    void (*enter)(void);  /**< called when the screen comes on top */
    void (*leave)(void); /**< a bench screen disarms here, and a press in
                              progress is dropped: its finger lifts on the
                              next screen                                 */
    void (*tick)(float dt_s);  /**< called every frame while the screen is on top */
    /**
     * @brief A touch event of a contact the screen owns, its coordinates
     *        relative to the screen's own area, not the panel.
     */
    void (*event)(const touch_event_t *evt);
    /**
     * @brief The touch stream broke: at least one event between the last frame
     *        and this one never reached this screen.  Drop any gesture in
     *        progress.
     *
     * A screen whose controls all act on a release can leave this NULL --
     * losing an event there costs a highlight.  A screen with a gesture that
     * completes on a timer cannot: a press whose release went missing goes on
     * being held, and the timer finishes it with nothing on the glass.
     */
    void (*cancel)(void);
    /** @brief draws the screen into the frame buffer @p buffer_index */
    void (*render)(gfx_canvas_t *c, int buffer_index);
    /**
     * @brief The home tag was tapped.  Return true when the screen went up a
     *        level of its own, such as SETUP from a settings list to its
     *        tiles, or closed a question or a pop-up that covers it; the
     *        router has released every contact the screen owned, as at a
     *        change of screen.  False, or NULL, leaves the screen for
     *        ui_router_parent().  A level is what an in-screen BACK climbs out
     *        of, and the home tag climbs one.
     */
    bool (*back)(void);
    /**
     * @brief The home tag leaves the screen, for @p to: back() returned false
     *        or is NULL.  Return true to hold the navigation; the screen stays
     *        on top and later resumes it with ui_router_goto(@p to) or drops
     *        it.  False, or NULL, leaves at once.  Only the home tag asks:
     *        ui_router_goto() never does, so STOP, a safety route and every
     *        route the application takes leave at once.  SETUP holds it while
     *        settings are unsaved.
     */
    bool (*hold)(ui_screen_id_t to);
    /**
     * @brief Whether a press coming down at (@p x, @p y), in the screen's own
     *        coordinates, lands on a control that stops what the bench drives
     *        and acts on it now: DISARM on an armed bench, a run's ABORT or
     *        STOP.  The answer follows what the control shows, so ARM on a
     *        disarmed bench is none.  The router hands such a press to the
     *        screen even where the alert band or the band's help bubble covers
     *        it, and closes what covered it; every other press there stays the
     *        router's.  NULL: the screen has no such control.
     */
    bool (*safe_at)(int x, int y);
    /**
     * @brief The pages of the screen's guide for what it shows now: a tab, a
     * level, the bench's state (ui_help.h).  0 while a level the guide
     * does not explain is up -- a keypad, a keyboard, a question -- and
     * then the band shows no "?".  NULL: the screen has no guide.
     */
    int (*help_count)(void);
    /**
     * @brief Page @p i of the guide, from 0, into @p out.  False past the
     *        last.  NULL when help_count is.
     */
    bool (*help_page)(int i, struct ui_help_page *out);
    /**
     * @brief Whether a level that covers the screen is up: a keypad, a
     * keyboard, a list, a box or a question.  The screenshot's popup waits
     * until it is gone (ui_shot.h).  NULL: the screen cannot say, and a
     * popup never opens over it: a screen with no band, and the questions
     * that are screens of their own, stay NULL.
     */
    bool (*covered)(void);
    /**
     * @brief Whether a screenshot of what the screen draws now is refused:
     * it shows a value kept in the store, and a picture on the card can be
     * read from the browser.  NULL: never.
     */
    bool (*no_shot)(void);
    /**
     * @brief Forget what each framebuffer holds, so the next frame of each
     *        draws the screen whole: after a change of theme or language and
     *        after the router drew over the screen (ui_router_invalidate()).
     *        No screen may leave it NULL: it would keep its old colours.
     *        Screens that share one state, SERVO's and the two of UPDATES,
     *        may share it.
     */
    void (*invalidate)(void);
    /**
     * @brief Where the home tag leads when no control of another screen
     *        opened this one (ui_router_parent()): SCREEN_SETUP for the
     *        screens of SETUP's tiles, SCREEN_SERVO for those of the SERVO
     *        hub.  Left out, SCREEN_SPLASH, it is the menu.
     */
    ui_screen_id_t parent;
    /**
     * @brief The screen opens while the IOmcu runs the logic analyser image:
     *        it neither drives nor reads outputs, sensors or a supply.  Left
     *        out it stays shut, as that image serves none of their pages.
     */
    bool la_ok;
} ui_screen_t;

/*
 * UI_BAND_H, the band the router owns, and UI_ALERT_H and UI_ALERT_Y, the
 * alert band the router draws across the bottom of the panel while an alert
 * shows, are in ui_layout.h.  The alert band takes the touches under it, so a
 * screen puts nothing that acts there -- except a control that stops what the
 * bench drives, whose press the router hands through (ui_screen_t's safe_at).
 */

/**
 * @brief The rows the alert band gives @p text.
 *
 * The band draws two rows of the 10 x 20 face (UI_FONT_BAND), 20px apart,
 * each 97 cells (ALERT_TEXT_W in ui_router.c: 976px of the 1024px panel).
 * @param text The alert's text.
 * @return 1 for a text of up to 97 cells, 2 when it breaks at a space onto
 *         a second row, more for a text the band cannot hold.
 */
int ui_router_alert_rows(const char *text);

/** @brief Resets every screen and shows the splash. */
void ui_router_init(void);

/**
 * @brief Switch screens.  Calls leave() on the old and enter() on the new.
 *
 * @param id the screen
 */
void ui_router_goto(ui_screen_id_t id);

/** @brief Why the panel changes the screen without a tap or a hold. */
typedef enum {
    /** @brief A question or an offer over the menu.  It also waits while a
     *         STOP is latched: the reset comes first. */
    UI_SELF_OFFER = 0,
    /** @brief The screen follows what the bench did.  A latched STOP does
     *         not hold it: its reset may need what the bench does now. */
    UI_SELF_FOLLOW,
} ui_self_t;

/**
 * @brief Switch screens for the panel's own reason, once nothing is on the
 *        glass.
 *
 * ui_router_goto() drops every press under way: the 2s hold on STOP that
 * resets it where a screen has no band, and a tap meant for the old
 * screen.  This one changes nothing while a contact is on the glass.
 * Nothing is queued: the caller asks again each frame while its reason
 * stands, so the change is not lost and does not come after its reason has
 * gone.
 *
 * The wait has an end: a contact on the glass for UI_GLASS_OLD_MS (10s,
 * shot_hold.h) holds nothing back any more, as water or a stuck touch
 * point would for good.  While STOP is pressed or a STOP is latched, any
 * contact goes on holding the change back.
 *
 * An offer takes no press for UI_GUARD_MS after it opened
 * (ui_router_guard()).
 *
 * What must not wait calls ui_router_goto(): a tap's or a hold's own
 * change, the bus-fault screen, the end of a programming session, and a
 * change away from a screen without STOP.  An update's progress calls
 * ui_router_goto_after().
 *
 * @param id   the screen
 * @param kind why it changes
 * @return true when @p id is on top; false while the change waits
 */
bool ui_router_goto_self(ui_screen_id_t id, ui_self_t kind);

/** @brief The longest ui_router_goto_after() waits, ms. */
#define UI_AFTER_MS 1000u

/**
 * @brief Switch to the screen a hold led to, once that hold's contact has
 *        lifted, UI_AFTER_MS after the first ask at the latest.  No other
 *        contact holds it back.  Asked again each frame, as
 *        ui_router_goto_self().
 * @param id   the screen
 * @param held the hold's contact is still down
 * @return true when @p id is on top; false while the change waits
 */
bool ui_router_goto_after(ui_screen_id_t id, bool held);

/** @brief How long a screen that opened by itself takes no press, ms. */
#define UI_GUARD_MS 700u

/**
 * @brief The screen on top takes no press for UI_GUARD_MS from the next
 *        frame, and draws its buttons grey: a tap meant for the screen
 *        before it presses nothing.  A press begun meanwhile stays without
 *        effect to its release.  The band, STOP among it, and a control
 *        that stops what the bench drives (ui_screen_t's safe_at) stay
 *        live.  ui_router_goto_self() calls it for an offer; a change of
 *        screen ends it.
 */
void ui_router_guard(void);

/**
 * @brief Gives the screen on top.
 *
 * @return its id
 */
ui_screen_id_t ui_router_current(void);

/**
 * @brief The screen ui_router_goto() is switching to, while the old
 *        screen's leave() runs; SCREEN_COUNT at any other time.  A screen
 *        whose leave keeps something on for a sibling reads it there.
 * @return The screen being entered, or SCREEN_COUNT.
 */
ui_screen_id_t ui_router_leaving_to(void);

/**
 * @brief Where the home tag of screen @p id leads when it leaves the
 *        screen.  A
 * screen with several openers returns to the one that last opened it:
 * OUTPUTS to MOTOR & ESC, SERVO or SETUP, and to SETUP until one opened it;
 * WI-FI to LOGS or UPDATES, and to SETUP from its tile.
 * A screen a tile of SETUP opens returns to SETUP, and every other to the
 * menu: LOGS and FILES, the tabs of one tile's strip, return to the menu
 * whichever tab opened them.
 * @param id  the screen
 * @return the screen the home tag leads to
 */
ui_screen_id_t ui_router_parent(ui_screen_id_t id);

/**
 * @brief Count of navigations since ui_router_init(): every switch to a different
 * screen adds one.  Two reads that differ tell that the router moved between
 * them, including away and back to the same screen, which comparing
 * ui_router_current() cannot.
 *
 * @return the count
 */
uint32_t ui_router_navigations(void);

/**
 * @brief Count of touch events handed to a screen's event() since ui_router_init(),
 * a release the router makes up for a contact that left the body included.
 * An event the router keeps -- the band's, the alert strip's, one of a
 * contact no screen owns -- does not count.
 *
 * @return the count
 */
uint32_t ui_router_dispatched(void);

/**
 * @brief The band's title of screen @p id: its title_now() in the language
 *        showing where it has one, its title otherwise.
 * @param id The screen.
 * @return The title; "" for a screen without one.
 */
const char *ui_router_title(ui_screen_id_t id);

/**
 * @brief Runs the screen on top and the router's timers for one frame.
 *
 * @param dt_s seconds since the last call
 */
void ui_router_tick(float dt_s);

/**
 * @brief One touch event, in panel coordinates, in the order the tracker emits
 * them.
 *
 * A contact has one owner from its DOWN to its UP.  The screen on top owns a
 * contact whose DOWN it was handed, and is handed a MOVE or an UP of no
 * other: a contact that came down on the band or on the alert strip, or
 * that was down when the screen changed or gestures were cancelled, reaches
 * no screen.  One exception: a contact that comes down on a control the
 * screen's safe_at names is the screen's, under the alert strip or with
 * the help bubble open, and the strip or the bubble closes.  A contact the screen owns that reaches the band (y below
 * UI_BAND_H) is released for the screen with an UP at the last point the
 * screen was handed, flagged TOUCH_FLAG_NO_TAP, and is the router's from
 * then on.  A flagged UP ends a press or a drag and activates no control.
 * STOP and the home tag answer to a DOWN on them only.
 *
 * @param evt the touch event
 */
void ui_router_event(const touch_event_t *evt);

/**
 * @brief Tell every screen that touch events were lost, so a gesture that
 *        completes on a timer cannot finish on a contact that is no longer
 *        there.  Called once per frame in which the panel could not deliver
 *        every event.  The contacts on the glass are no screen's until they
 *        lift and come down again.
 */
void ui_router_cancel_gestures(void);
/**
 * @brief Draws the screen on top and the band.
 *
 * @param c the canvas to draw on
 * @param buffer_index the frame buffer drawn into, 0 or 1
 */
void ui_router_render(gfx_canvas_t *c, int buffer_index);

/**
 * @brief Repaint every screen's cached chrome into every framebuffer, the band
 *        and the guide with it.
 */
void ui_router_invalidate(void);

/**
 * @brief ui_screen_t's covered for a screen with no level over it.
 * @return always false
 */
bool ui_screen_not_covered(void);

/**
 * @brief The empty part of the band, this moment: from 8px right of the home
 *        tag to 8px left of the leftmost chip or "?", the band's whole height,
 *        worked out from the rectangles the band draws.  A hold of 1000ms
 *        there takes a screenshot (ui_shot.h): it ends on a slide out of it,
 *        on a chip that appears under it, on any other contact and on a lost
 *        event; its release does nothing.  No screen sees the contact.  A
 *        screen with no band, or with no covered() to say whether a box is up
 *        on it (the IOmcu update's question, the release reminder), has no
 *        such hold.
 * @param out  takes it in panel coordinates; may be NULL
 * @return false where there is no band, no covered() or no room
 */
bool ui_router_shot_gap(gfx_rect_t *out);

/**
 * @brief Whether the screen on top refuses a screenshot now (its no_shot).
 * @return true when no picture may be taken of it
 */
bool ui_router_shot_refused(void);

/**
 * @brief Whether the bench is idle (shot_gate.h), once a frame.  False, the
 *        start's state, shuts an open popup at once and keeps a waiting
 *        picture waiting.
 * @param idle  shot_gate_idle() of the frame's facts
 */
void ui_router_shot_set_idle(bool idle);

/* ------------------------------------------------------------ bench state */

/**
 * @brief A bit of ui_bench_status_t.armed_roles: the throttle's outputs are
 *        ARMED.
 */
#define UI_ARMED_MOTOR 0x01u
#define UI_ARMED_SERVO 0x02u  /**< the same for the servos' outputs */
/** @brief ui_bench_status_t's node: what the arm chip adds for the servo
 *         node; the values are pair_chip_t's (bench_pair.h). @{ */
#define UI_NODE_NONE    0u  /**< nothing */
#define UI_NODE_CONFIRM 1u  /**< CONFIRM ON NODE: its card waits, amber */
#define UI_NODE_ARMED   2u  /**< + NODE, or ARMED NODE alone: it drives */
#define UI_NODE_LOST    3u  /**< NODE LOST: the latched STOP is its error */
#define UI_NODE_RAIL    4u  /**< NODE RAIL ON: SAFE, its rail on, red */
#define UI_NODE_PORT    5u  /**< NODE PORT ON: SAFE, a port on, its rail off, amber */
/** @} */
/** @brief ui_bench_status_t's prog_port for a held port whose number is
 *         not known. */
#define UI_PROG_PORT_SOME 0xFFu

/** @brief What the band shows. */
typedef struct {
    bool     link_up;  /**< the link to the IOmcu is up */
    bool     armed;  /**< the bench is armed */
    /**
     * @brief An operator's STOP is latched and the panel withholds the
     * heartbeat (arming_held()).  The armed chip reads STOP, STOP reads STOPPED -
     * HOLD 2s TO RESET, and a DOWN on STOP starts the reset's hold
     * (stop_hold.h).
     */
    bool     stop_latched;
    /**
     * @brief UI_ARMED_* bits while the bench is ARMED, 0 otherwise.  One of
     *        them names the role on the chip, ARMED MOTOR or ARMED SERVO;
     *        both, or none, read ARMED: every output.
     */
    uint8_t  armed_roles;
    uint16_t faults;        /**< a link_fault_t bitmap; 0 is quiet          */
    /**
     * @brief The programming port a servo programmer, KST or Hitec, holds:
     *        1 to 4, UI_PROG_PORT_SOME for one whose number is not known, 0
     *        for none.  The SAFE chip names it (ui_band.h): the port stays
     *        held, and ARM refused, after SERVO is left.
     */
    uint8_t  prog_port;
    /** @brief MOVE SERVO on the HITEC page drives the held port's servo
     *         while the bench is SAFE; the SAFE chip says MOVE. */
    bool     prog_moving;
    uint32_t run_seconds;  /**< how long the run has lasted, s */
    const char *mode;       /**< ui_band_mode(): BENCH or SIM, or NULL      */
    /**
     * @brief The numbers are modelled, not measured.
     *
     * Set when the bench numbers come from the panel's own simulator, which
     * runs only while no IOmcu answers.  An IOmcu that answers reports what it
     * can see and nothing else, so the flag it sends (LINK_BN_SIMULATED) is
     * never set by this firmware; the field it has no source for is empty
     * instead.  The router draws SIMULATION across the whole screen while this
     * is set, and no screen can opt out.
     */
    bool simulated;

    /**
     * @brief A link_cap_t bitmap from the IOmcu's identity page.  Zero means
     * nothing is fitted or nothing answered; the menu treats both the same.
     */
    uint16_t capabilities;

    /**
     * @brief The receive and the transmit error counter of the IOmcu's CAN
     *        controller added together, 0 to 510, from the last status read.
     *
     * A level, not a count since start: each counter rises with bad frames and
     * falls with good ones.  0 is a clean bus, or no status read yet.
     */
    uint32_t link_errors;

    /**
     * @brief CAN frames the IOmcu refused to decode since its power-up, modulo
     *        2^32: STATUS registers 8 and 9, protocol 4.21.  0 for an IOmcu
     *        older than 4.21, which does not count them, and until the first
     *        status read after a link-up.
     */
    uint32_t link_refused;

    /**
     * @brief The panel's own die temperature in degrees Celsius, or NAN when
     *        it is not read.  The panel's, not the IOmcu's: the two boards run
     *        at different temperatures and this one is the display's.
     */
    float mcu_temp_c;

    /**
     * @brief The active servo's id (servo_active_id()), or NULL for none:
     *        the band's servo chip.  scan_flow_status() fills the three
     *        servo fields.
     */
    const char *servo_id;
    /** @brief How it was set: a servo_active_from_t. */
    uint8_t servo_from;
    /** @brief A run holds it (scan_flow_run_active()): the chip on the
     *         accent's fill. */
    bool servo_run;
    /**
     * @brief What the arm chip adds for the servo node, a UI_NODE_* value
     *        (bench_pair_chip()): from the node's own frame, so the chip
     *        cannot miss a node that drives.
     */
    uint8_t node;
    /**
     * @brief The supply outputs as their IOmcus report them, by
     *        band_supply_id_t: the band's supply chip shows while one is on
     *        or not known.
     */
    band_supply_t supply[BAND_SUPPLY_COUNT];
} ui_bench_status_t;

/**
 * @brief Sets the status the band shows.
 *
 * @param status the status
 */
void ui_router_set_status(const ui_bench_status_t *status);

/**
 * @brief The band's chips, each of which opens a help bubble when tapped.
 *        NONE is no chip.
 */
typedef enum {
    UI_BAND_CHIP_NONE = 0, /**< no chip: no bubble is open, or the point is
                                on none */
    UI_BAND_CHIP_LINK,    /**< LINK or NO LINK                             */
    UI_BAND_CHIP_MODE,    /**< BENCH or SIM, ui_band_mode()                */
    UI_BAND_CHIP_FAULT,   /**< FAULT and the link_fault_t bitmap           */
    UI_BAND_CHIP_ARMED,   /**< SAFE, ARMED, ARMED MOTOR or ARMED SERVO     */
    UI_BAND_CHIP_CLOCK,   /**< the run clock                               */
    /** @brief HWSTOP, in FAULT's place while SETUP > PANEL > Hardware stop
     *         is ON and LINK_FAULT_HEARTBEAT is set (ui_band_hwstop()). */
    UI_BAND_CHIP_HWSTOP,
    /** @brief The active servo's id, left of the other chips
     *         (ui_bench_status_t.servo_id). */
    UI_BAND_CHIP_SERVO,
    /** @brief RX>PWM, while the receiver's channels drive PWM outputs: the
     *         pass-through is LIVE or HOLD (rx_pass_map.h). */
    UI_BAND_CHIP_RXPWM,
    /** @brief A supply output that is on, with its voltage, or not known:
     *         left of the arm chip (ui_bench_status_t.supply). */
    UI_BAND_CHIP_SUPPLY,
    UI_BAND_CHIP_COUNT
} ui_band_chip_t;

/**
 * @brief The chip whose help bubble is open, or UI_BAND_CHIP_NONE.
 *
 * A tap on a chip of the band opens its bubble under the band.  The bubble
 * follows the status as it changes and closes when its chip is no longer
 * drawn, when the screen changes, or on the next DOWN anywhere; that DOWN
 * reaches no screen, except that a DOWN on STOP presses STOP as well.
 *
 * @return the chip
 */
ui_band_chip_t ui_router_help(void);

/**
 * @brief Where the open bubble is drawn, in panel coordinates; false when none
 *  is.
 *
 * @param out receives the rectangle
 * @return true when a bubble is open
 */
bool ui_router_help_rect(gfx_rect_t *out);

/**
 * @brief Whether a knob turn reaches the screen.
 *
 * An open help bubble takes the turn as it takes a DOWN: the bubble closes
 * and the turn moves nothing.  The next turn reaches the screen.  An open
 * guide takes every turn and stays open.
 *
 * @return true when the screen may act on the turn.
 */
bool ui_router_take_knob(void);

/**
 * @brief What a tap on the home tag does, for the M5Stack Dial's BACK
 *        (ui_focus.h): the screen climbs a level of its own or closes what
 *        covers it (back(), hold()), else the parent screen comes up.  An
 *        open guide or help bubble closes first.
 * @return false on a screen without the home tag, or under the
 *         screenshot's popup: nothing happened.
 */
bool ui_router_home(void);

/**
 * @brief Whether the screen guide is open.
 *
 * A tap on the band's "?" opens it on the screen on top, at its first page
 * (ui_help.h).  It closes on CLOSE, on "?", on a DOWN anywhere but the
 * dock, on a change of screen and when the screen's pages change.  A DOWN
 * on STOP closes it and presses STOP; a DOWN on a chip closes it and
 * presses the chip; a DOWN on a control the screen's safe_at names closes
 * it and is the screen's.  While it is open a knob turn moves nothing.
 *
 * @return true while it is open.
 */
bool ui_router_guide_open(void);

/**
 * @brief The page the open guide shows, from 0; -1 while it is closed.
 * @return The page.
 */
int ui_router_guide_page(void);

/**
 * @brief The page the open guide shows, into @p out.
 * @param out The page, filled.
 * @return False while the guide is closed.
 */
bool ui_router_guide_now(struct ui_help_page *out);

/**
 * @brief Whether the band shows the "?" chip: the screen on top carries the
 *        band and has guide pages for the bench state.
 * @return true when it shows.
 */
bool ui_router_guide_shown(void);

/**
 * @brief True while a STOP button is drawn; false on the splash, which has
 *   none.
 *
 * @return true while one is drawn
 */
bool ui_router_stop_live(void);
/**
 * @brief Gives the status the band shows.
 *
 * @return the status
 */
const ui_bench_status_t *ui_router_status(void);

/**
 * @brief Whether a press came down on STOP since the last call; clears it.
 *
 * The press acts at once; its release does nothing.  A latch rather than a
 * callback: the application drains it in the loop that drives the
 * heartbeat, so the UI (user interface) never calls into hardware.
 *
 * @return true once after each press on STOP
 */
bool ui_router_take_stop(void);

/* ------------------------------------------------------------------ alert */

/** @brief Longest alert the router will show, including the terminator. */
#define UI_ALERT_MAX 128

/** @brief How long an alert shows before it clears itself, in seconds. */
#define UI_ALERT_SHOW_S 30.0f

/** @brief How long a notice shows before it clears itself, in seconds. */
#define UI_NOTICE_SHOW_S 4.0f

/** @brief How long a notice waits behind an alert before it is dropped, in
 *         seconds. */
#define UI_NOTICE_WAIT_S 30.0f

/**
 * @brief Show @p text in a 34px band across the bottom of every screen, or
 *        NULL to clear it.
 *
 * For faults the screen itself does not show, such as a touch controller that
 * has stopped answering.  At the bottom, it covers controls rather than
 * readings.  The band clears after UI_ALERT_SHOW_S of ui_router_tick(), or
 * when a tap lands on it and lifts there; a tap on the band reaches no
 * screen.  A press on a control under it that stops what the bench drives
 * -- DISARM, ABORT, STOP TEST -- reaches the screen as if the band were not
 * there, and clears the band (ui_screen_t's safe_at).  Setting an alert
 * again, even the same text, restarts its time.
 *
 * @param text the alert, or NULL to clear it
 */
void ui_router_set_alert(const char *text);

/**
 * @brief Show @p text in the alert band as a notice: amber (UI_C_WARN_FILL) with
 *        dark text, for what is not a fault, such as the hint of a hold
 *        button released early.
 *
 * A notice clears after UI_NOTICE_SHOW_S or at a tap on the band. An alert
 * takes priority: while ui_router_set_alert() or ui_router_hold_alert() has
 * one up, one notice waits, the latest, and shows for its own
 * UI_NOTICE_SHOW_S once the alert has cleared by its time, a tap or its
 * owner. A notice that has waited UI_NOTICE_WAIT_S is dropped, and so is
 * one that waits when ui_router_goto() changes the screen: a notice
 * answers the last action on the screen it was raised on. A notice that
 * shows stays over a screen change. An alert set while a notice shows
 * replaces it. A notice replaces
 * another notice. A DOWN on STOP, a fault bit that comes up in
 * ui_router_set_status() and a switch from ARMED to SAFE clear a notice at
 * once, the waiting one too.
 * @param text The notice; NULL does nothing.
 */
void ui_router_set_notice(const char *text);

/**
 * @brief Show @p text in the alert band as a success: green (UI_C_OK)
 *        with dark text, for the word that something the person asked for
 *        has worked, such as a saved plane.
 *
 * It clears as a notice does: after UI_NOTICE_SHOW_S, at a tap on the band,
 * a DOWN on STOP, a fault bit that comes up and a switch from ARMED to SAFE.
 * An alert and a notice take priority: while one is up the success waits,
 * the latest one, under the rules of a waiting notice, and either replaces
 * a success that shows.  An alert or a notice set while a success waits
 * drops it: green after a newer refusal would read as its answer.  A
 * success that finds a notice waiting is dropped.  A success replaces
 * another success.
 * What needs attention, was refused or asks for an act is a notice.
 * @param text The text; NULL does nothing.
 */
void ui_router_set_success(const char *text);

/**
 * @brief ui_router_set_success() for the end of what ran for minutes, such
 *        as an update, which the person may have looked away from.
 *
 * It shows for UI_ALERT_SHOW_S or until a tap on the band.  A STOP, a fault
 * bit, a switch to SAFE and a change of screen leave it.  A notice or a
 * short success covers it, and it goes on after that one for the rest of
 * its time.  An alert set while it shows or waits drops it.
 * @param text The text; NULL does nothing.
 */
void ui_router_set_success_long(const char *text);

/**
 * @brief Whether the passing alert is a notice, ui_router_set_notice().
 * @return True while a notice shows; false for an alert, a success and for
 *         none.
 */
bool ui_router_alert_is_notice(void);

/**
 * @brief Whether the passing alert is a success, ui_router_set_success() or
 *        ui_router_set_success_long().
 * @return True while a success shows; false for an alert, a notice and for
 *         none.
 */
bool ui_router_alert_is_success(void);

/**
 * @brief The number of the alert ui_router_set_alert() shows now, 0 while none
 * does.  Every call that sets one gives it the next number, so a caller
 * that noted the number can tell whether its alert still shows: not once
 * time or a tap cleared it or another replaced it.
 *
 * @return the number
 */
uint32_t ui_router_alert_number(void);

/**
 * @brief Clear the alert ui_router_set_alert() shows if it is still number
 * @p number (ui_router_alert_number()): for an alert whose cause is over
 * before its time is.  Another alert, a held one and a number of 0 are
 * left as they are.  True when it cleared one.
 *
 * @param number the alert's number
 * @return true when the alert was cleared
 */
bool ui_router_withdraw_alert(uint32_t number);

/**
 * @brief An alert that neither time nor a tap clears, or NULL to clear it: for a
 * fault that lasts until restart and leaves no touch to tap with, such as a
 * touch controller that did not answer at start.  It is kept apart from the
 * alert ui_router_set_alert() shows: that one shows over it, without an x
 * for the held one, and once cleared the held one shows again.
 *
 * @param text the text; NULL to clear
 */
void ui_router_hold_alert(const char *text);

/**
 * @brief The alert showing: the passing one, else the held one, else NULL.
 *
 * @return the text; NULL for none
 */
const char *ui_router_alert(void);

#ifdef __cplusplus
}
#endif
