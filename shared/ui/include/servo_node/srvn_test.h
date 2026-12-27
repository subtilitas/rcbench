/**
 * @file
 * @brief SERVO NODE > TEST: the automatic test on up to 9 servos of the
 *        servo node in one run, with the node's rail as the supply and
 *        each port's INA3221 channel as that servo's meter.  Pure C, run
 *        by the frame task beside the SERVO NODE screen (srvn_screen.h),
 *        under the host suite (test_srvn_test).
 *
 * A run, in its order:
 *
 * | State | What happens | Ends |
 * | --- | --- | --- |
 * | PREP | SOURCE BENCH asked for the run's channels whose source is another, the first step's set point asked | sources BENCH and the set point read back: ARM; SNT_PREP_MS (3000ms): ended, nothing switched on |
 * | ARM | ARM asked (the screen's 2s hold fired); the node's card waits for its 2s hold | the node's frame reads ARMED after one that did not: POWER; the card closed or SNT_CARD_MS (11000ms): ended, SAFE |
 * | POWER | the node's stall rule (SRV_STALL), every channel at its center, RAIL ON, then each run port's ON | rail STATE ON within SNT_TOL_MV (50mV) of the step and every run port on: the first step; SNT_RAIL_MS (3000ms) or more after the ON: error |
 * | SET | a later step's set point | the rail within 50mV of it; 3000ms or more: error |
 * | SETTLE | all at center, SETTLE of SERVO > TEST | its time |
 * | IDLE | all at center: idle current and its noise per channel | SNT_IDLE_MS (1000ms) |
 * | ONE | each channel in turn to the high end (OUT), held (HOLD), back to center (BACK); the others hold center | each move's arrival or 3000ms plus SNT_LAG_MS; HOLD the longer of DWELL and 600ms |
 * | ALL | every channel to the high end at once, held, back | as ONE |
 * | BROWN-OUT | from 5.00V down by STEP to LOWEST VOLTAGE: SET, SETTLE, IDLE, all to the high end and back | every channel's movement gone, or the floor |
 * | END | the stall rule ended, the run's ports, the rail and SAFE off on the press, the report written | the node reads SAFE: the sources as they were before the run |
 *
 * A window is read when it arrives (srv_win.h): IDLE and HOLD take the
 * windows that arrive SNT_LAG_MS (150ms) or more after the phase began,
 * so a window measured before the command is in neither.  A move is
 * judged by servo_move.h's rules, one window's mean current a sample.
 * Travel time is not judged: 50ms windows do not time a move (screen
 * decision 10).
 *
 * Verdict per channel: FAIL for idle current over IDLE CURRENT, holding
 * current over HOLDING CURRENT (0 is not checked), or a window's mean at
 * Stall threshold or over; NOT MEASURABLE for a counted move that showed
 * no movement; else PASS.  The run fails when a channel fails or a step's
 * sag, the set point less the lowest window mean of a run port, reaches
 * SAG LIMIT (default SNT_SAG_DEF_MV, 0.50V; 0 is not checked).
 *
 * What ends a run, every one with the stall rule ended, the run's ports
 * and the rail off and SAFE, all asked at once (an OFF goes before every
 * other write of the node's controller):
 *
 * | End | Error (counted in errors: the panel latches STOP) |
 * | --- | --- |
 * | STOP TEST, on the press | no |
 * | the panel's STOP, the node leaving ARMED, the node or its stream lost (300ms), the screen left, a rail trip | no: each is an error or a stop where it is found |
 * | the node's stall stop (its frame leaves ARMED with the stall named in the window's op fields) | no: the node's STOP is the panel's error (bench_pair.h) |
 * | a channel at Stall threshold or over for 2 windows more than the node's rule asks while the node stays ARMED | yes (the node did not stop) |
 * | the rail not ready SNT_RAIL_MS after an ON or a step's set point | yes |
 * | a second late window gap (2 periods + 50ms to 300ms) within 10s of the first | yes (decision 4d) |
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

#include "servo_move.h"
#include "srv_node.h"
#include "srvn_req.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and limits. @{ */
#define SNT_PREP_MS       3000u  /**< sources and set point read back before ARM */
#define SNT_CARD_MS      11000u  /**< the node's card: PAIR_CARD_MS */
#define SNT_RAIL_MS       3000u  /**< the rail ready after its ON or a step */
#define SNT_TOL_MV          50u  /**< the rail within this of the step, mV */
#define SNT_IDLE_MS       1000u  /**< IDLE's time: SERVO_TEST_IDLE_MS */
#define SNT_HOLD_MIN_MS    600u  /**< the shortest HOLD: SERVO_TEST_HOLD_MIN_MS */
#define SNT_LAG_MS         150u  /**< a window arrives up to this after it closed */
#define SNT_CMD_AGAIN_MS   100u  /**< the commands handed again this often while the run drives */
#define SNT_STALE_MS       300u  /**< a window gap this long ends the run */
#define SNT_LATE_EXTRA_MS   50u  /**< late: 2 periods plus this */
#define SNT_LATE_EVERY_MS 10000u /**< one late gap rides in this */
#define SNT_SAFE_MS       3000u  /**< SAFE awaited after the end, for the sources */
#define SNT_STALL_MS      1000u  /**< the stall rule's time: SERVO_TEST_STALL_ABORT_MS */
#define SNT_STALL_EXTRA      2u  /**< windows past the node's rule for the panel's own stop */
#define SNT_SAG_DEF_MV     500u  /**< SAG LIMIT's default, mV (decision 13) */
#define SNT_BO_START_MV   5000u  /**< the brown-out walk's start, mV */
#define SNT_STEPS_MAX        4u  /**< characterisation steps: 4.8, 6.0, 7.4, 8.4V */
#define SNT_BO_MAX          31u  /**< brown-out voltages at most */
#define SNT_HV_MV         6000u  /**< a step over this needs HV SERVO */
#define SNT_ROWS            16u  /**< CSV rows held for the card */
#define SNT_LINE_MAX       576u  /**< a line of the files, bytes: the CSV header for 9 channels is 558 characters */
/** @} */

