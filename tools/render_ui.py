#!/usr/bin/env python3
"""Render every screen on the host and save it as a PNG image.

A PNG (Portable Network Graphics) image is written for each screen.

The UI (user interface) code has no ESP-IDF (Espressif Internet-of-Things
Development Framework) dependency, so the host build links the rasteriser,
the fonts and the layout code the panel runs.  The output is what the display
shows.

    python3 tools/render_ui.py                   # every screen into docs/img/
    python3 tools/render_ui.py overview -o /tmp/overview.png --lang en
    python3 tools/render_ui.py --check           # the committed images match
    python3 tools/render_ui.py --fit             # every string fits

Every screen is rendered in English into docs/img/ and in German into
docs/img/de/.  --fit builds the renderer with GFX_TEXT_TRACE, draws every
view and every FIT_ONLY view in both languages and fails when a string is
wider than its box, is cut at the edge of the area it is drawn in, runs past
the shape it is printed on, overlaps another string, is painted over by a
fill drawn after it, or lies under a badge of the screen guide.
The English overflows in KNOWN_OVERFLOWS are listed and do not fail; one of
them that no longer overflows fails until it is taken off the list.

SPDX-License-Identifier: MIT
"""

from __future__ import annotations

import argparse
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

import gen_cats
import ui_sources

REPO = pathlib.Path(__file__).resolve().parent.parent

# The flags of the libraries in test/host/CMakeLists.txt, with -Werror: a
# warning in the renderer or in the code it links fails the build.
STRICT = ["-Wall", "-Wextra", "-Werror", "-Wshadow", "-Wconversion",
          "-Wno-sign-conversion"]

# No fused multiply-add: a compiler whose default target has FMA (Ubuntu
# 26.04's gcc builds for x86-64-v3) rounds a * b + c once instead of twice,
# which moves a pixel at the edge of an arc or a plot line.  The committed
# images are those of separate multiply and add.
FP_FLAGS = ["-ffp-contract=off"]

# The screens (ui_sources.py), the renderer, and what only its views
# drive: the KST and the Hitec programmers' link modules, the IOmcu's
# ports and the wire under them.
SOURCES = [
    "test/host/render_screen.c",
    "test/host/render_shot.c",
    "test/host/servo_sim.c",
    *ui_sources.SOURCES,
    "shared/bench/kst_link.c",
    "shared/outputs/kst_port.c",
    # kst_rig.h can run the port on the PROG_SUPPLY page.
    "shared/outputs/prog_supply.c",
    "shared/link/link_dev.c",
    "shared/link/link_gate.c",
    "protocols/kst/kst_session.c",
    "protocols/kst/kst_wire.c",
    "test/host/render_hitec.c",
    "test/host/render_esc_wire.c",
    # Programming for YGE ESCs: the session fed by hand.
    "test/host/render_yge.c",
    # The screen guide's views: opened and turned by taps.
    "test/host/render_help.c",
    # SERVO's RUDDER task: its tab tapped, the angle fed, ZERO taken.
    "test/host/render_rudder.c",
    # The beginner's pages on SWEEP, TEST, LIMIT RUN and RUDDER.
    "test/host/render_servo_pages.c",
    # OUTPUTS' question card: a held pin tapped on the board and the grid.
    "test/host/render_outputs.c",
    # The Bluetooth IMU: its screen handed a view, SCAN tapped; SENSORS on
    # the IMU entry.
    "test/host/render_imu.c",
    # The QR scanner: SETUP > SENSORS > SCANNER handed a view, SETUP CODE.
    "test/host/render_scanner.c",
    # A telemetry sensor: SETUP > SENSORS > BUS SENSOR and MOTOR & ESC.
    "test/host/render_bustel.c",
    # IOMCU: the panel's view of the IOmcu handed in.
    "test/host/render_iomcu.c",
    # SERVO NODE: the node's view handed in, a tab or a level tapped.
    "test/host/render_srvn.c",
    "test/host/render_srvn_test.c",
    "test/host/render_srvn_bus.c",
    # ABOUT: the IOmcu's version named, the column scrolled.
    "test/host/render_about.c",
    # The label printer: SETUP > WIRELESS > PRINTER handed a view, SEARCH.
    "test/host/render_printer.c",
    # The settings backup: its files on a folder in memory, the driver's
    # requests run between frames.
    "test/host/render_sbk.c",
    # FORMAT CARD: a card in memory behind its host card task.
    "test/host/render_fmt.c",
    # PLANE: its card in memory, every pose taps.
    "test/host/render_plane.c",
    "test/host/render_plane_batch.c",
    "test/host/render_plane_fine.c",
    "test/host/servo_limit_state.c",
    "test/host/render_plane_file.c",
    "test/host/render_plane_sum.c",
    # UPDATES' steps: the views handed in, SKIP tapped.
    "test/host/render_upd_wiz.c",
    "shared/bench/hitec_link.c",
    "shared/outputs/hitec_port.c",
    # The Hitec files' views run their requests on a folder in memory.
    "shared/bench/hitec_card_run.c",
    # FILES' views run its requests on a card in memory, behind the host
    # card task.
    "test/host/render_files.c",
    # SERVO LABEL's rows, SERVO ID's list and TYPE ID's keyboard on a card
    # of 7 labelled servos.
    "test/host/render_servo_label.c",
    "test/host/files_host_io.c",
    "test/host/fm_fake.c",
]

