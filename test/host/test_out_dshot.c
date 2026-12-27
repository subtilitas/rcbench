/**
 * @file
 * @brief The DShot pin driver (protocols/dshot/rp2350/out_dshot.c) against a
 *         fake of the pico-sdk calls it makes (fake_pico_dshot/): the level it
 *         leaves on the pad at every step, in both modes.
 *
 * Under test: a pin that sends no frames is driven low, from the bind and
 * after a stop, with no rise to high on the way, also over a latch another program
 * left high; a bidirectional frame never starts from a low line, because the
 * first send after the rest releases the line and sends nothing; the
 * inversion survives a stop and a wake; a released pin is a plain input that
 * stop, wake and send leave alone, which is what a programmer holding the
 * pin needs; a bind that cannot invert or pair is refused with a plain input;
 * a bidirectional bind takes the first block, PIO2 down, with two adjacent
 * free state machines and 16 free instructions, whatever order the binds
 * come in.
 *
 * Not tested here: the chip and the program's timing.  The fake runs a frame
 * as one step: the line driven at its active level, then left as the
 * program leaves it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "dshot.pio.h"
#include "out_dshot.h"

#define PIN   6u
#define OTHER 7u
/* The servo node's S9 (board 3): GPIO 32, every block at base 16. */
#define NODE_S9 32u

/* The one pad the fake follows: PIN, or the case's own. */
static uint g_pad = PIN;

/* --------------------------------------------------------------- the fake */

/* What the pad shows. */
typedef enum {
    LVL_DRIVEN_LOW,
    LVL_DRIVEN_HIGH,
    LVL_PULLED_UP,
    LVL_PULLED_DOWN,
    LVL_FLOATING
} level_t;

io_bank0_hw_t fake_io_bank0;

/* The lengths dshot.pio assembles to. */
const pio_program_t dshot_tx_program       = { 4u };
const pio_program_t dshot_bidir_tx_program = { 11u };
const pio_program_t dshot_rx_program       = { 5u };

/* Instructions in one block. */
#define BLOCK_ROOM 32u

static pio_hw_t g_block[NUM_PIOS] = { { 0 }, { 1 }, { 2 } };

static struct {
    /* the pad of g_pad */
    bool pull_up;
    bool pull_down;
    bool sio_out;
    bool sio_oe;
    bool ie;                       /* the pad's input enable */
    /* the PIO block's latch and direction for g_pad */
    bool latch;
    bool oe;
    /* the blocks */
    unsigned claimed[NUM_PIOS];    /* bit per state machine */
    unsigned used[NUM_PIOS];       /* instructions loaded */
    unsigned base[NUM_PIOS];       /* first GPIO of the block's window */
    const pio_program_t *prog[NUM_PIOS][NUM_PIO_STATE_MACHINES];
    bool enabled[NUM_PIOS][NUM_PIO_STATE_MACHINES];
    unsigned programs;             /* loaded, less removed */
    /* knobs */
    bool claim_refused;
    bool no_room;
    bool outover_lost;
    /* what the line did */
    unsigned pad_writes;
    bool last_high;                /* the pad high after the last step */
    unsigned rises;                /* steps that took the pad high */
    unsigned frames;
    unsigned frames_from_low;      /* bidirectional frames begun on a low line */
} g;

/* The pad's level, as the function, the override and the pulls give it. */
static level_t level(void)
{
    const uint32_t ctrl = fake_io_bank0.io[g_pad].ctrl;
    const uint32_t fsel = ctrl & IO_BANK0_GPIO0_CTRL_FUNCSEL_BITS;
    const bool inv = ((ctrl & IO_BANK0_GPIO0_CTRL_OUTOVER_BITS)
                      >> IO_BANK0_GPIO0_CTRL_OUTOVER_LSB)
                     == (uint32_t)GPIO_OVERRIDE_INVERT;
    bool oe = false;
    bool out = false;

    if (fsel == (uint32_t)GPIO_FUNC_SIO) {
        oe = g.sio_oe;
        out = g.sio_out;
    } else if (fsel == (uint32_t)GPIO_FUNC_PIO0) {
        oe = g.oe;
        out = g.latch;
    }
    if (oe) {
        return (out != inv) ? LVL_DRIVEN_HIGH : LVL_DRIVEN_LOW;
    }
    if (g.pull_up) {
        return LVL_PULLED_UP;
    }
    return g.pull_down ? LVL_PULLED_DOWN : LVL_FLOATING;
}

