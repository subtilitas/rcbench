/**
 * @file
 * @brief The bench logic analyser on this board; see iomcu_la.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu_la.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "hardware/gpio.h"

#include "iomcu.h"
#include "la_cap.h"
#include "la_con.h"
#include "ram_arena.h"

#if IOMCU_BOARD_RSN
#include "pass_cap.h"
#include "pass_ring.h"
#endif
#if IOMCU_CONSOLE
#include "console_hw.h"
#include "page_console.h"
#endif

#if IOMCU_BOARD_RSN
/** @brief The board's pin table: the remote servo node. */
#define LA_BOARD   la_board_rsn
#elif IOMCU_BOARD_RBMOD
/** @brief The board's pin table: the rbmod carrier. */
#define LA_BOARD   la_board_rbmod
#else
/** @brief The board's pin table: the RP2350-CAN module. */
#define LA_BOARD   la_board_module
#endif

uint64_t s_la_pins;               /* see iomcu.h */

static la_run_t s_run;            /**< the session */
static bool     s_arm_req;        /**< the gate passed ARM in the last pass */
/**
 * @brief The bank, for la_run_arm().
 * @param ctx unused
 * @return its state
 */
static la_bank_t ops_bank(void *ctx)
{
    (void)ctx;
    if (s_outputs.armed) {
        return LA_BANK_ARMED;
    }
    if (s_arm_req) {
        return LA_BANK_PENDING;
    }
    return update_hw_holds_arm() ? LA_BANK_UPDATE : LA_BANK_SAFE;
}

/**
 * @brief Whether an output slot names the pin.
 * @param g the GPIO
 * @return true when one does
 */
