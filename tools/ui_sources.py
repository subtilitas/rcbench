"""The panel's screens as the host renderers compile them.

render_ui.py draws the screenshots from these sources and frame_cost.py
measures a frame of them.  Data only: each tool adds its own driver
(test/host/render_screen.c, test/host/bench_frame.c) and what only its
views need.  The files of shared/ui and of the modules the screens use whole
come from the modules' CMakeLists.txt (module_sources.py): a new file there,
in a subfolder as well, is compiled here without an entry.  Of the other
modules SOURCES names the files the screens call; the linker names a function
that lacks its file.

Attributes:
    EXCLUDED: The files of the whole modules that SOURCES leaves out, each
        with the reason.
    SOURCES: The C sources both renderers compile, relative to the repo.
    INCLUDES: The include directories they compile with, relative to the
        repo; of shared/ui, shared/bench and shared/outputs each folder
        with headers.

SPDX-License-Identifier: MIT
"""

import module_sources

# What no screen calls, and why.
EXCLUDED = {
    "shared/node_link/rio_prog.c":
        "the node programmers' half, the rio task's; no screen draws it",
    "shared/node_link/rio_pulse.c":
        "a run's pulse on the node, the rio task's; no screen draws it",
    "shared/label/label_bitmap.c":
        "the printed label's canvas, the blec task's; no screen draws it",
    "shared/label/label_layout.c":
        "the printed label's layout, the blec task's; no screen draws it",
    "shared/label/print_ctl.c":
        "the label printer's central and job, the blec task's; no screen "
        "draws it",
    "shared/label/prn_ble.c":
        "a printer file's profile and scan match, the blec task's; no "
        "screen draws it",
    "shared/label/print_spec.c":
        "the label printer's geometry and built-in files, the blec "
        "task's; no screen draws it",
    "shared/label/prn_index_build.c":
        "the printer files' index filled from the card and the scan's "
        "match, the logger and blec tasks'; the screens read the copy",
    "shared/ui/frame/ui_alert_slot.c":
        "the control task posts to it; no screen calls it",
    "shared/ui/outputs/port_mail.c":
        "the control task fills it; the screens read port_view.c",
    "shared/ui/wireless/pnode_ctl.c":
        "the power node's central, the blec task's; WIRELESS reads its view",
    "shared/ui/wireless/pnode_meter.c":
        "the power node's readings, the blec and control tasks'; no screen",
    "shared/node_link/rio_esc.c":
        "the ESC programmers' node half, the rio task's; the screens read "
        "its judgment through esc_wire_node.c",
    "shared/files/fm_logname.c":
        "a run's new name on the card, the logger task's; no screen calls it",
}


def _module(module: str) -> list[str]:
    """List the files of a module the renderers compile.

    Args:
        module: The module's folder, `shared/ui` style.

    Returns:
        What its CMake files name, in their order, less EXCLUDED.
    """
    return [path for path in module_sources.sources(module)
            if path not in EXCLUDED]