static bool is_high(level_t l)
{
    return l == LVL_DRIVEN_HIGH || l == LVL_PULLED_UP;
}

/* Every write to the pad of g_pad: counted, and a rise to high by it counted. */
static void observe(uint gpio)
{
    if (gpio != g_pad) {
        return;
    }
    g.pad_writes++;
    const bool high = is_high(level());
    if (high && !g.last_high) {
        g.rises++;
    }
    g.last_high = high;
}

/* The pad as a case left it by hand is where rises count from. */
static void settle(void)
{
    g.last_high = is_high(level());
    g.rises = 0u;
}

static uint32_t outover(void)
{
    return (fake_io_bank0.io[g_pad].ctrl & IO_BANK0_GPIO0_CTRL_OUTOVER_BITS)
           >> IO_BANK0_GPIO0_CTRL_OUTOVER_LSB;
}

/* As the SDK's: the whole control register, the override with it, and
 * the pad's input enable on. */
void gpio_set_function(uint gpio, gpio_function_t fn)
{
    fake_io_bank0.io[gpio].ctrl = (uint32_t)fn;
    if (gpio == g_pad) {
        g.ie = true;
    }
    observe(gpio);
}
void gpio_set_input_enabled(uint gpio, bool enabled)
{
    if (gpio == g_pad) {
        g.ie = enabled;
    }
}
void gpio_set_outover(uint gpio, uint value)
{
    if (!g.outover_lost) {
        fake_io_bank0.io[gpio].ctrl =
            (fake_io_bank0.io[gpio].ctrl & ~IO_BANK0_GPIO0_CTRL_OUTOVER_BITS)
            | ((uint32_t)value << IO_BANK0_GPIO0_CTRL_OUTOVER_LSB);
    }
    observe(gpio);
}
void gpio_disable_pulls(uint gpio)
{
    if (gpio == g_pad) {
        g.pull_up = false;
        g.pull_down = false;
    }
    observe(gpio);
}
void gpio_pull_up(uint gpio)
{
    if (gpio == g_pad) {
        g.pull_up = true;
        g.pull_down = false;
    }
    observe(gpio);
}
void gpio_set_dir(uint gpio, bool out)
{
    if (gpio == g_pad) {
        g.sio_oe = out;
    }
    observe(gpio);
}
void gpio_put(uint gpio, bool value)
{
    if (gpio == g_pad) {
        g.sio_out = value;
    }
    observe(gpio);
}

PIO pio_get_instance(uint instance) { return &g_block[instance]; }
uint pio_get_gpio_base(PIO pio) { return g.base[pio->block]; }
/* As the SDK's: refused while a program is loaded in the block. */
int pio_set_gpio_base(PIO pio, uint gpio_base)
{
    if (g.used[pio->block] != 0u) {
        return -1;
    }
    g.base[pio->block] = gpio_base;
    return PICO_OK;
}
bool pio_sm_is_claimed(PIO pio, uint sm)
{
    return (g.claimed[pio->block] & (1u << sm)) != 0u;
}
bool pio_can_add_program(PIO pio, const pio_program_t *program)
{
    return !g.no_room
           && g.used[pio->block] + program->length <= BLOCK_ROOM;
}
void pio_sm_claim(PIO pio, uint sm)
{
    g.claimed[pio->block] |= 1u << sm;
}
void pio_sm_unclaim(PIO pio, uint sm)
{
    g.claimed[pio->block] &= ~(1u << sm);
    g.prog[pio->block][sm] = NULL;
}
int pio_add_program(PIO pio, const pio_program_t *program)
{
    g.used[pio->block] += program->length;
    g.programs++;
    return 16;
}
void pio_remove_program(PIO pio, const pio_program_t *program, uint offset)
{
    (void)offset;
    g.used[pio->block] -= program->length;
    g.programs--;
}
static bool reaches(unsigned block, uint gpio)
{
    return gpio >= g.base[block] && gpio - g.base[block] < 32u;
}
/* As pico-sdk 2.3.0's (hardware_pio/pio.c): PIO2 down to PIO0, the lowest
 * free state machine of a block, and the next block when the program does
 * not fit or the window misses the pin; then a second pass that moves the
 * window of a block with no state machine claimed. */
bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *program, PIO *pio, uint *sm, uint *offset,
    uint gpio_base, uint gpio_count, bool set_gpio_base)
{
    (void)gpio_count;
    if (g.claim_refused) {
        return false;
    }
    for (unsigned pass = 0u; pass < (set_gpio_base ? 2u : 1u); ++pass) {
        for (unsigned n = NUM_PIOS; n-- > 0u;) {
            if (pass != 0u && g.claimed[n] == 0u && g.used[n] == 0u) {
                g.base[n] = gpio_base >= 32u ? 16u : 0u;
            }
            if (!reaches(n, gpio_base)
                || g.used[n] + program->length > BLOCK_ROOM) {
                continue;
            }
            for (uint i = 0; i < NUM_PIO_STATE_MACHINES; ++i) {
                if ((g.claimed[n] & (1u << i)) == 0u) {
                    g.claimed[n] |= 1u << i;
                    g.used[n] += program->length;
                    g.prog[n][i] = program;
                    g.programs++;
                    *pio = &g_block[n];
                    *sm = i;
                    *offset = 0u;
                    return true;
                }
            }
        }
    }
    return false;
}
/* gpio_set_function() to the block's function, as the SDK's. */
void pio_gpio_init(PIO pio, uint pin)
{
    (void)pio;
    fake_io_bank0.io[pin].ctrl = (uint32_t)GPIO_FUNC_PIO0;
    if (pin == g_pad) {
        g.ie = true;
    }
    observe(pin);
}
/* A transmitter's every instruction side-sets: the first one sets the latch
 * to 0, the line's idle through the inverter or plain DShot's low. */
static void side_set_0(PIO pio, uint sm)
{
    if (g.prog[pio->block][sm] == &dshot_tx_program
        || g.prog[pio->block][sm] == &dshot_bidir_tx_program) {
        g.latch = false;
        observe(g_pad);
    }
}
void pio_sm_set_enabled(PIO pio, uint sm, bool enabled)
{
    g.enabled[pio->block][sm] = enabled;
    if (enabled) {
        side_set_0(pio, sm);
    }
}
void pio_sm_clear_fifos(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
}
int pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint pin, uint count,
                                   bool is_out)
{
    (void)pio;
    (void)sm;
    (void)count;
    if (pin == g_pad) {
        g.oe = is_out;
    }
    observe(pin);
    return 0;
}
void pio_sm_set_pins_with_mask64(PIO pio, uint sm, uint64_t values,
                                 uint64_t mask)
{
    (void)pio;
    (void)sm;
    if ((mask & (1ull << g_pad)) != 0u) {
        g.latch = (values & (1ull << g_pad)) != 0u;
        observe(g_pad);
    }
}
void pio_sm_restart(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
}
void pio_sm_clkdiv_restart(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
}
/* Only jumps are executed here, and on a transmitter they side-set too. */
void pio_sm_exec(PIO pio, uint sm, uint instr)
{
    (void)instr;
    side_set_0(pio, sm);
}
uint pio_encode_jmp(uint addr) { return addr; }
bool pio_sm_is_tx_fifo_full(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    return false;
}
/* A frame queued on a running transmitter goes out in this one step. */
void pio_sm_put(PIO pio, uint sm, uint32_t data)
{
    (void)data;
    if (!g.enabled[pio->block][sm]) {
        return;
    }
    if (g.prog[pio->block][sm] == &dshot_bidir_tx_program) {
        if (!is_high(level())) {
            g.frames_from_low++;
        }
        g.oe = true;             /* set pindirs, 1: the line taken */
        g.latch = false;
        observe(g_pad);
        g.frames++;
        g.oe = false;            /* set pindirs, 0: let go for the reply */
        observe(g_pad);
    } else if (g.prog[pio->block][sm] == &dshot_tx_program) {
        g.frames++;
        g.latch = false;         /* the out stalls with the side-set low */
        observe(g_pad);
    }
}
void pio_interrupt_clear(PIO pio, uint irq)
{
    (void)pio;
    (void)irq;
}
uint pio_sm_get_rx_fifo_level(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    return 0u;
}
bool pio_sm_is_rx_fifo_empty(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    return true;
}
uint32_t pio_sm_get(PIO pio, uint sm)
{
    (void)pio;
    (void)sm;
    return 0u;
}

