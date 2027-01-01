/**
 * @file
 * @brief The RP2350 pin driver of the pulse input
 *        (protocols/pulse_in/rp2350/pulse_cap.c), on a fake of the pico-sdk
 *        calls it makes: what it claims, sets and gives back.
 *
 * Under test:
 *  - a start claims 1 state machine and 1 DMA (direct memory access) channel,
 *    puts the hold-off less 1 into the OSR (output shift register) before the
 *    receive FIFO (first in, first out) takes the transmit FIFO's room,
 *    clears X, and runs the machine last, at the entry `high`;
 *  - the channel writes 32-bit words without an end into a ring of 4kB on a
 *    4kB boundary, paced by the receive FIFO;
 *  - the pull-up is on while it runs, the pull-down after the stop, and the
 *    pin is never an output;
 *  - a start that is refused claims nothing and says why;
 *  - a stop clears the channel's enable before the abort (RP2350-E5);
 *  - the write position, the drop flag and the start time.
 *
 * The fake has no PIO (programmable input/output): test_pulse_pio runs the
 * program.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "fake_pico_pulse.h"
#include "pulse_cap.h"
#include "pulse_in.h"

enum { PULL_UP = 1, PULL_DOWN = 2 };
enum { EXEC_PULL = 0x8080, EXEC_X0 = 0xA023 };

static pio_hw_t pio_hw;
dma_hw_t fake_dma;
const pio_program_t pulse_cap_program = { 10 };

static struct {
    int      sms, channels;
    bool     no_pio, no_dma;
    uint32_t hz;
    uint64_t us;
    pio_sm_config cfg;
    uint     pc;
    bool     on, out, pio_pad;
    int      pull;
    uint32_t tx, osr, x;
    bool     has_tx;
    dma_channel_config dma;
    volatile uint32_t *write;
    const volatile void *read;
    uint32_t count;
    bool     dma_on;
} fk;

uint32_t clock_get_hz(int clock) { CHECK_EQ(clock, clk_sys); return fk.hz; }
uint64_t time_us_64(void) { return fk.us += 2u; }

pio_sm_config pulse_cap_program_get_default_config(uint offset)
{
    pio_sm_config c;
    CHECK_EQ(offset, 20u);
    memset(&c, 0, sizeof(c));
    return c;
}

void sm_config_set_jmp_pin(pio_sm_config *c, uint pin) { c->pin = pin; }

void sm_config_set_in_shift(pio_sm_config *c, bool right, bool autopush,
                            uint threshold)
{
    (void)threshold;
    c->right = right;
    c->autopush = autopush;
}

void sm_config_set_clkdiv_int_frac8(pio_sm_config *c, uint whole, uint8_t frac)
{
    CHECK_EQ(frac, 0u);
    c->divider = whole;
}

void sm_config_set_fifo_join(pio_sm_config *c, int join)
{
    c->joined = join == PIO_FIFO_JOIN_RX;
}

void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint pin, uint count,
                                    bool out)
{
    (void)pio; (void)sm; (void)pin; (void)count;
    fk.out = fk.out || out;
}

int pio_sm_init(PIO pio, uint sm, uint pc, const pio_sm_config *c)
{
    fk.pc = pc;
    fk.on = false;
    return pio_sm_set_config(pio, sm, c);
}

int pio_sm_set_config(PIO pio, uint sm, const pio_sm_config *c)
{
    CHECK(pio == &pio_hw);
    CHECK_EQ(sm, 1u);
    fk.has_tx = fk.has_tx && fk.cfg.joined == c->joined;   /* flushed */
    fk.cfg = *c;
    return 0;
}

void pio_sm_put(PIO pio, uint sm, uint32_t word)
{
    (void)pio; (void)sm;
    fk.has_tx = !fk.cfg.joined;            /* a joined FIFO takes none */
    fk.tx = word;
}

uint pio_encode_pull(bool if_empty, bool block)
{
    CHECK(!if_empty && !block);
    return EXEC_PULL;
}

uint pio_encode_mov(int dest, int src)
{
    CHECK(dest == pio_x && src == pio_null);
    return EXEC_X0;
}

void pio_sm_exec(PIO pio, uint sm, uint instr)
{
    (void)pio; (void)sm;
    if (instr == EXEC_PULL) {
        fk.osr = fk.has_tx ? fk.tx : fk.x;   /* an empty FIFO gives X */
    } else {
        fk.x = 0u;
    }
}

