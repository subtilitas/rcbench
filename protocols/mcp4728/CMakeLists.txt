# The Microchip MCP4728 4-channel 12-bit DAC on I2C (Inter-Integrated
# Circuit): command bytes, read-back parsing, code conversion and the
# record format of the PIO bus driver, without hardware.  The source
# includes the C standard headers and its own header, nothing else, so the
# folder builds in any project.  rp2350/ holds the bus driver: an I2C
# controller on one PIO state machine.
set(SRCS mcp4728.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_mcp4728 STATIC ${SRCS})
    target_include_directories(rcbench_mcp4728 PUBLIC include)
    # The bus driver, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
