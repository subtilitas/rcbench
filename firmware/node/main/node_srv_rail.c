/**
 * @file node_srv_rail.c
 * @brief The servo rail as the node's screen shows it (node_srv_rail.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_rail.h"

#include <stdio.h>
#include <string.h>

#include "link_pages.h"
#include "link_pw_names.h"
#include "rcnode.h"

bool nsr_rsn9(const node_srv_view_t *v)
{
    return v->board == NODE_SRV_IOMCU_BOARD_RSN9
           && v->identity[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_RSN9_RAIL;
}

uint8_t nsr_state(const node_srv_view_t *v)
{
    if (nsr_rsn9(v)) {
        switch (v->power[LINK_PW_STATE]) {
        case LINK_PW_STATE_OFF:   return NSR_OFF;
        case LINK_PW_STATE_RUN:   return NSR_ON;
        case LINK_PW_STATE_FAULT: return NSR_FAULT;
        default:                  return NSR_STARTING;
        }
    }
    if (v->power[LINK_PW_RAIL] != 0u) {
        return NSR_ON;
    }
    return v->power[LINK_PW_TRIPPED] != 0u ? NSR_FAULT : NSR_OFF;
}

/**
 * @brief The lowest set bit of the ports' bits.
 * @param bits The bits.
 * @return 0 to 8, -1 for none.
 */
static int lowest(uint16_t bits)
{
    for (unsigned k = 0; k < LINK_PW_PORTS; ++k) {
        if ((bits & (1u << k)) != 0u) {
            return (int)k;
        }
    }
    return -1;
}

int nsr_reason_port(const node_srv_view_t *v)
{
    if (!nsr_rsn9(v)) {
        return -1;
    }
    const uint16_t why = v->power[LINK_PW_REASON];
    if (why == LINK_PW_REASON_CRIT) {   /* the channel whose alert flag tripped */
        return lowest((uint16_t)(v->power[LINK_PW_TRIPPED] & LINK_PW_PORT_ALL));
    }
    if (why == LINK_PW_REASON_PORT_MISSING
        && (v->power[LINK_PW_CHECK] & LINK_PW_CK_CHECKED) != 0u) {
        const uint16_t found = (uint16_t)(v->power[LINK_PW_CHECK] & LINK_PW_PORT_ALL);
        return lowest((uint16_t)(v->power[LINK_PW_PORT_WANT] & ~found & LINK_PW_PORT_ALL));
    }
    return -1;
}

size_t nsr_why(const node_srv_view_t *v, char *buf, size_t n)
{
    if (buf == NULL || n < 32u) {
        return 0u;
    }
    buf[0] = '\0';
    if (nsr_rsn9(v)) {
        const unsigned why = v->power[LINK_PW_REASON];
        if (why == LINK_PW_REASON_NONE) {
            return 0u;
        }
        const int k = nsr_reason_port(v);
        const int len = k >= 0 ? snprintf(buf, n, "%s S%d", link_pw_reason_name(why), k + 1)
                               : snprintf(buf, n, "%s", link_pw_reason_name(why));
        return len > 0 && (size_t)len < n ? (size_t)len : 0u;
    }
    return link_pw_trip_text(v->power[LINK_PW_TRIPPED], buf, n);
}

int nsr_note(const node_srv_view_t *v)
{
    switch (v->pw_result) {
    case NODE_SRV_PWR_REFUSED:
        switch (v->pw_why) {
        case NODE_SRV_PW_STOP:     return NSR_N_STOP;
        case NODE_SRV_PW_NO_IOMCU: return NSR_N_NO_IOMCU;
        case NODE_SRV_PW_OFF_OWED: return NSR_N_OFF_OWED;
        default:                   return NSR_N_NO_PANEL;
        }
    case NODE_SRV_PWR_NACK: {
        const bool rail = (v->pw_what & NODE_SRV_PW_RAIL) != 0u;
        switch (v->pw_nack) {
        case LINK_NACK_NOT_ARMED: return NSR_N_NO_HEARTBEAT;
        case LINK_NACK_BUSY:
            return rail && v->board == NODE_SRV_IOMCU_BOARD ? NSR_N_LIMITS : NSR_N_BUSY;
        case LINK_NACK_BAD_VALUE:
            return !rail ? NSR_N_PORT : nsr_rsn9(v) ? NSR_N_REASON : NSR_N_BOARD;
        default:                  return NSR_N_BOARD;
        }
    }
    case NODE_SRV_PWR_NO_ANSWER:
        return NSR_N_NO_ANSWER;
    default:
        return -1;
    }
}

/** @brief The notes' words, English then German. */
static const char *const k_note[NSR_N_COUNT][2] = {
    [NSR_N_NO_PANEL]     = { "NO PANEL", "KEIN PANEL" },
    [NSR_N_STOP]         = { "STOP LATCHED", "STOP AKTIV" },
    [NSR_N_NO_IOMCU]     = { "NO IOMCU", "KEIN IOMCU" },
    [NSR_N_OFF_OWED]     = { "OUTPUTS GOING OFF", "AUSGÄNGE GEHEN AUS" },
    [NSR_N_NO_HEARTBEAT] = { "NO HEARTBEAT", "KEIN HEARTBEAT" },
    [NSR_N_LIMITS]       = { "LIMITS NOT SET", "LIMITS NICHT GESETZT" },
    [NSR_N_BUSY]         = { "IOMCU BUSY", "IOMCU BESCHÄFTIGT" },
    [NSR_N_PORT]         = { "THROTTLE OR BEC ON", "GAS ODER BEC AN" },
    [NSR_N_REASON]       = { "", "" },
    [NSR_N_BOARD]        = { "NOT ON THIS BOARD", "NICHT AUF DIESEM BOARD" },
    [NSR_N_NO_ANSWER]    = { "NO ANSWER", "KEINE ANTWORT" },
};

size_t nsr_note_text(const node_srv_view_t *v, uint8_t lang, char *buf, size_t n)
{
    if (buf == NULL || n < 48u) {
        return 0u;
    }
    buf[0] = '\0';
    const int note = nsr_note(v);
    if (note < 0) {
        return 0u;
    }
    const bool de = lang == RCNODE_LANG_DE;
    const char *head = de ? "ABGELEHNT" : "REFUSED";
    int len;
    if (note == NSR_N_REASON) {
        len = snprintf(buf, n, "%s: %s", head,
                       link_pw_reason_name(v->power[LINK_PW_REASON]));
    } else if (note == NSR_N_PORT) {
        const int k = lowest((uint16_t)(v->pw_what & LINK_PW_PORT_ALL));
        len = snprintf(buf, n, "%s: %s S%d", head, k_note[note][de ? 1 : 0], k + 1);
    } else {
        len = snprintf(buf, n, "%s: %s", head, k_note[note][de ? 1 : 0]);
    }
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}
