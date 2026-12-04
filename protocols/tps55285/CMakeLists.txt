# The TPS55285 buck-boost converter's I2C (Inter-Integrated Circuit)
# registers: field codec, reset values, write masks and scaling, and a
# model of the registers as a TPS55285 answers on the bus, without
# hardware.  The sources include the C standard headers and their own
# header, nothing else, so the folder builds in any project.  No pin driver.
set(SRCS tps55285_codec.c tps55285_target.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_tps55285 STATIC ${SRCS})
    target_include_directories(rcbench_tps55285 PUBLIC include)
endif()