# Every screen gets a committed screenshot; CI (continuous integration)
# checks them all.
# name -> (committed file, screen the renderer knows, theme)
SCREENS = {
    "splash":     ("splash.png",     "splash",     "dark"),
    "overview":   ("overview.png",   "overview",   "dark"),
    # The same menu in the other theme, committed so a palette change that
    # breaks one theme is caught.
    "overview-light": ("overview-light.png", "overview", "light"),
    # The help bubbles of the band's chips over the menu: FAULT with the
    # three bits this release sets, LINK, SAFE, ARMED MOTOR and STOP.
    "band-fault": ("band-fault.png", "overview", "dark"),
    "band-link":  ("band-link.png",  "overview", "dark"),
    # The chip of the receiver's pass-through and its bubble.
    # The 4S LiPo watch's red sign and its box: the pack at 11.9V.
    "band-pack": ("band-pack.png", "overview", "dark"),
    "band-rxpwm": ("band-rxpwm.png", "overview", "dark"),
    # The supply's output on, on every screen, and its bubble.
    "band-supply": ("band-supply.png", "overview", "dark"),
    "band-link-refused": ("band-link-refused.png", "overview", "dark"),
    "band-safe":  ("band-safe.png",  "overview", "dark"),
    # SAFE while a programmer holds PROG PORT 2: the amber chip and its box.
    "band-safe-prog": ("band-safe-prog.png", "overview", "dark"),
    "band-armed": ("band-armed.png", "overview", "dark"),
    # A latched STOP: the button red in its frame, the chip STOP,
    # and the chip's box.
    "band-stop":  ("band-stop.png",  "overview", "dark"),
    # SETUP > PANEL > Hardware stop ON and the heartbeat bit: the red
    # HWSTOP chip in FAULT's place, and its box.
    "band-hwstop": ("band-hwstop.png", "overview", "dark"),
    # A scanned servo: its id's chip left of the others, and its box;
    # -run with a SERVO run ARMED, the chip on the accent, and the notice
    # that refuses another label during the run.
    "band-servo": ("band-servo.png", "overview", "dark"),
    "band-servo-run": ("band-servo-run.png", "overview", "dark"),
    # An alert across the bottom of the menu, with its x.
    "overview-alert": ("overview-alert.png", "overview", "dark"),
    # The menu with the 4S LiPo watch on: the pack's volts on SUPPLY.
    "overview-pack": ("overview-pack.png", "overview", "dark"),
    # The menu with the IOmcu's INA228 OFF and the power node as the pack's
    # source: MOTOR & ESC without the SIMULATED mark.
    "overview-pnode": ("overview-pnode.png", "overview", "dark"),
    # The screen guide over the menu at page 1: the dock on the right, the
    # left two columns of tiles marked.
    "help-overview": ("help-overview.png", "overview", "dark"),
    # The guide over SETUP's tiles, OUTPUTS' board view, LOGS' file list
    # and FILES' panes, each at page 1.
    "help-setup": ("help-setup.png", "setup", "dark"),
    "help-outputs": ("help-outputs.png", "outputs", "dark"),
    "help-logs": ("help-logs.png", "logs", "dark"),
    "help-files": ("help-files.png", "files", "dark"),
    # SERVO's guide at page 1 on LIVE, the dock on the right over the
    # output card; SUPPLY's on LIVE, the output off.
    "help-servo": ("help-servo.png", "servo", "dark"),
    "help-supply": ("help-supply.png", "supply", "dark"),
    # KST's guide at page 1, its session's SERVO tab before CONNECT, the
    # dock on the right over the READY card; WI-FI's with the radio off and
    # UPDATES', each at page 1.
    "help-servo-kst": ("help-servo-kst.png", "servo", "dark"),
    # RECEIVER's guide on CHANNELS of the rbmod carrier, SERVO NODE's on
    # CHANNELS with the node SAFE and its rail off.
    "help-receiver": ("help-receiver.png", "analyser", "dark"),
    "help-servo-node": ("help-servo-node.png", "servo-node", "dark"),
    "help-wifi": ("help-wifi.png", "wifi", "dark"),
    "help-updates": ("help-updates.png", "updates", "dark"),
    # MOTOR & ESC's guide at page 1 on LIVE after a run and ESC STICK's on a
    # profile's page.
    "help-motor": ("help-motor.png", "motor", "dark"),
    "help-motor-stick": ("help-motor-stick.png", "motor", "dark"),
    # The screenshot's popup over the menu, a save under way and a card that
    # was full.
    "shot-popup": ("shot-popup.png", "shot", "dark"),
    "shot-saving": ("shot-saving.png", "shot", "dark"),
    "shot-full": ("shot-full.png", "shot", "dark"),
    "motor":      ("motor.png",      "motor",      "dark"),
    "motor-held": ("motor-held.png", "motor-held", "dark"),
    # RENAME LOG's keyboard over the body after a run, on the label the
    # log carries.
    "motor-logname": ("motor-logname.png", "motor", "dark"),
    # GRAPH left of RENAME LOG after a run, SAFE: the log closed last.
    "motor-graph": ("motor-graph.png", "motor", "dark"),
    # A linked bench before its first run, no pin bound as a motor.
    "motor-idle": ("motor-idle.png", "motor", "dark"),
    # The same bench with PROG PORT 2 as DSHOT300 on GP14 and no pin bound
    # as a motor: TARGET names the port.
    "motor-port": ("motor-port.png", "motor", "dark"),
    # The TABLE pane with an INA228 as BENCH's source, the ESC's own
    # telemetry beside it.
    "motor-table": ("motor-table.png", "motor", "dark"),
    # The same pane while the INA228's current flows backwards, with the
    # hint on the band.
    "motor-table-rev": ("motor-table-rev.png", "motor", "dark"),
    # The BALANCE pane with a balance node linked, both runs of the
    # two-run method taken and the correction solved.
    "motor-balance": ("motor-balance.png", "motor", "dark"),
    # Its step line: no node bound on a SAFE bench; a node, the rotor
    # still (step 1); the baseline taken, stopped for the trial mass
    # (step 3); the trial refused for its rpm; four runs on an 11-blade
    # EDF (step 4); the blade count's keypad on a SAFE bench.
    "motor-balance-nonode": ("motor-balance-nonode.png", "motor", "dark"),
    "motor-balance-step1": ("motor-balance-step1.png", "motor", "dark"),
    "motor-balance-ref": ("motor-balance-ref.png", "motor", "dark"),
    "motor-balance-abort": ("motor-balance-abort.png", "motor", "dark"),
    "motor-balance-edf": ("motor-balance-edf.png", "motor", "dark"),
    # The trial under the limit of the baseline: the bar 12 points over the
    # mark, the figure the throttle sent.
    "motor-balance-limit": ("motor-balance-limit.png", "motor", "dark"),
    "motor-balance-keypad": ("motor-balance-keypad.png", "motor", "dark"),
    # An IOmcu that has refused link frames: the count after the
    # error count in the header strip, with the link up.
    "motor-refused": ("motor-refused.png", "motor", "dark"),
    # SETTINGS: the list the footer opens, ESC / BENCH's rows under PACK,
    # MOTOR and THROTTLE OUTPUT on a SAFE bench after a run, and the keypad
    # of Capacity over it.
    "motor-settings": ("motor-settings.png", "motor", "dark"),
    "motor-settings-keypad": ("motor-settings-keypad.png", "motor", "dark"),
    # The SERVO hub: eight tiles, the footer with SETTINGS.  LIVE's
    # screen: the dial, the output card, the footer with ARM.
    "servo-hub":  ("servo-hub.png",  "servo",      "dark"),
    "servo":      ("servo.png",      "servo",      "dark"),
    # The PORT button's list over the left card: OUTPUTS and PROG PORT 1
    # to 4.
    "servo-port": ("servo-port.png", "servo",      "dark"),
    # The same list with SERVO NODE ON and a board 4 node linked: NODE S1
    # to S9 as 3 x 3 keys right of the local entries.
    "servo-port-node": ("servo-port-node.png", "servo", "dark"),
    # The same bench ARMED: DISARM, the dial live.
    "servo-armed": ("servo-armed.png", "servo", "dark"),
    # The INA3221 as the servo rail's meter: its name over the plot and
    # CH1's windows in the CURRENT row, the line and the plot; and the same
    # with the last window clipped, its current in the warning colour.
    "servo-ina":      ("servo-ina.png",      "servo", "dark"),
    "servo-clipped":  ("servo-clipped.png",  "servo", "dark"),
    # The programming port as the target: the PORT button's line in the
    # warning colour.
    "servo-target":   ("servo-target.png",   "servo", "dark"),
    # The panel's model as the supply: the MODELLED pill on the plot.
    "servo-model":    ("servo-model.png",    "servo", "dark"),
    # The hub's list, the servo profile; SWEEP's list; TEST's and LIMIT
    # RUN's cards and their pages of rows, one level down.
    "servo-settings": ("servo-settings.png", "servo", "dark"),
    # LIVE's list with the output bound as S.BUS FAST: the S.BUS block.
    "servo-sbus-settings": ("servo-sbus-settings.png", "servo", "dark"),
    "servo-label-dut": ("servo-label-dut.png", "servo", "dark"),
    "servo-label-rows": ("servo-label-rows.png", "servo", "dark"),
    "servo-label-pick": ("servo-label-pick.png", "servo", "dark"),
    # SERVO LABEL's PRINT row: the printer bound and idle; a label in
    # SENDING; printed, the row then PRINT AGAIN.
    "servo-label-print": ("servo-label-print.png", "servo", "dark"),
    "servo-label-printing": ("servo-label-printing.png", "servo", "dark"),
    "servo-label-printed": ("servo-label-printed.png", "servo", "dark"),
    # TRIM's keypad, signed: the +/- key, -25us typed.
    "servo-trim-keypad": ("servo-trim-keypad.png", "servo", "dark"),
    "servo-sweep-page": ("servo-sweep-page.png", "servo", "dark"),
    "servo-test":     ("servo-test.png",     "servo", "dark"),
    "servo-test-settings": ("servo-test-settings.png", "servo", "dark"),
    # LIMIT RUN's list on the bench's outputs: MODE, SERVO and SERVO
    # PULSES locked off a PROG PORT.
    "servo-limits":   ("servo-limits.png",   "servo", "dark"),
    # TEST's list at its BROWN-OUT heading.
    "servo-brownout": ("servo-brownout.png", "servo", "dark"),
    "servo-warning":  ("servo-warning.png",  "servo", "dark"),
    "servo-name":     ("servo-name.png",     "servo", "dark"),
    # RUDDER's list with the output encoder on: ENC CENTER from its
    # reading.
    "servo-encoder":  ("servo-encoder.png",  "servo", "dark"),
    # KST's EXPERT MODE page, ON.
    "servo-dut-expert": ("servo-dut-expert.png", "servo", "dark"),
    "servo-hv":       ("servo-hv.png",       "servo", "dark"),
    "servo-run":      ("servo-run.png",      "servo", "dark"),
    "servo-result":   ("servo-result.png",   "servo", "dark"),
    # A run over its holding current's limit: what it failed on.
    "servo-result-fail": ("servo-result-fail.png", "servo", "dark"),
    # A run that read the INA3221's CH1 windows: the meter named in the
    # result box, the line and the plot.
    "servo-result-ina": ("servo-result-ina.png", "servo", "dark"),
    "servo-sweep":    ("servo-sweep.png",    "servo", "dark"),
    # The LIMIT RUN screen (servo_limrun.h) with its READY card and the
    # footer's ARM + START, against the simulated KST servo on the
    # programming port: SAFE with SEARCH+PROG chosen, a run partway, run
    # out to PASS, SEARCH ONLY on the bench's own output, STOP after a write
    # with RESTORE named, RESTORE's list in the programmer after a STOP in a
    # session, and SERVO PULSES at KEEP refused: the servo's 900-2100us
    # outside the bench's 1000-2000us.
    "servo-limrun-ready":   ("servo-limrun-ready.png",   "servo", "dark"),
    # The same screen with no PD mini answering: nothing is written.
    "servo-limrun-nopd":    ("servo-limrun-nopd.png",    "servo", "dark"),
    "servo-limrun":         ("servo-limrun.png",         "servo", "dark"),
    "servo-limrun-pass":    ("servo-limrun-pass.png",    "servo", "dark"),
    "servo-limrun-found":   ("servo-limrun-found.png",   "servo", "dark"),
    "servo-limrun-stopped": ("servo-limrun-stopped.png", "servo", "dark"),
    "servo-limrun-restore": ("servo-limrun-restore.png", "servo", "dark"),
    # The question on an end near the center: one end, both, after the
    # first value written, GO ON, and the card once both were left.
    "servo-limrun-ask":     ("servo-limrun-ask.png",     "servo", "dark"),
    "servo-limrun-ask-two": ("servo-limrun-ask-two.png", "servo", "dark"),
    "servo-limrun-ask-again": ("servo-limrun-ask-again.png", "servo",
                               "dark"),
    "servo-limrun-ask-left": ("servo-limrun-ask-left.png", "servo", "dark"),
    # RESTORE's list of the records of failed runs, and the page of one.
    "servo-limrun-records": ("servo-limrun-records.png", "servo", "dark"),
    "servo-limrun-record":  ("servo-limrun-record.png",  "servo", "dark"),
    "servo-limrun-range":   ("servo-limrun-range.png",   "servo", "dark"),
    # LIMIT RUN's list on PROG PORT with SERVO picked at HITEC D SERIES:
    # D RECEIVE under SERVO, SERVO PULSES locked, KST and Chaservo only.
    "servo-limrun-hitec":   ("servo-limrun-hitec.png",   "servo", "dark"),
    # LIMIT RUN's READY card with its SERVO row tapped: KST/CHASERVO,
    # HITEC D SERIES and HITEC CLASSIC over the left column.
    "servo-limrun-family":  ("servo-limrun-family.png",  "servo", "dark"),
    # The programmer for KST and Chaservo servos over the left card: each
    # tab, each list and each page that asks for a hold, against the
    # simulated servo.
    # The hub's KST and HITEC tiles: live with the port's pin; grey with
    # PORT IN USE while another page holds the port; grey with their
    # reason with no IOmcu answering.
    "servo-hub-nocap": ("servo-hub-nocap.png", "servo", "dark"),
    "servo-hub-busy": ("servo-hub-busy.png", "servo", "dark"),
    # The programmer for Hitec servos over the left card, against the
    # simulated D485HW and HS-5645MG on PROG PORT 1: the SERIES list and
    # MORE before CONNECT, a read under way, each tab of both series, a
    # STOP, LEAVE, a classic servo with no PD mini, and a port another
    # session holds with RELEASE PORT and its outcome.
    "servo-hitec": ("servo-hitec.png", "servo", "dark"),
    "servo-hitec-series": ("servo-hitec-series.png", "servo", "dark"),
    # The READY card's SERIES row tapped: D SERIES and CLASSIC over the
    # left column.
    "servo-hitec-card-series": ("servo-hitec-card-series.png", "servo",
                                "dark"),
    "servo-hitec-more": ("servo-hitec-more.png", "servo", "dark"),
    "servo-hitec-rx": ("servo-hitec-rx.png", "servo", "dark"),
    "servo-hitec-reading": ("servo-hitec-reading.png", "servo", "dark"),
    "servo-hitec-read": ("servo-hitec-read.png", "servo", "dark"),
    "servo-hitec-motion": ("servo-hitec-motion.png", "servo", "dark"),
    "servo-hitec-travel": ("servo-hitec-travel.png", "servo", "dark"),
    "servo-hitec-protect": ("servo-hitec-protect.png", "servo", "dark"),
    "servo-hitec-info": ("servo-hitec-info.png", "servo", "dark"),
    "servo-hitec-stopped": ("servo-hitec-stopped.png", "servo", "dark"),
    "servo-hitec-leave": ("servo-hitec-leave.png", "servo", "dark"),
    "servo-hitec-leave-edits": ("servo-hitec-leave-edits.png", "servo",
                                "dark"),
    "servo-hitec-classic": ("servo-hitec-classic.png", "servo", "dark"),
    "servo-hitec-classic-travel": ("servo-hitec-classic-travel.png", "servo",
                                   "dark"),
    "servo-hitec-classic-protect": ("servo-hitec-classic-protect.png", "servo",
                                    "dark"),
    "servo-hitec-classic-info": ("servo-hitec-classic-info.png", "servo",
                                 "dark"),
    "servo-hitec-classic-leave": ("servo-hitec-classic-leave.png", "servo",
                                  "dark"),
    "servo-hitec-nopd": ("servo-hitec-nopd.png", "servo", "dark"),
    # MOVE SERVO on TRAVEL of the D485HW: its hold page, the loop on with
    # LEFT END followed, a LEFT END beyond the reach, a horn held at a block
    # and its line after the end, and the refusal with no PD mini.
    "servo-hitec-move": ("servo-hitec-move.png", "servo", "dark"),
    "servo-hitec-move-on": ("servo-hitec-move-on.png", "servo", "dark"),
    "servo-hitec-move-reach": ("servo-hitec-move-reach.png", "servo", "dark"),
    "servo-hitec-move-blocked": ("servo-hitec-move-blocked.png", "servo",
                                 "dark"),
    "servo-hitec-move-nopd": ("servo-hitec-move-nopd.png", "servo", "dark"),
    "servo-hitec-move-find": ("servo-hitec-move-find.png", "servo", "dark"),
    "servo-hitec-move-found": ("servo-hitec-move-found.png", "servo",
                               "dark"),
    "servo-hitec-other": ("servo-hitec-other.png", "servo", "dark"),
    "servo-hitec-release": ("servo-hitec-release.png", "servo", "dark"),
    "servo-hitec-released": ("servo-hitec-released.png", "servo", "dark"),
    "servo-hitec-list": ("servo-hitec-list.png", "servo", "dark"),
    "servo-hitec-edit": ("servo-hitec-edit.png", "servo", "dark"),
    "servo-hitec-keypad": ("servo-hitec-keypad.png", "servo", "dark"),
    "servo-hitec-soft": ("servo-hitec-soft.png", "servo", "dark"),
    "servo-hitec-write": ("servo-hitec-write.png", "servo", "dark"),
    "servo-hitec-writing": ("servo-hitec-writing.png", "servo", "dark"),
    "servo-hitec-written": ("servo-hitec-written.png", "servo", "dark"),
    "servo-hitec-verify": ("servo-hitec-verify.png", "servo", "dark"),
    "servo-hitec-restore": ("servo-hitec-restore.png", "servo", "dark"),
    "servo-hitec-classic-write": ("servo-hitec-classic-write.png", "servo",
                                  "dark"),
    "servo-hitec-classic-sum": ("servo-hitec-classic-sum.png", "servo",
                                "dark"),
    "servo-hitec-classic-reread": ("servo-hitec-classic-reread.png",
                                   "servo", "dark"),
    "servo-hitec-restore-ask": ("servo-hitec-restore-ask.png", "servo",
                                "dark"),
    "servo-hitec-restore-hv": ("servo-hitec-restore-hv.png", "servo",
                               "dark"),
    "servo-hitec-classic-repair": ("servo-hitec-classic-repair.png",
                                   "servo", "dark"),
    # The Hitec servo files on a card in memory: FILES' pages and an empty
    # card, the keyboard of a new name and a name in use, a file loaded,
    # CHECK THIS FILE for a soft rule and for another model, a file of the
    # other series and a damaged one; the backup file on the write page,
    # while it is saved and named after the write, the backup in RAM with
    # no card; RESTORE's list and page of the session's backup; FACTORY
    # DEFAULT of the HS-5645MG in MORE, its page and its outcome.
    "servo-hitec-files": ("servo-hitec-files.png", "servo", "dark"),
    "servo-hitec-files-next": ("servo-hitec-files-next.png", "servo",
                               "dark"),
    "servo-hitec-files-none": ("servo-hitec-files-none.png", "servo",
                               "dark"),
    "servo-hitec-name": ("servo-hitec-name.png", "servo", "dark"),
    "servo-hitec-name-exists": ("servo-hitec-name-exists.png", "servo",
                                "dark"),
    "servo-hitec-file-loaded": ("servo-hitec-file-loaded.png", "servo",
                                "dark"),
    "servo-hitec-file-check": ("servo-hitec-file-check.png", "servo",
                               "dark"),
    "servo-hitec-file-model": ("servo-hitec-file-model.png", "servo",
                               "dark"),
    "servo-hitec-file-series": ("servo-hitec-file-series.png", "servo",
                                "dark"),
    # CHECK THIS FILE past all 7 soft rules and of another model: the
    # first part above HOLD 2s TO CONTINUE, then the rest above HOLD 2s TO
    # LOAD; FACTORY DEFAULT with a cell no setting names; the backup file
    # loaded after it, CHECK THIS FILE naming that cell.
    "servo-hitec-file-warnings": ("servo-hitec-file-warnings.png", "servo",
                                  "dark"),
    "servo-hitec-file-warnings-next": (
        "servo-hitec-file-warnings-next.png", "servo", "dark"),
    "servo-hitec-classic-factory-cell": (
        "servo-hitec-classic-factory-cell.png", "servo", "dark"),
    "servo-hitec-classic-file-backup": (
        "servo-hitec-classic-file-backup.png", "servo", "dark"),
    "servo-hitec-file-damaged": ("servo-hitec-file-damaged.png", "servo",
                                 "dark"),
    "servo-hitec-backup-saving": ("servo-hitec-backup-saving.png", "servo",
                                  "dark"),
    "servo-hitec-backup-file": ("servo-hitec-backup-file.png", "servo",
                                "dark"),
    "servo-hitec-nofile": ("servo-hitec-nofile.png", "servo", "dark"),
    # Another D485HW read in the session: its own backup, no file line.
    "servo-hitec-other-servo": ("servo-hitec-other-servo.png", "servo",
                                "dark"),
    "servo-hitec-restore-backup": ("servo-hitec-restore-backup.png",
                                   "servo", "dark"),
    "servo-hitec-restore-page": ("servo-hitec-restore-page.png", "servo",
                                 "dark"),
    "servo-hitec-records": ("servo-hitec-records.png", "servo", "dark"),
    "servo-hitec-record": ("servo-hitec-record.png", "servo", "dark"),
    # RESTORE of a D485HW's session backup: no serial, the unit asked for.
    "servo-hitec-restore-unit": ("servo-hitec-restore-unit.png", "servo",
                                 "dark"),
    "servo-hitec-classic-more-factory": (
        "servo-hitec-classic-more-factory.png", "servo", "dark"),
    "servo-hitec-classic-factory": ("servo-hitec-classic-factory.png",
                                    "servo", "dark"),
    "servo-hitec-classic-factory-done": (
        "servo-hitec-classic-factory-done.png", "servo", "dark"),
    # The press states no other Hitec view shows: CONNECT and LEAVE's page
    # hold under the finger for 1s, MOTION's SPEED pressed, and
    # PROTECT's OVERLOAD list of 6 entries.
    "servo-hitec-connect-hold": ("servo-hitec-connect-hold.png", "servo",
                                 "dark"),
    "servo-hitec-leave-hold": ("servo-hitec-leave-hold.png", "servo",
                               "dark"),
    "servo-hitec-row-down": ("servo-hitec-row-down.png", "servo", "dark"),
    "servo-hitec-overload": ("servo-hitec-overload.png", "servo", "dark"),
    "servo-kst": ("servo-kst.png", "servo", "dark"),
    "servo-kst-nopage": ("servo-kst-nopage.png", "servo", "dark"),
    # The tester drives the standard outputs: PROGRAM is locked.
    "servo-kst-target": ("servo-kst-target.png", "servo", "dark"),
    # A PD mini answers: the voltage and limit CONNECT sets, the list
    # that holds them, their keypads and the hold above 6.0V.
    "servo-kst-supply": ("servo-kst-supply.png", "servo", "dark"),
    # CONNECT under the finger for 1s of its 2s hold.
    "servo-kst-connect-hold": ("servo-kst-connect-hold.png", "servo",
                               "dark"),
    "servo-kst-options": ("servo-kst-options.png", "servo", "dark"),
    "servo-kst-voltage": ("servo-kst-voltage.png", "servo", "dark"),
    "servo-kst-hv": ("servo-kst-hv.png", "servo", "dark"),
    "servo-kst-wait": ("servo-kst-wait.png", "servo", "dark"),
    # The same supply with the servo read, and LEAVE tapped.
    "servo-kst-supplied": ("servo-kst-supplied.png", "servo", "dark"),
    "servo-kst-leave-supply": ("servo-kst-leave-supply.png", "servo",
                               "dark"),
    # A port whose pin a slot holds.
    "servo-kst-nopin": ("servo-kst-nopin.png", "servo", "dark"),
    "servo-kst-working": ("servo-kst-working.png", "servo", "dark"),
    "servo-kst-read": ("servo-kst-read.png", "servo", "dark"),
    # The notes turned to their second page: a tap on them.
    "servo-kst-readonly": ("servo-kst-readonly.png", "servo", "dark"),
    "servo-kst-locked": ("servo-kst-locked.png", "servo", "dark"),
    "servo-kst-failsafe": ("servo-kst-failsafe.png", "servo", "dark"),
    "servo-kst-leave": ("servo-kst-leave.png", "servo", "dark"),
    # LEAVE's page with its hold under the finger for 1s.
    "servo-kst-leave-hold": ("servo-kst-leave-hold.png", "servo", "dark"),
    "servo-kst-more": ("servo-kst-more.png", "servo", "dark"),
    "servo-kst-release": ("servo-kst-release.png", "servo", "dark"),
    "servo-kst-keypad": ("servo-kst-keypad.png", "servo", "dark"),
    "servo-kst-stretch": ("servo-kst-stretch.png", "servo", "dark"),
    "servo-kst-soft": ("servo-kst-soft.png", "servo", "dark"),
    "servo-kst-hard": ("servo-kst-hard.png", "servo", "dark"),
    "servo-kst-tune": ("servo-kst-tune.png", "servo", "dark"),
    # TUNE's MAX. DUTY under the finger: a pressed value.
    "servo-kst-row-down": ("servo-kst-row-down.png", "servo", "dark"),
    # KST EXPERT MODE OFF: TUNE closed up, MORE without RELEASE PAIRING,
    # and LEAVE's page that names the hidden values the draft changes.
    "servo-kst-tune-expert-off": ("servo-kst-tune-expert-off.png", "servo",
                                  "dark"),
    "servo-kst-more-expert-off": ("servo-kst-more-expert-off.png", "servo",
                                  "dark"),
    "servo-kst-leave-expert-off": ("servo-kst-leave-expert-off.png",
                                   "servo", "dark"),
    "servo-kst-pulse": ("servo-kst-pulse.png", "servo", "dark"),
    "servo-kst-files": ("servo-kst-files.png", "servo", "dark"),
    "servo-kst-files-none": ("servo-kst-files-none.png", "servo", "dark"),
    "servo-kst-files-next": ("servo-kst-files-next.png", "servo", "dark"),
    # 5 files: SAVE and the files fill 6 entries, two to a line.
    "servo-kst-files-five": ("servo-kst-files-five.png", "servo", "dark"),
    "servo-kst-name": ("servo-kst-name.png", "servo", "dark"),
    "servo-kst-name-exists": ("servo-kst-name-exists.png", "servo", "dark"),
    "servo-kst-name-bad": ("servo-kst-name-bad.png", "servo", "dark"),
    "servo-kst-name-saved": ("servo-kst-name-saved.png", "servo", "dark"),
    "servo-kst-file-loaded": ("servo-kst-file-loaded.png", "servo", "dark"),
    "servo-kst-file-edited": ("servo-kst-file-edited.png", "servo", "dark"),
    "servo-kst-file-untyped": ("servo-kst-file-untyped.png", "servo", "dark"),
    "servo-kst-file-locked": ("servo-kst-file-locked.png", "servo", "dark"),
    "servo-kst-file-type": ("servo-kst-file-type.png", "servo", "dark"),
    "servo-kst-file-v6": ("servo-kst-file-v6.png", "servo", "dark"),
    "servo-kst-file-same": ("servo-kst-file-same.png", "servo", "dark"),
    "servo-kst-file-damaged": ("servo-kst-file-damaged.png", "servo", "dark"),
    "servo-kst-file-bad": ("servo-kst-file-bad.png", "servo", "dark"),
    "servo-kst-file-newer": ("servo-kst-file-newer.png", "servo", "dark"),
    "servo-kst-file-hard": ("servo-kst-file-hard.png", "servo", "dark"),
    "servo-kst-file-soft": ("servo-kst-file-soft.png", "servo", "dark"),
    "servo-kst-card-none": ("servo-kst-card-none.png", "servo", "dark"),
    "servo-kst-card-full": ("servo-kst-card-full.png", "servo", "dark"),
    "servo-kst-changes": ("servo-kst-changes.png", "servo", "dark"),
    "servo-kst-write": ("servo-kst-write.png", "servo", "dark"),
    "servo-kst-writing": ("servo-kst-writing.png", "servo", "dark"),
    "servo-kst-written": ("servo-kst-written.png", "servo", "dark"),
    "servo-kst-write-nocard": ("servo-kst-write-nocard.png", "servo", "dark"),
    "servo-kst-nofile": ("servo-kst-nofile.png", "servo", "dark"),
    "servo-kst-doubt": ("servo-kst-doubt.png", "servo", "dark"),
    "servo-kst-journal": ("servo-kst-journal.png", "servo", "dark"),
    "servo-kst-journal-p2": ("servo-kst-journal-p2.png", "servo", "dark"),
    "servo-kst-restore-list": ("servo-kst-restore-list.png", "servo", "dark"),
    "servo-kst-restore": ("servo-kst-restore.png", "servo", "dark"),
    "servo-kst-restore-check": ("servo-kst-restore-check.png", "servo",
                                "dark"),
    "servo-kst-other": ("servo-kst-other.png", "servo", "dark"),
    "servo-kst-swapped": ("servo-kst-swapped.png", "servo", "dark"),
    # The servo type: the TYPE list, a type set against 20k_sel, and a
    # load that asks for the type first.
    "servo-kst-type": ("servo-kst-type.png", "servo", "dark"),
    "servo-kst-type-set": ("servo-kst-type-set.png", "servo", "dark"),
    "servo-kst-type-first": ("servo-kst-type-first.png", "servo", "dark"),
    # The supply cycle with the PD mini's output on: before CONNECT, in
    # the 1s off, cut there, after a write, LEAVE's page and after it.
    "servo-kst-supply-on": ("servo-kst-supply-on.png", "servo", "dark"),
    "servo-kst-cycling": ("servo-kst-cycling.png", "servo", "dark"),
    "servo-kst-cycle-cut": ("servo-kst-cycle-cut.png", "servo", "dark"),
    "servo-kst-written-supply": ("servo-kst-written-supply.png", "servo",
                                 "dark"),
    "servo-kst-leave-cycle": ("servo-kst-leave-cycle.png", "servo", "dark"),
    "servo-kst-left-cycled": ("servo-kst-left-cycled.png", "servo", "dark"),
    # Without a PD mini: LEAVE's page after a write, and after it; LEAVE
    # with no write.
    "servo-kst-leave-note": ("servo-kst-leave-note.png", "servo", "dark"),
    "servo-kst-left-note": ("servo-kst-left-note.png", "servo", "dark"),
    "servo-kst-leave-plain": ("servo-kst-leave-plain.png", "servo", "dark"),
    "servo-paused":   ("servo-paused.png",   "servo", "dark"),
    "analyser":   ("analyser.png",   "analyser",   "dark"),
    # Nothing decoded: what a bench shows, where no firmware feeds it.
    "analyser-silent": ("analyser-silent.png", "analyser", "dark"),
    "logs":       ("logs.png",       "logs",       "dark"),
    # No card mounted.
    "logs-nocard": ("logs-nocard.png", "logs", "dark"),
    # A card in the slot with no FAT volume: exFAT, NTFS or unformatted.
    "logs-nofat": ("logs-nofat.png", "logs", "dark"),
    # A card of 121 files, more than a page: the second page, PREV and NEXT
    # in the header row.
    "logs-pages": ("logs-pages.png", "logs", "dark"),
    "analyser-failsafe": ("analyser-failsafe.png", "analyser", "dark"),
    # The rbmod carrier: the port J1-4, GPIO 0, the PROG 5V box under
    # the lanes; its port list; the line parked after a stop; the OPEN
    # refused for a port another page holds.
    "analyser-rbmod": ("analyser-rbmod.png", "analyser", "dark"),
    # The RECEIVER screen on SUMD: 8 channels, the lanes past them empty.
    "analyser-sumd": ("analyser-sumd.png", "analyser", "dark"),
    # The same on CRSF: 16 channels and the receiver's link report (RSSI,
    # LQ, SNR) where S.BUS has CH17 and CH18.
    "analyser-crsf": ("analyser-crsf.png", "analyser", "dark"),
    # CRSF with an IOmcu before link 4.59 whose queue drops records.
    "analyser-crsf-old": ("analyser-crsf-old.png", "analyser", "dark"),
    # EX Bus at 250000 baud: 12 channels in a packet of 32 bytes.
    "analyser-exbus": ("analyser-exbus.png", "analyser", "dark"),
    # PPM sum: 8 channels, the frames the IOmcu's records cut counted under
    # the lanes' card, and the bus list on an IOmcu that takes no PPM.
    "analyser-ppm": ("analyser-ppm.png", "analyser", "dark"),
    "analyser-ppm-list": ("analyser-ppm-list.png", "analyser", "dark"),
    # RAW DATA on PPM: the slots' widths, the sync slot and the mark; 8
    # channels with a positive mark, and 16 channels with a negative one.
    "analyser-raw-ppm": ("analyser-raw-ppm.png", "analyser", "dark"),
    "analyser-raw-ppm16": ("analyser-raw-ppm16.png", "analyser", "dark"),
    # AUTO: a bus on trial with no frame yet, and a bus found and live.
    "analyser-auto": ("analyser-auto.png", "analyser", "dark"),
    "analyser-auto-found": ("analyser-auto-found.png", "analyser", "dark"),
    "analyser-rbmod-ports": ("analyser-rbmod-ports.png", "analyser", "dark"),
    # The bus list of S.BUS with the three scale rows, RADIOLINK in force.
    "analyser-sbus-scale": ("analyser-sbus-scale.png", "analyser", "dark"),
    "analyser-rbmod-stopped": ("analyser-rbmod-stopped.png", "analyser",
                               "dark"),
    "analyser-rbmod-held": ("analyser-rbmod-held.png", "analyser", "dark"),
    # RECEIVER's MAPPING tab on the RP2350-CAN board: four servo PWM outputs
    # with their channels, and the receiver's list open on one.
    "analyser-map": ("analyser-map.png", "analyser", "dark"),
    "analyser-map-list": ("analyser-map-list.png", "analyser", "dark"),
    # The pass-through of the receiver to the PWM outputs: LIVE with four
    # outputs mapped, on RAW DATA; and the switch refused on an ARMED bench.
    "analyser-pass-rbmod": ("analyser-pass-rbmod.png", "analyser", "dark"),
    "analyser-pass-armed-rbmod": ("analyser-pass-armed-rbmod.png", "analyser",
                                  "dark"),
    # The same, the bench ARMED from RECEIVER: DISARM in the right slot.
    "analyser-pass-disarm-rbmod": ("analyser-pass-disarm-rbmod.png",
                                   "analyser", "dark"),
    # The supplies under the lanes with the pass-through on: the servo supply
    # on, the bench ARMED; the same on a board without PROG 5V, off and on;
    # and with no PD mini set up.
    "analyser-sup-on-armed-raw-rbmod": ("analyser-sup-on-armed-raw-rbmod.png",
                                        "analyser", "dark"),
    "analyser-sup-off-safe-ch": ("analyser-sup-off-safe-ch.png", "analyser",
                                 "dark"),
    "analyser-sup-none-safe-ch-rbmod": ("analyser-sup-none-safe-ch-rbmod.png",
                                        "analyser", "dark"),
    # RAW DATA with the line counters: parity, framing, lost, dropped, bytes
    # and bursts.
    "analyser-raw-lineerr": ("analyser-raw-lineerr.png", "analyser", "dark"),
    # RAW DATA with the longest frame, 72 bytes of SUMD, on the carrier with
    # the PROG 5V box under it: the lines stay above the box.
    "analyser-raw-long-rbmod": ("analyser-raw-long-rbmod.png", "analyser",
                                "dark"),
    # RAW DATA with no frame decoded, 16 outputs mapped and the box shown.
    "analyser-raw-nodata-rbmod": ("analyser-raw-nodata-rbmod.png", "analyser",
                                  "dark"),
    # MOTOR & ESC > PROGRAM: the registry's list, its STICK MENU row.
    "motor-program": ("motor-program.png", "motor", "dark"),
    "motor-wire-connect": ("motor-wire-connect.png", "motor", "dark"),
    "motor-wire-notarget": ("motor-wire-notarget.png", "motor", "dark"),
    "motor-wire-target": ("motor-wire-target.png", "motor", "dark"),
    "motor-wire-hand": ("motor-wire-hand.png", "motor", "dark"),
    "motor-wire-keypad": ("motor-wire-keypad.png", "motor", "dark"),
    "motor-wire-entering": ("motor-wire-entering.png", "motor", "dark"),
    "motor-wire-handwait": ("motor-wire-handwait.png", "motor", "dark"),
    "motor-wire-stopped": ("motor-wire-stopped.png", "motor", "dark"),
    "motor-wire-other": ("motor-wire-other.png", "motor", "dark"),
    "motor-wire-am": ("motor-wire-am.png", "motor", "dark"),
    "motor-wire-am-motor": ("motor-wire-am-motor.png", "motor", "dark"),
    "motor-wire-am-brake": ("motor-wire-am-brake.png", "motor", "dark"),
    "motor-wire-am-input": ("motor-wire-am-input.png", "motor", "dark"),
    "motor-wire-am-protect": ("motor-wire-am-protect.png", "motor", "dark"),
    "motor-wire-am-choice": ("motor-wire-am-choice.png", "motor", "dark"),
    "motor-wire-am-number": ("motor-wire-am-number.png", "motor", "dark"),
    "motor-wire-am-write": ("motor-wire-am-write.png", "motor", "dark"),
    "motor-wire-am-leave": ("motor-wire-am-leave.png", "motor", "dark"),
    "motor-wire-am-running": ("motor-wire-am-running.png", "motor", "dark"),
    "motor-wire-erased": ("motor-wire-erased.png", "motor", "dark"),
    "motor-wire-s": ("motor-wire-s.png", "motor", "dark"),
    "motor-wire-bj": ("motor-wire-bj.png", "motor", "dark"),
    "motor-wire-s-id": ("motor-wire-s-id.png", "motor", "dark"),
    "motor-wire-s-2": ("motor-wire-s-2.png", "motor", "dark"),
    "motor-wire-bj-id": ("motor-wire-bj-id.png", "motor", "dark"),
    "motor-wire-bj-2": ("motor-wire-bj-2.png", "motor", "dark"),
    "motor-wire-readonly": ("motor-wire-readonly.png", "motor", "dark"),
    "motor-wire-readonly-rows": (
        "motor-wire-readonly-rows.png", "motor", "dark"),
    "motor-wire-hex": ("motor-wire-hex.png", "motor", "dark"),
    "motor-wire-e32": ("motor-wire-e32.png", "motor", "dark"),
    "motor-wire-e32-1": ("motor-wire-e32-1.png", "motor", "dark"),
    "motor-wire-e32-2": ("motor-wire-e32-2.png", "motor", "dark"),
    "motor-wire-e32-3": ("motor-wire-e32-3.png", "motor", "dark"),
    "motor-wire-e32-4": ("motor-wire-e32-4.png", "motor", "dark"),
    "motor-wire-e32-5": ("motor-wire-e32-5.png", "motor", "dark"),
    "motor-wire-e32-leave": ("motor-wire-e32-leave.png", "motor", "dark"),
    "motor-wire-fill-connect": (
        "motor-wire-fill-connect.png", "motor", "dark"),
    "motor-wire-fill-again": ("motor-wire-fill-again.png", "motor", "dark"),
    "motor-wire-fill-write": ("motor-wire-fill-write.png", "motor", "dark"),
    "motor-wire-fill-no-backup": (
        "motor-wire-fill-no-backup.png", "motor", "dark"),
    "motor-wire-fill-leave": ("motor-wire-fill-leave.png", "motor", "dark"),
    "motor-wire-fill-release": (
        "motor-wire-fill-release.png", "motor", "dark"),
    "motor-wire-fill-restore": (
        "motor-wire-fill-restore.png", "motor", "dark"),
    "motor-wire-press-read": ("motor-wire-press-read.png", "motor", "dark"),
    "motor-wire-press-hand": ("motor-wire-press-hand.png", "motor", "dark"),
    "motor-wire-press-back": ("motor-wire-press-back.png", "motor", "dark"),
    "motor-wire-press-row": ("motor-wire-press-row.png", "motor", "dark"),
    "motor-wire-press-cancel": (
        "motor-wire-press-cancel.png", "motor", "dark"),
    "motor-wire-press-next": ("motor-wire-press-next.png", "motor", "dark"),
    "motor-wire-press-prev": ("motor-wire-press-prev.png", "motor", "dark"),
    "motor-wire-press-choice": (
        "motor-wire-press-choice.png", "motor", "dark"),
    "motor-wire-press-list-cancel": (
        "motor-wire-press-list-cancel.png", "motor", "dark"),
    "motor-wire-held": ("motor-wire-held.png", "motor", "dark"),
    "motor-wire-held-stop": ("motor-wire-held-stop.png", "motor", "dark"),
    "motor-wire-stopped-band": ("motor-wire-stopped-band.png", "motor",
                                "dark"),
    "motor-wire-held-hand": ("motor-wire-held-hand.png", "motor", "dark"),
    "motor-wire-not-back": ("motor-wire-not-back.png", "motor", "dark"),
    "motor-wire-release": ("motor-wire-release.png", "motor", "dark"),
    "motor-wire-no-backup": ("motor-wire-no-backup.png", "motor", "dark"),
    "motor-wire-files": ("motor-wire-files.png", "motor", "dark"),
    "motor-wire-restore": ("motor-wire-restore.png", "motor", "dark"),
    "motor-wire-am-long": ("motor-wire-am-long.png", "motor", "dark"),
    "motor-wire-am-last": ("motor-wire-am-last.png", "motor", "dark"),
    "motor-wire-am-card": ("motor-wire-am-card.png", "motor", "dark"),
    "motor-wire-erased-leave": (
        "motor-wire-erased-leave.png", "motor", "dark"),
    # Programming for YGE ESCs: CONNECT and its editors, the entry and BY
    # HAND, every tab of a read 165 HVT, an edit with its CHECK line, WRITE
    # waiting for the card and writing, LEAVE over edits, a read-only table,
    # a stop, a pin held, another writer's pin, one not back, and a finger
    # on each hold.
    "motor-yge-connect": ("motor-yge-connect.png", "motor", "dark"),
    "motor-yge-port": ("motor-yge-port.png", "motor", "dark"),
    "motor-yge-hand": ("motor-yge-hand.png", "motor", "dark"),
    "motor-yge-boot": ("motor-yge-boot.png", "motor", "dark"),
    "motor-yge-entering": ("motor-yge-entering.png", "motor", "dark"),
    "motor-yge-handwait": ("motor-yge-handwait.png", "motor", "dark"),
    "motor-yge-id": ("motor-yge-id.png", "motor", "dark"),
    "motor-yge-mode": ("motor-yge-mode.png", "motor", "dark"),
    "motor-yge-protect": ("motor-yge-protect.png", "motor", "dark"),
    "motor-yge-start": ("motor-yge-start.png", "motor", "dark"),
    "motor-yge-gov": ("motor-yge-gov.png", "motor", "dark"),
    "motor-yge-stick": ("motor-yge-stick.png", "motor", "dark"),
    "motor-yge-raw": ("motor-yge-raw.png", "motor", "dark"),
    "motor-yge-choice": ("motor-yge-choice.png", "motor", "dark"),
    "motor-yge-number": ("motor-yge-number.png", "motor", "dark"),
    "motor-yge-check": ("motor-yge-check.png", "motor", "dark"),
    "motor-yge-leave": ("motor-yge-leave.png", "motor", "dark"),
    "motor-yge-card": ("motor-yge-card.png", "motor", "dark"),
    "motor-yge-writing": ("motor-yge-writing.png", "motor", "dark"),
    "motor-yge-files": ("motor-yge-files.png", "motor", "dark"),
    "motor-yge-readonly": ("motor-yge-readonly.png", "motor", "dark"),
    "motor-yge-stopped": ("motor-yge-stopped.png", "motor", "dark"),
    "motor-yge-held": ("motor-yge-held.png", "motor", "dark"),
    "motor-yge-other": ("motor-yge-other.png", "motor", "dark"),
    "motor-yge-not-back": ("motor-yge-not-back.png", "motor", "dark"),
    "motor-yge-fill-connect": ("motor-yge-fill-connect.png", "motor", "dark"),
    "motor-yge-fill-write": ("motor-yge-fill-write.png", "motor", "dark"),
    "motor-yge-fill-leave": ("motor-yge-fill-leave.png", "motor", "dark"),
    # ESC STICK, opened from that row, full width under the output strip.
    "motor-stick": ("motor-stick.png", "motor", "dark"),
    "motor-stick-items": ("motor-stick-items.png", "motor", "dark"),
    "motor-stick-timing": ("motor-stick-timing.png", "motor", "dark"),
    # TIMING's keypad: BEEP MIN's value tapped, 250 typed.
    "motor-stick-timing-keypad": ("motor-stick-timing-keypad.png", "motor",
                                  "dark"),
    "motor-stick-warning": ("motor-stick-warning.png", "motor", "dark"),
    "motor-stick-run": ("motor-stick-run.png", "motor", "dark"),
    # The run's page with the phase tap enabled and running, its readout
    # under the current line.
    "motor-stick-tone": ("motor-stick-tone.png", "motor", "dark"),
    "motor-stick-done": ("motor-stick-done.png", "motor", "dark"),
    "motor-stick-aborted": ("motor-stick-aborted.png", "motor", "dark"),
    "motor-stick-failed": ("motor-stick-failed.png", "motor", "dark"),
    "motor-stick-find": ("motor-stick-find.png", "motor", "dark"),
    "motor-stick-found": ("motor-stick-found.png", "motor", "dark"),
    "motor-stick-hand-list": ("motor-stick-hand-list.png", "motor", "dark"),
    "motor-stick-hand-info": ("motor-stick-hand-info.png", "motor", "dark"),
    "motor-stick-hand": ("motor-stick-hand.png", "motor", "dark"),
    "motor-stick-hand-warning": ("motor-stick-hand-warning.png",
                                 "motor", "dark"),
    "motor-stick-hand-prompt": ("motor-stick-hand-prompt.png",
                                "motor", "dark"),
    "motor-stick-hand-after": ("motor-stick-hand-after.png", "motor", "dark"),
    "motor-stick-hand-steps": ("motor-stick-hand-steps.png", "motor", "dark"),
    "motor-stick-hand-end": ("motor-stick-hand-end.png", "motor", "dark"),
    "motor-stick-hand-locked": ("motor-stick-hand-locked.png",
                                "motor", "dark"),
    "logs-import":("logs-import.png","logs",       "dark"),
    "logs-plot":  ("logs-plot.png",  "logs",       "dark"),
    # The MOTOR run with cursor B a quarter of the plot past A: the cards'
    # values at both and their difference.
    "logs-plot-cursors": ("logs-plot-cursors.png", "logs", "dark"),
    # The same pair with ANALYSIS on.
    "logs-plot-analysis": ("logs-plot-analysis.png", "logs", "dark"),
    # MORE's list on the plot: COLUMNS, to the import view.
    "logs-plot-more": ("logs-plot-more.png", "logs", "dark"),
    # A SERVO run opened: pulse, angle, current and voltage chosen.
    "logs-servo-plot": ("logs-servo-plot.png", "logs", "dark"),
    # MORE's list on a SERVO run, with X AXIS: TIME and X AXIS: PULSE; the
    # run over its pulse, rising and falling apart.
    "logs-servo-more": ("logs-servo-more.png", "logs", "dark"),
    "logs-servo-pulse": ("logs-servo-pulse.png", "logs", "dark"),
    # The graph of an XY file: a LIMIT RUN over its pulse, a RUDDER AUTO's
    # search and its steps.
    "logs-limit-graph": ("logs-limit-graph.png", "logs", "dark"),
    "logs-limit-cursors": ("logs-limit-cursors.png", "logs", "dark"),
    "logs-limit-analysis": ("logs-limit-analysis.png", "logs", "dark"),
    "logs-ruddr-search": ("logs-ruddr-search.png", "logs", "dark"),
    "logs-ruddr-steps": ("logs-ruddr-steps.png", "logs", "dark"),
    # The comparison: 4 LIMIT RUNs of one servo, dry, greased, loaded and
    # on another meter; the COMPARE panel with a row's list of files open.
    "logs-compare-limit": ("logs-compare-limit.png", "logs", "dark"),
    "logs-compare-pick": ("logs-compare-pick.png", "logs", "dark"),
    # The graph of a time file: the AUTOMATIC TEST and the SERVO run of
    # INA3221 windows of test/host/fixtures, a SUPPLY run with its CC and
    # MODEL strips and a gap.
    "logs-atest-graph": ("logs-atest-graph.png", "logs", "dark"),
    "logs-windows-graph": ("logs-windows-graph.png", "logs", "dark"),
    "logs-supply-graph": ("logs-supply-graph.png", "logs", "dark"),
    # GRAPH | TABLE's TABLE: the figures of a LIMIT RUN, an AUTOMATIC TEST
    # and a SERVO run (log_fig.h).
    "logs-compare-table-limit": ("logs-compare-table-limit.png", "logs",
                                 "dark"),
    "logs-compare-table-atest": ("logs-compare-table-atest.png", "logs",
                                 "dark"),
    "logs-compare-table-servo": ("logs-compare-table-servo.png", "logs",
                                 "dark"),
    # A SERVO run of 4,200 rows: TABLE's note that its figures come from
    # rows 1-4096.  A LIMIT RUN of 2,100 rows, plotted by row number: the
    # summary's note that the XY graph takes at most 2,048.
    "logs-table-cut": ("logs-table-cut.png", "logs", "dark"),
    "logs-limit-cut": ("logs-limit-cut.png", "logs", "dark"),
    "logs-delete":("logs-delete.png","logs",       "dark"),
    # LOGS' ROOT tab: the runs of firmware 0.21.0 and older.
    "logs-root":  ("logs-root.png",  "logs",       "dark"),
    # LOGS' PLANES tab: one plane's batches.
    "logs-batches": ("logs-batches.png", "logs",   "dark"),
    # LOGS' USER tab: a LIMIT RUN's report opened in the text viewer.
    "logs-report": ("logs-report.png", "logs",     "dark"),
    # FILES: the card in two panes, ARMED and logging, each box, the
    # keyboard, no card, the second page of a big folder, the ESC and KST
    # folders.
    "files": ("files.png", "files", "dark"),
    "files-armed": ("files-armed.png", "files", "dark"),
    "files-logging": ("files-logging.png", "files", "dark"),
    "files-delete": ("files-delete.png", "files", "dark"),
    "files-copy": ("files-copy.png", "files", "dark"),
    "files-info": ("files-info.png", "files", "dark"),
    "files-info-folder": ("files-info-folder.png", "files", "dark"),
    "files-new": ("files-new.png", "files", "dark"),
    "files-name": ("files-name.png", "files", "dark"),
    # RENAME of NOTES.TXT with " 2" typed at the cursor, before ".TXT".
    "files-rename-cursor": ("files-rename-cursor.png", "files", "dark"),
    "files-nocard": ("files-nocard.png", "files", "dark"),
    "files-paged": ("files-paged.png", "files", "dark"),
    "files-conf": ("files-conf.png", "files", "dark"),
    # The text viewer: a servo test's report as the language rendered
    # writes it, the same in SMALL on its second screen, a servo file of
    # the KST programmer and an ESC profile.
    "files-view": ("files-view.png", "files", "dark"),
    "files-view-small": ("files-view-small.png", "files", "dark"),
    "files-view-kst": ("files-view-kst.png", "files", "dark"),
    "files-view-json": ("files-view-json.png", "files", "dark"),
    # The text editor: a line typed into a report with the keyboard open;
    # a KST file saved with a comment, its checksum line gone; the
    # question the home tag asks over unsaved text.
    "files-edit": ("files-edit.png", "files", "dark"),
    "files-edit-kst": ("files-edit-kst.png", "files", "dark"),
    "files-edit-unsaved": ("files-edit-unsaved.png", "files", "dark"),
    # SETUP's tiles, clean and with a value unsaved; PANEL's list
    # across the screen with a value unsaved.
    "setup":      ("setup.png",      "setup",      "dark"),
    "setup-hub-dirty": ("setup-hub-dirty.png", "setup", "dark"),
    "setup-dirty":("setup-dirty.png","setup",      "dark"),
    # PANEL: the language, the theme and the knob.
    "setup-application": ("setup-application.png", "setup", "dark"),
    # PANEL with Screen rotation stored at 180 and the bench ARMED: the
    # row without keys.
    "setup-rotation": ("setup-rotation.png", "setup", "dark"),
    # PANEL's Dim after with 7 typed: 5min stored, and the notice that says
    # so in the alert band.
    "setup-dim-stored": ("setup-dim-stored.png", "setup", "dark"),
    # PANEL scrolled to Time zone, stored at LOS ANGELES, its longest
    # option.
    "setup-time-zone": ("setup-time-zone.png", "setup", "dark"),
    # PANEL scrolled to its end: Hardware stop stored ON.
    "setup-hw-stop": ("setup-hw-stop.png", "setup", "dark"),
    # SD CARD: AUTO LOGS and USER LOGS, AUTO LOG FOLDER and USER LOG
    # FOLDER; the folder keyboard with a folder refused.
    "setup-card": ("setup-card.png", "setup", "dark"),
    "setup-folder": ("setup-folder.png", "setup", "dark"),
    # SUPPLY's SETTINGS list at the PD mini's heading: as wired, and on the
    # carrier with TX and RX soldered.  Its keypad refusing the other pin's
    # GPIO.
    "supply-pdmini": ("supply-pdmini.png", "supply", "dark"),
    "supply-pdmini-rbmod": ("supply-pdmini-rbmod.png", "supply", "dark"),
    "supply-pdmini-why": ("supply-pdmini-why.png", "supply", "dark"),
    # The rbmod carrier: the LAYOUT tile, and soldered pin rows.
    "setup-rbmod": ("setup-rbmod.png", "setup", "dark"),
    "layout-rbmod": ("layout-rbmod.png", "layout", "dark"),
    # The same on a V1 carrier: J1's order, GND on top, the manual changes.
    "layout-rbmod-v1": ("layout-rbmod-v1.png", "layout", "dark"),
    "supply-rbmod": ("supply-rbmod.png", "supply", "dark"),
    # The carrier's input supply read at 5.1V by the PD mini: SUPPLY's head
    # line and the PROG 5V box in red; KST's CONNECT refused, its PROG 5V
    # row red.
    "supply-rbmod-input": ("supply-rbmod-input.png", "supply", "dark"),
    # The 4S LiPo watch on: the pack at 15.2V in SUPPLY's head line; at
    # 11.9V with the alert and the red sign; no reading, not watched.
    "supply-rbmod-pack": ("supply-rbmod-pack.png", "supply", "dark"),
    "supply-rbmod-pack-low": ("supply-rbmod-pack-low.png", "supply", "dark"),
    "supply-rbmod-pack-blind": (
        "supply-rbmod-pack-blind.png", "supply", "dark"),
    "servo-kst-rbmod-input": ("servo-kst-rbmod-input.png", "servo", "dark"),
    # LIVE on the carrier: PORT PWM and PROG 5V amber, ARM switches them
    # on.
    "servo-rbmod": ("servo-rbmod.png", "servo", "dark"),
    # The hub on the carrier, and PORT's list there, J1-1 to
    # J1-4 from the left.
    "servo-hub-rbmod": ("servo-hub-rbmod.png", "servo", "dark"),
    "servo-port-rbmod": ("servo-port-rbmod.png", "servo", "dark"),
    "servo-kst-rbmod": ("servo-kst-rbmod.png", "servo", "dark"),
    # The page "Connect and test a servo", on a carrier used the first time:
    # SUPPLY and its OPTIONS with the PD mini set to ON, J2-1 assigned on
    # OUTPUTS, the hub, LIVE before ARM and ARMED, SWEEP before its start.
    "supply-first-rbmod": ("supply-first-rbmod.png", "supply", "dark"),
    "supply-first-list-rbmod": ("supply-first-list-rbmod.png", "supply",
                                "dark"),
    # The page on SUPPLY: 5.0V and 2.0A set, a servo at rest on J2, the
    # output off and on.
    "supply-first-off-rbmod": ("supply-first-off-rbmod.png", "supply",
                               "dark"),
    "supply-first-on-rbmod": ("supply-first-on-rbmod.png", "supply", "dark"),
    "outputs-first-rbmod": ("outputs-first-rbmod.png", "outputs", "dark"),
    "servo-hub-first-rbmod": ("servo-hub-first-rbmod.png", "servo", "dark"),
    "servo-first-rbmod": ("servo-first-rbmod.png", "servo", "dark"),
    "servo-first-armed-rbmod": ("servo-first-armed-rbmod.png", "servo",
                                "dark"),
    "servo-sweep-first-rbmod": ("servo-sweep-first-rbmod.png", "servo",
                                "dark"),
    # The pages on SWEEP, TEST, LIMIT RUN and RUDDER, a servo on J2-1:
    # SWEEP's OPTIONS for a lifted weight; TEST before its start, under way,
    # PASSED and FAILED; LIMIT RUN before its start and with two ends found;
    # RUDDER on the angle node before ZERO, and ARMED with both sides driven.
    "servo-sweep-first-list-rbmod": ("servo-sweep-first-list-rbmod.png",
                                     "servo", "dark"),
    "servo-test-first-rbmod": ("servo-test-first-rbmod.png", "servo", "dark"),
    "servo-test-first-run-rbmod": ("servo-test-first-run-rbmod.png", "servo",
                                   "dark"),
    "servo-test-first-pass-rbmod": ("servo-test-first-pass-rbmod.png",
                                    "servo", "dark"),
    "servo-test-first-fail-rbmod": ("servo-test-first-fail-rbmod.png",
                                    "servo", "dark"),
    "servo-limrun-first-rbmod": ("servo-limrun-first-rbmod.png", "servo",
                                 "dark"),
    "servo-limrun-first-found-rbmod": ("servo-limrun-first-found-rbmod.png",
                                       "servo", "dark"),
    "servo-rudder-first-rbmod": ("servo-rudder-first-rbmod.png", "servo",
                                 "dark"),
    "servo-rudder-first-armed-rbmod": ("servo-rudder-first-armed-rbmod.png",
                                       "servo", "dark"),
    # The page "Connect and check a receiver": RECEIVER before PROG 5V is
    # switched on.
    "analyser-first-off-rbmod": ("analyser-first-off-rbmod.png", "analyser",
                                 "dark"),
    # The same with PROG 5V on and the channels moving.
    "analyser-first-on-rbmod": ("analyser-first-on-rbmod.png", "analyser",
                                "dark"),
    # The page "Look at saved measurements": a SERVO run that lifts a
    # weight, with the cursor on its highest current and with both
    # cursors, and the hotspot before a browser asks for anything.
    "logs-first-peak": ("logs-first-peak.png", "logs", "dark"),
    "logs-first-cursors": ("logs-first-cursors.png", "logs", "dark"),
    "wifi-first": ("wifi-first.png", "wifi", "dark"),
    # The page "Connect and test a motor" and the starts of the pages on
    # ESCs, on the carrier with an ESC on J2-2: MOTOR PWM on OUTPUTS, LIVE
    # before ARM, ARMED, and with a power node's readings; PROGRAM's list,
    # ESC STICK's profile, the signal wire's and the YGE page's connect with
    # BY HAND.
    "outputs-motor-rbmod": ("outputs-motor-rbmod.png", "outputs", "dark"),
    "motor-first-rbmod": ("motor-first-rbmod.png", "motor", "dark"),
    "motor-first-armed-rbmod": ("motor-first-armed-rbmod.png", "motor",
                                "dark"),
    "motor-first-meter-rbmod": ("motor-first-meter-rbmod.png", "motor",
                                "dark"),
    # docs/FirstBalance.md: 3 RUNS chosen, BARE to press, the result.
    "motor-first-bal-set-rbmod": ("motor-first-bal-set-rbmod.png", "motor",
                                  "dark"),
    "motor-first-bal-bare-rbmod": ("motor-first-bal-bare-rbmod.png", "motor",
                                   "dark"),
    "motor-first-bal-limit-rbmod": ("motor-first-bal-limit-rbmod.png",
                                    "motor", "dark"),
    "motor-first-bal-done-rbmod": ("motor-first-bal-done-rbmod.png", "motor",
                                   "dark"),
    "motor-program-rbmod": ("motor-program-rbmod.png", "motor", "dark"),
    "motor-stick-items-rbmod": ("motor-stick-items-rbmod.png", "motor",
                                "dark"),
    "motor-wire-hand-rbmod": ("motor-wire-hand-rbmod.png", "motor", "dark"),
    "motor-yge-hand-rbmod": ("motor-yge-hand-rbmod.png", "motor", "dark"),
    # SENSORS: 0x40 and 0x41 fitted, on 0x40 online; and on 0x41, marked as an
    # IOmcu older than 4.25 leaves its rows.
    "setup-sensors": ("setup-sensors.png", "setup", "dark"),
    # SENSORS > SCANNER: READY with a line taken, NOT CONNECTED, NO ANSWER;
    # and SETUP CODE over it.
    # SETUP > WIRELESS > PRINTER: nothing bound; the T50M Pro bound with
    # its roll read; SEARCH while a scan runs; a label in SENDING, printed,
    # and ended with COVER OPEN.
    "printer-none": ("printer-none.png", "setup", "dark"),
    "printer-idle": ("printer-idle.png", "setup", "dark"),
    "printer-search": ("printer-search.png", "setup", "dark"),
    "printer-nomatch": ("printer-nomatch.png", "setup", "dark"),
    "printer-driver": ("printer-driver.png", "setup", "dark"),
    "printer-printing": ("printer-printing.png", "setup", "dark"),
    "printer-done": ("printer-done.png", "setup", "dark"),
    "printer-error": ("printer-error.png", "setup", "dark"),
    # SENSORS > BUS SENSOR: a reading, its rows scrolled on, two sensors
    # found, and no answer with the port's 5V off.
    "setup-bus-sensor": ("setup-bus-sensor.png", "setup", "dark"),
    "setup-bus-sensor-more": ("setup-bus-sensor-more.png", "setup", "dark"),
    "setup-bus-sensor-choose": ("setup-bus-sensor-choose.png", "setup",
                                "dark"),
    "setup-bus-sensor-5v": ("setup-bus-sensor-5v.png", "setup", "dark"),
    # The same on the carrier, for the beginner page.
    "setup-bus-sensor-5v-rbmod": ("setup-bus-sensor-5v-rbmod.png", "setup",
                                  "dark"),
    # MOTOR & ESC's TABLE with the sensor's second reading.
    "motor-table-bus-sensor": ("motor-table-bus-sensor.png", "motor",
                               "dark"),
    "setup-scanner-ready": ("setup-scanner-ready.png", "setup", "dark"),
    "setup-scanner-not-connected": ("setup-scanner-not-connected.png",
                                    "setup", "dark"),
    "setup-scanner-no-answer": ("setup-scanner-no-answer.png", "setup",
                                "dark"),
    "setup-scanner-setup-code": ("setup-scanner-setup-code.png",
                                 "scan-code", "dark"),
    # ABOUT from PANEL's About rcbench: its top, scrolled 8 rows to the
    # licences and the trademark notice, and its end.
    # IOMCU: the normal image with the install's hold, and the logic
    # analyser image with a capture held and saved.
    "iomcu": ("iomcu.png", "iomcu", "dark"),
    "iomcu-la": ("iomcu-la.png", "iomcu", "dark"),
    # The question about the rbmod carrier, and IOMCU with NO stored.
    "board-ask": ("board-ask.png", "board-ask", "dark"),
    "iomcu-carrier": ("iomcu-carrier.png", "iomcu", "dark"),
    # SERVO NODE (render_srvn.c): CHANNELS ARMED, CHANNELS SAFE with S6's
    # source list, PASS, POWER, POWER with a raise waiting for its hold,
    # S2's channel view, the rail tripped on S4; the hub with the node
    # bound.
    "snode": ("snode.png", "servo-node", "dark"),
    "snode-source": ("snode-source.png", "servo-node", "dark"),
    "snode-pass": ("snode-pass.png", "servo-node", "dark"),
    "snode-power": ("snode-power.png", "servo-node", "dark"),
    "snode-raise": ("snode-raise.png", "servo-node", "dark"),
    "snode-channel": ("snode-channel.png", "servo-node", "dark"),
    "snode-fault": ("snode-fault.png", "servo-node", "dark"),
    # GRAPH: current over 10s with a lost window, pulse over 60s, voltage
    # on a shared scale; LOG: an auto log running, a manual log ended.
    "snode-graph": ("snode-graph.png", "servo-node", "dark"),
    "snode-graph-pulse": ("snode-graph-pulse.png", "servo-node", "dark"),
    "snode-graph-volt": ("snode-graph-volt.png", "servo-node", "dark"),
    "snode-log": ("snode-log.png", "servo-node", "dark"),
    "snode-log-ended": ("snode-log-ended.png", "servo-node", "dark"),
    # TEST (render_srvn_test.c): ready, the CHANNELS list, a run, its
    # result, one channel's steps.
    "snode-test": ("snode-test.png", "servo-node", "dark"),
    "snode-test-list": ("snode-test-list.png", "servo-node", "dark"),
    "snode-test-run": ("snode-test-run.png", "servo-node", "dark"),
    "snode-test-done": ("snode-test-done.png", "servo-node", "dark"),
    "snode-test-steps": ("snode-test-steps.png", "servo-node", "dark"),
    # BUS (render_srvn_bus.c): the rows with S3 selected, the question
    # before READ ALL 9 switches a port off.
    "snode-bus": ("snode-bus.png", "servo-node", "dark"),
    "snode-bus-ask": ("snode-bus-ask.png", "servo-node", "dark"),
    # PLANE: the planes on the card, a new one, the drawing with its servos,
    # the lists, the keyboards, the angles and the questions; each type's
    # drawing with every count at its most.
    "plane": ("plane.png", "plane", "dark"),
    "plane-type": ("plane-type.png", "plane", "dark"),
    "plane-new": ("plane-new.png", "plane", "dark"),
    "plane-edit": ("plane-edit.png", "plane", "dark"),
    "plane-edit-scan": ("plane-edit-scan.png", "plane", "dark"),
    "plane-edit-port": ("plane-edit-port.png", "plane", "dark"),
    "plane-edit-angles": ("plane-edit-angles.png", "plane", "dark"),
    "plane-edit-leave": ("plane-edit-leave.png", "plane", "dark"),
    "plane-edit-page": ("plane-edit-page.png", "plane", "dark"),
    "plane-edit-page-delete":
        ("plane-edit-page-delete.png", "plane", "dark"),
    "plane-batch-runs": ("plane-batch-runs.png", "plane", "dark"),
    "plane-batch-center": ("plane-batch-center.png", "plane", "dark"),
    "plane-batch-ready": ("plane-batch-ready.png", "plane", "dark"),
    "plane-batch-way": ("plane-batch-way.png", "plane", "dark"),
    "plane-batch-near": ("plane-batch-near.png", "plane", "dark"),
    "plane-batch-pass": ("plane-batch-pass.png", "plane", "dark"),
    "plane-batch-plug": ("plane-batch-plug.png", "plane", "dark"),
    "plane-batch-end": ("plane-batch-end.png", "plane", "dark"),
    "plane-sum-rauto-fail": ("plane-sum.png", "plane", "dark"),
    "plane-sum-rauto-fail-one": ("plane-sum-one.png", "plane", "dark"),
    "plane-batch-node-accept":
        ("plane-batch-node-accept.png", "plane", "dark"),
    "plane-batch-node-center":
        ("plane-batch-node-center.png", "plane", "dark"),
    # A save that worked: the band's green.
    "plane-edit-saved": ("plane-edit-saved.png", "plane", "dark"),
    "servo-hub-node": ("servo-hub-node.png", "servo", "dark"),
    "setup-about": ("setup-about.png", "about", "dark"),
    "setup-about-licences": ("setup-about-licences.png", "about", "dark"),
    "setup-about-end": ("setup-about-end.png", "about", "dark"),
    "setup-sensors-old": ("setup-sensors-old.png", "setup", "dark"),
    "setup-sensors-limit": ("setup-sensors-limit.png", "setup", "dark"),
    # SENSORS on the rbmod carrier: 0x40 soldered, its rows on the rails.
    "setup-sensors-rbmod": ("setup-sensors-rbmod.png", "setup", "dark"),
    # SENSORS on the INA228, online with its 7 rows; the list of its boards
    # open on XT90; and XT90 on an IOmcu without the front end.
    "setup-sensors-ina228": ("setup-sensors-ina228.png", "setup", "dark"),
    "setup-sensors-ina228-board":
        ("setup-sensors-ina228-board.png", "setup", "dark"),
    "setup-sensors-ina228-old":
        ("setup-sensors-ina228-old.png", "setup", "dark"),
    # The keypad of 0x40 CH1's shunt, 44.4mOhm typed.
    "setup-sensors-keypad": ("setup-sensors-keypad.png", "setup", "dark"),
    # Values inside the range the steps never reach, refused with the
    # reason in place of the range: a 3mOhm shunt, GPIO 5 for Sensor SDA,
    # and PD mini RX's GPIO 9 for PD mini TX.
    "setup-sensors-why": ("setup-sensors-why.png", "setup", "dark"),
    "setup-sda-why": ("setup-sda-why.png", "setup", "dark"),
    # The same keypad with 1 typed: the range in its header and the entry
    # name the pin word first, "GPIO -1 to 47" and "GPIO 1".
    "setup-sda-keypad": ("setup-sda-keypad.png", "setup", "dark"),
    # SENSOR BUS, its pins not taken by the IOmcu: the mark on Sensor SDA and
    # Sensor SCL and the entry's state.
    "setup-unheld": ("setup-unheld.png", "setup", "dark"),
    # PHASE TAP's rows, the tap enabled.
    "setup-tap": ("setup-tap.png", "setup", "dark"),
    # The warning on leaving SETUP unsaved: one change, and twelve, of
    # which nine fit beside the count of the rest.
    "setup-leave": ("setup-leave.png", "setup", "dark"),
    "setup-leave-many": ("setup-leave-many.png", "setup", "dark"),
    # OUTPUTS on a drawn board: SERVO PWM on three pins, DSHOT300 on one under
    # IN USE, LAST WRITE and the cat.
    "outputs":    ("outputs.png",    "outputs",    "dark"),
    # The board from its shape, without the IOmcu's drawing.
    "outputs-shape": ("outputs-shape.png", "outputs", "dark"),
    # The protocol list open over the board.
    "outputs-protocol": ("outputs-protocol.png", "outputs", "dark"),
    # Eight of eight slots: every free key grey, and the reason why.
    "outputs-full": ("outputs-full.png", "outputs", "dark"),
    # The longest protocol name, DSHOT600 BIDIR, in the closed list.
    "outputs-bidir": ("outputs-bidir.png", "outputs", "dark"),
    # OFF picked, GP13 the programming port's, 8 pins over 6 protocols: the
    # tallest IN USE table, in its 20px rows.
    "outputs-off": ("outputs-off.png", "outputs", "dark"),
    # The binding last read, after a read that failed.
    "outputs-unread": ("outputs-unread.png", "outputs", "dark"),
    # The same after a read of pages no binding describes, with the key
    # that unbinds every pin.
    "outputs-odd": ("outputs-odd.png", "outputs", "dark"),
    # GP13 is the programming port's: held, and named under IN USE; GP28
    # tapped, refused for its slice.
    "outputs-prog": ("outputs-prog.png", "outputs", "dark"),
    # The PROG PORT entry, as SERVO's TARGET row opens it with the port as
    # the tester's target: its rows beside the board and the cat.
    "outputs-port": ("outputs-port.png", "outputs", "dark"),
    # PROG PORT 2, function NONE on GP14, its FUNCTION ask waiting for a
    # bench at rest.
    "outputs-port2": ("outputs-port2.png", "outputs", "dark"),
    # PROG PORT 3, a SERVO PWM port without a pin: GP13 port 1's, GP14 port
    # 2's, the slice of each PWM output held.
    "outputs-port3": ("outputs-port3.png", "outputs", "dark"),
    # PROG PORT 2 on a 4.28 IOmcu, DSHOT300 on GP14: the FUNCTION list open
    # over the column, five entries.
    "outputs-port-dshot": ("outputs-port-dshot.png", "outputs", "dark"),
    # The overview with SENSORS and PD MINI wired: GP16 and GP17 the sensor
    # bus's, GP18 and GP19 the PD mini's, GP22 the phase tap's, held and named
    # under IN USE after the programming port.
    "outputs-iface": ("outputs-iface.png", "outputs", "dark"),
    # The grid view of a board with neither a shape nor a drawing.
    "outputs-grid": ("outputs-grid.png", "outputs", "dark"),
    # The rbmod carrier: the grid view, J2-1 to J2-4 and a refusal for
    # slice 2, J1-4 on its soldered pin.
    "outputs-rbmod": ("outputs-rbmod.png", "outputs", "dark"),
    "outputs-rbmod-port": ("outputs-rbmod-port.png", "outputs", "dark"),
    # With a servo node on board 4 linked (render_outputs.c): the board
    # switch at the IN USE column's foot and in the grid's left column; the
    # node's grid with S4 written; PROG PORT with S4 given to port 2; a
    # refusal for want of a PIO block; a board 3 node.
    "outputs-node-board": ("outputs-node-board.png", "outputs", "dark"),
    "outputs-node-grid": ("outputs-node-grid.png", "outputs", "dark"),
    "outputs-node": ("outputs-node.png", "outputs", "dark"),
    "outputs-node-port": ("outputs-node-port.png", "outputs", "dark"),
    "outputs-node-refused": ("outputs-node-refused.png", "outputs", "dark"),
    "outputs-node-b3": ("outputs-node-b3.png", "outputs", "dark"),
    # The question card: GPIO 7 of DSHOT600 tapped under SERVO PWM over the
    # board; GPIO 28, SERVO PWM's last pin, tapped under DSHOT600 BIDIR;
    # GPIO 16 of the sensor bus tapped, no card and the reason; a held cell
    # tapped on the grid and on the carrier, the card beside it.
    "outputs-take": ("outputs-take.png", "outputs", "dark"),
    "outputs-take-last": ("outputs-take-last.png", "outputs", "dark"),
    "outputs-take-why": ("outputs-take-why.png", "outputs", "dark"),
    "outputs-grid-take": ("outputs-grid-take.png", "outputs", "dark"),
    "outputs-rbmod-take": ("outputs-rbmod-take.png", "outputs", "dark"),
    # The overview with the receiver's list open on a servo output.
    "outputs-rbmod-rx": ("outputs-rbmod-rx.png", "outputs", "dark"),
    # COPY S.BUS: the S.BUS line on GPIO 0, copies of channels 3 and 7 on
    # GPIO 2 and 6, GPIO 5 ticked and its channel list open, on the board
    # and on the grid.
    "outputs-copy": ("outputs-copy.png", "outputs", "dark"),
    "outputs-grid-copy": ("outputs-grid-copy.png", "outputs", "dark"),
    "busfault": ("busfault.png", "busfault", "dark"),
    "supply": ("supply.png", "supply", "dark"),
    "supply-settings": ("supply-settings.png", "supply", "dark"),
    "supply-keypad": ("supply-keypad.png", "supply", "dark"),
    "supply-confirm": ("supply-confirm.png", "supply", "dark"),
    # The PD mini enabled and not answering, the output never on.
    "supply-offline": ("supply-offline.png", "supply", "dark"),
    # The output switched off after a run: GRAPH right of RESET PEAKS
    # opens its SUPPL log.
    "supply-graph": ("supply-graph.png", "supply", "dark"),
    "busfault-silent": ("busfault-silent.png", "busfault", "dark"),
    "busfault-lost": ("busfault-lost.png", "busfault", "dark"),
    # The link answering again for 3s: RECONNECT offered.
    "busfault-back": ("busfault-back.png", "busfault", "dark"),
    # The IOmcu update's progress half way.
    "coproc-update-progress": ("coproc-update-progress.png",
                               "coproc-update", "dark"),
    "setup-light":("setup-light.png","setup",      "light"),
    "balance":    ("balance.png",    "balance",    "dark"),
    "balance-rig": ("balance-rig.png", "balance", "dark"),
    "balance-aircraft": ("balance-aircraft.png", "balance", "dark"),
    "balance-edf": ("balance-edf.png", "balance", "dark"),
    # An 11-blade ducted fan, the count's two-digit numbers round the duct.
    "balance-edf11": ("balance-edf11.png", "balance", "dark"),
    # A balance node linked: its readings, and ADD and WHERE from the runs
    # taken on MOTOR & ESC.
    "balance-node": ("balance-node.png", "balance", "dark"),
    # The blade count's keypad, 5 typed.
    "balance-keypad": ("balance-keypad.png", "balance", "dark"),
    # WI-FI from LOGS: the radio off with nothing kept; a home
    # network kept whose join failed, the access code off; the gate shut.
    "wifi": ("wifi.png", "wifi", "dark"),
    "wifi-home": ("wifi-home.png", "wifi", "dark"),
    "wifi-blocked": ("wifi-blocked.png", "wifi", "dark"),
    # The access point up and an upload arriving; joining; joined.
    "wifi-ap": ("wifi-ap.png", "wifi", "dark"),
    "wifi-kept-buttons": ("wifi-kept-buttons.png", "wifi", "dark"),
    "wifi-kept-pass": ("wifi-kept-pass.png", "wifi", "dark"),
    "wifi-kept-pass-set": ("wifi-kept-pass-set.png", "wifi", "dark"),
    "wifi-kept-code": ("wifi-kept-code.png", "wifi", "dark"),
    "wifi-key-kept": ("wifi-key-kept.png", "wifi", "dark"),
    "wifi-key-kept-short": ("wifi-key-kept-short.png", "wifi", "dark"),
    "wifi-joining": ("wifi-joining.png", "wifi", "dark"),
    "wifi-joined": ("wifi-joined.png", "wifi", "dark"),
    # Browser writes HOLD on the access point: before the hold, and after
    # it with three writes made.
    "wifi-writes-hold": ("wifi-writes-hold.png", "wifi", "dark"),
    "wifi-writes-allowed": ("wifi-writes-allowed.png", "wifi", "dark"),
    # CHOOSE HOME NETWORK: the scan running, and its list.
    "wifi-scanning": ("wifi-scanning.png", "wifi", "dark"),
    "wifi-scan": ("wifi-scan.png", "wifi", "dark"),
    # The Wi-Fi keyboard: a hidden network's name on each layer, an empty
    # one refused, and a password masked, shown, and refused at 7.
    "wifi-key-lower": ("wifi-key-lower.png", "wifi", "dark"),
    "wifi-key-upper": ("wifi-key-upper.png", "wifi", "dark"),
    "wifi-key-marks": ("wifi-key-marks.png", "wifi", "dark"),
    "wifi-key-ssid": ("wifi-key-ssid.png", "wifi", "dark"),
    "wifi-key-pass": ("wifi-key-pass.png", "wifi", "dark"),
    "wifi-key-shown": ("wifi-key-shown.png", "wifi", "dark"),
    "wifi-key-short": ("wifi-key-short.png", "wifi", "dark"),
    # An uploaded image's question: newer; older with a drawing being
    # kept; the same version rebuilt; the build that runs.
    "wifi-question": ("wifi-question.png", "wifi", "dark"),
    "wifi-older": ("wifi-older.png", "wifi", "dark"),
    "wifi-rebuild": ("wifi-rebuild.png", "wifi", "dark"),
    "wifi-installed": ("wifi-installed.png", "wifi", "dark"),
    # PANEL UPDATE: writing, written, failed.  Writing an image the release
    # key does not vouch for, with the warning; and the second hold,
    # INSTALL ANYWAY, of a build that enforces the signature.
    "panel-update": ("panel-update.png", "panel-update", "dark"),
    "panel-update-unsigned": ("panel-update-unsigned.png", "panel-update",
                              "dark"),
    "panel-update-anyway": ("panel-update-anyway.png", "panel-update",
                            "dark"),
    "panel-update-done": ("panel-update-done.png", "panel-update", "dark"),
    "panel-update-failed": ("panel-update-failed.png", "panel-update",
                            "dark"),
    # SETUP > UPDATES: nothing asked yet, the last card; a check asking
    # GitHub, PANEL's step current; a newer release found, PANEL's step
    # with the download's hold; up to date; no answer in time.  The
    # reminder a start-up check opens on OVERVIEW.  The download under
    # way, and stopped by a SHA-256 that differs.
    "updates": ("updates.png", "updates", "dark"),
    "updates-checking": ("updates-checking.png", "updates", "dark"),
    "updates-newer": ("updates-newer.png", "updates", "dark"),
    "updates-current": ("updates-current.png", "updates", "dark"),
    "updates-failed": ("updates-failed.png", "updates", "dark"),
    # RELEASES on TESTING, and the testing release it found.
    "updates-testing": ("updates-testing.png", "updates", "dark"),
    # UPDATES' steps: the IOmcu's current after a panel install, held while
    # ARMED, the C6's, the Dial's, the Dial asking for its press, the Dial
    # waiting in a run after a restart, and the last card with the Dial
    # skipped and the power node not connected.
    "updates-step-iomcu": ("updates-step-iomcu.png", "updates", "dark"),
    # The same step opened by the update run after the panel's restart,
    # with the start's band line, and opened by a link-up's offer, with
    # the offer's band line.
    "updates-run-iomcu": ("updates-run-iomcu.png", "updates", "dark"),
    "updates-offer": ("updates-offer.png", "updates", "dark"),
    "updates-rbmod": ("updates-rbmod.png", "updates", "dark"),
    "updates-held": ("updates-held.png", "updates", "dark"),
    "updates-step-c6": ("updates-step-c6.png", "updates", "dark"),
    "updates-step-dial": ("updates-step-dial.png", "updates", "dark"),
    "updates-step-dial-ask": ("updates-step-dial-ask.png", "updates",
                              "dark"),
    "updates-step-waiting": ("updates-step-waiting.png", "updates", "dark"),
    # The Dial's step after its download failed: the result line with its
    # code, and the hold that reads the image from the SD card.
    "updates-step-dial-card": ("updates-step-dial-card.png", "updates",
                               "dark"),
    "updates-done": ("updates-done.png", "updates", "dark"),
    # The servo node and the angle node bound, each with its row: BY USB,
    # the web flasher's address and the version it reported.
    "updates-usb": ("updates-usb.png", "updates", "dark"),
    # SINGLE UPDATES' IOmcu section with an IOmcu on another build: the
    # hold that starts the IOmcu's update.
    "updates-coproc": ("updates-coproc.png", "updates", "dark"),
    # SINGLE UPDATES' C6 RADIO row with the C6 as shipped: no version
    # reported, the hold that updates it to the carried image.
    "updates-c6": ("updates-c6.png", "updates", "dark"),
    # SINGLE UPDATES' WIRELESS DEVICES entry while the Dial asks for its
    # press.
    "updates-dial": ("updates-dial.png", "updates", "dark"),
    # The wireless devices' page: the Dial offered a newer version, the
    # power node its reinstall, the balance node not connected.
    "updates-devices": ("updates-devices.png", "updates", "dark"),
    # The page while the power node asks for its BOOT key.
    "updates-node": ("updates-node.png", "updates", "dark"),
    # Its OPTIONS list: the reminder at start, RELEASES and Single updates.
    "updates-settings": ("updates-settings.png", "updates", "dark"),
    # SINGLE UPDATES, opened from OPTIONS: an IOmcu on another build, the
    # C6's reinstall offered, the Dial offered a newer version.
    "updates-single": ("updates-single.png", "updates", "dark"),
    "upd-remind": ("upd-remind.png", "upd-remind", "dark"),
    "panel-download": ("panel-download.png", "panel-update", "dark"),
    "panel-download-failed": ("panel-download-failed.png", "panel-update",
                              "dark"),
    # SERVO's RUDDER task: ZERO taken, the surface at +12.3deg after -24.6
    # and +25.5, LENGTH 120mm; the same ARMED after 2000us; with LENGTH
    # not set, degrees alone; ARMED with AUTO's box shown; and the surface
    # at -85.0deg, the side view near its -90deg end.
    "servo-rudder": ("servo-rudder.png", "servo", "dark"),
    "servo-rudder-armed": ("servo-rudder-armed.png", "servo", "dark"),
    "servo-rudder-nolength": ("servo-rudder-nolength.png", "servo", "dark"),
    "servo-rudder-85": ("servo-rudder-85.png", "servo", "dark"),
    "servo-rudder-travel": ("servo-rudder-travel.png", "servo", "dark"),
    # RUDDER's ANGLE row tapped: the ANGLE SOURCE list with the AS5600 in
    # force and two IMUs found; with six found, two columns of entries on
    # two lines; the same with a scan under way; and with the AS5600 off in
    # SETUP after a scan that found none.
    "servo-rudder-angle": ("servo-rudder-angle.png", "servo", "dark"),
    "servo-rudder-angle-many": ("servo-rudder-angle-many.png", "servo",
                                "dark"),
    "servo-rudder-angle-scan": ("servo-rudder-angle-scan.png", "servo",
                                "dark"),
    "servo-rudder-angle-none": ("servo-rudder-angle-none.png", "servo",
                                "dark"),
    # SETUP > WIRELESS on the IMU entry: bound to an HC-06 and connected at
    # 50Hz with ZERO taken, the scan and bind rows and the live angles; the
    # same dragged to ZERO, CLEAR ZERO and CALIBRATE; no sensor bound after
    # a scan that found none, LAST ERROR in view; SEARCH from SCAN FOR
    # SENSOR with two sensors listed and four other devices hidden.
    "setup-wireless-imu": ("setup-wireless-imu.png", "setup", "dark"),
    "setup-wireless-imu-cal": ("setup-wireless-imu-cal.png", "setup", "dark"),
    # The IMU's list with ADVANCED at the pane's top.
    "setup-wireless-imu-adv": ("setup-wireless-imu-adv.png", "setup", "dark"),
    "setup-wireless-imu-error": ("setup-wireless-imu-error.png", "setup",
                                 "dark"),
    "setup-wireless-imu-search": ("setup-wireless-imu-search.png", "setup",
                                  "dark"),
    # The IMU off in SETUP: WIRELESS on the IMU entry with ANGLE SOURCE
    # under IMU.
    "setup-wireless-imu-off": ("setup-wireless-imu-off.png", "setup", "dark"),
    # SETUP > WIRELESS on the DIAL entry: the Dial linked, two found by a
    # scan, the first bound, an M5Stack Dial on USB.
    "setup-wireless-dial": ("setup-wireless-dial.png", "setup", "dark"),
    # The same with a Guition JC3636K518C linked: its model, and its cell
    # LOW at 3.45V from STATUS.
    "setup-wireless-dial-k518": ("setup-wireless-dial-k518.png", "setup",
                                 "dark"),
    # SETUP > WIRELESS on the POWER NODE entry: the node connected, INA228
    # SOURCE NODE, one node found and bound, named XT90 MAIN, its cell at
    # 3.92V, its INA228 found at 0x40 on NODE SHUNT 500uΩ, its address AUTO.
    "setup-wireless-pnode": ("setup-wireless-pnode.png", "setup", "dark"),
    # The same, the list dragged up by a pane: NODE INA228, INA228 ADDRESS,
    # BOARD on XT90 and NODE SHUNT.
    "setup-wireless-pnode-shunt": ("setup-wireless-pnode-shunt.png", "setup",
                                   "dark"),
    # The same, BOARD tapped: its choices MATEK, XT90 and OWN VALUES.
    "setup-wireless-pnode-board": ("setup-wireless-pnode-board.png", "setup",
                                   "dark"),
    # The list at its end: VOLTAGE FACTOR, CURRENT DIRECTION and NODE RANGE
    # under ADVANCED.
    "setup-wireless-pnode-adv": ("setup-wireless-pnode-adv.png", "setup",
                                 "dark"),
    # The same, NODE NAME tapped: the name keyboard on XT90 MAIN.
    "setup-wireless-pnode-name": ("setup-wireless-pnode-name.png", "setup",
                                  "dark"),
    # SETUP > WIRELESS on the BALANCE NODE entry: the node reporting, two
    # found by a scan, the first bound and named PROP 13X6, its cell at
    # 3.91V.
    "setup-wireless-bal": ("setup-wireless-bal.png", "setup", "dark"),
    # SETUP > WIRELESS on the ANGLE NODE entry: the node sending angles,
    # bound and named RUDDER L, the zero set, +12.34° about X, the hinge
    # too steep about Y, the node not calibrated, its cell at 3.87V; and the
    # list dragged to its end, ZERO and CLEAR ZERO in view.
    "setup-wireless-ang": ("setup-wireless-ang.png", "setup", "dark"),
    "setup-wireless-ang-zero": ("setup-wireless-ang-zero.png", "setup",
                                "dark"),
    # SETUP > WIRELESS on the SERVO NODE entry: the node linked on board 4
    # at protocol 4.47, ARMED, the heartbeat on, the rail on at 6.02V from
    # 14.95V, S1 and S3 on; and the node SAFE, the list dragged to its end,
    # ARM NODE and SAFE NODE in view.
    "setup-wireless-srv": ("setup-wireless-srv.png", "setup", "dark"),
    "setup-wireless-srv-arm": ("setup-wireless-srv-arm.png", "setup",
                               "dark"),
    # SEARCH, opened by BOUND NODE of the power node: two nodes found, the
    # first bound; the second tapped, its bind question open; and opened
    # by SCAN FOR DIAL, the scan 7s from its end.
    "setup-wireless-search": ("setup-wireless-search.png", "setup", "dark"),
    "setup-wireless-search-bind": ("setup-wireless-search-bind.png",
                                   "setup", "dark"),
    "setup-wireless-search-scan": ("setup-wireless-search-scan.png",
                                   "setup", "dark"),
    # The settings backup: SD CARD at the end of its list, SAVE SETTINGS
    # written; BACKUP from LOAD SETTINGS with the newest copy chosen; the
    # restore offer at start; a hand-edited file loaded, three lines
    # refused.
    "setup-card-backup": ("setup-card-backup.png", "setup", "dark"),
    "setup-backup": ("setup-backup.png", "set-load", "dark"),
    "setup-backup-offer": ("setup-backup-offer.png", "set-load", "dark"),
    "setup-backup-loaded": ("setup-backup-loaded.png", "set-load", "dark"),
    # FORMAT CARD: what is on the card; a browser's download that keeps the
    # hold shut; a card the panel cannot read; the bar; the new card; a write
    # that failed.
    "setup-format": ("setup-format.png", "set-fmt", "dark"),
    "setup-format-held": ("setup-format-held.png", "set-fmt", "dark"),
    "setup-format-unknown": ("setup-format-unknown.png", "set-fmt", "dark"),
    "setup-format-running": ("setup-format-running.png", "set-fmt", "dark"),
    "setup-format-done": ("setup-format-done.png", "set-fmt", "dark"),
    "setup-format-failed": ("setup-format-failed.png", "set-fmt", "dark"),
    # RUDDER AUTO: SAFE on the bench's outputs, READY's PORT row red; its
    # SETTINGS list; on the rbmod carrier SAFE with the hold offered, the
    # ARM + START sequence waiting for the PROG 5V, and its read-back
    # failed at 1000ms.
    "servo-rudder-auto": ("servo-rudder-auto.png", "servo", "dark"),
    "servo-rudder-auto-settings": ("servo-rudder-auto-settings.png", "servo",
                                   "dark"),
    "servo-rudder-auto-rbmod": ("servo-rudder-auto-rbmod.png", "servo",
                                "dark"),
    "servo-rudder-auto-start-rbmod": ("servo-rudder-auto-start-rbmod.png",
                                      "servo", "dark"),
    "servo-rudder-auto-failed-rbmod": ("servo-rudder-auto-failed-rbmod.png",
                                       "servo", "dark"),
    # On the carrier's PROG PORT 1, a run that ended PASS with its
    # RUDDR004.CSV written: GRAPH right of TOLERANCE, live on the SAFE
    # bench.
    "servo-rudder-auto-graph-rbmod": ("servo-rudder-auto-graph-rbmod.png",
                                      "servo", "dark"),
    # The same run with TRAVEL USED in the READY card's place.
    "servo-rudder-auto-travel-rbmod": ("servo-rudder-auto-travel-rbmod.png",
                                       "servo", "dark"),
    # The panel's supply model, the PD mini disabled, and the plot of a run
    # with an IOmcu answering.
    "supply-model": ("supply-model.png", "supply", "dark"),
    "motor-plot": ("motor-plot.png", "motor", "dark"),
    # The band's boxes for the node, a second supply and one that does not
    # answer; PLANE's other types and its LIMIT RUN; a node's step on
    # UPDATES; MAPPING's other states; SUPPLY's trips.
    "plane-motor": (
        "plane-motor.png", "plane", "dark"),
    "plane-aero": (
        "plane-aero.png", "plane", "dark"),
    "plane-delta": (
        "plane-delta.png", "plane", "dark"),
    "plane-heli": (
        "plane-heli.png", "plane", "dark"),
    "plane-table": (
        "plane-table.png", "plane", "dark"),
    "plane-batch-runs-limit": (
        "plane-batch-runs-limit.png", "plane", "dark"),
    "plane-batch-limit-ready": (
        "plane-batch-limit-ready.png", "plane", "dark"),
    "plane-batch-limit-running": (
        "plane-batch-limit-running.png", "plane", "dark"),
    "plane-batch-search-binds": (
        "plane-batch-search-binds.png", "plane", "dark"),
    "plane-sum-limit-binds": (
        "plane-sum-limit-binds.png", "plane", "dark"),
    "band-node": (
        "band-node.png", "overview", "dark"),
    "band-node-confirm": (
        "band-node-confirm.png", "overview", "dark"),
    "band-node-lost": (
        "band-node-lost.png", "overview", "dark"),
    "band-supply-two": (
        "band-supply-two.png", "overview", "dark"),
    "band-supply-lost": (
        "band-supply-lost.png", "overview", "dark"),
    "band-armed-servo": (
        "band-armed-servo.png", "overview", "dark"),
    "updates-wiz-node": (
        "updates-wiz-node.png", "updates", "dark"),
    "updates-wiz-node-ask": (
        "updates-wiz-node-ask.png", "updates", "dark"),
    "updates-wiz-dev-send": (
        "updates-wiz-dev-send.png", "updates", "dark"),
    "analyser-map-full": (
        "analyser-map-full.png", "analyser", "dark"),
    "analyser-map-none": (
        "analyser-map-none.png", "analyser", "dark"),
    "analyser-map-unread": (
        "analyser-map-unread.png", "analyser", "dark"),
    "supply-trip-i": (
        "supply-trip-i.png", "supply", "dark"),
    "supply-trip-v": (
        "supply-trip-v.png", "supply", "dark"),
    "busfault-lost-running": (
        "busfault-lost-running.png", "busfault", "dark"),
}
INCLUDES = ui_sources.INCLUDES


