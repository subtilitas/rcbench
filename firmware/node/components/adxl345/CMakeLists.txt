# The ADXL345 accelerometer's codec of shared/sense, compiled for the
# balance node (main/sensor/node_b345.c).  Only this file: the rest of
# shared/sense is the IOmcu's and the power node's.
set(SENSE "${CMAKE_CURRENT_LIST_DIR}/../../../../shared/sense")
idf_component_register(SRCS "${SENSE}/adxl345.c"
                       INCLUDE_DIRS "${SENSE}/include")
