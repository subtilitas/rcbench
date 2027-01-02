/**
 * @file
 * @brief The node firmware's parts and how they meet: the role (power or
 *        balance, chosen at build time), Bluetooth LE (Low Energy), the
 *        battery, sleep and the console.
 *
 * Tasks: `node` (node_main.c) runs the once-a-second step: battery,
 * status, console line, sleep policy, and the control writes.  NimBLE's host
 * task serves the GATT (generic attribute profile) server.  `ble_tx` sends
 * the STREAM packets the role queues.  The power role adds `pwr`, its
 * sampler; the balance role adds `bal`, which reads the ADC stream.  The console's REPL (read-eval-print loop) runs in its own task.
 * A board with a display (node_board.h) adds `disp` (node_disp.c on the
 * ES3C28P, node_rdisp.c on the 1.85) and `strip`, the LED strip's updates
 * (node_strip_rmt.c).  The
 * node's own settings (name, INA228 address, shunt) are node_set.c's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ina228.h"
#include "node_board.h"
#include "node_scan.h"
#include "node_store.h"
#include "rcnode.h"

#if NODE_BOARD_TFACE
#include "ncore_latch.h"
#include "node_aface.h"
#endif
#if NC_I2C_SHARED
#include "driver/i2c_types.h"
#endif

#if NODE_BOARD_DISPLAY
#include "driver/i2c_types.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The console's log tag. */
#define NODE_TAG "node"

#if !NC_I2C_SHARED
/** @brief No shared bus: each task has its own. */
static inline void node_board_i2c_take(void)
{
}

/** @brief No shared bus: nothing to give back. */
static inline void node_board_i2c_give(void)
{
}
#endif

/* ------------------------------------------------------------- the role */

/** @brief A role's answer to a CONTROL write, from the GATT callback. */
typedef enum {
    NODE_CTL_PASS = 0,  /**< not the role's: node_ble.c goes on with it */
    NODE_CTL_TAKEN,     /**< taken; the write succeeds */
    NODE_CTL_LEN,       /**< refused: a wrong length */
    NODE_CTL_VALUE,     /**< refused: a value not allowed */
    NODE_CTL_BOND,      /**< refused: a bonded link's only (RCNODE_ATT_BOND) */
} node_ctl_ans_t;

/** @brief NimBLE's GAP (generic access profile) event; host/ble_gap.h is
 *         not included here. */
struct ble_gap_event;

/**
 * @brief A role's part of node_ble.c: its own CONTROL writes and its
 *        security manager.  All but start() run in NimBLE's host task.
 */
typedef struct {
    /**
     * @brief A CONTROL write before it is decoded, for a layout of the
     *        role's own.
     * @param conn The connection.
     * @param b    The bytes.
     * @param n    Their count.
     * @return NODE_CTL_PASS hands it to rcnode_dec_ctl().
     */
    node_ctl_ans_t (*write)(uint16_t conn, const uint8_t *b, size_t n);
    /**
     * @brief A decoded CONTROL write of an op the role has
     *        (rcnode_ctl_for_role()).
     * @param conn The connection.
     * @param c    The write.
     * @return NODE_CTL_PASS hands it to the node task
     *         (node_control_post()).
     */
    node_ctl_ans_t (*control)(uint16_t conn, const rcnode_ctl_t *c);
    /** @brief Set the security manager up: after nc_ble_start(), before
     *         nc_ble_run(). */
    void (*start)(void);
    /** @brief A central connected.  @param conn The connection. */
    void (*connected)(uint16_t conn);
    /** @brief The link ended. */
    void (*link_end)(void);
    /** @brief The security manager's GAP events (nc_ble_proto_t's
     *         security).  @param ev The event.
     *  @return The value the GAP callback returns for it. */
    int (*security)(struct ble_gap_event *ev);
    /** @brief A second central is told that the node is taken
     *         (nc_ble_proto_t's tell_second). */
    bool tell_second;
} node_role_ble_t;

