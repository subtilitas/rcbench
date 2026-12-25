/**
 * @file
 * @brief OUTPUTS: choose a protocol or a programming port, then its pins.
 *
 * The router's screen is outputs_view_screen() (outputs_view.c), with two
 * views of one choice.  A board with a drawing or a shape gets the board view
 * (picker_screen()): the board is the pin control, and the PROG PORT entry's
 * rows stand in the column beside it.  A board with neither, and the rbmod
 * carrier, get the grid view (outputs_screen(), this header): a tick box a
 * pin.  A board that answers or goes during a visit moves the screen to the
 * view it wants, keeping the selection.
 *
 * A visit from SETUP opens on the overview: OFF selected, every bound pin
 * named by its protocol, and a tap on a pin changes nothing until a
 * protocol is picked.  Selecting OFF in the list goes back to the overview.
 * A visit from a workbench's TARGET row
 * opens on what that workbench drives (outputs_screen_open_on()).
 *
 * The list ends in one PROG PORT entry per programming port the IOmcu
 * reports (outputs_screen_set_prog_ports()).  A port is an output of its
 * own kind, no slot and no protocol: its entry shows the port's pin lit and
 * read-only, what the port carries, and for port 1 the two settings that
 * make it the SERVO tester's output -- SERVO TESTER (SET_SERVO_TARGET) and
 * PORT PWM (SET_SERVO_PORT_PWM), each a segment, locked under the SERVO
 * screen's rules.  Neither writes a page from here: the control task takes
 * them to the IOmcu on a bench at rest.
 *
 * One protocol and a set of pins rather than eight independent slots, because
 * that is the shape of the job in front of the operator -- four servo leads,
 * or one ESC (electronic speed controller).  out_bind.c turns the choice into
 * the OUTPUTS and CHAN_CFG pages; this file is only the touching.
 *
 * The screen writes nothing to the wire.  It calls the apply function it was
 * given whenever the binding changes, and the application does the writing,
 * so the whole screen renders and is driven on the host with no link at all.
 * Which protocol is selected is this screen's own and is not a change: a
 * pick in the list calls nothing.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "bind_link.h"
#include "out_bind.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The router's OUTPUTS, which draws one of the two views.
 * @return its hooks
 */
const ui_screen_t *outputs_view_screen(void);

/**
 * @brief Which view OUTPUTS draws for the board it holds now.
 * @return true for the board view, false for the grid
 */
bool outputs_view_is_board(void);

/**
 * @brief The grid view.
 * @return its hooks
 */
const ui_screen_t *outputs_screen(void);

/** @brief Repaint the cached chrome in every framebuffer. */
void outputs_screen_invalidate(void);

/**
 * @brief The binding shown: the last one read, plus edits not yet read back.
 *
 * @return the binding
 */
const outbind_t *outputs_screen_binding(void);

/**
 * @brief A binding read from the IOmcu, or one the screen is posed with.
 * The screen then holds a confirmed binding and takes edits.  A binding for
 * another board than the one shown selects OFF, whatever was selected,
 * unless @p b names a protocol its pins do not.
 *
 * @param b the binding
 */
void outputs_screen_set_binding(const outbind_t *b);

/**
 * @brief What a read of the two output pages gave (bind_link_read()).
 *
 * BIND_READ_OK is outputs_screen_set_binding() of the binding read.
 * BIND_READ_NONE and BIND_READ_ODD leave the screen on the last binding a
 * read confirmed, with any edit made since taken back, drawn dimmed with
 * the reason under the protocol; no pin can be ticked or unticked until a
 * read is BIND_READ_OK again.  A reading for another board than the one
 * shown has no last binding to keep, shows that board with nothing bound,
 * and selects OFF.  BIND_READ_NO_BOARD shows no pins and selects OFF.
 *
 * @param r the reading
 */
void outputs_screen_set_reading(const bind_reading_t *r);

/**
 * @brief The state of the last reading; BIND_READ_OK after an outputs_screen_set_binding().
 *
 * @return the state
 */
bind_read_t outputs_screen_read_state(void);

/**
 * @brief Whether a tap on a pin can change the binding: the last reading was
 *  BIND_READ_OK.
 *
 * @return true when it can
 */
bool outputs_screen_editable(void);

