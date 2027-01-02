# The SD card on SDMMC slot 0: mount, unmount, holds, and the look at a card
# that does not mount, the listing of its files, and the format.
idf_component_register(
    SRCS "storage.c" "storage_list.c" "storage_format.c" "storage_mkfs.c"
    INCLUDE_DIRS "include"
    REQUIRES board logfile fatfs sdmmc esp_driver_sdmmc
)
