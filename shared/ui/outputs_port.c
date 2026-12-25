/**
 * @file
 * @brief The OUTPUTS screen's PROG PORT entries: the IOmcu's programming
 *        ports as outputs.  See outputs_screen.h.
 *
 * One entry a port the IOmcu reports; outputs_port_entry.c draws the one
 * shown.  This file holds what the entries and the board view share: the
 * ports' pins, the pins SENSORS and SUPPLY's PD MINI hold, the entry the screen
 * opens on.
 *
 * The lines that name a PWM pin the IOmcu refuses beside a port's pin or a
 * bound PWM pin (outputs_clash_label(), outputs_clash_reason()) are here
 * too, for both views of OUTPUTS, and the role names of a board
 * that solders its pins (outputs_role_name()).
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_screen.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "link_pages.h"
#include "settings.h"
#include "settings_screen.h"
#include "sensors_rows.h"
#include "settings_sensors.h"
#include "ui_board.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#include "outputs_screen_int.h"
#include "port_view.h"

/** @brief What the next entry opens on: the overview, a protocol, or a port. */
enum {
    OPEN_OVERVIEW = 0,  /**< OFF selected, every pin shown */
    OPEN_PROTO,         /**< a protocol, its index in open_value */
    OPEN_PORT           /**< a PROG PORT entry, from 0 in open_value */
};

/** @brief What the entries and the board view share, one instance per image. */
typedef struct {
    /** @brief The GPIO the IOmcu's programming port 1 is bound to, or none */
    uint8_t    prog_gpio;
    /** @brief The ports the IOmcu reports, OUTPUTS_PORTS_UNKNOWN while not
     *         known */
    uint8_t    port_count;
    /** @brief The pins of ports 2 to 4 (port 1's is prog_gpio) */
    uint8_t    port_pin[LINK_PG_PORTS_MAX];
    /**
     * @brief Set by the control task (panel_poll.c), read by the task that
     *        draws: 0 while what the page holds is not known, else bit 0 set
     *        and each pin + 1 in bits 8 to 15 and 16 to 23, 0 for none
     */
    atomic_int held[OUTPUTS_IFACE_COUNT];
    uint8_t    open_kind;   /**< what the next entry opens on: OPEN_* */
    uint8_t    open_value;  /**< the protocol or the port it opens on */
} ports_state_t;

/** @brief The shared state's one instance. */
static ports_state_t op = {
    .prog_gpio  = OUTPUTS_NO_PIN,
    .port_count = OUTPUTS_PORTS_UNKNOWN,
    .port_pin   = { OUTPUTS_NO_PIN, OUTPUTS_NO_PIN, OUTPUTS_NO_PIN,
                    OUTPUTS_NO_PIN },
    .open_kind  = OPEN_OVERVIEW,
};
_Static_assert(LINK_PG_PORTS_MAX == 4u, "op.port_pin's initialiser");

/** @brief Marks the entries' picture changed. */
static void touched(void)
{
    outputs_port_touched();
}

void outputs_screen_set_prog_pin(uint8_t gpio)
{
    if (gpio != op.prog_gpio) {
        op.prog_gpio = gpio;
        touched();
    }
}

uint8_t outputs_screen_port_entries(void)
{
    if (op.port_count == OUTPUTS_PORTS_UNKNOWN) {
        return 1u;
    }
    return (op.port_count > LINK_PG_PORTS_MAX) ? (uint8_t)LINK_PG_PORTS_MAX
                                              : op.port_count;
}

uint8_t outputs_screen_port_pin(uint8_t port)
{
    if (port >= outputs_screen_port_entries()) {
        return OUTPUTS_NO_PIN;
    }
    return (port == 0u) ? op.prog_gpio : op.port_pin[port];
}

void outputs_screen_set_prog_ports(uint8_t count, const uint8_t *pins)
{
    const bool known = count != OUTPUTS_PORTS_UNKNOWN;
    bool moved = count != op.port_count;
    op.port_count = count;
    for (uint8_t n = 1; n < LINK_PG_PORTS_MAX; ++n) {
        const uint8_t pin = (known && pins != NULL && n < count)
                                ? pins[n] : OUTPUTS_NO_PIN;
        moved = moved || pin != op.port_pin[n];
        op.port_pin[n] = pin;
    }
    /* Port 1's pin while the count is not known: the PIN register's, as
     * outputs_screen_set_prog_pin() was given it. */
    if (known) {
        outputs_screen_set_prog_pin((pins != NULL && count > 0u)
                                        ? pins[0] : OUTPUTS_NO_PIN);
    } else if (pins != NULL) {
        outputs_screen_set_prog_pin(pins[0]);
    }
    /* A port the IOmcu no longer reports is no entry to stay on. */
    if (outputs_screen_port_shown() >= (int)outputs_screen_port_entries()) {
        outputs_screen_select(0u);
        moved = true;
    }
    if (moved) {
        touched();
    }
}

