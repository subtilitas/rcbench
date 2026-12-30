/**
 * @file
 * @brief The PLANE screen's state, its layout and what its files share:
 *        plane_screen.c (the state, the levels, the router's table),
 *        plane_parts.c (which controls show and where), plane_touch.c (what
 *        a tap does), plane_edit.c (ids, ports, angles), plane_pages.c,
 *        plane_draw.c and plane_pop.c (the drawing), plane_text.c (the
 *        words).  Private to them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Before ui_theme.h: its table reads a macro ui_theme.h names again. */
#include "ui_text.h"

#include "gfx.h"
#include "plane.h"
#include "plane_ctl.h"
#include "plane_screen.h"
#include "ui_footer.h"
#include "ui_keypad.h"
#include "ui_layout.h"
#include "ui_textkey.h"
#include "ui_widgets.h"

/*
 * The body, 1024 x 540px; the footer's slots at y 444 (ui_footer.h).
 *
 * LIST: rows of 656 x 64px at x 10, 72px a row from y 44; right, x 686,
 * 328px wide, NEW PLANE and PREV and NEXT.
 * SETUP: rows of 490 x 48px at x 10, 56px a row from y 10; the drawing right
 * of x 510.
 * PLANE: the drawing's card at x 10, 666 x 426px; the servo's card at x 686,
 * 328 x 426px.
 * ANGLES: rows of 1004 x 56px, 64px a row from y 58.
 */
#define PL_X        10    /**< the left column's edge, px                 */
#define PL_Y        10    /**< the cards' top, px                         */
#define PL_LW       666   /**< the left column's width, px                */
#define PL_RX       686   /**< the right column's edge, px                */
#define PL_RW       328   /**< its width, px                              */
#define PL_CH       426   /**< a card's height, px                        */
#define PL_ROWS     5     /**< planes a page of LIST                      */
#define PL_ROW_Y    44    /**< the first row's top, px                    */
#define PL_ROW_H    64    /**< a row's height, px                         */
#define PL_ROW_P    72    /**< the rows' pitch, px                        */
#define PL_ART_X    (PL_X + 13) /**< the full drawing's left edge, px     */
#define PL_ART_Y    (PL_Y + 3)  /**< its top, px                          */
#define PL_SET_W    490   /**< SETUP's rows' width, px                    */
#define PL_SET_P    56    /**< their pitch, px                            */
#define PL_LABEL_W  222   /**< a SETUP row's label's width, px            */
#define PL_GOAL_Y   58    /**< the first group's top, px                  */
#define PL_GOAL_P   64    /**< the groups' pitch, px                      */
#define PL_GOAL_X   262   /**< the first cell's edge, px                  */
#define PL_GOAL_W   144   /**< a cell's width, px                         */
#define PL_GOAL_CP  152   /**< the cells' pitch, px                       */
#define PL_POP_W    300   /**< PORT's and SELECT's list's width, px       */
#define PL_POP_LINES 6    /**< rows of a list's column at most            */
#define PL_POP_TURN_W 80  /**< PREV's and NEXT's width there, px          */
#define PL_POP_CLOSE_W 104 /**< CANCEL's, px                              */
#define PL_POP_CELLS 15   /**< the cells of 8px of a name in one of two
                               columns: 122px                             */
#define PL_POP_NAME_GAP 10 /**< from a port to the name beside it, px       */
#define PL_POP_NAME_DX (20 + PL_POP_NAME_GAP) /**< from the left edge of a
                               port, S9 in 10 x 20, to the first line of its
                               name beside it, px                         */
#define PL_POP_WIDE_CELLS 20 /**< the cells of 10px a name takes in a list of
                               one column; a longer one is written in 8px */
#define PL_POP_ROW_CELLS 26 /**< the cells of 10px of a row there: the port,
                               two spaces and the name                    */
#define PL_POP_PORT_W 50  /**< a port's width there beside a name in 8px; a
                               wider one, GPIO 13, is in 8px too, px      */
#define PL_POP_BESIDE 11  /**< the cells of 8px beside the port           */
_Static_assert(PL_POP_NAME_DX + 8 * PL_POP_BESIDE <= (PL_POP_W - 20) / 2 - 18
                   && 8 * PL_POP_CELLS <= (PL_POP_W - 20) / 2 - 18,
               "a name's lines end inside one of the list's two columns");
_Static_assert(10 * PL_POP_ROW_CELLS <= PL_POP_W - 20 - 18
                   && 8 * 7 + PL_POP_NAME_GAP
                          + 8 * ((int)PLANE_POS_NAME_SIZE - 1)
                      <= PL_POP_W - 20 - 18,
               "GPIO 13 and the longest name fit the one column");

