# The RP2350 pin driver for the telemetry line: one PIO (programmable
# input/output) state machine and two DMA (direct memory access) channels.
# An INTERFACE library: the source compiles in the target that links it,
# with that target's options and definitions, and the PIO program is
# assembled into a header in the build tree.
add_library(rcbench_btline_rp2350 INTERFACE)
target_sources(rcbench_btline_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}/btl_line.c")
target_include_directories(rcbench_btline_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
pico_generate_pio_header(rcbench_btline_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/btline.pio")
target_link_libraries(rcbench_btline_rp2350 INTERFACE
    rcbench_btline hardware_pio hardware_gpio hardware_dma hardware_clocks)
