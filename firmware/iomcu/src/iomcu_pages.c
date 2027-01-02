/**
 * @file
 * @brief The IOmcu's own pages and the output pages: IDENTITY, STATUS,
 * CONTROL, BENCH, CHANNELS, CHAN_CFG, OUTPUTS, SERVO and PROG, and the glue
 * that makes the silicon agree with the bank.
 *
 * The rules are in
 * shared/outputs and shared/safety; see iomcu.h for the other files.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "iomcu.h"
#include "iomcu_rsn_pio.h"
#include "board_fix.h"
#include "iomcu_pins.h"

#include "sense_limit.h"
#include "sense_map.h"

#include "out_store.h"
#include "outputs_pages.h"
#include "rail_bind.h"
#include "pd_uart.h"
#include "update_hw.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_control.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_sense.h"
#include "link_pages_servo.h"
#include "link_pages_supply.h"

void identity_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    const iomcu_state_t *s = (const iomcu_state_t *)ctx;
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = s->identity[off + i];
    }
}

void control_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    const iomcu_state_t *s = (const iomcu_state_t *)ctx;
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = s->control[off + i];
    }
}

void status_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    iomcu_state_t *s = (iomcu_state_t *)ctx;
    /* As of the last pass rather than the last 50Hz sample: the panel
     * writes an arm once the heartbeat bit reads clear, and a bit up to
     * 20ms old would hold that arm back a poll. */
    status_gate(s);
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = s->status[off + i];
    }
}

/*
 * The numbers.  Read-only by construction: there is no write handler, so a
 * host that tries to set a measurement is refused with READ_ONLY rather than
 * quietly believed.
 */
void bench_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    const iomcu_state_t *s = (const iomcu_state_t *)ctx;
    for (uint8_t i = 0; i < n; ++i) {
        out[i] = s->bench[off + i];
    }
}

/*
 * The output pages: three pages, one bank.
 *
 * The rules (clamp, arm, slew, refuse an impossible range, refuse an unknown
 * driver) live in shared/outputs, so this end and the host end cannot hold
 * different opinions.  The IOmcu supplies the one thing only it knows,
 * whether it is safe to drive at all, by arming the bank rather than by
 * gating each write.
 *
 * A read returns the stored register array; a write validates and stores,
 * then re-derives the bank from the whole page so a partial write composes.
 */
/*
 * Keep what describes the outputs.
 *
 * The configuration is this board's, because the wires are this board's: a
 * panel that remembered a binding would reapply it to whatever is on the
 * bench now.  Nothing reaches flash here -- the request is taken later, by
 * the loop, once the bank has stopped driving.
 */
void save_outputs(const iomcu_state_t *s)
{
    /* Core 0's alone, and 416 bytes: off the stack. */
    static out_store_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    memcpy(cfg.slots, s->slots, sizeof(cfg.slots));
    memcpy(cfg.chan_cfg, s->chan_cfg, sizeof(cfg.chan_cfg));
    memcpy(cfg.slots_hi, &s->slots[LINK_OS_COUNT], sizeof(cfg.slots_hi));
    memcpy(cfg.chan_cfg_hi, &s->chan_cfg[LINK_CC_COUNT],
           sizeof(cfg.chan_cfg_hi));
    /* And the supply's wiring, so a restart can still switch a module off. */
    memcpy(cfg.supply, &s_supply.regs[LINK_SP_ENABLE], sizeof(cfg.supply));
    /* And the sensor bus's set-up, so its pins stay held across one. */
    memcpy(cfg.sense, &s_sense.sense[LINK_SN_ENABLE], sizeof(cfg.sense));
    /* And the phase tap's. */
    memcpy(cfg.tone, s_tone.cfg, sizeof(cfg.tone));
    /* And where the programming ports are, and what each carries. */
    prog_port_kept(&s_prog, cfg.prog);
    cfg.prog_func = prog_port_kept_func(&s_prog);
    /* And the INA3221s' map, in force or derived. */
    sense_map_kept(&s_sense, cfg.sense_map, &cfg.sense_map_set);
    /* And the current limits. */
    sense_limit_kept(&s_sense, cfg.sense_limit);
    /* The ports are numbered in J1's position order (rbmod_order.h),
     * V1's or V2's; every other board stays at V2's. */
    cfg.order = (outbind_rbmod_rev() == OUTBIND_RBMOD_V1)
                    ? OUT_STORE_ORDER_V1 : OUT_STORE_ORDER_POSITIONS;
    out_store_save(&cfg, s_now_ms);
}

