/**
 * @file
 * @brief The bench logic analyser in the LA image; see la_hw.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_hw.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "hardware/gpio.h"

#include "iomcu_link.h"
#include "la_cap.h"
#include "la_con.h"
#include "update_hw.h"

#if IOMCU_CONSOLE
#include "console_hw.h"
#include "page_console.h"
#endif

#if IOMCU_BOARD_RBMOD
/** @brief The board's pin table: the rbmod carrier. */
#define LA_BOARD la_board_rbmod
#else
/** @brief The board's pin table: the RP2350-CAN module. */
#define LA_BOARD la_board_module
#endif

static la_run_t s_run;            /**< the session */
static uint64_t s_la_pins;        /**< the pins the capture holds */
/** @brief The capture buffer. */
static uint8_t  s_buf[LA_HW_BUF_BYTES] __attribute__((aligned(4)));

/**
 * @brief The bank, for la_run_arm(): SAFE, or held by an update.
 * @param ctx unused
 * @return its state
 */
static la_bank_t ops_bank(void *ctx)
{
    (void)ctx;
    return update_hw_holds_arm() ? LA_BANK_UPDATE : LA_BANK_SAFE;
}

/**
 * @brief Whether the pin belongs to something else: another function, or
 *        its output enable on.  The capture's own pins are not counted.
 * @param g the GPIO
 * @return true when the pin belongs to something else
 */
static bool held(unsigned g)
{
    const gpio_function_t fn = gpio_get_function(g);

    if ((s_la_pins & ((uint64_t)1u << g)) != 0u) {
        return false;
    }
    return (fn != GPIO_FUNC_SIO && fn != GPIO_FUNC_NULL)
           || gpio_is_dir_out(g);
}

/**
 * @brief The pins' state, for la_cfg_check().
 * @param ctx unused
 * @param s   the masks, out
 */
static void ops_pins(void *ctx, la_pinstate_t *s)
{
    (void)ctx;
    for (unsigned g = 0u; g < NUM_BANK0_GPIOS && g < 64u; ++g) {
        const uint64_t bit = (uint64_t)1u << g;

        if (held(g)) {
            s->held |= bit;
            /* A watched pin reads as its pad is. */
            if (la_cap_pad_blind((uint8_t)g)) {
                s->blind |= bit;
            }
        }
    }
    /* A UART transport's TX and RX: the link's, never the capture's. */
    s->busy = IOMCU_LINK_PINS;
}

/**
 * @brief The pins the capture takes.
 * @param ctx  unused
 * @param mask the pins
 */
static void ops_hold(void *ctx, uint64_t mask)
{
    (void)ctx;
    s_la_pins = mask;
}

/**
 * @brief la_cap_pad_save() as an op.
 * @param ctx unused
 * @param g the GPIO
 * @param pad the pad's state, out
 */
static void ops_pad_save(void *ctx, uint8_t g, la_pad_t *pad)
{
    (void)ctx;
    la_cap_pad_save(g, pad);
}

/**
 * @brief la_cap_pad_take() as an op.
 * @param ctx unused
 * @param g the GPIO
 * @param pull the pull the input gets
 */
static void ops_pad_take(void *ctx, uint8_t g, la_pull_t pull)
{
    (void)ctx;
    la_cap_pad_take(g, pull);
}

/**
 * @brief la_cap_pad_driven() as an op.
 * @param ctx unused
 * @param g the GPIO
 * @return true when the pad can drive its pin
 */
static bool ops_pad_driven(void *ctx, uint8_t g)
{
    (void)ctx;
    return la_cap_pad_driven(g);
}

/**
 * @brief la_cap_pad_restore() as an op.
 * @param ctx unused
 * @param g the GPIO
 * @param pad the state ops_pad_save() kept
 */
static void ops_pad_restore(void *ctx, uint8_t g, const la_pad_t *pad)
{
    (void)ctx;
    la_cap_pad_restore(g, pad);
}

