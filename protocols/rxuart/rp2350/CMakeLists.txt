# The RP2350 pin driver of the receiver line: one PIO (programmable
# input/output) state machine that receives bytes and two chained DMA (direct
# memory access) channels that write each word and its time into two rings.
# An INTERFACE library: the source compiles in the target that links it, with
# that target's options and definitions, and the PIO program is assembled
# into a header in the build tree.
add_library(rcbench_rxuart_rp2350 INTERFACE)
target_sources(rcbench_rxuart_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}/rxu_line.c")
target_include_directories(rcbench_rxuart_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
pico_generate_pio_header(rcbench_rxuart_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/rxu_line.pio")
target_link_libraries(rcbench_rxuart_rp2350 INTERFACE
    rcbench_rxuart hardware_pio hardware_gpio hardware_dma hardware_clocks
    hardware_timer)
