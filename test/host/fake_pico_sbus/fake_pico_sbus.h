/**
 * @file
 * @brief The part of the pico-sdk protocols/sbus/rp2350/out_sbus.c calls, for
 *         test_sbus_line.c: types and declarations.
 *
 * The test defines the functions and keeps a pad with its PIO output latch, so
 * it can see what the pad does.  It says nothing about the chip.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef FAKE_PICO_SBUS_H
#define FAKE_PICO_SBUS_H

#include <stdbool.h>
#include <stdint.h>

typedef unsigned int uint;

#define GPIO_IN false

typedef struct {
    uint32_t txf[4];
} pio_hw_t;
typedef pio_hw_t *PIO;

typedef struct {
    int origin;
} pio_program_t;

typedef struct {
    uint32_t data_size, read_inc, write_inc, dreq;
} dma_channel_config;

enum dma_channel_transfer_size { DMA_SIZE_8, DMA_SIZE_16, DMA_SIZE_32 };
enum gpio_function { GPIO_FUNC_SIO = 5, GPIO_FUNC_PIO0 = 6 };

void dma_channel_abort(uint ch);
void dma_channel_unclaim(uint ch);
int dma_claim_unused_channel(bool required);
dma_channel_config dma_channel_get_default_config(uint ch);
void channel_config_set_transfer_data_size(dma_channel_config *c,
                                           enum dma_channel_transfer_size s);
void channel_config_set_read_increment(dma_channel_config *c, bool on);
void channel_config_set_write_increment(dma_channel_config *c, bool on);
void channel_config_set_dreq(dma_channel_config *c, uint dreq);
void dma_channel_configure(uint ch, const dma_channel_config *c,
                           volatile void *write, const volatile void *read,
                           uint32_t count, bool trigger);
bool dma_channel_is_busy(uint ch);
void dma_channel_set_read_addr(uint ch, const volatile void *read, bool trigger);
void dma_channel_set_trans_count(uint ch, uint32_t count, bool trigger);

void gpio_set_function(uint pin, enum gpio_function fn);
void gpio_set_dir(uint pin, bool out);
void gpio_set_input_enabled(uint pin, bool on);

void pio_sm_set_enabled(PIO pio, uint sm, bool on);
void pio_sm_clear_fifos(PIO pio, uint sm);
void pio_remove_program(PIO pio, const pio_program_t *prog, uint offset);
void pio_sm_unclaim(PIO pio, uint sm);
bool pio_claim_free_sm_and_add_program_for_gpio_range(
    const pio_program_t *prog, PIO *pio, uint *sm, uint *offset, uint base,
    uint count, bool set_range);
void pio_sm_set_pins_with_mask64(PIO pio, uint sm, uint64_t values,
                                 uint64_t mask);
void pio_sm_set_consecutive_pindirs(PIO pio, uint sm, uint base, uint count,
                                    bool is_out);
void pio_gpio_init(PIO pio, uint pin);
uint pio_get_dreq(PIO pio, uint sm, bool tx);

uint32_t time_us_32(void);

extern const pio_program_t sbus_tx_program;
void sbus_tx_program_init(PIO pio, uint sm, uint offset, uint pin, float baud);

#endif /* FAKE_PICO_SBUS_H */
