/**
 * @file
 * @brief The programmer families of the IOmcu in one list, what each holds
 *        now, and every rule that follows from it: which ports are out of
 *        PWM, what a session refuses the others, what it holds of the
 *        supply, and whether an OFF waits for its write.
 *
 * WIRE_FAMILIES() is the list.  The IOmcu reads every family's facts into
 * one array (ports_facts(), firmware/iomcu/src/iomcu.h) and asks the rules
 * below; no caller names a family.
 *
 * A new family, from the entry to the last hook:
 * 1. Its line in WIRE_FAMILIES(): X(agf, AGF, WIRE_SERVO).  From here on the
 *    IOmcu's image does not build until steps 2 to 5 are done.
 * 2. Its port, agf_port.h beside kst_port.h, with the state type
 *    agf_port_t, included in firmware/iomcu/src/iomcu.h.
 * 3. The state itself, an agf_port_t named as s_kst is, declared in iomcu.h
 *    and defined in main.c.
 * 4. agf_port_facts(const agf_port_t *, uint32_t now_ms, wire_facts_t *),
 *    which answers through wire_facts(): the constructor takes one argument
 *    a fact, so none is left out.
 * 5. agf_port_bench_armed(agf_port_t *, bool), agf_port_other(agf_port_t *,
 *    uint8_t mask) and agf_port_step(agf_port_t *, bool safe, bool stop,
 *    uint32_t now_ms).
 * 6. Its page handlers in the page table of main.c: a write calls
 *    ports_exclusive() before the port's own, and after it
 *    ports_hold_follow(), ports_exclusive(), ports_tell_supply(),
 *    outputs_hw_ports_drive() and sense_page_ports(), as kst_write() does.
 * 7. For a WIRE_ESC_ANY family alone: its own esc_port_may_bind() in
 *    hw_apply_only() (firmware/iomcu/src/iomcu_pages.c), so the slot it
 *    holds stays unbound.  No list asks for this one.
 * 8. Its rows in test/host/test_wire_set.c and test_iomcu_ports.c.  The panel's list is
 *    PROG_FAMILIES() (prog_hold.h).
 *
 * Pure logic, no pin and no clock of its own.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_WIRE_SET_H
#define RCBENCH_WIRE_SET_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a family programs, which decides what its session holds. */
typedef enum {
    WIRE_SERVO = 0, /**< a servo on a programming port: the port alone, and
                         the supply its port runs from                     */
    WIRE_ESC_PORT,  /**< an ESC on a programming port: every other session
                         is kept out, and the PD mini is held on every
                         board                                             */
    WIRE_ESC_ANY,   /**< as WIRE_ESC_PORT, on an output slot as well: what
                         its output needs back is frozen while it is held  */
} wire_kind_t;

/**
 * @brief The families, one line each: X(name, NAME, kind).
 *
 * @p name is the prefix of the port's functions and of its state (s_kst),
 * @p NAME ends the family's index (WIRE_KST), @p kind is a wire_kind_t.
 * The ports are stepped in this order.
 */
#define WIRE_FAMILIES(X)               \
    X(kst,   KST,   WIRE_SERVO)        \
    X(hitec, HITEC, WIRE_SERVO)        \
    X(esc,   ESC,   WIRE_ESC_ANY)      \
    X(yge,   YGE,   WIRE_ESC_PORT)

/** @brief One index of wire_family_t.
 *  @param name the family's prefix
 *  @param NAME the end of its index
 *  @param kind its wire_kind_t */
#define WIRE_INDEX(name, NAME, kind) WIRE_##NAME,

/** @brief The families' indices: WIRE_KST, WIRE_HITEC, WIRE_ESC, WIRE_YGE. */
typedef enum {
    WIRE_FAMILIES(WIRE_INDEX)
    WIRE_COUNT, /**< how many there are */
} wire_family_t;

#undef WIRE_INDEX

/** @brief What one family holds now, as kst_port_facts() answers. */
typedef struct {
    uint64_t slot_pins;   /**< a pin its line driver holds, bit n for GPIO n,
                               for a family that takes output slots         */
    uint64_t target_pins; /**< the pin of its session while it is held, for
                               the same families                            */
    uint8_t  quiet;       /**< the programming ports out of PWM, bit n for
                               port n; ESC_PORT_QUIET_SLOT for a slot       */
    uint8_t  pins;        /**< the ports whose pin its line driver holds    */
    bool     held;        /**< a session is open, or its port on the way    */
    bool     writing;     /**< it writes to the device's memory             */
    bool     frame_out;   /**< a frame an OFF of the supply waits for       */
} wire_facts_t;

/**
 * @brief The facts of a family; one argument a fact, so a family that leaves
 *        one out does not compile.
 * @param quiet       see wire_facts_t
 * @param pins        see wire_facts_t
 * @param slot_pins   see wire_facts_t
 * @param target_pins see wire_facts_t
 * @param held        see wire_facts_t
 * @param writing     see wire_facts_t
 * @param frame_out   see wire_facts_t
 * @return the facts
 */
static inline wire_facts_t wire_facts(uint8_t quiet, uint8_t pins,
                                      uint64_t slot_pins,
                                      uint64_t target_pins, bool held,
                                      bool writing, bool frame_out)
{
    const wire_facts_t facts = {
        .slot_pins = slot_pins,
        .target_pins = target_pins,
        .quiet = quiet,
        .pins = pins,
        .held = held,
        .writing = writing,
        .frame_out = frame_out,
    };
    return facts;
}