_Static_assert(PL_ROWS == (int)PLANE_LIST_PAGE, "the driver reads a page");
_Static_assert(PL_ROW_H >= UI_TAP_MIN, "a plane's row is a tap target");
_Static_assert(PL_Y + PL_CH == UI_FOOTER_FLOOR, "the cards end over the "
               "footer");
_Static_assert(PL_ROW_Y + (PL_ROWS - 1) * PL_ROW_P + PL_ROW_H
               <= UI_FOOTER_FLOOR, "the rows end over the footer");
_Static_assert(PL_GOAL_X + (PLANE_CELLS - 1) * PL_GOAL_CP + PL_GOAL_W
               <= UI_PANEL_W - PL_X, "a group's cells end inside the body");
_Static_assert(2 * PL_POP_TURN_W + PL_POP_CLOSE_W + 16 <= PL_POP_W - 20,
               "PREV, NEXT and CANCEL fit under a list");

/** @brief pl_servo_row(): NO SERVO, SELECT's first row. */
#define PL_ROW_NONE (-1)
/** @brief pl_servo_row(): NEW ID, its second, once the card is read. */
#define PL_ROW_NEW  (-2)

/** @brief A control that shows. */
typedef struct {
    uint8_t    id;    /**< a plane_ctl_id_t                             */
    int16_t    arg;   /**< its argument, 0 without                      */
    gfx_rect_t r;     /**< where, in the body                           */
} plane_part_t;

/** @brief Controls a page shows at most: SETUP's 5 counts of up to 5
 *         values, or PLANE's 16 dots and its card. */
#define PL_PARTS_MAX 40

/** @brief What the keyboard types. */
typedef enum {
    PL_KEYS_PLANE = 0,  /**< the new plane's name    */
    PL_KEYS_ID,         /**< the chosen servo's id   */
    PL_KEYS_POS,        /**< the position's own name */
    PL_KEYS_RENAME,     /**< a saved plane's name    */
} plane_keys_t;

/** @brief The screen's state. */
typedef struct {
    uint8_t      page;       /**< a plane_page_t                          */
    uint8_t      pop;        /**< a plane_pop_t                           */
    uint8_t      from;       /**< the page SETUP returns to               */
    int16_t      pop_page;   /**< the list's page                         */
    plane_key_t  chosen;     /**< PLANE's position                        */
    bool         scan;       /**< SCAN waits for labels                   */
    bool         scan_have;  /**< a line was taken: @c scan_line holds it */
    char         scan_line[SERVO_ID_SIZE]; /**< the last id taken         */
    uint32_t     scan_at;    /**< when, ms                                */
    uint8_t      keys;       /**< a plane_keys_t                          */
    int8_t       target;     /**< the target's row UNPLUG asks about      */
    int16_t      goal;       /**< the cell the keypad is for              */
    plane_key_t  new_for;    /**< the position NEW ID was tapped for      */
    uint32_t     save_alert;  /**< the band's number of the last save's
                                   refusal, 0 none                      */
    bool         leave_after; /**< the save under way leaves the plane    */
    char         want[FM_NAME_BUF]; /**< plane_screen_show()'s plane, "" none */
    int16_t      want_batch; /**< and its batch, under 0 the plane alone  */
    bool         creating;   /**< the save under way is CREATE's          */
    bool         press;      /**< a contact is on a control               */
    uint8_t      press_id;   /**< the contact                             */
    plane_part_t down;       /**< the control                             */
    ui_hold_t    hold;       /**< OVERWRITE, DELETE                       */
    ui_textkey_t tk;         /**< the keyboard                            */
    ui_keypad_t  kp;         /**< the keypad                              */
    char         prefix[SERVO_ID_PREFIX_MAX + 2u]; /**< the prefix typed
                                  last and its "-"; "" for the setting's  */
    uint32_t     cat_roll;   /**< the cat of an empty list                */
    unsigned     names;      /**< port_name_moved()'s number              */
    uint32_t     rev;        /**< a change repaints                       */
    uint32_t     drawn[4];   /**< the signature each buffer shows         */
} plane_view_t;

/** @brief The one instance, plane_screen.c's. */
extern plane_view_t pl_v;

/* ------------------------------------------------------- plane_screen.c */

/** @brief The page changes: what covered it goes, a scan ends.
 *  @param page The page. */
void pl_go(plane_page_t page);
/** @brief What covers the page goes. */
void pl_pop_close(void);
/** @brief Another list or question covers the page.
 *  @param pop What covers it. */