/**
 * @brief Copies @p n registers of a page held from @p regs.
 *
 * link_dev_dispatch() has checked the window against the page's count.
 *
 * @param regs The page's first register.
 * @param off First register of the window.
 * @param n Number of registers.
 * @param out Receives the @p n values.
 */
static void page_window(const uint16_t *regs, uint8_t off, uint8_t n,
                        uint16_t *out)
{
    memcpy(out, &regs[off], (size_t)n * sizeof(uint16_t));
}

void channels_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    page_window(((const iomcu_state_t *)ctx)->channels, off, n, out);
}

void channels_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    page_window(&((const iomcu_state_t *)ctx)->channels[LINK_CH_COUNT], off,
                n, out);
}

/**
 * @brief A window of CHANNELS (@p base 0) or CHANNELS_HI (@p base
 *        LINK_CH_COUNT) stored and commanded.
 *
 * @param s The state.
 * @param base The page's first channel in s->channels.
 * @param off First register of the window.
 * @param n Number of registers.
 * @param in The @p n commands.
 * @return 0, or the refusal of outputs_channels_write().
 */
static uint8_t channels_put(iomcu_state_t *s, uint8_t base, uint8_t off,
                            uint8_t n, const uint16_t *in)
{
    const uint8_t nack = outputs_channels_write(&s->channels[base], off, n,
                                                in);
    if (nack != 0u) {
        return nack;
    }
    /*
     * Only what this frame carried.  Applying the whole page would stamp
     * every channel's clock on a write that named one of them, and the
     * timeout that returns an uncommanded output to rest is per channel
     * exactly so that one screen's traffic cannot hold another's output up.
     */
    outputs_channels_apply_n(&s_outputs, s->channels, (uint8_t)(base + off),
                             n, s_now_ms);
    return 0u;
}

uint8_t channels_write(void *ctx, uint8_t off, uint8_t n,
                              const uint16_t *in)
{
    return channels_put((iomcu_state_t *)ctx, 0u, off, n, in);
}

uint8_t channels_hi_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    return channels_put((iomcu_state_t *)ctx, (uint8_t)LINK_CH_COUNT, off, n,
                        in);
}

/**
 * @brief The tester's sweep pointed where the PROG page's TARGET says.
 *
 * A change returns the SERVO page's rate to 0 (servo_page_target()); true
 * when that moved the rate the slots run at, which then wants the slots
 * bound again.
 *
 * @return True when that moved the rate the slots run at, so the slots must
 *         be bound again.
 */
static bool target_sync(void)
{
    const uint16_t slots_hz = servo_page_slots_hz(&s_servo);
    const uint8_t target = prog_port_target(&s_prog);
    if (target != 0u) {
        (void)servo_page_target(&s_servo, &s_outputs,
                                prog_port_channel((uint8_t)(target - 1u)),
                                1u);
        servo_page_block(&s_servo, &s_outputs, false);
#if IOMCU_SBUS
    } else {
        /* One servo of an S.BUS line, or none until SBUS_CTL names it. */
        sbus_page_aim(&s_sbus_page, &s_outputs, &s_servo);
    }
#else
    } else {
        (void)servo_page_target(&s_servo, &s_outputs, 0u, 0u);
    }
#endif
    prog_port_rate(&s_prog, servo_page_hz(&s_servo));
    return servo_page_slots_hz(&s_servo) != slots_hz;
}

/**
 * @brief The slots bound now, at the rates they run at now.
 */
static void slots_rerate(void)
{
    uint16_t rate[OUT_MAX_SLOTS];
    outputs_slot_rates(&s_outputs, servo_page_slots_hz(&s_servo), rate);
    outputs_hw_apply_only(&s_outputs, rate, bound_slots());
    sense_page_bound(&s_sense, bound_slots());
}

void servo_target_apply(void)
{
    if (target_sync()) {
        slots_rerate();
    }
}

