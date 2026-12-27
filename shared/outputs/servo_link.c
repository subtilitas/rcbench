/**
 * @file
 * @brief The panel's half of the SERVO screen on the link (servo_link.h).
 *
 * The control task is the only caller but for the atomics servo_link.h
 * names: it is the only task that puts anything on the wire.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_link.h"

#include <stdatomic.h>
#include <string.h>

#include "bind_link.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_servo.h"
#include "servo_page.h"

/**
 * @brief What this file keeps between calls, in one instance.
 *
 * servo_link_init() sets every member back.  hz_sent reads SERVO_HZ_UNKNOWN
 * before that call as well.  The control task alone uses the plain members;
 * the atomics are the ones servo_link.h hands to the screen's task.
 */
typedef struct {
    /** @brief The panel, as servo_link_init() handed it over. */
    const servo_link_ctx_t *ctx;
    /**
     * @brief What the servo screen is holding, so it can be said again before
     *        the far end times it out.  SERVO_CMD_NONE means nothing is being
     *        held.
     */
    servo_cmd_t held;
    /** @brief When held is said again, ms. */
    uint32_t    next_ms;
    /**
     * @brief A position the far end still holds and this end has finished with.
     *
     * Kept as a debt rather than written and forgotten: a screen left while the
     * link is down cannot send the release, and the far end keeps the channel
     * command through a failsafe.  A later arm -- from either screen -- would
     * then drive the surface to where it was before.
     */
    bool        release_owed;
    /** @brief RELEASE asked for by the screen (servo_link_ask_release()), taken
     *         by servo_link_take_release(). */
    atomic_bool release_request;
    /**
     * @brief HOLD asked for: a sweep being written, which can take several
     *        exchanges, gives way to it at once.
     *
     * Cleared when the drain reaches a servo command, the HOLD itself or one
     * after it.
     */
    atomic_bool hold_request;
    /**
     * @brief Which channels the horn drives: the ones the binding marks as
     *        surfaces.
     *
     * Written and read by the control task alone, which is the only task that
     * puts anything on the wire, and refreshed from the binding read back
     * (servo_link_binding()).
     *
     * Zero is a bench with nothing bound as a surface, and then the horn drives
     * nothing.  Falling back to a channel number instead is how this screen
     * came to command whatever was bound first, which on a bench with an ESC on
     * the lowest pin is the motor.
     */
    uint8_t     channels;
    /** @brief For the screen's SWEEP: a binding read, with a surface in it. */
    atomic_bool surfaces;
    /**
     * @brief A sweep command with no surface to sweep: the screen stops
     *        waiting.
     */
    atomic_bool sweep_refused;
    /**
     * @brief The pause the panel last let go of: commands asked during it and
     *        queued behind the HOLD that ended it are not sent
     *        (servo_cmd_stale()).
     */
    servo_pause_end_t pause_ended;
    /**
     * @brief Whether channels is an answer at all.
     *
     * Empty and unknown are different benches.  Empty is a binding that was
     * read and names no surface -- a bench carrying only a motor, which must
     * still arm.  Unknown is a binding nobody has read, or one whose write did
     * not come back: the far end may be rendering surfaces this end cannot
     * name, and treating that as empty would let a release report success
     * without settling them and let the arm that follows drive them.
     *
     * False until a binding has been read from the far end.  Nothing this end
     * merely sent counts: a write whose acknowledgement was lost was applied
     * over there all the same.
     */
    bool        known;
    /**
     * @brief And whether the last position actually reached any of them.
     *
     * Separate from channels because the two can differ: a write that failed
     * part way through leaves some surfaces holding a position and not others.
     * It says a release is owed, not where the release goes -- that is always
     * the channels bound as surfaces now, because a channel that has stopped
     * being one must not be written by this screen.
     */
    uint8_t     written;
    /** @brief The first channel of the S.BUS slot in the binding. */
    uint8_t     sbus_first;
    /** @brief The channels of that slot's run; 0 for no S.BUS slot. */
    uint8_t     sbus_count;
    /** @brief The servo ID of the last command; 0 when it names none. */
    uint8_t     sbus_id;
    /** @brief Whether SBUS_CTL's SERVO register is known as the IOmcu
     *         acknowledged it (servo_link_sbus_ack()). */
    bool        sbus_ack_known;
    /** @brief That register's value, valid while sbus_ack_known. */
    uint8_t     sbus_ack;
    /** @brief A command is waiting for the register to name its servo. */
    bool        sbus_waiting;
    /** @brief The servo ID the waiting command drives. */
    uint8_t     sbus_wait_id;
    /** @brief When the wait began, ms. */
    uint32_t    sbus_wait_ms;
    /**
     * @brief The range and speed the SERVO screen last named.
     *
     * A release goes to the midpoint of the range the far end holds, which is
     * the one the last position carried; a profile chosen since, with no
     * position under it yet, would be released at the old profile's center.
     * So a release restates the range first.  Kind NONE until a command names
     * one.
     */
    servo_cmd_t range;
    /**
     * @brief The sweep on the SERVO page (protocol 4.2).
     *
     * While one runs the IOmcu commands the surfaces itself every pass, so a
     * center or a position written under it would last one pass: anything but
     * a sweep stops it first.  Not known after the link comes up: then the next
     * command, a sweep included, writes a stop first, which also clears a
     * finished sweep that the same curve would otherwise not start again.
     */
    bool        sweep_page;
    bool        sweeping;      /**< a sweep the far end took runs there    */
    bool        holding;       /**< LINK_SV_HOLD in force there            */
    uint32_t    hold_ms;       /**< when the far end last took it          */
    atomic_bool hold_lost;     /**< for the screen: it let go              */
    atomic_uint hold_lost_seq; /**< of this pause                          */
    /** @brief Whether the far end's sweep ability is not known yet */
    bool        sweep_unknown;
    atomic_bool sweep_able;    /**< for the screen's SWEEP                 */
    uint16_t    minor;         /**< the far end's protocol minor           */
    /**
     * @brief The curve the far end last took, and when it started one: a
     *        curve that differs from the one running starts over there, and
     *        the screen draws the horn from that moment rather than from its
     *        tap.
     */
    uint16_t    curve[4];
    uint32_t    curve_ms;      /**< when the far end last took it, ms      */
    atomic_uint sweep_start_ms;   /**< when the far end's sweep started, ms */
    atomic_uint sweep_start_from; /**< servo_sweep_from_t                   */
    atomic_uint sweep_frozen_ms;  /**< when it froze, for FROZEN            */
    /** @brief Whether a new start is to be handed to the screen */
    atomic_bool sweep_start_new;
    atomic_uint sweep_start_seq;  /**< the command the start acknowledges   */
    /**
     * @brief The far end's phase as acknowledgements time it, and the HOLD
     *        that paused a running sweep: which pause, and the phase it kept.
     */
    servo_phase_t far_phase;
    /**
     * @brief A HOLD write that went unanswered: it may have reached the far
     *        end, so the phase it kept is not known here when a retry is
     *        acknowledged.
     */
    bool        hold_unanswered;
    /** @brief The pause a HOLD of a running sweep acknowledged, for
     *         servo_link_take_sweep_held(). */
    atomic_uint sweep_held_seq;
    atomic_uint sweep_held_kept; /**< the phase that HOLD kept, ms           */
    /** @brief Whether a held sweep waits for the screen */
    atomic_bool sweep_held_new;
    /** @brief Whether the IOmcu has the SERVO page's frame rate (protocol
     *         LINK_MINOR_SERVO_RATE). */
    bool        rate_page;
    /** @brief The frame rate acknowledged, Hz; 0 each slot's own rate;
     *         SERVO_HZ_UNKNOWN not known. */
    uint16_t    hz_sent;
    uint16_t    hz_refused;    /**< the last rate it refused, Hz; 0 none   */
    /** @brief For servo_link_rate_shown(): (servo_rate_state_t << 16) | Hz. */
    atomic_uint rate_shown;
    /** @brief When the far end took a position last, ms. */
    atomic_uint position_ms;
} servo_link_state_t;

/**
 * @brief The one instance.  hz_sent starts not known, as servo_link_init()
 *        sets it.
 *
 * The control task owns it.  The atomic fields (release_request,
 * hold_request, surfaces, sweep_refused, rate_shown) are the ones the
 * screens' task reaches (servo_link.h).
 */
static servo_link_state_t s_link = { .hz_sent = SERVO_HZ_UNKNOWN };

/**
 * @brief The callbacks, each called from one function of its own.
 *
 * Not inlined, so tools/stack_check.py follows each by name (SERVO_CALLS).
 */

/**
 * @brief The port's clock.
 *
 * @return  Milliseconds, from the port's now_ms callback.
 */
static __attribute__((noinline)) uint32_t sl_now_ms(void)
{
    return s_link.ctx->port->now_ms(s_link.ctx->port->ctx);
}

/**
 * @brief Whether the output bank is armed, through the armed callback.
 *
 * @return  The callback's answer.
 */
static __attribute__((noinline)) bool sl_armed(void)
{
    return s_link.ctx->armed(s_link.ctx->ctx);
}

/**
 * @brief Whether a stop was applied or a disarm asked for, through the stopped
 *        callback.
 *
 * @return  The callback's answer.
 */
