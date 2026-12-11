# A device's end of the firmware update over Bluetooth LE: bleota's GATT
# service on NimBLE, the device side of protocols/bleota on the `ota` task,
# ESP-IDF's OTA calls and the rollback mark.  Taken by the M5Stack Dial's
# firmware (firmware/dial) and the sensor nodes' (firmware/node).
idf_component_register(SRCS devota.c
                       INCLUDE_DIRS include
                       REQUIRES bleota bt
                       PRIV_REQUIRES app_update esp_app_format esp_timer
                                     mbedtls)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror -Wshadow)
# The role record (DEVOTA_ROLE() in the image's own file) sits in
# .rodata_custom_desc, which the linker script places without KEEP, so
# --gc-sections drops it when no live code reads devota_role: an image
# that never starts an update (the servo node, kind 0) then has no record.
# The undefined symbol makes the record a root: an image of this component
# without DEVOTA_ROLE() fails to link.
target_link_libraries(${COMPONENT_LIB} INTERFACE "-u devota_role")
