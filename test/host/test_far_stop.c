/**
 * @file test_far_stop.c
 * @brief A stop the IOmcu made (far_stop.h): a pressed hardware stop button
 *        ends the run with `STOP`, a lost heartbeat with `ERROR LINK`, and
 *        both take the same outputs-off steps in the same order.
 *
 * The rig carries the steps out as the panel's control task does
 * (firmware/panel/main/panel_link.c, far_end_refused_here()): each
 * outputs-off step is recorded, the STATUS step answers with the bitmap the
 * case gives, and the LOG step notes the word into a run's events
 * (log_event.h), whose end row is read back as its cell.
 *
 * Cases:
 * - a_pressed_hardware_stop_logs_stop
 * - a_lost_heartbeat_logs_error_link
 * - the_link_quiet_or_found_logs_error_link_and_reads_no_status
 * - both_at_once_the_link_error_wins
 * - a_status_read_unanswered_or_without_the_bit_logs_error_link
 * - an_earlier_stop_or_error_of_the_run_is_kept
 * - the_outputs_go_off_in_the_same_order_for_every_cause
 * - the_word_is_stop_only_for_the_open_line_on_every_bitmap
 * - no_steps_for_null
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>

#include "greatest.h"

#include "far_stop.h"
#include "link_pages_status.h"
#include "log_event.h"

/** @brief The outputs-off steps every far-end stop takes, in the order the
 *         panel takes them: the bank, the throttle, the servo, the alert. */
static const far_stop_step_t k_off[] = {
    FAR_STOP_STEP_DISARM, FAR_STOP_STEP_THROTTLE, FAR_STOP_STEP_LET_GO,
    FAR_STOP_STEP_ALERT,
};
#define OFF_STEPS (sizeof(k_off) / sizeof(k_off[0]))

/** @brief What one far-end stop did at the rig. */
typedef struct {
    far_stop_step_t off[FAR_STOP_STEPS_MAX]; /**< outputs-off steps taken */
    unsigned n_off;                          /**< their count             */
    unsigned status_reads;                   /**< STATUS steps taken      */
    unsigned logs;                           /**< LOG steps taken         */
    bool status_after_off;  /**< every STATUS step came after the off steps */
    bool log_last;          /**< the LOG step was the last one            */
    char cell[LOG_EVENT_MAX]; /**< the run's end cell                     */
} rig_t;

/**
 * @brief One far-end stop carried out as the control task carries it out,
 *        into a run started with @p before noted (LOG_EVT_NONE: nothing).
 * @param refused  The IOmcu refused the ARM write.
 * @param hw_stop  SETUP > PANEL > Hardware stop.
 * @param answered The STATUS read answers.
 * @param faults   Its bitmap.
 * @param before   A STOP or error noted earlier in the run, or none.
 * @param out      Receives what was done.
 */
static void rig_run(bool refused, bool hw_stop, bool answered,
                    uint16_t faults, log_event_t before, rig_t *out)
{
    memset(out, 0, sizeof(*out));
    out->status_after_off = true;
    log_event_run_t run;
    log_event_run_start(&run);
    if (before.kind != (uint8_t)LOG_EVT_NONE) {
        log_event_note(&run, (log_ev_kind_t)before.kind,
                       (log_site_t)before.site);
    }
    far_stop_step_t steps[FAR_STOP_STEPS_MAX];
    const uint8_t n = far_stop_steps(refused, refused && hw_stop, steps);
    bool read = false;
    for (uint8_t i = 0u; i < n; ++i) {
        switch (steps[i]) {
        case FAR_STOP_STEP_STATUS:
            ++out->status_reads;
            out->status_after_off = out->status_after_off
                                    && out->n_off == OFF_STEPS;
            read = answered;
            break;
        case FAR_STOP_STEP_LOG: {
            ++out->logs;
            out->log_last = (i + 1u == n);
            const log_event_t e = far_stop_event(refused, refused && hw_stop,
                                                 read, faults);
            log_event_note(&run, (log_ev_kind_t)e.kind, (log_site_t)e.site);
            break;
        }
        default:
            out->off[out->n_off++] = steps[i];
            break;
        }
    }
    const log_event_t end = log_event_run_end(&run, true, true);
    (void)log_event_format(&end, out->cell, sizeof(out->cell));
}

/** @brief No STOP or error before the far-end stop. */
static const log_event_t k_none = { (uint8_t)LOG_EVT_NONE,
                                    (uint8_t)LOG_SITE_NONE };

