# Coordinate mapping, the press/move/release state machine, and the merge of
# the glass's contacts with a touch injector's.  The GT911 driver that feeds
# this is hardware and lives under firmware/panel.  The register decoders of
# the nodes' touch controllers, FT5x06 (ft5x06.c) and CST816 (cst816.c),
# read by the node core's I2C glue (firmware/nodecore/touch).  touch_hold.c
# keeps a finger over their failed reads.
set(SRCS touch_map.c touch_merge.c touch_hold.c ft5x06.c cst816.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_touch STATIC ${SRCS})
    target_include_directories(rcbench_touch PUBLIC include)
endif()