/**
 * @brief The programming ports' pins bound as the PROG page holds them: the
 * TARGET port at the SERVO rate while it names one, every other port at
 * PROG_PORT_RATE_HZ (prog_port_port_hz()).
 *
 * Never the pin the wire driver holds: it is the driver's until the KST or
 * HITEC port gives it back, and the page keeps the port's pulse switch and
 * target meanwhile.  The pins the wire driver holds, as a mask of ports.
 *
 * @return The programming ports whose pins the wire driver holds, one bit
 *         per port.
 */
static uint8_t ports_bind(void)
{
    uint8_t pin[LINK_PG_PORTS_MAX];
    uint16_t hz[LINK_PG_PORTS_MAX];
    const uint8_t wire = ports_wire();
    for (uint8_t i = 0; i < LINK_PG_PORTS_MAX; ++i) {
        pin[i] = ((wire & (1u << i)) != 0u) ? (uint8_t)PROG_PORT_NO_PIN
                                            : prog_port_pin(&s_prog, i);
        /* A DShot port's rate is its bit rate, in kbit/s. */
        hz[i] = ((prog_port_dshot(&s_prog) & (1u << i)) != 0u)
                    ? prog_port_kbit(&s_prog, i)
                    : prog_port_port_hz(&s_prog, i);
    }
    outputs_hw_ports(pin, hz, prog_port_parked(&s_prog),
                     prog_port_dshot(&s_prog), (uint8_t)PROG_PORT_CHANNEL0);
    return wire;
}

/*
 * The programming ports' pins made to agree with the PROG page (ports_bind()).
 * The tester's sweep is pointed where the page's TARGET says before and after
 * the binding, which can take the TARGET port's pin away.
 */
void ports_apply(void)
{
    if (target_sync()) {
        slots_rerate();
    }
    const uint8_t wire = ports_bind();
    prog_port_bound(&s_prog, (uint8_t)(outputs_hw_ports_bound() | wire));
    if (target_sync()) {
        slots_rerate();
    }
    /* Each page told what the other holds, so neither takes a write that
     * leaves a pulsing port's endpoint longer than its frame or two rates
     * on one slice: the PROG page the rate, the SERVO page the ports that
     * pulse and the ports that share a slice. */
    servo_page_ports(&s_servo, prog_port_pwm_channels(&s_prog),
                     prog_port_sliced_channels(&s_prog));
    sense_page_ports(&s_sense, ports_pulsing());
}

/*
 * The silicon made to agree with the bank, every slot at the rate it runs
 * at: its own, or the SERVO page's for a PWM surface while the tester's
 * target is the standard servo ports.  Only the slots in @p may_bind are
 * bound; hw_apply() binds every one.  The programming ports follow, on what
 * the slots leave.
 */
void hw_apply_only(uint16_t may_bind)
{
    (void)target_sync();
    uint16_t rate[OUT_MAX_SLOTS];
    outputs_slot_rates(&s_outputs, servo_page_slots_hz(&s_servo), rate);
    /* A slot the ESC_WIRE page holds stays unbound, whoever asks. */
    outputs_hw_apply_only(&s_outputs, rate, esc_port_may_bind(&s_esc, may_bind));
    /* And the SERVO_SENSE page told which slots render frames, so a
     * capture never arms on one the silicon left unbound. */
    sense_page_bound(&s_sense, bound_slots());
    ports_apply();
}

bool hw_return_slot(uint8_t slot)
{
    uint16_t rate[OUT_MAX_SLOTS];
    outputs_slot_rates(&s_outputs, servo_page_slots_hz(&s_servo), rate);
    const bool back = outputs_hw_return_slot(&s_outputs, rate, slot);
    sense_page_bound(&s_sense, bound_slots());
    ports_apply();
    return back;
}

void hw_apply(void)
{
    hw_apply_only(0xFFFFu);
}

bool bank_armed(const iomcu_state_t *s)
{
    return outputs_driving(&s_outputs) || s->control[LINK_CT_ARM] != 0u;
}

void chan_cfg_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    page_window(((const iomcu_state_t *)ctx)->chan_cfg, off, n, out);
}

void chan_cfg_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    page_window(&((const iomcu_state_t *)ctx)->chan_cfg[LINK_CC_COUNT], off,
                n, out);
}

/** @brief Why the last binding write was refused, a link_bind_why_t. */
static uint8_t s_bind_why;

