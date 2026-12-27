/**
 * @file
 * @brief The registry of programmers and runs: one static table that the
 * PROGRAM (and later TEST) lists of a workbench are built from.
 *
 * A row is { device, task, name, group, transport, port, needs_capability,
 * page_set, full_width }:
 *   - device and task pick the list: SERVO > PROGRAM and MOTOR & ESC >
 *     PROGRAM.
 *   - name is the row's descriptive text ("KST and Chaservo servos"), never
 *     a screen title; a maker's name is a row label only.
 *   - group is the heading the row sits under once the list has headings.
 *   - transport is what the row's line says it drives ("PROG PORT"), as
 *     the TARGET row on the output card says it.
 *   - port is the IOmcu programming port the row's session holds,
 *     PROG_REG_TESTER_PORT for the port the SERVO screen's tester drives
 *     (prog_registry_set_ports()), or PROG_REG_NO_PORT.  Two rows on one
 *     port are exclusive: while one holds the port the other is drawn
 *     dimmed, PORT IN USE, and opens nothing.  A port another page of the
 *     IOmcu holds (a HITEC session the bench console opened) dims every
 *     row on it the same way.
 *   - needs_capability holds link_cap_t bits.  A row whose bits the IOmcu
 *     does not report is drawn dimmed with its reason, not hidden, and
 *     opens nothing.
 *   - page_set is the session the row opens one level down: the hooks the
 *     host screen drives it through (prog_page_set_t).
 *   - full_width says how the host lays the session out.  Not full width,
 *     it opens over the host's left column and the output card stays on
 *     the right (SERVO's sessions).  Full width, it takes the whole body
 *     under the strip row, and the host draws a one-line output strip in
 *     that row in place of the card: what the session drives, `TARGET
 *     GPIO 0 GPIO 1 DSHOT300   SUPPLY 7.60V  1.00A   SAFE` (MOTOR & ESC's
 *     sessions, ESC STICK).  The owner grants each full-width page set;
 *     prog_reg_check() holds each device to the one layout its host draws.
 *
 * A new maker adds one row to k_rows in prog_registry.c and one page_set
 * (a session laid out for the host's left column, as kst_panel_pages is,
 * or for the full body, as esc_stick_pages is).
 * A new maker never adds a home tile, a SETUP tile or a tab.  SERVO's
 * second PROGRAM row is the programmer for servos by Hitec
 * (hitec_panel.h).  A modelled protocol with no transport on the IOmcu
 * gets no row.
 *
 * The list rules: a list of more than PROG_LIST_SEARCH_OVER rows offers
 * SEARCH (the existing keyboard, "*" for any text); a list showing more
 * than PROG_LIST_HEADINGS_OVER rows draws its rows under their group
 * headings; a list that does not fit its area pages with "^" and "v".  A
 * list holds at most PROG_LIST_MAX rows (prog_reg_check()).
 *
 * The table, its checks and the list model are pure; the view draws a
 * list into a rectangle and turns touches into row taps.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "touch_types.h"
#include "ui_text.h"
#include "ui_workbench.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The devices a row belongs to: the workbench whose list shows it. */
typedef enum {
    PROG_DEV_SERVO = 0, /**< SERVO: the session lies over the left column */
    PROG_DEV_MOTOR,     /**< MOTOR & ESC: the session takes the whole body */
    PROG_DEVICES        /**< the number of devices */
} prog_device_t;

/** @brief A row that holds no programming port. */
#define PROG_REG_NO_PORT 0xFFu
/**
 * @brief The answer of a session's pin() when it drives no pin or the pin is
 *        not known.
 */
#define PROG_REG_NO_PIN  0xFFu
/**
 * @brief The IOmcu's programming ports a row may name: 0 to 3 (protocol
 *        LINK_PG_PORTS_MAX).
 */
#define PROG_REG_PORTS   4u
/**
 * @brief A row on the port the SERVO screen's tester drives, whichever that
 *        is: PORT 1 to PORT 4 of SERVO TESTER, none with OUTPUTS.
 */
#define PROG_REG_TESTER_PORT 0xFEu

/*
 * A function that calls one hook of a page set and nothing else through a
 * pointer: tools/stack_check.py follows the call by the function's name
 * (PROG_CALLS), so the compiler may neither inline it nor clone it under
 * another name.
 */
