/**
 * @file
 * @brief The telemetry line's RP2350 driver (protocols/btline/rp2350/
 *        btl_line.c) on a fake of the pico-sdk calls it makes
 *        (fake_pico_btl/): what it leaves on the pad and in which order, what
 *        it claims and gives back, and the characters it hands out.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "btl_line.h"
#include "hardware/pio.h"

#define PIN 13u
#define OFFSET 3u
#define JMP 0x1000u
#define DIR1 0x2001u
#define DIR0 0x2000u
#define PINS1 0x3001u

static struct {
    bool out, pull_up, pull_down, input, pio_func, inverted_in, inverted_out;
    enum gpio_drive_strength drive;
    enum gpio_slew_rate slew;
    bool enabled, parked_running;   /* a release of a machine not stopped */
    unsigned pc, restarts, loads;
    uint16_t code[BTL_PROGRAM_WORDS];
    pio_sm_config cfg;
    pio_hw_t hw;
    dma_channel_hw_t ch[2];
    unsigned claimed, free_ch;
    bool sm_claimed, pio_full;
    unsigned aborts;
    bool out_at_abort;              /* the pad's direction at a DMA abort */
    dma_channel_config cc[2];
    volatile void *to[2];
    const volatile void *from[2];
    uint32_t count[2];
    uint32_t sys_hz;
} g;

static const uint16_t k_code[BTL_PROGRAM_WORDS] = {
    0x6040, 0xe081, 0x6e01, 0x0082, 0xe080, 0x20a0,
    0x2020, 0xe627, 0x0fc5, 0x4001, 0x0e49, 0x4001,
};
const pio_program_t btline_program = { k_code, BTL_PROGRAM_WORDS };

pio_sm_config btline_program_get_default_config(uint offset)
{
    (void)offset;
    return (pio_sm_config){ 0 };
}
uint32_t clock_get_hz(enum clock_index c) { (void)c; return g.sys_hz; }

void dma_channel_abort(uint ch)
{
    (void)ch;
    ++g.aborts;
    g.out_at_abort = g.out_at_abort || g.out;
}
void dma_channel_unclaim(uint ch) { (void)ch; --g.claimed; ++g.free_ch; }
int dma_claim_unused_channel(bool required)
{
    (void)required;
    if (g.free_ch == 0u) {
        return -1;
    }
    --g.free_ch;
    return (int)g.claimed++;
}
dma_channel_hw_t *dma_channel_hw_addr(uint ch) { return &g.ch[ch]; }
dma_channel_config dma_channel_get_default_config(uint ch)
{
    (void)ch;
    return (dma_channel_config){ 0 };
}
void channel_config_set_transfer_data_size(dma_channel_config *c,
                                           enum dma_channel_transfer_size s)
{
    c->size = (uint32_t)s;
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
void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger)
{
    CHECK(trigger);
    g.cc[ch] = *c;
    g.to[ch] = write;
    g.from[ch] = read;
    g.count[ch] = count;
    g.ch[ch].transfer_count = 0xF0000000u | count;  /* mode bits on top */
}

void gpio_init(uint pin)
{
    CHECK_EQ(pin, PIN);
    g.pio_func = false;
    g.inverted_in = g.inverted_out = false;
    g.input = true;
    g.out = false;
}
void gpio_set_dir(uint pin, bool out) { (void)pin; g.out = out; }
void gpio_set_pulls(uint pin, bool up, bool down)
{
    (void)pin;
    g.pull_up = up;
    g.pull_down = down;
}
void gpio_set_input_enabled(uint pin, bool on) { (void)pin; g.input = on; }
void gpio_set_inover(uint pin, uint how)
{
    (void)pin;
    g.inverted_in = how == (uint)GPIO_OVERRIDE_INVERT;
}
void gpio_set_outover(uint pin, uint how)
{
    (void)pin;
    g.inverted_out = how == (uint)GPIO_OVERRIDE_INVERT;
}
void gpio_set_drive_strength(uint pin, enum gpio_drive_strength d)
{
    (void)pin;
    g.drive = d;
}
void gpio_set_slew_rate(uint pin, enum gpio_slew_rate s) { (void)pin; g.slew = s; }
enum gpio_drive_strength gpio_get_drive_strength(uint pin)
{
    (void)pin;
    return g.drive;
}
enum gpio_slew_rate gpio_get_slew_rate(uint pin) { (void)pin; return g.slew; }

