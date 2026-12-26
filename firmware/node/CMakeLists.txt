# The sensor nodes' firmware: one ESP-IDF (Espressif Internet-of-Things
# Development Framework) project, six images on four boards.  The board
# (Kconfig choice RCNODE_BOARD, main/Kconfig.projbuild; its pins and facts
# are firmware/nodecore/include/nc_board_*.h) and the image (its update
# kind and default role, choice RCNODE_ROLE) are chosen at build time by
# the sdkconfig files named in SDKCONFIG_DEFAULTS.  An image offers one or
# more roles and starts in the stored one, else in its default
# (main/common/node_roles.c, main/common/node_role.c, shared/ncore/ncore_role.c):
#   board             image (update kind)            default  roles offered
#   ESP32-C6-Zero     pwr (2)                        power    power, balance
#   ESP32-C6-Zero     bal (3)                        balance  power, balance
#   ES3C28P (S3)      display (4)                    power    power
#   ES3C28P (S3)      servo node (0, USB only)       servo    servo
#   Waveshare 1.85    ws185 (6)                      power    power, angle
#   Waveshare 1.69    ws169 (8)                      angle    angle, power
# Builds, from this folder (IDF_TARGET esp32c6 where none is given):
#   idf.py build                                   the power node image
#   idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.balance" build
#                                                  the balance node image
#   idf.py -D IDF_TARGET=esp32s3 \
#     -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.s3_es3c28p" build
#                                                  the display node
#   idf.py -D IDF_TARGET=esp32s3 -D SDKCONFIG_DEFAULTS=\
#     "sdkconfig.defaults;sdkconfig.s3_es3c28p;sdkconfig.servo" build
#                                                  the servo node
#   idf.py -D IDF_TARGET=esp32s3 \
#     -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws185" build
#                                                  the 1.85 node
#   idf.py -D IDF_TARGET=esp32s3 \
#     -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.ws169" build
#                                                  the 1.69 node
cmake_minimum_required(VERSION 3.16)

# The packets (protocols/rcnode), the balance measurement (shared/vibe),
# the INA228 driver of shared/sense (components/ina228 compiles its two
# files), and the firmware update over Bluetooth LE (protocols/bleota and
# its device end, firmware/devota), the rasteriser the display node
# draws with (shared/gfx), the LED strip light's colour ramp and current
# cap (shared/ledstrip), and the servo node's link to its Core2350B with
# the heartbeat's generator (shared/link with shared/base, shared/safety,
# shared/mstime), and
# the node core the Dial shares (firmware/nodecore: boards, display, touch
# glue, cell and latch, store, console, BLE; shared/ncore: its pure C
# rules) with the touch decoders it reads (shared/touch), and the round
# faces of the Dial
# (shared/dial, with the palette of shared/theme, the words of shared/text
# and protocols/dialknob's model) the 1.85 node draws its boot face with.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../protocols/rcnode"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/base"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/link"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/safety"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/mstime"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/gfx"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/theme"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/vibe"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/ledstrip"
                         "${CMAKE_CURRENT_LIST_DIR}/../../protocols/bleota"
                         "${CMAKE_CURRENT_LIST_DIR}/../devota"
                         "${CMAKE_CURRENT_LIST_DIR}/../nodecore"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/ncore"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/touch"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/dial"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/text"
                         "${CMAKE_CURRENT_LIST_DIR}/../../protocols/dialknob")

# The application's version, as the panel's: MAJOR.MINOR.PATCH[-rcN] from
# the one header every build reads.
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

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(rcbench-node)
