# EX Bus (JETI model): the receiver's packets of channel values, telemetry
# requests and JETIBOX requests, each with a CRC-16.  The module decodes and
# encodes the master's packets and unpacks the channel block (data id 0x31).
# Pure C with no include outside this folder and the C standard headers.
# The module has no pin driver and never answers: the IOmcu's receiver line
# (protocols/rxuart) produces the bytes, and everything about what the bytes
# mean is tested on a host.
set(SRCS exbus.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_exbus STATIC ${SRCS})
    target_include_directories(rcbench_exbus PUBLIC include)
endif()
