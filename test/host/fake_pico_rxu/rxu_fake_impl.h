/**
 * @file
 * @brief The pico-sdk calls protocols/rxuart/rp2350/rxu_line.c makes, defined
 *         for the host suites that run the driver: a pad with its PIO output-
 *         enable latch, the claims of a state machine and two DMA channels, and
 *         the line's two rings as the DMA writes them (rxu_fake_write()).
 *
 * The pipeline of a character is modelled in its steps: the state machine's
 * receive FIFO, the word channel's write into the words ring, the stamp
 * channel's write after it, one step a microsecond of busy_wait_us_32()
 * (rxu_fake_char(), rxu_fake_step()).  It says nothing about the chip.
 * Included once by a test that links rxu_line.c.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "hardware/pio.h"
#include "rxu_line.h"

#ifndef SYS_HZ
#define SYS_HZ 150000000u
#endif


static pio_hw_t g_pio;
static dma_hw_t g_dma;
static timer_hw_t g_timer;
dma_hw_t *const dma_hw = &g_dma;
timer_hw_t *const timer0_hw = &g_timer;

static struct {
    uint32_t base[16];            /* the write address each channel was given */
    uint32_t head;                /* the entry the stamp channel writes next */
    uint32_t whead;               /* the entry the word channel writes next */
    int      wch, sch;            /* which channel is which */
    uint32_t *wptr, *sptr;        /* the rings the channels write */
    bool     dma_run;             /* the channels are started, not aborted */
    bool     sm_on;               /* the state machine is enabled */
    bool     stuck;               /* the channels move nothing */
    uint32_t fifo_w[8], fifo_s[8]; /* the receive FIFO: word and its stamp */
    unsigned fifo_n;
    bool     stamp_pending;       /* a word landed, its stamp has not */
    uint32_t pend_stamp;
    unsigned shifted_away;        /* characters the disabled machine missed */
    uint32_t now_us;              /* the 1us timer */
    bool     oe[NUM_BANK0_GPIOS];  /* the PIO's output-enable latch */
    bool     pio_func[NUM_BANK0_GPIOS];
    bool     sio_out[NUM_BANK0_GPIOS];
    bool     pull_up[NUM_BANK0_GPIOS], pull_down[NUM_BANK0_GPIOS];
    bool     inover_invert[NUM_BANK0_GPIOS];
    bool     input_en[NUM_BANK0_GPIOS];
    int      sm_claimed, dma_claimed, program_added;
    int      next_dma;
    unsigned set_count;           /* SET pins in the config: the default 0 */
    uint32_t init_pc;             /* the instruction the machine was started at */
    uint32_t init_in_count;       /* the IN count of the config it was started with */
    uint32_t init_div_int;        /* the integer divider of that config */
    uint32_t last_jmp;            /* the last JMP executed on the machine */
    unsigned mov_not_y;           /* times Y was set to all ones */
    const pio_program_t *program; /* the program the last open added */
} fk;

__attribute__((unused)) static bool pad_driven(unsigned pin)
{
    return fk.pio_func[pin] ? fk.oe[pin] : fk.sio_out[pin];
}

uint32_t clock_get_hz(enum clock_index c)
{
    (void)c;
    return SYS_HZ;
}

uint32_t time_us_32(void)
{
    return fk.now_us;
}

void dma_channel_abort(uint ch)
{
    (void)ch;
    fk.dma_run = false;
}

void dma_channel_unclaim(uint ch)
{
    (void)ch;
    --fk.dma_claimed;
}

int dma_claim_unused_channel(bool required)
{
    (void)required;
    ++fk.dma_claimed;
    return fk.next_dma++;
}

/* The stamp channel's write address: its ring's base and the head. */
dma_channel_hw_t *dma_channel_hw_addr(uint ch)
{
    static dma_channel_hw_t hw_ch;

    hw_ch.write_addr = fk.base[ch]
                       + 4u * ((int)ch == fk.wch ? fk.whead : fk.head);
    return &hw_ch;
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
    (void)c;
    (void)count;
    (void)trigger;
    fk.base[ch] = (uint32_t)(uintptr_t)write;
    if ((const volatile void *)read == (const volatile void *)&g_timer.timerawl) {
        fk.sch = (int)ch;
        fk.sptr = (uint32_t *)write;
    } else {
        fk.wch = (int)ch;
        fk.wptr = (uint32_t *)write;
    }
    fk.head = 0u;           /* the channels start at their rings' base */
    fk.whead = 0u;
    fk.fifo_n = 0u;
    fk.stamp_pending = false;
}

void dma_channel_start(uint ch)
{
    (void)ch;
    fk.dma_run = true;
}

void gpio_init(uint pin)
{
    fk.pio_func[pin] = false;
    fk.sio_out[pin] = false;
}

void gpio_set_dir(uint pin, bool out)
{
    fk.sio_out[pin] = out;
}

void gpio_set_pulls(uint pin, bool up, bool down)
{
    fk.pull_up[pin] = up;
    fk.pull_down[pin] = down;
}