static __attribute__((noinline)) bool sl_stopped(void)
{
    return s_link.ctx->stopped(s_link.ctx->ctx);
}

/**
 * @brief Raise an alert for the operator, through the alert callback.
 *
 * @param a  The alert to raise.
 */
static __attribute__((noinline)) void sl_alert(servo_link_alert_t a)
{
    s_link.ctx->alert(s_link.ctx->ctx, a);
}

/**
 * @brief Disarm the bench, through the disarm callback.
 *
 * @param link_up  Whether the link is up, passed on to the callback.
 */
static __attribute__((noinline)) void sl_disarm(bool link_up)
{
    s_link.ctx->disarm(s_link.ctx->ctx, link_up);
}

/**
 * @brief The count of stops and errors, through the stop_count callback.
 *
 * @return  The callback's count.
 */
static __attribute__((noinline)) uint32_t sl_stop_count(void)
{
    return s_link.ctx->stop_count(s_link.ctx->ctx);
}

/**
 * @brief Ask the arming policy to arm the surfaces and the programming ports,
 *        and no motor, through the arm_surfaces callback.
 * @param ask The ARM's stamp (servo_cmd_t.ask).
 */
static __attribute__((noinline)) void sl_arm_surfaces(uint32_t ask)
{
    s_link.ctx->arm_surfaces(s_link.ctx->ctx, ask);
}

/**
 * @brief Ask the arming policy to arm the surfaces for a bank ARM, owned by
 *        the receiver, through the arm_bank callback (arm_surfaces when the
 *        context has none).
 * @param ask The ARM's stamp (servo_cmd_t.ask).
 */
static __attribute__((noinline)) void sl_arm_bank(uint32_t ask)
{
    if (s_link.ctx->arm_bank != NULL) {
        s_link.ctx->arm_bank(s_link.ctx->ctx, ask);
    } else {
        sl_arm_surfaces(ask);
    }
}

/**
 * @brief A bank ARM ends without arming: refuse its stamp, through the
 *        refuse_arm callback.
 * @param ask The ARM's stamp (servo_cmd_t.ask).
 * @param why The reason.
 */
static __attribute__((noinline)) void sl_refuse_arm(uint32_t ask,
                                                    servo_link_refuse_t why)
{
    if (s_link.ctx->refuse_arm != NULL) {
        s_link.ctx->refuse_arm(s_link.ctx->ctx, ask, why);
    }
}

/**
 * @brief A write of any width goes out one frame per exchange, each
 *        acknowledged before the next is sent (link_write_acked()).
 *
 * @param page    The page to write.
 * @param offset  First register on the page.
 * @param count   Registers to write.
 * @param regs    The registers, @p count of them.
 * @param reply   Receives the far end's reply: ACK, or the NACK of the first
 *                frame it refused.
 * @return        true when every frame was answered; false when a frame went
 *                unanswered, and @p reply is then not meaningful.
 */
static bool write_regs(uint8_t page, uint8_t offset, uint8_t count,
                       const uint16_t *regs, link_msg_t *reply)
{
    return link_write_acked(s_link.ctx->host, s_link.ctx->port, page,
                            offset, count, regs, reply);
}

/**
 * @brief The servo bench's output is whichever channels the operator bound as
 *        surfaces, and this file names no pin.
 *
 * The wiring is described once, on the OUTPUTS screen, and the horn asks the
 * binding which channels carry it; a pin named here as well would be a second
 * record of the same wiring, and the two would disagree the first time the
 * operator rebound one.
 *
 * The slots stay the operator's.  This screen writes channels and never the
 * OUTPUTS page, so no drag can take a pin away from what it was bound to, and
 * no channel the binding marked a motor is written by a servo horn.
 */
/*
 * How often the servo's position is said again, against the far end's
 * OUT_DEFAULT_TIMEOUT_MS of 500ms.  Five times the margin, and one
 * register on the wire each time.
 */
#define SERVO_HOLD_MS   100u
/** @brief How long a command waits for SBUS_CTL's SERVO register to name its
 *  servo before it is refused, ms. */
#define SERVO_SBUS_SYNC_MS 2000u
#define SERVO_MIN_US    1000u   /**< the endpoint of a servo with no entry: lowest pulse, us */
#define SERVO_MAX_US    2000u   /**< and the highest, us */

/**
 * @brief A pulse in microseconds as a proportion of the servo's own travel,
 *        which is what the CHANNELS page carries.
 *
 * Clamped, not wrapped, below the range, as the IOmcu's conversion is.
 *
 * @param us      The pulse, in microseconds.
 * @param min_us  The pulse at the low end of the travel, in microseconds.
 * @param max_us  The pulse at the high end of the travel, in microseconds.
 * @return        0 to LINK_CH_SPAN; 0 when @p max_us is not above @p min_us or
 *                @p us is at or below @p min_us.
 */
static uint16_t us_to_span(uint16_t us, uint16_t min_us, uint16_t max_us)
{
    if (max_us <= min_us || us <= min_us) {
        return 0u;
    }
    const uint32_t span = (uint32_t)(us - min_us) * LINK_CH_SPAN
                          / (uint32_t)(max_us - min_us);
    return (span > LINK_CH_SPAN) ? (uint16_t)LINK_CH_SPAN : (uint16_t)span;
}

/*
 * For the screen's SWEEP and its horn: there is something to move.
 *
 * A programming port as target is one output; with the standard outputs it is a
 * binding read with a surface in it.
 */
void servo_link_surfaces_publish(void)
{
    atomic_store(&s_link.surfaces,
                 !prog_link_no_drive(s_link.ctx->prog)
                 && (prog_link_target(s_link.ctx->prog) != 0u
                     || (s_link.known && s_link.channels != 0u)));
}

/**
 * @brief The channels a position, a sweep or a hold is written to: the
 *        surfaces, and on an S.BUS slot only the channel of the servo ID.
 *
 * An S.BUS slot renders up to 8 servos on one line; the screen drives one
 * of them, and the other channels of the run stay as they are (at rest).
 *
 * @return The channel mask, bit n channel n.
 */
static uint8_t sl_drive_mask(void)
{
    uint8_t mask = s_link.channels;
    if (s_link.sbus_count == 0u || s_link.sbus_id == 0u) {
        return mask;
    }
    uint8_t run = 0u;
    for (uint8_t c = s_link.sbus_first;
         c < s_link.sbus_first + s_link.sbus_count && c < LINK_OUT_CHANNELS;
         ++c) {
        run |= (uint8_t)(1u << c);
    }
    uint8_t pick = 0u;
    if (s_link.sbus_id <= s_link.sbus_count
        && s_link.sbus_first + s_link.sbus_id - 1u < LINK_OUT_CHANNELS) {
        pick = (uint8_t)(1u << (s_link.sbus_first + s_link.sbus_id - 1u));
    }
    return (uint8_t)((mask & (uint8_t)~run) | (mask & pick));
}

/**
 * @brief One run's range and speed, to the standard outputs' CHAN_CFG or, with
 *        programming port @p port (1 + n) as target, to that port's registers.
 *
 * A port is written as channel 0 of @p cfg.
 *
 * @param port   0 for the standard outputs, else 1 + the programming port.
 * @param first  First channel of the run.
 * @param count  Channels in the run.
 * @param cfg    The CHAN_CFG page, LINK_CC_COUNT registers.
 * @param reply  Receives the far end's reply.
 * @return       true when the write was acknowledged (LINK_OP_ACK).
 */
static bool servo_cfg_write(uint8_t port, uint8_t first, uint8_t count,
                            const uint16_t *cfg, link_msg_t *reply)
{
    if (port != 0u) {
        uint16_t regs[PROG_LINK_CFG_REGS];
        prog_link_cfg(cfg, regs);
        return write_regs(LINK_PAGE_PROG,
                          LINK_PG_REG(port - 1u, LINK_PG_SLEW),
                          PROG_LINK_CFG_REGS, regs, reply)
               && reply->op == LINK_OP_ACK;
    }
    return write_regs(LINK_PAGE_CHAN_CFG,
                      (uint8_t)(first * LINK_CC_STRIDE),
                      (uint8_t)(count * LINK_CC_STRIDE),
                      &cfg[(size_t)first * LINK_CC_STRIDE], reply)
           && reply->op == LINK_OP_ACK;
}

/**
 * @brief And its command, 0 to LINK_CH_SPAN: CHANNELS, or the port's CMD.
 *
 * @param port   0 for the standard outputs, else 1 + the programming port.
 * @param first  First channel of the run.
 * @param count  Channels in the run.
 * @param cmd    Commands indexed by channel. A port takes its first entry.
 * @param reply  Receives the far end's reply.
 * @return       true when the write was acknowledged (LINK_OP_ACK).
 */
static bool servo_cmd_write(uint8_t port, uint8_t first, uint8_t count,
                            const uint16_t *cmd, link_msg_t *reply)
{
    if (port != 0u) {
        return write_regs(LINK_PAGE_PROG,
                          LINK_PG_REG(port - 1u, LINK_PG_CMD), 1u, cmd, reply)
               && reply->op == LINK_OP_ACK;
    }
    return write_regs(LINK_PAGE_CHANNELS, first, count, &cmd[first],
                      reply)
           && reply->op == LINK_OP_ACK;
}

