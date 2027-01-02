# The INA228 driver, its boards' values and the sensor bus of shared/sense, the
# IOmcu's own, the TMP1075 codec, compiled for the power node, and the TCA9554 codec of
# the 1.85 node's I/O expander and the QMI8658 codec of its angle role.
# Only these six files: the rest of
# shared/sense (the schedule, the INA3221, the AS5600) is the IOmcu's.
set(SENSE "${CMAKE_CURRENT_LIST_DIR}/../../../../shared/sense")
idf_component_register(SRCS "${SENSE}/sense_bus.c" "${SENSE}/ina228.c"
                            "${SENSE}/ina228_board.c"
                            "${SENSE}/tmp1075.c" "${SENSE}/tca9554.c"
                            "${SENSE}/qmi8658.c"
                       INCLUDE_DIRS "${SENSE}/include")
