/**
 * @file
 * @brief The servo node(9x)'s hardware layer (IOMCU_BOARD=rsn9); see
 *        iomcu_rsn9_hw.h.
 *
 * The sampler (F1).  The ADC converts VIN_SENSE (input 2) and RAIL_SENSE
 * (input 6) in round robin, free-running at 48MHz / 2400 = 20,000
 * conversions a second: one pair every 100us.  Its FIFO raises ADC_IRQ_FIFO
 * at 2 entries, and the handler, at the highest priority on core 0, reads
 * each pair, keeps it, and judges it (rsn9_cut_at() against the counts of
 * the ADC_AVDD in force, rsn9_avdd_set()).  A VIN under 8.0V or
 * a RAIL over 9.0V while the rail is on takes RAIL_EN low in the handler
 * itself and latches the cut, whatever the rail controller does.  From the
 * conversion to RAIL_EN low: at most 2 pairs, 200us, plus the handler's
 * entry; under the 0.5ms of F1.  A filled FIFO (a flash window holds every
 * interrupt off) loses the pairing of the two inputs: the handler stops
 * the ADC, empties the FIFO and starts again on input 2.
 *
 * Flash windows.  The output store's and the update's windows run with
 * interrupts off for up to 42ms (loop_watch.h), so the sampler cannot cut
 * in one.  rsn9_window() runs before each and takes RAIL_EN low while the
 * rail is on (RSN9_CUT_WINDOW).
 *
 * The I2C buses.  I2C0 (SDA GPIO 4, SCL GPIO 1) is the sensor bus as well:
 * core 1's I2C queue owns it (sense_i2c.h), and every transaction the rail
 * controller makes on bus 0 -- the INA3221s at 0x40 to 0x42, the HUSB238
 * at 0x08 -- goes through that queue ahead of SENSE's
 * (sense_i2c_outside()), waited for at most SENSE_I2C_OUT_WAIT_US,
 * 2,500us; a wait that ends without a result, or any result but OK, is a
 * NACK to the controller.  I2C1 (SDA GPIO 34, SCL GPIO 39, the TPS55285
 * at 0x75) stays core 0's, at 400kHz with the SDK's blocking calls bounded
 * by a timeout: 1,000us plus 50us a byte.  A timeout resets the block.
 * I2C1 has no pull-ups while the converter is shut down (its pull-ups hang
 * on the converter's own supply), so every transaction on it then ends in
 * a NACK or a timeout.
 *
 * Neither F1 nor F13 depends on I2C0: the sampler's cut above takes
 * RAIL_EN low from the ADC interrupt, and the controller's REF readback of
 * F13 is on I2C1.
 *
 * The heartbeat pause of F8.  hb_pause_req() counts the request and keeps
 * the pause; the POWER page carries both in HB_PAUSE (rsn9_pause_reg()),
 * and the display reads it there and pauses its heartbeat once per new
 * count.
 *
 * On a chip before A4 (chip_gate_ok()) nothing is driven: RAIL_EN and every
 * PORT_EN stay low, the link refuses every write that drives, and STATUS
 * carries the chip's fault bit.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu_rsn9_hw.h"

#if defined(IOMCU_BOARD_RSN9) && IOMCU_BOARD_RSN9

#include <stdio.h>

#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "hardware/i2c.h"
#include "hardware/irq.h"
#include "hardware/structs/watchdog.h"
#include "hardware/sync.h"
#include "pico/stdlib.h"

#include "chip_gate.h"
#include "iomcu.h"
#include "iomcu_rsn_pio.h"
#include "link_pages_identity.h"
#include "i2c_txq.h"
#include "rsn9_pins.h"
#include "rsn9_power.h"
#include "sense_i2c.h"

_Static_assert(RSN9_FCS_RW_MASK
                   == (ADC_FCS_THRESH_BITS | ADC_FCS_DREQ_EN_BITS
                       | ADC_FCS_ERR_BITS | ADC_FCS_SHIFT_BITS
                       | ADC_FCS_EN_BITS),
               "rsn9_pins.h: FCS's read-write fields differ from the SDK's");
_Static_assert(RSN9_FCS_WC_MASK == (ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS),
               "rsn9_pins.h: FCS's write-1-to-clear flags differ from the SDK's");

/** @brief ADC clock divider: 48MHz / (2399 + 1) = 20,000 conversions/s. */
#define RSN9_ADC_CLKDIV    2399.0f
/** @brief FIFO entries that raise the interrupt: one pair. */
#define RSN9_ADC_THRESH    2u
/** @brief I2C clock, Hz: fast mode, the INA3221's limit. */
#define RSN9_I2C_HZ        400000u
/** @brief A transaction's timeout, us: this plus RSN9_I2C_BYTE_US a byte. */
#define RSN9_I2C_BASE_US   1000u
/** @brief A transaction's timeout per byte, us. */
#define RSN9_I2C_BYTE_US   50u
/** @brief LED half period on an A4 chip, ms. */
#define RSN9_LED_OK_MS      500u
/** @brief LED half period on a refused chip, ms. */
#define RSN9_LED_REFUSED_MS 100u

