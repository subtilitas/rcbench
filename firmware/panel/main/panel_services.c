/**
 * @file
 * @brief The link modules' services, one page of the IOmcu each: the current
 *        monitors (SENSE and SERVO_SENSE), the phase tap (TONE) and the
 *        programming ports (PROG); and what the programmers' modules (KST in
 *        panel_kst.c, HITEC in panel_hitec.c, ESC wire and YGE) share.  Each
 *        runs from the poll (panel_poll.c), on the control task.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "arming.h"
#include "bench_state.h"
#include "fw_c6.h"
#include "hitec_rx_link.h"
#include "link_host.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_bench.h"
#include "link_pages_hitec.h"
#include "link_pages_prog.h"
#include "link_pages_sense.h"
#include "outputs.h"
#include "panel.h"
#include "panel_ble_sec.h"
#include "panel_c6.h"
#include "panel_control_settings.h"
#include "panel_devupd.h"
#include "panel_esc.h"
#include "panel_hitec.h"
#include "panel_kst.h"
#include "panel_link.h"
#include "panel_outputs.h"
#include "panel_ports.h"
#include "panel_rio_prog.h"
#include "panel_samples.h"
#include "panel_sense.h"
#include "panel_services.h"
#include "panel_settings.h"
#include "panel_update.h"
#include "panel_yge.h"
#include "prog5v_box.h"
#include "prog_hold.h"
#include "prog_link.h"
#include "sense_link.h"
#include "sense_map_link.h"
#include "sense_page.h"
#include "sensors_rows.h"
#include "servo_link.h"
#include "servo_screen.h"
#include "servo_source.h"
#include "servo_test_io.h"
#include "storage.h"
#include "tone_link.h"
#include "ui_text.h"
#include "upd_c6.h"

/* The current monitors' pages, SENSE and SERVO_SENSE (4.7); see
 * sense_link_service().  Control task only. */
sense_link_t   s_sense_link;
/* Which meter measures the servo rail, decided once per poll.  Control
 * task only. */
servo_source_t s_servo_source;
/* The phase tap's page, TONE (4.8); see tone_link_service().  Control task
 * only. */
tone_link_t    s_tone_link;
/*
 * The programming ports' page, PROG (4.13); see prog_link_service().
 * Control task only.  What the SERVO screen wants of it crosses as two
 * levels the render loop stores every frame, and the pin of port 0 goes
 * back as one for the OUTPUTS screen's picker.
 */
prog_link_t        s_prog_link;
atomic_uint        s_prog_want_target;
atomic_bool        s_prog_want_pwm;
atomic_uint        s_prog_pin = PROG_LINK_NO_PIN;
atomic_uint        s_prog_ports = PROG_PORTS_NONE;
_Static_assert(LINK_PG_PORTS_MAX <= 4u,
               "s_prog_ports packs the count and three more pins in 32 bits");
atomic_uint        s_drive =
    ((unsigned)PROG_LINK_TARGET_NO_LINK << 8) | PROG_LINK_NO_PIN;
_Static_assert(PROG_LINK_NO_PIN == SERVO_SCREEN_NO_PIN
               && PROG_LINK_TARGET_UNKNOWN == SERVO_SCREEN_TARGET_UNKNOWN
               && PROG_LINK_TARGET_NO_LINK == SERVO_SCREEN_TARGET_NO_LINK,
               "the drive crosses to the SERVO screen unchanged");
/**
 * @brief Whether a KST, HITEC, YGE or ESC wire session has a pin or an
 *        operation under way: the bench takes no arm then (kst_prog.h,
 *        hitec_prog.h), and on a board whose ports run from the PD mini
 *        the supply's set points are the port's.
 *
 * Control task only.  Read once a pass by kst_port_look(), before the arms
 * of the pass are served: no command of a programmer is taken between the
 * two.  A HITEC port another writer holds counts: the bench console's, or
 * one held over a panel restart, until RELEASE PORT closes it.  The error
 * rule counts a port's hold on the PD mini while this and the SUPPLY
 * page's LINK_SP_PORT both say so (supply_link_port_holds()).
 */
bool s_prog_taken;

atomic_uint s_prog_band = PROG5V_HELD_NONE;

