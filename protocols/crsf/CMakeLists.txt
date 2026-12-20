# CRSF (Crossfire protocol): frames with a sync byte, a length, a type, a
# payload and a CRC-8.  The module decodes and encodes frames, unpacks the
# RC channels frame (type 0x16) and the link statistics frame (type 0x14).
# Pure C with no include outside this folder and the C standard headers.
# The module has no pin driver: the IOmcu's receiver line (protocols/rxuart)
# produces the bytes, and everything about what the bytes mean is tested on a
# host.
set(SRCS crsf.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_crsf STATIC ${SRCS})
    target_include_directories(rcbench_crsf PUBLIC include)
endif()
