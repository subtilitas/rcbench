# NVS (non-volatile storage) backing for the settings model: one key for each
# value, written and read through the nvs_flash component.
idf_component_register(
    SRCS "settings_nvs.c"
    REQUIRES settings nvs_flash
)