/**
 * @brief Called with the binding to write after a pin is ticked or unticked,
 *        and with a binding that holds no pin when UNBIND ALL PINS is held for
 *        UI_HOLD_S (2s) in the BIND_READ_ODD state.  Never for a protocol
 *        pick.
 *
 * The screen does not know whether a link exists or whether the far end took
 * the pages; outputs_screen_set_result() is how it is told, so the operator
 * sees a refusal on the screen that caused it.
 */
typedef void (*outputs_apply_fn)(const outbind_t *b);
/**
 * @brief Sets the function that writes the binding.
 *
 * @param fn the function; NULL for none
 */
void outputs_screen_set_apply(outputs_apply_fn fn);

/**
 * @brief What became of the last write of the binding: the text under LAST
 *        WRITE in both views of OUTPUTS.
 */
typedef enum {
    OUTPUTS_IDLE = 0,   /**< nothing written yet, or a write not sent     */
    OUTPUTS_OK,         /**< the IOmcu took it                      */
    OUTPUTS_NO_LINK,    /**< nothing answered                             */
    OUTPUTS_REFUSED,    /**< it answered and would not have it            */
} outputs_result_t;

/**
 * @brief Tells the screen what became of the last write.
 *
 * @param r the result
 */
void outputs_screen_set_result(outputs_result_t r);

/**
 * @brief Tells the screen why the IOmcu refused the last write.
 *
 * While the last write reads REFUSED and no other line stands, the reason
 * line of both views gives the cause (`REFUSED: NO PIO OR PWM SLICE FREE`).
 *
 * @param why a link_bind_why_t; LINK_BW_NONE, or a number this build has
 *            no text for, shows no line
 */
void outputs_screen_set_why(uint8_t why);

/** @brief What a pin's cell shows. */
typedef enum {
    OUTPUTS_CELL_NONE = 0,  /**< no such pin on this board                  */
    OUTPUTS_CELL_FREE,      /**< bound to nothing: "PAD n"                  */
    OUTPUTS_CELL_TICKED,    /**< bound in the selected protocol: "PAD n"    */
    OUTPUTS_CELL_HELD,      /**< bound in another protocol: its name; or a
                                 PWM pin the IOmcu refuses: the pin
                                 it clashes with (outputs_clash_label())   */
    OUTPUTS_CELL_RESERVED,  /**< the IOmcu's own: what holds it       */
} outputs_cell_t;

/**
 * @brief The state of the cell of catalogue entry @p index and the line printed
 * under its GPIO name, as the screen draws them.  @p label may be NULL.
 *
 * @param index the catalogue entry
 * @param label receives the line; may be NULL
 * @param cap its size, bytes
 * @return the cell's state
 */
outputs_cell_t outputs_screen_cell(uint8_t index, char *label, size_t cap);

/**
 * @brief No pin: the argument of outputs_screen_set_prog_pin() and the entry
 *        of outputs_screen_set_prog_ports() for a port without one.
 */
#define OUTPUTS_NO_PIN 0xFFu

/**
 * @brief The GPIO the IOmcu's programming port is bound to, as its page reads
 * it, or OUTPUTS_NO_PIN (the start value).  While no protocol holds that pin
 * its cell reads OUTPUTS_CELL_RESERVED with the port's name and takes no
 * tick, and a PWM protocol is not offered the other pin of its slice.  It
 * stays across a reset of the screen.
 *
 * @param gpio the GPIO, or OUTPUTS_NO_PIN
 */
void outputs_screen_set_prog_pin(uint8_t gpio);

/**
 * @brief outputs_screen_set_prog_ports()'s count while the ports are not known
 *        (PROG_LINK_COUNT_UNKNOWN).
 */
#define OUTPUTS_PORTS_UNKNOWN 0xFFu

/**
 * @brief The programming ports the IOmcu reports, @p count (OUTPUTS_PORTS_UNKNOWN
 * while not known, the start value; 0 for an IOmcu without the PROG page),
 * and their pins, @p pins[0] to @p pins[count - 1] (OUTPUTS_NO_PIN for a
 * port without one); @p pins[0] is outputs_screen_set_prog_pin()'s, and
 * stays its own while the count is not known.  The list shows one PROG
 * PORT entry a port, at most LINK_PG_PORTS_MAX; none for a count of 0; and
 * one for port 1 while the count is not known, so the tester's target can
 * be set before the IOmcu answers.  An entry shown that the count drops
 * goes back to the overview.  It stays across a reset of the screen.
 *
 * @param count the ports reported, OUTPUTS_PORTS_UNKNOWN while not known
 * @param pins their pins
 */