/** @brief Where a run stands. */
typedef enum {
    SNT_IDLE = 0,   /**< no run */
    SNT_PREP,       /**< sources and set point asked */
    SNT_ARM,        /**< ARM asked, the node's card waits */
    SNT_POWER,      /**< rail and ports switched on */
    SNT_SET,        /**< a step's set point */
    SNT_SETTLE,     /**< settling at center */
    SNT_IDLE_PH,    /**< idle current at center */
    SNT_OUT,        /**< a move to the high end */
    SNT_HOLD,       /**< held there */
    SNT_BACK,       /**< the move back to center */
    SNT_END,        /**< ended: waits for SAFE to restore the sources */
} snt_state_t;

/** @brief Which moves a step makes (MOVE). */
typedef enum {
    SNT_MOVE_BOTH = 0, /**< ONE BY ONE, then ALL TOGETHER */
    SNT_MOVE_ONE,      /**< ONE BY ONE */
    SNT_MOVE_ALL,      /**< ALL TOGETHER */
    SNT_MOVES          /**< the number of orders */
} snt_move_t;

/** @brief How the last run ended. */
typedef enum {
    SNT_END_NONE = 0,  /**< none yet */
    SNT_END_DONE,      /**< every step run */
    SNT_END_USER,      /**< STOP TEST */
    SNT_END_STOP,      /**< the panel's STOP or an error */
    SNT_END_LINK,      /**< the node lost: no frame for 500ms */
    SNT_END_STREAM,    /**< no window for 300ms */
    SNT_END_LATE,      /**< a second late gap within 10s */
    SNT_END_LEFT,      /**< the node left ARMED */
    SNT_END_SCREEN,    /**< SERVO NODE left */
    SNT_END_TRIP,      /**< the rail tripped */
    SNT_END_STALL,     /**< the node's stall stop */
    SNT_END_STALL_P,   /**< the panel's stall stop */
    SNT_END_RAIL,      /**< the rail not ready in 3000ms */
    SNT_END_PREP,      /**< sources or set point not read back */
    SNT_END_CARD,      /**< the node's card closed or timed out */
    SNT_END_TOUCH,     /**< the ARM refused: a touch lost since START */
    SNT_END_CMD,       /**< the node took no commands: srv_node.h's error */
    SNT_END_ARM,       /**< the node's ARM not taken: refused, or a SAFE or an
                            OFF came after it */
    SNT_END_IOMCU,     /**< the panel's own IOmcu lost during a start */
    SNT_END_FAULT,     /**< a fault of it during a start */
    SNT_END_NSTOP,     /**< STOP pressed at the node */
    SNT_END_NERR,      /**< an error at the node during a start */
    SNT_ENDS           /**< the number of ends */
} snt_end_t;

