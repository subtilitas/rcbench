/**
 * @file panel_link.h
 * @brief panel_link.c and main.c: the link to the IOmcu, its exchanges and the
 *        CONTROL page.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "busfault_screen.h"
#include "link_bringup.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_pages.h"
#include "link_port.h"
#include "panel_bench.h"
#include "safety_gate.h"

/**
 * @brief The link to the IOmcu, used during bring-up and in the loop.
 *
 * Control task; bring-up before the task starts.  The render loop reads its
 * counters polls and timeouts for the link-lost screen with no lock
 * (link_lost_report()).
 */
extern link_host_t s_host;

/**
 * @brief A link_cap_t bitmap from the IOmcu's identity page.
 *
 * Written by the control task (bring-up before it starts), read by the render
 * loop and the control task; atomic.
 */
extern atomic_uint s_capabilities;

/**
 * @brief Bring-up state of the IOmcu link.
 *
 * Control task; bring-up before the task starts.
 */
extern link_bringup_t s_bring;

/**
 * @brief When the link went, now_ms(); 0 while it is up.
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_uint s_link_lost_ms;

/**
 * @brief Whether the screen has had its turn for this outage.
 *
 * Set by the render loop, cleared by the control task; plain, no lock.
 */
extern bool s_link_lost_shown;

/**
 * @brief Recoveries of this outage.
 *
 * Written by the control task, read by the control task and the render loop;
 * plain, no lock.
 */
extern uint32_t s_recoveries;

/** @brief Recoveries since boot.  Control task only. */
extern uint32_t s_recoveries_total;

/**
 * @brief The IOmcu's protocol minor.
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_uint s_far_minor;

/**
 * @brief The IOmcu's protocol minor as last read; any task.
 * @return s_far_minor; 0 before the first read
 */
static inline uint16_t far_minor(void)
{
    return (uint16_t)atomic_load(&s_far_minor);
}

/**
 * @brief The IOmcu's board identity.
 *
 * Control task; bring-up before the task starts.
 */
extern uint16_t s_board;

/**
 * @brief Whether the IOmcu's pole count is not current and a write is owed.
 *
 * Set by the render loop and the control task, cleared by the control task;
 * atomic.
 */
extern atomic_bool s_poles_owed;

/**
 * @brief The pole count the IOmcu is to hold.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_poles_value;

/** @brief Print one console report on the calling task. */
void console_report_print(const link_report_in_t *r);

/**
 * @brief Exchanges that ended unanswered.
 *
 * Control task; bring-up before the task starts.
 */
extern uint32_t s_unanswered;

/** @brief Whether a far end is held to be answering.  Control task only. */
extern bool s_link_is_up;

/**
 * @brief Set by an exchange that ended unanswered with the link up.
 *
 * Control task; bring-up before the task starts.
 */
extern bool s_link_quiet;

/**
 * @brief Put a built request on the wire and wait for its answer.
 * @param host the link host state
 * @param req the built request
 * @param reply takes the answer
 * @return true when an answer arrived, also a refusal; false when the
 *         exchange ended unanswered
 */
bool exchange(link_host_t *host, const link_msg_t *req, link_msg_t *reply);

/**
 * @brief The clock, as shared/link asks for it.
 * @param ctx Unused.
 * @return now_ms().
 */
uint32_t port_now(void *ctx);

/**
 * @brief Between two exchanges of one sequence: the control pump, at most
 *        every 5ms while it is live.
 * @param ctx Unused.
 */
void     port_between(void *ctx);

/**
 * @brief exchange(), port_now() and port_between(), as shared/link asks for
 *        them.
 *
 * Constant.
 */
extern const link_port_t k_port;

