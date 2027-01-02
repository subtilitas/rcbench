# The IOmcu firmware: protocol timing, capture, sampling and the power
# path.  Everything with a deadline runs here.
cmake_minimum_required(VERSION 3.13)

# PICO_BOARD defaults to pimoroni_pico_plus2_rp2350 because the SDK (software
# development kit) has no board file for the Waveshare RP2350-CAN module the
# bring-up runs on (RP2350A, 4MB flash); the default builds and runs on it.
# Override with -DPICO_BOARD=... for another module.  The final board needs an
# RP2350B: servo outputs, servo inputs, the ESC (electronic speed controller)
# channels, the one-wire programming lines, the host link, CAN (Controller
# Area Network), I2C (Inter-Integrated Circuit), the encoder, the load gates
# and the safety line come to 27 to 32 GPIO (general-purpose input/output),
# and a Pico 2 brings out 26.
# The rsn9 carrier's RP2354B has a board header of its own
# (boards/rcbench_rsn9.h: 2MB flash in the package, no PSRAM), chosen here
# because the SDK reads PICO_BOARD before IOMCU_BOARD's branch below.
if(NOT DEFINED PICO_BOARD AND IOMCU_BOARD STREQUAL "rsn9")
    set(PICO_BOARD_HEADER_DIRS "${CMAKE_CURRENT_LIST_DIR}/boards")
    set(PICO_BOARD rcbench_rsn9)
endif()
if(NOT DEFINED PICO_BOARD)
    set(PICO_BOARD pimoroni_pico_plus2_rp2350)
endif()
if(NOT DEFINED PICO_PLATFORM)
    set(PICO_PLATFORM rp2350)
endif()

include(pico_sdk_import.cmake)
project(rcbench-iomcu C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

pico_sdk_init()

# The same directories the panel registers as ESP-IDF (Espressif
# Internet-of-Things Development Framework) components and the host suite
# builds with plain gcc.  One source list, three build systems.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/mstime" mstime)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/base"   base)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/link"  link)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/bench" bench)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/outputs" outputs)
# The current monitors: drivers, schedule and the service core 1 runs
# (sense_svc.c), on the I2C transaction queue (shared/sense/sense_txq.c)
# and the I2C block through src/sense_i2c.c.  The SENSE page
# validates an INA228 set-up with ina228_calibrate(), so the page and the
# driver hold one rule.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/sense"  sense)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/dshot"  dshot)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/ppm"    ppm)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/ppmin"  ppmin)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/safety" safety)
# The move rules (servo_move.c) run in the sensor schedule's capture.  The
# servo procedures beside them are not called here; --gc-sections drops
# them from the image.
# servo_str.c reads the servo test's English from the one text table.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/text"   text)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/servo"  servo)
# The OpenYGE ESC protocol and the telemetry wire's pin driver of programming
# for YGE ESCs, which the YGE_PROG page runs (src/iomcu_yge.c) and the console
# build's test (src/oyline_console.c) calls; its PIO program is assembled and
# checked below.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/openyge" openyge)
# The receiver line: the core of the RX_CTL and RX_DATA pages' bytes (the
# pages' rules are in shared/outputs/rx_port.c), and on boards 1 and 2 the
# pin driver (src/iomcu_rx.c); its PIO programs are assembled and checked
# below.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/rxuart" rxuart)
# The telemetry sensor on a programming port: S.Port's frames and the line's
# formats (the pages' rules are in shared/outputs/bustel_port.c), and on
# boards 1 and 2 the pin driver (src/iomcu_bustel.c); its PIO program is
# assembled and checked below.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/sport" sport)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/btline" btline)
# S.BUS out: the core (the frame's bytes and the bits of each character, used
# by the renderer in shared/outputs) and, on boards 1 and 2, the pin driver
# that sends the frames (src/outputs_hw.c); its PIO program is assembled and
# checked below.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/sbus" sbus)
# The receiver buses the line's bytes are decoded as, for the pass-through
# of a bus receiver to the PWM outputs (shared/outputs/rx_frames.c and
# rx_pass.c, boards 1 and 2).
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/sumd"   sumd)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/crsf"   crsf)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/exbus"  exbus)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/rxbus"     rxbus)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/pdmini"  pdmini)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/phase_tap" phase_tap)
# The servo node's pass-through: the decoder and the ring reader,
# and on boards 3 and 4 the PIO programs and their driver
# (src/iomcu_pass.c).
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/passthru" passthru)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/kst"     kst)
# The Hitec wire's core and pin driver, which the HITEC page runs
# (src/iomcu_hitec.c); its PIO program is assembled and checked below.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/hitec"   hitec)
# The signal wire of an ESC and its pin driver, which the ESC_WIRE page runs
# (src/iomcu_esc.c); the console build's test (src/ewline_console.c) calls the
# driver as well.  Its PIO program is assembled and checked below.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/escwire" escwire)
# The I2C transaction queue and its driver on the I2C blocks: the sensor
# bus runs on them (src/sense_i2c.c).
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/i2c_txq" i2c_txq)
# The bench logic analyser (LA): its core, and on boards 1 and 2 its PIO
# programs and driver, which the LA image (cmake/la_image.cmake) runs.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/la"      la)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/can"     can)
# The rules of the two update slots (fw_slots.c), which src/update_hw.c
# runs on the boot ROM.  The panel's update files beside them are not
# called here; the linker takes no other object from the library.
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/fwupdate" fwupdate)

