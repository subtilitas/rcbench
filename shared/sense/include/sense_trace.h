/**
 * @file
 * @brief A trace of INA3221 CH1's 1ms samples as text lines, for a debug build
 * of the IOmcu (its SENSE_TRACE build option).
 *
 * No released image links this file.  CH1 here is the schedule's FAST channel
 * (sense_sched.h), CH1 of the one part on a bench set up through SENSE; with no
 * FAST channel nothing is traced but the set-up.
 *
 * Two sides, one on each core, with a ring of records between them:
 *
 *   Core 1  sense_trace_feed(), once per 1ms tick after the schedule has
 *           run.  It reads the schedule's memory and nothing else: no bus
 *           transaction, no clock.  CH1's newest sample comes out of the
 *           schedule's own history (sense_sched_t.hist), CH1's newest bus
 *           voltage and whether the sample was clipped out of the window
 *           being filled.  A voltage is kept
 *           only with the current sample of its tick, so each voltage
 *           line belongs to the sample line before it.  The INA3221's
 *           set-up and state go into the ring as records of their own
 *           when they change, so they keep their place among the
 *           samples.  At most 4 records a call, 2 while the set-up
 *           stands.  A full ring drops the record and counts it; the call
 *           never waits.  A set-up record that found no room is written
 *           again at the next call, and counted each time it finds none.
 *   Core 0  sense_trace_trigger(), sense_trace_pulse(), sense_trace_key()
 *           and sense_trace_pump(), from the main loop.  The pump hands
 *           back whole lines, never more bytes than the caller has room
 *           for, so a write of them does not wait on the console.
 *
 * The ring is single-producer, single-consumer and lock-free: core 1
 * writes a record and then moves head, core 0 reads a record and then
 * moves tail, each index stored with release and loaded with acquire
 * ordering.  Two counts pass beside the ring, both core 1's: the records
 * dropped so far (drops) and the start of the last tick whose records are
 * in (fed).  The ring's size is the caller's, a power of two.
 *
 * Dropped records.  The first record kept after a drop carries the count
 * of the records dropped before it, and a $L line stands before its
 * line.  A sample dropped while a set-up record waits for room is counted
 * after that record: core 1 adds it to the count once the record is in,
 * so a trace that ends at the set-up change does not count it.  A drop
 * with no record kept after it is in drops alone: core 1
 * adds to drops at the drop and stores fed at the end of the tick, core 0
 * reads fed, then drops, then the ring's head.  A ring found empty after
 * the two holds every record kept before them, so drops less the counts
 * those records carried is what was dropped since the last of them; core
 * 0 writes a $L line for it at once and takes it off the count of the
 * record that carries it later.  No end line is written before that: an
 * end line counts every dropped record whose time lies before the
 * trace's end.  It can also count records dropped at or after the end, up
 * to the first record kept there; no later trace counts them again.  A
 * trace that is dropped writes no end line, and its $L lines count for
 * nothing: a later trace that holds the record a count rides on says the
 * count again.
 *
 * A trace.  With no trace running the pump keeps the newest
 * SENSE_TRACE_PRE records, none of them older than the last change of
 * the set-up or the state, and discards the rest.  A trigger starts a
 * trace: the header, the records the ring holds from before the trigger,
 * then every record until the trace's end, SENSE_TRACE_EDGE_MS after a
 * command or a capture edge and SENSE_TRACE_KEY_MS after the console
 * command.  A trigger during a trace adds its line and moves the end to
 * its own when that lies later; it never shortens a trace.  The console's
 * stop moves the end to the time of the stop, or to just past the
 * trace's own trigger when that lies ahead; a trigger line whose time
 * lies at or past that end is dropped.  A trigger at or past a
 * trace's end, or after its stop, is not that trace's, however much of
 * the trace the console still owes: it waits, up to SENSE_TRACE_MARKS of
 * them, and starts the next trace when the end line is written.  A
 * trace also ends at a record that changes the INA3221's shunt or
 * Configuration; a trigger whose line was not written by then starts the
 * next trace, unless the console stopped this one.  However a trace ends, every record from
 * before its end is written first.  With the ring empty the end line
 * waits for core 1: after each tick's records the feed publishes the
 * time the tick started at, and a tick that started at or past the end
 * brings no record of before it.  A trigger line waits for its time the
 * same way.  Core 1 not seen past the time SENSE_TRACE_STALL_MS after
 * it: the line is written all the same, and the end line says so.
 *
 * Times are counts of 0.1ms modulo 2^32, compared as the later of two
 * that lie less than 2^31 (59.6h) apart.  None is kept to be compared
 * for longer: a slot's last change is forgotten once the slot is seen
 * SENSE_TRACE_HOLD_MS past it, and a trace the console has not taken
 * SENSE_TRACE_OWED_MAX_T after its end is dropped with the triggers that
 * waited for it.
 *
 * Triggers.
 *   cmd   a PWM slot renders another pulse width than in the pass before,
 *         SENSE_TRACE_HOLD_MS or more after that slot's last change
 *         (sense_trace_pulse()).  Changes closer together are one slewed
 *         command: they move the trace's end, and once the slot has held
 *         still for SENSE_TRACE_HOLD_MS a $D line gives the pulse the
 *         command ended at.  A command that waits for the next trace
 *         takes its later changes with it: that trace ends
 *         SENSE_TRACE_EDGE_MS after the last of them and has the $D
 *         line; they take one of the SENSE_TRACE_MARKS places.  A
 *         command whose trigger found a queue full has no $D line.  A
 *         pulse going to 0 is the bank letting go, not a command: a
 *         slewed command ends there, and the next pulse is a command
 *         however soon it comes.  The pulse is
 *         the one the slice renders: no longer than its frame
 *         (sense_trace_rendered()).
 *   edge  the capture's PWM edge, when a capture is armed.
 *   key   `t` on the console.  `x` ends a trace.
 *
 * Lines, format version SENSE_TRACE_FORMAT.  Each ends CR LF and is at
 * most SENSE_TRACE_LINE_MAX bytes with them.  Times t are the 64-bit
 * microsecond clock divided by 100, modulo 2^32: 0.1ms, as the capture
 * counts.
 *
 *   $T v=3 n=N trig=cmd|edge|key t=T ms=M len=L
 *       The trace numbered N (modulo 65536) starts.  T is the trigger's
 *       time, M the millisecond tick at it (modulo 2^32), L the length
 *       in ms the trigger asks for.
 *   $H dt_us=1000 shunt_uohm=R cfg=0xCCCC on=B rst=K
 *       The sample period, CH1's shunt in micro-ohms, the Configuration
 *       value the driver holds and reads back every 40ms, whether the
 *       part is online, and its reset count modulo 256: as they stand at
 *       the trace's first record.  All 0 with the bus closed.
 *   The lines after these two are in the order of their times, a $D line
 *   excepted: a trigger line stands behind the samples taken before its
 *   time, the first trigger's behind the samples from before the
 *   trigger.
 *   $C t=T ch=C us=P     a cmd trigger: output channel C renders P µs in
 *                        the frame that starts at T
 *   $D t=T ch=C us=P cmd=S
 *                        channel C's slewed command ended at P µs; T is
 *                        its last change, S its $C line's T: the command
 *                        the line ends.  Counted with the trigger lines.
 *                        Written once the pulse has stood still for
 *                        SENSE_TRACE_HOLD_MS (50ms), so it follows the
 *                        sample lines up to about 50ms past T; T, not
 *                        the line's place, is its time.
 *   $E t=T               an edge trigger
 *   $K t=T               a key trigger
 *   D,I                  a CH1 sample: D is its time less the previous
 *                        sample's, 0.1ms, for the first sample less the
 *                        header's T (negative for a sample from before
 *                        the trigger); I is the shunt code, 40µV a step:
 *                        I * 40 / R amps.  A clipped sample reads the
 *                        end of the range it is at or past, 4095 or
 *                        -4096; 4094 and -4095 are values.
 *   vU                   CH1's bus voltage, U mV, read in the tick of the
 *                        sample line before it
 *   $S on=B rst=K        the part's state or reset count changed here:
 *                        the samples above it were taken before
 *   $L n=X               X records are missing here: the ring was full.
 *                        With no record kept since, the line stands
 *                        behind the last record written.
 *   $Z n=N s=S v=V l=X m=A ml=B e=t|s|k|T|S|K
 *       The trace ends: S sample lines, V voltage lines, X records
 *       missing, A trigger lines, B triggers that found the trigger queue
 *       full.  e is the reason: its time, a changed set-up, the console.
 *       A trace that ends at a changed set-up leaves the triggers after
 *       the change to the next trace, and with them those that found the
 *       queue full after it; with such on both sides of the change both
 *       traces count all of them.  A trace that ends between a slewed
 *       command's $C line and its $D line has the $C line alone.
 *       A capital letter: core 1 was not seen past the end, or past a
 *       trigger line's time, within SENSE_TRACE_STALL_MS, so a sample of
 *       before that time can be missing or stand behind the line.
 *       The counts saturate: S and X at 99999999, V at 9999999, A and B
 *       at 9999.
 *
 * A console that is not connected: the pump is told so, drops a trace
 * under way without a line and counts it (out.abandoned).
 *
 * Pure C, no SDK (software development kit): core 1's side in
 * sense_trace_feed.c, core 0's in sense_trace.c.  Host-tested in
 * test_sense_trace_feed, test_sense_trace, test_sense_trace_next,
 * test_sense_trace_setup and test_sense_trace_lines.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "sense_sched.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SENSE_TRACE_FORMAT       3u  /**< the version of the trace lines, sent in $T v= */
