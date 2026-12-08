# The bench logic analyser's (LA) PIO (programmable input/output) programs:
# la_edge (edge mode) and la_raw4, la_raw8 (raw mode).  An INTERFACE library
# with no source: it assembles the programs into a header in the build tree,
# la_edge.pio.h and la_raw.pio.h.  The driver that loads them is not built.
add_library(rcbench_la_rp2350 INTERFACE)
target_include_directories(rcbench_la_rp2350 INTERFACE
    "${CMAKE_CURRENT_LIST_DIR}")
pico_generate_pio_header(rcbench_la_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/la_edge.pio")
pico_generate_pio_header(rcbench_la_rp2350
    "${CMAKE_CURRENT_LIST_DIR}/la_raw.pio")
target_link_libraries(rcbench_la_rp2350 INTERFACE rcbench_la hardware_pio)
