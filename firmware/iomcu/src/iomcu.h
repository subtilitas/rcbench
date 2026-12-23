/**
 * @file
 * @brief The IOmcu application's own state, shared by the files it is cut into.
 *
 * Private to firmware/iomcu/src: nothing under shared/ or protocols/
 * includes it.
 *
 * main.c         boot, the main loop and the page table; defines most of
 *                the state declared below
 * iomcu_report.c the console report every 3s, and why this start
 * iomcu_pages.c  IDENTITY, STATUS, CONTROL, BENCH, CHANNELS, CHAN_CFG,
 *                OUTPUTS, SERVO and PROG, and the glue that binds the outputs
 * iomcu_kst.c    the KST page and the port's hardware
 * iomcu_hitec.c  the HITEC page and the port's hardware
 * iomcu_esc.c    the ESC_WIRE and ESC_DATA pages and the pin's way there and back
 * iomcu_yge.c    the YGE_PROG and YGE_DATA pages and the port's way there and back
 * iomcu_rx.c     the RX_CTL and RX_DATA pages and the port's way there and back
 * iomcu_sbus.c   the SBUS_CTL page
 * iomcu_sense.c  SUPPLY, SENSE, SERVO_SENSE, SERVO_WIN, SENSE_MAP,
 *                SENSE_WIN_A, SENSE_WIN_B and SENSE_LIMIT
 * iomcu_tone.c   the TONE page and the phase tap's capture
 * iomcu_bind.c   BIND, BIND_CFG, BIND_OUT and the board's own pages
 * iomcu_can.c    the heartbeat's input and the CAN bus, the transport of
 *                boards 1 and 2
 * iomcu_uart.c   the link on UART0 with its receive DMA ring, the transport
 *                of board 3 (iomcu_link.h)
 * iomcu_rsn.c    the remote servo node only (IOMCU_BOARD=rsn): the chip's
 *                stepping, the POWER page and the rail and port switches
 * iomcu_pass.c   boards 3 and 4 only: PASS, PASS_STAT, the
 *                pass-through's capture and its pads
 *
 * The helpers at the end are `static inline`, so the main loop and each
 * page handler that calls one carry their own inlined copy.
 *
 * Context.  The application has no RTOS (real-time operating system) and no
 * task.  Core 0 runs main(): each pass reads the clock into s_now_ms, serves
 * the link (iomcu_link_service()), which calls the page handlers below from
 * inside the pass, polls both watchdogs, steps the output bank, the supply
 * and the sensor and tone pages, and reports every 3s.  Every variable
 * declared here is read and written by that one thread of control.  No
 * interrupt handler of the application touches one: the handlers it
 * installs are in protocols/i2c_txq/rp2350, protocols/tps55285/rp2350 and
 * iomcu_rsn9_hw.c, and they use state of their own.  Core 1 runs
 * sense_core1.c and tone_core1.c and reaches this state only through the
 * hand-overs under a spin lock: s_sense_cmd and s_sense_snap for the
 * current monitors, the TONE order and status and the beeps' queue
 * (tone_core1.h).  A flash window (out_store.c) stops core 1 with
 * flash_safe_execute() and stops core 0 for its length.  iomcu_can.c lists
 * the waits a pass can hold, with their bounds, and names the one that has
 * none: the supply's UART send while its PIO FIFO is full.  The loop
 * watchdog (loop_watch.h) resets the chip when a pass does not return.  The
 * logic analyser image (la_main.c) defines s_dev, s_beat, s_frames,
 * s_refused, s_pass and s_loop_watch for itself and none of the rest.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef IOMCU_H
#define IOMCU_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "hardware/gpio.h"

#include "board_fix.h"
#include "can_txq.h"
#include "heartbeat.h"
#include "hitec_line.h"
#include "hitec_port.h"
#include "esc_port.h"
#include "yge_port.h"
#include "oy_line.h"
#include "rx_frame_page.h"
#include "rx_pass.h"
#include "rx_port.h"
#include "sbus_page.h"
#include "update_hw.h"
#include "ew_line.h"
#include "iomcu_pins.h"
#include "kst_line.h"
#include "kst_port.h"
#include "link_dev.h"
#include "link_pages.h"
#include "loop_watch.h"
#include "out_stage.h"
#include "out_store.h"
#include "outputs.h"
#include "pass_stats.h"
#include "outputs_hw.h"
#include "iomcu_rsn9_hw.h"
#include "pdmini.h"
#include "prog_port.h"
#include "safety_gate.h"
#include "sense_core1.h"
#include "sense_page.h"
#include "servo_page.h"
#include "supply_page.h"
#include "prog_supply.h"
#include "tone_page.h"

/* ------------------------------------------------------------- the pages */

/**
 * @brief Register images of the pages the IOmcu holds, one array per page.
 */
typedef struct {
    uint16_t identity[LINK_ID_ALL];   /**< IDENTITY page */
    uint16_t control[LINK_CT_COUNT]; /**< CONTROL page */
    uint16_t status[LINK_ST_COUNT]; /**< STATUS page */
    uint16_t bench[LINK_BN_COUNT]; /**< BENCH page */
    uint16_t channels[LINK_CH_ALL];  /**< CHANNELS, then CHANNELS_HI       */
    uint16_t chan_cfg[LINK_CC_ALL];  /**< CHAN_CFG, then CHAN_CFG_HI       */
    uint16_t slots[LINK_OS_ALL];     /**< OUTPUTS, then OUTPUTS_HI         */
} iomcu_state_t;

/**
 * @brief The register images of the pages in iomcu_state_t.
 *
 * Core 0 only.  main() writes identity at boot and the status, bench and
 * channels registers each pass (sample(), outputs_off()), and outputs_off()
 * clears ARM and THROTTLE in control.  capabilities_update()
 * (iomcu_sense.c) writes the CAPABILITIES register of identity.  The page
 * handlers of iomcu_pages.c write control, chan_cfg and slots; link_dev_init()
 * hands this struct to them as their context.  iomcu_report.c reads bench
 * for the 3s report.
 */
extern iomcu_state_t s_state;

/**
 * @brief The RX_CTL and RX_DATA pages are in this image: boards 1 and 2.
 *        Boards 3 and 4 take a bus receiver on their input pins later; they
 *        serve neither page and report no LINK_CAP_RECEIVER.
 */
#if (defined(IOMCU_BOARD_RSN) && IOMCU_BOARD_RSN)                        \
    || (defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9)
#define IOMCU_RX 0
#else
#define IOMCU_RX 1
#endif
/**
 * @brief The line's decoder and its pages RX_PASS, RX_FRAME and RX_FRAW are
 *        in this image: where the receiver pages are, and not in the
 *        SENSE_TRACE debug image, whose RAM holds the trace ring.  There the
 *        pages are refused with LINK_NACK_BAD_PAGE, and IDENTITY does not
 *        report LINK_CAP_RX_FRAMES.
 */
#define IOMCU_RXP (IOMCU_RX && !SENSE_TRACE)
/**
 * @brief What the output drivers make true, whatever is connected; see main().
 */
#define IOMCU_CAPABILITIES \
    ((uint16_t)(LINK_CAP_SERVO_PWM | LINK_CAP_ESC_DRIVE | LINK_CAP_ESC_TELEM \
                | LINK_CAP_PROGRAM | LINK_CAP_YGE \
                | (IOMCU_RX ? LINK_CAP_RECEIVER : 0u)                  \
                | (IOMCU_RXP ? LINK_CAP_RX_FRAMES : 0u)                \
                | (IOMCU_SBUS ? LINK_CAP_SBUS_OUT : 0u)))
/**
 * @brief The SERVO page: the PWM target's frame rate and the sweep.
 *
 * Not kept.  Core 0 only.  The SERVO page handlers and the binding
 * helpers of iomcu_pages.c (target_sync(), slots_rerate(), ports_apply())
 * change it through shared/outputs/servo_page.h; main() steps the sweep
 * once a pass (servo_page_step()).
 */