/** @brief Why a START is refused. */
typedef enum {
    SNT_WHY_OK = 0,     /**< taken */
    SNT_WHY_RUNNING,    /**< a run or its files still go */
    SNT_WHY_NO_NODE,    /**< no node with a current frame */
    SNT_WHY_NO_STREAM,  /**< no current window */
    SNT_WHY_STOPPED,    /**< the panel stands stopped */
    SNT_WHY_NOT_SAFE,   /**< the node is not SAFE */
    SNT_WHY_NO_CHANS,   /**< no channel chosen */
    SNT_WHY_NO_SLOT,    /**< a channel has no SERVO PWM slot or is a throttle */
    SNT_WHY_BEC,        /**< a channel's port has its own source */
    SNT_WHY_NO_STEPS,   /**< no step: the steps are off, or 7.4V and 8.4V need HV SERVO */
    SNT_WHY_NO_SET,     /**< the set point is not read yet */
    SNT_WHY_LOG,        /**< LOG's manual log runs: STOP LOG first */
    SNT_WHY_OFF_LATE,   /**< the node has not taken an OFF (srv_node_off_late()) */
} snt_why_t;

/** @brief A verdict. */
typedef enum {
    SNT_V_NONE = 0,    /**< not judged */
    SNT_V_PASS,        /**< pass */
    SNT_V_FAIL,        /**< fail */
    SNT_V_UNSEEN,      /**< NOT MEASURABLE: a move showed no movement */
} snt_verdict_t;

/** @brief Why a channel failed: bits. @{ */
#define SNT_F_IDLE  0x01u  /**< idle current over IDLE CURRENT */
#define SNT_F_HOLD  0x02u  /**< holding current over HOLDING CURRENT */
#define SNT_F_STALL 0x04u  /**< a window at Stall threshold or over */
/** @} */

/** @brief What a run is set to: the tab's choices and SERVO > TEST's. */
typedef struct {
    uint16_t chans;       /**< the run's channels, bit k S<k+1> */
    uint8_t  move;        /**< snt_move_t */
    uint16_t sag_mv;      /**< SAG LIMIT, mV; 0 not checked */
    bool     hv;          /**< HV SERVO: 7.4V and 8.4V steps run */
    uint16_t held;        /**< the number of START's 2s hold for its first set
                               point (srv_node_held()); 0 for none */
    uint8_t  n_steps;     /**< steps chosen */
    uint16_t steps_mv[SNT_STEPS_MAX]; /**< their set points, mV, rising */
    uint32_t settle_ms;   /**< SETTLE */
    uint32_t dwell_ms;    /**< DWELL: the hold at the end */
    uint8_t  range_pct;   /**< TEST RANGE: the high end, % of the half travel */
    bool     brownout;    /**< BROWN-OUT */
    uint16_t bo_floor_mv; /**< its LOWEST VOLTAGE, mV */
    uint16_t bo_step_mv;  /**< its STEP, mV */
    uint16_t idle_max_ma; /**< IDLE CURRENT, mA; 0 not checked */
    uint16_t hold_max_ma; /**< HOLDING CURRENT, mA; 0 not checked */
    uint16_t stall_ma;    /**< Stall threshold, mA */
    bool     files;       /**< USER LOGS: the run writes NTESTnnn files */
} snt_cfg_t;

/** @brief Where the run's requests go: the screen's queue (srvn_screen.c)
 *         or a test's record. */
typedef struct {
    /** @brief A request: kind, on, a and b as srvn_req_t's. */
    void (*ask)(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                uint16_t b);
    /** @brief The BENCH commands, RCNODE_SRV_CH of them. */
    void (*cmd)(void *ctx, const uint16_t *cmd);
    void *ctx;   /**< passed to both */
} snt_io_t;

/** @brief One channel's figures at one step. */
typedef struct {
    int32_t  idle_ma;   /**< idle mean, mA */
    int32_t  hold_ma;   /**< holding mean, mA */
    int32_t  peak_ma;   /**< highest window maximum, mA */
    uint16_t low_mv;    /**< lowest window mean voltage, mV; valid with low_ok */
    uint8_t  moves;     /**< counted moves */
    uint8_t  seen;      /**< of them with movement */
    bool     idle_ok;   /**< idle_ma holds a mean */
    bool     hold_ok;   /**< hold_ma holds a mean */
    bool     low_ok;    /**< low_mv holds a reading, 0mV included */
} snt_cell_t;