/** @brief What a role does; node_role.c picks one of the image's. */
typedef struct {
    uint8_t     role;  /**< RCNODE_ROLE_* */
    const char *word;  /**< "pwr", "bal", "srv" or "ang", for the console */
    /** @brief Start the role's sensor and tasks. */
    void (*start)(void);
    /**
     * @brief Take a control write the role owns (RUN, BLADES, RPM).
     * @param c The write.
     */
    void (*control)(const rcnode_ctl_t *c);
    /**
     * @brief Fill the role's fields of the status: sensor, errors, resets,
     *        and RCNODE_ST_SENSOR and RCNODE_ST_PACK in flags.
     * @param s The status.
     */
    void (*status)(rcnode_status_t *s);
    /**
     * @brief Fill the role's part of the info.
     * @param i The info.
     */
    void (*info)(rcnode_info_t *i);
    /**
     * @brief The role's part of the console's line.
     * @param buf The buffer.
     * @param n Its size.
     */
    void (*line)(char *buf, size_t n);
    /** @brief Whether something holds the node awake: a pack on the XT60.
     *  @return true when something holds the node awake. */
    bool (*busy)(void);
    /** @brief Put the sensor in its lowest-current state before sleep. */
    void (*sleep)(void);
    /** @brief Whether the node's sleep wakes on the NODE_WAKE_S timer to
     *  check for its work; false: it sleeps until the RESET key. */
    bool timer_wake;
    /** @brief At a timer wake, before anything else is started: the
     *  check for a pack (node_policy_wake() decides).
     *  @param vbus_uv Receives the bus voltage, µV.
     *  @return true when the sensor answered. */
    bool (*wake)(int32_t *vbus_uv);
    /** @brief The role's own cell read set-up; NULL: the node core's
     *  (node_bat.c). */
    void (*bat_init)(void);
    /** @brief The role's own cell reading; NULL: the node core's.
     *  @return The cell, mV, or NODE_BAT_ERR. */
    uint16_t (*bat_read)(void);
    /** @brief The link ended, in the `node` task behind the link's last
     *  write (node_link_end_post()); NULL: the role keeps nothing of a
     *  link. */
    void (*link_end)(void);
    /** @brief The role's part of node_ble.c; NULL: no writes and no
     *  security manager of its own.  The servo role needs it, with every
     *  call in it: node_role_start() refuses the role without. */
    const node_role_ble_t *ble;
    /** @brief node_role_start() refused the role: its pins to their safe
     *  level, and the screen says it.  NULL: a role that is never
     *  refused. */
    void (*refused)(void);
} node_role_t;

/** @brief The roles this image can carry (node_role.c picks one). @{ */
extern const node_role_t node_role_pwr;  /**< node_pwr.c */
extern const node_role_t node_role_bal;  /**< node_bal.c, the C6-Zero's images */
extern const node_role_t node_role_srv;  /**< node_srv.c, the servo image */
/** @brief node_ang.c, the touch-face boards' images. */
extern const node_role_t node_role_ang;
/** @} */

/** @brief The servo role's part of node_ble.c: its writes by the link's
 *         bond, and its security manager (node_srv_ble.c). */
extern const node_role_ble_t node_srv_ble;

#if NODE_BOARD_TFACE
/* ------------------------------------------ the touch-face boards */
/*
 * The Waveshare ESP32-S3-Touch-LCD-1.85 (node_ws185.c) and
 * ESP32-S3-Touch-LCD-1.69 (node_ws169.c) each bring their board up with the
 * node_board_* functions; both run the bench-style screens (node_rdisp.c)
 * and the latch's power logic (node_latch.c, whose node_latch_*
 * functions serve both boards).
 */

/** @brief The first thing at the start: the latch's pin high (IO7 on the
 *         1.85, IO41 on the 1.69), so the board stays on once the PWR key
 *         is let go. */
void node_board_hold(void);

/** @brief Bring the board up before the role starts: the resets, the
 *         display with its frame and backlight, the board's power
 *         (node_latch_start()); on the 1.85 the expander and the
 *         `ws185` task that draws the boot face until the round GUI does;
 *         on the 1.69 the shared I2C bus (node_board_i2c()). */
void node_board_start(void);

/** @brief Start the board's power: the PWR key, dimming, AUTO OFF and the
 *         low-cell cutoff in either role (node_latch.c). */
void node_latch_start(void);

/**
 * @brief The cell's reading of this second, for the cutoff; from the
 *        `node` task.
 * @param mv The cell, mV, or NODE_BAT_ERR.
 */
void node_latch_bat(uint16_t mv);