def build(tmp: pathlib.Path, trace: bool = False) -> pathlib.Path:
    """Build the screen renderer and return its path.

    With @p trace the renderer records the text it draws.  The sources are
    compiled side by side, one compiler a processor.

    Returns:
        The path of the renderer; it was built from the sources, one compiler a
        processor.
    """
    exe = tmp / ("render_trace" if trace else "render_screen")
    objects = tmp / f"{exe.name}-objects"
    objects.mkdir(exist_ok=True)
    # With the touch injector's texts, as the host suite builds: the
    # band-inject view draws INJECT's bubble and --fit measures it.
    cmd = ["cc", "-O2", "-g", *STRICT, *FP_FLAGS,
           "-DRCBENCH_TOUCH_INJECTOR=1",
           f'-DRENDER_FIXTURE_DIR="{REPO / "test" / "host" / "fixtures"}"']
    if trace:
        cmd += ["-DGFX_TEXT_TRACE"]
    for inc in INCLUDES:
        cmd += ["-I", str(REPO / inc)]

    def compile_one(numbered: tuple[int, str]) -> str:
        """Compiles one source and gives the object's path."""
        n, source = numbered
        obj = str(objects / f"{n}-{pathlib.Path(source).stem}.o")
        subprocess.run([*cmd, "-c", str(REPO / source), "-o", obj],
                       check=True)
        return obj

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count()) as pool:
        made = list(pool.map(compile_one, enumerate(SOURCES)))
    subprocess.run(["cc", "-g", "-o", str(exe), *made, "-lm"], check=True)
    return exe