/** @brief A session's start claimed before its port reads taken
 *         (fw_c6.h); control task only. */
static fw_c6_prog_t s_c6_prog;

bool panel_upd_refusal(fw_c6_ask_t ask, char *line)
{
    const fw_upd_t running = fw_upd_running(panel_c6_busy(), panel_cu_busy(),
                                            panel_devupd_running());
    return fw_upd_refuses(running, ask)
           && upd_refusal_line(line, ALERT_MAX, running, ask);
}

bool panel_upd_refuses(fw_c6_ask_t ask)
{
    char line[ALERT_MAX];
    if (!panel_upd_refusal(ask, line)) {
        return false;
    }
    control_alert(line);
    return true;
}

bool prog_start_refused_upd(void)
{
    /* The claim published before the update's flag is read: the render
     * side publishes its flag before it reads this one, so the two never
     * both start (fw_c6_prog_t). */
    fw_c6_prog_claim(&s_c6_prog, now_ms());
    atomic_store(&s_prog_open, true);
    if (panel_ble_sec_writing()) {
        /* The IOmcu switches the port's supply on by itself, and a
         * pairing's keys go to the panel's flash (flash_gate.h).  The claim
         * above is read by panel_ble_sec_quiet(): never both. */
        control_alert(TR(ALERT_PROG_PAIRING));
    } else if (!panel_upd_refuses(FW_C6_ASK_SESSION)) {
        return false;
    }
    /* The C6 radio's update ends in a restart of the panel, the IOmcu's in
     * the IOmcu's, and a device's holds that device's link.  s_prog_open
     * follows at the next kst_port_look(). */
    fw_c6_prog_release(&s_c6_prog);
    return true;
}