/**
 * @brief la_cap_start() as an op.
 * @param ctx unused
 * @param p the checked plan
 * @param r the mode and the trigger
 * @param buf raw mode: the capture buffer, 4-byte aligned
 * @param ring edge mode: the staging ring, out
 * @return LA_START_OK, LA_START_NO_PIO or LA_START_NO_DMA
 */
static la_start_t ops_start(void *ctx, const la_plan_t *p, const la_req_t *r,
                            void *buf, la_ring_t *ring)
{
    (void)ctx;
    return la_cap_start(p, r, buf, ring);
}

/**
 * @brief la_cap_head() as an op.
 * @param ctx unused
 * @return edge mode: the staging slot written next; raw mode: the samples
 *         written; 0 with no capture
 */
static uint32_t ops_head(void *ctx)
{
    (void)ctx;
    return la_cap_head();
}

/**
 * @brief la_cap_stalled() as an op.
 * @param ctx unused
 * @return true when a state was lost since the last call, which clears the
 *         record
 */
static bool ops_stalled(void *ctx)
{
    (void)ctx;
    return la_cap_stalled();
}

/**
 * @brief la_cap_halt() as an op.
 * @param ctx unused
 */
static void ops_halt(void *ctx)
{
    (void)ctx;
    la_cap_halt();
}

/**
 * @brief la_cap_release() as an op.
 * @param ctx unused
 */
static void ops_release(void *ctx)
{
    (void)ctx;
    la_cap_release();
}

/**
 * @brief la_cap_now_us() as an op.
 * @param ctx unused
 * @return the low 32 bits of TIMER0's count, us
 */
static uint32_t ops_now(void *ctx)
{
    (void)ctx;
    return la_cap_now_us();
}

/** @brief The PIO driver and its pads. */
static const la_ops_t k_ops = {
    ops_bank, ops_pins, ops_hold, ops_pad_save, ops_pad_take, ops_pad_driven,
    ops_pad_restore, ops_start, ops_head, ops_stalled, ops_halt, ops_release,
    ops_now,
};

#if IOMCU_CONSOLE
static la_con_t s_con;            /**< the console words */

/**
 * @brief One console line from the LA's words.
 * @param ctx unused
 * @param fmt the format, as printf()
 */
static void con_say(void *ctx, const char *fmt, ...)
{
    static char line[PAGE_CONSOLE_OUT_LINE];
    va_list ap;

    (void)ctx;
    va_start(ap, fmt);
    (void)vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    console_hw_say("%s", line);
}

/**
 * @brief The console output's free bytes.
 * @param ctx unused
 * @return the bytes
 */
static size_t con_room(void *ctx)
{
    (void)ctx;
    return console_hw_room();
}

/**
 * @brief Who holds a pin, for `la pins`.
 * @param ctx unused
 * @param g   the GPIO
 * @return the words, or NULL
 */
static const char *con_owner(void *ctx, uint8_t g)
{
    const uint64_t bit = (uint64_t)1u << g;
    const gpio_function_t fn = gpio_get_function(g);

    (void)ctx;
    if ((s_la_pins & bit) != 0u) {
        return "LA";
    }
    if ((IOMCU_LINK_PINS & bit) != 0u) {
        return "link";
    }
    if (fn != GPIO_FUNC_SIO && fn != GPIO_FUNC_NULL) {
        return "another function";
    }
    return gpio_is_dir_out(g) ? "an output" : NULL;
}

/** @brief The console the words write to. */
static const la_con_io_t k_io = { con_say, con_room, con_owner, NULL };

bool la_hw_line(void *ctx, char **tok, unsigned n)
{
    (void)ctx;
    return la_con_line(&s_con, tok, n);
}

void la_hw_console_pass(void)
{
    la_con_pass(&s_con);
}
#endif

void la_hw_init(void)
{
    la_run_init(&s_run, &LA_BOARD, &k_ops, NULL, s_buf, sizeof(s_buf));
#if IOMCU_CONSOLE
    la_con_init(&s_con, &s_run, &k_io);
#endif
}

void la_hw_pass(bool arm)
{
    la_run_pass(&s_run, arm);
}

la_run_t *la_hw_run(void)
{
    return &s_run;
}
