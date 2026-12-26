/**
 * @file
 * @brief The ESC wire and YGE pages on a servo node port (esc_wire_node.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_wire_node.h"

#include <math.h>
#include <stdio.h>

#include "esc_prog.h"
#include "link_pages_power.h"
#include "port_ref.h"
#include "prog_node.h"
#include "rio_esc.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "yge_prog.h"

/** @brief One page's state. */
typedef struct {
    esc_wire_node_judge_t j;  /**< the node half's last judgment */
    uint8_t               k;  /**< the node port picked, 0 none */
} ewn_page_t;

/** @brief Both pages, ESC wire first, and the node's board. */
typedef struct {
    ewn_page_t page[2];  /**< [0] ESC wire, [1] YGE */
    uint8_t    board;    /**< the node IOmcu's board */
} ewn_t;

/** @brief The one instance: nothing picked, nothing judged. */
static ewn_t s_ewn = { { { { RIO_ESC_NO_NODE, false, 0u }, 0u },
              { { RIO_ESC_NO_NODE, false, 0u }, 0u } }, 0u };

/**
 * @brief A page's state.
 * @param yge YGE's.  @return It.
 */
static ewn_page_t *page_of(bool yge)
{
    return &s_ewn.page[yge ? 1 : 0];
}

void esc_wire_node_set(const esc_wire_node_judge_t *esc,
                       const esc_wire_node_judge_t *yge, uint8_t board)
{
    if (esc != NULL) {
        s_ewn.page[0].j = *esc;
    }
    if (yge != NULL) {
        s_ewn.page[1].j = *yge;
    }
    s_ewn.board = board;
}

unsigned esc_wire_node_k(bool yge)
{
    return page_of(yge)->k;
}

void esc_wire_node_pick(bool yge, unsigned k)
{
    page_of(yge)->k = (uint8_t)(k <= PORT_REF_NODE_PORTS ? k : 0u);
}

uint16_t esc_wire_node_offered(bool yge)
{
    return page_of(yge)->j.pins;
}

bool esc_wire_node_held(bool yge)
{
    return page_of(yge)->j.held;
}

const char *esc_wire_node_name(unsigned k, char *out, size_t size)
{
    port_ref_t r;
    if (out == NULL || size == 0u) {
        return out;
    }
    out[0] = '\0';
    if (port_ref_node(k, &r)) {
        (void)port_ref_compact(&r, out, size);
    }
    return out;
}

/**
 * @brief The refusal of @p why for the port @p name into @p line, each
 *        format a literal lookup (tools/check_formats.py).
 * @param why  rio_esc_why_t.
 * @param yge  YGE's page.
 * @param name The port's compact name.
 * @param line Receives the line.
 * @param n    Its size.
 * @return false for OK, NO_NODE and NOT_BOARD: no line of their own here.
 */
static bool why_line(uint8_t why, bool yge, const char *name, char *line,
                     size_t n)
{
    switch (why) {
    case RIO_ESC_NO_TUNNEL:
        snprintf(line, n, TR(PNP_WHY_TUNNEL), name);
        return true;
    case RIO_ESC_NO_SNAP:
        snprintf(line, n, TR(PNP_WHY_SNAP), name);
        return true;
    case RIO_ESC_NO_PIN:
        if (yge) {
            snprintf(line, n, TR(PNP_WHY_NO_PORT), name);
        } else {
            snprintf(line, n, TR(EWN_WHY_NO_ESC), name);
        }
        return true;
    case RIO_ESC_BEC:
        snprintf(line, n, TR(PNP_WHY_BEC), name);
        return true;
    case RIO_ESC_OFF_LATE:
        snprintf(line, n, TR(PNP_WHY_OFF_LATE), name);
        return true;
    case RIO_ESC_STOPPED:
        snprintf(line, n, TR(PNP_WHY_STOPPED), name);
        return true;
    case RIO_ESC_LOCAL_ARMED:
        snprintf(line, n, TR(PNP_WHY_ARMED), name);
        return true;
    case RIO_ESC_NODE_ARMED:
        snprintf(line, n, TR(PNP_WHY_NODE_ARMED), name);
        return true;
    case RIO_ESC_OTHER_HELD:
        snprintf(line, n, TR(EWN_WHY_OTHER), name);
        return true;
    default:
        return false;
    }
}