/** @brief The latest VIN_SENSE count. */
static volatile uint16_t s_vin_raw;
/** @brief The latest RAIL_SENSE count. */
static volatile uint16_t s_rail_raw;
/** @brief Pairs taken since the start. */
static volatile uint32_t s_pairs;
/** @brief Restarts of the sampler after a filled FIFO. */
static volatile uint32_t s_resyncs;
/** @brief The rail enable was taken high and not taken low since. */
static volatile bool s_rail_on;
/** @brief The cut latched (RSN9_CUT_*), until the enable is set false. */
static volatile uint8_t s_cut;
/** @brief The sampler runs. */
static bool s_adc_up;
/** @brief The chip is of the A4 stepping or later. */
static bool s_chip_ok;
/** @brief STATUS's fault bit for the chip (chip_gate_fault()). */
static uint16_t s_chip_fault;
/** @brief Heartbeat pauses asked of the display since the start (F8). */
static uint16_t s_pause_seq;
/** @brief How long the last one was asked for, ms; 0 when never. */
static uint16_t s_pause_ms;
/** @brief ADC_AVDD the counts are worked out for, mV (rsn9_avdd_set()). */
static uint16_t s_avdd_mv = RSN9_ADC_AVDD_MV;
/** @brief The lowest VIN_SENSE count of 8.0V at s_avdd_mv. */
static volatile uint16_t s_vin_ok_raw = RSN9_VIN_OK_RAW;
/** @brief The highest RAIL_SENSE count of 9.0V at s_avdd_mv. */
static volatile uint16_t s_rail_max_raw = RSN9_RAIL_MAX_RAW;

/* ------------------------------------------------------------ the pads */

/**
 * @brief One pin a plain output, driven low.
 *
 * @param pin  The GPIO.
 */
static void out_low(unsigned pin)
{
    gpio_init(pin);
    gpio_put(pin, false);
    gpio_set_dir(pin, GPIO_OUT);
}

/**
 * @brief One pin a plain input with the pulls given.
 *
 * @param pin   The GPIO.
 * @param up    Pull-up on.
 * @param down  Pull-down on.
 */
static void in_pulls(unsigned pin, bool up, bool down)
{
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_IN);
    gpio_set_pulls(pin, up, down);
}

/**
 * @brief One I2C pin: the block's function, no pulls (F4), 12mA (F5).
 *
 * @param pin  The GPIO.
 */
static void i2c_pin(unsigned pin)
{
    gpio_set_pulls(pin, false, false);
    gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_12MA);
    gpio_set_function(pin, GPIO_FUNC_I2C);
}

void rsn9_pins_off(void)
{
    out_low(RSN9_PIN_RAIL_EN);
    gpio_pull_down(RSN9_PIN_RAIL_EN);   /* as in reset, beside R408 */
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        out_low(rsn9_port_en_pin(k));
    }
    out_low(RSN9_PIN_LED);
    in_pulls(RSN9_PIN_CRIT_N, false, true);         /* F3 */
    in_pulls(RSN9_PIN_HEARTBEAT, false, true);      /* F3, until a frame */
    in_pulls(RSN9_PIN_TPS_INT_N, false, false);     /* F4 */
    in_pulls(RSN9_PIN_SW_FITTED, true, false);
    for (unsigned g = 0; g < RSN9_GPIOS; ++g) {
        if ((RSN9_NC_MASK & (1ull << g)) != 0u) {
            in_pulls(g, false, true);
        }
    }
    /* F12: the servo outputs' edges for DShot; every driver keeps it. */
    for (unsigned k = 0; k < RSN9_OUT_COUNT; ++k) {
        gpio_set_drive_strength(rsn9_out_pin(k), GPIO_DRIVE_STRENGTH_12MA);
    }
    /* F2: analogue, no pulls, no input buffer. */
    adc_gpio_init(RSN9_PIN_VIN_SENSE);
    adc_gpio_init(RSN9_PIN_RAIL_SENSE);
    i2c_pin(RSN9_PIN_I2C0_SDA);
    i2c_pin(RSN9_PIN_I2C0_SCL);
    i2c_pin(RSN9_PIN_I2C1_SDA);
    i2c_pin(RSN9_PIN_I2C1_SCL);
}

