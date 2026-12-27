/**
 * @file
 * @brief MOTOR & ESC on the servo node's outputs: which board the run's
 *        motors are on, whether a run on the node may ARM, what it asks of
 *        the bench's one state (bench_pair.h), the node's BENCH readings in
 *        the bench state the plot reads, and the judgement of their gaps
 *        while the run drives.  Pure C; the panel's control task calls it
 *        (firmware/panel/main/panel_node_motor.c).
 *
 * The rules (docs/Screens.md, "MOTOR & ESC on the servo node"):
 *
 * - The node's throttle outputs come from the remote IOmcu's snapshot
 *   (rio.h) as the node itself reads them (node_srv_bind.h): an output of
 *   S1 to S9 is a throttle when the first slot whose PIN is its GPIO is
 *   DShot or bidirectional DShot, or renders a channel whose CHAN_CFG ROLE
 *   is the throttle; a DShot programming port on its GPIO is one too.
 *   Known only with IDENTITY's board 3 or 4 and OUTPUTS, CHAN_CFG and PROG
 *   read on the link.
 * - A run on the node needs a bonded link (srv_bond.h): encrypted,
 *   authenticated, bonded, 16-byte key.  Without it ARM is refused first,
 *   nothing written (NMOT_UNBONDED); the node takes SRV_THR, SRV_SUB and
 *   SRV_STALL on a bonded link only.  A bond that ends while the run is
 *   ARMED is one error (nmot_bond_step()): the run ends, the STOP
 *   latches, every output off.  The node's own rules end its throttle:
 *   no SRV_THR goes on a link without the bond, so the node's THROTTLE
 *   is 0 at 150ms after the last one and the node SAFE at 300ms.
 * - The motors of one run are on one board: throttle outputs on the bench's
 *   IOmcu and on the node at once refuse ARM (NMOT_TWO_BOARDS).
 * - An ARM carries the place of the motors the screen showed when it was
 *   pressed: the target and the node's outputs.  Taken with another place in
 *   force, the node's snapshot gone stale among it, it is refused
 *   (nmot_route()) and never goes to the other board.
 * - From the ARM taken until the pair holds it no more the run keeps its
 *   target and the node's outputs (nmot_run_t): neither a snapshot gone
 *   stale nor another binding read turns it into a run without a node.
 *   The bond is watched from the ARM on.  The node's outputs are watched
 *   from the ARM until its first BENCH page of the run: read as others they
 *   end the run at once, not read they end it once the node is ARMED, and
 *   while its card waits after NMOT_MISS_MS (1500ms).  The THROTTLE and the
 *   BENCH page's gaps run from the node's ARMED on, before the bench's
 *   IOmcu arms: 0 goes until both are ARMED, and for a slider's run until
 *   the first BENCH page of the run came and the slider asked 0 after it:
 *   no motor turns without a reading.  ESC STICK's stick position waits for
 *   no page: it goes out before the run switches its supply on.  A THROTTLE the node refuses
 *   in the run ends it.  Each end is one error a run (nmot_err_t).
 * - A run on the node ARMs node first, then the bench (bench_pair.h): the
 *   node with LINK_ARM_THROTTLE, board 4 only, no rail and no port; the
 *   bench's IOmcu with the throttle role, as every MOTOR & ESC run.  ARM is
 *   refused, nothing written, without the node's rail packet (its BEC bits
 *   are not known), with a BEC on one of the run's outputs, and with INA228
 *   SOURCE SERVO NODE and no voltage and current reading from the node
 *   younger than NMOT_READING_MS (100ms).
 * - The node's IOmcu holds the motor's pole count, as the bench's does: it
 *   derives the speed from bidirectional DShot's eRPM with it, and reads
 *   none with a count of 0.  The panel writes CONTROL MOTOR_POLES through
 *   the page tunnel (nmot_poles_*()) on each link and IOmcu, on each change
 *   while the run does not drive, and again NMOT_POLES_RETRY_MS (1000ms)
 *   after a write that was not acknowledged; ARM is refused until the node
 *   acknowledged the count in force (NMOT_POLES).
 * - A restart of the node's IOmcu while the link stands sets its pole
 *   count back to 0 and gives no new link.  The panel reads its STATUS
 *   UPTIME every NMOT_BOOT_READ_MS (500ms) through the tunnel
 *   (nmot_boot_feed()): an uptime more than NMOT_BOOT_SLACK_MS (500ms)
 *   below the last one plus the time between the reads is a restart.  A
 *   restart counts as a new IOmcu for the pole count, and the endpoints
 *   count only from a snapshot pass that started after it.  ARM needs an
 *   uptime read younger than NMOT_BOOT_FRESH_MS (1000ms).
 * - The node's IOmcu renders a PWM or PPM throttle between the bench's
 *   Idle and Full pulse (SET_OUT_MIN_US, SET_OUT_MAX_US) as the bench's
 *   does: every channel of CHAN_CFG (and CHAN_CFG_HI from protocol 4.41)
 *   whose ROLE is the throttle holds them.  While the snapshot shows a
 *   channel that does not, the panel writes the page with the pair put in
 *   (nmot_endpoints_page()), again NMOT_POLES_RETRY_MS after the last, and
 *   ARM is refused until a snapshot shows every one holding it
 *   (NMOT_ENDPOINTS).
 * - An INA228 reading of the node is a BENCH page with LINK_BN_SENSED set
 *   beside the valid bits: voltage and current the ESC's telemetry gives
 *   with the INA228 off are none, for ARM, for the bench state and for
 *   ESC STICK's beeps.
 * - The node INA228's clip bit comes with its readings: SENSE's FLAGS
 *   through the second subscription (srv_thr.h).  With INA228 SOURCE
 *   SERVO NODE the bench state's CLIPPED is the node's (nmot_clip()); a
 *   clip bit missing or NMOT_PAGE_STALE_MS (200ms) old makes voltage,
 *   current and power read `--`, as a reading whose bound is not known is
 *   no reading.  ARM with SOURCE SERVO NODE needs it younger than
 *   NMOT_READING_MS (100ms) too.
 * - The node's BENCH page (srv_thr.h's subscription) gives the run's speed
 *   and the ESC's temperatures; with INA228 SOURCE SERVO NODE its voltage,
 *   current and power too.  A page NMOT_PAGE_STALE_MS (200ms) old shows
 *   speed, voltage and current as `--`; NMOT_TELEM_STALE_MS (2000ms) old
 *   the temperatures too.
 * - While the run drives, the newest page's age is judged: the first page
 *   comes within NMOT_FIRST_MS (1000ms) of the node's ARMED; a gap of
 *   NMOT_PAGE_STALE_MS rides once in NMOT_LATE_WINDOW_MS (10000ms); a
 *   second late gap within that window, or a gap of NMOT_GAP_MS (300ms), is
 *   one error: the run ends, every output off.
 *
 * Times are unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_pair.h"
#include "bench_state.h"
#include "rio.h"
#include "ui_text.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times. @{ */
#define NMOT_READING_MS       100u /**< ARM needs a reading this young */
#define NMOT_PAGE_STALE_MS    200u /**< a BENCH page this old is late: 2 periods plus 100ms */
#define NMOT_TELEM_STALE_MS  2000u /**< the temperatures this old read `--` */
#define NMOT_FIRST_MS        1000u /**< the first page after ARMED within this */
#define NMOT_OFF_SEEN_MS      500u /**< an OFF pressed on the node and its output's off belong together */
#define NMOT_OFF_MS          2500u /**< an ARM this soon after one leaves the node's THROTTLE at 0
                                        (node_srv_grant.h, NSG_OFF_MS) */
