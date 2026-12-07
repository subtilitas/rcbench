# The node core's display (lcd/nc_lcd.h): the strip loop and the backlight
# in nc_lcd.c, one driver per controller; the board header's NC_BOARD_LCD
# compiles one.  The JD9853's driver (jd9853.c) talks to esp_lcd's panel IO
# itself, as the ILI9341V's.  The GC9A01 and ST77916 drivers come from the Espressif
# component registry (the component's idf_component.yml, which also makes them its
# requirements).
list(APPEND NC_SRCS lcd/nc_lcd.c lcd/ili9341.c lcd/gc9a01.c lcd/st77916.c
                     lcd/jd9853.c)
list(APPEND NC_INCS lcd)
list(APPEND NC_REQS esp_lcd)
list(APPEND NC_PRIV_REQS esp_driver_spi esp_driver_gpio esp_driver_ledc)