/* --------------------------------------------------------- the sampler */

/**
 * @brief The ADC stopped, its FIFO emptied and its flags cleared, then
 *        started again on VIN_SENSE: the pairing restored.
 */
static void adc_restart(void)
{
    adc_run(false);
    while ((adc_hw->cs & ADC_CS_READY_BITS) == 0u) {
        tight_loop_contents();          /* one conversion, 2us at most */
    }
    adc_fifo_drain();
    adc_hw->fcs = rsn9_fcs_ack(adc_hw->fcs);   /* the flags, set-up kept */
    adc_select_input(RSN9_ADC_VIN);
    adc_run(true);
}

/**
 * @brief ADC_IRQ_FIFO: each pair kept and judged; a cut takes RAIL_EN low
 *        here, independent of the rail controller (F1, F13).
 */
static void adc_isr(void)
{
    if ((adc_hw->fcs & (ADC_FCS_OVER_BITS | ADC_FCS_UNDER_BITS)) != 0u) {
        adc_restart();
        s_resyncs = s_resyncs + 1u;
        return;
    }
    while (adc_fifo_get_level() >= RSN9_ADC_THRESH) {
        const uint16_t vin  = adc_fifo_get();
        const uint16_t rail = adc_fifo_get();
        s_vin_raw  = vin;
        s_rail_raw = rail;
        s_pairs    = s_pairs + 1u;
        const uint8_t cut = rsn9_cut_at(vin, rail, s_vin_ok_raw, s_rail_max_raw);
        if (cut != RSN9_CUT_NONE && s_rail_on) {
            gpio_put(RSN9_PIN_RAIL_EN, false);
            s_rail_on = false;
            s_cut     = (uint8_t)(s_cut | cut);
        }
    }
}

/**
 * @brief The ADC in round robin on inputs 2 and 6, its FIFO interrupt at
 *        one pair, at the highest priority.
 */
static void adc_start(void)
{
    adc_init();
    adc_set_clkdiv(RSN9_ADC_CLKDIV);
    adc_set_round_robin((1u << RSN9_ADC_VIN) | (1u << RSN9_ADC_RAIL));
    adc_select_input(RSN9_ADC_VIN);
    adc_fifo_setup(true, false, RSN9_ADC_THRESH, false, false);
    irq_set_exclusive_handler(ADC_IRQ_FIFO, adc_isr);
    irq_set_priority(ADC_IRQ_FIFO, PICO_HIGHEST_IRQ_PRIORITY);
    adc_irq_set_enabled(true);
    irq_set_enabled(ADC_IRQ_FIFO, true);
    adc_run(true);
    s_adc_up = true;
}

/* -------------------------------------------------------------- the boot */

void rsn9_boot(uint16_t *identity)
{
    const uint8_t rev = rp2350_chip_version();
    const uint8_t rom = rp2350_rom_version();
    s_chip_ok    = chip_gate_ok(rev, rom);
    s_chip_fault = chip_gate_fault(rev, rom);
    identity[LINK_ID_CHIP_REV] = rev;
    identity[LINK_ID_ROM_VER]  = rom;
    /* Every PIO block at GPIO base 16, before any program is loaded. */
    place_boot();
    /* I2C0 is core 1's (sense_i2c_pin()); only I2C1 is set up here. */
    (void)i2c_init(i2c1, RSN9_I2C_HZ);
    adc_start();
    printf("rcbench-iomcu: rsn9, RP2350 revision %u, boot ROM %u: %s; port "
           "switches %s\n", (unsigned)rev, (unsigned)rom,
           s_chip_ok ? "A4 or later" : "BEFORE A4, NOTHING IS DRIVEN",
           gpio_get(RSN9_PIN_SW_FITTED) ? "not fitted" : "fitted");
}

bool rsn9_chip_refused(void)
{
    return !s_chip_ok;
}

void rsn9_link(link_dev_t *d)
{
    link_dev_refuse_drive(d, !s_chip_ok);
}

uint16_t rsn9_faults(void)
{
    return s_chip_fault;
}

/* ------------------------------------------------------ the rail enable */