uint pio_encode_set(enum pio_src_dest dest, uint value)
{
    return (dest == pio_pindirs ? DIR0 : PINS1 - 1u) | value;
}
uint pio_encode_jmp(uint addr) { return JMP | addr; }
void pio_sm_exec(PIO pio, uint sm, uint instr)
{
    (void)pio;
    (void)sm;
    if ((instr & JMP) != 0u && (instr & 0x2000u) == 0u) {
        g.pc = instr & 31u;
    } else if (instr == DIR0) {
        g.parked_running = g.parked_running || g.enabled;
        g.out = false;
    }
}
void pio_sm_set_enabled(PIO pio, uint sm, bool on)
{
    (void)pio;
    (void)sm;
    g.enabled = on;
    /* A machine started at `send` drives the pad. */
    g.out = on && g.pc == OFFSET + btline_offset_send ? true : g.out;
}
void pio_sm_clear_fifos(PIO pio, uint sm) { (void)pio; (void)sm; }
void pio_sm_restart(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    CHECK(!g.enabled);
    ++g.restarts;
}
int pio_sm_init(PIO pio, uint sm, uint pc, const pio_sm_config *c)
{
    (void)pio;
    (void)sm;
    g.pc = pc;
    g.cfg = *c;
    return 0;
}
uint pio_get_dreq(PIO pio, uint sm, bool tx)
{
    (void)pio;
    return sm + (tx ? 100u : 200u);
}
void pio_gpio_init(PIO pio, uint pin)
{
    (void)pio;
    (void)pin;
    CHECK(!g.out);      /* never handed over driving */
    g.pio_func = true;
    g.inverted_in = g.inverted_out = false;
}
bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range)
{
    CHECK_EQ(base, PIN);
    CHECK_EQ(count, 1u);
    CHECK(set_range);
    if (g.pio_full) {
        return false;
    }
    memcpy(g.code, prog->instructions, sizeof(g.code));
    ++g.loads;
    g.sm_claimed = true;
    *pio = &g.hw;
    *sm = 2u;
    *offset = OFFSET;
    return true;
}
void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio,
                                       uint sm, uint offset)
{
    (void)pio;
    CHECK_EQ(prog->length, BTL_PROGRAM_WORDS);
    CHECK_EQ(sm, 2u);
    CHECK_EQ(offset, OFFSET);
    g.sm_claimed = false;
}
void sm_config_set_out_pins(pio_sm_config *c, uint base, uint count)
{
    c->out_pin = base + count - 1u;
}
void sm_config_set_set_pins(pio_sm_config *c, uint base, uint count)
{
    c->set_pin = base + count - 1u;
}
void sm_config_set_in_pin_base(pio_sm_config *c, uint base) { c->in_pin = base; }
void sm_config_set_jmp_pin(pio_sm_config *c, uint pin) { c->jmp_pin = pin; }
void sm_config_set_out_shift(pio_sm_config *c, bool right, bool autopull,
                             uint thresh)
{
    c->autopull = right && autopull && thresh == 32u;
}
void sm_config_set_in_shift(pio_sm_config *c, bool right, bool autopush,
                            uint thresh)
{
    c->autopush = right && autopush;
    c->push_bits = thresh;
}
void sm_config_set_clkdiv_int_frac8(pio_sm_config *c, uint32_t i, uint8_t f)
{
    c->div256 = i * 256u + f;
}

/* ----------------------------------------------------------------- tests */

static btl_line_t l;

static void fresh(void)
{
    memset(&g, 0, sizeof(g));
    g.sys_hz = 150000000u;
    g.free_ch = 2u;
    g.drive = GPIO_DRIVE_STRENGTH_4MA;
    g.slew = GPIO_SLEW_RATE_FAST;
    btl_line_init(&l);
}

static void receive(uint32_t word)
{
    const unsigned at = BTL_RX_MAX - (g.ch[1].transfer_count & 0xFFFFu);

    l.rx[at] = word;
    --g.ch[1].transfer_count;
}

/* The word of a right 8N1 character. */
static uint32_t word8(uint8_t b)
{
    return 0x80000000u | ((uint32_t)b << 23);
}

TEST_CASE(an_open_claims_and_parks_and_a_close_gives_back)
{
    fresh();
    CHECK_EQ(btl_line_open(&l, PIN, BTL_57600_8N1_INV), BTL_LINE_OK);
    CHECK(btl_line_is_open(&l));
    CHECK(g.pio_func && !g.out && !g.input && g.pull_down && !g.pull_up);
    CHECK(g.inverted_in && g.inverted_out);
    CHECK(!g.enabled);
    CHECK_EQ(g.cfg.div256, 41667u);
    CHECK(g.cfg.autopull && g.cfg.autopush);
    CHECK_EQ(g.cfg.push_bits, 9u);
    CHECK_EQ(g.cfg.out_pin, PIN);
    CHECK_EQ(g.cfg.set_pin, PIN);
    CHECK_EQ(g.cfg.in_pin, PIN);
    CHECK_EQ(g.cfg.jmp_pin, PIN);
    CHECK_EQ(g.drive, GPIO_DRIVE_STRENGTH_2MA);
    CHECK_EQ(g.slew, GPIO_SLEW_RATE_SLOW);
    CHECK_EQ(g.claimed, 2u);
    btl_line_close(&l);
    CHECK(!btl_line_is_open(&l));
    CHECK(!g.sm_claimed && g.claimed == 0u && !g.pio_func && !g.out);
    CHECK(g.pull_down);
    CHECK_EQ(g.drive, GPIO_DRIVE_STRENGTH_4MA);
    CHECK_EQ(g.slew, GPIO_SLEW_RATE_FAST);
    btl_line_close(&l);         /* and once more: nothing */
    CHECK_EQ(g.claimed, 0u);
}