__attribute__((noinline)) void panel_prog_holds(prog_hold_t held[PROG_HOLD_COUNT])
{
/// @cond X_MACRO
#define PROG_HELD(name, NAME, panel, kind, wait) \
    held[PROG_HOLD_##NAME] = (prog_hold_t){ name##_taken(), \
                                            name##_taken_port() };
    PROG_FAMILIES(PROG_HELD)
#undef PROG_HELD
/// @endcond
    held[PROG_HOLD_NODE] = (prog_hold_t){ panel_rio_prog_held(), -1 };
}

bool panel_esc_taken(void)
{
    prog_hold_t held[PROG_HOLD_COUNT];

    panel_prog_holds(held);
    return prog_hold_esc(held);
}

__attribute__((noinline)) void kst_port_look(void)
{
    /* The arm's refusal and the band read the same table. */
    prog_hold_t held[PROG_HOLD_COUNT];
    panel_prog_holds(held);
    s_prog_taken = prog_hold_bench(held);
    /* With a start claimed and not yet read back as a held port; a
     * session on a servo node port holds the exclusion as a local one. */
    atomic_store(&s_prog_open,
                 fw_c6_prog_open(&s_c6_prog,
                                 s_prog_taken || held[PROG_HOLD_NODE].held,
                                 now_ms()));
    atomic_store(&s_prog_band, (unsigned)prog_hold_band(held));
}

uint32_t prog_faults(void)
{
/// @cond X_MACRO
#define PROG_FAULTS(name, NAME, panel, kind, wait) + name##_faults()
    return panel_rio_prog_errors() PROG_FAMILIES(PROG_FAULTS);
#undef PROG_FAULTS
/// @endcond
}

/**
 * @brief The PROG page is not written and the tester commands no port while
 *        the programmer has one (prog_link.h): by the link module as it
 *        stands now, after the commands of the pass.
 */
__attribute__((noinline)) void prog_hold_look(void)
{
    /* The first of the list that has one is the one named. */
/// @cond X_MACRO
#define PROG_WAITS(name, NAME, panel, kind, wait) name##_taken() ? wait :
    prog_link_hold_by(&s_prog_link,
                      PROG_FAMILIES(PROG_WAITS) PROG_LINK_WAIT_NONE);
#undef PROG_WAITS
/// @endcond
}

/** @brief The part names as the alerts print them. */
static const char *const k_sense_part[2] = { "INA228", "INA3221" };

/**
 * @brief The sensor alert posted and not yet seen taken: its number in the
 *        alert slot (0 none) and its event.  Control task only.
 */
static uint32_t s_sense_alert_gen;
static uint32_t s_sense_alert_ev;  /**< The event of that alert. */
/**
 * @brief The last alert posted about the set-up asked or an encoder not
 *        answering (SENSE_LINK_EV_ENDS), kept until its cause is over: its
 *        number (0 none) and its event.
 */
static uint32_t s_sense_setup_gen;
static uint32_t s_sense_setup_ev;  /**< The event of that alert. */

/**
 * @brief An alert about a set-up that is over is taken back: one the band
 *        shows goes from it, one waiting for a frame is dropped and not put
 *        back.  A refused value stepped back on SETUP is over once the IOmcu
 *        takes the frame; unset pins and one address are over with the edit;
 *        an encoder not answering is over with the read that finds it online.
 * @param setup_gen the alert's number, set to 0
 * @param alert_gen the number of the alert that waits for a frame; set to 0
 *        when it is the same one
 */
static void alert_drop(uint32_t *setup_gen, uint32_t *alert_gen)
{
    control_alert_withdraw(*setup_gen);
    if (*alert_gen == *setup_gen) {
        *alert_gen = 0u;
    }
    *setup_gen = 0u;
}

/*
 * What the SENSE and SERVO_SENSE pages said that the operator is told.
 * The band shows one line and the snapshot holds one pending alert, so
 * this takes one event at a time, the most pressing first, and the next no
 * sooner than SENSE_LINK_EVENT_GAP_MS later (sense_link_event()): two parts
 * that both stop answering are both said, one after the other.
 *
 * An event is taken only into a free slot, and followed until a frame has
 * taken it.  Any other alert replaces it -- a NACKed control write's
 * "IOmcu disarmed" in the same pass, say -- and one replaced before
 * a frame took it goes back to the queue (sense_link_event_back()): its
 * read will not raise it again.  With Range warnings OFF the INA228's and
 * the INA3221's range-limit events are not raised.
 */
void sense_link_alerts(void)
{
    /* SETUP > SENSORS > Range warnings: OFF has the link raise no
     * range-limit event and drop the queued ones, so none is said later. */
    sense_link_set_clip_alerts(&s_sense_link,
                               control_settings()->sense_clip);
    if (s_sense_setup_gen != 0u
        && !sense_link_event_stands(&s_sense_link, s_sense_setup_ev)) {
        alert_drop(&s_sense_setup_gen, &s_sense_alert_gen);
    }
    snap_lock();
    const bool     slot_free = !s_snap.alert.pending;
    const uint32_t posted    = s_snap.alert.posted;
    const uint32_t taken     = s_snap.alert.taken;
    snap_unlock();
    if (s_sense_alert_gen != 0u) {
        if ((int32_t)(taken - s_sense_alert_gen) >= 0) {
            s_sense_alert_gen = 0u;                  /* shown */
        } else if (posted != s_sense_alert_gen) {
            sense_link_event_back(&s_sense_link, s_sense_alert_ev);
            s_sense_alert_gen = 0u;                  /* replaced unseen */
        } else {
            return;                                  /* not taken yet */
        }
    }
    if (!slot_free) {
        return;
    }
    const uint32_t ev = sense_link_event(&s_sense_link, now_ms());
    if (ev == 0u) {
        return;
    }
    s_sense_alert_ev = ev;
    char line[ALERT_MAX];
    if ((ev & SENSE_LINK_EV_STORE_OFF) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_STORE_OFF));
    }
    if ((ev & SENSE_LINK_EV_WATCHDOG) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_IOMCU_WATCHDOG));
    }
    if ((ev & SENSE_LINK_EV_I3221_CLIPPED) != 0u) {
        /* The full scale in hundredths of an ampere, rounded: 1638mA on
         * the DAOKAI's 0.1Ohm reads 1.64A.  With a map the clipped
         * channel's own shunt. */
        const unsigned ch = sense_link_clipped_channel(&s_sense_link);
        uint16_t dmohm = sense_map_link_mirror_dmohm(&s_sense_map, ch);
        if (dmohm == 0u) {
            dmohm = sense_link_i3221_dmohm(&s_sense_link);
        }
        const uint32_t ca = (sense_i3221_full_scale_ma(dmohm) + 5u) / 10u;
        unsigned addr = sense_link_i3221_addr(&s_sense_link);
        if (addr == 0u) {
            addr = LINK_SN_I3221_ADDR_MIN;
        }
        snprintf(line, sizeof(line), TR(ALERT_SENSE_I3221_CLIPPED), addr, ch,
                 (unsigned)(ca / 100u), (unsigned)(ca % 100u));
        s_sense_alert_gen = control_alert_numbered(line);
    }
    if ((ev & SENSE_LINK_EV_I228_CLIPPED) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_SENSE_I228_CLIPPED));
    }
    static const uint32_t k_silent[2] = { SENSE_LINK_EV_I228_SILENT,
                                          SENSE_LINK_EV_I3221_SILENT };
    static const uint32_t k_wrong[2]  = { SENSE_LINK_EV_I228_WRONG,
                                          SENSE_LINK_EV_I3221_WRONG };
    for (unsigned p = 0u; p < 2u; ++p) {
        const sense_link_part_t part = (sense_link_part_t)p;
        const unsigned addr = sense_link_addr(&s_sense_link, part);
        if ((ev & k_silent[p]) != 0u) {
            /* With what did answer, where something did: a solder bridge
             * set otherwise, as often as not. */
            const unsigned found = sense_link_event_found(&s_sense_link, part);
            if (found != 0u) {
                snprintf(line, sizeof(line), TR(ALERT_SENSE_SILENT_FOUND),
                         k_sense_part[p], addr, found);
            } else {
                snprintf(line, sizeof(line), TR(ALERT_SENSE_SILENT),
                         k_sense_part[p], addr);
            }
            s_sense_alert_gen = control_alert_numbered(line);
        }
        if ((ev & k_wrong[p]) != 0u) {
            snprintf(line, sizeof(line), TR(ALERT_SENSE_WRONG), addr,
                     (unsigned)sense_link_event_id(&s_sense_link, part),
                     k_sense_part[p]);
            s_sense_alert_gen = control_alert_numbered(line);
        }
    }
    if ((ev & SENSE_LINK_EV_STUCK) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_SENSE_STUCK));
    }
    if ((ev & SENSE_LINK_EV_I3221_REFUSED) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_SENSE_I3221_SETUP));
    }
    if ((ev & SENSE_LINK_EV_I228_REFUSED) != 0u) {
        s_sense_alert_gen = control_alert_numbered(
            sensors_rows_i228_alert(line, sizeof(line),
                                    s_sense_link.want[LINK_SN_I228_SHUNT_UOHM],
                                    s_sense_link.want[LINK_SN_I228_MAX_DA]));
    }
    if ((ev & SENSE_LINK_EV_KEPT) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_SENSE_KEPT));
    }
    if ((ev & SENSE_LINK_EV_BUS_REFUSED) != 0u) {
        snprintf(line, sizeof(line), TR(ALERT_SENSE_PINS),
                 sense_link_sda(&s_sense_link), sense_link_scl(&s_sense_link));
        s_sense_alert_gen = control_alert_numbered(line);
    }
    if ((ev & SENSE_LINK_EV_SAME_ADDR) != 0u) {
        snprintf(line, sizeof(line), TR(ALERT_SENSE_SAME_ADDR),
                 (unsigned)s_sense_link.want[LINK_SN_I228_ADDR]);
        s_sense_alert_gen = control_alert_numbered(line);
    }
    if ((ev & SENSE_LINK_EV_PINS_UNSET) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_SENSE_PINS_UNSET));
    }
    if ((ev & SENSE_LINK_EV_NO_PAGE) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_NO_SENSE_PAGE));
    }
    if ((ev & SENSE_LINK_EV_ENC_OLD) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_ENC_OLD));
    }
    if ((ev & SENSE_LINK_EV_ENC_SILENT) != 0u) {
        s_sense_alert_gen = control_alert_numbered(TR(ALERT_ENC_SILENT));
    }
    if ((ev & SENSE_LINK_EV_ENC_MAGNET) != 0u) {
        /* The most pressing of what the last read said: no magnet, then
         * too weak, then too strong. */
        const uint16_t m = sense_link_enc_magnet(&s_sense_link);
        s_sense_alert_gen = control_alert_numbered(
            ((m & LINK_SN_ENC_MD) == 0u) ? TR(ALERT_ENC_NO_MAGNET)
            : ((m & LINK_SN_ENC_ML) != 0u) ? TR(ALERT_ENC_WEAK)
                                           : TR(ALERT_ENC_STRONG));
    }
    if ((ev & SENSE_LINK_EV_ENDS) != 0u) {
        /* An earlier one the band may still show goes with this one. */
        control_alert_withdraw(s_sense_setup_gen);
        s_sense_setup_gen = s_sense_alert_gen;
        s_sense_setup_ev  = ev;
    }
}

