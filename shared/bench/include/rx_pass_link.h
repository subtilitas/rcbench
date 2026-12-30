/**
 * @file
 * @brief The panel's end of RX_PASS (docs/LinkRx.md): the master switch of the
 *        pass-through of a bus receiver to the PWM outputs, the map of bank
 *        channels, the status read every 100ms and the line held without the
 *        RECEIVER screen.
 *
 * The user's taps are commands (rx_pass_cmd_on(), rx_pass_cmd_off()); the map
 * is a level (rx_pass_map_post()).  rx_pass_link_service() runs every pass of
 * the control task and, in at most RXP_LINK_PASS_MAX exchanges:
 *
 *  - reads RX_PASS, 26 registers, every 100ms while the pass-through is
 *    asked for or runs, every 500ms otherwise;
 *  - while a screen lists the driven outputs and ENABLE reads 1, reads the
 *    pulse endpoints of the bank's mapped channels (CHAN_CFG for 1 to 8,
 *    CHAN_CFG_HI for 9 to 16) at once, at once after the bench armed (an ARM
 *    writes them before it lands) and then every 500ms;
 *  - writes the map to the IOmcu a frame of 4 registers at a time while the
 *    bank is SAFE, whenever the IOmcu's map differs from the panel's, also with
 *    the pass-through off: an IOmcu that restarted gets it again;
 *  - after ON, waits for the receiver line (rx_link.h) to listen on the asked
 *    port and bus, for at most RXP_LINK_OPEN_MS, then writes ENABLE 1;
 *  - writes ENABLE 0 at once after OFF, in the pass that sees it.
 *
 * The module drops the ask itself when the IOmcu cuts the pass-through (STOP,
 * ABORT, CLOSE, a stop edge, a lost heartbeat or link: ENABLE reads 0 with
 * FLAGS bit 2), when ENABLE 1 is refused, when the line does not listen in
 * time, when the panel's own stop edge comes and when the link goes down: the
 * way back is a new tap.  Nothing is kept across a restart of either end.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RX_PASS_LINK_H
#define RCBENCH_RX_PASS_LINK_H

#include <stdbool.h>
#include <stdint.h>

#include "link_pages_rx.h"
#include "rx_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The protocol minor whose IOmcu has the page. */
#define RXP_LINK_MINOR LINK_MINOR_RX_PASS
/** @brief The protocol minor whose page decodes the PPM bus. */
#define RXP_LINK_MINOR_PPM LINK_MINOR_RX_PASS_PPM
/** @brief The protocol minor whose page decodes the CRSF bus. */
#define RXP_LINK_MINOR_CRSF LINK_MINOR_RX_PASS_CRSF
/** @brief RX_PASS is read this often while it is asked for or runs, ms. */
#define RXP_LINK_STATUS_MS 100u
/** @brief RX_PASS is read this often otherwise, ms. */
#define RXP_LINK_IDLE_MS 500u
/** @brief The pulse endpoints are read this often while a screen lists the
 *         driven outputs, ms. */
#define RXP_LINK_ENDS_MS 500u
/** @brief The line has to listen this soon after ON, ms. */
#define RXP_LINK_OPEN_MS 3000u
/** @brief A map frame the IOmcu answered BUSY is sent again after this, ms. */
#define RXP_LINK_BUSY_MS 1000u
/** @brief Exchanges one rx_pass_link_service() call makes at most. */
#define RXP_LINK_PASS_MAX 4u
/** @brief Exchanges without an answer, in a row, that take the link down. */
#define RXP_LINK_RETRIES 3u
/** @brief Pages the endpoints come from: CHAN_CFG and CHAN_CFG_HI. */
#define RXP_LINK_ENDS_PAGES 2u

