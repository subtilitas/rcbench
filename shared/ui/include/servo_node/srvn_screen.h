/**
 * @file
 * @brief SERVO NODE (SCREEN_SERVO_NODE), from the last tile of the SERVO
 *        hub: the servo node's 9 channels, its rail and its ports, over
 *        Bluetooth LE.  Its home tag returns to the hub.
 *
 * The frame every tab shares (body coordinates, the band above):
 *
 * | Part | Box | Content |
 * | --- | --- | --- |
 * | tabs | y 4-44 | CHANNELS, PASS, POWER, GRAPH, LOG, TEST, BUS, 140px each from x 12 |
 * | rail strip | y 50-92 | the RAIL button; the rail's state, set point, VIN, total current, ports on, the stream's rate and gaps |
 * | body | y 96-436 | the tab |
 * | footer | y 444-492 | the tab's name and the node's live outputs; ARM or DISARM; nothing right |
 *
 * GRAPH (srvn_graph.h): a tile a channel, 3 x 3, each one trace of the
 * last 10s or 60s of its current, pulse (in white, out in cyan) or port
 * voltage, with its value now and, for current, its peak since RESET
 * PEAKS.  A window the radio lost breaks the trace.  SCALE: OWN gives each
 * tile the top its own trace needs (1A, 2A, 3A, 5A or 10A; the voltage's
 * range), SHARED one for all 9.  A tap on a tile opens its channel view.
 *
 * LOG (srv_log.h): the servo node's RSRVnnn.CSV: its file, folder, what
 * started it, time, rows and gaps, the last 8 rows of one channel, START
 * LOG and STOP LOG, and GRAPH, which opens the last log in LOGS.
 *
 * TEST (srvn_test.h): the automatic test on up to 9 servos in one run.
 * Left: the run's state, CHANNELS, MOVE, SAG LIMIT and HV SERVO, the steps
 * and limits SERVO > TEST sets, and HOLD 2s: ARM + START, which becomes
 * STOP TEST (on the press) while the run goes; GRAPH and REPORT open the
 * last run's NTESTnnn files.  Right: a row a run channel with its verdict
 * and figures; a tap on a row lists that channel's figures per step.
 * HV SERVO's ON is a 2s hold (7.40V and 8.40V steps); its OFF a tap.
 *
 * BUS (srvn_bus.h): a row a port: what its wire carries (SERVO PWM with
 * its rate and range or the receiver input it passes, a throttle, a
 * programming port, the programmer whose session holds it), the session's
 * state or READ ALL 9's finding, the port's power.  The foot row opens
 * KST, HITEC, ESC WIRE or YGE on the selected port; HOLD 2s: READ ALL 9
 * reads the servo on each port, one port on at a time, and becomes LEAVE
 * (on the press) while it runs.
 *
 * Every control that switches the node's power on is a 2s hold: RAIL ON,
 * a port's ON, ACTIVE PORTS ON, a raise of the set point while the rail
 * is on, and ARM, which opens the node's ARM card (the node takes ARM
 * only after a 2s hold on its own screen).  Every OFF acts on the press,
 * whatever other press is held: RAIL OFF, PORT OFF, ALL PORTS OFF and
 * DISARM.  A source change is a tap, taken while the node is SAFE only:
 * nothing is driven before ARM (decision 6).
 *
 * The screen hands its requests out (srvn_screen_take()) and takes the
 * node's view each frame (srvn_screen_set_view()).  A figure older than
 * 300ms reads "--" (srvn_model.h).  A refusal of the node shows in the
 * alert band as a notice; a rail trip as an alert.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "gfx.h"
#include "srv_log.h"
#include "srv_node.h"
#include "srvn_graph.h"
#include "srvn_req.h"
#include "srvn_test.h"
#include "ui_screen.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The tabs. */
typedef enum {
    SRVN_TAB_CHANNELS = 0, /**< one row a channel */
    SRVN_TAB_PASS,         /**< receiver in against servo out */
    SRVN_TAB_POWER,        /**< the rail and the 9 port switches */
    SRVN_TAB_GRAPH,        /**< the 9 traces */
    SRVN_TAB_LOG,          /**< RSRVnnn.CSV */
    SRVN_TAB_TEST,         /**< up to 9 servos in one run */
    SRVN_TAB_BUS,          /**< each wire, the programmers, READ ALL 9 */
    SRVN_TABS              /**< the number of tabs */
} srvn_tab_t;