extern servo_page_t s_servo;
/**
 * @brief The SUPPLY page and the PD mini it drives on a PIO UART.
 *
 * Not kept.  Core 0 only.  iomcu_sense.c owns the page and the four
 * variables below (supply_take(), supply_pass(), supply_rewire(),
 * supply_boot_off()); supply_boot_off() runs before the main loop and
 * reads the module itself.  The programming ports' supply hooks
 * (iomcu_kst.c, iomcu_esc.c, iomcu_yge.c, iomcu_rsn.c) read the page and
 * ask it for the supply.
 */
extern supply_page_t s_supply;
extern pdmini_t      s_pd; /**< the PD mini's driver state */
extern bool          s_pd_open;      /**< the UART claimed for its pins */
extern uint8_t       s_pd_rate;         /**< the rate it runs at, 0..6 */
/**
 * @brief Wiring taken and not yet in flash: no ON until it is, so a restart
 * in the run finds the wiring that drives the module and can switch it off.
 *
 * Core 0 only.  supply_take() sets it while the flash does not hold the
 * wiring (out_store_holds_supply()); main() clears it when the store's
 * window has written.  With the store off for this boot it stays set.
 */
extern bool          s_supply_unsaved;
/**
 * @brief New wiring taken, the UART to attach once it is saved.
 *
 * Core 0 only.  supply_take() and supply_probe() set it, supply_rewire()
 * clears it, and main() clears it after the store's window.
 */
extern bool          s_supply_attach;
/**
 * @brief The SENSE and SERVO_SENSE pages: the current monitors' set-up,
 * kept, and the pins it holds.
 *
 * Core 1 reads the parts (sense_core1.h); this core
 * gives it its orders and publishes what it hands back.
 *
 * Core 0 only; core 1 never reads this struct.  iomcu_sense.c owns it (the
 * SENSE, SERVO_SENSE, SERVO_WIN, SENSE_MAP, SENSE_WIN and SENSE_LIMIT
 * handlers); main() restores it from the store at boot and steps it once a
 * pass (sense_page_step()).  sense_order() (below) rebuilds core 1's order
 * from it whenever a handler or main() changes it.  iomcu_pages.c and
 * iomcu_tone.c read the pins it holds (sense_page_held()).
 */
extern sense_page_t  s_sense;
/**
 * @brief The TONE page: the phase tap's set-up, kept, and the beeps core 1
 * hears on it.
 *
 * Core 0 owns the PIO state machine and the DMA ring (tone_cap.c
 * in protocols/phase_tap/rp2350); core 1 reads and detects (tone_core1.c).
 *
 * This struct is core 0's.  iomcu_tone.c owns it (tone_write(),
 * tone_order(), tone_rewire_as()); main() restores it at boot and copies
 * the order to core 1 and the beeps and status back once a pass
 * (tone_core1_sync()).  Core 1 reads a copy of the order under the spin lock
 * of tone_core1.c, never this struct.
 */
extern tone_page_t   s_tone;
/**
 * @brief Core 1's last snapshot.
 *
 * The pins it said it still holds are the page's
 * (sense_page_held()): a bus moved or closed keeps its old pins from the
 * outputs until core 1 has let them go, about 1ms.
 *
 * Written by core 0 only: sense_sync() (below) copies core 1's newest
 * snapshot into it under the spin lock of sense_core1.c.  Read by
 * sense_page_publish(), by sample() (sense_page_bench()) and by
 * iomcu_rsn.c for the servo node's rail.
 */
extern sense_snap_t  s_sense_snap;
/**
 * @brief Core 1's order as last built.
 *
 * Core 0 only.  sense_build() fills it in main() before core 1 starts
 * (sense_core1_start() copies it); sense_order() fills it again from
 * main() and the handlers of iomcu_sense.c and hands the copy over with
 * sense_core1_order() under the spin lock of sense_core1.c.
 */
extern sense_cmd_t   s_sense_cmd;
/**
 * @brief Moves on each edge of the bank into driving: core 1 starts the
 * run's peaks and the INA228's totals on it.
 *
 * Core 0 only.  main() increments it in the pass that sees the edge and
 * calls sense_order(); sense_build() and sense_sync() read it.
 */
extern uint16_t      s_run_gen;
/**
 * @brief The capture's PWM edge, taken by outputs_hw (outputs_hw_edge()) and
 * copied here for capture order s_edge_gen.
 *
 * Core 0 only; s_edge_set, s_edge_gen and s_edge_us are written by main()
 * in the pass that rendered the edge, which then calls sense_order().
 * servo_sense_write() clears s_edge_set when a capture is armed.
 * sense_build() reads all three and hands them to core 1 in its order.
 */
extern bool          s_edge_set;
/** @brief The capture order (s_sense.cap_gen) the edge was stamped for. */
extern uint16_t      s_edge_gen;
/** @brief The edge's time on the 64-bit microsecond timer, us. */
extern uint64_t      s_edge_us;
/**
 * @brief What the board and this application hold, before the supply and the
 * sensor bus take their pins.
 *
 * Core 0 only.  main() sets it once at boot; reserve_held() (below) reads
 * it.
 */
extern uint64_t      s_base_reserved;
/**
 * @brief A programming port was out of PWM at the last ports_hold_follow().
 *
 * Core 0 only.  safety_gate_hold_follow() writes it from ports_hold_follow(),
 * which main() and the KST, HITEC, ESC_WIRE and YGE_PROG write handlers call.
 */
extern bool          s_ports_held;
#if IOMCU_CONSOLE
/**
 * @brief The pin the console's test of a driver holds (ewline_console.c,
 *        oyline_console.c); one test runs at a time.
 *
 * Core 0 only, from the console command lines.  ewline_console.c defines it.
 */
extern uint64_t      s_console_pins;
#endif
/**
 * @brief The PROG page: the programming ports, outputs of their own kind
 * with their own pins (shared/outputs/prog_port.h).
 *
 * Pin, slew, endpoints and
 * function are kept; the pulse's switch and the tester's target are not.
 *
 * Core 0 only.  The PROG page handlers and the binding helpers of
 * iomcu_pages.c write it through shared/outputs/prog_port.h; the KST, ESC_WIRE
 * and RX_CTL hooks (iomcu_kst.c, iomcu_esc.c, iomcu_rx.c) read the port's pin
 * from it, and the servo node's files (iomcu_rsn.c, iomcu_rsn9.c,
 * iomcu_pass.c) read it to see which ports are in use.
 */
extern prog_port_t   s_prog;
/**
 * @brief The programming ports this build has; the model
 * holds LINK_PG_PORTS_MAX.
 */
#define IOMCU_PROG_PORTS 4u
/**
 * @brief The KST page: the wire protocol for KST and Chaservo servos on a
 * programming port (shared/outputs/kst_port.h) and the wire driver the
 * port's pin is handed to (protocols/kst/rp2350).
 *
 * Not kept: a restart
 * finds the port in PWM (pulse-width modulation) with no session.
 *
 * Core 0 only.  iomcu_kst.c owns both: kst_write() and kst_read() and the
 * wire hooks kst_hw_take() and kst_hw_give(); iomcu_pass.c and the servo
 * node's files read the port's state to see whether it is in use.
 */
extern kst_port_t    s_kst;
extern kst_line_t    s_kst_line; /**< the wire driver of s_kst */
/**
 * @brief The HITEC page: raw transactions of the Hitec wire on a programming
 * port (shared/outputs/hitec_port.h) and the wire driver the port's pin is
 * handed to (protocols/hitec/rp2350).
 *
 * A port is free, the KST page's or this page's, never two of them.  Not kept:
 * a restart finds the port free.
 *
 * Core 0 only.  iomcu_hitec.c owns both (hitec_write(), hitec_read() and
 * the wire hooks); iomcu_pass.c and the servo node's files read the port's
 * state to see whether it is in use.
 */
