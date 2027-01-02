/**
 * @file
 * @brief The BUSTEL_CTL and BUSTEL_DATA pages and the port's hardware they
 *        drive; see iomcu.h for the other files.  bustel_port.c decides;
 *        these do what it says.
 *
 * The page polls a model's telemetry sensor on a programming port's pin
 * (protocols/btline, protocols/sport).  It holds the port's PWM and nothing
 * else: no ARM, no SUPPLY page, no supply of its own.  Boards 3 and 4 (no
 * IOMCU_BUSTEL) serve neither page.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"
#include "link_pages_prog.h"

#if IOMCU_BUSTEL

#include "btl_line.h"

/** @brief The line: one state machine, 12 words, 2 DMA channels. */
static btl_line_t s_bustel_line;

/**
 * @brief The pin of a port the IOmcu holds; a port without a pin, one the
 *        silicon refused, or a DShot port has none to hand over.
 * @param ctx  Unused.
 * @param port The programming port.
 * @return The GPIO, or BUSTEL_PORT_NO_PIN.
 */
static uint8_t bustel_hw_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return prog_port_wire_pin(&s_prog, port, outputs_hw_ports_bound());
}

/**
 * @brief The pin from the port to the line.  The page holds it already, so
 *        ports_apply() leaves the port unbound; the open parks the pad.
 * @param ctx  Unused.
 * @param pin  The GPIO.
 * @param form The line format.
 * @return True when the line opened on it.
 */
static bool bustel_hw_take(void *ctx, uint8_t pin, btl_form_id_t form)
{
    (void)ctx;
    ports_apply();
    return btl_line_open(&s_bustel_line, pin, (unsigned)form) == BTL_LINE_OK;
}

/**
 * @brief And back: the page holds no pin, so ports_apply() binds the port as
 *        the PROG page has it.
 * @param ctx  Unused.
 * @param port The programming port.
 * @return True when the port holds its pin again.
 */
static bool bustel_hw_give(void *ctx, uint8_t port)
{
    (void)ctx;
    btl_line_close(&s_bustel_line);
    ports_apply();
    return port < LINK_PG_PORTS_MAX
           && (outputs_hw_ports_bound() & (1u << port)) != 0u;
}

/**
 * @brief Sends characters and receives what follows.
 * @param ctx   Unused.
 * @param chars The characters.
 * @param n     How many.
 * @return False on a closed line.
 */
static bool bustel_hw_send(void *ctx, const uint16_t *chars, unsigned n)
{
    (void)ctx;
    return btl_line_send(&s_bustel_line, chars, n);
}

/**
 * @brief The characters received since the last call.
 * @param ctx  Unused.
 * @param out  Takes them.
 * @param max  Room in @p out.
 * @param lost Set when some are missing.
 * @return Characters written.
 */
static unsigned bustel_hw_recv(void *ctx, btl_char_t *out, unsigned max,
                               bool *lost)
{
    (void)ctx;
    return btl_line_take(&s_bustel_line, out, max, lost);
}

/**
 * @brief The pad an input at once.
 * @param ctx Unused.
 */
static void bustel_hw_park(void *ctx)
{
    (void)ctx;
    btl_line_park(&s_bustel_line);
}

/**
 * @brief The line's bit time error.
 * @param ctx Unused.
 * @return ppm.
 */
static uint32_t bustel_hw_err_ppm(void *ctx)
{
    (void)ctx;
    return s_bustel_line.err_ppm;
}

void bustel_init(void)
{
    const bustel_port_hw_t hw = {
        .ctx     = NULL,
        .ports   = IOMCU_PROG_PORTS,
        .pin     = bustel_hw_pin,
        .take    = bustel_hw_take,
        .give    = bustel_hw_give,
        .send    = bustel_hw_send,
        .recv    = bustel_hw_recv,
        .park    = bustel_hw_park,
        .err_ppm = bustel_hw_err_ppm,
    };

    btl_line_init(&s_bustel_line);
    (void)bustel_port_init(&s_bustel, &hw);
}

void bustel_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    bustel_port_read(&s_bustel, off, n, out);
}

uint8_t bustel_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    /* The masks as they stand at this command: a write of another page
     * earlier in the same batch of frames counts. */
    ports_exclusive();
    const uint8_t nack = bustel_port_write(&s_bustel, off, n, in, s_now_ms);

    /* From this frame on the other wire pages refuse, and the port's pulses
     * end.  ARM and the SUPPLY page are not touched. */
    ports_exclusive();
    outputs_hw_ports_drive(ports_pulsing());
    sense_page_ports(&s_sense, ports_pulsing());
    return nack;
}

void bustel_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    bustel_port_data(&s_bustel, off, n, out, s_now_ms);
}

#else  /* boards 3 and 4: no page */

void bustel_init(void)
{
    /* The port holds nothing: no hook is set, no page is served. */
    (void)bustel_port_init(&s_bustel, NULL);
}

#endif