void pl_pop_open(plane_pop_t pop);
/** @brief The plane held is gone: LIST, or the plane plane_screen_show()
 *         asked for. */
void pl_go_on_list(void);
/** @brief The home tag's step on PLANE: LIST, or the question. */
void pl_leave_plane(void);
/** @brief Bench ports there are: what the IOmcu reports, 4 while it is not
 *         read. @return 0 to PLANE_BENCH_PORTS. */
unsigned pl_bench_ports(void);
/** @brief The ports of the plane's target: the bench's as above, or a servo
 *         node's 9.  @return how many */
unsigned pl_ports(void);
/** @brief The port in row @p row of the @p count ports shown: the bench's by
 *         their positions (port_order_port()), a servo node's by number.
 *  @param row From 0. @param count The ports there are.
 *  @return the port, from 1 */
unsigned pl_port_at(unsigned row, unsigned count);
/** @brief Whether SETUP has a servo node bound and ON.
 *  @return True when SETUP has a servo node bound and ON. */
bool pl_node_bound(void);
/** @brief Whether the plane's servo node is another than the one bound.
 *  @return True when the plane's servo node is another than the one bound. */
bool pl_other_node(void);

/* -------------------------------------------------------- plane_parts.c */

/**
 * @brief The controls that take a tap now, top level first.
 * @param out Receives up to PL_PARTS_MAX.
 * @return How many.
 */
int pl_parts(plane_part_t out[PL_PARTS_MAX]);
/** @brief Where a control is drawn, one of the page under a list too.
 *  @param id The control. @param arg Its argument. @return Its rectangle. */
gfx_rect_t pl_rect(plane_ctl_id_t id, int arg);
/** @brief The box of the full drawing.
 *  @return The box, in the body. */
gfx_rect_t pl_art_box(void);
/** @brief The list's box over the page, its title's line on top.
 *  @return The box, in the body. */
gfx_rect_t pl_pop_box(void);
/** @brief The rows of the list that covers the page, over all pages.
 *  @return How many. */
int pl_pop_count(void);
/** @brief The port of row @p i of the open list of ports, PLANE_PORT_NONE for
 *         row 0.  @param i The row, from 0. @return the port, from 1 */
unsigned pl_pop_port(int i);
/** @brief Rows of a page of it.
 *  @return How many. */
int pl_pop_rows(void);
/** @brief The columns of the list that covers the page.
 *  @return 2 for the ports of a node, else 1 */
int pl_pop_cols(void);
/** @brief The rows of a full page of that list.
 *  @return The rows a full page holds */
int pl_pop_page(void);
/** @brief What a row of SELECT's list is.
 *  @param i The row, from 0 over all pages.
 *  @return The servo in plane_ctl_servos(), PL_ROW_NONE or PL_ROW_NEW. */
int pl_servo_row(int i);
/** @brief The rows of SETUP: its label's box by its place, from 0.
 *  @param i From 0.
 *  @return The box, in the body. */
gfx_rect_t pl_setup_row(int i);

/* --------------------------------------------------------- plane_edit.c */

/** @brief Give the chosen position a servo; a refusal goes to the band.
 *  @param id The id, "" for none. @return Whether it took it. */
bool pl_set_servo(const char *id);
/** @brief Give it a port, 0 for none; a refusal goes to the band.
 *  @param port The port, 0 for none. */
void pl_set_port(unsigned port);
/** @brief NEW ID: the next id for the chosen position; a refusal goes to the
 *         band. */
void pl_new_id(void);
/** @brief The next position with no servo, or no port; from the chosen one
 *         on, round once.
 *  @param servo_only Only a missing servo counts.
 *  @return PLANE_K_NONE when none is left. */
plane_key_t pl_next_open(bool servo_only);
/** @brief Open the keypad on a cell. @param arg plane_goal_arg(). */
void pl_goal_open(int arg);
/** @brief The keypad's OK. @param v The value. */
void pl_goal_take(float v);
/** @brief Open the keyboard. @param what What it types. */
void pl_keys_open(plane_keys_t what);
/** @brief The keyboard's OK. @param text What was typed. */
void pl_keys_take(const char *text);
/** @brief CREATE: the name checked, the new plane saved. */
void pl_create(void);
/** @brief A row of the target's list tapped. @param i The row. */
void pl_target_pick(int i);
/** @brief A row of the target's list tapped: taken at once, or the question
 *         while it would clear ports. @param i The row. */
void pl_target_tapped(int i);
/** @brief The plane to the card, a batch's rows that are owed with it.
 *  @param force Onto a card whose plane is not the one read. */