/**
 * @brief The channels of one run, as bits.
 *
 * @param first  First channel of the run.
 * @param count  Channels in the run.
 * @return       Bit n set for each channel n of the run.
 */
static uint8_t servo_run_bits(uint8_t first, uint8_t count)
{
    uint8_t bits = 0u;
    for (uint8_t c = first; c < first + count; ++c) {
        bits |= (uint8_t)(1u << c);
    }
    return bits;
}

/**
 * @brief The next run of set channels in @p mask at or after @p from.
 *
 * Runs rather than single channels: a binding's surfaces are contiguous
 * unless a motor sits between them, and each exchange on this wire can wait a
 * second.  Returns false when there is no run left.
 *
 * @param mask   Channel mask, bit n is channel n.
 * @param from   First channel to examine.
 * @param first  Receives the first channel of the run.
 * @param count  Receives the number of channels in the run.
 * @return       true when a run was found; false when none is left.
 */
static bool servo_next_run(uint8_t mask, uint8_t from, uint8_t *first,
                           uint8_t *count)
{
    uint8_t i = from;
    while (i < LINK_OUT_CHANNELS && (mask & (uint8_t)(1u << i)) == 0u) {
        ++i;
    }
    if (i >= LINK_OUT_CHANNELS) {
        return false;
    }
    *first = i;
    while (i < LINK_OUT_CHANNELS && (mask & (uint8_t)(1u << i)) != 0u) {
        ++i;
    }
    *count = (uint8_t)(i - *first);
    return true;
}

/**
 * @brief Whether the operator has asked, since this began, for the thing being
 *        written to stop: a stop applied by the pump, or a disarm or release
 *        posted while an exchange was on the wire.
 *
 * @return  true when a stop, a release or a hold has been asked for.
 */
static bool servo_countermanded(void)
{
    return sl_stopped()
           || atomic_load(&s_link.release_request)
           || atomic_load(&s_link.hold_request);
}

/**
 * @brief Whether a command names a range the far end takes.
 *
 * A command that names none keeps the standard one.
 *
 * @param sv  The command.
 * @return    true when the range is ordered and lies within LINK_CC_FLOOR_US to
 *            LINK_CC_CEILING_US.
 */
static bool servo_named(const servo_cmd_t *sv)
{
    return sv->max_us > sv->min_us
           && sv->min_us >= LINK_CC_FLOOR_US
           && sv->max_us <= LINK_CC_CEILING_US;
}

/**
 * @brief The CHAN_CFG page for the surfaces under @p sv's range and speed.
 *
 * @param sv   The command whose range and speed to use.
 * @param cfg  Receives LINK_CC_COUNT registers, one entry per channel.
 */
