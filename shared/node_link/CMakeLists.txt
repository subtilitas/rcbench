# The panel's connection to the nodes: the Bluetooth LE client every node
# kind shares (rnode_ctl.c, node_cfg_link.c), the servo node's controller
# (srv_node.c with srv_win.c, srv_thr.c, srv_tun.c, srv_bond.c and
# srv_log.c), the node's IOmcu behind the page tunnel (rio.c and the rio_
# files) and the servo's pulse on a node port (servo_node_link.c).  No
# screen and no text: what shows or words them is in shared/ui.
set(SRCS node_cfg_link.c port_ref_node.c rio.c rio_bind.c rio_esc.c
         rio_prog.c rio_pulse.c rnode_ctl.c servo_node_link.c srv_bond.c
         srv_log.c srv_node.c srv_node_chan.c srv_node_go.c srv_node_view.c
         srv_thr.c srv_tun.c srv_win.c srv_win_log.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           REQUIRES bench bleuart link logfile outputs rcnode
                                    safety servo
                           PRIV_REQUIRES devupd)
else()
    add_library(rcbench_node_link STATIC ${SRCS})
    target_include_directories(rcbench_node_link PUBLIC include)
    target_link_libraries(rcbench_node_link PUBLIC rcbench_bench
                          rcbench_bleuart rcbench_link rcbench_logfile
                          rcbench_outputs rcbench_rcnode rcbench_safety
                          rcbench_servo PRIVATE rcbench_devupd)
endif()
