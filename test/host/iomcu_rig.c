/**
 * @file
 * @brief The IOmcu's page files on the host: iomcu_rig.h.
 *
 * This file is what main.c and the drivers are to those files: the state
 * iomcu.h declares, the start, the pass, and the calls that end in hardware.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu_rig.h"

#include <string.h>

#include "iomcu_rsn_pio.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_control.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "link_pages_servo.h"
#include "link_pages_supply.h"
#include "out_dshot.h"
#include "out_ppm.h"
#include "out_pwm.h"
#include "outputs_pages.h"
#include "pd_uart.h"
#include "pico/stdlib.h"
#include "port_park.h"

#define BIT(pin) ((uint64_t)1u << (pin))

rig_t rig;

uint64_t pico_stub_us;
bool     pico_stub_gpio_level;

/* ------------------------------------------- the state main.c defines */

iomcu_state_t   s_state;
outputs_t       s_outputs;
servo_page_t    s_servo;
supply_page_t   s_supply;
pdmini_t        s_pd;
bool            s_pd_open;
uint8_t         s_pd_rate;
bool            s_supply_unsaved;
bool            s_supply_attach;
sense_page_t    s_sense;
tone_page_t     s_tone;
sense_snap_t    s_sense_snap;
sense_cmd_t     s_sense_cmd;
uint16_t        s_run_gen;
bool            s_edge_set;
uint16_t        s_edge_gen;
uint64_t        s_edge_us;
uint64_t        s_base_reserved;
prog_port_t     s_prog;
prog_supply_t   s_psup;
kst_port_t      s_kst;
hitec_port_t    s_hitec;
esc_port_t      s_esc;
yge_port_t      s_yge;
rx_port_t       s_rx_port;
bustel_port_t   s_bustel;
sbus_page_t     s_sbus_page;
link_dev_t      s_dev;
heartbeat_mon_t s_beat;
loop_watch_t    s_loop_watch;
uint32_t        s_now_ms;

/* ------------------------------------------------------ the pin drivers */

static bool pin_bind(uint8_t pin, uint16_t rate)
{
    if ((rig.refuse & BIT(pin)) != 0u) {
        return false;
    }
    rig.bound |= BIT(pin);
    rig.rate[pin] = rate;
    rig.pulse[pin] = 0u;
    rig.binds++;
    return true;
}

static void pin_release(uint8_t pin)
{
    rig.bound &= ~BIT(pin);
    rig.rate[pin] = 0u;
    rig.pulse[pin] = 0u;
    rig.releases++;
}

bool out_dshot_bind(uint8_t pin, uint16_t rate_kbit, bool bidirectional)
{
    (void)bidirectional;
    return pin_bind(pin, rate_kbit);
}

void out_dshot_release(uint8_t pin) { pin_release(pin); }

bool out_dshot_wake(uint8_t pin)
{
    (void)pin;
    return false;
}

void out_dshot_send(uint8_t pin, uint16_t value, bool telemetry)
{
    (void)pin;
    (void)value;
    (void)telemetry;
    rig.dshot++;
}

void out_dshot_stop(uint8_t pin) { (void)pin; }

bool out_dshot_poll(uint8_t pin, bool edt, dshot_telem_t *out)
{
    (void)pin;
    (void)edt;
    (void)out;
    return false;
}

bool out_ppm_bind(uint8_t pin, uint8_t channels, uint16_t rate_hz)
{
    (void)channels;
    return pin_bind(pin, rate_hz);
}

void out_ppm_release(uint8_t pin) { pin_release(pin); }

bool out_ppm_write(uint8_t pin, const uint16_t *channel_us, uint8_t channels)
{
    (void)pin;
    (void)channel_us;
    (void)channels;
    return true;
}

void out_ppm_stop(uint8_t pin) { (void)pin; }

bool out_pwm_bind(uint8_t pin, uint16_t rate_hz)
{
    return pin_bind(pin, rate_hz);
}

void out_pwm_release(uint8_t pin) { pin_release(pin); }

void out_pwm_write(uint8_t pin, uint16_t pulse_us)
{
    rig.pulse[pin] = pulse_us;
}

bool out_pwm_write_stamped(uint8_t pin, uint16_t pulse_us, uint64_t *frame_us)
{
    out_pwm_write(pin, pulse_us);
    if (frame_us != NULL) {
        *frame_us = pico_stub_us;
    }
    return true;
}