/** @brief Why the master switch went off by itself, or why it is off. */
typedef enum {
    RXP_R_NONE = 0, /**< nothing: off by the user's tap, or never on         */
    RXP_R_LINE,     /**< the line did not listen on the asked port and bus
                         within RXP_LINK_OPEN_MS                             */
    RXP_R_ARMED,    /**< ON with the bank ARMED, or ENABLE 1 refused for it   */
    RXP_R_REFUSED,  /**< ON on a bus the IOmcu does not decode, or ENABLE 1
                         refused for the line or the bus                    */
    RXP_R_CUT,      /**< the IOmcu cut it: a stop, a CLOSE, a lost link      */
    RXP_R_STOP,     /**< the panel's own stop                                */
    RXP_R_LINK,     /**< the link went down                                  */
    RXP_R_MAP,      /**< the IOmcu refused a frame of the map                */
    RXP_R_NO_PAGE,  /**< ON with an IOmcu that has no RX_PASS page (before
                         4.55, or without LINK_CAP_RECEIVER): refused at once */
    RXP_R_BUS,      /**< the line's configuration changed under it (OPEN,
                         CLOSE or REFORMAT of RX_CTL, LINK_RP_F_BUS): ON asks
                         again for the bus the line then carries          */
    RXP_R_SCALE,    /**< the S.BUS scale changed under it, or the IOmcu runs
                         another scale than the one asked: ON asks again    */
    RXP_R_PPM_OLD,  /**< ON on the PPM bus with an IOmcu that has the page
                         but not PPM in it (before 4.58): refused at once,
                         nothing is written                                 */
    RXP_R_CRSF_OLD, /**< ON on the CRSF bus with an IOmcu that has the page
                         but not CRSF in it (before 4.60): the same         */
    RXP_R_NO_BUS,   /**< ON with AUTO chosen and no bus found yet
                         (RXBUS_AUTO_ASK): refused at once                  */
    RXP_R_CLEAR,    /**< the ask was still waiting as a CLEAR was written:
                         not taken, nothing is enabled                      */
    RXP_R_UNREAD,   /**< no reading of the outputs came within
                         RXP_LINK_OPEN_MS: the map has no binding           */
    RXP_R_COUNT     /**< reasons                                             */
} rxp_reason_t;

/** @brief What a screen draws of the pass-through. */
typedef struct {
    bool     up;        /**< an IOmcu answers                              */
    bool     has_page;  /**< and has RX_PASS (4.55, LINK_CAP_RECEIVER)     */
    bool     known;     /**< RX_PASS was read since the link came up       */
    bool     want_on;   /**< the user asked for it and no end has cut it   */
    bool     enabled;   /**< the IOmcu says ENABLE 1                       */
    uint8_t  state;     /**< the IOmcu's link_rxp_state_t; OFF when not enabled */
    uint8_t  reason;    /**< an rxp_reason_t                               */
    uint8_t  nch;       /**< channels in the newest good frame             */
    uint16_t flags;     /**< LINK_RP_F_*                                   */
    uint16_t frames;    /**< good frames since ENABLE, modulo 65536        */
    uint16_t bad;       /**< frames dropped since ENABLE                   */
    uint16_t age_ms;    /**< ms since the last good frame; 65535 for none  */
    uint16_t fed;       /**< bit k: bank channel k+1 is mapped (IOmcu)     */
    uint16_t pulsing;   /**< bit k: it carries the receiver's value        */
    uint16_t map[LINK_RP_CHANNELS]; /**< the IOmcu's MAP                   */
    uint8_t  bus;       /**< the bus the IOmcu decodes; 0xFF when off      */
    uint16_t min_us[LINK_RP_CHANNELS]; /**< the pulse output k renders the
                                            command 0 as, us; 0 while not
                                            read (rx_pass_ends_post())     */
    uint16_t max_us[LINK_RP_CHANNELS]; /**< and the command OUT_SPAN       */
    bool     map_refused; /**< the IOmcu refused a map frame               */
    bool     scale_old; /**< the IOmcu has the page but not the scale (before
                             4.56) and the scale the panel holds is not
                             FUTABA: the IOmcu decodes FUTABA            */
    bool     ppm_old;   /**< the IOmcu has the page but its RX_PASS does not
                             decode PPM (before 4.58): an ON on that bus is
                             refused and nothing is written              */
    bool     crsf_old;  /**< the same for CRSF (before 4.60)             */
    bool     armed;     /**< the bench was ARMED at the last service call:
                             ENABLE 1 and map changes wait for SAFE       */
    bool     armed_own; /**< the bench is ARMED and the receiver asked the
                             arm in force (ARMING_OWNER_RECEIVER)         */
    uint16_t map_diff;  /**< bit k: the IOmcu's MAP entry of output k is not
                             the panel's (written and refused, or not yet
                             written or read back); 0xFFFF while the page
                             is not read                               */
    uint16_t fed_may;     /**< the outputs it may be feeding, as the panel
                             believes (bit k, output k): from an ENABLE 1
                             sent until a read after it says ENABLE 0 or
                             not fed; the SERVO gate counts them as fed     */
    bool     unconfirmed; /**< the IOmcu has the page and the panel does not
                             know ENABLE is 0: no read answered since the
                             link came up or since three went unanswered,
                             an OFF is owed, or ON is not yet read back; the
                             IOmcu may be feeding outputs               */
} rx_pass_feed_t;

