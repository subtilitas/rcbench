/**
 * @file panel_services.h
 * @brief panel_services.c: the SENSE, TONE and PROG pages, the servo rail's
 *        meter and what the programmers hold; with s_prog_open of main.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "fw_c6.h"
#include "hitec_rx_link.h"
#include "prog_hold.h"
#include "prog_link.h"
#include "sense_link.h"
#include "servo_source.h"
#include "tone_link.h"

/** @brief The SENSE page's module (4.7).  Control task only. */
extern sense_link_t s_sense_link;

/** @brief The servo rail's meter.  Control task only. */
extern servo_source_t s_servo_source;

/** @brief The TONE page's module (4.8), the phase tap.  Control task only. */
extern tone_link_t s_tone_link;

/** @brief The PROG page's module (4.13).  Control task only. */
extern prog_link_t s_prog_link;

/**
 * @brief The PROG target the SERVO screen wants.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_prog_want_target;

/**
 * @brief Whether the SERVO screen wants PWM on the PROG port.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_bool s_prog_want_pwm;

/**
 * @brief The pin of PROG port 0.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_prog_pin;

/**
 * @brief No ports reported: the PROG page's count is unknown and no pin is
 *        set.
 */
#define PROG_PORTS_NONE 0xFFFFFFFFu

/**
 * @brief The ports the PROG page reports (prog_link_count(), 0xFF while not
 *        known) in bits 0 to 7, and the pins of ports 1, 2 and 3 in bits 8 to
 *        15, 16 to 23 and 24 to 31, for the OUTPUTS screen's PROG PORT entries
 *        and the pin picker.  One word, so the screens never read one page's
 *        count with another's pins.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_prog_ports;

/** @brief Bit 16 of s_drive: the drive is a pulse. */
#define DRIVE_PWM_BIT (1u << 16)

/* Bits 20 to 23 of s_drive: the ports the HITEC page holds
 * (prog_link_hitec_held()), for the PROGRAM list's PORT IN USE. */
/** @brief Bit position of the ports the HITEC page holds in s_drive. */
#define DRIVE_HELD_SHIFT 20u

/**
 * @brief Where the tester's commands go, for the SERVO screen's TARGET row:
 *        prog_link_drive()'s pin in bits 0 to 7, its target in bits 8 to 15,
 *        its pulse in bit 16, and the ports the HITEC page holds from
 *        DRIVE_HELD_SHIFT on.  One word, so the screen never reads one drive's
 *        target with another's pin or pulse.  No link until an IOmcu answers.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_drive;

/**
 * @brief The programming port a programmer holds, for the band's SAFE chip:
 *        prog_hold_band() of the KST, HITEC, YGE and ESC wire sessions and
 *        those on a servo node port, 0 to 3, PROG5V_HELD_SOME or
 *        PROG5V_HELD_NONE.
 *
 * Written by the control task (kst_port_look()), read by the render loop;
 * atomic.
 */
extern atomic_uint s_prog_band;

/**
 * @brief Whether a KST, HITEC, YGE or ESC wire session has a pin or an
 *        operation under way: the bench takes no arm then, and no PD mini
 *        change on a board whose ports run from it
 *        (supply_link_session_blocks()).  The error rule's hold needs the
 *        SUPPLY page's word as well (supply_link_port_holds()).  Written by
 *        kst_port_look().
 *
 * Control task only.
 */
extern bool s_prog_taken;

/** @brief The programmers' session faults: the KST outcomes
 *         kst_link_outcome_fault() names, counted as kst_publish() takes
 *         them (kst_link_faults()), and the Hitec model's
 *         (hitec_prog_gate_faults()).  Control task only.
 *  @return the sum, modulo 2^32 */
uint32_t prog_faults(void);

/**
 * @brief The SENSE set-ups the far end does not hold.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_sense_unheld;

/**
 * @brief The TONE set-ups the far end does not hold.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_tone_unheld;

/**
 * @brief The Hitec D receive module and the mode the setting asks.
 *
 * Control task only.
 */
