# The safety heartbeat, both ends: the panel generates, the IOmcu
# judges, and they share a file so they share the numbers.  arming.c is the
# panel's policy for when the bench may be armed, kept here because it is the
# same subject and because it has to be testable on the host.  safety_gate.c
# is the IOmcu's decision to arm, from the monitor and the link's
# watchdog together.  flash_gate.c is the panel's rule for when a write of
# its own flash may start, and the IOmcu's for when one of its own may
# not.  reset_cause.c names why the IOmcu last started, from the
# registers its boot leaves behind; boot_diag.c prints the boot ROM's
# record of that boot.  frame_watch.c is the panel's watchdog on
# its render loop while the bench is ARMED or the supply's output is on.
# error_stop.c is the panel's rule for an error: every output off and the
# bench SAFE; error_sites.c applies it where the panel's control task finds
# an error.  prog5v_lost.c finds one: the rbmod carrier's programming-port
# 5V collapsed under the panel's ON.  stop_latch.c is the reset of the
# panel's STOP: from a hold of STOP to the heartbeat sent again.
# loop_watch.c is the IOmcu's watchdog on its own main loop: when the
# chip's watchdog is enabled, where it is fed, and the fault bit a restart
# by it sets.  bench_pair.c is the panel's one bench state across its
# own IOmcu and the servo node's: the order of their ARM, their SAFE
# together, and the node's reports that are errors of the bench.
# cmd_queue.c is the offer of a screen's command to the control task's queue
# and the answer for one a full queue dropped.  cmd_judge.c is whether a
# queued command that switches an output on or drives it still counts when
# it is taken.  bench_loss.c counts the link's losses and the new faults for
# a reader slower than the control task.
set(SRCS heartbeat.c arming.c touch_loss.c safety_gate.c flash_gate.c
         reset_cause.c boot_diag.c frame_watch.c error_stop.c error_sites.c prog5v_lost.c
         stop_latch.c loop_watch.c bench_pair.c rx_cancel.c cmd_queue.c
         cmd_judge.c bench_loss.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include REQUIRES link
                           PRIV_REQUIRES mstime)
else()
    add_library(rcbench_safety STATIC ${SRCS})
    target_include_directories(rcbench_safety PUBLIC include)
    target_link_libraries(rcbench_safety PUBLIC rcbench_link PRIVATE rcbench_mstime)
endif()
