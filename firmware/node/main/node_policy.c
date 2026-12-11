/**
 * @file node_policy.c
 * @brief The node's battery and sleep decisions (node_policy.h): the node
 *        core's policy (ncore_policy.c) with the C6's values.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_policy.h"

#include "rcnode.h"

_Static_assert(NODE_IDLE_MS == NCORE_IDLE_MS_C6,
               "ncore_policy_c6 idles out after NODE_IDLE_MS");
_Static_assert(RCNODE_BAT_OFF_MV == NCORE_BAT_OFF_MV,
               "the node's switch-off threshold is the core's");
_Static_assert(RCNODE_BAT_LOW_MV == NCORE_BAT_LOW_MV,
               "the node's low threshold is the core's");

void node_policy_init(node_policy_t *p, uint32_t now_ms, uint8_t low_reads)
{
    ncore_policy_init(p, now_ms, low_reads);
}

node_act_t node_policy_step(node_policy_t *p, const node_inputs_t *in)
{
    const ncore_inputs_t c = {
        .now_ms = in->now_ms,
        .link = in->link,
        .pack = in->pack,
        .stay = in->stay,
        .bat_mv = in->bat_mv,
        .update = in->update,
        .usb = false,
    };
    return ncore_policy_step(p, &ncore_policy_c6, &c);
}

node_act_t node_policy_wake(node_policy_t *p, bool answered, int32_t vbus_uv,
                            uint16_t bat_mv)
{
    return ncore_policy_wake(p, &ncore_policy_c6,
                             answered && vbus_uv >= RCNODE_PACK_UV, bat_mv);
}

uint16_t node_bat_mv(uint32_t pin_mv)
{
    return ncore_bat_mv(pin_mv, NODE_DIV_TOP_KOHM + NODE_DIV_BOT_KOHM,
                        NODE_DIV_BOT_KOHM);
}

uint16_t node_bat_flags(uint16_t bat_mv)
{
    switch (ncore_cell(bat_mv)) {
    case NCORE_CELL_ERR:  return RCNODE_ST_BAT_ERR;
    case NCORE_CELL_NONE: return RCNODE_ST_BAT_NONE;
    case NCORE_CELL_LOW:  return RCNODE_ST_BAT_LOW;
    default:              return 0u;
    }
}

/* ------------------------------------------------- the links' boundary */

void node_linkgen_init(node_linkgen_t *g, uint32_t gen)
{
    g->gen = gen;
}

bool node_linkgen_end_due(node_linkgen_t *g, bool have, uint32_t cmd_gen,
                          uint32_t host_gen)
{
    const uint32_t target = have ? cmd_gen : host_gen;
    /* Wrap-safe: a generation ahead of the one applied. */
    if ((int32_t)(target - g->gen) <= 0) {
        return false;
    }
    g->gen = target;
    return true;
}