/** @brief Switch off: the panel's OFF or the console's `off`.  The 1.85
 *         goes dark on the cell and says so and runs on on USB. */
void node_latch_off(void);

/**
 * @brief The power's last step: backlight, message, low cell.
 * @param o Receives it.
 */
void node_latch_view(ncore_latch_out_t *o);

/**
 * @brief AUTO OFF and DIM AFTER in force.
 * @param auto_off receives AUTO OFF, min
 * @param dim      receives DIM AFTER, s
 */
void node_latch_get(uint8_t *auto_off, uint8_t *dim);

/**
 * @brief Keep and apply AUTO OFF and DIM AFTER (NVS namespace "latch").
 * @param auto_off AUTO OFF, min: 0, 5, 10 or 30
 * @param dim      DIM AFTER, s: 0, 10, 30 or 60
 * @return true when both are choices and NVS kept them
 */
bool node_latch_set(uint8_t auto_off, uint8_t dim);

/** @brief Register the console's `power` (AUTO OFF, DIM AFTER). */
void node_latch_console_register(void);

/**
 * @brief The angle role's readings for the round faces (node_ang.c): the
 *        angle against the screen zero, the node axis's quality, the
 *        calibration, the LENGTH in force (the linked panel's once it wrote
 *        one, else the node's own) and CALIBRATE's face under way.
 * @param v Receives them; zeroed when the role does not run.
 * @return false when the angle role is not running
 */
bool node_ang_view(naf_live_t *v);

/**
 * @brief The node's own ZERO from its face, refused while a panel is
 *        linked (node_ang_policy.h).
 * @return what it gave
 */
naf_zero_t node_ang_zero_local(void);

/**
 * @brief The angle role's settings and the board's AUTO OFF and DIM AFTER.
 * @param s Receives them.
 */
void node_ang_set_get(naf_set_t *s);

/**
 * @brief Keep and apply the settings of the round SETUP: NODE AXIS, LENGTH
 *        and ARC SCALE in NVS namespace "ang" (keys "axis", "len", "arc"),
 *        AUTO OFF and DIM AFTER in "latch" (node_latch_set()).
 * @param s The settings, each one of its choices.
 * @return true when every value was kept
 */
bool node_ang_set_save(const naf_set_t *s);

/**
 * @brief CALIBRATE's step @p step begins: its face gathered from now on;
 *        step 0 clears the faces gathered before and makes the round
 *        CALIBRATE the gathering's owner until node_ang_cal_end().
 * @param step 0 to NAF_CAL_STEPS - 1
 * @return false while the console's `ang cal face` gathers, or for a later
 *         step without step 0: nothing is gathered
 */
bool node_ang_cal_begin(unsigned step);

/**
 * @brief The round CALIBRATE's face under way: taken once still for 2s
 *        (nang_cal_take()); the console's gathering is never polled here.
 * @return true once it is taken; false while CALIBRATE does not own the
 *         gathering
 */
bool node_ang_cal_poll(void);

/**
 * @brief Solve the 6 faces and keep the calibration in NVS.
 * @param g_mg  receives each face's calibrated |g| in the steps' order, mg
 * @param saved receives whether NVS kept it
 * @return true when the solve was accepted; the calibration is in force
 */
bool node_ang_cal_solve(uint16_t g_mg[NAF_CAL_STEPS], bool *saved);

/** @brief The round CALIBRATE ended: no face is gathered for it; the
 *         console's gathering is left alone. */
void node_ang_cal_end(void);

/** @brief Register the console's `ang` (node_ang.c). */
void node_ang_console_register(void);

/** @brief The display's frame that node_board_start() set up, for the
 *         faces (node_rdisp.c).
 *  @return NC_LCD_W x NC_LCD_H RGB565 pixels in PSRAM, 360 x 360 on the
 *          1.85, 280 x 240 on the 1.69; NULL without a display */
uint16_t *node_board_frame(void);

/** @brief Whether a power message of the latch stands: the switch-off's
 *         warning or choice, BATTERY EMPTY, ON USB (node_latch.c).
 *  @return true while one does */
bool node_board_power_msg(void);

#if NC_I2C_SHARED
/** @brief The board's one I2C bus, which the touch controller and the
 *         role's sensors share (node_ws169.c): opened by
 *         node_board_start(), before any role or task uses it.
 *  @return the bus; NULL when it did not open */
