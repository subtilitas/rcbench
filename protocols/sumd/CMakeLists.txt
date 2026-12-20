# SUMD: the Graupner HoTT receiver's channel stream, 2 to 32 channels in a
# frame with a CRC-16.  The module decodes and encodes frames.
# Pure C with no include outside this folder and the C standard headers.
# The module has no pin driver: the IOmcu's receiver line (protocols/rxuart)
# produces the bytes, and everything about what the bytes mean is tested on a
# host.
set(SRCS sumd.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_sumd STATIC ${SRCS})
    target_include_directories(rcbench_sumd PUBLIC include)
endif()