/** @brief The parts a press lands on; k picks one of a row of them. */
typedef enum {
    SRVN_P_NONE = 0,     /**< no part: beside every control */
    SRVN_P_TAB,          /**< k: the tab */
    SRVN_P_RAIL,         /**< the rail strip's button */
    SRVN_P_ARM,          /**< the footer's ARM, DISARM or confirm */
    SRVN_P_ROW,          /**< k: a CHANNELS row, opens the channel view */
    SRVN_P_SRC,          /**< k: a source tag on CHANNELS or PASS */
    SRVN_P_LIST,         /**< k: a row of the source list, 0 to 3 */
    SRVN_P_ALL_PASS,     /**< PASS: ALL PASS-THROUGH */
    SRVN_P_ALL_BENCH,    /**< PASS: ALL BENCH */
    SRVN_P_RESET_COUNTS, /**< PASS: RESET COUNTS */
    SRVN_P_MV_DOWN,      /**< POWER: -0.1 */
    SRVN_P_MV_UP,        /**< POWER: +0.1 */
    SRVN_P_MV_SET,       /**< POWER: the set point's tag, the raise's hold */
    SRVN_P_PORT,         /**< k: POWER: a port tile's button */
    SRVN_P_ALL_OFF,      /**< POWER: ALL PORTS OFF */
    SRVN_P_ACTIVE_ON,    /**< POWER: HOLD 2s: ACTIVE PORTS ON */
    SRVN_P_CH_PREV,      /**< channel view: the channel before */
    SRVN_P_CH_NEXT,      /**< channel view: the channel after */
    SRVN_P_CH_PEAKS,     /**< channel view: RESET PEAKS */
    SRVN_P_CH_BACK,      /**< channel view: BACK TO CHANNELS */
    SRVN_P_CH_PORT,      /**< channel view: its port's OFF or hold ON */
    SRVN_P_CH_SRC,       /**< channel view: its source tag */
    SRVN_P_SPAN,         /**< k: GRAPH: 10s, 60s */
    SRVN_P_QTY,          /**< k: GRAPH: CURRENT, PULSE, VOLTAGE */
    SRVN_P_SCALE,        /**< GRAPH: SCALE: OWN or SHARED */
    SRVN_P_G_PEAKS,      /**< GRAPH: RESET PEAKS */
    SRVN_P_TILE,         /**< k: GRAPH: a channel's tile, opens its view */
    SRVN_P_LOG_RUN,      /**< LOG: START LOG or STOP LOG */
    SRVN_P_LOG_GRAPH,    /**< LOG: GRAPH, the last log in LOGS */
    SRVN_P_LOG_PREV,     /**< LOG: the rows' channel before */
    SRVN_P_LOG_NEXT,     /**< LOG: the rows' channel after */
    SRVN_P_T_CHANS,      /**< TEST: the CHANNELS tag, opens its list */
    SRVN_P_T_MOVE,       /**< TEST: the MOVE tag, opens its list */
    SRVN_P_T_SAG,        /**< TEST: the SAG LIMIT tag, opens its list */
    SRVN_P_T_HV,         /**< TEST: HV SERVO: a 2s hold to ON, a tap to OFF */
    SRVN_P_T_RUN,        /**< TEST: HOLD 2s: ARM + START, or STOP TEST */
    SRVN_P_T_GRAPH,      /**< TEST: the last run's CSV in LOGS */
    SRVN_P_T_REPORT,     /**< TEST: the last run's report */
    SRVN_P_T_ROW,        /**< k: TEST: a run channel's row, its steps */
    SRVN_P_T_LIST,       /**< k: TEST: a row of the open list */
    SRVN_P_B_ROW,        /**< k: BUS: a port's row, selects it */
    SRVN_P_B_PROG,       /**< k: BUS: KST, HITEC, ESC WIRE, YGE on it */
    SRVN_P_B_READ,       /**< BUS: HOLD 2s: READ ALL 9, or LEAVE */
    SRVN_P_B_CANCEL,     /**< BUS: the question's CANCEL */
    SRVN_P_B_GO,         /**< BUS: the question's HOLD 2s: READ ALL 9 */
    SRVN_P_COUNT
} srvn_part_t;