/* The init functions, step for step as dshot.pio's: the plain one hands the
 * pad to the block and then drives it; the bidirectional one makes it an
 * input first.  pio_sm_init() ends in a jump to the program. */
void dshot_tx_program_init(PIO pio, uint sm, uint offset, uint pin,
                           uint32_t bits_per_second)
{
    (void)bits_per_second;
    g.prog[pio->block][sm] = &dshot_tx_program;
    pio_gpio_init(pio, pin);
    (void)pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, true);
    pio_sm_exec(pio, sm, pio_encode_jmp(offset));
}
void dshot_bidir_tx_program_init(PIO pio, uint sm, uint offset, uint pin,
                                 uint32_t bits_per_second)
{
    (void)bits_per_second;
    g.prog[pio->block][sm] = &dshot_bidir_tx_program;
    (void)pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, false);
    pio_gpio_init(pio, pin);
    pio_sm_exec(pio, sm, pio_encode_jmp(offset));
}
void dshot_rx_program_init(PIO pio, uint sm, uint offset, uint pin,
                           uint32_t bits_per_second)
{
    (void)offset;
    (void)pin;
    (void)bits_per_second;
    g.prog[pio->block][sm] = &dshot_rx_program;
}

/* Nothing bound, and the pad as the chip leaves it at reset: no function, a
 * pull-down.  @p latch is what another program left in the block. */
static void fresh(bool latch)
{
    for (uint pin = 0u; pin < NUM_BANK0_GPIOS; ++pin) {
        out_dshot_release((uint8_t)pin);
    }
    memset(&g, 0, sizeof(g));
    memset(&fake_io_bank0, 0, sizeof(fake_io_bank0));
    fake_io_bank0.io[g_pad].ctrl = (uint32_t)GPIO_FUNC_NULL;
    g.pull_down = true;
    g.latch = latch;
    g.oe = latch;
    settle();
}

/* The state machines claimed, a hex digit per block: PIO2, PIO1, PIO0. */
static unsigned claimed_all(void)
{
    return (g.claimed[2] << 8) | (g.claimed[1] << 4) | g.claimed[0];
}

/* ------------------------------------------------------------- the cases */

/* Bound bidirectional, the pin is driven low, inverted, and on the block:
 * no step of the bind leaves it high, over a latch and a direction another
 * program left driving high. */
TEST_CASE(a_bidirectional_pin_is_driven_low_from_the_bind_with_no_high_on_the_way)
{
    for (int stale = 0; stale < 2; ++stale) {
        fresh(stale != 0);
        CHECK(out_dshot_bind(PIN, 600u, true));
        CHECK_EQ(level(), LVL_DRIVEN_LOW);
        CHECK_EQ(g.rises, 0u);
        CHECK_EQ(outover(), (uint32_t)GPIO_OVERRIDE_INVERT);
        CHECK(g.pull_up);
        CHECK_EQ(g.frames, 0u);
        /* The loop's stop every pass changes nothing on a pin at rest. */
        const unsigned writes = g.pad_writes;
        out_dshot_stop(PIN);
        CHECK_EQ(g.pad_writes, writes);
    }
}

/* Plain DShot the same: low from the bind, also when the block's latch for
 * the pin was left at 1 and its direction out. */
TEST_CASE(a_plain_pin_is_driven_low_from_the_bind_over_a_latch_left_high)
{
    for (int stale = 0; stale < 2; ++stale) {
        fresh(stale != 0);
        CHECK(out_dshot_bind(PIN, 300u, false));
        CHECK_EQ(level(), LVL_DRIVEN_LOW);
        CHECK_EQ(g.rises, 0u);
    }
}

/* The first send after the rest releases the line onto its pull-up and sends
 * nothing; the next one sends, from the high line. */
TEST_CASE(the_first_send_after_the_rest_releases_the_line_and_sends_nothing)
{
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, true));
    out_dshot_send(PIN, 0u, false);
    CHECK_EQ(g.frames, 0u);
    CHECK_EQ(level(), LVL_PULLED_UP);
    out_dshot_send(PIN, 0u, false);
    CHECK_EQ(g.frames, 1u);
    CHECK_EQ(g.frames_from_low, 0u);
    /* Between frames of the run the line is released to its pull-up. */
    CHECK_EQ(level(), LVL_PULLED_UP);
    out_dshot_send(PIN, 48u, false);
    CHECK_EQ(g.frames, 2u);
    CHECK_EQ(g.frames_from_low, 0u);
}

