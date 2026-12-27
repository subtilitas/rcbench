/**
 * @file
 * @brief A servo node port set up for one run, and given back as it was.
 *
 * A run on a servo node port needs the port's SOURCE at BENCH, its pin on a
 * programming port of the node's IOmcu (or on an OUTPUTS slot for TEST), the
 * rail at its voltage, and the rail and the port on.  This does it for a
 * caller that says so (servo_run_cfg_t's node_prep), after the caller's 2s
 * hold and before the run's own steps, and takes it back after every end.
 *
 *     IDLE     nothing; a note may be owed (snp_owed())
 *     OFF      whatever was on is switched off first
 *     SOURCE   SOURCE BENCH asked, awaited in the stream
 *     WRITE    the registers written through the page tunnel
 *     READ     a snapshot that started after the write shows them
 *     VOLT     the set point asked and read back
 *     RAIL     the rail ON, within SNP_TOL_MV of the set point
 *     PORT     the port ON
 *     READY    the run may start
 *     END      SAFE, the port and the rail OFF, until the frame reads so
 *     B_READ   a snapshot that started after that is compared
 *     B_WRITE  the registers written back
 *     B_CHECK  a snapshot that started after that shows them
 *     B_SOURCE, B_VOLT  the source and the set point put back
 *
 * The rules:
 *
 * - What stands is written into the panel's flash (snp_note_t) before the
 *   first change.  Without that nothing is changed.
 * - The rail and the port go ON after the binding is read back, and each ON
 *   is asked once.  A STOP, a lost link, a trip or a step past its time ends
 *   the preparation: SAFE and the OFFs, then the way back.
 * - Nothing is given back before a frame that reads SAFE, the rail off and
 *   every port off, and none of it to a node of another address.
 * - A register that holds neither what was written nor what was there before
 *   was changed by a person, and so was a pin that something holds which the
 *   note does not name: nothing is given back then, and it is said.
 *   PROG's SLEW, MIN_US and MAX_US are the run's own and are not compared.
 * - A link lost, a STOP or a restart of the panel leaves the note owed: it goes
 *   back once the same node is linked, accepted and off.
 * - The set point goes back up only at the end of the run itself, and only
 *   from the run's own last step.  An owed note lowers it or leaves it, and
 *   says both values.
 * - A port whose SOURCE was OFF ends at OFF: the node puts a free BENCH port on
 *   PASS-THROUGH by itself without a panel or after a STOP.
 * - A refusal of the IOmcu, a source or a set point not taken in SNP_VIEW_MS
 *   is one of SNP_TRIES; a write that never arrived is none.
 * - A note that does not read is never given back, and no run starts before a
 *   person has seen it (snp_leave()).
 * - A note given back that the flash does not erase is marked, and erased
 *   later.
 *
 * Refused before the hold (snp_plan()): a pin a throttle or another driver
 * has, a port fed by an ESC (electronic speed controller), no free
 * programming port or slot, and a board other than 4.
 *
 * Pure C, the frame task's; under the host suite (test_servo_node_prep).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rio.h"
#include "rio_bind.h"
#include "rnode_ctl.h"
#include "srv_node.h"
#include "srvn_req.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define SNP_VIEW_MS    3000u /**< a source, a voltage, ON or OFF is read back */
#define SNP_READ_MS   10000u /**< a snapshot after a write */
#define SNP_AGAIN_MS   5000u /**< a way back that failed goes again */
#define SNP_SETTLE_MS  250u /**< off reads so this long, every OFF taken */
#define SNP_TRIES         3u /**< ways back refused, then no more */
#define SNP_RULE_MS    1500u /**< a source given back as OFF stands so long:
                                  the node puts a free port on PASS-THROUGH
                                  by itself after a link's end or a STOP */
#define SNP_TOL_MV      100u /**< the rail within this of the set point */
#define SNP_NOTE_MAX    128u /**< bytes of a note in the flash */
/** @} */

/** @brief What the run needs on the port's pin. */
typedef enum {
    SNP_FOR_PORT = 0, /**< a programming port: every run but TEST; the rail
                           and the port are switched on here */
    SNP_FOR_SLOT,     /**< an OUTPUTS slot: TEST, which switches the rail
                           itself */
} snp_for_t;

/** @brief Where it stands. */
typedef enum {
    SNP_IDLE = 0, /**< nothing; a note may be owed */
    SNP_OFF,      /**< whatever was on goes off */
    SNP_SOURCE,   /**< SOURCE BENCH */
    SNP_WRITE,    /**< the registers written */
    SNP_READ,     /**< and read back */
    SNP_VOLT,     /**< the set point */
    SNP_RAIL,     /**< the rail ON */
    SNP_PORT,     /**< the port ON */
    SNP_READY,    /**< the run may start */
    SNP_END,      /**< SAFE and the OFFs, until the frame reads so */
    SNP_B_READ,   /**< what stands is compared */
    SNP_B_WRITE,  /**< the registers written back */
    SNP_B_CHECK,  /**< and read back */
    SNP_B_SOURCE, /**< the source put back */
    SNP_B_VOLT,   /**< the set point put back, or left */
} snp_st_t;

