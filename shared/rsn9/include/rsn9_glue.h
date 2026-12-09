/**
 * @file
 * @brief Board 4's POWER page, rail controller and programming sessions
 *        wired together: every decision of the IOmcu's rsn9 image
 *        (firmware/iomcu/src/iomcu_rsn9.c), which only reads the pins,
 *        pages and sessions into it and drives what it decides.  The host
 *        suite runs the same code against the board model.
 *
 * The page keeps board 3's rules for registers 0 to 5 (power_page.h) and
 * drives the controller (rsn9_rail.h): RAIL at RAIL_MV, each port of
 * PORT_ON with a switch, only changes passed on.  A controller failure
 * while the page asks for the rail trips the page.  Once the port check
 * has found switches, FITTED is the ports it found.  The controller's BEC
 * check feeds the page's BEC bits as it reads them.  After a session's
 * own OFF of the port it holds (the switch seen open), the session's next
 * ON of it waits until a reading settled after that OFF is under
 * RSN9_BEC_MV, then runs the usual wait; without one within
 * RSN9_GLUE_DISCHARGE_MS of the OFF it is refused with REASON PORT STILL
 * LIVE.  A programming session's supply is the
 * converter through its output's switch (rsn9_prog.h).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_GLUE_H
#define RSN9_GLUE_H

#include <stdbool.h>
#include <stdint.h>

#include "out_bind.h"
#include "outputs.h"
#include "power_page.h"
#include "prog_port.h"
#include "prog_rail.h"
#include "rsn9_rail.h"
#include "rsn9_prog.h"
#include "supply_page.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Board 4's state. */
typedef struct {
    power_page_t  pg;        /**< POWER registers 0 to 5                 */
    rsn9_rail_t   ctl;       /**< the rail controller                    */
    prog_rail_t   rail;      /**< the programming session on the rail    */
    uint16_t      set_mv;    /**< RAIL_MV                                */
    bool          req_on;    /**< the rail as last asked of the controller */
    uint16_t      req_mv;    /**< the set point as last asked of it      */
    uint16_t      req_ports; /**< the ports as last asked of it          */
    rsn9_reason_t kept;      /**< REASON, kept until a RAIL 1 is taken   */
    bool          off_owed;  /**< an OFF during F8, judged when F8 ends  */
    uint16_t      samples;   /**< the controller's steps: RAIL readings  */
    bool          started;   /**< the session's ON started the rail, and
                                  that start runs                        */
    uint32_t      step_ms;   /**< the controller's last step, ms         */
    bool          chip_refused; /**< a chip before A4: no rail          */
    int           dis_k;     /**< the port waiting for its discharge
                                  after the session's own OFF, or
                                  PROG_RAIL_NO_PORT                       */
    uint32_t      dis_t0;    /**< when its switch opened, ms             */
    bool          dis_live;  /**< the wait ended without a settled reading
                                  under RSN9_BEC_MV: ONs refused           */
} rsn9_glue_t;

/** @brief After a session's own OFF of its port, a settled reading under
 *         RSN9_BEC_MV must come within this long of the switch opening, ms;
 *         else the session's ON is refused (REASON PORT STILL LIVE). */
#define RSN9_GLUE_DISCHARGE_MS 3000u

/** @brief What the firmware reads for one call, around the session. */
typedef struct {
    const supply_page_t *sp;  /**< the SUPPLY page                       */
    bool     beat_ok;         /**< safety_gate_supply_ok()               */
    uint16_t throttle;        /**< power_throttle(): bit k a throttle    */
    uint16_t active;          /**< rsn9_glue_active()                    */
    int      k;               /**< rsn9_glue_session_port()              */
    bool     esc_held;        /**< ESC wire or YGE holds its target      */
    bool     held;            /**< a session holds its output's supply   */
    bool     writing;         /**< it writes to its target's memory      */
} rsn9_glue_in_t;

/**
 * @brief The state at boot: the controller on @p hw, the page from its
 *        SW_FITTED, no session.
 *
 * @param g            The state, overwritten.
 * @param hw           The board; kept by pointer.
 * @param chip_refused A chip before A4: the page and the rail stay off.
 */
void rsn9_glue_init(rsn9_glue_t *g, const rsn9_hw_t *hw, bool chip_refused);

/**
 * @brief The output a pin is.
 *
 * @param roles The board's roles.
 * @param pin   The GPIO.
 * @return      0 to 8, or PROG_RAIL_NO_PORT.
 */
int rsn9_glue_out_of(const outbind_roles_t *roles, unsigned pin);

/**
 * @brief The ports whose channel is active: an OUTPUTS slot, or a
 *        programming port with a function, bound to the port's pin, or a
 *        channel on PASS-THROUGH.
 *
 * @param o     OUTPUTS.
 * @param pp    The programming ports.
 * @param roles The board's roles.
 * @param thru  The channels on PASS-THROUGH.
 * @return      Bit k for port k.
 */
