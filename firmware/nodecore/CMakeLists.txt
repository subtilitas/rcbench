# The node core: the ESP-IDF half shared by the sensor nodes' firmware
# (firmware/node) and the knob's (firmware/dial).  One header per board
# (include/nc_board_*.h, picked by nc_board.h) and one list file per
# subsystem, each adding its sources, include folders and requirements to
# NC_SRCS, NC_INCS, NC_REQS and NC_PRIV_REQS:
#   lcd.cmake    the display drivers
#   touch.cmake  the touch controllers' I2C glue
#   power.cmake  the cell's ADC read, the latch, the power key
#   store.cmake  NVS (non-volatile storage) and the USB console's base
#   ble.cmake    the NimBLE peripheral base
#   role.cmake   no source: the role's NVS record is read by
#                firmware/node/main/common/node_role.c through store/nc_nvs.h
# The pure C half the host suite tests is shared/ncore.
set(NC_SRCS)
set(NC_INCS include)
set(NC_REQS)
set(NC_PRIV_REQS)
foreach(part lcd touch power store ble role)
    include("${CMAKE_CURRENT_LIST_DIR}/${part}.cmake")
endforeach()

if(NC_SRCS)
    idf_component_register(SRCS ${NC_SRCS}
                           INCLUDE_DIRS ${NC_INCS}
                           REQUIRES ${NC_REQS}
                           PRIV_REQUIRES ${NC_PRIV_REQS})
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror
                           -Wshadow)
else()
    idf_component_register(INCLUDE_DIRS ${NC_INCS} REQUIRES ${NC_REQS})
endif()