/** @brief One step's figures. */
typedef struct {
    uint16_t   mv;         /**< its set point */
    bool       run;        /**< it began (SETTLE reached) */
    uint16_t   rail_low_mv; /**< lowest rail reading, mV; 0 none */
    int32_t    total_ma;   /**< highest sum of the run channels' window means, mA */
    uint16_t   sag_mv;     /**< set point less the lowest port mean, mV */
    snt_cell_t c[RCNODE_SRV_CH]; /**< per channel */
} snt_step_t;

/** @brief A move's measurement and its channel. */
typedef struct {
    servo_move_t m;  /**< servo_move.h's state */
    bool         on; /**< this channel moves in this segment */
} snt_mv_t;

/** @brief The run.  Its members are private but for the tests. */
typedef struct {
    snt_cfg_t  cfg;          /**< what it was started with */
    snt_io_t   io;           /**< where its requests go */
    uint8_t    st;           /**< snt_state_t */
    uint8_t    end;          /**< snt_end_t of the last end */
    uint8_t    end_ch;       /**< the channel an end names, 1 to 9; 0 none */
    uint32_t   errors;       /**< ends that are errors, counted */
    uint8_t    err_end;      /**< the last such end's snt_end_t */
    uint32_t   runs;         /**< runs started, counted */
    uint32_t   t0;           /**< the state's start */
    uint32_t   run_ms;       /**< the run's start (POWER), for the CSV */
    uint32_t   step_ms;      /**< the step's set point asked: its windows
                                  are those stamped from here */
    uint16_t   ports_off;    /**< ports outside the run switched off at
                                  START: the rail is shared */
    uint32_t   cmd_ms;       /**< the commands last handed */
    uint32_t   ask_ms;       /**< the ARM's or a power write's ask */
    bool       seen_off;     /**< a frame read other than ARMED since the ARM */
    bool       seen_ask;     /**< a frame read ARM ASK since the ARM */
    uint8_t    step;         /**< the step, an index of steps */
    uint8_t    n_steps;      /**< characterisation steps */
    uint8_t    n_bo;         /**< brown-out voltages */
    uint8_t    bo_done;      /**< brown-out voltages walked to their end */
    uint16_t   bo_low_mv;    /**< the lowest of them, mV; 0 none */
    bool       bo;           /**< the step is a brown-out voltage */
    uint8_t    bo_k;         /**< its index */
    bool       group_all;    /**< the moves are ALL TOGETHER */
    uint8_t    who;          /**< ONE BY ONE's channel, 0 to 8 */
    uint16_t   high;         /**< the high end's command */
    uint16_t   src_was;      /**< channels whose source the run changed */
    uint8_t    src_of[RCNODE_SRV_CH]; /**< their sources before, RCNODE_SSRC_* */
    bool       restore;      /**< the sources wait for SAFE */
    uint32_t   trips0;       /**< the view's trips at the start */
    uint32_t   cmd_gaps0;    /**< the view's cmd_gaps at the start */
    bool       stall_seq_ok; /**< stall_seq holds the op_seq the rule went at */
    uint8_t    stall_seq;    /**< the window's op_seq when the rule went */
    uint8_t    stall_rule;   /**< 0 not sent, 1 sent, 2 taken, 3 refused */
    uint8_t    stall_row[RCNODE_SRV_CH]; /**< 50ms sense windows in a row at the threshold, each one received */
    bool       have_swin;    /**< last_swin holds a sense window taken */
    uint16_t   last_swin;    /**< the last sense window taken (RCNODE_T_SRV_WIN swin) */
    uint8_t    stall_wins;   /**< the node's rule: 50ms sense windows in a row */
    bool       have_win;     /**< last_ms holds a window's arrival */
    uint32_t   last_ms;      /**< the last window's arrival */
    uint16_t   last_num;     /**< its number */
    bool       late_any;     /**< a late gap rode */
    uint32_t   late_ms;      /**< its window's arrival */
    uint32_t   lates;        /**< late gaps that rode, counted */
    uint32_t   lost;         /**< windows missing by number, counted */
    uint32_t   gap_ms;       /**< the gap the next CSV row names, ms */
    srv_win_cursor_t cur;    /**< the windows taken from the view */
    /* The phase's sums. */
    float      sum[RCNODE_SRV_CH];   /**< mean current sums, A */
    float      sq[RCNODE_SRV_CH];    /**< their squares */
    uint16_t   n[RCNODE_SRV_CH];     /**< windows in them */
    float      thr_a[RCNODE_SRV_CH]; /**< each channel's move threshold, A */
    float      idle_a[RCNODE_SRV_CH]; /**< its idle level at this voltage, A */
    float      hold_a[RCNODE_SRV_CH]; /**< its holding level, A; -1 none */
    float      out_a[RCNODE_SRV_CH];  /**< the last window mean of OUT at
                                           this voltage, A; -1 none: BACK's
                                           level before it in the brown-out
                                           walk, which has no HOLD */
    snt_mv_t   mv[RCNODE_SRV_CH];    /**< the segment's moves */
    uint16_t   bo_moved;     /**< brown-out: channels that moved at this voltage */
    uint16_t   bo_gone;      /**< channels whose movement is gone */
    uint16_t   bo_mv[RCNODE_SRV_CH]; /**< each one's voltage, mV */
    snt_step_t steps[SNT_STEPS_MAX]; /**< the characterisation steps */
    uint8_t    verdict[RCNODE_SRV_CH]; /**< snt_verdict_t */
    uint8_t    fails[RCNODE_SRV_CH];   /**< SNT_F_* */
    bool       run_fail;     /**< the run's verdict: FAIL */
    bool       sag_fail;     /**< a step's sag reached SAG LIMIT */
    /* The files. */
    bool       files;        /**< this run writes them */
    bool       files_end;    /**< the run ended: the report follows the rows */
    uint8_t    out_st;       /**< snt_fo_t */
    char       rows[SNT_ROWS][SNT_LINE_MAX]; /**< CSV rows for the card */
    uint8_t    rows_head;    /**< the oldest */
    uint8_t    rows_n;       /**< held */
    uint32_t   rows_dropped; /**< rows the card took too slowly for */
    uint16_t   rep_line;     /**< the report's next line */
    char       line[SNT_LINE_MAX]; /**< the line handed out */
    char       node[24];     /**< the node's name for the report */
    uint8_t    minor;        /**< its IOmcu's link protocol minor */
    char       file[24];     /**< NTESTnnn.CSV once the logger named it */
} snt_t;