static void servo_cfg(const servo_cmd_t *sv, uint16_t *cfg)
{
    const bool named = servo_named(sv);
    for (uint8_t i = 0; i < LINK_OUT_CHANNELS; ++i) {
        uint16_t *r = &cfg[(size_t)i * LINK_CC_STRIDE];
        r[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        /* What the screen's SPEED means at this end: the rate the bench
         * is allowed to move the output, rather than a number that only
         * changed the drawing. */
        r[LINK_CC_SLEW]   = sv->slew_per_s;
        r[LINK_CC_MIN_US] = named ? sv->min_us : (uint16_t)SERVO_MIN_US;
        r[LINK_CC_MAX_US] = named ? sv->max_us : (uint16_t)SERVO_MAX_US;
    }
}

/**
 * @brief The held sweep's resume has been taken: its repeats say the curve,
 *        and publish no further resumed start.
 *
 * @param start_seq  The start sequence the resume acknowledged.
 */
static void servo_resume_taken(uint16_t start_seq)
{
    if (s_link.held.kind == SERVO_CMD_SWEEP
        && s_link.held.start_seq == start_seq) {
        s_link.held.resume = false;
    }
}

/**
 * @brief Whether the IOmcu's SERVO register names the servo @p sv drives.
 *
 * With an S.BUS slot bound the IOmcu sweeps and holds the one servo its SERVO
 * register names, and a register that was not acknowledged still holds the
 * servo before.  A command on the S.BUS line therefore goes only while the
 * acknowledged register equals the command's servo ID; until then it waits
 * and is said again by the next refresh.  After SERVO_SBUS_SYNC_MS (2000ms)
 * of waiting for one servo ID it is refused: the held command is dropped, a
 * sweep is told refused to the screen and the band names the cause.
 *
 * @param sv   The command.
 * @param port The programming port the target is (1 + n), 0 for the
 *             standard outputs.
 * @return true when the command may go; false when it waits or was refused.
 */
static bool sbus_synced(const servo_cmd_t *sv, uint8_t port)
{
    if (s_link.sbus_count == 0u || port != 0u) {
        s_link.sbus_waiting = false;
        return true;
    }
    if (s_link.sbus_ack_known && s_link.sbus_ack == sv->sbus_id) {
        s_link.sbus_waiting = false;
        return true;
    }
    const uint32_t now = sl_now_ms();
    if (!s_link.sbus_waiting || s_link.sbus_wait_id != sv->sbus_id) {
        s_link.sbus_waiting = true;
        s_link.sbus_wait_id = sv->sbus_id;
        s_link.sbus_wait_ms = now;
        return false;
    }
    if ((uint32_t)(now - s_link.sbus_wait_ms) >= SERVO_SBUS_SYNC_MS) {
        s_link.sbus_waiting = false;
        s_link.held.kind    = SERVO_CMD_NONE;
        if (sv->kind == SERVO_CMD_SWEEP) {
            atomic_store(&s_link.sweep_refused, true);
        }
        sl_alert(SERVO_LINK_ALERT_SBUS_SERVO);
    }
    return false;
}

/**
 * @brief The hold is over: the surfaces are owed their center, what was asked
 *        during the pause is stale and the screen is told.
 * @param sv The HOLD.
 */
static void hold_over(const servo_cmd_t *sv)
{
    s_link.pause_ended.on        = true;
    s_link.pause_ended.pause_seq = servo_cmd_pause_root(sv);
    s_link.holding               = false;
    s_link.held.kind             = SERVO_CMD_NONE;
    s_link.release_owed          = true;
    atomic_store(&s_link.hold_lost_seq, (unsigned)servo_cmd_pause_root(sv));
    atomic_store(&s_link.hold_lost, true);
}

/**
 * @brief One servo command, as configuration and pulse.
 *
 * A command for no surface returns true without a write, and a HOLD on an
 * IOmcu that cannot sweep does too.
 *
 * @param sv  The command to send.
 * @return    true when the command landed on the far end; false when it did
 *            not, or was countermanded part way.
 */
static bool write_servo(const servo_cmd_t sv)
{
    link_msg_t reply;
    /*
     * What a command moves is the target the PROG page holds (4.13): the
     * standard outputs or a programming port.  Nothing is sent before the
     * page is read, because whose pulse it would be is not known.  A release
     * goes to the target in force, which is where the position was written;
     * so does a HOLD while a sweep runs there or stands: it moves nothing,
     * and an ARMED bench keeps the target in force, so a wait would let the
     * surfaces go to their center.  Every other command waits until that
     * target is the one the screen asks for (servo_link_prog_service()).
     * An IOmcu without the page has the standard outputs.
     */
    const bool sweeps = s_link.sweeping || s_link.holding;
    if (!prog_link_command(s_link.ctx->prog, servo_cmd_in_force(&sv, sweeps))) {
        return false;
    }
    const uint8_t port = prog_link_target(s_link.ctx->prog);
    if (sv.kind != SERVO_CMD_RELEASE && !sbus_synced(&sv, port)) {
        return false;
    }
    if (s_link.sweep_unknown
        || ((s_link.sweeping || s_link.holding)
            && sv.kind != SERVO_CMD_SWEEP && sv.kind != SERVO_CMD_HOLD)) {
        const uint16_t stop = 0u;
        if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 1u, &stop, &reply)
            || reply.op != LINK_OP_ACK) {
            return false;
        }
        s_link.sweeping      = false;
        s_link.holding       = false;
        s_link.sweep_unknown = false;
        servo_phase_stopped(&s_link.far_phase);
    }
    if (sv.kind == SERVO_CMD_HOLD) {
        /*
         * The far end freezes every surface where its output is and keeps
         * it there while this is repeated.  An IOmcu that cannot sweep
         * has nothing to hold.
         */
        if (!s_link.sweep_page) {
            return true;
        }
        /*
         * Unrepeated for as long as a channel command is trusted, the far
         * end ended the hold and the surfaces rested; a HOLD now would hold
         * wherever resting had got them.  So the hold is over: the surfaces
         * are released to their center, a state both ends know, and the
         * screen is told.
         */
        const uint32_t since = sl_now_ms() - s_link.hold_ms;
        if (s_link.holding && since > OUT_DEFAULT_TIMEOUT_MS) {
            hold_over(&sv);
            /* Not taken as held: a caller that voids an owed release on
             * success would cancel the one just owed. */
            return false;
        }
        const uint16_t hold = LINK_SV_HOLD;
        const uint32_t sent = sl_now_ms();
        if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 1u, &hold, &reply)) {
            s_link.hold_unanswered = s_link.hold_unanswered
                                || (s_link.sweeping && !s_link.holding);
            return false;
        }
        if (reply.op != LINK_OP_ACK) {
            return false;
        }
        const uint32_t took = sl_now_ms();
        /*
         * A pause whose HOLD was answered only at a retry may have frozen at
         * an earlier attempt, been let go 500ms later and frozen again
         * where resting had got it; an exchange that outlasted a HOLD's life
         * may have been let go meanwhile too.  Where the output is held is
         * then not known here, and an angle drawn from the tap would be
         * said again to the servo by the next change of profile.  So the
         * hold is over: the surfaces are released to their center, a state
         * both ends know, and the screen is told, as for a HOLD left
         * unrepeated.
         */
        if ((s_link.hold_unanswered && s_link.sweeping && !s_link.holding)
            || (uint32_t)(took - sent) > OUT_DEFAULT_TIMEOUT_MS) {
            /*
             * The HOLD just acknowledged is live there, and while it is the
             * far end stamps every surface with that HOLD's arrival: a
             * position written under it would go to rest 500ms after the
             * arrival, at once and unslewed.  So it is ended first with a
             * stop; one that does not land is written before the next
             * command instead.
             */
            const uint16_t stop = 0u;
            if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 1u,
                            &stop, &reply)
                || reply.op != LINK_OP_ACK) {
                s_link.sweep_unknown = true;
            }
            s_link.hold_unanswered = false;
            s_link.sweeping        = false;
            servo_phase_stopped(&s_link.far_phase);
            hold_over(&sv);
            /* Not taken as held: a caller that voids an owed release on
             * success would cancel the one just owed. */
            return false;
        }
        /* The hold that paused a running sweep: the far end keeps the
         * curve's phase as of now, and the screen draws the pause from it
         * rather than from the tap. */
        if (s_link.sweeping && !s_link.holding) {
            const uint32_t kept = servo_phase_held(&s_link.far_phase, took);
            atomic_store(&s_link.sweep_held_seq, (unsigned)sv.pause_seq);
            atomic_store(&s_link.sweep_held_kept, kept);
            atomic_store(&s_link.sweep_held_new, true);
        }
        if (!s_link.sweeping && !s_link.holding) {
            /* A hold of no sweep: nothing to resume. */
            servo_phase_stopped(&s_link.far_phase);
        }
        s_link.hold_unanswered = false;
        s_link.sweeping = false;
        s_link.holding  = true;
        /* From the send: the far end heard it no earlier than that. */
        s_link.hold_ms  = sent;
        s_link.written |= port != 0u ? (uint8_t)0x01u : s_link.channels;
        return true;
    }
    /*
     * Every command, a release included, goes to the channels the binding
     * marks as surfaces now -- never to the ones this process wrote earlier.
     *
     * A channel that has stopped being a surface is not this screen's to
     * settle, and centering it would be the defect this file just stopped
     * committing from the other side: mid-travel is a surface's rest and half
     * power on a throttle, so a channel rebound as a motor between the drag
     * and the release would be commanded to half throttle.  What settles it
     * instead is the rebinding itself, which carries the new role and the
     * rest that goes with it, or the unbinding, after which no slot renders
     * the channel at all.
     *
     * Reaching what this process never wrote is deliberate: after a panel
     * restart the far end still holds whatever it was left at, and centering a
     * surface that is not holding anything costs nothing.
     */
    /*
     * An unknown binding is not an empty one.  Returning true here would pay
     * a release that settled nothing and let the bench arm onto surfaces the
     * far end is still rendering; returning false keeps the debt, and
     * ARMING_ACT_ARM refuses the arm and says so.  It is paid as soon as a
     * read succeeds, which the poll loop retries every second.
     */
    if (port == 0u && !s_link.known) {
        return false;
    }
    /* A port is one output, kept as bit 0 of what was written. */
    const uint8_t mask = port != 0u ? (uint8_t)0x01u
                         : (sv.kind == SERVO_CMD_RELEASE ? s_link.channels
                                                         : sl_drive_mask());
    /*
     * Nothing is bound as a surface, or nothing is holding a position, so
     * there is nothing to say.  True rather than false: a false here would
     * leave a release owed for ever, and ARMING_ACT_ARM refuses to arm while
     * one is -- a bench with only a motor on it would stop arming.
     */
    if (mask == 0u) {
        /* A sweep of nothing never starts, so no start is published for it:
         * the screen is told instead, or it would wait for one. */
        if (sv.kind == SERVO_CMD_SWEEP) {
            atomic_store(&s_link.sweep_refused, true);
            /* And not kept to be said again: a binding with a surface,
             * after a reconnect, would sweep it with no tap. */
            s_link.held.kind = SERVO_CMD_NONE;
        }
        /*
         * A release settles what was written, as the release below does
         * once it has centered its runs.  A bit kept here names a port that
         * is no longer the target: an IOmcu that started again holds the
         * standard outputs as TARGET and the port's CMD at rest.  No write
         * can pay it, and servo_link_prog_service() would wait on it for
         * ever before it puts the port back as the target.  The next ARM
         * centers the target in force before it arms.
         */
        if (sv.kind == SERVO_CMD_RELEASE) {
            s_link.written = 0u;
        }
        return true;
    }
    uint8_t first = 0u, count = 0u;
    if (sv.kind == SERVO_CMD_RELEASE) {
        /*
         * Stop holding the surfaces where the horn put them: each is
         * commanded to the center it rests at.  The slots are the operator's,
         * written from the OUTPUTS screen, and are not touched -- a screen
         * that cleared one would take away the wiring the operator described,
         * and on a bench where a motor holds the lowest pin it would take
         * away the motor's.
         *
         * Whether the far end took it is returned rather than assumed: a
         * write that did not land leaves the surface where it was, and the
         * caller's record of owing the release is the only thing that would
         * notice.
         */
        uint16_t center[LINK_OUT_CHANNELS];
        for (uint8_t i = 0; i < LINK_OUT_CHANNELS; ++i) {
            center[i] = (uint16_t)(LINK_CH_SPAN / 2u);
        }
        /* The midpoint of the range the screen last named, which the
         * screen centers on its PULSE CENTER. */
        const bool ranged = s_link.range.kind != SERVO_CMD_NONE;
        uint16_t cfg[LINK_CC_COUNT];
        servo_cfg(&s_link.range, cfg);
        for (uint8_t at = 0u; servo_next_run(mask, at, &first, &count);
             at = (uint8_t)(first + count)) {
            if (ranged
                && !servo_cfg_write(port, first, count, cfg, &reply)) {
                return false;
            }
            if (!servo_cmd_write(port, first, count, center, &reply)) {
                return false;
            }
            /* Settled, so no longer holding anything.  Run by run, because a
             * later one can still fail and the debt is what is left. */
            s_link.written &= (uint8_t)~servo_run_bits(first, count);
        }
        /*
         * And nothing is held anywhere else either.  A bit left over names a
         * channel that has stopped being a surface, which this screen must
         * not write and whose own rebinding has already given it a rest;
         * keeping it would owe a release that no write can ever pay.
         */
        s_link.written = 0u;
        return true;
    } else {
        /*
         * Configuration and command, sent whole every time.  The IOmcu
         * may have reset since the last write, so the range the pulse is
         * clamped against is restated with each pulse.
         */
        /*
         * The endpoints the screen named, not this file's.  A narrow servo
         * runs 660 to 860us and its center is below a standard servo's
         * floor, so clamping it against 1000 to 2000 would send its whole
         * travel to one end.  A command that names no range keeps the
         * standard one.
         */
        const bool named = servo_named(&sv);
        const uint16_t min_us = named ? sv.min_us : (uint16_t)SERVO_MIN_US;
        const uint16_t max_us = named ? sv.max_us : (uint16_t)SERVO_MAX_US;
        const uint16_t span = us_to_span(sv.value_us, min_us, max_us);

        /*
         * Only the channels the binding marked surfaces are written, and the
         * role written to them is the one they already carry.  A write that
         * reached further would be this screen deciding what a channel is
         * for, and a motor channel told it is a surface rests at mid-travel,
         * which on a throttle is half power.
         */
        uint16_t cfg[LINK_CC_COUNT];
        uint16_t cmd[LINK_OUT_CHANNELS];
        servo_cfg(&sv, cfg);
        for (uint8_t i = 0; i < LINK_OUT_CHANNELS; ++i) {
            cmd[i] = span;
        }
        if (sv.kind == SERVO_CMD_SWEEP) {
            /*
             * The range first, as for a position, then the curve in one
             * frame.  A sweep that is starting first clears the movement
             * count, so it runs until it is stopped; one that is running is
             * only repeated, which keeps it going.
             */
            for (uint8_t at = 0u; servo_next_run(mask, at, &first, &count);
                 at = (uint8_t)(first + count)) {
                if (!servo_cfg_write(port, first, count, cfg, &reply)) {
                    return false;
                }
                if (servo_countermanded()) {
                    return false;
                }
            }
            const uint16_t curve[4] = { sv.sweep_kind, sv.sweep_mhz,
                                        sv.sweep_span, sv.sweep_dwell_ms };
            /*
             * A resume of the sweep held there carries it on from its phase
             * (4.6).  An older IOmcu, or one that refuses -- the hold
             * ended there, or the curve changed -- gets the curve whole and
             * starts it over, and the operator is told once it has.
             */
            /*
             * A HOLD that went unanswered and was never acknowledged may or
             * may not have reached the far end, so it is either running or
             * holding: the resume starts the curve over from a stop, and the
             * operator is told.
             */
            const bool held_sweep =
                (s_link.holding && servo_phase_resumable(&s_link.far_phase))
                || s_link.hold_unanswered;
            const bool timed = !s_link.hold_unanswered;
            servo_resume_t plan = servo_page_resume_plan(
                sv.resume, held_sweep, timed, s_link.minor, false);
            if (plan == SERVO_RESUME_WRITE) {
                const uint16_t resume = LINK_SV_RESUME;
                if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 1u,
                                &resume, &reply)) {
                    /* It may have taken: the next command stops first. */
                    s_link.sweep_unknown = true;
                    return false;
                }
                if (reply.op == LINK_OP_ACK) {
                    const uint32_t took = sl_now_ms();
                    memcpy(s_link.curve, curve, sizeof(curve));
                    s_link.curve_ms = took;
                    s_link.sweeping = true;
                    s_link.holding  = false;
                    /* Phase 0 moved on by the hold; the screen draws from
                     * it whatever phase it took the pause to have. */
                    uint32_t start = took;
                    (void)servo_phase_resumed(&s_link.far_phase, took, &start);
                    s_link.hold_unanswered = false;
                    /* And when it began to move again, for the drawing. */
                    atomic_store(&s_link.sweep_frozen_ms, took);
                    atomic_store(&s_link.sweep_start_ms, start);
                    atomic_store(&s_link.sweep_start_seq,
                                 (unsigned)sv.start_seq);
                    atomic_store(&s_link.sweep_start_from,
                                 (unsigned)SERVO_SWEEP_RESUMED);
                    atomic_store(&s_link.sweep_start_new, true);
                    servo_resume_taken(sv.start_seq);
                    s_link.written |= mask;
                    return true;
                }
                plan = servo_page_resume_plan(sv.resume, held_sweep, timed,
                                              s_link.minor, true);
            }
            if (plan == SERVO_RESUME_TOO_OLD || plan == SERVO_RESUME_REFUSED
                || plan == SERVO_RESUME_UNTIMED) {
                /*
                 * Over from the beginning whatever the far end is doing.  A
                 * RESUME whose acknowledgement was lost has it running from
                 * the kept phase, and a refusal of the retry would leave the
                 * curve written next carrying that on while the screen draws
                 * it from the start.  A stop first makes it a start there.
                 */
                const uint16_t stop = 0u;
                if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 1u,
                                &stop, &reply)
                    || reply.op != LINK_OP_ACK) {
                    return false;
                }
                /* Stopped there: what follows is a start, from rest. */
                s_link.sweeping = false;
                s_link.holding  = false;
                servo_phase_stopped(&s_link.far_phase);
            }
            if (!s_link.sweeping) {
                const uint16_t endless = 0u;
                if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP_MOVES,
                                1u, &endless, &reply)
                    || reply.op != LINK_OP_ACK) {
                    return false;
                }
                /* And asked again before the write that starts it moving:
                 * the pump runs inside that wait as inside the others. */
                if (servo_countermanded()) {
                    return false;
                }
            }
            if (!write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 4u, curve,
                            &reply)) {
                /* It may have taken: the next command stops first. */
                s_link.sweep_unknown = true;
                return false;
            }
            if (reply.op != LINK_OP_ACK) {
                return false;
            }
            if (plan == SERVO_RESUME_TOO_OLD) {
                sl_alert(SERVO_LINK_ALERT_RESUME_OLD);
            } else if (plan == SERVO_RESUME_REFUSED) {
                sl_alert(SERVO_LINK_ALERT_RESUME_REFUSED);
            } else if (plan == SERVO_RESUME_UNTIMED) {
                sl_alert(SERVO_LINK_ALERT_RESUME_UNTIMED);
            }
            /* A start there: no sweep running, a changed curve, or one the
             * far end stopped because nothing repeated it for as long as a
             * channel command is trusted, and starts again from zero. */
            const uint32_t took = sl_now_ms();
            const uint32_t gap = took - s_link.curve_ms;
            servo_sweep_from_t from = SERVO_SWEEP_FROM_HERE;
            bool started = true;
            if (!s_link.sweeping) {
                from = SERVO_SWEEP_FROM_REST;
            } else if (gap > OUT_DEFAULT_TIMEOUT_MS) {
                /* It froze when the last write went unrepeated for that
                 * long; this starts it again from there. */
                from = SERVO_SWEEP_FROM_FROZEN;
                atomic_store(&s_link.sweep_frozen_ms,
                             s_link.curve_ms + OUT_DEFAULT_TIMEOUT_MS);
            } else if (memcmp(curve, s_link.curve, sizeof(curve)) == 0) {
                started = false;   /* repeated: it carries on */
            }
            if (!started && sv.resume) {
                /*
                 * A resume whose HOLD never left: the far end ran on, and
                 * this write only repeats its curve.  The screen waits for a
                 * start to draw from, so it gets one, at the curve's own
                 * phase 0, from where the output is.
                 */
                atomic_store(&s_link.sweep_start_ms, s_link.far_phase.start_ms);
                atomic_store(&s_link.sweep_start_seq, (unsigned)sv.start_seq);
                atomic_store(&s_link.sweep_frozen_ms, took);
                atomic_store(&s_link.sweep_start_from,
                             (unsigned)SERVO_SWEEP_RESUMED);
                atomic_store(&s_link.sweep_start_new, true);
                s_link.hold_unanswered = false;
                servo_resume_taken(sv.start_seq);
            }
            if (started) {
                servo_phase_started(&s_link.far_phase, took);
                s_link.hold_unanswered = false;
                /* A resume that fell back to this start is used up: its
                 * repeats are the curve, not resumes. */
                servo_resume_taken(sv.start_seq);
                memcpy(s_link.curve, curve, sizeof(curve));
                atomic_store(&s_link.sweep_start_ms, took);
                atomic_store(&s_link.sweep_start_seq, (unsigned)sv.start_seq);
                atomic_store(&s_link.sweep_start_from, (unsigned)from);
                atomic_store(&s_link.sweep_start_new, true);
            }
            s_link.curve_ms = took;
            s_link.sweeping = true;
            s_link.holding  = false;
            /* Every surface is moving, so a release owes each a center. */
            s_link.written |= mask;
            return true;
        }
        /*
         * What the channel is, then what it is to do.  Each is its own
         * transaction and the far end steps its outputs between them, so a
         * range that had not arrived would clamp the pulse against the one
         * before it: a narrow servo selected against a standard configuration
         * renders 1500us, past its 860us maximum.  The 100ms refresh is
         * the retry.
         *
         * Both waits can take a second and the pump runs inside them, so a
         * stop can be applied and a disarm posted between one and the next.
         * Giving up part way leaves the surfaces already written holding what
         * was asked for, and the next refresh or the release settles them;
         * no pin changes hands either way, because no slot is written here.
         */
        for (uint8_t at = 0u; servo_next_run(mask, at, &first, &count);
             at = (uint8_t)(first + count)) {
            if (!servo_cfg_write(port, first, count, cfg, &reply)) {
                return false;
            }
            if (servo_countermanded()) {
                return false;
            }
            if (!servo_cmd_write(port, first, count, cmd, &reply)) {
                return false;
            }
            /* Landed, so this run is holding a position and a release owes
             * it a center.  Recorded before the next run is attempted: one
             * that fails must not lose what an earlier one did. */
            s_link.written |= servo_run_bits(first, count);
            if (servo_countermanded()) {
                return false;
            }
        }
        atomic_store(&s_link.position_ms, sl_now_ms());
        return true;
    }
}