add_executable(rcbench-iomcu
    src/main.c
    # main.c cut by subject; iomcu.h lists what each holds.
    src/iomcu_pages.c
    src/iomcu_ports.c
    src/iomcu_kst.c
    src/iomcu_hitec.c
    src/iomcu_esc.c
    src/iomcu_yge.c
    src/iomcu_rx.c
    src/iomcu_bustel.c
    src/iomcu_sbus.c
    # The rbmod carrier's version; empty on the other boards.
    src/iomcu_board.c
    src/iomcu_sense.c
    src/iomcu_psup.c
    src/iomcu_tone.c
    src/iomcu_bind.c
    src/iomcu_can.c
    src/iomcu_uart.c
    # The servo node's stepping check, POWER page and switches; on
    # the other boards its functions do nothing.
    src/iomcu_rsn.c
    # The pass-through of boards 3 and 4: the PASS and PASS_STAT pages and
    # the capture.
    src/iomcu_pass.c
    src/iomcu_report.c
    src/xl2515.c
    src/out_pwm.c
    src/outputs_hw.c
    src/iomcu_rsn_pio.c
    # The rsn9 carrier's pads, ADC sampler and rail pins, and its POWER
    # page and rail controller; on the other boards both are empty.
    src/iomcu_rsn9_hw.c
    src/iomcu_rsn9.c
    src/port_park.c
    src/out_store.c
    src/update_hw.c
    src/sense_i2c.c
    src/sense_core1.c
    src/tone_core1.c
    # Generated by tools/gen_board_drawing.py from the configurator's panel
    # drawing, and checked in so this build needs no Python and no Node.js.
    src/board_drawing_rp2350_can.c
)
# src/ and each folder below it with a header.
include("${CMAKE_CURRENT_LIST_DIR}/../../shared/header_dirs.cmake")
rcbench_header_dirs(IOMCU_SRC_DIRS "${CMAKE_CURRENT_LIST_DIR}/src")
target_include_directories(rcbench-iomcu PRIVATE include ${IOMCU_SRC_DIRS})

# Which board the image is for (include/iomcu_pins.h): rp2350_can, the
# module wired by hand; rbmod, the carrier whose pins are soldered
# (shared/outputs/out_board_rbmod.c); or rsn, the servo node's
# Core2350B (RP2350B, shared/outputs/out_board_rsn.c), one image for
# carriers with and without the port switches.  The board names the files:
# the module's image is rcbench-iomcu.*, a carrier's rcbench-iomcu-<board>.*,
# so no two share a file name.  The rsn image runs on the default
# PICO_BOARD: pimoroni_pico_plus2_rp2350 is an RP2350B with 16MB flash and
# its PSRAM's chip select on GPIO 47, as the Core2350B1 is.  rsn9 is the
# rsn9 carrier's RP2354B (shared/outputs/out_board_rsn9.c), on its own
# board header and partitions-rsn9.json for the 2MB in the package.
set(IOMCU_BOARD "rp2350_can" CACHE STRING "Board the image is for: rp2350_can, rbmod, rsn or rsn9")
set_property(CACHE IOMCU_BOARD PROPERTY STRINGS rp2350_can rbmod rsn rsn9)
set(iomcu_pt_file "${CMAKE_CURRENT_LIST_DIR}/partitions.json")
if(IOMCU_BOARD STREQUAL "rp2350_can")
    set(iomcu_out rcbench-iomcu)
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_BOARD_RBMOD=0
                                                     IOMCU_BOARD_RSN=0
                                                     IOMCU_BOARD_RSN9=0)