i2c_master_bus_handle_t node_board_i2c(void);

/** @brief Take the shared I2C bus: a reset of the bus and the reads of the
 *         touch controller and the IMU, one at a time.  The driver's own
 *         lock does not cover i2c_master_bus_reset(). */
void node_board_i2c_take(void);

/** @brief Give the shared I2C bus back (node_board_i2c_take()). */
void node_board_i2c_give(void);
#endif

/** @brief Take the display: its frame and its bus, one task at a time.
 *         Every draw into the frame and every flush holds it. */
void node_board_lcd_take(void);

/** @brief Give the display back (node_board_lcd_take()). */
void node_board_lcd_give(void);

/**
 * @brief A touch read for the latch's dimming, AUTO OFF and the
 *        switch-off's focus (node_latch.c); from `disp` each step.
 * @param down  a finger is on the glass
 * @param turns the touch zones' detents of this step
 */
void node_latch_touch(bool down, int32_t turns);

/**
 * @brief OFF or KEEP ON tapped on the switch-off's popup: the latch's next
 *        step answers the choice with it (node_latch.c).
 * @param off OFF; false: KEEP ON
 */
void node_latch_pick(bool off);

/** @brief Whether the round GUI draws the screen now (node_rdisp.c): from
 *         its first frame on, every face and the power messages;
 *         node_ws185.c's face draws before that.
 *  @return true once it draws; false before `disp` runs */
bool node_disp_owns_screen(void);
#endif

/** @brief The role the node runs (node_role.c): set before anything else
 *         starts, never NULL after node_role_wake() or node_role_start(). */
extern const node_role_t *node_role;

/**
 * @brief At a timer wake: the role the node ran before its sleep, from RTC
 *        memory.
 * @return true when one was kept and the image offers it
 */
bool node_role_wake(void);

/**
 * @brief Whether a role has every hook it cannot run without: the servo
 *        role its part of node_ble.c, whole.
 * @param r the role
 * @return true when it may start
 */
bool node_role_whole(const node_role_t *r);

/** @brief At a full start, after NVS: the stored role when the image offers
 *         it, else the image's default; kept in RTC memory for timer
 *         wakes.  The servo role without its write gate (node_role_t's ble)
 *         is refused: a STOP would find nobody.  Its refused() runs, and
 *         the log says it.
 *  @return true when the role may start; false: start nothing */
bool node_role_start(void);

/**
 * @brief A change of role from CONTROL (RCNODE_OP_ROLE) or the console:
 *        kept in NVS, then the node restarts in it after 200ms; refused
 *        while the role is busy or a firmware update runs.
 * @param role RCNODE_ROLE_*
 * @return NCORE_ROLE_TAKE when it restarts, else why not (ncore_role.h)
 */
int node_role_set(uint8_t role);

/** @brief Register the console's `role` command. */
void node_role_console_register(void);

/* ---------------------------------------------------------- Bluetooth */

/**
 * @brief Start NimBLE: the GATT server, the name and the advertising.
 *
 * @param role RCNODE_ROLE_*.
 */
void node_ble_start(uint8_t role);

/**
 * @brief Queue a STREAM packet for notification.  Without a subscriber the
 *        packet is dropped and not counted; a full queue or a stack without
 *        a buffer drops it and counts it in node_ble_dropped().
 *
 * @param b The packet.
 * @param n Its length, RCNODE_PKT_MAX or less; RCNODE_PKT_LONG or less on
 *          the servo role.
 */
void node_ble_stream(const uint8_t *b, size_t n);

/**
 * @brief The next STREAM sequence number.
 *
 * @return The number, wrapping at 256.
 */
uint8_t node_ble_stream_seq(void);

/**
 * @brief Publish a status: kept for reads, notified when STATUS is
 *        subscribed, and queued on STREAM while STREAM is subscribed.
 *
 * The panel's central (protocols/bleuart) subscribes to one characteristic,
 * STREAM, so the status travels there as well; its seq is STATUS's own, not
 * node_ble_stream_seq()'s.
 *
 * @param s The status; its seq and t_node are written here.
 */
void node_ble_status(rcnode_status_t *s);

/** @brief Whether a central is connected.  @return true when one is. */
bool node_ble_linked(void);

