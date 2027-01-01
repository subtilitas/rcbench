# The intermediary every output goes through: arming, clamping, slew and
# staleness in one place, with a table of what each protocol is shaped like.
# Pure logic with no pin, so it is host-tested before anything toggles.
# out_render.c puts the bank on the pins through out_render_hw_*(), which
# the IOmcu firmware defines; the panel links nothing that calls it.
# la_page.c serves the logic analyser's pages on the IOmcu and la_xfer.c
# fetches them on the panel; both take the request type of protocols/la.

set(SRCS outputs.c outputs_pages.c out_bind.c out_bind_copy.c out_bind_regs.c out_bind_take.c out_board_rbmod.c out_board_rsn.c out_board_rsn9.c board_fix.c rbmod_order.c board_rev.c board_rev_link.c chip_gate.c power_page.c prog_rail.c rail_bind.c rsn_pio.c pass_page.c wire_set.c
         out_pwm_map.c out_store_map.c out_store_range.c
         out_store_rec.c out_store_verify.c out_store_run.c servo_page.c supply_page.c sense_page.c sense_map.c
         sense_limit.c tone_page.c prog_supply.c
         out_stage.c bind_link.c kst_port.c hitec_port.c esc_port.c esc_console.c yge_port.c yge_console.c rx_port.c bustel_port.c bustel_read.c rx_frames.c rx_frame_page.c rx_pass.c outputs_fed.c sbus_page.c sbus_link.c prog_port.c
         servo_cmd.c servo_link.c page_console.c console_tunnel.c
         la_page.c la_page_run.c la_xfer.c
         out_render.c)

# The headers' folders: the public ones, and this folder's own, which the
# files of a subfolder name.
include("${CMAKE_CURRENT_LIST_DIR}/../header_dirs.cmake")
rcbench_header_dirs(PUBLIC_DIRS "${CMAKE_CURRENT_LIST_DIR}/include")
rcbench_header_dirs(PRIVATE_DIRS "${CMAKE_CURRENT_LIST_DIR}")

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS ${PUBLIC_DIRS}
                           PRIV_INCLUDE_DIRS ${PRIVATE_DIRS}
                           REQUIRES base link servo bench sense pdmini phase_tap kst
                                    hitec escwire openyge rxuart rxbus dshot passthru la sbus btline sport)
else()
    add_library(rcbench_outputs STATIC ${SRCS})
    target_include_directories(rcbench_outputs PUBLIC ${PUBLIC_DIRS} PRIVATE ${PRIVATE_DIRS})
    target_link_libraries(rcbench_outputs PUBLIC rcbench_base rcbench_link rcbench_servo rcbench_bench
                                                 rcbench_sense rcbench_pdmini
                                                 rcbench_phase_tap rcbench_kst
                                                 rcbench_hitec rcbench_escwire
                                                 rcbench_openyge rcbench_rxuart
                                                 rcbench_rxbus
                                                 rcbench_dshot rcbench_passthru
                                                 rcbench_la rcbench_sbus
                                                 rcbench_btline rcbench_sport)
endif()