extern hitec_rx_link_t s_hitec_rx_link;

/**
 * @brief The mode SET_HITEC_RX asks, link_hitec_rx_t.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_hitec_rx_want;

/**
 * @brief Read what the programmers hold, for s_prog_band and
 *        s_prog_taken; control task.
 */
void kst_port_look(void);

/**
 * @brief What each programmer holds now, one entry a programmer; control
 *        task.
 * @param held Takes the table.
 */
void panel_prog_holds(prog_hold_t held[PROG_HOLD_COUNT]);

/**
 * @brief Whether an ESC programmer holds a pin of the bench's own IOmcu:
 *        the alert that refuses an ARM names it; control task.
 * @return true while the ESC wire or the YGE programmer does.
 */
bool panel_esc_taken(void);

/**
 * @brief Tell the operator what the SENSE and SERVO_SENSE pages said, one
 *        event at a time; control task.
 */
void sense_link_alerts(void);

/**
 * @brief Serve the SENSE and SERVO_SENSE pages; from the poll.
 * @param idle whether the bench is disarmed and the exchange may be spent on
 *        a write
 * @param bench the poll's bench sample
 */
void sense_link_service(bool idle, bench_state_t *bench);

/**
 * @brief Tell the operator what the TONE page said, one event at a time;
 *        control task.
 */
void tone_link_alerts(void);

/** @brief Serve the TONE page, the phase tap; from poll_bench(). */
void tone_link_service(void);

/** @brief The PROG page left alone while a programmer has a port, by the link
 *         modules as they stand now (prog_link_hold_by()).  Control task. */
void prog_hold_look(void);

/** @brief One pass of the PROG page's module; control task, from the poll. */
void prog_link_service(void);

/**
 * @brief Write the Hitec D receive mode to the HITEC page when one is owed;
 *        from poll_bench().
 */
void hitec_rx_service(void);

/**
 * @brief Where the tester's commands go, into s_drive for the SERVO screen:
 *        from each pass of prog_link_service() and from the link-lost edge.
 */
static inline void prog_drive_publish(void)
{
    const prog_link_drive_t drive = prog_link_drive(&s_prog_link);
    atomic_store(&s_drive, ((unsigned)drive.target << 8) | drive.pin
                           | (drive.pwm ? DRIVE_PWM_BIT : 0u)
                           | ((unsigned)prog_link_hitec_held(&s_prog_link)
                              << DRIVE_HELD_SHIFT));
}

/**
 * @brief A servo or ESC programmer holds a port (s_prog_taken) or a session's
 *        start is claimed (fw_c6_prog_open()).
 *
 * Written by the control task (kst_port_look(), prog_start_refused_upd()),
 * read by the render loop, `blec` and the Bluetooth host task; atomic.
 */
extern atomic_bool s_prog_open;

/**
 * @brief A programmer session's start, judged against the updates: claims
 *        the start for the C6 radio update's gate, then refuses it with the
 *        band's alert while any update runs (panel_upd_refuses()).  Control
 *        task.
 * @return true when the start is refused: the caller answers BUSY
 */
bool prog_start_refused_upd(void);

/**
 * @brief Whether an update refuses @p ask now: the C6 radio's (to the
 *        panel's restart), the IOmcu's, or a wireless device's
 *        (fw_upd_refuses()).  Posts nothing.  Control task.
 * @param ask  any fw_c6_ask_t; FW_C6_ASK_OFF is never refused
 * @param line ALERT_MAX characters; takes the band's alert that names the
 *             update (upd_refusal_line()) when @p ask is refused
 * @return true when @p ask is refused
 */
bool panel_upd_refusal(fw_c6_ask_t ask, char *line);

/**
 * @brief panel_upd_refusal(), a refusal's alert posted.  Control task.
 * @param ask any fw_c6_ask_t; FW_C6_ASK_OFF is never refused
 * @return true when @p ask is refused
 */
bool panel_upd_refuses(fw_c6_ask_t ask);