/* out_dshot_wake() releases a resting bidirectional pin once and answers
 * true for it alone; the call before the first frame keeps that frame. */
TEST_CASE(wake_releases_a_resting_bidirectional_pin_once)
{
    fresh(false);
    CHECK(!out_dshot_wake(PIN));                 /* not bound */
    CHECK(out_dshot_bind(PIN, 600u, true));
    CHECK(out_dshot_wake(PIN));
    CHECK_EQ(level(), LVL_PULLED_UP);
    CHECK(!out_dshot_wake(PIN));                 /* released already */
    out_dshot_send(PIN, 0u, false);              /* sent at once */
    CHECK_EQ(g.frames, 1u);
    CHECK(!out_dshot_wake(PIN));                 /* running */
    out_dshot_stop(PIN);
    CHECK(out_dshot_wake(PIN));                  /* at rest again */
    /* A plain pin needs no wake: it starts from its low idle. */
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, false));
    CHECK(!out_dshot_wake(PIN));
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
}

/* A stop drives the pin low: after a frame, with the line released to its
 * pull-up, and in a frame, with the line driven high.  The low holds until
 * the next send, and no step of the stop leaves the pad high. */
TEST_CASE(a_stopped_bidirectional_pin_is_driven_low_and_stays_low)
{
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, true));
    CHECK(out_dshot_wake(PIN));
    out_dshot_send(PIN, 0u, false);
    CHECK_EQ(level(), LVL_PULLED_UP);
    settle();
    out_dshot_stop(PIN);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
    CHECK_EQ(g.rises, 0u);
    dshot_telem_t t;
    CHECK(!out_dshot_poll(PIN, false, &t));
    /* Asked every pass: nothing moves. */
    const unsigned writes = g.pad_writes;
    out_dshot_stop(PIN);
    out_dshot_stop(PIN);
    CHECK_EQ(g.pad_writes, writes);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);

    /* Cut in a frame: the program has the line taken and high. */
    out_dshot_send(PIN, 0u, false);              /* the wake */
    out_dshot_send(PIN, 0u, false);
    g.oe = true;
    g.latch = false;
    CHECK_EQ(level(), LVL_DRIVEN_HIGH);
    settle();
    out_dshot_stop(PIN);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
    CHECK_EQ(g.rises, 0u);
    CHECK(!g.enabled[2][0]);
    CHECK(!g.enabled[2][1]);
}

/* The inversion is set once, at the bind, and nothing after it wipes it: a
 * stop, a wake and the frames keep the pad on the block. */
TEST_CASE(the_inversion_survives_a_stop_and_a_wake)
{
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, true));
    for (int run = 0; run < 3; ++run) {
        out_dshot_send(PIN, 0u, false);
        out_dshot_send(PIN, 0u, false);
        out_dshot_stop(PIN);
        CHECK_EQ(outover(), (uint32_t)GPIO_OVERRIDE_INVERT);
        CHECK_EQ(fake_io_bank0.io[PIN].ctrl & IO_BANK0_GPIO0_CTRL_FUNCSEL_BITS,
                 (uint32_t)GPIO_FUNC_PIO0);
    }
    CHECK_EQ(g.frames, 3u);
    CHECK_EQ(g.frames_from_low, 0u);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
}

/* A stopped plain pin is the processor's at 0; the next send hands it back
 * to the block at a latch of 0, so the pad shows no high before the frame
 * even when the block's latch was left at 1 in between. */
TEST_CASE(a_plain_pin_goes_back_to_the_block_at_low)
{
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, false));
    out_dshot_send(PIN, 48u, false);
    CHECK_EQ(g.frames, 1u);
    out_dshot_stop(PIN);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
    CHECK_EQ(fake_io_bank0.io[PIN].ctrl & IO_BANK0_GPIO0_CTRL_FUNCSEL_BITS,
             (uint32_t)GPIO_FUNC_SIO);
    g.latch = true;
    g.oe = true;
    settle();
    out_dshot_send(PIN, 48u, false);
    CHECK_EQ(g.rises, 0u);
    CHECK_EQ(g.frames, 2u);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
}

