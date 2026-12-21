# The receiver line without hardware: the line formats and their dividers,
# the reader of the DMA (direct memory access) ring, the grouping of received
# bytes into bursts and records, and the queue of blocks that carries them to
# a host.  The sources include the C standard headers and each other, nothing
# else, so the folder builds in any project.  rp2350/ holds the pin driver.
set(SRCS rxu_cfg.c rxu_ring.c rxu_edge.c rxu_burst.c rxu_block.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_rxuart STATIC ${SRCS})
    target_include_directories(rcbench_rxuart PUBLIC include)
    # The pin driver, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
