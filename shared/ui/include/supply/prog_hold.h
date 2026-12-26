/**
 * @file
 * @brief Which programmers hold a pin, one entry a programmer, and what the
 *        bench makes of it: the refusal of an ARM and the port the band's
 *        SAFE chip names.
 *
 * Both answers come from one table, so a programmer that keeps the bench
 * from arming is never missing on the band.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_PROG_HOLD_H
#define RCBENCH_PROG_HOLD_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a family programs. */
typedef enum {
    PROG_KIND_SERVO = 0, /**< a servo: SERVO > PROGRAM                   */
    PROG_KIND_ESC,       /**< an ESC: MOTOR & ESC > PROGRAM              */
} prog_kind_t;

/**
 * @brief The programmer families of the panel, one line each:
 *        X(name, NAME, panel, kind, wait).
 *
 * - name is the prefix of the family's functions and state;
 * - NAME ends its index, PROG_HOLD_KST, and starts its queue's length,
 *   KST_Q_LEN;
 * - panel is the prefix of its session page's functions;
 * - kind is a prog_kind_t;
 * - wait is the prog_link_wait_t the PROG page's writes read while it has a
 *   port (prog_link_hold_by()).
 *
 * The order is that of the passes and of the ports the band names.
 *
 * A new family, from the entry to the last hook:
 * 1. Its line below: X(agf, AGF, agf_panel, PROG_KIND_SERVO,
 *    PROG_LINK_WAIT_AGF).  From here on the panel does not build until
 *    steps 2 to 5 are done.
 * 2. Its link module (shared/bench): agf_link_init(), agf_link_came_up() and
 *    agf_link_lost() on a state named as s_kst_link is.
 * 3. Its model (shared/bench): agf_prog_cmd_t, AGF_Q_LEN, its queue
 *    and its gate named as s_kst_q and s_kst_gate are,
 *    agf_prog_gate_init(), and its feed `agf` in the snapshot.
 * 4. Its session page (shared/ui): agf_panel_gate(),
 *    agf_panel_holds_port() and agf_panel_idle().
 * 5. Its glue (firmware/panel/main, its own header as panel_kst.h is):
 *    agf_taken(), agf_taken_port(), agf_faults(), agf_commands(),
 *    agf_pass(), agf_publish(), agf_card_serve(), agf_card_busy() and
 *    agf_ui_service().  One with nothing to do says why in its body, as
 *    kst_pass() does, and stands in test/tools/test_prog_families.py.
 * 6. Its row in the PROGRAM list (prog_registry.h), and its line in the
 *    IOmcu's WIRE_FAMILIES() (wire_set.h).
 */
#define PROG_FAMILIES(X)                                                  \
    X(kst,   KST,   kst_panel,      PROG_KIND_SERVO, PROG_LINK_WAIT_KST)   \
    X(hitec, HITEC, hitec_panel,    PROG_KIND_SERVO, PROG_LINK_WAIT_HITEC) \
    X(esc,   ESC,   esc_wire_panel, PROG_KIND_ESC,   PROG_LINK_WAIT_ESC)   \
    X(yge,   YGE,   yge_panel,      PROG_KIND_ESC,   PROG_LINK_WAIT_ESC)

/** @brief One index of prog_hold_by_t; the arguments are PROG_FAMILIES()'s.
 *  @param name  the family's prefix
 *  @param NAME  the end of its index
 *  @param panel its page's prefix
 *  @param kind  its prog_kind_t
 *  @param wait  its prog_link_wait_t */
#define PROG_HOLD_INDEX(name, NAME, panel, kind, wait) PROG_HOLD_##NAME,

/** @brief The families' indices, one a line of the list, in the
 *         order the band names their ports. */
typedef enum {
    PROG_FAMILIES(PROG_HOLD_INDEX)
    PROG_HOLD_NODE,    /**< any of them on a port of the servo node     */
    PROG_HOLD_COUNT,
} prog_hold_by_t;

#undef PROG_HOLD_INDEX

/** @brief What one programmer holds. */
typedef struct {
    bool held; /**< it holds a pin, or an operation of it runs          */
    int  port; /**< its programming port, 0 to 3; -1 for a pin that is
                    none, or whose port is not known                    */
} prog_hold_t;

/**
 * @brief Whether a programmer holds a pin of the bench's own IOmcu.
 * @param h The table.
 * @return true while one but PROG_HOLD_NODE does.
 */
bool prog_hold_bench(const prog_hold_t h[PROG_HOLD_COUNT]);

/**
 * @brief Whether an ESC family holds a pin of the bench's own IOmcu.
 * @param h The table.
 * @return true while one of PROG_KIND_ESC does.
 */
bool prog_hold_esc(const prog_hold_t h[PROG_HOLD_COUNT]);

/**
 * @brief The held port for the band (ui_band_prog_port()).
 * @param h The table.
 * @return The first held port with a number, 0 to 3; PROG5V_HELD_SOME while
 *         a pin is held and none has a number; PROG5V_HELD_NONE while none
 *         is held.
 */
uint8_t prog_hold_band(const prog_hold_t h[PROG_HOLD_COUNT]);

/**
 * @brief The port that holds the programming ports' 5V, for the PROG 5V box.
 *        A port of the servo node holds none of it.
 * @param h    The table.
 * @param some A pin is held as the panel or the PROG_SUPPLY page has it.
 * @return As prog_hold_band() of the bench's own IOmcu; PROG5V_HELD_SOME in
 *         place of PROG5V_HELD_NONE while @p some.
 */
uint8_t prog_hold_supply(const prog_hold_t h[PROG_HOLD_COUNT], bool some);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_PROG_HOLD_H */
