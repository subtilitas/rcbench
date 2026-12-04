# The RP2350 driver of the TPS55285 target: the chip's two I2C blocks in
# target mode on one bus, each at its own address, behind the event
# adapter (tps55285_i2c.c).  No PIO (programmable input/output) program.
# An INTERFACE library: the source compiles in the target that links it,
# with that target's options and definitions.
add_library(rcbench_tps55285_rp2350 INTERFACE)
target_sources(rcbench_tps55285_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}/tps55285_i2c_rp2350.c")
target_include_directories(rcbench_tps55285_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
target_link_libraries(rcbench_tps55285_rp2350 INTERFACE
    rcbench_tps55285 hardware_i2c hardware_gpio hardware_irq)
