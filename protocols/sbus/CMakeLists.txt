# S.BUS: 16 channels in 25 bytes, with no checksum and a header byte that is
# also an ordinary channel value.  The module decodes and encodes frames.
# Pure C with no include outside this folder and the C standard headers.
# The pin driver for S.BUS out is in rp2350/: a PIO (programmable
# input/output) transmitter fed by a DMA (direct memory access) channel.
# A receiver is not written; everything about what the bytes mean, and the
# bits of each character, is tested on a host.
set(SRCS sbus.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_sbus STATIC ${SRCS})
    target_include_directories(rcbench_sbus PUBLIC include)
    # The pin driver, in a pico-sdk build only.
    if(COMMAND pico_generate_pio_header)
        add_subdirectory(rp2350)
    endif()
endif()
