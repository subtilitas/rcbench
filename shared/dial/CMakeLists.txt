# The M5Stack Dial's faces: what its round 240 x 240 display shows, drawn
# from the panel's model (protocols/dialknob) with the bench's rasteriser
# (shared/gfx), its palette (shared/ui/ui_theme.c) and its words
# (shared/text).  Pure C, so the host suite renders and checks every face
# and tools/render_dial.py writes the committed images; the Dial's
# firmware (firmware/dial) draws with the same code.  dial_button.c is the
# screen button's gestures, the switch-off and the forget, tested on the
# host as well.  dk518_boot.c and dk518_draw.c are the Guition
# JC3636K518C's boot face and reading faces, drawn at its own 360 x 360;
# dk518_render_scene() draws a scene a node builds with the scene-only
# builders of dial_scene.c.  dial_rtouch.c turns touch zones into the
# encoder's detents and the screen button's PRESS and HOLD.  dkr_draw.c
# draws the same scenes on the Waveshare ESP32-C6-Touch-LCD-1.47's 172 x 320
# portrait display, its rings along the rounded outline, and dkr_land.c
# the same scenes on its 320 x 172 landscape frame.
set(SRCS dial_scene.c dial_draw.c dial_text.c dial_rings.c dial_button.c
         dk518_boot.c dk518_draw.c dial_rtouch.c dkr_draw.c dkr_land.c
         nui_frame.c nui_draw.c nui_build.c)

if(ESP_PLATFORM)
    # The Dial builds the theme alone of shared/ui: ui_theme.c needs gfx.h
    # and ui_layout.h only.
    idf_component_register(
        SRCS ${SRCS} "../ui/ui_theme.c"
        INCLUDE_DIRS include "../ui/include"
        REQUIRES gfx dialknob text)
else()
    add_library(rcbench_dial STATIC ${SRCS})
    target_include_directories(rcbench_dial PUBLIC include)
    # The host suite links rcbench_ui, which holds ui_theme.c.
    target_link_libraries(rcbench_dial PUBLIC rcbench_gfx rcbench_dialknob
                          rcbench_text rcbench_ui m)
endif()
