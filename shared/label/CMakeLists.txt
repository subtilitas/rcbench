# The label printer without its screens: the bitmap (label_bitmap.c), the QR
# (Quick Response) code and the text on it (label_layout.c), the printer
# files' index (prn_index.c, prn_index_build.c), a file's Bluetooth LE side
# (prn_ble.c) and geometry (print_spec.c), the connection and the job
# (print_ctl.c), and the requests the screens leave for it (print_req.c).
# The rows that show and ask them are shared/ui/wireless/wireless_printer.c
# and shared/ui/servo/servo_label_rows.c.
set(SRCS label_bitmap.c label_layout.c print_ctl.c print_req.c print_spec.c
         prn_ble.c prn_index.c prn_index_build.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           REQUIRES bench bleuart gfx logfile prnengine supvan
                           PRIV_REQUIRES qrcodegen)
else()
    add_library(rcbench_label STATIC ${SRCS})
    target_include_directories(rcbench_label PUBLIC include)
    target_link_libraries(rcbench_label PUBLIC rcbench_bench rcbench_bleuart
                          rcbench_gfx rcbench_logfile rcbench_prnengine
                          rcbench_supvan PRIVATE rcbench_qrcodegen)
endif()