/** @brief The first of TEST's parts. */
#define SRVN_P_T_FIRST SRVN_P_T_CHANS

/** @brief The source list's rows: OFF, PASS-THROUGH, BENCH, ALL 9 to
 *         PASS-THROUGH. */
#define SRVN_LIST_ROWS 4

/**
 * @brief The screen, for the router.
 * @return Its table.
 */
const ui_screen_t *srvn_screen(void);

/**
 * @brief The screen's name in the language showing: the title, the hub's
 *        tile and the tile's name for the Dial.
 * @return SERVO NODE, German SERVO MODUL.
 */
const char *srvn_screen_name(void);

/** @brief Draw the screen whole on its next frames. */
void srvn_screen_invalidate(void);

/**
 * @brief The node's view, every frame, shown or not: the hub's tile reads
 *        it too.  A new window packet adds to the channel view's 10s
 *        traces; a refusal the node reports since the last view, and a
 *        rail trip, show in the alert band while the screen is on top.
 * @param v      The view; NULL clears it.
 * @param now_ms The clock the view was taken at, ms.
 */
void srvn_screen_set_view(const srv_view_t *v, uint32_t now_ms);

/**
 * @brief The view last handed in.
 * @return It; never NULL.
 */
const srv_view_t *srvn_screen_view(void);

/**
 * @brief Another screen's OFF of node port S @p k (the KST and HITEC READY
 *        card's supply row): queued as the screen's own port OFF.
 * @param k 1 to 9; any other value does nothing.
 */
void srvn_screen_port_off(unsigned k);

/**
 * @brief The next request for the controller.  The OFFs
 *        (srvn_req_is_off()) come first, SAFE, the rail, the ports in one
 *        mask, SOURCE OFF in one mask: each is a flag or a mask, so none is
 *        ever dropped, and each drops the queued ONs it undoes (an ARM for
 *        SAFE).  The other requests follow, oldest first, from a queue of
 *        16; one that finds it full is dropped.
 * @param out Receives it; NULL drops it.
 * @return false with none queued.
 */
bool srvn_screen_take(srvn_req_t *out);

/**
 * @brief Whether SERVO NODE is on top.
 * @return true while it is.
 */
bool srvn_screen_open(void);

/**
 * @brief Where a part is, in body coordinates.
 * @param p The part.  @param k Its index for a row of them.
 * @return Its box; an empty one at (0, 0) for none.
 */
gfx_rect_t srvn_part_rect(srvn_part_t p, int k);

/**
 * @brief The tab shown.  @return An srvn_tab_t.
 */
srvn_tab_t srvn_screen_tab(void);

/**
 * @brief The channel view's channel, 0 to 8; -1 while it is closed.
 * @return 0 to 8, or -1.
 */
int srvn_screen_channel(void);

/**
 * @brief The channel whose source list is open, 0 to 8; -1 while closed.
 * @return 0 to 8, or -1.
 */
int srvn_screen_list(void);

/**
 * @brief The 50ms buckets the channel view's 10s traces hold, 0 to 200
 *        (srvn_graph_count()); 0 again whenever no current window stands
 *        (the link's end, another node, a stalled stream) or the stream's
 *        count falls.  @return 0 to 200 buckets.
 */
int srvn_screen_trace_count(void);