elseif(IOMCU_BOARD STREQUAL "rbmod")
    set(iomcu_out rcbench-iomcu-rbmod)
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_BOARD_RBMOD=1
                                                     IOMCU_BOARD_RSN=0
                                                     IOMCU_BOARD_RSN9=0)
elseif(IOMCU_BOARD STREQUAL "rsn")
    set(iomcu_out rcbench-iomcu-rsn)
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_BOARD_RBMOD=0
                                                     IOMCU_BOARD_RSN=1
                                                     IOMCU_BOARD_RSN9=0)
    # No S.BUS output on boards 3 and 4 (out_render.h, OUT_SBUS).
    target_compile_definitions(rcbench_outputs PRIVATE OUT_SBUS=0)
elseif(IOMCU_BOARD STREQUAL "rsn9")
    set(iomcu_out rcbench-iomcu-rsn9)
    set(iomcu_pt_file "${CMAKE_CURRENT_LIST_DIR}/partitions-rsn9.json")
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_BOARD_RBMOD=0
                                                     IOMCU_BOARD_RSN=0
                                                     IOMCU_BOARD_RSN9=1
                                                     IOMCU_FLASH_BYTES=0x200000u
                                                     SENSE_I2C_SHARED=1)
    target_compile_definitions(rcbench_outputs PRIVATE OUT_SBUS=0)
    # The rail controller (shared/rsn9) and the TPS55285's register codec
    # it writes through, in this image only.
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../protocols/tps55285" tps55285)
    add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../../shared/rsn9" rsn9)
    target_compile_options(rcbench_rsn9 PRIVATE -Wall -Wextra -Werror -Wshadow)
    target_link_libraries(rcbench-iomcu hardware_adc rcbench_rsn9)
else()
    message(FATAL_ERROR "IOMCU_BOARD=${IOMCU_BOARD}: rp2350_can, rbmod, rsn or rsn9")
endif()
set_target_properties(rcbench-iomcu PROPERTIES OUTPUT_NAME ${iomcu_out})