extern hitec_port_t  s_hitec;
extern hitec_line_t  s_hitec_line; /**< the wire driver of s_hitec */
/**
 * @brief The ESC_WIRE and ESC_DATA pages (shared/outputs/esc_port.h) and the wire
 * driver a throttle slot's or DShot port's pin is handed to.
 *
 * Core 0 only.  iomcu_esc.c owns both (esc_write(), esc_data_write(),
 * esc_hw_give(), esc_hw_take()); iomcu_pages.c and iomcu_bind.c also use
 * it when a slot, a channel's set-up or a binding changes, and
 * iomcu_pass.c and the servo node's files read it to see whether it is in
 * use.
 */
extern esc_port_t    s_esc;
extern ew_pin_line_t s_esc_line; /**< the wire driver of s_esc */
/**
 * @brief The YGE_PROG and YGE_DATA pages (shared/outputs/yge_port.h) and the
 * telemetry wire's driver a programming port's pin is handed to.
 *
 * Not kept: a restart finds the port free.
 *
 * Core 0 only.  iomcu_yge.c owns both (yge_write(), yge_data_write(),
 * yge_hw_give(), yge_hw_take()); iomcu_pass.c and the servo node's files
 * read the port's state to see whether it is in use.
 */
extern yge_port_t     s_yge;
extern oy_pin_line_t  s_yge_line; /**< the wire driver of s_yge */
/**
 * @brief The RX_CTL and RX_DATA pages (shared/outputs/rx_port.h) and, where
 * IOMCU_RX, the receiver line a programming port's pin is handed to.
 *
 * Not kept: a restart finds the port free.  The page holds no ARM and no
 * supply.
 *
 * Core 0 only.  iomcu_rx.c owns it (rx_write(), rx_data_read(),
 * rx_hw_give(), rxp_pass()); iomcu_pages.c reads the port's state when a
 * programming port is written.
 */
extern rx_port_t      s_rx_port;
/**
 * @brief The SBUS_CTL page (shared/outputs/include/sbus_page.h): the two
 * digital channels of the S.BUS frames.  Not kept: a restart clears both.
 *
 * Core 0 only.  sbus_write() and sbus_read() in iomcu_sbus.c own it;
 * target_sync() in iomcu_pages.c points its servo at the SERVO page's target.
 */
extern sbus_page_t    s_sbus_page;
/**
 * @brief The link's device end: the page table, the failsafe and the arm
 * latch.
 *
 * Core 0 only, from main() and from inside iomcu_link_service(): the
 * transport (can_serve() in iomcu_can.c, uart_answer() in iomcu_uart.c)
 * dispatches each request through it to the page handlers; main() latches
 * the arm through it (link_dev_latch_arm()); the supply hooks of the
 * programming ports and the servo node's files read its failsafe.  The
 * logic analyser image defines its own (la_main.c).
 */
extern link_dev_t    s_dev;

/**
 * @brief Every output, behind one set of rules.
 *
 * The pages above are the wire format; the rules (arming, clamping, slew and
 * the silence timeout) live in shared/outputs and nowhere else, so this end
 * and the panel cannot answer them differently.
 *
 * The output pages address bank channels 0..LINK_OUT_CHANNELS_ALL-1
 * directly: CHANNELS 0 to 7, CHANNELS_HI 8 to 15.
 * The throttle lives above that range, so the control page commands it
 * without colliding with a CHANNELS-page write, and a motor command keeps
 * the control page's priority on the wire.
 *
 * Core 0 only.  The rules and the state are shared/outputs/outputs.h's; the
 * page handlers of iomcu_pages.c (channels_put(), control_write(),
 * servo_write(), slots_take(), chan_cfg_take() and the rest) and of the
 * ESC_WIRE, YGE_PROG, RX_CTL, SENSE, SERVO_SENSE, SUPPLY and TONE pages
 * use it, and main() does the same in sample(), outputs_off() and
 * flash_busy().  main() steps it once a pass (outputs_step()), and
 * outputs_hw.c renders the result on the pins.
 */
extern outputs_t s_outputs;

/** @brief Bank channel 16, off the pages. */
#define CH_THROTTLE  LINK_OUT_CHANNELS_ALL

/**
 * @brief The panel's safety line, as judged in firmware.
 *
 * The control page consults
 * it before it arms; see heartbeat_init() in iomcu_can.c.
 *
 * Core 0 only.  main() samples the line each pass (heartbeat_edge()) and
 * steps the monitor through safety_gate_step(); control_write() and the
 * supply hooks of the programming ports and the servo node's files read
 * it.  The logic analyser image defines its own (la_main.c).
 */
extern heartbeat_mon_t s_beat;

/**
 * @brief Requests this end has answered, published on the STATUS page.
 *
 * Core 0 only.  The transport counts it (can_serve() in iomcu_can.c,
 * uart_answer() in iomcu_uart.c); sample() in main() copies it into STATUS.
 */
extern uint32_t s_frames;

/**
 * @brief Frames received and refused since power-up, published on the
 * STATUS page (LINK_ST_REFUSED_LO and _HI).
 *
 * Counted in shared code: on CAN a receive buffer with no frame the link
 * carries in it (mcp2515_recv_next()), on the UART a frame the decoder
 * drops (link_uart_feed()), and on both a frame link_can_decode() refuses
 * (link_can_decode_counted()).  Wraps at 2^32.
 *
 * Core 0 only.  The transport counts it (iomcu_can.c, iomcu_uart.c);
 * sample() in main() copies it into STATUS.  out_store.c has a variable of
 * the same name of its own, a static flag for a refused flash window, which
 * is not this count.
 */
extern uint32_t s_refused;

/**
 * @brief The pass's clock, used by everything the pass reaches -- including
 * the page callbacks, which run inside can_service() and have no `now` of
 * their own.
 *
 * Core 0 only.  Written by main() at boot, before the first frame can
 * arrive, at the top of the loop and once more before its tail, and by the
 * boot wait of supply_boot_off() (iomcu_sense.c), which runs before the
 * loop; nowhere else.  The page handlers read it.  The second write in the
 * loop is there because a flash window, with the store's
 * printf to a USB host after it, stops this core for longer than a pass
 * lasts.  See the loop for why that matters to what is measured after it.
 *
 * Every timeout in this application is a wrap-safe unsigned subtraction of
 * two timestamps.  A second reading of the clock inside a pass can be a
 * millisecond ahead of the pass's own, and a stamp ahead of the `now` it is
 * later compared against subtracts to 4,294,967,295ms -- past every timeout
 * there is.  A CHANNELS write stamped that way reads as stale in the same
 * pass and is put back to rest; a save stamped that way skips the settle and
 * the quiet-bus wait and takes its flash window inside the request burst it
 * was meant to wait out.
 */
extern uint32_t s_now_ms;

/**
 * @brief The main loop's pass times: main() begins each pass, can_service()
 * and can_report() time themselves, and the report reads and clears the
 * figures every 3s.
 *
 * Core 0 only.  main(), can_service(), uart_link_service() and
 * can_report() write it; iomcu_report.c reads it.  The logic analyser image
 * defines its own (la_main.c).
 */
extern pass_stats_t s_pass;

/**
 * @brief The watchdog on the main loop (loop_watch.h): main() feeds it at
 * the top of each pass, STATUS reads its fault bit, and a CLEAR on the
 * CONTROL page takes the bit away.
 *
 * Core 0 only.  main() initialises, feeds and enables it, and the output
 * store calls loop_watch_feed_window() through out_store_before_window()
 * on this core; control_write() passes the CONTROL writes to
 * loop_watch_control() and status_gate() reads the fault.  The logic
 * analyser image defines its own (la_main.c).
 */
extern loop_watch_t s_loop_watch;

/**
 * @brief The heartbeat line's level at the last sample; see iomcu_can.c.
 *
 * Core 0 only.  heartbeat_init() sets it and heartbeat_edge() updates it,
 * both in iomcu_can.c.
 */
extern bool s_beat_level;

/**
 * @brief The CAN controller, its echoes and its receive overruns;
 * see iomcu_can.c.
 *
 * Core 0 only.  s_can_up, s_can_echoes, s_can_overflows and s_can_txq belong
 * to iomcu_can.c (can_start(), can_serve(), can_service(), can_drain(),
 * can_snap() and can_wire_errors()); nothing else writes them.  Only the
 * CAN transport uses them (iomcu_link.h).
 */
