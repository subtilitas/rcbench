/**
 * @file
 * @brief The servo node's run grant: one 2s hold on the RUN card arms the
 *        node for one run of the panel, and the run's later ARMs (after
 *        each servo programmer session's SAFE) are taken without a card.
 *        Pure C, under the host suite (test_node_srv_grant).
 *
 * A LIMIT RUN or RUDDER AUTO on a node port goes SAFE for each programmer
 * session and ARMED again after it.  The panel asks each of these ARMs
 * with RCNODE_OP_SRV_RUN (begin) instead of RCNODE_OP_SRV_ARM:
 *
 * | Event | Result |
 * | --- | --- |
 * | RUN begin without a grant | the RUN card opens (nsa_request_run()); its 2s hold arms as the ARM card's does and, when the policy takes the ARM, grants the run to that central and those roles |
 * | RUN begin with the grant, same central and roles | the ARM goes to the policy at once, no card; a refusal ends the grant |
 * | RUN begin from another central or with other roles | the grant ends; the RUN card opens |
 * | RUN end | the grant ends |
 * | SAFE from the panel | ARM 0 as always; the grant stands |
 * | an ARM or an ACCEPT (not RUN) | the grant ends; the card opens as always |
 * | STOP, a KEEPALIVE with the STOP flag, a stall stop | the grant ends |
 * | PANEL LOST, the link's end, the card's acceptance lost | the grant ends |
 * | the IOmcu lost | the grant ends |
 * | SAFE for NSG_SAFE_MS (30000ms) | the grant ends; the next RUN begin opens the card |
 *
 * A grant never ends a latch: every latch ends it first, and the ARM after
 * a latch needs the card again.  The grant arms nothing by itself; every
 * ARM it takes is the policy's ARM with all of its checks.
 *
 * RCNODE_OP_SRV_GRANT (nsg_go()) is the other way to a grant: the 2s hold on
 * a paired panel, for one run of one port with the set points it was held
 * for.  No card opens for it, at no time:
 *
 * | Event | Result |
 * | --- | --- |
 * | GRANT on a bonded link in APP MODE, the link accepted, no latch, SAFE, its number ahead of the link's last one, every set point within the node's own limits | the grant stands for that number, port, roles, central and set points; a grant before it ends |
 * | GRANT with any of these missing | refused as a whole |
 * | GRANT again with the same bytes while it stands | the run's word: NSG_WORD_MS starts again |
 * | GRANT with the same number and other bytes, or with another number while ARMED | refused, and the standing grant ends |
 * | RUN begin with the number (RCNODE_RUN_GRANTED), no other port on, the set point in force one of the grant's or lower | the ARM goes to the policy; a refusal ends the grant |
 * | RUN begin with a number that has no grant: ended, used, never taken | refused with NODE_SRV_ARM_NO_GRANT, no card |
 * | an ON of another port, a rail ON over a higher set point, a raise to a set point it does not name (nsg_on_ok(), nsg_mv_ok()) | refused; an OFF and a lower set point are always taken |
 * | no GRANT again for NSG_WORD_MS (30000ms), ARMED or SAFE | the grant ends |
 * | an ON, a raise or a THROTTLE of a central after a grant that ended before its run did or was refused, or after a latch on a link that worked by grants | refused until the next grant, an ARM taken or a card's hold; an ACCEPT does not end it |
 * | APP MODE off, or the link no longer a bond | the grant ends |
 * | RUN end, an ARM, an ACCEPT, STOP, PANEL LOST, the link's end, the IOmcu lost | the grant ends as above |
 *
 * A grant of this kind that ends while the node is ARMED, or by a refusal,
 * its missing word or APP MODE, owes every output off (nsg_take_off()).  It is in RAM only: a restart of the node
 * ends it, and a restart of the panel ends the link.  The panel sends the
 * word from its run's own step every 5000ms.  A number is used up by the
 * first GRANT that carries it, taken or not, so a GRANT or a RUN repeated
 * later gets nothing.
 *
 * The node cannot tell the panel from another central with a bond: both
 * hold keys.  The phone app sends no GRANT.
 *
 * An ACCEPT (RCNODE_OP_SRV_ACCEPT, nsg_accept()) accepts the link and ends a
 * latch; it arms nothing and switches nothing on:
 *
 * | The writing link | APP MODE | Result |
 * | --- | --- | --- |
 * | a bond at the write and at the pump, on a node that takes GRANT | on | accepted at once with the checks of the card's hold; short of the IOmcu or of the all-off writes it waits NSG_ACCEPT_MS (2000ms) for them |
 * | the same after a STOP pressed on the node or its stall stop, before the panel's own STOP came | on | the ACCEPT card opens: a person has to answer it |
 * | any other | on or off | the ACCEPT card opens |
 *
 * A link accepted without a hold on the node, by an ACCEPT or by an ARM, is
 * accepted only while it is a bond and APP MODE is on: nsg_bond() ends the
 * acceptance with either, with SAFE and every output off.  A STOP ends every
 * grant and every ACCEPT that waits.
 *
 * An ARM outside a run (RCNODE_OP_SRV_ARM, nsg_arm()) takes no card from
 * a bonded central while APP MODE is on:
 *
 * | The writing link | APP MODE | Result |
 * | --- | --- | --- |
 * | a bond (nbd_bonded(): encrypted, authenticated, keys stored, 16-byte key) at the write and at the pump | on | the ARM goes to the policy at once (node_srv_pol_arm()), with all of its checks; an open card closes (NSA_END_APP) |
 * | a bond | off | the ARM card opens |
 * | no bond: unencrypted, unauthenticated, keys not stored or a shorter key | on or off | the ARM card opens |
 *
 * Such an ARM ends a STOP or PANEL LOST latch as the card's hold does.
 * The policy refuses it while the last KEEPALIVE carries the STOP flag,
 * without a KEEPALIVE in the last NODE_SRV_KA_MS (300ms), without the
 * IOmcu or while the all-off writes are owed; a KEEPALIVE never ends a
 * latch.
 *
 * An OFF pressed on the node (RAIL OFF, PORT OFF, ALL OFF; nsg_off_here())
 * keeps its output off against every central until a person held anew.  The
 * node tells a new hold from a command on its way by the hold's own time: a
 * hold of 2s that began after the press reaches the node 2000ms after it at
 * the soonest, over any link and from a panel of any release.  NSG_OFF_MS
 * (2500ms) is 500ms longer: a hold that ran at the press reaches the node
 * up to that much later over a slow link and by a command sent again.  A
 * panel that ends such a hold itself (ui_hold_node_off()) needs none of it.
 * A hold begun in the 500ms after the press is refused once.
 *
 * | What comes after the press | Result |
 * | --- | --- |
 * | a central's ON of that output within NSG_OFF_MS | refused; later it is taken |
 * | the same while a grant stands that stood at the press, of either kind | refused until the next grant, however long the run goes on |
 * | a new GRANT for that port within NSG_OFF_MS | refused: the row's next port, or a hold from before |
 * | a tunnel command that switches a session's supply on (ntun_powers()) | as the ON |
 * | a raise of the set point while such a grant stands, after RAIL OFF or ALL OFF | refused; a lower one is taken |
 * | the THROTTLE | 0 at once, and each one after it is taken as 0 until an ARM or a grant by a new hold, and then a 0 first |
 * | an ON held on the node's own screen, an OFF, an ARM | taken as before |
 *
 * RAIL OFF and ALL OFF count for the rail, every port and the throttle, PORT
 * OFF for its port and a throttle on it.  The grant itself stands, and the
 * node stays ARMED: the panel ends its run by the count of the presses
 * (RCNODE_SF_OFFS_MASK), without a STOP.
 *
 * The RUN page, whose one control is STOP, does not cover these OFFs before
 * the run switched something on (nsg_shown()).
 *
 * Without a standing grant a raise is taken, also right after the press: it
 * switches nothing on, and the panel puts a set point back that way as it
 * gives a port back.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_ask.h"
#include "node_srv_policy.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief SAFE this long ends the grant, ms. */
#define NSG_SAFE_MS 30000u