def render_one(exe, tmp, name, screen, theme, lang="en", trace=None,
               env=None):
    """Render one view in @p lang and return it as an RGB image.

    With @p env the renderer runs with these variables added.

    Returns:
        The rendered view.
    """
    ppm = tmp / f"{name}-{lang}.ppm"
    # The view name as well as the screen: three log goldens are all the
    # same screen in different states, and the renderer needs to know
    # which state to drive it into.
    cmd = [str(exe), str(ppm), screen, theme, name, lang]
    if trace is not None:
        cmd.append(str(trace))
    subprocess.run(cmd, check=True,
                   env={**os.environ, **env} if env else None)
    from PIL import Image
    return Image.open(ppm).convert("RGB")


# ------------------------------------------------------------- the fit check

# A string's cell box carries a little empty space above and below the ink,
# so two lines that touch are not counted as overlapping until they share
# more than this many rows.
SLACK_Y = 2

# A filled shape smaller than this on either side is a mark or a rule, not
# something a label sits inside.
MIN_SHAPE = 8

# Views the fit check draws and no page shows: the band's other bubbles,
# so every string of every bubble is measured where it is drawn, and the
# Wi-Fi screen's failure lines and its install question held by the
# IOmcu's update, and UPDATES joining, refused, without a home
# network and shut by the gate, and the reminder's hold shut.  The same
# shape as SCREENS, with no committed file.
FIT_ONLY = {
    # MAPPING with the widest channel in every row.
    "analyser-map-full-wide": (None, "analyser", "dark"),
    # PLANE's guide, its other types and states.
    "help-plane": (None, "plane", "dark"),
    "help-plane-type": (None, "plane", "dark"),
    "help-plane-new": (None, "plane", "dark"),
    "help-plane-new-2": (None, "plane", "dark"),
    "help-plane-edit": (None, "plane", "dark"),
    "help-plane-edit-2": (None, "plane", "dark"),
    "help-plane-page": (None, "plane", "dark"),
    "help-plane-page-2": (None, "plane", "dark"),
    "help-plane-angles": (None, "plane", "dark"),
    "help-plane-runs": (None, "plane", "dark"),
    "help-plane-center": (None, "plane", "dark"),
    "help-plane-center-2": (None, "plane", "dark"),
    "help-plane-fine": (None, "plane", "dark"),
    "help-plane-ready": (None, "plane", "dark"),
    "help-plane-ready-2": (None, "plane", "dark"),
    "help-plane-plug": (None, "plane", "dark"),
    "help-plane-plug-2": (None, "plane", "dark"),
    "help-plane-result": (None, "plane", "dark"),
    "help-plane-result-2": (None, "plane", "dark"),
    "help-plane-end": (None, "plane", "dark"),
    "help-plane-sum": (None, "plane", "dark"),
    "help-plane-sum-gone": (None, "plane", "dark"),
    "help-plane-sum-one": (None, "plane", "dark"),
    "logs-planes": (None, "logs", "dark"),
    "plane-sum-rauto": (None, "plane", "dark"),
    "plane-sum-rauto-fail-line": (None, "plane", "dark"),
    "plane-sum-rauto-restore": (None, "plane", "dark"),
    "plane-sum-rauto-list": (None, "plane", "dark"),
    "plane-sum-limit-fail": (None, "plane", "dark"),
    # A batch whose angle source does not answer.
    "plane-batch-limit-silent-ready": (None, "plane", "dark"),
    "plane-batch-limit-silent-running": (None, "plane", "dark"),
    "plane-batch-limit-silent-search-free": (None, "plane", "dark"),
    "plane-sum-limit-silent": (None, "plane", "dark"),
    "plane-sum-limit-silent-one": (None, "plane", "dark"),
    "plane-sum-limit-fail-one": (None, "plane", "dark"),
    "plane-sum-limit-fail-line": (None, "plane", "dark"),
    "plane-sum-test": (None, "plane", "dark"),
    "plane-sum-test-fail": (None, "plane", "dark"),
    "plane-sum-test-fail-line": (None, "plane", "dark"),
    "plane-sum-test-one": (None, "plane", "dark"),
    "plane-sum-rauto-old": (None, "plane", "dark"),
    "plane-sum-rauto-restore-one": (None, "plane", "dark"),
    "plane-sum-rauto-format-1": (None, "plane", "dark"),
    "plane-sum-rauto-format-1-one": (None, "plane", "dark"),
    "plane-sum-rauto-since-one": (None, "plane", "dark"),
    "plane-sum-limit-free": (None, "plane", "dark"),
    "plane-sum-limit": (None, "plane", "dark"),
    "plane-sum-limit-skipped": (None, "plane", "dark"),
    "plane-sum-limit-unread": (None, "plane", "dark"),
    "plane-sum-test-rail": (None, "plane", "dark"),
    "plane-sum-test-fail-volt": (None, "plane", "dark"),
    "plane-sum-rauto-since": (None, "plane", "dark"),
    "plane-sum-rauto-missing": (None, "plane", "dark"),
    "plane-sum-node-test": (None, "plane", "dark"),
    "plane-sum-node-test-one": (None, "plane", "dark"),
    "plane-batch-plane": (None, "plane", "dark"),
    "plane-batch-runs-carrier": (None, "plane", "dark"),
    "plane-batch-center-carrier": (None, "plane", "dark"),
    "plane-batch-again": (None, "plane", "dark"),
    "plane-batch-centering": (None, "plane", "dark"),
    "plane-edit-page-name": (None, "plane", "dark"),
    "plane-batch-look": (None, "plane", "dark"),
    "plane-batch-refused": (None, "plane", "dark"),
    "plane-batch-maker": (None, "plane", "dark"),
    "plane-batch-running": (None, "plane", "dark"),
    "plane-batch-way-rudder": (None, "plane", "dark"),
    "plane-batch-other": (None, "plane", "dark"),
    "servo-limrun-ask-go": (None, "servo", "dark"),
    "plane-batch-left": (None, "plane", "dark"),
    "plane-batch-near-going": (None, "plane", "dark"),
    "plane-batch-near-stays": (None, "plane", "dark"),
    "plane-batch-near-node": (None, "plane", "dark"),
    "plane-batch-near-grant": (None, "plane", "dark"),
    "plane-batch-fail": (None, "plane", "dark"),
    "plane-batch-stop": (None, "plane", "dark"),
    "plane-batch-kept": (None, "plane", "dark"),
    "plane-batch-side": (None, "plane", "dark"),
    "plane-batch-one": (None, "plane", "dark"),
    "plane-batch-one-off": (None, "plane", "dark"),
    "plane-batch-one-free": (None, "plane", "dark"),
    "plane-batch-all-free": (None, "plane", "dark"),
    "plane-batch-wire": (None, "plane", "dark"),
    "plane-batch-center-narrow": (None, "plane", "dark"),
    "plane-batch-ready-way": (None, "plane", "dark"),
    "plane-batch-ready-narrow": (None, "plane", "dark"),
    "plane-batch-runs-narrow": (None, "plane", "dark"),
    "plane-batch-unsaved": (None, "plane", "dark"),
    "plane-batch-runs-lost": (None, "plane", "dark"),
    "plane-batch-no-goals": (None, "plane", "dark"),
    "plane-batch-ready-free": (None, "plane", "dark"),
    "plane-batch-ready-test": (None, "plane", "dark"),
    "plane-batch-ready-test-hv": (None, "plane", "dark"),
    "plane-batch-ready-test-low": (None, "plane", "dark"),
    "plane-batch-ready-test-on": (None, "plane", "dark"),
    "plane-batch-error": (None, "plane", "dark"),
    "plane-batch-upright": (None, "plane", "dark"),
    "plane-batch-end-open": (None, "plane", "dark"),
    "plane-batch-runs-writing": (None, "plane", "dark"),
    "plane-batch-again-bad": (None, "plane", "dark"),
    "plane-batch-left-out": (None, "plane", "dark"),
    "plane-batch-only": (None, "plane", "dark"),
    "plane-batch-fine-on": (None, "plane", "dark"),
    "plane-batch-fine-no-touch": (None, "plane", "dark"),
    "plane-batch-fine-pushed": (None, "plane", "dark"),
    "plane-batch-fine-linkage": (None, "plane", "dark"),
    "plane-batch-fine-up": (None, "plane", "dark"),
    "plane-batch-fine-limit": (None, "plane", "dark"),
    "plane-batch-fine-last": (None, "plane", "dark"),
    "plane-batch-fine-write": (None, "plane", "dark"),
    "plane-batch-fine-check": (None, "plane", "dark"),
    "plane-batch-fine-back": (None, "plane", "dark"),
    "plane-batch-fine-over": (None, "plane", "dark"),
    "plane-batch-fine-goes-off": (None, "plane", "dark"),
    "plane-batch-fine-stays-on": (None, "plane", "dark"),
    "plane-batch-fine-held-old": (None, "plane", "dark"),
    "plane-batch-fine-held-new": (None, "plane", "dark"),
    "plane-batch-fine-unknown": (None, "plane", "dark"),
    "plane-batch-fine-rudder": (None, "plane", "dark"),
    "plane-batch-node-fine-on": (None, "plane", "dark"),
    "plane-batch-node-fine-stays-on": (None, "plane", "dark"),
    "plane-batch-node-fine-unread": (None, "plane", "dark"),
    "plane-batch-node-runs": (None, "plane", "dark"),
    "plane-batch-node-runs-other": (None, "plane", "dark"),
    "plane-batch-node-ready": (None, "plane", "dark"),
    "plane-batch-node-away": (None, "plane", "dark"),
    "servo-hub-node-connecting": (None, "servo", "dark"),
    "servo-hub-node-taken": (None, "servo", "dark"),
    "plane-batch-node-wire": (None, "plane", "dark"),
    "plane-batch-node-note": (None, "plane", "dark"),
    "plane-batch-node-owed": (None, "plane", "dark"),
    "help-plane-accept": (None, "plane", "dark"),
    "plane-batch-node-plug": (None, "plane", "dark"),
    "plane-batch-node-unseen": (None, "plane", "dark"),
    "plane-batch-pass-plugged": (None, "plane", "dark"),
    "plane-batch-pass-last": (None, "plane", "dark"),
    "plane-batch-search-free": (None, "plane", "dark"),
    "plane-batch-search-end": (None, "plane", "dark"),
    "plane-batch-limit-center": (None, "plane", "dark"),
    "plane-batch-limit-only": (None, "plane", "dark"),
    "plane-batch-wire-one": (None, "plane", "dark"),
    "plane-batch-last-plug": (None, "plane", "dark"),
    "plane-batch-last-center": (None, "plane", "dark"),
    "plane-batch-last-side": (None, "plane", "dark"),
    "plane-batch-last-ready": (None, "plane", "dark"),
    "plane-batch-last-running": (None, "plane", "dark"),
    "plane-batch-last-way": (None, "plane", "dark"),
    "plane-batch-last-pass": (None, "plane", "dark"),
    "plane-batch-last-end": (None, "plane", "dark"),
    "plane-batch-fifth-side": (None, "plane", "dark"),
    "plane-batch-fifth-plug": (None, "plane", "dark"),
    "plane-batch-fifth-center": (None, "plane", "dark"),
    "plane-batch-fifth-ready": (None, "plane", "dark"),
    "plane-batch-fifth-running": (None, "plane", "dark"),
    "plane-batch-fifth-way": (None, "plane", "dark"),
    "plane-batch-fifth-pass": (None, "plane", "dark"),
    "plane-batch-first-ready": (None, "plane", "dark"),
    "plane-batch-first-running": (None, "plane", "dark"),
    "plane-batch-first-way": (None, "plane", "dark"),
    "plane-batch-first-pass": (None, "plane", "dark"),
    "plane-batch-limit-first-ready": (None, "plane", "dark"),
    "plane-batch-limit-first-running": (None, "plane", "dark"),
    "plane-batch-limit-first-pass": (None, "plane", "dark"),
    "plane-batch-limit-last-plug": (None, "plane", "dark"),
    "plane-batch-limit-last-center": (None, "plane", "dark"),
    "plane-batch-limit-last-ready": (None, "plane", "dark"),
    "plane-batch-limit-last-running": (None, "plane", "dark"),
    "plane-batch-limit-last-pass": (None, "plane", "dark"),
    "plane-batch-limit-last-end": (None, "plane", "dark"),
    "plane-batch-limit-fifth-plug": (None, "plane", "dark"),
    "plane-batch-limit-fifth-center": (None, "plane", "dark"),
    "plane-batch-limit-fifth-ready": (None, "plane", "dark"),
    "plane-batch-limit-fifth-running": (None, "plane", "dark"),
    "plane-batch-limit-fifth-pass": (None, "plane", "dark"),
    "plane-batch-askew": (None, "plane", "dark"),
    "plane-batch-held": (None, "plane", "dark"),
    "plane-batch-small": (None, "plane", "dark"),
    "plane-batch-steep": (None, "plane", "dark"),
    "plane-batch-ready-steep": (None, "plane", "dark"),
    "plane-batch-ready-vtail": (None, "plane", "dark"),
    "plane-batch-limit-centering": (None, "plane", "dark"),
    "plane-batch-limit-search-free": (None, "plane", "dark"),
    "plane-batch-limit-end": (None, "plane", "dark"),
    "plane-batch-end-pass": (None, "plane", "dark"),
    "plane-ask-aero": (None, "plane", "dark"),
    "plane-ask-delta": (None, "plane", "dark"),
    "plane-ask-heli": (None, "plane", "dark"),
    "plane-ask-table": (None, "plane", "dark"),
    "plane-rbmod": (None, "plane", "dark"),
    "plane-rbmod-port": (None, "plane", "dark"),
    "plane-rbmod-port-wide": (None, "plane", "dark"),
    "plane-full": (None, "plane", "dark"),
    "plane-full-name": (None, "plane", "dark"),
    "plane-new-name": (None, "plane", "dark"),
    "plane-new-target": (None, "plane", "dark"),
    "plane-new-saving": (None, "plane", "dark"),
    "plane-odd": (None, "plane", "dark"),
    "plane-edit-hub": (None, "servo", "dark"),
    "plane-edit-lose": (None, "plane", "dark"),
    "plane-edit-unplug": (None, "plane", "dark"),
    "plane-edit-unbound": (None, "plane", "dark"),
    "plane-nocard": (None, "plane", "dark"),
    "plane-none": (None, "plane", "dark"),
    "plane-edit-changed": (None, "plane", "dark"),
    "plane-edit-keypad": (None, "plane", "dark"),
    "plane-edit-rudder": (None, "plane", "dark"),
    "plane-edit-select": (None, "plane", "dark"),
    "plane-edit-type": (None, "plane", "dark"),
    # The videos' views of the SERVO hub, RUDDER and its ANGLE SOURCE
    # list with the tester on the rbmod carrier's PROG PORT 1.
    "servo-hub-rbmod-port": (None, "servo", "dark"),
    "servo-kst-portlist-rbmod": (None, "servo", "dark"),
    # PORT's list beside J1 and J2 with J1-4 refused: its reason wraps.
    "servo-port-rbmod-refused": (None, "servo", "dark"),
    "servo-hitec-portlist-rbmod": (None, "servo", "dark"),
    "servo-rudder-rbmod": (None, "servo", "dark"),
    "servo-rudder-angle-rbmod": (None, "servo", "dark"),
    # RECEIVER's and SERVO NODE's guides, their other pages and states.
    "help-receiver-2": (None, "analyser", "dark"),
    "help-receiver-module": (None, "analyser", "dark"),
    "help-receiver-module-2": (None, "analyser", "dark"),
    "help-receiver-raw": (None, "analyser", "dark"),
    "help-receiver-raw-2": (None, "analyser", "dark"),
    "help-receiver-ppm": (None, "analyser", "dark"),
    "help-receiver-map": (None, "analyser", "dark"),
    "help-receiver-map-2": (None, "analyser", "dark"),
    "help-receiver-none": (None, "analyser", "dark"),
    "help-receiver-pass": (None, "analyser", "dark"),
    "help-servo-node-2": (None, "servo-node", "dark"),
    "help-servo-node-pass": (None, "servo-node", "dark"),
    "help-servo-node-pass-2": (None, "servo-node", "dark"),
    "help-servo-node-power": (None, "servo-node", "dark"),
    "help-servo-node-power-2": (None, "servo-node", "dark"),
    "help-servo-node-graph": (None, "servo-node", "dark"),
    "help-servo-node-graph-2": (None, "servo-node", "dark"),
    "help-servo-node-log": (None, "servo-node", "dark"),
    "help-servo-node-log-2": (None, "servo-node", "dark"),
    "help-servo-node-test": (None, "servo-node", "dark"),
    "help-servo-node-test-2": (None, "servo-node", "dark"),
    "help-servo-node-test-3": (None, "servo-node", "dark"),
    "help-servo-node-test-run": (None, "servo-node", "dark"),
    "help-servo-node-bus": (None, "servo-node", "dark"),
    "help-servo-node-bus-2": (None, "servo-node", "dark"),
    "help-servo-node-rail": (None, "servo-node", "dark"),
    "help-servo-node-channel": (None, "servo-node", "dark"),
    "help-servo-node-channel-2": (None, "servo-node", "dark"),
    # The menu's guide at pages 2 to 4, and MOTOR & ESC's band with the
    # widest row of chips: a clock of 10 hours, ARMED MOTOR, FAULT 7F,
    # BENCH and LINK.
    "help-overview-2": (None, "overview", "dark"),
    "help-overview-3": (None, "overview", "dark"),
    "help-overview-4": (None, "overview", "dark"),
    "help-band-worst": (None, "motor", "dark"),
    # The other pages of SETUP's, OUTPUTS', LOGS' and FILES' guides, in
    # each state that has its own: a list, SENSORS on its first entry,
    # WIRELESS on the IMU and on the Dial, the carrier's tiles, a PROG
    # PORT entry, the grid view, the carrier, a paged list, the import view
    # and the plot
    # (render_help_base() names the view each opens over).
    "help-setup-2": (None, "setup", "dark"),
    "help-setup-rbmod-2": (None, "setup", "dark"),
    "help-setup-list": (None, "setup", "dark"),
    "help-setup-list-2": (None, "setup", "dark"),
    "help-setup-sensors": (None, "setup", "dark"),
    "help-setup-scanner": (None, "setup", "dark"),
    "help-setup-bus-sensor": (None, "setup", "dark"),
    "help-setup-sensors-2": (None, "setup", "dark"),
    "help-setup-wireless-imu": (None, "setup", "dark"),
    "help-setup-wireless-dial": (None, "setup", "dark"),
    "help-setup-wireless-pnode": (None, "setup", "dark"),
    "help-setup-wireless-bal": (None, "setup", "dark"),
    "help-setup-wireless-ang": (None, "setup", "dark"),
    "help-setup-wireless-srv": (None, "setup", "dark"),
    "help-setup-wireless-printer": (None, "setup", "dark"),
    "help-setup-wireless-search": (None, "setup", "dark"),
    "help-setup-wireless-search-2": (None, "setup", "dark"),
    "help-outputs-2": (None, "outputs", "dark"),
    "help-outputs-port": (None, "outputs", "dark"),
    "help-outputs-port-2": (None, "outputs", "dark"),
    "help-outputs-grid": (None, "outputs", "dark"),
    "help-outputs-odd-2": (None, "outputs", "dark"),
    "help-outputs-rbmod": (None, "outputs", "dark"),
    "help-outputs-rbmod-port": (None, "outputs", "dark"),
    "help-logs-2": (None, "logs", "dark"),
    "help-logs-pages-2": (None, "logs", "dark"),
    "help-logs-import": (None, "logs", "dark"),
    "help-logs-import-2": (None, "logs", "dark"),
    "help-logs-plot": (None, "logs", "dark"),
    "help-logs-plot-2": (None, "logs", "dark"),
    # LOGS' plot opened by the import's PLOT, and its guide: BACK to the
    # import view.
    "logs-plot-import": (None, "logs", "dark"),
    "help-logs-plot-import": (None, "logs", "dark"),
    # The graph's guide: a LIMIT RUN's pages, RUDDER AUTO's second with
    # its tabs.
    "help-logs-limit-graph": (None, "logs", "dark"),
    "help-logs-limit-graph-2": (None, "logs", "dark"),
    "help-logs-ruddr-search-2": (None, "logs", "dark"),
    # The comparison's COMPARE panel with its 4 rows, and the guide's
    # pages over the comparison and over the panel.
    "logs-compare-panel": (None, "logs", "dark"),
    "help-logs-compare": (None, "logs", "dark"),
    "help-logs-compare-2": (None, "logs", "dark"),
    "help-logs-compare-panel": (None, "logs", "dark"),
    "help-logs-compare-panel-2": (None, "logs", "dark"),
    "help-logs-table": (None, "logs", "dark"),
    "help-logs-table-2": (None, "logs", "dark"),
    # A SERVO run over its pulse: its second page names RISING and
    # FALLING.
    "help-logs-servo-pulse-2": (None, "logs", "dark"),
    "help-files-2": (None, "files", "dark"),
    "help-files-3": (None, "files", "dark"),
    # SERVO's guide: LIVE's READY and controls pages, each task's own
    # pages, RUDDER's with AUTO's box too.
    "help-servo-2":            (None, "servo", "dark"),
    "help-servo-3":            (None, "servo", "dark"),
    "help-servo-test":         (None, "servo", "dark"),
    "help-servo-hub":          (None, "servo", "dark"),
    # PORT's list with no output bound as SERVO PWM: its first entry
    # opens OUTPUTS.
    "servo-port-nopin":        (None, "servo", "dark"),
    # SWEEP's and LIMIT RUN's screens SAFE, and the guide over each.
    "servo-sweep-safe":        (None, "servo", "dark"),
    "servo-limcard":           (None, "servo", "dark"),
    "help-servo-sweepfn":      (None, "servo", "dark"),
    "help-servo-limrun":       (None, "servo", "dark"),
    "help-servo-hub-2":        (None, "servo", "dark"),
    "help-servo-rudder":       (None, "servo", "dark"),
    "help-servo-rudder-2":     (None, "servo", "dark"),
    "help-servo-rudder-4":     (None, "servo", "dark"),
    "help-servo-rudder-auto":  (None, "servo", "dark"),
    "help-servo-output":       (None, "servo", "dark"),
    "help-servo-output-2":     (None, "servo", "dark"),
    "help-servo-sweep":        (None, "servo", "dark"),
    "help-servo-dut":          (None, "servo", "dark"),
    # SUPPLY's guide: the rail's two pages, and the SETTINGS list's two at
    # its top and at the PD mini's heading.
    "help-supply-2":           (None, "supply", "dark"),
    "help-supply-3":           (None, "supply", "dark"),
    "help-supply-settings":    (None, "supply", "dark"),
    "help-supply-settings-2":  (None, "supply", "dark"),
    "help-supply-pdmini":      (None, "supply", "dark"),
    # The rail's page after a run: GRAPH right of RESET PEAKS.
    "help-supply-graph-3":     (None, "supply", "dark"),
    # MOTOR & ESC's LIVE page after a run, SAFE: GRAPH beside RENAME LOG.
    "help-motor-graph":        (None, "motor", "dark"),
    "help-supply-pdmini-2":    (None, "supply", "dark"),
    # MOTOR & ESC's guide: the rail's page, PROGRAM's and the OPTIONS
    # list's; ESC STICK's on the makers, a maker's models, a profile with
    # manual steps and the OPTIONS list.
    "help-motor-2":            (None, "motor", "dark"),
    "help-motor-program":      (None, "motor", "dark"),
    "help-motor-program-2":    (None, "motor", "dark"),
    "help-motor-settings":     (None, "motor", "dark"),
    "help-motor-settings-2":   (None, "motor", "dark"),
    "help-motor-stick-2":      (None, "motor", "dark"),
    "help-motor-stick-list":   (None, "motor", "dark"),
    "help-motor-stick-list-2": (None, "motor", "dark"),
    "help-motor-stick-models": (None, "motor", "dark"),
    "help-motor-stick-hand-2": (None, "motor", "dark"),
    "help-motor-stick-timing": (None, "motor", "dark"),
    "help-motor-stick-timing-2": (None, "motor", "dark"),
    # ESC STICK > Great Planes: model rows with the MANUAL tag and the
    # longest reason beside their family.
    "motor-stick-greatplanes": (None, "motor", "dark"),
    # ESC STICK > Sunrise > Sunrise PRO HV 180A OPTO: the longest crumb of
    # a model that runs and its family, 97 cells in German, cut to whole
    # words.
    "motor-stick-crumb": (None, "motor", "dark"),
    # ESC STICK > Flycolor > FlyDragon Lite+ 40A: BEEP MIN and LONG from
    # the profile's measured beep lengths in the side column.
    "motor-stick-flydragon": (None, "motor", "dark"),
    # The same model's run inside a beep of item 3's group, and its end.
    "motor-stick-flydragon-run": (None, "motor", "dark"),
    "motor-stick-flydragon-done": (None, "motor", "dark"),
    # A tap on ARM and on OUTPUT ON, released before 2s: the button's hint
    # in the alert band.
    "hold-hint-arm":    (None, "motor", "dark"),
    "hold-hint-output": (None, "supply", "dark"),
    # MOTOR & ESC's SETTINGS list: a pulse typed less than 100us from the
    # other one, refused with its reason.
    "motor-settings-gap-idle": (None, "motor", "dark"),
    "motor-settings-gap-full": (None, "motor", "dark"),
    # Tap pin's keypad with GP23 typed: refused, with the pins it takes.
    "setup-tap-why": (None, "setup", "dark"),
    # SUPPLY's list at the PD mini with a programming port holding the
    # supply, the rows locked, and stored on one pin for both.
    "supply-pdmini-locked": (None, "supply", "dark"),
    # SUPPLY's list dragged to its middle: the trips and the questions.
    "supply-settings-mid": (None, "supply", "dark"),
    "supply-pdmini-same": (None, "supply", "dark"),
    "band-fault-all":   (None, "overview", "dark"),
    "band-hwstop-all":  (None, "overview", "dark"),
    "band-nolink":      (None, "overview", "sim"),
    "band-bench":       (None, "overview", "dark"),
    "band-sim":         (None, "overview", "sim"),
    # The mode chip of a build with RCBENCH_TOUCH_INJECTOR, an injector
    # attached.
    "band-inject":      (None, "overview", "dark"),
    # The mode chip of the IOmcu on its logic analyser image.
    "band-la":          (None, "overview", "dark"),
    # IOMCU's other states: a raw capture waiting while a save fetches,
    # recording while the fetch waits, no capture while the files are
    # written, and a save that found no card.
    "iomcu-la-wait":    (None, "iomcu", "dark"),
    "iomcu-la-run":     (None, "iomcu", "dark"),
    "iomcu-la-idle":    (None, "iomcu", "dark"),
    "iomcu-la-failed":  (None, "iomcu", "dark"),
    "updates-rbmod-newer":   (None, "updates", "dark"),
    "iomcu-carrier-wait":    (None, "iomcu", "dark"),
    "iomcu-carrier-offered": (None, "iomcu", "dark"),
    "band-armed-all":   (None, "overview", "dark"),
    "band-armed-sim":   (None, "overview", "sim"),
    "band-clock":       (None, "overview", "dark"),
    # SAFE MOVE, and SAFE PROG with the port's number not known.
    "band-safe-move":   (None, "overview", "dark"),
    # The arm chip with the servo node: ARMED MOTOR + NODE, ARMED NODE,
    # CONFIRM ON NODE and NODE LOST, each with its box.
    "band-supply-held":  (None, "overview", "dark"),
    "band-safe-supply":  (None, "overview", "dark"),
    "band-supply-node":  (None, "overview", "dark"),
    "band-node-only":    (None, "overview", "dark"),
    "band-node-wide":    (None, "overview", "dark"),
    # SAFE with the node's rail on, and with a port on alone.
    "band-node-rail":    (None, "overview", "dark"),
    "band-node-port":    (None, "overview", "dark"),
    "band-safe-any":    (None, "overview", "dark"),
    # The servo chip's box for an id set by NEW ID, for one picked and for
    # one typed.
    "band-servo-new":   (None, "overview", "dark"),
    "band-servo-pick":  (None, "overview", "dark"),
    "band-servo-typed": (None, "overview", "dark"),
    "band-link-refused-max": (None, "overview", "dark"),
    "wifi-unavailable": (None, "wifi", "dark"),
    "wifi-ap-kept":     (None, "wifi", "dark"),
    "wifi-kept-both":   (None, "wifi", "dark"),
    "wifi-key-kept-code": (None, "wifi", "dark"),
    "wifi-kept-code-long": (None, "wifi", "dark"),
    "wifi-kept-code-off": (None, "wifi", "dark"),
    "wifi-writes-code-long": (None, "wifi", "dark"),
    "wifi-save-failed": (None, "wifi", "dark"),
    "wifi-coproc":      (None, "wifi", "dark"),
    # Browser writes ACCESS CODE with the code switch off, and OFF.
    "wifi-writes-one":  (None, "wifi", "dark"),
    "wifi-writes-code": (None, "wifi", "dark"),
    "wifi-writes-off":  (None, "wifi", "dark"),
    "updates-joining":  (None, "updates", "dark"),
    "updates-unexpected": (None, "updates", "dark"),
    "updates-nonet":    (None, "updates", "dark"),
    "updates-blocked":  (None, "updates", "dark"),
    # TESTING at GitHub's request limit, a running version that did not
    # parse, and a newer release past the panel's release line.
    "updates-limit":    (None, "updates", "dark"),
    "updates-unversioned": (None, "updates", "dark"),
    "updates-past-line": (None, "updates", "dark"),
    # Every other state of UPDATES' IOmcu section.
    "updates-cu-older":    (None, "updates", "dark"),
    "updates-cu-rebuilt":  (None, "updates", "dark"),
    "updates-cu-noimage":  (None, "updates", "dark"),
    "updates-cu-busy":     (None, "updates", "dark"),
    "updates-cu-nolink":   (None, "updates", "dark"),
    "updates-cu-unknown":  (None, "updates", "dark"),
    "updates-cu-checking": (None, "updates", "dark"),
    "updates-cu-failed":   (None, "updates", "dark"),
    "updates-cu-usb":      (None, "updates", "dark"),
    "updates-cu-noboard":  (None, "updates", "dark"),
    "updates-cu-rbmod":    (None, "updates", "dark"),
    "layout-module":       (None, "layout", "dark"),
    # The carrier's version refused by a busy IOmcu, and a tap on it while
    # locked: a supply on, an IOmcu before 4.61, none answering; the port
    # drawing and PORT's list on a V1.
    "layout-rbmod-busy":   (None, "layout", "dark"),
    "layout-rbmod-v1-live": (None, "layout", "dark"),
    "layout-rbmod-old":    (None, "layout", "dark"),
    "layout-rbmod-link":   (None, "layout", "dark"),
    # The notice at a link-up that read another version than the one kept.
    "layout-rbmod-v1-followed": (None, "layout", "dark"),
    "outputs-rbmod-port-v1": (None, "outputs", "dark"),
    "servo-port-rbmod-v1": (None, "servo", "dark"),
    "servo-port-rbmod-unread": (None, "servo", "dark"),
    "servo-kst-portlist-unread-rbmod": (None, "servo", "dark"),
    "outputs-rbmod-port-unread": (None, "outputs", "dark"),
    "updates-cu-unsafe":   (None, "updates", "dark"),
    "updates-cu-radio":    (None, "updates", "dark"),
    "updates-cu-install":  (None, "updates", "dark"),
    # The C6 RADIO row's update running, no image carried, a failed link.
    "updates-c6-progress": (None, "updates", "dark"),
    "updates-c6-reinstall": (None, "updates", "dark"),
    "updates-dial-k518":   (None, "updates", "dark"),
    "updates-dial-usb":    (None, "updates", "dark"),
    "updates-dial-ready":  (None, "updates", "dark"),
    "updates-dial-reinstall": (None, "updates", "dark"),
    "updates-dial-connecting": (None, "updates", "dark"),
    "updates-dial-progress": (None, "updates", "dark"),
    "updates-node-ready":  (None, "updates", "dark"),
    "updates-node-connecting": (None, "updates", "dark"),
    "updates-node-progress": (None, "updates", "dark"),
    "updates-node-display": (None, "updates", "dark"),
    "updates-node-ws185":  (None, "updates", "dark"),
    "updates-node-ws169":  (None, "updates", "dark"),
    "updates-c6-noimage":  (None, "updates", "dark"),
    "updates-c6-failed":   (None, "updates", "dark"),
    "updates-c6-noram":    (None, "updates", "dark"),
    "updates-c6-btoff":    (None, "updates", "dark"),
    # The rows of the bound nodes with no version, and the angle node alone.
    "updates-usb-silent":  (None, "updates", "dark"),
    "updates-usb-angle":   (None, "updates", "dark"),
    # UPDATES' steps: every tag and every line of the card.
    "updates-wiz-dnode":      (None, "updates", "dark"),
    "updates-wiz-ws185":      (None, "updates", "dark"),
    "updates-wiz-ws169":      (None, "updates", "dark"),
    "updates-wiz-dev-download": (None, "updates", "dark"),
    "updates-wiz-dev-card":   (None, "updates", "dark"),
    "updates-wiz-dev-ram":    (None, "updates", "dark"),
    "updates-wiz-dev-nosig":  (None, "updates", "dark"),
    "updates-wiz-c6-check":   (None, "updates", "dark"),
    "updates-wiz-wait-iomcu": (None, "updates", "dark"),
    "updates-wiz-wait-node":  (None, "updates", "dark"),
    "updates-wiz-failed":     (None, "updates", "dark"),
    "updates-wiz-older":      (None, "updates", "dark"),
    "updates-wiz-cu-busy":    (None, "updates", "dark"),
    "updates-wiz-pending":    (None, "updates", "dark"),
    "updates-wiz-c6-running": (None, "updates", "dark"),
    "updates-wiz-dl-held":    (None, "updates", "dark"),
    "updates-wiz-absent-a":   (None, "updates", "dark"),
    "updates-wiz-absent-b":   (None, "updates", "dark"),
    "updates-wiz-absent-c":   (None, "updates", "dark"),
    "updates-wiz-c6-noram":   (None, "updates", "dark"),
    "updates-wiz-absent-d":   (None, "updates", "dark"),
    "updates-wiz-capped":     (None, "updates", "dark"),
    # The last card's headings and lines: a Dial OFF on WIRELESS, a
    # balance node without Bluetooth LE, every step current, no check
    # since the start, a failed install.
    "updates-wiz-off":        (None, "updates", "dark"),
    "updates-wiz-no-ble":     (None, "updates", "dark"),
    "updates-wiz-all-current": (None, "updates", "dark"),
    "updates-wiz-no-check":   (None, "updates", "dark"),
    "updates-wiz-inst-failed": (None, "updates", "dark"),
    "upd-remind-blocked": (None, "upd-remind", "dark"),
    # The warning on leaving SETUP with a save refused and the bench ARMED.
    "setup-leave-armed": (None, "setup", "dark"),
    # MOTOR & ESC's SETTINGS list scrolled to its end with a change not
    # saved, and the leave warning its home tag opens over it.
    "motor-settings-end": (None, "motor", "dark"),
    "motor-settings-leave": (None, "motor", "dark"),
    # The bus fault's other two verdicts and its other four controller
    # states, so every meaning and check is measured where it wraps.
    # A silent echo run from an IOmcu that answered its status: the hold.
    "busfault-silent-answered": (None, "busfault", "dark"),
    "busfault-lossy":   (None, "busfault", "dark"),
    "busfault-dropped": (None, "busfault", "dark"),
    "busfault-lost-rejoin":  (None, "busfault", "dark"),
    "busfault-lost-stopped": (None, "busfault", "dark"),
    "busfault-lost-unknown": (None, "busfault", "dark"),
    # RECONNECT offered over the start-up test's verdict.
    "busfault-back-test": (None, "busfault", "dark"),
    # SUPPLY's MODE card after either trip, its line under the label.
    # SUPPLY's LIVE and SETTINGS with the output switched off, and RUDDER
    # with AUTO's box while SAFE: the views SERVO's and SUPPLY's guides
    # open over (render_help_base()).
    # The 4S LiPo watch's other words: too low for a 4S pack, too high, and
    # the menu without a reading.
    "supply-rbmod-pack-deep": (None, "supply", "dark"),
    "supply-rbmod-pack-high": (None, "supply", "dark"),
    "overview-pack-blind": (None, "overview", "dark"),
    "overview-pack-low": (None, "overview", "dark"),
    "supply-off":          (None, "supply", "dark"),
    "supply-settings-off": (None, "supply", "dark"),
    "servo-rudder-auto-safe": (None, "servo", "dark"),
    # RUDDER AUTO's guide at its READY page.
    "help-servo-rudder-auto-3": (None, "servo", "dark"),
    # KST's and HITEC's guide: the SERVO tab's two pages, the READY card's
    # with the footer's WRITE, and a tab of values (TUNE, TRAVEL) with the
    # READY card's.
    "help-servo-kst-2":   (None, "servo", "dark"),
    "help-servo-kst-3":   (None, "servo", "dark"),
    "help-servo-kst-tune":   (None, "servo", "dark"),
    "help-servo-kst-tune-2": (None, "servo", "dark"),
    # KST's SERVO tab after a read: LEAVE in CONNECT's place.
    "help-servo-kst-read":   (None, "servo", "dark"),
    "help-servo-hitec":   (None, "servo", "dark"),
    "help-servo-hitec-2": (None, "servo", "dark"),
    "help-servo-hitec-3": (None, "servo", "dark"),
    "help-servo-hitec-travel":   (None, "servo", "dark"),
    "help-servo-hitec-travel-2": (None, "servo", "dark"),
    # HITEC's SERVO tab with a D485HW read: FILES in SERIES' place.
    "help-servo-hitec-read":     (None, "servo", "dark"),
    # The port's button as ABORT, WAIT and RELEASE PORT: KST working, HITEC
    # reading and leaving on a servo powered by hand, and a port another
    # session holds.
    "help-servo-kst-working":    (None, "servo", "dark"),
    "help-servo-hitec-reading":  (None, "servo", "dark"),
    "help-servo-hitec-leaving":  (None, "servo", "dark"),
    "help-servo-hitec-other":    (None, "servo", "dark"),
    # WI-FI's guide with the radio off at pages 2 and 3, with the access
    # point up, joined, and with Browser writes HOLD at both pages;
    # UPDATES' at page 2, with a newer release found, and over OPTIONS;
    # SINGLE UPDATES' at pages 1 and 2.
    "help-wifi-2":        (None, "wifi", "dark"),
    "help-wifi-3":        (None, "wifi", "dark"),
    "help-wifi-ap":       (None, "wifi", "dark"),
    "help-wifi-joined":   (None, "wifi", "dark"),
    "help-wifi-hold":     (None, "wifi", "dark"),
    "help-wifi-hold-2":   (None, "wifi", "dark"),
    "help-updates-2":     (None, "updates", "dark"),
    "help-updates-newer-2": (None, "updates", "dark"),
    "help-updates-settings":   (None, "updates", "dark"),
    "help-updates-settings-2": (None, "updates", "dark"),
    "help-updates-devices": (None, "updates", "dark"),
    "help-updates-node": (None, "updates", "dark"),
    "help-updates-single":   (None, "updates", "dark"),
    "help-updates-single-2": (None, "updates", "dark"),
    # The card's page over the last card with a step skipped, without a
    # home network, and while the Dial asks for its press.
    "help-updates-done-2": (None, "updates", "dark"),
    "help-updates-nonet-2": (None, "updates", "dark"),
    "help-updates-ask-2": (None, "updates", "dark"),
    # TEST's guide at its READY page, and TEST's list at LENGTH AND TIMING
    # and at its end.
    "help-servo-test-2": (None, "servo", "dark"),
    "servo-test-settings-length": (None, "servo", "dark"),
    "servo-test-settings-end": (None, "servo", "dark"),
    # TYPE ID's keyboard on the SERVO LABEL list: an id typed, and
    # one refused with the serial's line.
    "servo-label-type": (None, "servo", "dark"),
    # The hub's list from TRAVEL down, the rows above the device under test.
    "servo-label-travel": (None, "servo", "dark"),
    "servo-label-refused": (None, "servo", "dark"),
    # SUPPLY's TABLE; LIVE with a programming port holding the supply; and
    # SETTINGS with the PD mini's RESET PD MINI and the longest save line.
    "supply-table":     (None, "supply", "dark"),
    "supply-port":      (None, "supply", "dark"),
    "supply-offline-settings": (None, "supply", "dark"),
    # The SERVO PROGRAMMER's notes turned to their second page, where they
    # take more rows than there are above the message; a tap on notes that
    # fit on one page, which turns nothing.
    "servo-kst-file-locked-p2": (None, "servo", "dark"),
    "servo-kst-read-p2": (None, "servo", "dark"),
    "servo-kst-doubt-p2": (None, "servo", "dark"),
    # The analyser on a frame the receiver flags as lost.
    "analyser-lost":    (None, "analyser", "dark"),
    # The MAPPING tab with 8 outputs at their widest on an ARMED bench, with
    # none, without a binding from the IOmcu, with pages that describe none,
    # and with ARM held for 1s.
    "analyser-map-odd": (None, "analyser", "dark"),
    "analyser-map-arming": (None, "analyser", "dark"),
    # RECEIVER's servo supply alone in its row, on.
    "analyser-sup-on-safe-ch": (None, "analyser", "dark"),
    # The SERVO screen's OUTPUT page with the frame rate refused and with an
    # IOmcu that cannot set it; the HV warning with the output on.
    "servo-rate-refused": (None, "servo", "dark"),
    "servo-rate-unsupported": (None, "servo", "dark"),
    "servo-hv-live":    (None, "servo", "dark"),
    # TEST after a run by movements and LIMIT RUN after a run on PROG
    # PORT: the cards' summaries and state lines; LIMIT RUN's list on the
    # port, SEARCH + PROGRAM and SERVO PULSES chosen.
    "servo-test-done":  (None, "servo", "dark"),
    "servo-limrun-card": (None, "servo", "dark"),
    "servo-limrun-settings": (None, "servo", "dark"),
    # FILES' other states: the bench's folders, a pane reading, an empty
    # folder and one of a hidden file only, no USER LOG FOLDER, each
    # refusal of the message line, a folder made, RENAME's keyboard and the
    # question of a folder.
    "files-bench": (None, "files", "dark"),
    "files-reading": (None, "files", "dark"),
    "files-empty": (None, "files", "dark"),
    "files-hidden": (None, "files", "dark"),
    "files-nofolder": (None, "files", "dark"),
    "files-exists": (None, "files", "dark"),
    "files-busy": (None, "files", "dark"),
    "files-fixed": (None, "files", "dark"),
    "files-locked": (None, "files", "dark"),
    "files-made": (None, "files", "dark"),
    "files-rename": (None, "files", "dark"),
    "files-delete-folder": (None, "files", "dark"),
    # The text viewer's other states: reading, a file with a NUL byte, mixed
    # line ends, an empty file, and FILES' refusal of a file over 1MiB.
    "files-view-reading": (None, "files", "dark"),
    "files-view-binary": (None, "files", "dark"),
    "files-view-mixed": (None, "files", "dark"),
    "files-view-empty": (None, "files", "dark"),
    "files-view-toolarge": (None, "files", "dark"),
    # The editor's other states: REVERT's question and the one over an
    # open, saving, saved, an ESC profile saved, SAVE on no change, SAVE
    # shut while ARMED, the card pulled, a key refused at 1MiB and at
    # 65,536 line ends, and SAVE refused on a NUL in the first 4kB.
    "files-edit-revert": (None, "files", "dark"),
    "files-edit-open": (None, "files", "dark"),
    "files-edit-saving": (None, "files", "dark"),
    "files-edit-saved": (None, "files", "dark"),
    # SAVE over a file the Wi-Fi page wrote since it was read: STAY or
    # READ AGAIN.
    "files-edit-changed": (None, "files", "dark"),
    "files-edit-esc": (None, "files", "dark"),
    "files-edit-nochange": (None, "files", "dark"),
    "files-edit-armed": (None, "files", "dark"),
    "files-edit-card": (None, "files", "dark"),
    "files-edit-full": (None, "files", "dark"),
    "files-edit-lines": (None, "files", "dark"),
    "files-edit-nul": (None, "files", "dark"),
    # The editor's keyboard on its first page of marks (123), and with
    # Keyboard see-through at 25% and 50%.
    "files-edit-marks": (None, "files", "dark"),
    "files-edit-see25": (None, "files", "dark"),
    "files-edit-see50": (None, "files", "dark"),
}