SOURCES = [
    "shared/gfx/gfx.c",
    "shared/gfx/gfx_damage.c",
    "shared/gfx/gfx_key.c",
    "shared/gfx/gfx_text.c",
    "shared/gfx/gfx_seg.c",
    "shared/gfx/gfx_trapezoid.c",
    "shared/gfx/gfx_sprite.c",
    "shared/gfx/gfx_font8x16.c",
    "shared/gfx/gfx_font16x28.c",
    "shared/gfx/gfx_font_num24x30.c",
    "shared/gfx/gfx_font10x20.c",
    "shared/gfx/gfx_font12x24.c",
    "shared/gfx/gfx_font6x12.c",
    "shared/gfx/gfx_font20x36.c",
    "shared/gfx/gfx_font_num32x44.c",
    *_module("shared/base"),
    *_module("shared/theme"),
    *_module("shared/ui"),
    *_module("shared/label"),
    *_module("shared/node_link"),
    "shared/bench/kst_prog.c",
    "shared/bench/kst_prog_card.c",
    "shared/bench/kst_prog_file.c",
    "shared/bench/kst_card.c",
    "shared/bench/prog_link.c",
    "shared/bench/rx_link.c",
    "shared/bench/rx_pass_link.c",
    "shared/bench/start_clear.c",
    "shared/bench/supply_link.c",
    "shared/bench/supply_own.c",
    "shared/bench/rx_frame_link.c",
    "shared/rxbus/rxbus.c",
    "shared/bench/rxbus_auto.c",
    "shared/logfile/servo_store.c",
    "protocols/kst/kst_file.c",
    "shared/link/link_crc.c",
    "shared/link/link_pw_names.c",
    "shared/link/link_drawing.c",
    "protocols/kst/kst_reg.c",
    "protocols/kst/kst_limits.c",
    "protocols/kst/kst_plan.c",
    "shared/bench/page_req.c",
    "shared/bench/prog_slot.c",
    "shared/bench/esc_link.c",
    "shared/bench/esc_prog.c",
    "shared/bench/esc_prog_file.c",
    "shared/bench/esc_card.c",
    "shared/bench/yge_link.c",
    "shared/bench/yge_prog.c",
    "shared/bench/yge_prog_file.c",
    "shared/bench/yge_card.c",
    "protocols/openyge/openyge_frame.c",
    "protocols/openyge/openyge_guard.c",
    "protocols/openyge/openyge_map.c",
    "protocols/openyge/openyge_file.c",
    "protocols/escwire/ew_text.c",
    "protocols/escwire/ew_file.c",
    "protocols/escwire/ew_file_read.c",
    "protocols/escwire/ew_file_load.c",
    "protocols/escwire/ew_map.c",
    "protocols/escwire/ew_map_s.c",
    "protocols/escwire/ew_map_bj.c",
    "protocols/escwire/ew_map_am.c",
    "protocols/escwire/ew_map_e32.c",
    "shared/bench/hitec_prog.c",
    "shared/bench/hitec_prog_write.c",
    "shared/bench/hitec_prog_file.c",
    "shared/bench/hitec_prog_run.c",
    "shared/bench/hitec_move.c",
    "shared/bench/hitec_prog_end.c",
    "shared/bench/hitec_prog_unit.c",
    "shared/bench/hitec_card.c",
    "protocols/hitec/hitec_reg.c",
    "protocols/hitec/hitec_session.c",
    "protocols/hitec/hitec_live.c",
    "protocols/hitec/hitec_wire.c",
    "shared/rxbus/rxbus_sbus.c",
    "shared/rxbus/rxbus_sumd.c",
    "shared/rxbus/rxbus_crsf.c",
    "shared/rxbus/rxbus_exbus.c",
    "shared/rxbus/rxbus_set.c",
    # The release signature's verdict, which the question and PANEL UPDATE
    # show.
    "shared/fwupdate/fw_sig.c",
    # The version texts UPDATES, ABOUT and the IOmcu's update print, an rc
    # included.
    "shared/fwupdate/fw_version.c",
    "shared/bench/imu.c",
    "shared/bench/hinge.c",
    "shared/bench/acc_cal.c",
    "protocols/witmotion/witmotion.c",
    "protocols/bleuart/bleuart.c",
    # The roles a node image runs, which NODE ROLE lists, and the version a
    # device reports against the release's, for UPDATES' steps.
    "shared/devupd/devimg_roles.c",
    "shared/devupd/devupd_ver.c",
    "protocols/dialknob/dialknob.c",
    "protocols/dialknob/dk_track.c",
    "protocols/bleuart/bleuart_adv.c",
    *_module("shared/plane"),
    "shared/safety/bench_pair.c",
    # servo_node_link.c holds a node ARM to the touch-loss rule.
    "shared/safety/touch_loss.c",
    # Which command is an ARM, for the band's words of one refused.
    "shared/safety/cmd_judge.c",
    # servo_screen_arm.c posts the RECEIVER screen's ARM and its cancellation.
    "shared/safety/rx_cancel.c",
    "protocols/prnengine/prn_match.c",
    "protocols/rcnode/rcnode.c",
    "protocols/rcnode/rcnode_adv.c",
    "protocols/rcnode/rcnode_cfg.c",
    "protocols/rcnode/rcnode_ang.c",
    "protocols/rcnode/rcnode_srv.c",
    "protocols/rcnode/rcnode_sub.c",
    "protocols/rcnode/rcnode_tun.c",
    "shared/vibe/vibe_solve.c",
    "shared/vibe/vibe_three.c",
    "shared/scanner/scanner_codes.c",
    "shared/sense/ina228_board.c",
    *_module("shared/files"),
    "shared/clock/wall_clock.c",
    "shared/logfile/log_take.c",
    # The labelled servos' numbering and marks (servo_take.c) and the
    # newest run's DUT NAME a scan reads (servo_look.c, under scan_flow.c);
    # the ids, names and the active servo are listed with FILES' rules
    # below.
    "shared/logfile/servo_take.c",
    "shared/logfile/servo_look.c",
    *_module("shared/esc"),
    # The board drawing the IOmcu serves: generated data, so the
    # screenshot is the drawing a bench shows.
    "firmware/iomcu/src/board_drawing_rp2350_can.c",
    *_module("shared/settings"),
    "shared/logfile/log_numbers.c",
    "shared/logfile/log_csv.c",
    "shared/logfile/log_reader.c",
    "shared/logfile/log_fields.c",
    "shared/logfile/log_preset.c",
    "shared/logfile/log_marks.c",
    "shared/logfile/log_fig.c",
    "shared/logfile/log_fig_read.c",
    "shared/logfile/log_fig_kinds.c",
    "shared/logfile/log_span.c",
    "shared/logfile/log_meas.c",
    "shared/logfile/log_sweep.c",
    "shared/logfile/log_name.c",
    "shared/logfile/log_info.c",
    "shared/logfile/log_event.c",
    "shared/logfile/card_tree.c",
    # FILES' rules for labelled servos' folders (fm_rules.c), the scan flow.
    "shared/logfile/servo_id.c",
    "shared/logfile/servo_name.c",
    "shared/logfile/servo_active.c",
    "shared/bench/bench_state.c",
    "shared/bench/telemetry_sim.c",
    "shared/bench/supply.c",
    # The band's HWSTOP rule (ui_band_hwstop()).
    "shared/bench/status_poll.c",
    # LOGS' SERVO run, written by the logger itself.
    "shared/bench/log_writer.c",
    "shared/bench/log_bus.c",
    "shared/bench/log_node.c",
    *_module("shared/servo"),
    "protocols/sbus/sbus.c",
    "protocols/sumd/sumd.c",
    "protocols/crsf/crsf.c",
    "protocols/exbus/exbus.c",
    "protocols/dshot/dshot_telem.c",
    "shared/outputs/outputs.c",
    "shared/outputs/outputs_pages.c",
    "shared/outputs/out_pwm_map.c",
    "shared/outputs/out_bind.c",
    "shared/outputs/out_bind_copy.c",
    "shared/outputs/out_bind_regs.c",
    "shared/outputs/out_bind_take.c",
    "shared/outputs/out_board_rbmod.c",
    "shared/outputs/out_board_rsn.c",
    "shared/outputs/out_board_rsn9.c",
    "shared/outputs/board_fix.c",
    "shared/outputs/rbmod_order.c",
    "shared/outputs/board_rev_link.c",
    "shared/outputs/servo_cmd.c",
    # OUTPUTS' node view reads the node's pages as the bench's are read
    # (bind_link_classify()); rio_bind.c writes them.
    "shared/outputs/bind_link.c",
    "shared/outputs/out_stage.c",
    "shared/can/can_selftest.c",
    "shared/link/link_can.c",
    "shared/link/link_control.c",
    # The servo node's page tunnel (rio.c): the batch port and its host.
    "shared/link/link_host.c",
    "shared/link/link_port.c",
    # The PPM bus stands last so the objects before it keep their places.
    "shared/rxbus/rxbus_ppm.c",
    "protocols/ppmin/ppmin.c",
]