uint16_t rsn9_glue_active(const outputs_t *o, const prog_port_t *pp,
                          const outbind_roles_t *roles, uint16_t thru);

/**
 * @brief The session's output: the first programming port a KST, HITEC or
 *        YGE_PROG session holds, by its pin; else the ESC wire target's
 *        pin; else the pin a page last asked for.
 *
 * @param pp       The programming ports.
 * @param ports    How many.
 * @param quiet    Bit q: a session holds programming port q.
 * @param esc_pins The ESC wire target's pin while the page is held
 *                 (esc_port_target_pins(); STOPPING and NOT_BACK too).
 * @param asked_k  The output last asked for (rsn9_glue_out_of()).
 * @param roles    The board's roles.
 * @return         0 to 8, or PROG_RAIL_NO_PORT.
 */
int rsn9_glue_session_port(const prog_port_t *pp, uint8_t ports,
                           uint8_t quiet, uint64_t esc_pins, int asked_k,
                           const outbind_roles_t *roles);

/**
 * @brief Board 4's side of a session as the session's rules read it: the
 *        page, the controller's report, and the discharge wait of the
 *        session's own port (rsn9_prog_io_t settling and live).
 *
 * @param g  The state.
 * @param in What the firmware read.
 * @param io Takes it.
 */
void rsn9_glue_io(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                  rsn9_prog_io_t *io);

/**
 * @brief The output of each programming port's pin.
 *
 * @param pp    The programming ports.
 * @param ports How many, 8 at most.
 * @param roles The board's roles.
 * @param k_of  Takes 0 to 8 or PROG_RAIL_NO_PORT for each.
 */
void rsn9_glue_k_of(const prog_port_t *pp, uint8_t ports,
                    const outbind_roles_t *roles, int *k_of);

/**
 * @brief The programming ports a session holds: KST's, Hitec's and YGE's
 *        quiet masks, and every port while ESC wire holds its line.
 *
 * @param kst   kst_port_quiet_mask().
 * @param hitec hitec_port_quiet_mask().
 * @param yge   yge_port_quiet_mask().
 * @param esc   esc_port_supply_hold().
 * @return      Bit q for programming port q.
 */
uint8_t rsn9_glue_open(uint8_t kst, uint8_t hitec, uint8_t yge, bool esc);

/**
 * @brief main.c's port_safe and port_stop for the session pages on board
 *        4: in F8 of the start the holding session's ON began
 *        (rsn9_glue_session_pause()) the heartbeat is taken as live and
 *        its stop edge does not stop the session; the link failsafe (its
 *        level and its edge) never is.
 *
 * @param g         The state.
 * @param supply_ok safety_gate_supply_ok().
 * @param failsafe  The link's failsafe now.
 * @param gate_off  The safety gate's off edge this pass.
 * @param disarm    A disarm stop (a KST armed before, not armed now).
 * @param safe      Takes port_safe.
 * @param stop      Takes port_stop.
 */
void rsn9_glue_port_gate(const rsn9_glue_t *g, bool supply_ok, bool failsafe,
                         bool gate_off, bool disarm, bool *safe, bool *stop);

/**
 * @brief A session's hold and write from every page: a KST or Hitec
 *        session's, an ESC wire session's, a YGE session's.
 *
 * @param in        Takes held and writing.
 * @param prog_hold KST or Hitec holds the supply.
 * @param esc_hold  ESC wire holds it.
 * @param yge_hold  YGE holds it.
 * @param prog_wr   KST or Hitec writes.
 * @param esc_wr    ESC wire writes.
 * @param yge_wr    YGE writes (yge_port_writing()).
 */
void rsn9_glue_hold(rsn9_glue_in_t *in, bool prog_hold, bool esc_hold,
                    bool yge_hold, bool prog_wr, bool esc_wr, bool yge_wr);

/**
 * @brief The throttle outputs the rules judge: rsn9_prog_throttle().
 *
 * @param in What the firmware read.
 * @return   Bit k for port k.
 */
uint16_t rsn9_glue_throttles(const rsn9_glue_in_t *in);

/**
 * @brief What the session's rules are judged against.
 *
 * @param g     The state.
 * @param in    What the firmware read.
 * @param pause true to take the heartbeat as live in F8, for a pending
 *              ON's judgement only.
 * @param c     Takes it.
 */
void rsn9_glue_ctx(const rsn9_glue_t *g, const rsn9_glue_in_t *in,
                   bool pause, prog_rail_ctx_t *c);

/**
 * @brief What the page decides, to the controller: only changes.
 *
 * @param g The state.
 */
void rsn9_glue_drive(rsn9_glue_t *g);

/**
 * @brief A lost heartbeat, the link failsafe or a STOP: the page, the
 *        session and the controller off; in F8 judged when F8 ends.
 *
 * @param g The state.
 * @return  true when switched off now; false when deferred to F8's end.
 */