# Every cat pose but the first, on OUTPUTS posed as "outputs" is:
# outputs-cat-1 and on, in tools/gen_cats.py's POSES order.  The first is the
# one every view draws where it fits.
FIT_ONLY.update({f"outputs-cat-{i}": (None, "outputs", "dark")
                 for i in range(1, len(gen_cats.POSES))})

# Views that open a drop-down, a chip's help bubble, the alert band, the
# text editor's question or its see-through keyboard over the screen: the
# list, the bubble, the band, the box or the keys cover the labels under it
# by design, so a fill drawn over a string is not a finding there.
OVERLAY_VIEWS = {"plane-batch-near", "plane-batch-near-going",
                 "plane-batch-near-stays", "plane-batch-near-node",
                 "plane-batch-near-grant",
                 "snode-source", "snode-test-list",
                 "outputs-protocol", "outputs-port-dshot", "outputs-take",
                 "outputs-take-last", "outputs-grid-take",
                 "outputs-rbmod-take", "outputs-rbmod-rx", "outputs-copy",
                 "outputs-grid-copy",
                 "layout-rbmod-v1-live", "layout-rbmod-old",
                 "layout-rbmod-link", "layout-rbmod-v1-followed",
                 "overview-pack-blind", "overview-pack-low",
                 "supply-rbmod-pack-low", "supply-rbmod-pack-blind",
                 "supply-rbmod-pack-deep", "supply-rbmod-pack-high",
                 "overview-alert", "hold-hint-arm", "hold-hint-output",
                 "setup-dim-stored",
                 "setup-folder", "servo-name", "files-new",
                 "setup-wireless-pnode-name", "setup-wireless-pnode-board",
                 "servo-label-pick", "servo-label-type",
                 "servo-label-refused",
                 "logs-plot-more", "logs-servo-more",
                 "logs-compare-pick", "logs-compare-panel",
                 "files-edit-unsaved", "files-edit-revert",
                 "files-edit-open", "files-edit-changed", "files-edit-see25",
                 "files-edit-see50", "printer-driver",
                 "setup-bus-sensor-choose", "setup-sensors-ina228-board",
                 "plane-new-target", "plane-edit-port", "plane-rbmod-port",
                 "plane-rbmod-port-wide",
                 "plane-edit-saved",
                 "plane-edit-select", "plane-edit-keypad"} | {
    name for name in (*SCREENS, *FIT_ONLY) if name.startswith("band-")}

