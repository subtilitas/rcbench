/**
 * @file
 * @brief The rules over the programmer families.  See wire_set.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "wire_set.h"

#include <stddef.h>

#include "rx_port.h"
#include "yge_port.h"

/// @cond X_MACRO
#define KIND_OF(name, NAME, kind) [WIRE_##NAME] = (kind),
/// @endcond
/** @brief Each family's kind, from the list. */
static const wire_kind_t k_kind[WIRE_COUNT] = { WIRE_FAMILIES(KIND_OF) };
#undef KIND_OF

wire_kind_t wire_kind(wire_family_t family)
{
    return (unsigned)family < (unsigned)WIRE_COUNT ? k_kind[family]
                                                   : WIRE_SERVO;
}

/**
 * @brief Whether family @p i programs an ESC.
 * @param i the index
 * @return true for both ESC kinds
 */
static bool is_esc(unsigned i)
{
    return wire_kind((wire_family_t)i) != WIRE_SERVO;
}

/**
 * @brief Whether family @p i may be on an output slot.
 * @param i the index
 * @return true for WIRE_ESC_ANY
 */
static bool takes_slots(unsigned i)
{
    return wire_kind((wire_family_t)i) == WIRE_ESC_ANY;
}

uint8_t wire_quiet(const wire_facts_t f[WIRE_COUNT])
{
    uint8_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= f[i].quiet;
    }
    return m;
}

uint8_t wire_servo_quiet(const wire_facts_t f[WIRE_COUNT])
{
    uint8_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= is_esc(i) ? 0u : f[i].quiet;
    }
    return m;
}

uint8_t wire_port_quiet(const wire_facts_t f[WIRE_COUNT])
{
    uint8_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= takes_slots(i) ? 0u : f[i].quiet;
    }
    return m;
}

uint8_t wire_esc_port_quiet(const wire_facts_t f[WIRE_COUNT])
{
    uint8_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= is_esc(i) && !takes_slots(i) ? f[i].quiet : 0u;
    }
    return m;
}

uint8_t wire_pins(const wire_facts_t f[WIRE_COUNT])
{
    uint8_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= f[i].pins;
    }
    return m;
}

uint64_t wire_slot_pins(const wire_facts_t f[WIRE_COUNT])
{
    uint64_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= f[i].slot_pins;
    }
    return m;
}

uint64_t wire_target_pins(const wire_facts_t f[WIRE_COUNT])
{
    uint64_t m = 0u;

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        m |= f[i].target_pins;
    }
    return m;
}

bool wire_esc_held(const wire_facts_t f[WIRE_COUNT])
{
    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        if (f[i].held && is_esc(i)) {
            return true;
        }
    }
    return false;
}

bool wire_slot_held(const wire_facts_t f[WIRE_COUNT])
{
    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        if (f[i].held && takes_slots(i)) {
            return true;
        }
    }
    return false;
}

bool wire_held(const wire_facts_t f[WIRE_COUNT])
{
    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        if (f[i].held) {
            return true;
        }
    }
    return false;
}

bool wire_writing(const wire_facts_t f[WIRE_COUNT])
{
    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        if (f[i].writing) {
            return true;
        }
    }
    return false;
}

bool wire_session(const wire_facts_t f[WIRE_COUNT])
{
    /* A port reads quiet in every state of a session. */
    return (wire_quiet(f) | wire_pins(f)) != 0u || wire_slot_pins(f) != 0u;
}

uint8_t wire_open_ports(const wire_facts_t f[WIRE_COUNT])
{
    return wire_slot_held(f) ? 0xFFu : wire_port_quiet(f);
}

/**
 * @brief Whether a page that measures on a port keeps every session out.
 * @param bench the bench
 * @return true while the receiver's or the telemetry sensor's page holds one
 */
static bool port_read(const wire_bench_t *bench)
{
    return bench->rx || bench->bustel;
}

uint8_t wire_others(const wire_facts_t f[WIRE_COUNT], wire_family_t me,
                    const wire_bench_t *bench)
{
    uint8_t servo = 0u;     /* the other servo families' ports */
    uint8_t ports = 0u;     /* the other families' ports, slots among them */
    bool    esc = false;    /* another ESC family's session is open */

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        if (i == (unsigned)me) {
            continue;
        }
        ports |= f[i].quiet;
        servo |= is_esc(i) ? 0u : f[i].quiet;
        esc = esc || (f[i].held && is_esc(i));
    }
    switch (wire_kind(me)) {
    case WIRE_ESC_ANY:
        /* Any bit refuses every target (esc_port.c). */
        return (uint8_t)(ports | (bench->update ? 0x80u : 0u)
                         | (bench->attach ? 0x40u : 0u)
                         | (bench->bec ? 0x20u : 0u)
                         | (port_read(bench) ? 0x10u : 0u));
    case WIRE_ESC_PORT:
        return yge_port_others((uint8_t)(servo | (port_read(bench) ? 0xFFu : 0u)),
                               esc, bench->attach, bench->update,
                               bench->rail);
    case WIRE_SERVO:
    default:
        /* A session started in an update would shut its flash gate, and the
         * restart at its end would cut the session. */
        return (uint8_t)(servo
                         | (esc || port_read(bench) || bench->update
                                ? 0xFFu : 0u)
                         | bench->rail);
    }
}

/**
 * @brief What keeps a page that measures on a port out, but for the other
 *        such page.
 * @param f     the families' facts
 * @param bench the bench
 * @return rx_port_others()
 */
static uint8_t read_others(const wire_facts_t f[WIRE_COUNT],
                           const wire_bench_t *bench)
{
    bool on_port = false;   /* an ESC session of the WIRE_ESC_PORT kind */

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        on_port = on_port || (f[i].held && is_esc(i) && !takes_slots(i));
    }
    return rx_port_others(wire_servo_quiet(f), wire_slot_held(f), on_port,
                          bench->update, bench->rail);
}

uint8_t wire_rx_others(const wire_facts_t f[WIRE_COUNT],
                       const wire_bench_t *bench)
{
    return (uint8_t)(read_others(f, bench)
                     | (bench->bustel ? RX_PORT_OTHER_ALL : 0u));
}

uint8_t wire_bustel_others(const wire_facts_t f[WIRE_COUNT],
                           const wire_bench_t *bench)
{
    return (uint8_t)(read_others(f, bench)
                     | (bench->rx ? RX_PORT_OTHER_ALL : 0u));
}

wire_supply_t wire_supply(const wire_facts_t f[WIRE_COUNT], bool own)
{
    bool hold = false;      /* a servo session's, on its port's supply */
    bool writing = false;
    bool frame = false;
    bool esc_writing = false;
    const bool esc = wire_esc_held(f);

    for (unsigned i = 0u; i < (unsigned)WIRE_COUNT; ++i) {
        if (is_esc(i)) {
            esc_writing = esc_writing || f[i].writing;
        } else {
            hold = hold || f[i].held;
            writing = writing || f[i].writing;
        }
        frame = frame || f[i].frame_out;
    }
    const wire_supply_t s = {
        .hold = (!own && hold) || esc,
        .writing = (!own && writing) || esc_writing,
        .frame = !own && frame,
        .own_hold = (own && hold) || esc,
        .own_writing = own && writing,
        .own_frame = own && frame,
    };
    return s;
}
