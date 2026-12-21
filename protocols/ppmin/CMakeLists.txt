# PPM sum input: the decoder for a pulse-position signal that carries 4 to 16
# channels on one wire, fed one edge at a time.
# Pure C with no include outside this folder and the C standard headers.
# The module has no pin driver: the IOmcu's receiver line (protocols/rxuart)
# times the edges, and everything about what the edges mean is tested on
# a host.
set(SRCS ppmin.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_ppmin STATIC ${SRCS})
    target_include_directories(rcbench_ppmin PUBLIC include)
endif()