#define NMOT_MISS_MS         1500u /**< the node's outputs not read for this long while its card waits: an error */
#define NMOT_GAP_MS           300u /**< a gap this long is an error */
#define NMOT_LATE_WINDOW_MS 10000u /**< one late gap rides in this window */
#define NMOT_POLES_RETRY_MS  1000u /**< a pole count not taken goes again */
#define NMOT_BOOT_READ_MS     500u /**< the IOmcu's uptime read this often */
#define NMOT_BOOT_SLACK_MS    500u /**< an uptime this far behind is a restart */
#define NMOT_BOOT_FRESH_MS   1000u /**< ARM needs an uptime read this young */
/** @} */

/** @brief Where the run's motors are. */
typedef enum {
    NMOT_NONE = 0, /**< no throttle output known on either board */
    NMOT_LOCAL,    /**< on the bench's IOmcu */
    NMOT_NODE,     /**< on the servo node */
    NMOT_BOTH,     /**< on both: ARM refused */
} nmot_target_t;

/** @brief Why a run on the node may not ARM. */
typedef enum {
    NMOT_OK = 0,         /**< it may */
    NMOT_TWO_BOARDS,     /**< motor outputs on both boards */
    NMOT_BOARD,          /**< the node's IOmcu is not board 4 */
    NMOT_POLES,          /**< the node has not taken the pole count */
    NMOT_ENDPOINTS,      /**< the node's throttle channels do not hold
                              Idle and Full pulse */
    NMOT_NO_RAIL_STATE,  /**< no current rail packet: BEC not known */
    NMOT_BEC,            /**< a BEC on one of the run's outputs */
    NMOT_NO_READING,     /**< INA228 SOURCE SERVO NODE without a reading */
    NMOT_UNBONDED,       /**< the link to the node is not bonded */
} nmot_why_t;