void outputs_screen_set_prog_ports(uint8_t count, const uint8_t *pins);

/**
 * @brief The PROG PORT entries the list shows: 0 to LINK_PG_PORTS_MAX.
 *
 * @return the entries
 */
uint8_t outputs_screen_port_entries(void);

/**
 * @brief Port @p port's pin as the screen holds it, or OUTPUTS_NO_PIN.
 *
 * @param port the port, from 0
 * @return the pin
 */
uint8_t outputs_screen_port_pin(uint8_t port);

/**
 * @brief Select the PROG PORT entry of port @p port (0 for port 1), as a pick in
 * the list does: the overview's pins with the port's lit, none taking a
 * tick.  A port past outputs_screen_port_entries() is ignored.
 * outputs_screen_select() leaves it.
 *
 * @param port the port, from 0
 */
void outputs_screen_select_port(uint8_t port);

/**
 * @brief The PROG PORT entry shown, 0 for port 1, or -1 for a protocol.
 *
 * @return the entry, from 0 for port 1; -1 for a protocol
 */
int outputs_screen_port_shown(void);

/**
 * @brief The next entry to this screen opens on protocol @p proto instead
 *        of the overview; once, then entries open on the overview again.
 *
 * A protocol past the table opens the overview.  MOTOR & ESC's TARGET row
 * and the `OUTPUTS: NO PIN` entry of SERVO's PORT list call it before they
 * open the screen.
 *
 * @param proto the entry, an index into outbind_protos()
 */
void outputs_screen_open_on(uint8_t proto);
/**
 * @brief The next entry to this screen opens on the PROG PORT entry of
 *        port @p port, as outputs_screen_open_on() does on a protocol.
 *
 * A port the list does not show opens the overview.
 *
 * @param port the port, 0 for port 1
 */
void outputs_screen_open_on_port(uint8_t port);

/**
 * @brief The amber line of the PROG PORT entry shown, as the screen draws it
 * under the segments, or an empty string and false with none or no entry
 * shown.  In this order: the servo programmer holds the port; the last
 * ask for this port's PIN or FUNCTION waits, was refused or was lost
 * (port_view_ask_line()); the ports are not read yet; the bench is ARMED
 * or a test or sweep runs; the tester drives another port; the port's
 * function is not SERVO PWM; the IOmcu is older than 4.26; the tester
 * drives this port; PORT PWM without this port as the tester's target.
 * outputs_screen_reason() returns the same while an entry is shown.
 *
 * @param buf receives the line
 * @param cap its size, bytes
 * @return true when there is a line
 */
bool outputs_screen_port_reason(char *buf, size_t cap);

/**
 * @brief What watches port @p port's current, as its entry names it: an INA3221
 * channel ("INA3221 0x40 CH1", at most 23 characters), or NULL or "" for
 * none.  The sensor map sets it; until then every entry says no channel
 * watches it.
 *
 * @param port the port, from 0
 * @param label what watches it; NULL or "" for none
 */
void outputs_screen_set_port_watch(uint8_t port, const char *label);

/**
 * @brief The line under the protocol that says why no pin can be ticked, or why the
 * PWM pin last tapped cannot be (outputs_clash_reason()), until another pick
 * or tick, as the screen draws it in the language in force; an empty string
 * when there is none.  Returns whether there is one.
 *
 * @param buf receives the line
 * @param cap its size, bytes
 * @return true when there is a line
 */
bool outputs_screen_reason(char *buf, size_t cap);

/**
 * @brief The part of that line the protocol's rules give, for binding @p b: OFF
 * edits nothing, the protocol has all its pins, all 8 slots are in use, or
 * the protocol needs more channels than are free.  The board view draws the
 * same line from its own binding.  An empty string and false when a pin can
 * still be added.
 * @param b the binding
 * @param buf takes the line
 * @param cap bytes at @p buf
 * @return true when there is a line
 */
bool outputs_reason_of(const outbind_t *b, char *buf, size_t cap);