#if defined(__GNUC__) && !defined(__clang__)
#define PROG_ONE_CALL __attribute__((noinline, noclone))
#else
/**
 * @brief a function that calls one hook of a page set and nothing else
 *         through a pointer
 */
#define PROG_ONE_CALL __attribute__((noinline))
#endif

/**
 * @brief A full-width session's layout, in the host's body coordinates
 *        (1024 x 540px under the band): the output strip's line at the
 *        top, one line of PROG_FULL_STRIP_FONT, the type scale's LABEL face
 *        (10 x 20), from PROG_FULL_STRIP_Y, and the session's own area from
 *        PROG_FULL_Y to the foot of the body.
 */
#define PROG_FULL_STRIP_X    12  /**< the strip's left, px            */
#define PROG_FULL_STRIP_Y    4   /**< its top, px                     */
#define PROG_FULL_STRIP_H    20  /**< its line's height, px           */
#define PROG_FULL_Y          28  /**< the session's area's top, px    */
#define PROG_FULL_STRIP_FONT (&gfx_font_10x20) /**< the strip's face  */
/** @brief The cells the output strip's line holds: 1000px of 10px
 *         cells. */
#define PROG_FULL_STRIP_CELLS 100

/**
 * @brief A list of more rows than this offers SEARCH; the list rules stand at
 *        the top of this file.
 */
#define PROG_LIST_SEARCH_OVER   9
#define PROG_LIST_HEADINGS_OVER 8  /**< the rows from which a list is shown under headings */
#define PROG_LIST_MAX           48  /**< the most rows a list holds */
/**
 * @brief The longest search, in characters; the same length as ESC STICK's.
 */
#define PROG_LIST_QUERY_MAX     16

/**
 * @brief A session's hooks, in ui_screen_t's shape.  The host screen opens the
 *        session over its left column, or over its whole body for a row with
 *        full_width; it routes touches to the session, draws it while it is
 *        open, and tells it of the host's entry, leave, lost touches and the
 *        bench's arm.  Every hook is required.
 */
typedef struct {
    /** @brief Start over: closed, nothing held, laid out in @p area. */
    void       (*init)(gfx_rect_t area);
    /** @brief The host screen was entered. */
    void       (*entry)(void);
    void       (*open)(void);  /**< open the session */
    bool       (*is_open)(void);  /**< whether the session is open */
    /**
     * @brief The home tag or BACK in the session: an editor open in it closes;
     *        otherwise the session closes, or, while it holds its port, asks
     *        for the way back first (KST LEAVE) and stays.
     */
    void       (*back)(void);
    /**
     * @brief The session holds its port: it stays open, and no other row on
     *        the port opens.
     */
    bool       (*holds_port)(void);
    /** @brief The bench is armed or asked to arm. */
    void       (*armed)(bool armed);
    void       (*tick)(float dt_s);  /**< run the session for one frame */
    /** @brief whether the session holds the press of contact @p id */
    bool       (*has_press)(uint8_t id);
    void       (*event)(const touch_event_t *evt);  /**< hand the session a touch event */
    void       (*render)(gfx_canvas_t *c);  /**< draw the session */
    /** @brief Changes whenever a render would show something else. */
    uint32_t   (*revision)(void);
    /** @brief Changes while a hold fills or a button's press shows; hold_rect() is where. */
    uint32_t   (*hold_revision)(void);
    gfx_rect_t (*hold_rect)(void);  /**< where the session's hold shows */
    /**
     * @brief The host screen is left: presses and editors go, the port stays.
     */
    void       (*leave)(void);
    /** @brief Touch events were lost. */
    void       (*cancel)(void);
    /** @brief The GPIO the session's port drives, or PROG_REG_NO_PIN. */
    uint8_t    (*pin)(void);
    /**
     * @brief A press coming down at (x, y), in the host screen's coordinates,
     *        lands on a control of the session that stops what the bench
     *        drives and acts on it now; see ui_screen_t's safe_at.
     */
    bool       (*safe_at)(int x, int y);
} prog_page_set_t;

/** @brief How a programmer's CONNECT supplies the servo. */
typedef enum {
    PROG_SES_AS_IS = 0, /**< no supply the bench switches: as it is  */
    PROG_SES_PD_MINI,   /**< the PD mini, set to mv and ma            */
    PROG_SES_5V,        /**< the rbmod carrier's PROG 5V              */
} prog_ses_supply_t;