void pl_ask_save(bool force);
/** @brief SAVE: at once, or the question on what the file has no place for.
 *  @param leave The plane is left once it is saved. */
void pl_save(bool leave);
/** @brief Whether a question of two or three buttons covers the page.
 *  @return true while one does. */
bool pl_question(void);
/** @brief Whether the question that shows is answered by a hold: OVERWRITE,
 *         DELETE. @return true for one. */
bool pl_asks_hold(void);
/** @brief RENAME or DELETE of a saved plane: the keyboard or the question; the
 *         band says why not. @param what PLANE_C_RENAME or _DELETE. */
void pl_move_tapped(plane_ctl_id_t what);
/** @brief DELETE's hold is over. */
void pl_delete(void);
/** @brief Whether CREATE's save, a rename or a deletion is under way: the
 *         plane's name, counts and target stand still until its answer.
 *  @return true while it is. */
bool pl_locked(void);
/** @brief SCAN on or off. @param on On. */
void pl_scan(bool on);

/* -------------------------------------------------------- plane_guide.c */

struct ui_help_page;
/** @brief The guide's pages for what shows now; 0 under a list, a question
 *         or a keyboard. @return How many. */
int pl_help_count(void);
/** @brief Page @p i of them. @param i From 0. @param out Receives it.
 *  @return false past the last. */
bool pl_help_page(int i, struct ui_help_page *out);

/* -------------------------------------------------------- plane_touch.c */

/** @brief A touch event in the body. @param evt The event. */
void pl_event(const touch_event_t *evt);
/** @brief Whether a press stops what the page drives: STOP RUN.
 *  @param x Where, in the body.  @param y See @p x.
 *  @return true when a press stops what the page drives. */
bool pl_stops_at(int x, int y);
/** @brief Touches were lost: the press goes. */
void pl_cancel(void);

/* --------------------------------------------------------- the drawing */

/** @brief The page, whole.
 *  @param c The canvas of the body. */
void pl_draw_page(gfx_canvas_t *c);
/** @brief PLANE's page (plane_draw.c).
 *  @param c The canvas of the body. */
void pl_draw_plane(gfx_canvas_t *c);
/** @brief What covers the page (plane_pop.c).
 *  @param c The canvas of the body. */
void pl_draw_pop(gfx_canvas_t *c);
/** @brief Why a servo on a port of the bench gets no pulse
 *         (servo_run_port_refusal()).
 *  @param port The port, from 1; 0 none.
 *  @return The text, valid until the next call; NULL for none, and on a servo
 *          node. */
const char *pl_port_refusal(unsigned port);
/** @brief A row of the open list.
 *  @param i The row, from 0 over all pages.
 *  @param buf Room for the text.
 *  @param n The size of @p buf.
 *  @param chosen Receives whether it is the choice in force.
 *  @param taken Receives whether another position has it.
 *  @return The text. */
const char *pl_row_text(int i, char *buf, size_t n, bool *chosen, bool *taken);
/**
 * @brief The name of a port's servo in a list of two columns, in one line or
 *        two: whole for every name of a plane's places, "QUERRUDER RECHTS
 *        AUSSEN" the longest.
 * @param who    The name.
 * @param beside Whether its first words stand beside the port, up to
 *               PL_POP_BESIDE cells; not for a first word that is longer.
 * @param top    Receives the line beside the port, "" for none.
 * @param low    Receives the line under it, cut to PL_POP_CELLS cells.
 * @param n      Bytes at each, 40 or more.
 * @return 2 with the first words beside the port, 1 with all under it.
 */
int pl_pop_lines(const char *who, bool beside, char *top, char *low, size_t n);
/**
 * @brief Whether a name of the list of ports has no room in its row: wider
 *        than PL_POP_CELLS under its port in two columns, or than
 *        PL_POP_WIDE_CELLS in one.  In two columns every row then writes its
 *        name's first words beside the port, in one its name in 8 x 16.
 * @return true when one is; false for a list without ports.
 */
bool pl_pop_small(void);
/** @brief A button of the screen: @p id's, grey when @p on is false, the
 *         primary colour when @p go.
 *  @param c The canvas of the body.
 *  @param id The control.
 *  @param arg Its argument.
 *  @param text Its text.
 *  @param on Whether a tap acts.
 *  @param go The primary colour. */
void pl_button(gfx_canvas_t *c, plane_ctl_id_t id, int arg, const char *text,
               bool on, bool go);
/** @brief Whether the press is on this control.
 *  @param id The control.
 *  @param arg Its argument.
 *  @return True when the press is on this control. */
bool pl_pressed(plane_ctl_id_t id, int arg);
/** @brief The footer's left slot: the plane, its counts of servos and
 *         ports, or what is wrong with the card.
 *  @param c The canvas of the body. */
