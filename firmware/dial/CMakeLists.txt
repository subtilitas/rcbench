# The M5Stack Dial v1.1's firmware: the wireless knob for the panel.  An
# ESP32-S3FN8 (8MB flash, no PSRAM) with a GC9A01 round display, an FT3267
# touch controller, a rotary encoder, a button and a buzzer, serving the
# dialknob BLE service (protocols/dialknob) as a NimBLE peripheral.
cmake_minimum_required(VERSION 3.16)

# The bench's rasteriser and palette, the Dial's faces, the interface's words, the
# knob protocol, and the firmware update over Bluetooth LE (protocols/bleota
# and its device end, firmware/devota) are components from here; each one's CMakeLists registers
# an IDF component under ESP_PLATFORM.  The node core the sensor nodes share
# (firmware/nodecore, shared/ncore) holds the board headers, the display
# and the touch glue for the decoders of shared/touch.
set(EXTRA_COMPONENT_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/gfx"
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/theme"
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/dial"
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/text"
    "${CMAKE_CURRENT_LIST_DIR}/../../protocols/dialknob"
    "${CMAKE_CURRENT_LIST_DIR}/../../protocols/bleota"
    "${CMAKE_CURRENT_LIST_DIR}/../devota"
    "${CMAKE_CURRENT_LIST_DIR}/../nodecore"
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/ncore"
    "${CMAKE_CURRENT_LIST_DIR}/../../shared/touch")

# The application's version is the bench's: MAJOR.MINOR.PATCH[-rcN] from
# the one header every build reads, as esp_app_desc_t carries it.  INFO
# carries MAJOR.MINOR.PATCH alone, one byte each.
file(READ "${CMAKE_CURRENT_LIST_DIR}/../../shared/link/include/rcbench_version.h"
     _rcbench_version_h)
foreach(part MAJOR MINOR PATCH RC)
    string(REGEX MATCH "#define RCBENCH_VERSION_${part} ([0-9]+)" _m
           "${_rcbench_version_h}")
    if(NOT _m)
        message(FATAL_ERROR "rcbench_version.h: no RCBENCH_VERSION_${part}")
    endif()
    set(RCBENCH_DIAL_${part} "${CMAKE_MATCH_1}")
endforeach()
set(PROJECT_VER "${RCBENCH_DIAL_MAJOR}.${RCBENCH_DIAL_MINOR}.${RCBENCH_DIAL_PATCH}")
# A release candidate's -rcN, RCBENCH_VERSION_RC 1 to 255; 0 is the final
# release and adds nothing.
if(NOT RCBENCH_DIAL_RC EQUAL 0)
    string(APPEND PROJECT_VER "-rc${RCBENCH_DIAL_RC}")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${CMAKE_CURRENT_LIST_DIR}/../../shared/link/include/rcbench_version.h")

# The console's test hooks (main/dial_console.c, docs/Dial.md): inject a
# turn, a press, a hold, a tap, a battery reading and a dropped link, and
# raise PORT.B G1 (GPIO1) for 1ms per injected detent.  A debug tool, off
# in the released image.
#   idf.py -D RCBENCH_DIAL_HOOKS=ON build
option(RCBENCH_DIAL_HOOKS "The console injects input (test build)" OFF)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(rcbench-dial)
