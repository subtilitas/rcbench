# The angle role's maths of shared/bench, compiled for the 1.85 node: the
# deflection about a hinge from gravity (hinge.c) and the 6-position
# calibration (acc_cal.c).  Only these two files: the rest of shared/bench
# is the panel's.
set(BENCH "${CMAKE_CURRENT_LIST_DIR}/../../../../shared/bench")
include("${BENCH}/../header_dirs.cmake")
rcbench_header_dirs(BENCH_DIRS "${BENCH}/include")
idf_component_register(SRCS "${BENCH}/hinge.c" "${BENCH}/acc_cal.c"
                       INCLUDE_DIRS ${BENCH_DIRS})