/* A released pin is given back as the chip had it, a plain input with no
 * pull, and the driver does not touch it again: a programmer that holds the
 * pin and idles it high on its own pull-up keeps it high through the loop's
 * stop, a wake and a send. */
TEST_CASE(a_released_pin_is_a_plain_input_the_driver_leaves_alone)
{
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, true));
    out_dshot_release(PIN);
    CHECK_EQ(level(), LVL_FLOATING);
    CHECK_EQ(outover(), (uint32_t)GPIO_OVERRIDE_NORMAL);
    CHECK_EQ(claimed_all(), 0u);
    CHECK_EQ(g.programs, 0u);
    g.pull_up = true;                            /* the programmer's idle */
    const unsigned writes = g.pad_writes;
    out_dshot_stop(PIN);
    CHECK(!out_dshot_wake(PIN));
    out_dshot_send(PIN, 0u, false);
    CHECK_EQ(g.pad_writes, writes);
    CHECK_EQ(g.frames, 0u);
    CHECK_EQ(level(), LVL_PULLED_UP);
}

/* A bind that would go out non-inverted is refused and leaves a plain
 * input: never a driven line, never the low rest of a pin the driver does
 * not hold.  A bind that finds no pair, no room or no state machine is
 * refused before the pad is written. */
TEST_CASE(a_bind_that_cannot_invert_or_pair_is_refused_with_a_plain_input)
{
    fresh(false);
    g.outover_lost = true;
    CHECK(!out_dshot_bind(PIN, 600u, true));
    CHECK_EQ(level(), LVL_FLOATING);
    CHECK_EQ(claimed_all(), 0u);
    CHECK_EQ(g.programs, 0u);
    CHECK(!out_dshot_wake(PIN));

    /* No two adjacent state machines free in any block. */
    fresh(false);
    g.claimed[0] = g.claimed[1] = g.claimed[2] = 0x5u;
    CHECK(!out_dshot_bind(PIN, 600u, true));
    CHECK_EQ(g.pad_writes, 0u);
    CHECK_EQ(claimed_all(), 0x555u);
    CHECK_EQ(g.programs, 0u);
    CHECK(!out_dshot_wake(PIN));

    /* The pair free, and room for the transmitter without the receiver. */
    fresh(false);
    g.used[0] = g.used[1] = g.used[2] = BLOCK_ROOM - 15u;
    CHECK(!out_dshot_bind(PIN, 600u, true));
    CHECK_EQ(g.pad_writes, 0u);
    CHECK_EQ(claimed_all(), 0u);
    CHECK_EQ(g.programs, 0u);
    CHECK_EQ(g.used[2], BLOCK_ROOM - 15u);

    fresh(false);
    g.no_room = true;
    CHECK(!out_dshot_bind(PIN, 600u, true));
    CHECK_EQ(g.pad_writes, 0u);
    CHECK_EQ(claimed_all(), 0u);

    fresh(false);
    g.claim_refused = true;
    CHECK(!out_dshot_bind(PIN, 600u, false));
    CHECK_EQ(g.pad_writes, 0u);
    CHECK(!out_dshot_bind(PIN, 0u, true));
}

/* The same pin bound again the same way keeps its state: a resting pin stays
 * at rest, a running one keeps running. */
TEST_CASE(binding_again_the_same_way_moves_nothing)
{
    fresh(false);
    CHECK(out_dshot_bind(PIN, 600u, true));
    const unsigned writes = g.pad_writes;
    CHECK(out_dshot_bind(PIN, 600u, true));
    CHECK(!out_dshot_bind(PIN, 300u, true));
    CHECK(!out_dshot_bind(PIN, 600u, false));
    CHECK_EQ(g.pad_writes, writes);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
}

/* The bidirectional slot bound last gets its pair in the next block when
 * the first block's free state machine has none above it: the three slot
 * orders that leave PIO2 with machine 3 alone, or with no room. */