bool port_park(uint8_t pin)
{
    if ((rig.refuse & BIT(pin)) != 0u) {
        return false;
    }
    rig.parked |= BIT(pin);
    return true;
}

void port_unpark(uint8_t pin) { rig.parked &= ~BIT(pin); }

/* ------------------------------------------------- the PD mini's UART */

bool pd_open(void)
{
    rig.uart_tries++;
    rig.uart_open = !rig.uart_refused
                    && (rig.refuse & supply_page_pins(&s_supply)) == 0u;
    return rig.uart_open;
}

void pd_uart_close(void) { rig.uart_open = false; }

void pd_uart_baud(uint32_t baud) { (void)baud; }

void pd_uart_attach(void *ctx) { (void)ctx; }

void pd_uart_detach(void *ctx) { (void)ctx; }

void pd_uart_send(void *ctx, const uint8_t *p, size_t n)
{
    (void)ctx;
    (void)p;
    (void)n;
}

bool pd_uart_getc(uint8_t *b)
{
    (void)b;
    return false;
}

/* ------------------------------------ the flash, core 1, the board */

void out_store_save(const out_store_t *cfg, uint32_t now_ms)
{
    (void)now_ms;
    rig.saved = *cfg;
    rig.saves++;
}

bool out_store_failed(void) { return rig.store_failed; }

bool out_store_is_off(void) { return false; }

bool out_store_holds_supply(const uint16_t *supply)
{
    (void)supply;
    return rig.store_holds;
}

void sense_core1_order(const sense_cmd_t *cmd) { (void)cmd; }

bool sense_core1_snapshot(sense_snap_t *out)
{
    (void)out;
    return false;
}

bool update_hw_holds_arm(void) { return rig.update_refuses; }

bool update_hw_refuses_arm(uint8_t off, uint8_t n, const uint16_t *in)
{
    return rig.update_refuses && off == (uint8_t)LINK_CT_ARM && n != 0u
           && in[0] != 0u;
}

void     rsn_throttle_hold(void) { rig.throttle_holds++; }
uint16_t rsn_lock(void) { return rig.rail_lock; }
uint8_t  rsn_prog_refused(void) { return 0u; }
bool     rsn_esc_refused(void) { return false; }
void     rsn_prog_tell(void) {}
uint16_t rsn_faults(void) { return 0u; }
uint64_t thru_pins(void) { return 0u; }

/* --------------------------------------------------- the pages served */

/* main.c's lines for the pages the files above serve. */
static const link_page_t k_pages[] = {
    { LINK_PAGE_CONTROL,     LINK_CT_COUNT, control_read,  control_write },
    { LINK_PAGE_CHANNELS,    LINK_CH_COUNT, channels_read, channels_write },
    { LINK_PAGE_CHANNELS_HI, LINK_CH_COUNT, channels_hi_read,
      channels_hi_write },
    { LINK_PAGE_CHAN_CFG,    LINK_CC_COUNT, chan_cfg_read, chan_cfg_write },
    { LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT, chan_cfg_hi_read,
      chan_cfg_hi_write },
    { LINK_PAGE_OUTPUTS,     LINK_OS_COUNT, slots_read,    slots_write },
    { LINK_PAGE_OUTPUTS_HI,  LINK_OS_COUNT, slots_hi_read, slots_hi_write },
    { LINK_PAGE_BIND_CFG,    LINK_CC_COUNT, bind_cfg_read, bind_cfg_write },
    { LINK_PAGE_BIND_OUT,    LINK_OS_COUNT, bind_out_read, bind_out_write },
    { LINK_PAGE_BIND,        LINK_BD_COUNT, bind_read,     bind_write },
    { LINK_PAGE_SERVO,       LINK_SV_COUNT, servo_read,    servo_write },
    { LINK_PAGE_PROG,        LINK_PG_REGS,  prog_read,     prog_write },
    { LINK_PAGE_SUPPLY,      LINK_SP_COUNT, supply_read,   supply_write },
};

uint8_t rig_write(uint8_t page, uint8_t off, uint8_t n, const uint16_t *in)
{
    link_msg_t req = { .op = LINK_OP_WRITE, .page = page, .offset = off,
                       .count = n };
    link_msg_t reply;

    memcpy(req.regs, in, (size_t)n * sizeof(uint16_t));
    if (!link_dev_apply(&s_dev, &req, &reply)) {
        return 0xFFu;
    }
    return (reply.op == LINK_OP_ACK) ? 0u : (uint8_t)reply.regs[0];
}