/* ---------------------------------------- SENSORS and SUPPLY's PD MINI */

/**
 * @brief Pin @p v + 1 in a byte, 0 for none and anything past the mask.
 * @param v the GPIO, -1 for none
 * @return 1 to 64, 0 for none
 */
static int held_byte(int v)
{
    return (v >= 0 && v < 64) ? v + 1 : 0;
}

void outputs_screen_set_iface_held(outputs_iface_t which, bool known,
                                   int pin_a, int pin_b)
{
    if (which <= OUTPUTS_IFACE_NONE || which >= OUTPUTS_IFACE_COUNT) {
        return;
    }
    atomic_store(&op.held[which],
                 known ? (1 | (held_byte(pin_a) << 8)
                          | (held_byte(pin_b) << 16))
                       : 0);
}

/**
 * @brief Whether part @p en of the sensor bus is on and the IOmcu has not
 * refused it.
 * @param en the part's enable setting
 * @return true when it is
 */
static bool sense_part(setting_id_t en)
{
    return settings_get_bool(en) && !settings_screen_unheld(en);
}

/**
 * @brief Whether an INA3221 part is fitted on SETUP > SENSORS and its rows are
 * not marked: a part the page refused, dark or on the INA228's address
 * holds no bus (sensors_rows.h).
 * @return true when one is
 */
static bool sensors_on(void)
{
    const uint8_t parts = settings_sensors_fitted();
    for (int a = 0; a < SET_INA_PARTS; ++a) {
        if ((parts & (1u << a)) != 0u
            && !sensors_rows_unheld(SET_INA_W(3 * a))) {
            return true;
        }
    }
    return false;
}

/**
 * @brief GPIO @p v as a mask bit, or 0 for -1 and anything past the mask.
 * @param v the GPIO, -1 for none
 * @return the bit
 */
static uint64_t pin_bit(int v)
{
    return (v >= 0 && v < 64) ? ((uint64_t)1u << (unsigned)v) : 0u;
}

uint64_t outputs_iface_pins(outputs_iface_t which)
{
    if (which > OUTPUTS_IFACE_NONE && which < OUTPUTS_IFACE_COUNT) {
        const int held = atomic_load(&op.held[which]);
        if (held != 0) {
            return pin_bit(((held >> 8) & 0xff) - 1)
                   | pin_bit(((held >> 16) & 0xff) - 1);
        }
    }
    /* Not read yet: as the settings stand. */
    switch (which) {
    case OUTPUTS_IFACE_SENSE: {
        /* A bus the IOmcu refused, its pins row or every part on marked
         * on SETUP, holds no pin there: the page enables no part. */
        const bool on = sense_part(SET_INA228_EN)
                        || sensors_on()
                        || sense_part(SET_ENC_EN);
        const int sda = settings_get_int(SET_SENSE_SDA);
        if (!on || sda < 0 || settings_screen_unheld(SET_SENSE_SDA)) {
            return 0u;
        }
        return pin_bit(sda) | pin_bit(settings_get_int(SET_SENSE_SCL));
    }
    case OUTPUTS_IFACE_PDMINI: {
        /* The page is written ON only with both pins set and apart
         * (supply_link.c); otherwise it holds neither. */
        const int tx = settings_get_int(SET_PDMINI_TX);
        const int rx = settings_get_int(SET_PDMINI_RX);
        if (!settings_get_bool(SET_PDMINI_EN) || tx < 0 || rx < 0
            || tx == rx) {
            return 0u;
        }
        return pin_bit(tx) | pin_bit(rx);
    }
    case OUTPUTS_IFACE_TAP: {
        /* The TONE page refuses an ADC pin -- GP26 to GP29 of the
         * RP2350A, GP40 to GP47 of the RP2354B (tone_page.c) -- and a tap
         * the IOmcu refused for any reason, its rows marked on SETUP, holds
         * no pin there. */
        const int pin = settings_get_int(SET_TONE_PIN);
        const bool adc = (pin >= 26 && pin <= 29) || (pin >= 40 && pin <= 47);
        if (!settings_get_bool(SET_TONE_EN) || adc
            || settings_screen_unheld(SET_TONE_PIN)) {
            return 0u;
        }
        return pin_bit(pin);
    }
    case OUTPUTS_IFACE_NONE:
    case OUTPUTS_IFACE_COUNT:
    default:
        return 0u;
    }
}

