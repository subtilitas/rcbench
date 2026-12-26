/**
 * @file node_srv_spl.c
 * @brief The servo node's boot splash (node_srv_spl.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_spl.h"

#include <stdio.h>
#include <string.h>

/** @brief The tops of nsp_draw_refused()'s lines, px. @{ */
#define BAD_FW_Y    100  /**< the image is not complete */
#define BAD_OFF_Y   132  /**< the outputs */
#define BAD_FLASH_Y 164  /**< the way out */
/** @} */

void nsp_start(nss_model_t *m, uint32_t now)
{
    m->ui.page = NSS_PG_SPLASH;
    m->ui.t_splash = now;
    m->ui.splash_w = (int16_t)nui_splash_bar_w(NUI_SPLASH_MS);
}

bool nsp_step(nss_model_t *m, uint32_t now)
{
    if (m->ui.page != NSS_PG_SPLASH) {
        return false;
    }
    const uint32_t gone = now - m->ui.t_splash;
    /* POWER read and live: not rail_asked, which is also true while POWER
     * is unread. */
    const bool on = m->power_live;
    if (gone >= NUI_SPLASH_MS || on) {
        m->ui.page = NSS_PG_MAIN;
        m->ui.splash_w = 0;
        return true;
    }
    const int16_t w = (int16_t)nui_splash_bar_w(NUI_SPLASH_MS - gone);
    if (w == m->ui.splash_w) {
        return false;
    }
    m->ui.splash_w = w;
    return true;
}

gfx_rect_t nsp_btn_rect(void)
{
    return nui_splash_rect();
}

/**
 * @brief The firmware line: `FIRMWARE <version>`.
 * @param m The model.  @param buf Receives it.  @param n Its size.
 */
static void fw_line(const nss_model_t *m, char *buf, size_t n)
{
    (void)snprintf(buf, n, "%s %s", nss_text(NSS_T_I_FW, m->lang), m->ui.fw);
}

uint32_t nsp_sum(const nss_model_t *m)
{
    uint32_t h = 2166136261u;
    const char *const s[2] = { m->ui.name, m->ui.fw };
    for (int i = 0; i < 2; ++i) {
        for (const char *p = s[i]; ; ++p) {
            h = (h ^ (uint8_t)*p) * 16777619u;
            if (*p == '\0') {
                break;
            }
        }
    }
    return (h ^ m->lang) * 16777619u;
}

void nsp_draw_bar(gfx_canvas_t *c, const nss_model_t *m)
{
    nui_splash_bar(c, m->ui.splash_w);
}

void nsp_draw(gfx_canvas_t *c, const nss_model_t *m)
{
    char fw[48];
    fw_line(m, fw, sizeof fw);
    nui_splash_draw(c, nss_text(NSS_T_ROLE, m->lang), m->ui.name, fw, NUI_CREDIT,
                    nss_text(NSS_T_MENU, m->lang));
    nsp_draw_bar(c, m);
}

void nsp_draw_refused(gfx_canvas_t *c, uint8_t lang)
{
    gfx_fill_rect(c, 0, 0, NSS_W, NSS_H, NUI_C_BG);
    nui_center(c, gfx_rect_make(0, 14, NSS_W, 36), "rcbench", &gfx_font_20x36, NUI_C_ACCENT);
    nui_center(c, gfx_rect_make(0, 62, NSS_W, 20), nss_text(NSS_T_ROLE, lang),
               &gfx_font_10x20, NUI_C_TEXT);
    nui_center(c, gfx_rect_make(0, BAD_FW_Y, NSS_W, 20), nss_text(NSS_T_BAD_FW, lang),
               &gfx_font_10x20, NUI_C_WARN);
    nui_center(c, gfx_rect_make(0, BAD_OFF_Y, NSS_W, 20), nss_text(NSS_T_BAD_OFF, lang),
               &gfx_font_10x20, NUI_C_TEXT);
    nui_center(c, gfx_rect_make(0, BAD_FLASH_Y, NSS_W, 20), nss_text(NSS_T_BAD_FLASH, lang),
               &gfx_font_10x20, NUI_C_TEXT);
}
