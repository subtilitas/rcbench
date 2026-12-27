/**
 * @file
 * @brief A single-servo run of the SERVO screen on a servo node port
 *        (`NODE S1` to `S9`): the node's channel windows as the run's
 *        meter, the node's stall rule, and every end of the run with what
 *        it switches off.  LIMIT RUN and RUDDER AUTO run their own steps
 *        (servo_limrun.h, servo_rudder_auto.h) on these windows; their
 *        commands go to the node through the SERVO screen's node session
 *        (servo_node_link.h) and their programmer sessions through the
 *        page tunnel (rio_prog.h).  Pure C, run by the frame task; under
 *        the host suite (test_servo_node_steps).
 *
 * The meter.  Each RCNODE_T_SRV_WIN carries every port's last sense window
 * of the node's IOmcu (50ms).  The run takes the port's channel of each
 * packet whose window moved (RCNODE_SWF_SENSE set, RCNODE_SWF_REPEAT
 * clear) as one window: its mean and highest current, its mean port
 * voltage, stamped with the packet's arrival on the panel, which is the
 * latest the window can have closed.  The packet carries no lowest
 * current and no lowest voltage: both read as the mean.  A window
 * without current samples is handed on as such.  The IOmcu's SERVO_SENSE
 * and SERVO_WIN pages are not used: they serve one INA3221 channel (the
 * SENSE_MAP's FAST channel), the page tunnel takes no write to SENSE_MAP
 * or SERVO_SENSE, and a capture names an output channel 0 to 7, so S9
 * has none.  Travel time is therefore not judged on a node port.
 *
 * Gaps (decision 4d).  A packet that arrives SNR_LATE_EXTRA_MS (50ms) or
 * more past 2 stream periods after the one before is late: 150ms at 20
 * packets a second, 250ms at 10.  One late gap rides; a second that
 * arrives less than SNR_LATE_EVERY_MS (10000ms) after the first ends the
 * run as an error.  A gap of SNR_STALE_MS (300ms) or more ends the run:
 * the node's link counts as lost (srv_node.h makes the same gap an error
 * while the node is ARMED).
 *
 * Stall.  At the start the run asks the node's stall rule (T4,
 * RCNODE_OP_SRV_STALL) for its port: the threshold and the windows in a
 * row the run names.  The node switches every output off on a stall and
 * reports it in the window's op fields; the run ends with SNR_END_STALL.
 * The panel judges the same windows as well: a port whose signed mean
 * current is at the threshold or over (a negative current is no stall,
 * as on the node) for SNR_STALL_EXTRA (2) windows more than the node's
 * rule asks,
 * while the run expects the node ARMED, ends the run as an error
 * (SNR_END_STALL_P: the node did not stop).
 *
 * Ends.  The run ends on the operator's STOP (on the press), the panel's
 * STOP or any error (the panel's stop latched, which a Dial loss is), the
 * node's link or stream lost, a second late gap, the node leaving ARMED
 * while the run expects it ARMED, the node's stall stop, the panel's
 * stall judgment, a programmer session through the page tunnel cut (no
 * answer in 1000ms: rio_prog.h counts it as an error), and a rail trip.
 * While the comparison's ask waits (servo_ask.h), or LIMIT RUN's on an end
 * near the center, the node is SAFE and nothing runs in a session, so no
 * step of the run finds an error.  There the run ends as well on a SAFE asked
 * of the node, on a STOP, a lost KEEPALIVE, a lost IOmcu or a stall stop the
 * node reports, and on the rail or the port off once both were seen on: a
 * node switches them off where the panel's grant ends (node_srv_grant.h).
 * Every end but the run's own DONE asks, at once and in this order: the
 * stall rule ended, SAFE, the port OFF and the rail OFF, so no output of
 * the node stays on (owner rule: an error switches every output off).  A
 * run that ends DONE asks the stall rule ended alone; its own steps left
 * the node SAFE.
 *
 * Every function is called from one task.  Times are unsigned differences
 * of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_test.h"
#include "srv_node.h"
#include "srvn_req.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define SNR_LATE_EXTRA_MS     50u  /**< late: 2 periods plus this */
#define SNR_LATE_EVERY_MS  10000u  /**< one late gap rides in this */
#define SNR_STALE_MS         300u  /**< a gap this long ends the run */
#define SNR_STALL_EXTRA        2u  /**< windows past the node's rule for the panel's own stop */
#define SNR_STALL_WINS_MAX    20u  /**< the node's rule takes 1 to 20 windows */
#define SNR_STALL_MA_MAX   32767u  /**< and 1 to 32767mA */
/** @brief The run's own switch to ARMED after a programmer session: the
 *         node's card waits up to 10000ms for its 2s hold, the panel up to
 *         SNL_CARD_MS (11000ms), plus 1000ms for the frame that reads it. */
