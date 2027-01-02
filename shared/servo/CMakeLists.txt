# Servo procedures: what a servo does when it is installed, rather than on a
# desk.  Pure state machines fed measurements, so the host suite runs them
# against a modelled servo and the IOmcu runs the same code against a
# real one (not wired in).  The automatic test (servo_test) is stepped by the
# panel against the supply SUPPLY drives; its move rules (servo_move) also
# judge the IOmcu's 1kHz move capture (shared/sense/sense_sched.c).
# The limit run (servo_limrun) is stepped by the panel too: the limit search
# against the INA3221's windows, then the servo's own LEFT and RIGHT ANGLE
# through the programmer.  The words of the test and its report are
# ui_text.def's (servo_str.c).
set(SRCS servo_limit.c servo_sweep.c servo_move.c
         servo_test.c servo_brownout.c servo_rudder.c servo_str.c servo_report.c servo_limrun.c servo_limrun_prog.c servo_limrun_report.c
         servo_gap.c servo_angle.c servo_rudder_auto.c servo_rudder_auto_prog.c servo_rudder_auto_report.c
         servo_rudder_auto_verify.c servo_rudder_auto_search.c servo_rudder_auto_range.c
         servo_fine.c servo_settle.c servo_ramp.c servo_ask.c servo_rail.c
         servo_limrun_family.c servo_limrun_rows.c servo_limrun_near.c servo_limrun_fine.c
         servo_limrun_feed.c servo_limrun_load.c servo_load.c servo_orig.c servo_start_seq.c
         servo_linkage.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           PRIV_REQUIRES text base mstime)
else()
    add_library(rcbench_servo STATIC ${SRCS})
    target_include_directories(rcbench_servo PUBLIC include)
    # servo_move.c's noise figure takes a square root.
    target_link_libraries(rcbench_servo PUBLIC m PRIVATE rcbench_text rcbench_base rcbench_mstime)
endif()
