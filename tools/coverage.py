#!/usr/bin/env python3
"""Measure host-test line coverage, enforce the floors, and hold the README.

The pure-C core under shared/ and the protocol cores under protocols/ build
and run on the host.  This script builds the suite with gcov
instrumentation, runs it, and holds the result to the floors and to the
figure between the ``coverage:start`` and ``coverage:end`` markers in
README.md and README-de.md.  The README badge comes from Codecov, which
measures the same build in CI (continuous integration).

    python3 tools/coverage.py            # measure, write the README figure
    python3 tools/coverage.py --check    # fail on the floors and the figure
    python3 tools/coverage.py --json coverage.json --table coverage.md
    python3 tools/coverage.py --from-json coverage.json

``--check`` is what CI runs, on a pull request and on main alike.  The
READMEs state the total in whole percent.  The figure fails when it is more
than README_TOLERANCE from the measurement or when the text around it is not
the one this script writes; a smaller difference passes.  The floors and the
completeness rules have no tolerance: they compare the measured numbers.
A slow fall over many changes therefore shows: each percentage point below
the stated figure fails the check until a commit lowers the figure in both
READMEs, and the floors end it.

The table per file is not in the tree.  ``--table`` writes it as Markdown and
``--json`` writes the raw numbers; CI puts both into the ``coverage``
artifact and the table into the job summary.  gcov counts the lines of a file
by the rules of its GCC release, so another release gives other numbers.
``--from-json`` takes the numbers of a CI run without building or measuring
anything.

Every C file under shared/ and protocols/ has to be in the measurement,
except a module's rp2350/ folder: a pin driver is compiled by the
IOmcu build only.  A file is in
TRACKED and has counters, or is in DATA_ONLY and holds no function.  A file
in neither list, a file the suite does not compile, a TRACKED file no test
links (it has no counters, and is measured at 0%), and a DATA_ONLY file that
holds a function each fail the run.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import json
import pathlib
import re
import shutil
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parent.parent
TEST_DIR = REPO / "test" / "host"
BUILD_DIR = TEST_DIR / "build"
SHARED = REPO / "shared"
PROTOCOLS = REPO / "protocols"
# The folder of a protocol module that holds its pin driver.
PIN_DRIVER = "rp2350"
READMES = {"en": REPO / "README.md", "de": REPO / "README-de.md"}

# The README figure stands between these.  This tool is the offline gate (the
# floors below) and the per-file breakdown; Codecov reports the same
# measurement in CI.
START = "<!-- coverage:start -->"
END = "<!-- coverage:end -->"

# Files the host suite is expected to cover, in the order they appear in the
# table.
TRACKED = [
    "shared/gfx/gfx.c",
    "shared/gfx/gfx_text.c",
    "shared/gfx/gfx_seg.c",
    "shared/gfx/gfx_sprite.c",
    "shared/gfx/gfx_damage.c",
    "shared/gfx/gfx_ring.c",
    "shared/gfx/gfx_turn.c",
    "shared/gfx/gfx_trapezoid.c",
    "shared/touch/cst816.c",
    "shared/touch/ft5x06.c",
    "shared/touch/touch_hold.c",
    "shared/touch/touch_map.c",
    "shared/touch/touch_merge.c",
    "shared/ui/ui_theme.c",
    "shared/ui/ui_widgets.c",
    "shared/ui/ui_icons.c",
    "shared/ui/ui_band.c",
    "shared/ui/analyser_pass.c",
    "shared/ui/analyser_map.c",
    "shared/ui/prog_hold.c",
    "shared/ui/analyser_supply.c",
    "shared/ui/rx_pass_map.c",
    "shared/ui/rx_pick.c",
    "shared/ui/ui_wrap.c",
    "shared/ui/scan_flow.c",
    "shared/ui/scanner_pane.c",
    "shared/ui/scanner_code.c",
    "shared/ui/iomcu_screen.c",
    "shared/ui/about_screen.c",
    "shared/ui/about_draw.c",
    "shared/ui/ui_help.c",
    "shared/ui/help_outputs.c",
    "shared/ui/help_setup.c",
    "shared/ui/help_logs.c",
    "shared/ui/help_files.c",
    "shared/ui/help_upd.c",
    "shared/ui/help_wifi.c",
    "shared/ui/ui_watermark.c",
    "shared/ui/ui_plot.c",
    "shared/ui/ui_slider.c",
    "shared/ui/ui_tabs.c",
    "shared/ui/ui_workbench.c",
    "shared/ui/ui_target_row.c",
    "shared/ui/port_ref.c",
    "shared/ui/servo_node_target.c",
    "shared/ui/servo_node_drive.c",
    "shared/ui/servo_node_link.c",
    "shared/ui/servo_node_run.c",
    "shared/ui/servo_node_prep.c",
    "shared/ui/servo_run_node.c",
    "shared/ui/servo_node_runs.c",
    "shared/ui/servo_node_ready.c",
    "shared/ui/prog_registry.c",
    "shared/ui/ui_text.c",
    "shared/ui/ui_router.c",
    "shared/ui/ui_router_alert.c",
    "shared/ui/ui_router_self.c",
    "shared/ui/ui_router_screens.c",
    "shared/ui/ui_alert_slot.c",
    "shared/ui/ui_value_ask.c",
    "shared/ui/splash_screen.c",
    "shared/ui/start_reason.c",
    "shared/ui/overview_screen.c",
    "shared/ui/motor_screen.c",
    "shared/ui/motor_events.c",
    "shared/ui/motor_draw.c",
    "shared/ui/motor_workbench.c",
    "shared/ui/motor_settings_page.c",
    "shared/ui/motor_program_page.c",
    "shared/ui/motor_logname.c",
    "shared/ui/motor_guide.c",
    "shared/ui/supply_screen.c",
    "shared/ui/supply_events.c",
    "shared/ui/supply_draw.c",
    "shared/ui/supply_settings.c",
    "shared/ui/supply_guide.c",
    "shared/ui/prog5v_box.c",
    "shared/ui/on_clear.c",
    "shared/ui/supply_refusal.c",
    "shared/ui/prog_choice.c",
    "shared/ui/ui_keypad.c",
    "shared/ui/ui_setting_keypad.c",
    "shared/ui/ui_textkey.c",
    "shared/ui/ui_textkey_cursor.c",
    "shared/ui/ui_shot.c",
    "shared/ui/shot_gate.c",
    "shared/ui/screen_dim.c",
    "shared/ui/shot_hold.c",
    "shared/ui/stop_hold.c",
    "shared/ui/ui_pinlist.c",
    "shared/ui/ui_board.c",
    "shared/ui/servo_screen.c",
    "shared/ui/servo_screen_sweep.c",
    "shared/ui/servo_screen_link.c",
    "shared/ui/servo_screen_touch.c",
    "shared/ui/servo_screen_draw.c",
    "shared/ui/servo_settings_panel.c",
    "shared/ui/servo_settings_draw.c",
    "shared/ui/servo_test_panel.c",
    "shared/ui/servo_test_ready.c",
    "shared/ui/servo_test_list.c",
    "shared/ui/servo_limit_panel.c",
    "shared/ui/servo_limit_ready.c",
    "shared/ui/servo_limit_card.c",
    "shared/ui/servo_graph_key.c",
    "shared/ui/servo_limit_seam.c",
    "shared/ui/servo_workbench.c",
    "shared/ui/servo_rudder_panel.c",
    "shared/ui/servo_rudder_auto_panel.c",
    "shared/ui/servo_rudder_auto_run.c",
    "shared/ui/servo_rudder_auto_ready.c",
    "shared/ui/servo_run.c",
    "shared/ui/servo_run_gate.c",
    "shared/ui/servo_run_ask.c",
    "shared/ui/servo_run_result.c",
    "shared/ui/servo_ready.c",
    "shared/ui/servo_power_view.c",
    "shared/ui/servo_prog_ready.c",
    "shared/ui/servo_drive_ready.c",
    "shared/ui/servo_rudder_flap.c",
    "shared/ui/servo_guide.c",
    "shared/ui/servo_fn.c",
    "shared/ui/servo_hub.c",
    "shared/ui/servo_footer.c",
    "shared/ui/servo_lists.c",
    "shared/ui/run_info.c",
    "shared/ui/servo_pick.c",
    "shared/ui/servo_label_rows.c",
    "shared/ui/servo_run_supply.c",
    "shared/ui/servo_angle_pick.c",
    "shared/ui/servo_angle_node.c",
    "shared/ui/sprog.c",
    "shared/ui/sprog_draw.c",
    "shared/ui/sprog_page.c",
    "shared/ui/kst_panel.c",
    "shared/ui/kst_panel_text.c",
    "shared/ui/kst_panel_warn.c",
    "shared/ui/kst_panel_edit.c",
    "shared/ui/kst_panel_touch.c",
    "shared/ui/kst_panel_run.c",
    "shared/ui/kst_panel_draw.c",
    "shared/ui/esc_wire_panel.c",
    "shared/ui/hitec_panel.c",
    "shared/ui/hitec_panel_text.c",
    "shared/ui/hitec_panel_edit.c",
    "shared/ui/hitec_panel_page.c",
    "shared/ui/hitec_panel_touch.c",
    "shared/ui/hitec_panel_draw.c",
    "shared/ui/hitec_panel_file.c",
    "shared/ui/hitec_panel_run.c",
    "shared/ui/hitec_panel_move.c",
    "shared/ui/analyser_screen.c",
    "shared/ui/analyser_lanes.c",
    "shared/ui/analyser_raw.c",
    "shared/ui/balance_screen.c",
    "shared/ui/battery_screen.c",
    "shared/ui/esc_stick_pages.c",
    "shared/ui/esc_stick_panel.c",
    "shared/ui/esc_stick_list.c",
    "shared/ui/esc_stick_touch.c",
    "shared/ui/esc_stick_settings.c",
    "shared/ui/esc_stick_draw.c",
    "shared/ui/esc_stick_draw_run.c",
    "shared/ui/esc_stick_guide.c",
    "shared/ui/log_viewer_screen.c",
    "shared/ui/log_viewer_load.c",
    "shared/ui/log_viewer_draw.c",
    "shared/ui/log_viewer_events.c",
    "shared/ui/log_graph.c",
    "shared/ui/log_graph_xy.c",
    "shared/ui/log_graph_time.c",
    "shared/ui/log_graph_draw.c",
    "shared/ui/log_compare.c",
    "shared/ui/log_compare_events.c",
    "shared/ui/log_compare_draw.c",
    "shared/ui/log_graph_events.c",
    "shared/ui/log_cursors.c",
    "shared/ui/graph_key.c",
    "shared/ui/logs_strip.c",
    "shared/ui/log_select.c",
    "shared/ui/log_table.c",
    "shared/ui/files_screen.c",
    "shared/ui/layout_screen.c",
    "shared/ui/layout_wall.c",
    "shared/ui/ports_view.c",
    "shared/ui/files_draw.c",
    "shared/ui/files_events.c",
    "shared/ui/files_text.c",
    "shared/ui/text_view.c",
    "shared/ui/text_view_draw.c",
    "shared/ui/text_view_keys.c",
    "shared/ui/label_bitmap.c",
    "shared/ui/label_layout.c",
    "shared/ui/print_ctl.c",
    "shared/ui/print_req.c",
    "shared/ui/prn_ble.c",
    "shared/ui/prn_index.c",
    "shared/ui/prn_index_build.c",
    "shared/ui/wireless_printer_drv.c",
    "shared/ui/print_spec.c",
    "shared/ui/settings_screen.c",
    "shared/ui/settings_draw.c",
    "shared/ui/settings_rows.c",
    "shared/ui/ui_setlist.c",
    "shared/ui/ui_setlist_draw.c",
    "shared/ui/ui_setlist_hold.c",
    "shared/ui/ui_setlist_save.c",
    "shared/ui/ui_footer.c",
    "shared/ui/sensors_pane.c",
    "shared/ui/sensors_rows.c",
    "shared/ui/outputs_screen.c",
    "shared/ui/outputs_grid_draw.c",
    "shared/ui/outputs_node.c",
    "shared/ui/outputs_node_draw.c",
    "shared/ui/outputs_view.c",
    "shared/ui/outputs_port.c",
    "shared/ui/outputs_port_entry.c",
    "shared/ui/port_view.c",
    "shared/ui/port_mail.c",
    "shared/ui/picker_screen.c",
    "shared/ui/picker_geometry.c",
    "shared/ui/picker_draw.c",
    "shared/ui/picker_cat.c",
    "shared/ui/ui_cats.c",
    "shared/ui/picker_port.c",
    "shared/ui/picker_tag.c",
    "shared/ui/pin_take.c",
    "shared/ui/copy_pick.c",
    "shared/ui/board_drawing.c",
    "shared/ui/busfault_screen.c",
    "shared/ui/wifi_screen.c",
    "shared/ui/wifi_kept.c",
    "shared/ui/wifi_view.c",
    "shared/ui/update_screen.c",
    "shared/ui/coproc_update_screen.c",
    "shared/ui/upd_screen.c",
    "shared/ui/upd_remind.c",
    "shared/ui/board_ask.c",
    "shared/ui/upd_single.c",
    "shared/ui/upd_settings.c",
    "shared/ui/upd_c6.c",
    "shared/ui/upd_dev.c",
    "shared/ui/upd_prn.c",
    "shared/ui/upd_fetch.c",
    "shared/ui/upd_wizard.c",
    "shared/ui/upd_run.c",
    "shared/ui/upd_wiz_view.c",
    "shared/ui/upd_wiz_card.c",
    "shared/ui/imu_ctl.c",
    "shared/ui/imu_ble.c",
    "shared/ui/imu_sensor.c",
    "shared/ui/imu_view.c",
    "shared/ui/dial_ctl.c",
    "shared/ui/dial_stream.c",
    "shared/ui/dial_panel.c",
    "shared/ui/ui_focus.c",
    "shared/ui/ui_focus_list.c",
    "shared/ui/ui_focus_screens.c",
    "shared/ui/wireless_pane.c",
    "shared/ui/wireless_pnode.c",
    "shared/ui/wireless_node.c",
    "shared/ui/wireless_imu.c",
    "shared/ui/wl_search.c",
    "shared/ui/wl_search_draw.c",
    "shared/ui/rnode_ctl.c",
    "shared/ui/pnode_ctl.c",
    "shared/ui/node_cfg_link.c",
    "shared/ui/pnode_meter.c",
    "shared/ui/settings_panes.c",
    "shared/ui/bal_ctl.c",
    "shared/ui/nb_core.c",
    "shared/ui/node_balance.c",
    "shared/ui/wireless_bal.c",
    # The angle node: its controller and its WIRELESS entry.
    "shared/ui/ang_node.c",
    "shared/ui/wireless_ang.c",
    "shared/ui/srv_node.c",
    "shared/ui/srv_node_chan.c",
    "shared/ui/srv_win.c",
    "shared/ui/srv_win_log.c",
    "shared/ui/srv_log.c",
    "shared/ui/srv_tun.c",
    "shared/ui/srv_thr.c",
    "shared/ui/node_motor.c",
    "shared/ui/rio.c",
    "shared/ui/rio_bind.c",
    "shared/ui/rio_prog.c",
    "shared/ui/rio_pulse.c",
    "shared/ui/prog_node.c",
    "shared/ui/rio_esc.c",
    "shared/ui/esc_wire_node.c",
    "shared/ui/srvn_req.c",
    "shared/ui/srvn_model.c",
    "shared/ui/srvn_screen.c",
    "shared/ui/srvn_draw.c",
    "shared/ui/srvn_tabs.c",
    "shared/ui/srvn_graph.c",
    "shared/ui/srvn_graph_tab.c",
    "shared/ui/srvn_log_tab.c",
    "shared/ui/srvn_test.c",
    "shared/ui/srvn_test_report.c",
    "shared/ui/srvn_test_tab.c",
    "shared/ui/srvn_test_draw.c",
    "shared/ui/srvn_bus.c",
    "shared/ui/srvn_bus_tab.c",
    "shared/ui/srvn_bus_draw.c",
    "shared/ui/wireless_srv.c",
    "shared/ui/srv_pair.c",
    "shared/ui/srv_bond.c",
    "shared/ui/srv_accept.c",
    "shared/ui/wireless_printer.c",
    "shared/ui/motor_balance.c",
    "shared/ui/mbal_guide.c",
    "shared/ui/sbk_ctl.c",
    "shared/ui/sbk_screen.c",
    "shared/ui/sbk_draw.c",
    "shared/ui/sbk_rows.c",
    "shared/ui/plane/plane_art.c",
    "shared/ui/plane/plane_ctl.c",
    "shared/ui/plane/plane_screen.c",
    "shared/ui/plane/plane_edit.c",
    "shared/ui/plane/plane_touch.c",
    "shared/ui/plane/plane_parts.c",
    "shared/ui/plane/plane_pages.c",
    "shared/ui/plane/plane_draw.c",
    "shared/ui/plane/plane_pop.c",
    "shared/ui/plane/plane_text.c",
    "shared/ui/plane/plane_focus.c",
    "shared/ui/plane/plane_guide.c",
    "shared/ui/plane/plane_batch_card.c",
    "shared/ui/plane/plane_batch_node.c",
    "shared/ui/plane/plane_batch_draw.c",
    "shared/ui/plane/plane_batch_ready.c",
    "shared/ui/plane/plane_batch_why.c",
    "shared/ui/plane/plane_batch_parts.c",
    "shared/ui/plane/plane_batch_run.c",
    "shared/settings/settings.c",
    "shared/settings/settings_sensors.c",
    "shared/settings/settings_text.c",
    "shared/settings/settings_file.c",
    "shared/settings/settings_backup.c",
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
    "shared/logfile/log_sweep.c",
    "shared/logfile/log_name.c",
    "shared/logfile/log_info.c",
    "shared/logfile/log_event.c",
    "shared/logfile/log_take.c",
    "shared/logfile/card_tree.c",
    "shared/logfile/servo_id.c",
    "shared/logfile/servo_name.c",
    "shared/logfile/servo_active.c",
    "shared/logfile/servo_take.c",
    "shared/logfile/servo_trend.c",
    "shared/logfile/servo_look.c",
    "shared/logfile/fault_log.c",
    "shared/files/text_buf.c",
    "shared/files/text_hl.c",
    "shared/files/fm_name.c",
    "shared/files/fm_select.c",
    "shared/files/fm_rules.c",
    "shared/files/fm_tree.c",
    "shared/files/fm_ops.c",
    "shared/files/fm_logname.c",
    "shared/files/fm_req.c",
    "shared/files/fm_crc.c",
    "shared/files/png_enc.c",
    "shared/files/shot_file.c",
    "shared/safety/heartbeat.c",
    "shared/safety/arming.c",
    "shared/safety/rx_cancel.c",
    "shared/safety/safety_gate.c",
    "shared/safety/flash_gate.c",
    "shared/safety/cmd_queue.c",
    "shared/safety/reset_cause.c",
    "shared/safety/boot_diag.c",
    "shared/safety/touch_loss.c",
    "shared/safety/frame_watch.c",
    "shared/safety/loop_watch.c",
    "shared/safety/bench_pair.c",
    "shared/safety/error_stop.c",
    "shared/safety/error_sites.c",
    "shared/safety/prog5v_lost.c",
    "shared/safety/stop_latch.c",
    "shared/servo/servo_limit.c",
    "shared/servo/servo_sync.c",
    "shared/servo/servo_sweep.c",
    "shared/servo/servo_move.c",
    "shared/servo/servo_test.c",
    "shared/servo/servo_brownout.c",
    "shared/servo/servo_rudder.c",
    "shared/servo/servo_str.c",
    "shared/servo/servo_report.c",
    "shared/servo/servo_limrun.c",
    "shared/servo/servo_limrun_prog.c",
    "shared/servo/servo_limrun_report.c",
    "shared/servo/servo_gap.c",
    "shared/servo/servo_angle.c",
    "shared/servo/servo_rudder_auto.c",
    "shared/servo/servo_rudder_auto_prog.c",
    "shared/servo/servo_rudder_auto_report.c",
    "shared/servo/servo_rudder_auto_verify.c",
    "shared/servo/servo_rudder_auto_search.c",
    "shared/servo/servo_ramp.c",
    "shared/servo/servo_ask.c",
    "shared/servo/servo_rudder_auto_range.c",
    "shared/servo/servo_settle.c",
    "shared/servo/servo_limrun_family.c",
    "shared/servo/servo_limrun_rows.c",
    "shared/servo/servo_start_seq.c",
    "protocols/openyge/openyge_frame.c",
    "protocols/openyge/openyge_status.c",
    "protocols/openyge/openyge_params.c",
    "protocols/openyge/openyge_map.c",
    "protocols/openyge/openyge_guard.c",
    "protocols/openyge/openyge_pio.c",
    "protocols/openyge/openyge_session.c",
    "protocols/openyge/openyge_file.c",
    "shared/esc/esc_json.c",
    "shared/esc/esc_json_lex.c",
    "shared/esc/esc_registry.c",
    "shared/esc/esc_stick.c",
    "shared/esc/esc_stick_rules.c",
    "shared/esc/esc_det.c",
    "shared/esc/esc_stick_read.c",
    "shared/esc/esc_sim.c",
    "shared/servo/servo_sim.c",
    "protocols/sbus/sbus.c",
    "protocols/sumd/sumd.c",
    "protocols/crsf/crsf.c",
    "protocols/exbus/exbus.c",
    "protocols/rxuart/rxu_cfg.c",
    "protocols/rxuart/rxu_ring.c",
    "protocols/rxuart/rxu_burst.c",
    "protocols/rxuart/rxu_edge.c",
    "protocols/rxuart/rxu_block.c",
    "protocols/dshot/dshot_frame.c",
    "protocols/dshot/dshot_telem.c",
    "protocols/dshot/dshot_edt.c",
    "protocols/ppm/ppm.c",
    "protocols/ppmin/ppmin.c",
    "protocols/kst/kst_wire.c",
    "protocols/kst/kst_reg.c",
    "protocols/kst/kst_limits.c",
    "protocols/kst/kst_plan.c",
    "protocols/kst/kst_session.c",
    "protocols/kst/kst_pio.c",
    "protocols/kst/kst_file.c",
    "protocols/hitec/hitec_wire.c",
    "protocols/hitec/hitec_pio.c",
    "protocols/hitec/hitec_pre.c",
    "protocols/hitec/hitec_reg.c",
    "protocols/hitec/hitec_session.c",
    "protocols/hitec/hitec_live.c",
    "protocols/escwire/ew_wire.c",
    "protocols/escwire/ew_pio.c",
    "protocols/escwire/ew_a.c",
    "protocols/escwire/ew_guard.c",
    "protocols/escwire/ew_id.c",
    "protocols/escwire/ew_map.c",
    "protocols/escwire/ew_session.c",
    "protocols/escwire/ew_session_text.c",
    "protocols/escwire/ew_text.c",
    "protocols/escwire/ew_file.c",
    "protocols/escwire/ew_file_read.c",
    "protocols/escwire/ew_file_load.c",
    "protocols/hc05/hc05.c",
    "protocols/hc05/hc05_line.c",
    "protocols/bleuart/bleuart.c",
    "protocols/bleuart/bleuart_adv.c",
    "protocols/bleuart/bleuart_hub.c",
    "protocols/i2c_txq/i2c_txq.c",
    "protocols/witmotion/witmotion.c",
    "protocols/rcnode/rcnode.c",
    "protocols/rcnode/rcnode_win.c",
    "protocols/rcnode/rcnode_adv.c",
    "protocols/rcnode/rcnode_cfg.c",
    "protocols/rcnode/rcnode_ang.c",
    "protocols/rcnode/rcnode_srv.c",
    "protocols/rcnode/rcnode_tun.c",
    "protocols/rcnode/rcnode_sub.c",
    "protocols/bleota/bleota.c",
    "protocols/bleota/bleota_dev.c",
    "protocols/dialknob/dialknob.c",
    "protocols/dialknob/dk_track.c",
    "protocols/dialknob/dk_face.c",
    "protocols/supvan/lzlit.c",
    "protocols/supvan/supvan_frame.c",
    "protocols/supvan/supvan_page.c",
    "protocols/supvan/supvan_job.c",
    "protocols/prnengine/prn_parse.c",
    "protocols/prnengine/prn_parse_img.c",
    "protocols/prnengine/prn_parse_ext.c",
    "protocols/prnengine/prn_check.c",
    "protocols/prnengine/prn_match.c",
    "protocols/prnengine/prn_tmpl.c",
    "protocols/prnengine/prn_image.c",
    "protocols/prnengine/prn_job.c",
    "protocols/tps55285/tps55285_codec.c",
    "protocols/tps55285/tps55285_target.c",
    "protocols/tps55285/tps55285_i2c.c",
    "shared/rsn9/rsn9_glue.c",
    "shared/rsn9/rsn9_kv.c",
    "shared/rsn9/rsn9_parts.c",
    "shared/rsn9/rsn9_power.c",
    "shared/rsn9/rsn9_prog.c",
    "shared/rsn9/rsn9_rail.c",
    "protocols/mcp4728/mcp4728.c",
    "shared/logfile/servo_store.c",
    "shared/outputs/kst_port.c",
    "shared/outputs/hitec_port.c",
    "shared/outputs/esc_port.c",
    "shared/outputs/console_tunnel.c",
    "shared/outputs/esc_console.c",
    "shared/outputs/yge_port.c",
    "shared/outputs/rx_port.c",
    "shared/outputs/rx_frames.c",
    "shared/outputs/rx_frame_page.c",
    "shared/outputs/rx_pass.c",
    "shared/outputs/outputs_fed.c",
    "shared/outputs/sbus_page.c",
    "shared/outputs/sbus_link.c",
    "shared/outputs/yge_console.c",
    "shared/outputs/page_console.c",
    "shared/outputs/prog_port.c",
    "shared/bench/kst_link.c",
    "shared/bench/esc_link.c",
    "shared/bench/esc_prog.c",
    "shared/bench/esc_prog_file.c",
    "shared/bench/esc_card.c",
    "shared/bench/yge_link.c",
    "shared/bench/rx_link.c",
    "shared/bench/rx_pass_link.c",
    "shared/bench/start_clear.c",
    "shared/bench/rx_frame_link.c",
    "shared/rxbus/rxbus.c",
    "shared/bench/rxbus_auto.c",
    "shared/rxbus/rxbus_sbus.c",
    "shared/rxbus/rxbus_sumd.c",
    "shared/rxbus/rxbus_crsf.c",
    "shared/rxbus/rxbus_exbus.c",
    "shared/rxbus/rxbus_ppm.c",
    "shared/rxbus/rxbus_set.c",
    "shared/ui/rx_auto.c",
    "shared/bench/yge_prog.c",
    "shared/bench/yge_prog_file.c",
    "shared/bench/yge_card.c",
    "shared/ui/yge_panel.c",
    "shared/ui/yge_panel_edit.c",
    "shared/ui/yge_panel_touch.c",
    "shared/ui/yge_panel_draw.c",
    "shared/ui/yge_panel_text.c",
    "shared/ui/esc_wire_edit.c",
    "shared/ui/esc_wire_touch.c",
    "shared/ui/esc_wire_draw.c",
    "shared/ui/esc_wire_text.c",
    "shared/ui/esc_wire_help.c",
    "shared/bench/hitec_link.c",
    "shared/bench/hitec_prog.c",
    "shared/bench/hitec_prog_write.c",
    "shared/bench/hitec_prog_file.c",
    "shared/bench/hitec_prog_run.c",
    "shared/bench/hitec_move.c",
    "shared/bench/hitec_prog_end.c",
    "shared/bench/hitec_prog_unit.c",
    "shared/bench/hitec_card.c",
    "shared/bench/hitec_card_run.c",
    "shared/bench/kst_prog.c",
    "shared/bench/kst_prog_card.c",
    "shared/bench/kst_prog_file.c",
    "shared/bench/kst_card.c",
    "shared/bench/prog_link.c",
    "shared/can/can_timing.c",
    "shared/can/can_selftest.c",
    "shared/can/mcp2515.c",
    "shared/can/can_txq.c",
    "shared/can/can_watch.c",
    "shared/link/link_bringup.c",
    "shared/link/link_can.c",
    "shared/link/link_uart.c",
    "shared/link/link_uart_dev.c",
    "shared/link/link_crc.c",
    "shared/link/link_crc32.c",
    "shared/link/link_dev.c",
    "shared/link/link_gate.c",
    "shared/link/link_host.c",
    "shared/link/link_artxfer.c",
    "shared/link/link_drawing.c",
    "shared/link/link_control.c",
    "shared/link/console_relay.c",
    "shared/link/link_port.c",
    "shared/link/link_pw_names.c",
    "shared/link/link_sha256.c",
    "shared/link/link_update_image.c",
    "shared/link/link_update_dev.c",
    "shared/link/link_update_host.c",
    "shared/artwork/art_store.c",
    "shared/artwork/art_fetch.c",
    "shared/bench/bench_state.c",
    "shared/outputs/outputs.c",
    "shared/outputs/outputs_pages.c",
    "shared/outputs/out_bind.c",
    "shared/outputs/out_bind_copy.c",
    "shared/outputs/out_bind_take.c",
    "shared/outputs/board_fix.c",
    "shared/outputs/rbmod_order.c",
    "shared/outputs/chip_gate.c",
    "shared/outputs/power_page.c",
    "shared/outputs/prog_rail.c",
    "shared/outputs/rail_bind.c",
    "shared/outputs/rsn_pio.c",
    "shared/outputs/out_pwm_map.c",
    "shared/outputs/servo_page.c",
    "shared/outputs/supply_page.c",
    "shared/outputs/prog_supply.c",
    "shared/outputs/out_store_map.c",
    "shared/outputs/out_store_range.c",
    "shared/outputs/out_store_rec.c",
    "shared/outputs/out_store_verify.c",
    "shared/outputs/out_store_run.c",
    "shared/outputs/out_stage.c",
    "shared/outputs/out_render.c",
    "shared/outputs/bind_link.c",
    "shared/outputs/servo_cmd.c",
    "shared/outputs/servo_link.c",
    "shared/outputs/sense_page.c",
    "shared/outputs/sense_map.c",
    "shared/outputs/sense_limit.c",
    "shared/outputs/tone_page.c",
    "shared/outputs/pass_page.c",
    "shared/outputs/la_page.c",
    "shared/outputs/la_page_run.c",
    "shared/outputs/la_xfer.c",
    "shared/bench/telemetry_sim.c",
    "shared/bench/supply.c",
    "protocols/pdmini/pdmini.c",
    "protocols/pdmini/pdmini_codec.c",
    "protocols/pdmini/pdmini_jobs.c",
    "shared/bench/supply_link.c",
    "shared/bench/prog_supply_link.c",
    "shared/bench/sense_link.c",
    "shared/bench/sense_link_view.c",
    "shared/bench/sense_map_link.c",
    "shared/bench/sense_win_link.c",
    "shared/bench/sense_limit_link.c",
    "shared/bench/servo_source.c",
    "shared/bench/tone_link.c",
    "shared/bench/status_poll.c",
    "shared/bench/far_stop.c",
    "shared/bench/endpoints_link.c",
    "shared/bench/hitec_rx_link.c",
    "shared/bench/knob.c",
    "shared/bench/panel_i2c.c",
    "shared/bench/log_writer.c",
    "shared/bench/log_cols.c",
    "shared/bench/log_node.c",
    "shared/bench/log_cadence.c",
    "shared/bench/perf_watch.c",
    "shared/bench/pass_stats.c",
    "shared/vibe/vibe_demod.c",
    "shared/vibe/vibe_edge.c",
    "shared/vibe/vibe_frame.c",
    "shared/vibe/vibe_solve.c",
    "shared/vibe/vibe_three.c",
    "shared/vibe/vibe_clock.c",
    "shared/vibe/vibe_peak.c",
    "shared/vibe/vibe_dig.c",
    "shared/ledstrip/ledstrip.c",
    "shared/ledstrip/ledstrip_cap.c",
    "shared/dial/dial_scene.c",
    "shared/dial/dial_draw.c",
    "shared/dial/dial_text.c",
    "shared/dial/dial_button.c",
    "shared/dial/dk518_boot.c",
    "shared/dial/dk518_draw.c",
    "shared/dial/nui_frame.c",
    "shared/dial/nui_draw.c",
    "shared/dial/nui_build.c",
    "shared/ncore/ncore_latch.c",
    "shared/ncore/ncore_led.c",
    "shared/ncore/ncore_policy.c",
    "shared/ncore/ncore_role.c",
    "shared/ncore/ncore_store.c",
    "shared/bench/report_lines.c",
    "shared/bench/report_steps.c",
    "shared/bench/imu.c",
    "shared/bench/hinge.c",
    "shared/bench/acc_cal.c",
    "shared/sense/sense_bus.c",
    "shared/sense/ina228.c",
    "shared/sense/ina3221.c",
    "shared/sense/as5600.c",
    "shared/sense/sense_sched.c",
    "shared/sense/sense_sched_cap.c",
    "shared/sense/sense_i3221_cfg.c",
    "shared/sense/sense_svc.c",
    "shared/sense/sense_trace_feed.c",
    "shared/sense/sense_trace.c",
    "shared/sense/sense_txq.c",
    "shared/sense/tmp1075.c",
    "shared/sense/adxl345.c",
    "shared/sense/qmi8658.c",
    "shared/sense/tca9554.c",
    "protocols/phase_tap/tone.c",
    "protocols/phase_tap/edge_ring.c",
    "protocols/phase_tap/tone_svc.c",
    "protocols/passthru/pass_decode.c",
    "protocols/passthru/pass_ring.c",
    "protocols/la/la_cfg.c",
    "protocols/la/la_uart.c",
    "protocols/la/la_trig.c",
    "protocols/la/la_run.c",
    "protocols/la/la_con.c",
    "shared/fwupdate/fw_sha256.c",
    "shared/fwupdate/fw_version.c",
    "shared/fwupdate/fw_image.c",
    "shared/fwupdate/fw_upload.c",
    "shared/fwupdate/fw_release.c",
    "shared/fwupdate/fw_install.c",
    "shared/fwupdate/fw_carrier.c",
    "shared/fwupdate/fw_boot.c",
    "shared/fwupdate/fw_run.c",
    "shared/fwupdate/fw_trial.c",
    "shared/fwupdate/fw_c6.c",
    "shared/fwupdate/fw_slots.c",
    "shared/fwupdate/fw_sig.c",
    "shared/fwupdate/fw_sign.c",
    "shared/devupd/devupd.c",
    "shared/devupd/devupd_client.c",
    "shared/devupd/devimg.c",
    "shared/devupd/devimg_roles.c",
    "shared/prnfiles/prn_bundle.c",
    "shared/prnfiles/prn_bundle_apply.c",
    "shared/plane/plane.c",
    "shared/plane/plane_file.c",
    "shared/plane/plane_store.c",
    "shared/plane/plane_batch.c",
    "shared/plane/plane_batch_file.c",
    "shared/webaccess/wa_session.c",
    "shared/webaccess/wa_fetch.c",
    "shared/webaccess/wa_text.c",
    "shared/webaccess/wa_walk.c",
    "shared/webaccess/wa_send.c",
    "shared/webaccess/wa_zip.c",
    "shared/webaccess/wa_page.c",
    "shared/webaccess/wa_mdns.c",
    "shared/webaccess/wa_guard.c",
    "shared/webaccess/wa_api.c",
    "shared/webaccess/wa_api_write.c",
    "shared/webaccess/wa_app.c",
    "shared/la_sr/la_sr.c",
    "shared/la_sr/la_sr_cap.c",
    "shared/la_sr/la_save.c",
    "shared/la_sr/la_get.c",
    "shared/clock/wall_clock.c",
    "shared/scanner/scan_line.c",
    "shared/scanner/gm861.c",
    "shared/scanner/scan_port.c",
]

# Sources under shared/ that are tables and hold no function: gcc gives them
# no counter, so there is nothing to measure.  Anything else under shared/
# or protocols/ that is missing from TRACKED is an omission, not a decision
# -- see
# completeness().
DATA_ONLY = {
    "protocols/escwire/ew_map_s.c",
    "protocols/escwire/ew_map_bj.c",
    "protocols/escwire/ew_map_am.c",
    "protocols/escwire/ew_map_e32.c",
    # The LA's pin tables of the three IOmcu boards.
    "protocols/la/la_board.c",
    # The ABOUT screen's table and notices, written by tools/gen_licenses.py.
    "shared/ui/about_gen.c",
    # Glyph bitmaps written by tools/gen_font.py.
    "shared/gfx/gfx_font8x16.c",
    "shared/gfx/gfx_font16x28.c",
    "shared/gfx/gfx_font_num24x30.c",
    "shared/gfx/gfx_font10x20.c",
    "shared/gfx/gfx_font12x24.c",
    "shared/gfx/gfx_font6x12.c",
    "shared/gfx/gfx_font20x36.c",
    "shared/gfx/gfx_font_num32x44.c",
    # The scanner's setup code written by tools/gen_scanner_codes.py.
    "shared/scanner/scanner_codes.c",
    # The LED strip's colour ramp written by tools/gen_ledstrip_ramp.py.
    "shared/ledstrip/ledstrip_ramp.c",
    # The Dial's ring tables written by tools/gen_dial_rings.py.
    "shared/dial/dial_rings.c",
    # The cats' drawings written by tools/gen_cats.py.
    "shared/ui/ui_cats_art.c",
    # The ESC profile tables written by tools/gen_esc_profiles.py.
    "shared/esc/esc_profiles_gen.c",
    # The built-in printer files written by tools/gen_printer_builtin.py.
    "protocols/prnengine/prn_builtin_gen.c",
    # The rbmod carrier's pin catalogue and role table.
    "shared/outputs/out_board_rbmod.c",
    # The remote servo node's pin catalogue and role table.
    "shared/outputs/out_board_rsn.c",
    # The rsn9 carrier's pin catalogue and role table.
    "shared/outputs/out_board_rsn9.c",
    # The Wi-Fi page's file manager as C strings, by tools/gen_web_blob.py.
    "shared/webaccess/wa_web_blob.c",
    # The settings' schema, one row per setting.
    "shared/settings/settings_schema.c",
}

# Below this, CI fails.  Raise it when the suite gets better; never lower it
# to make a red build go green.
MIN_TOTAL_COVERAGE = 94.0

# No single file may fall far below the whole: a healthy total can hide a file
# that is barely tested, so each tracked file carries its own floor.  It is
# lower than the total because its purpose is to catch a hole, not to demand
# every file match the best.  Raise it as the suite improves.
MIN_FILE_COVERAGE = 85.0

# How far the whole percent in the READMEs may be from the measured total, in
# percentage points.  The figure is rounded to the nearest percent, so a figure
# just written stays valid for a move of at least half a point either way.
README_TOLERANCE = 1.0

# Parallel jobs of the build and of ctest.  The test programs add to shared
# .gcda files; libgcov locks each file while it merges its counts.
JOBS = "4"

# The lines shown of a failed command's output: ctest names the failed tests
# in its last ones.
FAIL_LINES = 60

LINES_RE = re.compile(r"Lines executed:([0-9.]+)% of (\d+)")


def run(cmd: list[str], **kw) -> subprocess.CompletedProcess:
    """Run @p cmd, capture its output and raise when it fails.

    The end of a failed command's output goes to stderr first: without it
    the log of the CI job names no failed test.
    """
    done = subprocess.run(cmd, check=False, cwd=kw.pop("cwd", REPO),
                          capture_output=True, text=True, **kw)
    if done.returncode != 0:
        text = (done.stdout or "") + (done.stderr or "")
        print("\n".join(text.splitlines()[-FAIL_LINES:]), file=sys.stderr)
        done.check_returncode()
    return done


def require(tool: str) -> str:
    """The path of @p tool on PATH; exits when it is missing."""
    path = shutil.which(tool)
    if not path:
        sys.exit(f"required tool not found on PATH: {tool}")
    return path


def build_and_run() -> None:
    """Build the suite with coverage instrumentation and run ctest."""
    require("cmake")
    require("gcov")
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    run(["cmake", "-S", str(TEST_DIR), "-B", str(BUILD_DIR),
         "-DENABLE_COVERAGE=ON", "-DCMAKE_BUILD_TYPE=Debug"])
    run(["cmake", "--build", str(BUILD_DIR), "-j", JOBS])
    run(["ctest", "-j", JOBS, "--output-on-failure"], cwd=BUILD_DIR)


def library_sources() -> list[str]:
    """Every C file under shared/ and every protocol core's C file.

    The protocol cores are under protocols/; the paths are spelled as TRACKED
    spells them.
    """
    cores = [p for p in PROTOCOLS.rglob("*.c")
             if PIN_DRIVER not in p.relative_to(PROTOCOLS).parts]
    return sorted(p.relative_to(REPO).as_posix()
                  for p in [*SHARED.rglob("*.c"), *cores])


def build_files(suffix: str) -> dict[str, pathlib.Path]:
    """Source basename -> its .gcno or .gcda in the build.

    CMake mangles object paths, so a file is found by basename; only the
    libraries are instrumented, so a test file has neither.
    """
    return {p.name[: -len(suffix)]: p
            for p in sorted(BUILD_DIR.rglob("*" + suffix))}


def holds_code(gcno: pathlib.Path) -> bool:
    """Whether the translation unit behind @p gcno has a function."""
    proc = subprocess.run(["gcov", "-n", gcno.name], cwd=gcno.parent,
                          capture_output=True, text=True)
    return LINES_RE.search(proc.stdout) is not None


def completeness(sources: list[str], tracked: list[str],
                 data_only: set[str], compiled: set[str],
                 counted: set[str], with_code: set[str]) -> list[str]:
    """What keeps the measurement from covering every source.

    One line per problem.  @p compiled, @p counted and @p with_code are
    basenames: the sources with a .gcno, with a .gcda, and the DATA_ONLY ones
    whose .gcno holds a function.

    measure() looks only at TRACKED, so a file missing from it is absent
    from the total and from the floors.
    """
    problems = []
    names = [pathlib.Path(rel).name for rel in sources]
    for name in sorted({n for n in names if names.count(n) > 1}):
        problems.append("two sources under shared/ and protocols/ are "
                        f"named {name}; the build's counters are found by "
                        "that name")
    for rel in sorted(set(tracked) & data_only):
        problems.append(f"{rel} is in TRACKED and in DATA_ONLY")
    for rel in sorted((set(tracked) | data_only) - set(sources)):
        problems.append(f"{rel} is listed in tools/coverage.py and is not "
                        "under shared/ or protocols/")
    for rel in sources:
        name = pathlib.Path(rel).name
        if rel not in tracked and rel not in data_only:
            problems.append(
                f"{rel} is in neither TRACKED nor DATA_ONLY in "
                "tools/coverage.py, so it counts towards neither the total "
                "nor a floor")
        elif name not in compiled:
            problems.append(f"{rel} is not compiled into the host suite: "
                            "the build has no .gcno for it")
        elif rel in data_only and name in with_code:
            problems.append(f"{rel} is in DATA_ONLY and holds a function; "
                            "move it to TRACKED")
        elif rel in tracked and name not in counted:
            problems.append(f"{rel} has no counters: no test links code "
                            "from it, and it is measured at 0%")
    return problems


def measure() -> dict[str, dict[str, float]]:
    """Line coverage per tracked file: {path: {lines, covered, percent}}."""
    results: dict[str, dict[str, float]] = {}
    notes, data = build_files(".gcno"), build_files(".gcda")

    for rel in TRACKED:
        src = REPO / rel
        # A source no test links has no .gcda; its .gcno alone gives the
        # line count, none of them run.
        gcda = data.get(src.name, notes.get(src.name))
        if gcda is None:
            sys.exit(f"no {src.name}.gcno under {BUILD_DIR}; "
                     "was the suite built and run?")
        proc = subprocess.run(
            ["gcov", gcda.name],
            cwd=gcda.parent, capture_output=True, text=True,
        )
        # gcov prints one "File '...'" / "Lines executed:..." pair per source
        # it touched; pick out the requested one.
        blocks = proc.stdout.split("File '")
        for block in blocks[1:]:
            name, _, rest = block.partition("'")
            if pathlib.Path(name).resolve() != src.resolve():
                continue
            m = LINES_RE.search(rest)
            if not m:
                continue
            pct = float(m.group(1))
            total = int(m.group(2))
            results[rel] = {
                "percent": pct,
                "lines": total,
                "covered": round(total * pct / 100.0),
            }
            break
        else:
            sys.exit(f"gcov produced no data for {rel}\n"
                     f"{proc.stdout}\n{proc.stderr}")

    return results


def tracked_mismatch(results: dict[str, dict[str, float]]) -> list[str]:
    """Name the files the raw numbers and the TRACKED list disagree on.

    Args:
        results: The "files" object of a coverage JSON file.

    Returns:
        One message per file in one and not in the other; empty when the
        numbers cover exactly TRACKED.
    """
    out = [f"{rel} is in TRACKED and not in the numbers"
           for rel in TRACKED if rel not in results]
    out += [f"{rel} is in the numbers and not in TRACKED"
            for rel in results if rel not in TRACKED]
    return out


def total_percent(results: dict[str, dict[str, float]]) -> float:
    """The covered share of every line in @p results, in percent."""
    lines = sum(int(r["lines"]) for r in results.values())
    covered = sum(int(r["covered"]) for r in results.values())
    return (100.0 * covered / lines) if lines else 0.0


def render(results: dict[str, dict[str, float]]) -> str:
    """The Markdown table of @p results, the total first."""
    rows = ["## Host suite line coverage",
            "",
            f"Floors: {MIN_TOTAL_COVERAGE:.0f}% in total, "
            f"{MIN_FILE_COVERAGE:.0f}% in every file.",
            "",
            "| File | Lines | Covered | Coverage |",
            "| --- | ---: | ---: | ---: |",
            "| **total** | **%d** | **%d** | **%.1f%%** |"
            % (sum(int(r["lines"]) for r in results.values()),
               sum(int(r["covered"]) for r in results.values()),
               total_percent(results))]
    for rel in TRACKED:
        r = results[rel]
        rows.append("| `%s` | %d | %d | %.1f%% |"
                    % (rel, int(r["lines"]), int(r["covered"]), r["percent"]))
    return "\n".join(rows) + "\n"


def render_readme(percent: int, lang: str) -> str:
    """The text the README of @p lang carries for @p percent.

    The figure, the two floors and where the table per file is.
    """
    if lang == "de":
        text = ("Zeilenabdeckung von `shared/` und `protocols/` durch die "
                "Host-Suite: **%d%%**. CI schlägt unter %d%% gesamt oder "
                "unter %d%% in einer Datei fehl, und wenn diese Zahl um mehr "
                "als %d Prozentpunkt von der Messung abweicht. Die Tabelle "
                "je Datei steht in der Zusammenfassung jedes CI-Laufs und in "
                "seinem Artefakt `coverage`.")
    else:
        text = ("Host-suite line coverage of `shared/` and `protocols/`: "
                "**%d%%**. CI fails below %d%% in total or below %d%% in any "
                "file, and when this figure is more than %d percentage point "
                "from the measurement. The table per file is in the summary "
                "of each CI run and in its `coverage` artifact.")
    return "\n" + text % (percent, MIN_TOTAL_COVERAGE, MIN_FILE_COVERAGE,
                          README_TOLERANCE) + "\n"


def block(text: str, what: str) -> str:
    """The part of @p text between the markers; exits when one is missing."""
    if START not in text or END not in text:
        sys.exit(f"{what} is missing the {START} / {END} markers")
    return text.split(START)[1].split(END)[0]


def splice(text: str, body: str, what: str) -> str:
    """@p text with the part between the markers set to @p body."""
    block(text, what)
    return text.split(START)[0] + START + body + END + text.split(END)[1]


STATED_RE = re.compile(r"\*\*(\d+)%\*\*")


def readme_problem(text: str, lang: str, total: float, what: str
                   ) -> str | None:
    """What is wrong with the figure in a README, or None.

    @param text the text of the README
    @param lang its language, "en" or "de"
    @param total the measured total, in percent
    @param what the README's name, for the message
    @return one line, or None when the text is the one render_readme()
            writes and its figure is within README_TOLERANCE of @p total
    """
    body = block(text, what)
    stated = STATED_RE.search(body)
    if stated is None:
        return f"{what} states no coverage in whole percent"
    percent = int(stated.group(1))
    if body != render_readme(percent, lang):
        return (f"{what}'s coverage text is not the one tools/coverage.py "
                "writes")
    if abs(total - percent) > README_TOLERANCE:
        return (f"{what} states {percent}% coverage; {total:.2f}% is "
                f"measured, more than {README_TOLERANCE:.0f} percentage point "
                "away")
    return None


def main() -> int:
    """Measure or read the coverage, then write or check the figures."""
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true",
                    help="write no README; fail when a README figure is more "
                         f"than {README_TOLERANCE:.0f} percentage point from "
                         "the measurement")
    ap.add_argument("--json", type=pathlib.Path,
                    help="also write the measurement data to this file")
    ap.add_argument("--table", type=pathlib.Path,
                    help="also write the table per file to this file, as "
                         "Markdown")
    ap.add_argument("--skip-build", action="store_true",
                    help="reuse an existing instrumented build")
    ap.add_argument("--from-json", type=pathlib.Path,
                    help="take the --json measurement data (CI coverage "
                         "artifact) without measuring again")
    args = ap.parse_args()

    if args.from_json:
        results = json.loads(args.from_json.read_text())["files"]
        incomplete = tracked_mismatch(results)
    else:
        if not args.skip_build:
            build_and_run()
        notes, data = build_files(".gcno"), build_files(".gcda")
        incomplete = completeness(
            library_sources(), TRACKED, DATA_ONLY, set(notes), set(data),
            {pathlib.Path(rel).name for rel in DATA_ONLY
             if pathlib.Path(rel).name in notes
             and holds_code(notes[pathlib.Path(rel).name])})
        results = measure()
    total_pct = total_percent(results)

    if args.json:
        args.json.write_text(json.dumps(
            {"files": results, "total_percent": round(total_pct, 2)},
            indent=2) + "\n")
    if args.table:
        args.table.write_text(render(results), encoding="utf-8")

    failed = False
    for line in incomplete:
        print(line, file=sys.stderr)
        failed = True

    stale = False
    for lang, path in READMES.items():
        original = path.read_text(encoding="utf-8")
        if args.check:
            problem = readme_problem(original, lang, total_pct, path.name)
            print(problem or f"{path.name} coverage figure is current",
                  file=sys.stderr if problem else sys.stdout)
            stale = stale or problem is not None
        else:
            updated = splice(original, render_readme(round(total_pct), lang),
                             path.name)
            if updated != original:
                path.write_text(updated, encoding="utf-8")
            print(f"updated {path.relative_to(REPO)}")
    if stale:
        print("run tools/coverage.py --from-json on the coverage.json of this "
              "CI run's coverage artifact and commit the READMEs",
              file=sys.stderr)
        failed = True

    print(f"total line coverage: {total_pct:.1f}% "
          f"(floor {MIN_TOTAL_COVERAGE:.1f}%)")
    if total_pct < MIN_TOTAL_COVERAGE:
        print("coverage below the floor", file=sys.stderr)
        failed = True

    for rel in TRACKED:
        pct = results[rel]["percent"]
        if pct < MIN_FILE_COVERAGE:
            print(f"{rel} at {pct:.1f}% is below the per-file floor "
                  f"of {MIN_FILE_COVERAGE:.1f}%", file=sys.stderr)
            failed = True

    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