#define SNR_BENCH_MS       12000u
/** @brief LIMIT RUN and RUDDER AUTO on a node port: the rail they start
 *         at, the programmer's session voltage, mV. */
#define SNR_RAIL_MV         5000u
/** @brief The tolerance of the rail's reading against SNR_RAIL_MV, mV. */
#define SNR_RAIL_TOL_MV      100u
/** @} */

/** @brief A gap's verdict (snr_gap_judge()). */
typedef enum {
    SNR_GAP_OK = 0,  /**< on time */
    SNR_GAP_LATE,    /**< late: it rides */
    SNR_GAP_TWICE,   /**< late again within 10s: the run ends */
    SNR_GAP_STALE,   /**< 300ms or more: the run ends */
} snr_gap_t;

/** @brief How a run ended. */
typedef enum {
    SNR_END_NONE = 0, /**< none yet */
    SNR_END_DONE,     /**< the run's own end */
    SNR_END_USER,     /**< the operator's STOP, or the screen left */
    SNR_END_STOP,     /**< the panel's STOP or an error */
    SNR_END_LINK,     /**< the node's link lost: no frame for 500ms */
    SNR_END_STREAM,   /**< no window for 300ms */
    SNR_END_LATE,     /**< a second late gap within 10s */
    SNR_END_LEFT,     /**< the node left ARMED */
    SNR_END_STALL,    /**< the node's stall stop */
    SNR_END_STALL_P,  /**< the panel's stall judgment */
    SNR_END_SESSION,  /**< a programmer session through the tunnel cut */
    SNR_END_TRIP,     /**< the rail tripped */
    SNR_END_SAFE,     /**< SAFE asked of the node while an ask waits */
    SNR_END_NODE,     /**< an error at the node while an ask waits */
    SNR_END_RAIL,     /**< the rail or the port off while an ask waits */
    SNR_END_NSTOP,    /**< STOP pressed at the node */
    SNR_END_ENGINE,   /**< the run's own engine ended on an error of the
                           bench (servo_limrun_why_error(),
                           servo_rauto_why_error()) */
    SNR_ENDS          /**< the number of ends */
} snr_end_t;

/** @brief Where the run's requests go: the SERVO NODE screen's queue
 *         (srvn_screen_ask()) or a test's record. */
typedef struct {
    /** @brief A request: kind, on, a and b as srvn_req_t's. */
    void (*ask)(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                uint16_t b);
    void *ctx;   /**< passed to it */
} snr_io_t;

/** @brief What the run watches each frame. */
typedef struct {
    const srv_view_t *v;   /**< the node's view; NULL reads as no node */
    uint32_t sessions;     /**< programmer sessions through the tunnel cut,
                                counted (rio_prog_errors()) */
    bool     expect_armed; /**< the run's steps expect the node ARMED: not
                                switching the bench, not in a session */
    bool     ask;          /**< the comparison's ask or the one on an end near
                                the center waits: the node is SAFE, nothing
                                runs */
} snr_in_t;

/** @brief The run.  Its members are private but for the tests. */
typedef struct {
    snr_io_t io;          /**< where its requests go */
    bool     on;          /**< a run goes */
    uint8_t  port;        /**< 1 to 9 */
    uint8_t  end;         /**< snr_end_t of the last end */
    uint32_t errors;      /**< ends that are errors (servo_test_abort_error()), counted */
    uint8_t  err_end;     /**< the last such end */
    uint16_t stall_ma;    /**< the stall threshold, mA */
    uint8_t  stall_wins;  /**< the node's rule: windows in a row */
    uint8_t  stall_rule;  /**< 0 not sent, 1 sent, 2 taken, 3 refused */
    bool     stall_seq_ok; /**< stall_seq holds the op_seq the rule went at */
    uint8_t  stall_seq;   /**< the window's op_seq when the rule went */
    uint8_t  stall_row;   /**< 50ms sense windows in a row at the threshold or over, each one received */
    bool     have_swin;   /**< last_swin holds a sense window taken */
    uint16_t last_swin;   /**< the last sense window taken (RCNODE_T_SRV_WIN swin) */
    bool     have_win;    /**< last_ms holds a packet's arrival */
    uint32_t last_ms;     /**< the last packet's arrival */
    uint16_t last_num;    /**< its number */
    bool     late_any;    /**< a late gap rode */
    uint32_t late_ms;     /**< the packet that ended it */
    uint32_t lates;       /**< late gaps that rode, counted */
    uint32_t longest_ms;  /**< the longest gap, ms */
    uint32_t lost;        /**< packets missing by number, counted */
    uint32_t wins;        /**< windows handed to the run, counted */
    uint32_t trips0;      /**< the view's trips at the start */
    uint32_t sess0;       /**< the sessions cut at the start */
    bool     asked;       /**< an ask waited at the last watch: the three
                               below hold */
    uint32_t safe0;       /**< the view's safe_asks as it began */
    uint32_t errs0;       /**< the view's node_errs as it began */
    bool     powered;     /**< the rail and the port were seen on in it */
    uint32_t start_ms;    /**< the start */
    srv_win_cursor_t cur; /**< the packets taken from the view */
} snr_t;

