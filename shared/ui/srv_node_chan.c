/**
 * @file
 * @brief The servo node's controller on the panel: the rail, the ports,
 *        the set point, the sources, the peaks, the command, the stall
 *        rule, the window rate and the rail packets asked (srv_node.h).
 *        Each setter marks a write owed; srv_node.c's step sends it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_node.h"
#include "srv_node_int.h"

#include <string.h>

bool srv_node_rail(srv_node_t *c, bool on)
{
    if (c == NULL || !srv_node_up(c) || (on && (!c->bonded || c->off_late != 0u))) {
        return false;
    }
    if (on) {
        c->rail_on_due = true;
    } else {
        c->rail_on_due = false;
        c->port_on_due = 0u;
        c->rail_off_due = true;
    }
    return true;
}

bool srv_node_port(srv_node_t *c, unsigned k, bool on)
{
    if (c == NULL || k >= RCNODE_SRV_CH || !srv_node_up(c)
        || (on && (!c->bonded || c->off_late != 0u))) {
        return false;
    }
    const uint16_t bit = (uint16_t)(1u << k);
    if (on) {
        c->port_on_due |= bit;
    } else {
        c->port_on_due &= (uint16_t)~bit;
        c->port_off_due |= bit;
    }
    return true;
}

/**
 * @brief Whether a write's status says the node refused it for good.
 *
 * The host stack gives an ATT error of the node as 0x100 plus its code
 * (NimBLE's BLE_HS_ERR_ATT_BASE); 1 to 31 are its own codes, 0x200 on the
 * controller's and 0xFFFB on bleuart.h's.  After every ATT error the node
 * has not taken the write.  Prepare queue full, unlikely error and
 * insufficient resources come from a full buffer too: they pass.
 *
 * @param st The status.  @return true for a refusal.
 */
static bool refused(uint16_t st)
{
    return st >= 0x100u && st <= 0x1FFu && st != 0x109u && st != 0x10Eu
           && st != 0x111u;
}

/** @brief The off_seen bits of channels' sources; a port's power is its own
 *         bit.  @param mask The channels. */
#define OFF_SRC(mask) ((uint32_t)(mask) << RCNODE_SRV_CH)
/** @brief The off_seen bit of the rail. */
#define OFF_RAIL      ((uint32_t)1u << (2u * RCNODE_SRV_CH))

_Static_assert(OFF_RAIL == (uint32_t)1u << (SRV_OFF_TARGETS - 1u),
               "the rail is the last target");

/**
 * @brief The off_seen bits of SRV_POWER targets.
 * @param what RCNODE_SPT_RAIL and ports.  @return Their bits.
 */
static uint32_t power_bits(uint16_t what)
{
    return ((what & RCNODE_SPT_RAIL) != 0u ? OFF_RAIL : 0u)
           | (uint32_t)(what & RCNODE_SPT_PORTS);
}

/**
 * @brief The OFF in flight, as off_seen bits.
 * @param c The controller.  @return Its bits, 0 for another write or none.
 */
static uint32_t off_in_flight(const srv_node_t *c)
{
    if (c->wr_op == RCNODE_OP_SRV_POWER && c->wr_src == 0u) {
        return power_bits(c->wr_what);
    }
    if (c->wr_op == RCNODE_OP_SRV_SOURCE && c->wr_src == 0xFFu) {
        return OFF_SRC(c->wr_what);
    }
    return 0u;
}

/**
 * @brief The outputs off_seen bits stand for.
 * @param bits The bits.  @return RCNODE_SPT_RAIL and ports.
 */
static uint16_t off_outputs(uint32_t bits)
{
    return (uint16_t)(((bits & OFF_RAIL) != 0u ? RCNODE_SPT_RAIL : 0u)
                      | ((bits | bits >> RCNODE_SRV_CH) & RCNODE_SPT_PORTS));
}

uint16_t srv_node_off_late(const srv_node_t *c)
{
    return c != NULL ? off_outputs(c->off_late) : 0u;
}

uint16_t srv_node_src_late(const srv_node_t *c)
{
    return (uint16_t)(c->off_late >> RCNODE_SRV_CH & RCNODE_SPT_PORTS);
}

/**
 * @brief The OFFs owed, those in flight left out.
 * @param c The controller.  @return Their off_seen bits.
 */
static uint32_t off_owed(const srv_node_t *c)
{
    return power_bits(c->port_off_due) | (c->rail_off_due ? OFF_RAIL : 0u)
           | OFF_SRC(c->src_due[RCNODE_SSRC_OFF]);
}

/** @brief The writes an OFF but the rail's can be: a port's, and the
 *         sources' in one. */
#define OFF_WRITES (RCNODE_SRV_CH + 1u)