/** @brief The module's state.  Control task only. */
typedef struct {
    bool     up;           /**< an IOmcu answers                           */
    bool     has_page;     /**< it has the page                            */
    bool     known;        /**< RX_PASS was read since the link came up    */
    bool     polled;       /**< status_ms means something                  */
    bool     poll_now;     /**< a status read is owed at once              */
    bool     want_on;      /**< the user asked and nothing cut it          */
    bool     want_ends;    /**< a screen lists the driven outputs          */
    uint8_t  ends_read;    /**< bit p: endpoint page p was asked since the
                                list was shown, ENABLE read 1 and the bench
                                last changed between SAFE and ARMED        */
    bool     ends_armed;   /**< the bench was ARMED when they were asked   */
    bool     scale_ok;     /**< the IOmcu takes the scale (4.56 or later)  */
    bool     ppm_ok;       /**< its page decodes PPM (4.58 or later)       */
    bool     crsf_ok;      /**< and CRSF (4.60 or later)                   */
    uint8_t  scale;        /**< the S.BUS scale the panel holds, an
                                sbus_scale_t                                 */
    uint8_t  on_scale;     /**< the scale the ask was taken with: the scale
                                for its bus, 0 unless S.BUS                  */
    bool     ran;          /**< ENABLE read 1 since the ask                */
    bool     en_sent;      /**< an ENABLE 1 was sent since the ask: it ends
                                that ask when a status then reads ENABLE 0  */
    /**
     * @brief What the panel believes about the IOmcu, apart from the user's
     *        ask: it may have ENABLE 1.  Set by the first ENABLE 1 sent
     *        (answered or not), by a status that reads 1 and by an OFF; cleared
     *        only by a status or an acknowledged write that shows ENABLE 0,
     *        and by a lost link.  No ask, replacement or end of an ask
     *        clears it.  An ENABLE 0 is owed while the ask is not ON and this
     *        is set.
     */
    bool     may_on;
    /**
     * @brief The outputs the IOmcu may be feeding (bit k, output k): the
     *        belief behind rx_pass_link_servo_block(), not the last read.  An
     *        ENABLE 1 sent, and a map frame sent while the IOmcu may be
     *        enabled, add the mapped outputs, answered or not.  Only a status
     *        read after that, which reads ENABLE 0 (none) or ENABLE 1 (the
     *        outputs it reports fed), sets it; an acknowledgement, a read
     *        that fails, a cached read from before and a lost link never
     *        clear it.
     */
    uint16_t fed_may;
    /** @brief The panel's count of STOPs; without one no ON is taken. */
    uint32_t (*stop_count)(void);
    uint32_t on_gen;       /**< stop_count() when the ON was accepted       */
    bool     off_tried;    /**< off_ms means something                     */
    uint32_t off_ms;       /**< when an ENABLE 0 was last tried             */
    uint8_t  reason;       /**< an rxp_reason_t                            */
    uint8_t  tries;        /**< exchanges unanswered in a row              */
    uint8_t  port;         /**< the programming port ON asked for          */
    uint8_t  bus;          /**< the bus it asked for, an rxbus_id_t        */
    uint32_t ask_ms;       /**< when ON was taken                          */
    uint32_t status_ms;    /**< when RX_PASS was last read                 */
    uint32_t ends_ms[RXP_LINK_ENDS_PAGES]; /**< when each endpoint page was
                                last asked                                 */
    uint16_t min_us[LINK_RP_CHANNELS]; /**< the endpoints as last read; 0
                                for none                                   */
    uint16_t max_us[LINK_RP_CHANNELS]; /**< and the upper ones             */
    uint32_t busy_ms;      /**< when a map frame was answered BUSY         */
    bool     busy;         /**< busy_ms means something                    */
    bool     map_refused;  /**< a map frame was refused for its values     */
    bool     armed;        /**< the bench was ARMED at the last call      */
    bool     own;          /**< the arm in force is the receiver's        */
    uint32_t bind_no;      /**< the number of the binding the IOmcu holds as
                                last read or written; not 0                  */
    uint32_t map_no;       /**< the binding want_map is of; 0 while the
                                screens move it                             */
    uint16_t want_map[LINK_RP_CHANNELS];    /**< the panel's map           */
    uint16_t refused_map[LINK_RP_CHANNELS]; /**< the map the IOmcu refused */
    uint16_t regs[LINK_RP_COUNT];           /**< RX_PASS as last read      */
    uint32_t now_ms;       /**< the time of the last service call          */
} rx_pass_link_t;