uint8_t bind_refuse(uint8_t why, uint8_t nack)
{
    s_bind_why = why;
    return nack;
}

uint8_t bind_why(void) { return s_bind_why; }

/*
 * Both CHAN_CFG pages, judged and put in force: 0, or the reason with the
 * pages in force unchanged.  A CHAN_CFG or CHAN_CFG_HI write is the pages
 * with one window replaced and @p slots NULL; a BIND commit is the pages it
 * takes (out_stage_commit()), with the OUTPUTS pages it takes beside them
 * as @p slots, which saves once for all and passes @p save false.
 */
uint8_t chan_cfg_take(iomcu_state_t *s, const uint16_t *next,
                             const uint16_t *slots, bool save)
{
    /* Not a role, nor anything of a throttle channel, while the bench is
     * armed or has been asked to arm in this pass: the bank takes the ARM
     * register only after the link is served. */
    if (outputs_chan_cfg_armed_check(s->chan_cfg, next, bank_armed(s))
        != 0u) {
        return bind_refuse(LINK_BW_ARMED, LINK_NACK_BAD_VALUE);
    }
    /* Not a role change that would split a PWM slice under the SERVO
     * page's rate: refused whole, rather than taken with an output left
     * unbound. */
    if (outputs_chan_cfg_rate_check(&s_outputs, next,
                                    servo_page_slots_hz(&s_servo)) != 0u) {
        return bind_refuse(LINK_BW_RATE, LINK_NACK_BAD_VALUE);
    }
    /* Nor an endpoint longer than the frame of the PWM output that renders
     * it, judged with the slots a commit puts in force beside it. */
    if (outputs_chan_cfg_pulse_check(&s_outputs, next, slots,
                                     servo_page_slots_hz(&s_servo)) != 0u) {
        return bind_refuse(LINK_BW_PULSE, LINK_NACK_BAD_VALUE);
    }
    static uint16_t was[LINK_CC_ALL];
    memcpy(was, s->chan_cfg, sizeof(was));
    memcpy(s->chan_cfg, next, sizeof(s->chan_cfg));
    outputs_chan_cfg_apply(&s_outputs, s->chan_cfg);
    /* A channel whose role moved sits at its new rest: the CHANNELS page
     * reads that, not the command written under the old role. */
    outputs_channels_follow_roles(&s_outputs, was, s->chan_cfg, s->channels);
    /* A powered port whose output became a throttle (a slot's or a
     * PASS-THROUGH channel's role): off at this write (board 3). */
    rsn_throttle_hold();
    /* A channel that became a surface, or stopped being one, moves to or
     * from the SERVO page's rate. */
    hw_apply();
    if (save) {
        save_outputs(s);
    }
    return bind_refuse(LINK_BW_NONE, 0u);
}

/**
 * @brief A window of CHAN_CFG (@p base 0) or CHAN_CFG_HI (@p base
 *        LINK_CC_COUNT) written: both pages judged with it and put in force.
 *
 * @param s The state.
 * @param base The page's first register in s->chan_cfg.
 * @param off First register of the window.
 * @param n Number of registers.
 * @param in The @p n values.
 * @return 0, or the refusal.
 */
static uint8_t chan_cfg_put(iomcu_state_t *s, uint8_t base, uint8_t off,
                            uint8_t n, const uint16_t *in)
{
    static uint16_t next[LINK_CC_ALL];

    /* The output the ESC_WIRE page holds gets back what it had. */
    if (ports_slot_held()) {
        return bind_refuse(LINK_BW_ESC_WIRE, LINK_NACK_BUSY);
    }
    memcpy(next, s->chan_cfg, sizeof(next));
    const uint8_t nack = outputs_chan_cfg_write(&next[base], off, n, in);
    if (nack != 0u) {
        return bind_refuse(LINK_BW_VALUE, nack);
    }
    return chan_cfg_take(s, next, NULL, true);
}

uint8_t chan_cfg_write(void *ctx, uint8_t off, uint8_t n,
                              const uint16_t *in)
{
    return chan_cfg_put((iomcu_state_t *)ctx, 0u, off, n, in);
}

uint8_t chan_cfg_hi_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    return chan_cfg_put((iomcu_state_t *)ctx, (uint8_t)LINK_CC_COUNT, off, n,
                        in);
}

