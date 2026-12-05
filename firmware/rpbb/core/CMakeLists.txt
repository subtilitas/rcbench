# The control core of the rpbb firmware: plain C11, no pico-sdk header, so
# the host suite (test/host) builds and runs it.  rpbb_mod.c is the
# modulator of one converter: mode selection, duty mapping, bootstrap
# refresh and sigma-delta dither.  rpbb_loop.c holds the average-current
# and voltage loops, rpbb_setpoint.c soft start, slew, CDC and the
# OCP-delayed current limit, rpbb_fault.c the fault latch and policy.
# Under the hardware layer: rpbb_ads.c the ADS131M08 frame codec,
# rpbb_hwseq.c the ADC slot table and DMA ring arithmetic, rpbb_scale.c
# the measurement scaling, rpbb_outsw.c the output disconnect and leg
# enable sequence and the heartbeat line; rpbb_limits.c the limit DAC's
# trip levels and their order.  The integration: rpbb_conv.c one
# converter's control step, rpbb_map.c the TPS55285 register image as
# physical targets, rpbb_ctl.c the core 1 tick of both converters,
# rpbb_sup.c core 0's supervision of the register models and the limit
# DAC, rpbb_dis.c the output discharge (VLIM ramp, then DISCHk).
set(RPBB_CORE_SRCS rpbb_mod.c rpbb_loop.c rpbb_setpoint.c rpbb_fault.c
    rpbb_ads.c rpbb_hwseq.c rpbb_scale.c rpbb_outsw.c rpbb_limits.c
    rpbb_conv.c rpbb_map.c rpbb_ctl.c rpbb_sup.c rpbb_dis.c)

add_library(rcbench_rpbb_core STATIC ${RPBB_CORE_SRCS})
target_include_directories(rcbench_rpbb_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}")
# rpbb_map.c and rpbb_sup.c use the TPS55285 codec and register model.
target_link_libraries(rcbench_rpbb_core PUBLIC m rcbench_tps55285)
