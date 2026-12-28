/**
 * @file
 * @brief The KST line's RP2350 driver (protocols/kst/rp2350/kst_line.c) against
 *        a model of the pad and of the pico-sdk calls it makes (fake_pico/):
 *        the level on the wire at every call from the close to the next user
 *        of the pin.
 *
 * The pad follows the state machine's latch while the pad is the block's and
 * the pin's direction there is an output; else its pull holds it.  Both bits
 * belong to the block, not to the machine: they stay as they are when the
 * program is unloaded.  A running machine changes them between any two calls,
 * to each of the four states a frame, a reply and the idle have.
 *
 * Cases:
 * - an_open_line_drives_low_and_never_showed_a_high
 * - a_close_holds_the_wire_low_and_leaves_no_direction
 * - the_next_user_of_the_pin_finds_nothing_driven
 * - an_open_after_a_close_drives_low_with_no_high_between
 * - a_close_of_a_closed_line_touches_nothing
 *
 * Not tested here: the chip.  test_kst_pio runs the program.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "hardware/pio.h"
#include "kst_line.h"

#define PIN 13u

/** @brief The pad, the block's two bits of the pin, and what the wire did. */
static struct {
    bool     pio_func;       /* the pad is the block's                    */
    bool     dir, latch;     /* the pin's in the block                    */
    bool     up, down;       /* pulls                                     */
    bool     enabled;        /* the machine runs                          */
    int      run_to;         /* bits a running machine sets, -1 none      */
    bool     watch;          /* count from here                           */
    unsigned calls, highs, floats, driven;
    unsigned claims, dma;
    pio_hw_t hw;
    dma_channel_hw_t ch;
} g;

const pio_program_t kst_line_program = { -1 };

/** @brief The wire between two calls. */
static void look(void)
{
    const bool driven = g.pio_func && g.dir;
    if (!g.watch) {
        return;
    }
    ++g.calls;
    g.driven += driven;
    g.highs += driven ? g.latch : (g.up && !g.down);
    g.floats += !driven && !g.up && !g.down;
}
/** @brief Each call: the machine runs before it. */
static void at_call(void)
{
    if (g.enabled && g.run_to >= 0) {
        g.dir = (g.run_to & 1) != 0;
        g.latch = (g.run_to & 2) != 0;
    }
    look();
}