/**
 * @brief Read @p count registers of @p page from @p offset over the link.
 *
 * Through link_read_split(): a read asks for at most LINK_READ_REGS_MAX (16)
 * registers an exchange from an IOmcu of 4.35 or later, so a reply of 4
 * frames fits the TWAI controller's receive FIFO and an interrupt held while
 * it arrives delays it and cannot overrun the FIFO.  A wider read is two
 * exchanges and one state of the page (LINK_OP_READ_HELD).
 *
 * @param host   The link host state.
 * @param page   Page to read.
 * @param offset First register.
 * @param count  Registers, at most LINK_MAX_REGS (32).
 * @param reply  Out: the answer, data or a refusal.
 * @return False when an exchange got no answer or @p count exceeds
 *         LINK_MAX_REGS; true otherwise.
 */
static inline bool read_regs(link_host_t *host, uint8_t page, uint8_t offset,
                             uint8_t count, link_msg_t *reply)
{
    return link_read_split(host, &k_port, page, offset, count, reply);
}

/**
 * @brief Read the first @p count registers of @p page, as read_regs().
 *
 * @param host  The link host state.
 * @param page  Page to read.
 * @param count Registers, at most LINK_MAX_REGS (32).
 * @param reply Out: the answer, data or a refusal.
 * @return False when an exchange got no answer; true otherwise.
 */
static inline bool poll_page(link_host_t *host, uint8_t page, uint8_t count,
                             link_msg_t *reply)
{
    return read_regs(host, page, 0u, count, reply);
}

/**
 * @brief A write of any width goes out one frame per exchange, each
 *        acknowledged before the next is sent (link_write_acked()): the far
 *        end's controller buffers 2 frames and is polled, so frames sent back
 *        to back can find it full.  A write of up to 4 registers is one
 *        exchange.
 * @param host the link host state
 * @param page page to write
 * @param offset first register
 * @param count registers, at most LINK_MAX_REGS (32)
 * @param regs the values
 * @param reply takes the ACK or the first frame's NACK
 * @return true when every frame sent was answered; false when one ended
 *         unanswered
 */
static inline bool write_regs(link_host_t *host, uint8_t page, uint8_t offset,
                              uint8_t count, const uint16_t *regs,
                              link_msg_t *reply)
{
    return link_write_acked(host, &k_port, page, offset, count, regs, reply);
}

/**
 * @brief The ARM value the IOmcu was armed with, written again while it is
 *        armed.
 *
 * Control task only.
 */
extern uint16_t s_arm_value;

/**
 * @brief A control page write of ARM @p arm and s_throttle_hundredths, and
 *        whether the IOmcu acknowledged it, for the log's throttle
 *        (bench_throttle_written()).  Control task only.
 * @param acked true when the IOmcu acknowledged the write
 * @param arm   the ARM written
 */
void control_throttle_written(bool acked, uint16_t arm);

/**
 * @brief ARM and THROTTLE, the write every 50ms poll and every disarm makes.
 *
 * Two registers rather than the three the frame that arms carries.  This
 * write keeps a running bench running and stops a stopping one, and the
 * pole count is neither: while a run is on, an edit to it is a correction
 * paid on its own transaction by poles_service(), and a disarm has nothing
 * to convert.  Kept apart so a count the far end refuses -- or one that has
 * not changed -- never stands between the throttle and the wire.
 * @param armed whether the bench is armed
 * @param reply takes the answer
 * @return true when the IOmcu acknowledged; a NACK or no answer is false
 */
static inline bool control_write(bool armed, link_msg_t *reply)
{
    /* The value the far end was armed with, written again: a different
     * non-zero ARM is refused while it is armed (LINK_MINOR_ARM_ROLE). */
    const uint16_t regs[2] = { armed ? s_arm_value : 0u,
                               s_throttle_hundredths };
    const bool ok = write_regs(&s_host, LINK_PAGE_CONTROL, LINK_CT_ARM, 2u,
                               regs, reply)
                    && reply->op == LINK_OP_ACK;
    control_throttle_written(ok, regs[0]);
    return ok;
}