/**
 * @brief Clears the module.
 * @param l The module.
 */
void rx_pass_link_init(rx_pass_link_t *l);

/**
 * @brief Tells it an IOmcu answered the identity read.
 * @param l     The module.
 * @param minor The IOmcu's protocol minor.
 * @param caps  Its IDENTITY capability bitmap; the page needs
 *              LINK_CAP_RECEIVER and a minor of RXP_LINK_MINOR or more.
 */
void rx_pass_link_came_up(rx_pass_link_t *l, uint16_t minor, uint16_t caps);

/**
 * @brief The S.BUS scale the panel holds (the setting sbus_in_scale), every
 *        pass.
 *
 * It is the scale an ON is taken with, for an S.BUS bus.  Against an IOmcu of
 * 4.56 or later a change while the ask stands ends it at once with the reason
 * RXP_R_SCALE and owes ENABLE 0, so the IOmcu never decodes in a scale other
 * than the one the screen shows beyond the pass that sees the change; the way
 * back is a tap.  An IOmcu before 4.56 decodes FUTABA whatever is held and is
 * sent no scale bit (rx_pass_feed_t.scale_old).
 *
 * @param l     The module.
 * @param scale An sbus_scale_t; a value past SBUS_SCALE_COUNT is FUTABA.
 */
void rx_pass_link_set_scale(rx_pass_link_t *l, unsigned scale);

/**
 * @brief Tells it the link is gone: the ask ends with the reason RXP_R_LINK
 *        when it stood.
 * @param l The module.
 */
void rx_pass_link_lost(rx_pass_link_t *l);

/**
 * @brief Whether an ARM of the pass-through's outputs may be applied now:
 *        the link is up, the pass-through is asked for and enabled, and no
 *        ENABLE 0 is owed.  The control side asks it when the ARM is applied,
 *        so an ARM that raced an OFF arms nothing the receiver does not feed.
 * @param l The module.
 * @return true when the ARM may go.
 */
bool rx_pass_link_arm_ok(const rx_pass_link_t *l);

/**
 * @brief Whether the panel does not know the IOmcu's ENABLE is 0.
 * @param l The module.
 * @return true for no read since link-up or since three went unanswered, an
 *         OFF still owed, or ON asked and not yet read back as enabled; the
 *         IOmcu must have the page and the link be up.
 */
bool rx_pass_link_unconfirmed(const rx_pass_link_t *l);

/**
 * @brief The outputs whose MAP entry on the IOmcu is not the one the panel
 *        wants: written and refused (a frame is refused whole), not yet
 *        written, or written and not yet read back.
 * @param l The module.
 * @return Bit k for output k; 0xFFFF while the page is not read or the map is
 *         not of the binding the IOmcu holds (rx_pass_link_rebound()); 0 for
 *         NULL.
 */
uint16_t rx_pass_link_map_diff(const rx_pass_link_t *l);

/**
 * @brief Whether an ARM of anything but the pass-through's outputs must wait
 *        or be refused: the IOmcu has the page and either feeds outputs
 *        (ENABLE 1 with a channel mapped) or the panel does not know it does
 *        not (see rx_pass_feed_t.unconfirmed).  Fails closed until a read
 *        says ENABLE 0, or the page is absent or the link is down.
 *
 *        The control task asks it where the ARM is applied.
 * @param l The module.
 * @return true while the surface role must not be armed from SERVO.
 */
bool rx_pass_link_servo_block(const rx_pass_link_t *l);

/**
 * @brief The panel's own arming state, every pass, with the link up or
 *        down: the feed's `armed` (the screens' lock on the map and on ON)
 *        follows it, so a link lost while ARMED does not leave the map
 *        locked after the panel went SAFE.  rx_pass_link_service() sets it
 *        too, from its @c safe argument.
 * @param l     The module.
 * @param armed Whether the panel's bench is armed.
 */
void rx_pass_link_set_armed(rx_pass_link_t *l, bool armed);

/**
 * @brief Whether the arm in force or waiting is the receiver's
 *        (arming_owner() is ARMING_OWNER_RECEIVER), for the feed's
 *        `armed_own`.
 * @param l   The module.
 * @param own true when it is.
 */
void rx_pass_link_set_owner(rx_pass_link_t *l, bool own);