void pio_sm_set_enabled(PIO pio, uint sm, bool on)
{
    (void)pio; (void)sm;
    CHECK(!on || (fk.dma_on && fk.pio_pad && fk.cfg.joined));
    fk.on = on;
}

uint pio_get_dreq(PIO pio, uint sm, bool tx)
{
    (void)pio;
    return sm + (tx ? 0u : 4u);
}

void pio_gpio_init(PIO pio, uint pin)
{
    (void)pio;
    CHECK_EQ(pin, 14u);
    fk.pio_pad = true;
}

bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range)
{
    CHECK(prog == &pulse_cap_program && set_range);
    CHECK_EQ(base, 14u);
    CHECK_EQ(count, 1u);
    if (fk.no_pio) {
        return false;
    }
    *pio = &pio_hw;
    *sm = 1u;
    *offset = 20u;
    ++fk.sms;
    return true;
}

void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio,
                                       uint sm, uint offset)
{
    CHECK(prog == &pulse_cap_program && pio == &pio_hw);
    CHECK_EQ(sm, 1u);
    CHECK_EQ(offset, 20u);
    --fk.sms;
}

int dma_claim_unused_channel(bool required)
{
    CHECK(!required);
    if (fk.no_dma) {
        return -1;
    }
    ++fk.channels;
    return 3;
}

void dma_channel_unclaim(uint ch) { CHECK_EQ(ch, 3u); --fk.channels; }

void dma_channel_abort(uint ch)
{
    CHECK_EQ(fake_dma.ch[ch].al1_ctrl & DMA_CH0_CTRL_TRIG_EN_BITS, 0u);
    fk.dma_on = false;
}

dma_channel_config dma_channel_get_default_config(uint ch)
{
    dma_channel_config c;
    (void)ch;
    memset(&c, 0, sizeof(c));
    return c;
}

void channel_config_set_transfer_data_size(dma_channel_config *c, int size)
{
    c->size = (uint32_t)size;
}

void channel_config_set_read_increment(dma_channel_config *c, bool on)
{
    c->read_inc = on;
}

void channel_config_set_write_increment(dma_channel_config *c, bool on)
{
    c->write_inc = on;
}

void channel_config_set_ring(dma_channel_config *c, bool write, uint bits)
{
    c->ring_write = write;
    c->ring_bits = bits;
}

void channel_config_set_dreq(dma_channel_config *c, uint dreq)
{
    c->dreq = dreq;
}

uint32_t dma_encode_endless_transfer_count(void) { return 0xFFFFFFFFu; }

void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger)
{
    fk.dma = *c;
    fk.write = write;
    fk.read = read;
    fk.count = count;
    fk.dma_on = trigger;
    fake_dma.ch[ch].al1_ctrl = DMA_CH0_CTRL_TRIG_EN_BITS;
    fake_dma.ch[ch].write_addr = (uint32_t)(uintptr_t)write;
}

dma_channel_hw_t *dma_channel_hw_addr(uint ch) { return &fake_dma.ch[ch]; }
void hw_clear_bits(uint32_t *reg, uint32_t bits) { *reg &= ~bits; }

void gpio_init(uint pin) { CHECK_EQ(pin, 14u); fk.pio_pad = false; }
void gpio_pull_up(uint pin) { CHECK_EQ(pin, 14u); fk.pull = PULL_UP; }
void gpio_pull_down(uint pin) { CHECK_EQ(pin, 14u); fk.pull = PULL_DOWN; }

/* ------------------------------------------------------------------ cases */

static void fresh(void)
{
    pulse_cap_stop();
    memset(&fk, 0, sizeof(fk));
    memset(&pio_hw, 0, sizeof(pio_hw));
    fk.hz = PULSE_IN_SYS_HZ;
    fk.x = 77u;
}

