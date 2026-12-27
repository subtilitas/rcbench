/**
 * @file
 * @brief The RP2350 pin driver of S.BUS out (protocols/sbus/rp2350/out_sbus.c),
 *         on a fake of the pico-sdk calls it makes: what it claims, what it
 *         leaves on the pad and when it refuses a frame.
 *
 * The fake keeps one state machine, its program space, one DMA channel and a
 * pad with the PIO's output latch.  It has no timing of its own: the DMA
 * channel is busy while the test says so and the clock is the test's.
 *
 * Under test:
 *  - a bind claims 1 state machine, 1 program and 1 DMA channel, puts the
 *    idle level (low) in the output latch before the pad is handed to the
 *    block, and leaves no frame on the pad; a second bind of the same pin
 *    changes nothing; a second pin is refused while OUT_SBUS_MAX_PINS (1)
 *    are bound;
 *  - a bind that finds no state machine or program space, or no DMA
 *    channel, claims nothing and leaves the pin as it found it;
 *  - a send writes the 25 words of the frame (sbus_frame_words()) where the
 *    DMA channel reads and starts it with 25 transfers; no send starts while
 *    the channel is busy or less than 3000us after the last start; a send
 *    exactly 3000us after is taken; the clock's wrap changes nothing; a
 *    frame refused leaves the words of the frame in flight untouched;
 *  - a release aborts the channel and the state machine, gives back
 *    everything it claimed, and leaves the pin an input; a send after it is
 *    refused; a release of a pin that is not bound changes nothing; a pin
 *    can be bound again;
 *  - NULL and unbound pins.
 *
 * Not tested here: the chip's pad, the state machine and the DMA handshake
 * (test_sbus_pio runs the program); that the pad shows no glitch at the bind.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "fake_pico_sbus.h"
#include "out_sbus.h"
#include "sbus.h"

/* ------------------------------------------------------------ the fake */

#define PINS 32u

static pio_hw_t g_pio_hw;
static struct {
    int      sm_claimed, program_added, dma_claimed;
    int      next_dma;
    bool     refuse_pio, refuse_dma;
    bool     sm_on, dma_busy;
    uint32_t dma_count;
    const volatile void *dma_read;
    volatile void *dma_write;
    bool     dma_aborted;
    bool     latch[PINS];          /* the PIO's output latch */
    bool     latch_set[PINS];      /* the latch was written */
    bool     pio_func[PINS];       /* the pad belongs to the PIO */
    bool     sio_out[PINS];
    bool     input_en[PINS];
    bool     pad_high_ever[PINS];  /* the pad was high at some moment */
    uint32_t now;
} fk;

const pio_program_t sbus_tx_program = { -1 };

static void pad_check(uint pin)
{
    /* The pad: the latch while the PIO has it and drives it, the SIO's level
     * else.  The latch is the stop level, low, from the first moment. */
    const bool high = fk.pio_func[pin] ? fk.latch[pin] : fk.sio_out[pin];
    if (high) {
        fk.pad_high_ever[pin] = true;
    }
}

void dma_channel_abort(uint ch) { (void)ch; fk.dma_aborted = true; fk.dma_busy = false; }
void dma_channel_unclaim(uint ch) { (void)ch; --fk.dma_claimed; }

int dma_claim_unused_channel(bool required)
{
    (void)required;
    if (fk.refuse_dma) {
        return -1;
    }
    ++fk.dma_claimed;
    return fk.next_dma++;
}

dma_channel_config dma_channel_get_default_config(uint ch)
{
    dma_channel_config c;
    (void)ch;
    memset(&c, 0, sizeof(c));
    return c;
}

void channel_config_set_transfer_data_size(dma_channel_config *c,
                                           enum dma_channel_transfer_size s)
{
    c->data_size = (uint32_t)s;
}

void channel_config_set_read_increment(dma_channel_config *c, bool on)
{
    c->read_inc = on;
}

void channel_config_set_write_increment(dma_channel_config *c, bool on)
{
    c->write_inc = on;
}

void channel_config_set_dreq(dma_channel_config *c, uint dreq) { c->dreq = dreq; }