/**
 * @brief The longest line, its CR LF included: the USB console's transmit
 * buffer holds 64 bytes.
 */
#define SENSE_TRACE_LINE_MAX    64u
/**
 * @brief Records kept from before a trigger: 64ms of samples less the 3
 * voltages read in that time.
 */
#define SENSE_TRACE_PRE         64u
/** @brief A trace's length after a command or a capture edge, ms. */
#define SENSE_TRACE_EDGE_MS   4000u
/** @brief A trace's length after the console command, ms. */
#define SENSE_TRACE_KEY_MS   10000u
/**
 * @brief A slot's pulse changing this long after its last change is a command
 * of its own, ms.
 */
#define SENSE_TRACE_HOLD_MS     50u
/**
 * @brief With the ring empty, a line that waits for core 1 to pass its time is
 * written this long after that time at the latest, ms: 5 times the 19ms a
 * flash write parks core 1 for.
 */
#define SENSE_TRACE_STALL_MS   100u
/** @brief PWM slots watched for a changed pulse: OUT_MAX_SLOTS. */
#define SENSE_TRACE_SLOTS       16u
/** @brief Trigger lines waiting for the console. */
#define SENSE_TRACE_MARKS        8u
/** @brief The trace's time unit: 0.1ms. */
#define SENSE_TRACE_T_PER_MS    10u
/** @brief CH1's sample period, µs: the schedule's tick. */
#define SENSE_TRACE_PERIOD_US 1000u
/** @brief The most records a record's count of missing ones holds. */
#define SENSE_TRACE_LOST_MAX  0xFFFFFFu
/**
 * @brief A trace whose end lies this far back, 0.1ms, and whose lines the
 * console has not taken is dropped as with no console: 29.8h, half of what two
 * times can lie apart and still be told which is the later.
 */
