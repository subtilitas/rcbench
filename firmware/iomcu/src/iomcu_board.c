/**
 * @file
 * @brief The BOARD page: the rbmod carrier's version, V1 or V2; see iomcu.h
 *        for the other files.
 *
 * The version decides which GPIO each programming port is on
 * (outbind_rbmod_rev_set()).  The rules are shared/outputs/board_rev.c; this
 * file puts a change on the pins and into flash.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"
#include "link_pages_supply.h"

#if defined(IOMCU_BOARD_RBMOD) && IOMCU_BOARD_RBMOD

#include "board_rev.h"
#include "out_bind.h"
#include "sense_map.h"

/**
 * @brief Whether the version may not change now: the bank is ARMED or asked
 *        to arm, a programmer, the receiver line or a telemetry sensor holds
 *        a port, a supply is asked on, or an update runs.
 * @return true while one of them stands
 */
static bool busy(void)
{
    return bank_armed(&s_state) || ports_quiet() != 0u
           || rx_port_hold(&s_rx_port) || bustel_port_hold(&s_bustel)
           || s_supply.regs[LINK_SP_OUTPUT] != 0u || s_psup.output
           || s_psup.drive || update_hw_holds_arm();
}

void board_rev_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    (void)off;
    if (n != 0u) {
        out[0] = outbind_rbmod_rev();   /* the page's one register */
    }
}

/*
 * The pins move through prog_write(), which binds the ports and undoes a
 * write the silicon refuses: the version then goes back too.  Every port is
 * off first, so no pulse meets a pin of the other version.
 */
uint8_t board_rev_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    const uint8_t from = outbind_rbmod_rev();
    const uint8_t nack = board_rev_judge(off, n, in, from, busy());
    if (nack != 0u || n == 0u) {
        return nack;
    }
    if (in[0] == from) {
        if (out_store_failed()) {
            save_outputs(&s_state);     /* written again: saved again */
        }
        return 0u;
    }
    const uint8_t to = (uint8_t)in[0];
    static const uint16_t k_off[2] = { 0u, 0u };   /* PWM and TARGET */
    const uint8_t quiet = prog_write(ctx, (uint8_t)LINK_PG_PWM, 2u, k_off);
    if (quiet != 0u) {
        return quiet;
    }
    uint16_t was[LINK_PG_REGS];
    uint16_t next[BOARD_REV_PROG_REGS];
    prog_read(ctx, 0u, (uint8_t)LINK_PG_REGS, was);
    board_rev_prog(was, from, to, next);
    outbind_rbmod_rev_set(to);
    const uint8_t moved = prog_write(ctx, (uint8_t)LINK_PG_PORT0,
                                     (uint8_t)BOARD_REV_PROG_REGS, next);
    if (moved != 0u) {
        outbind_rbmod_rev_set(from);
        return moved;
    }
    uint16_t map[LINK_SM_KEPT];
    sense_map_rd(ctx, 0u, (uint8_t)LINK_SM_KEPT, map);
    if (board_rev_watches(map, from, to)) {
        /* Values the page holds already, on other ports: none is new to its
         * checks. */
        (void)sense_map_wr(ctx, 0u, (uint8_t)LINK_SM_KEPT, map);
    }
    save_outputs(&s_state);
    return 0u;
}

#endif /* IOMCU_BOARD_RBMOD */
