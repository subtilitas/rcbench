/**
 * @file servo_run_fine.c
 * @brief FINE CENTER between LIMIT RUN's shell and the bench: what its gate
 *        adds, the programmer's answers, the record of the old center, and
 *        the caller's taps (servo_run.h).
 *
 * The states are servo_fine.h's, the shell servo_limrun_fine.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "kst_panel.h"
#include "kst_prog.h"
#include "link_pages_prog.h"
#include "port_name.h"
#include "port_ref.h"
#include "prog_choice.h"
#include "servo_fine.h"
#include "servo_limrun.h"
#include "servo_run.h"
#include "ui_text.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "port_view.h"
#include "servo_screen_int.h"
#include "servo_run_int.h"

/** @brief When the IOmcu took a position last (servo_screen_set_position_ms()),
 *         ms. */
static uint32_t s_ack_ms;

void servo_screen_set_position_ms(uint32_t ms)
{
    s_ack_ms = ms;
}

uint32_t lim_fine_ack_age(void)
{
    if (nr_on()) {
        /* Not the bench's IOmcu but the node's: rio_pulse.c ends the drive as
         * an error once no command was taken for RIO_PULSE_STALE_MS. */
        return 0u;
    }
    /* One that landed after this frame's clock was read is none old. */
    const int32_t age = (int32_t)(test_now() - s_ack_ms);
    return age > 0 ? (uint32_t)age : 0u;
}

bool lim_fine(void)
{
    const servo_run_cfg_t *c = svs_run_cfg();
    return c != NULL && c->kind == SERVO_RUN_FINE;
}

const char *lim_journal_why(void)
{
    const servo_run_cfg_t *c = svs_run_cfg();
    const kst_prog_t *p = kst_panel_model();
    if (c == NULL || !lim_center_only() || servo_limrun_running(&s.lim)
        || !kst_prog_journal_held(p)) {
        return NULL;
    }
    /* The port of the caller's run, not the one the bench drives now: that
     * one is not known while its page is read, and on a node is none. */
    const uint8_t port = (uint8_t)(c->port - 1u);
    const uint8_t gpio =
        c->node ? port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, c->port)
        : (port < LINK_PG_PORTS_MAX) ? port_view_get()->pin[port]
                                     : (uint8_t)KST_PROG_NO_PIN;
    if (!kst_prog_journal_at(p, c->node ? c->port : 0u, port, gpio)) {
        return NULL;
    }
    if (!lim_fine() && !kst_prog_journal_in(p, KST_F_NEUTRAL)) {
        return NULL;    /* its center is whole: CENTER goes there */
    }
    static char why[160];
    char on[32];
    port_name_session((port_place_t){ .node = c->node ? c->port : 0u,
                                      .port = c->port,
                                      .gpio = PORT_NAME_NO_PIN },
                      PORT_NAME_SHORT, on, sizeof(on));
    (void)snprintf(why, sizeof(why), TR(SV_CUT_WRITE), on);
    return why;
}

const char *lim_fine_supply_why(void)
{
    /* Its write needs a power cycle, and its end an OFF that is one. */
    return !lim_fine() || nr_on() || lim_fixed_supply() || lim_pd_feeds()
               ? NULL : TR(SV_LIM_PROG_NO_PD);
}

void lim_fine_poll(bool ok)
{
    uint16_t dus[3];
    if (s.lim.phase == SERVO_LIMRUN_PH_LEAVE) {
        servo_limrun_left(&s.lim, ok, test_now());
        return;
    }
    const bool wrote = s.lim.phase == SERVO_LIMRUN_PH_WRITE;
    if (wrote) {
        /* The file of before the run's first write, sent whether it ended
         * well or not. */
        (void)lim_seam_backup(SERVO_LIMRUN_FAM_KST);
    }
    /* After a write that failed too: the read-back says what is held. */
    const bool read = (ok || wrote) && lim_seam_center_now(dus);
    servo_limrun_fine_read(&s.lim, read ? dus : NULL, test_now());
}

bool lim_fine_write(uint16_t dus)
{
    if (lim_seam_center(dus)) {
        return true;
    }
    servo_limrun_fine_refused(&s.lim);
    return false;
}

void lim_fine_ended(void)
{
    const servo_fine_t *f = servo_limrun_fine(&s.lim);
    if (f == NULL) {
        return;
    }
    if (f->held == (uint8_t)SERVO_FINE_HELD_UNKNOWN) {
        /* No answer handed the file over: the session's own. */
        (void)lim_seam_backup_kept(SERVO_LIMRUN_FAM_KST);
    }
    servo_orig_keep_end_center(f->end == (uint8_t)SERVO_FINE_END_STRAIGHT,
                               f->held != (uint8_t)SERVO_FINE_HELD_OLD);
}

const servo_fine_t *servo_run_fine(void)
{
    return servo_run_kind() == SERVO_RUN_FINE ? servo_limrun_fine(&s.lim)
                                              : NULL;
}

unsigned servo_run_fine_left_s(void)
{
    const servo_fine_t *f = servo_run_fine();
    return f != NULL ? servo_fine_left_s(f, test_now()) : 0u;
}

bool servo_run_fine_here(void)
{
    return prog_choice_carrier() || lim_pd_answers();
}

bool servo_run_fine_do(servo_fine_ask_t ask)
{
    return servo_run_fine() != NULL && lim_fine_do(ask);
}