/** @brief A panel's grant without the run's word ends after this, ms. */
#define NSG_WORD_MS 30000u

/** @brief Between two ports of a row the node shows the row at most this long,
 *         ms: the panel gives a port back in 30000ms and starts the next one
 *         3000ms later at the latest. */
#define NSG_ROW_MS 40000u

/** @brief The RUN page comes with what a panel's run switches, and at the
 *         latest this long after its grant, ms.  A grant that ends at once,
 *         a hold's for an ON, shows none: its page would cover the OFFs. */
#define NSG_SHOW_MS 500u

/** @brief An ACCEPT waits this long for the IOmcu or the all-off writes, ms. */
#define NSG_ACCEPT_MS 2000u

/** @brief An OFF pressed on the node keeps a central's ON off this long, ms:
 *         the 2000ms hold that enables a voltage, on every screen, and
 *         500ms for the way of one that ran at the press. */
#define NSG_OFF_MS 2500u

/** @brief How a grant ended. */
typedef enum {
    NSG_END_NONE = 0, /**< standing, or none yet */
    NSG_END_RUN,      /**< RUN end from the panel */
    NSG_END_OTHER,    /**< an ARM, ACCEPT or RUN of other roles or another central */
    NSG_END_STOP,     /**< STOP, the STOP flag or a stall stop */
    NSG_END_LINK,     /**< PANEL LOST, the link's end or its acceptance lost */
    NSG_END_IOMCU,    /**< the IOmcu lost */
    NSG_END_REFUSED,  /**< the policy refused a granted ARM */
    NSG_END_SAFE,     /**< SAFE for NSG_SAFE_MS */
    NSG_END_WORD,     /**< a panel's grant: no word for NSG_WORD_MS */
    NSG_END_APP,      /**< a panel's grant: APP MODE off, or no bond any more */
} nsg_end_t;