/** @brief Where an ARM goes. */
typedef enum {
    NMOT_ROUTE_BENCH = 0, /**< to the bench's IOmcu */
    NMOT_ROUTE_NODE,      /**< to the node's rules (nmot_ready()) */
    NMOT_ROUTE_MOVED,     /**< nowhere: the motors are not where the screen
                               showed them */
} nmot_route_t;

/** @brief What ARM judges for a run on the node. */
typedef struct {
    nmot_target_t target;   /**< nmot_target() */
    bool     bonded;        /**< the link to the node is bonded */
    uint16_t board;         /**< the node IOmcu's board, 0 not known */
    uint16_t mask;          /**< the node's throttle outputs, bit k S<k+1> */
    bool     poles;         /**< the node took the pole count in force */
    bool     endpoints;     /**< its throttle channels hold Idle and Full
                                 pulse (nmot_endpoints_hold()) */
    bool     pw_fresh;      /**< a current rail packet */
    uint16_t bec;           /**< its BEC bits, bit k S<k+1> */
    bool     src_node;      /**< INA228 SOURCE is SERVO NODE */
    bool     have_page;     /**< a BENCH page of the node */
    uint32_t page_age_ms;   /**< its age */
    uint16_t page_flags;    /**< its LINK_BN_FLAGS */
    bool     have_clip;     /**< the node's SENSE FLAGS (its clip bit) */
    uint32_t clip_age_ms;   /**< their age */
} nmot_in_t;

/** @brief The pole count's write to the node.  Members private but for
 *         tests. */
typedef struct {
    bool     busy;      /**< a write on its way */
    bool     any;       /**< a write went */
    uint32_t sent_ms;   /**< when */
    uint16_t sent;      /**< its count */
    uint32_t sent_gen;  /**< the link and IOmcu it went to */
    bool     ok;        /**< the node acknowledged one */
    uint16_t ok_poles;  /**< its count */
    uint32_t ok_gen;    /**< on that link and IOmcu */
} nmot_poles_t;

/** @brief The node IOmcu's restarts, from its uptime.  Members private
 *         but for tests. */
typedef struct {
    bool     have;      /**< an uptime was read */
    uint32_t uptime;    /**< the last, ms */
    uint32_t at_ms;     /**< when it was read, panel clock */
    uint32_t boots;     /**< restarts seen, counted */
    uint32_t boot_ms;   /**< when the last was seen */
} nmot_boot_t;

/** @brief The bond's watch over a run.  Members private but for tests. */
typedef struct {
    bool     failed;    /**< this run's error counted */
    uint32_t errors;    /**< errors, counted */
} nmot_bond_t;

