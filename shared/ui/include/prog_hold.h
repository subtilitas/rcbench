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

/** @brief The programmers, in the order the band names their ports. */
typedef enum {
    PROG_HOLD_KST = 0, /**< KST and Chaservo                            */
    PROG_HOLD_HITEC,   /**< Hitec, both series                          */
    PROG_HOLD_YGE,     /**< YGE ESCs                                    */
    PROG_HOLD_ESC,     /**< the ESC wire session (MOTOR & ESC > PROGRAM) */
    PROG_HOLD_NODE,    /**< any of them on a port of the servo node     */
    PROG_HOLD_COUNT,
} prog_hold_by_t;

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
