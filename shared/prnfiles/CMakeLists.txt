# The printer files of a release: the signed bundle rcbench-printers-vX.Y.Z.txt
# read strictly, each file through protocols/prnengine's reader, and the card
# files it writes through the caller's I/O.  Compiled by the panel and by the
# host suite; the panel's download and card calls are
# firmware/panel/main/panel_prnfetch.c.
set(SRCS prn_bundle.c prn_bundle_apply.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           REQUIRES base fwupdate prnengine)
else()
    add_library(rcbench_prnfiles STATIC ${SRCS})
    target_include_directories(rcbench_prnfiles PUBLIC include)
    target_link_libraries(rcbench_prnfiles PUBLIC rcbench_base rcbench_fwupdate
                          rcbench_prnengine)
endif()