# The screen guide's views over SETUP, OUTPUTS, LOGS, FILES, SERVO,
# SUPPLY, MOTOR & ESC, RECEIVER, SERVO NODE, WI-FI and UPDATES: the dock
# takes half the body, so the screen's strings on the other half are cut at
# its edge and the marks are drawn over them by design.  The fit check
# measures their dock, band and marks; the screen's own strings are measured
# in the view each opens over (render_help_base() in test/host/render_help.c).
GUIDE_VIEWS = {name for name in (*SCREENS, *FIT_ONLY)
               if name.startswith(("help-setup", "help-outputs", "help-logs",
                                   "help-files", "help-servo", "help-supply",
                                   "help-plane",
                                   "help-motor", "help-wifi",
                                   "help-receiver", "help-updates"))}

# English overflows the layout has for a time: (view, string, finding), word
# for word as --fit prints them; none today.  Each is a defect of the
# screen, listed here so the check holds every other string; none is a
# decision that the overflow is wanted.  An entry that --fit no longer
# finds fails, so the list cannot outlive its defects.  SETUP shows 65
# cells of a help line.
KNOWN_OVERFLOWS = set()


class Rect:
    """An axis-aligned rectangle of integer pixels."""
    def __init__(self, x, y, w, h):
        """A rectangle at (@p x, @p y) of @p w by @p h pixels."""
        self.x, self.y, self.w, self.h = x, y, w, h

    @property
    def r(self):
        """The right edge, exclusive."""
        return self.x + self.w

    @property
    def b(self):
        """The bottom edge, exclusive."""
        return self.y + self.h

    def inter(self, o):
        """The overlap with @p o, or None when there is none."""
        x0, y0 = max(self.x, o.x), max(self.y, o.y)
        x1, y1 = min(self.r, o.r), min(self.b, o.b)
        if x1 <= x0 or y1 <= y0:
            return None
        return Rect(x0, y0, x1 - x0, y1 - y0)

    def covers(self, o):
        """Whether this rectangle holds all of @p o."""
        return (self.x <= o.x and self.y <= o.y and self.r >= o.r
                and self.b >= o.b)

    def holds(self, px, py):
        """Whether the pixel (@p px, @p py) lies inside."""
        return self.x <= px < self.r and self.y <= py < self.b