/** @brief GRAPH's quantities. */
typedef enum {
    SRVN_GQ_CURRENT = 0, /**< the mean current */
    SRVN_GQ_PULSE,       /**< pulse in and out */
    SRVN_GQ_VOLT,        /**< the port's mean voltage */
    SRVN_GQS             /**< the number of choices */
} srvn_gq_t;

/**
 * @brief Where the servo node's log rows go and where the logger's word
 *        comes from: the panel's logger (panel_srvlog.c), a host test's
 *        memory.  Without one no row goes and no word comes.
 * @param io   The rows' sink; NULL none.
 * @param card Fills the logger's last word; NULL none.
 * @param ctx  Passed to @p card.
 */
void srvn_screen_set_log_io(const srv_log_io_t *io,
                            void (*card)(void *ctx, srv_log_card_t *out),
                            void *ctx);

/**
 * @brief The servo node's log (srv_log.h), for the logger's level and the
 *        tests.  @return It; never NULL.
 */
const srv_log_t *srvn_screen_log(void);

/**
 * @brief The traces (srvn_graph.h).  @return They; never NULL.
 */
const srvn_graph_t *srvn_screen_graph(void);

/** @brief GRAPH's span.  @return An srvn_span_t. */
srvn_span_t srvn_screen_span(void);

/** @brief GRAPH's quantity.  @return An srvn_gq_t. */
srvn_gq_t srvn_screen_gq(void);

/** @brief GRAPH's scale is one for all 9.  @return true for SHARED. */
bool srvn_screen_shared(void);

/**
 * @brief The set point the POWER tab's keys hold, mV; 0 before one is
 *        read.  @return mV, or 0.
 */
uint16_t srvn_screen_mv(void);

/**
 * @brief TEST's commands for the node's BENCH channels, the newest; taken
 *        once.  None while no run drives.
 * @param out Receives RCNODE_SRV_CH commands.
 * @return false with none owed.
 */
bool srvn_screen_take_cmd(uint16_t *out);

/**
 * @brief Another screen's request to the node, into this screen's queue
 *        as one of its own: an OFF is never dropped and drops the ONs
 *        queued before it.  The SERVO screen's LIMIT RUN and RUDDER AUTO
 *        on a node port (servo_node_runs.c).
 * @param kind The request.  @param on Its on.  @param a Its a.
 * @param b Its b.
 */
void srvn_screen_ask(srvn_req_kind_t kind, uint8_t on, uint16_t a, uint16_t b);

/**
 * @brief SERVO > TEST on node port S@p k: TEST's run (srvn_test.h) on that
 *        port alone, with SERVO > TEST's steps and limits and @p hv as HV
 *        SERVO.  With @p start the run starts (SERVO > TEST's 2s hold is
 *        its START) and shows on the TEST tab; the caller opens SERVO NODE.
 * @param k     1 to 9.
 * @param hv    HV SERVO: the 7.4V and 8.4V steps run.
 * @param start Start it; false only judges.
 * @param buf   Receives a refusal's line.  @param n Its size.
 * @return The refusal's line, or NULL when the run takes it (and, with
 *         @p start, started); NULL for @p k out of range.
 */
const char *srvn_screen_test_port(unsigned k, bool hv, bool start, char *buf,
                                  size_t n);

/**
 * @brief The set points a grant names for the TEST of servo_run.h that its
 *        hold just started: the run's steps and the brown-out walk's start,
 *        out of the settings its hold took (srvn_screen_test_keep()).
 * @param hv HV SERVO: the 7.4V and 8.4V steps run.
 * @param mv Receives them, mV.
 * @param n  Room.
 * @return How many.
 */
size_t srvn_screen_test_mvs(bool hv, uint16_t *mv, size_t n);

/**
 * @brief The voltages TEST's next run puts on the node's rail, out of the
 *        same settings its start takes.
 * @param hv HV SERVO: the 7.4V and 8.4V steps run.
 * @param mv Receives the steps, mV, SNT_STEPS_MAX at most.
 * @param bo Receives the brown-out walk's start and floor, mV; 0 and 0
 *           without one.
 * @return How many steps.
 */
