/**
 * @file
 * @brief The part of the pico-sdk protocols/pulse_in/rp2350/pulse_cap.c
 *        calls, for test_pulse_cap.c: types and declarations.
 *
 * The test defines the functions.  It says nothing about the chip.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef FAKE_PICO_PULSE_H
#define FAKE_PICO_PULSE_H

#include <stdbool.h>
#include <stdint.h>

typedef unsigned int uint;

typedef struct {
    uint32_t rxf[4];
    uint32_t fdebug;
} pio_hw_t;
typedef pio_hw_t *PIO;

typedef struct {
    int length;
} pio_program_t;

typedef struct {
    uint pin;
    bool right, autopush, joined;
    uint divider;
} pio_sm_config;

typedef struct {
    uint32_t size, dreq, ring_bits;
    bool     read_inc, write_inc, ring_write;
} dma_channel_config;

typedef struct {
    uint32_t write_addr;
    uint32_t al1_ctrl;
} dma_channel_hw_t;
typedef struct {
    dma_channel_hw_t ch[16];
} dma_hw_t;

enum { PIO_FDEBUG_RXSTALL_LSB = 0, PIO_FIFO_JOIN_RX = 2, DMA_SIZE_32 = 2 };
enum { pio_x = 1, pio_null = 3, clk_sys = 5 };
#define DMA_CH0_CTRL_TRIG_EN_BITS 1u
#define pulse_cap_offset_high 2u

extern dma_hw_t fake_dma;
#define dma_hw (&fake_dma)
extern const pio_program_t pulse_cap_program;

uint32_t clock_get_hz(int clock);
uint64_t time_us_64(void);

pio_sm_config pulse_cap_program_get_default_config(uint offset);
void sm_config_set_jmp_pin(pio_sm_config *c, uint pin);
void sm_config_set_in_shift(pio_sm_config *c, bool right, bool autopush,
                            uint threshold);
void sm_config_set_clkdiv_int_frac8(pio_sm_config *c, uint whole,
                                    uint8_t frac);
void sm_config_set_fifo_join(pio_sm_config *c, int join);
void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint pin, uint count,
                                    bool out);
int  pio_sm_init(PIO pio, uint sm, uint pc, const pio_sm_config *c);
int  pio_sm_set_config(PIO pio, uint sm, const pio_sm_config *c);
void pio_sm_put(PIO pio, uint sm, uint32_t word);
uint pio_encode_pull(bool if_empty, bool block);
uint pio_encode_mov(int dest, int src);
void pio_sm_exec(PIO pio, uint sm, uint instr);
void pio_sm_set_enabled(PIO pio, uint sm, bool on);
uint pio_get_dreq(PIO pio, uint sm, bool tx);
void pio_gpio_init(PIO pio, uint pin);
bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range);
void pio_remove_program_and_unclaim_sm(const pio_program_t *prog, PIO pio,
                                       uint sm, uint offset);

int  dma_claim_unused_channel(bool required);
void dma_channel_unclaim(uint ch);
void dma_channel_abort(uint ch);
dma_channel_config dma_channel_get_default_config(uint ch);
void channel_config_set_transfer_data_size(dma_channel_config *c, int size);
void channel_config_set_read_increment(dma_channel_config *c, bool on);
void channel_config_set_write_increment(dma_channel_config *c, bool on);
void channel_config_set_ring(dma_channel_config *c, bool write, uint bits);
void channel_config_set_dreq(dma_channel_config *c, uint dreq);
uint32_t dma_encode_endless_transfer_count(void);
void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger);
dma_channel_hw_t *dma_channel_hw_addr(uint ch);
void hw_clear_bits(uint32_t *reg, uint32_t bits);

void gpio_init(uint pin);
void gpio_pull_up(uint pin);
void gpio_pull_down(uint pin);

#endif /* FAKE_PICO_PULSE_H */