extern bool     s_can_up;
extern uint32_t s_can_echoes; /**< echo frames answered since power-up */
/** @brief Receive overruns the controller reported since power-up. */
extern uint32_t s_can_overflows;
/**
 * @brief Every frame this end sends; see iomcu_can.c.  Its dropped count is
 * the report's tx_drop, its peak the report's txq_max.
 */
extern can_txq_t s_can_txq;

/**
 * @brief When a frame was last taken out of the controller or the UART's
 * receive ring; see iomcu_can.c.
 *
 * Core 0 only.  can_serve() (iomcu_can.c) and uart_link_service()
 * (iomcu_uart.c) write it; main() reads it for the quiet-bus guard before a
 * flash window and passes it to rsn9_pass().
 */
extern uint32_t s_last_rx_ms;

/**
 * @brief The binding BIND_CFG and BIND_OUT hold prepared; see iomcu_bind.c.
 *
 * Core 0 only.  main() initialises it from s_state at boot; the BIND_CFG,
 * BIND_OUT and BIND handlers in iomcu_bind.c own it afterwards.
 */
extern out_stage_t s_stage;

/* ------------------------------------------------------- the page handlers */

/* iomcu_pages.c */
/**
 * @brief Reads the IDENTITY page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void identity_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the CONTROL page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void control_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the CONTROL page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t control_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the STATUS page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void status_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the BENCH page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void bench_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the CHANNELS page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void channels_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the CHANNELS page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t channels_write(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in);
/**
 * @brief Reads the CHAN_CFG page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void chan_cfg_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the CHAN_CFG page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t chan_cfg_write(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in);
/**
 * @brief Reads the OUTPUTS page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void slots_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the OUTPUTS page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t slots_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the CHANNELS_HI page (protocol 4.41).
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void channels_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the CHANNELS_HI page (protocol 4.41).
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t channels_hi_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in);
/**
 * @brief Reads the CHAN_CFG_HI page (protocol 4.41).
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void chan_cfg_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the CHAN_CFG_HI page (protocol 4.41).
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t chan_cfg_hi_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in);
/**
 * @brief Reads the OUTPUTS_HI page (protocol 4.41).
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void slots_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the OUTPUTS_HI page (protocol 4.41).
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t slots_hi_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the SERVO page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void servo_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the SERVO page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t servo_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the PROG page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void prog_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the PROG page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t prog_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_kst.c */
/**
 * @brief Reads the KST page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void kst_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the KST page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t kst_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_esc.c */
/**
 * @brief Prepares the ESC_WIRE page and its line.
 */
void esc_init(void);
/**
 * @brief Reads ESC_WIRE.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void esc_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes ESC_WIRE.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t esc_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads ESC_DATA.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void esc_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes ESC_DATA.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t esc_data_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_yge.c */
/**
 * @brief Prepares the YGE_PROG page and its line.
 */
void yge_init(void);
/**
 * @brief Reads YGE_PROG.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void yge_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes YGE_PROG.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t yge_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads YGE_DATA.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void yge_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes YGE_DATA.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t yge_data_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_rx.c */
/**
 * @brief Prepares the RX_CTL page and, where IOMCU_RX, its line.
 */
void rx_init(void);
/**
 * @brief Reads RX_CTL.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void rx_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes RX_CTL.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t rx_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads RX_DATA: the oldest block waiting.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void rx_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads RX_PASS.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void rxp_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes RX_PASS: ENABLE and MAP.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t rxp_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
#if IOMCU_RXP
/**
 * @brief Reads RX_FRAME: the newest frame decoded on the IOmcu.
 * @param ctx The iomcu_state_t.
 * @param off First register; 0 latches the frame.
 * @param n   Registers.
 * @param out Receives them.
 */
void rxf_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads RX_FRAW: the bytes of the frame RX_FRAME latched.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void rxf_raw_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
#endif
/**
 * @brief One pass of the pass-through of a bus receiver, after the receiver
 *        line's step and before the bank's.  Nothing on boards 3 and 4.
 * @param now_ms The pass's clock, ms.
 */
void rxp_pass(uint32_t now_ms);

/* iomcu_sbus.c */
/**
 * @brief Reads SBUS_CTL: the flags and the renderer's frame counts.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void sbus_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes SBUS_CTL: the flags, which reach the frames from the next
 * one.
 * @param ctx The iomcu_state_t.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t sbus_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_hitec.c */
/**
 * @brief Reads the HITEC page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void hitec_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the HITEC page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t hitec_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_sense.c */
/**
 * @brief Reads the SUPPLY page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void supply_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the SUPPLY page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t supply_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the SENSE page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void sense_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the SENSE page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t sense_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the SERVO_SENSE page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void servo_sense_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the SERVO_SENSE page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t servo_sense_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in);
/**
 * @brief Reads the SERVO_WIN page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void servo_win_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the SENSE_MAP page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void sense_map_rd(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the SENSE_MAP page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t sense_map_wr(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the SENSE_WIN_A page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void sense_win_a_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the SENSE_WIN_B page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void sense_win_b_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the SENSE_LIMIT page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void sense_limit_rd(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the SENSE_LIMIT page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t sense_limit_wr(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in);

/* iomcu_tone.c */
/**
 * @brief Reads the TONE page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void tone_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the TONE page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t tone_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_bind.c */
/**
 * @brief Reads the BIND_CFG page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void bind_cfg_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the BIND_CFG page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t bind_cfg_write(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in);
/**
 * @brief Reads the BIND_OUT page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void bind_out_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the BIND_OUT page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t bind_out_write(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in);
/**
 * @brief Reads the BIND_CFG_HI page (protocol 4.41).
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void bind_cfg_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the BIND_CFG_HI page (protocol 4.41).
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t bind_cfg_hi_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in);
/**
 * @brief Reads the BIND_OUT_HI page (protocol 4.41).
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void bind_out_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the BIND_OUT_HI page (protocol 4.41).
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t bind_out_hi_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in);
/**
 * @brief Reads the BIND page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void bind_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the BIND page.
 *
 * @param ctx  The iomcu_state_t the page reads or writes.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t bind_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief Reads the CATALOGUE page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void catalogue_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the SHAPE page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void shape_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the ARTWORK page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void artwork_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Reads the ART_DATA page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void art_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief Writes the ART_DATA page.
 *
 * @param ctx  Unused.
 * @param off  First register to write.
 * @param n  Number of registers to write.
 * @param in  The @p n register values to write.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t art_data_write(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in);
/**
 * @brief Reads the PADS page.
 *
 * @param ctx  Unused.
 * @param off  First register to read.
 * @param n  Number of registers to read.
 * @param out  Receives the @p n register values.
 */
void pads_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);

/* ---------------------------------------------- shared between the files */

/* iomcu_pages.c */
/**
 * @brief Asks for the output configuration to be saved.
 *
 * @param s  The state whose output configuration is saved.
 */
void save_outputs(const iomcu_state_t *s);
/**
 * @brief Points the SERVO page's sweep and hold where the PROG page's TARGET
 *        and the SBUS_CTL page's SERVO say, and binds the slots again when
 *        that moved the rate they run at.
 */
void servo_target_apply(void);
/**
 * @brief Makes the programming ports' pins agree with the PROG page.
 */
void ports_apply(void);
/**
 * @brief Makes the silicon agree with the bank, binding only the slots in
 * @p may_bind.
 *
 * @param may_bind  Bit mask of the slots that may be bound. The others are
 *                  released and left unbound.
 */
void hw_apply_only(uint16_t may_bind);
/**
 * @brief One slot left out of an apply bound again, at the rate it runs at; no
 * DShot port is let go for it (outputs_hw_return_slot()).
 *
 * @param slot The slot.
 * @return True when it is bound.
 */
bool hw_return_slot(uint8_t slot);
/**
 * @brief Makes the silicon agree with the bank, binding every slot.
 */
void hw_apply(void);