void pl_footer_name(gfx_canvas_t *c);
/** @brief DELETE PLANE in the footer: as LOGS' DELETE, its words in the danger
 *         colour.  A filled red button there is STOP RUN's look.
 *  @param c The canvas of the body. */
void pl_draw_delete(gfx_canvas_t *c);
/** @brief SAVE in the footer: green with changes, grey SAVED without.
 *  @param c The canvas of the body. */
void pl_draw_save(gfx_canvas_t *c);

/* --------------------------------------------------------- plane_text.c */

/** @brief A type's name.
 *  @param t The type.
 *  @return The text. */
const char *pl_type_name(plane_type_t t);
/** @brief A type's line on its tile.
 *  @param t The type.
 *  @return The text. */
const char *pl_type_line(plane_type_t t);
/** @brief A count's question.
 *  @param ask The question.
 *  @return The text. */
const char *pl_ask_name(plane_ask_t ask);
/** @brief A count's value on its button.
 *  @param ask The question.
 *  @param v The value.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_ask_value(plane_ask_t ask, unsigned v, char *buf, size_t n);
/** @brief A position's whole name, "AILERON LEFT, OUTER"; its own name for
 *         one that has it.
 *  @param p The plane.
 *  @param key The position.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_pos_name(const plane_t *p, plane_key_t key, char *buf,
                        size_t n);
/** @brief Its label in the drawing, 13 cells at most.
 *  @param p The plane.
 *  @param key The position.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_pos_label(const plane_t *p, plane_key_t key, char *buf,
                         size_t n);
/** @brief A group's name.
 *  @param g The group.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_group_name(plane_group_t g, char *buf, size_t n);
/** @brief A pair's name, "AILERONS OUTER".
 *  @param p The plane.
 *  @param key Its left position.
 *  @param buf Room for the text.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_pair_name(const plane_t *p, plane_key_t key, char *buf,
                         size_t n);
/** @brief A port's: "S4" on a servo node; of the bench "J1-1" on the rbmod
 *         carrier, "GPIO 0" while its version is not known, on a module "P1",
 *         port 1; "" for none.
 *         A plane's file keeps "P1".
 *  @param p The plane.
 *  @param port The port, 0 for none.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_port_text(const plane_t *p, unsigned port, char *buf,
                         size_t n);
/** @brief The target: BENCH, or SERVO NODE and its name.
 *  @param p The plane.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_target_text(const plane_t *p, char *buf, size_t n);
/** @brief Row @p i of the target's list.
 *  @param i From 0.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_target_row(int i, char *buf, size_t n);
/** @brief A cell's text, "UP 20.0°".
 *  @param g The group.
 *  @param cell The cell.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_cell_text(plane_group_t g, plane_cell_t cell, char *buf,
                         size_t n);
/** @brief Why a request failed.
 *  @param st How the request ended.
 *  @return The text. */
const char *pl_store_text(plane_st_t st);
/** @brief What stands against the plane's target now: its servo node is not
 *         the one bound, or a position has a port the bench does not have.
 *  @param p The plane.
 *  @param buf Room for the text.
 *  @param n The size of @p buf.
 *  @return The text, or NULL for nothing. */
const char *pl_target_warn(const plane_t *p, char *buf, size_t n);
/** @brief What to do about a file that does not open: update the panel for
 *         a newer one, try the card again for one that does not read, repair
 *         or delete a damaged one.
 *  @param e The reason.
 *  @return The text. */
const char *pl_refused_text(plane_file_err_t e);
/** @brief Why a file is refused, with its line.
 *  @param e The reason.
 *  @param line The line in the file, 0 for none.
 *  @param buf Room for a text that is put together.
 *  @param n Its bytes.
 *  @return The text. */
const char *pl_file_text(plane_file_err_t e, unsigned line, char *buf,
                         size_t n);

/** @brief The same without the file's name, for a batch's file, whose number
 *         the line above it says.
 *  @param e    What is wrong.
 *  @param line The line, 0 for the file as a whole.
 *  @param buf  Room for the text.
 *  @param n    Size of @p buf, bytes.
 *  @return The text, in @p buf or the table. */
const char *pl_fault_line(plane_file_err_t e, unsigned line, char *buf,
                          size_t n);
/** @brief Why plane.h refuses a value.
 *  @param e The reason.
 *  @return The text. */
const char *pl_rule_text(plane_err_t e);
/** @brief Why a name is none for a plane.
 *  @param e The reason.
 *  @return The text. */
const char *pl_name_text(fm_name_t e);