/**
 * @brief The output encoder's readings to the SERVO screen: one per SENSE
 *        read that moved the sample count, so a run sees each angle once, and
 *        one "none" when the angle stops being readable, and another when its
 *        reason changes between "no magnet" and any other.  sense_link_enc()
 *        hands out an angle only while the sensor detects its magnet.
 *        Control task only.
 */
static void enc_queue(void)
{
    static bool     given;
    static bool     was_valid;
    static bool     was_no_magnet;
    static uint16_t last_samples;
    static uint32_t last_taken;
    sense_link_enc_t e;
    servo_test_enc_t q;
    memset(&q, 0, sizeof(q));
    if (sense_link_enc(&s_sense_link, now_ms(), &e)) {
        /* The same read is not sent twice: the page is read every 40ms
         * and the count moves 20 times in that. */
        if (given && was_valid && e.taken_ms == last_taken
            && e.samples == last_samples) {
            return;
        }
        q.valid    = true;
        q.raw      = e.raw;
        q.still_ms = e.still_ms;
        q.taken_ms = e.taken_ms;
        q.weak     = e.weak;
        q.strong   = e.strong;
        given        = true;
        was_valid    = true;
        last_taken   = e.taken_ms;
        last_samples = e.samples;
    } else {
        q.no_magnet = sense_link_enc_no_magnet(&s_sense_link, now_ms());
        if (given && !was_valid && q.no_magnet == was_no_magnet) {
            return;
        }
        /* When it was found so: a run times the part's silence from here
         * (servo_gap.h). */
        q.taken_ms    = now_ms();
        given         = true;
        was_valid     = false;
        was_no_magnet = q.no_magnet;
    }
    if (xQueueSend(s_enc_q, &q, 0) != pdTRUE) {
        /* The screen has not drained 8 readings (320ms): what is queued
         * may hold the only "none" marker, and dropping one entry would
         * keep the readings after it.  All of it goes, and the reading
         * that follows says readings were lost. */
        servo_test_enc_t stale;
        while (xQueueReceive(s_enc_q, &stale, 0) == pdTRUE) { }
        q.gap = true;
        (void)xQueueSend(s_enc_q, &q, 0);
    }
}