/**
 * @brief Armed, or asked to arm by a frame served earlier in this pass: the
 *        one test of every page that refuses a change of the outputs'
 *        configuration while the bank drives (CHAN_CFG, RX_PASS, ...).
 *
 * @param s  The state whose CONTROL page holds the ARM register.
 * @return True when the bank is driving or the ARM register is set.
 */
bool bank_armed(const iomcu_state_t *s);
/**
 * @brief Takes a whole CHAN_CFG page into force, when it passes the checks.
 *
 * @param s  The state to update.
 * @param next  The new CHAN_CFG register values.
 * @param slots  The OUTPUTS page prepared beside @p next by a BIND commit, or
 *               NULL for a CHAN_CFG write.
 * @param save  True to save the configuration to flash.
 * @return 0 to accept, or a link_nack_t to refuse. A refused page leaves the
 *         page in force unchanged.
 */
uint8_t chan_cfg_take(iomcu_state_t *s, const uint16_t *next,
                      const uint16_t *slots, bool save);
/**
 * @brief Takes a whole OUTPUTS page (slots) into force, when it passes
 * the checks.
 *
 * @param s  The state to update.
 * @param next  The new slot register values.
 * @param save  True to save the configuration to flash.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t slots_take(iomcu_state_t *s, const uint16_t *next, bool save);
/**
 * @brief Records why a binding write is refused, for LINK_BD_WHY.
 *
 * @param why   The cause, a link_bind_why_t; LINK_BW_NONE after a write
 *              that is taken.
 * @param nack  The answer of the write.
 * @return @p nack.
 */
uint8_t bind_refuse(uint8_t why, uint8_t nack);
/**
 * @brief The cause of the last refused binding write.
 * @return A link_bind_why_t, LINK_BW_NONE when none stands.
 */
uint8_t bind_why(void);

/* iomcu_kst.c: the port's hardware, which main() hands to kst_port_init() */
/**
 * @brief Returns the pin of a programming port for the KST wire driver.
 *
 * @param ctx  Unused.
 * @param port  Index of the programming port.
 * @return The GPIO number, or the value prog_port_wire_pin() gives for a port
 *         with no pin.
 */
uint8_t kst_hw_pin(void *ctx, uint8_t port);
/**
 * @brief Takes the programming port's pin for the KST wire driver.
 *
 * @param ctx  Unused.
 * @param port  Index of the programming port. Not used here.
 * @param pin  GPIO number to take.
 * @return True when the KST line opened on the pin.
 */
bool kst_hw_take(void *ctx, uint8_t port, uint8_t pin);
/**
 * @brief Gives the programming port's pin back from the KST wire driver.
 *
 * @param ctx  Unused.
 */
void kst_hw_give(void *ctx);
/**
 * @brief Fills the supply view of the KST port.
 *
 * @param ctx  Unused.
 * @param out  Receives the port's supply view.
 */
void kst_hw_supply(void *ctx, supply_port_view_t *out);
/**
 * @brief Sets the supply of the KST port.
 *
 * No ON while the supply's wiring is not in flash, as the SUPPLY page
 * refuses one: a restart in the run could not switch the module off.
 *
 * @param ctx  Unused.
 * @param on  True to switch the supply on.
 * @param mv  Set voltage in millivolts, for ON.
 * @param ma  Set current in milliamps, for ON.
 * @return False for an ON while the wiring is not saved; otherwise what
 *         supply_page_port_set() returns.
 */
bool kst_hw_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma);

/* iomcu_hitec.c: the port's hardware, which main() hands to
 * hitec_port_init() beside kst_hw_pin() and the supply's two */
/**
 * @brief Takes the programming port's pin for the HITEC wire driver.
 *
 * @param ctx  Unused.
 * @param port  Index of the programming port. Not used here.
 * @param pin  GPIO number to take.
 * @param family  Hitec protocol family the line is opened for.
 * @param drive  Drive setting of the pin.
 * @param rx  Nonzero to claim the sampler as well, for PRECHARGE.
 * @return True when the HITEC line opened on the pin.
 */
bool hitec_hw_take(void *ctx, uint8_t port, uint8_t pin, uint8_t family,
                   uint8_t drive, uint8_t rx);
/**
 * @brief Gives the programming port's pin back from the HITEC wire driver.
 *
 * @param ctx  Unused.
 */
void hitec_hw_give(void *ctx);
/**
 * @brief Aborts the HITEC operation in progress.
 *
 * @param ctx  Unused.
 */
void hitec_hw_abort(void *ctx);
/**
 * @brief Reports the timing of the last HITEC run.
 *
 * @param ctx  Unused.
 * @param out  Receives the lead time, span and bit time of the run.
 */
void hitec_hw_run(void *ctx, hitec_port_run_t *out);

/* iomcu_sense.c */
/**
 * @brief Refreshes the IDENTITY page's capability word.
 */
void capabilities_update(void);
/**
 * @brief Rebinds the supply's PD mini UART to the wiring in force.
 *
 * @return True when the supply is disabled or its UART is attached. False
 *         when no PIO block can reach the pins or has room.
 */
bool supply_rewire(void);
/**
 * @brief Takes a SUPPLY write into the supply's wiring and output state.
 *
 * @param off  First register of the write.
 * @param n  Number of registers in the write.
 * @param in  The @p n register values.
 * @param checked  True for the wiring change a state read has shown the
 *                 module off for (supply_page_wire_ready()); false for a
 *                 write from the link.
 * @return 0 to accept, or a link_nack_t to refuse.
 */
uint8_t supply_take(uint8_t off, uint8_t n, const uint16_t *in,
                    bool checked);
/**
 * @brief One pass of the supply: the SUPPLY page told of a programming
 *        port's frame, a step of the page, a wiring change taken, the PD
 *        mini's bytes in, a step of its driver, and AUTO's next rate.
 *
 * @param now        This pass's clock, ms.
 * @param frame_out  A programming port has a frame on the wire: an OFF
 *                   waits for its end, SUPPLY_PAGE_OFF_WAIT_MS at most.
 * @param writing    A programming port writes to the servo's memory
 *                   (kst_port_writing(), hitec_port_writing()): the panel's
 *                   OFF of a held supply waits for the write's end,
 *                   SUPPLY_PAGE_WRITE_WAIT_MS at most.
 * @param supply_ok  The heartbeat is trusted and the link is up
 *                   (safety_gate_supply_ok()); false asks the output off.
 */
void supply_pass(uint32_t now, bool frame_out, bool writing, bool supply_ok);

/* --------------------------------------------------------- iomcu_psup.c */

/**
 * @brief The PROG_SUPPLY page: the programming ports' own supply on a board
 *        that switches one (prog_supply.h), off at start.  Not kept.
 */
extern prog_supply_t s_psup;

/** @brief The page set to the board's switch, or to none; off. */
void psup_init(void);

/**
 * @brief Read PROG_SUPPLY registers.
 * @param ctx unused
 * @param off first register
 * @param n   registers
 * @param out the values
 */
void psup_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);

/**
 * @brief Write PROG_SUPPLY: OUTPUT, judged against the heartbeat and a
 *        port's hold (prog_supply_write()).
 * @param ctx unused
 * @param off first register
 * @param n   registers
 * @param in  the values
 * @return 0 or the NACK reason
 */
uint8_t psup_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/**
 * @brief Once a pass, after supply_pass(): the page stepped and the pin
 *        driven as it says, on a board with the switch.
 * @param now       this pass's clock, ms
 * @param frame_out a programming port has a frame on the wire
 * @param writing   a programming port writes to the servo's memory
 * @param supply_ok the heartbeat is trusted and the link is up; false
 *                  switches the supply off
 */
void psup_pass(uint32_t now, bool frame_out, bool writing, bool supply_ok);
/**
 * @brief The start-up's first act after the wiring is restored: the PD
 *        mini read and switched off before the rest of the start runs.
 *
 * Passes of supply_pass() with the output asked off and pdmini_hurry() on,
 * until the module reads off or SUPPLY_PAGE_BOOT_OFF_MS have passed
 * (supply_page_boot_owed()).  Nothing when no module is wired.
 */
void supply_boot_off(void);