/**
 * @brief The watchdog runs (F10): a hung core resets the chip, and the
 *        reset returns GPIO 35 to an input with its pull-down.
 *
 * @return true while the watchdog is enabled.
 */
static bool watchdog_on(void)
{
    return (watchdog_hw->ctrl & WATCHDOG_CTRL_ENABLE_BITS) != 0u;
}

/**
 * @brief RAIL_EN, under the rules of the header.
 *
 * @param ctx  Not used.
 * @param on   Ask for high; false takes it low and clears the latched cut.
 * @return     true when taken: low always, high only under the rules.
 */
static bool hw_rail_en(void *ctx, bool on)
{
    (void)ctx;
    bool taken = true;
    const uint32_t irq = save_and_disable_interrupts();
    if (!on) {
        gpio_put(RSN9_PIN_RAIL_EN, false);
        s_rail_on = false;
        s_cut     = RSN9_CUT_NONE;
    } else if (s_chip_ok && s_adc_up && s_pairs != 0u && watchdog_on()
               && s_cut == RSN9_CUT_NONE
               && rsn9_cut_at(s_vin_raw, s_rail_raw, s_vin_ok_raw,
                              s_rail_max_raw) == RSN9_CUT_NONE) {
        s_rail_on = true;
        gpio_put(RSN9_PIN_RAIL_EN, true);
    } else {
        taken = false;
    }
    restore_interrupts(irq);
    return taken;
}

/**
 * @brief PORT_EN of port @p k; never on a refused chip.
 *
 * @param ctx  Not used.
 * @param k    Port 0 to 8.
 * @param on   High or low.
 */
static void hw_port_en(void *ctx, uint8_t k, bool on)
{
    (void)ctx;
    if (k < RSN9_OUT_COUNT) {
        gpio_put(rsn9_port_en_pin(k), on && s_chip_ok);
    }
}

void rsn9_off(void)
{
    (void)hw_rail_en(NULL, false);
    for (uint8_t k = 0; k < RSN9_OUT_COUNT; ++k) {
        hw_port_en(NULL, k, false);
    }
}

void rsn9_window(void)
{
    const uint32_t irq = save_and_disable_interrupts();
    if (s_rail_on) {
        gpio_put(RSN9_PIN_RAIL_EN, false);
        s_rail_on = false;
        s_cut     = (uint8_t)(s_cut | RSN9_CUT_WINDOW);
    }
    restore_interrupts(irq);
}

uint8_t rsn9_cut(void)
{
    return s_cut;
}

void rsn9_pass(uint32_t now, uint32_t last_rx_ms)
{
    const bool down = rsn9_hb_pull_down(last_rx_ms != 0u,
                                        (uint32_t)(now - last_rx_ms));
    gpio_set_pulls(RSN9_PIN_HEARTBEAT, false, down);
    const uint32_t half = s_chip_ok ? RSN9_LED_OK_MS : RSN9_LED_REFUSED_MS;
    gpio_put(RSN9_PIN_LED, ((now / half) & 1u) != 0u);
}

/* ------------------------------------------------------- the I2C buses */

/**
 * @brief The block of bus @p bus driven from core 0.
 *
 * @param bus  1 for I2C1.
 * @return     The block; NULL for another bus (I2C0 is core 1's).
 */
static i2c_inst_t *bus_of(uint8_t bus)
{
    return (bus == 1u) ? i2c1 : NULL;
}

/**
 * @brief One transaction on I2C0 through core 1's queue, as the
 *        interface's answer.
 *
 * @param addr  7-bit address.
 * @param wr    The bytes written.
 * @param wr_n  Their count.
 * @param rd    Receives the bytes read.
 * @param rd_n  Their count.
 * @return      0 on I2C_TXQ_OK; -1 on any other result, a wait that ended
 *              without one, or no bus.
 */
static int i2c0_xfer(uint8_t addr, const uint8_t *wr, size_t wr_n,
                     uint8_t *rd, size_t rd_n)
{
    return (sense_i2c_outside(addr, wr, wr_n, rd, rd_n, SENSE_I2C_OUT_WAIT_US)
            == (int)I2C_TXQ_OK) ? 0 : -1;
}

/**
 * @brief The SDK's answer as the interface's: 0 on success, negative
 *        otherwise; a timeout resets the block.
 *
 * @param b     The block.
 * @param rc    The SDK's count or error.
 * @param want  The count asked for.
 * @return      0 or -1.
 */
