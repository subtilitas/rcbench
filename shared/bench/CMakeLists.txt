# The bench's own model: what the numbers mean and where they come from.
#
# Arming, slew and the silence timeout live in shared/outputs, not here: they
# apply to every output, not only to a throttle.
#
# bench_state is the seam of the two-processor split: the screens see it and
# never a register, so one screen renders measured and modelled numbers
# without knowing which it has.  The IOmcu fills it from the ESC's
# DShot telemetry in the units of protocols/dshot (bench_state_from_telem()).
set(SRCS
    bench_state.c
    bench_rev.c
    telemetry_sim.c
    log_writer.c
    log_cols.c
    log_node.c
    log_bus.c
    log_cadence.c
    perf_watch.c
    pass_stats.c
    report_lines.c
    report_steps.c
    supply.c
    supply_link.c
    supply_own.c
    prog_supply_link.c
    sense_link.c
    sense_link_view.c
    sense_map_link.c
    sense_pass.c
    sense_gate.c
    sense_win_link.c
    sense_limit_link.c
    servo_source.c
    tone_link.c
    status_poll.c
    endpoints_link.c
    esc_link.c
    page_req.c
    prog_slot.c
    esc_prog.c
    esc_prog_file.c
    yge_link.c
    rx_link.c
    bustel_link.c
    rx_pass_link.c
    rx_frame_link.c
    rxbus_auto.c
    yge_prog.c
    yge_prog_file.c
    hitec_rx_link.c
    hitec_link.c
    hitec_prog.c
    hitec_prog_write.c
    hitec_prog_file.c
    hitec_prog_run.c
    hitec_move.c
    hitec_prog_end.c
    hitec_prog_unit.c
    hitec_card.c
    kst_link.c
    kst_prog.c
    kst_prog_card.c
    kst_prog_file.c
    prog_link.c
    start_clear.c
    rpm_limit.c
    knob.c
    panel_i2c.c
)

# The headers' folders: the public ones, and this folder's own, which the
# files of a subfolder name.
include("${CMAKE_CURRENT_LIST_DIR}/../header_dirs.cmake")
rcbench_header_dirs(PUBLIC_DIRS "${CMAKE_CURRENT_LIST_DIR}/include")
rcbench_header_dirs(PRIVATE_DIRS "${CMAKE_CURRENT_LIST_DIR}")

# kst_card.c, hitec_card_run.c, esc_card.c and yge_card.c stand between the programmers and the
# card layer in shared/logfile.  It is built where that layer is: on the panel and on the
# host, which adds shared/logfile before this directory.  The IOmcu has
# no card and builds this directory without it.  imu.c, the Bluetooth IMU's
# reading from protocols/witmotion, is the panel's alone and goes with them,
# as does far_stop.c, the panel's steps and `event` word for a stop the
# IOmcu made.
if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} kst_card.c hitec_card_run.c esc_card.c yge_card.c imu.c
                                far_stop.c hinge.c acc_cal.c
                           INCLUDE_DIRS ${PUBLIC_DIRS}
                           PRIV_INCLUDE_DIRS ${PRIVATE_DIRS}
                           REQUIRES base link kst hitec escwire openyge dshot rxbus logfile witmotion
                           PRIV_REQUIRES sbus)
else()
    # hinge.c and acc_cal.c are the ANGLE node's angle maths and
    # 6-position calibration; the host suite and the panel, which reads a
    # plane's hinge line from the node's angles, build them, and the 1.85
    # node compiles them (firmware/node/components/angmath).
    add_library(rcbench_bench STATIC ${SRCS} hinge.c acc_cal.c)
    target_include_directories(rcbench_bench PUBLIC ${PUBLIC_DIRS} PRIVATE ${PRIVATE_DIRS})
    target_link_libraries(rcbench_bench PUBLIC rcbench_base rcbench_link rcbench_kst
                          rcbench_hitec rcbench_escwire rcbench_openyge
                          rcbench_dshot rcbench_rxbus m
                          PRIVATE rcbench_sbus)
    if(TARGET rcbench_logfile)
        target_sources(rcbench_bench PRIVATE kst_card.c hitec_card_run.c esc_card.c yge_card.c
                       imu.c far_stop.c)
        target_link_libraries(rcbench_bench PUBLIC rcbench_logfile rcbench_witmotion)
    else()
        # log_writer.h takes the info cell's sizes from log_info.h; the
        # IOmcu has no card layer and needs only that header.
        target_include_directories(rcbench_bench PUBLIC
                                   "${CMAKE_CURRENT_LIST_DIR}/../logfile/include")
    endif()
endif()
