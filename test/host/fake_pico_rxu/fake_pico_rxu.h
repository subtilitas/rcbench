/**
 * @file
 * @brief The part of the pico-sdk protocols/rxuart/rp2350/rxu_line.c calls, for
 *         test_rxu_line.c: types and declarations.
 *
 * The test defines the functions and keeps a pad with its PIO output-enable
 * latch, so it can see whether the receiver's pin is driven.  It says nothing
 * about the chip.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef FAKE_PICO_RXU_H
#define FAKE_PICO_RXU_H

#include <stdbool.h>
#include <stdint.h>

typedef unsigned int uint;

#define NUM_BANK0_GPIOS 48u
#define PIO_FDEBUG_RXSTALL_LSB 0u
#define GPIO_IN false
#define DMA_CH0_CTRL_TRIG_EN_BITS 0x1u
#define DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS 0x80000000u
#define hw_clear_bits(addr, mask) (*(addr) &= ~(uint32_t)(mask))

typedef struct {
    uint32_t fdebug;
    uint32_t txf[4];
    uint32_t rxf[4];
} pio_hw_t;
typedef pio_hw_t *PIO;

typedef struct {
    uint32_t in_pin, in_count, jmp_pin, in_right, in_thresh, div_int, div_frac;
} pio_sm_config;

typedef struct {
    int origin;
} pio_program_t;

typedef struct {
    uint32_t data_size, read_inc, write_inc, dreq, ring_bits, chain;
} dma_channel_config;

typedef struct {
    uint32_t write_addr;
} dma_channel_hw_t;

typedef struct {
    struct {
        uint32_t al1_ctrl;
    } ch[16];
} dma_hw_t;

typedef struct {
    uint32_t timerawl;
} timer_hw_t;

enum pio_src_dest { pio_pins = 0, pio_x = 1, pio_y = 2, pio_null = 3,
                    pio_pindirs = 4 };
enum dma_channel_transfer_size { DMA_SIZE_8, DMA_SIZE_16, DMA_SIZE_32 };
enum clock_index { clk_sys };
enum gpio_override { GPIO_OVERRIDE_NORMAL, GPIO_OVERRIDE_INVERT };

extern dma_hw_t *const dma_hw;
extern timer_hw_t *const timer0_hw;

uint32_t clock_get_hz(enum clock_index c);
uint32_t time_us_32(void);

void dma_channel_abort(uint ch);
void dma_channel_unclaim(uint ch);
int dma_claim_unused_channel(bool required);
dma_channel_hw_t *dma_channel_hw_addr(uint ch);
dma_channel_config dma_channel_get_default_config(uint ch);
void channel_config_set_transfer_data_size(dma_channel_config *c,
                                           enum dma_channel_transfer_size s);
void channel_config_set_read_increment(dma_channel_config *c, bool on);
void channel_config_set_write_increment(dma_channel_config *c, bool on);
void channel_config_set_ring(dma_channel_config *c, bool write, uint bits);
void channel_config_set_dreq(dma_channel_config *c, uint dreq);
void channel_config_set_chain_to(dma_channel_config *c, uint ch);
void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger);
void dma_channel_start(uint ch);

void gpio_init(uint pin);
void gpio_set_dir(uint pin, bool out);
void gpio_set_pulls(uint pin, bool up, bool down);
void gpio_set_input_enabled(uint pin, bool on);
void gpio_set_inover(uint pin, enum gpio_override o);

uint pio_encode_set(enum pio_src_dest dest, uint value);
uint pio_encode_jmp(uint addr);
uint pio_encode_mov_not(enum pio_src_dest dest, enum pio_src_dest src);
void pio_sm_exec(PIO pio, uint sm, uint instr);
void pio_sm_set_enabled(PIO pio, uint sm, bool on);
void pio_sm_clear_fifos(PIO pio, uint sm);
bool pio_sm_is_rx_fifo_empty(PIO pio, uint sm);
void busy_wait_us_32(uint32_t delay_us);
void pio_sm_restart(PIO pio, uint sm);
void pio_sm_init(PIO pio, uint sm, uint pc, const pio_sm_config *c);
void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint base, uint count,
                                    bool is_out);
uint pio_get_dreq(PIO pio, uint sm, bool tx);
void pio_gpio_init(PIO pio, uint pin);
bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range);
void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio,
                                       uint sm, uint offset);
void sm_config_set_in_pin_base(pio_sm_config *c, uint base);
void sm_config_set_in_pin_count(pio_sm_config *c, uint count);
void sm_config_set_jmp_pin(pio_sm_config *c, uint pin);
void sm_config_set_in_shift(pio_sm_config *c, bool right, bool autopush,
                            uint thresh);
void sm_config_set_clkdiv_int_frac8(pio_sm_config *c, uint32_t i, uint8_t f);

extern const pio_program_t rxu_rx8_program;
extern const pio_program_t rxu_rx9_program;
extern const pio_program_t rxu_ppm_program;
#define rxu_ppm_offset_sample 3u
pio_sm_config rxu_rx8_program_get_default_config(uint offset);
pio_sm_config rxu_rx9_program_get_default_config(uint offset);
pio_sm_config rxu_ppm_program_get_default_config(uint offset);

#endif /* FAKE_PICO_RXU_H */