# The pass-through of boards 3 and 4 on the chip: MIRROR and CAPTURE in
# PIO0 and the 64KiB ring of their two DMA channels, in the rsn and rsn9
# images only; the rsn9 console image leaves it out, as its RAM does not
# hold the ring beside the console (IOMCU_PASS, src/iomcu.h).  The
# programs as pioasm assembles them must be the ones the host suite runs
# (test/host/test_pass_pio.c, fixtures/pass_mirror_words.txt and
# fixtures/pass_capture_words.txt).
# Rings aligned to their size, which a DMA channel's address wrap needs: the
# tone capture's 16KiB and the pass-through's two of 32KiB.  Left in .bss,
# the linker puts them first, on the next boundary of the largest after
# .data, and 1 byte more of code moves .bss 32KiB up (the rsn9 image
# overflowed by 18,988 bytes that way).  In the rsn and rsn9 images the
# linker script includes in ld/ put the rings at the top of the SRAM, outside
# .bss, and end the heap below them; tools/check_ram.py holds the gap from
# the end of .bss to them at 4KiB or more.
if(IOMCU_BOARD STREQUAL "rsn" OR IOMCU_BOARD STREQUAL "rsn9")
    if(IOMCU_BOARD STREQUAL "rsn9" AND IOMCU_CONSOLE)
        set(iomcu_ring_zone 0x4000)
    else()
        set(iomcu_ring_zone 0x14000)
    endif()
    pico_set_linker_script_var(rcbench-iomcu RING_ZONE_BYTES ${iomcu_ring_zone})
    pico_add_linker_script_override_path(rcbench-iomcu
        ${CMAKE_CURRENT_LIST_DIR}/ld
        FILES section_extra_post_data.incl section_extra_post_end.incl)
    target_compile_definitions(rcbench-iomcu PRIVATE
        TONE_RING_SECTION=\".ring_zone.tone\")
endif()
if(IOMCU_BOARD STREQUAL "rsn"
   OR (IOMCU_BOARD STREQUAL "rsn9" AND NOT IOMCU_CONSOLE))
    target_link_libraries(rcbench-iomcu rcbench_passthru_rp2350)
    foreach(prog pass_mirror pass_capture)
        add_custom_command(TARGET rcbench-iomcu PRE_LINK
            COMMAND ${CMAKE_COMMAND}
                    -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/passthru/rp2350/pass.pio.h
                    -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/${prog}_words.txt
                    -DNAME=${prog}
                    -DTEST=test_pass_pio
                    -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
            VERBATIM)
    endforeach()
endif()

# The link's transport (src/iomcu_link.h): CAN (Controller Area Network)
# through the XL2515 on boards 1 and 2, UART0 at 1Mbaud on boards 3 (rsn)
# and 4 (rsn9).
# Empty takes the board's; `can` or `uart` names one, as for a bring-up of
# the UART transport on the module wired by hand.
set(IOMCU_LINK "" CACHE STRING "Link transport: empty for the board's, can or uart")
set_property(CACHE IOMCU_LINK PROPERTY STRINGS "" can uart)
if(IOMCU_LINK STREQUAL "")
    if(IOMCU_BOARD STREQUAL "rsn" OR IOMCU_BOARD STREQUAL "rsn9")
        set(iomcu_link uart)
    else()
        set(iomcu_link can)
    endif()
else()
    set(iomcu_link ${IOMCU_LINK})
endif()
if(iomcu_link STREQUAL "uart")
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_LINK_UART=1)
elseif(iomcu_link STREQUAL "can")
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_LINK_UART=0)
else()
    message(FATAL_ERROR "IOMCU_LINK=${IOMCU_LINK}: empty, can or uart")
endif()
message(STATUS "rcbench-iomcu: board ${IOMCU_BOARD}, link ${iomcu_link}")

# Core 0's stack: 4096 bytes, all of the SCRATCH_Y region at 0x20081000.  The
# SDK's default is 2048, and the deepest chain from main() with panic() and
# one interrupt on top is 2044 (tools/stack_check.py --iomcu).  The SDK's own
# core 1 stack takes its size from the same definition and fills SCRATCH_X;
# core 1 runs on the array sense_core1.c passes.  The link fails when
# anything else is placed in either region.
target_compile_definitions(rcbench-iomcu PRIVATE PICO_STACK_SIZE=0x1000)

# The image runs from SRAM: the SDK's start-up code copies its code and
# read-only data out of the slot before main().  From flash, every miss of
# the 16KiB XIP (execute in place) cache is a read over the dual-I/O BBh
# set-up the boot ROM leaves, at 50MHz on the station's module; core 1's
# 1,000us sense tick and the rest of the pass evict the CAN and report
# code, and the station measured 2.79 million misses per 3s, can max 1218us
# and report max 1404us.  From SRAM: 0 misses, can max 165us, report max
# 94us, every pass at most 250us.  The flash itself is still read, by the
# output store and an update's checks, through the uncached window.
pico_set_binary_type(rcbench-iomcu copy_to_ram)
# The DShot driver's pin table: the 16 output slots and the 4 programming
# ports; the PPM driver's: the 16 slots (outputs_hw.c asserts both).
target_compile_definitions(rcbench-iomcu PRIVATE OUT_DSHOT_MAX_PINS=20u
                                                 OUT_PPM_MAX_PINS=16u)

# A bring-up build for the current monitors: with no part enabled in flash,
# both are enabled at the SENSE page's defaults for that boot, not saved.
# Off in every image that is released; docs/FirstRun.md §8 uses it.
option(IOMCU_SENSE_BRINGUP "Enable both current monitors at their defaults" OFF)
if(IOMCU_SENSE_BRINGUP)
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_SENSE_BRINGUP=1)
else()
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_SENSE_BRINGUP=0)
endif()