/**
 * @brief The servo meter's alert posted and not yet seen taken: its number in
 *        the alert slot (0 none) and its event.  Control task only.
 */
static uint32_t s_source_alert_gen;
static uint32_t s_source_alert_ev;  /**< The event of that alert. */

/**
 * @brief What the choice of the servo rail's meter says to the operator, one
 *        event at a time into a free alert slot and followed until a frame
 *        has taken it, as sense_link_alerts() does for the current monitors.
 */
static void servo_source_alerts(void)
{
    snap_lock();
    const bool     slot_free = !s_snap.alert.pending;
    const uint32_t posted    = s_snap.alert.posted;
    const uint32_t taken     = s_snap.alert.taken;
    snap_unlock();
    if (s_source_alert_gen != 0u) {
        if ((int32_t)(taken - s_source_alert_gen) >= 0) {
            s_source_alert_gen = 0u;                 /* shown */
        } else if (posted != s_source_alert_gen) {
            servo_source_event_back(&s_servo_source, s_source_alert_ev);
            s_source_alert_gen = 0u;                 /* replaced unseen */
        } else {
            return;                                  /* not taken yet */
        }
    }
    if (!slot_free) {
        return;
    }
    const uint32_t ev = servo_source_event(&s_servo_source, now_ms());
    if (ev == 0u) {
        return;
    }
    s_source_alert_ev = ev;
    if ((ev & SERVO_SOURCE_EV_OLD) != 0u) {
        s_source_alert_gen = control_alert_numbered(TR(ALERT_SERVO_METER_OLD));
    } else {
        s_source_alert_gen = control_alert_numbered(TR(ALERT_I3221_RESET));
    }
}