def read_trace(path: pathlib.Path):
    """The traced frame.

    Its strings and shapes in drawing order, and the table IDs looked up while
    the view was set up and drawn.

    Returns:
        The items and the set of the table IDs used.
    """
    items, used = [], set()
    for line in path.read_text(encoding="utf-8").splitlines():
        if line.startswith("U "):
            used.add(line[2:].strip())
        elif line == "F":
            items = []
        elif line.startswith("B "):
            v = [int(t) for t in line.split()[1:9]]
            items.append(("B", Rect(*v[0:4]), Rect(*v[4:8])))
        elif line.startswith("T "):
            parts = line.split(" ", 13)
            v = [int(t) for t in parts[1:13]]
            box = Rect(*v[8:12]) if v[10] >= 0 else None
            items.append(("T", Rect(*v[0:4]), Rect(*v[4:8]), box,
                          parts[13]))
    return items, used


def ink(t, s):
    """The part of a string's box its characters cover.

    The box less the cells of its leading and trailing spaces, which a padded
    label carries.

    Returns:
        The box of the characters, as a Rect; None when the string is empty or
        holds only spaces.
    """
    n = len(s)
    if n == 0 or not s.strip():
        return None
    cell = t.w / n
    lead = n - len(s.lstrip(" "))
    trail = n - len(s.rstrip(" "))
    x0 = t.x + round(cell * lead)
    x1 = t.r - round(cell * trail)
    return Rect(x0, t.y, x1 - x0, t.h)


