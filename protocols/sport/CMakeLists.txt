# S.Port (FrSky Smart Port): the poll a master sends to one sensor and the
# answer of that sensor, one value a frame with a check byte.  The module
# builds the poll, takes the answer's bytes and names current and voltage in
# 10mA and 10mV.  Pure C with no include outside this folder and the C
# standard headers.  It has no pin driver: protocols/btline carries the bytes.
set(SRCS sport.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_sport STATIC ${SRCS})
    target_include_directories(rcbench_sport PUBLIC include)
endif()