/** @brief The gap judgement of a run.  Members private but for tests. */
typedef struct {
    bool     on;        /**< the run drives */
    uint32_t start_ms;  /**< since when */
    bool     first;     /**< a page came */
    uint32_t newest_ms; /**< the newest reading's time */
    bool     in_gap;    /**< late now */
    bool     late_any;  /**< a late gap rode */
    uint32_t late_ms;   /**< when */
    uint32_t lates;     /**< late gaps that rode, counted */
    bool     failed;    /**< the run's error counted */
    uint32_t errors;    /**< errors, counted */
} nmot_gap_t;

/** @brief How a run on the node failed. */
typedef enum {
    NMOT_ERR_NONE = 0, /**< it did not */
    NMOT_ERR_BONDED,   /**< the link's bond ended */
    NMOT_ERR_GAP,      /**< the node's BENCH page stopped */
    NMOT_ERR_AWAY,     /**< the node's outputs not read, or others, before
                            its first page */
    NMOT_ERR_THR,      /**< the node refused the THROTTLE */
} nmot_err_t;

/** @brief The OFFs pressed on the node that switch a motor's output or the
 *         rail off, from its frames.  Members private but for tests. */
typedef struct {
    bool     any;     /**< offs holds a frame's count */
    uint32_t offs;    /**< srv_view_t's node_offs as last seen */
    bool     press;   /**< one came, its output not read off yet */
    uint32_t off_ms;  /**< when */
    uint16_t on;      /**< the motor's outputs that read on */
    bool     fell;    /**< one of them went off */
    uint32_t fell_ms; /**< when */
    uint32_t hits;    /**< the OFFs of the motor's, counted */
    uint32_t hit_ms;  /**< the last one */
} nmot_off_t;

/** @brief What nmot_off_step() reads. */
typedef struct {
    uint32_t offs;    /**< srv_view_t's node_offs, of a fresh frame */
    bool     rail;    /**< the rail reads on */
    uint16_t port_on; /**< the ports that read on, bit k S<k+1> */
    uint16_t mask;    /**< the node's throttle outputs, a held run's own */
    bool     known;   /**< the outputs are read now; else mask may be old */
    bool     up;      /**< a THROTTLE over 0 goes to the node */
} nmot_off_in_t;

/** @brief A run on the node, from its ARM to its end.  Members private but
 *         for tests. */
typedef struct {
    bool        held;     /**< an ARM is taken and the pair holds it */
    uint16_t    mask;     /**< the outputs it was taken for */
    bool        entry;    /**< its first throttle is a wanted one */
    bool        missing;  /**< the node's outputs are not read now */
    uint32_t    miss_ms;  /**< since when */
    bool        ref_any;  /**< refusals holds the run's start */
    uint32_t    refusals; /**< the THROTTLEs refused before it */
    bool        zeroed;   /**< 0 asked since the run's first page */
    bool        waits;    /**< the throttle waits for 0, as last seen */
    bool        off_any;  /**< offs holds the run's start */
    uint32_t    offs;     /**< the OFFs of the motor's outputs before it */
    bool        shut;     /**< one came since: 0 until the next ARM */
    bool        failed;   /**< its error counted */
    nmot_gap_t  gap;      /**< the BENCH page's watch */
    nmot_bond_t bond;     /**< the bond's watch */
} nmot_run_t;

/** @brief What one pass of a run reads. */
typedef struct {
    pair_state_t  st;       /**< the pair's state for it; PAIR_IDLE: none */
    bool          bonded;   /**< the link to the node is bonded */
    bool          may;      /**< no stop latched, no DISARM asked */
    bool          armed;    /**< the bench's own bank is ARMED */
    nmot_target_t target;   /**< the target as the outputs read now */
    uint16_t      mask;     /**< the node's outputs as they read now */
    uint16_t      thr;      /**< the throttle asked, 0 to RCNODE_THR_MAX */
    bool          have;     /**< a BENCH page is held */
    uint32_t      age_ms;   /**< its age */
    uint32_t      refusals; /**< srv_thr_t's refusals */
    bool          waits;    /**< srv_thr_waits() */
    uint32_t      offs;     /**< nmot_off_step()'s count */
    bool          off_new;  /**< the last of them within NMOT_OFF_MS */
} nmot_run_in_t;