static bool slot_on(unsigned g)
{
    for (unsigned i = 0u; i < OUT_MAX_SLOTS; ++i) {
        if (s_outputs.slot[i].driver != OUT_DRIVER_NONE
            && s_outputs.slot[i].pin == g) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Whether the bench holds the pin: the test ewline's pin_free() makes,
 *        without the bank.
 * @param g the GPIO
 * @return true when it does
 */
static bool held(unsigned g)
{
    const gpio_function_t fn = gpio_get_function(g);

    return !outputs_pin_available(&s_outputs, (uint8_t)g)
           || (fn != GPIO_FUNC_SIO && fn != GPIO_FUNC_NULL)
           || gpio_is_dir_out(g) || slot_on(g);
}

/**
 * @brief The pins' state, for la_cfg_check().
 * @param ctx unused
 * @param s   the masks, out
 */
static void ops_pins(void *ctx, la_pinstate_t *s)
{
    (void)ctx;
    reserve_held();
    for (unsigned g = 0u; g < NUM_BANK0_GPIOS && g < 64u; ++g) {
        const uint64_t bit = (uint64_t)1u << g;
        const bool h = held(g);

        if (h) {
            s->held |= bit;
        }
        /* A pin the LA takes gets its input back; one it watches, or any
         * pin of a board that takes none, reads as its pad is. */
        if ((h || IOMCU_BOARD_RSN) && la_cap_pad_blind((uint8_t)g)) {
            s->blind |= bit;
        }
    }
    s->busy = sense_page_held(&s_sense);
}

/**
 * @brief The pins the LA takes, reserved against every page.
 * @param ctx  unused
 * @param mask the pins
 */
static void ops_hold(void *ctx, uint64_t mask)
{
    (void)ctx;
    s_la_pins = mask;
    reserve_held();
}

#if !IOMCU_BOARD_RSN
/** @brief la_cap_pad_save() as an op. */
static void ops_pad_save(void *ctx, uint8_t g, la_pad_t *pad)
{
    (void)ctx;
    la_cap_pad_save(g, pad);
}

/** @brief la_cap_pad_take() as an op. */
static void ops_pad_take(void *ctx, uint8_t g, la_pull_t pull)
{
    (void)ctx;
    la_cap_pad_take(g, pull);
}

/** @brief la_cap_pad_driven() as an op. */
static bool ops_pad_driven(void *ctx, uint8_t g)
{
    (void)ctx;
    return la_cap_pad_driven(g);
}

/** @brief la_cap_pad_restore() as an op. */
static void ops_pad_restore(void *ctx, uint8_t g, const la_pad_t *pad)
{
    (void)ctx;
    la_cap_pad_restore(g, pad);
}
#endif

/** @brief la_cap_now_us() as an op. */
static uint32_t ops_now(void *ctx)
{
    (void)ctx;
    return la_cap_now_us();
}

/**
 * @brief The shared block for the capture (ram_arena.h).
 * @param ctx unused
 * @return NULL when the LA holds it, else its owner's name
 */
static const char *ops_claim(void *ctx)
{
    (void)ctx;
    if (ram_lease_take(&s_ram_lease, RAM_LEASE_LA)) {
        return NULL;
    }
    return ram_lease_name(ram_lease_owner(&s_ram_lease));
}

/**
 * @brief The shared block given back.
 * @param ctx unused
 */
static void ops_unclaim(void *ctx)
{
    (void)ctx;
    (void)ram_lease_give(&s_ram_lease, RAM_LEASE_LA);
}

#if IOMCU_BOARD_RSN
/**
 * @brief The capture on the pass-through's running ring.
 * @param ctx  unused
 * @param p    the plan
 * @param r    the request
 * @param buf  unused: edge mode only
 * @param ring the ring, out
 * @return LA_START_OK, or LA_START_NO_RING when the capture does not run
 */
static la_start_t ops_start(void *ctx, const la_plan_t *p, const la_req_t *r,
                            void *buf, la_ring_t *ring)
{
    (void)ctx;
    (void)p;
    (void)r;
    (void)buf;
    if (!pass_cap_running()) {
        return LA_START_NO_RING;
    }
    ring->states = pass_cap_states();
    ring->stamps = pass_cap_stamps();
    ring->size = PASS_RING_EVENTS;
    ring->live = true;
    return LA_START_OK;
}

/** @brief pass_cap_head() as an op. */
static uint32_t ops_head(void *ctx)
{
    (void)ctx;
    return pass_cap_head();
}

/** @brief The ring belongs to the pass-through: nothing to stop. */
static void ops_none(void *ctx)
{
    (void)ctx;
}

/** @brief Board 3's ops: no pin taken, the pass-through's ring.
 *  Its FIFO stall flag is the pass-through's to read. */
static const la_ops_t k_ops = {
    ops_bank, ops_pins, ops_hold, NULL, NULL, NULL, NULL,
    ops_start, ops_head, NULL, ops_none, ops_none, ops_now,
    ops_claim, ops_unclaim,
};
#else
/** @brief la_cap_start() as an op, its staging rings after the buffer. */
static la_start_t ops_start(void *ctx, const la_plan_t *p, const la_req_t *r,
                            void *buf, la_ring_t *ring)
{
    (void)ctx;
    return la_cap_start(p, r, buf,
                        (uint8_t *)ram_arena() + RAM_ARENA_LA_BYTES, ring);
}

/** @brief la_cap_head() as an op. */
static uint32_t ops_head(void *ctx)
{
    (void)ctx;
    return la_cap_head();
}

/** @brief la_cap_stalled() as an op. */
static bool ops_stalled(void *ctx)
{
    (void)ctx;
    return la_cap_stalled();
}

/** @brief la_cap_halt() as an op. */
static void ops_halt(void *ctx)
{
    (void)ctx;
    la_cap_halt();
}

/** @brief la_cap_release() as an op. */
static void ops_release(void *ctx)
{
    (void)ctx;
    la_cap_release();
}

/** @brief Boards 1 and 2: the PIO driver and its pads. */
static const la_ops_t k_ops = {
    ops_bank, ops_pins, ops_hold, ops_pad_save, ops_pad_take, ops_pad_driven,
    ops_pad_restore, ops_start, ops_head, ops_stalled, ops_halt, ops_release,
    ops_now, ops_claim, ops_unclaim,
};
#endif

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
    if (slot_on(g)) {
        return "OUTPUTS slot";
    }
    if ((prog_port_pins(&s_prog) & bit) != 0u) {
        return "PROG port";
    }
    if ((esc_port_pins(&s_esc) & bit) != 0u) {
        return "ESC wire";
    }
    if ((supply_page_pins(&s_supply) & bit) != 0u) {
        return "SUPPLY";
    }
    if ((sense_page_held(&s_sense) & bit) != 0u) {
        return "SENSE";
    }
    if ((tone_page_pins(&s_tone) & bit) != 0u) {
        return "TONE";
    }
    if ((thru_pins() & bit) != 0u) {
        return "PASS";
    }
    if ((s_console_pins & bit) != 0u) {
        return "console test";
    }
    if ((s_base_reserved & bit) != 0u) {
        return "board";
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
    la_run_init(&s_run, &LA_BOARD, &k_ops, NULL, ram_arena(),
                RAM_ARENA_LA_BYTES);
#if IOMCU_CONSOLE
    la_con_init(&s_con, &s_run, &k_io);
#endif
}

void la_hw_pass(bool arm, bool off)
{
    s_arm_req = arm && !s_outputs.armed;
    if (off) {
        la_run_note_off(&s_run);
    }
    la_run_pass(&s_run, arm || s_outputs.armed);
}

la_run_t *la_hw_run(void)
{
    return &s_run;
}