#define SENSE_TRACE_OWED_MAX_T (1u << 30)

/** @brief What a record holds. */
typedef enum {
    SENSE_TRACE_CURRENT = 0,  /**< a CH1 sample, µA                        */
    SENSE_TRACE_BUS,          /**< CH1's bus voltage, mV                   */
    SENSE_TRACE_CLIP_HI,      /**< a CH1 sample at the top of the range    */
    SENSE_TRACE_CLIP_LO,      /**< one at the bottom                       */
    SENSE_TRACE_CFG,          /**< the Configuration in bits 15-0, online
                                   in bit 16, the reset count in 31-24    */
    SENSE_TRACE_SHUNT,        /**< CH1's shunt, µΩ                         */
} sense_trace_kind_t;

/** @brief What started or extended a trace. */
typedef enum {
    SENSE_TRACE_TRIG_CMD = 0, /**< a servo command changed */
    SENSE_TRACE_TRIG_EDGE,    /**< the frame edge a capture was armed for */
    SENSE_TRACE_TRIG_KEY,     /**< `t` on the console */
    SENSE_TRACE_MARK_DEST,    /**< no trigger: a slewed command's end      */
    SENSE_TRACE_MARK_STEP,    /**< no trigger and no line: the last change
                                   so far of a slewed command that waits   */
} sense_trace_trig_t;