/** @brief What RCNODE_OP_SRV_GRANT names. */
typedef struct {
    uint16_t run;                  /**< the run's number, not 0 */
    uint16_t roles;                /**< the ARM value */
    uint16_t mv[RCNODE_GRANT_MVS]; /**< the set points, mV, 0 past the last */
    uint8_t  port;                 /**< 1 to RCNODE_SRV_CH */
} nsg_go_t;

/** @brief The grant. */
typedef struct {
    bool     on;       /**< granted */
    uint16_t roles;    /**< the ARM value it covers */
    uint8_t  addr[6];  /**< the central it covers */
    bool     safe;     /**< the policy SAFE since safe_ms */
    uint32_t safe_ms;  /**< when it went SAFE */
    uint32_t arms;     /**< ARMs taken under it without a card */
    uint8_t  last;     /**< nsg_end_t of the last end */
    bool     by_panel; /**< RCNODE_OP_SRV_GRANT gave it: go holds its bounds */
    nsg_go_t go;       /**< them */
    uint32_t word_ms;  /**< the last GRANT that carried it */
    uint32_t on_ms;    /**< the first one */
    bool     began;    /**< it switched something on, or takes a row on */
    uint16_t used;     /**< the highest number that came, 0 none */
    bool     numbered; /**< it came on this link: a number at or behind it is refused */
    bool     off;      /**< a panel's grant ended: nsg_take_off() judges it */
    bool     acc_wait; /**< an ACCEPT without the card waits */
    uint32_t acc_ms;   /**< when it came */
    bool     acc_free; /**< the link is accepted without a hold on the node */
    bool     worked;   /**< a panel's grant was taken on this link */
    bool     shut;     /**< one ended by anything but its run's end, or a latch came
                            since: a central's ON, raise and THROTTLE wait for the next
                            grant, ARM or card */
    bool     row;      /**< its run ended and a port of the same row follows */
    uint8_t  row_port; /**< the port that ended */
    uint32_t row_ms;   /**< when */
    uint16_t off_new;  /**< RCNODE_SPT_RAIL and ports pressed OFF on the node
                            within NSG_OFF_MS */
    uint16_t off_run;  /**< the same, pressed since the standing grant was given */
    uint32_t off_ms[RCNODE_SRV_CH + 1u]; /**< each one's press: the ports, then the rail */
} nsg_t;

