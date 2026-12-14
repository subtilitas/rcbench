/**
 * @file
 * @brief Renders the round node's bench-style screens from fixed states
 *        (bui_scenes.h) to a PPM (portable pixmap) image: the pixels the
 *        Waveshare ESP32-S3-Touch-LCD-1.85's frame holds, built by the code
 *        the node runs (firmware/node/main/node_bui*.c) and drawn by
 *        nui_draw() (shared/dial).  Driven by tools/render_rnode.py, whose
 *        committed images CI compares with the current render.
 *
 *     render_bnode <out.ppm> <scene> <en|de> [round|port|land|bottom]
 *
 * bottom: the portrait frame with ORIENTATION USB-C BOTTOM.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "bui_scenes.h"

/** @brief The frame: 360 x 360 at most. */
static gfx_color_t s_fb[360 * 360];

/**
 * @brief Write the frame as a binary PPM.
 * @param path the file
 * @param w    the width
 * @param h    the height
 * @return 0, or 1 when it cannot be written
 */
static int write_ppm(const char *path, int w, int h)
{
    FILE *f = fopen(path, "wb");
    if (f == NULL) {
        perror(path);
        return 1;
    }
    fprintf(f, "P6\n%d %d\n255\n", w, h);
    for (int i = 0; i < w * h; ++i) {
        uint8_t rgb[3];
        gfx_unpack(s_fb[i], &rgb[0], &rgb[1], &rgb[2]);
        fwrite(rgb, 1, 3, f);
    }
    return fclose(f) == 0 ? 0 : 1;
}

/**
 * @brief Render a scene.
 * @param argc 4 or 5
 * @param argv the program, the PPM, the scene, the language, the frame
 * @return 0, or 1 on a bad argument or a write that failed
 */
int main(int argc, char **argv)
{
    if ((argc != 4 && argc != 5)
        || (strcmp(argv[3], "en") != 0 && strcmp(argv[3], "de") != 0)) {
        fprintf(stderr, "usage: render_bnode <out.ppm> <scene> <en|de>"
                        " [round|port|land|bottom]\n");
        return 1;
    }
    if (argc == 5) {
        const bool bottom = strcmp(argv[4], "bottom") == 0;
        g_bs_geo = strcmp(argv[4], "port") == 0 || bottom ? NUI_GEO_PORT
                   : strcmp(argv[4], "land") == 0         ? NUI_GEO_LAND
                                                          : NUI_GEO_ROUND;
        g_bs_turn = bottom ? NST_TURN_BOTTOM : NST_TURN_NONE;
    }
    static bs_t b;
    static nui_page_t p;
    const uint8_t lang = strcmp(argv[3], "de") == 0 ? RCNODE_LANG_DE
                                                    : RCNODE_LANG_EN;
    if (bs_scene(argv[2], lang, &b) != 0) {
        fprintf(stderr, "unknown scene %s\n", argv[2]);
        return 1;
    }
    bs_page(&b, &p);
    const nui_frame_t *f = nui_frame(p.geo);
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, f->w, f->h, 0);
    nui_draw(&p, &c, 0u);
    return write_ppm(argv[1], f->w, f->h);
}
