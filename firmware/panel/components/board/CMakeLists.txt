# Board bring-up of the 7-inch ESP32-P4 display board: the touch I2C bus, the
# backlight PWM (pulse-width modulation) and the GT911 reset.
idf_component_register(
    SRCS "board.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_driver_i2c esp_driver_gpio esp_driver_ledc
)
