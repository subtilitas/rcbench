# The host suite

How the tests on a PC are built, what they run against and what holds their
figures. [CONTRIBUTING.md](../../CONTRIBUTING.md) has the commands and the
rules, [Building: CI](../../docs/Building.md#ci) what runs when.

The host suite is more than 1,000 binaries, one line per case.
`test/host/CMakeLists.txt` lists them, one name a line, and
`ctest --test-dir test/host/build -N` prints them. A test named in backticks here or in
[STATUS.md](../../STATUS.md) is a binary CMake builds.

The harness is `test/host/greatest.h`, written for this project. `CHECK_EQ` compares
integers and pointers as `long` and does not compile on a floating operand; `CHECK_FEQ`
compares floating values exactly, `CHECK_NEAR` within a tolerance (`test_harness`, and the
ctest `harness_check_eq_refuses_float`, which passes when the compiler stops at the
static assertion). `test/host/touch_feed.h`
feeds the router, one screen or one widget frames of contacts through
`touch_tracker_update()`, as the panel does, so a touch case cannot use an event sequence
the tracker does not emit. `test/host/tick_wrap.h` runs a case with the clock started at
tick 0 and again a chosen number of ms before the 32-bit millisecond count wraps at 2^32ms,
and a failure names the start it happened at. `test/host/guard_canvas.h` puts 8
guard pixels above, below and beside a canvas, so a pixel written off the canvas fails the
plain build and not only the sanitizer one.

No servo, ESC, HC-05 module or Bluetooth sensor is connected to a host suite. Each runs
against a model: `test/host/kst_sim.h`, `hitec_sim.h`, `ew_sim.h`, `ew_sim_text.h`,
`oy_sim.h`, `hc05_sim.h` and `ble_sim.h`. What each suite holds is in the `@brief` of its file
and in the block below it; `python3 tools/gen_status_suites.py` prints the list.

The host suite takes 6.2s on one x86-64 host, 8.1s in the sanitizer build, and ctest stops it
after 120s. `tools/mutate.py --files shared/safety/heartbeat.c --max-mutants 0` makes 45 mutants
and the suite fails on 42. The other 3 give the result of the original for every input, so
no test can fail on them: in `heartbeat_mon_window()`, `>` to `>=` and `HEARTBEAT_MAX_GAP_MS`
to `HEARTBEAT_MAX_GAP_MS - 1` on line 70 set a window of exactly 150ms to the 150ms it
already is, and `>` to `>=` on line 73 stores the window already stored.
`tools/mutate.py --files protocols/prnengine/prn_tmpl.c` makes 77 mutants: 67 killed, 6 do not
compile, 4 survive. The 4 change the condition that leaves `{ck:svpage}` to `prn_page_fill()`. No
file the reader takes can tell them apart: an svpage token is never a length token, and the checksum
of that kind is 0, the bytes the skip leaves. A defined test case that is never called fails the build
(`-Werror=unused-function`). `tools/check_docs.py` holds the list of the
binaries to `test/host/CMakeLists.txt`. Of the 37 `test_kst_*` binaries, 34 run against the servo and
line model in `test/host/kst_sim.h`; no servo is connected. 5 run the core of
`protocols/kst/`.

The panel's card task and its table over the storage component,
`firmware/panel/main/panel_files.c`, are not host-tested. The card task of the FILES tests
(`test/host/files_host_io.c`) copies the logger's open files at each read of the bench, as the
panel's does, so a report LOGS opens after FILES last read the bench is checked against the
bench read again.

ctest also runs these cases outside the suite executables: `esc_parity`
(`test/host/fuzz_parity.py`, Python 3) changes the profiles of record in structure and in
text, 1500 cases from each of 2 fixed seeds, reads each with `tools/gen_esc_profiles.py`
and, through `test/host/esc_parse_dump.c`, with `esc_profile_parse()`, and fails on a file one
takes and the other refuses or the two read differently; `kst_headers_cxx` calls the module
through its 7 headers from C++11, when the host has a C++ compiler, `hitec_headers_cxx`
through its 6 headers, `i2c_txq_headers_cxx` calls the core from C++11, and
`escwire_headers_cxx` is built and run; `sense_trace_tool` runs `tools/sense_trace.py` on a
synthetic console log (`test/host/test_sense_trace_tool.py`).

Coverage floors: 94% overall, 85% for every file; of the branches 95% in `shared/safety`,
93.5% in `shared/outputs` and 91% in the files that read outside input, with a floor for each
file as well. `tools/coverage.py --check` fails below a floor, when the whole percent in the two READMEs is more than 1 percentage point from the
measurement, and on a C file under `shared/` or a core file under `protocols/` that is in
neither of its two lists, is not compiled, or has no counters. The files of
`firmware/node/main`, `firmware/nodecore`, `firmware/devota` and `firmware/rpbb/core` that a
suite compiles count too; its list `NO_HOST_TEST` names the others. CI runs `--check` on every
event. `render_ui.py --check`, `render_dial.py --check` and `render_node.py --check` hold
more than 1,500 committed screenshots to the current render, each view in English and in German, and `render_ui.py --fit` fails on a string that
overflows where it is drawn, in either language, except an English overflow it lists as
known (none listed). `image_slot.py` holds the panel image to the smaller of its two update
slots.

`stack_check.py --iomcu` holds each IOmcu core's deepest chain, one interrupt and 256 bytes
to the core's stack: core 0 reaches 1748 of 4096 with 528 for an interrupt. `stack_check.py`
holds each panel task's deepest chain on the ESP32-P4, decoded from its RISC-V code, and
1024 bytes to the task's stack; the main task reaches 5424 of 8192. `frame_cost.py --check` holds 38
modes to ceilings of L2 fills under the P4's caches; the bench frame has no ceiling while
the PSRAM bandwidth is not measured, and `test_frame_cost.py` measures five modes twice,
from paths of different lengths, and fails on one fill of difference.

`psram_bss.py` holds the panel image's static internal RAM to 240,000 bytes. The panel prints
the RAM free at run time, and every stack's high-water mark, on its console. `check_docs.py` holds the protocol version, the heartbeat and link timings, the
heartbeat and CAN pins, the coverage floors, the stack margin, the servo test's constants
and the ESP-IDF and pico-sdk tags the pages state to the headers, the tools and `ci.yml`.
`check_sanitizers.py` holds every compile command of the sanitizer build to
`-fsanitize=address,undefined -fno-sanitize-recover=all`.

## Not in CI

clang-tidy over `firmware/`, which needs the ESP-IDF and pico-sdk headers to
compile each file, and cppcheck's style class over `firmware/`, which reports 12 findings
there with cppcheck 2.17. The cppcheck step over `shared/`, `protocols/` and `test/host/`
resolves the headers under `shared/*/include`, `protocols/*/include` and `test/host`, and
reports no finding. clang-tidy reports none over the same files except
`test/host/render_screen.c` and `test/host/bench_frame.c`, which CMake does not build and so
have no compile command; `tools/render_ui.py` builds the first with `-Werror`, and cppcheck
reads both. The firmware check enables cppcheck's warning, performance and portability
classes. A completed CI wait for `docs.yml` and `release.yml` is not recorded here.