static int i2c_result(i2c_inst_t *b, int rc, size_t want)
{
    if (rc == PICO_ERROR_TIMEOUT) {
        (void)i2c_init(b, RSN9_I2C_HZ);
    }
    return (rc >= 0 && (size_t)rc == want) ? 0 : -1;
}

/**
 * @brief Write @p n bytes to @p addr on @p bus.
 *
 * @param ctx   Not used.
 * @param bus   0 or 1.
 * @param addr  7-bit address.
 * @param buf   The bytes.
 * @param n     Their count, 1 or more.
 * @return      0 on success, -1 on a NACK, a timeout or a bad argument.
 */
static int hw_i2c_wr(void *ctx, uint8_t bus, uint8_t addr, const uint8_t *buf,
                     size_t n)
{
    (void)ctx;
    if (bus == 0u) {
        return (buf == NULL || n == 0u) ? -1 : i2c0_xfer(addr, buf, n, NULL, 0u);
    }
    i2c_inst_t *b = bus_of(bus);
    if (b == NULL || buf == NULL || n == 0u) {
        return -1;
    }
    const uint32_t t = RSN9_I2C_BASE_US + RSN9_I2C_BYTE_US * (uint32_t)n;
    return i2c_result(b, i2c_write_timeout_us(b, addr, buf, n, false, t), n);
}

/**
 * @brief Read @p n bytes from register @p reg of @p addr on @p bus: the
 *        pointer written, a repeated START, the read.
 *
 * @param ctx   Not used.
 * @param bus   0 or 1.
 * @param addr  7-bit address.
 * @param reg   Register pointer.
 * @param buf   Takes the bytes.
 * @param n     Their count, 1 or more.
 * @return      0 on success, -1 on a NACK, a timeout or a bad argument.
 */
static int hw_i2c_rd(void *ctx, uint8_t bus, uint8_t addr, uint8_t reg,
                     uint8_t *buf, size_t n)
{
    (void)ctx;
    if (bus == 0u) {
        return (buf == NULL || n == 0u) ? -1 : i2c0_xfer(addr, &reg, 1u, buf, n);
    }
    i2c_inst_t *b = bus_of(bus);
    if (b == NULL || buf == NULL || n == 0u) {
        return -1;
    }
    const uint32_t t0 = RSN9_I2C_BASE_US + RSN9_I2C_BYTE_US;
    if (i2c_result(b, i2c_write_timeout_us(b, addr, &reg, 1u, true, t0), 1u)
        != 0) {
        return -1;
    }
    const uint32_t t = RSN9_I2C_BASE_US + RSN9_I2C_BYTE_US * (uint32_t)n;
    return i2c_result(b, i2c_read_timeout_us(b, addr, buf, n, false, t), n);
}

/* ------------------------------------------------- the rest of the view */

/**
 * @brief VIN from the latest pair.
 *
 * @param ctx  Not used.
 * @return     mV; 0 before the first pair.
 */
static uint16_t hw_vin_mv(void *ctx)
{
    (void)ctx;
    return (s_pairs != 0u) ? rsn9_vin_mv_at(s_vin_raw, s_avdd_mv) : 0u;
}

/**
 * @brief RAIL from the latest pair.
 *
 * @param ctx  Not used.
 * @return     mV; 0 before the first pair.
 */
static uint16_t hw_rail_mv(void *ctx)
{
    (void)ctx;
    return (s_pairs != 0u) ? rsn9_rail_mv_at(s_rail_raw, s_avdd_mv) : 0u;
}

/**
 * @brief CRIT_N's level.
 *
 * @param ctx  Not used.
 * @return     true while high: no critical alert.
 */
static bool hw_crit_n(void *ctx)
{
    (void)ctx;
    return gpio_get(RSN9_PIN_CRIT_N);
}

/**
 * @brief TPS_INT_N's level.
 *
 * @param ctx  Not used.
 * @return     true while high: no converter fault.
 */
static bool hw_tps_int_n(void *ctx)
{
    (void)ctx;
    return gpio_get(RSN9_PIN_TPS_INT_N);
}

/**
 * @brief The SW_FITTED strap.
 *
 * @param ctx  Not used.
 * @return     true when the port switches are fitted (the strap low).
 */
static bool hw_sw_fitted(void *ctx)
{
    (void)ctx;
    return !gpio_get(RSN9_PIN_SW_FITTED);
}

/**
 * @brief Whether the heartbeat monitor holds the line alive.
 *
 * @param ctx  Not used.
 * @return     true while edges arrive within the monitor's window.
 */
