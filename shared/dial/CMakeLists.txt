# The M5Stack Dial's faces: what its round 240 x 240 display shows, drawn
# from the panel's model (protocols/dialknob) with the bench's rasteriser
# (shared/gfx), its palette (shared/theme) and its words
# (shared/text).  Pure C, so the host suite renders and checks every face
# and tools/render_dial.py writes the committed images; the Dial's
# firmware (firmware/dial) draws with the same code.  dial_button.c is the
# screen button's gestures, the switch-off and the forget, tested on the
# host as well; dial_touch.c is what goes at the touch-down, the cue and the
# 0% stop, and the gestures that wait for an EVENT; dial_idle.c is the switch-off without
# a panel.  dk518_boot.c and dk518_draw.c are the Guition
# JC3636K518C's boot face and reading faces, drawn at its own 360 x 360;
# dk518_render_scene() draws a scene a node builds with the scene-only
# builders of dial_scene.c.  nui_frame.c, nui_draw.c and nui_build.c are
# the touch nodes' bench-style screens: the band, buttons, lists, popup
# lists, keys and cards on the Waveshare ESP32-S3-Touch-LCD-1.85's round
# 360 x 360 glass and the Waveshare ESP32-S3-Touch-LCD-1.69's 280 x 240
# frame with rounded corners, and the finger's gesture on them.
# dial_lay.c is what the two Dial renderers share, the text's layout first
# (dial_lay.h).  dial_batt.c is the battery's share and the K518's supply
# reading, dk518_input.c is the K518's still touch, dk518_enc.c its encoder
# decode, dk518_ring.c the edges' way from the interrupt to it.
set(SRCS dial_scene.c dial_draw.c dial_lay.c dial_text.c dial_rings.c
         dial_button.c dial_batt.c dial_touch.c dial_idle.c
         dk518_boot.c dk518_draw.c dk518_input.c dk518_enc.c
         dk518_ring.c nui_frame.c nui_draw.c nui_build.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include
                           REQUIRES gfx theme dialknob text)
else()
    add_library(rcbench_dial STATIC ${SRCS})
    target_include_directories(rcbench_dial PUBLIC include)
    target_link_libraries(rcbench_dial PUBLIC rcbench_gfx rcbench_dialknob
                          rcbench_text rcbench_theme m)
endif()