/* iomcu_tone.c */
/**
 * @brief Returns the pins the phase tap may not take now.
 *
 * @return One bit per GPIO: the supply's pins, the programming ports' pins and
 *         the sensor bus's pins, including those core 1 has not let go of yet.
 */
uint64_t tone_taken(void);
/**
 * @brief Makes the phase tap's capture agree with the TONE page's pin.
 *
 * @return True when the capture agrees with the page. False when the wiring
 *         could not take the pin, or core 1 was still in a pass.
 */
bool tone_rewire(void);

/* iomcu_can.c */
/**
 * @brief Sets up the heartbeat input.
 */
void heartbeat_init(void);
/**
 * @brief Brings up the CAN controller at IOMCU_CAN_BITRATE.
 *
 * A failure is not fatal: it is reported on the USB serial port, and s_can_up
 * stays false until can_recover() has brought the controller up.
 */
void can_start(void);
/**
 * @brief Sets the controller up again after a start on which it did not
 * answer or a set-up it lost, one step a pass (can_watch.h).
 *
 * Waits for nothing.  Switches no output: a lost link has switched them
 * off, and only a CLEAR and an ARM bring them back.
 *
 * @param now     The pass's clock in ms, not earlier than s_last_rx_ms.
 * @param driven  An output is driven: the controller is left alone.
 */
void can_recover(uint32_t now, bool driven);
/**
 * @brief Empties the CAN receive buffers and answers each frame; its time
 * goes into s_pass as PASS_SEC_CAN.
 *
 * @param now  The pass's clock in ms, stamped on each frame received and
 *             passed to the link dispatcher.
 */
void can_service(uint32_t now);
/**
 * @brief Sends every queued frame before a restart: pumps the transmit
 * queue until it is empty and its last batch has left, or the stuck rule
 * (CAN_TXQ_STUCK_US) has emptied it.
 *
 * Waits, and is called only on the way to a restart (update_hw_init()).
 */
void can_drain(void);

/* iomcu_report.c: once a pass, from the main loop */
/**
 * @brief One pass of the console report: a snapshot when 3s have passed,
 * and at most one line, only with room for it in the transport
 * (report_steps.h); its time goes into s_pass as PASS_SEC_REPORT.
 *
 * @param now  The pass's clock in ms.
 */
void can_report(uint32_t now);

/**
 * @brief Reads why this start happened, once at boot, and prints it with
 *        the flash's read set-up.
 *
 * Reads POWMAN CHIP_RESET, WATCHDOG REASON, SCRATCH0, SCRATCH2 and SCRATCH3,
 * the SDK's mark of a watchdog_enable() and the boot ROM's boot info, then
 * zeroes SCRATCH0, SCRATCH2 and SCRATCH3 (reset_cause.h).
 * The SDK's start-up code writes none of them.  The flash line is QMI
 * M0's RCMD, RFMT and TIMING, and M1's when they differ from their reset
 * values.  can_report() repeats the lines every 3s.
 *
 * @return The cause of this start (reset_cause_decode()).
 */
reset_cause_t reset_start(void);
#if IOMCU_CONSOLE
/**
 * @brief The firmware line and reset_start()'s lines through the console's
 *        output, once it exists: a panel or a USB host that comes later
 *        reads them first.
 */
void reset_say(void);
#endif

/* iomcu_rsn.c: the remote servo node's parts; on the other boards each
 * does nothing and answers as a board without them. */
/**
 * @brief RAIL_EN and PORT_EN1 to 9 driven low, the LED off, the strap and
 *        CRIT_N read with their pull-ups: the first statement of main().
 */
void rsn_pins_off(void);
/**
 * @brief The chip's stepping read (chip_gate_ok()) into IDENTITY registers
 *        7 and 8, and the POWER page started for the strap.
 *
 * @param s  The pages whose IDENTITY is written.
 */
void rsn_boot(iomcu_state_t *s);
/**
 * @brief Whether the stepping check refused the chip: nothing is bound and
 *        nothing driven on it.
 *
 * @return true on a chip before the A4 stepping.
 */
bool rsn_chip_refused(void);
/**
 * @brief On a refused chip every write that could drive a pin is refused
 *        (link_dev_refuse_drive()); nothing on an A4 chip.
 *
 * @param d  The link's device end.
 */
void rsn_link(link_dev_t *d);
/**
 * @brief STATUS's fault bits of the node: LINK_FAULT_CHIP_STEPPING, and
 *        what POWER's TRIPPED stands for (power_faults()).
 *
 * @return link_fault_t bits.
 */
uint16_t rsn_faults(void);
/**
 * @brief RAIL, PORT_ON and PORT_WANT off and the pins driven so: a lost
 *        heartbeat, the link failsafe, a STOP.
 */
void rsn_off(void);
/**
 * @brief One pass: CRIT_N, the INA3221s' flags, the SENSE_LIMIT counts and
 *        a new window judged (power_step(), power_window()), the switches
 *        driven, the LED blinked.
 *
 * @param now  The pass's clock in ms.
 * @return     LINK_PW_TRIP_* bits tripped this pass: the caller makes the
 *             bank SAFE; 0 for none.
 */
uint16_t rsn_pass(uint32_t now);
/**
 * @brief A port whose output became a throttle switched off now, not one
 *        pass later (power_hold() over power_throttle(), without an ESC
 *        wire or YGE target the session holds: prog_rail_throttle()), and
 *        the switches driven: call right after every taken write that
 *        can make an output a throttle (OUTPUTS, BIND, CHAN_CFG, PROG, PASS
 *        SOURCE).  Nothing on boards 1 and 2.
 */
void rsn_throttle_hold(void);
/**
 * @brief The output of the pin a KST, HITEC or ESC_WIRE page last asked
 *        for (its hw.pin()): the session's output before it holds one.
 *
 * @param pin  The GPIO.
 */
void rsn_prog_pin(uint8_t pin);
/**
 * @brief A programming session's supply on the node: on board 3 the PD
 *        mini through its output's switch (prog_rail_view()), on board 4
 *        the rail controller's converter through it (rsn9_prog_view()).
 *
 * @param out  Takes it.
 * @return     true on boards 3 and 4; false on the other boards, where the
 *             caller reads its own supply.
 */
bool rsn_prog_view(supply_port_view_t *out);
/**
 * @brief A programming session's request on the node: its output's switch
 *        and the PD mini on board 3 (prog_rail_set()), the converter's set
 *        point and RAIL on board 4 (rsn9_prog_set(); the current limit is
 *        not applied there).
 *
 * @param on  true for ON.
 * @param mv  The voltage for ON, mV.
 * @param ma  The current limit for ON, mA.
 * @return    1 taken, 0 refused; -1 on the other boards, where the caller
 *            asks its own supply.
 */
int rsn_prog_set(bool on, uint16_t mv, uint16_t ma);
/**
 * @brief The rail told of the session's hold and write
 *        (prog_rail_tell()), the switches driven; with ports_tell_supply().
 */
void rsn_prog_tell(void);
/**
 * @brief The programming ports whose CONNECT the rail refuses
 *        (prog_rail_connect()): a BEC found, or without the switches
 *        another channel active.
 *
 * @return One bit per programming port; 0 on the other boards.
 */
uint8_t rsn_prog_refused(void);
/**
 * @brief Whether ESC_WIRE may open on @p pin's output before it switches
 *        anything (prog_rail_open_ok()): no KST or HITEC session holds a
 *        port, no BEC found, and without the port switches no other
 *        channel active.
 *
 * @param pin  The target's GPIO.
 * @return     true then; true on the other boards.
 */
bool rsn_esc_open_ok(uint8_t pin);
/**
 * @brief Whether ESC_WIRE's OPEN is refused for a BEC found on a port.
 *
 * @return true then; false on the other boards.
 */
bool rsn_esc_refused(void);
/**
 * @brief The outputs whose channel no write may activate now
 *        (rail_bind_lock()): without the port switches, while a KST, Hitec
 *        or ESC wire session is open, every output but the session's.
 *        Judged against the sessions as they stand at the call.
 *
 * @return Bit k for output k; 0 with the switches and on the other boards.
 */