bool rsn9_glue_off(rsn9_glue_t *g);

/**
 * @brief One pass: the controller's step once a millisecond, its BEC
 *        check and port check into the page, a trip, an OFF owed from F8,
 *        the throttle hold, the page driven.
 *
 * @param g   The state.
 * @param in  What the firmware read.
 * @param now The clock, ms.
 * @return    The TRIPPED bits this pass raised.
 */
uint16_t rsn9_glue_pass(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                        uint32_t now);

/**
 * @brief A write that can make an output a throttle: the hold, the drive.
 *
 * @param g  The state.
 * @param in What the firmware read.
 */
void rsn9_glue_throttle_hold(rsn9_glue_t *g, const rsn9_glue_in_t *in);

/**
 * @brief The session's supply view (rsn9_prog_view()).
 *
 * @param g   The state.
 * @param in  What the firmware read.
 * @param out Takes it.
 */
void rsn9_glue_view(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                    supply_port_view_t *out);

/**
 * @brief The session's request (rsn9_prog_set()); a refusal's reason is
 *        kept for REASON.
 *
 * @param g       The state.
 * @param in      What the firmware read.
 * @param on      true for ON.
 * @param mv      The voltage, mV.
 * @param now     The clock, ms.
 * @param dropped Takes the ports the request newly switched off; may be
 *                NULL.
 * @return        true when taken.
 */
bool rsn9_glue_set(rsn9_glue_t *g, const rsn9_glue_in_t *in, bool on,
                   uint16_t mv, uint32_t now, uint16_t *dropped);

/**
 * @brief The session's hold and write told (rsn9_prog_tell()).
 *
 * @param g   The state.
 * @param in  What the firmware read.
 * @param now The clock, ms.
 */
void rsn9_glue_tell(rsn9_glue_t *g, const rsn9_glue_in_t *in, uint32_t now);

/**
 * @brief Whether the heartbeat is lost to F8 of the start the holding
 *        session's ON began (rsn9_prog_own_pause()).
 *
 * @param g The state.
 * @return  true then.
 */
bool rsn9_glue_session_pause(const rsn9_glue_t *g);

/**
 * @brief The programming ports whose CONNECT is refused
 *        (prog_rail_connect_mask()), and each port on an output the port
 *        check found no switch on (REASON PORT NOT FOUND).
 *
 * @param g      The state.
 * @param active The active ports.
 * @param k_of   Each programming port's output, or PROG_RAIL_NO_PORT.
 * @param ports  How many.
 * @param open   Bit q: a session holds programming port q.
 * @return       Bit q: refused.
 */
uint8_t rsn9_glue_refused(rsn9_glue_t *g, uint16_t active,
                          const int *k_of, uint8_t ports, uint8_t open);

/**
 * @brief Whether ESC wire may open on output @p k (prog_rail_open_ok()),
 *        not on an output the port check found no switch on (REASON PORT
 *        NOT FOUND).
 *
 * @param g      The state.
 * @param active The active ports.
 * @param k      The target's output.
 * @param held   Bit q: KST or Hitec holds programming port q.
 * @return       true then.
 */
bool rsn9_glue_esc_open_ok(rsn9_glue_t *g, uint16_t active, int k,
                           uint8_t held);

/**
 * @brief The POWER page's read: registers 0 to 12.
 *
 * @param g     The state.
 * @param pause HB_PAUSE.
 * @param off   First register.
 * @param n     Registers.
 * @param out   The values.
 */
void rsn9_glue_page_rd(const rsn9_glue_t *g, uint16_t pause, uint8_t off,
                       uint8_t n, uint16_t *out);

/**
 * @brief The POWER page's write: RAIL 0 first, the controller's OFF unless
 *        a session's write holds the rail, RAIL_MV refused while a session
 *        holds its output at another voltage, no port with a BEC bit or
 *        without a switch the port check found switched on, the session's
 *        rules (prog_rail_write()).
 *
 * @param g   The state.
 * @param in  What the firmware read.
 * @param off First register.
 * @param n   Registers.
 * @param v   The values.
 * @param now The clock, ms.
 * @return    0 or a LINK_NACK_* code.
 */
uint8_t rsn9_glue_page_wr(rsn9_glue_t *g, const rsn9_glue_in_t *in,
                          uint8_t off, uint8_t n, const uint16_t *v,
                          uint32_t now);

/**
 * @brief The bring-up console's test run under a RAIL 1 write's rules.
 *
 * @param g       The state.
 * @param beat_ok safety_gate_supply_ok().
 * @param armed   The bank is armed.
 * @param tests   RSN9_TEST_* bits.
 * @return        0 when started, else a LINK_NACK_* code.
 */
uint8_t rsn9_glue_test(rsn9_glue_t *g, bool beat_ok, bool armed,
                       uint8_t tests);

#ifdef __cplusplus
}
#endif

#endif /* RSN9_GLUE_H */