TEST_CASE(a_bidirectional_bind_takes_the_next_block_for_its_pair)
{
    /* plain, bidirectional, bidirectional */
    fresh(false);
    CHECK(out_dshot_bind(0u, 600u, false));
    CHECK(out_dshot_bind(1u, 600u, true));
    CHECK_EQ(claimed_all(), 0x700u);
    CHECK(out_dshot_bind(2u, 600u, true));
    CHECK_EQ(claimed_all(), 0x730u);
    CHECK_EQ(g.used[2], 20u);
    CHECK_EQ(g.used[1], 16u);

    /* three plain, then one bidirectional */
    fresh(false);
    CHECK(out_dshot_bind(0u, 600u, false));
    CHECK(out_dshot_bind(1u, 600u, false));
    CHECK(out_dshot_bind(2u, 600u, false));
    CHECK(out_dshot_bind(3u, 600u, true));
    CHECK_EQ(claimed_all(), 0x730u);
    CHECK_EQ(g.used[2], 12u);

    /* bidirectional, plain, bidirectional */
    fresh(false);
    CHECK(out_dshot_bind(0u, 600u, true));
    CHECK(out_dshot_bind(1u, 600u, false));
    CHECK(out_dshot_bind(2u, 600u, true));
    CHECK_EQ(claimed_all(), 0x730u);

    /* The pair wraps: machines 3 and 0 of one block. */
    fresh(false);
    g.claimed[2] = 0x6u;
    CHECK(out_dshot_bind(PIN, 600u, true));
    CHECK_EQ(claimed_all(), 0xf00u);
    out_dshot_release(PIN);
    CHECK_EQ(claimed_all(), 0x600u);
    CHECK_EQ(g.programs, 0u);

    /* Six bidirectional pins fill the three blocks; a seventh is refused
     * and takes nothing. */
    fresh(false);
    for (uint8_t pin = 0u; pin < 6u; ++pin) {
        CHECK(out_dshot_bind(pin, 600u, true));
    }
    CHECK_EQ(claimed_all(), 0xfffu);
    CHECK(!out_dshot_bind(7u, 600u, true));
    CHECK_EQ(g.programs, 12u);
}

/* A block reaches 32 GPIOs from GPIO 0 or GPIO 16.  A bidirectional pin
 * above GPIO 31 takes a block whose window holds it, and moves the window
 * of a block only when nothing uses that block. */
TEST_CASE(a_bidirectional_bind_keeps_to_a_block_that_reaches_the_pin)
{
    fresh(false);
    CHECK(out_dshot_bind(40u, 600u, true));
    CHECK_EQ(claimed_all(), 0x300u);
    CHECK_EQ(g.base[2], 16u);
    /* GPIO 2 is outside PIO2's window: PIO1. */
    CHECK(out_dshot_bind(2u, 600u, true));
    CHECK_EQ(claimed_all(), 0x330u);
    CHECK_EQ(g.base[1], 0u);
    /* GPIO 41 goes back to PIO2 and leaves PIO0's window alone. */
    CHECK(out_dshot_bind(41u, 600u, true));
    CHECK_EQ(claimed_all(), 0xf30u);
    CHECK_EQ(g.base[0], 0u);

    /* A block in use is not moved: its state machines claimed, or a
     * program loaded. */
    fresh(false);
    g.claimed[2] = 0x1u;
    g.used[1] = 4u;
    g.claimed[0] = 0x8u;
    CHECK(!out_dshot_bind(40u, 600u, true));
    CHECK_EQ(g.base[2] | g.base[1] | g.base[0], 0u);
    CHECK_EQ(claimed_all(), 0x108u);
}

/* The node's S9: the pad the fake follows is GPIO 32, and every block at
 * GPIO base 16 as board 3 sets them at boot. */
static void node_s9(void)
{
    g_pad = NODE_S9;
    fresh(false);
    g.base[0] = g.base[1] = g.base[2] = 16u;
}

/* On the node's S9 a bidirectional line idles high between frames, on the
 * pad's pull-up alone (the node has no pull-down, Q11): released after each
 * of 20 frames, no frame started from low, and driven low at the stop. */