/**
 * @brief No grant.
 * @param g The grant.
 */
void nsg_init(nsg_t *g);

/**
 * @brief End a standing grant.
 * @param g   The grant.
 * @param why The end, not NSG_END_NONE.
 * @return true when a grant ended.
 */
bool nsg_end(nsg_t *g, nsg_end_t why);

/**
 * @brief A STOP: the grant ends, the row too, and on a link that worked by
 *        grants a central's ON and raise wait for the next grant, ARM or card.
 * @param g The grant.
 * @return true when a grant ended.
 */
bool nsg_stop(nsg_t *g);

/**
 * @brief RUN end from the panel.
 * @param g      The grant.
 * @param next   A port of the same row follows (RCNODE_RUN_NEXT).
 * @param now_ms The clock, ms.
 * @return true when a grant ended.
 */
bool nsg_run_end(nsg_t *g, bool next, uint32_t now_ms);

/**
 * @brief Take a GRANT's number.  On one link they only go up, 1 after 65535:
 *        one at or behind the last is an old GRANT, however it comes here.
 *        The first of a link is any but the last one's.
 * @param g   The grant.
 * @param run The number.
 * @return true when it is new; false leaves the last one.
 */
bool nsg_number(nsg_t *g, uint16_t run);

/**
 * @brief The policy after its step: every latch, the STOP flag, the link,
 *        the card's acceptance, the IOmcu and NSG_SAFE_MS of SAFE.
 * @param g      The grant.
 * @param p      The policy.
 * @param now_ms The clock, ms.
 * @return The end this step made, NSG_END_NONE when none.
 */
