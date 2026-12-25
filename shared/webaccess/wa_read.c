/**
 * @file wa_read.c
 * @brief See wa_read.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wa_read.h"

uint32_t wa_read_wait(const wa_read_t *r)
{
    const wa_read_io_t *io = r->io;
    if (io->stopped(io->ctx)) {
        return 0u;
    }
    const uint32_t spent = (uint32_t)(io->now_ms(io->ctx) - r->start_ms);
    if (spent >= r->limit_ms) {
        return 0u;
    }
    const uint32_t left = r->limit_ms - spent;
    return (left < WA_READ_SLICE_MS) ? left : WA_READ_SLICE_MS;
}

void wa_read_piece(const wa_read_t *r)
{
    r->io->set_wait(r->io->ctx, wa_read_wait(r));
}

int32_t wa_read_run(wa_read_t *r, const wa_read_io_t *io, uint8_t *dst,
                    uint32_t n, uint32_t limit_ms)
{
    r->io = io;
    r->start_ms = io->now_ms(io->ctx);
    r->limit_ms = limit_ms;
    for (;;) {
        const uint32_t wait = wa_read_wait(r);
        if (wait == 0u) {
            return WA_READ_FAILED;
        }
        io->set_wait(io->ctx, wait);
        const int32_t got = io->read(io->ctx, dst, n);
        if (got != WA_READ_AGAIN) {
            return got;
        }
    }
}