# A debug build that prints INA3221 CH1's 1ms samples on the USB console:
# for 4s after a changed servo pulse or a capture edge, and for 10s after
# `t` on the console (shared/sense/sense_trace.h, docs/FirstRun.md 8.9).
# Off in every image that is released: with it off the image holds no trace
# code.
option(SENSE_TRACE "Print INA3221 CH1's 1 ms samples on the console" OFF)
if(SENSE_TRACE)
    target_sources(rcbench-iomcu PRIVATE src/sense_trace_hw.c)
    target_compile_definitions(rcbench-iomcu PRIVATE SENSE_TRACE=1)
else()
    target_compile_definitions(rcbench-iomcu PRIVATE SENSE_TRACE=0)
endif()

# A bench build that reads command lines on the USB console and reads and
# writes link pages through the page handlers the link uses
# (shared/outputs/page_console.h, docs/BenchConsole.md).  Off in every
# image that is released, except the rsn9 console image, which a release
# carries as an asset of its own: with it off the image holds no console
# code.
# The trace build reads the same console, so the two are not built
# together.
option(IOMCU_CONSOLE "Read and write link pages from the USB console" OFF)
if(IOMCU_CONSOLE AND SENSE_TRACE)
    message(FATAL_ERROR "IOMCU_CONSOLE and SENSE_TRACE both read the USB "
                        "console: build one of them")
endif()
if(IOMCU_CONSOLE)
    target_sources(rcbench-iomcu PRIVATE src/console_hw.c src/ewline_console.c
                                         src/oyline_console.c src/rsn9_console.c)
    target_link_libraries(rcbench-iomcu pico_rand)
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_CONSOLE=1)
    # The rsn9 console image is released beside the rsn9 image (its own
    # asset, docs/BenchConsole.md), so its files carry a name of their own:
    # rcbench-iomcu-rsn9-console.*.  Every other console image keeps its
    # board's name and is not released.
    if(IOMCU_BOARD STREQUAL "rsn9")
        set(iomcu_out rcbench-iomcu-rsn9-console)
        set_target_properties(rcbench-iomcu PROPERTIES OUTPUT_NAME ${iomcu_out})
    endif()
else()
    target_compile_definitions(rcbench-iomcu PRIVATE IOMCU_CONSOLE=0)
endif()

# The PIO (programmable input/output) programs belong to the modules under
# protocols/, each in its rp2350/ folder beside the C that drives it.  They
# are assembled into headers at build time, so the .pio file is the only copy
# of a program and nothing can drift from it.  The generated headers land in
# the build tree, one folder per module.

# The capture program as pioasm assembles it must be the program the host
# suite runs (test/host/test_tone_pio.c, fixtures/tone_cap_words.txt).
add_custom_command(TARGET rcbench-iomcu PRE_LINK
    COMMAND ${CMAKE_COMMAND}
            -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/phase_tap/rp2350/tone_cap.pio.h
            -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/tone_cap_words.txt
            -DNAME=tone_cap
            -DTEST=test_tone_pio
            -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
    VERBATIM)
# The KST line program, the same way (test/host/test_kst_pio.c,
# fixtures/kst_line_words.txt).
add_custom_command(TARGET rcbench-iomcu PRE_LINK
    COMMAND ${CMAKE_COMMAND}
            -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/kst/rp2350/kst_line.pio.h
            -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/kst_line_words.txt
            -DNAME=kst_line
            -DTEST=test_kst_pio
            -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
    VERBATIM)
# The Hitec line program, the same way (test/host/test_hitec_pio.c,
# fixtures/hitec_line_words.txt).
add_custom_command(TARGET rcbench-iomcu PRE_LINK
    COMMAND ${CMAKE_COMMAND}
            -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/hitec/rp2350/hitec_line.pio.h
            -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/hitec_line_words.txt
            -DNAME=hitec_line
            -DTEST=test_hitec_pio
            -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
    VERBATIM)

