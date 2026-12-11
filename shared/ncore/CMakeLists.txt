# The node core's pure C half: the decisions of the sensor nodes and the
# knob that need no hardware, so the host suite tests them, and the
# firmware (firmware/nodecore, firmware/node, firmware/dial) runs the same
# code.  One list file per subsystem adds its sources to NCORE_SRCS:
#   power.cmake  the battery, latch, sleep and cutoff policy
#   store.cmake  the settings records and their rules
#   role.cmake   the role table
#   led.cmake    the status LED
# The component is "ncore": ESP-IDF names a component after its folder,
# and firmware/nodecore is the other half.
set(NCORE_SRCS)
foreach(part power store role led)
    include("${CMAKE_CURRENT_LIST_DIR}/${part}.cmake")
endforeach()

if(ESP_PLATFORM)
    if(NCORE_SRCS)
        # dial: the latch board's PWR key runs the Dial's gestures
        # (dial_button.h).
        idf_component_register(SRCS ${NCORE_SRCS} INCLUDE_DIRS include
                               REQUIRES dial)
    else()
        idf_component_register(INCLUDE_DIRS include)
    endif()
elseif(NCORE_SRCS)
    # The host suite's library; test/host adds the folder once a subsystem
    # brings a source.
    add_library(rcbench_ncore STATIC ${NCORE_SRCS})
    target_include_directories(rcbench_ncore PUBLIC include)
    target_link_libraries(rcbench_ncore PUBLIC rcbench_dial)
endif()