/*
 * The SERVO page: the frame rate of the PWM target -- every PWM output
 * rendering a surface for the standard target, the one programming port
 * for a port target (protocol 4.19).  An IOmcu before protocol 4.1 has
 * no such page and runs each slot at its binding's rate, 50Hz for a servo.
 * From 4.19 a TARGET change sets the page back to 0; prog_link_rate() says
 * so and servo_link_rate_reset_note() records it here.
 *
 * The rate is written with every held position, not once: an IOmcu that
 * restarts between two polls goes back to each slot's own rate without the
 * link ever going down, and only a write that lands says what the pins run
 * at.  A refusal is the binding's answer, not the wire's -- a surface sharing
 * a PWM slice with an output at another rate -- so the same rate is not
 * asked again until it changes, the binding is rewritten or the link comes
 * back.
 */
/** @brief The binding's SERVO PWM rate, Hz. */
#define SERVO_BIND_HZ    50u

/**
 * @brief Publish the rate's state and Hz for servo_link_rate_shown().
 *
 * @param st  The rate's state.
 * @param hz  The rate, in Hz.
 */
static void servo_rate_show(servo_rate_state_t st, uint16_t hz)
{
    atomic_store(&s_link.rate_shown, ((unsigned)st << 16) | hz);
}

/** @brief What became of a rate written: the pins run at it, the binding will
 *        not
 * have it -- final until something changes -- or nothing answered. */