uint32_t clock_get_hz(enum clock_index c) { (void)c; return 150000000u; }
uint32_t time_us_32(void) { return 0u; }
bool dma_channel_is_busy(uint ch) { (void)ch; return false; }
void dma_channel_abort(uint ch) { (void)ch; at_call(); }
void dma_channel_unclaim(uint ch) { (void)ch; at_call(); --g.dma; }
int dma_claim_unused_channel(bool required) { (void)required; return (int)g.dma++; }
dma_channel_hw_t *dma_channel_hw_addr(uint ch) { (void)ch; return &g.ch; }
dma_channel_config dma_channel_get_default_config(uint ch)
{
    dma_channel_config c;
    (void)ch;
    memset(&c, 0, sizeof c);
    return c;
}
void channel_config_set_transfer_data_size(dma_channel_config *c, enum dma_channel_transfer_size s) { (void)c; (void)s; }
void channel_config_set_read_increment(dma_channel_config *c, bool on) { (void)c; (void)on; }
void channel_config_set_write_increment(dma_channel_config *c, bool on) { (void)c; (void)on; }
void channel_config_set_dreq(dma_channel_config *c, uint dreq) { (void)c; (void)dreq; }
void dma_channel_configure(uint ch, const dma_channel_config *c, volatile void *write, const volatile void *read, uint32_t count, bool trigger)
{
    (void)ch; (void)c; (void)write; (void)read; (void)count; (void)trigger;
}
void gpio_init(uint pin) { (void)pin; at_call(); g.pio_func = false; look(); }
void gpio_set_dir(uint pin, bool out) { (void)pin; at_call(); CHECK(!out); }
void gpio_set_pulls(uint pin, bool up, bool down)
{
    (void)pin;
    at_call();
    g.up = up;
    g.down = down;
    look();
}
uint pio_encode_set(enum pio_src_dest dest, uint value) { return 0x1000u | ((uint)dest << 4) | value; }
uint pio_encode_jmp(uint addr) { return 0x2000u | addr; }
void pio_sm_exec(PIO pio, uint sm, uint instr)
{
    (void)pio; (void)sm;
    at_call();
    if ((instr & 0xF000u) == 0x1000u) {
        if (((instr >> 4) & 0xFu) == (uint)pio_pins) {
            g.latch = (instr & 1u) != 0u;
        } else {
            g.dir = (instr & 1u) != 0u;
        }
    }
    look();
}
void pio_sm_set_enabled(PIO pio, uint sm, bool on) { (void)pio; (void)sm; at_call(); g.enabled = on; }
void pio_sm_clear_fifos(PIO pio, uint sm) { (void)pio; (void)sm; at_call(); }
void pio_sm_restart(PIO pio, uint sm) { (void)pio; (void)sm; at_call(); }
void pio_sm_init(PIO pio, uint sm, uint pc, const pio_sm_config *c) { (void)pio; (void)sm; (void)pc; (void)c; at_call(); g.enabled = false; }
uint pio_sm_get_pc(PIO pio, uint sm) { (void)pio; (void)sm; return 0u; }
bool pio_sm_is_tx_fifo_empty(PIO pio, uint sm) { (void)pio; (void)sm; return true; }
uint pio_get_dreq(PIO pio, uint sm, bool tx) { (void)pio; (void)sm; return tx; }
void pio_gpio_init(PIO pio, uint pin) { (void)pio; (void)pin; at_call(); g.pio_func = true; look(); }
bool pio_claim_free_sm_and_add_program_for_gpio_range(const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base, uint count, bool set_range)
{
    (void)prog; (void)base; (void)count; (void)set_range;
    *pio = &g.hw;
    *sm = 1u;
    *offset = 0u;
    ++g.claims;
    return true;
}
void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio, uint sm, uint offset)
{
    (void)prog; (void)pio; (void)sm; (void)offset;
    at_call();
    --g.claims;
}
void sm_config_set_out_pins(pio_sm_config *c, uint base, uint count) { (void)c; (void)count; CHECK_EQ(base, PIN); }
void sm_config_set_set_pins(pio_sm_config *c, uint base, uint count) { (void)c; (void)count; CHECK_EQ(base, PIN); }
void sm_config_set_jmp_pin(pio_sm_config *c, uint pin) { (void)c; CHECK_EQ(pin, PIN); }
void sm_config_set_out_shift(pio_sm_config *c, bool right, bool autopull, uint thresh) { (void)c; (void)right; (void)autopull; (void)thresh; }
void sm_config_set_in_shift(pio_sm_config *c, bool right, bool autopush, uint thresh) { (void)c; (void)right; (void)autopush; (void)thresh; }
void sm_config_set_clkdiv_int_frac(pio_sm_config *c, uint32_t i, uint8_t f) { (void)c; (void)i; (void)f; }
pio_sm_config kst_line_program_get_default_config(uint offset)
{
    pio_sm_config c;
    (void)offset;
    memset(&c, 0, sizeof c);
    return c;
}

/** @brief Count the wire's levels from here on. */
static void watch(void)
{
    g.watch = true;
    g.calls = g.highs = g.floats = g.driven = 0u;
}

/** @brief An open line whose machine stands in state @p bits and moves to
 *         @p next while the close runs.
 *  @param l    The line.
 *  @param bits Bit 0 the direction, bit 1 the latch.
 *  @param next The same, reached between two calls. */