# The signal wire's line program, the same way (test/host/test_ew_pio.c,
# fixtures/ew_line_words.txt).
add_custom_command(TARGET rcbench-iomcu PRE_LINK
    COMMAND ${CMAKE_COMMAND}
            -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/escwire/rp2350/ew_line.pio.h
            -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/ew_line_words.txt
            -DNAME=ew_line
            -DTEST=test_ew_pio
            -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
    VERBATIM)

# The telemetry wire's line program of programming for YGE ESCs, the same way
# (test/host/test_openyge_pio.c, fixtures/oy_line_words.txt).
add_custom_command(TARGET rcbench-iomcu PRE_LINK
    COMMAND ${CMAKE_COMMAND}
            -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/openyge/rp2350/oy_line.pio.h
            -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/oy_line_words.txt
            -DNAME=oy_line
            -DTEST=test_openyge_pio
            -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
    VERBATIM)

# The receiver line's three programs, on boards 1 and 2 only, the same way
# (test/host/test_rxu_pio.c, fixtures/rxu_rx8_words.txt and
# rxu_rx9_words.txt; test/host/test_rxu_ppm_pio.c, fixtures/rxu_ppm_words.txt).
# The S.BUS output's program, on boards 1 and 2 only, the same way
# (test/host/test_sbus_pio.c, fixtures/sbus_tx_words.txt).
if(IOMCU_BOARD STREQUAL "rp2350_can" OR IOMCU_BOARD STREQUAL "rbmod")
    target_link_libraries(rcbench-iomcu rcbench_sbus_rp2350)
    add_custom_command(TARGET rcbench-iomcu PRE_LINK
        COMMAND ${CMAKE_COMMAND}
                -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/sbus/rp2350/sbus_tx.pio.h
                -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/sbus_tx_words.txt
                -DNAME=sbus_tx
                -DTEST=test_sbus_pio
                -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
        VERBATIM)
endif()

if(IOMCU_BOARD STREQUAL "rp2350_can" OR IOMCU_BOARD STREQUAL "rbmod")
    target_link_libraries(rcbench-iomcu rcbench_rxuart_rp2350)
    # And the telemetry line's (test/host/test_btl_pio.c,
    # fixtures/btline_words.txt).
    target_link_libraries(rcbench-iomcu rcbench_btline_rp2350)
    add_custom_command(TARGET rcbench-iomcu PRE_LINK
        COMMAND ${CMAKE_COMMAND}
                -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/btline/rp2350/btline.pio.h
                -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/btline_words.txt
                -DNAME=btline
                -DTEST=test_btl_pio
                -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
        VERBATIM)
    foreach(prog rxu_rx8 rxu_rx9 rxu_ppm)
        set(rxu_test test_rxu_pio)
        if(prog STREQUAL "rxu_ppm")
            set(rxu_test test_rxu_ppm_pio)
        endif()
        add_custom_command(TARGET rcbench-iomcu PRE_LINK
            COMMAND ${CMAKE_COMMAND}
                    -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/rxuart/rp2350/rxu_line.pio.h
                    -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../test/host/fixtures/${prog}_words.txt
                    -DNAME=${prog}
                    -DTEST=${rxu_test}
                    -P "${CMAKE_CURRENT_LIST_DIR}/cmake/pio_words.cmake"
            VERBATIM)
    endforeach()
endif()

# The IOmcu's own sources are held to the same warnings as the host
# build, scoped to this target so the SDK's headers are not judged by them.
# -Wconversion is off here: the SDK's register macros trip it, and the shared
# arithmetic that needs it is held to it by the host suite.
target_compile_options(rcbench-iomcu PRIVATE
    -Wall -Wextra -Werror -Wshadow)
