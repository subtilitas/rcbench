# A plane's set-up: its type and counts, the servo positions that follow
# from them with servo, port, goals and result (plane.c), the file
# Planes/<plane>/plane.csv as text (plane_file.c), and the requests on the
# card behind a table of functions (plane_store.c
# plane_store_move.c plane_sum.c).  No card access, no
# screen, no heap.  Ids and run names are shared/logfile's rules, folder
# names and the CRC-32 shared/files', the ranges of the goals shared/servo's
# and a node's address protocols/bleuart's.
set(SRCS plane.c plane_batch.c plane_batch_carry.c
         plane_batch_file.c plane_file.c plane_store.c plane_store_move.c plane_sum.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           REQUIRES logfile files servo
                           PRIV_REQUIRES bleuart base)
else()
    add_library(rcbench_plane STATIC ${SRCS})
    target_include_directories(rcbench_plane PUBLIC include)
    target_link_libraries(rcbench_plane PUBLIC rcbench_logfile rcbench_files
                          rcbench_servo PRIVATE rcbench_bleuart rcbench_base)
endif()
