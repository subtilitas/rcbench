/**
 * @file rpbb.h
 * @brief pico-sdk board header of the rpbb board.
 *
 * An RP2354B: the RP2350B die with a 2MB Winbond W25Q16JV flash stacked in
 * the QFN-80 package.  12.000MHz crystal as in the Raspberry Pi RP2350
 * Minimal design, console on UART0 (J6: TX GPIO32 pin 4, RX GPIO3 pin 5
 * through the UART aux function, which the SDK's UART_FUNCSEL_NUM picks
 * for a GPIO with bit 1 set), status LED on GPIO26.  No default I2C or SPI: both I2C blocks serve the host bus as
 * targets, SPI1 serves the ADS131M08.
 *
 * The SDK also includes this header from assembler, so it holds only
 * preprocessor directives; CMake reads its pico_board_cmake_set lines,
 * which Doxygen skips.  The full GPIO map is
 * firmware/rpbb/include/rpbb_pins.h.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef _BOARDS_RPBB_H
#define _BOARDS_RPBB_H

/// @cond SDK_CMAKE
pico_board_cmake_set(PICO_PLATFORM, rp2350)
/// @endcond

/** @brief Board detection. */
#define RCBENCH_RPBB

/** @brief RP2350 variant B: 48 GPIO, ADC on GPIO40 to GPIO47. */
#define PICO_RP2350A 0

#ifndef PICO_DEFAULT_UART
/** @brief The console's UART. */
#define PICO_DEFAULT_UART 0
#endif
#ifndef PICO_DEFAULT_UART_TX_PIN
/** @brief Console TX, J6 pin 4. */
#define PICO_DEFAULT_UART_TX_PIN 32
#endif
#ifndef PICO_DEFAULT_UART_RX_PIN
/** @brief Console RX, J6 pin 5 (UART0 RX on F11, UART aux). */
#define PICO_DEFAULT_UART_RX_PIN 3
#endif
#ifndef PICO_DEFAULT_UART_BAUD_RATE
/** @brief Console baud rate. */
#define PICO_DEFAULT_UART_BAUD_RATE 115200
#endif

#ifndef PICO_DEFAULT_LED_PIN
/** @brief Status LED (R319, D1). */
#define PICO_DEFAULT_LED_PIN 26
#endif

#ifndef PICO_XOSC_STARTUP_DELAY_MULTIPLIER
/** @brief Crystal start-up delay, as the Minimal design's board files. */
#define PICO_XOSC_STARTUP_DELAY_MULTIPLIER 64
#endif

/** @brief Flash command set of the stacked W25Q16JV. */
#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1

#ifndef PICO_FLASH_SPI_CLKDIV
/** @brief Flash clock divider. */
#define PICO_FLASH_SPI_CLKDIV 2
#endif

/// @cond SDK_CMAKE
pico_board_cmake_set_default(PICO_FLASH_SIZE_BYTES, (2 * 1024 * 1024))
/// @endcond
#ifndef PICO_FLASH_SIZE_BYTES
/** @brief The stacked flash: 2MB. */
#define PICO_FLASH_SIZE_BYTES (2 * 1024 * 1024)
#endif

/// @cond SDK_CMAKE
pico_board_cmake_set_default(PICO_RP2350_A2_SUPPORTED, 1)
/// @endcond
#ifndef PICO_RP2350_A2_SUPPORTED
/** @brief Images also run on an A2 stepping. */
#define PICO_RP2350_A2_SUPPORTED 1
#endif

#endif