uint16_t rsn_lock(void);
/**
 * @brief The POWER page's read (power_read()).
 *
 * @param ctx  Not used.
 * @param off  First register.
 * @param n    Registers.
 * @param out  The values.
 */
void power_page_rd(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief The POWER page's write (power_write()), judged against the
 *        heartbeat, the critical limits core 1 last reported and the
 *        throttle ports of the bank; the switches driven when taken.
 *
 * @param ctx  Not used.
 * @param off  First register.
 * @param n    Registers.
 * @param in   The values.
 * @return     0 or a link_nack_t.
 */
uint8_t power_page_wr(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* iomcu_pass.c */
/**
 * @brief The pass-through is in this image: boards 3 and 4, except the
 *        rsn9 console image.  Its 64KiB capture rings and the console do not
 *        fit the RP2354B's 512KiB of SRAM together (the image runs from
 *        SRAM, copy_to_ram) but for 8,396 bytes; that image serves no PASS
 *        or PASS_STAT page.
 */
#if (defined(IOMCU_BOARD_RSN) && IOMCU_BOARD_RSN)                        \
    || (defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9                     \
        && !(defined(IOMCU_CONSOLE) && IOMCU_CONSOLE))
#define IOMCU_PASS 1
#else
#define IOMCU_PASS 0
#endif
/**
 * @brief MIRROR and CAPTURE started in PIO0 on an A4 chip of board 3 or
 *        4, and the PASS and PASS_STAT pages at BENCH in the board's
 *        channel order: before any slot binds.
 *
 * @param now_ms  The first window's start.
 */
void thru_boot(uint32_t now_ms);
/**
 * @brief One pass, after the bank's arm: the capture's ring into the
 *        decoder, a window closed when due, each held pad routed.
 *
 * @param now_ms  The pass's clock.
 */
void thru_service(uint32_t now_ms);
/**
 * @brief The output pins the PASS page holds (SOURCE OFF or PASS-THROUGH);
 *        0 on boards 1 and 2.
 *
 * @return One bit per GPIO.
 */
uint64_t thru_pins(void);
/**
 * @brief The channels on PASS-THROUGH: active channels for a programming
 *        session on the common rail (iomcu_rsn.c's active_ports()).
 *
 * @return Bit k for channel k; 0 on boards 1 and 2.
 */
uint16_t thru_active(void);
/**
 * @brief The channels a session switched off to OFF (pass_page_force_off()),
 *        their pins reserved and their pads low; rsn_prog_set() calls it
 *        with the ports prog_rail_set() newly dropped.
 *
 * @param mask  Bit k: channel k.
 */
void thru_drop(uint16_t mask);
/**
 * @brief Board 4, the rsn9 carrier: every channel whose output pin no kept
 *        slot or port holds goes from BENCH to PASS-THROUGH
 *        (pass_page_default()).  Called once after the kept slots are
 *        restored; the bank is SAFE and latched then.  Nothing on other
 *        boards, or without the capture.
 */
void thru_default(void);
/**
 * @brief The PASS page's read (pass_page_read()).
 *
 * @param ctx  Not used.
 * @param off  First register.
 * @param n    Registers.
 * @param out  The values.
 */
void thru_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief The PASS page's write (pass_page_write()), judged against the
 *        bank's arm and the pins held elsewhere; the pins reserved and the
 *        pads routed when taken.
 *
 * @param ctx  Not used.
 * @param off  First register.
 * @param n    Registers.
 * @param in   The values.
 * @return     0 or a link_nack_t.
 */
uint8_t thru_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);
/**
 * @brief The PASS_STAT page's read (pass_stat_read()).
 *
 * @param ctx  Not used.
 * @param off  First register.
 * @param n    Registers.
 * @param out  The values.
 */
void thru_stat_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);
/**
 * @brief The PASS_STAT page's write: RESET (pass_stat_write()).
 *
 * @param ctx  Not used.
 * @param off  First register.
 * @param n    Registers.
 * @param in   The values.
 * @return     0 or a link_nack_t.
 */
uint8_t thru_stat_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

/* ------------------------------------------------------ the inline helpers */

/**
 * @brief STATUS's state and fault registers.
 *
 * The state and the link and heartbeat
 * bits are the gate's (safety_gate_status()); the arm latch is on neither.
 * STORE_OFF is the flash store's, off for this boot or its last save failed, and WATCHDOG the loop watch's.
 *
 * @param s  The state whose STATUS registers are updated.
 */
static inline void status_gate(iomcu_state_t *s)
{
    uint16_t faults = 0;
    safety_gate_status(&s_beat, &s_dev, s->control,
                       &s->status[LINK_ST_STATE], &faults);
    if (out_store_is_off() || out_store_failed()) {
        faults |= (uint16_t)LINK_FAULT_STORE_OFF;
    }
    /* A restart by the loop's watchdog, until a CLEAR (loop_watch.h). */
    faults |= loop_watch_fault(&s_loop_watch);
    /* The node's chip stepping and its POWER trips (iomcu_rsn.c). */
    faults |= rsn_faults();
#if IOMCU_BOARD_RSN9
    faults |= rsn9_faults();   /* the rsn9 carrier's stepping */
#endif
    s->status[LINK_ST_FAULTS] = faults;
}

/**
 * @brief The slots the silicon has bound, one bit each.
 *
 * @return One bit per slot: bit i is set when slot i is bound.
 */
static inline uint16_t bound_slots(void)
{
    uint16_t bound = 0u;
    for (uint8_t i = 0; i < OUT_MAX_SLOTS; ++i) {
        if (outputs_hw_bound(i)) {
            bound |= (uint16_t)(1u << i);
        }
    }
    return bound;
}

/**
 * @brief Sample the line; returns whether its level changed since the
 * last sample.
 *
 * safety_gate_step() hands the edge to the monitor.
 *
 * @return True when the level changed since the last sample.
 */
static inline bool heartbeat_edge(void)
{
    const bool level = gpio_get(IOMCU_BEAT_PIN);
    if (level == s_beat_level) {
        return false;
    }
    s_beat_level = level;
    return true;
}

/**
 * @brief What holds the bank down: the programming ports out of PWM, held by the
 * KST, HITEC, ESC_WIRE or YGE_PROG page, in any state but PWM and free;
 * ESC_PORT_QUIET_SLOT for an output slot the ESC_WIRE page holds.
 *
 * @return One bit per programming port, and ESC_PORT_QUIET_SLOT.
 */
static inline uint8_t ports_quiet(void)
{
    return (uint8_t)(kst_port_quiet_mask(&s_kst)
                     | hitec_port_quiet_mask(&s_hitec)
                     | esc_port_quiet_mask(&s_esc)
                     | yge_port_quiet_mask(&s_yge));
}

/**
 * @brief The CONTROL page across a hold's edges: call right after whatever can
 *        move a port, a page write or a step, so no ARM written next is lost.
 */
static inline void ports_hold_follow(void)
{
    safety_gate_hold_follow(s_state.control, &s_ports_held, ports_quiet() != 0u);
}

/**
 * @brief The programming ports whose pin a wire driver holds, the RX_CTL
 * page's receiver line among them: that port's PWM is blocked and no other
 * port's, and no ARM is held.
 *
 * @return One bit per programming port.
 */
static inline uint8_t ports_wire(void)
{
    return (uint8_t)(kst_port_pin_mask(&s_kst)
                     | hitec_port_pin_mask(&s_hitec)
                     | esc_port_pin_mask(&s_esc)
                     | yge_port_pin_mask(&s_yge)
                     | rx_port_pin_mask(&s_rx_port));
}

/**
 * @brief Each wire page told which ports the others hold: neither KST nor HITEC
 * takes a port the other has.  An ESC session and a servo session share one PD
 * mini, so ESC_WIRE, YGE_PROG and the two exclude each other on every port
 * (yge_port_others()); a firmware update keeps ESC_WIRE and YGE_PROG out as
 * well.
 *
 * Called before and after a write of KST, HITEC, ESC_WIRE or YGE_PROG and once
 * a pass:
 * a command is judged against the masks as they stand at it, after a PROG
 * or OUTPUTS write earlier in the same batch of frames.
 */