INCLUDES = [
    "shared/gfx/include",
    "shared/touch/include",
    "shared/theme/include",
    *module_sources.header_dirs("shared/ui/include"),
    *module_sources.private_dirs("shared/ui"),
    "shared/label/include",
    "shared/node_link/include",
    "shared/plane/include",
    "shared/text/include",
    *module_sources.header_dirs("shared/bench/include"),
    "shared/rxbus/include",
    *module_sources.header_dirs("shared/outputs/include"),
    "shared/link/include",
    "shared/can/include",
    "shared/logfile/include",
    "shared/files/include",
    "shared/clock/include",
    "shared/mstime/include",
    "shared/base/include",
    "shared/safety/include",
    "shared/settings/include",
    "shared/servo/include",
    "shared/esc/include",
    "shared/fwupdate/include",
    "shared/devupd/include",
    "protocols/bleota/include",
    "protocols/sbus/include",
    "protocols/sumd/include",
    "protocols/crsf/include",
    "protocols/exbus/include",
    "protocols/ppmin/include",
    "protocols/pdmini/include",
    "protocols/kst/include",
    "protocols/escwire/include",
    "protocols/openyge/include",
    "protocols/hitec/include",
    "protocols/dshot/include",
    "protocols/bleuart/include",
    "protocols/witmotion/include",
    "protocols/dialknob/include",
    "protocols/rcnode/include",
    "shared/vibe/include",
    "shared/scanner/include",
    "shared/sense/include",
    "protocols/supvan/include",
    "protocols/prnengine/include",
    *module_sources.private_dirs("shared/bench"),
    *module_sources.private_dirs("shared/outputs"),
]