/**
 * @brief A session as its SERVO screen's READY card and footer show it
 *        (kst_panel_session(), hitec_panel_session()).
 */
typedef struct {
    uint8_t  supply;     /**< prog_ses_supply_t                                 */
    bool     by_hand;    /**< AS_IS: the servo's supply goes off and on by
                              hand before CONNECT                          */
    uint16_t mv;         /**< PD_MINI: the voltage CONNECT sets, mV         */
    uint16_t ma;         /**< PD_MINI: the limit CONNECT sets, mA           */
    bool     held;       /**< the session holds its port                    */
    bool     busy;       /**< CONNECT, a read, a write or LEAVE on its way  */
    bool     read;       /**< a servo is read                               */
    /** @brief Why CONNECT starts nothing now, or NULL: where it takes a press
     *         and while the session holds the port.  The first of the
     *         three below. */
    const char *why;
    /** @brief The part of it that is the port's: no pin, no pulse, a node
     *         port the node does not give; or NULL. */
    const char *port_why;
    /** @brief The part of it that is the supply's: a classic servo without a
     *         PD mini, SUPPLY's limits, the carrier's input low; or NULL. */
    const char *supply_why;
    /** @brief The rest, the SERVO row's: STOP latched, ARMED, no IOmcu; or
     *         NULL. */
    const char *servo_why;
    char     servo[24];  /**< its model or type; "" where none is known     */
    char     write[32];  /**< WRITE n VALUES, as the session's button reads */
    bool     write_live; /**< a 2s hold on it writes                      */
} prog_session_t;

/** @brief One row of the registry: a programmer's session and what it needs. */
typedef struct {
    uint8_t                device;           /**< a prog_device_t        */
    uint8_t                task;             /**< a ui_wb_task_t         */
    ui_text_id_t           name;             /**< the row's name         */
    ui_text_id_t           group;            /**< its group's name       */
    ui_text_id_t           transport;        /**< how it reaches the servo */
    uint8_t                port;             /**< or PROG_REG_NO_PORT    */
    uint16_t               needs_capability; /**< link_cap_t bits        */
    const prog_page_set_t *page_set;         /**< its session            */
    /**
     * @brief The session takes the whole body, the output strip above it, in
     *        place of the left column beside the output card.
     */
    bool                   full_width;
} prog_reg_row_t;

/**
 * @brief The table, and its row count in @p count.
 *
 * @param count receives the row count
 * @return the rows
 */
const prog_reg_row_t *prog_registry(size_t *count);

/**
 * @brief For the tests: the lists are built from @p count rows of @p rows; NULL
 *  goes back to the table as it ships.
 *
 * @param rows the rows; NULL for the table as it ships
 * @param count how many
 */
void prog_registry_use(const prog_reg_row_t *rows, size_t count);

/**
 * @brief The ports as the panel last read them: @p tester_port, the port the
 * SERVO screen's tester drives (0 to 3), PROG_REG_NO_PORT with the
 * standard outputs or the target not known; @p held, bit n for port n
 * held by an IOmcu page no row's session drives (the HITEC page, opened
 * from the bench console).  Both start as none.
 *
 * @param tester_port the port the tester drives, 0 to 3, or PROG_REG_NO_PORT
 * @param held the ports held by a page no row's session drives, bit n for
 *   port n
 */
void prog_registry_set_ports(uint8_t tester_port, uint8_t held);

/**
 * @brief Row @p r's port as it stands: its own, the tester's for
 *  PROG_REG_TESTER_PORT, or PROG_REG_NO_PORT.
 *
 * @param r the row
 * @return the port
 */
uint8_t prog_reg_port(const prog_reg_row_t *r);

/**
 * @brief Whether a programmer holds a pin: the KST programmer's session, the
 *        Hitec programmer's, whose word counts a port the HITEC page names held
 *        by another session too, or an ESC programmer (prog_reg_esc_holds()).
 *        ARM, the motor's TARGET row and a run that arms the bench wait for
 *        none.
 * @return true while one holds one
 */
bool prog_reg_servo_holds(void);

/**
 * @brief Whether an ESC programmer holds a pin: the ESC_WIRE page or the
 *        YGE_PROG page, any writer's.  The screens that name the holder say
 *        "ESC programmer" then.
 * @return true while one holds one
 */
bool prog_reg_esc_holds(void);

