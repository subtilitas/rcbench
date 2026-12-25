/**
 * @file rcbench_rsn9.h
 * @brief pico-sdk board header of the servo node(9x) (IOMCU_BOARD=rsn9).
 *
 * An RP2354B: the RP2350B die with a 2MB Winbond W25Q16JV flash in the
 * QFN-80 package, no PSRAM.  12.000MHz crystal (Y201).  Status LED on
 * GPIO 15, active high.  No default UART, I2C or SPI: UART0 on GPIO 2 and
 * 3 is the link to the display, and both I2C blocks are the rail's
 * (shared/outputs/include/rsn9_pins.h).
 *
 * The SDK also includes this header from assembler, so it holds only
 * preprocessor directives; CMake reads its pico_board_cmake_set lines,
 * which Doxygen skips.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef _BOARDS_RCBENCH_RSN9_H
#define _BOARDS_RCBENCH_RSN9_H

/// @cond SDK_CMAKE
pico_board_cmake_set(PICO_PLATFORM, rp2350)
/// @endcond

/** @brief Board detection. */
#define RCBENCH_RSN9

/** @brief RP2350 variant B: 48 GPIO, ADC on GPIO40 to GPIO47. */
#define PICO_RP2350A 0

#ifndef PICO_DEFAULT_LED_PIN
/** @brief LED_STATUS. */
#define PICO_DEFAULT_LED_PIN 15
#endif

#ifndef PICO_XOSC_STARTUP_DELAY_MULTIPLIER
/** @brief Crystal start-up delay, as the Minimal design's board files. */
#define PICO_XOSC_STARTUP_DELAY_MULTIPLIER 64
#endif

/** @brief Flash command set of the W25Q16JV in the package. */
#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1

#ifndef PICO_FLASH_SPI_CLKDIV
/** @brief Flash clock divider. */
#define PICO_FLASH_SPI_CLKDIV 2
#endif

/// @cond SDK_CMAKE
pico_board_cmake_set_default(PICO_FLASH_SIZE_BYTES, (2 * 1024 * 1024))
/// @endcond
#ifndef PICO_FLASH_SIZE_BYTES
/** @brief The flash in the package: 2MB. */
#define PICO_FLASH_SIZE_BYTES (2 * 1024 * 1024)
#endif

/// @cond SDK_CMAKE
pico_board_cmake_set_default(PICO_RP2350_A2_SUPPORTED, 1)
/// @endcond
#ifndef PICO_RP2350_A2_SUPPORTED
/** @brief The UF2 also loads on an A2 stepping; the image then drives
 *         nothing (chip_gate.h). */
#define PICO_RP2350_A2_SUPPORTED 1
#endif

#endif
