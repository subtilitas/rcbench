# The bench logic analyser (LA): the configuration check against a board's
# pin table, the capture formats, the trigger over an edge stream and the
# UART decoder it uses, the capture session and its console words.  Pure C
# with no include outside this folder and the C standard headers; rp2350/
# holds the PIO (programmable input/output) programs of edge and raw mode
# and the driver that loads them.
set(SRCS la_cfg.c la_board.c la_uart.c la_trig.c la_run.c la_con.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_la STATIC ${SRCS})
    target_include_directories(rcbench_la PUBLIC include)
    # The PIO programs, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