/**
 * @brief Whether every programmer's page is idle (kst_panel_idle()).
 * @return true with no servo programmer's overlay open and nothing of an
 *         ESC programmer under way
 */
bool prog_reg_idle(void);

/**
 * @brief Whether no programmer keeps a port from a screenshot: no servo
 *        programmer holds one, and nothing of an ESC programmer is under
 *        way.  An ESC programmer whose link is down is idle, whatever its
 *        last session was.
 * @return true when no programmer keeps a port from a screenshot
 */
bool prog_reg_ports_free(void);

/**
 * @brief The alert a programmer's hold gives an ARM: it names the holder.
 * @return The ESC programmer's text while the ESC_WIRE or the YGE_PROG page
 *         holds a pin, else the servo programmer's.
 */
const char *prog_reg_hold_alert(void);

/* ------------------------------------------------------------ the checks */

/** @brief Why a registry table is unsound. */
typedef enum {
    PROG_REG_OK = 0,
    PROG_REG_BAD_DEVICE,     /**< device past PROG_DEVICES               */
    PROG_REG_BAD_TASK,       /**< task neither PROGRAM nor TEST           */
    PROG_REG_NO_NAME,        /**< name empty in the language in force     */
    PROG_REG_NO_GROUP,       /**< group empty                             */
    PROG_REG_NO_TRANSPORT,   /**< transport empty                         */
    PROG_REG_BAD_PORT,       /**< a port past PROG_REG_PORTS              */
    PROG_REG_NO_PAGE_SET,    /**< page_set NULL, or a hook of it NULL     */
    PROG_REG_SAME_NAME,      /**< two rows of one list with one name      */
    PROG_REG_TOO_MANY,       /**< a list over PROG_LIST_MAX rows          */
    /**
     * @brief A layout the device's host does not draw: a full-width SERVO row,
     *        or a MOTOR row that is not full width.
     */
    PROG_REG_BAD_WIDTH,
} prog_reg_fault_t;

/**
 * @brief Checks @p n rows of @p rows: every field filled and in range, names in
 * the language in force, no two rows of one list named alike, no list over
 * PROG_LIST_MAX, each row laid out as its device's host draws it.  The first fault found, with its row in @p at (may be
 * NULL); PROG_REG_OK with @p at untouched for a sound table.
 *
 * @param rows the rows
 * @param n how many
 * @param at receives the row of the fault; may be NULL
 * @return the first fault found
 */
prog_reg_fault_t prog_reg_check(const prog_reg_row_t *rows, size_t n,
                                size_t *at);

/* ------------------------------------------------- a device's sessions */

/**
 * @brief The page sets @p device's rows open, each once in the table's order,
 * into @p out: at most PROG_LIST_MAX.  Their count.
 *
 * @param device the device
 * @param out receives the page sets
 * @return how many
 */
int prog_reg_sets(uint8_t device, const prog_page_set_t *out[PROG_LIST_MAX]);

/**
 * @brief Whether a row that opens @p ps is full width.
 *
 * @param ps the page set
 * @return true when a row that opens @p ps is full width
 */
bool prog_reg_full_width(const prog_page_set_t *ps);

/*
 * A page set's hooks, each called from one function of its own, so
 * tools/stack_check.py follows the call by name (PROG_CALLS there).  The
 * hosts call a session through these and through nothing else.
 */
/**
 * @brief Starts the session over: closed, nothing held, laid out in @p area.
 *
 * @param ps the page set
 * @param area the session's rectangle
 */
void prog_ps_init(const prog_page_set_t *ps, gfx_rect_t area);
/**
 * @brief Tells the session the host screen was entered.
 *
 * @param ps the page set
 */
void prog_ps_entry(const prog_page_set_t *ps);
/**
 * @brief Opens the session.
 *
 * @param ps the page set
 */
void prog_ps_open(const prog_page_set_t *ps);
/**
 * @brief Whether the session is open.
 *
 * @param ps the page set
 * @return true when the session is open
 */
bool prog_ps_is_open(const prog_page_set_t *ps);
/**
 * @brief Handles the home tag or BACK in the session.
 *
 * @param ps the page set
 */
void prog_ps_back(const prog_page_set_t *ps);
/**
 * @brief Whether the session holds its port.
 *
 * @param ps the page set
 * @return true when the session holds its port
 */
