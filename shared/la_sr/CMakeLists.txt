# The logic analyser's capture as a sigrok session file (.sr, srzip version
# 2), written through the ZIP pieces of shared/webaccess.  Compiled by the
# panel and by the host suite; the panel's compressor is miniz tdefl in the
# P4 ROM, the host suite's zlib.
set(SRCS la_sr.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           PRIV_REQUIRES webaccess)
else()
    add_library(rcbench_la_sr STATIC ${SRCS})
    target_include_directories(rcbench_la_sr PUBLIC include)
    target_link_libraries(rcbench_la_sr PRIVATE rcbench_webaccess)
endif()