target_link_libraries(rcbench-iomcu
    pico_stdlib
    hardware_pio
    hardware_pwm
    hardware_dma
    hardware_spi
    hardware_uart
    hardware_gpio
    hardware_flash
    hardware_sync
    hardware_i2c
    # The watchdog on core 0's main loop (shared/safety/loop_watch.h).
    hardware_watchdog
    # Core 1 runs the sensor bus; flash_safe_execute() parks it for the
    # store's windows through the multicore lock-out.
    pico_multicore
    pico_flash
    rcbench_link
    rcbench_sense
    rcbench_outputs
    rcbench_dshot
    rcbench_dshot_rp2350
    rcbench_ppm
    rcbench_ppm_rp2350
    rcbench_pdmini_rp2350
    rcbench_phase_tap_rp2350
    rcbench_kst
    rcbench_kst_rp2350
    rcbench_hitec
    rcbench_hitec_rp2350
    rcbench_escwire_rp2350
    rcbench_openyge_rp2350
    rcbench_rxuart
    rcbench_btline
    rcbench_sbus
    rcbench_i2c_txq
    rcbench_i2c_txq_rp2350
    rcbench_bench
    rcbench_safety
    rcbench_openyge
    rcbench_can
    rcbench_fwupdate
)
#
# Diagnostics go out over USB (Universal Serial Bus) CDC (communications
# device class), not over a UART (universal asynchronous
# receiver-transmitter).  The SDK's default is stdio on uart0; both lines are
# stated explicitly so no diagnostic output lands on a UART pin.
#
pico_enable_stdio_usb(rcbench-iomcu 1)
pico_enable_stdio_uart(rcbench-iomcu 0)
#
# A printf() to a USB host that has the port open and stops reading must not
# hold the main loop, which samples the heartbeat (150ms without an edge
# switches every output off).  The SDK waits up to 500,000us by default for
# room in the transmit buffer; here it waits up to 1,000us after the host last
# took bytes, and then drops the rest of the line.  With a host that is stuck,
# the call that fills the buffer waits up to 1,000us once; every later call
# finds no room and returns at once.  Only the boot lines and the store's
# lines use printf(); the 3s report checks the room first and waits for
# nothing.  iomcu_report.c asserts both figures below.
#
# The transmit buffer is 2,048 bytes in place of the SDK's 64 at full speed,
# 1,984 bytes more RAM.  The 3s report is at most 1,350 bytes with every
# field at its widest (REPORT_BYTES_MAX), 1,360 on the wire with the CR the
# USB console adds to each of its 10 lines, so it fits whole into a buffer
# the host emptied since the last report: a host that reads gets every line,
# one a pass.  A line needs 256 bytes of room.  The bench console build hands
# over up to the 400 bytes console_hw.c takes at a time.
target_compile_definitions(rcbench-iomcu PRIVATE
    PICO_STDIO_USB_STDOUT_TIMEOUT_US=1000
    CFG_TUD_CDC_TX_BUFSIZE=2048)

# The flash layout is written once, in partitions.json: the boot ROM's
# partition table, which the install UF2 (USB Flashing Format) below puts at
# 0x0.  Two equal slots A and B for the image, the output store's own data
# partition after them, and the last 8KiB of the 4MB part left unused: the
# RP2350-E10 workaround block of an A2 chip's UF2 can erase the last sector.
# The rsn9 image takes partitions-rsn9.json, the same layout in 2MB: slots
# of 1012KiB.
# The offsets reach the code as compile definitions, so out_store.c and the
# update pages cannot disagree with the table.
file(READ "${iomcu_pt_file}" iomcu_pt_json)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${iomcu_pt_file}")
set_property(TARGET rcbench-iomcu APPEND PROPERTY LINK_DEPENDS
             "${iomcu_pt_file}")
function(iomcu_pt_bytes index field out)
    string(JSON v GET "${iomcu_pt_json}" partitions ${index} ${field})
    string(REGEX REPLACE "[kK]$" "" kib "${v}")
    math(EXPR bytes "${kib} * 1024")
    set(${out} ${bytes} PARENT_SCOPE)
endfunction()
iomcu_pt_bytes(0 start iomcu_slot_a)
iomcu_pt_bytes(0 size  iomcu_slot_bytes)
iomcu_pt_bytes(1 start iomcu_slot_b)
iomcu_pt_bytes(1 size  iomcu_slot_b_bytes)
iomcu_pt_bytes(2 start iomcu_store)
iomcu_pt_bytes(2 size  iomcu_store_bytes)
if(NOT iomcu_slot_bytes EQUAL iomcu_slot_b_bytes)
    message(FATAL_ERROR "partitions.json: slots A and B differ in size")