TEST_CASE(a_node_bidirectional_line_idles_high_between_frames)
{
    node_s9();
    CHECK(out_dshot_bind(NODE_S9, 600u, true));
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
    CHECK(out_dshot_wake(NODE_S9));
    for (unsigned k = 0; k < 20u; ++k) {
        out_dshot_send(NODE_S9, (uint16_t)(48u + k), false);
        CHECK_EQ(level(), LVL_PULLED_UP);
        CHECK(g.pull_up);
        CHECK(!g.pull_down);
    }
    CHECK_EQ(g.frames, 20u);
    CHECK_EQ(g.frames_from_low, 0u);
    /* Its input stays on: the receiver reads the reply on the pad. */
    CHECK(g.ie);
    out_dshot_stop(NODE_S9);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
    out_dshot_release(NODE_S9);
    g_pad = PIN;
}

/* A plain pad reads nothing while its block drives it: the input off from
 * the first frame, on again at the stop, where the pad is the processor's
 * and driven low.  So a capture of the pins sees no edge of its frames. */
TEST_CASE(a_plain_pads_input_is_off_while_its_block_drives_it)
{
    node_s9();
    CHECK(out_dshot_bind(NODE_S9, 300u, false));
    out_dshot_send(NODE_S9, 48u, false);
    CHECK_EQ(g.frames, 1u);
    CHECK(!g.ie);
    out_dshot_send(NODE_S9, 49u, false);
    CHECK(!g.ie);
    out_dshot_stop(NODE_S9);
    CHECK_EQ(level(), LVL_DRIVEN_LOW);
    CHECK(g.ie);
    /* The next run hands it to the block again with its input off. */
    out_dshot_send(NODE_S9, 48u, false);
    CHECK(!g.ie);
    CHECK_EQ(g.rises, 0u);
    out_dshot_release(NODE_S9);
    g_pad = PIN;
}

/* Board 3's fence (rsn_pio.h): a block with every state machine claimed by
 * another is skipped by both searches, the SDK's for plain DShot and
 * claim_pair() for a pair, and its window is not moved.  PIO0 and PIO2
 * fenced: both go to PIO1.  All three fenced: refused, nothing taken. */
TEST_CASE(a_bind_keeps_out_of_a_fenced_block)
{
    node_s9();
    g.claimed[0] = 0xFu;
    g.claimed[2] = 0xFu;
    CHECK(out_dshot_bind(NODE_S9, 600u, false));
    CHECK_EQ(claimed_all(), 0xF1Fu);
    CHECK(out_dshot_bind(30u, 600u, true));
    CHECK_EQ(claimed_all(), 0xF7Fu);
    CHECK_EQ(g.used[1], 20u);
    CHECK_EQ(g.used[0] + g.used[2], 0u);
    out_dshot_release(NODE_S9);
    out_dshot_release(30u);
    CHECK_EQ(claimed_all(), 0xF0Fu);

    node_s9();
    g.claimed[0] = g.claimed[1] = g.claimed[2] = 0xFu;
    g.base[2] = 0u;                    /* would be moved, were it free */
    CHECK(!out_dshot_bind(NODE_S9, 600u, false));
    CHECK(!out_dshot_bind(NODE_S9, 600u, true));
    CHECK_EQ(g.programs, 0u);
    CHECK_EQ(g.pad_writes, 0u);
    CHECK_EQ(g.base[2], 0u);
    g_pad = PIN;
}

int main(void)
{
    RUN(a_bidirectional_pin_is_driven_low_from_the_bind_with_no_high_on_the_way);
    RUN(a_plain_pin_is_driven_low_from_the_bind_over_a_latch_left_high);
    RUN(the_first_send_after_the_rest_releases_the_line_and_sends_nothing);
    RUN(wake_releases_a_resting_bidirectional_pin_once);
    RUN(a_stopped_bidirectional_pin_is_driven_low_and_stays_low);
    RUN(the_inversion_survives_a_stop_and_a_wake);
    RUN(a_plain_pin_goes_back_to_the_block_at_low);
    RUN(a_released_pin_is_a_plain_input_the_driver_leaves_alone);
    RUN(a_bind_that_cannot_invert_or_pair_is_refused_with_a_plain_input);
    RUN(binding_again_the_same_way_moves_nothing);
    RUN(a_bidirectional_bind_takes_the_next_block_for_its_pair);
    RUN(a_bidirectional_bind_keeps_to_a_block_that_reaches_the_pin);
    RUN(a_node_bidirectional_line_idles_high_between_frames);
    RUN(a_plain_pads_input_is_off_while_its_block_drives_it);
    RUN(a_bind_keeps_out_of_a_fenced_block);
    return test_summary("out_dshot");
}
