# The look every display of the project shares: the dark and the light
# palette, their brightness and contrast (ui_theme.c), and the panel's
# geometry and common sizes (ui_layout.h).  The panel's screens (shared/ui),
# the small screens (shared/dial) and the nodes' faces read it.  The fonts are
# shared/gfx's.  Pure C on the rasteriser's pixel format.
set(SRCS ui_theme.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include REQUIRES gfx)
else()
    add_library(rcbench_theme STATIC ${SRCS})
    target_include_directories(rcbench_theme PUBLIC include)
    target_link_libraries(rcbench_theme PUBLIC rcbench_gfx)
endif()