/** @brief Whether the node advertises now.  @return true while it does. */
bool node_ble_advertising(void);

/** @brief Whether STREAM notifications are on.  @return true when they are. */
bool node_ble_subscribed(void);

/** @brief STREAM packets not sent, wrapping.  @return The count. */
uint16_t node_ble_dropped(void);

/** @brief The link's RSSI (received signal strength indication).
 *  @param dbm Receives dBm.  @return true with a link. */
bool node_ble_rssi(int8_t *dbm);

/** @brief The advertised name, "" before the stack is up.  @return The name. */
const char *node_ble_name(void);

/** @brief The node's own address, least significant byte first; zeros
 *  before the stack is up.  @return 6 bytes. */
const uint8_t *node_ble_addr(void);

/** @brief End the link and stop advertising, before a sleep. */
void node_ble_stop(void);

/** @brief End the link; advertising runs again after it (the unbind). */
void node_ble_drop(void);

/**
 * @brief Hold advertising off, or let it run again: the display node's
 *        SETUP holds it off, so no panel links while it is open.
 * @param on true holds it off.
 */
void node_ble_hold_adv(bool on);

/** @brief The node's own name changed: the GAP name and the scan response
 *  take it; advertising that runs restarts with it. */
void node_ble_rename(void);

/* ------------------------------------------------- the node's settings */

/**
 * @brief Read the settings from NVS (node_store.h), before the role starts.
 * @param power The role keeps a shunt and an INA228 address.
 */
void node_set_start(bool power);

/** @brief The values in force.  @param out Receives them. */
void node_set_vals(nst_vals_t *out);

/** @brief The last panel's language.  @return RCNODE_LANG_*. */
uint8_t node_set_lang(void);

/**
 * @brief The display node's SETUP saved: stored, applied (the part set up
 *        again, the name advertised), CONFIG sent when asked for.
 * @param v The values.
 * @return NST_CH_* of what changed.
 */
unsigned node_set_setup_save(const nst_vals_t *v);

/**
 * @brief A panel's write the settings own: CONFIG, NAME, I228, SHUNT, FRONT, and
 *        LANG, whose language is kept.  From the `node` task.
 * @param c The write.
 */
void node_set_control(const rcnode_ctl_t *c);

/** @brief The link ended: CONFIG is no longer sent, nor its LENGTH, nor
 *  RCNODE_T_PWR_FRONT. */
void node_set_link_end(void);

/**
 * @brief The angle role's own LENGTH, which CONFIG carries in its 32-byte
 *        form once the central wrote RCNODE_OP_LENGTH on the link; a change
 *        sends CONFIG when asked for.
 * @param mm LENGTH, mm; 0 none
 */
void node_set_own_len(uint16_t mm);

/**
 * @brief The linked panel's PWR-key unbind (ncore_latch_out_t's unbind):
 *        the `node` task sends STATUS with RCNODE_ST_UNBIND and ends the
 *        link 300ms later.  Nothing without a link.
 */
void node_unbind(void);

/** @brief The shunt in force, for INFO.  @return µΩ. */
uint16_t node_set_shunt(void);

/** @brief The range choice in force.  @return RCNODE_RANGE_*. */
uint8_t node_set_range(void);

#if !CONFIG_RCNODE_ROLE_SERVO
/**
 * @brief A new shunt for `pwr`: the part set up again at its next tick.
 * @param uohm The shunt, µΩ.
 */
void node_pwr_set_shunt(uint16_t uohm);

/**
 * @brief A new address setting for `pwr`: the search starts again.
 * @param setting RCNODE_I228_AUTO or 0x40 to 0x4F.
 */
void node_pwr_set_addr(uint8_t setting);

/**
 * @brief A new voltage factor and current direction for `pwr`: the part set
 *        up again at its next tick.
 * @param factor   The factor, 0.001 steps; one rcnode_factor_ok() refuses
 *                 changes nothing.
 * @param reversed The board measures a discharge as a negative current.
 */
void node_pwr_set_front(uint16_t factor, bool reversed);

/**
 * @brief Which of the shunt, the address setting and the voltage factor is not
 *        known.  While one is
 *        not, `pwr` measures and sends no value.  Called after the setter of
 *        what became known.
 * @param no nst_unread()'s NST_CH_*, 0 for all known.
 */
void node_pwr_set_unread(unsigned no);