TEST_CASE(a_start_sets_the_machine_and_the_ring_and_runs_it_last)
{
    fresh();
    fk.us = 1000u;
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_NS), PULSE_CAP_OK);
    CHECK(pulse_cap_running());
    CHECK_EQ(fk.sms, 1);
    CHECK_EQ(fk.channels, 1);
    CHECK(fk.on && !fk.out);
    CHECK_EQ(fk.pc, 22u);
    CHECK_EQ(fk.osr, 187u);
    CHECK_EQ(fk.x, 0u);
    CHECK_EQ(fk.cfg.pin, 14u);
    CHECK_EQ(fk.cfg.divider, 1u);
    CHECK(!fk.cfg.autopush);
    CHECK_EQ(fk.pull, PULL_UP);
    CHECK_EQ(pulse_cap_start_us(), 1003u);

    CHECK_EQ(fk.dma.size, DMA_SIZE_32);
    CHECK(!fk.dma.read_inc && fk.dma.write_inc && fk.dma.ring_write);
    CHECK_EQ(1u << fk.dma.ring_bits, PULSE_IN_RING_WORDS * 4u);
    CHECK_EQ((uintptr_t)fk.write % (PULSE_IN_RING_WORDS * 4u), 0u);
    CHECK(fk.write == pulse_cap_ring());
    CHECK(fk.read == &pio_hw.rxf[1]);
    CHECK_EQ(fk.dma.dreq, 5u);
    CHECK(fk.count == 0xFFFFFFFFu);
}

TEST_CASE(a_second_start_takes_the_place_of_the_first_on_a_cleared_ring)
{
    fresh();
    CHECK_EQ(pulse_cap_start(14u, 1u), PULSE_CAP_OK);
    CHECK_EQ(fk.osr, 0u);
    fk.write[0] = 5u;
    fk.write[PULSE_IN_RING_WORDS - 1u] = 6u;
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_MAX_NS), PULSE_CAP_OK);
    CHECK_EQ(fk.osr, 937u);
    CHECK_EQ(fk.sms, 1);
    CHECK_EQ(fk.channels, 1);
    CHECK_EQ(pulse_cap_ring()[0], 0u);
    CHECK_EQ(pulse_cap_ring()[PULSE_IN_RING_WORDS - 1u], 0u);
}

TEST_CASE(a_refused_start_claims_nothing_and_says_why)
{
    fresh();
    CHECK_EQ(pulse_cap_start(14u, 0u), PULSE_CAP_BAD);
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_MAX_NS + 1u), PULSE_CAP_BAD);
    fk.hz = 125000000u;
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_NS), PULSE_CAP_BAD);
    fk.hz = PULSE_IN_SYS_HZ;
    fk.no_pio = true;
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_NS), PULSE_CAP_NO_PIO);
    fk.no_pio = false;
    fk.no_dma = true;
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_NS), PULSE_CAP_NO_DMA);
    CHECK(!pulse_cap_running());
    CHECK_EQ(fk.sms, 0);
    CHECK_EQ(fk.channels, 0);
    CHECK_EQ(fk.pull, 0);
    CHECK(!fk.pio_pad);
    CHECK_EQ(pulse_cap_wr(), 0u);
    CHECK(!pulse_cap_dropped());
}

TEST_CASE(a_stop_gives_back_what_a_start_claimed)
{
    fresh();
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_NS), PULSE_CAP_OK);
    pulse_cap_stop();
    CHECK(!pulse_cap_running());
    CHECK(!fk.on && !fk.dma_on && !fk.pio_pad);
    CHECK_EQ(fk.sms, 0);
    CHECK_EQ(fk.channels, 0);
    CHECK_EQ(fk.pull, PULL_DOWN);
    pulse_cap_stop();
    CHECK_EQ(fk.sms, 0);
}

TEST_CASE(the_write_position_and_the_drop_flag_are_the_chips)
{
    fresh();
    CHECK_EQ(pulse_cap_start(14u, PULSE_IN_HOLD_NS), PULSE_CAP_OK);
    CHECK_EQ(pulse_cap_wr(), 0u);
    fake_dma.ch[3].write_addr += 4u * 1023u;
    CHECK_EQ(pulse_cap_wr(), 1023u);
    /* The flags the start cleared, then another machine's, then this one's:
     * a write of 1 clears it. */
    CHECK_EQ(pio_hw.fdebug, 2u);
    pio_hw.fdebug = 4u;
    CHECK(!pulse_cap_dropped());
    CHECK_EQ(pio_hw.fdebug, 4u);
    pio_hw.fdebug = 6u;
    CHECK(pulse_cap_dropped());
    CHECK_EQ(pio_hw.fdebug, 2u);
}

int main(void)
{
    RUN(a_start_sets_the_machine_and_the_ring_and_runs_it_last);
    RUN(a_second_start_takes_the_place_of_the_first_on_a_cleared_ring);
    RUN(a_refused_start_claims_nothing_and_says_why);
    RUN(a_stop_gives_back_what_a_start_claimed);
    RUN(the_write_position_and_the_drop_flag_are_the_chips);
    return test_summary("pulse_cap");
}