static dma_channel_config g_cfg;

void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger)
{
    (void)ch;
    g_cfg = *c;
    fk.dma_write = write;
    fk.dma_read = read;
    fk.dma_count = count;
    fk.dma_busy = trigger;
}

bool dma_channel_is_busy(uint ch) { (void)ch; return fk.dma_busy; }

void dma_channel_set_read_addr(uint ch, const volatile void *read, bool trigger)
{
    (void)ch;
    fk.dma_read = read;
    fk.dma_busy = fk.dma_busy || trigger;
}

void dma_channel_set_trans_count(uint ch, uint32_t count, bool trigger)
{
    (void)ch;
    fk.dma_count = count;
    if (trigger) {
        fk.dma_busy = true;
    }
}

void gpio_set_function(uint pin, enum gpio_function fn)
{
    fk.pio_func[pin] = fn != GPIO_FUNC_SIO;
    pad_check(pin);
}

void gpio_set_dir(uint pin, bool out) { (void)pin; (void)out; }
void gpio_set_input_enabled(uint pin, bool on) { fk.input_en[pin] = on; }

void pio_sm_set_enabled(PIO pio, uint sm, bool on)
{
    (void)pio;
    (void)sm;
    fk.sm_on = on;
}

void pio_sm_clear_fifos(PIO pio, uint sm) { (void)pio; (void)sm; }

void pio_remove_program(PIO pio, const pio_program_t *prog, uint offset)
{
    (void)pio;
    (void)prog;
    (void)offset;
    --fk.program_added;
}

void pio_sm_unclaim(PIO pio, uint sm) { (void)pio; (void)sm; --fk.sm_claimed; }

bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range)
{
    (void)prog;
    (void)base;
    (void)count;
    (void)set_range;
    if (fk.refuse_pio) {
        return false;
    }
    *pio = &g_pio_hw;
    *sm = 1u;
    *offset = 7u;
    ++fk.sm_claimed;
    ++fk.program_added;
    return true;
}

void pio_sm_set_pins_with_mask64(PIO pio, uint sm, uint64_t values,
                                 uint64_t mask)
{
    (void)pio;
    (void)sm;
    for (uint p = 0; p < PINS; ++p) {
        if ((mask >> p) & 1u) {
            fk.latch[p] = ((values >> p) & 1u) != 0u;
            fk.latch_set[p] = true;
            pad_check(p);
        }
    }
}

void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint base, uint count,
                                    bool is_out)
{
    (void)pio;
    (void)sm;
    (void)base;
    (void)count;
    (void)is_out;
}

void pio_gpio_init(PIO pio, uint pin)
{
    (void)pio;
    fk.pio_func[pin] = true;
    pad_check(pin);
}

uint pio_get_dreq(PIO pio, uint sm, bool tx) { (void)pio; (void)tx; return sm + 100u; }

uint32_t time_us_32(void) { return fk.now; }

void sbus_tx_program_init(PIO pio, uint sm, uint offset, uint pin, float baud)
{
    (void)pio;
    (void)sm;
    (void)offset;
    (void)pin;
    CHECK_FEQ((double)baud, 100000.0);
}

/* ---------------------------------------------------------- the helpers */

static void fresh(void)
{
    /* Whatever a case left bound goes. */
    for (uint8_t p = 0u; p < PINS; ++p) {
        out_sbus_release(p);
    }
    memset(&fk, 0, sizeof(fk));
}

static uint8_t frame_of(uint8_t seed, uint8_t *bytes)
{
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        bytes[i] = (uint8_t)(seed + i * 7u);
    }
    return seed;
}

/* ----------------------------------------------------------- the cases */