TEST_CASE(the_format_goes_into_the_program_and_the_push_threshold)
{
    static const unsigned k_x[BTL_FORMS] = { 7u, 7u, 7u, 9u, 8u };

    for (unsigned f = 0u; f < (unsigned)BTL_FORMS; ++f) {
        fresh();
        CHECK_EQ(btl_line_open(&l, PIN, f), BTL_LINE_OK);
        for (unsigned i = 0u; i < BTL_PROGRAM_WORDS; ++i) {
            CHECK_EQ(g.code[i], i == btline_offset_count
                                    ? (k_code[i] & ~31u) | k_x[f]
                                    : k_code[i]);
        }
        CHECK_EQ(g.cfg.push_bits, k_x[f] + 2u);
        CHECK_EQ(g.inverted_in, btl_form(f)->invert);
        CHECK_EQ(g.inverted_out, btl_form(f)->invert);
        CHECK(btl_line_listen(&l));
        CHECK_EQ(g.pull_up, !btl_form(f)->invert);
        CHECK_EQ(g.pull_down, btl_form(f)->invert);
    }
}

TEST_CASE(a_refused_open_leaves_nothing_claimed)
{
    fresh();
    CHECK_EQ(btl_line_open(NULL, PIN, 0u), BTL_LINE_ERR_ARG);
    CHECK_EQ(btl_line_open(&l, NUM_BANK0_GPIOS, 0u), BTL_LINE_ERR_ARG);
    CHECK_EQ(btl_line_open(&l, PIN, BTL_FORMS), BTL_LINE_ERR_ARG);
    g.sys_hz = 1000000u;
    CHECK_EQ(btl_line_open(&l, PIN, 0u), BTL_LINE_ERR_CLOCK);
    g.sys_hz = 150000000u;
    g.pio_full = true;
    CHECK_EQ(btl_line_open(&l, PIN, 0u), BTL_LINE_ERR_PIO);
    g.pio_full = false;
    for (unsigned ch = 0u; ch < 2u; ++ch) {
        g.free_ch = ch;
        CHECK_EQ(btl_line_open(&l, PIN, 0u), BTL_LINE_ERR_DMA);
        CHECK_EQ(g.claimed, 0u);
        CHECK_EQ(g.free_ch, ch);
        CHECK(!g.sm_claimed);
    }
    CHECK(!g.pio_func);
    CHECK_EQ(g.drive, GPIO_DRIVE_STRENGTH_4MA);
    CHECK(!btl_line_is_open(&l));
    CHECK(!btl_line_listen(&l));
    CHECK(!btl_line_is_open(NULL));
    btl_line_init(NULL);
    btl_line_park(&l);
}

TEST_CASE(a_poll_starts_the_machine_and_both_channels)
{
    static const uint16_t k[2] = { 0x7Eu, 0x53u };

    fresh();
    CHECK(!btl_line_send(&l, k, 2u));       /* closed */
    (void)btl_line_open(&l, PIN, BTL_57600_8N1_INV);
    CHECK(!btl_line_send(&l, k, 0u));
    CHECK_EQ(g.restarts, 0u);
    CHECK(btl_line_send(&l, k, 2u));
    CHECK_EQ(g.restarts, 1u);
    CHECK(g.enabled && g.input);
    CHECK_EQ(g.pc, OFFSET + btline_offset_send);
    CHECK_EQ(g.count[0], 2u);               /* 21 bits: a count and a word */
    CHECK_EQ(l.tx[0], 20u);
    CHECK(g.from[0] == (const volatile void *)l.tx);
    CHECK(g.to[0] == (volatile void *)&g.hw.txf[2]);
    CHECK(g.cc[0].read_inc && !g.cc[0].write_inc);
    CHECK_EQ(g.cc[0].dreq, 102u);
    CHECK_EQ(g.count[1], BTL_RX_MAX);
    CHECK(g.from[1] == (const volatile void *)&g.hw.rxf[2]);
    CHECK(!g.cc[1].read_inc && g.cc[1].write_inc);
    CHECK_EQ(g.cc[1].size, DMA_SIZE_32);
    CHECK_EQ(g.hw.fdebug, 1u << 2);
}

