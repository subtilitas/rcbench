# The node core's touch controller (touch/nc_touch.h): the I2C glue for
# the register decoders of shared/touch (ft5x06.c, cst816.c); the board
# header's NC_BOARD_TOUCH picks the decoder.
list(APPEND NC_SRCS touch/nc_touch.c)
list(APPEND NC_INCS touch)
list(APPEND NC_REQS esp_driver_i2c touch)
list(APPEND NC_PRIV_REQS esp_driver_gpio)