/**
 * @brief The panel's own stop (a press, an error): the ask ends at once with
 *        the reason RXP_R_STOP.  The IOmcu's end is stopped by rx_link_stop().
 * @param l The module.
 */
void rx_pass_link_stop(rx_pass_link_t *l);

/**
 * @brief An error of the panel: an ON that still waits for its line, its map
 *        or its ENABLE ends as rx_pass_link_stop() ends it.  A pass-through
 *        read on stays on: its outputs are SAFE and need an ARM of their
 *        own.
 * @param l The module; NULL does nothing.
 */
void rx_pass_link_error(rx_pass_link_t *l);

/**
 * @brief Where the count of the panel's STOPs is read.  An ON records the
 *        count it was accepted under; an ENABLE 1 and the ask for the line
 *        need the count to be the same when they are decided and when they
 *        are sent, so no point at which a stop is sampled can let an ON
 *        outlive one.
 *
 * @param l     The module.
 * @param count The count, which only grows.  Without one an ON is refused
 *              with RXP_R_REFUSED and no ENABLE 1 is written.
 */
void rx_pass_link_set_stop_source(rx_pass_link_t *l, uint32_t (*count)(void));

/**
 * @brief A CLEAR is about to be written (start_clear_write()): an ask that
 *        ENABLE does not read 1 for ends with RXP_R_CLEAR.  The IOmcu
 *        refuses the receiver line in its failsafe, so such an ask may be
 *        waiting for nothing but the CLEAR.  A pass-through that runs stays.
 * @param l The module; nothing for NULL.
 */
void rx_pass_link_clearing(rx_pass_link_t *l);

/**
 * @brief Ends an ON that a STOP has passed since it was accepted, with the
 *        reason RXP_R_STOP; an ENABLE 0 is owed as the module's `may_on` says.
 *        Nothing is done for no ON, or one the count has not passed.
 *
 * @param l The module.
 * @return true when an ON was ended.
 */
bool rx_pass_link_check_stop(rx_pass_link_t *l);

/**
 * @brief Takes a command and the map from the screens, once a pass.
 * @param l      The module.
 * @param cmd    0 none, 1 ON, 2 OFF: see rx_pass_cmd_poll().  An ON with no
 *               link, or with an IOmcu that has no page, is refused at once:
 *               no ask stands, the reason says why, and the line is not
 *               held for it.
 * @param port   The port of an ON.
 * @param bus    The bus of an ON, an rxbus_id_t; RXBUS_AUTO_ASK while AUTO has
 *               found none, which is refused (RXP_R_NO_BUS).
 * @param map    The panel's map, LINK_RP_CHANNELS registers (LINK_RP_MAP_CH
 *               and LINK_RP_MAP_REVERSE); NULL leaves it.
 * @param want_ends true while a screen lists the driven outputs.
 * @param now_ms The time, ms.
 */
void rx_pass_link_ask(rx_pass_link_t *l, unsigned cmd, uint8_t port,
                      uint8_t bus, const uint16_t *map, bool want_ends,
                      uint32_t now_ms);

/**
 * @brief The outputs' binding is another one from here, or was read anew: the
 *        map waits for the screens to follow it.
 *
 * An entry of the map is a bank channel, and a binding counts the channels.
 * Until the screens post the number this returns (rx_pass_map_of_post())
 * no frame of the map and no ENABLE 1 is written and no ARM of the pass-through
 * is taken: the IOmcu never drives an output by a map of another binding.  A
 * pass-through that runs stays enabled; a binding changes on a SAFE bank
 * alone, whose outputs carry no pulse.  An ON that waits longer than
 * RXP_LINK_OPEN_MS ends with RXP_R_UNREAD.  A map the IOmcu refused is offered
 * again.
 *
 * The control task calls it before it writes a binding and with every reading.
 * A module waits from rx_pass_link_init() on.
 * @param l The module.
 * @return The number, not 0.
 */
uint32_t rx_pass_link_rebound(rx_pass_link_t *l);

/**
 * @brief The control task's read of the map with the number of the binding it
 *        is of: rx_pass_map_poll() for rx_pass_link_ask(), whole or marked as
 *        of none when the screens move it meanwhile.
 * @param l   The module.
 * @param map Receives LINK_RP_CHANNELS registers.
 */
void rx_pass_link_take(rx_pass_link_t *l, uint16_t *map);

