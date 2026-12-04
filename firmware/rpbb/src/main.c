/**
 * @file main.c
 * @brief rpbb firmware entry: console on UART0 (J6), the status LED and
 *        the two TPS55285 targets on the host bus.
 *
 * The pins are already safe when main() runs (rpbb_safe.c runs before
 * it).  This image switches nothing: all four legs stay off, both
 * outputs disconnected, no discharge, VBUS off, no heartbeat.  It answers
 * on the host bus as two TPS55285, converter 1 at 75h and converter 2 at
 * 74h (rpbb_host.c); the register images go nowhere yet.  The console
 * answers `pins` with the level of every GPIO of the map, `regs` with
 * both register images and `help` with the command list; the LED toggles
 * every 500ms.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "hardware/gpio.h"
#include "hardware/watchdog.h"
#include "pico/stdlib.h"

#include "rcbench_version.h"
#include "rpbb_host.h"
#include "rpbb_pins.h"
#include "rpbb_safe.h"
#include "tps55285.h"

/** @brief LED toggle interval in microseconds. */
#define LED_PERIOD_US 500000u

/** @brief Longest console line in characters, without its end. */
#define LINE_MAX_CHARS 31u

/** @brief One row of the map for the `pins` command. */
typedef struct {
    const char *name; /**< board net */
    uint8_t     gpio; /**< GPIO number */
} pin_row_t;

/// @cond RPBB_INTERNAL
#define PIN_ROW_(name, gpio, fsel, role, arg) {#name, gpio},
/// @endcond

/** @brief The map as the console prints it. */
static const pin_row_t k_rows[] = { RPBB_PIN_TABLE(PIN_ROW_) };

/** @brief Print every GPIO of the map: net, number, direction, level. */
static void print_pins(void)
{
    for (size_t i = 0; i < sizeof k_rows / sizeof k_rows[0]; ++i) {
        const unsigned g = k_rows[i].gpio;
        printf("GPIO%-2u %-12s %s %d\n", g, k_rows[i].name,
               gpio_is_dir_out(g) ? "out" : "in ", gpio_get(g) ? 1 : 0);
    }
}

/** @brief Print both register images 00h to 07h and the ACK counts. */
static void print_regs(void)
{
    static const uint8_t addr[RPBB_HOST_CONVERTERS] = {RPBB_ADDR_CONV1,
                                                       RPBB_ADDR_CONV2};
    for (unsigned k = 0; k < RPBB_HOST_CONVERTERS; ++k) {
        const tps55285_target_t *t = rpbb_host_model(k);
        printf("%02Xh:", addr[k]);
        for (uint8_t r = 0; r <= TPS55285_REG_STATUS; ++r) {
            printf(" %02X", tps55285_target_reg(t, r));
        }
        printf("  acked %lu\n", (unsigned long)rpbb_host_acked(k));
    }
}

/**
 * @brief Run one console line.
 * @param line the line without its end
 */
static void run_line(const char *line)
{
    if (strcmp(line, "pins") == 0) {
        print_pins();
    } else if (strcmp(line, "regs") == 0) {
        print_regs();
    } else if (strcmp(line, "help") == 0) {
        printf("pins  level of every GPIO\n"
               "regs  registers 00h to 07h of 75h and 74h, and the bytes\n"
               "      ACKed that a TPS55285 NACKs\n"
               "help  this list\n");
    } else if (line[0] != '\0') {
        printf("unknown command: %s (help lists them)\n", line);
    }
}

/**
 * @brief Take the console's waiting characters; run a line at its end.
 * @param buf line buffer of LINE_MAX_CHARS + 1 characters
 * @param len characters in @p buf
 */
static void poll_console(char *buf, size_t *len)
{
    for (;;) {
        const int c = getchar_timeout_us(0);
        if (c == PICO_ERROR_TIMEOUT) {
            return;
        }
        if (c == '\r' || c == '\n') {
            buf[*len] = '\0';
            run_line(buf);
            *len = 0;
        } else if (*len < LINE_MAX_CHARS) {
            buf[(*len)++] = (char)c;
        }
    }
}

/**
 * @brief Start the console and serve it.
 * @return never returns
 */
int main(void)
{
    rpbb_safe_pins();
    stdio_init_all();
    printf("rpbb %s: legs off (OE high), outputs disconnected, "
           "discharge off, VBUS off, no heartbeat\n",
           RCBENCH_VERSION_STRING);
    if (!rpbb_host_start(watchdog_caused_reboot())) {
        printf("host bus: an I2C block did not open\n");
    }

    char line[LINE_MAX_CHARS + 1u];
    size_t len = 0;
    bool led = false;
    uint64_t next = time_us_64() + LED_PERIOD_US;
    for (;;) {
        poll_console(line, &len);
        if (time_us_64() >= next) {
            next += LED_PERIOD_US;
            led = !led;
            gpio_put(RPBB_GPIO_LED, led);
        }
    }
}