outputs_iface_t outputs_iface_at(uint8_t gpio)
{
    const uint64_t bit = pin_bit(gpio);
    if (bit == 0u) {
        return OUTPUTS_IFACE_NONE;
    }
    for (int f = OUTPUTS_IFACE_SENSE; f < OUTPUTS_IFACE_COUNT; ++f) {
        if ((outputs_iface_pins((outputs_iface_t)f) & bit) != 0u) {
            return (outputs_iface_t)f;
        }
    }
    return OUTPUTS_IFACE_NONE;
}

const char *outputs_iface_name(outputs_iface_t which)
{
    switch (which) {
    case OUTPUTS_IFACE_SENSE:  return TR(OUT_IFACE_SENSE);
    case OUTPUTS_IFACE_PDMINI: return TR(OUT_IFACE_PDMINI);
    case OUTPUTS_IFACE_TAP:    return TR(OUT_IFACE_TAP);
    case OUTPUTS_IFACE_NONE:
    case OUTPUTS_IFACE_COUNT:
    default:                   return "";
    }
}

const char *outputs_holder_name(const outbind_pin_t *pin)
{
    switch ((outbind_holder_t)pin->holder) {
    case OUTBIND_HOLD_HEARTBEAT: return TR(OUT_HELD_HEARTBEAT);
    case OUTBIND_HOLD_FLASH:     return TR(OUT_HELD_FLASH);
    case OUTBIND_HOLD_DEBUG:     return TR(OUT_HELD_DEBUG);
    case OUTBIND_HOLD_SENSOR:    return TR(OUT_HELD_SENSOR);
    case OUTBIND_HOLD_IN_USE:    return TR(OUT_HELD_IN_USE);
    case OUTBIND_HOLD_NONE:
    case OUTBIND_HOLD_NAMED:
    case OUTBIND_HOLD_CAN:
        break;
    }
    return (pin->held_by != NULL) ? pin->held_by : "";
}

const char *outputs_proto_name(uint8_t proto)
{
    if (proto >= OUTBIND_PROTOS) {
        return "";
    }
    return (proto == 0u) ? TR(OFF) : outbind_protos()[proto].name;
}

void outputs_held_name(const outbind_t *b, uint8_t index, char *buf,
                       size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return;
    }
    buf[0] = '\0';
    if (b == NULL) {
        return;
    }
    const uint8_t held = outbind_group_of(b, index);
    if (held == OUTBIND_PROTO_COPY) {
        snprintf(buf, cap, TR(OUT_COPY_CELL), (unsigned)outbind_copy_ch(b, index));
    } else if (held != 0u) {
        snprintf(buf, cap, "%s", outputs_proto_name(held));
    }
}

void outputs_iface_read(uint64_t pins[OUTPUTS_IFACE_COUNT])
{
    pins[OUTPUTS_IFACE_NONE] = 0u;
    for (int f = OUTPUTS_IFACE_SENSE; f < OUTPUTS_IFACE_COUNT; ++f) {
        pins[f] = outputs_iface_pins((outputs_iface_t)f);
    }
}

bool outputs_port_holds(uint8_t gpio)
{
    for (uint8_t n = 0; n < outputs_screen_port_entries(); ++n) {
        const uint8_t pin = outputs_screen_port_pin(n);
        if (pin != OUTPUTS_NO_PIN && pin == gpio) {
            return true;
        }
    }
    return false;
}

/* --------------------------------------------------- the entry opened on */

void outputs_screen_open_on(uint8_t proto)
{
    op.open_kind  = OPEN_PROTO;
    op.open_value = proto;
}

void outputs_screen_open_on_port(uint8_t port)
{
    op.open_kind  = OPEN_PORT;
    op.open_value = port;
}

void outputs_port_forget_open(void)
{
    op.open_kind = OPEN_OVERVIEW;
}

