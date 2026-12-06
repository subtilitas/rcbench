# The node core's NVS backend for the settings records (store/nc_nvs.h)
# and the USB console's base (store/nc_console.h).
list(APPEND NC_SRCS store/nc_nvs.c store/nc_console.c)
list(APPEND NC_INCS store)
list(APPEND NC_REQS ncore console)
list(APPEND NC_PRIV_REQS nvs_flash)