/**
 * @brief The off_seen bits of one such write.
 * @param i The write, 0 to 8 the ports, 9 the sources.  @return Its bits.
 */
static uint32_t off_write(unsigned i)
{
    return i < RCNODE_SRV_CH ? (uint32_t)1u << i : OFF_SRC(RCNODE_SPT_PORTS);
}

uint32_t srv_node_off_next(const srv_node_t *c)
{
    const uint32_t owed = off_owed(c);
    const uint32_t others = owed & ~OFF_RAIL;
    /* The rail switches every port off: first, and one that fails again as
     * every second OFF. */
    if ((owed & OFF_RAIL) != 0u && (!c->off_rail || others == 0u)) {
        return OFF_RAIL;
    }
    /* One never sent goes before one that failed, and each write has its
     * turn: an output whose OFF fails for ever holds no other's back. */
    const uint32_t first = others & ~c->off_tried;
    const uint32_t from = first != 0u ? first : others;
    for (unsigned n = 0; n < OFF_WRITES; ++n) {
        const uint32_t w = off_write((c->off_turn + n) % OFF_WRITES);
        if ((from & w) != 0u) {
            return owed & w;
        }
    }
    return 0u;
}

uint32_t srv_node_off_ka_ms(const srv_node_t *c)
{
    const uint32_t next = srv_node_off_next(c);
    return next == 0u ? UINT32_MAX
           : next == OFF_RAIL && (c->off_tried & OFF_RAIL) == 0u ? SRV_KA_RAIL_MS
                                                                 : SRV_KA_SLACK_MS;
}

void srv_node_off_sent(srv_node_t *c, uint32_t bits)
{
    c->off_tried |= bits;
    c->ka_off = false;
    c->off_rail = (bits & OFF_RAIL) != 0u;
    if (c->off_rail) {
        c->rail_off_due = false;
    }
    for (unsigned i = 0; i < OFF_WRITES; ++i) {
        if ((bits & off_write(i)) != 0u) {
            c->off_turn = (uint8_t)((i + 1u) % OFF_WRITES);
        }
    }
    c->port_off_due &= (uint16_t)~(bits & RCNODE_SPT_PORTS);
    c->src_due[RCNODE_SSRC_OFF] &=
        (uint16_t)~(bits >> RCNODE_SRV_CH & RCNODE_SPT_PORTS);
}

void srv_node_off_took(srv_node_t *c, uint32_t now_ms)
{
    const uint32_t took = off_in_flight(c);
    const bool stop = c->wr_op == RCNODE_OP_SRV_STOP
                      || c->wr_op == RCNODE_OP_SRV_SAFE;
    if (stop) {
        /* It took a write's time as an OFF does: the KEEPALIVE has its turn
         * again.  Only one taken: with one that fails it would take every
         * turn of the OFFs. */
        c->ka_off = false;
    }
    if (took != 0u) {
        c->off_seen &= ~took;
        c->off_late &= ~took;
        c->off_tried &= ~took;
    } else if (stop && c->off_stops < SRV_OFF_STOPS) {
        ++c->off_stops;
    } else {
        return;
    }
    /* The node takes what is sent: the OFFs behind this one have not had
     * their turn yet, so their time begins anew. */
    for (unsigned i = 0; i < SRV_OFF_TARGETS; ++i) {
        if ((c->off_seen & ~c->off_tried & (uint32_t)1u << i) != 0u) {
            c->off_at[i] = now_ms;
        }
    }
}

void srv_node_off_watch(srv_node_t *c, uint32_t now_ms)
{
    const uint32_t open = off_in_flight(c) | off_owed(c);
    uint32_t late = 0u;
    for (unsigned i = 0; i < SRV_OFF_TARGETS; ++i) {
        const uint32_t bit = (uint32_t)1u << i;
        if ((open & ~c->off_seen & bit) != 0u) {
            c->off_at[i] = now_ms;
        } else if ((open & bit) != 0u
                   && (uint32_t)(now_ms - c->off_at[i]) >= SRV_OFF_LATE_MS) {
            late |= bit;
        }
    }
    const bool first = c->off_late == 0u && late != 0u;
    c->off_seen = open;
    c->off_tried &= open;
    if (open == 0u) {
        c->off_turn = 0u;
        c->off_rail = false;    /* the next ones begin with the rail */
        c->off_stops = 0u;
    }
    c->off_late = (c->off_late & open) | late;
    if (first) {
        ++c->errors;
        ++c->offs_late;
        c->off_err = off_outputs(late);
        (void)srv_node_safe(c);     /* drops the ARM, ACCEPT and ONs owed */
    }
}

