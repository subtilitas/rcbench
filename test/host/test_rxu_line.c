/*
 * The receiver line's RP2350 driver (protocols/rxuart/rp2350/rxu_line.c)
 * against a fake of the pico-sdk calls it makes (fake_pico_rxu/): what it
 * leaves on the pad.
 *
 * Under test: the pin is an input after the open even when an earlier use of
 * the same pin on the same PIO block (a PPM or DShot output) left the PIO's
 * output-enable latch set; the S.BUS input is inverted and pulled down, the
 * other buses pulled up; the resources are claimed at the open and given back
 * at the close.
 *
 * Not tested here: the chip.  test_rxu_pio runs the programs.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "hardware/pio.h"
#include "rxu_line.h"

#define PIN 13u
#define SYS_HZ 150000000u

/* --------------------------------------------------------------- the fake */

static pio_hw_t g_pio;
static dma_hw_t g_dma;
static timer_hw_t g_timer;
dma_hw_t *const dma_hw = &g_dma;
timer_hw_t *const timer0_hw = &g_timer;

static struct {
    bool     oe[NUM_BANK0_GPIOS];  /* the PIO's output-enable latch */
    bool     pio_func[NUM_BANK0_GPIOS];
    bool     sio_out[NUM_BANK0_GPIOS];
    bool     pull_up[NUM_BANK0_GPIOS], pull_down[NUM_BANK0_GPIOS];
    bool     inover_invert[NUM_BANK0_GPIOS];
    bool     input_en[NUM_BANK0_GPIOS];
    int      sm_claimed, dma_claimed, program_added;
    int      next_dma;
    unsigned set_count;           /* SET pins in the config: the default 0 */
} f;

static bool pad_driven(unsigned pin)
{
    return f.pio_func[pin] ? f.oe[pin] : f.sio_out[pin];
}

uint32_t clock_get_hz(enum clock_index c)
{
    (void)c;
    return SYS_HZ;
}

uint32_t time_us_32(void)
{
    return 0u;
}

void dma_channel_abort(uint ch)
{
    (void)ch;
}

void dma_channel_unclaim(uint ch)
{
    (void)ch;
    --f.dma_claimed;
}

int dma_claim_unused_channel(bool required)
{
    (void)required;
    ++f.dma_claimed;
    return f.next_dma++;
}

dma_channel_hw_t *dma_channel_hw_addr(uint ch)
{
    static dma_channel_hw_t h;

    (void)ch;
    return &h;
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

void channel_config_set_ring(dma_channel_config *c, bool write, uint bits)
{
    (void)write;
    c->ring_bits = bits;
}

void channel_config_set_dreq(dma_channel_config *c, uint dreq)
{
    c->dreq = dreq;
}

void channel_config_set_chain_to(dma_channel_config *c, uint ch)
{
    c->chain = ch;
}

void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger)
{
    (void)ch;
    (void)c;
    (void)write;
    (void)read;
    (void)count;
    (void)trigger;
}

void dma_channel_start(uint ch)
{
    (void)ch;
}

void gpio_init(uint pin)
{
    f.pio_func[pin] = false;
    f.sio_out[pin] = false;
}

void gpio_set_dir(uint pin, bool out)
{
    f.sio_out[pin] = out;
}

void gpio_set_pulls(uint pin, bool up, bool down)
{
    f.pull_up[pin] = up;
    f.pull_down[pin] = down;
}

void gpio_set_input_enabled(uint pin, bool on)
{
    f.input_en[pin] = on;
}

void gpio_set_inover(uint pin, enum gpio_override o)
{
    f.inover_invert[pin] = o == GPIO_OVERRIDE_INVERT;
}

uint pio_encode_set(enum pio_src_dest dest, uint value)
{
    return (uint)dest * 256u + value;
}

uint pio_encode_jmp(uint addr)
{
    return addr;
}

/* "set pindirs, 0" moves the pins of the SET range, which is empty here. */
void pio_sm_exec(PIO pio, uint sm, uint instr)
{
    (void)pio;
    (void)sm;
    (void)instr;
    (void)f.set_count;
}

void pio_sm_set_enabled(PIO pio, uint sm, bool on)
{
    (void)pio;
    (void)sm;
    (void)on;
}

void pio_sm_clear_fifos(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
}

void pio_sm_restart(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
}

void pio_sm_init(PIO pio, uint sm, uint pc, const pio_sm_config *c)
{
    (void)pio;
    (void)sm;
    (void)pc;
    (void)c;
}

void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint base, uint count,
                                    bool is_out)
{
    (void)pio;
    (void)sm;
    for (uint i = 0u; i < count; ++i) {
        f.oe[base + i] = is_out;
    }
}

uint pio_get_dreq(PIO pio, uint sm, bool tx)
{
    (void)pio;
    (void)sm;
    (void)tx;
    return 4u;
}