/** @brief What keeps a session out beside the other families. */
typedef struct {
    uint8_t rail;   /**< ports whose CONNECT the board's rail refuses        */
    bool    rx;     /**< the receiver page holds a port: the ports' 5V is
                         common to all of them                               */
    bool    bustel; /**< the telemetry sensor's page holds a port: the same  */
    bool    update; /**< a firmware update holds the bench                   */
    bool    attach; /**< a PD mini wiring is saved and not attached          */
    bool    bec;    /**< the rail refuses a session on an output             */
} wire_bench_t;

/** @brief What the ports' sessions hold of the two supplies. */
typedef struct {
    bool hold;        /**< the SUPPLY page is held                          */
    bool writing;     /**< a write holds its OFF back                       */
    bool frame;       /**< a frame is out on the ports it feeds             */
    bool own_hold;    /**< PROG_SUPPLY is held                              */
    bool own_writing; /**< a write holds its OFF back                       */
    bool own_frame;   /**< a frame is out on the ports it feeds             */
} wire_supply_t;

/**
 * @brief The kind of a family, from WIRE_FAMILIES().
 * @param family WIRE_KST to WIRE_COUNT - 1
 * @return its kind; WIRE_SERVO outside the range
 */
wire_kind_t wire_kind(wire_family_t family);

/**
 * @brief The programming ports out of PWM: ARM is refused while any is.
 * @param f the families' facts
 * @return bit n for port n, and ESC_PORT_QUIET_SLOT for an output slot
 */
uint8_t wire_quiet(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The ports the servo families hold.
 * @param f the families' facts
 * @return bit n for port n
 */
uint8_t wire_servo_quiet(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The port of a session that is on a programming port by its kind:
 *        every family but WIRE_ESC_ANY, whose session is named by
 *        wire_target_pins().
 * @param f the families' facts
 * @return bit n for port n
 */
uint8_t wire_port_quiet(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The ports of the ESC families that are on programming ports.
 * @param f the families' facts
 * @return bit n for port n
 */
uint8_t wire_esc_port_quiet(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The programming ports whose pin a line driver holds.
 * @param f the families' facts
 * @return bit n for port n
 */
uint8_t wire_pins(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The pins the line drivers hold that no other output may have.
 * @param f the families' facts
 * @return bit n for GPIO n
 */
uint64_t wire_slot_pins(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The pin of an ESC session, in every state but free.
 * @param f the families' facts
 * @return bit n for GPIO n
 */
uint64_t wire_target_pins(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief Whether an ESC family's session is open.
 * @param f the families' facts
 * @return true while one is
 */
bool wire_esc_held(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief Whether a session that may be on an output slot is open: what its
 *        output needs back is not to be changed.
 * @param f the families' facts
 * @return true while one is
 */
bool wire_slot_held(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief Whether any family's session is open.
 * @param f the families' facts
 * @return true while one is
 */
bool wire_held(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief Whether any family writes to its device's memory: an OFF the panel
 *        asks waits for it.
 * @param f the families' facts
 * @return true while one does
 */
bool wire_writing(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief Whether a session is open or a line driver still has a pin: from
 *        its first command until its line is given back.
 * @param f the families' facts
 * @return true when a session is open or a line driver still has a pin
 */
bool wire_session(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The ports a session keeps from the next one: the ports held, and
 *        every port while a WIRE_ESC_ANY session is open.
 * @param f the families' facts
 * @return bit n for port n
 */
uint8_t wire_open_ports(const wire_facts_t f[WIRE_COUNT]);

/**
 * @brief The ports a family refuses, as kst_port_other() takes them.
 *
 * Two servo families exclude each other port by port.  An ESC session and
 * any other share the PD mini, so they exclude each other on every port.  The
 * receiver page, the telemetry sensor's page and a firmware update keep every
 * family out.
 * @param f     the families' facts
 * @param me    the family asked for
 * @param bench what else keeps a session out
 * @return bit n for port n; for an ESC family a bit from 4 up refuses every
 *         port
 */
uint8_t wire_others(const wire_facts_t f[WIRE_COUNT], wire_family_t me,
                    const wire_bench_t *bench);

/**
 * @brief The mask of the receiver page, as rx_port_other() takes it.
 * @param f     the families' facts
 * @param bench what else keeps it out; rx, attach and bec do not
 * @return rx_port_others(), and every port while bench->bustel
 */
uint8_t wire_rx_others(const wire_facts_t f[WIRE_COUNT],
                       const wire_bench_t *bench);

/**
 * @brief The mask of the telemetry sensor's page, as bustel_port_other()
 *        takes it: what keeps the receiver page out, and that page.
 * @param f     the families' facts
 * @param bench what else keeps it out; bustel, attach and bec do not
 * @return bit n for port n; a bit from 4 up refuses every port
 */
uint8_t wire_bustel_others(const wire_facts_t f[WIRE_COUNT],
                           const wire_bench_t *bench);

/**
 * @brief What the sessions hold of the SUPPLY page and of PROG_SUPPLY.
 *
 * A servo session's hold, write and frame are those of the supply its port
 * runs from.  An ESC session holds the PD mini on every board and
 * PROG_SUPPLY as well, and its write counts for the PD mini.
 * @param f   the families' facts
 * @param own the ports run from a supply of their own (PROG_SUPPLY)
 * @return what is held
 */
wire_supply_t wire_supply(const wire_facts_t f[WIRE_COUNT], bool own);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_WIRE_SET_H */