/** @brief Why a trace ended. */
typedef enum {
    SENSE_TRACE_END_NONE = 0, /**< it has not */
    SENSE_TRACE_END_TIME,     /**< its length was reached */
    SENSE_TRACE_END_SETUP,    /**< a set-up of the sensors taken */
    SENSE_TRACE_END_KEY,      /**< `x` on the console */
} sense_trace_end_t;

/** @brief One record: 12 bytes. */
typedef struct {
    uint32_t t;      /**< 0.1ms.  A sample's and its voltage's: when
                          the sample was read.  A set-up record's: the
                          start of the tick the change was seen in, or
                          the time of the last record kept since then.
                          No record's lies before the one before it.      */
    int32_t  v;      /**< as its kind says                                 */
    uint32_t meta;   /**< the kind in bits 31-24; below it the records
                          dropped just before this one, saturating        */
} sense_trace_rec_t;

/** @brief Core 1's own. */
typedef struct {
    bool     have;        /**< head and t are a sample taken               */
    uint8_t  head;        /**< the history's head at it                    */
    uint32_t t;           /**< its time                                    */
    uint64_t win;         /**< the window the voltage count is of          */
    uint32_t gen;         /**< the schedule's set-up number at the last
                               call: another one is a new schedule       */
    uint16_t n_v;         /**< CH1 voltages in it at the last call         */
    uint16_t n_hi,                          /**< CH1 samples clipped at the top end          */
             n_lo;                          /**< CH1 samples clipped at the bottom end       */
    int64_t  v_sum;       /**< and their sum, µV                           */
    uint32_t lost;        /**< records dropped since the last one kept     */
    uint32_t dropped;     /**< every count of lost, modulo 2^32: what
                               sense_trace_t.drops holds                   */
    uint32_t lost_after;  /**< samples dropped while a set-up record is
                               owed: added to lost and dropped once the
                               record is written, so they count after it  */
    uint32_t cfg,                           /**< the sample set-up word as last seen         */
             shunt;                         /**< the shunt as last seen, µΩ                  */
    bool     cfg_owed;    /**< its record is still to be written           */
    bool     shunt_owed;                /**< the shunt's record is still to be written */
    uint32_t cfg_t,                         /**< the tick an owed set-up word was seen in    */
             shunt_t;                       /**< the tick an owed shunt was seen in          */
    bool cfg_newer,                         /**< a set-up record was kept since then         */
         shunt_newer;                       /**< a shunt record was kept since then          */
    uint32_t kept_t;      /**< the time of the last record kept            */
} sense_trace_src_t;

/** @brief A trigger line waiting. */
typedef struct {
    uint8_t  kind;        /**< sense_trace_trig_t                          */
    uint32_t t;                         /**< time of the trigger, 0.1ms */
    uint64_t at_us;       /**< a trigger's time as it was given            */
    uint16_t ch,                            /**< a cmd trigger's channel                     */
             us;                            /**< a cmd trigger's pulse, µs                   */
    uint32_t cmd_t;       /**< a $D line's: its command's $C time          */
} sense_trace_mark_t;

/** @brief One PWM slot's pulse as last seen. */
typedef struct {
    bool     have;        /**< pulse is one seen                           */
    uint16_t ch;          /**< of this output channel                      */
    bool     changed;     /**< changed_t is a change seen, and the slot
                               has not been seen SENSE_TRACE_HOLD_MS past
                               it                                          */
    bool     slewed;      /**< the command's pulse changed after its
                               trigger: its end is still to be said        */
    bool     orphan;      /**< the command's trigger found a queue full:
                               its end is not said                         */
    uint16_t pulse;                     /**< the slot's pulse, µs */
    uint32_t changed_t;   /**< its last change, 0.1ms                      */
    uint32_t cmd_t;       /**< its last command's trigger time, 0.1ms      */
} sense_trace_watch_t;

