# The small helpers several modules need and none owns: SHA-256
# (base_sha256.c), the CRC-32 (cyclic redundancy check) of ZIP at two speeds,
# with a table of 1KiB (base_crc32_fast.c) and without
# (base_crc32_small.c), little- and big-endian reads and writes
# (include/base_bytes.h, header only), and the output an order was pressed for
# (order_target.c).  One file per function, so an image
# that calls one takes nothing of the others from the library.
#
# The modules under protocols/ do not use it: a protocol module stands alone
# and keeps its own copies.
set(SRCS base_sha256.c base_crc32_fast.c base_crc32_small.c
         order_target.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_base STATIC ${SRCS})
    target_include_directories(rcbench_base PUBLIC include)
endif()