void srv_node_off_failed(srv_node_t *c, uint32_t now_ms)
{
    const uint16_t st = c->b.wr_status;
    /* A late one goes on whatever the node answers. */
    const bool no = refused(st) && (c->off_late & off_in_flight(c)) == 0u;
    if (c->wr_op == RCNODE_OP_SRV_SOURCE) {
        c->src_off_no = c->src_off_no || no;
        c->src_due[RCNODE_SSRC_OFF] |= no ? 0u : c->wr_what;
    } else if (no) {
        c->off_no |= c->wr_what;
    } else if (c->wr_what == RCNODE_SPT_RAIL) {
        c->rail_off_due = true;
    } else {
        c->port_off_due |= c->wr_what;
    }
    if (!no && st != BLEU_STATUS_TIMEOUT) {
        /* The host stack can answer at once: no try in every pass. */
        c->off_wait = true;
        c->off_ms = now_ms;
    }
}

bool srv_node_off_waits(srv_node_t *c, uint32_t now_ms)
{
    if (c->off_wait && (uint32_t)(now_ms - c->off_ms) >= SRV_OFF_RETRY_MS) {
        c->off_wait = false;
    }
    return c->off_wait;
}

void srv_node_off_judge(srv_node_t *c)
{
    const rcnode_srv_t *f = &c->frame;
    const bool rail = (f->flags & (RCNODE_SF_RAIL | RCNODE_SF_RAIL_BUSY)) != 0u;
    const bool armed = f->arm != RCNODE_SRV_SAFE && f->arm != RCNODE_SRV_ARM_ASK;
    if (((c->off_no & RCNODE_SPT_RAIL) != 0u && rail)
        || (c->off_no & RCNODE_SPT_PORTS & f->port_on) != 0u
        || (c->src_off_no && armed)) {
        ++c->errors;
        ++c->offs_no;
    }
    c->off_no = 0u;
    c->src_off_no = false;
}

bool srv_node_setmv(srv_node_t *c, uint16_t mv, bool hold)
{
    if (c == NULL || mv < RCNODE_SMV_MIN || mv > RCNODE_SMV_MAX
        || !srv_node_bonded_up(c) || c->win_st != SRV_WINS_ON) {
        return false;
    }
    c->mv_due = true;
    c->mv = mv;
    c->mv_hold = hold;
    return true;
}

bool srv_node_source(srv_node_t *c, uint16_t mask, uint8_t src)
{
    if (c == NULL || src > RCNODE_SSRC_BENCH || mask == 0u
        || (mask & (uint16_t)~RCNODE_SPT_PORTS) != 0u || !srv_node_up(c)
        || c->win_st != SRV_WINS_ON
        || (src != RCNODE_SSRC_OFF
            && (!c->bonded || (c->off_late & OFF_SRC(mask)) != 0u))) {
        return false;
    }
    for (unsigned s = 0; s < 3u; ++s) {
        c->src_due[s] &= (uint16_t)~mask;   /* the later tap wins */
    }
    c->src_due[src] |= mask;
    return true;
}

bool srv_node_peaks(srv_node_t *c, uint8_t what)
{
    if (c == NULL || what == 0u || (what & (uint8_t)~RCNODE_SPK_ALL) != 0u
        || !srv_node_bonded_up(c) || c->win_st != SRV_WINS_ON) {
        return false;
    }
    if ((what & RCNODE_SPK_PEAKS) != 0u) {
        srv_win_reset_peaks(&c->wm);
    }
    c->peaks_due |= what;
    return true;
}

void srv_node_cmd_drop(srv_node_t *c)
{
    if (c != NULL) {
        c->cmd_due = false;
        c->cmd_on = false;
    }
}

/**
 * @brief Whether a command leaves every channel it names at the rest its
 *        IOmcu lets it go to: a surface's middle (outputs_role_rest()).
 * @param cmd RCNODE_SRV_CH commands.
 * @return true then: a gap after it moves no servo.
 */
static bool at_rest(const uint16_t *cmd)
{
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (cmd[k] != RCNODE_CMD_NONE && cmd[k] != RCNODE_CMD_MAX / 2u) {
            return false;
        }
    }
    return true;
}

void srv_node_cmd_sent(srv_node_t *c, uint32_t now_ms)
{
    c->cmd_sent_ms = now_ms;
    c->cmd_wr_away = !at_rest(c->cmd);
}

void srv_node_cmd_took(srv_node_t *c)
{
    /* From when it was sent: the node took it no earlier.  One sent before
     * the commands began says nothing about them. */
    if (c->cmd_on && (int32_t)(c->cmd_sent_ms - c->cmd_took_ms) > 0) {
        c->cmd_took_ms = c->cmd_sent_ms;
    }
    if (!c->cmd_wr_away && at_rest(c->cmd)) {
        c->cmd_away = false;        /* stands at the rest, and is to */
    }
}

/**
 * @brief The node takes no commands: one error, SAFE owed, no command until
 *        its frame left ARMED.
 * @param c The controller.
 */