void gpio_set_input_enabled(uint pin, bool on)
{
    fk.input_en[pin] = on;
}

void gpio_set_inover(uint pin, enum gpio_override o)
{
    fk.inover_invert[pin] = o == GPIO_OVERRIDE_INVERT;
}

uint pio_encode_set(enum pio_src_dest dest, uint value)
{
    return (uint)dest * 256u + value;
}

uint pio_encode_jmp(uint addr)
{
    return addr;
}

/* MOV dest, ~src as the chip encodes it. */
uint pio_encode_mov_not(enum pio_src_dest dest, enum pio_src_dest src)
{
    return 0xA008u | ((uint)dest << 5) | (uint)src;
}

/* "set pindirs, 0" moves the pins of the SET range, which is empty here. */
void pio_sm_exec(PIO pio, uint sm, uint instr)
{
    (void)pio;
    (void)sm;
    (void)fk.set_count;
    if (instr == pio_encode_mov_not(pio_y, pio_null)) {
        ++fk.mov_not_y;
    } else if (instr < 0x100u) {
        fk.last_jmp = instr;
    }
}

void pio_sm_set_enabled(PIO pio, uint sm, bool on)
{
    (void)pio;
    (void)sm;
    fk.sm_on = on;
}

void pio_sm_clear_fifos(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    fk.fifo_n = 0u;
}

bool pio_sm_is_rx_fifo_empty(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    return fk.fifo_n == 0u;
}

/* One step of the channels: the stamp of a word that landed, else the next
 * word out of the FIFO.  Nothing moves when they are stopped or stuck. */
static void rxu_fake_step(void)
{
    uint32_t *words = fk.wptr;
    uint32_t *stamps = fk.sptr;

    if (!fk.dma_run || fk.stuck) {
        return;
    }
    if (fk.stamp_pending) {
        stamps[fk.head] = fk.pend_stamp;
        fk.head = (fk.head + 1u) & (RXU_RING_ENTRIES - 1u);
        fk.stamp_pending = false;
    } else if (fk.fifo_n != 0u) {
        words[fk.whead] = fk.fifo_w[0];
        fk.pend_stamp = fk.fifo_s[0];
        for (unsigned i = 1u; i < fk.fifo_n; ++i) {
            fk.fifo_w[i - 1u] = fk.fifo_w[i];
            fk.fifo_s[i - 1u] = fk.fifo_s[i];
        }
        --fk.fifo_n;
        fk.whead = (fk.whead + 1u) & (RXU_RING_ENTRIES - 1u);
        fk.stamp_pending = true;
    }
}

void busy_wait_us_32(uint32_t delay_us)
{
    for (uint32_t i = 0u; i < delay_us; ++i) {
        ++fk.now_us;
        rxu_fake_step();
    }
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
    fk.init_pc = pc;
    fk.init_in_count = c->in_count;
    fk.init_div_int = c->div_int;
}

void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint base, uint count,
                                    bool is_out)
{
    (void)pio;
    (void)sm;
    for (uint i = 0u; i < count; ++i) {
        fk.oe[base + i] = is_out;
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
    fk.pio_func[pin] = true;
    fk.sio_out[pin] = false;
}

bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range)
{
    (void)base;
    (void)count;
    (void)set_range;
    fk.program = prog;
    *pio = &g_pio;
    *sm = 1u;
    *offset = 4u;
    ++fk.sm_claimed;
    ++fk.program_added;
    return true;
}

void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio,
                                       uint sm, uint offset)
{
    (void)prog;
    (void)pio;
    (void)sm;
    (void)offset;
    --fk.sm_claimed;
    --fk.program_added;
}

void sm_config_set_in_pin_base(pio_sm_config *c, uint base)
{
    c->in_pin = base;
}

void sm_config_set_in_pin_count(pio_sm_config *c, uint count)
{
    c->in_count = count;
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
const pio_program_t rxu_ppm_program = { 0 };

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

pio_sm_config rxu_ppm_program_get_default_config(uint offset)
{
    return rxu_rx8_program_get_default_config(offset);
}


/** One entry the DMA writes: the word, the stamp, the head moves on. */
static inline void rxu_fake_write(rxu_rings_t *rings, uint32_t word,
                                  uint32_t stamp)
{
    rings->words[fk.head] = word;
    rings->stamps[fk.head] = stamp;
    fk.head = (fk.head + 1u) & (RXU_RING_ENTRIES - 1u);
    fk.whead = fk.head;
}

/** A character the state machine pushes into its receive FIFO, with the
 *  stamp the stamp channel will write for it.  A disabled machine pushes
 *  nothing: the character is missed. */
static inline void rxu_fake_char(uint32_t word, uint32_t stamp)
{
    if (!fk.sm_on || fk.fifo_n >= 8u) {
        ++fk.shifted_away;
        return;
    }
    fk.fifo_w[fk.fifo_n] = word;
    fk.fifo_s[fk.fifo_n] = stamp;
    ++fk.fifo_n;
}