/**
 * @brief The line under a pin's name for a pin the IOmcu refuses the PWM
 *        generator (outbind_pwm_clash_ports() with the @p count programming
 *        port pins @p ports): "SLICE OF GPIO 13" beside a programming
 *        port's pin, "PWM CH OF GPIO 0" beside a pin bound as PWM.
 *
 * The board view names the holder with the same line.
 *
 * @param b      the binding
 * @param index  the pin's catalogue entry
 * @param ports  the programming ports' pins
 * @param count  entries at @p ports
 * @param buf    takes the line; an empty string for any other pin
 * @param cap    bytes at @p buf
 * @return true when the pin clashes
 */
bool outputs_clash_label(const outbind_t *b, uint8_t index,
                         const uint8_t *ports, uint8_t count, char *buf,
                         size_t cap);

/**
 * @brief The name a board that solders its pins gives @p gpio: "PWM01" to
 *        "PWM04" for a servo output, "PROGP01" to "PROGP04" for a
 *        programming port.
 *
 * @param board  The board's identity (outbind_roles()).
 * @param gpio   The GPIO.
 * @param buf    Takes the name; an empty string when there is none.
 * @param cap    Bytes at @p buf.
 * @return true when the board has roles and @p gpio is one of these.
 */
bool outputs_role_name(uint16_t board, uint8_t gpio, char *buf, size_t cap);

/**
 * @brief The line under the protocol for such a pin, catalogue entry
 *        @p index: "GPIO 28: SHARES PWM SLICE WITH PROG PORT GPIO 13",
 *        "GPIO 16: SAME PWM CHANNEL AS GPIO 0".
 *
 * Both screens pass the pin whose tap was refused last, and show it after
 * outputs_reason_of(): a protocol that can take no pin at all says that
 * first.  The cell names the holder before any tap.
 *
 * @param b      the binding
 * @param index  the pin's catalogue entry, or -1 for none
 * @param ports  the programming ports' pins
 * @param count  entries at @p ports
 * @param buf    takes the line; an empty string when the pin is not
 *               refused or @p index is no entry
 * @param cap    bytes at @p buf
 * @return true when the line names a refusal
 */
bool outputs_clash_reason(const outbind_t *b, int index,
                          const uint8_t *ports, uint8_t count, char *buf,
                          size_t cap);

/**
 * @brief What SENSORS and SUPPLY's PD MINI have on the IOmcu's pins: the sensor bus, the PD
 * mini's UART and the phase tap.  While the IOmcu answers and its page
 * has been read, a function holds the pins that page holds by its last
 * read (outputs_screen_set_iface_held()): a refused relocation keeps the
 * old pins, a refused part holds none.  Otherwise, as the settings stand,
 * a pin is held while the IOmcu would reserve it for that function: Sensor
 * SDA and the SCL after it while the INA228, the INA3221 or the AS5600 is
 * on (sense_page_pins()); PD mini TX and RX while the PD mini is on with
 * both set and apart, as the panel writes its page ON
 * (supply_page_pins()); Tap pin while the phase tap is on
 * (tone_page_pins()).  Sensor SDA at -1 holds nothing, nor does the PD
 * mini with either pin at -1, nor a tap pin the TONE page refuses (an ADC
 * pin: GP26 to GP29, GP40 to GP47).  Nor does a part the IOmcu refused:
 * a sensor bus whose pins row, or every enabled part's row, SETUP marks
 * (settings_screen_unheld()); a phase tap whose rows it marks; a PD mini
 * (outputs_screen_set_iface_held() says what the PD mini's page holds).
 * The pins follow the settings: a row stepped on SETUP frees the old pin
 * and holds the new, once the page holds it.
 *
 * Both views of OUTPUTS show such a pin taken and named, as a
 * programming port's pin is, and take no tick on it; a protocol that holds
 * it already keeps it, as against a port.
 */
typedef enum {
    OUTPUTS_IFACE_NONE = 0, /**< no function holds the pin */
    OUTPUTS_IFACE_SENSE,    /**< Sensor SDA and SCL: SENSOR BUS          */
    OUTPUTS_IFACE_PDMINI,   /**< PD mini TX and RX: PD MINI              */
    OUTPUTS_IFACE_TAP,      /**< Tap pin: PHASE TAP                      */
    OUTPUTS_IFACE_COUNT
} outputs_iface_t;

