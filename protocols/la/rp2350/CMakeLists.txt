# The bench logic analyser's (LA) RP2350 driver: the PIO (programmable
# input/output) programs la_edge (edge mode) and la_raw4, la_raw8 (raw
# mode), their DMA (direct memory access) and the pads a capture takes
# (la_cap.c).  An INTERFACE library: the source compiles in the target that
# links it, with that target's options and definitions, and the programs are
# assembled into headers in the build tree, la_edge.pio.h and la_raw.pio.h.
add_library(rcbench_la_rp2350 INTERFACE)
target_sources(rcbench_la_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}/la_cap.c")
target_include_directories(rcbench_la_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
pico_generate_pio_header(rcbench_la_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/la_edge.pio")
pico_generate_pio_header(rcbench_la_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/la_raw.pio")
target_link_libraries(rcbench_la_rp2350 INTERFACE
    rcbench_la hardware_pio hardware_gpio hardware_dma hardware_timer)