typedef enum {
    RATE_LANDED,    /**< the pins run at it, or no rate was named */
    RATE_REFUSED,   /**< the binding will not have it: final until something
                         changes */
    RATE_NO_ANSWER  /**< nothing answered: asked again */
} rate_result_t;

/**
 * @brief Write a frame rate to the SERVO page, and record what became of it.
 *
 * @param hz  The frame rate, in Hz. 0 names no rate and lands at once.
 * @return    RATE_LANDED, RATE_REFUSED or RATE_NO_ANSWER.
 */
static rate_result_t write_servo_rate(uint16_t hz)
{
    if (hz == 0u) {
        return RATE_LANDED;   /* a command that names no rate */
    }
    if (!s_link.rate_page) {
        /* Every PWM output at its binding's rate, which no profile is
         * faster than. */
        servo_rate_show(SERVO_RATE_UNSUPPORTED, hz);
        return RATE_LANDED;
    }
    if (hz == s_link.hz_refused) {
        return RATE_REFUSED;
    }
    link_msg_t reply;
    if (!write_regs(LINK_PAGE_SERVO, LINK_SV_FRAME_HZ, 1u, &hz, &reply)) {
        return RATE_NO_ANSWER;
    }
    if (reply.op == LINK_OP_ACK) {
        s_link.hz_sent    = hz;
        s_link.hz_refused = 0u;
        servo_rate_show(servo_rate_in_force(s_link.minor), hz);
        return RATE_LANDED;
    }
    if (reply.op == LINK_OP_NACK) {
        s_link.hz_refused = hz;
        servo_rate_show(SERVO_RATE_REFUSED, hz);
        return RATE_REFUSED;
    }
    return RATE_NO_ANSWER;
}

/**
 * @brief The rate the PWM target runs at as far as this end knows, or
 *        SERVO_HZ_UNKNOWN.
 *
 * @return  SERVO_HZ_UNKNOWN; otherwise the acknowledged rate, or SERVO_BIND_HZ
 *          (50Hz) for 0, which is each slot's own rate.
 */
static uint16_t servo_rate_now(void)
{
    if (s_link.hz_sent == SERVO_HZ_UNKNOWN) {
        return SERVO_HZ_UNKNOWN;
    }
    return (s_link.hz_sent != 0u) ? s_link.hz_sent : (uint16_t)SERVO_BIND_HZ;
}

/**
 * @brief One position with its rate.
 *
 * The pins must never carry a fast rate with the wider pulses of a slower
 * profile: a 760us tail servo going back to STANDARD PWM takes 50Hz first and
 * then 1000 to 2000us, never 1500us at 560Hz.  So a rate going up follows
 * the pulse widths, and only once every one of them landed; any other rate
 * leads them, and a position waits for it unless the pins are known to run no
 * faster than it.  A rate not known counts as fast.  A position held back is
 * asked again with the next hold.
 *
 * Done only when the rate is settled too: a rate nobody answered leaves a
 * release owed, so it is written again.  A refused one is settled -- the
 * screen says REFUSED and the pins keep the slower rate -- because a release
 * owed for ever would stop the bench arming.
 *
 * @param sv  The position and its frame rate.
 * @return    true when the position was written and the rate settled, a
 *            refused rate counting as settled; false when either was not.
 */
static bool write_servo_and_rate(const servo_cmd_t sv)
{
    const uint16_t now_hz = servo_rate_now();
    if (now_hz != SERVO_HZ_UNKNOWN && sv.frame_hz > now_hz) {
        if (!write_servo(sv)) {
            return false;
        }
        return write_servo_rate(sv.frame_hz) != RATE_NO_ANSWER;
    }
    if (write_servo_rate(sv.frame_hz) != RATE_LANDED
        && (now_hz == SERVO_HZ_UNKNOWN || now_hz > sv.frame_hz)) {
        return false;
    }
    return write_servo(sv);
}

/*
 * Each slot back at its own rate.
 *
 * Before a binding: the rate the SERVO page holds was checked against the
 * binding being replaced, and left in place a motor bound beside a 560Hz
 * surface would be refused by the silicon and stay still.  At link-up: a panel
 * that restarted, or a link that only went quiet, can leave the far end holding
 * a heli rate the screen no longer shows.  True when it landed, or there is no
 * page to reset; otherwise the rate in force is not known.
 *
 * servo_link_rate_reset_note() is what a reset leaves behind at this end,
 * for the reset a binding's own sequence sends (bind_link_write()) as well.
 */
void servo_link_rate_reset_note(bool page, bool landed)
{
    s_link.hz_refused = 0u;
    if (!page) {
        s_link.hz_sent = 0u;
        servo_rate_show(SERVO_RATE_UNSUPPORTED, 0u);
        return;
    }
    s_link.hz_sent = landed ? 0u : (uint16_t)SERVO_HZ_UNKNOWN;
    servo_rate_show(SERVO_RATE_UNSENT, 0u);
}

/**
 * @brief Put each slot back at its own rate: 0 written to the SERVO page's
 *        frame rate, or nothing to write when the IOmcu has no such page.
 *
 * @return  true when the reset landed, or there is no page to reset.
 */
static bool servo_rate_reset(void)
{
    if (!s_link.rate_page) {
        servo_link_rate_reset_note(false, true);
        return true;
    }
    const uint16_t own = 0u;
    link_msg_t reply;
    const bool landed = write_regs(LINK_PAGE_SERVO, LINK_SV_FRAME_HZ,
                                   1u, &own, &reply)
                        && reply.op == LINK_OP_ACK;
    servo_link_rate_reset_note(true, landed);
    return landed;
}

/*
 * Whether the rate the surfaces run at is known, after one more try at
 * putting each slot back at its own rate if it is not.
 *
 * Asked before every arm: a panel that restarted while the far end held a heli
 * rate, and whose reset at link-up went unanswered, would otherwise arm the
 * surfaces at it from any screen, while the SERVO screen shows STANDARD PWM.
 */
bool servo_link_rate_settled(void)
{
    if (s_link.hz_sent == SERVO_HZ_UNKNOWN) {
        (void)servo_rate_reset();
    }
    return s_link.hz_sent != SERVO_HZ_UNKNOWN;
}

/*
 * One servo command.
 *
 * Arming and disarming go to the same policy the motor screen's do -- the
 * bench has one armed state and one set of rules for reaching it, whichever
 * screen is up.  A disarm is acted on with or without a link, because the
 * part of it that matters most is at this end.
 */
/*
 * A servo command, onto the link: a position goes with its frame rate,
 * on the SERVO page (see write_servo_and_rate()).
 */
/**
 * @brief The receiver pass-through's ARM or DISARM: for the standard
 *        outputs, never for the SERVO target.
 *
 * An ARM writes the CHAN_CFG of every surface of the bank under the
 * command's range and speed (the endpoints the pass-through scales over),
 * commands each of them to its center, then arms the surface role; it
 * touches no programming port.  A channel the receiver feeds takes nothing
 * from the center write.  A DISARM only disarms: the outputs the pass-through fed go to their
 * rest by themselves.  A write that does not land arms nothing; the screen's
 * wait for the answer ends.
 *
 * @param sv      The command.
 * @param link_up Whether the link is up.
 * @param stops   The stop count the command carries.
 */
static void servo_link_apply_bank(const servo_cmd_t sv, bool link_up,
                                  uint32_t stops)
{
    if (sv.kind == SERVO_CMD_DISARM) {
        sl_disarm(link_up);
        return;
    }
    if (sv.kind != SERVO_CMD_ARM) {
        return;
    }
    if (!link_up || !s_link.known) {
        sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_LINK);
        return;
    }
    /*
     * The rate and the endpoints in the order write_servo_and_rate() keeps: a
     * rate going up follows the endpoints, any other rate leads them, so
     * the pins never carry 1000 to 2000us at 560Hz.  The SERVO page's rate is
     * the bank's only while the standard outputs are the target; a port as
     * the target owns it, and the bank keeps its slots' own rates.
     */
    const bool bank_rate = prog_link_target(s_link.ctx->prog) == 0u;
    const uint16_t now_hz = servo_rate_now();
    const bool rising = bank_rate && now_hz != SERVO_HZ_UNKNOWN
                        && sv.frame_hz > now_hz;

    if (bank_rate && !rising
        && write_servo_rate(sv.frame_hz) != RATE_LANDED
        && (now_hz == SERVO_HZ_UNKNOWN || now_hz > sv.frame_hz)) {
        sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_RATE);
        return;
    }
    {
        link_msg_t reply;
        uint16_t cfg[LINK_CC_COUNT];
        uint16_t center[LINK_OUT_CHANNELS];
        uint8_t first = 0u, count = 0u;

        servo_cfg(&sv, cfg);
        for (uint8_t i = 0u; i < LINK_OUT_CHANNELS; ++i) {
            center[i] = (uint16_t)(LINK_CH_SPAN / 2u);
        }
        for (uint8_t at = 0u; servo_next_run(s_link.channels, at, &first, &count);
             at = (uint8_t)(first + count)) {
            if (servo_named(&sv)
                && !servo_cfg_write(0u, first, count, cfg, &reply)) {
                sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_CONFIG);
                return;
            }
            /*
             * Every surface of the bank is centered under the range just
             * written, as SERVO's ARM does for the surfaces it does not
             * drive: after a panel restart the IOmcu can still hold the
             * command from before it on a surface the map leaves alone, and
             * arming would render it.  A channel the receiver feeds takes
             * nothing from this write (the IOmcu leaves it to the bus), so
             * the receiver's outputs are not touched.  A write that is not
             * acknowledged arms nothing.
             */
            if (!servo_cmd_write(0u, first, count, center, &reply)) {
                sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_CENTER);
                return;
            }
        }
    }
    if (rising && write_servo_rate(sv.frame_hz) == RATE_NO_ANSWER) {
        sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_RATE);
        return;
    }
    if (stops != sl_stop_count()) {
        sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_STOP);
        return;
    }
    sl_arm_bank(sv.ask);
}