TEST_CASE(a_bind_claims_one_of_each_and_the_pad_never_goes_high)
{
    fresh();
    CHECK(out_sbus_bind(5u));
    CHECK_EQ(fk.sm_claimed, 1);
    CHECK_EQ(fk.program_added, 1);
    CHECK_EQ(fk.dma_claimed, 1);
    CHECK(fk.sm_on);
    /* The idle level went into the latch before the block had the pad. */
    CHECK(fk.latch_set[5]);
    CHECK(!fk.latch[5]);
    CHECK(fk.pio_func[5]);
    CHECK(!fk.pad_high_ever[5]);
    CHECK(!fk.input_en[5]);
    /* No frame was sent, none is on the pin. */
    CHECK(!fk.dma_busy);
    CHECK(!out_sbus_busy(5u));
    /* One word a character, 25 of them, from the DMA to the FIFO. */
    CHECK_EQ(fk.dma_count, SBUS_FRAME_BYTES);
    CHECK_EQ(g_cfg.data_size, DMA_SIZE_32);
    CHECK_EQ(g_cfg.read_inc, 1u);
    CHECK_EQ(g_cfg.write_inc, 0u);
    CHECK_EQ(g_cfg.dreq, 101u);
    CHECK(fk.dma_write == &g_pio_hw.txf[1]);
}

TEST_CASE(a_second_bind_of_the_same_pin_changes_nothing_and_another_pin_is_refused)
{
    fresh();
    CHECK(out_sbus_bind(5u));
    CHECK(out_sbus_bind(5u));
    CHECK_EQ(fk.sm_claimed, 1);
    CHECK_EQ(fk.dma_claimed, 1);
    CHECK_EQ(fk.program_added, 1);
    CHECK_EQ(OUT_SBUS_MAX_PINS, 1u);
    CHECK(!out_sbus_bind(6u));
    CHECK_EQ(fk.sm_claimed, 1);
    CHECK_EQ(fk.dma_claimed, 1);
}

TEST_CASE(a_bind_without_a_state_machine_or_a_dma_channel_claims_nothing)
{
    fresh();
    fk.refuse_pio = true;
    CHECK(!out_sbus_bind(5u));
    CHECK_EQ(fk.sm_claimed, 0);
    CHECK_EQ(fk.program_added, 0);
    CHECK_EQ(fk.dma_claimed, 0);
    CHECK(!fk.pio_func[5]);
    fk.refuse_pio = false;
    fk.refuse_dma = true;
    CHECK(!out_sbus_bind(5u));
    CHECK_EQ(fk.sm_claimed, 0);          /* the program and machine came back */
    CHECK_EQ(fk.program_added, 0);
    CHECK_EQ(fk.dma_claimed, 0);
    CHECK(!fk.pio_func[5]);
    CHECK(!fk.sm_on);
    /* And the pin can be bound once the resources are there. */
    fk.refuse_dma = false;
    CHECK(out_sbus_bind(5u));
    CHECK_EQ(fk.sm_claimed, 1);
    CHECK_EQ(fk.dma_claimed, 1);
}

TEST_CASE(a_send_puts_the_25_words_where_the_dma_reads_and_starts_it)
{
    fresh();
    CHECK(out_sbus_bind(5u));
    uint8_t bytes[SBUS_FRAME_BYTES];
    uint32_t want[SBUS_FRAME_BYTES];
    (void)frame_of(0x31u, bytes);
    CHECK(sbus_frame_words(bytes, want));
    fk.now = 1000u;
    CHECK(out_sbus_send(5u, bytes));
    CHECK(fk.dma_busy);
    CHECK_EQ(fk.dma_count, SBUS_FRAME_BYTES);
    CHECK(memcmp((const void *)fk.dma_read, want, sizeof(want)) == 0);
    CHECK(out_sbus_busy(5u));
}