/** @brief Why it does not go, or ended. */
typedef enum {
    SNP_OK = 0,      /**< it does */
    SNP_NOT_READ,    /**< the node's pages are not read */
    SNP_BOARD,       /**< not board 4 */
    SNP_THROTTLE,    /**< the pin is a throttle's */
    SNP_OTHER_DRV,   /**< another driver, or a slot of several channels */
    SNP_FED,         /**< an ESC feeds the port (BEC) */
    SNP_FULL,        /**< no programming port or slot is free */
    SNP_OWED,        /**< a note of another run is not given back yet */
    SNP_NOT_OFF,     /**< the outputs did not read off */
    SNP_NO_NOTE,     /**< the flash took no note */
    SNP_NO_SOURCE,   /**< SOURCE did not read BENCH */
    SNP_REFUSED,     /**< the IOmcu refused the registers, or no answer */
    SNP_NO_VOLT,     /**< the set point was not taken */
    SNP_NO_RAIL,     /**< the rail did not come on */
    SNP_NO_PORT,     /**< the port did not come on */
    SNP_LINK,        /**< the node's link or stream lost */
    SNP_STOPPED,     /**< the panel's STOP, or the caller's */
    SNP_TRIPPED,     /**< the rail tripped */
    SNP_WHYS         /**< how many */
} snp_why_t;

/** @brief What a person is to be told about the way back, once each. */
typedef enum {
    SNP_SAY_NONE = 0, /**< nothing */
    SNP_SAY_BACK,    /**< an owed note was given back */
    SNP_SAY_MV_LEFT, /**< given back, the set point left as it stands:
                          say_is, before the run say_was */
    SNP_SAY_MV_DOWN, /**< given back, the set point lowered: from say_is to
                          say_was */
    SNP_SAY_CHANGED, /**< a person changed the port: left as it stands */
    SNP_SAY_STUCK,   /**< refused SNP_TRIES times: left */
} snp_say_t;

/** @brief What stood before, and what was written. */
typedef struct {
    char     addr[RNODE_ADDR_MAX]; /**< the node */
    uint8_t  k;            /**< the port, 1 to 9; 0 no note */
    uint8_t  src;          /**< its RCNODE_SSRC_*, SNP_SRC_NONE without one */
    uint16_t mv_was;       /**< the set point, mV; 0 not read */
    uint16_t mv;           /**< the run's; 0 for TEST, which walks its steps */
    uint8_t  n;            /**< blocks */
    rio_bind_blk_t blk[RIO_BIND_BLKS]; /**< as written, in their order */
    uint16_t was[RIO_BIND_BLKS][RIO_BIND_BLK_REGS]; /**< as they stood */
    uint8_t  loose;        /**< bit i: block i is not compared and not
                                written on the way there */
} snp_note_t;
/** @brief snp_note_t's src of an IOmcu without PASS. */
#define SNP_SRC_NONE 0xFFu

/** @brief What it asks for; every member is set. */
typedef struct {
    /** @brief A request to the node (srvn_screen_ask()). */
    void (*ask)(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                uint16_t b);
    /** @brief Registers to write; false when none is taken now.  The end
     *         comes by snp_written(). */
    bool (*write)(void *ctx, rio_bind_job_t *job);
    /** @brief The note into the flash, in it when this returns; @p n 0
     *         takes it out.  false when it is not there. */
    bool (*keep)(void *ctx, const uint8_t *note, size_t n);
    void *ctx; /**< passed to each */
} snp_io_t;

/** @brief What it sees, each frame. */
typedef struct {
    const srv_view_t *v;    /**< the node */
    const rio_snap_t *snap; /**< its IOmcu's pages, NULL for none current */
    const char *addr;       /**< the bound node's address */
    bool     stopped;       /**< the panel stands stopped */
    bool     halted;        /**< the node was stopped there, or had an error,
                                 since the hold: the set-up ends */
    bool     busy;          /**< a session or a run holds the tunnel */
    uint32_t now_ms;        /**< the clock */
} snp_in_t;

