/**
 * @file
 * @brief The words for a supply's ON that did not take, and for a gate that
 *        a supply shuts.  See supply_refusal.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "supply_refusal.h"

#include <stddef.h>
#include <stdio.h>

#include "link_msg.h"
#include "link_pages_status.h"
#include "prog5v_box.h"
#include "prog_supply_link.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_screen.h"
#include "ui_text.h"

const char *supply_refusal_pd(supply_link_say_t say, bool hw_stop)
{
    switch (say) {
    case SUPPLY_LINK_SAY_NONE:      return NULL;
    case SUPPLY_LINK_SAY_TRIPPED:   return TR(ALERT_PDMINI_OFF);
    case SUPPLY_LINK_SAY_LOST:      return TR(ALERT_SUPPLY_OFF_REMOTE);
    case SUPPLY_LINK_SAY_FAILSAFE:  return TR(ALERT_SUPPLY_REFUSED_FAILSAFE);
    case SUPPLY_LINK_SAY_HEARTBEAT:
        return hw_stop ? TR(ALERT_SUPPLY_REFUSED_HWSTOP)
                       : TR(ALERT_SUPPLY_REFUSED_BEAT);
    case SUPPLY_LINK_SAY_REFUSED:
    default:                        return TR(ALERT_SUPPLY_REFUSED_ON);
    }
}

const char *supply_refusal_p5(int result, uint16_t faults)
{
    switch (result) {
    case PROG_SUPPLY_LINK_NONE:
    case PROG_SUPPLY_LINK_ACK:
        return NULL;
    case PROG_SUPPLY_LINK_NO_ANSWER:
        return TR(ALERT_P5_NO_ANSWER);
    case (int)LINK_NACK_NOT_ARMED:
        /* The heartbeat or the link failsafe: the way out differs. */
        return supply_link_refused_by(faults) == SUPPLY_LINK_SAY_FAILSAFE
                   ? TR(ALERT_P5_FAILSAFE) : TR(ALERT_P5_NO_BEAT);
    default:
        return TR(ALERT_P5_HELD);
    }
}

const char *supply_refusal_pd_now(uint16_t ev, supply_refusal_read_t read,
                                  bool hw_stop)
{
    const bool refused = (ev & (uint16_t)SUPPLY_LINK_EV_ON_REFUSED) != 0u;

    return supply_refusal_pd(
        supply_link_on_ended(ev, refused && read != NULL ? read() : 0u),
        hw_stop);
}

const char *supply_refusal_p5_now(int result, supply_refusal_read_t read)
{
    const bool refused = result == (int)LINK_NACK_NOT_ARMED;

    return supply_refusal_p5(result, refused && read != NULL ? read() : 0u);
}

bool supply_refusal_no_beat(void)
{
    return (ui_router_status()->faults & (uint16_t)LINK_FAULT_HEARTBEAT)
           != 0u;
}

ui_text_id_t supply_refusal_beat_line(void)
{
    return settings_get_bool(SET_HW_STOP) ? TX_KP_R_HWSTOP : TX_KP_R_NO_BEAT;
}

/** @brief A gate line names the supply output. */
#define NAMES_OUT 1u
/** @brief A gate line names PROG 5V. */
#define NAMES_P5 2u

/** @brief What the gate lines name now.
 *  @return NAMES_OUT, NAMES_P5 or both: what is on, else what the board
 *          has */
static uint8_t gate_names(void)
{
    const uint8_t on =
        (uint8_t)((supply_screen_output_live() ? NAMES_OUT : 0u)
                  | (prog5v_box_stops() ? NAMES_P5 : 0u));
    return on != 0u ? on
           : prog5v_box_shown() ? (uint8_t)(NAMES_OUT | NAMES_P5)
                                : (uint8_t)NAMES_OUT;
}

bool supply_refusal_gate_moved(uint8_t *seen)
{
    const uint8_t now = gate_names();
    /* 0: nothing seen yet, the picture drawn is the first. */
    const bool moved = *seen != 0u && *seen != now;
    *seen = now;
    return moved;
}

const char *supply_refusal_gate(supply_gate_t line)
{
    static char s_line[SUPPLY_GATE_COUNT][96];
    if ((unsigned)line >= (unsigned)SUPPLY_GATE_COUNT) {
        return "";
    }
    const uint8_t names = gate_names();
    const char *const on = names == (NAMES_OUT | NAMES_P5) ? TR(GATE_BOTH)
                           : names == NAMES_P5             ? "PROG 5V"
                                                           : TR(GATE_OUTPUT);
    char *const out = s_line[line];
    switch (line) {
    case SUPPLY_GATE_WIFI:
        snprintf(out, sizeof(s_line[0]), TR(WF_NEEDS_1), on);
        break;
    case SUPPLY_GATE_IOMCU:
        snprintf(out, sizeof(s_line[0]), TR(UPD_CU_UNSAFE), on);
        break;
    case SUPPLY_GATE_C6:
    default:
        snprintf(out, sizeof(s_line[0]), TR(C6_WHY_SUPPLY), on);
        break;
    }
    return out;
}
