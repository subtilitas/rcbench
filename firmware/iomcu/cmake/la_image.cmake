# The logic analyser image, rcbench-iomcu-la: the link, the IOmcu's
# firmware update and the bench logic analyser (LA), on boards 1 and 2.  No
# output, no programming port, no supply, no sensor bus, no phase tap
# (src/la_main.c).  Included by ../CMakeLists.txt after rcbench-iomcu is
# complete: the image takes that target's compile definitions (board, link,
# stack, console, flash layout) and libraries, so the two cannot disagree
# on the board or the slots.  The linker drops every function nothing here
# calls.
#
# The capture buffer is the RAM the image leaves: LA_BUF_MODULE in
# protocols/la/include/la_cfg.h, with the heap's 2KiB left over.  The
# file names follow the board's: rcbench-iomcu-la.* on the module,
# rcbench-iomcu-rbmod-la.* on the carrier.
#
# SPDX-License-Identifier: MIT

set(iomcu_la_out ${iomcu_out}-la)

add_executable(rcbench-iomcu-la
    src/la_main.c
    src/la_hw.c
    # LA_CTL and LA_DATA over the session of la_hw.c.
    src/iomcu_la.c
    src/iomcu_can.c
    src/iomcu_uart.c
    src/xl2515.c
    src/out_store.c
    src/update_hw.c
)
target_include_directories(rcbench-iomcu-la PRIVATE include ${IOMCU_SRC_DIRS})
set_target_properties(rcbench-iomcu-la PROPERTIES OUTPUT_NAME ${iomcu_la_out})

get_target_property(iomcu_la_defs rcbench-iomcu COMPILE_DEFINITIONS)
# The SDK's own definitions of the target (its name, the crt0 version, the
# sealing), which it adds to this target as well.
list(FILTER iomcu_la_defs EXCLUDE REGEX "^PICO_(CRT0|PICOTOOL|TARGET)_")
get_target_property(iomcu_la_libs rcbench-iomcu LINK_LIBRARIES)
target_compile_definitions(rcbench-iomcu-la PRIVATE ${iomcu_la_defs}
                                                    IOMCU_LA_IMAGE=1)
target_link_libraries(rcbench-iomcu-la ${iomcu_la_libs}
                      rcbench_la rcbench_la_rp2350)
if(IOMCU_CONSOLE)
    target_sources(rcbench-iomcu-la PRIVATE src/console_hw.c)
endif()
target_compile_options(rcbench-iomcu-la PRIVATE -Wall -Wextra -Werror -Wshadow)

pico_set_binary_type(rcbench-iomcu-la copy_to_ram)
pico_enable_stdio_usb(rcbench-iomcu-la 1)
pico_enable_stdio_uart(rcbench-iomcu-la 0)
set_property(TARGET rcbench-iomcu-la APPEND PROPERTY LINK_DEPENDS
             "${CMAKE_CURRENT_LIST_DIR}/../partitions.json")

# The LA's edge and raw programs as pioasm assembles them must be the ones
# the host suite runs (test/host/test_la_pio.c, fixtures/la_edge_words.txt,
# la_raw4_words.txt and la_raw8_words.txt).
foreach(prog la_edge la_raw4 la_raw8)
    if(prog STREQUAL "la_edge")
        set(la_hdr la_edge.pio.h)
    else()
        set(la_hdr la_raw.pio.h)
    endif()
    add_custom_command(TARGET rcbench-iomcu-la PRE_LINK
        COMMAND ${CMAKE_COMMAND}
                -DHEADER=${CMAKE_CURRENT_BINARY_DIR}/la/rp2350/${la_hdr}
                -DWORDS=${CMAKE_CURRENT_LIST_DIR}/../../../test/host/fixtures/${prog}_words.txt
                -DNAME=${prog}
                -DTEST=test_la_pio
                -P "${CMAKE_CURRENT_LIST_DIR}/pio_words.cmake"
        VERBATIM)
endforeach()

# The same version as the normal image: the boot ROM boots the higher of
# two slots, and the panel moves between the two images by their slots, not
# by their versions (link_update_dev.c erases the other slot after a BUY).
pico_set_binary_version(rcbench-iomcu-la MAJOR ${iomcu_pico_major}
                        MINOR ${iomcu_v_PATCH})
pico_hash_binary(rcbench-iomcu-la)
pico_add_extra_outputs(rcbench-iomcu-la)

add_custom_command(TARGET rcbench-iomcu-la POST_BUILD
    COMMAND ${CMAKE_COMMAND}
            -DIMAGE=$<TARGET_FILE_DIR:rcbench-iomcu-la>/${iomcu_la_out}.bin
            -DLIMIT=${iomcu_slot_bytes}
            -P "${CMAKE_CURRENT_LIST_DIR}/image_fits.cmake"
    VERBATIM)