/**
 * @brief Write the frame that arms: ARM, THROTTLE and MOTOR_POLES in one
 *        frame.
 * @param reply takes the answer
 * @return true when the IOmcu acknowledged
 */
bool control_arm(link_msg_t *reply);

/**
 * @brief Pay the pole count's debt when one is owed.
 * @return true when the far end holds the current count
 */
bool poles_service(void);

/**
 * @brief Pay the throttle endpoints' debt when one is owed
 *        (endpoints_link.h).
 * @param far_disarmed whether the far end reads disarmed
 */
void endpoints_service(bool far_disarmed);

/**
 * @brief Whether the far end trusts the heartbeat, asked of its STATUS page.
 *
 * An arm waits for this before CLEAR is written.  The heartbeat is withheld
 * while a stop is latched, and after it resumes the far end's monitor needs
 * five edges, 100 to 125ms at a 5ms pass and longer on a slower one: a
 * fixed wait is right for one pass period and refused at the next.  One
 * register, one frame each way.
 *
 * @p answered is false when nobody answered.  That exchange has then waited
 * LINK_HOST_TIMEOUT_MS (1000ms), past the arm's whole bound, and it is the
 * link that is gone and not the line that is distrusted.  @p faults, where
 * not NULL, takes the fault bitmap the answer carried, and is left as it is
 * without one: the alert of an arm given up names its cause from it.
 * @param answered takes whether anybody answered
 * @param faults   takes the fault bitmap of a DATA answer; may be NULL
 * @return true when the answer clears the heartbeat bit
 */
static inline bool far_line_trusted(bool *answered, uint16_t *faults)
{
    link_msg_t st = { 0 };
    *answered = read_regs(&s_host, LINK_PAGE_STATUS, LINK_ST_FAULTS, 1u, &st);
    const bool data = *answered && st.op == LINK_OP_DATA;
    if (data && faults != NULL) {
        *faults = st.regs[0];
    }
    return data && safety_gate_line_trusted(st.regs[0]);
}

/**
 * @brief Finish at this end a stop the policy latched for the far end: bank,
 *        throttle, servo pin and alert, then `ERROR LINK` for the run
 *        (far_stop.h).
 */
void far_end_stop_here(void);

/**
 * @brief Finish at this end the IOmcu's refusal of the ARM write: the steps
 *        of far_end_stop_here(), then with SETUP > PANEL > Hardware stop
 *        ON a STATUS read, and the run's word from its answer: `STOP` for
 *        the heartbeat line open, else `ERROR LINK` (far_stop_event()).
 */
void far_end_refused_here(void);

/**
 * @brief Handle an arm whose write was refused or went unanswered.
 * @param quiet_before s_unanswered as the arm began
 * @param alert the alert for a refusal
 */
void arm_write_failed(uint32_t quiet_before, const char *alert);

/**
 * @brief What the panel knows about a link that stopped; the link report,
 *        every 5s while the link is down and every 60s while it is up, handed
 *        to the logger to print (console_reports_print()).
 * @param r takes the report
 */
void link_lost_report(busfault_report_t *r);

void link_report(void);

/**
 * @brief The seam between measured and modelled numbers.  When the IOmcu
 *        answers, its numbers are used, and the LINK_BN_SIMULATED flag
 *        travels with them.  When it does not, the panel models locally and
 *        sets the same flag. Nothing above this function knows the
 *        difference.
 * @param host the link host state
 * @param out takes the reading
 * @return true when the far end answered with data; false for no answer or a
 *         NACK
 */
static inline bool read_bench(link_host_t *host, bench_state_t *out)
{
    link_msg_t reply;
    if (!poll_page(host, LINK_PAGE_BENCH, LINK_BN_COUNT, &reply)) {
        return false;
    }
    if (reply.op == LINK_OP_NACK) {
        return false;
    }
    bench_state_from_regs(out, reply.regs, reply.offset, reply.count);
    return true;
}
