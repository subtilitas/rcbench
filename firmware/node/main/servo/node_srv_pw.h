/**
 * @file
 * @brief The screen's switch of the servo rail and the ports, as a
 *        sequence of POWER and SUPPLY writes over an exchange interface.
 *        Pure C, under the host suite (test_node_srv_pw); the `srv` task
 *        (node_srv_link.c) runs it with its link.
 *
 * An ON comes from a completed 2s hold (node_srv_post_power()) and goes
 * out only while the gate (node_srv_pol_power_on()) is open; a STOP, a
 * loss or the all-off writes owed drop it (nsp_drop()).  ON writes are sent
 * once, never repeated (nsp_ops_t's write with on = true).
 *
 * | ON | Writes |
 * | --- | --- |
 * | RAIL, board 4 | RAIL 1 |
 * | RAIL, board 3 | 1: SUPPLY read; OUTPUT 1 with the page's SET_MV and SET_MA, refused when the page is off or a set point is 0, skipped when the PD mini is on already; 2: wait until SUPPLY reads ON within -300mV and +150mV of SET_MV on 2 samples 100ms apart, NSP_WAIT_MS at most; 3: RAIL 1 |
 * | a port, IOmcu 4.45 or later | PORT_SET with the port's bit |
 * | a port, older IOmcu | PORT_WANT read, then PORT_WANT with the port's bit added |
 *
 * A step that fails after the node switched the PD mini on (a refusal, no
 * answer, the gate closed, the wait run out, an OFF) owes SUPPLY OUTPUT 0;
 * a RAIL 1 that goes unanswered owes RAIL 0 as well.
 *
 * An OFF acts at once: RAIL 0; the ports' bits by PORT_CLR (4.45 or later)
 * or by PORT_WANT read and written without them (nothing written while
 * the read goes unanswered); then SUPPLY OUTPUT 0 when the node switched
 * the PD mini on (sup_mine).  A PD mini the panel switched on stays on for
 * the screen's RAIL OFF; the all-off writes of a STOP or a loss switch it
 * off whatever switched it on.  Each OFF write is repeated until answered
 * and gives way to the all-off writes and CONTROL (nsp_ops_t's yield),
 * which write RAIL 0, PORT_WANT 0 and SUPPLY OUTPUT 0 themselves
 * (nsp_all_off_done()).
 *
 * Only an ACK ends an OFF.  A refused port OFF goes the safe way at once:
 * PORT_WANT 0, every port off (NODE_SRV_PWR_PORTS_OFF).  A refused
 * PORT_WANT 0, RAIL 0 or SUPPLY OUTPUT 0 has no safer write after it: the
 * all-off writes become owed (node_srv_pol_off_refused(),
 * NODE_SRV_PWR_ALL_OFF), and they take a refusal as an answer.
 *
 * Every write follows the IDENTITY it was chosen by: after a loss
 * (nsp_forget()) and after a BAD_RANGE to PORT_SET or PORT_CLR (an IOmcu
 * restarted into an image older than 4.45) nothing is written until
 * nsp_board() takes the next IDENTITY.  The BAD_RANGE also ends the use of
 * PORT_SET and PORT_CLR at once; a port OFF it refused goes on as PORT_WANT
 * 0, which every IOmcu takes.  The BAD_RANGE counts as a loss for the
 * switch: a RAIL ON under way is dropped, and the PD mini the node switched
 * on is owed off and stays the node's until that OFF is acknowledged.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_policy.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The longest wait for the PD mini to reach its voltage, ms. */
#define NSP_WAIT_MS 2500u
#define NSP_UNDER_MV 300u /**< the band around SET_MV the PD mini reads in: below it, mV */
#define NSP_OVER_MV  150u /**< the band's part above SET_MV, mV */
/** @brief The time between the first and the last sample in band, ms. */
#define NSP_SETTLE_MS 100u

/**
 * @brief The exchanges the sequence uses; each returns whether answered.
 *        The sequence names each exchange's kind for node_srv_pol_keep():
 *        NODE_SRV_X_POWER for an ON's reads and writes, NODE_SRV_X_PW_OFF
 *        for an OFF's writes, NODE_SRV_X_PW_READ for its other reads.
 */
typedef struct {
    void *ctx; /**< for the functions */
    /**
     * @brief Write registers as @p kind; @p once: sent once, the link's
     *        retry cancelled (every ON, and every PORT_WANT write, whose
     *        value is only right at the moment it was read).
     * @return true when answered; *nack 0 for an ACK, else LINK_NACK_*.
     */
    bool (*write)(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                  const uint16_t *regs, node_srv_x_t kind, bool once, uint8_t *nack);
    /** @brief Read registers 0 to n - 1 of a page as @p kind; true with DATA. */
    bool (*read)(void *ctx, uint8_t page, uint8_t n, uint16_t *out, node_srv_x_t kind);
    /** @brief The ON gate now: node_srv_pol_power_on(). */
    node_srv_pw_why_t (*gate)(void *ctx);
    /** @brief Whether the all-off writes or CONTROL are owed now. */
    bool (*yield)(void *ctx);
} nsp_ops_t;