/**
 * @brief Whether the pass-through needs the receiver line open: it is asked
 *        for or runs.
 * @param l The module.
 * @return true from ON until the ask ends.
 */
bool rx_pass_link_wants_line(const rx_pass_link_t *l);

/**
 * @brief The control task's call: up to RXP_LINK_PASS_MAX exchanges.
 * @param l        The module.
 * @param now_ms   The time, ms, wrapping.
 * @param safe     The bench is SAFE: no role armed.
 * @param line_run The receiver line listens on the port and bus that were
 *                 asked (rx_link_running()).
 * @param xchg     The exchange (rx_link.h).
 * @param ctx      Its context.
 * @return The exchanges made.
 */
unsigned rx_pass_link_service(rx_pass_link_t *l, uint32_t now_ms, bool safe,
                              bool line_run, rx_link_xchg_fn xchg, void *ctx);

/**
 * @brief The exchange an OFF owes: ENABLE 0, first in the pass.
 *
 * An OFF is owed from the user's tap, or from the end of an ask that may have
 * ENABLE 1 on the IOmcu (an ENABLE 1 was sent), until a write of ENABLE 0 is
 * acknowledged or a read says 0.  The cached status does not decide: after
 * three lost replies the page is unknown, and unknown means it may be on.  An
 * unanswered ENABLE 0 is tried again in the next pass (one try for each
 * millisecond of @p now_ms).
 *
 * The control task calls it before any other exchange of the pass, so a
 * status read or another page's exchange that waits for a lost answer
 * (LINK_HOST_TIMEOUT_MS) never holds an OFF back.  Nothing is sent when no
 * OFF is owed; rx_pass_link_service() also calls it first.
 *
 * @param l      The module.
 * @param now_ms The time, ms, wrapping.
 * @param xchg   The exchange.
 * @param ctx    Its context.
 * @return The exchanges made, 0 or 1.
 */
unsigned rx_pass_link_urgent(rx_pass_link_t *l, uint32_t now_ms,
                             rx_link_xchg_fn xchg, void *ctx);

/**
 * @brief What a screen draws.
 * @param l   The module.
 * @param out Receives it.
 */
void rx_pass_link_feed(const rx_pass_link_t *l, rx_pass_feed_t *out);

/* --------------------------------------------- from the screens to the task */

/**
 * @brief ON, from a screen's tap: the pass-through is asked for on the port
 *        and bus the receiver line is opened with.
 *
 * @param port The programming port, 0 to 3.
 * @param bus  The bus, an rxbus_id_t, or RXBUS_AUTO_ASK for none found.
 */
void rx_pass_cmd_on(uint8_t port, uint8_t bus);

/** @brief OFF, from a screen's tap; acts in the control task's next pass. */
void rx_pass_cmd_off(void);

/**
 * @brief The control task's read of the command: each tap is taken once.
 * @param port Receives the port of an ON, if not NULL.
 * @param bus  Receives its bus, if not NULL.
 * @return 0 none, 1 ON, 2 OFF; a later command replaces an earlier one that
 *         was not taken.
 */
unsigned rx_pass_cmd_poll(uint8_t *port, uint8_t *bus);

/**
 * @brief A screen lists the driven outputs: the pulse endpoints of the mapped
 *        ones are read while it asks, every RXP_LINK_ENDS_MS.
 *
 * @param on true while the list is shown.
 */
void rx_pass_ends_post(bool on);

/**
 * @brief The control task's read of the ask for the endpoints.
 *
 * @return true while a screen lists the driven outputs.
 */
bool rx_pass_ends_poll(void);

/**
 * @brief The map, from the screens: one register for each of the bank's
 *        channels 1 to 16.
 *
 * @param map LINK_RP_CHANNELS registers.
 */
void rx_pass_map_post(const uint16_t *map);

/**
 * @brief One entry of the map.
 *
 * @param k     The bank channel, 0 to 15.
 * @param entry LINK_RP_MAP_CH and LINK_RP_MAP_REVERSE.
 */
void rx_pass_map_set(unsigned k, uint16_t entry);

/**
 * @brief The binding the posted map is of; the UI task posts 0 before it moves
 *        entries and the reading's number after.
 *
 * @param number rx_pass_link_rebound()'s; 0 for a map on the move.
 */
void rx_pass_map_of_post(uint32_t number);

/**
 * @brief The control task's read of the map.
 *
 * @param map Receives LINK_RP_CHANNELS registers.
 */
void rx_pass_map_poll(uint16_t *map);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RX_PASS_LINK_H */
