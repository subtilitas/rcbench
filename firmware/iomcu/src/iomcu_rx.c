/**
 * @file
 * @brief The RX_CTL, RX_DATA, RX_PASS, RX_FRAME and RX_FRAW pages and the
 * port's hardware they drive; see iomcu.h for the other files.  rx_port.c and rx_pass.c decide;
 * these do what they say.
 *
 * The page receives a receiver's bus on a programming port's pin
 * (protocols/rxuart).  It holds the port's PWM and nothing else: no ARM, no
 * SUPPLY page, no supply of its own.  Boards 3 and 4 (no IOMCU_RX) serve
 * neither page.
 *
 * Bus 7 (LINK_RX_BUS_PPM, since 4.57) is the PPM (pulse-position modulation)
 * sum signal: the hooks below open the same line on it, and rx_hw_pull()
 * returns the pin's edges as 2 bytes each, an even count per call.  RX_PASS
 * decodes the edges on the IOmcu from 4.58 (rx_pass.c).
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"
#include "link_pages_prog.h"
#include "link_pages_rx.h"

#if IOMCU_RX

#include "rxu_line.h"

#if IOMCU_RXP
/** @brief The pass-through of a bus receiver to the PWM outputs. */
static rx_pass_t s_rx_pass;
/** @brief The newest frame, for a line whose frames are decoded here. */
static rx_frame_page_t s_rx_frame;
/**
 * @brief Whether the receiver line listens: the page holds it and a stop has
 *        not parked it.
 * @return true while RX_CTL is RUN.
 */
static bool rxp_line_run(void)
{
    return rx_port_state(&s_rx_port) == LINK_RX_RUN;
}
#endif

/** @brief The receiver line: one state machine, 11 words, 2 DMA channels. */
static rxu_line_t s_rx_line;
/** @brief The line's two rings, 8KiB each, on an 8KiB boundary. */
static rxu_rings_t s_rx_rings;

/**
 * @brief The pin of a port the IOmcu holds; a port without a pin, one the
 *        silicon refused, or a DShot port has none to hand over.
 * @param ctx  Unused.
 * @param port The programming port.
 * @return The GPIO, or RX_PORT_NO_PIN.
 */
static uint8_t rx_hw_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return prog_port_wire_pin(&s_prog, port, outputs_hw_ports_bound());
}

/**
 * @brief The port's pin from its generator to the receiver line.  The page
 *        says it holds the pin, so ports_apply() releases it and leaves it
 *        unbound; the open parks the pad.
 * @param ctx  Unused.
 * @param port Unused.
 * @param pin  The GPIO.
 * @param bus  The bus, an rxu_bus_t.
 * @return True when the line opened on it.
 */
static bool rx_hw_take(void *ctx, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)ctx;
    (void)port;
    ports_apply();
    return rxu_line_open(&s_rx_line, &s_rx_rings, pin, bus) == RXU_LINE_OK;
}

/**
 * @brief And back: the page holds no pin, so ports_apply() binds the port as
 *        the PROG page has it.
 * @param ctx Unused.
 * @return True when the port holds its pin again.
 */
static bool rx_hw_give(void *ctx)
{
    (void)ctx;
    const uint8_t port = s_rx_port.port;

    rxu_line_close(&s_rx_line);
    ports_apply();
    return port < LINK_PG_PORTS_MAX
           && (outputs_hw_ports_bound() & (1u << port)) != 0u;
}

/**
 * @brief The held line changes bus.  The pin stays the page's: ports_apply()
 *        is not called, so the port binds no PWM on it between the buses.
 * @param ctx Unused.
 * @param bus The new bus, an rxu_bus_t.
 * @return True when the line opened for the bus.
 */
static bool rx_hw_reformat(void *ctx, uint8_t bus)
{
    (void)ctx;
    return rxu_line_open(&s_rx_line, &s_rx_rings, s_rx_line.pin, bus)
           == RXU_LINE_OK;
}

/**
 * @brief The line parked (input, pull-down, not read) or receiving.
 * @param ctx    Unused.
 * @param listen True to receive.
 */
static void rx_hw_listen(void *ctx, bool listen)
{
    (void)ctx;
    if (listen) {
        rxu_line_listen(&s_rx_line);
    } else {
        rxu_line_park(&s_rx_line);
    }
}

/**
 * @brief The first step of a stop: no new character, the pushed ones in the
 *        rings, the channels stopped.
 * @param ctx Unused.
 * @return false when an entry did not arrive in time.
 */
static bool rx_hw_quiesce(void *ctx)
{
    (void)ctx;
    return rxu_line_quiesce(&s_rx_line);
}

/**
 * @brief The bytes the line received since the last call: characters, or on
 *        bus 7 whole edges, 2 bytes each.
 * @param ctx  Unused.
 * @param out  Takes them.
 * @param max  Room in @p out.
 * @param lost Set when bytes were lost where no byte says so.
 * @return Bytes written.
 */