/** @brief Where the run's files stand. */
typedef enum {
    SNT_FO_NONE = 0, /**< nothing owed */
    SNT_FO_OPEN,     /**< the OPEN owed */
    SNT_FO_HEAD,     /**< the CSV's header owed */
    SNT_FO_ROWS,     /**< rows */
    SNT_FO_REPORT,   /**< the report's lines */
    SNT_FO_END,      /**< the END owed */
} snt_fo_t;

/** @brief What the run hands the card (servo_test_io.h's servo_test_out_t). @{ */
#define SNT_OUT_NONE 0u  /**< nothing */
#define SNT_OUT_OPEN 1u  /**< the run's files open: NTESTnnn.CSV */
#define SNT_OUT_CSV  2u  /**< a CSV row */
#define SNT_OUT_TXT  3u  /**< a report line */
#define SNT_OUT_END  4u  /**< the files are complete */
/** @} */

/**
 * @brief Clear: no run, no figures.
 * @param t The run; NULL does nothing.
 * @param io Where requests go; NULL sends none.
 */
void snt_init(snt_t *t, const snt_io_t *io);

/**
 * @brief The channels a run takes by default: every port with a switch,
 *        no BEC, and a SERVO PWM slot that is no throttle.
 * @param v        The view.
 * @param drivable Bit k: S<k+1> has a SERVO PWM slot that is no throttle.
 * @return Bit k channel k.
 */
uint16_t snt_default_chans(const srv_view_t *v, uint16_t drivable);

/**
 * @brief Why a START would be refused now.
 * @param t        The run.
 * @param cfg      The run's settings.
 * @param v        The view.
 * @param drivable As snt_default_chans().
 * @param bad      Receives the channel a reason names, 0 to 8; may be NULL.
 * @return SNT_WHY_OK when taken.
 */
snt_why_t snt_why(const snt_t *t, const snt_cfg_t *cfg, const srv_view_t *v,
                  uint16_t drivable, unsigned *bad);

/**
 * @brief START, after the tab's 2s hold: the run begins with PREP.
 * @param t        The run.
 * @param cfg      Its settings; copied.
 * @param v        The view.
 * @param drivable As snt_default_chans().
 * @param now_ms   The clock, ms.
 * @return snt_why()'s answer; nothing happens unless SNT_WHY_OK.
 */
snt_why_t snt_start(snt_t *t, const snt_cfg_t *cfg, const srv_view_t *v,
                    uint16_t drivable, uint32_t now_ms);