uint8_t srvn_screen_test_steps(bool hv, uint16_t *mv, uint16_t bo[2]);

/**
 * @brief The hold of a configuration of servo_run.h went: its next start on a
 *        node port runs with the settings as they are now, whatever changes
 *        while the port is set up.
 */
void srvn_screen_test_keep(void);

/** @brief TEST's run for servo_run.h: its state and its figures.
 *  @return it, never NULL */
const snt_t *srvn_screen_test_run(void);

/**
 * @brief TEST's run ended from outside, on the press; nothing without one.
 * @param why The end.
 */
void srvn_screen_test_end(snt_end_t why);

/**
 * @brief The last run's files as the logger named them.
 * @param dir  Receives their folder.  @param dn Its size.
 * @param name Receives the CSV's name.  @param nn Its size.
 * @return false with nothing received while there are none.
 */
bool srvn_screen_test_file(char *dir, size_t dn, char *name, size_t nn);

/**
 * @brief The servo whose folder takes the files of TEST's run: the one of a
 *        configuration of servo_run.h.
 * @return Its id; "" for the User log folder.
 */
const char *srvn_screen_test_servo(void);

/** @brief Whether SAG LIMIT has a choice of @p mv.
 *  @param mv mV, 0 OFF  @return true when SAG LIMIT has a choice of @p mv */
bool srvn_screen_test_sag_ok(uint16_t mv);

/**
 * @brief TEST's next line for the card (srvn_test.h's snt_peek()).
 * @param text Receives the line.
 * @return SNT_OUT_*.
 */
uint8_t srvn_screen_test_peek(const char **text);

/** @brief TEST's line srvn_screen_test_peek() handed out is taken. */
void srvn_screen_test_pop(void);

/**
 * @brief The logger's answer to TEST's OPEN: where the run's files went.
 * @param dir   Their folder.  @param name The CSV's name, "" none.
 * @param mount The mount they were written on.
 */
void srvn_screen_test_files(const char *dir, const char *name, unsigned mount);

/**
 * @brief Whether the logger still holds a test's OPEN or END: TEST takes
 *        no START until it has answered.
 * @param busy It does.
 */
void srvn_screen_test_logger_busy(bool busy);

/**
 * @brief Whether a TEST run goes or its files still have lines.
 * @return true when a TEST run goes or its files still have lines.
 */
bool srvn_screen_test_busy(void);

/**
 * @brief Frame task: whether a TEST run is past PREP (snt_watched()): the
 *        node may be ARMED with its rail and ports on, so the render
 *        watchdog watches it.
 * @return true while it is.
 */
bool srvn_screen_test_watched(void);
/**
 * @brief Whether BUS's READ ALL 9 is under way, from its hold to its end.
 * @return true while it is.
 */
bool srvn_screen_read_all_on(void);

/**
 * @brief Frame task: the TEST START holds taken since power-up.  The panel
 *        stamps the touch stream when the count moves, as it stamps a
 *        local ARM, and checks the run's ARM against it.
 * @return The count.
 */
uint32_t srvn_screen_test_starts(void);

/**
 * @brief Frame task: the panel refused the run's ARM.  A run waiting at ARM
 *        ends, SAFE asked; nothing else changes.
 * @param touch A touch was lost since START (arm_watch_take_ok()):
 *              SNT_END_TOUCH; else SNT_END_ARM.
 */
void srvn_screen_test_arm_refused(bool touch);

/**
 * @brief TEST's ends that are errors, counted: the panel acts on each new
 *        count as on an error (srvn_test.h).
 * @return The count.
 */
uint32_t srvn_screen_test_errors(void);

/**
 * @brief The alert band's line for TEST's last error.
 * @param buf Receives it.  @param n Its size.
 * @return buf.
 */
const char *srvn_screen_test_alert(char *buf, size_t n);

#ifdef __cplusplus
}
#endif