const char *esc_wire_node_why(bool yge)
{
    /* Static: the page's note reads it after the call. */
    static char line[96];
    const ewn_page_t *pg = page_of(yge);
    if (pg->k == 0u || pg->j.held) {
        return NULL;
    }
    char name[32] = "";
    (void)esc_wire_node_name(pg->k, name, sizeof(name));
    if (pg->j.why == RIO_ESC_NOT_BOARD) {
        snprintf(line, sizeof(line), TR(PREF_NOT_BOARD), name,
                 (unsigned)s_ewn.board);
        return line;
    }
    return why_line(pg->j.why, yge, name, line, sizeof(line)) ? line : NULL;
}

const char *esc_wire_node_refusal(bool yge, bool switched, uint16_t mv)
{
    static char line[96];
    const char *why = esc_wire_node_why(yge);
    const ewn_page_t *pg = page_of(yge);
    if (why != NULL || pg->k == 0u || pg->j.held || !switched) {
        return why;
    }
    char ask[64];
    if (!prog_node_ask_at(pg->k, yge ? "YGE" : "ESC", mv, ask, sizeof(ask),
                          NULL)) {
        return NULL;
    }
    snprintf(line, sizeof(line), TR(EWN_ASK_REFUSED), ask);
    return line;
}

bool esc_wire_node_target_text(bool yge, char *out, size_t size, bool *warn)
{
    const ewn_page_t *pg = page_of(yge);
    if (warn != NULL) {
        *warn = false;
    }
    if (pg->k == 0u || out == NULL || size == 0u) {
        return false;
    }
    (void)esc_wire_node_name(pg->k, out, size);
    if (warn != NULL) {
        *warn = esc_wire_node_why(yge) != NULL;
    }
    return true;
}

_Static_assert(ESC_PROG_MIN_MA == YGE_PROG_MIN_MA
                   && ESC_PROG_MAX_MA == YGE_PROG_MAX_MA,
               "one current-limit range serves both pages on a node port");

supply_caps_t esc_wire_node_caps(bool yge)
{
    if (page_of(yge)->k == 0u) {
        return supply_screen_caps();
    }
    supply_caps_t c = supply_screen_caps();
    c.v_min = (float)LINK_PW_MV_MIN / 1000.0f;
    c.v_max = (float)LINK_PW_MV_MAX / 1000.0f;
    c.i_min = (float)ESC_PROG_MIN_MA / 1000.0f;
    c.i_max = (float)ESC_PROG_MAX_MA / 1000.0f;
    return c;
}

void esc_wire_node_limits(bool yge, uint16_t *mv, uint16_t *ma)
{
    const supply_caps_t c = supply_screen_caps();
    const bool node = page_of(yge)->k != 0u;
    if (mv != NULL) {
        *mv = node ? (uint16_t)LINK_PW_MV_MAX
                   : (uint16_t)lroundf(c.v_max * 1000.0f);
    }
    if (ma != NULL) {
        *ma = node ? 0u : (uint16_t)lroundf(c.i_max * 1000.0f);
    }
}

/**
 * @brief @p v kept inside @p lo to @p hi, both in units of 1/1000.
 * @param v  The value.  @param lo The floor.  @param hi The ceiling.
 * @return It, inside.
 */
static uint16_t inside(uint16_t v, float lo, float hi)
{
    const long l = lroundf(lo * 1000.0f);
    const long h = lroundf(hi * 1000.0f);
    if ((long)v < l) {
        return (uint16_t)l;
    }
    return (long)v > h ? (uint16_t)h : v;
}

void esc_wire_node_untyped(bool yge, uint16_t *mv, uint16_t *ma)
{
    if (mv == NULL || ma == NULL) {
        return;
    }
    if (page_of(yge)->k == 0u) {
        *mv = (uint16_t)lroundf(supply_screen_set_v() * 1000.0f);
        *ma = (uint16_t)lroundf(supply_screen_set_i() * 1000.0f);
        return;
    }
    const supply_caps_t c = esc_wire_node_caps(yge);
    *mv = inside(*mv, c.v_min, c.v_max);
    *ma = inside(*ma, c.i_min, c.i_max);
}