/** @brief What one pass of a run does. */
typedef struct {
    bool       drives;  /**< THROTTLEs go to the node */
    uint16_t   thr;     /**< their value */
    nmot_err_t err;     /**< the run's error, on the pass it comes */
    bool       to_zero; /**< the person is told to bring the throttle to 0,
                             on the pass it begins */
} nmot_run_out_t;

/**
 * @brief The node's throttle outputs from the remote IOmcu's snapshot.
 * @param sn    The snapshot; NULL reads none.
 * @param known Receives whether it is known; may be NULL.
 * @return Bit k for S<k+1>; 0 while not known.
 */
uint16_t nmot_node_mask(const rio_snap_t *sn, bool *known);

/**
 * @brief Where the run's motors are.
 * @param local Throttle outputs on the bench's IOmcu (pins or DShot ports).
 * @param node  The node's throttle outputs; 0 when none or not known.
 * @return The target.
 */
nmot_target_t nmot_target(bool local, uint16_t node);

/**
 * @brief Where an ARM goes: to the board the screen showed as it was
 *        pressed, or nowhere when the motors are elsewhere now.
 * @param shown      The target the screen showed.
 * @param shown_mask The node's outputs it showed.
 * @param now        The target in force.
 * @param now_mask   The node's outputs in force.
 * @return NMOT_ROUTE_MOVED unless both are as shown; else the board.
 */
nmot_route_t nmot_route(nmot_target_t shown, uint16_t shown_mask,
                        nmot_target_t now, uint16_t now_mask);

/**
 * @brief Whether a run may ARM: a run on the bench alone always may (its
 *        own rules stand); on the node the rules of this file.
 * @param in The run; NULL is NMOT_OK.
 * @return NMOT_OK or the first reason.
 */
nmot_why_t nmot_ready(const nmot_in_t *in);

/**
 * @brief The band's line for a refusal.
 * @param why The reason.
 * @return Its text; TX_COUNT for NMOT_OK.
 */
ui_text_id_t nmot_why_text(nmot_why_t why);

/**
 * @brief What a run on the node asks of the bench's one state.
 * @param out Receives it; NULL does nothing.
 */
void nmot_need(pair_need_t *out);

/**
 * @brief The node's BENCH page into the bench state, after the bench's own
 *        page: speed, its peak and the temperatures; with @p src_node the
 *        voltage, current, power and their peaks as well (from_node set),
 *        and the bench's totals no longer valid (LINK_BN_TOTALS_OK clear):
 *        the panel counts the node's current itself.
 *        Without a page, or one too old, their valid bits go.
 * @param b        The bench state; NULL does nothing.
 * @param regs     The page, LINK_BN_COUNT registers; NULL for none.
 * @param age_ms   Its age, ms.
 * @param src_node INA228 SOURCE is SERVO NODE.
 */
void nmot_bench(bench_state_t *b, const uint16_t *regs, uint32_t age_ms,
                bool src_node);

/**
 * @brief Clear: nothing written or taken.  @param p NULL does nothing.
 */
void nmot_poles_init(nmot_poles_t *p);

/**
 * @brief Whether the pole count is to be written now: the node answers,
 *        the run does not drive, none is on its way, the node has not
 *        taken @p poles on @p gen, and none went within
 *        NMOT_POLES_RETRY_MS (unless the count or @p gen changed since).
 * @param p      The write; NULL is false.
 * @param poles  The count in force (SET_MOTOR_POLES).
 * @param gen    The link and IOmcu: changes with either.
 * @param up     The node's IOmcu answers.
 * @param drives The run drives.
 * @param now_ms The clock, ms.
 * @return true when the caller writes it and calls nmot_poles_sent().
 */