bool prog_ps_holds(const prog_page_set_t *ps);
/**
 * @brief Tells the session whether the bench is armed or asked to arm.
 *
 * @param ps the page set
 * @param armed true when it is
 */
void prog_ps_armed(const prog_page_set_t *ps, bool armed);
/**
 * @brief Runs the session for one frame.
 *
 * @param ps the page set
 * @param dt_s seconds since the last call
 */
void prog_ps_tick(const prog_page_set_t *ps, float dt_s);
/**
 * @brief Whether the session holds the press of contact @p id.
 *
 * @param ps the page set
 * @param id the contact
 * @return true when the session holds the press of contact @p id
 */
bool prog_ps_has_press(const prog_page_set_t *ps, uint8_t id);
/**
 * @brief Hands the session a touch event.
 *
 * @param ps the page set
 * @param evt the touch event
 */
void prog_ps_event(const prog_page_set_t *ps, const touch_event_t *evt);
/**
 * @brief Draws the session.
 *
 * @param ps the page set
 * @param c the canvas to draw on
 */
void prog_ps_render(const prog_page_set_t *ps, gfx_canvas_t *c);
/**
 * @brief A count that changes whenever a render would show something else.
 *
 * @param ps the page set
 * @return the count
 */
uint32_t prog_ps_revision(const prog_page_set_t *ps);
/**
 * @brief A count that changes while a hold fills or a button's press shows.
 *
 * @param ps the page set
 * @return the count
 */
uint32_t prog_ps_hold_revision(const prog_page_set_t *ps);
/**
 * @brief Gives the rectangle where the session's hold shows.
 *
 * @param ps the page set
 * @return the rectangle
 */
gfx_rect_t prog_ps_hold_rect(const prog_page_set_t *ps);
/**
 * @brief Tells the session the host screen is left: presses and editors go,
 *         the port stays.
 *
 * @param ps the page set
 */
void prog_ps_leave(const prog_page_set_t *ps);
/**
 * @brief Tells the session that touch events were lost.
 *
 * @param ps the page set
 */
void prog_ps_cancel(const prog_page_set_t *ps);
/**
 * @brief Gives the GPIO the session's port drives.
 *
 * @param ps the page set
 * @return the GPIO, or PROG_REG_NO_PIN
 */
uint8_t prog_ps_pin(const prog_page_set_t *ps);
/**
 * @brief Whether a press lands on a control of the session that stops what
 *         the bench drives.
 *
 * @param ps the page set
 * @param x the press's x
 * @param y the press's y
 * @return true when a press lands on a control of the session that stops what
 *         the bench drives
 */
bool prog_ps_safe_at(const prog_page_set_t *ps, int x, int y);

/* ------------------------------------------------------- a row's state */

/** @brief The state of a registry row. */
typedef enum {
    PROG_ROW_LIVE = 0,       /**< a tap opens its session                 */
    PROG_ROW_NO_CAP,         /**< the IOmcu lacks a needed capability      */
    PROG_ROW_PORT_BUSY,      /**< another row's session holds the port    */
} prog_row_state_t;

/**
 * @brief Row @p i of @p rows with the IOmcu reporting @p caps (link_cap_t).
 *
 * @param rows the rows
 * @param n how many
 * @param i the row
 * @param caps the IOmcu's capability bits
 * @return the state
 */
prog_row_state_t prog_reg_state(const prog_reg_row_t *rows, size_t n,
                                size_t i, uint16_t caps);

/**
 * @brief The lowest link_cap_t bit row @p i needs and @p caps lacks; 0 none.
 *
 * @param row the row
 * @param caps the IOmcu's capability bits
 * @return the bit
 */
uint16_t prog_reg_missing(const prog_reg_row_t *row, uint16_t caps);

/**
 * @brief A capability bit's name as the link names it ("SERVO PWM"), the same
 *  in every language; "" for a bit with no name, or for 0.
 *
 * @param bit the bit
 * @return its name
 */
const char *prog_reg_cap_name(uint16_t bit);

/**
 * @brief The text right of row @p i's name: for a live row on a port its
 *        name (port_name.h: "GPIO 14 PROG PORT 2", "PROG PORT 2" with the
 *        pin not known, "J1-2 PROG PORT" on the rbmod carrier), the pin and its transport for any
 *        other ("GPIO 13 PROG PORT", "PROG PORT" with the tester's port not
 *        known); its reason for a dimmed one ("IOMCU HAS NO SERVO PWM",
 *        "PORT IN USE").
 * @param rows  the registry's rows
 * @param n     rows at @p rows
 * @param i     the row
 * @param caps  the IOmcu's capability bits
 * @param out   takes at most @p size - 1 characters
 * @param size  bytes at @p out
 * @return whether the row is dimmed
 */
