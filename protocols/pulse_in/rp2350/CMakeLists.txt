# The RP2350 pin driver for the pulse input: the edge capture and its ring.
# An INTERFACE library: the source compiles in the target that links it,
# with that target's options and definitions, and the PIO (programmable
# input/output) program is assembled into a header in the build tree.
add_library(rcbench_pulse_in_rp2350 INTERFACE)
target_sources(rcbench_pulse_in_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}/pulse_cap.c")
target_include_directories(rcbench_pulse_in_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
pico_generate_pio_header(rcbench_pulse_in_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/pulse_cap.pio")
target_link_libraries(rcbench_pulse_in_rp2350 INTERFACE
    rcbench_pulse_in pico_stdlib hardware_pio hardware_gpio hardware_dma hardware_clocks)