void slots_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    page_window(((const iomcu_state_t *)ctx)->slots, off, n, out);
}

void slots_hi_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    page_window(&((const iomcu_state_t *)ctx)->slots[LINK_OS_COUNT], off, n,
                out);
}

/* ------------------------------------------------- the programming ports */

void prog_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    prog_port_read(&s_prog, off, n, out);
}

/*
 * The PROG page.  A pin is judged against the slots, the board's own pins
 * and the ones the supply, the sensor bus and the phase tap hold, then
 * reserved against all of them and bound, or parked for a NONE port.  A
 * pin its function cannot hold is refused with the pins and functions as
 * they were.  No pin and no function changes while the bank is armed or
 * asked to arm, or while the KST or HITEC page holds a port; the port the
 * RX_CTL page holds keeps its pin and function until CLOSE, and the other
 * ports change as before.  On board 3
 * without the port switches no port takes a function on another output
 * while any programming session is open (rsn_lock()): LINK_NACK_BUSY.
 *
 * The pins are bound, at the rates the write leaves the ports at, before
 * the SERVO page follows a TARGET change: a refused write leaves the SERVO
 * rate, the sweep and the slots' rates as they were.
 */
uint8_t prog_write(void *ctx, uint8_t off, uint8_t n,
                          const uint16_t *in)
{
    const iomcu_state_t *s = (const iomcu_state_t *)ctx;
    /* On a board with soldered pins each port keeps its pin and FUNC NONE. */
    if (!board_fix_write_ok(outbind_roles(IOMCU_BOARD_ID), LINK_PAGE_PROG,
                            off, n, in)) {
        return LINK_NACK_BAD_VALUE;
    }
    sense_sync();
    const prog_port_t was = s_prog;
    uint16_t kept_was[PROG_PORT_KEPT_COUNT + 1u];
    uint16_t kept_now[PROG_PORT_KEPT_COUNT + 1u];
    prog_port_kept(&s_prog, kept_was);
    kept_was[PROG_PORT_KEPT_COUNT] = prog_port_kept_func(&s_prog);
    const uint8_t nack = prog_port_write(
        &s_prog, off, n, in, &s_outputs,
        supply_page_pins(&s_supply) | sense_page_held(&s_sense)
            | tone_page_pins(&s_tone),
        bank_armed(s) || ports_quiet() != 0u, s_now_ms);
    if (nack != 0u) {
        return nack;
    }
    /* The port the receiver line or the telemetry line holds keeps its pin and its function until
     * CLOSE: another output could take the pin and drive the receiver's
     * signal, or the line would listen on a pin the port no longer owns.
     * This holds no ARM and blocks no other port's change. */
    {
        for (uint8_t i = 0; i < prog_port_count(&s_prog); ++i) {
            if (rx_port_rebind_refused(&s_rx_port, i, prog_port_pin(&was, i),
                                       prog_port_pin(&s_prog, i),
                                       prog_port_func(&was, i),
                                       prog_port_func(&s_prog, i))
                || bustel_port_rebind_refused(&s_bustel, i,
                                              prog_port_pin(&was, i),
                                              prog_port_pin(&s_prog, i),
                                              prog_port_func(&was, i),
                                              prog_port_func(&s_prog, i))) {
                prog_port_revert(&s_prog, &was, &s_outputs);
                reserve_held();
                ports_apply();
                return LINK_NACK_BUSY;
            }
        }
    }
    /* Board 3 without the port switches: no port takes a function on
     * another output beside an open programming session. */
    if (rail_bind_refuses(rsn_lock(),
                          rail_bind_prog(&was, outbind_roles(IOMCU_BOARD_ID)),
                          rail_bind_prog(&s_prog,
                                         outbind_roles(IOMCU_BOARD_ID)))) {
        prog_port_revert(&s_prog, &was, &s_outputs);
        reserve_held();
        ports_apply();
        return LINK_NACK_BUSY;
    }
    reserve_held();
    (void)ports_bind();
    /* Every port that holds a pin has it held by its function -- bound to
     * the generator or to DShot, or parked -- or the write is undone: the
     * pins, the functions, the reservation and the silicon as before. */
    bool refused = false;
    for (uint8_t i = 0; i < prog_port_count(&s_prog); ++i) {
        if (prog_port_pin(&s_prog, i) != PROG_PORT_NO_PIN
            && (outputs_hw_ports_bound() & (1u << i)) == 0u
            && (prog_port_pin(&was, i) != prog_port_pin(&s_prog, i)
                || prog_port_func(&was, i) != prog_port_func(&s_prog, i))) {
            refused = true;
        }
    }
    if (!refused && s_supply_attach && !s_pd_open
        && supply_page_enabled(&s_supply)
        && (prog_port_dshot(&s_prog) & ~prog_port_dshot(&was)) != 0u) {
        /* The supply's UART waits for its save with its two state machines
         * free: a DShot port bound now may not take that PIO room.  Tried,
         * and let go again, as slots_take() and tone_write() do. */
        refused = !pd_open();
        if (!refused) {
            pd_uart_close();
        }
    }
    if (refused) {
        prog_port_revert(&s_prog, &was, &s_outputs);
        reserve_held();
        ports_apply();
        return LINK_NACK_BAD_VALUE;
    }
    ports_apply();
    /* A powered port whose output became a throttle goes off now. */
    rsn_throttle_hold();
    prog_port_kept(&s_prog, kept_now);
    kept_now[PROG_PORT_KEPT_COUNT] = prog_port_kept_func(&s_prog);
    if (memcmp(kept_was, kept_now, sizeof(kept_was)) != 0
        || out_store_failed()) {
        save_outputs(&s_state);
    }
    return 0u;
}

