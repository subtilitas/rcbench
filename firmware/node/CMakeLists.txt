# The sensor nodes' firmware: one ESP-IDF (Espressif Internet-of-Things
# Development Framework) project for the ESP32-C6 on a Waveshare
# ESP32-C6-Zero, the power node and the remote servo node on the
# ES3C28P 2.8" ESP32-S3 display board, and the touch nodes on the Waveshare
# ESP32-S3-Touch-LCD-1.85 and on the Waveshare ESP32-C6-Touch-LCD-1.47 in
# their angle or power role.  The image (its update kind and
# default role) and the board are chosen at build time,
# main/Kconfig.projbuild; the C6-Zero's two images carry the power and the
# balance role and start in the stored one (main/node_role.c):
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
#   idf.py -D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.c6147" build
#                                                  the C6-1.47 node
cmake_minimum_required(VERSION 3.16)

# The packets (protocols/rcnode), the balance measurement (shared/vibe),
# the INA228 driver of shared/sense (components/ina228 compiles its two
# files), and the firmware update over Bluetooth LE (protocols/bleota and
# its device end, firmware/devota), the rasteriser the display node
# draws with (shared/gfx), the LED strip light's colour ramp and current
# cap (shared/ledstrip), and the servo node's link to its Core2350B with
# the heartbeat's generator (shared/link, shared/safety, shared/mstime), and
# the node core the Dial shares (firmware/nodecore, shared/ncore) with the
# touch decoders it reads (shared/touch), and the round faces of the Dial
# (shared/dial, with the words of shared/text and protocols/dialknob's
# model) the 1.85 node draws its boot face with.
set(EXTRA_COMPONENT_DIRS "${CMAKE_CURRENT_LIST_DIR}/../../protocols/rcnode"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/link"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/safety"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/mstime"
                         "${CMAKE_CURRENT_LIST_DIR}/../../shared/gfx"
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