static size_t rx_hw_pull(void *ctx, rxu_ev_t *out, size_t max, bool *lost)
{
    (void)ctx;
    return rxu_line_take(&s_rx_line, out, max, lost);
}

/**
 * @brief The 1us timer the bytes' stamps come from.
 * @param ctx Unused.
 * @return Its low 32 bits.
 */
static uint32_t rx_hw_now_us(void *ctx)
{
    (void)ctx;
    return rxu_line_now_us();
}

/**
 * @brief The line's bit time error.
 * @param ctx Unused.
 * @return ppm; 0 on bus 7, which has no bit time.
 */
static uint32_t rx_hw_err_ppm(void *ctx)
{
    (void)ctx;
    return s_rx_line.clock.err_ppm;
}

void rx_init(void)
{
    rxu_line_init(&s_rx_line);
    const rx_port_hw_t hw = {
        .ctx    = NULL,
        .ports  = IOMCU_PROG_PORTS,
        .frames = IOMCU_RXP,
        .pin    = rx_hw_pin,
        .take   = rx_hw_take,
        .give   = rx_hw_give,
        .reformat = rx_hw_reformat,
        .listen = rx_hw_listen,
        .quiesce = rx_hw_quiesce,
        .pull   = rx_hw_pull,
        .now_us = rx_hw_now_us,
        .err_ppm = rx_hw_err_ppm,
    };

    (void)rx_port_init(&s_rx_port, &hw);
#if IOMCU_RXP
    rx_pass_init(&s_rx_pass, &s_outputs);
    /* The line's one decoder takes the bytes and hands the pass-through its
     * frames. */
    rx_frame_page_init(&s_rx_frame, &s_rx_pass.mem);
    rx_port_tap(&s_rx_port, rx_frames_tap, rx_frames_tap_lost, &s_rx_pass.mem);
#endif
}

void rx_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rx_port_read(&s_rx_port, off, n, out);
}

uint8_t rx_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    /* The masks as they stand at this command: a PROG or OUTPUTS write
     * earlier in the same batch of frames counts. */
    ports_exclusive();
#if IOMCU_RXP
    /* A new configuration of the line (an accepted OPEN, CLOSE or REFORMAT)
     * ends the pass-through at once: its decoder belongs to the bus held
     * before. */
    const uint8_t nack = rx_pass_rx_ctl_write(&s_rx_pass, &s_rx_port, off, n,
                                              in, s_now_ms);
    /* A STOP, ABORT or CLOSE of the line ends the pass-through in this
     * frame, not at the next pass. */
    rx_pass_step(&s_rx_pass, rxp_line_run(), s_now_ms);
    rx_frame_page_line(&s_rx_frame, &s_rx_port, s_now_ms);
#else
    const uint8_t nack = rx_port_write(&s_rx_port, off, n, in, s_now_ms);
#endif

    /* From this frame on KST, HITEC, ESC_WIRE and YGE_PROG refuse, and the
     * port's pulses end.  ARM and the SUPPLY page are not touched. */
    ports_exclusive();
    outputs_hw_ports_drive(ports_pulsing());
    sense_page_ports(&s_sense, ports_pulsing());
    return nack;
}

void rx_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rx_port_data_read(&s_rx_port, off, n, out);
}

#if IOMCU_RXP
void rxp_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rx_pass_read(&s_rx_pass, off, n, out, s_now_ms);
}

uint8_t rxp_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    const rx_pass_ctx_t c = {
        .armed = bank_armed(&s_state),
        .line_run = rxp_line_run(),
        .bus = s_rx_port.bus,
    };

    return rx_pass_write(&s_rx_pass, off, n, in, &c, s_now_ms);
}

void rxf_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rx_frame_page_read(&s_rx_frame, off, n, out, s_now_ms);
}

void rxf_raw_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    rx_frame_page_raw_read(&s_rx_frame, off, n, out);
}

void rxp_pass(uint32_t now_ms)
{
    rx_pass_step(&s_rx_pass, rxp_line_run(), now_ms);
    rx_frame_page_line(&s_rx_frame, &s_rx_port, now_ms);
}

#endif

#else  /* boards 3 and 4: no page */

void rx_init(void)
{
    /* The port holds nothing: no hook is set, no page is served. */
    (void)rx_port_init(&s_rx_port, NULL);
}

void rx_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    (void)off;
    (void)n;
    (void)out;
}

uint8_t rx_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    (void)off;
    (void)n;
    (void)in;
    return (uint8_t)LINK_NACK_BAD_PAGE;
}

void rx_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    (void)off;
    (void)n;
    (void)out;
}

#endif

#if !IOMCU_RXP
/* No RX_PASS, RX_FRAME or RX_FRAW here: boards 3 and 4, and the SENSE_TRACE
 * image. */

void rxp_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    (void)off;
    (void)n;
    (void)out;
}

uint8_t rxp_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    (void)off;
    (void)n;
    (void)in;
    return (uint8_t)LINK_NACK_BAD_PAGE;
}

void rxp_pass(uint32_t now_ms)
{
    (void)now_ms;
}
#endif