static bool hw_hb_running(void *ctx)
{
    (void)ctx;
    return s_beat.alive;
}

/**
 * @brief F8's request, counted and kept for the POWER page's HB_PAUSE.
 *
 * @param ctx  Not used.
 * @param ms   The pause asked for, ms.
 */
static void hw_hb_pause_req(void *ctx, uint16_t ms)
{
    (void)ctx;
    s_pause_seq = (uint16_t)(s_pause_seq + 1u);
    if (s_pause_seq == 0u) {
        s_pause_seq = 1u;           /* 0 stands for no request yet */
    }
    s_pause_ms  = ms;
}

/**
 * @brief The clock, ms since the start.
 *
 * @param ctx  Not used.
 * @return     ms.
 */
static uint32_t hw_now_ms(void *ctx)
{
    (void)ctx;
    return (uint32_t)to_ms_since_boot(get_absolute_time());
}

/** @brief The board as the rail controller sees it. */
static const rsn9_hw_t k_hw = {
    .ctx          = NULL,
    .i2c_wr       = hw_i2c_wr,
    .i2c_rd       = hw_i2c_rd,
    .vin_mv       = hw_vin_mv,
    .rail_mv      = hw_rail_mv,
    .rail_en      = hw_rail_en,
    .port_en      = hw_port_en,
    .crit_n       = hw_crit_n,
    .tps_int_n    = hw_tps_int_n,
    .sw_fitted    = hw_sw_fitted,
    .hb_running   = hw_hb_running,
    .hb_pause_req = hw_hb_pause_req,
    .now_ms       = hw_now_ms,
};

const rsn9_hw_t *rsn9_hw(void)
{
    return &k_hw;
}

uint16_t rsn9_pause_reg(void)
{
    return (s_pause_seq == 0u) ? 0u : rsn9_power_pause_reg(s_pause_seq, s_pause_ms);
}

bool rsn9_avdd_set(uint16_t mv)
{
    if (mv < RSN9_ADC_AVDD_MIN_MV || mv > RSN9_ADC_AVDD_MAX_MV) {
        return false;
    }
    const uint32_t irq = save_and_disable_interrupts();
    s_avdd_mv      = mv;
    s_vin_ok_raw   = rsn9_vin_ok_raw_at(mv);
    s_rail_max_raw = rsn9_rail_max_raw_at(mv);
    restore_interrupts(irq);
    return true;
}

uint16_t rsn9_avdd(void)
{
    return s_avdd_mv;
}

void rsn9_adc_raw(uint16_t *vin, uint16_t *rail)
{
    const uint32_t irq = save_and_disable_interrupts();
    *vin  = s_vin_raw;
    *rail = s_rail_raw;
    restore_interrupts(irq);
}

int rsn9_i2c_probe(uint8_t bus, uint8_t addr)
{
    if (bus == 0u) {
        /* A pointer write of 00h: a read without a pointer would read the
         * INA3221 register the controller last named, and a read of
         * Mask/Enable clears its flags. */
        static const uint8_t k_ptr = 0x00u;
        const int rc = sense_i2c_outside(addr, &k_ptr, 1u, NULL, 0u,
                                         SENSE_I2C_OUT_WAIT_US);
        if (rc == (int)I2C_TXQ_OK || rc == (int)I2C_TXQ_NACK_DATA) {
            return RSN9_PROBE_ACK;
        }
        return (rc == (int)I2C_TXQ_NACK_ADDR) ? RSN9_PROBE_NACK
                                              : RSN9_PROBE_TIMEOUT;
    }
    i2c_inst_t *b = bus_of(bus);
    if (b == NULL) {
        return RSN9_PROBE_NACK;
    }
    uint8_t byte = 0u;
    const int rc = i2c_read_timeout_us(b, addr, &byte, 1u, false,
                                       RSN9_I2C_BASE_US + RSN9_I2C_BYTE_US);
    if (rc == PICO_ERROR_TIMEOUT) {
        (void)i2c_init(b, RSN9_I2C_HZ);
        return RSN9_PROBE_TIMEOUT;
    }
    return (rc == 1) ? RSN9_PROBE_ACK : RSN9_PROBE_NACK;
}

bool rsn9_rail_en_level(void)
{
    return gpio_get_out_level(RSN9_PIN_RAIL_EN);
}

uint32_t rsn9_resyncs(void)
{
    return s_resyncs;
}

#endif /* IOMCU_BOARD_RSN9 */