TEST_CASE(the_characters_come_once_and_a_new_poll_drops_the_rest)
{
    static const uint16_t k[1] = { 0x7Eu };
    btl_char_t c[8];
    bool lost = false;

    fresh();
    (void)btl_line_open(&l, PIN, BTL_57600_8N1_INV);
    CHECK_EQ(btl_line_take(&l, c, 8u, &lost), 0u);  /* nothing runs */
    (void)btl_line_send(&l, k, 1u);
    g.hw.fdebug = 0u;
    receive(word8(0x10u));
    receive(word8(0x20u) & 0x7FFFFFFFu);
    receive(word8(0x30u));
    CHECK_EQ(btl_line_take(&l, c, 2u, &lost), 2u);
    CHECK_EQ(c[0].value, 0x10u);
    CHECK(!c[0].framing);
    CHECK_EQ(c[1].value, 0x20u);
    CHECK(c[1].framing);
    CHECK_EQ(btl_line_take(&l, c, 8u, &lost), 1u);
    CHECK_EQ(c[0].value, 0x30u);
    CHECK_EQ(btl_line_take(&l, c, 8u, &lost), 0u);
    CHECK_EQ(btl_line_take(&l, NULL, 8u, &lost), 0u);
    CHECK(!lost);
    receive(word8(0x40u));
    (void)btl_line_send(&l, k, 1u);
    g.hw.fdebug = 0u;
    CHECK_EQ(btl_line_take(&l, c, 8u, NULL), 0u);
}

TEST_CASE(a_full_buffer_or_a_stalled_fifo_is_lost)
{
    btl_char_t c[BTL_RX_MAX];
    bool lost = false;

    fresh();
    (void)btl_line_open(&l, PIN, BTL_19200_8N1);
    (void)btl_line_listen(&l);
    CHECK_EQ(g.pc, OFFSET + btline_offset_listen);
    CHECK(!g.out);
    g.hw.fdebug = 0u;
    for (unsigned i = 0u; i < BTL_RX_MAX - 1u; ++i) {
        receive(word8((uint8_t)i));
    }
    CHECK_EQ(btl_line_take(&l, c, BTL_RX_MAX, &lost), BTL_RX_MAX - 1u);
    CHECK(!lost);
    receive(word8(0u));
    CHECK_EQ(btl_line_take(&l, c, BTL_RX_MAX, &lost), 1u);
    CHECK(lost);
    (void)btl_line_listen(&l);
    g.hw.fdebug = 1u << 2;
    lost = false;
    CHECK_EQ(btl_line_take(&l, c, BTL_RX_MAX, &lost), 0u);
    CHECK(lost);
}

TEST_CASE(a_park_lets_the_pad_go_before_anything_else)
{
    static const uint16_t k[1] = { 0x7Eu };
    btl_char_t c[2];

    fresh();
    (void)btl_line_open(&l, PIN, BTL_57600_8N1_INV);
    (void)btl_line_send(&l, k, 1u);
    CHECK(g.out);
    g.aborts = 0u;
    g.out_at_abort = false;
    btl_line_park(&l);
    CHECK(!g.out && !g.enabled && !g.input && g.pull_down);
    CHECK(!g.out_at_abort);
    CHECK_EQ(g.aborts, 2u);
    CHECK(!g.parked_running);
    CHECK_EQ(btl_line_take(&l, c, 2u, NULL), 0u);
    CHECK(btl_line_is_open(&l));
    /* A close while the poll goes out, the same. */
    (void)btl_line_send(&l, k, 1u);
    g.out_at_abort = false;
    btl_line_close(&l);
    CHECK(!g.out && !g.out_at_abort && !g.parked_running);
}

TEST_CASE(an_open_line_opened_again_is_closed_first)
{
    fresh();
    (void)btl_line_open(&l, PIN, BTL_57600_8N1_INV);
    CHECK_EQ(btl_line_open(&l, PIN, BTL_9600_9O2), BTL_LINE_OK);
    CHECK_EQ(g.claimed, 2u);
    CHECK_EQ(g.loads, 2u);
    CHECK(!g.inverted_in);
    CHECK_EQ(g.cfg.push_bits, 11u);
    btl_line_close(&l);
}

int main(void)
{
    RUN(an_open_claims_and_parks_and_a_close_gives_back);
    RUN(the_format_goes_into_the_program_and_the_push_threshold);
    RUN(a_refused_open_leaves_nothing_claimed);
    RUN(a_poll_starts_the_machine_and_both_channels);
    RUN(the_characters_come_once_and_a_new_poll_drops_the_rest);
    RUN(a_full_buffer_or_a_stalled_fifo_is_lost);
    RUN(a_park_lets_the_pad_go_before_anything_else);
    RUN(an_open_line_opened_again_is_closed_first);
    return test_summary("btl_line");
}