/** @brief The PD mini's wait (board 3's RAIL ON, step 2). */
typedef struct {
    uint32_t t0;        /**< the wait's start */
    uint32_t band_t0;   /**< the first sample of the run in band */
    uint16_t want_mv;   /**< SET_MV */
    uint16_t samp_seen; /**< SUPPLY SAMPLES last taken */
    uint8_t  n_in;      /**< samples in band in a row */
} nsp_wait_t;

/** @brief What a step of the wait gives. */
typedef enum {
    NSP_W_WAIT = 0, /**< not yet */
    NSP_W_READY,    /**< ON, in band on 2 samples NSP_SETTLE_MS apart */
    NSP_W_TIMEOUT,  /**< NSP_WAIT_MS run out */
    NSP_W_OFF,      /**< OUTPUT reads 0: the PD mini switched off */
} nsp_wres_t;

/** @brief How the PD mini stands for a RAIL ON. */
typedef enum {
    NSP_SUP_SET = 0, /**< off, enabled, set points stored: switch it on */
    NSP_SUP_ON,      /**< already on: wait for it, do not own it */
    NSP_SUP_UNSET,   /**< SET_MV or SET_MA 0 */
    NSP_SUP_NONE,    /**< the page not enabled or the module silent */
} nsp_sup_t;

/** @brief How the last ON ended, for the screen. */
typedef struct {
    uint8_t  seq;    /**< counts the ends */
    uint8_t  result; /**< node_srv_pwr_t */
    uint8_t  why;    /**< node_srv_pw_why_t for NODE_SRV_PWR_REFUSED */
    uint8_t  nack;   /**< LINK_NACK_* for NODE_SRV_PWR_NACK */
    uint16_t what;   /**< the target, NODE_SRV_PW_SUPPLY added for the PD mini's step */
} nsp_end_t;

/** @brief The sequence's state. */
typedef struct {
    uint16_t   board;     /**< IDENTITY's board */
    uint8_t    pw_count;  /**< POWER's registers on this board */
    bool       known;     /**< board and minor from the IDENTITY in force: writes allowed */
    bool       sup_seen;  /**< SUPPLY read since the last forget: the wait may judge it */
    bool       port_bits; /**< the IOmcu takes PORT_SET and PORT_CLR (4.45) */
    uint16_t   off_what;  /**< OFFs owed: NODE_SRV_PW_RAIL, NODE_SRV_PW_SUPPLY, port bits */
    uint16_t   on_what;   /**< the ON waiting to go out; 0 none */
    bool       waiting;   /**< board 3's RAIL ON waits for the PD mini */
    bool       sup_mine;  /**< the node switched the PD mini on */
    bool       zero_owed; /**< a port's OFF refused: PORT_WANT 0 owed in its place */
    bool       all_off;   /**< an OFF refused with no safer write after it: the all-off writes owed */
    bool       all_off_post; /**< all_off not yet given to the policy (nsp_pump()) */
    nsp_wait_t w;         /**< the wait */
    nsp_end_t  end;       /**< the last ON's end */
} nsp_t;

/**
 * @brief Nothing owed, nothing waiting.
 * @param s The state.
 */
void nsp_init(nsp_t *s);

/**
 * @brief The board and its POWER register count, at each IDENTITY taken.
 * @param s The state.  @param board 3 or 4.  @param pw_count 6 or 13.
 * @param minor IDENTITY's protocol minor: from LINK_MINOR_PORT_BITS a port
 *              is switched with PORT_SET and PORT_CLR, before it by a read
 *              of PORT_WANT and a write of it.
 */
void nsp_board(nsp_t *s, uint16_t board, uint8_t pw_count, uint16_t minor);

/**
 * @brief The IOmcu lost: board and minor are unknown until the next
 *        IDENTITY (nsp_board()); nothing is written meanwhile, and SUPPLY
 *        counts as unread (nsp_supply_taken()).
 * @param s The state.
 */
void nsp_forget(nsp_t *s);

/**
 * @brief SUPPLY read from the IOmcu into the copy the wait judges.  Until
 *        then after a forget, the wait decides nothing but its time-out.
 * @param s The state.
 */
void nsp_supply_taken(nsp_t *s);

/**
 * @brief An OFF on the press: owed; an ON of the same target waiting or
 *        waiting for the PD mini is dropped.  A RAIL OFF adds the PD mini
 *        when the node switched it on.
 * @param s The state.  @param what NODE_SRV_PW_RAIL or port bits.
 */
