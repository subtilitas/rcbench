# The panel firmware: screen, touch, card, settings and the host end of the
# link.  Nothing with a deadline runs here.
cmake_minimum_required(VERSION 3.16)

# shared/ modules are ordinary ESP-IDF (Espressif Internet-of-Things
# Development Framework) components from here.  Each one's CMakeLists calls
# idf_component_register() under ESP_PLATFORM and add_library() otherwise, so
# the same directory serves this build, the IOmcu's and the host
# suite's with one source list.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../shared")
# The protocol modules are named one by one.  Only a module's core is compiled
# here; its rp2350/ folder belongs to a pico-sdk build.  The outputs
# component requires openyge for the YGE_PROG page's rules (yge_port.c),
# rxuart for the RX_CTL page's (rx_port.c) and la for the logic analyser's
# request (la_page.c, la_xfer.c).
foreach(module bleota bleuart btline crsf dialknob rcnode dshot escwire hitec kst la exbus openyge passthru pdmini phase_tap ppm ppmin prnengine rxuart sbus sport sumd supvan witmotion)
    list(APPEND EXTRA_COMPONENT_DIRS
         "${CMAKE_CURRENT_LIST_DIR}/../../protocols/${module}")
endforeach()
# Vendored libraries, unchanged: qrcodegen draws the servo label's QR code
# (shared/label/label_layout.c).
list(APPEND EXTRA_COMPONENT_DIRS
     "${CMAKE_CURRENT_LIST_DIR}/../../third_party/qrcodegen")

# The application's version, as esp_app_desc_t carries it and an update
# compares it: MAJOR.MINOR.PATCH, or MAJOR.MINOR.PATCH-rcN, from the one
# header every build reads.
file(READ "${CMAKE_CURRENT_LIST_DIR}/../../shared/link/include/rcbench_version.h"
     _rcbench_version_h)
foreach(part MAJOR MINOR PATCH RC)
    string(REGEX MATCH "#define RCBENCH_VERSION_${part} ([0-9]+)" _m
           "${_rcbench_version_h}")
    if(NOT _m)
        message(FATAL_ERROR "rcbench_version.h: no RCBENCH_VERSION_${part}")
    endif()
    set(_rcbench_${part} "${CMAKE_MATCH_1}")
endforeach()
set(PROJECT_VER "${_rcbench_MAJOR}.${_rcbench_MINOR}.${_rcbench_PATCH}")
# A release candidate's -rcN, RCBENCH_VERSION_RC 1 to 255; 0 is the final
# release and adds nothing.
if(NOT _rcbench_RC EQUAL 0)
    string(APPEND PROJECT_VER "-rc${_rcbench_RC}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${CMAKE_CURRENT_LIST_DIR}/../../shared/link/include/rcbench_version.h")

# The touch injector's end of the panel (testbench/touch-injector): the read
# of an I2C device at 0x14 beside the GT911, and INJECT on the band.  Default
# ON; the one place the default lives, read by components gt911 and ui.
#   idf.py -D RCBENCH_TOUCH_INJECTOR=OFF build
# builds a panel that never addresses 0x14 and holds none of that code.
option(RCBENCH_TOUCH_INJECTOR "Read a touch injector at I2C 0x14" ON)

# The console's frame, stack and heap lines (main/panel_perf.h): the PSRAM
# probe at start-up, and at most one line a frame, a rate line and a window
# line every 300 frames.  Default ON.
#   idf.py -D RCBENCH_PERF_LOG=OFF build
# builds a panel that prints none of them and holds none of their code.
option(RCBENCH_PERF_LOG "Log the frame times, stacks and heap on the console" ON)

# The IOmcu's bench console on this panel's serial port, over the CONSOLE
# page (main/panel_console.h, docs/BenchConsole.md).  A debug tool, off in
# every released image; tools/check_panel_console.py reads an image for it.
# RCBENCH_IOMCU_BIN names the IOmcu image built with IOMCU_CONSOLE=ON, so
# UPDATES offers it over CAN.
#   idf.py -D RCBENCH_PANEL_CONSOLE=ON -D RCBENCH_IOMCU_BIN=<console image> build
option(RCBENCH_PANEL_CONSOLE "The IOmcu's bench console over the link" OFF)
if(RCBENCH_PANEL_CONSOLE AND NOT RCBENCH_IOMCU_BIN)
    message(WARNING "RCBENCH_PANEL_CONSOLE without RCBENCH_IOMCU_BIN: this panel "
                    "offers an IOmcu no console image")
endif()

# The DSI (Display Serial Interface) host's colour bars for 3s at start-up,
# for a first look at a board (components/display).
#   idf.py -D RCBENCH_DISPLAY_BARS=ON build
option(RCBENCH_DISPLAY_BARS "Show the DSI host's colour bars at start-up" OFF)

# A test build for the trial start's rollback (main/panel_trial.c): a
# trial start aborts at the moment it would be kept, and the bootloader
# starts the build before it.  A start that is no trial, such as a flash
# over USB, runs as any other.  Never in a release: the release workflow
# fails on a build cache that has it ON.
#   idf.py -D RCBENCH_TRIAL_CRASH=ON build
option(RCBENCH_TRIAL_CRASH "Abort a trial start where it would be kept" OFF)

# ESP-IDF's fatfs component with exFAT on, in place of its own; the reason
# and the mechanism are in the file.
include("${CMAKE_CURRENT_LIST_DIR}/fatfs_exfat.cmake")

# ESP-IDF's esp_driver_ppa with the DIG-734 workaround always on, for Screen
# rotation 180; the reason and the mechanism are in the file.
include("${CMAKE_CURRENT_LIST_DIR}/ppa_dig734.cmake")

# ESP-IDF's freertos with core 1's wait for the scheduler read about every
# 10us, against a start-up stall; the reason and the mechanism are in the
# file.
include("${CMAKE_CURRENT_LIST_DIR}/core1_wait.cmake")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(rcbench-panel)