void servo_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    servo_page_read(&s_servo, off, n, out);
}

/*
 * Not saved: a restart drives every slot at the binding's rate again, so a
 * servo plugged in after it never meets a rate meant for another, and runs
 * no sweep.
 */
uint8_t servo_write(void *ctx, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    (void)ctx;
    const uint8_t nack = servo_page_write(&s_servo, off, n, in, &s_outputs,
                                          s_now_ms);
    if (nack != 0u) {
        return nack;
    }
    if (off == (uint8_t)LINK_SV_FRAME_HZ) {
        hw_apply();
    }
    return 0u;
}

/*
 * Both OUTPUTS pages, judged and put in force: 0, or the reason with the
 * pages, the bank and the silicon as they were.  The pages with one window
 * replaced for an OUTPUTS or OUTPUTS_HI write, the pages a BIND commit
 * takes, as chan_cfg_take().
 */
uint8_t slots_take(iomcu_state_t *s, const uint16_t *next, bool save)
{
    /* The reservation as of core 1's last tick: a bus that moved gives its
     * old pins back once core 1 has let them go. */
    sense_sync();
    /* On a board with soldered pins a driven slot sits on a servo output,
     * armed or not. */
    if (!board_fix_slots_ok(outbind_roles(IOMCU_BOARD_ID), next)) {
        return bind_refuse(LINK_BW_BOARD, LINK_NACK_BAD_VALUE);
    }
    /* Board 3 without the port switches: no slot comes on beside an open
     * programming session, judged against the sessions as they stand. */
    if (rail_bind_refuses(rsn_lock(),
                          rail_bind_slots(s->slots,
                                          outbind_roles(IOMCU_BOARD_ID)),
                          rail_bind_slots(next,
                                          outbind_roles(IOMCU_BOARD_ID)))) {
        return bind_refuse(LINK_BW_PORT, LINK_NACK_BUSY);
    }
    /* No slot changes under an armed bank, and the binding in force,
     * written again, is taken without binding anything anew. */
    if (bank_armed(s)) {
        const uint8_t nack = outputs_slots_armed_check(s->slots, next, true);
        return bind_refuse((nack != 0u) ? LINK_BW_ARMED : LINK_BW_NONE, nack);
    }
    /* Nor a slot on a programming port's pin, or a PWM slot beside one in
     * the silicon: a port is no standard servo port and lends no pin.  On
     * a board with soldered pins the servo outputs come first: a SERVO PWM
     * port on a PWM slot's slice goes back to NONE (prog_port_yield())
     * once the page is taken. */
    const uint8_t yield = (outbind_roles(IOMCU_BOARD_ID) != NULL)
                              ? (uint8_t)(prog_port_slots_yield(&s_prog, next)
                                          & ~ports_wire())
                              : 0u;
    if (prog_port_slots_check_yield(&s_prog, next, yield) != 0u) {
        return bind_refuse(LINK_BW_PORT, LINK_NACK_BAD_VALUE);
    }
    /* Nor one on a pin the supply holds: the bank would leave it unbound,
     * and a restart would drive it on the module's pin. */
    if (supply_page_slots_check(&s_supply, next) != 0u) {
        return bind_refuse(LINK_BW_SUPPLY, LINK_NACK_BAD_VALUE);
    }
    /* Nor on one the sensor bus holds, for the same reason: its set-up's
     * pins, and the ones core 1 has not let go of yet. */
    if (sense_page_slots_check(&s_sense, next) != 0u) {
        return bind_refuse(LINK_BW_SENSE, LINK_NACK_BAD_VALUE);
    }
    /* Nor on the phase tap's pin while the tap runs. */
    if (tone_page_slots_check(&s_tone, next) != 0u) {
        return bind_refuse(LINK_BW_TONE, LINK_NACK_BAD_VALUE);
    }
    /* Nor a slot bound beside a surface at another rate. */
    if (outputs_slots_rate_check(&s_outputs, next,
                                 servo_page_slots_hz(&s_servo)) != 0u) {
        return bind_refuse(LINK_BW_RATE, LINK_NACK_BAD_VALUE);
    }
    /* Nor a PWM slot at a rate whose frame is shorter than its channel's
     * endpoint. */
    if (outputs_slots_pulse_check(&s_outputs, next,
                                  servo_page_slots_hz(&s_servo)) != 0u) {
        return bind_refuse(LINK_BW_PULSE, LINK_NACK_BAD_VALUE);
    }
    prog_port_yield_t yielded;
    const uint16_t servo_hz = servo_page_hz(&s_servo);
    prog_port_yield(&s_prog, yield, &yielded);
    static uint16_t prev[LINK_OS_ALL];
    memcpy(prev, s->slots, sizeof(prev));
    const uint16_t bound_before = bound_slots();
    memcpy(s->slots, next, sizeof(s->slots));
    outputs_slots_apply(&s_outputs, s->slots);
    /* The bank has decided what the slots are; this makes the silicon agree
     * with it before the next pass renders anything. */
    hw_apply();
    /*
     * A slot the bank took that the silicon could not bind is refused
     * rather than kept unbound, whatever holds what it needs: a PIO state
     * machine, instruction memory or DMA channel of the phase tap or the
     * supply's UART, a PWM slice, a pin.  The slots this write changed and
     * the ones it unbound are judged; one an earlier write or a restart left
     * unbound does not refuse a write that did not touch it.  A restart
     * binds the outputs first, so a binding kept here that the silicon
     * refused would take the resource from the tap or the supply there.
     * outputs_bind_check() in shared/ decides; this is the glue.
     */
    uint16_t watch = (uint16_t)(outputs_slots_changed(prev, next)
                                | bound_before);
    if (s_pd_open) {
        watch = 0xFFFFu;   /* the UART holds two state machines: every slot */
    }
    bool refused = outputs_bind_check(&s_outputs, watch, bound_slots()) != 0u;
    uint8_t why = LINK_BW_SILICON;
    if (!refused && !s_pd_open && s_supply_attach) {
        /* The supply's UART waits for its save: the slots must leave it a
         * PIO block, tried now, or the attach would fail unseen. */
        refused = !pd_open();
        pd_uart_close();
        why = LINK_BW_PD_UART;
    }
    if (refused) {
        /* The bank as it was, and the silicon bound exactly as before: a
         * slot unbound then, retried by the trial, may not keep what a
         * slot bound then needs back. */
        memcpy(s->slots, prev, sizeof(prev));
        outputs_slots_apply(&s_outputs, s->slots);
        if (yield != 0u) {
            /* The ports as they were, the SERVO page's target on the port
             * again and its rate, which the change of target took. */
            prog_port_unyield(&s_prog, &yielded);
            (void)target_sync();
            servo_page_restore_hz(&s_servo, servo_hz);
        }
        hw_apply_only(bound_before);
        return bind_refuse(why, LINK_NACK_BAD_VALUE);
    }
    /* A powered port whose output became a throttle goes off now, before
     * the next pass renders a frame on it. */
    rsn_throttle_hold();
    if (save) {
        save_outputs(s);
    }
    return bind_refuse(LINK_BW_NONE, 0u);
}