uint8_t rig_put(uint8_t page, uint8_t off, uint16_t value)
{
    return rig_write(page, off, 1u, &value);
}

uint16_t rig_get(uint8_t page, uint8_t off)
{
    const link_msg_t req = { .op = LINK_OP_READ, .page = page, .offset = off,
                             .count = 1u };
    link_msg_t reply;

    if (!link_dev_apply(&s_dev, &req, &reply) || reply.op != LINK_OP_DATA) {
        return 0xFFFFu;
    }
    return reply.regs[0];
}

uint8_t rig_slot(uint8_t slot, uint16_t driver, uint16_t pin, uint8_t ch,
                 uint16_t rate)
{
    const uint16_t in[LINK_OS_STRIDE] = {
        driver, pin, (uint16_t)(((unsigned)ch << 8) | 1u), rate,
    };

    return rig_write(LINK_PAGE_OUTPUTS, (uint8_t)(slot * LINK_OS_STRIDE),
                     (uint8_t)LINK_OS_STRIDE, in);
}

bool rig_bound(uint8_t pin) { return (rig.bound & BIT(pin)) != 0u; }

/* ------------------------------------------------ the start and a pass */

void rig_pass(void)
{
    pico_stub_us += 1000u;
    s_now_ms = to_ms_since_boot(get_absolute_time());
    s_dev.last_request_ms = s_now_ms;
    s_dev.heard = true;

    const bool edge = (s_now_ms % HEARTBEAT_PERIOD_MS) == 0u;
    const safety_gate_t gate = safety_gate_step(&s_beat, edge, &s_dev,
                                                s_state.control, s_now_ms);
    if (gate.off) {
        outputs_arm(&s_outputs, false, s_now_ms);
    }
    const bool arm = safety_gate_arm_now(gate.arm, ports_quiet(),
                                         update_hw_holds_arm());
    outputs_arm_roles(&s_outputs, arm ? outputs_arm_roles_of(gate.roles) : 0u,
                      s_now_ms);
    ports_armed(arm);
    ports_exclusive();
    outputs_hw_ports_drive(ports_pulsing());
    outputs_step(&s_outputs, s_now_ms);
    outputs_hw_service(&s_outputs);
}

void rig_boot(void)
{
    memset(&rig, 0, sizeof(rig));
    rig.store_holds = true;
    pico_stub_us = 0u;
    s_now_ms = 0u;
    s_pd_open = false;
    s_supply_unsaved = false;
    s_supply_attach = false;
    memset(&s_state, 0, sizeof(s_state));
    memset(&s_kst, 0, sizeof(s_kst));
    memset(&s_hitec, 0, sizeof(s_hitec));
    memset(&s_rx_port, 0, sizeof(s_rx_port));
    memset(&s_bustel, 0, sizeof(s_bustel));
    memset(&s_esc, 0, sizeof(s_esc));
    memset(&s_yge, 0, sizeof(s_yge));
    memset(&s_beat, 0, sizeof(s_beat));
    memset(&s_loop_watch, 0, sizeof(s_loop_watch));
    memset(&s_sbus_page, 0, sizeof(s_sbus_page));
    memset(&s_psup, 0, sizeof(s_psup));
    s_psup.pin = LINK_PS_NO_PIN;

    outputs_chan_cfg_defaults(s_state.chan_cfg);
    outputs_chan_cfg_defaults(&s_state.chan_cfg[LINK_CC_COUNT]);
    servo_page_init(&s_servo);
    outputs_init(&s_outputs, 0u);
    s_base_reserved = outbind_reserved_mask(IOMCU_BOARD_ID)
                      | IOMCU_RESERVED_PINS;
    outputs_reserve_pins(&s_outputs, s_base_reserved);
    supply_page_init(&s_supply);
    sense_page_init(&s_sense);
    tone_page_init(&s_tone);
    (void)outputs_set_role(&s_outputs, CH_THROTTLE, OUT_ROLE_THROTTLE);
    outputs_chan_cfg_apply(&s_outputs, s_state.chan_cfg);
    outputs_slots_apply(&s_outputs, s_state.slots);
    out_stage_init(&s_stage, s_state.chan_cfg, s_state.slots);
    outputs_channels_from_bank(&s_outputs, s_state.channels);
    outputs_hw_init();
    prog_port_init(&s_prog, IOMCU_PROG_PORTS);
    hw_apply();

    const outbind_roles_t *roles = outbind_roles(IOMCU_BOARD_ID);
    uint16_t kept[PROG_PORT_KEPT_COUNT];
    if (roles != NULL) {
        out_store_t cfg;
        out_store_cfg_defaults(&cfg);
        board_fix_store(roles, &cfg);
        memcpy(kept, cfg.prog, sizeof(kept));
    } else {
        prog_port_defaults(kept, PROG_PORT_DEFAULT_PIN);
    }
    prog_port_restore_fn(&s_prog, kept, 0u, &s_outputs, 0u);
    reserve_held();
    ports_apply();
    link_dev_init(&s_dev, k_pages,
                  (uint8_t)(sizeof(k_pages) / sizeof(k_pages[0])), &s_state,
                  0u);
    /* Until the heartbeat has settled; then the panel's CLEAR. */
    for (unsigned ms = 0u; ms < 2u * HEARTBEAT_SETTLE_MS; ++ms) {
        rig_pass();
    }
    (void)rig_put(LINK_PAGE_CONTROL, LINK_CT_CLEAR, LINK_CLEAR_MAGIC);
    rig_pass();
}

