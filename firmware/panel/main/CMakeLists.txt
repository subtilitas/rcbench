# panel_perf.c: the console's frame, stack and heap lines, with the option
# RCBENCH_PERF_LOG only (firmware/panel/CMakeLists.txt, panel_perf.h).
set(rcbench_perf_src "")
if(RCBENCH_PERF_LOG)
    set(rcbench_perf_src "panel_perf.c")
endif()

# panel_console.c: the IOmcu's bench console over the link, with the option
# RCBENCH_PANEL_CONSOLE only (firmware/panel/CMakeLists.txt, panel_console.h).
set(rcbench_console_src "")
if(RCBENCH_PANEL_CONSOLE)
    set(rcbench_console_src "panel_console.c")
endif()

# This folder and each one below it with a header.
include("${CMAKE_CURRENT_LIST_DIR}/../../../shared/header_dirs.cmake")
rcbench_header_dirs(MAIN_DIRS "${CMAKE_CURRENT_LIST_DIR}")

idf_component_register(
    SRCS "main.c" "panel_card.c" "panel_log.c" "panel_link.c" "panel_poll.c"
         "panel_services.c" "panel_kst.c" "panel_hitec.c" "panel_esc.c" "panel_esc_card.c" "panel_yge.c" "panel_rx.c" "panel_bustel.c" "panel_sbus.c" "panel_log_rename.c" "panel_ports.c" "panel_sense.c" "panel_limit.c" "panel_supply.c" "panel_arm.c" "panel_throttle.c" "panel_stop.c"
         "panel_render.c" "panel_art.c" "panel_update.c" "selftest.c"
         "knob_task.c" "panel_card_job.c" "hitec_record.c" "hitec_files.c" "panel_boot.c" "panel_settings.c" "panel_control_settings.c"
         "panel_band.c" "panel_control.c" "panel_frame.c" "panel_files.c" "panel_shot.c" "panel_trial.c" "panel_start.c"
         "panel_imu.c" "panel_dial.c" "panel_bal.c" "panel_ang.c" "panel_srv.c" "panel_srvlog.c" "panel_rio.c" "panel_rio_bind.c" "panel_node_note.c" "panel_servo_orig.c" "panel_rio_prog.c" "panel_pair.c" "panel_node_motor.c" "panel_snode.c" "panel_pnode.c" "panel_rnode.c" "panel_ble.c" "panel_ble_sec.c" "panel_blec.c" "panel_c6.c" "panel_devupd.c" "panel_devimg.c" "panel_prnfetch.c" "panel_updrun.c" "panel_sbk.c" "panel_fmt.c" "panel_plane.c" "panel_scan.c" "panel_servo.c" "panel_print.c" "panel_prnfiles.c" "panel_la.c" "panel_cu_images.c"
         ${rcbench_perf_src} ${rcbench_console_src}
    REQUIRES board display gt911 storage link can can_twai bench outputs safety servo ui label node_link gfx theme touch artwork esc
             settings settings_nvs art_flash esp_psram files logfile rxbus
             fwupdate webaccess la_sr fw_ota wifi_access c6_link clock bleuart
             la openyge pdmini prnengine rcnode devupd prnfiles scanner plane base bt espressif__esp_hosted
             esp_mm esp_driver_gpio esp_driver_i2c esp_driver_tsens esp_driver_uart esp_timer
    PRIV_INCLUDE_DIRS ${MAIN_DIRS}
    LDFRAGMENTS "psram_bss.lf"
)
# The Bluetooth key store's writes go through the flash gate
# (main/panel_ble_sec.c): every ble_store_config_init(), the panel's and the
# host's own at each sync, reaches __wrap_ble_store_config_init().
target_link_options(${COMPONENT_LIB} INTERFACE
                    "-Wl,--wrap=ble_store_config_init")
if(RCBENCH_PERF_LOG)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RCBENCH_PERF_LOG=1)
else()
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RCBENCH_PERF_LOG=0)
endif()

