/**
 * @file
 * @brief The questions the application asks of every programmer's port, each
 * over WIRE_FAMILIES() (wire_set.h), and each port's armed and step calls;
 * see iomcu.h for the other files.
 *
 * One copy each, called by the main loop and by the page handlers: the image
 * runs from SRAM, and a copy inlined at each caller takes 5.8kB more.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"

void ports_facts(wire_facts_t f[WIRE_COUNT])
{
/// @cond X_MACRO
#define PORT_FACTS(name, NAME, kind) \
    name##_port_facts(&s_##name, s_now_ms, &f[WIRE_##NAME]);
    WIRE_FAMILIES(PORT_FACTS)
#undef PORT_FACTS
/// @endcond
}

uint8_t ports_quiet(void)
{
    /* wire_quiet() without the other facts: the main loop asks this one
     * several times a pass. */
    uint8_t quiet = 0u;

/// @cond X_MACRO
#define PORT_QUIET(name, NAME, kind) quiet |= name##_port_quiet_mask(&s_##name);
    WIRE_FAMILIES(PORT_QUIET)
#undef PORT_QUIET
/// @endcond
    return quiet;
}

bool ports_slot_held(void)
{
    wire_facts_t f[WIRE_COUNT];

    ports_facts(f);
    return wire_slot_held(f);
}

uint8_t ports_wire(void)
{
    wire_facts_t f[WIRE_COUNT];

    ports_facts(f);
    return (uint8_t)(wire_pins(f) | rx_port_pin_mask(&s_rx_port)
                     | bustel_port_pin_mask(&s_bustel));
}

void ports_exclusive(void)
{
    wire_facts_t f[WIRE_COUNT];

    ports_facts(f);
    /* What the held output needs back: no write takes its PIO room.  A
     * programming port that KST, HITEC or YGE gives back needs none: a DShot
     * port is no session's (prog_port_wire_pin()), and its FUNC is not
     * written while a session runs. */
    prog_port_freeze(&s_prog, wire_slot_held(f));
    tone_page_freeze(&s_tone, wire_slot_held(f));
    supply_page_wire_freeze(&s_supply, wire_esc_held(f));

    const wire_bench_t bench = {
        /* The node's rail: CONNECT refused for a BEC found, and without the
         * port switches while another channel is active (iomcu_rsn.c). */
        .rail = rsn_prog_refused(),
        /* The receiver page holds a port: the 5V of the ports is common to
         * all of them, so every other wire page refuses every port.  It
         * holds neither the SUPPLY page nor ARM. */
        .rx = rx_port_hold(&s_rx_port),
        /* So does the telemetry sensor's page, on the same terms. */
        .bustel = bustel_port_hold(&s_bustel),
        .update = update_hw_holds_arm(),
        .attach = s_supply_attach && !s_pd_open,
        .bec = rsn_esc_refused(),
    };
/// @cond X_MACRO
#define PORT_OTHERS(name, NAME, kind) \
    name##_port_other(&s_##name, wire_others(f, WIRE_##NAME, &bench));
    WIRE_FAMILIES(PORT_OTHERS)
#undef PORT_OTHERS
/// @endcond
    rx_port_other(&s_rx_port, wire_rx_others(f, &bench));
    bustel_port_other(&s_bustel, wire_bustel_others(f, &bench));
}

void ports_armed(bool armed)
{
/// @cond X_MACRO
#define PORT_ARMED(name, NAME, kind) name##_port_bench_armed(&s_##name, armed);
    WIRE_FAMILIES(PORT_ARMED)
#undef PORT_ARMED
/// @endcond
}

void ports_step(bool safe, bool stop, bool update, uint32_t now)
{
/// @cond X_MACRO
#define PORT_STEP(name, NAME, kind) \
    name##_port_step(&s_##name, safe, \
                     stop || (update && (kind) != WIRE_SERVO), now);
    WIRE_FAMILIES(PORT_STEP)
#undef PORT_STEP
/// @endcond
}

wire_supply_t ports_supply(void)
{
    wire_facts_t f[WIRE_COUNT];

    ports_facts(f);
    return wire_supply(f, prog_supply_fitted(&s_psup));
}

void ports_tell_supply(void)
{
    const wire_supply_t s = ports_supply();

    supply_page_hold(&s_supply, s.hold);
    supply_page_port_writes(&s_supply, s.writing);
    /* Under an ESC session its ON is refused, on the rule of a port's hold. */
    prog_supply_hold(&s_psup, s.own_hold);
    prog_supply_port_writes(&s_psup, s.own_writing);
    /* The node's rail: a panel's OFF of the session's output waits for the
     * write as the PD mini's does. */
    rsn_prog_tell();
}