bool prog_reg_detail(const prog_reg_row_t *rows, size_t n, size_t i,
                     uint16_t caps, char *out, size_t size);

/**
 * @brief Why live row @p i's session cannot run as the bench stands, in
 *        place of its detail: ESC STICK's first standing refusal
 *        (esc_stick_panel_bench_tag()).  The row stays live, its text in
 *        the warning colour: its profiles read without the bench.
 * @param rows  the registry's rows
 * @param n     rows at @p rows
 * @param i     the row
 * @param caps  the IOmcu's capability bits
 * @param out   takes at most @p size - 1 characters, "" for none
 * @param size  bytes at @p out
 * @return whether a warning stands
 */
bool prog_reg_warning(const prog_reg_row_t *rows, size_t n, size_t i,
                      uint16_t caps, char *out, size_t size);

/* -------------------------------------------------------- the list model */

/** @brief An entry of a list: a row, or the heading of the rows under it. */
typedef struct {
    uint8_t row;             /**< the table's row; for a heading, its first */
    bool    heading;  /**< the entry is a heading */
} prog_list_entry_t;

/** @brief A list of a device's rows, narrowed by a search. */
typedef struct {
    uint8_t total;           /**< the list's rows, before a search         */
    uint8_t rows;            /**< the rows shown                           */
    uint8_t count;           /**< entries: rows shown and headings         */
    bool    search;          /**< the list offers SEARCH                   */
    bool    headings;        /**< the rows are under their headings        */
    prog_list_entry_t e[2 * PROG_LIST_MAX];  /**< the entries, in the order they are drawn */
} prog_list_t;

/**
 * @brief The list of @p device's @p task from @p n rows of @p rows, narrowed to
 * the names @p query finds (esc_text_matches(): letters without regard to
 * case, "*" any text; NULL or "" finds all).  SEARCH stays offered while a
 * search narrows the list.  With headings, the groups come in the order
 * the table first names them and the rows keep the table's order inside
 * each.  Rows past PROG_LIST_MAX are not listed.
 *
 * @param l receives the list
 * @param rows the rows
 * @param n how many
 * @param device the device
 * @param task the task
 * @param query the search; NULL or "" for none
 */
void prog_list_build(prog_list_t *l, const prog_reg_row_t *rows, size_t n,
                     uint8_t device, uint8_t task, const char *query);

/* --------------------------------------------------------------- the view */

/**
 * @brief A list drawn into a rectangle: a bar on top while the list offers
 *        SEARCH or does not fit (SEARCH, "^", "v"), then its entries.
 *
 * A row is 48px (UI_TAP_MIN) with 8px under it, a heading 28px with
 * 4px under it; the bar is 48px, SEARCH 260px wide and "^" and "v"
 * 56px each.  The text is in PROG_VIEW_FONT, the type scale's LABEL face
 * (10 x 20).  A row's press is taken on its DOWN and is a tap on its
 * release over the same row.
 */
#define PROG_VIEW_PAD      10   /**< the area's inset, px            */
#define PROG_VIEW_BAR_H    48   /**< the bar's height, px            */
#define PROG_VIEW_ROW_H    48   /**< a row's height, px              */
#define PROG_VIEW_ROW_P    56   /**< a row's pitch, px               */
#define PROG_VIEW_HEAD_H   28   /**< a heading's height, px          */
#define PROG_VIEW_HEAD_P   32   /**< a heading's pitch, px           */
#define PROG_VIEW_SEARCH_W 260  /**< SEARCH's width, px              */
#define PROG_VIEW_KEY_W    56   /**< the width of "^" and of "v", px */
#define PROG_VIEW_FONT     (&gfx_font_10x20) /**< the text's face    */

/** @brief What a press is on: an entry from 0, or one of these. */
enum {
    PROG_VIEW_P_NONE = -1,   /**< no press is held */
    PROG_VIEW_P_SEARCH = -2, /**< the bar's SEARCH key */
    PROG_VIEW_P_UP = -3,     /**< the bar's "^" key: a page up */
    PROG_VIEW_P_DOWN = -4    /**< the bar's "v" key: a page down */
};