endif()
target_compile_definitions(rcbench-iomcu PRIVATE
    IOMCU_SLOT_A_OFFSET=${iomcu_slot_a}u
    IOMCU_SLOT_B_OFFSET=${iomcu_slot_b}u
    IOMCU_SLOT_BYTES=${iomcu_slot_bytes}u
    IOMCU_STORE_OFFSET=${iomcu_store}u
    IOMCU_STORE_BYTES=${iomcu_store_bytes}u)

# The image's own version, in the IMAGE_DEF block the boot ROM reads:
# major = 1000 x rcbench major + rcbench minor, minor = rcbench patch, so
# 0.18.0 is 18.0.  Between two valid slots the ROM boots the higher version.
# A release candidate's rc (RCBENCH_VERSION_RC) is not in it: 0.24.0-rc1
# and 0.24.0 are both 24.0.  link_update_dev.c erases the other slot after
# every BUY, so two slots of the same version do not stand side by side.
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../shared/link/include/rcbench_version.h"
     iomcu_version_lines REGEX "^#define RCBENCH_VERSION_(MAJOR|MINOR|PATCH) ")
foreach(line IN LISTS iomcu_version_lines)
    string(REGEX MATCH "RCBENCH_VERSION_([A-Z]+) +([0-9]+)" _ "${line}")
    set(iomcu_v_${CMAKE_MATCH_1} ${CMAKE_MATCH_2})
endforeach()
math(EXPR iomcu_pico_major "${iomcu_v_MAJOR} * 1000 + ${iomcu_v_MINOR}")
pico_set_binary_version(rcbench-iomcu MAJOR ${iomcu_pico_major}
                        MINOR ${iomcu_v_PATCH})
# A SHA-256 hash of the image in its end block: the boot ROM checks it before
# it boots a slot, so a slot written in part is never started.  No image of
# this build carries the TBYB (try before you buy) flag; the panel sets it in
# the copy it sends over CAN (shared/link/link_update_image.c).
pico_hash_binary(rcbench-iomcu)

pico_add_extra_outputs(rcbench-iomcu)

# The image has to fit one slot of the module fitted, not the flash the
# board file names (sixteen megabytes): 2036KiB = 2084864 bytes, 1012KiB =
# 1036288 bytes on rsn9.
add_custom_command(TARGET rcbench-iomcu POST_BUILD
    COMMAND ${CMAKE_COMMAND}
            -DIMAGE=$<TARGET_FILE_DIR:rcbench-iomcu>/${iomcu_out}.bin
            -DLIMIT=${iomcu_slot_bytes}
            -P "${CMAKE_CURRENT_LIST_DIR}/cmake/image_fits.cmake"
    VERBATIM)

# The install UF2: the partition table at 0x0 and the image in slot A, for
# the one USB load that moves a bench to this layout (docs/FirstRun.md).
# rcbench-iomcu.uf2 alone goes to whichever slot is not running on a board
# that has the table already.
add_custom_command(TARGET rcbench-iomcu POST_BUILD
    COMMAND picotool partition create --quiet
            "${iomcu_pt_file}"
            "$<TARGET_FILE_DIR:rcbench-iomcu>/${iomcu_out}-pt.uf2"
    COMMAND picotool uf2 combine --quiet
            "$<TARGET_FILE_DIR:rcbench-iomcu>/${iomcu_out}-pt.uf2"
            "$<TARGET_FILE_DIR:rcbench-iomcu>/${iomcu_out}.uf2"
            "$<TARGET_FILE_DIR:rcbench-iomcu>/${iomcu_out}-install.uf2"
            --partition 0
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/${iomcu_out}-pt.uf2"
               "${CMAKE_CURRENT_BINARY_DIR}/${iomcu_out}-install.uf2"
    VERBATIM)

# The logic analyser image, rcbench-iomcu-la, on boards 1 and 2.
if(NOT IOMCU_BOARD STREQUAL "rsn" AND NOT IOMCU_BOARD STREQUAL "rsn9")
    include("${CMAKE_CURRENT_LIST_DIR}/cmake/la_image.cmake")
endif()