/*
 * The current monitors' pages: the set-up SETUP names written when it
 * differs from what SENSE holds, the identity read again after a write is
 * taken, and SENSE's, SERVO_SENSE's and SERVO_WIN's readings read at their
 * rates (sense_link.h).  Then the servo rail's meter is chosen from what
 * was read (servo_source.h).  From poll_bench(), after the control write,
 * so @p idle -- the bank disarmed here and ARM written 0 there -- is this
 * pass's.  An IOmcu older than 4.7 is sent nothing, and one older
 * than 4.11 nothing on SERVO_WIN.
 *
 * With the INA228 as BENCH's source, @p bench gets the ESC's own figures
 * from the last SENSE read, the INA228's clipped flag, and its totals in
 * SENSE's finer steps while that read is younger than two polls.
 */
/* The SENSORS rows the IOmcu does not hold, for SETUP's marks:
 * sense_link_unheld() and tone_link_unheld() as of the last poll, and 0
 * with the link down.  Control task writes, app_main reads. */
atomic_uint s_sense_unheld;
atomic_uint s_tone_unheld;

hitec_rx_link_t s_hitec_rx_link;
/** @brief The mode SET_HITEC_RX asks, link_hitec_rx_t. */
atomic_uint     s_hitec_rx_want;

/*
 * Hitec D receive to the HITEC page's register 23 (hitec_rx_link.h): one
 * write a poll while it is owed, armed or not, since the IOmcu takes it at
 * its next OPEN and nothing that runs changes.  From poll_bench(); an
 * IOmcu older than 4.24 is sent nothing.
 */
void hitec_rx_service(void)
{
    uint16_t v = 0u;

    hitec_rx_link_want(&s_hitec_rx_link,
                       (uint8_t)atomic_load(&s_hitec_rx_want));
    if (hitec_rx_link_next(&s_hitec_rx_link, now_ms(), &v)) {
        link_msg_t reply = { 0 };
        const bool answered = write_regs(&s_host, LINK_PAGE_HITEC,
                                         LINK_HT_W_RX_MODE, 1, &v, &reply);
        int result = HITEC_RX_LINK_NO_ANSWER;
        if (answered) {
            result = (reply.op == LINK_OP_NACK) ? (int)reply.regs[0]
                                                : HITEC_RX_LINK_ACK;
        }
        hitec_rx_link_done(&s_hitec_rx_link, result, now_ms());
    }
}

void sense_link_service(bool idle, bench_state_t *bench)
{
    const sense_setup_t w = sense_wanted();
    sense_link_want(&s_sense_link, &w, now_ms());
    for (int k = 0; k < 6; ++k) {
        sense_link_op_t op;
        if (!sense_link_next(&s_sense_link, now_ms(), idle, &op)) {
            break;
        }
        link_msg_t reply = { 0 };
        const bool answered =
            op.write ? write_regs(&s_host, op.page, op.off, op.n, op.regs,
                                  &reply)
                     : read_regs(&s_host, op.page, op.off, op.n, &reply);
        int result = SENSE_LINK_NO_ANSWER;
        if (answered) {
            result = (reply.op == LINK_OP_NACK) ? (int)reply.regs[0]
                                                : SENSE_LINK_ACK;
        }
        sense_link_done(&s_sense_link, result,
                        (answered && reply.op == LINK_OP_DATA) ? reply.regs
                                                               : NULL,
                        now_ms());
        if (result == SENSE_LINK_NO_ANSWER) {
            break;
        }
    }
    uint16_t caps = 0u;
    if (sense_link_take_caps(&s_sense_link, &caps)) {
        atomic_store(&s_capabilities, (unsigned)caps);
    }
    sense_link_alerts();
    atomic_store(&s_enc_held, sense_link_enc_on(&s_sense_link));
    atomic_store(&s_sense_unheld,
                 (unsigned)sense_link_unheld(&s_sense_link));
    enc_queue();
    sense_link_meter_t meter;
    sense_link_meter(&s_sense_link, &meter);
    (void)servo_source_step(&s_servo_source, now_ms(), true, far_minor(),
                            &meter);
    servo_source_alerts();

    const bool sensed = (bench->flags & (uint16_t)LINK_BN_SENSED) != 0u;
    bool v_ok = false;
    bool i_ok = false;
    float volts = 0.0f;
    float amps = 0.0f;
    if (sensed) {
        (void)sense_link_esc(&s_sense_link, now_ms(), &v_ok, &volts, &i_ok,
                             &amps);
    }
    bench_state_set_esc(bench, v_ok, volts, i_ok, amps,
                        sensed && (sense_link_flags(&s_sense_link)
                                   & LINK_SN_I228_CLIPPED) != 0u);
    /* The totals from the last SENSE read while it is younger than two
     * polls: one read that went unanswered keeps the finer figure rather
     * than stepping back to BENCH's rounding for a sample. */
    int32_t charge = 0;
    uint32_t energy = 0u;
    if (sensed
        && sense_link_totals(&s_sense_link, now_ms(), &charge, &energy)) {
        bench_state_fine_totals(bench, charge, energy);
    }
}