void nsp_post_off(nsp_t *s, uint16_t what);

/**
 * @brief An ON after its hold, judged by the gate as it comes.
 * @param s The state.  @param what NODE_SRV_PW_RAIL or one port's bit.
 * @param why The gate now.
 */
void nsp_post_on(nsp_t *s, uint16_t what, node_srv_pw_why_t why);

/**
 * @brief Drop an ON waiting or waiting for the PD mini, as refused for
 *        @p why; the PD mini, when the node switched it on, is owed off.
 *        Called at every pump while the gate is closed.
 * @param s The state.  @param why The gate's reason.
 * @return true when something was dropped.
 */
bool nsp_drop(nsp_t *s, node_srv_pw_why_t why);

/**
 * @brief What the ON under way switches (nsp_busy()).
 * @param s The state.
 * @return NODE_SRV_PW_RAIL or a port's bit; 0 none.
 */
uint16_t nsp_target(const nsp_t *s);

/**
 * @brief Whether an ON is waiting to go out or waiting for the PD mini.
 * @param s The state.
 * @return true when one is.
 */
bool nsp_busy(const nsp_t *s);

/**
 * @brief Whether a RAIL ON is under way: waiting to go out or waiting for
 *        the PD mini.  The screen offers RAIL OFF meanwhile.
 * @param s The state.
 * @return true when one is.
 */
bool nsp_rail_busy(const nsp_t *s);

/**
 * @brief The pump's part, after the policy's step: an ON waiting or
 *        waiting for the PD mini is dropped when the gate closes, an OFF
 *        refused without a safer write makes the all-off writes owed, and
 *        the policy's pw_off follows the OFFs owed.
 * @param s The state.  @param p The policy.  @param now The clock, ms.
 */
void nsp_pump(nsp_t *s, node_srv_pol_t *p, uint32_t now);

/**
 * @brief Board 3: the PD mini the node switched on goes off when RAIL
 *        reads 0 outside a RAIL ON under way (a trip, a clear by the
 *        IOmcu): error means all outputs off.
 * @param s The state.
 * @param rail_reads_on RAIL as POWER was last read.
 * @return true when SUPPLY OUTPUT 0 became owed.
 */
bool nsp_watch(nsp_t *s, bool rail_reads_on);

/**
 * @brief The all-off writes answered: RAIL 0, PORT_WANT 0 and SUPPLY
 *        OUTPUT 0 are out, nothing of the screen is owed, the PD mini is
 *        nobody's.
 * @param s The state.
 */
void nsp_all_off_done(nsp_t *s);

/**
 * @brief The OFFs owed, in order, each repeated at the next call until
 *        acknowledged; stops between its writes when ops->yield().  A
 *        refusal goes on as the file's head describes.
 * @param s The state.  @param ops The exchanges.
 * @param power Receives PORT_WANT when read or written, as POWER's copy.
 * @return true when nothing is owed any more.
 */
bool nsp_do_off(nsp_t *s, const nsp_ops_t *ops, uint16_t *power);

/**
 * @brief The waiting ON: its writes, or for board 3's RAIL the PD mini
 *        switched on and the wait started.
 * @param s The state.  @param ops The exchanges.
 * @param power POWER's copy: PORT_WANT and RAIL updated, and the whole
 *              page read again after a refusal (REASON for the screen).
 * @param supply SUPPLY's copy, read again for the PD mini.
 * @param now The clock, ms.
 */
void nsp_do_on(nsp_t *s, const nsp_ops_t *ops, uint16_t *power, uint16_t *supply,
               uint32_t now);

/**
 * @brief One step of the wait for the PD mini, against SUPPLY as last
 *        read; on NSP_W_READY RAIL 1 goes out.
 * @param s The state.  @param ops The exchanges.
 * @param power POWER's copy.  @param supply SUPPLY's copy.
 * @param now The clock, ms.
 * @return true when it wrote.
 */
bool nsp_wait_step(nsp_t *s, const nsp_ops_t *ops, uint16_t *power,
                   const uint16_t *supply, uint32_t now);

/**
 * @brief How the PD mini stands for a RAIL ON.
 * @param sp SUPPLY, LINK_SP_COUNT registers.
 * @return nsp_sup_t.
 */
uint8_t nsp_sup(const uint16_t *sp);

/**
 * @brief Start the wait.
 * @param w The wait.  @param sp SUPPLY.  @param now The clock, ms.
 */
void nsp_wait_init(nsp_wait_t *w, const uint16_t *sp, uint32_t now);

/**
 * @brief One look at SUPPLY.
 * @param w The wait.  @param sp SUPPLY as last read.  @param now The clock,
 *                            ms.
 * @return nsp_wres_t.
 */
uint8_t nsp_wait(nsp_wait_t *w, const uint16_t *sp, uint32_t now);

#ifdef __cplusplus
}
#endif
