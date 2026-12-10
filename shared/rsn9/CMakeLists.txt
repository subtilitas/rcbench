# The rsn9 board's servo rail controller: the TPS55285 converter, the
# HUSB238 PD (USB Power Delivery) sink and the three INA3221 current
# monitors on their I2C (Inter-Integrated Circuit) buses, and the state
# machine of the rsn9 integration notes 10.1 (F1, F6 to F9, F11, F13),
# board 4's POWER registers from the machine's report (rsn9_power.c), and
# a programming session's supply through the machine (rsn9_prog.c, over
# shared/outputs' prog_rail and POWER page), and the status line a program
# reads over USB (rsn9_kv.c).
# Pure C behind rsn9_hw_t (include/rsn9_rail.h): the IOmcu's rsn9 image
# provides the pins and buses, the host suite a model of the board.
set(SRCS rsn9_glue.c rsn9_kv.c rsn9_parts.c rsn9_power.c rsn9_prog.c
         rsn9_rail.c)

if(ESP_PLATFORM)
    # The panel scans shared/ for components and compiles none of this:
    # the header alone, no sources, no requirement on protocols/tps55285.
    idf_component_register(INCLUDE_DIRS include)
else()
    add_library(rcbench_rsn9 STATIC ${SRCS})
    target_include_directories(rcbench_rsn9 PUBLIC include)
    target_link_libraries(rcbench_rsn9 PUBLIC rcbench_tps55285 rcbench_outputs
                          PRIVATE rcbench_mstime rcbench_link)
endif()