if(RCBENCH_PANEL_CONSOLE)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RCBENCH_PANEL_CONSOLE=1)
else()
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RCBENCH_PANEL_CONSOLE=0)
endif()

# The trial start's rollback test build; see RCBENCH_TRIAL_CRASH in
# firmware/panel/CMakeLists.txt.
if(RCBENCH_TRIAL_CRASH)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RCBENCH_TRIAL_CRASH=1)
endif()

# The IOmcu image of the same release, carried so the panel can move
# the IOmcu to it over CAN (Controller Area Network):
#   idf.py -D RCBENCH_IOMCU_BIN=<path>/rcbench-iomcu.bin build
# A relative path is taken from firmware/panel.  A build without it carries
# none and offers no IOmcu update.
if(RCBENCH_IOMCU_BIN)
    get_filename_component(rcbench_iomcu_bin "${RCBENCH_IOMCU_BIN}" ABSOLUTE
                           BASE_DIR "${CMAKE_SOURCE_DIR}")
    if(NOT EXISTS "${rcbench_iomcu_bin}")
        message(FATAL_ERROR "RCBENCH_IOMCU_BIN: ${rcbench_iomcu_bin} not found")
    endif()
    target_add_binary_data(${COMPONENT_LIB} "${rcbench_iomcu_bin}" BINARY
                           RENAME_TO rcbench_iomcu_bin)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE RCBENCH_IOMCU_IMAGE=1)
endif()
# And the rbmod carrier's IOmcu image, offered to an IOmcu that reports the
# carrier on its identity page (main/panel_update.c):
#   idf.py -D RCBENCH_IOMCU_RBMOD_BIN=<path>/rcbench-iomcu-rbmod.bin build
if(RCBENCH_IOMCU_RBMOD_BIN)
    get_filename_component(rcbench_iomcu_rbmod_bin "${RCBENCH_IOMCU_RBMOD_BIN}"
                           ABSOLUTE BASE_DIR "${CMAKE_SOURCE_DIR}")
    if(NOT EXISTS "${rcbench_iomcu_rbmod_bin}")
        message(FATAL_ERROR
                "RCBENCH_IOMCU_RBMOD_BIN: ${rcbench_iomcu_rbmod_bin} not found")
    endif()
    target_add_binary_data(${COMPONENT_LIB} "${rcbench_iomcu_rbmod_bin}" BINARY
                           RENAME_TO rcbench_iomcu_rbmod_bin)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
                               RCBENCH_IOMCU_RBMOD_IMAGE=1)
endif()
# And the logic analyser images of both boards (rcbench-iomcu-la,
# rcbench-iomcu-rbmod-la), which SETUP > IOMCU installs in place of the
# normal image and takes back out (main/panel_update.c):
#   idf.py -D RCBENCH_IOMCU_LA_BIN=<path>/rcbench-iomcu-la.bin
#          -D RCBENCH_IOMCU_RBMOD_LA_BIN=<path>/rcbench-iomcu-rbmod-la.bin build
foreach(la_img IOMCU_LA IOMCU_RBMOD_LA)
    if(RCBENCH_${la_img}_BIN)
        string(TOLOWER "rcbench_${la_img}_bin" la_sym)
        get_filename_component(la_path "${RCBENCH_${la_img}_BIN}" ABSOLUTE
                               BASE_DIR "${CMAKE_SOURCE_DIR}")
        if(NOT EXISTS "${la_path}")
            message(FATAL_ERROR "RCBENCH_${la_img}_BIN: ${la_path} not found")
        endif()
        target_add_binary_data(${COMPONENT_LIB} "${la_path}" BINARY
                               RENAME_TO ${la_sym})
        target_compile_definitions(${COMPONENT_LIB} PRIVATE
                                   RCBENCH_${la_img}_IMAGE=1)
    endif()
endforeach()
# The C6 radio's and the wireless devices' images are not carried: an
# update on SETUP > UPDATES fetches its device's image of the release the
# panel runs from GitHub, or reads it from the SD card's BENCH/UPDATES
# (main/panel_devimg.c, shared/devupd/include/devimg.h).