/**
 * @brief What the IOmcu's page for function @p which holds by its last read:
 * @p known false while that is not known (no link, no read yet), and
 * the function then holds its pins as the settings stand; else the pins
 * @p pin_a and @p pin_b, -1 for none (SDA and SCL, TX and RX, the tap
 * pin and -1).  A pin past GP63 holds nothing.  OUTPUTS_IFACE_NONE and
 * past the last are ignored.  Safe to call from another task than the
 * one that draws.
 *
 * @param which the function
 * @param known false while the pages are not known
 * @param pin_a its first pin; -1 for none
 * @param pin_b its second pin; -1 for none
 */
void outputs_screen_set_iface_held(outputs_iface_t which, bool known,
                                   int pin_a, int pin_b);

/**
 * @brief The pins function @p which holds now, bit n GPIO n; 0 for none or
 *  OUTPUTS_IFACE_NONE.
 *
 * @param which the function
 * @return the pins, bit n for GPIO n
 */
uint64_t outputs_iface_pins(outputs_iface_t which);

/**
 * @brief The function that holds GPIO @p gpio now, or OUTPUTS_IFACE_NONE.  Two
 *  set to one pin: the first in the order of outputs_iface_t.
 *
 * @param gpio the GPIO
 * @return the function; OUTPUTS_IFACE_NONE for none
 */
outputs_iface_t outputs_iface_at(uint8_t gpio);

/**
 * @brief The name a taken pin's cell and the IN USE table give a function.
 * @param which the function
 * @return its name in the language in force; "" for none
 */
const char *outputs_iface_name(outputs_iface_t which);

/**
 * @brief What holds a reserved pin, in the language showing: the text of its
 *        kind of holder (outbind_holder_t), or for a named signal and the CAN
 *        lines the pin's held_by as it is ("RX IN3", "CAN INT").
 * @param pin  the catalogue's pin
 * @return the text to show; "" for a pin nothing holds or names
 */
const char *outputs_holder_name(const outbind_pin_t *pin);

/**
 * @brief The name the lists, the face and LAYOUT give protocol @p proto of
 *        outbind_protos(): OFF, the overview's entry, in the language in
 *        force (AUS in German); every other its catalogue name, the same in
 *        every language.
 * @param proto the protocol's index
 * @return its name; "" past the table
 */
const char *outputs_proto_name(uint8_t proto);

/**
 * @brief What holds catalogue entry @p index of @p b, as a cell's line says
 *        it: the protocol's name, and for a COPY S.BUS pin the channel it
 *        copies, "COPY S.BUS CH3".
 * @param b     the binding
 * @param index the pin's catalogue entry
 * @param buf   takes the name; "" for a pin no protocol holds
 * @param cap   bytes at @p buf
 */
void outputs_held_name(const outbind_t *b, uint8_t index, char *buf,
                       size_t cap);

/**
 * @brief Draw @p text in lines of @p font no wider than @p box.
 *
 * The lines run from the box's top down by @p pitch, broken after the
 * last space that fits or inside a word where none does, left-aligned or
 * with @p center centered in the box.  A word of digits alone after the
 * break goes down with the word before it, so "PORT 1" stays together.
 * At most @p max_lines lines, the last taking the rest.  Both screens
 * draw the line under the protocol with it.
 *
 * @param c          The canvas; NULL only counts the lines.
 * @param box        The first line's box: its x, y and width.
 * @param pitch      From one line's top to the next, px.
 * @param text       The text; NULL draws nothing.
 * @param max_lines  The most lines drawn.
 * @param font       The face.
 * @param ink        The colour.
 * @param center     true centers each line in the box.
 * @return The lines the text takes.
 */
int outputs_wrap(gfx_canvas_t *c, gfx_rect_t box, int pitch, const char *text,
                 int max_lines, const gfx_font_t *font, gfx_color_t ink,
                 bool center);

/**
 * @brief Select protocol @p proto, as a pick in the list does: the set shown and
 * the group the next tick joins.  Writes nothing and calls nothing.  OFF
 * (0) is the overview: entering OUTPUTS from SETUP selects it,
 * and so does a change of board.  It stays selected across readings until
 * another protocol is selected.  An index past the table is ignored.  The
 * board view's list selects through this, so the two views show one
 * selection.
 * @param proto the protocol
 */
void outputs_screen_select(uint8_t proto);

#ifdef __cplusplus
}
#endif