/**
 * @brief Whether @p r took exactly the outputs-off steps of k_off, in
 *        their order, then one LOG step last.
 * @param r The rig's record.
 * @return true when it did.
 */
static bool off_as_ever(const rig_t *r)
{
    return r->n_off == OFF_STEPS
           && memcmp(r->off, k_off, sizeof(k_off)) == 0
           && r->logs == 1u && r->log_last && r->status_after_off;
}

/* The button opens the heartbeat line under an armed bench: the IOmcu
 * refuses the next ARM write, and its STATUS carries bit 10 alone.  With
 * the setting ON the run ends with STOP, after the four outputs-off steps
 * and one STATUS read. */
TEST_CASE(a_pressed_hardware_stop_logs_stop)
{
    rig_t r;
    rig_run(true, true, true, (uint16_t)LINK_FAULT_HEARTBEAT, k_none, &r);
    CHECK_STR_EQ(r.cell, "STOP");
    CHECK(off_as_ever(&r));
    CHECK_EQ(r.status_reads, 1);
    /* Other fault bits beside the heartbeat's leave the word a STOP: an
     * over-current found at the same moment is the IOmcu's own report. */
    rig_run(true, true, true,
            (uint16_t)(LINK_FAULT_HEARTBEAT | LINK_FAULT_OVERCURRENT
                       | LINK_FAULT_STORE_OFF),
            k_none, &r);
    CHECK_STR_EQ(r.cell, "STOP");
}

/* The same refusal with the setting OFF is a lost heartbeat, FAULT 10 on
 * the band: ERROR LINK, the same four steps, and no STATUS read. */
TEST_CASE(a_lost_heartbeat_logs_error_link)
{
    rig_t r;
    rig_run(true, false, true, (uint16_t)LINK_FAULT_HEARTBEAT, k_none, &r);
    CHECK_STR_EQ(r.cell, "ERROR LINK");
    CHECK(off_as_ever(&r));
    CHECK_EQ(r.status_reads, 0);
}

/* The link quiet and an IOmcu appearing under an armed bank are link
 * errors whatever the setting; neither reads STATUS. */
TEST_CASE(the_link_quiet_or_found_logs_error_link_and_reads_no_status)
{
    rig_t r;
    for (int hw = 0; hw < 2; ++hw) {
        rig_run(false, hw != 0, true, (uint16_t)LINK_FAULT_HEARTBEAT, k_none,
                &r);
        CHECK_STR_EQ(r.cell, "ERROR LINK");
        CHECK(off_as_ever(&r));
        CHECK_EQ(r.status_reads, 0);
    }
}

/* Button and lost link at once: STATUS carries bit 10 and bit 01.  A
 * button does not silence the link, so the error wins: ERROR LINK, the
 * same steps. */
TEST_CASE(both_at_once_the_link_error_wins)
{
    rig_t r;
    rig_run(true, true, true,
            (uint16_t)(LINK_FAULT_HEARTBEAT | LINK_FAULT_LINK_SILENT), k_none,
            &r);
    CHECK_STR_EQ(r.cell, "ERROR LINK");
    CHECK(off_as_ever(&r));
    CHECK_EQ(r.status_reads, 1);
}

/* No answer to the STATUS read, or an answer without bit 10 (a press
 * released 80ms or more before the read, the IOmcu's restart latch): the
 * panel cannot name the button, ERROR LINK. */
TEST_CASE(a_status_read_unanswered_or_without_the_bit_logs_error_link)
{
    rig_t r;
    rig_run(true, true, false, (uint16_t)LINK_FAULT_HEARTBEAT, k_none, &r);
    CHECK_STR_EQ(r.cell, "ERROR LINK");
    CHECK(off_as_ever(&r));
    rig_run(true, true, true, 0u, k_none, &r);
    CHECK_STR_EQ(r.cell, "ERROR LINK");
    rig_run(true, true, true, (uint16_t)LINK_FAULT_WATCHDOG, k_none, &r);
    CHECK_STR_EQ(r.cell, "ERROR LINK");
}

/* The run keeps its first STOP or error (log_event_note()): the panel's
 * STOP before a refusal stays STOP with the setting OFF, an error before
 * the button stays that error with it ON. */