void servo_link_apply(const servo_cmd_t sv, bool link_up, uint32_t stops)
{
    if (sv.bank) {
        servo_link_apply_bank(sv, link_up, stops);
        return;
    }
    /* The drain has reached a command at least as new as any HOLD. */
    atomic_store(&s_link.hold_request, false);
    s_link.sbus_id = sv.sbus_id;
    /* Every command from the screen carries its range, a release included,
     * and the release the arm owes is paid with it. */
    if (servo_named(&sv)) {
        s_link.range = sv;
    }
    if (sv.kind == SERVO_CMD_ARM) {
        /*
         * The surfaces are centered first, whether or not this process cached
         * a position.  After a panel restart the far end can still hold the
         * command from before it, and arming would render that: the same
         * reason DISARM and RELEASE ask unconditionally.  The arm itself
         * waits for it -- see ARMING_ACT_ARM.
         */
        s_link.held.kind = SERVO_CMD_NONE;
        s_link.release_owed = true;
        servo_link_service(link_up);
        /*
         * And the gesture is asked about again, because that call can wait a
         * second on the wire and the pump runs inside it: a stop, or touch
         * dying and recovering, can happen between the drain's check and
         * this line, and the arm would then be one the bench has already
         * invalidated.
         */
        if (stops != sl_stop_count()) {
            sl_refuse_arm(sv.ask, SERVO_LINK_REFUSE_STOP);
            return;
        }
        /* The surfaces and the programming ports, and no motor. */
        sl_arm_surfaces(sv.ask);
        return;
    }
    if (sv.kind == SERVO_CMD_DISARM) {
        /*
         * Asked for by this screen, so the surfaces are centered whether or not
         * this process cached a position for them -- the far end keeps its
         * channel commands across a panel restart, and the screen promises to
         * let go of the output.
         */
        s_link.held.kind = SERVO_CMD_NONE;
        s_link.release_owed = true;
        sl_disarm(link_up);
        servo_link_service(link_up);
        return;
    }
    if (sv.kind == SERVO_CMD_RELEASE) {
        /*
         * Asked for, so the surfaces are centered whether or not this process
         * remembers commanding them: after a panel restart the far end holds
         * a position this end never wrote, and the button says it releases
         * the output.
         */
        s_link.held.kind = SERVO_CMD_NONE;
        s_link.release_owed = true;
        servo_link_service(link_up);
        return;
    }
    /*
     * A sweep or a hold reaching here with the link down was ended with the
     * link on the screen: kept, it would be said when the link comes back
     * and start motion nobody asked for.
     */
    if (!link_up && !servo_cmd_survives_link_loss(&sv)) {
        /*
         * It superseded the drive held before it on the screen, which ends
         * it with the link and draws the surfaces at rest: that one is not
         * said again either, and a position written out there is owed its
         * release, as servo_link_let_go() owes it.
         */
        servo_link_let_go();
        return;
    }
    /*
     * A command asked during a pause the panel has let go of -- queued
     * behind the HOLD whose late acknowledgement ended it: a resume, or a
     * position said again under a changed profile -- is stale.  The screen
     * shows the surfaces released to rest; sent, the resume would start
     * motion it does not show and the position would void the release and
     * hold an angle drawn from the abandoned pause.
     */
    if (servo_cmd_stale(&s_link.pause_ended, &sv)) {
        return;
    }
    s_link.held = sv;
    s_link.next_ms = sl_now_ms() + SERVO_HOLD_MS;
    /*
     * And a sweep goes only once an owed release is paid: the surfaces at
     * their center, a start both ends know, not wherever a stop froze them.
     * One not yet paid keeps the sweep held, and the refresh pays it first.
     */
    if (sv.kind == SERVO_CMD_SWEEP && s_link.release_owed) {
        servo_link_service(link_up);
        if (s_link.release_owed) {
            return;
        }
    }
    if (link_up && write_servo_and_rate(sv)) {
        /*
         * The surfaces are holding this position now, so an older release
         * still owed for them is void.  Paying it afterwards would center
         * what was just asked for and leave the output at rest until the next
         * refresh.  A write that failed leaves the debt where it was.
         */
        s_link.release_owed = false;
    }
}

void servo_link_hold_sweep(void)
{
    if (s_link.held.kind == SERVO_CMD_SWEEP) {
        s_link.held.kind = SERVO_CMD_HOLD;
        s_link.next_ms = sl_now_ms();
    }
}

/*
 * Stop holding the servo, the way throttle_to_zero() stops holding the
 * throttle, and for the same reason: a disarm that leaves a position
 * behind is an arm that steps straight back to it.
 *
 * The far end keeps the channel command through a disarm and a failsafe, and
 * outputs_arm() stamps every channel's clock, so on the next arm the surface
 * is neither overdue nor at rest -- it is at its old position, with nobody
 * having touched anything.  So the position has to be returned to center, and
 * until it can be the release is owed.
 *
 * Owed for what was written rather than for what the screen is holding: a
 * position that landed and then stopped being held is still out there, and it
 * is the far end's copy that arms the bench into it.
 */
void servo_link_let_go(void)
{
    if (s_link.held.kind != SERVO_CMD_NONE || s_link.written != 0u) {
        s_link.release_owed = true;
    }
    s_link.held.kind = SERVO_CMD_NONE;
}

/*
 * Say the servo's position again before the far end stops believing it,
 * and pay off a release that is owed.
 *
 * A channel nobody has commanded for OUT_DEFAULT_TIMEOUT_MS (500ms) goes to
 * its rest, which for a surface is mid-travel: a servo held at an endpoint
 * would swing back to center half a second after the finger stopped, with
 * the screen still showing where it was put.  The throttle is kept alive by
 * the control page, which is written every poll; nothing writes this channel
 * between touches.
 *
 * One register, and only while there is something to say.
 */
void servo_link_service(bool link_up)
{
    if (!link_up) {
        return;   /* nothing can be said, and the debt keeps */
    }
    /*
     * A rate not known is settled before anything that depends on it: while
     * a release is owed, whose rate a binding may refuse until the slots are
     * back at their own, and while the bank is armed, which poll_bench()
     * does not pass on to the far end until the rate is known.  Each slot
     * back at its own rate; a screen holding a position says its own again
     * with the next hold.
     */
    if (s_link.hz_sent == SERVO_HZ_UNKNOWN
        && (s_link.release_owed || sl_armed())) {
        (void)servo_rate_reset();
    }
    if (s_link.release_owed) {
        /* At the screen's rate, in the same order as a position: a release
         * restates the range, and a profile chosen since the last position
         * may be slower than the rate the pins still run at. */
        servo_cmd_t release = { .kind = SERVO_CMD_RELEASE };
        release.frame_hz = s_link.range.frame_hz;
        /* Only a write the far end acknowledged pays it off.  link_up is a
         * snapshot and the link can go during the transaction; forgetting an
         * unacknowledged clear would leave the slot bound with nothing left
         * to remember it. */
        s_link.release_owed = !write_servo_and_rate(release);
        return;
    }
    if (s_link.held.kind == SERVO_CMD_NONE) {
        return;
    }
    const uint32_t now = sl_now_ms();
    if ((int32_t)(now - s_link.next_ms) < 0) {
        return;
    }
    s_link.next_ms = now + SERVO_HOLD_MS;
    (void)write_servo_and_rate(s_link.held);
}