/**
 * @brief The tone alert posted and not yet seen taken: its number in the
 *        alert slot (0 none) and its event.  Control task only.
 */
static uint32_t s_tone_alert_gen;
static uint16_t s_tone_alert_ev;  /**< The event of that alert. */
/**
 * @brief The last alert posted about the set-up asked (TONE_LINK_EV_SETUP),
 *        kept until its cause is over, as s_sense_setup_gen is.
 */
static uint32_t s_tone_setup_gen;
static uint16_t s_tone_setup_ev;  /**< The event of that alert. */

/*
 * What the TONE page said that the operator is told, one event at a time
 * into a free alert slot and followed until a frame has taken it, as
 * sense_link_alerts() does for the current monitors.
 */
void tone_link_alerts(void)
{
    if (s_tone_setup_gen != 0u
        && !tone_link_event_stands(&s_tone_link, s_tone_setup_ev)) {
        alert_drop(&s_tone_setup_gen, &s_tone_alert_gen);
    }
    snap_lock();
    const bool     slot_free = !s_snap.alert.pending;
    const uint32_t posted    = s_snap.alert.posted;
    const uint32_t taken     = s_snap.alert.taken;
    snap_unlock();
    if (s_tone_alert_gen != 0u) {
        if ((int32_t)(taken - s_tone_alert_gen) >= 0) {
            s_tone_alert_gen = 0u;                   /* shown */
        } else if (posted != s_tone_alert_gen) {
            tone_link_event_back(&s_tone_link, s_tone_alert_ev);
            s_tone_alert_gen = 0u;                   /* replaced unseen */
        } else {
            return;                                  /* not taken yet */
        }
    }
    if (!slot_free) {
        return;
    }
    const uint16_t ev = tone_link_event(&s_tone_link, now_ms());
    if (ev == 0u) {
        return;
    }
    s_tone_alert_ev = ev;
    char line[ALERT_MAX];
    if ((ev & TONE_LINK_EV_NO_PAGE) != 0u) {
        s_tone_alert_gen = control_alert_numbered(TR(ALERT_NO_TONE_PAGE));
    } else if ((ev & TONE_LINK_EV_PIN_REFUSED) != 0u) {
        snprintf(line, sizeof(line), TR(ALERT_TONE_PIN),
                 tone_link_pin(&s_tone_link), tone_link_f_min(&s_tone_link),
                 tone_link_f_max(&s_tone_link));
        s_tone_alert_gen = control_alert_numbered(line);
    } else if ((ev & TONE_LINK_EV_SETUP_REFUSED) != 0u) {
        s_tone_alert_gen = control_alert_numbered(TR(ALERT_TONE_SETUP));
    } else if ((ev & TONE_LINK_EV_PIN_BUSY) != 0u) {
        snprintf(line, sizeof(line), TR(ALERT_TONE_BUSY),
                 tone_link_pin(&s_tone_link));
        s_tone_alert_gen = control_alert_numbered(line);
    } else if ((ev & TONE_LINK_EV_OVERRUN) != 0u) {
        s_tone_alert_gen = control_alert_numbered(TR(ALERT_TONE_OVERRUN));
    }
    if ((ev & TONE_LINK_EV_SETUP) != 0u) {
        /* An earlier one the band may still show goes with this one. */
        control_alert_withdraw(s_tone_setup_gen);
        s_tone_setup_gen = s_tone_alert_gen;
        s_tone_setup_ev  = ev;
    }
}

