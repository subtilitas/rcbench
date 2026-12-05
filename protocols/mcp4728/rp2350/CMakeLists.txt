# The RP2350 bus driver of the MCP4728: an I2C controller on one PIO
# (programmable input/output) state machine, mcp4728_i2c.pio.  An
# INTERFACE library: the source compiles in the target that links it,
# with that target's options and definitions.
add_library(rcbench_mcp4728_rp2350 INTERFACE)
target_sources(rcbench_mcp4728_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}/mcp4728_i2c_rp2350.c")
target_include_directories(rcbench_mcp4728_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
pico_generate_pio_header(rcbench_mcp4728_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/mcp4728_i2c.pio")
target_link_libraries(rcbench_mcp4728_rp2350 INTERFACE
    rcbench_mcp4728 hardware_pio hardware_gpio hardware_clocks hardware_timer)