void servo_link_init(const servo_link_ctx_t *ctx)
{
    s_link.ctx = ctx;
    memset(&s_link.held, 0, sizeof(s_link.held));
    s_link.next_ms      = 0u;
    s_link.release_owed = false;
    atomic_store(&s_link.release_request, false);
    atomic_store(&s_link.hold_request, false);
    s_link.channels = 0u;
    s_link.sbus_count = 0u;
    s_link.sbus_ack_known = false;
    s_link.sbus_ack = 0u;
    s_link.sbus_waiting = false;
    atomic_store(&s_link.surfaces, false);
    atomic_store(&s_link.sweep_refused, false);
    memset(&s_link.pause_ended, 0, sizeof(s_link.pause_ended));
    s_link.known   = false;
    s_link.written = 0u;
    memset(&s_link.range, 0, sizeof(s_link.range));
    s_link.sweep_page = false;
    s_link.sweeping   = false;
    s_link.holding    = false;
    s_link.hold_ms    = 0u;
    atomic_store(&s_link.hold_lost, false);
    atomic_store(&s_link.hold_lost_seq, 0u);
    s_link.sweep_unknown = false;
    atomic_store(&s_link.sweep_able, false);
    s_link.minor = 0u;
    memset(s_link.curve, 0, sizeof(s_link.curve));
    s_link.curve_ms = 0u;
    atomic_store(&s_link.sweep_start_ms, 0u);
    atomic_store(&s_link.sweep_start_from, 0u);
    atomic_store(&s_link.sweep_frozen_ms, 0u);
    atomic_store(&s_link.sweep_start_new, false);
    atomic_store(&s_link.sweep_start_seq, 0u);
    memset(&s_link.far_phase, 0, sizeof(s_link.far_phase));
    s_link.hold_unanswered = false;
    atomic_store(&s_link.sweep_held_seq, 0u);
    atomic_store(&s_link.sweep_held_kept, 0u);
    atomic_store(&s_link.sweep_held_new, false);
    s_link.rate_page  = false;
    s_link.hz_sent    = SERVO_HZ_UNKNOWN;
    s_link.hz_refused = 0u;
    atomic_store(&s_link.rate_shown, 0u);
}

void servo_link_came_up(uint16_t minor)
{
    /*
     * Whether it takes a frame rate, and each slot back at its own.  An
     * IOmcu that only went quiet, or a panel that restarted, can leave
     * the far end holding a heli rate the screen no longer shows; a servo
     * plugged in since would meet it on the next arm.  The screen sends its
     * rate again with its next position.
     */
    s_link.rate_page = minor >= LINK_MINOR_SERVO_RATE;
    /* 4.6 carries a held sweep on from its phase (LINK_SV_RESUME), and
     * 4.19 sends the rate to the PWM target alone (servo_rate_in_force()).
     * The store may stand before or after the reset with the same result:
     * servo_rate_reset() reads s_link.rate_page, not the minor, and the
     * minor's readers (write_servo_rate(), the sweep's resume plan) run
     * later on this task. */
    s_link.minor         = minor;
    (void)servo_rate_reset();
    s_link.sweep_page    = minor >= 2u;
    s_link.sweeping      = false;
    s_link.holding       = false;
    s_link.hold_unanswered     = false;
    servo_phase_stopped(&s_link.far_phase);
    s_link.sweep_unknown = s_link.sweep_page;
    atomic_store(&s_link.sweep_able, s_link.sweep_page);
}

void servo_link_lost(void)
{
    /* A sweep or a hold ends with the link, here as on the screen
     * and at the far end: kept, it would be said again when the
     * link comes back and start motion nobody asked for. */
    if (!servo_cmd_survives_link_loss(&s_link.held)) {
        s_link.held.kind = SERVO_CMD_NONE;
    }
}

void servo_link_binding(uint8_t channels, bool known)
{
    s_link.channels = channels;
    s_link.known    = known;
    servo_link_surfaces_publish();
}

void servo_link_sbus(uint8_t first, uint8_t count)
{
    s_link.sbus_first = first;
    s_link.sbus_count = count;
}

void servo_link_sbus_ack(bool known, uint8_t servo)
{
    s_link.sbus_ack_known = known;
    s_link.sbus_ack       = known ? servo : 0u;
}

void servo_link_forget_binding(void)
{
    s_link.known = false;
}

bool servo_link_binding_known(void)
{
    return s_link.known;
}

void servo_link_prog_service(void)
{
    /* A sweep state not known since the link came up is settled on a
     * disarmed bench with a stop, when a target change waits on it: an
     * IOmcu that restarted, or one whose TARGET a programming session
     * took back, gets the tester's port again in SAFE and not only with
     * the first command after the next ARM.  An ask waits on it as well: a
     * port not bound, as on a DShot function, gives no target change and no
     * position from the screen, and the ask is then all that writes. */
    const bool ask_open = prog_link_ask_open(s_link.ctx->prog);
    if (s_link.sweep_unknown && !sl_armed() && !s_link.sweeping
        && !s_link.holding
        && (prog_link_pending(s_link.ctx->prog) || ask_open)) {
        link_msg_t reply = { 0 };
        const uint16_t stop = 0u;
        if (write_regs(LINK_PAGE_SERVO, LINK_SV_SWEEP, 1u, &stop, &reply)
            && reply.op == LINK_OP_ACK) {
            s_link.sweep_unknown = false;
        }
    }
    const bool rest = !sl_armed() && !s_link.sweeping
                      && !s_link.holding && !s_link.sweep_unknown;
    /* A position nobody holds any more is let go for an ask too.  One a
     * screen holds stays: the ask waits and says so. */
    if (rest && (prog_link_pending(s_link.ctx->prog)
                 || (ask_open && s_link.held.kind == SERVO_CMD_NONE))) {
        servo_link_let_go();
    }
    const bool quiet = rest && !s_link.release_owed && s_link.written == 0u
                       && s_link.held.kind == SERVO_CMD_NONE;
    prog_link_rest_note(s_link.ctx->prog,
                        quiet ? PROG_LINK_WAIT_NONE
                              : sl_armed() ? PROG_LINK_WAIT_SAFE
                                           : PROG_LINK_WAIT_TEST);
    prog_link_write_t w;
    if (prog_link_next(s_link.ctx->prog, quiet, &w)) {
        link_msg_t reply = { 0 };
        /* A pulse comes on under the range the screen names, stated to the
         * port first: from 4.16 a range longer than the frame refuses it,
         * and the port may still hold another profile's. */
        const uint8_t on = prog_link_pulse_on(s_link.ctx->prog, &w);
        /* final: the IOmcu refused it, and not as busy. */
        bool ack = true, final = false;
        if (on != 0u && servo_named(&s_link.range)) {
            uint16_t cfg[LINK_CC_COUNT];
            servo_cfg(&s_link.range, cfg);
            ack = servo_cfg_write(on, 0u, 1u, cfg, &reply);
        }
        if (ack) {
            const bool said = write_regs(LINK_PAGE_PROG, w.off, 1u, &w.value,
                                         &reply);
            ack   = said && reply.op == LINK_OP_ACK;
            final = said && !ack && reply.regs[0] != (uint16_t)LINK_NACK_BUSY;
        }
        prog_link_written(s_link.ctx->prog, &w, ack);
        if (!ack && !final) {
            prog_link_not_final(s_link.ctx->prog, &w);
        }
    }
    /* From 4.19 a TARGET change returns the SERVO rate to 0: the next
     * position that wants a faster one leads with it again, and one whose
     * TARGET write went unanswered counts as fast until a reset lands. */
    switch (prog_link_rate(s_link.ctx->prog)) {
    case PROG_LINK_RATE_RESET:
        servo_link_rate_reset_note(s_link.rate_page, true);
        break;
    case PROG_LINK_RATE_UNKNOWN:
        servo_link_rate_reset_note(s_link.rate_page, false);
        break;
    case PROG_LINK_RATE_KEPT:
    default:
        break;
    }
}

bool servo_link_release_owed(void)
{
    return s_link.release_owed;
}

uint16_t servo_link_hz_sent(void)
{
    return s_link.hz_sent;
}

bool servo_link_take_release(void)
{
    if (!atomic_exchange(&s_link.release_request, false)) {
        return false;
    }
    s_link.held.kind = SERVO_CMD_NONE;
    s_link.release_owed = true;
    return true;
}

void servo_link_ask_release(void)
{
    atomic_store(&s_link.release_request, true);
}

void servo_link_ask_hold(void)
{
    atomic_store(&s_link.hold_request, true);
}

unsigned servo_link_rate_shown(void)
{
    return atomic_load(&s_link.rate_shown);
}

uint32_t servo_link_position_ms(void)
{
    return atomic_load(&s_link.position_ms);
}

bool servo_link_sweep_able(void)
{
    return atomic_load(&s_link.sweep_able);
}

bool servo_link_surfaces(void)
{
    return atomic_load(&s_link.surfaces);
}

bool servo_link_take_sweep_refused(void)
{
    return atomic_exchange(&s_link.sweep_refused, false);
}

bool servo_link_take_hold_lost(uint16_t *pause_seq)
{
    if (!atomic_exchange(&s_link.hold_lost, false)) {
        return false;
    }
    *pause_seq = (uint16_t)atomic_load(&s_link.hold_lost_seq);
    return true;
}

bool servo_link_take_sweep_held(uint16_t *pause_seq, uint32_t *kept_ms)
{
    if (!atomic_exchange(&s_link.sweep_held_new, false)) {
        return false;
    }
    *pause_seq = (uint16_t)atomic_load(&s_link.sweep_held_seq);
    *kept_ms   = atomic_load(&s_link.sweep_held_kept);
    return true;
}

bool servo_link_take_sweep_start(void)
{
    return atomic_exchange(&s_link.sweep_start_new, false);
}

servo_link_start_t servo_link_sweep_start(void)
{
    servo_link_start_t st;
    st.start_seq = (uint16_t)atomic_load(&s_link.sweep_start_seq);
    st.start_ms  = atomic_load(&s_link.sweep_start_ms);
    st.from      = (servo_sweep_from_t)atomic_load(&s_link.sweep_start_from);
    st.frozen_ms = atomic_load(&s_link.sweep_frozen_ms);
    return st;
}
