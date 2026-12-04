# The TPS55285 buck-boost converter's I2C (Inter-Integrated Circuit)
# registers: field codec, reset values, write masks and scaling, and a
# model of the registers as a TPS55285 answers on the bus, and the adapter
# that feeds the model from an I2C target block's events, without
# hardware.  The sources include the C standard headers and their own
# header, nothing else, so the folder builds in any project.  rp2350/ holds
# the pin driver on the RP2350's two I2C blocks.
set(SRCS tps55285_codec.c tps55285_target.c tps55285_i2c.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_tps55285 STATIC ${SRCS})
    target_include_directories(rcbench_tps55285 PUBLIC include)
    # The pin driver, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