/** @brief Where the header stands. */
typedef enum {
    SENSE_TRACE_IDLE = 0, /**< no trace */
    SENSE_TRACE_HEAD_T,   /**< the $T line is owed                         */
    SENSE_TRACE_HEAD_H,   /**< the $H line is owed                         */
    SENSE_TRACE_BODY,     /**< both out: records */
} sense_trace_stage_t;

/** @brief Core 0's own. */
typedef struct {
    sense_trace_stage_t stage;  /**< where the header stands */
    uint16_t id;          /**< traces started, modulo 65536                */
    uint8_t  trig;        /**< what started this one                       */
    uint32_t t0,                            /**< start of the trace, 0.1ms                   */
             ms0,                           /**< start of the trace, ms                      */
             len_ms;                        /**< length of the trace, ms                     */
    uint32_t end_t;       /**< the trace ends at a sample at or past it    */
    uint32_t last_t;      /**< the last sample line's time                 */
    bool     stopped;     /**< the console moved the end                   */
    bool     stalled;     /**< a line was written without core 1 seen past
                               its time                                    */
    uint32_t cfg,                           /**< the sample set-up word at the ring's tail   */
             shunt;                         /**< the shunt at the ring's tail, µΩ            */
    bool     lost_shown;  /**< the $L line of the record at the tail is
                               written                                     */
    uint32_t drops_seen;  /**< the counts of dropped records that the
                               records read out of the ring carried,
                               modulo 2^32                                 */
    uint32_t ahead;       /**< of the count the next record to be read
                               carries, what a $L line has said already    */
    uint32_t n_s,                           /**< sample lines written                        */
             n_v,                           /**< voltage lines written                       */
             n_m,                           /**< trigger lines written                       */
             n_lost,                        /**< records lost                                */
             n_mlost;                       /**< triggers lost                               */
    uint32_t mlost_t[2];  /**< the first and the last time of the n_mlost
                               triggers that found the queue full          */
    sense_trace_mark_t q[SENSE_TRACE_MARKS];  /**< triggers waiting to be written */
    uint8_t q_n,                            /**< triggers in q                               */
            q_head;                         /**< index of the oldest trigger in q            */
    /* Triggers at or past the end of a trace still being written, and
     * behind a slewed command among them its last change or its end. */
    sense_trace_mark_t wait[SENSE_TRACE_MARKS];  /**< triggers at or past the end of the trace */
    uint8_t  wait_n;  /**< entries of wait in use */
    uint32_t wait_lost;   /**< of them, those that found no place          */
    uint32_t wait_lost_t[2]; /**< their first and last time                */
    uint32_t abandoned;   /**< traces dropped with no console              */
    uint32_t scanned;     /**< idle: records looked at for a set-up record */
    sense_trace_watch_t watch[SENSE_TRACE_SLOTS];  /**< the watched slots */
} sense_trace_out_t;

/**
 * @brief A trace of the FAST channel's samples, shared between the two cores.
 */
typedef struct {
    sense_trace_rec_t *buf;  /**< the records */
    uint32_t          mask;       /**< the size less 1                     */
    atomic_uint_fast32_t head;    /**< records written; core 1 moves it    */
    atomic_uint_fast32_t tail;    /**< records read; core 0 moves it       */
    atomic_uint_fast32_t drops;   /**< records dropped, modulo 2^32: the
                                       sum of the counts the records kept
                                       carry and of the count the next one
                                       will; core 1 moves it, at the drop  */
    atomic_uint_fast32_t fed;     /**< the start, 0.1ms, of the last tick
                                       whose records are in; core 1 moves
                                       it, after the tick's drops          */
    sense_trace_src_t src;        /**< core 1's own                      */
    sense_trace_out_t out;        /**< core 0's own                      */
} sense_trace_t;

/**
 * @brief A trace over @p buf of @p size records.
 *
 * False, and nothing usable, unless @p size is a power of two from 2 to 2^24.
 *
 * @param tr The trace to set up.
 * @param buf The record buffer.
 * @param size Number of records in buf.
 * @return true when the trace is set up; false, and nothing usable, unless size
 *       is a power of two from 2 to 2^24.
 */
bool sense_trace_init(sense_trace_t *tr, sense_trace_rec_t *buf,
                      uint32_t size);