/**
 * @brief The 4d rule for one gap between two packets.
 * @param gap_ms        Arrival less the arrival before, ms.
 * @param period_ms     The stream's period, ms, 50 or 100.
 * @param late_any      A late gap rode before.
 * @param since_late_ms This arrival less that late gap's, ms.
 * @return An snr_gap_t.
 */
snr_gap_t snr_gap_judge(uint32_t gap_ms, uint32_t period_ms, bool late_any,
                        uint32_t since_late_ms);

/**
 * @brief The node's answer to a stall rule the run sent: taken, refused,
 *        or a stall stop naming a channel, from the window's op fields.
 * @param v      The view.
 * @param rule   0 not sent, 1 sent, 2 taken, 3 refused; moved from 1.
 * @param seq_ok Whether @p seq holds the op_seq the rule went at.
 * @param seq    That op_seq; set at the answer.
 * @return The channel the node stopped for, 1 to 9; 0 none.
 */
uint8_t snr_stall_answer(const srv_view_t *v, uint8_t *rule, bool *seq_ok,
                         uint8_t *seq);

/**
 * @brief The node's rule's windows for a stall time: @p ms in whole
 *        periods, rounded up, 1 to SNR_STALL_WINS_MAX.
 * @param ms        The time at the threshold that is a stall.
 * @param period_ms The stream's period, ms; 0 reads as 50.
 * @return The windows.
 */
uint8_t snr_stall_wins(uint32_t ms, uint32_t period_ms);

/**
 * @brief Clear: no run.
 * @param r  The run; NULL does nothing.
 * @param io Where requests go; NULL sends none.
 */
void snr_init(snr_t *r, const snr_io_t *io);

/**
 * @brief Start on node port @p port: the stall rule asked, the windows
 *        taken from the next packet on.
 * @param r        The run.
 * @param port     1 to 9.
 * @param stall_ma The stall threshold, mA: 1 to 32767.
 * @param stall_ms The time at it that is a stall, ms.
 * @param in       The view and the sessions cut now.
 * @param now_ms   The clock, ms.
 * @return false for a port or threshold out of range, a run under way,
 *         or no node with a current window: nothing asked.
 */
bool snr_start(snr_t *r, unsigned port, uint16_t stall_ma, uint32_t stall_ms,
               const snr_in_t *in, uint32_t now_ms);

/**
 * @brief The windows that came since the last call, as the run's meter;
 *        the gap rule and the panel's stall judgment on the way.  Taken
 *        only while a run goes; the packets are passed by otherwise.
 * @param r      The run.
 * @param in     The view; NULL takes nothing.
 * @param now_ms The clock, ms.
 * @param out    Receives the windows, oldest first.
 * @param max    Its room; SRV_WIN_RING (8) takes every packet the view holds.
 * @return The windows written; 0 once an end came on the way.
 */
size_t snr_windows(snr_t *r, const snr_in_t *in, uint32_t now_ms,
                   servo_test_win_t *out, size_t max);

/**
 * @brief The watch: the panel's STOP, the node, its stream, a rail trip,
 *        the node's stall stop, a session cut, the node leaving ARMED.
 * @param r      The run.
 * @param in     What it watches; NULL reads as no node.
 * @param now_ms The clock, ms.
 * @return The end it came to now; SNR_END_NONE while it goes on or none
 *         goes.
 */
snr_end_t snr_watch(snr_t *r, const snr_in_t *in, uint32_t now_ms);

/**
 * @brief An end from outside: the run's steps over (SNR_END_DONE), the
 *        operator's STOP on the press or the screen left (SNR_END_USER),
 *        or a run whose own steps ended it as an error (SNR_END_STOP: every
 *        output off).  Nothing without a run.
 * @param r   The run.
 * @param why The end.
 */
void snr_stop(snr_t *r, snr_end_t why);

/**
 * @brief Whether a run goes.
 * @param r The run; NULL is not.  @return true while it does.
 */
bool snr_running(const snr_t *r);

/**
 * @brief The run's end as the reports and the band word it
 *        (servo_test.h's reasons).
 * @param end snr_end_t.
 * @return The reason; SERVO_TEST_AB_NONE for none and DONE.
 */
servo_test_abort_t snr_abort_of(snr_end_t end);

#ifdef __cplusplus
}
#endif