static void open_in(kst_line_t *l, int bits, int next)
{
    memset(&g, 0, sizeof g);
    g.run_to = -1;
    kst_line_init(l);
    CHECK_EQ(kst_line_open(l, PIN), KST_LINE_OK);
    g.dir = (bits & 1) != 0;
    g.latch = (bits & 2) != 0;
    g.run_to = next;
}

TEST_CASE(an_open_line_drives_low_and_never_showed_a_high)
{
    kst_line_t l;
    memset(&g, 0, sizeof g);
    g.run_to = -1;
    g.down = true;
    g.dir = g.latch = true;                  /* what a former user left */
    watch();
    kst_line_init(&l);
    CHECK_EQ(kst_line_open(&l, PIN), KST_LINE_OK);
    CHECK_EQ(g.highs, 0u);
    CHECK_EQ(g.floats, 0u);
    CHECK(g.pio_func && g.dir && !g.latch);
}

TEST_CASE(a_close_holds_the_wire_low_and_leaves_no_direction)
{
    kst_line_t l;
    for (int bits = 0; bits < 4; ++bits) {
        for (int next = 0; next < 4; ++next) {
            open_in(&l, bits, next);
            watch();
            kst_line_close(&l);
            /* Only the first call, gpio_init(), can still find the machine on
             * the pad; from there the pull-down holds the wire. */
            CHECK(g.driven <= 1u);
            CHECK(g.highs <= (next == 3 ? 1u : 0u));
            CHECK_EQ(g.floats, 0u);
            CHECK(!g.pio_func);
            CHECK(g.down && !g.up);
            CHECK(!g.dir);
            CHECK(!g.enabled);
            CHECK_EQ(g.claims, 0u);
            CHECK_EQ(g.dma, 0u);
        }
    }
}

/* The next driver gives the pad to its block before it has set a direction:
 * with the direction left behind it would drive the wire, high when the close
 * came inside a high half-cell. */
TEST_CASE(the_next_user_of_the_pin_finds_nothing_driven)
{
    kst_line_t l;
    for (int next = 0; next < 4; ++next) {
        open_in(&l, 1, next);
        kst_line_close(&l);
        watch();
        pio_gpio_init(&g.hw, PIN);
        CHECK(g.calls > 0u);
        CHECK_EQ(g.driven, 0u);
        CHECK_EQ(g.highs, 0u);
        CHECK_EQ(g.floats, 0u);
        /* It sets its latch, then its direction: low goes to its level. */
        pio_sm_exec(&g.hw, 1u, pio_encode_set(pio_pins, 0u));
        pio_sm_exec(&g.hw, 1u, pio_encode_set(pio_pindirs, 1u));
        CHECK_EQ(g.highs, 0u);
        CHECK_EQ(g.floats, 0u);
    }
}

TEST_CASE(an_open_after_a_close_drives_low_with_no_high_between)
{
    kst_line_t l;
    for (int next = 0; next < 4; ++next) {
        open_in(&l, 1, next);
        kst_line_close(&l);
        g.run_to = -1;
        watch();
        CHECK_EQ(kst_line_open(&l, PIN), KST_LINE_OK);
        CHECK_EQ(g.highs, 0u);
        CHECK_EQ(g.floats, 0u);
        CHECK(g.pio_func && g.dir && !g.latch);
    }
}

TEST_CASE(a_close_of_a_closed_line_touches_nothing)
{
    kst_line_t l;
    open_in(&l, 1, -1);
    kst_line_close(&l);
    watch();
    kst_line_close(&l);
    kst_line_close(NULL);
    CHECK_EQ(g.calls, 0u);
}

int main(void)
{
    RUN(an_open_line_drives_low_and_never_showed_a_high);
    RUN(a_close_holds_the_wire_low_and_leaves_no_direction);
    RUN(the_next_user_of_the_pin_finds_nothing_driven);
    RUN(an_open_after_a_close_drives_low_with_no_high_between);
    RUN(a_close_of_a_closed_line_touches_nothing);
    return test_summary("kst_line");
}