/**
 * @brief A window of OUTPUTS (@p base 0) or OUTPUTS_HI (@p base
 *        LINK_OS_COUNT) written: both pages judged with it and put in force.
 *
 * @param s The state.
 * @param base The page's first register in s->slots.
 * @param off First register of the window.
 * @param n Number of registers.
 * @param in The @p n values.
 * @return 0, or the refusal.
 */
static uint8_t slots_put(iomcu_state_t *s, uint8_t base, uint8_t off,
                         uint8_t n, const uint16_t *in)
{
    static uint16_t next[LINK_OS_ALL];

    /* The output the ESC_WIRE page holds gets back what it had. */
    if (ports_slot_held()) {
        return bind_refuse(LINK_BW_ESC_WIRE, LINK_NACK_BUSY);
    }
    memcpy(next, s->slots, sizeof(next));
    const uint8_t nack = outputs_slots_write(&next[base], off, n, in);
    if (nack != 0u) {
        return bind_refuse(LINK_BW_VALUE, nack);
    }
    return slots_take(s, next, true);
}

uint8_t slots_write(void *ctx, uint8_t off, uint8_t n,
                           const uint16_t *in)
{
    return slots_put((iomcu_state_t *)ctx, 0u, off, n, in);
}

uint8_t slots_hi_write(void *ctx, uint8_t off, uint8_t n,
                       const uint16_t *in)
{
    return slots_put((iomcu_state_t *)ctx, (uint8_t)LINK_OS_COUNT, off, n,
                     in);
}

