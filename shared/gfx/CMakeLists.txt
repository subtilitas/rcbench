# The rasteriser, its sprites with alpha, its antialiased ring tables, the
# rounded rectangle's path and stroke (gfx_rrect.c) and
# its eight fonts.  Pure C over a block of RGB565 pixels with no vendor SDK
# (software development kit), so the identical code renders to the panel,
# to a PNG (Portable Network Graphics) image on a laptop, and into the test
# suite.
set(SRCS
    gfx.c
    gfx_damage.c
    gfx_text.c
    gfx_turn.c
    gfx_seg.c
    gfx_trapezoid.c
    gfx_sprite.c
    gfx_ring.c
    gfx_rrect.c
    gfx_font8x16.c
    gfx_font16x28.c
    gfx_font_num24x30.c
    gfx_font10x20.c
    gfx_font12x24.c
    gfx_font6x12.c
    gfx_font20x36.c
    gfx_font_num32x44.c
)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include)
else()
    add_library(rcbench_gfx STATIC ${SRCS})
    target_include_directories(rcbench_gfx PUBLIC include)
    target_link_libraries(rcbench_gfx PUBLIC m)
endif()