bool nmot_poles_due(const nmot_poles_t *p, uint16_t poles, uint32_t gen,
                    bool up, bool drives, uint32_t now_ms);

/**
 * @brief The write went.
 * @param p NULL does nothing.  @param poles Its count.
 * @param gen The link and IOmcu.  @param now_ms The clock, ms.
 */
void nmot_poles_sent(nmot_poles_t *p, uint16_t poles, uint32_t gen,
                     uint32_t now_ms);

/**
 * @brief The write ended.
 * @param p     NULL does nothing.
 * @param acked The node's IOmcu acknowledged it.
 */
void nmot_poles_done(nmot_poles_t *p, bool acked);

/**
 * @brief Whether the node took @p poles on @p gen.
 * @param p NULL is false.  @param poles The count in force.
 * @param gen The link and IOmcu.
 * @return true when it did.
 */
bool nmot_poles_taken(const nmot_poles_t *p, uint16_t poles, uint32_t gen);

/**
 * @brief Whether every throttle-ROLE channel of the snapshot's CHAN_CFG
 *        (CHAN_CFG_HI too from protocol minor 41) holds @p min_us and
 *        @p max_us.
 * @param sn     The snapshot; NULL or CHAN_CFG not read is false.
 * @param min_us Idle pulse, us.  @param max_us Full pulse, us.
 * @return true when every one does.
 */
bool nmot_endpoints_hold(const rio_snap_t *sn, uint16_t min_us,
                         uint16_t max_us);

/**
 * @brief The CHAN_CFG page (@p hi false) or CHAN_CFG_HI (@p hi true) as
 *        read, with @p min_us and @p max_us put in each throttle-ROLE
 *        channel; ROLE and SLEW as read.
 * @param sn     The snapshot; NULL is false.
 * @param hi     The high page.
 * @param min_us Idle pulse, us.  @param max_us Full pulse, us.
 * @param regs   Receives LINK_CC_COUNT registers.
 * @return true when the page as read differs: a write is owed.
 */
bool nmot_endpoints_page(const rio_snap_t *sn, bool hi, uint16_t min_us,
                         uint16_t max_us, uint16_t *regs);

/**
 * @brief Whether a BENCH page carries an INA228 voltage and current:
 *        both valid bits and LINK_BN_SENSED.
 * @param flags Its LINK_BN_FLAGS.
 * @return true when a BENCH page carries an INA228 voltage and current.
 */
bool nmot_ina228(uint16_t flags);

/**
 * @brief The node INA228's clip bit into the bench state, after
 *        nmot_bench(), with INA228 SOURCE SERVO NODE: CLIPPED is the
 *        node's; without a clip bit younger than NMOT_PAGE_STALE_MS the
 *        voltage, current and power read `--` and CLIPPED is clear.
 * @param b        The bench state; NULL does nothing.
 * @param src_node INA228 SOURCE is SERVO NODE; else nothing changes.
 * @param have     A clip bit came on this link.
 * @param clipped  It: the node's INA228 clipped.
 * @param age_ms   Its age, ms.
 */
void nmot_clip(bench_state_t *b, bool src_node, bool have, bool clipped,
               uint32_t age_ms);

/**
 * @brief The key the pole count is taken under: a new link, IOmcu or
 *        restart changes it (nmot_poles_taken()).
 * @param link_gen The snapshot's gen.  @param id_gen Its id_gen.
 * @param b        The restarts; NULL counts none.
 * @return The key.
 */
uint32_t nmot_poles_gen(uint32_t link_gen, uint32_t id_gen,
                        const nmot_boot_t *b);

/**
 * @brief Clear: no uptime read.  @param b NULL does nothing.
 */
void nmot_boot_init(nmot_boot_t *b);

/**
 * @brief One uptime read: a restart when it is more than
 *        NMOT_BOOT_SLACK_MS below the last plus the time since it (32-bit
 *        wrap of either clock taken).
 * @param b      The tracker; NULL is false.
 * @param uptime STATUS UPTIME, ms.
 * @param at_ms  When it was read, ms, panel clock.
 * @return true when this read shows a restart.
 */
