# The control core of the rpbb firmware: plain C11, no pico-sdk header, so
# the host suite (test/host) builds and runs it.  rpbb_mod.c is the
# modulator of one converter: mode selection, duty mapping, bootstrap
# refresh and sigma-delta dither.  rpbb_loop.c holds the average-current
# and voltage loops, rpbb_setpoint.c soft start, slew, CDC and the
# OCP-delayed current limit, rpbb_fault.c the fault latch and policy.
set(RPBB_CORE_SRCS rpbb_mod.c rpbb_loop.c rpbb_setpoint.c rpbb_fault.c)

add_library(rcbench_rpbb_core STATIC ${RPBB_CORE_SRCS})
target_include_directories(rcbench_rpbb_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(rcbench_rpbb_core PUBLIC m)
