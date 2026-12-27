# The logic analyser's capture as a sigrok session file (.sr, srzip version
# 2), written through the ZIP pieces of shared/webaccess; a capture as
# LA_DATA serves it (la_sr_cap.c), its fetch for the card (la_get.c, over
# shared/outputs' la_xfer.c) and its place on the card (la_save.c).
# Compiled by the panel and by the host suite; the panel's compressor is
# miniz tdefl in the P4 ROM, the host suite's zlib.
set(SRCS la_sr.c la_sr_cap.c la_save.c la_get.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           REQUIRES files link logfile outputs
                           PRIV_REQUIRES webaccess base)
else()
    add_library(rcbench_la_sr STATIC ${SRCS})
    target_include_directories(rcbench_la_sr PUBLIC include)
    target_link_libraries(rcbench_la_sr PUBLIC rcbench_files rcbench_link
                          rcbench_logfile rcbench_outputs
                          PRIVATE rcbench_webaccess rcbench_base)
endif()