nsg_end_t nsg_step(nsg_t *g, const node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief The bond and APP MODE, before nsg_step(): without both a panel's
 *        grant ends, and an acceptance without a hold on the node with SAFE
 *        and the all-off writes.
 * @param g        The grant.
 * @param p        The policy.
 * @param bonded   The link counts as bonded (nbd_bonded()).
 * @param app_mode APP MODE is on.
 * @return true when a grant or an acceptance ended.
 */
bool nsg_bond(nsg_t *g, node_srv_pol_t *p, bool bonded, bool app_mode);

/** @brief How an ACCEPT went (nsg_accept(), nsg_accept_step()). */
typedef enum {
    NSG_ACC_NONE = 0, /**< none waits */
    NSG_ACC_CARD,     /**< the ACCEPT card opened */
    NSG_ACC_TAKEN,    /**< the link is accepted, no card */
    NSG_ACC_WAITS,    /**< the IOmcu or the all-off writes first */
    NSG_ACC_REFUSED,  /**< not within NSG_ACCEPT_MS, or a STOP */
} nsg_acc_t;

/**
 * @brief An ACCEPT (RCNODE_OP_SRV_ACCEPT); the grant ends.
 * @param g       The grant.
 * @param a       The card.
 * @param p       The policy.
 * @param addr    The central's address.
 * @param free_ok The link was bonded at the write, is now, APP MODE is on and
 *                the node takes GRANT (nsw_can_go()).
 * @param now_ms  The clock, ms.
 * @return How it went.
 */
nsg_acc_t nsg_accept(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                     const uint8_t addr[6], bool free_ok, uint32_t now_ms);

/**
 * @brief An ACCEPT that waits, each pump after nsg_bond().
 * @param g      The grant.
 * @param a      The card.
 * @param p      The policy.
 * @param now_ms The clock, ms.
 * @return How it went; NSG_ACC_NONE while none waits.
 */
nsg_acc_t nsg_accept_step(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                          uint32_t now_ms);

/** @brief How a GRANT went (nsg_go()). */
typedef enum {
    NSG_GO_TAKEN = 0, /**< the grant stands */
    NSG_GO_KEPT,      /**< it stood and stands on: the run's word */
    NSG_GO_REFUSED,   /**< no grant by this one */
} nsg_gone_t;

/**
 * @brief A GRANT (RCNODE_OP_SRV_GRANT).
 * @param g        The grant.
 * @param p        The policy.
 * @param go       What it names.
 * @param addr     The central's address.
 * @param free_ok  The link was bonded at the write, is now, and APP MODE is on.
 * @param mv_ok    The node takes every set point of @p go by its own limits.
 * @param now_ms   The clock, ms.
 * @return How it went.
 */
nsg_gone_t nsg_go(nsg_t *g, const node_srv_pol_t *p, const nsg_go_t *go,
                  const uint8_t addr[6], bool free_ok, bool mv_ok,
                  uint32_t now_ms);

/**
 * @brief A RUN begin that names its grant (RCNODE_RUN_GRANTED): the ARM of
 *        the grant goes to the policy; never a card.
 * @param g        The grant.
 * @param p        The policy.
 * @param run      The number.
 * @param addr     The central's address.
 * @param ports_on POWER's PORT_ON.
 * @param set_mv   The rail's set point in force, mV; 0 not known.
 * @param now_ms   The clock, ms.
 * @return node_srv_pol_arm()'s answer, or NODE_SRV_ARM_NO_GRANT; a refusal is
 *         the policy's arm_why and ends the grant.
 */
node_srv_arm_why_t nsg_run_go(nsg_t *g, node_srv_pol_t *p, uint16_t run,
                              const uint8_t addr[6], uint16_t ports_on,
                              uint16_t set_mv, uint32_t now_ms);

/**
 * @brief Whether a central's ON fits the grant.
 * @param g      The grant.
 * @param what   RCNODE_SPT_RAIL and port bits.
 * @param set_mv The rail's set point in force, mV; 0 not known.
 * @return true when it does, or while no panel's grant stands.
 */
bool nsg_on_ok(const nsg_t *g, uint16_t what, uint16_t set_mv);

/**
 * @brief An OFF pressed on the node.
 * @param g     The grant.
 * @param p     The policy, whose THROTTLE goes to 0 and stays there.
 * @param what  RCNODE_SPT_RAIL, which stands for every port too, and port bits.
 * @param thr   The ports a throttle drives (nthr_bound()).
 * @param at_ms When it was pressed, ms.
 */
void nsg_off_here(nsg_t *g, node_srv_pol_t *p, uint16_t what, uint16_t thr,
                  uint32_t at_ms);

/**
 * @brief Whether an OFF pressed on the node keeps an output off against a
 *        central.
 * @param g    The grant.
 * @param what RCNODE_SPT_RAIL and port bits.
 * @return true for one of them.
 */
bool nsg_off_keeps(const nsg_t *g, uint16_t what);

/**
 * @brief Whether a raise to @p mv fits the grant, and no RAIL OFF pressed on
 *        the node since a grant was given that still stands.
 * @param g  The grant.
 * @param mv The set point, mV.
 * @return true when the grant names it, or while no panel's grant stands.
 */
bool nsg_mv_ok(const nsg_t *g, uint16_t mv);

/**
 * @brief A central's ON was taken: under a panel's grant its run began.
 * @param g The grant.
 */
void nsg_began(nsg_t *g);

/**
 * @brief The port the RUN page shows.  A panel's grant shows it from the
 *        first ON or ARM taken under it, or NSG_SHOW_MS after it came; one
 *        that takes a row on, at once.  Until then the page under it stays,
 *        and its OFFs act.
 * @param g      The grant.
 * @param now_ms The clock, ms.
 * @param next   Set while the page stands between two ports of a row: the
 *               port is the last one's.
 * @return 1 to RCNODE_SRV_CH; 0 for no page.
 */
uint8_t nsg_shown(const nsg_t *g, uint32_t now_ms, bool *next);

/**
 * @brief Whether a central's THROTTLE fits: refused after a grant that ended
 *        before its run did, until the next grant, ARM or card.
 * @param g The grant.
 * @return true when a central's THROTTLE fits.
 */
bool nsg_thr_ok(const nsg_t *g);

/**
 * @brief Whether a panel's grant ended with every output owed off: while
 *        ARMED, or by a refusal, its missing word or APP MODE.  True once
 *        an end.
 * @param g The grant.
 * @param p The policy.
 * @return true when a panel's grant ended with every output owed off.
 */
bool nsg_take_off(nsg_t *g, const node_srv_pol_t *p);

/**
 * @brief A RUN begin: with the grant of this central and roles the ARM
 *        goes to the policy; else the grant ends and the RUN card opens.
 *        The policy's arm_why is cleared (node_srv_pol_arm_asked()), and
 *        set to the refusal when the policy refuses.
 * @param g      The grant.
 * @param a      The card.
 * @param p      The policy.
 * @param roles  The ARM value, not 0.
 * @param addr   The central's address; NULL gives zeros.
 * @param now_ms The clock, ms.
 * @param carded Set true when the card opened, false when the grant took
 *               it; may be NULL.
 * @return node_srv_pol_arm()'s answer for a granted ARM; NODE_SRV_ARM_OK
 *         when the card opened.
 */
node_srv_arm_why_t nsg_run(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                           uint16_t roles, const uint8_t addr[6],
                           uint32_t now_ms, bool *carded);

/** @brief How an ARM outside a run went (nsg_arm()). */
typedef enum {
    NSG_ARM_CARD = 0, /**< the ARM card opened: no bond, or APP MODE off */
    NSG_ARM_TAKEN,    /**< a bond in APP MODE: the policy took the ARM */
    NSG_ARM_REFUSED,  /**< a bond in APP MODE: the policy refused it */
} nsg_arm_t;

/**
 * @brief An ARM outside a run (RCNODE_OP_SRV_ARM): the grant ends; a
 *        bonded central in APP MODE arms without the card, every other
 *        opens the ARM card.  The policy's arm_why is cleared
 *        (node_srv_pol_arm_asked()), and set to the refusal when the
 *        policy refuses.
 * @param g        The grant.
 * @param a        The card.
 * @param p        The policy.
 * @param roles    The ARM value.
 * @param addr     The central's address; NULL gives zeros.
 * @param bonded   The writing link is a bond (nbd_bonded()), as the node
 *                 judged it from its own link state, never from a field
 *                 the central sends.
 * @param app_mode APP MODE is on.
 * @param now_ms   The clock, ms.
 * @param why      Receives node_srv_pol_arm()'s answer; NODE_SRV_ARM_OK
 *                 when the card opened.  May be NULL.
 * @return How it went.
 */
nsg_arm_t nsg_arm(nsg_t *g, nsa_t *a, node_srv_pol_t *p, uint16_t roles,
                  const uint8_t addr[6], bool bonded, bool app_mode,
                  uint32_t now_ms, node_srv_arm_why_t *why);

/**
 * @brief The 2s hold on card seq (node_srv_ask_confirm()); a RUN card
 *        whose ARM the policy takes grants the run.  A refusal is set as
 *        the policy's arm_why (node_srv_pol_arm_failed()).
 * @param g      The grant.
 * @param a      The card.
 * @param p      The policy.
 * @param seq    The card the hold started on.
 * @param now_ms The clock, ms.
 * @return node_srv_ask_confirm()'s answer.
 */
node_srv_arm_why_t nsg_hold(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                            uint8_t seq, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