TEST_CASE(an_earlier_stop_or_error_of_the_run_is_kept)
{
    const log_event_t stop  = { (uint8_t)LOG_EVT_STOP, (uint8_t)LOG_SITE_NONE };
    const log_event_t limit = { (uint8_t)LOG_EVT_ERROR,
                                (uint8_t)LOG_SITE_LIMIT };
    rig_t r;
    rig_run(true, false, true, (uint16_t)LINK_FAULT_HEARTBEAT, stop, &r);
    CHECK_STR_EQ(r.cell, "STOP");
    CHECK(off_as_ever(&r));
    rig_run(true, true, true, (uint16_t)LINK_FAULT_HEARTBEAT, limit, &r);
    CHECK_STR_EQ(r.cell, "ERROR LIMIT");
    CHECK(off_as_ever(&r));
}

/* Every cause, setting, answer and bitmap: the outputs-off steps are the
 * same four in the same order, before any STATUS read, and the word is
 * noted last.  The word cannot reach the steps: far_stop_steps() takes no
 * bitmap. */
TEST_CASE(the_outputs_go_off_in_the_same_order_for_every_cause)
{
    const uint16_t maps[] = {
        0u, (uint16_t)LINK_FAULT_HEARTBEAT, (uint16_t)LINK_FAULT_LINK_SILENT,
        (uint16_t)(LINK_FAULT_HEARTBEAT | LINK_FAULT_LINK_SILENT), 0x01FFu,
    };
    for (int refused = 0; refused < 2; ++refused) {
        for (int hw = 0; hw < 2; ++hw) {
            for (int ans = 0; ans < 2; ++ans) {
                for (size_t m = 0; m < sizeof(maps) / sizeof(maps[0]); ++m) {
                    rig_t r;
                    rig_run(refused != 0, hw != 0, ans != 0, maps[m], k_none,
                            &r);
                    CHECK(off_as_ever(&r));
                    CHECK_EQ(r.status_reads,
                             (refused != 0 && hw != 0) ? 1u : 0u);
                }
            }
        }
    }
    far_stop_step_t a[FAR_STOP_STEPS_MAX];
    far_stop_step_t b[FAR_STOP_STEPS_MAX];
    CHECK_EQ(far_stop_steps(true, true, a), 6);
    CHECK_EQ(far_stop_steps(true, false, b), 5);
    CHECK(memcmp(a, b, OFF_STEPS * sizeof(a[0])) == 0);
    CHECK_EQ(a[4], FAR_STOP_STEP_STATUS);
    CHECK_EQ(a[5], FAR_STOP_STEP_LOG);
    CHECK_EQ(b[4], FAR_STOP_STEP_LOG);
    CHECK_EQ(far_stop_steps(false, true, a), 5);
    CHECK(memcmp(a, b, 5u * sizeof(a[0])) == 0);
}

/* All 512 bitmaps of the 9 defined bits, each setting, answer and cause:
 * STOP exactly for a refusal with the setting ON, an answer, bit 10 set
 * and bit 01 clear; ERROR LINK otherwise. */
TEST_CASE(the_word_is_stop_only_for_the_open_line_on_every_bitmap)
{
    for (unsigned f = 0u; f < 0x200u; ++f) {
        for (unsigned k = 0u; k < 8u; ++k) {
            const bool refused = (k & 1u) != 0u;
            const bool hw      = (k & 2u) != 0u;
            const bool read    = (k & 4u) != 0u;
            const log_event_t e = far_stop_event(refused, hw, read,
                                                 (uint16_t)f);
            const bool stop = refused && hw && read
                              && (f & LINK_FAULT_HEARTBEAT) != 0u
                              && (f & LINK_FAULT_LINK_SILENT) == 0u;
            if (stop) {
                CHECK_EQ(e.kind, LOG_EVT_STOP);
                CHECK_EQ(e.site, LOG_SITE_NONE);
            } else {
                CHECK_EQ(e.kind, LOG_EVT_ERROR);
                CHECK_EQ(e.site, LOG_SITE_LINK);
            }
        }
    }
}

/* A NULL array takes no steps. */
TEST_CASE(no_steps_for_null)
{
    CHECK_EQ(far_stop_steps(true, true, NULL), 0);
}

int main(void)
{
    RUN(a_pressed_hardware_stop_logs_stop);
    RUN(a_lost_heartbeat_logs_error_link);
    RUN(the_link_quiet_or_found_logs_error_link_and_reads_no_status);
    RUN(both_at_once_the_link_error_wins);
    RUN(a_status_read_unanswered_or_without_the_bit_logs_error_link);
    RUN(an_earlier_stop_or_error_of_the_run_is_kept);
    RUN(the_outputs_go_off_in_the_same_order_for_every_cause);
    RUN(the_word_is_stop_only_for_the_open_line_on_every_bitmap);
    RUN(no_steps_for_null);
    return test_summary("far_stop");
}
