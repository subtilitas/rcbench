# The node core's Bluetooth LE peripheral (ble/nc_ble.h): NimBLE's host,
# the address, the advertising's start, the GAP events and the firmware
# update's hooks; a protocol registers its GATT table and callbacks.
list(APPEND NC_SRCS ble/nc_ble.c)
list(APPEND NC_INCS ble)
list(APPEND NC_REQS bt)
list(APPEND NC_PRIV_REQS devota)
