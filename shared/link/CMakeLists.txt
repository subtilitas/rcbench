# The panel-to-IOmcu protocol, compiled by all three build systems: the
# panel polls with it, the IOmcu answers with it, and the host suite
# runs both ends against each other over a bus the suite controls.
#
# link_crc serves OpenYGE, which uses the same polynomial with a different
# seed.  The CAN (Controller Area Network) link carries no CRC (cyclic
# redundancy check) in its payload: CAN has a CRC, an acknowledge slot and
# retransmission in silicon.  The UART (universal asynchronous
# receiver-transmitter) link adds a CRC-16 to each frame (link_uart.c) and
# runs the IOmcu's end of it from a DMA ring (link_uart_dev.c).
# link_pw_names.c holds the POWER page's REASON names and TRIPPED words
# for the rsn9 console and the servo node's screen.
set(SRCS link_crc.c link_can.c link_dev.c link_gate.c link_host.c link_bringup.c
        link_outage.c
        link_artxfer.c link_drawing.c link_control.c link_port.c
        link_update_image.c link_update_dev.c
        link_update_host.c console_relay.c link_uart.c link_uart_dev.c
        link_pw_names.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include REQUIRES base
                           PRIV_REQUIRES mstime)
else()
    add_library(rcbench_link STATIC ${SRCS})
    target_include_directories(rcbench_link PUBLIC include)
    target_link_libraries(rcbench_link PUBLIC rcbench_base
                          PRIVATE rcbench_mstime)
endif()