/** @brief A list drawn into a rectangle, with its scroll position and press. */
typedef struct {
    gfx_rect_t area;  /**< where the view is drawn */
    int        top;          /**< the first entry shown                    */
    int        pressed;      /**< an entry, a PROG_VIEW_P_*                */
    uint8_t    id;           /**< the press's contact                      */
    /** @brief The search typed, the host's to keep: "" for none. */
    char       query[PROG_LIST_QUERY_MAX + 1];
} prog_view_t;

/** @brief What a touch event was to the view. */
typedef enum {
    PROG_VIEW_NONE = 0,      /**< not the view's                           */
    PROG_VIEW_TAKEN,         /**< the view's, nothing to do                */
    PROG_VIEW_ROW,           /**< a row tapped: *row is the table's row     */
    PROG_VIEW_SEARCH,        /**< SEARCH tapped                            */
} prog_view_ev_t;

/**
 * @brief Starts the view over: laid out in @p area, at the top, nothing
 *         pressed, no search.
 *
 * @param v the view
 * @param area its rectangle
 */
void prog_view_init(prog_view_t *v, gfx_rect_t area);

/**
 * @brief The list was rebuilt (a search, another language): back to its top.
 *
 * @param v the view
 */
void prog_view_top(prog_view_t *v);

/**
 * @brief Whether the bar is drawn: SEARCH, or a list longer than the area.
 *
 * @param v the view
 * @param l the list
 * @return true when the bar is drawn
 */
bool prog_view_has_bar(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief The entries shown from the top, at least 1 for a list that has one.
 *
 * @param v the view
 * @param l the list
 * @return the entries
 */
int prog_view_shown(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief Entry @p k's rectangle, empty when it is not shown.
 *
 * @param v the view
 * @param l the list
 * @param k the entry, from 0
 * @return the rectangle
 */
gfx_rect_t prog_view_entry_rect(const prog_view_t *v, const prog_list_t *l,
                                int k);

/**
 * @brief SEARCH on the bar, PROG_VIEW_SEARCH_W wide from the left.
 * @param v the view
 * @param l the list it shows
 * @return its rectangle; empty when not drawn
 */
gfx_rect_t prog_view_search_rect(const prog_view_t *v, const prog_list_t *l);
/**
 * @brief "^" on the bar, PROG_VIEW_KEY_W wide, 8px left of "v".
 * @param v the view
 * @param l the list it shows
 * @return its rectangle; empty when the list does not page
 */
gfx_rect_t prog_view_up_rect(const prog_view_t *v, const prog_list_t *l);
/**
 * @brief "v" on the bar, PROG_VIEW_KEY_W wide at the right.
 * @param v the view
 * @param l the list it shows
 * @return its rectangle; empty when the list does not page
 */
gfx_rect_t prog_view_down_rect(const prog_view_t *v, const prog_list_t *l);

/**
 * @brief A touch event.  "^" and "v" page the list themselves.  A heading takes a
 * press and does nothing.  A row tap is reported whatever its state: the
 * host opens a live row only (prog_reg_state()).
 *
 * @param v the view
 * @param l the list
 * @param evt the touch event
 * @param row receives the table's row of a tapped row
 * @return what the event was
 */
prog_view_ev_t prog_view_event(prog_view_t *v, const prog_list_t *l,
                               const touch_event_t *evt, uint8_t *row);

/**
 * @brief Drop a press under way.
 *
 * @param v the view
 */
void prog_view_cancel(prog_view_t *v);

/**
 * @brief Draws the list in PROG_VIEW_FONT: @p query in the SEARCH box
 *        ("SEARCH" while empty), each row's name and prog_reg_detail(), a
 *        live row with ">" at its right end, a dimmed one in the dim
 *        colour with its reason in the warning colour.
 * @param v the view
 * @param l the list
 * @param rows the registry's rows the list's entries index
 * @param n their count
 * @param caps the IOmcu's capabilities, for each row's state
 * @param query the search typed, NULL or "" for none
 * @param c the canvas
 */
void prog_view_render(const prog_view_t *v, const prog_list_t *l,
                      const prog_reg_row_t *rows, size_t n, uint16_t caps,
                      const char *query, gfx_canvas_t *c);

#ifdef __cplusplus
}
#endif
