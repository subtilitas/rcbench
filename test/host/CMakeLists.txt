# Host build of everything in shared/ that the panel and the IOmcu also
# compile.  Nothing here links a vendor SDK (software development kit), so it
# runs anywhere gcc does, which is what gives the coverage number in README.md
# its meaning and lets the link codec be fed corrupt frames without a wire.
cmake_minimum_required(VERSION 3.16)
project(rcbench_host_tests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

option(ENABLE_COVERAGE "Build with gcov instrumentation" OFF)

# -Wconversion is the one that earns its place: this code does arithmetic on
# pixel coordinates and register widths, and a silent narrowing there is a
# wrong number rather than a crash.
set(STRICT -Wall -Wextra -Werror -Wshadow -Wconversion -Wno-sign-conversion)

# ASan (AddressSanitizer) and UBSan (UndefinedBehaviorSanitizer), for the
# runtime faults -Werror cannot see: a parser fed a hostile frame reading off
# the end of a buffer, a signed shift overflowing, an unaligned access.  This
# is a separate CI (continuous integration) job from the -Werror one, and it
# drops -Werror: UBSan's instrumentation makes GCC re-issue -Wconversion on
# shift expressions whose casts are correct, and those false positives would
# fail the build before a single test ran.  The warnings print; the enforcing
# -Werror lives in the ordinary job.
#
# These flags are set before the add_subdirectory() calls below, because a
# directory takes its copy of COMPILE_OPTIONS as it is added.  Set after the
# copy, they reach the test executables and none of the shared code those
# tests exercise, which is the half the sanitizers are here for.
option(ENABLE_SANITIZERS "Build the suite under AddressSanitizer + UBSan" OFF)
if(ENABLE_SANITIZERS)
    list(REMOVE_ITEM STRICT -Werror)
    set(SAN -fsanitize=address,undefined -fno-sanitize-recover=all
            -fno-omit-frame-pointer -g)
    add_compile_options(${SAN})
    add_link_options(${SAN})
endif()

# Mbed TLS verifies the release signature of an image
# (shared/fwupdate/fw_sign.c).  The panel links the ESP-IDF v6.1 component,
# Mbed TLS 4.1.0 with TF-PSA-Crypto 1.1.0; the host builds the same release
# from source.  RCBENCH_MBEDTLS_DIR (cache or environment variable) names a
# release source tree; without it CMake fetches the release tarball and
# checks it against its SHA-256 from the release page.  The library keeps
# its own compile flags: -Werror, the warning set, coverage and the
# analysers apply to rcbench code only.  Only the suites that verify link it.
set(RCBENCH_MBEDTLS_DIR "" CACHE PATH
    "Mbed TLS 4.1.0 release source tree, or empty to fetch it")
if(NOT RCBENCH_MBEDTLS_DIR AND DEFINED ENV{RCBENCH_MBEDTLS_DIR})
    set(RCBENCH_MBEDTLS_DIR "$ENV{RCBENCH_MBEDTLS_DIR}")
endif()
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
set(TF_PSA_CRYPTO_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
set(USE_SHARED_MBEDTLS_LIBRARY OFF CACHE BOOL "" FORCE)
set(USE_STATIC_MBEDTLS_LIBRARY ON CACHE BOOL "" FORCE)
set(USE_SHARED_TF_PSA_CRYPTO_LIBRARY OFF CACHE BOOL "" FORCE)
set(USE_STATIC_TF_PSA_CRYPTO_LIBRARY ON CACHE BOOL "" FORCE)
set(GEN_FILES OFF CACHE BOOL "" FORCE)
if(RCBENCH_MBEDTLS_DIR)
    add_subdirectory("${RCBENCH_MBEDTLS_DIR}" mbedtls EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(mbedtls
        URL https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-4.1.0/mbedtls-4.1.0.tar.bz2
        URL_HASH SHA256=377a09cf8eb81b5fb2707045e5522d5489d3309fed5006c9874e60558fc81d10
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(mbedtls)
endif()

set(SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../../shared")
# The modules that leave this repository whole: a protocol core and, for
# the IOmcu only, its pin driver (CONTRIBUTING.md, "Where code goes").
set(PROTOCOLS "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols")

# The folders of headers a suite includes past a library's interface, read
# from the tree, so a file in a subfolder is found.
include("${SHARED}/header_dirs.cmake")
rcbench_header_dirs(RCBENCH_UI_PRIVATE "${SHARED}/ui")
rcbench_header_dirs(RCBENCH_BENCH_PRIVATE "${SHARED}/bench")
rcbench_header_dirs(RCBENCH_OUTPUTS_PUBLIC "${SHARED}/outputs/include")
rcbench_header_dirs(RCBENCH_NODE_MAIN
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main")
rcbench_header_dirs(RCBENCH_IOMCU_SRC
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/iomcu/src")

# Each module's CMakeLists answers to whichever build system is asking; out
# here that is the add_library() branch.
add_subdirectory("${SHARED}/gfx"      gfx)
add_subdirectory("${SHARED}/theme"    theme)
add_subdirectory("${SHARED}/touch"    touch)
add_subdirectory("${SHARED}/text"     text)
add_subdirectory("${SHARED}/ui"       ui)
add_subdirectory("${SHARED}/label"    label)
add_subdirectory("${SHARED}/node_link" node_link)
add_subdirectory("${SHARED}/settings" settings)
add_subdirectory("${SHARED}/logfile"  logfile)
add_subdirectory("${SHARED}/files"    files)
add_subdirectory("${SHARED}/link"     link)
add_subdirectory("${SHARED}/artwork"  artwork)
add_subdirectory("${SHARED}/bench"    bench)
add_subdirectory("${SHARED}/outputs"  outputs)
add_subdirectory("${SHARED}/safety"   safety)
add_subdirectory("${SHARED}/servo"    servo)
add_subdirectory("${PROTOCOLS}/openyge"  openyge)
add_subdirectory("${SHARED}/can"      can)
add_subdirectory("${SHARED}/rxbus"    rxbus)
add_subdirectory("${PROTOCOLS}/sbus"     sbus)
add_subdirectory("${PROTOCOLS}/sumd"     sumd)
add_subdirectory("${PROTOCOLS}/crsf"     crsf)
add_subdirectory("${PROTOCOLS}/exbus"    exbus)
add_subdirectory("${PROTOCOLS}/sport"    sport)
add_subdirectory("${PROTOCOLS}/btline"   btline)
add_subdirectory("${PROTOCOLS}/rxuart"   rxuart)
add_subdirectory("${PROTOCOLS}/dshot"    dshot)
add_subdirectory("${PROTOCOLS}/ppm"      ppm)
add_subdirectory("${PROTOCOLS}/ppmin"    ppmin)
add_subdirectory("${PROTOCOLS}/pdmini"   pdmini)
add_subdirectory("${PROTOCOLS}/phase_tap" phase_tap)
add_subdirectory("${PROTOCOLS}/pulse_in" pulse_in)
add_subdirectory("${PROTOCOLS}/passthru" passthru)
add_subdirectory("${PROTOCOLS}/la"       la)
add_subdirectory("${PROTOCOLS}/kst"      kst)
add_subdirectory("${PROTOCOLS}/hitec"    hitec)
add_subdirectory("${PROTOCOLS}/escwire"  escwire)
add_subdirectory("${PROTOCOLS}/hc05"     hc05)
add_subdirectory("${PROTOCOLS}/bleuart"  bleuart)
add_subdirectory("${PROTOCOLS}/i2c_txq"  i2c_txq)
add_subdirectory("${PROTOCOLS}/witmotion" witmotion)
add_subdirectory("${PROTOCOLS}/dialknob" dialknob)
add_subdirectory("${PROTOCOLS}/rcnode"   rcnode)
add_subdirectory("${PROTOCOLS}/bleota"   bleota)
add_subdirectory("${PROTOCOLS}/supvan"   supvan)
add_subdirectory("${PROTOCOLS}/prnengine" prnengine)
add_subdirectory("${PROTOCOLS}/tps55285" tps55285)
add_subdirectory("${PROTOCOLS}/mcp4728" mcp4728)
add_subdirectory("${SHARED}/esc"      esc)
add_subdirectory("${SHARED}/sense"    sense)
add_subdirectory("${SHARED}/fwupdate" fwupdate)
add_subdirectory("${SHARED}/webaccess" webaccess)
add_subdirectory("${SHARED}/la_sr"    la_sr)
add_subdirectory("${SHARED}/clock"    clock)
add_subdirectory("${SHARED}/mstime"   mstime)
add_subdirectory("${SHARED}/base"     base)
add_subdirectory("${SHARED}/vibe"     vibe)
add_subdirectory("${SHARED}/ledstrip" ledstrip)
add_subdirectory("${SHARED}/scanner"  scanner)
add_subdirectory("${SHARED}/dial"     dial)
add_subdirectory("${SHARED}/ncore"    ncore)
add_subdirectory("${SHARED}/devupd"   devupd)
add_subdirectory("${SHARED}/prnfiles" prnfiles)
add_subdirectory("${SHARED}/rsn9"     rsn9)
add_subdirectory("${SHARED}/plane"    plane)
# The rpbb converter firmware's control core (firmware/rpbb/core), built
# without the pico-sdk.
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/rpbb/core"
                 rpbb_core)
# Vendored libraries (third_party/): compiled with their own flags, outside
# UNDER_TEST, so -Werror, coverage and the analysers leave them out.
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/qrcodegen"
                 qrcodegen)
# The touch injector's core, a bench tool rather than a module of the
# product: testbench/touch-injector (README there).
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../testbench/touch-injector/core"
                 touch_injector)

# The rasteriser counts the pixels its loops visit (gfx_work()), so a suite
# can hold a frame's drawing work to a budget: test_frame_work.  The panel
# builds without it.
target_compile_definitions(rcbench_gfx PUBLIC GFX_WORK_COUNT)

# The modelled servo (servo_sim.c) and the search that synchronises two servos
# (servo_sync.c), which no image calls: on the host alone.
add_library(rcbench_servo_model STATIC servo_sim.c servo_sync.c)
target_include_directories(rcbench_servo_model PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(rcbench_servo_model PUBLIC m PRIVATE rcbench_mstime)

set(UNDER_TEST
    rcbench_servo_model
    rcbench_base
    rcbench_gfx
    rcbench_theme
    rcbench_touch
    rcbench_ui
    rcbench_label
    rcbench_node_link
    rcbench_settings
    rcbench_logfile
    rcbench_files
    rcbench_link
    rcbench_bench
    rcbench_outputs
    rcbench_artwork
    rcbench_safety
    rcbench_servo
    rcbench_openyge
    rcbench_can
    rcbench_rxbus
    rcbench_sbus
    rcbench_sumd
    rcbench_crsf
    rcbench_exbus
    rcbench_sport
    rcbench_btline
    rcbench_rxuart
    rcbench_dshot
    rcbench_ppm
    rcbench_ppmin
    rcbench_pdmini
    rcbench_phase_tap
    rcbench_pulse_in
    rcbench_passthru
    rcbench_la
    rcbench_esc
    rcbench_sense
    rcbench_kst
    rcbench_hitec
    rcbench_escwire
    rcbench_hc05
    rcbench_bleuart
    rcbench_i2c_txq
    rcbench_witmotion
    rcbench_dialknob
    rcbench_rcnode
    rcbench_bleota
    rcbench_supvan
    rcbench_prnengine
    rcbench_tps55285
    rcbench_mcp4728
    rcbench_fwupdate
    rcbench_webaccess
    rcbench_la_sr
    rcbench_clock
    rcbench_vibe
    rcbench_ledstrip
    rcbench_scanner
    rcbench_dial
    rcbench_ncore
    rcbench_devupd
    rcbench_prnfiles
    rcbench_rsn9
    rcbench_plane
    rcbench_rpbb_core
    rcbench_touch_injector
)

# rcbench_fwsign is held to the same flags; only the suites that verify
# link it, since it brings Mbed TLS.
foreach(lib ${UNDER_TEST} rcbench_fwsign)
    target_compile_options(${lib} PRIVATE ${STRICT})
    # Atomic counters: suites that call a library from several threads
    # (log_event_note()) otherwise lose increments and gcov reports a
    # negative count, which gcovr refuses.
    if(ENABLE_COVERAGE)
        target_compile_options(${lib} PRIVATE --coverage -fprofile-update=atomic
                               -O0 -g)
        target_link_options(${lib} PUBLIC --coverage)
    endif()
endforeach()

# No fakes: the CAN (Controller Area Network) loopback test runs the real host
# and the real device against each other over a bus this suite controls.
set(FAKES "")

# Every test is stopped after 300s unless it sets its own TIMEOUT.  CTest
# reads the default from DartConfiguration.tcl, which include(CTest) writes
# from DART_TESTING_TIMEOUT; the ctest default without it is 1500s.
set(DART_TESTING_TIMEOUT 300 CACHE STRING "Default timeout of a test, in s")
include(CTest)

# The nodes' firmware files the suites below compile are measured as the
# libraries are (tools/coverage.py).  A file is an object of each suite that
# names it, with counters of its own.
if(ENABLE_COVERAGE)
    file(GLOB_RECURSE NODE_FW CONFIGURE_DEPENDS
         "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/*.c"
         "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/*.c"
         "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/devota/*.c")
    set_source_files_properties(${NODE_FW} PROPERTIES COMPILE_OPTIONS
        "--coverage;-fprofile-update=atomic;-O0;-g")
endif()

# One suite: test_<suite>.c built against the libraries under test and run
# by CTest.
function(rcbench_suite suite)
    add_executable(test_${suite} test_${suite}.c)
    target_link_libraries(test_${suite} PRIVATE ${UNDER_TEST} rcbench_mstime)
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}")
    # The libraries' flags, and with them -Werror in the ordinary job.  A
    # case that is defined and not in main()'s RUN list is a static function
    # nothing calls: an error in this job and, through the extra flag, in the
    # sanitizer one, which drops -Werror.
    target_compile_options(test_${suite} PRIVATE ${STRICT}
                           -Werror=unused-function)
    add_test(NAME ${suite} COMMAND test_${suite})
    # The CSV (comma-separated values) fixtures are the corpus the log parser
    # is held to; the suite finds them relative to its own source directory,
    # not the build tree.
    set_tests_properties(${suite} PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endfunction()

# A suite that is near the time limit of a test on a slow machine, as SHARES
# tests of a share each (suite_share.h): ${suite} is share 0, ${suite}_1 and
# on are the others.  The program refuses a count that is not its own.
function(rcbench_shares suite count)
    math(EXPR last "${count} - 1")
    foreach(share RANGE 1 ${last})
        add_test(NAME ${suite}_${share}
                 COMMAND test_${suite} ${share} ${count})
        set_tests_properties(${suite}_${share} PROPERTIES
            WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    endforeach()
endfunction()

foreach(suite
    about_screen
    acc_cal
    action_fill
    adxl345
    analyser
    analyser_lanes
    analyser_pass
    analyser_pass_arm
    analyser_pass_gaps
    arm_refused
    arming
    arming_owner
    art_fetch
    art_store
    as5600
    bal_bind
    bal_cfg
    bal_ctl
    balance
    band_all_off
    band_hwstop
    band_rxpwm
    band_supply
    base_helpers
    base_sha256
    bench
    bench_loss
    bench_rev
    bind_link
    bleota
    bleota_dev
    bleuart
    bleuart_adv
    bleuart_backoff
    bleuart_ext
    bleuart_fair
    bleuart_hub
    bleuart_link
    bleuart_profile
    board_drawing
    board_fix
    board_fix_rsn
    board_fix_rsn9
    boot_diag
    btl_form
    btl_line
    btl_pio
    bus_sensor_pane
    busfault_reconnect
    busfault_screen
    bustel_link
    bustel_port
    bustel_read
    can_selftest
    can_timing
    can_txq
    can_watch
    card_fmt
    card_tree
    carrier_rev
    carrier_rev_pins
    chip_gate
    cmd_judge
    cmd_queue
    cmd_say
    console_tunnel
    coproc_update_screen
    copy_pick
    crsf
    cst816
    devimg
    devimg_board
    devupd
    devupd_client
    dial_batt
    dial_bind
    dial_button
    dial_ctl
    dial_face
    dial_fit
    dial_idle
    dial_motor
    dial_nav
    dial_nav_hold
    dial_runs
    dial_servo
    dial_stream
    dial_touch
    dialknob
    dialknob_face
    dialknob_track
    dk518_boot
    dk518_enc
    dk518_face
    dk518_input
    dk518_ring
    dk518_watch
    dshot_cadence
    dshot_edt
    dshot_frame
    dshot_telem
    edge_ring
    endpoints_link
    error_remote
    error_sites
    error_steps
    error_stop
    esc_card
    esc_console
    esc_det
    esc_link
    esc_link_run
    esc_port
    esc_port_data
    esc_port_gate
    esc_port_stop
    esc_profile_family
    esc_profiles
    esc_prog
    esc_stick
    esc_stick_entry
    esc_stick_hand
    esc_stick_layout
    esc_stick_marker
    esc_stick_panel
    esc_stick_panel_hold
    esc_stick_panel_home
    esc_stick_panel_keypad
    esc_stick_panel_list
    esc_stick_panel_makers
    esc_stick_panel_phases
    esc_stick_panel_source
    esc_stick_panel_steps
    esc_stick_panel_touch
    esc_stick_profile_timing
    esc_stick_rules
    esc_stick_tap
    esc_wire_panel
    esc_wire_press
    esc_wire_rows
    esc_wire_screens
    esc_wire_stages
    esc_wire_walk
    esc_wire_write
    ew_a
    ew_file
    ew_file_e32
    ew_file_load
    ew_guard
    ew_id
    ew_line
    ew_map
    ew_pio
    ew_session
    ew_session_text
    ew_session_write
    ew_text
    exbus
    far_stop
    fault_log
    files_changed
    files_edit
    files_layout
    files_open
    files_ops
    files_rescan
    files_save
    files_screen
    files_view
    flash_gate
    fm_logname
    fm_match
    fm_name
    fm_ops
    fm_recheck
    fm_req
    fm_servo
    fm_tree
    fmt_screen
    footer
    frame_watch
    frame_work
    ft5x06
    fuzz_engines
    fw_c6
    fw_cu
    fw_image
    fw_install
    fw_release
    fw_release_scan
    fw_run
    fw_sig
    fw_sign
    fw_slots
    fw_trial
    fw_upload
    fw_version_rc
    gfx
    gfx_clip
    gfx_damage
    gfx_faces
    gfx_key
    gfx_ring
    gfx_sprite
    gfx_subpixel
    gfx_turn
    gm861
    graph_key
    harness
    hc05
    hc05_bind
    hc05_lines
    heartbeat
    help_files
    help_guides
    help_logs
    help_motor
    help_net
    help_outputs
    help_pages
    help_receiver
    help_router
    help_setup
    help_srvn
    help_stick
    hinge
    hitec_card
    hitec_card_run
    hitec_connect_grey
    hitec_find
    hitec_line
    hitec_link
    hitec_link_loss
    hitec_link_run
    hitec_live
    hitec_move
    hitec_panel
    hitec_panel_file
    hitec_panel_find
    hitec_panel_frame
    hitec_panel_gate
    hitec_panel_move
    hitec_panel_run
    hitec_panel_states
    hitec_panel_stop_fingers
    hitec_panel_unit
    hitec_panel_write
    hitec_pio
    hitec_pio_answer
    hitec_port
    hitec_port_cut
    hitec_port_hold
    hitec_port_rx
    hitec_port_stop
    hitec_pre
    hitec_prog
    hitec_prog_backup
    hitec_prog_chain
    hitec_prog_codes
    hitec_prog_file
    hitec_prog_reread
    hitec_prog_run
    hitec_prog_safe
    hitec_prog_unit
    hitec_prog_write
    hitec_reg
    hitec_reg_plan
    hitec_rx_link
    hitec_series_row
    hitec_session
    hitec_session_move
    hitec_session_write
    hitec_wire
    hold_button
    hold_flash
    hold_hint
    i2c_txq
    i2c_txq_calls
    i2c_txq_wire
    imu
    imu_angles
    imu_ctl
    imu_filter
    imu_groups
    imu_pane
    imu_sensor
    ina228
    ina228_board
    ina3221
    inj_emu
    inj_line_id
    inj_multi
    instruments_layout
    iomcu_pins_gen
    iomcu_pins_rbmod
    iomcu_pins_rsn
    iomcu_pins_rsn9
    iomcu_ports
    iomcu_screen
    keypad
    keypad_rows_kst
    keypad_rows_motor
    keypad_rows_servo
    keypad_rows_setup
    keypad_rows_stick
    keypad_rows_supply
    keypad_sign
    knob
    kst_card
    kst_connect_grey
    kst_cycle_wait
    kst_file
    kst_line
    kst_link
    kst_panel
    kst_panel_edit
    kst_panel_expert
    kst_panel_files
    kst_panel_frame
    kst_panel_gate
    kst_panel_layout
    kst_panel_leave
    kst_panel_limrun
    kst_panel_limrun_again
    kst_panel_nocard
    kst_panel_notes
    kst_panel_orig
    kst_panel_ports
    kst_panel_screen
    kst_panel_texts
    kst_panel_type
    kst_panel_write
    kst_panel_writepage
    kst_pio
    kst_plan
    kst_port
    kst_port_cut
    kst_prog
    kst_prog_card
    kst_prog_cycle
    kst_prog_gone
    kst_reg
    kst_session
    kst_wire
    la_fetch
    la_fmt_sr
    la_page
    la_page_run
    la_sr
    la_xfer
    label_bitmap
    label_geom
    label_layout
    label_narrow
    layout
    layout_screen
    ledstrip
    ledstrip_cap
    link_artxfer
    link_bringup
    link_can
    link_crc
    link_drawing
    link_loopback
    link_outage
    link_pages
    link_read_split
    link_reply_order
    link_retry
    link_uart
    link_uart_loopback
    link_uart_retry
    link_update
    link_watchdog
    log_bus
    log_cadence
    log_cols
    log_csv
    log_event
    log_fig
    log_info
    log_label
    log_marks
    log_meas
    log_name
    log_numbers
    log_open
    log_preset
    log_reader
    log_series
    log_span
    log_sweep
    log_take
    log_throttle
    logs_strip
    logview
    logview_compare
    logview_compare_more
    logview_compare_refuse
    logview_cursors
    logview_cuts
    logview_delete
    logview_grab
    logview_graph
    logview_layout
    logview_pages
    logview_plot
    logview_preset
    logview_pulse
    logview_rank
    logview_report
    logview_row
    logview_table
    logview_tabs
    logview_time
    logview_touch
    logwriter
    loop_watch
    lzlit
    mbal_guide
    mcp2515
    mcp4728
    menu_openers
    motor
    motor_arm
    motor_balance
    motor_balance_keys
    motor_draw
    motor_layout
    motor_limit
    motor_logname
    motor_program
    motor_throttle
    motor_workbench
    mstime
    nav
    nav_alert
    nav_bubble
    nav_contact
    nav_drag
    nav_mark
    nav_stop
    nav_success
    nav_tiles
    node_balance
    node_graph
    node_gview
    node_light
    node_policy
    node_pwr_sens
    node_scan
    node_setup
    node_setup_board
    node_srv_policy
    node_srv_poll
    node_store
    node_strip
    node_temp
    node_view
    on_clear
    openyge_file
    openyge_frame
    openyge_guard
    openyge_map
    openyge_params
    openyge_pio
    openyge_session
    openyge_session_write
    openyge_status
    order_target
    out16
    out_copy
    out_dshot
    out_render
    out_store_run
    out_store_verify
    outbind
    outbind_regs
    outbind_take
    outputs
    outputs_fed
    outputs_hw
    outputs_hw_ports
    outputs_layout
    outputs_screen
    outputs_screen_carrier
    outputs_screen_copy
    outputs_screen_draw
    outputs_screen_off
    outputs_screen_port
    outputs_screen_rx
    outputs_view
    outstore
    outstore_range
    overlays
    pack_watch
    page_console
    panel_i2c
    pass_decode
    pass_page
    pass_page_rsn9
    pass_pio
    pass_ring
    pass_stats
    pdmini
    pdmini_jobs
    perf_watch
    picker_cat
    picker_layout
    picker_screen
    picker_screen_copy
    picker_screen_hold
    picker_screen_table
    picker_tags
    pin_take
    pin_take_grid
    pinlist
    png_enc
    pnode_bind
    pnode_cfg
    pnode_ctl
    pnode_meter
    pnode_shunt
    port_first
    port_mail
    port_screens
    ports_view
    power_page
    ppm
    ppmin
    print_ctl
    print_ctl_ends
    print_ctl_scan
    print_ctl_spec
    prn_ble
    prn_bundle
    prn_fuzz
    prn_image
    prn_index
    prn_job
    prn_job_vs_sv
    prn_parse
    prn_s001
    prn_tmpl
    prog5v_box
    prog5v_input
    prog5v_input_hitec
    prog5v_leave
    prog5v_leave_hitec
    prog5v_lost
    prog5v_servo
    prog5v_supply
    prog5v_wire
    prog_choice
    prog_link
    prog_link_ask
    prog_port
    prog_port_fn
    prog_rail
    prog_rail_bits
    prog_rail_esc
    prog_rail_hitec
    prog_rail_kst
    prog_rail_off
    prog_rail_pass
    prog_rail_yge
    prog_registry
    prog_star
    prog_supply
    prog_supply_link
    pulse_cap
    pulse_in
    pulse_pio
    qmi8658
    rail_bind
    rbmod_order
    rcnode
    rcnode_cfg
    ready_sign
    repaint_parts
    report_lines
    report_steps
    reset_cause
    rnode_ctl
    rpbb_ads
    rpbb_ctl
    rpbb_dis
    rpbb_e2e
    rpbb_fault
    rpbb_hwseq
    rpbb_limits
    rpbb_loop
    rpbb_map
    rpbb_mod
    rpbb_outsw
    rpbb_pins
    rpbb_plant
    rpbb_scale
    rpbb_setpoint
    rpbb_sup
    rpm_limit
    rsn9_crit
    rsn9_glue
    rsn9_kv
    rsn9_parts
    rsn9_portbits
    rsn9_power
    rsn9_prog
    rsn9_prog_esc
    rsn9_prog_off
    rsn9_prog_yge
    rsn9_rail
    rsn9_rail_test
    rsn_pio
    rsn_throttle
    rudder_flap_view
    rudder_layout
    rx_auto_pass
    rx_cancel
    rx_link
    rx_link_auto
    rx_link_buses
    rx_link_script
    rx_link_split
    rx_map_kept
    rx_map_rekey
    rx_pass
    rx_pass_line
    rx_pass_link
    rx_pass_link_edges
    rx_pass_link_prop
    rx_pass_map
    rx_pass_page
    rx_pass_pio
    rx_pass_ppm
    rx_pass_ppm_line
    rx_pass_ppm_link
    rx_pass_scale
    rx_pass_servo
    rx_pick
    rx_port
    rx_port_prop
    rx_port_yge
    rxbus
    rxbus_auto
    rxbus_ppm
    rxu_block
    rxu_burst
    rxu_cfg
    rxu_line
    rxu_pio
    rxu_ring
    safe_press
    safety_gate
    sbk_screen
    sbk_states
    sbus
    sbus_copy
    sbus_line
    sbus_link
    sbus_out
    sbus_page
    sbus_pio
    sbus_servo
    scan_flow
    scan_input
    scan_line
    scan_look
    scan_port
    scan_wire
    scanner_codes
    scanner_pane
    screen_dim
    screen_table
    sense_clip_alert
    sense_i228_setup
    sense_i2c
    sense_limit
    sense_limit_link
    sense_link
    sense_link_view
    sense_map
    sense_map_frames
    sense_map_link
    sense_page
    sense_parts
    sense_pass
    sense_power_on
    sense_sched
    sense_svc
    sense_trace
    sense_trace_feed
    sense_trace_lines
    sense_trace_next
    sense_trace_setup
    sense_txq
    sense_txq_svc
    sense_win_link
    sense_windows
    sensors_carrier
    sensors_pane
    servo
    servo_active
    servo_angle
    servo_angle_pick
    servo_arm
    servo_ask
    servo_brownout
    servo_brownout_page
    servo_center
    servo_curve
    servo_dial_runs
    servo_dial_sweep
    servo_drag
    servo_drive_ready
    servo_drive_supply
    servo_end_ask
    servo_error_safe
    servo_family_pick
    servo_fed_gate
    servo_fine
    servo_gap
    servo_hub
    servo_hv_on
    servo_id
    servo_knob
    servo_label_rows
    servo_letgo
    servo_limit
    servo_limit_hitec
    servo_limit_hitec_stop
    servo_limit_panel
    servo_limrun
    servo_limrun_abort
    servo_limrun_any
    servo_limrun_ask
    servo_limrun_error
    servo_limrun_gaps
    servo_limrun_hitec
    servo_limrun_load
    servo_limrun_near
    servo_limrun_ramp
    servo_limrun_ready
    servo_limrun_report
    servo_limrun_rows
    servo_limrun_same
    servo_limrun_seq
    servo_link
    servo_link_bank
    servo_link_moved
    servo_link_restart
    servo_link_sbus
    servo_linkage
    servo_linkage_card
    servo_linkage_rudder
    servo_list_guards
    servo_lists_rows
    servo_live_zero
    servo_load
    servo_log_figures
    servo_meter
    servo_move
    servo_name
    servo_order_at
    servo_orig
    servo_orig_rand
    servo_page
    servo_port_button
    servo_power_view
    servo_print_row
    servo_profile_live
    servo_rail
    servo_ramp
    servo_rauto
    servo_rauto_ask
    servo_rauto_effect
    servo_rauto_filter
    servo_rauto_guard
    servo_rauto_hitec
    servo_rauto_kst
    servo_rauto_margin
    servo_rauto_panel
    servo_rauto_ramp
    servo_rauto_same
    servo_rauto_search
    servo_rauto_seq
    servo_rauto_settle
    servo_rauto_verify
    servo_ready
    servo_ready_line
    servo_ready_tags
    servo_repaint
    servo_report_width
    servo_restore
    servo_rudder
    servo_rudder_flap
    servo_rudder_panel
    servo_rudder_steps
    servo_rudder_zero
    servo_run
    servo_run_gaps
    servo_run_power
    servo_runlog
    servo_runlog_cols
    servo_sbus
    servo_scan
    servo_settings
    servo_settings_holds
    servo_settings_rows
    servo_settle
    servo_source
    servo_source_angle
    servo_start_seq
    servo_state_reset
    servo_store
    servo_supply
    servo_sweep
    servo_sync
    servo_take
    servo_target
    servo_test
    servo_test_enc
    servo_test_judge
    servo_test_list
    servo_test_panel
    servo_test_ready
    servo_test_replay
    servo_test_win
    servo_test_win_chain
    servo_test_win_read
    servo_trim_keypad
    servo_two_drags
    servo_two_drags_sweep
    servo_workbench
    setlist
    setting_keypad_eq
    settings
    settings_backup
    settings_carrier
    settings_file
    settings_folders
    settings_gesture
    settings_grid
    settings_keypad
    settings_leave
    settings_panes
    settings_pins_hub
    settings_rows
    settings_sbus
    settings_screen
    settings_sensors
    settings_stall
    shapes
    shot
    shot_file
    shot_popup
    slider_fingers
    sport
    sprog
    sprog_draw
    sprog_page
    start_clear
    start_reason
    stop_hold
    stop_latch
    stop_latch_confirm
    storage
    storage_format
    storage_swap
    sumd
    supply
    supply_boot
    supply_cycle_esc
    supply_cycle_hitec
    supply_cycle_kst
    supply_cycle_yge
    supply_hold
    supply_keep
    supply_layout
    supply_link
    supply_link_again
    supply_on_grey
    supply_own
    supply_page
    supply_pdmini
    supply_refused
    supply_screen
    supply_screen_draw
    supply_screen_home
    supply_screen_tasks
    supply_stop_fingers
    supvan_frame
    supvan_job
    supvan_job_ends
    supvan_page
    text
    text_buf
    text_formats
    text_hl
    text_hl_limrun
    textkey_cursor
    textkey_editor
    textkey_see
    tmp1075
    tone
    tone_link
    tone_page
    tone_pio
    tone_svc
    touch_loss
    touch_map
    touch_merge
    touch_merge_multi
    tps55285_codec
    tps55285_i2c
    tps55285_target
    ui_press
    ui_problem
    ui_wrap
    upd_c6
    upd_coproc
    upd_dev
    upd_fetch
    upd_layout
    upd_prn
    upd_run
    upd_screen
    upd_settings
    upd_single
    upd_usb
    upd_wiz_view
    upd_wizard
    upd_wizard_map
    update_sig
    value_state
    vibe
    vibe_clock
    vibe_dig
    vibe_frame
    vibe_peak
    vibe_solve
    vibe_three
    wa_api
    wa_api_file
    wa_api_write
    wa_cookie
    wa_edit
    wa_fetch
    wa_fetch_channel
    wa_fetch_dev
    wa_fetch_sig
    wa_fetch_size
    wa_fetch_task
    wa_guard
    wa_hl
    wa_kept
    wa_mdns
    wa_page
    wa_page_de
    wa_read
    wa_scan
    wa_send
    wa_session
    wa_text
    wa_walk
    wa_zip
    wall_clock
    widgets
    wifi_gate_line
    wifi_kept
    wifi_layout
    wifi_screen
    wire_set
    wireless_bal
    wireless_imu
    wireless_pane
    wireless_pnode
    wireless_pnode_cfg
    wireless_printer
    wireless_printer_drv
    witmotion
    wl_search
    workbench
    yge_card
    yge_console
    yge_link
    yge_link_fetch
    yge_panel
    yge_panel_screens
    yge_panel_stages
    yge_panel_walk
    yge_panel_write
    yge_port
    yge_port_gate
    yge_port_stop
    yge_prog
    yge_prog_base
    yge_prog_ends
    yge_supply_hold)
    rcbench_suite(${suite})
endforeach()
rcbench_shares(supply_cycle_kst 4)
# The node's one link: the first central keeps it, a second one is told.
rcbench_suite(nc_link)
target_include_directories(test_nc_link PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/ble")
# A node's finger over failed reads of its touch controller.
rcbench_suite(touch_hold)
# A plane's set-up: the model and the file plane.csv.
rcbench_suite(plane)
rcbench_suite(plane_run)
rcbench_suite(plane_edit_page)
rcbench_suite(plane_file)
# A plane's batch: its steps, its file and the file's place on the card.
rcbench_suite(plane_batch)
rcbench_suite(plane_batch_file)
# What a batch says of the plane, left against right.
rcbench_suite(plane_sum)
# Whole batches on a simulated plane, by the PLANE screen's controls.
rcbench_suite(plane_batch_run)
rcbench_suite(plane_batch_end)
rcbench_suite(plane_batch_fine)
rcbench_suite(plane_batch_ways)
rcbench_suite(plane_batch_axis)
rcbench_suite(plane_batch_silent)
rcbench_suite(plane_batch_sense)
rcbench_suite(plane_batch_sum)
rcbench_suite(plane_sum_page)
target_sources(test_plane_batch_axis PRIVATE servo_run_probe.c)
rcbench_shares(plane_batch_axis 4)
rcbench_suite(servo_run_row)
rcbench_suite(servo_node_line)
rcbench_suite(plane_batch_hitec)
rcbench_suite(plane_batch_guard)
rcbench_suite(plane_bench_pulse)
rcbench_suite(plane_stop_fingers)
# Three tests of plane_batch_fault_rauto take a third of the faults each: in
# one, the coverage build is close to the time limit of a test.
rcbench_suite(plane_batch_fault_rauto)
foreach(share 1 2)
    add_test(NAME plane_batch_fault_rauto_${share}
             COMMAND test_plane_batch_fault_rauto ${share})
    set_tests_properties(plane_batch_fault_rauto_${share} PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()
rcbench_suite(plane_batch_fault_limit)
foreach(t servo_run_row servo_node_line plane_batch_hitec plane_batch_guard plane_bench_pulse plane_stop_fingers plane_batch_run plane_batch_end plane_batch_fine plane_batch_ways plane_batch_axis plane_batch_silent plane_batch_sense plane_batch_sum plane_sum_page plane_batch_fault_rauto
          plane_batch_fault_limit sense_power_on)
    target_include_directories(test_${t} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
# The planes on the card, their drawing and PLANE's screens.
rcbench_suite(plane_store)
rcbench_suite(plane_store_move)
# The same on FatFs as ESP-IDF has it, cut at every sector write
# (plane_fat_rig.h).  Its source is ESP-IDF's: without v6.1, FatFs R0.16, in
# IDF_PATH no suite.
set(FATFS_SRC "$ENV{IDF_PATH}/components/fatfs/src")
set(FATFS_R016 "")
if(DEFINED ENV{IDF_PATH} AND EXISTS "${FATFS_SRC}/ff.h")
    file(STRINGS "${FATFS_SRC}/ff.h" FATFS_R016 REGEX "FF_DEFINED[ \t]+80386")
endif()
if(FATFS_R016)
    add_library(fatfs_host STATIC "${FATFS_SRC}/ff.c"
                "${FATFS_SRC}/ffunicode.c")
    target_include_directories(fatfs_host SYSTEM PUBLIC "${FATFS_SRC}"
        "${CMAKE_CURRENT_SOURCE_DIR}/fatfs")
    target_compile_options(fatfs_host PRIVATE -w)
    rcbench_suite(plane_store_fat)
    target_link_libraries(test_plane_store_fat PRIVATE fatfs_host)
    # And the panel's own build of it, exFAT on and sectors of up to 4096
    # bytes, under the card's format (storage_mkfs.c), cut at every write.
    include("${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/fatfs_exfat.cmake")
    add_library(fatfs_exfat_host STATIC "${_rcbench_fatfs}/src/ff.c"
                "${_rcbench_fatfs}/src/ffunicode.c")
    target_include_directories(fatfs_exfat_host SYSTEM PUBLIC
        "${_rcbench_fatfs}/src" "${CMAKE_CURRENT_SOURCE_DIR}/fatfs")
    target_compile_definitions(fatfs_exfat_host PUBLIC
                               CONFIG_WL_SECTOR_SIZE=4096)
    target_compile_options(fatfs_exfat_host PRIVATE -w)
    rcbench_suite(storage_mkfs_fat)
    target_link_libraries(test_storage_mkfs_fat PRIVATE fatfs_exfat_host)
    target_sources(test_storage_mkfs_fat PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/storage/storage_mkfs.c")
    target_include_directories(test_storage_mkfs_fat PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/storage"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/storage/include"
        "${SHARED}/logfile/include")
else()
    message(STATUS "No ESP-IDF v6.1 in IDF_PATH: plane_store_fat and "
                   "storage_mkfs_fat are not built")
endif()
rcbench_suite(plane_art)
rcbench_suite(plane_parts)
rcbench_suite(plane_batch_pages)
rcbench_suite(plane_batch_runs)
rcbench_suite(plane_batch_edges)
rcbench_suite(plane_ports)
rcbench_suite(plane_screen)
rcbench_suite(plane_card)
# The generic IOmcu image on the rbmod carrier and the offer of the
# carrier's image on UPDATES.
rcbench_suite(cu_carrier)
# The question whether the module sits on that carrier.
rcbench_suite(board_ask)
rcbench_suite(self_goto)
# The receiver line's edge bus (PPM): the edge reader and the edge program.
rcbench_suite(rxu_edge)
rcbench_suite(rxu_ppm_pio)
rcbench_suite(rx_port_ppm)
rcbench_suite(rx_link_ppm)
# The pulses of RAW DATA's list against the bank the IOmcu drives.
rcbench_suite(rx_pass_shown)
rcbench_suite(rx_frames)
rcbench_suite(rx_pass_sumd)
# CRSF on the PWM outputs: the IOmcu's page and the panel's end.
rcbench_suite(rx_pass_crsf)
rcbench_suite(rx_pass_crsf_link)
# The bytes a pass decodes at most: catching up, silence and stops.
rcbench_suite(rx_pass_bound)
rcbench_suite(rx_frames_page)
rcbench_suite(rx_link_frames)
rcbench_suite(rx_rate_shown)
# The rates the receiver line carries whole, and the panel's drain.
rcbench_suite(rx_link_rate)
# The node unification's suites, one line each so that slices add a line
# apiece: the frozen wire bytes of the sensor nodes and of the Dial.
rcbench_suite(rcnode_golden)
rcbench_suite(rcnode_ang)
rcbench_suite(rcnode_srv)
rcbench_suite(rcnode_tun)
rcbench_suite(rcnode_sub)
# The angle node on the panel: its controller on the rcnode central and
# its SETUP > WIRELESS entry.
rcbench_suite(ang_node)
# The servo node on the panel: its controller on the rcnode central.
rcbench_suite(srv_node)
# A completed 2s hold's number for an ON or a set point, and a run's end that
# got lost (srv_node_go.c).
rcbench_suite(srv_node_held)
rcbench_suite(srv_win)
# The servo node's columns in SERVO and MOTOR files.
rcbench_suite(log_node_cols)
rcbench_suite(srv_win_page)
rcbench_suite(srv_node_win)
rcbench_suite(srv_node_off)
# The node's own 300ms rule on the KEEPALIVE judges the panel's writes.
target_sources(test_srv_node_off PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_srv_node_off PRIVATE
    ${RCBENCH_NODE_MAIN})
# The panel's end of the page tunnel, the tunnel in the write scheduler,
# the remote IOmcu context and the batch port under it.
rcbench_suite(srv_tun)
rcbench_suite(srv_node_tun)
rcbench_suite(rio)
# The servo programmers on the node's ports: KST and HITEC through the
# tunnel (rio_prog_rig.h).
rcbench_suite(rio_prog)
rcbench_suite(rio_prog_hitec)
# The KST and HITEC screens on a node port: names, reasons, the ask.
rcbench_suite(prog_node)
rcbench_suite(kst_panel_node)
rcbench_suite(hitec_panel_node)
# The classic Hitec entry in one transaction (4.47): the decoder, the
# session's step and the IOmcu page.
rcbench_suite(hitec_entry)
rcbench_suite(hitec_port_entry)
# The ESC programmers on the node's ports: ESC wire and YGE through the
# tunnel (rio_esc_rig.h), and their screens' node ports.
rcbench_suite(rio_esc)
rcbench_suite(rio_esc_yge)
rcbench_suite(esc_wire_node)
rcbench_suite(yge_panel_node)
rcbench_suite(link_port_batch)
# OUTPUTS with two boards: the node's binding written through the remote
# IOmcu context, and the board switch and the node's grid.
rcbench_suite(rio_bind)
rcbench_suite(outputs_node)
rcbench_suite(srv_node_pw)
# SERVO NODE: its model, its screen and its layout (srvn_*.c).
rcbench_suite(srvn_model)
rcbench_suite(srvn_screen)
rcbench_suite(srvn_off)
# Its drawing, every tab and state, on the node render_srvn.c poses.
rcbench_suite(srvn_draw)
foreach(suite srvn_draw help_srvn)
    target_sources(test_${suite} PRIVATE render_srvn.c render_srvn_test.c render_srvn_bus.c)
endforeach()
rcbench_suite(srvn_graph)
rcbench_suite(srv_log)
rcbench_suite(srvn_glog)
# TEST: up to 9 servos in one run, against a model of the node.
rcbench_suite(srvn_test)
# TEST's tab through the router, on the same model of the node.
rcbench_suite(srvn_test_tab)
# The words of its state line, read back from the pixels.
rcbench_suite(srvn_test_words)
# TEST's engine at the edges the review found, on the same model.
rcbench_suite(srvn_test_ends)
# BUS: the rows and READ ALL 9 against a model of the programmers.
rcbench_suite(srvn_bus)
# BUS's tab through the router, on the TEST model of the node.
rcbench_suite(srvn_bus_tab)
rcbench_suite(wireless_srv)
# One bench state across the local IOmcu and the servo node: the pair,
# and the node controller as the pair sees it.
rcbench_suite(bench_pair)
rcbench_suite(bench_pair_halts)
rcbench_suite(bench_pair_acts)
rcbench_suite(srv_pair)
# What a servo node error leaves accepted, and what its text asks for.
rcbench_suite(pair_ways)
# The panel's bond with the servo node (srv_bond.c).
rcbench_suite(srv_bond)
# The servo node's controller without and with a bonded link.
rcbench_suite(srv_node_bond)
rcbench_suite(srv_accept)
rcbench_suite(wireless_ang)
# ANGLE SOURCE NODE: the node's IMU model, its handout to the servo runs.
rcbench_suite(ang_source)
rcbench_suite(servo_node_source)
rcbench_suite(servo_source_node)
rcbench_suite(servo_angle_pick_node)
# NODE ROLE on the node entries of SETUP > WIRELESS.
rcbench_suite(wireless_role)
rcbench_suite(tca9554)
# The bench logic analyser (protocols/la): check, trigger, UART decoder,
# PIO programs (read from test/host), capture session and console words.
rcbench_suite(la_cfg)
rcbench_suite(la_trig)
rcbench_suite(la_pio)
rcbench_suite(la_console)
rcbench_suite(dialknob_golden)
rcbench_suite(ncore_policy)
rcbench_suite(ncore_latch)
rcbench_suite(ncore_led)
rcbench_suite(ncore_store)
rcbench_suite(ncore_role)
# The node images' role table (firmware/node/main/common/node_roles.c).
target_sources(test_ncore_role PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_roles.c")
target_include_directories(test_ncore_role PRIVATE
    ${RCBENCH_NODE_MAIN})
# NODE ROLE's roles of an image (devimg_node_roles()) against that table.
target_sources(test_devimg_board PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_roles.c")
target_include_directories(test_devimg_board PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(node_ang_policy)
target_sources(test_node_ang_policy PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_ang_policy.c")
target_include_directories(test_node_ang_policy PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(node_ang_axis)
target_sources(test_node_ang_axis PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_ang_policy.c")
target_include_directories(test_node_ang_axis PRIVATE
    ${RCBENCH_NODE_MAIN})
# The angle node's remote CALIBRATE (RCNODE_OP_CAL, RCNODE_T_ANG_SET).
rcbench_suite(node_ang_rcal)
target_sources(test_node_ang_rcal PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_ang_policy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_ang_rcal.c")
target_include_directories(test_node_ang_rcal PRIVATE
    ${RCBENCH_NODE_MAIN})
# The round GUI for nodes: scenes a node builds drawn at 360 x 360.
rcbench_suite(dk518_scene)
# The power node's values' model alone, without the 320 x 240 drawing.
# The Waveshare ESP32-S3-Touch-LCD-1.69's pin table, read through the node
# core's nc_board.h with the board's Kconfig choice from a stand-in
# sdkconfig.h.
rcbench_suite(nc_board_ws169)
target_sources(test_nc_board_ws169 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_ang_policy.c")
target_include_directories(test_nc_board_ws169 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stub/ws169"
    ${RCBENCH_NODE_MAIN}
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include")
# The node core's cell read and touch read on the ESP-IDF calls of nc_stub/.
rcbench_suite(nc_glue)
target_sources(test_nc_glue PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/power/nc_power.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/touch/nc_touch.c")
target_include_directories(test_nc_glue PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stub/ws169"
    "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/power"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/touch")
# The node core's Bluetooth LE peripheral on a stand-in of NimBLE: when it
# advertises, and the start made again after NimBLE refused one.
rcbench_suite(nc_ble)
target_sources(test_nc_ble PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/ble/nc_ble.c")
target_include_directories(test_nc_ble PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/ble"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/devota/include")
# The node core's NVS backend on a stand-in of ESP-IDF's nvs.h.
rcbench_suite(nc_nvs)
target_sources(test_nc_nvs PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/store/nc_nvs.c")
target_include_directories(test_nc_nvs PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/store")
# The Dial's bound panel from a store that may not answer.
rcbench_suite(dial_bond)
target_sources(test_dial_bond PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/dial/main/dial_bond.c")
target_include_directories(test_dial_bond PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/dial/main")
# The Dial's STATUS value between its two tasks.
rcbench_suite(dial_status)
target_sources(test_dial_status PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/dial/main/dial_status.c")
target_include_directories(test_dial_status PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/dial/main")
# The start and the points of each display node's touch controller: the same
# source with the board's header.
rcbench_suite(nc_touch_es3c28p)
rcbench_suite(nc_touch_k518)
rcbench_suite(nc_touch_ws169)
rcbench_suite(nc_touch_ws185)
foreach(board es3c28p k518 ws169 ws185)
    target_sources(test_nc_touch_${board} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/touch/nc_touch.c")
    target_include_directories(test_nc_touch_${board} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/stub/${board}"
        "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/touch")
endforeach()
# What the screens of the power and the angle role show, behind its lock.
rcbench_suite(node_vals)
target_sources(test_node_vals PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_vals.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_vmodel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_graph.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/board/node_light.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c")
target_include_directories(test_node_vals PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
    ${RCBENCH_NODE_MAIN})
rcbench_suite(node_vmodel)
target_sources(test_node_vmodel PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_vmodel.c")
target_include_directories(test_node_vmodel PRIVATE
    ${RCBENCH_NODE_MAIN})
# The angle role's settings, travel and CALIBRATE's names (node_aface.c)
# and the INA228's full scale and I2C SCAN line (node_rface.c).
rcbench_suite(node_aface)
target_sources(test_node_aface PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_aface.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_rface.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_scan.c")
target_include_directories(test_node_aface PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(nui)
# The palette is node_ui.h's: its colours are compared (macros only).
target_include_directories(test_nui PRIVATE
    ${RCBENCH_NODE_MAIN})
# The round node's bench-style screens (firmware/node/main/screen/node_bui*.c) on
# the glass and their navigation, with the scenes the docs show
# (bui_scenes.h).
set(NODE_BUI_SRCS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_bui.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_bui_set.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_bui_page.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_bui_ang.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_bui_keys.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_rface.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_aface.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_setup.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_board_vals.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_scan.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_store.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_vmodel.c")
rcbench_suite(node_bui)
target_sources(test_node_bui PRIVATE ${NODE_BUI_SRCS})
target_include_directories(test_node_bui PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(node_bui_nav)
target_sources(test_node_bui_nav PRIVATE ${NODE_BUI_SRCS})
target_include_directories(test_node_bui_nav PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(node_bui_redraw)
target_sources(test_node_bui_redraw PRIVATE ${NODE_BUI_SRCS})
target_include_directories(test_node_bui_redraw PRIVATE
    ${RCBENCH_NODE_MAIN})
# The label printer's labels as PNG images in reading orientation
# (render_label.c), each compared with its fixture: the layout per roll,
# the code and the text.  test/tools/test_label_qr.py decodes the codes.
add_executable(render_label render_label.c)
target_link_libraries(render_label PRIVATE ${UNDER_TEST} rcbench_mstime)
target_compile_options(render_label PRIVATE ${STRICT})
set(LABEL_FIXTURES "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/label")
file(STRINGS "${LABEL_FIXTURES}/cases.txt" _label_cases REGEX "^[^#]")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
             "${LABEL_FIXTURES}/cases.txt")
foreach(_case IN LISTS _label_cases)
    string(REPLACE "|" ";" _f "${_case}")
    list(GET _f 0 _name)
    list(GET _f 1 _roll)
    list(GET _f 2 _kind)
    list(GET _f 3 _text)
    list(GET _f 4 _dut)
    list(LENGTH _f _nf)
    set(_printer)
    if(_nf GREATER 5)
        list(GET _f 5 _file)
        set(_printer --printer
            "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/printers/${_file}")
    endif()
    add_test(NAME label_${_name}
        COMMAND render_label ${_printer} --roll ${_roll} --${_kind} "${_text}"
                --dut "${_dut}" --check "${LABEL_FIXTURES}/${_name}.png")
endforeach()
# A roll narrower than 15mm draws nothing on the T50M Pro: the tool exits 2.
add_test(NAME label_refuses_14mm
    COMMAND render_label --roll 14x30 --id KST_X10-0000A
            --check "${LABEL_FIXTURES}/40x30.png")
set_tests_properties(label_refuses_14mm PROPERTIES WILL_FAIL TRUE)
# The release signature: test_fw_sign verifies with Mbed TLS, and
# test_fw_sig_enforce runs test_fw_sig.c against the policy compiled with
# RCBENCH_SIGN_ENFORCE=1, the setting a build that enforces the signature
# uses (shared/fwupdate/include/fw_sig.h).
target_link_libraries(test_fw_sign PRIVATE rcbench_fwsign)
# test_devimg runs a device image's card signature through the same
# verifier.
target_link_libraries(test_devimg PRIVATE rcbench_fwsign)
add_executable(test_fw_sig_enforce test_fw_sig.c "${SHARED}/fwupdate/fw_sig.c")
target_compile_definitions(test_fw_sig_enforce PRIVATE RCBENCH_SIGN_ENFORCE=1)
target_link_libraries(test_fw_sig_enforce PRIVATE ${UNDER_TEST} rcbench_mstime)
target_include_directories(test_fw_sig_enforce PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(test_fw_sig_enforce PRIVATE ${STRICT}
                       -Werror=unused-function)
add_test(NAME fw_sig_enforce COMMAND test_fw_sig_enforce)
# The balance node's session alone: nb_core.c compiled with nb_core.h,
# protocols/rcnode and shared/vibe as its only include paths and no panel
# library linked, so a dependency on a screen, a setting or a text in the
# file fails this build.  nb_core.h is copied into a directory of its own;
# shared/ui/include holds every panel header.
set(NB_CORE_ALONE "${CMAKE_CURRENT_BINARY_DIR}/nb_core_alone")
configure_file("${SHARED}/ui/include/wireless/nb_core.h" "${NB_CORE_ALONE}/nb_core.h"
               COPYONLY)
add_executable(test_nb_core test_nb_core.c "${SHARED}/ui/wireless/nb_core.c")
target_include_directories(test_nb_core PRIVATE "${NB_CORE_ALONE}"
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(test_nb_core PRIVATE rcbench_vibe rcbench_rcnode m)
target_compile_options(test_nb_core PRIVATE ${STRICT}
                       -Werror=unused-function)
add_test(NAME nb_core COMMAND test_nb_core)

# test_log_event races two writers of a run's kept event on host threads.
find_package(Threads REQUIRED)
target_link_libraries(test_log_event PRIVATE Threads::Threads)
# The settings backup's views (render_sbk.c) are drawn by
# tools/render_ui.py; they are compiled here as well, as objects nothing
# links, so the host job holds them to -Werror and clang-tidy reads them
# with their own compile command.
add_library(render_sbk_views OBJECT render_sbk.c)
target_link_libraries(render_sbk_views PRIVATE ${UNDER_TEST} rcbench_mstime)
target_include_directories(render_sbk_views PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(render_sbk_views PRIVATE ${STRICT})
# FORMAT CARD's views (render_fmt.c), compiled here for the same reason.
add_library(render_fmt_views OBJECT render_fmt.c)
target_link_libraries(render_fmt_views PRIVATE ${UNDER_TEST} rcbench_mstime)
target_include_directories(render_fmt_views PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}" ${RCBENCH_UI_PRIVATE})
target_compile_options(render_fmt_views PRIVATE ${STRICT})
# PLANE's views (render_plane.c), compiled here for the same reason.
add_library(render_plane_views OBJECT render_plane.c
            render_plane_batch.c render_plane_file.c render_plane_sum.c
            servo_limit_state.c)
target_link_libraries(render_plane_views PRIVATE ${UNDER_TEST} rcbench_mstime)
target_include_directories(render_plane_views PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}" ${RCBENCH_UI_PRIVATE})
target_compile_options(render_plane_views PRIVATE ${STRICT})
# The board drawing the IOmcu image carries, generated by
# tools/gen_board_drawing.py: the suites that draw the picker draw the
# drawing an IOmcu serves.
set(BOARD_DRAWING
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/iomcu/src/board_drawing_rp2350_can.c")
foreach(suite board_drawing outputs_view picker_screen picker_screen_hold picker_screen_table picker_screen_copy picker_tags pin_take
              picker_layout picker_cat port_screens help_outputs dial_nav_hold
              outputs_node)
    target_sources(test_${suite} PRIVATE "${BOARD_DRAWING}")
endforeach()
# The rpbb plant simulator: one converter and its output filter around
# the control core (firmware/rpbb/core).
target_sources(test_rpbb_plant PRIVATE rpbb_plant.c)
# The end-to-end run of both converters: the register models driven over
# their I2C adapters, core 0's supervision, core 1's control tick and two
# plants.
target_sources(test_rpbb_e2e PRIVATE rpbb_plant.c)
# The rpbb GPIO map (firmware/rpbb/include/rpbb_pins.h), a header only.
target_include_directories(test_rpbb_pins PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/rpbb/include")
# The node firmware's pure decisions (firmware/node/main/common/node_policy.c):
# battery and sleep, compiled from the node's own folder.
target_sources(test_node_policy PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_policy.c")
target_include_directories(test_node_policy PRIVATE
    ${RCBENCH_NODE_MAIN})
# The power node's search of the INA228 and its shunt setting
# (firmware/node/main/sensor/node_pwr_sens.c), over a fake bus.
target_sources(test_node_pwr_sens PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_pwr_sens.c")
target_include_directories(test_node_pwr_sens PRIVATE
    ${RCBENCH_NODE_MAIN})
# The servo node's safety decisions and its poll of the Core2350B
# (firmware/node/main/servo/node_srv_policy.c, node_srv_poll.c).
target_sources(test_node_srv_policy PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c")
target_sources(test_node_srv_poll PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c")
foreach(suite node_srv_policy node_srv_poll)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_NODE_MAIN})
endforeach()
# The servo node's side of protocols/rcnode: the panel's writes into its
# posts and the view into RCNODE_T_SRV (node_srv_frame.c).
rcbench_suite(node_srv_frame)
target_sources(test_node_srv_frame PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c")
target_include_directories(test_node_srv_frame PRIVATE
    ${RCBENCH_NODE_MAIN})
# The servo node's ARM card: an ARM over Bluetooth LE arms only after the
# 2s hold on the node's screen (node_srv_ask.c, with the policy).
rcbench_suite(node_srv_ask)
target_sources(test_node_srv_ask PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_ask.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_ask PRIVATE
    ${RCBENCH_NODE_MAIN})
# The servo node's bond: which writes a central sends by its link's
# security and APP MODE, and the pairing window (node_srv_bond.c).
rcbench_suite(node_srv_bond)
target_sources(test_node_srv_bond PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_bond.c")
target_include_directories(test_node_srv_bond PRIVATE
    ${RCBENCH_NODE_MAIN})
# The servo role's part of the node's Bluetooth LE: the gate of its CONTROL
# writes by the link's bond, and what each carries on (node_srv_ble.c).
rcbench_suite(node_srv_ble)
target_sources(test_node_srv_ble PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_ble.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_bond.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c")
target_include_directories(test_node_srv_ble PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stub/es3c28p_srv"
    "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include"
    ${RCBENCH_NODE_MAIN})
# The servo role from its table entry to the pump's posts: the node's GATT
# callback on a stand-in of NimBLE (node_ble.c), the role's choice
# (node_role.c) and the servo's hooks and sink as the image links them.  A
# STOP must reach node_srv_post_stop(), and an image without the hooks must
# not start (test_node_role_refused, with a table of its own).
rcbench_suite(node_srv_role)
target_sources(test_node_srv_role PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_ble.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_role.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_roles.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_ble.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_bond.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c")
rcbench_suite(node_role_refused)
target_sources(test_node_role_refused PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_role.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_roles.c")
# test_log_open makes fdopen() fail once.
target_link_options(test_log_open PRIVATE -Wl,--wrap=fdopen)
# The role a node starts in and its change, in the C6-Zero's power image.
rcbench_suite(node_role)
target_sources(test_node_role PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_role.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_roles.c")
target_include_directories(test_node_role PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stub/c6zero")
target_include_directories(test_node_srv_role PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stub/es3c28p_srv")
target_include_directories(test_node_role_refused PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/stub/es3c28p_srv")
# The servo role's console lines are held too.
target_compile_definitions(test_node_srv_role PRIVATE NC_STUB_LOG=test_log)
foreach(suite node_srv_role node_role_refused node_role)
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/nc_stub"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/ble"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/store"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/devota/include"
        ${RCBENCH_NODE_MAIN})
endforeach()
# The servo node's run grant: one 2s hold on the RUN card arms a node run
# for its whole run, and a bonded central's ARM in APP MODE takes no card
# (node_srv_grant.c, with the card, the policy and the bond).
rcbench_suite(node_srv_grant)
target_sources(test_node_srv_grant PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_grant.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_ask.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_bond.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_grant PRIVATE
    ${RCBENCH_NODE_MAIN})
# An OFF pressed on the node against what a central sends after it.
rcbench_suite(node_srv_grant_off)
target_sources(test_node_srv_grant_off PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_grant.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_ask.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_grant_off PRIVATE
    ${RCBENCH_NODE_MAIN})
# The order in which the servo node's pump takes the panel's operations: a
# STOP or a SAFE before everything posted before it (node_srv_pump.c), over
# the real queue (node_srv_evq.c on the FreeRTOS calls of node_stub/), with
# the policy, the card, the grant and the switch.
rcbench_suite(node_srv_pump)
target_sources(test_node_srv_pump PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_pump.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_evq.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_card_ev.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_win.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_thr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_grant.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_ask.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_pw.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_pump PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/node_stub"
    ${RCBENCH_OUTPUTS_PUBLIC}
    ${RCBENCH_NODE_MAIN}
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include")
# The servo node's channel stream and the central's channel operations
# (node_srv_win.c, with the bindings and the poll's rules).
rcbench_suite(node_srv_win)
target_sources(test_node_srv_win PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_win.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c")
target_include_directories(test_node_srv_win PRIVATE
    ${RCBENCH_NODE_MAIN}
    ${RCBENCH_OUTPUTS_PUBLIC})
# The servo node's page tunnel: its judgement and run (node_srv_tun.c),
# with the dispatch of SRV_TUN (node_srv_frame.c) and the policy.
rcbench_suite(node_srv_tun)
target_sources(test_node_srv_tun PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_tun PRIVATE
    ${RCBENCH_NODE_MAIN})
# The tunnel's glue on the `srv` task (node_srv_tunq.c): the mailbox, the
# gates, and what a session's ON tells the grant before it goes.
rcbench_suite(node_srv_tunq)
target_sources(test_node_srv_tunq PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tunq.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_grant.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_ask.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_thr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_win.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_tunq PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/node_stub"
    ${RCBENCH_OUTPUTS_PUBLIC}
    ${RCBENCH_NODE_MAIN}
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include")
# A central's THROTTLE on the servo node: its judgement (node_srv_thr.c),
# the policy's age and latch, the frame's flag and the dispatch, and the
# channel commands' rule for throttles (node_srv_win.c).
rcbench_suite(node_srv_thr)
target_sources(test_node_srv_thr PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_thr.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_win.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c")
target_include_directories(test_node_srv_thr PRIVATE
    ${RCBENCH_NODE_MAIN}
    ${RCBENCH_OUTPUTS_PUBLIC})
# The panel's THROTTLE and BENCH subscription to the servo node
# (srv_thr.c through srv_node.c), its writes judged by the node's own
# throttle rules; and MOTOR & ESC on the node's outputs (node_motor.c),
# its throttle outputs held to the node's own reading of the pages.
rcbench_suite(srv_thr)
rcbench_suite(motor_node_target)
rcbench_suite(node_motor)
foreach(suite srv_thr node_motor)
    target_sources(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_thr.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c")
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_NODE_MAIN}
        ${RCBENCH_OUTPUTS_PUBLIC})
endforeach()
# The servo node's page subscriptions: the slots, their periods and pushes
# (node_srv_sub.c).
rcbench_suite(node_srv_sub)
target_sources(test_node_srv_sub PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_sub.c")
target_include_directories(test_node_srv_sub PRIVATE
    ${RCBENCH_NODE_MAIN})
# The servo node's stall stop: its rule over the sense windows
# (node_srv_stall.c), the policy's stop, the ARM card it closes
# (node_srv_ask.c) and the frame's event.
rcbench_suite(node_srv_stall)
target_sources(test_node_srv_stall PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_stall.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_ask.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_frame.c")
target_include_directories(test_node_srv_stall PRIVATE
    ${RCBENCH_NODE_MAIN})
# The servo node's screen: the bindings, the model, traces, layout and
# texts, the drawing (node_srv_bind.c, node_srv_view.c, node_srv_draw.c),
# the BOND screen (node_srv_bscr.c), MENU and its pages and settings
# (node_srv_menu.c, node_srv_uiset.c), RESTART's gate (node_srv_rst.c), and
# its splash (node_srv_spl.c, node_ui.c) and its touch (node_srv_touch.c).
rcbench_suite(node_srv_view)
rcbench_suite(node_srv_view_menu)
rcbench_suite(node_srv_view_run)
rcbench_suite(node_srv_touch)
rcbench_suite(node_srv_bscr)
rcbench_suite(node_srv_menu)
foreach(suite node_srv_view node_srv_view_menu node_srv_view_run node_srv_touch node_srv_bscr node_srv_menu)
    target_sources(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_view.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_draw.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_bscr.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_menu.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_uiset.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_rst.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_rail.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_spl.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_ui.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_touch.c")
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_NODE_MAIN}
        ${RCBENCH_OUTPUTS_PUBLIC})
endforeach()
# The servo node's screen switching the rail: the policy's gate and the
# OFF owed (node_srv_policy.c) and the rail's state, reasons and refusals
# (node_srv_rail.c); the POWER page's names (shared/link/link_pw_names.c).
rcbench_suite(node_srv_power)
target_sources(test_node_srv_power PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_rail.c")
target_include_directories(test_node_srv_power PRIVATE
    ${RCBENCH_NODE_MAIN})
# The screen's switch as a sequence over a fake IOmcu (node_srv_pw.c), with
# the real policy's keep() and gate (node_srv_policy.c) where a case attaches it.
rcbench_suite(node_srv_pw)
target_sources(test_node_srv_pw PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_pw.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c")
target_include_directories(test_node_srv_pw PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(link_pw_names)
# The records of the node's own settings (node_recs.c).
rcbench_suite(node_recs)
target_sources(test_node_recs PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_recs.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_store.c")
target_include_directories(test_node_recs PRIVATE
    ${RCBENCH_NODE_MAIN})
# The node's own settings (node_store.c), its I2C scan (node_scan.c), and
# the display node's boot splash and SETUP (node_setup.c,
# node_setup_view.c), from the node's own folder.
target_sources(test_node_store PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_store.c")
target_sources(test_node_scan PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_scan.c")
foreach(suite node_setup node_setup_board)
    target_sources(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_setup.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_board_vals.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_setup_view.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_ui.c"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/common/node_scan.c")
endforeach()
foreach(suite node_store node_scan node_setup node_setup_board)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_NODE_MAIN})
endforeach()
# The words of the nodes' own screens (node_text.def): every entry's German
# against its English, and what each reader gives where there is none.
rcbench_suite(node_text)
target_sources(test_node_text PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_view.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_screen/node_srv_rail.c")
target_include_directories(test_node_text PRIVATE
    ${RCBENCH_NODE_MAIN}
    ${RCBENCH_OUTPUTS_PUBLIC})
# The LED strip's cap runs 2^24 uniform colours and 10^6 random frames
# through ls_limit(): the suite's own loops are compiled -O2, so the time
# goes to the library, which keeps the build's flags (-O0 in Debug and in
# the coverage build).
target_compile_options(test_ledstrip_cap PRIVATE -O2)
# The display node's screen (firmware/node/main/screen/node_view.c) and its
# values' model (node_vmodel.c): the values, the touch, the formats and the
# drawing, from the node's own folder.
target_sources(test_node_view PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_view.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_ui.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_vmodel.c")
target_include_directories(test_node_view PRIVATE
    ${RCBENCH_NODE_MAIN})
# The display node's graph model (firmware/node/main/screen/node_graph.c), fed
# by the F5B replay (f5b_replay.c).
target_sources(test_node_graph PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_graph.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/f5b_replay.c")
target_include_directories(test_node_graph PRIVATE
    ${RCBENCH_NODE_MAIN})
# The display node's graph screen (firmware/node/main/screen/node_gview.c) over the
# graph model and the F5B replay.
target_sources(test_node_gview PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_gview.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_view.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_vmodel.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_ui.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_graph.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_temp.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/f5b_replay.c")
target_include_directories(test_node_gview PRIVATE
    ${RCBENCH_NODE_MAIN})
# The display node's TMP1075s (firmware/node/main/sensor/node_temp.c) over the
# modelled bus of fake_ina.h.
target_sources(test_node_temp PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/sensor/node_temp.c")
target_include_directories(test_node_temp PRIVATE
    ${RCBENCH_NODE_MAIN})
# The display node's strip inputs and LIGHT chip (node_light.c), and the
# strip's frames and cap before every send (node_strip.c) over a recording
# fake of its hardware (fake_strip_hw.c).
target_sources(test_node_light PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/board/node_light.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_graph.c")
target_sources(test_node_strip PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_text.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/board/node_strip.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/board/node_light.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/screen/node_graph.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_strip_hw.c")
foreach(suite node_light node_strip)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_NODE_MAIN})
endforeach()
# The I2C queue's suites run it over a modelled bus (i2c_txq_model.c).
foreach(suite i2c_txq i2c_txq_calls i2c_txq_wire sense_txq sense_txq_svc)
    target_sources(test_${suite} PRIVATE
                   "${CMAKE_CURRENT_SOURCE_DIR}/i2c_txq_model.c")
endforeach()
# The file manager's suites, and the Wi-Fi page's file API's, run the
# core over a card in memory.
foreach(suite card_fmt fm_tree fm_ops fm_servo fm_logname fm_recheck fm_match fm_req wa_api wa_api_file
              wa_api_write shot_file la_fetch)
    target_sources(test_${suite} PRIVATE
                   "${CMAKE_CURRENT_SOURCE_DIR}/fm_fake.c")
endforeach()
# FILES' suites run the screen over that card behind a card task on the
# test's own thread (files_host_io.c), and reach its layout through
# files_int.h.
foreach(suite fmt_screen files_screen files_ops files_open files_layout files_view
              files_edit files_save files_changed files_rescan logs_strip
              help_files)
    target_sources(test_${suite} PRIVATE
                   "${CMAKE_CURRENT_SOURCE_DIR}/fm_fake.c"
                   "${CMAKE_CURRENT_SOURCE_DIR}/files_host_io.c")
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
# RUDDER's suites reach the task's layout and state through
# servo_rudder_int.h, AUTO's box through servo_rudder_auto_panel_int.h; the menu
# openers' suite taps AUTO's READY rows by their enum (servo_ready_int.h).
# SERVO's lists suite reads the supply's hold through esc_wire_int.h.  The
# GRAPH key's suite poses the three servo runs' results in the screen's
# state (servo_screen_int.h), LIMIT RUN's card suite ends too near.
foreach(suite servo_rudder_panel servo_rudder_steps servo_rudder_zero rudder_layout keypad_rows_servo
        servo_rauto_kst servo_rauto_panel servo_rauto_hitec servo_rudder_flap servo_linkage_card servo_linkage_rudder
        rudder_flap_view servo_ready servo_rauto_seq servo_limrun_ready
        servo_limrun_seq servo_dial_runs menu_openers servo_test_ready servo_drive_ready
        servo_ready_line servo_ready_tags servo_order_at servo_fed_gate servo_limit_hitec servo_drive_supply servo_power_view
        servo_limit_hitec_stop servo_limit_panel servo_end_ask servo_run_power
        servo_family_pick hitec_series_row
        hitec_connect_grey kst_connect_grey kst_panel_frame kst_panel_limrun hitec_panel_frame hitec_panel_move prog5v_servo servo_supply prog5v_input prog5v_leave prog5v_leave_hitec servo_hub
        servo_angle_pick servo_settings_rows servo_profile_live servo_lists_rows
        servo_live_zero graph_key servo_node_source servo_angle_pick_node
        prog_node servo_state_reset)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
target_sources(test_kst_panel_limrun PRIVATE servo_limit_state.c)
target_sources(test_servo_limit_panel PRIVATE servo_limit_state.c)
target_sources(test_servo_end_ask PRIVATE servo_limit_state.c)
target_sources(test_plane_batch_end PRIVATE servo_limit_state.c)
# UPDATES' steps' suites reach the card's paragraphs and the controls'
# rectangles through upd_wiz_view.h, the IOmcu's suites the steps and
# SINGLE UPDATES' latch through it and upd_single.h; the wireless devices'
# suite a step's name.
foreach(suite upd_wiz_view upd_usb upd_run upd_coproc coproc_update_screen
        upd_dev cu_carrier)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
# test_text_formats measures LOGS' footer messages in the footer's own
# geometry (log_viewer_int.h).
target_include_directories(test_text_formats PRIVATE
    ${RCBENCH_UI_PRIVATE})
# test_log_series sets the plot's columns and reads its traces
# (log_viewer_int.h, log_graph_int.h).
target_include_directories(test_log_series PRIVATE
    ${RCBENCH_UI_PRIVATE})
# SETUP's split-pane dispatch (settings_screen_int.h).
target_include_directories(test_settings_panes PRIVATE
    ${RCBENCH_UI_PRIVATE})
# test_port_screens holds picker_port.c and the OUTPUTS entry's guards
# through their screen-private headers.
target_include_directories(test_port_screens PRIVATE
    ${RCBENCH_UI_PRIVATE})
# test_outputs_view holds the board view's layout through the same header,
# test_help_outputs the guide's marks, test_dial_nav_hold CLEAR ALL's key,
# test_pin_take the ports' PWM pins and the guide's pages.
# test_picker_screen_copy the port rows under the channel list.
# test_outputs_node the switch's place in the board view.
# test_outputs_screen the key of UNBIND ALL PINS in the grid.
# test_analyser_lanes the lanes' geometry (analyser_lanes_int.h).
foreach(suite outputs_screen outputs_view outputs_node help_outputs
              dial_nav_hold pin_take picker_screen_copy analyser_lanes)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
# RAW DATA on PPM: the widths view's geometry and drawing (analyser_raw_int.h).
rcbench_suite(analyser_raw)
target_include_directories(test_analyser_raw PRIVATE
    ${RCBENCH_UI_PRIVATE})
# RECEIVER's supplies: the servo supply box's rectangles and lines
# (analyser_supply_int.h).
rcbench_suite(analyser_supply)
rcbench_suite(analyser_supply_disarm)
# RECEIVER's MAPPING tab: its faces (analyser_map_int.h).
rcbench_suite(analyser_map)
target_include_directories(test_analyser_map PRIVATE
    ${RCBENCH_UI_PRIVATE})
# The one table of what the programmers hold (prog_hold.h).
rcbench_suite(prog_hold)
target_include_directories(test_on_clear PRIVATE
    ${RCBENCH_UI_PRIVATE})
foreach(suite analyser_supply analyser_supply_disarm help_receiver)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
# The session's suites read its state through its private seam, esc_wire_int.h.
foreach(suite esc_wire_panel esc_wire_rows esc_wire_write esc_wire_stages esc_wire_screens
        esc_wire_walk esc_wire_press esc_wire_node)
    target_include_directories(test_${suite} PRIVATE
                               ${RCBENCH_UI_PRIVATE})
endforeach()

# The screens' suites of programming for YGE ESCs read its state through its
# private seam, yge_panel_int.h.
foreach(suite yge_panel yge_panel_write yge_panel_stages yge_panel_screens
        yge_panel_node yge_panel_walk)
    target_include_directories(test_${suite} PRIVATE
                               ${RCBENCH_UI_PRIVATE})
endforeach()
# test_yge_panel_screens says every message through the model's private
# seam, yge_prog_int.h.
target_include_directories(test_yge_panel_screens PRIVATE
                           ${RCBENCH_BENCH_PRIVATE})

# test_prog_star measures the values of all three through their seams.
target_include_directories(test_prog_star PRIVATE
                           ${RCBENCH_UI_PRIVATE})

# test_yge_prog_base sends a WRITE past every panel check, through the
# model's private seam, yge_prog_int.h.
target_include_directories(test_yge_prog_base PRIVATE
                           ${RCBENCH_BENCH_PRIVATE})

# test_esc_stick_layout holds ESC STICK's controls through the session's
# private seam, esc_stick_panel_int.h.
target_include_directories(test_esc_stick_layout PRIVATE
    ${RCBENCH_UI_PRIVATE})
# The IOmcu's output layer, built from its firmware source over fake
# pin drivers (in the suite) and the two clocks of pico_stub/pico/stdlib.h,
# so test_outputs_hw holds the telemetry ages across the millisecond wrap.
set(IOMCU_SRC "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/iomcu/src")
# test_outputs_hw_ports holds the programming ports there the same way.
# test_carrier_rev_pins runs the rbmod carrier's version on it.
foreach(suite outputs_hw outputs_hw_ports rsn_throttle carrier_rev_pins)
    target_sources(test_${suite} PRIVATE "${IOMCU_SRC}/outputs_hw.c"
                   "${CMAKE_CURRENT_SOURCE_DIR}/out_sbus_fake.c")
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/pico_stub"
        ${RCBENCH_IOMCU_SRC}
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/iomcu/include"
        "${PROTOCOLS}/dshot/rp2350"
        "${PROTOCOLS}/ppm/rp2350"
        "${PROTOCOLS}/sbus/rp2350")
    # As the IOmcu build sets them: slots and programming ports.
    target_compile_definitions(test_${suite} PRIVATE OUT_DSHOT_MAX_PINS=20u
                                                     OUT_PPM_MAX_PINS=16u)
endforeach()
# The IOmcu's sensor bus wire, built from its firmware source over the
# suite's own I2C block driver on the modelled bus (i2c_txq_model.c) and
# the timer of sense_i2c_stub/, so test_sense_i2c holds the glue between
# core 1 and the queue.
target_sources(test_sense_i2c PRIVATE "${IOMCU_SRC}/sense_i2c.c"
               "${CMAKE_CURRENT_SOURCE_DIR}/i2c_txq_model.c")
target_include_directories(test_sense_i2c PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/sense_i2c_stub"
    ${RCBENCH_IOMCU_SRC}
    "${PROTOCOLS}/i2c_txq/rp2350")
# Board 4's shared sensor bus: the same source built with SENSE_I2C_SHARED,
# the rail controller's transactions through core 1's queue.
rcbench_suite(sense_i2c_share)
target_sources(test_sense_i2c_share PRIVATE "${IOMCU_SRC}/sense_i2c.c"
               "${CMAKE_CURRENT_SOURCE_DIR}/i2c_txq_model.c")
target_include_directories(test_sense_i2c_share PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/sense_i2c_stub"
    ${RCBENCH_IOMCU_SRC}
    "${PROTOCOLS}/i2c_txq/rp2350")
target_compile_definitions(test_sense_i2c_share PRIVATE SENSE_I2C_SHARED=1)
# The IOmcu's page files with iomcu.h and the output layer, over the fake
# pins, store and UART of iomcu_rig.c: one suite a board or page.
rcbench_suite(iomcu_pages)
rcbench_suite(iomcu_pages_rbmod)
rcbench_suite(iomcu_supply)
foreach(suite iomcu_pages iomcu_pages_rbmod iomcu_supply)
    target_sources(test_${suite} PRIVATE iomcu_rig.c out_sbus_fake.c
                   "${IOMCU_SRC}/iomcu_pages.c" "${IOMCU_SRC}/iomcu_bind.c"
                   "${IOMCU_SRC}/iomcu_ports.c" "${IOMCU_SRC}/iomcu_sense.c"
                   "${IOMCU_SRC}/outputs_hw.c"
                   "${IOMCU_SRC}/board_drawing_rp2350_can.c")
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/pico_stub"
        ${RCBENCH_IOMCU_SRC}
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/iomcu/include"
        "${PROTOCOLS}/dshot/rp2350" "${PROTOCOLS}/ppm/rp2350"
        "${PROTOCOLS}/sbus/rp2350" "${PROTOCOLS}/kst/rp2350"
        "${PROTOCOLS}/hitec/rp2350" "${PROTOCOLS}/escwire/rp2350"
        "${PROTOCOLS}/openyge/rp2350" "${PROTOCOLS}/pdmini/rp2350")
    # As the IOmcu build sets them.
    target_compile_definitions(test_${suite} PRIVATE OUT_DSHOT_MAX_PINS=20u
                                                     OUT_PPM_MAX_PINS=16u
                                                     SENSE_TRACE=0)
endforeach()
target_compile_definitions(test_iomcu_pages_rbmod PRIVATE IOMCU_BOARD_RBMOD=1)
# test_iomcu_ports includes iomcu_ports.c, which names its folder's headers.
target_include_directories(test_iomcu_ports PRIVATE ${RCBENCH_IOMCU_SRC})
# The I2C pin pair rule: the link's, the queue driver's and the TPS55285
# target driver's against the RP2350's GPIO function table, and every
# board's pairs.
rcbench_suite(i2c_pair)
target_include_directories(test_i2c_pair PRIVATE
    "${PROTOCOLS}/i2c_txq/rp2350"
    "${PROTOCOLS}/tps55285/rp2350")
# SENSE on parts another master sets up: written never, read at shunt
# and bus only (board 4's INA3221s).
rcbench_suite(sense_ro)
# The panel's SD card mount, built from its firmware source over the
# ESP-IDF calls of storage_stub/, so test_storage holds what a mount tried
# again with no card sets up and logs.
set(PANEL_STORAGE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/storage")
# test_storage_swap holds the card taken out, swapped or put in while the
# panel runs over the same slot (storage_stub/storage_fake.c).
# test_storage_format holds the format's checks, in their order and before
# the first write, over the same slot.
foreach(suite storage storage_format storage_swap)
    target_sources(test_${suite} PRIVATE "${PANEL_STORAGE}/storage.c"
                   "${PANEL_STORAGE}/storage_list.c"
                   "${PANEL_STORAGE}/storage_format.c"
                   "${PANEL_STORAGE}/storage_mkfs.c"
                   "${CMAKE_CURRENT_SOURCE_DIR}/storage_stub/storage_fake.c")
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/storage_stub"
        "${PANEL_STORAGE}" "${PANEL_STORAGE}/include")
endforeach()
# test_fm_name holds the file manager's name and path limits to the
# storage component's walk (STORAGE_NAME_MAX), from its own header.
target_include_directories(test_fm_name PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/storage_stub" "${PANEL_STORAGE}/include")
# The pins the IOmcu reserves at boot, from its own header, so
# test_settings_pins_hub holds Sensor SDA's values to the page as the
# firmware starts it.  settings_rig.h includes the header, so every
# settings suite finds it.
foreach(suite settings settings_sbus settings_stall settings_screen settings_gesture settings_pins_hub settings_carrier sensors_carrier sensors_pane settings_keypad
              keypad_rows_setup
              settings_leave settings_folders settings_file settings_backup sbk_screen sbk_states fmt_screen settings_sensors settings_rows settings_grid
              wall_clock wireless_imu imu_pane wireless_pane wireless_pnode wireless_pnode_cfg wireless_bal dial_nav
              dial_bind pnode_bind bal_bind wl_search wireless_printer
              wireless_printer_drv wireless_ang wireless_srv wireless_role iomcu_pins_gen iomcu_pins_rbmod iomcu_pins_rsn iomcu_pins_rsn9)
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/iomcu/include")
endforeach()
# Bench recordings the servo test replays, by an absolute path, so
# test_servo_test_replay and test_servo_test_win read them from whatever
# directory they are started in.
target_compile_definitions(test_servo_test_replay PRIVATE
    "FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\"")
target_compile_definitions(test_servo_test_win PRIVATE
    "FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\"")
# The windows of a servo with weights on its arm, for LOAD RUN's evaluation.
target_compile_definitions(test_servo_load PRIVATE
    "FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\"")
# And the made telemetry wire test_sport reads.
target_compile_definitions(test_sport PRIVATE
    "FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\"")
# test_logview_time draws two of those recordings in LOGS' graph.
target_compile_definitions(test_logview_time PRIVATE
    "FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\"")
# The profiles of record, by an absolute path, so test_esc_profiles reads
# them from whatever directory it is started in.
target_compile_definitions(test_esc_profiles PRIVATE
    "PROFILE_DIR=\"${SHARED}/esc/profiles\"")
# test_text_hl classes a profile of record as JSON, from the same folder.
target_compile_definitions(test_text_hl PRIVATE
    "PROFILE_DIR=\"${SHARED}/esc/profiles\"")
# The phase tap's PIO program, assembled from its source by the test and
# held to the words pioasm gives (the firmware build checks the same file).
target_compile_definitions(test_tone_pio PRIVATE
    "TONE_CAP_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/phase_tap/rp2350/tone_cap.pio\""
    "TONE_CAP_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/tone_cap_words.txt\"")
# The pass-through's PIO programs, the same way.
target_compile_definitions(test_pass_pio PRIVATE
    "PASS_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/passthru/rp2350/pass.pio\""
    "PASS_MIRROR_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pass_mirror_words.txt\""
    "PASS_CAPTURE_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pass_capture_words.txt\"")
# The KST line's PIO program, the same way.
target_compile_definitions(test_kst_pio PRIVATE
    "KST_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/kst/rp2350/kst_line.pio\""
    "KST_LINE_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/kst_line_words.txt\"")
# The Hitec line's PIO program, the same way.
target_compile_definitions(test_hitec_pio PRIVATE
    "HITEC_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/hitec/rp2350/hitec_line.pio\""
    "HITEC_LINE_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/hitec_line_words.txt\"")
# The end of a LISTEN's answer, on the same program.
target_compile_definitions(test_hitec_pio_answer PRIVATE
    "HITEC_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/hitec/rp2350/hitec_line.pio\"")
# The signal wire's PIO program, the same way.
target_compile_definitions(test_ew_pio PRIVATE
    "EW_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/escwire/rp2350/ew_line.pio\""
    "EW_LINE_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/ew_line_words.txt\"")

# The telemetry wire's PIO program of programming for YGE ESCs, the same
# way.
target_compile_definitions(test_openyge_pio PRIVATE
    "OY_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/openyge/rp2350/oy_line.pio\""
    "OY_LINE_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/oy_line_words.txt\"")

# The receiver line's PIO programs, the same way.
target_compile_definitions(test_rxu_pio PRIVATE
    "RXU_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350/rxu_line.pio\""
    "RXU_RX8_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rxu_rx8_words.txt\""
    "RXU_RX9_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rxu_rx9_words.txt\"")

# The S.BUS output's RP2350 driver, on a fake of the pico-sdk calls it makes:
# what it claims and what it leaves on the pad.
target_sources(test_sbus_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/sbus/rp2350/out_sbus.c")
target_include_directories(test_sbus_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_sbus"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/sbus/rp2350")

# The S.BUS output's PIO program, the same way.
target_compile_definitions(test_sbus_pio PRIVATE
    "SBUS_TX_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/sbus/rp2350/sbus_tx.pio\""
    "SBUS_TX_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/sbus_tx_words.txt\"")

# The pass-through's frames from the wire: the same program in the same model.
target_compile_definitions(test_rx_pass_pio PRIVATE
    "RXU_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350/rxu_line.pio\"")

# The pulse input's PIO program, the same way, and its RP2350 driver on a
# fake of the pico-sdk calls it makes.
target_compile_definitions(test_pulse_pio PRIVATE
    "PULSE_CAP_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/pulse_in/rp2350/pulse_cap.pio\""
    "PULSE_CAP_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/pulse_cap_words.txt\"")
target_sources(test_pulse_cap PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/pulse_in/rp2350/pulse_cap.c")
target_include_directories(test_pulse_cap PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_pulse"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/pulse_in/rp2350")

# The telemetry line's PIO program, the same way, and its RP2350 driver on a
# fake of the pico-sdk calls it makes.
target_compile_definitions(test_btl_pio PRIVATE
    "BTLINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/btline/rp2350/btline.pio\""
    "BTLINE_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/btline_words.txt\"")
target_sources(test_btl_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/btline/rp2350/btl_line.c")
target_include_directories(test_btl_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_btl"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/btline/rp2350")

# The edge program of the PPM bus, the same way.
target_compile_definitions(test_rxu_ppm_pio PRIVATE
    "RXU_LINE_PIO=\"${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350/rxu_line.pio\""
    "RXU_PPM_WORDS=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures/rxu_ppm_words.txt\"")

# The receiver line's RP2350 driver, on a fake of the pico-sdk calls it makes:
# what it leaves on the pad.
target_sources(test_rxu_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350/rxu_line.c")
target_include_directories(test_rxu_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_rxu"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350")

# The stop path's property test runs the real receiver line on the same fake.
target_sources(test_rx_port_prop PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350/rxu_line.c")
target_include_directories(test_rx_port_prop PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_rxu"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/rxuart/rp2350")

# The Hitec line's RP2350 driver, on a fake of the pico-sdk calls it makes:
# the order of the stop, the receive FIFO's drain, the count and the restart.
target_sources(test_hitec_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/hitec/rp2350/hitec_line.c")
target_include_directories(test_hitec_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_hitec"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/hitec/rp2350")

# The DShot pin driver, on a fake of the pico-sdk calls it makes: the level
# it leaves on the pad at each step.
target_sources(test_out_dshot PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/dshot/rp2350/out_dshot.c")
target_include_directories(test_out_dshot PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico_dshot"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/dshot/rp2350")

# The KST line's RP2350 driver, on a fake of the pico-sdk calls it makes: the
# pad and the pin's direction in the PIO block from the close to the next user.
target_sources(test_kst_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/kst/rp2350/kst_line.c")
target_include_directories(test_kst_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/kst/rp2350")

# The signal wire's RP2350 driver, on a fake of the pico-sdk calls it makes.
target_sources(test_ew_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/escwire/rp2350/ew_line.c")
target_include_directories(test_ew_line PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/fake_pico"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../protocols/escwire/rp2350")

# The ZIP archives test_wa_zip writes, opened by Python's zipfile and by
# unzip(1): an archive the panel sends has to open in programs other than
# the code that wrote it.
target_compile_definitions(test_wa_zip PRIVATE
    "ZIP_OUT_DIR=\"${CMAKE_CURRENT_BINARY_DIR}/wa_zip\"")
set_tests_properties(wa_zip PROPERTIES FIXTURES_SETUP wa_zip_archives)

# The pictures test_png_enc writes, decoded by Python's zlib: a screenshot
# has to open in programs other than the code that wrote it.
add_test(NAME png_enc_dump
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/png_enc")
add_test(NAME png_enc_write
    COMMAND test_png_enc "${CMAKE_CURRENT_BINARY_DIR}/png_enc")
set_tests_properties(png_enc_dump PROPERTIES FIXTURES_SETUP png_enc_dir)
set_tests_properties(png_enc_write PROPERTIES
    FIXTURES_SETUP png_enc_files FIXTURES_REQUIRED png_enc_dir)

# The pages test_wa_page writes, their script handed to node: a text that
# breaks the script leaves the Upload button without its handler.
target_compile_definitions(test_wa_page PRIVATE
    "PAGE_OUT_DIR=\"${CMAKE_CURRENT_BINARY_DIR}/wa_page\"")
set_tests_properties(wa_page PROPERTIES FIXTURES_SETUP wa_page_files)

# The page with the panel's highlighter and the lines test_wa_hl classes
# with text_hl_line(), handed to node with the page's own hl.js: the
# highlighter is written twice, in C and in JavaScript.
target_compile_definitions(test_wa_hl PRIVATE
    "HL_OUT_DIR=\"${CMAKE_CURRENT_BINARY_DIR}/wa_hl\""
    "PROFILE_DIR=\"${SHARED}/esc/profiles\"")
set_tests_properties(wa_hl PROPERTIES FIXTURES_SETUP wa_hl_files)

# The page as the panel builds it, for the browser test (test/web): the
# mock server runs this program and serves its files.  The test here holds
# that it writes both pages.
add_executable(wa_page_dump wa_page_dump.c)
target_link_libraries(wa_page_dump PRIVATE ${UNDER_TEST})
target_include_directories(wa_page_dump PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(wa_page_dump PRIVATE ${STRICT})
add_test(NAME wa_page_dump
    COMMAND wa_page_dump "${CMAKE_CURRENT_BINARY_DIR}/wa_page_out")

# The CSV reader's figures of the log corpus, as JSON: the browser log
# viewer's reader (viewer/src/reader) is held to them by its unit tests.
# The test fails when viewer/test/reader-figures.json differs from what the
# C reader reads; `log_figures --write` with the same arguments rewrites it.
add_executable(log_figures log_figures.c)
target_link_libraries(log_figures PRIVATE ${UNDER_TEST})
target_compile_options(log_figures PRIVATE ${STRICT})
add_test(NAME log_figures
    COMMAND log_figures --check viewer/test/reader-figures.json
            test/host/fixtures viewer/test/cases
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../..")
# The paths stand relative to the tree's root in the JSON, so the test runs
# there; these are the files it reads beside test/host (tools/mutate.py
# copies them).
set_tests_properties(log_figures PROPERTIES REQUIRED_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/../../viewer/test/reader-figures.json;${CMAKE_CURRENT_SOURCE_DIR}/../../viewer/test/cases")

# The figures between LOGS' two cursors, as JSON: the browser log viewer's
# (viewer/src/plot) are held to them by its unit tests.
# `cursor_figures --write` with the same argument rewrites the file.
add_executable(cursor_figures cursor_figures.c)
target_link_libraries(cursor_figures PRIVATE ${UNDER_TEST})
target_compile_options(cursor_figures PRIVATE ${STRICT})
add_test(NAME cursor_figures
    COMMAND cursor_figures --check viewer/test/cursor-figures.json
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set_tests_properties(cursor_figures PROPERTIES REQUIRED_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/../../viewer/test/cursor-figures.json")

# Batches of a plane and what the panel reads out of them, as JSON: the
# browser log viewer's SUMMARY (viewer/src/plane) is held to them by its unit
# tests.  `plane_web --write` with the same argument rewrites the file.
add_executable(plane_web plane_web.c)
target_link_libraries(plane_web PRIVATE ${UNDER_TEST})
target_compile_options(plane_web PRIVATE ${STRICT})
add_test(NAME plane_web
    COMMAND plane_web --check viewer/test/plane-sums.json
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../..")
set_tests_properties(plane_web PROPERTIES REQUIRED_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/../../viewer/test/plane-sums.json")

# The label printer's encoder as a program: test/tools/test_lzlit.py
# compiles the same file and decodes its streams with liblzma.  Built here
# so the suite's flags hold it too.
add_executable(lzlit_cli lzlit_cli.c)
target_link_libraries(lzlit_cli PRIVATE rcbench_supvan)
target_compile_options(lzlit_cli PRIVATE ${STRICT})

# The page with the editor and the fixtures test_wa_edit writes from the
# panel's text buffer and the KST file reader, handed to node with the
# page's own edit.js.
target_compile_definitions(test_wa_edit PRIVATE
    "EDIT_OUT_DIR=\"${CMAKE_CURRENT_BINARY_DIR}/wa_edit\"")
set_tests_properties(wa_edit PROPERTIES FIXTURES_SETUP wa_edit_files)

# The headers of protocols/kst as C++: a driver may be written in it.  The
# program includes all 7, calls one function of each module and links against
# the C library, so a header that is not valid C++ fails the build and a
# missing extern "C" guard fails the link.  Without a C++ compiler the check
# is not built, and the configure step fails when the environment variable CI
# is set.
include(CheckLanguage)
check_language(CXX)
if(CMAKE_CXX_COMPILER)
    enable_language(CXX)
    add_executable(kst_headers_cxx kst_headers.cpp)
    target_link_libraries(kst_headers_cxx PRIVATE rcbench_kst)
    target_compile_options(kst_headers_cxx PRIVATE -Wall -Wextra -Werror)
    set_target_properties(kst_headers_cxx PROPERTIES
        CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
    add_test(NAME kst_headers_cxx COMMAND kst_headers_cxx)
    # The headers of protocols/hitec, the same way.
    add_executable(hitec_headers_cxx hitec_headers.cpp)
    target_link_libraries(hitec_headers_cxx PRIVATE rcbench_hitec)
    target_compile_options(hitec_headers_cxx PRIVATE -Wall -Wextra -Werror)
    set_target_properties(hitec_headers_cxx PROPERTIES
        CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
    add_test(NAME hitec_headers_cxx COMMAND hitec_headers_cxx)
    # The headers of protocols/escwire, the same way.
    add_executable(escwire_headers_cxx escwire_headers.cpp)
    target_link_libraries(escwire_headers_cxx PRIVATE rcbench_escwire)
    target_compile_options(escwire_headers_cxx PRIVATE -Wall -Wextra -Werror)
    set_target_properties(escwire_headers_cxx PROPERTIES
        CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
    add_test(NAME escwire_headers_cxx COMMAND escwire_headers_cxx)
    # The header of protocols/i2c_txq, the same way.
    add_executable(i2c_txq_headers_cxx i2c_txq_headers.cpp)
    target_link_libraries(i2c_txq_headers_cxx PRIVATE rcbench_i2c_txq)
    target_compile_options(i2c_txq_headers_cxx PRIVATE -Wall -Wextra -Werror)
    set_target_properties(i2c_txq_headers_cxx PROPERTIES
        CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON)
    add_test(NAME i2c_txq_headers_cxx COMMAND i2c_txq_headers_cxx)
elseif(DEFINED ENV{CI})
    message(FATAL_ERROR
        "No C++ compiler and CI is set: the KST, Hitec, ESC wire and I2C queue headers cannot be checked")
else()
    message(STATUS "No C++ compiler: the KST, Hitec, ESC wire and I2C queue headers are not checked as C++")
endif()

# tools/sense_trace.py, the host side of the IOmcu's SENSE_TRACE
# build.  sense_trace_replay is the program the tool drives: the move rules
# of shared/servo, linked.  sense_trace_gen writes the console log the
# trace code gives for servo_sim's servo, which is the fixture the tool is
# tested on; the test fails when the checked-in fixture is not what the
# generator writes.
add_executable(sense_trace_replay sense_trace_replay.c)
target_link_libraries(sense_trace_replay PRIVATE ${UNDER_TEST})
add_executable(sense_trace_gen sense_trace_gen.c)
target_link_libraries(sense_trace_gen PRIVATE ${UNDER_TEST})
target_compile_options(sense_trace_replay PRIVATE ${STRICT})
target_compile_options(sense_trace_gen PRIVATE ${STRICT})
target_include_directories(sense_trace_gen PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}")
# Registered where the tool is: a copy of the tree without tools/, as
# tools/mutate.py makes one, builds the two programs and runs no tool.
find_package(Python3 REQUIRED COMPONENTS Interpreter)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/sense_trace.py")
add_test(NAME sense_trace_tool
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/test_sense_trace_tool.py"
            --replay $<TARGET_FILE:sense_trace_replay>
            --gen $<TARGET_FILE:sense_trace_gen>
            --fixtures "${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
            --work "${CMAKE_CURRENT_BINARY_DIR}/sense_trace_tool")
endif()

# CHECK_EQ compares as long and refuses a floating operand at compile time.
# The compiler has to stop at that static assertion: the test passes on its
# message and fails when check_eq_float.c.in compiles.  The file is C under
# a name no build, clang-tidy or cppcheck list of *.c takes.
add_test(NAME harness_check_eq_refuses_float
    COMMAND ${CMAKE_C_COMPILER} -std=c11 -fsyntax-only -x c
            "-I${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_CURRENT_SOURCE_DIR}/check_eq_float.c.in")
set_tests_properties(harness_check_eq_refuses_float PROPERTIES
    PASS_REGULAR_EXPRESSION "CHECK_EQ cuts a float to long")

add_test(NAME png_enc_check
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/check_png_enc.py"
            "${CMAKE_CURRENT_BINARY_DIR}/png_enc")
set_tests_properties(png_enc_check PROPERTIES
    FIXTURES_REQUIRED png_enc_files)

add_test(NAME wa_zip_check
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/check_wa_zip.py"
            "${CMAKE_CURRENT_BINARY_DIR}/wa_zip")
set_tests_properties(wa_zip_check PROPERTIES
    FIXTURES_REQUIRED wa_zip_archives)

# node reads the script of each page.  Without node on the PATH the test is
# skipped (exit 77); the CI runner image carries node, and a CI step fails
# the job if it does not.
add_test(NAME wa_page_script
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/check_wa_page.py"
            "${CMAKE_CURRENT_BINARY_DIR}/wa_page")
set_tests_properties(wa_page_script PROPERTIES
    FIXTURES_REQUIRED wa_page_files SKIP_RETURN_CODE 77)

# node classes every fixture line with the page's hl.js and holds the spans
# to text_hl_line()'s; skipped (77) without node, as wa_page_script.
add_test(NAME wa_hl_script
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/check_wa_hl.py"
            "${CMAKE_CURRENT_BINARY_DIR}/wa_hl")
set_tests_properties(wa_hl_script PROPERTIES
    FIXTURES_REQUIRED wa_hl_files SKIP_RETURN_CODE 77)

# node runs the page's edit.js on those fixtures and on its own cases of
# the save: If-Match, the 412, the limits and the unsaved question;
# skipped (77) without node.
add_test(NAME wa_edit_script
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/check_wa_edit.py"
            "${CMAKE_CURRENT_BINARY_DIR}/wa_edit")
set_tests_properties(wa_edit_script PROPERTIES
    FIXTURES_REQUIRED wa_edit_files SKIP_RETURN_CODE 77)

# node runs the page's write.js and edit.js over a document and a panel of
# its own: the code question's bound write, its late answer, REPLACE's ETag
# from /api/info; skipped (77) without node.
add_test(NAME wa_write_script
    COMMAND ${Python3_EXECUTABLE}
            "${CMAKE_CURRENT_SOURCE_DIR}/check_wa_write.py"
            "${CMAKE_CURRENT_BINARY_DIR}/wa_edit")
set_tests_properties(wa_write_script PROPERTIES
    FIXTURES_REQUIRED wa_edit_files SKIP_RETURN_CODE 77)

# The profile generator against the card reader: fuzz_parity.py changes the
# profiles of record, reads each result with tools/gen_esc_profiles.py and,
# through esc_parse_dump, with esc_profile_parse(), and fails on a file the
# two read differently.  2 fixed seeds of 1500 cases each: 6.2s measured on
# one x86-64 host, 8.1s in the sanitizer build, stopped after 300s.
# Not in the coverage build: the cases follow Python's random module, and
# the figure CI measures is what the C suites reach on any Python.
if(NOT ENABLE_COVERAGE)
    add_executable(esc_parse_dump esc_parse_dump.c)
    target_link_libraries(esc_parse_dump PRIVATE rcbench_esc)
    target_compile_options(esc_parse_dump PRIVATE ${STRICT})
    add_test(NAME esc_parity
             COMMAND ${Python3_EXECUTABLE}
                     "${CMAKE_CURRENT_SOURCE_DIR}/fuzz_parity.py"
                     $<TARGET_FILE:esc_parse_dump>)
    set_tests_properties(esc_parity PROPERTIES TIMEOUT 300)
endif()

# The printer engine calls memcpy(), memset(), memcmp() and strlen() of the
# C library and nothing else outside its own objects: a printer file from
# the card cannot reach output, arming, radio or file code through it
# (protocols/prnengine/README.md, "Limits").
add_test(NAME prnengine_symbols
         COMMAND ${Python3_EXECUTABLE}
                 "${CMAKE_CURRENT_SOURCE_DIR}/check_prn_symbols.py"
                 $<TARGET_FILE:rcbench_prnengine> --nm ${CMAKE_NM})

# The printer readers in Python the parity tests import: printer_files.py
# imports printer_bundle.py.
set(PRN_PY_TOOLS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../tools/printer_files.py;${CMAKE_CURRENT_SOURCE_DIR}/../../tools/printer_spec.py;${CMAKE_CURRENT_SOURCE_DIR}/../../tools/printer_steps.py;${CMAKE_CURRENT_SOURCE_DIR}/../../tools/printer_bundle.py")
# The printer file reader in C against tools/printer_files.py:
# prn_parity.py changes the printer files of record, reads each result with
# both and fails on a file the two read differently: one takes it and the
# other refuses it, two refusals with another code or line, or two specs
# that dump differently.  Not in the coverage build, as esc_parity.
if(NOT ENABLE_COVERAGE)
    add_executable(prn_parse_dump prn_parse_dump.c)
    target_link_libraries(prn_parse_dump PRIVATE rcbench_prnengine)
    target_compile_options(prn_parse_dump PRIVATE ${STRICT})
    add_test(NAME prn_parity
             COMMAND ${Python3_EXECUTABLE}
                     "${CMAKE_CURRENT_SOURCE_DIR}/prn_parity.py"
                     $<TARGET_FILE:prn_parse_dump>)
    # The Python readers it runs (tools/mutate.py copies them).
    set_tests_properties(prn_parity PROPERTIES TIMEOUT 300 REQUIRED_FILES
        "${PRN_PY_TOOLS}")
endif()

# The printer files bundle reader in C (prnb_read()) against
# tools/printer_bundle.py: prn_bundle_parity.py changes bundles of the files
# of record and fails on one the two read differently.  Not in the coverage
# build, as prn_parity.
if(NOT ENABLE_COVERAGE)
    add_executable(prn_bundle_dump prn_bundle_dump.c)
    target_link_libraries(prn_bundle_dump PRIVATE rcbench_prnfiles)
    target_compile_options(prn_bundle_dump PRIVATE ${STRICT})
    add_test(NAME prn_bundle_parity
             COMMAND ${Python3_EXECUTABLE}
                     "${CMAKE_CURRENT_SOURCE_DIR}/prn_bundle_parity.py"
                     $<TARGET_FILE:prn_bundle_dump>)
    set_tests_properties(prn_bundle_parity PROPERTIES TIMEOUT 300
        REQUIRED_FILES "${PRN_PY_TOOLS}")
endif()

# The logic analyser's sigrok files, read back through zlib (la_sr_rd.h), which
# stands in for the panel's ROM deflate; Python's zipfile opens test_la_sr's.
find_package(ZLIB REQUIRED)
foreach(suite la_sr la_fmt_sr la_fetch)
    target_link_libraries(test_${suite} PRIVATE ZLIB::ZLIB)
endforeach()
target_compile_definitions(test_la_sr PRIVATE
    "LA_SR_OUT_DIR=\"${CMAKE_CURRENT_BINARY_DIR}/la_sr\"")
set_tests_properties(la_sr PROPERTIES FIXTURES_SETUP la_sr_archives)
add_test(NAME la_sr_check
         COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/check_la_sr.py"
                 "${CMAKE_CURRENT_BINARY_DIR}/la_sr")
set_tests_properties(la_sr_check PROPERTIES FIXTURES_REQUIRED la_sr_archives)
# Port references: which IOmcu a port is on and its names (port_ref.h),
# and the servo node's ports in SERVO's PORT list (servo_node_target.h).
rcbench_suite(port_ref)
# The names of the bench's ports on the carrier and on a module
# (port_name.h).
rcbench_suite(port_name)
# The order of ports and outputs in lists and in the grid (port_order.h).
rcbench_suite(port_order)
# The carrier's wires against the names of its positions, and the notice that
# the count is from the left (carrier_rev.h, sensors_watch.h).
rcbench_suite(port_wires)
rcbench_suite(servo_node_target)
# LIVE, SWEEP and RUDDER on a servo node port: the session on the node's
# controller (servo_node_link.h) and the port's checks, readings and READY
# rows (servo_node_drive.h).
rcbench_suite(servo_node_link)
rcbench_suite(servo_node_run)
rcbench_suite(servo_node_drive)
# TEST, LIMIT RUN and RUDDER AUTO on a servo node port: the windows, the gap
# rule, the stall rule and every end (servo_node_run.h).
rcbench_suite(servo_node_steps)
rcbench_suite(servo_node_limrun)
# A node port set up for one run and given back.
rcbench_suite(servo_node_prep)
target_sources(test_servo_node_prep PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c")
target_include_directories(test_servo_node_prep PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(servo_node_prep_back)
target_sources(test_servo_node_prep_back PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c")
target_include_directories(test_servo_node_prep_back PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(servo_node_prep_cut)
target_sources(test_servo_node_prep_cut PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c")
target_include_directories(test_servo_node_prep_cut PRIVATE
    ${RCBENCH_NODE_MAIN})
rcbench_suite(servo_node_runs)
target_include_directories(test_servo_node_runs PRIVATE
    ${RCBENCH_UI_PRIVATE})
# The READY rows' tags of a node port's and the receiver's lines.
rcbench_suite(servo_node_tags)
target_include_directories(test_servo_node_tags PRIVATE
    ${RCBENCH_UI_PRIVATE})
# The run's pulse on the node's programming port.
rcbench_suite(rio_pulse)
target_sources(test_rio_pulse PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c")
target_include_directories(test_rio_pulse PRIVATE
    ${RCBENCH_NODE_MAIN})
# SERVO NODE's TEST engine through the panel's controller, by the time a
# write takes.
rcbench_suite(srvn_test_link)
target_sources(test_srvn_test_link PRIVATE node_ble_far.c)
target_include_directories(test_srvn_test_link PRIVATE
    ${RCBENCH_UI_PRIVATE})
# The commands of a run on a node slot absent while the node stays ARMED.
rcbench_suite(servo_node_gap)
target_sources(test_servo_node_gap PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_policy.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_win.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_bind.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo/node_srv_poll.c")
target_include_directories(test_servo_node_gap PRIVATE
    ${RCBENCH_NODE_MAIN})
# LIMIT RUN and RUDDER AUTO on a node set up through the writes OUTPUTS makes.
rcbench_suite(servo_node_start)
target_sources(test_servo_node_start PRIVATE
    node_ble_far.c
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c")
target_include_directories(test_servo_node_start PRIVATE
    ${RCBENCH_UI_PRIVATE}
    ${RCBENCH_NODE_MAIN})
target_include_directories(test_servo_node_drive PRIVATE
    ${RCBENCH_UI_PRIVATE})
# servo_run.h, the one interface over RUDDER AUTO, LIMIT RUN and TEST, from
# a caller without a SERVO screen.
rcbench_suite(servo_run_api)
rcbench_suite(servo_run_faults)
rcbench_suite(servo_run_pd_off)
rcbench_suite(servo_run_stop)
foreach(suite servo_run_api servo_run_faults servo_run_pd_off servo_run_stop)
    target_sources(test_${suite} PRIVATE servo_run_probe.c)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
rcbench_suite(servo_run_ask)
target_sources(test_servo_run_ask PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_ask PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_center)
target_sources(test_servo_run_center PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_center PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_fine)
target_sources(test_servo_run_fine PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_fine PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_load)
target_sources(test_servo_run_load PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_load PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_code)
target_sources(test_servo_run_code PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_code PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_family)
target_sources(test_servo_run_family PRIVATE servo_run_probe.c kst_far.c)
target_include_directories(test_servo_run_family PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_search)
target_sources(test_servo_run_search PRIVATE servo_run_probe.c kst_far.c)
target_include_directories(test_servo_run_search PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_carrier)
rcbench_suite(servo_run_carrier_end)
rcbench_suite(servo_run_carrier_stop)
rcbench_suite(servo_run_log)
foreach(suite servo_run_carrier servo_run_carrier_end servo_run_carrier_stop
        servo_run_log)
    target_sources(test_${suite} PRIVATE servo_run_probe.c)
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE})
endforeach()
rcbench_suite(servo_run_node)
rcbench_suite(servo_run_node_end)
rcbench_suite(servo_run_node_stop)
rcbench_suite(servo_run_node_prep)
rcbench_suite(servo_run_node_words)
rcbench_suite(servo_run_node_row)
rcbench_shares(servo_run_node_row 4)
rcbench_suite(plane_batch_node)
rcbench_suite(plane_batch_node_fault)
foreach(suite servo_run_node servo_run_node_end servo_run_node_stop
        servo_run_node_prep servo_run_node_words servo_run_node_row
        plane_batch_node plane_batch_node_fault)
    target_sources(test_${suite} PRIVATE
        servo_run_probe.c
        node_ble_far.c
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main/servo_ble/node_srv_tun.c")
    target_include_directories(test_${suite} PRIVATE
        ${RCBENCH_UI_PRIVATE}
        ${RCBENCH_NODE_MAIN})
endforeach()
# A STOP anywhere in a batch on a node that takes the panel's hold, the
# node's own modules behind the panel's controller (node_core_far.c).  Eight
# tests of one suite take every eighth moment each.  plane_batch_node_off: an
# OFF pressed on that node, four tests of a fourth each.  plane_batch_node_ask: the
# question on an end near the center on the same node.  plane_batch_node_fine:
# FINE CENTER there.  servo_node_free: LIMIT RUN and RUDDER AUTO of the SERVO
# screen itself there.
set(NODE_MAIN "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/node/main")
rcbench_suite(plane_batch_node_halt)
rcbench_suite(plane_batch_node_off)
rcbench_suite(plane_batch_node_ask)
rcbench_suite(plane_batch_node_fine)
rcbench_suite(servo_node_free)
foreach(suite plane_batch_node_halt plane_batch_node_off plane_batch_node_ask
        plane_batch_node_fine servo_node_free)
    target_sources(test_${suite} PRIVATE
        servo_run_probe.c
        node_ble_far.c
        node_core_far.c
        "${NODE_MAIN}/servo_ble/node_srv_tun.c"
        "${NODE_MAIN}/servo_ble/node_srv_frame.c"
        "${NODE_MAIN}/servo/node_srv_pump.c"
        "${NODE_MAIN}/servo/node_srv_evq.c"
        "${NODE_MAIN}/servo/node_srv_card_ev.c"
        "${NODE_MAIN}/servo_ble/node_srv_win.c"
        "${NODE_MAIN}/servo/node_srv_bind.c"
        "${NODE_MAIN}/servo_ble/node_srv_thr.c"
        "${NODE_MAIN}/servo/node_srv_poll.c"
        "${NODE_MAIN}/servo/node_srv_grant.c"
        "${NODE_MAIN}/servo/node_srv_ask.c"
        "${NODE_MAIN}/servo/node_srv_pw.c"
        "${NODE_MAIN}/servo/node_srv_policy.c")
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/node_stub"
        ${RCBENCH_UI_PRIVATE}
        ${RCBENCH_OUTPUTS_PUBLIC}
        ${RCBENCH_NODE_MAIN}
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/nodecore/include")
endforeach()
target_sources(test_plane_batch_node_ask PRIVATE servo_limit_state.c)
foreach(share halt_1 halt_2 halt_3 halt_4 halt_5 halt_6 halt_7
        off_1 off_2 off_3)
    string(REGEX MATCH "^([a-z]+)_([0-9])$" part ${share})
    add_test(NAME plane_batch_node_${share}
             COMMAND test_plane_batch_node_${CMAKE_MATCH_1} ${CMAKE_MATCH_2})
    set_tests_properties(plane_batch_node_${share} PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
endforeach()
rcbench_suite(servo_run_test)
target_sources(test_servo_run_test PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_test PRIVATE
    ${RCBENCH_UI_PRIVATE})
rcbench_suite(servo_run_node_test)
target_sources(test_servo_run_node_test PRIVATE servo_run_probe.c)
target_include_directories(test_servo_run_node_test PRIVATE
    ${RCBENCH_UI_PRIVATE})
# The panel's own tasks and the target an order was pressed for: the frame
# and `blec` task's halves of the servo node's commands (panel_snode.c) on
# the scripted node, the control task's drain (panel_arm.c), and its KST,
# HITEC, ESC wire and YGE commands (panel_kst.c, panel_hitec.c, panel_esc.c,
# panel_yge.c); and the settings the control task goes by
# (panel_control_settings.c), the throttle sent (panel_throttle.c), the Bluetooth LE clients' task
# (panel_blec.c), and a programmer's request to the card (panel_card_job.c).  FreeRTOS and ESP-IDF are node_stub/ and panel_stub/; the
# linker's --wrap takes the call each suite counts.
set(PANEL_MAIN "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/main")
foreach(suite panel_arm_order panel_blec panel_card_job
        panel_control_settings panel_prog_order panel_snode panel_throttle)
    rcbench_suite(${suite})
    target_sources(test_${suite} PRIVATE
        "${PANEL_MAIN}/panel_control_settings.c")
    target_include_directories(test_${suite} PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/panel_stub"
        "${CMAKE_CURRENT_SOURCE_DIR}/node_stub"
        ${RCBENCH_UI_PRIVATE}
        "${PANEL_MAIN}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/board/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/fw_ota/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/storage/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/wifi_access/include")
endforeach()
target_sources(test_panel_arm_order PRIVATE
    "${PANEL_MAIN}/panel_arm.c" "${PANEL_MAIN}/panel_throttle.c"
    panel_stub/panel_arm_stub.c)
target_link_options(test_panel_arm_order PRIVATE
    -Wl,--wrap=servo_link_apply,--wrap=servo_link_hold_sweep
    -Wl,--wrap=bind_link_write)
target_sources(test_panel_throttle PRIVATE "${PANEL_MAIN}/panel_throttle.c")
target_sources(test_panel_prog_order PRIVATE
    "${PANEL_MAIN}/panel_kst.c" "${PANEL_MAIN}/panel_hitec.c"
    "${PANEL_MAIN}/panel_esc.c" "${PANEL_MAIN}/panel_yge.c"
    panel_stub/panel_prog_stub.c)
target_link_options(test_panel_prog_order PRIVATE
    -Wl,--wrap=kst_link_start,--wrap=kst_link_abort
    -Wl,--wrap=kst_link_readout
    -Wl,--wrap=hitec_link_open,--wrap=hitec_link_close
    -Wl,--wrap=hitec_link_abort,--wrap=hitec_link_readout
    -Wl,--wrap=esc_link_open,--wrap=yge_link_open)
target_sources(test_panel_blec PRIVATE "${PANEL_MAIN}/panel_blec.c")
target_sources(test_panel_card_job PRIVATE "${PANEL_MAIN}/panel_card_job.c"
    "${PANEL_MAIN}/panel_esc_card.c")
target_link_options(test_panel_card_job PRIVATE
    -Wl,--wrap=stat,--wrap=open,--wrap=write,--wrap=fopen
    -Wl,--wrap=remove,--wrap=unlink,--wrap=rename)
target_sources(test_panel_snode PRIVATE "${PANEL_MAIN}/panel_snode.c")
target_link_options(test_panel_snode PRIVATE
    -Wl,--wrap=servo_screen_arm_refused,--wrap=servo_screen_sweep_refused
    -Wl,--wrap=servo_screen_node_frame,--wrap=ui_router_set_alert
    -Wl,--wrap=servo_node_runs_chan,--wrap=servo_screen_drive_refused)
# settings_lend(): a run's values in front of the person's.
rcbench_suite(settings_lend)
# The band's words for an ARM and an ON the control task refuses, through the
# panel's own panel_arm.c and panel_supply.c on the stubs of panel_stub/.
foreach(file arm supply)
    rcbench_suite(panel_${file}_say)
    target_sources(test_panel_${file}_say PRIVATE
        "${PANEL_MAIN}/panel_${file}.c"
        "${PANEL_MAIN}/panel_control_settings.c"
        panel_stub/panel_${file}_stub.c)
    target_include_directories(test_panel_${file}_say PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/panel_stub"
        "${CMAKE_CURRENT_SOURCE_DIR}/node_stub"
        ${RCBENCH_UI_PRIVATE}
        "${PANEL_MAIN}"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/board/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/fw_ota/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/storage/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/wifi_access/include")
endforeach()
target_sources(test_panel_arm_say PRIVATE "${PANEL_MAIN}/panel_throttle.c")
# The settings in NVS, on the keys of nvs_stub/.
rcbench_suite(settings_nvs)
target_sources(test_settings_nvs PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../../firmware/panel/components/settings_nvs/settings_nvs.c")
target_include_directories(test_settings_nvs PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/nvs_stub")
# The panel in the browser: the page's C files on the example bench, as
# web/panel-sim/build.sh compiles them for the page.
rcbench_suite(panel_sim)
set(PANEL_SIM "${CMAKE_CURRENT_SOURCE_DIR}/../../web/panel-sim")
target_sources(test_panel_sim PRIVATE fm_fake.c files_host_io.c
    "${PANEL_SIM}/sim_bench.c" "${PANEL_SIM}/sim_card.c"
    "${PANEL_SIM}/sim_example.c" "${PANEL_SIM}/sim_iomcu.c"
    "${PANEL_SIM}/sim_main.c" "${PANEL_SIM}/sim_plane.c"
    "${PANEL_SIM}/sim_real.c" "${PANEL_SIM}/sim_routes.c"
    "${PANEL_SIM}/sim_scroll.c" "${PANEL_SIM}/sim_scroll_files.c"
    "${PANEL_SIM}/sim_scroll_logs.c" "${PANEL_SIM}/sim_supply.c")
target_include_directories(test_panel_sim PRIVATE "${PANEL_SIM}"
    ${RCBENCH_UI_PRIVATE})