/* Hands the pad to the PIO: its output follows the latch as it stands. */
void pio_gpio_init(PIO pio, uint pin)
{
    (void)pio;
    f.pio_func[pin] = true;
    f.sio_out[pin] = false;
}

bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range)
{
    (void)prog;
    (void)base;
    (void)count;
    (void)set_range;
    *pio = &g_pio;
    *sm = 1u;
    *offset = 4u;
    ++f.sm_claimed;
    ++f.program_added;
    return true;
}

void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio,
                                       uint sm, uint offset)
{
    (void)prog;
    (void)pio;
    (void)sm;
    (void)offset;
    --f.sm_claimed;
    --f.program_added;
}

void sm_config_set_in_pin_base(pio_sm_config *c, uint base)
{
    c->in_pin = base;
}

void sm_config_set_jmp_pin(pio_sm_config *c, uint pin)
{
    c->jmp_pin = pin;
}

void sm_config_set_in_shift(pio_sm_config *c, bool right, bool autopush,
                            uint thresh)
{
    (void)autopush;
    c->in_right = right;
    c->in_thresh = thresh;
}

void sm_config_set_clkdiv_int_frac8(pio_sm_config *c, uint32_t i, uint8_t fr)
{
    c->div_int = i;
    c->div_frac = fr;
}

const pio_program_t rxu_rx8_program = { 0 };
const pio_program_t rxu_rx9_program = { 0 };

pio_sm_config rxu_rx8_program_get_default_config(uint offset)
{
    pio_sm_config c;

    (void)offset;
    memset(&c, 0, sizeof(c));
    return c;
}

pio_sm_config rxu_rx9_program_get_default_config(uint offset)
{
    return rxu_rx8_program_get_default_config(offset);
}

/* ----------------------------------------------------------------- tests */

static rxu_rings_t g_rings;
static rxu_line_t g_line;

static void fresh(void)
{
    memset(&f, 0, sizeof(f));
    memset(&g_pio, 0, sizeof(g_pio));
    rxu_line_init(&g_line);
}

TEST_CASE(a_pin_a_ppm_or_dshot_output_used_is_an_input_after_the_open)
{
    fresh();
    /* The earlier driver's teardown left the pad on SIO as an input and the
     * PIO's output enable set. */
    f.oe[PIN] = true;
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS),
             RXU_LINE_OK);
    CHECK(f.pio_func[PIN]);
    CHECK(!f.oe[PIN]);
    CHECK(!pad_driven(PIN));
}

TEST_CASE(a_clean_pin_stays_an_input_too)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_CRSF),
             RXU_LINE_OK);
    CHECK(!pad_driven(PIN));
    rxu_line_listen(&g_line);
    CHECK(!pad_driven(PIN));
}

TEST_CASE(sbus_is_inverted_with_a_pull_down_and_the_others_have_a_pull_up)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS),
             RXU_LINE_OK);
    rxu_line_listen(&g_line);
    CHECK(f.inover_invert[PIN]);
    CHECK(f.pull_down[PIN] && !f.pull_up[PIN]);
    CHECK(f.input_en[PIN]);
    rxu_line_close(&g_line);
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_IBUS),
             RXU_LINE_OK);
    rxu_line_listen(&g_line);
    CHECK(!f.inover_invert[PIN]);
    CHECK(f.pull_up[PIN] && !f.pull_down[PIN]);
}

TEST_CASE(a_park_releases_the_input_and_a_close_gives_everything_back)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS),
             RXU_LINE_OK);
    rxu_line_listen(&g_line);
    CHECK_EQ(f.sm_claimed, 1);
    CHECK_EQ(f.dma_claimed, 2);
    rxu_line_park(&g_line);
    CHECK(!f.input_en[PIN]);
    CHECK(f.pull_down[PIN]);
    rxu_line_close(&g_line);
    CHECK_EQ(f.sm_claimed, 0);
    CHECK_EQ(f.dma_claimed, 0);
    CHECK(!f.pio_func[PIN]);
    CHECK(!pad_driven(PIN));
}

TEST_CASE(a_bad_pin_ring_or_bus_opens_nothing)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, NUM_BANK0_GPIOS, 0u),
             RXU_LINE_ERR_ARG);
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, 99u), RXU_LINE_ERR_BUS);
    CHECK_EQ(f.sm_claimed, 0);
}

int main(void)
{
    RUN(a_pin_a_ppm_or_dshot_output_used_is_an_input_after_the_open);
    RUN(a_clean_pin_stays_an_input_too);
    RUN(sbus_is_inverted_with_a_pull_down_and_the_others_have_a_pull_up);
    RUN(a_park_releases_the_input_and_a_close_gives_everything_back);
    RUN(a_bad_pin_ring_or_bus_opens_nothing);
    return test_summary("rxu_line");
}