static void cmd_lose(srv_node_t *c)
{
    ++c->errors;
    ++c->cmd_gaps;
    c->cmd_lost = true;
    (void)srv_node_safe(c);         /* drops the command owed as well */
}

void srv_node_cmd_watch(srv_node_t *c, uint32_t now_ms)
{
    if (!c->have_frame || c->frame.arm != RCNODE_SRV_ARMED) {
        c->cmd_on = false;
        c->cmd_lost = false;
        c->cmd_away = false;
        return;
    }
    const uint32_t most = c->cmd_away ? SRV_CMD_GAP_MS : SRV_CMD_REST_MS;
    if (c->cmd_on && (uint32_t)(now_ms - c->cmd_took_ms) >= most) {
        cmd_lose(c);
    }
}

void srv_node_cmd_unbonded(srv_node_t *c)
{
    if (c->cmd_on && c->have_frame && c->frame.arm == RCNODE_SRV_ARMED) {
        cmd_lose(c);
    }
}

bool srv_node_bond_held(const srv_node_t *c)
{
    return c != NULL && c->linked && c->have_frame
           && (c->frame.arm != RCNODE_SRV_SAFE
               || srv_node_frame_live(&c->frame));
}

bool srv_node_cmd(srv_node_t *c, const uint16_t *cmd, uint32_t now_ms)
{
    if (c == NULL || cmd == NULL || !srv_node_bonded_up(c)
        || c->win_st != SRV_WINS_ON || c->cmd_lost) {
        return false;
    }
    bool drives = false;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if (cmd[k] > RCNODE_CMD_MAX && cmd[k] != RCNODE_CMD_NONE) {
            return false;
        }
        drives = drives || cmd[k] != RCNODE_CMD_NONE;
    }
    if (drives && !c->cmd_on) {
        c->cmd_on = true;
        /* A servo another sender left off its rest less than 1000ms ago,
         * the node ARMED since, may still stand there: its count goes on. */
        if (!c->cmd_away
            || (uint32_t)(now_ms - c->cmd_took_ms) >= SRV_CMD_LEFT_MS) {
            c->cmd_away = false;
            c->cmd_took_ms = now_ms;
        }
    }
    if (!at_rest(cmd) && !c->cmd_away) {
        /* From the ask: one that waits longer would move the servo late. */
        c->cmd_away = true;
        c->cmd_took_ms = now_ms;
    }
    memcpy(c->cmd, cmd, sizeof(c->cmd));
    c->cmd_at = now_ms;
    c->cmd_due = true;
    return true;
}

bool srv_node_stall(srv_node_t *c, uint16_t mask, uint16_t ma, uint8_t wins)
{
    const bool rule = mask != 0u;
    if (c == NULL || !srv_node_bonded_up(c) || c->win_st != SRV_WINS_ON
        || (mask & ~RCNODE_SPT_PORTS) != 0u
        || (rule && (ma == 0u || ma > RCNODE_STALL_MA_MAX || wins == 0u
                     || wins > RCNODE_STALL_WINS_MAX))) {
        return false;
    }
    c->stall_mask = mask;
    c->stall_ma = rule ? ma : 0u;
    c->stall_wins = rule ? wins : 0u;
    c->stall_due = true;
    return true;
}

void srv_node_win_rate(srv_node_t *c, uint8_t steps)
{
    if (c != NULL) {
        c->win_steps = steps == 2u ? 2u : 1u;
    }
}

void srv_node_pw_want(srv_node_t *c, bool want)
{
    if (c != NULL) {
        c->pw_want = want;
    }
}

/**
 * @brief The OFFs pressed on the node's own screen between two frames.
 * @param was The frame before.  @param is The frame.
 * @return 0 to 3.
 */
static uint32_t offs_since(const rcnode_srv_t *was, const rcnode_srv_t *is)
{
    /* The two bits alone: the flags below them lend nothing. */
    const uint32_t a = (was->flags & RCNODE_SF_OFFS_MASK) >> RCNODE_SF_OFFS_SHIFT;
    const uint32_t b = (is->flags & RCNODE_SF_OFFS_MASK) >> RCNODE_SF_OFFS_SHIFT;
    return (b - a) & (RCNODE_SF_OFFS_MASK >> RCNODE_SF_OFFS_SHIFT);
}

void srv_node_frame_in(srv_node_t *c, const rcnode_srv_t *f, uint32_t now_ms)
{
    if (c->have_frame) {
        c->node_offs += offs_since(&c->frame, f);
    }
    c->frame = *f;
    c->frame_ms = now_ms;
    c->have_frame = true;
}

uint32_t srv_node_offs(const srv_node_t *c)
{
    return c != NULL ? c->node_offs : 0u;
}
