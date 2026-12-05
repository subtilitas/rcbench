# The rpbb firmware: an RP2354B that runs two 4-switch buck-boost
# converters and answers on I2C (Inter-Integrated Circuit) as two TI
# TPS55285 at 75h and 74h.  pico-sdk 2.3.0, the tag the IOmcu builds with.
cmake_minimum_required(VERSION 3.13)

# The board header boards/rpbb.h: RP2350B die, 2MB stacked flash,
# console on UART0 TX GPIO32, RX GPIO3 (UART aux).
set(PICO_BOARD_HEADER_DIRS "${CMAKE_CURRENT_LIST_DIR}/boards")
set(PICO_BOARD rpbb)
set(PICO_PLATFORM rp2350)

include(pico_sdk_import.cmake)
project(rcbench-rpbb C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

pico_sdk_init()

# The control core, the same sources the host suite builds.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/core" core)
# The TPS55285 register model and its pin driver on the two I2C blocks:
# converter 1 answers at 75h on I2C0, converter 2 at 74h on I2C1.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/tps55285" tps55285)
# The MCP4728 limit DAC and its PIO I2C bus driver.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/mcp4728" mcp4728)

add_executable(rcbench-rpbb
    src/main.c
    # The safe start: every OE high before the clocks start, a runtime
    # init function the SDK calls before main().
    src/rpbb_safe.c
    # The two TPS55285 targets on the host bus.
    src/rpbb_host.c
    # The hardware layer under the control core: PWM slices and compare
    # DMA rings, the on-chip ADC sequence, the ADS131M08 on SPI1, the
    # control tick and trip interrupt on core 1, heartbeat and watchdog
    # on core 0.
    src/rpbb_pwm.c
    src/rpbb_adc.c
    src/rpbb_ads_hw.c
    src/rpbb_core1.c
    src/rpbb_safety.c
    # The limit DAC: trip levels, write and read-back.
    src/rpbb_dac.c
    # Core 0's supervision of both converters: register models, EN, INT,
    # start requests, the gated target, the DAC read-back count.
    src/rpbb_app.c
)
target_include_directories(rcbench-rpbb PRIVATE
    include
    src
    # rcbench_version.h only: the release number in the boot line.
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/link/include")

# The firmware's own sources are held to the same warnings as the IOmcu's,
# scoped to this target so the SDK's headers are not judged by them.
target_compile_options(rcbench-rpbb PRIVATE -Wall -Wextra -Werror -Wshadow)
target_compile_options(rcbench_rpbb_core PRIVATE -Wall -Wextra -Werror -Wshadow)
target_compile_options(rcbench_tps55285 PRIVATE -Wall -Wextra -Werror -Wshadow)
target_compile_options(rcbench_mcp4728 PRIVATE -Wall -Wextra -Werror -Wshadow)
target_link_libraries(rcbench-rpbb
    pico_stdlib
    pico_multicore
    hardware_adc
    hardware_clocks
    hardware_dma
    hardware_gpio
    hardware_irq
    hardware_pwm
    hardware_spi
    hardware_sync
    hardware_watchdog
    rcbench_rpbb_core
    rcbench_tps55285_rp2350
    rcbench_mcp4728_rp2350
)

# The console on UART0 (J6 pins 4 and 5), not USB: the USB-C port is for
# BOOTSEL and the PD (Power Delivery) input.
pico_enable_stdio_uart(rcbench-rpbb 1)
pico_enable_stdio_usb(rcbench-rpbb 0)

# The whole image runs from RAM: the control tick on core 1 never waits
# for a flash fetch.
pico_set_binary_type(rcbench-rpbb copy_to_ram)

pico_add_extra_outputs(rcbench-rpbb)