/**
 * @brief Core 1, after each tick of @p s; NULL while no bus is open. @p tick_us
 * is the time the caller read before the tick, on the clock the schedule reads:
 * no time the tick's samples carry lies before it.
 *
 * @param tr The trace.
 * @param s The schedule that has ticked.
 * @param tick_us The time the caller read before the tick, in µs.
 */
void sense_trace_feed(sense_trace_t *tr, const sense_sched_t *s,
                      uint64_t tick_us);

/**
 * @brief Core 0: a trigger of @p kind at @p at_us on the clock the schedule
 * reads; @p ch and @p us are a cmd trigger's channel and pulse.
 *
 * @param tr The trace.
 * @param kind The trigger kind.
 * @param at_us Time of the trigger, in µs.
 * @param ch The channel of a cmd trigger.
 * @param us The pulse of a cmd trigger, in µs.
 */
void sense_trace_trigger(sense_trace_t *tr, sense_trace_trig_t kind,
                         uint64_t at_us, uint16_t ch, uint16_t us);

/**
 * @brief The pulse a PWM slice renders when asked for @p pulse_us with its
 * counter wrapping at @p top: the frame's length at most, as the driver clamps
 * it.
 *
 * @param pulse_us The requested pulse, in µs.
 * @param top The counter's wrap value.
 * @return The pulse the PWM slice renders, in µs.
 */
uint16_t sense_trace_rendered(uint16_t pulse_us, uint32_t top);

/**
 * @brief Core 0, every pass, for each PWM slot: the output channel @p ch it
 * renders and the pulse, 0 for none.
 *
 * A slot seen with another channel than before is watched afresh.  True when
 * this is a command: the caller then gives the time of the frame that carries
 * it to sense_trace_trigger(), as a SENSE_TRACE_TRIG_CMD for every true return.
 * That trigger sets the command time the slot's later $D line carries; without
 * it the line carries an earlier command's time, or 0 on a slot that has none.
 *
 * @param tr The trace.
 * @param slot The PWM slot.
 * @param ch The output channel the slot renders.
 * @param pulse_us The pulse, in µs; 0 for none.
 * @param now_us The current time, in µs.
 * @return true when this is a command.
 */
bool sense_trace_pulse(sense_trace_t *tr, unsigned slot, uint16_t ch,
                       uint16_t pulse_us, uint64_t now_us);

/**
 * @brief Core 0: slot @p slot renders no PWM pulse of its own -- unbound, or
 * another driver's: the next pulse seen on it starts its watch afresh.
 *
 * @param tr The trace.
 * @param slot The PWM slot.
 */
void sense_trace_unwatch(sense_trace_t *tr, unsigned slot);

/**
 * @brief Core 0: a character from the console.
 *
 * @param tr The trace.
 * @param c The character from the console.
 * @param now_us The current time, in µs.
 */
void sense_trace_key(sense_trace_t *tr, int c, uint64_t now_us);

/**
 * @brief Core 0, every pass: up to @p room bytes of whole lines into @p out;
 * returns their length.  @p connected false drops a trace under way.
 *
 * @param tr The trace.
 * @param now_us The current time, in µs.
 * @param connected false drops a trace under way.
 * @param out Receives the lines.
 * @param room Bytes that fit in out.
 * @return The length of the lines written.
 */
size_t sense_trace_pump(sense_trace_t *tr, uint64_t now_us, bool connected,
                        char *out, size_t room);

/**
 * @brief Whether a trace is under way.
 *
 * @param tr The trace.
 * @return true while a trace is under way.
 */
bool sense_trace_active(const sense_trace_t *tr);

/**
 * @brief Records the ring holds.
 *
 * @param tr The trace.
 * @return The number of records held.
 */
uint32_t sense_trace_held(const sense_trace_t *tr);

/**
 * @brief The shunt code of @p ua on a shunt of @p shunt_uohm: the inverse of
 * ina3221_current_ua(), 0 for no shunt.
 *
 * @param ua The current, in µA.
 * @param shunt_uohm Shunt resistance, in µΩ.
 * @return The shunt code of ua on a shunt of shunt_uohm; 0 for no shunt.
 */
int32_t sense_trace_code(int32_t ua, uint32_t shunt_uohm);

#ifdef __cplusplus
}
#endif