/**
 * @brief A new range choice for `pwr`: the part set up again at its next
 *        tick when the ADCRANGE changes.
 * @param choice RCNODE_RANGE_*.
 */
void node_pwr_set_range(uint8_t choice);

/**
 * @brief The power role's bus for the display node's I2C SCAN: every
 *        address of 0x08 to 0x77 probed, the INA228s found by their IDs.
 * @param out Receives the result.
 */
void node_pwr_scan(nscan_t *out);
#endif

/**
 * @brief A control write the node itself handles (SLEEP, OFF), or any write
 *        for the role, handed from the host task to the `node` task.
 *
 * @param c The write.
 */
void node_control_post(const rcnode_ctl_t *c);

/**
 * @brief The link ended, from the host task: the link's generation counts
 *        on.  The `node` task runs the link's end behind every write the
 *        link queued and before the first write of the next link
 *        (node_linkgen_end_due()).
 */
void node_link_end_post(void);

/* ------------------------------------------------------------ battery */

/** @brief Set up the ADC (analogue-to-digital converter) on the divider's
 *  pin: a one-shot read on the power node (node_bat.c), the calibration of
 *  the stream's battery channel on the balance node (node_bal.c).  Runs
 *  once a start; a second call does nothing. */
void node_bat_init(void);

/**
 * @brief Read the cell: 16 samples averaged on the power node, the mean of
 *        the stream's battery samples since the last read on the balance
 *        node.
 *
 * @return mV; NODE_BAT_ERR (node_policy.h) when the ADC or its calibration
 *         fails.
 */
uint16_t node_bat_read(void);

/* ---------------------------------------------------------- the node */

/** @brief The console's hold: true keeps the node awake.  @param on The hold. */
void node_stay(bool on);

/** @brief Whether the console holds the node awake.  @return The hold. */
bool node_staying(void);

/** @brief Ask the `node` task to sleep now (the console's `sleep`). */
void node_sleep_now(void);

/** @brief Ask the `node` task to switch off now (the console's `off`). */
void node_off_now(void);

/** @brief The status as last published.  @param s Receives it. */
void node_last_status(rcnode_status_t *s);

/** @brief Start the console's REPL on USB Serial/JTAG. */
void node_console_start(void);

/** @brief The node's µs clock, 64 bits.  @return µs since the start. */
uint64_t node_us(void);

#if NODE_BOARD_LED
/* ------------------------------------------------------ the status LED */

/** @brief Start `led`: the board's status LED shows the link and an
 *         update's BOOT key window (node_led.c, ncore_led.h). */
void node_led_start(void);

/** @brief The LED dark, `led` ended and its data line held low through
 *         deep sleep; before a sleep, an off or a restart.  At most about
 *         120ms. */
void node_led_off(void);
#endif

#if NODE_BOARD_DISPLAY
/* ---------------------------------------------------------- the display */

/** @brief The power role's I2C bus, which the touch controller shares.
 *  @return The bus; NULL when it did not start. */
i2c_master_bus_handle_t node_pwr_bus(void);

/** @brief Start `disp`: the display, the touch and the frames
 *         (node_disp.c; the 1.85's faces node_rdisp.c). */
void node_disp_start(void);

/** @brief Start `strip`: an all-off frame, then 25 updates a second
 *         (node_strip_rmt.c). */
void node_strip_start(void);

/** @brief The strip dark and IO44 let go before a sleep, an off or a
 *  restart (node_strip_quiesce()); `strip` sends nothing afterwards.  At
 *  most about 80ms. */
void node_strip_off(void);

/** @brief `strip`'s stack left at its lowest so far.
 *  @return Bytes; 0 when the task did not start. */
unsigned node_strip_stack_free(void);

/** @brief Set up the ILI9341V and its SPI bus, the backlight off.
 *  @return true when the display took its set-up. */
bool node_lcd_init(void);

/** @brief Switch the backlight.  @param on On, else off. */
void node_lcd_backlight(bool on);

/**
 * @brief Send a rectangle of the frame to the display.
 * @param fb The frame, 320 x 240 RGB565.
 * @param x  The left edge.
 * @param y  The top edge.
 * @param w  The width.
 * @param h  The height.
 */
void node_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h);
#endif

#ifdef __cplusplus
}
#endif