/*
 * The phase tap's page: the set-up SETUP names written when it differs
 * from what TONE holds, registers 8 to 23 read at 20Hz and the beeps
 * taken by number (tone_link.h).  From poll_bench(); an IOmcu older
 * than 4.8 is sent nothing.  A tap change is taken armed or not, so no
 * idle gate.
 */
void tone_link_service(void)
{
    const tone_setup_t w = tone_wanted();
    tone_link_want(&s_tone_link, &w, now_ms());
    for (int k = 0; k < 8; ++k) {
        tone_link_op_t op;
        if (!tone_link_next(&s_tone_link, now_ms(), &op)) {
            break;
        }
        link_msg_t reply = { 0 };
        const bool answered =
            op.write ? write_regs(&s_host, op.page, op.off, op.n, op.regs,
                                  &reply)
                     : read_regs(&s_host, op.page, op.off, op.n, &reply);
        int result = TONE_LINK_NO_ANSWER;
        if (answered) {
            result = (reply.op == LINK_OP_NACK) ? (int)reply.regs[0]
                                                : TONE_LINK_ACK;
        }
        tone_link_done(&s_tone_link, result,
                       (answered && reply.op == LINK_OP_DATA) ? reply.regs
                                                              : NULL,
                       now_ms());
        if (result == TONE_LINK_NO_ANSWER) {
            break;
        }
    }
    tone_link_alerts();
    atomic_store(&s_tone_unheld, (unsigned)tone_link_unheld(&s_tone_link));
}

/** @brief One read of the programming ports' page, into s_prog_link. */
static __attribute__((noinline)) void prog_page_read(void)
{
    link_msg_t reply = { 0 };
    const bool read = read_regs(&s_host, LINK_PAGE_PROG, 0u,
                                prog_link_regs(&s_prog_link), &reply)
                      && reply.op == LINK_OP_DATA;
    prog_link_read(&s_prog_link, read ? reply.regs : NULL, now_ms());
    /* And the HITEC page's STATE: a session the bench console opened
     * holds a port the PROGRAM list leaves alone. */
    if (prog_link_hitec_due(&s_prog_link)) {
        const bool st = read_regs(&s_host, LINK_PAGE_HITEC, LINK_HT_STATE,
                                  1u, &reply)
                        && reply.op == LINK_OP_DATA;
        prog_link_hitec_read(&s_prog_link, st ? reply.regs : NULL);
    }
}

/*
 * The programming ports' page: read every PROG_LINK_POLL_MS (500ms), and
 * at once after a written ask, and at most 1 write a pass towards what the
 * SERVO screen wants and the operator asked of a port's PIN or FUNC
 * (prog_link.h).
 * From poll_bench(); an IOmcu older than 4.13 is sent nothing.
 *
 * A pulse bit goes off whatever the bench does.  The target changes, and a
 * pulse comes on, only on a bench at rest: disarmed, no sweep, no hold, no
 * position held and no release owed.  A position still out is let go first,
 * so the release reaches the target that renders it.
 */
__attribute__((noinline)) void prog_link_service(void)
{
    prog_hold_look();
    prog_link_want(&s_prog_link, (uint8_t)atomic_load(&s_prog_want_target),
                   atomic_load(&s_prog_want_pwm));
    /* The read in a frame of its own, apart from the one the SERVO
     * screen's writes take after it (servo_link_prog_service()). */
    if (prog_link_read_due(&s_prog_link, now_ms())) {
        prog_page_read();
    }
    servo_link_prog_service();
    atomic_store(&s_prog_pin, prog_link_pin(&s_prog_link, 0u));
    unsigned ports = prog_link_count(&s_prog_link);
    for (uint8_t port = 1; port < LINK_PG_PORTS_MAX; ++port) {
        ports |= (unsigned)prog_link_pin(&s_prog_link, port) << (8u * port);
    }
    atomic_store(&s_prog_ports, ports);
    prog_ports_publish();
    prog_drive_publish();
    servo_link_surfaces_publish();
}