/**
 * @brief An end from outside: STOP TEST (SNT_END_USER) or SERVO NODE left
 *        (SNT_END_SCREEN), on the press.  Nothing without a run.
 * @param t      The run.
 * @param why    The end.
 * @param now_ms The clock, ms.
 */
void snt_abort(snt_t *t, snt_end_t why, uint32_t now_ms);

/**
 * @brief Every view, shown or not: the new windows, then the state's
 *        watch and its next step.
 * @param t      The run.
 * @param v      The view; NULL reads as no node.
 * @param now_ms The clock, ms.
 */
void snt_view(snt_t *t, const srv_view_t *v, uint32_t now_ms);

/**
 * @brief Whether the render watchdog watches the run: from ARM until it
 *        is back to IDLE, END's wait for SAFE included, when the node may
 *        be ARMED with its rail and ports on.  PREP switches nothing on.
 * @param t The run; NULL is not watched.
 * @return true while a stalled frame task must STOP the bench.
 */
bool snt_watched(const snt_t *t);

/**
 * @brief Whether a run goes: PREP to BACK.
 * @param t The run; NULL is not.  @return true while it does.
 */
bool snt_running(const snt_t *t);

/**
 * @brief Whether the run's files still have lines for the card.
 * @param t The run; NULL is not.  @return true while they do.
 */
bool snt_files_busy(const snt_t *t);

/**
 * @brief The next line for the card, kept until snt_pop().
 * @param t    The run.
 * @param text Receives the line; "" for OPEN and END.
 * @return SNT_OUT_*.
 */
uint8_t snt_peek(snt_t *t, const char **text);

/**
 * @brief The line snt_peek() handed out is taken.
 * @param t The run.
 */
void snt_pop(snt_t *t);

/**
 * @brief The logger's name for the run's CSV, after its OPEN.
 * @param t    The run.
 * @param name NTESTnnn.CSV; "" not written.
 */
void snt_set_file(snt_t *t, const char *name);

/**
 * @brief The CSV's header row.
 * @param cfg The run's settings.
 * @param buf Receives it.  @param n Its size.
 * @return The length.
 */
size_t snt_csv_header(const snt_cfg_t *cfg, char *buf, size_t n);

/**
 * @brief The CSV row of one window.
 * @param t   The run.
 * @param r   The window.
 * @param v   The view, for the rail and the input.
 * @param buf Receives it.  @param n Its size.
 * @return The length.
 */
size_t snt_csv_row(const snt_t *t, const srv_win_rec_t *r,
                   const srv_view_t *v, char *buf, size_t n);

/**
 * @brief Report line @p i of the run, in the language showing.
 * @param t   The run.
 * @param i   The line, from 0.
 * @param buf Receives it.  @param n Its size.
 * @return false past the last line.
 */
bool snt_report_line(const snt_t *t, unsigned i, char *buf, size_t n);

/**
 * @brief An end's words, for the band, the tab and the report.
 * @param end snt_end_t.
 * @return The words; "" for none.
 */
const char *snt_end_text(snt_end_t end);

/**
 * @brief A START refusal's words.
 * @param why The reason.  @param k The channel it names, 0 to 8.
 * @param buf Receives them.  @param n Its size.
 * @return buf.
 */
const char *snt_why_text(snt_why_t why, unsigned k, char *buf, size_t n);

/**
 * @brief The phase's name as the CSV and the tab write it.
 * @param t The run.  @return The name.
 */
const char *snt_phase_name(const snt_t *t);

/**
 * @brief The set point of the step running, mV; 0 none.
 * @param t The run.  @return mV, or 0.
 */
uint16_t snt_step_mv(const snt_t *t);

/**
 * @brief The voltages a configuration runs at: the one source of the run
 *        and of what is said before it.
 * @param cfg The configuration.
 * @param mv  Receives the steps, those over SNT_HV_MV with HV SERVO alone;
 *            SNT_STEPS_MAX at most.
 * @param bo  Receives the brown-out walk's start and floor, mV; 0 and 0
 *            without one.
 * @return How many steps.
 */
uint8_t snt_plan(const snt_cfg_t *cfg, uint16_t *mv, uint16_t bo[2]);

/**
 * @brief The commands a state holds the run's channels at.
 * @param t   The run.
 * @param out Receives RCNODE_SRV_CH commands; RCNODE_CMD_NONE for the
 *            channels outside the run.
 */
void snt_commands(const snt_t *t, uint16_t *out);

#ifdef __cplusplus
}
#endif