TEST_CASE(no_frame_starts_on_another_before_3000us_and_one_does_at_3000us)
{
    fresh();
    CHECK(out_sbus_bind(5u));
    uint8_t a[SBUS_FRAME_BYTES], b[SBUS_FRAME_BYTES];
    (void)frame_of(1u, a);
    (void)frame_of(2u, b);
    fk.now = 50000u;
    CHECK(out_sbus_send(5u, a));
    uint32_t in_flight[SBUS_FRAME_BYTES];
    memcpy(in_flight, (const void *)fk.dma_read, sizeof(in_flight));
    /* The channel is busy first. */
    fk.now += 100u;
    CHECK(!out_sbus_send(5u, b));
    /* The channel has finished (the last word is in the FIFO) but the line
     * is still sending the characters before it: 960us and more. */
    fk.dma_busy = false;
    fk.now = 50000u + 2999u;
    CHECK(out_sbus_busy(5u));
    CHECK(!out_sbus_send(5u, b));
    CHECK(memcmp((const void *)fk.dma_read, in_flight, sizeof(in_flight)) == 0);
    fk.now = 50000u + 3000u;
    CHECK(!out_sbus_busy(5u));
    CHECK(out_sbus_send(5u, b));
    uint32_t want[SBUS_FRAME_BYTES];
    CHECK(sbus_frame_words(b, want));
    CHECK(memcmp((const void *)fk.dma_read, want, sizeof(want)) == 0);
}

TEST_CASE(the_3000us_are_a_difference_of_stamps_across_the_wrap_of_the_clock)
{
    fresh();
    CHECK(out_sbus_bind(5u));
    uint8_t a[SBUS_FRAME_BYTES];
    (void)frame_of(9u, a);
    fk.now = 0u - 1000u;                       /* 1000us before the wrap */
    CHECK(out_sbus_send(5u, a));
    fk.dma_busy = false;
    fk.now = 1999u;                            /* 2999us after the start */
    CHECK(!out_sbus_send(5u, a));
    fk.now = 2000u;                            /* 3000us after */
    CHECK(out_sbus_send(5u, a));
}

TEST_CASE(a_release_aborts_gives_everything_back_and_a_send_after_it_is_refused)
{
    fresh();
    CHECK(out_sbus_bind(5u));
    uint8_t a[SBUS_FRAME_BYTES];
    (void)frame_of(3u, a);
    fk.now = 10u;
    CHECK(out_sbus_send(5u, a));
    out_sbus_release(5u);
    CHECK(fk.dma_aborted);
    CHECK(!fk.sm_on);
    CHECK_EQ(fk.sm_claimed, 0);
    CHECK_EQ(fk.program_added, 0);
    CHECK_EQ(fk.dma_claimed, 0);
    CHECK(!fk.pio_func[5]);                    /* an input again */
    CHECK(!out_sbus_send(5u, a));
    CHECK(!out_sbus_busy(5u));
    /* Another release changes nothing. */
    out_sbus_release(5u);
    out_sbus_release(6u);
    CHECK_EQ(fk.sm_claimed, 0);
    CHECK_EQ(fk.dma_claimed, 0);
    /* And the pin binds again, on a pad that is low again. */
    memset(fk.pad_high_ever, 0, sizeof(fk.pad_high_ever));
    CHECK(out_sbus_bind(5u));
    CHECK(!fk.pad_high_ever[5]);
    fk.now = 20u;
    CHECK(out_sbus_send(5u, a));              /* a fresh bind has no frame on the pin */
}

TEST_CASE(null_and_unbound_arguments_are_refused)
{
    fresh();
    uint8_t a[SBUS_FRAME_BYTES];
    (void)frame_of(5u, a);
    CHECK(!out_sbus_send(5u, a));              /* not bound */
    CHECK(!out_sbus_busy(5u));
    CHECK(out_sbus_bind(5u));
    CHECK(!out_sbus_send(5u, NULL));
    CHECK(!out_sbus_send(6u, a));              /* another pin */
    CHECK(!fk.dma_busy);
}

int main(void)
{
    RUN(a_bind_claims_one_of_each_and_the_pad_never_goes_high);
    RUN(a_second_bind_of_the_same_pin_changes_nothing_and_another_pin_is_refused);
    RUN(a_bind_without_a_state_machine_or_a_dma_channel_claims_nothing);
    RUN(a_send_puts_the_25_words_where_the_dma_reads_and_starts_it);
    RUN(no_frame_starts_on_another_before_3000us_and_one_does_at_3000us);
    RUN(the_3000us_are_a_difference_of_stamps_across_the_wrap_of_the_clock);
    RUN(a_release_aborts_gives_everything_back_and_a_send_after_it_is_refused);
    RUN(null_and_unbound_arguments_are_refused);
    return test_summary("sbus_line");
}
