# The node core's power hardware (power/nc_power.h): the cell's ADC read
# through the board's divider and the power latch; the decisions are
# shared/ncore's ncore_policy.c.
list(APPEND NC_SRCS power/nc_power.c)
list(APPEND NC_INCS power)
list(APPEND NC_REQS ncore)
list(APPEND NC_PRIV_REQS esp_adc esp_driver_gpio)