uint8_t control_write(void *ctx, uint8_t off, uint8_t n,
                             const uint16_t *in)
{
    iomcu_state_t *s = (iomcu_state_t *)ctx;
    /*
     * No ARM while the IOmcu's own firmware is being written or waits
     * for its BUY: the flash windows of the update stop this core for 19ms
     * at a time.  Refused before the page's rules run, so nothing of the
     * frame is stored; a disarm is always taken.
     */
    if (update_hw_refuses_arm(off, n, in)) {
        return LINK_NACK_NOT_ARMED;
    }
    /* Nor while a programming port is out of PWM: stored, it would arm the bank
     * in the pass the port returns, with no new ask. */
    if (safety_gate_hold_refuses_arm(ports_quiet() != 0u, off, n, in)) {
        return LINK_NACK_NOT_ARMED;
    }
    /*
     * The page's rules are link_control_write()'s and whether the bench may
     * arm is safety_gate_control_write()'s, both host-tested: every
     * register of the frame is validated before any is stored, so a refused
     * write leaves the page as it was and lifts no latch, and a CLEAR
     * releases the failsafe and the arm latch.  The decision is the
     * IOmcu's, not the panel's.
     */
    const uint8_t nack = safety_gate_control_write(s->control, off, n, in,
                                                   &s_beat, &s_dev);
    /* A CLEAR that was taken ends STATUS's WATCHDOG bit as well. */
    loop_watch_control(&s_loop_watch, off, n, nack);
    if (nack != 0u) {
        return nack;
    }
    /*
     * The throttle rides the control page rather than the CHANNELS page, so
     * a motor command keeps control priority on the wire; underneath it is
     * the same bank, so it is set here the same way a channel is.
     */
    const uint16_t thr = (uint16_t)(((uint32_t)s->control[LINK_CT_THROTTLE]
                                     * OUT_SPAN) / LINK_THROTTLE_MAX);
    (void)outputs_set(&s_outputs, CH_THROTTLE, thr, s_now_ms);
    /*
     * And the same command to the pins bound as motors.  CH_THROTTLE is off
     * the page and nothing renders it, so on its own it drives no pin: the
     * throttle screen would command a channel no slot reads while the ESC on
     * GP0 sat at its rest for ever.  Which channels are motors is the
     * binding's answer, carried as the role on the CHAN_CFG page, so a servo
     * bound beside a motor is left alone.  A programming port whose FUNC is
     * DShot is a motor too: its channel, past the page's, has the role.
     */
    (void)outputs_set_role_channels(&s_outputs, OUT_ROLE_THROTTLE,
                                    (uint8_t)(PROG_PORT_CHANNEL0
                                              + LINK_PG_PORTS_MAX),
                                    thr, s_now_ms);
    return 0;
}