bool nmot_boot_feed(nmot_boot_t *b, uint32_t uptime, uint32_t at_ms);

/**
 * @brief Whether an uptime read is younger than NMOT_BOOT_FRESH_MS.
 * @param b NULL is false.  @param now_ms The clock, ms.
 * @return true when an uptime read is younger than NMOT_BOOT_FRESH_MS.
 */
bool nmot_boot_fresh(const nmot_boot_t *b, uint32_t now_ms);

/**
 * @brief Whether a snapshot pass that started at @p from_ms counts after
 *        the restarts seen: none seen, or it started after the last.
 * @param b NULL is true.  @param from_ms The pass's start, ms.
 * @return true when a snapshot pass that started at @p from_ms counts after
 *         the restarts seen.
 */
bool nmot_boot_after(const nmot_boot_t *b, uint32_t from_ms);

/**
 * @brief Clear the judgement.  @param g NULL does nothing.
 */
void nmot_gap_init(nmot_gap_t *g);

/**
 * @brief Start the bond's watch: no run, no error.
 * @param b The watch; NULL does nothing.
 */
void nmot_bond_init(nmot_bond_t *b);

/**
 * @brief One step of the bond's watch, each control pass: a run on the
 *        node that is ARMED on a link without its bond is one error, once
 *        a run.
 * @param b      The watch; NULL is no error.
 * @param armed  A run on the node holds the pair ARMED.
 * @param bonded The link to the node is bonded.
 * @return true on the step the error comes.
 */
bool nmot_bond_step(nmot_bond_t *b, bool armed, bool bonded);

/**
 * @brief One pass of the judgement.
 * @param g      The judgement; NULL is false.
 * @param drives The run drives (the pair ARMED for it).
 * @param have   A BENCH page is held.
 * @param age_ms Its age, ms.
 * @param now_ms The clock, ms.
 * @return true when this pass counts the run's error.
 */
bool nmot_gap_step(nmot_gap_t *g, bool drives, bool have, uint32_t age_ms,
                   uint32_t now_ms);

/** @brief Clear: no run.  @param r NULL does nothing. */
void nmot_run_init(nmot_run_t *r);

/**
 * @brief An ARM on the node was taken: its outputs are held from here on.
 *        A run already held keeps its own.
 * @param r     The run; NULL does nothing.
 * @param mask  The node's outputs it was taken for.
 * @param entry Its first throttle is a wanted one (srv_thr_entry()).
 */
void nmot_run_take(nmot_run_t *r, uint16_t mask, bool entry);

/**
 * @brief The OFFs pressed on the node's screen that cover a motor there: its
 *        rail, or a throttle output that goes off with the press.  The frame
 *        names only that one was pressed, so the count and the state are put
 *        together over NMOT_OFF_SEEN_MS (500ms).  A press it cannot place
 *        counts as the motor's: the outputs are not read, or an output of
 *        the motor read off before it with a throttle over 0.
 * @param o      The state.
 * @param in     What it reads.
 * @param now_ms The clock, ms.
 * @return Whether the last one is younger than NMOT_OFF_MS (2500ms); o->hits
 *         counts them.
 */
bool nmot_off_step(nmot_off_t *o, const nmot_off_in_t *in, uint32_t now_ms);

/**
 * @brief The band's line of a throttle that stays at 0 (to_zero).
 * @param r The run; NULL reads as a slider's.
 * @return After an OFF pressed on the node a new ARM is asked for.  Else a
 *         slider is asked back to 0; ESC STICK's run, which has none, to be
 *         started again.
 */
ui_text_id_t nmot_zero_text(const nmot_run_t *r);

/**
 * @brief One control pass of the run, after the pair's.
 * @param r      The run; NULL drives nothing.
 * @param in     What it reads.
 * @param now_ms The clock, ms.
 * @param out    Receives what it does.
 */
void nmot_run_step(nmot_run_t *r, const nmot_run_in_t *in, uint32_t now_ms,
                   nmot_run_out_t *out);

#ifdef __cplusplus
}
#endif