void outputs_port_open(void)
{
    const uint8_t kind = op.open_kind, value = op.open_value;
    op.open_kind = OPEN_OVERVIEW;
    if (kind == OPEN_PORT && value < outputs_screen_port_entries()) {
        outputs_screen_select_port(value);
    } else if (kind == OPEN_PROTO && value < OUTBIND_PROTOS) {
        outputs_screen_select(value);
    } else {
        outputs_screen_select(0u);
    }
}

/* -------------------------------------------------------- the clashes */

const uint8_t *outputs_pwm_pins(const uint8_t *pins)
{
    static uint8_t pwm[LINK_PG_PORTS_MAX];
    /* On a board with soldered pins the binding of the servo outputs comes
     * first: a SERVO PWM port on its slice goes back to NONE (the IOmcu's
     * prog_port_yield()), so no port holds a slice against it. */
    const bool yields = ui_board_roles() != NULL;
    for (uint8_t n = 0; n < LINK_PG_PORTS_MAX; ++n) {
        /* A function not known counts as SERVO PWM: the stricter rule.
         * NONE and DShot pins are under no PWM rule. */
        pwm[n] = (pins != NULL && !yields && port_view_pwm(n))
                     ? pins[n]
                     : OUTBIND_NO_GPIO;
    }
    return pwm;
}

const uint8_t *outputs_port_pins(void)
{
    uint8_t pins[LINK_PG_PORTS_MAX];
    for (uint8_t n = 0; n < LINK_PG_PORTS_MAX; ++n) {
        pins[n] = outputs_screen_port_pin(n);
    }
    return outputs_pwm_pins(pins);
}

bool outputs_role_name(uint16_t board, uint8_t gpio, char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    const outbind_roles_t *r = outbind_roles(board);
    if (r == NULL) {
        return false;
    }
    for (unsigned i = 0; i < OUTBIND_FIXED_OUTS; ++i) {
        if (r->out[i] == gpio) {
            snprintf(buf, cap, "PWM%02u", i + 1u);
            return true;
        }
    }
    for (unsigned i = 0; i < OUTBIND_FIXED_PROGS; ++i) {
        if (r->prog[i] == gpio) {
            snprintf(buf, cap, "PROGP%02u", i + 1u);
            return true;
        }
    }
    return false;
}

bool outputs_clash_label(const outbind_t *b, uint8_t index,
                         const uint8_t *ports, uint8_t count, char *buf,
                         size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    uint8_t with;
    switch (outbind_pwm_clash_ports(b, index, ports, count, &with)) {
    case OUTBIND_CLASH_PROG_SLICE:
        snprintf(buf, cap, TR(OUT_SLICE_OF), (unsigned)with);
        return true;
    case OUTBIND_CLASH_COMPARE:
        snprintf(buf, cap, TR(OUT_COMPARE_OF), (unsigned)with);
        return true;
    case OUTBIND_CLASH_OUT_SLICE: {
        char role[8];
        (void)outputs_role_name(b->board, with, role, sizeof(role));
        snprintf(buf, cap, TR(OUT_SLICE_OF_OUT), role);
        return true;
    }
    case OUTBIND_CLASH_NONE:
    default:
        return false;
    }
}

bool outputs_clash_reason(const outbind_t *b, int index,
                          const uint8_t *ports, uint8_t count, char *buf,
                          size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (b == NULL) {
        return false;
    }
    if (index < 0 || index >= (int)outbind_pin_count(b->board)) {
        return false;
    }
    uint8_t with;
    const outbind_clash_t why = outbind_pwm_clash_ports(b, (uint8_t)index,
                                                        ports, count, &with);
    if (why == OUTBIND_CLASH_NONE) {
        return false;
    }
    const uint8_t gpio = outbind_pins(b->board)[index].gpio;
    if (why == OUTBIND_CLASH_OUT_SLICE) {
        /* A soldered board: both outputs by their names and pins. */
        char a[8], o[8];
        (void)outputs_role_name(b->board, gpio, a, sizeof(a));
        (void)outputs_role_name(b->board, with, o, sizeof(o));
        snprintf(buf, cap, TR(OUT_OUT_SLICE_WHY), a, (unsigned)gpio, o,
                 (unsigned)with);
        return true;
    }
    snprintf(buf, cap,
             (why == OUTBIND_CLASH_PROG_SLICE) ? TR(OUT_SLICE_WHY)
                                               : TR(OUT_COMPARE_WHY),
             (unsigned)gpio, (unsigned)with);
    return true;
}