static inline void ports_exclusive(void)
{
    const uint8_t esc = esc_port_supply_hold(&s_esc) ? 0xFFu : 0u;
    const uint8_t yge = yge_port_supply_hold(&s_yge) ? 0xFFu : 0u;
    /* The receiver page holds a port: the 5V of the ports is common to all of
     * them, so every other wire page refuses every port.  It holds neither
     * the SUPPLY page nor ARM. */
    const uint8_t rx = rx_port_hold(&s_rx_port) ? 0xFFu : 0u;

    /* What the held output needs back: no write takes its PIO room. */
    prog_port_freeze(&s_prog, esc != 0u);
    tone_page_freeze(&s_tone, esc != 0u);
    supply_page_wire_freeze(&s_supply, (esc | yge) != 0u);

    /* The node's rail: CONNECT refused for a BEC found, and without the
     * port switches while another channel is active (iomcu_rsn.c). */
    const uint8_t rail = rsn_prog_refused();
    const uint8_t servo = (uint8_t)(kst_port_quiet_mask(&s_kst)
                                    | hitec_port_quiet_mask(&s_hitec));

    kst_port_other_mask(&s_kst, (uint8_t)(hitec_port_quiet_mask(&s_hitec) | esc
                                          | yge | rx | rail));
    hitec_port_other_mask(&s_hitec, (uint8_t)(kst_port_quiet_mask(&s_kst) | esc
                                              | yge | rx | rail));
    esc_port_other(&s_esc, (uint8_t)(kst_port_quiet_mask(&s_kst)
                                     | hitec_port_quiet_mask(&s_hitec)
                                     | yge_port_quiet_mask(&s_yge)
                                     | (update_hw_holds_arm() ? 0x80u : 0u)
                                     | (s_supply_attach && !s_pd_open ? 0x40u
                                                                      : 0u)
                                     | (rsn_esc_refused() ? 0x20u : 0u)
                                     | (rx != 0u ? 0x10u : 0u)));
    yge_port_other(&s_yge, yge_port_others((uint8_t)(servo | rx),
                                           esc != 0u,
                                           s_supply_attach && !s_pd_open,
                                           update_hw_holds_arm(), rail));
    rx_port_other(&s_rx_port, rx_port_others(servo, esc != 0u, yge != 0u,
                                        update_hw_holds_arm(), rail));
}

/**
 * @brief A wire page holds the SUPPLY page: the KST port out of PWM, or the
 * HITEC port held, from its OPEN to its CLOSE.
 *
 * @return True when the SUPPLY page is held.
 */
static inline bool ports_hold_supply(void)
{
    return kst_port_state(&s_kst) != LINK_KST_PWM
           || hitec_port_supply_hold(&s_hitec);
}

/**
 * @brief A wire page writes to a servo's memory now: the KST port's
 * session sending a WRITE, RESTORE or RELEASE, or the HITEC port's step
 * running or its MORE bit standing (protocol 4.31).
 *
 * Told to the SUPPLY page with ports_hold_supply() after a write of either
 * page and once a pass, so a SUPPLY OFF in the same batch of frames as the
 * command that starts a write is judged against that write.
 *
 * @return True while a write runs.
 */
static inline bool ports_writing(void)
{
    return kst_port_writing(&s_kst) || hitec_port_writing(&s_hitec);
}

/**
 * @brief Tell the ports' supply that a port holds it and whether it writes:
 *        the PROG_SUPPLY page on a board that switches the ports' own
 *        supply, the SUPPLY page on any other.  The other one is told no
 *        port holds it: on the rbmod carrier the PD mini feeds the servo
 *        rails and no programming port.  An ESC or YGE session holds the
 *        SUPPLY page on every board, and PROG_SUPPLY where it is fitted;
 *        its write holds the SUPPLY page's OFF back as a port's does.
 */
static inline void ports_tell_supply(void)
{
    const bool own = prog_supply_fitted(&s_psup);
    const bool hold = ports_hold_supply();
    const bool writing = ports_writing();
    const bool esc = esc_port_supply_hold(&s_esc) || yge_port_supply_hold(&s_yge);
    supply_page_hold(&s_supply, (!own && hold) || esc);
    /* An ESC wire or YGE write holds the panel's OFF as a port's does. */
    supply_page_port_writes(&s_supply,
                            supply_page_session_writes(!own && writing,
                                                       esc_port_writing(&s_esc),
                                                       yge_port_writing(&s_yge)));
    /* Under an ESC session its ON is refused, on the rule of a port's hold. */
    prog_supply_hold(&s_psup, (own && hold) || esc);
    prog_supply_port_writes(&s_psup, own && writing);
    /* The node's rail: a panel's OFF of the session's output waits for the
     * write as the PD mini's does. */
    rsn_prog_tell();
}

/**
 * @brief The ports that render their pulse while the bank drives: bound,
 * switched on, and not out of PWM for a wire protocol or a supply cycle, nor
 * held by the receiver line.
 *
 * @return One bit per programming port.
 */
static inline uint8_t ports_pulsing(void)
{
    return (uint8_t)(prog_port_pwm(&s_prog) & outputs_hw_ports_bound()
                     & ~ports_quiet() & ~rx_port_pin_mask(&s_rx_port));
}

/**
 * @brief What no output may have: the board's own pins, and the ones the
 * supply, the sensor bus and the phase tap hold now -- the pages', and the
 * ones core 1 has not let go of yet.
 */
static inline void reserve_held(void)
{
    outputs_reserve_pins(&s_outputs, s_base_reserved
#if IOMCU_CONSOLE
                                     | s_console_pins
#endif
                                     | supply_page_pins(&s_supply)
                                     | sense_page_held(&s_sense)
                                     | tone_page_pins(&s_tone)
                                     | prog_port_pins(&s_prog)
                                     | esc_port_pins(&s_esc)
                                     | thru_pins());
}

/**
 * @brief Core 1's order, from the page as it stands, the run and the edge.
 *
 * @param cmd  Receives the order. It is zeroed first.
 */
static inline void sense_build(sense_cmd_t *cmd)
{
    memset(cmd, 0, sizeof(*cmd));
    sense_page_cmd(&s_sense, cmd);
    /* The critical alert limits of a board's own INA3221s, written at each
     * probe; none on a board without them (board_fix_crit()). */
    board_fix_crit(outbind_roles(IOMCU_BOARD_ID), cmd->limit_ma,
                   cmd->parts.i3221.crit_ma);
    /* And the ones another master sets up (board 4's rail controller):
     * read at their shunt and bus registers only, never written. */
    cmd->parts.i3221.ro = board_fix_ina_ro(outbind_roles(IOMCU_BOARD_ID));
    cmd->run_gen  = s_run_gen;
    cmd->edge_set = s_edge_set && s_edge_gen == s_sense.cap_gen;
    cmd->edge_us  = s_edge_us;
}

/**
 * @brief Sent whenever something in it changes; core 1 takes it at its
 * next tick.
 *
 * A copy under a lock, about a microsecond.  The order, 136 bytes with the
 * 12 channels' shunts and limits, is built in s_sense_cmd rather than on
 * core 0's 4kB stack: core 0 alone builds it, from its main loop.
 */
static inline void sense_order(void)
{
    sense_build(&s_sense_cmd);
    sense_core1_order(&s_sense_cmd);
}

/**
 * @brief Core 1's newest snapshot into the pages, when there is one.
 *
 * Called where its contents are needed -- a read of either page, the 50Hz
 * sample, a capture ending -- rather than every pass, so a pass with nothing
 * to publish costs one load.
 */
static inline void sense_sync(void)
{
    if (!sense_core1_snapshot(&s_sense_snap)) {
        return;
    }
    const uint64_t was = s_sense.held;
    sense_page_publish(&s_sense, &s_sense_snap, s_run_gen);
    if (s_sense.held != was) {
        reserve_held();
    }
}

#endif /* IOMCU_H */
