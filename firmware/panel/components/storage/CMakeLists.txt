# The SD card on SDMMC slot 0: mount, unmount, holds, and the look at a card
# that does not mount, and the listing of its files.
idf_component_register(
    SRCS "storage.c" "storage_list.c"
    INCLUDE_DIRS "include"
    REQUIRES board logfile fatfs sdmmc esp_driver_sdmmc
)