def painted_over(items, i, vis, s):
    """The first fill drawn after string i that covers part of its ink.

    None when the same string is drawn again in the same place after that fill.

    Returns:
        The box of the first fill that covers ink, as a Rect; None when no fill
        does.
    """
    t = items[i][1]
    k = ink(t, s)
    if k is None:
        return None
    k = k.inter(vis)
    if k is None or k.h <= 2 * SLACK_Y:
        return None
    core = Rect(k.x, k.y + SLACK_Y, k.w, k.h - 2 * SLACK_Y)
    for j in range(i + 1, len(items)):
        b = items[j]
        if b[0] != "B":
            continue
        hit = core.inter(b[1])
        if hit is None or b[2].inter(hit) is None:
            continue
        redrawn = any(items[m][0] == "T" and items[m][4] == s
                      and items[m][1].x == t.x and items[m][1].y == t.y
                      for m in range(j + 1, len(items)))
        if not redrawn:
            return b[2].inter(hit)
    return None


def guide_live(items):
    """The half of the body a guide's screen draws in, as a Rect.

    The half its dock's web line is not on.

    Returns:
        The rectangle of the live half; None when no string of the items starts
        with `More: ` or `Mehr: `.
    """
    for it in items:
        if it[0] == "T" and it[4].startswith(("More: ", "Mehr: ")):
            left = it[1].x < 512
            return Rect(496 if left else 0, 60, 528, 540)
    return None


def guide_badges(items):
    """The badges a guide's marks draw on the live half, as item indices.

    A badge is a digit 1 to 5 centered in a 28 x 28px box, drawn after the
    dock's web line (the marks come last) and inside the live half.

    Returns:
        The indices of the badges in `items`, in drawing order; empty when the
        screen has none.
    """
    live = guide_live(items)
    web = next((i for i, it in enumerate(items) if it[0] == "T"
                and it[4].startswith(("More: ", "Mehr: "))), None)
    if live is None or web is None:
        return []
    return [i for i, it in enumerate(items) if i > web and it[0] == "T"
            and it[3] is not None and it[3].w == 28 and it[3].h == 28
            and it[4] in ("1", "2", "3", "4", "5") and live.covers(it[3])]


def badge_problems(items):
    """The screen's strings a guide's badge covers, as (string, problem).

    A string counts where its characters show (ink(), cut to its clip, less
    SLACK_Y at top and bottom) and no fill drawn after it hides them.

    Returns:
        One (string, problem) for each string a badge covers; empty when none
        is.
    """
    problems = []
    for j in guide_badges(items):
        b, num = items[j][3], items[j][4]
        for i in range(j):
            it = items[i]
            if it[0] != "T":
                continue
            k = ink(it[1], it[4])
            k = k.inter(it[2]) if k is not None else None
            if k is None or k.h <= 2 * SLACK_Y:
                continue
            core = Rect(k.x, k.y + SLACK_Y, k.w, k.h - 2 * SLACK_Y)
            hit = core.inter(b)
            if hit is None:
                continue
            hidden = any(items[m][0] == "B" and items[m][1].covers(hit)
                         for m in range(i + 1, j))
            if not hidden:
                problems.append((it[4], "is under badge %s at x=%d y=%d"
                                 % (num, b.x, b.y)))
    return problems


def fit_problems(items, overlay=False, guide=False):
    """What overflows, as (string, problem) pairs.

    Width only: a language changes how long a string is, not how tall.  With @p
    overlay, a string a later fill covers is not a finding.  With @p guide, a
    string the screen draws inside the guide's live half is not measured: the
    view it opens over measures it.

    Returns:
        One (string, problem) for each string that overflows; empty when none
        does.
    """
    problems = []
    drawn = []          # (index, visible rect, string)
    live = guide_live(items) if guide else None
    for i, it in enumerate(items):
        if it[0] != "T":
            continue
        _, t, clip, box, s = it
        if live is not None and live.covers(clip):
            continue
        if (t.y + t.h <= clip.y or t.y >= clip.b
                or t.r <= clip.x or t.x >= clip.r):
            # Wholly outside its clip, such as a screen's string on the
            # half the screen guide's dock takes: not drawn at all.
            continue
        if box is not None and t.w > box.w:
            problems.append((s, "is %d px wide in a %d px box"
                             % (t.w, box.w)))
        elif t.x < clip.x or t.r > clip.r:
            problems.append((s, "is cut at the edge of its area "
                             "(%d to %d, area %d to %d)"
                             % (t.x, t.r, clip.x, clip.r)))
        # The shape it is printed on: the last one drawn under its start.
        px, py = t.x + min(4, max(t.w // 2, 0)), t.y + t.h // 2
        for j in range(i - 1, -1, -1):
            b = items[j]
            if (b[0] == "B" and b[1].w >= MIN_SHAPE and b[1].h >= MIN_SHAPE
                    and b[1].holds(px, py)):
                if t.r > b[1].r and b[1].r <= clip.r:
                    problems.append((s, "runs %d px past the shape it sits "
                                     "on" % (t.r - b[1].r)))
                break
        vis = t.inter(clip)
        if vis is None:
            continue
        over = None if overlay else painted_over(items, i, vis, s)
        if over is not None:
            problems.append((s, "is painted over from x=%d to %d by a fill "
                             "drawn after it" % (over.x, over.r)))
        core = Rect(vis.x, vis.y + SLACK_Y, vis.w, max(vis.h - 2 * SLACK_Y, 0))
        for k, other, os_ in drawn:
            hit = core.inter(other)
            if hit is None:
                continue
            # Painted over between the two is not drawn under the second.
            hidden = any(items[j][0] == "B" and items[j][1].covers(hit)
                         for j in range(k + 1, i))
            if not hidden:
                problems.append((s, "overlaps %r" % os_))
        drawn.append((i, Rect(vis.x, vis.y + SLACK_Y, vis.w,
                              max(vis.h - 2 * SLACK_Y, 0)), s))
    return problems


def judge(findings, known, views):
    """Tag every finding and name the stale waivers.

    @p findings is [(lang, view, string, why)].  A finding fails in either
    language unless @p known holds it word for word: a German finding that
    equals a known English one is the same string in the same place -- a
    number from the data, say -- and is the layout's, not the
    translation's.  Returns ([(tag, lang, view, string, why)], [stale])
    where tag is "FAIL" or "known" and stale is every entry of @p known for
    a view in @p views that English did not produce.

    Returns:
        The findings as (tag, lang, view, string, why), the tag `known` or
        `FAIL`, and the sorted waivers that no English finding uses.
    """
    english = {(v, s, w) for lang, v, s, w in findings if lang == "en"}
    judged = [("known" if (view, s, why) in known else "FAIL",
               lang, view, s, why) for lang, view, s, why in findings]
    stale = sorted(k for k in known if k[0] in views and k not in english)
    return judged, stale


#: A conversion of a table string, as printf() reads it.
CONVERSION = re.compile(
    r"%[-+ 0#]*(?:\d+|\*)?(?:\.(?:\d+|\*))?(?:hh|h|ll|l|z)?[sdiuxXcf]")


def literal_part(text: str) -> str:
    """The longest run of a table string that no conversion changes.

    Args:
        text: The string as the table holds it.

    Returns:
        The longest part between its conversions, a "%%" read as "%",
        its white space folded to single spaces; "" for a string of
        conversions only.
    """
    parts = [" ".join(p.replace("%%", "%").split())
             for p in CONVERSION.split(text)]
    return max(parts, key=len) if parts else ""


def undrawn(texts, used_in, drawn_in):
    """The looked-up strings that no view draws.

    A view that formats a string and never draws the result looks the
    string up as one that draws it does, so the lookup alone measures
    nothing.  A string counts as drawn when its literal_part() stands in
    the text of a view that looks it up, the view's strings joined by
    spaces in drawing order, which joins the rows of a wrapped string
    again.

    Args:
        texts: {ID: string} in the language.
        used_in: {view: IDs looked up}.
        drawn_in: {view: its drawn strings joined by spaces}.

    Returns:
        The IDs some view looks up and none draws, sorted.
    """
    looked_up, found = set(), set()
    for view, used in used_in.items():
        looked_up |= used
        text = drawn_in[view]
        found |= {n for n in used - found
                  if n in texts and literal_part(texts[n]) in text}
    return sorted(n for n in looked_up - found if n in texts)


def fit(views, langs) -> int:
    """Render every view in every language and report overflowing strings.

    Render every view in every language with the trace on and report
    every string that overflows.  An overflow fails in either language,
    except the English ones in KNOWN_OVERFLOWS and their German copies.  A
    table string with no declared width has to be drawn by some view, or
    nothing measures it: one that no view looks up fails, and so does one
    that views look up and none draws (undrawn()).

    Returns:
        1 when a check fails, else 0.
    """
    failed = False
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        exe = build(tmp, trace=True)
        ids = {}
        out = subprocess.run([str(exe), "--ids"], check=True,
                             capture_output=True, text=True).stdout
        for line in out.splitlines():
            _, name, cells = line.split()
            ids[name] = int(cells)
        seen = {lang: set() for lang in langs}
        drawn = {lang: set() for lang in langs}
        findings = []
        for lang in sorted(langs, key=lambda x: x != "en"):
            texts = {}
            out = subprocess.run([str(exe), "--texts", lang], check=True,
                                 capture_output=True, text=True).stdout
            for line in out.splitlines():
                _, name, text = line.split(" ", 2)
                texts[name] = text
            used_in, drawn_in = {}, {}
            for name in views:
                filename, screen, theme = {**SCREENS, **FIT_ONLY}[name]
                trace = tmp / f"{name}-{lang}.trace"
                render_one(exe, tmp, name, screen, theme, lang, trace)
                items, used = read_trace(trace)
                seen[lang] |= used
                used_in[name] = used
                drawn_in[name] = " ".join(
                    " ".join(i[4].split()) for i in items if i[0] == "T")
                found = fit_problems(items, name in OVERLAY_VIEWS,
                                     name in GUIDE_VIEWS)
                if name.startswith("help-"):
                    found += badge_problems(items)
                for s, why in found:
                    findings.append((lang, name, s, why))
            drawn[lang] = set(undrawn(
                {n: s for n, s in texts.items() if ids.get(n) == 0},
                used_in, drawn_in))
        judged, stale = judge(findings, KNOWN_OVERFLOWS, set(views))
        for tag, lang, name, s, why in judged:
            print(f"{tag} {lang} {name}: {s!r} {why}")
            failed = failed or tag == "FAIL"
        if "en" in langs:
            for name, s, why in stale:
                print(f"FAIL en {name}: {s!r} is in KNOWN_OVERFLOWS and "
                      f"no longer {why}; take it off the list")
                failed = True
        for lang in langs:
            if lang == "en":
                continue
            unmeasured = sorted(n for n, c in ids.items()
                                if c == 0 and n not in seen[lang])
            for n in unmeasured:
                print(f"FAIL {lang}: {n} has no declared width and no view "
                      "draws it")
                failed = True
        for lang in langs:
            for n in sorted(drawn[lang]):
                print(f"FAIL {lang}: {n} has no declared width; a view "
                      "looks it up and none draws it")
                failed = True
    if not failed:
        known = sum(1 for tag, *_ in judged if tag == "known")
        print("every string fits" if not known else
              f"every string fits, except the {known} known overflows above")
    return 1 if failed else 0


# The languages a golden is committed in, and where each set lives.
LANGS = {"en": ".", "de": "de"}


def main() -> int:
    """Render the screens, or check them with --check or --fit.

    Return the exit status.

    Returns:
        The exit status: 1 when a check fails, else 0.
    """
    ap = argparse.ArgumentParser()
    ap.add_argument("screens", nargs="*",
                    help=f"subset of {', '.join(SCREENS)} (default: all)")
    ap.add_argument("-o", "--output", type=pathlib.Path,
                    help="write a single screen here instead of docs/img/")
    ap.add_argument("--dir", type=pathlib.Path,
                    default=REPO / "docs" / "img")
    ap.add_argument("--lang", choices=sorted(LANGS) + ["all"], default="all",
                    help="language to render (default: all; German images go "
                         "to docs/img/de/)")
    ap.add_argument("--check", action="store_true",
                    help="fail if any render differs from the committed image")
    ap.add_argument("--fit", action="store_true",
                    help="fail if a string overflows where it is drawn, in "
                         "either language")
    args = ap.parse_args()

    if not shutil.which("cc"):
        sys.exit("no C compiler on PATH")

    wanted = args.screens or list(SCREENS)
    for name in wanted:
        # A FIT_ONLY view has no committed file: it is measured or written
        # where -o says.
        if name not in SCREENS and not (name in FIT_ONLY
                                         and (args.fit or args.output)):
            sys.exit(f"unknown screen {name!r}; expected one of "
                     f"{', '.join(SCREENS)}")
    langs = list(LANGS) if args.lang == "all" else [args.lang]
    if args.output and (len(wanted) != 1 or len(langs) != 1):
        sys.exit("--output takes exactly one screen and one --lang")

    if args.fit:
        # A subset is the views asked for; the whole run adds FIT_ONLY.
        return fit(wanted if args.screens else wanted + list(FIT_ONLY),
                   langs)

    try:
        from PIL import Image  # noqa: F401
    except ImportError:
        sys.exit("Pillow is required: pip install pillow")

    failed = False
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        exe = build(tmp)

        for lang in langs:
            for name in wanted:
                filename, screen, theme = {**SCREENS, **FIT_ONLY}[name]

                out = args.output or (args.dir / LANGS[lang] / filename)
                rendered = render_one(exe, tmp, name, screen, theme, lang)
                shown = f"{LANGS[lang]}/{out.name}".lstrip("./")

                if args.check:
                    # The unit tests cover what a screen decides; the golden
                    # image covers what it looks like.  Compare pixels rather
                    # than encoded bytes: PNG encoders differ between
                    # versions.
                    if not out.exists():
                        print(f"{out} does not exist; run tools/render_ui.py",
                              file=sys.stderr)
                        failed = True
                        continue
                    committed = Image.open(out).convert("RGB")
                    if committed.size != rendered.size:
                        print(f"{out} is {committed.size}, "
                              f"render is {rendered.size}",
                              file=sys.stderr)
                        failed = True
                        continue
                    a = committed.tobytes()
                    b = rendered.tobytes()
                    if a != b:
                        diff = sum(1 for i in range(0, len(a), 3)
                                   if a[i:i + 3] != b[i:i + 3])
                        print(f"{shown} is out of date: {diff:,} pixels "
                              "differ", file=sys.stderr)
                        failed = True
                    else:
                        print(f"{shown} matches")
                else:
                    out.parent.mkdir(parents=True, exist_ok=True)
                    rendered.save(out)
                    print(f"wrote {out}")

    if failed:
        print("\nRun tools/render_ui.py and review the new images.",
              file=sys.stderr)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
