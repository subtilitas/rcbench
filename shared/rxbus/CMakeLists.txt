# The receiver buses behind one interface: bytes in, frames out (rxbus.h).
# Each bus is a decoder of protocols/ (S.BUS, SUMD, CRSF, EX Bus, PPM) with its character time and
# silence timeout; rxbus_set.h holds them and picks one by its id.  Pure C with
# no pin: the panel feeds the decoders the bytes RX_DATA carries, and the
# IOmcu feeds them the bytes of its receiver line (shared/outputs/rx_frames.c).
set(SRCS rxbus.c rxbus_sbus.c rxbus_sumd.c rxbus_crsf.c rxbus_exbus.c rxbus_ppm.c rxbus_set.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include REQUIRES sbus sumd crsf exbus ppmin
                           PRIV_REQUIRES base)
else()
    add_library(rcbench_rxbus STATIC ${SRCS})
    target_include_directories(rcbench_rxbus PUBLIC include)
    target_link_libraries(rcbench_rxbus PUBLIC rcbench_sbus rcbench_sumd rcbench_crsf rcbench_exbus rcbench_ppmin
                          PRIVATE rcbench_base)
endif()
