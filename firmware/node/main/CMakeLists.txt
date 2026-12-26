# The node: start-up, Bluetooth LE, the battery, the console, the policy,
# the role this image is built for, and the board's display when it has
# one (main/node_board.h).
set(SRCS node_main.c node_ble.c node_console.c node_policy.c node_set.c
         node_store.c node_scan.c node_bat.c node_role.c node_roles.c)
# The requirements are the same for every role and board: ESP-IDF expands
# them before it reads the sdkconfig, so a CONFIG_ test cannot choose them.
# The image links only what its files call.
set(REQS rcnode vibe ina228 adxl345 devota gfx text bt nvs_flash esp_adc esp_timer console
         esp_driver_i2c esp_driver_gpio esp_driver_spi esp_lcd esp_driver_uart
         esp_driver_rmt link safety mstime ledstrip nodecore ncore bleota dial theme dialknob
         esp_app_format espressif__esp_lcd_st77916 angmath)
# The roles the image carries (main/node_board.h): the servo image the servo
# role alone; every other image the power role, and the C6-Zero's two
# images the balance role beside it, chosen at the start (node_role.c).
if(CONFIG_RCNODE_ROLE_SERVO)
    # The servo node's ES3C28P: the link to its Core2350B, the
    # policy, the poll and the safety pins (node_srv.h), and its screen:
    # the bindings, the model and layout, the drawing, the touch and the
    # display task (node_srv_view.h); the central's channel stream and its
    # writes (node_srv_win.h, node_srv_chan.h); the page tunnel
    # (node_srv_tun.h, node_srv_tunq.h); the central's THROTTLE and page
    # subscriptions (node_srv_thr.h, node_srv_sub.h, node_srv_subq.h); the
    # stall stop (node_srv_stall.h, node_srv_stallq.h); the bond with the
    # panel, its gate and the BOND screen (node_srv_bond.h, node_srv_bsec.h,
    # node_srv_bscr.h); MENU and its pages and the screen's own settings
    # (node_srv_menu.h, node_srv_uiset.h); the splash (node_srv_spl.h) and
    # the screen parts the nodes share (node_ui.h); RESTART's judgement and gate
    # (node_srv_rst.h); the panel's operations on their way to the pump
    # (node_srv_evq.h) and the order it takes them in (node_srv_pump.h).
    list(APPEND SRCS node_srv.c node_srv_ble.c node_srv_link.c node_srv_hb.c
                     node_srv_policy.c node_srv_poll.c node_srv_bind.c
                     node_srv_view.c node_srv_draw.c node_srv_touch.c node_srv_rail.c node_srv_pw.c
                     node_srv_disp.c node_srv_frame.c node_srv_stream.c node_srv_ask.c node_srv_grant.c node_srv_card_ev.c node_srv_win.c
                     node_srv_chan.c node_srv_tun.c node_srv_tunq.c
                     node_srv_thr.c node_srv_sub.c node_srv_subq.c
                     node_srv_stall.c node_srv_stallq.c node_srv_evq.c node_srv_pump.c
                     node_srv_bond.c node_srv_bsec.c node_srv_bscr.c
                     node_srv_menu.c node_srv_uiset.c node_srv_rst.c node_srv_spl.c
                     node_ui.c)
else()
    list(APPEND SRCS node_pwr.c node_pwr_sens.c)
    if(CONFIG_RCNODE_BOARD_C6_ZERO)
        # The battery is part of the balance role's ADC stream (node_bal.c);
        # an ADXL345 found at start takes the role over (node_b345.c).
        # The board's WS2812 shows the link (node_led.c).
        list(APPEND SRCS node_bal.c node_b345.c node_led.c)
    endif()
endif()
if(CONFIG_RCNODE_BOARD_WS185 OR CONFIG_RCNODE_BOARD_WS169)
    # The touch-face boards: the bring-up (the 1.85's with its boot face, the
    # 1.69's), the power (the key, dimming, AUTO OFF, cutoff), and the angle
    # role beside the power role.
    if(CONFIG_RCNODE_BOARD_WS185)
        list(APPEND SRCS node_ws185.c)
    else()
        list(APPEND SRCS node_ws169.c)
    endif()
    list(APPEND SRCS node_ws185_pwr.c node_ang.c node_ang_bus.c
        node_ang_policy.c node_ang_rcal.c)
    # The screens in the bench's menu style (node_bui.h) with the rows,
    # readings and angle settings they share (node_rface.c, node_aface.c),
    # their words (node_text.c), the values' model and the run's totals, the TMP1075s and the LED
    # strip, as the display node's.
    list(APPEND SRCS node_bui.c node_bui_set.c node_bui_page.c
                     node_bui_ang.c node_bui_keys.c node_rface.c
                     node_aface.c node_rdisp.c node_setup.c node_text.c
                     node_vmodel.c node_vals.c
                     node_graph.c node_temp.c node_light.c node_strip.c
                     node_strip_rmt.c)
endif()
if(CONFIG_RCNODE_BOARD_ES3C28P AND NOT CONFIG_RCNODE_ROLE_SERVO)
    # The display node: the screens' models (values and graph), their words
    # (node_text.c) and their drawing, the TMP1075s, the display, the touch, the LED strip.
    list(APPEND SRCS node_vmodel.c node_vals.c node_view.c node_graph.c node_gview.c
                     node_temp.c node_lcd.c node_disp.c node_setup.c
                     node_text.c node_setup_view.c node_ui.c node_light.c node_strip.c
                     node_strip_rmt.c)
endif()

# This folder and each one below it with a header.
include("${CMAKE_CURRENT_LIST_DIR}/../../../shared/header_dirs.cmake")
rcbench_header_dirs(MAIN_DIRS "${CMAKE_CURRENT_LIST_DIR}")
idf_component_register(SRCS ${SRCS}
                       INCLUDE_DIRS ${MAIN_DIRS}
                       PRIV_REQUIRES ${REQS})
# The servo outputs' GPIOs of boards 3 and 4 (rsn_pins.h, rsn9_pins.h):
# headers alone, nothing of shared/outputs is compiled here.
rcbench_header_dirs(OUTPUTS_DIRS
                    "${CMAKE_CURRENT_LIST_DIR}/../../../shared/outputs/include")
target_include_directories(${COMPONENT_LIB} PRIVATE ${OUTPUTS_DIRS})
# Stricter than ESP-IDF's default.  -Wconversion on every file but
# node_ble.c and node_srv_bsec.c: NimBLE's os_mbuf.h trips it in an inline
# function each file that includes it compiles.
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror -Wshadow)
set(CONV ${SRCS})
list(REMOVE_ITEM CONV node_ble.c node_srv_bsec.c)
set_source_files_properties(${CONV} PROPERTIES COMPILE_OPTIONS
                            "-Wconversion;-Wno-sign-conversion")