/* ---------------------------------------------- before and after a write */

void rig_shot(rig_shot_t *s)
{
    memset(s, 0, sizeof(*s));
    s->state = s_state;
    memcpy(s->slot, s_outputs.slot, sizeof(s->slot));
    memcpy(s->channel, s_outputs.channel, sizeof(s->channel));
    s->reserved = s_outputs.reserved;
    s->prog = s_prog;
    s->bound = rig.bound;
    s->parked = rig.parked;
    memcpy(s->rate, rig.rate, sizeof(s->rate));
    s->slots = bound_slots();
    s->servo_hz = servo_page_hz(&s_servo);
    s->saves = rig.saves;
}

/** @brief Whether two outputs of the bank are the same. */
static bool same_slot(const out_slot_t *a, const out_slot_t *b)
{
    return a->driver == b->driver && a->first_channel == b->first_channel
           && a->channels == b->channels && a->pin == b->pin
           && a->rate_hz == b->rate_hz;
}

/** @brief Whether two channels have the same set-up and command. */
static bool same_channel(const out_channel_t *a, const out_channel_t *b)
{
    return a->role == b->role && a->command == b->command
           && a->rest == b->rest && a->slew_per_s == b->slew_per_s
           && a->min_us == b->min_us && a->max_us == b->max_us;
}

const char *rig_changed(const rig_shot_t *s)
{
    if (memcmp(s->state.slots, s_state.slots, sizeof(s_state.slots)) != 0) {
        return "OUTPUTS";
    }
    if (memcmp(s->state.chan_cfg, s_state.chan_cfg, sizeof(s_state.chan_cfg))
        != 0) {
        return "CHAN_CFG";
    }
    if (memcmp(s->state.channels, s_state.channels, sizeof(s_state.channels))
        != 0) {
        return "CHANNELS";
    }
    for (unsigned i = 0u; i < OUT_MAX_SLOTS; ++i) {
        if (!same_slot(&s->slot[i], &s_outputs.slot[i])) {
            return "the bank's outputs";
        }
    }
    for (unsigned i = 0u; i < OUT_MAX_CHANNELS; ++i) {
        if (!same_channel(&s->channel[i], &s_outputs.channel[i])) {
            return "the bank's channels";
        }
    }
    if (s->reserved != s_outputs.reserved) {
        return "the reserved pins";
    }
    if (memcmp(s->prog.regs, s_prog.regs, sizeof(s_prog.regs)) != 0
        || s->prog.bound != s_prog.bound || s->prog.hz != s_prog.hz) {
        return "PROG";
    }
    if (s->bound != rig.bound || s->slots != bound_slots()) {
        return "the pins bound";
    }
    if (s->parked != rig.parked) {
        return "the pins parked";
    }
    if (memcmp(s->rate, rig.rate, sizeof(rig.rate)) != 0) {
        return "the pins' rates";
    }
    if (s->servo_hz != servo_page_hz(&s_servo)) {
        return "the SERVO rate";
    }
    if (s->saves != rig.saves) {
        return "the store";
    }
    return NULL;
}