/** @brief The state; private but for the tests. */
typedef struct {
    snp_io_t   io;       /**< its outlets */
    uint8_t    st;       /**< snp_st_t */
    uint8_t    what;     /**< snp_for_t */
    uint8_t    why;      /**< snp_why_t of the last end */
    uint8_t    say;      /**< snp_say_t, not taken yet */
    uint8_t    say_k;    /**< its port */
    uint16_t   say_is;   /**< its set points, mV: see snp_say_t */
    uint16_t   say_was;  /**< see say_is */
    snp_note_t note;     /**< what stood; k 0 none */
    bool       kept;     /**< the note is in the flash */
    bool       bad;      /**< the flash holds one that does not read, until
                              snp_leave() */
    bool       stale;    /**< the flash holds one that is of no more use */
    bool       marked;   /**< and it is marked so */
    bool       drop;     /**< a person left the port while it went back */
    bool       say_off;  /**< PASS-THROUGH stood, and the port went to OFF */
    bool       pause;    /**< the next way back waits SNP_AGAIN_MS */
    bool       owed;     /**< the way back is not the run's own any more */
    bool       proven;   /**< END read SAFE, the rail and the ports off */
    bool       asked;    /**< the step's request is out */
    bool       posted;   /**< a write is on its way */
    uint8_t    tries;    /**< ways back refused in a row */
    uint32_t   st_ms;    /**< when the step began */
    uint32_t   after_ms; /**< a snapshot counts when its pass began later */
    uint32_t   trips;    /**< the view's trips at the start */
    uint32_t   clean_ms; /**< the last try to empty the flash */
    uint32_t   other_ms; /**< B_SOURCE: the source last read otherwise */
    uint16_t   last_mv;  /**< the run's last step, frozen by snp_end() */
} snp_t;

/**
 * @brief Clear, with its outlets, and the note from the flash.
 * @param p    The state.
 * @param io   The outlets, copied.
 * @param note The bytes the flash holds; NULL none.
 * @param n    How many.
 */
void snp_init(snp_t *p, const snp_io_t *io, const uint8_t *note, size_t n);

/**
 * @brief What a run on port @p k would change, or why it cannot be had.
 * @param in   What is seen now.
 * @param k    The port, 1 to 9.
 * @param what What the run needs.
 * @param mv   Its voltage.
 * @param out  Receives the note; NULL is allowed.
 * @return SNP_OK, SNP_NOT_READ, SNP_BOARD, SNP_THROTTLE, SNP_OTHER_DRV,
 *         SNP_FED or SNP_FULL.
 */
snp_why_t snp_plan(const snp_in_t *in, unsigned k, snp_for_t what,
                   uint16_t mv, snp_note_t *out);

/**
 * @brief The caller's hold is complete: set port @p k up.
 * @param p    The state.
 * @param in   What is seen now.
 * @param k    The port.  @param what What the run needs.
 * @param mv   Its voltage.
 * @return SNP_OK when it goes, else why not; SNP_OWED while a note stands,
 *         one that does not read too.
 */
snp_why_t snp_begin(snp_t *p, const snp_in_t *in, unsigned k,
                    snp_for_t what, uint16_t mv);

/**
 * @brief The run is over, or ended before it began: SAFE and the OFFs at
 *        once, then the way back.  Again while it goes: nothing.
 * @param p   The state.
 * @param in  What is seen now.
 * @param why SNP_OK for a run that had its turn, else why it had none.
 */
void snp_end(snp_t *p, const snp_in_t *in, snp_why_t why);

/** @brief One frame.  @param p The state.  @param in What is seen. */
void snp_step(snp_t *p, const snp_in_t *in);

/** @brief A write's end.  @param p The state.  @param res How it ended. */
void snp_written(snp_t *p, const rio_bind_res_t *res);

/** @brief Whether the way there is under way.
 *  @param p The state.  @return true up to READY, not included. */
bool snp_preparing(const snp_t *p);
/** @brief Whether it is at work: under way, READY, or on the way back.
 *  @param p The state.  @return true then; an owed note alone is not. */
bool snp_working(const snp_t *p);
/** @brief Whether a note waits for its node, or is tried again just now.
 *  @param p The state.
 *  @return true when a note waits for its node, or is tried again just now. */
bool snp_owed(const snp_t *p);
/** @brief Whether the port of the run that just ended goes back.
 *  @param p The state.  @return true then; false for an owed one. */
bool snp_returns(const snp_t *p);
/** @brief A person leaves the port as the run set it, or has seen that a
 *         note does not read: the note goes.  @param p The state. */
void snp_leave(snp_t *p);
/** @brief What is to be told, once.  @param p The state.
 *  @return snp_say_t; SNP_SAY_NONE for nothing. */
snp_say_t snp_take_say(snp_t *p);

/**
 * @brief A note as the flash has it.
 * @param note It.  @param buf Receives SNP_NOTE_MAX bytes at most.
 * @return How many.
 */
size_t snp_note_put(const snp_note_t *note, uint8_t buf[SNP_NOTE_MAX]);
/**
 * @brief The flash's bytes as a note.
 * @param buf They.  @param n How many.  @param out Receives it.
 * @return false for one that is not whole.
 */
bool snp_note_get(const uint8_t *buf, size_t n, snp_note_t *out);

#ifdef __cplusplus
}
#endif
