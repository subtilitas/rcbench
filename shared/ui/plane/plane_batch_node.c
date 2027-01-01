/**
 * @file
 * @brief A batch on the plane's servo node: which node it is, what the node
 *        asks for on its own screen, and READY's rows of it.  See
 *        plane_batch_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_int.h"

#include <stdio.h>
#include <string.h>

#include "settings.h"
#include "srv_bond.h"
#include "srvn_screen.h"

bool pb_on_node(void)
{
    return plane_ctl_plane()->target == (uint8_t)PLANE_ON_NODE;
}

const char *pb_node_why(void)
{
    if (!pb_on_node()) {
        return NULL;
    }
    if (!pl_node_bound()) {
        return TR(PB_NODE_OFF);
    }
    if (pl_other_node()) {
        static char line[128];
        const plane_t *p = plane_ctl_plane();
        (void)snprintf(line, sizeof(line), TR(PB_NODE_OTHER),
                       (p->node_name[0] != '\0') ? p->node_name
                                                 : p->node_addr,
                       settings_text(SET_TEXT_SNODE_NAME));
        return line;
    }
    const srv_view_t *v = srvn_screen_view();
    return (v->fresh && v->win_st == (uint8_t)SRV_WINS_NONE)
               ? TR(PB_NODE_OLD) : NULL;
}

bool pb_node_offers(void)
{
    return pb_on_node() && pl_node_bound() && pl_other_node();
}

void pb_node_use(void)
{
    if (!pb_node_offers()) {
        return;
    }
    /* The batch's file knows which servo was plugged in where: its answer
     * would take the place of the question below. */
    const bool reading = pb.file == (uint8_t)PB_FILE_READING;
    if (reading || pb_node_saving()) {
        ui_action_refused(reading ? TR(PL_READING) : TR(PB_WRITING));
        return;
    }
    const plane_err_t e = plane_set_node(plane_ctl_edit(),
                                         settings_text(SET_TEXT_SNODE_ADDR),
                                         settings_text(SET_TEXT_SNODE_NAME));
    if (e != PLANE_OK) {
        ui_action_refused(pl_rule_text(e));
        return;
    }
    /* Nobody has said that these servos are plugged in there. */
    plane_ctl_batch()->check = (uint16_t)((1u << pl_ports()) - 1u);
    pb_owe_save();
}

bool pb_node_saving(void)
{
    return pb.starting || pb.owed || pb.saving != (uint8_t)PB_SAVE_NONE
           || plane_ctl_saving();
}

bool pb_node_owes(void)
{
    return pb_on_node() && servo_run_node_owed() != NULL;
}

bool pb_node_accept(void)
{
    const srv_view_t *v = srvn_screen_view();
    bool center = false;
    return pb_on_node() && pb.on && !pb_driven() && pb_wants(&center)
           && pb_node_why() == NULL && v->fresh
           && v->bond == (uint8_t)SRVB_BONDED
           && (v->f.flags & RCNODE_SF_RUN_FREE) == 0u  /* it asks nobody */
           && ((v->f.flags & RCNODE_SF_ACCEPTED) == 0u
               || v->f.panel == RCNODE_SRV_STOPPED
               || v->f.panel == RCNODE_SRV_LOST);
}

bool pb_node_rows(bool center)
{
    if (!pb_on_node()) {
        return true;
    }
    const srv_view_t *v = srvn_screen_view();
    const char *why = pb_node_why();
    if (why == NULL && !v->fresh) {
        why = v->link == (uint8_t)SRV_LINK_TAKEN ? TR(PB_NODE_TAKEN)
                                                 : TR(PB_NODE_AWAY);
    } else if (why == NULL && v->bond != (uint8_t)SRVB_BONDED) {
        why = TR(PB_NODE_BOND);
    }
    /* A port on its way back, or one that waits: the hold stays grey, by the
     * same line however often the panel tries. */
    const char *back = servo_run_node_owed();
    back = back != NULL ? back : servo_run_node_returns();
    if (why == NULL && back != NULL) {
        pb_check_t *r = pb_check(TR(PL_NODE), back, true);
        (void)snprintf(r->value, sizeof(r->value), "%s", TR(PB_T_REFUSED_N));
        return false;
    }
    if (why != NULL) {
        pb_check_t *r = pb_check(TR(PL_NODE), why, true);
        (void)snprintf(r->value, sizeof(r->value), "%s",
                       (pl_other_node() || v->fresh) ? TR(PB_T_REFUSED_N)
                                                     : TR(PB_T_AWAY));
        return false;
    }
    /* What the hold switches on, all of it, before the finger is down. */
    const bool card = servo_run_node_card();
    const char *say = card ? TR(PB_NODE_CARD) : NULL;
    pb_check_t *r = pb_check(TR(PB_L_GOES_ON), say, false);
    r->warn = say != NULL;
    r->keep = true;
    char port[12] = "";
    if (pb_center_one()) {
        (void)pl_port_text(plane_ctl_plane(), plane_batch_port(&pb.b), port,
                           sizeof(port));
    }
    if (!center && pb.run == (uint8_t)PLANE_RUN_TEST) {
        /* SUPPLY names the voltages of a TEST. */
        (void)snprintf(r->value, sizeof(r->value), TR(PB_T_GOES_ON_TEST), port);
        return true;
    }
    (void)snprintf(r->value, sizeof(r->value), TR(PB_T_GOES_ON),
                   PB_RUN_DV / 10u, PB_RUN_DV % 10u * 10u,
                   port[0] != '\0' ? ", " : "", port);
    return true;
}

/* ------------------------------------------------------ the node's card */

/**
 * @brief The node's screen as it asks, in outline: its title, what it does and
 *        its button.
 * @param c The canvas.
 * @param y Its top.
 * @return the y below it
 */
static int draw_picture(gfx_canvas_t *c, int y)
{
    const int x = PL_RX + 10, w = PL_RW - 20, h = 150;
    const gfx_rect_t a = gfx_rect_make(x + (w - 268) / 2, y, 268, h);
    gfx_fill_rect(c, a.x, a.y, a.w, a.h, UI_BG);
    gfx_draw_rect(c, a.x, a.y, a.w, a.h, UI_TEXT_FAINT);
    gfx_draw_rect(c, a.x + 4, a.y + 4, a.w - 8, a.h - 8, UI_WARN);
    gfx_text_in(c, gfx_rect_make(a.x, a.y + 16, a.w, 20), TR(PB_ACC_TITLE),
                UI_FONT_BAND, UI_WARN, 1, GFX_ALIGN_CENTER);
    gfx_text_in(c, gfx_rect_make(a.x, a.y + 42, a.w, 20), TR(PB_ACC_WHAT),
                UI_FONT_BAND, UI_TEXT, 1, GFX_ALIGN_CENTER);
    const gfx_rect_t b = gfx_rect_make(a.x + 14, a.y + 76, a.w - 28, 52);
    gfx_draw_rect(c, b.x, b.y, b.w, b.h, UI_WARN);
    gfx_draw_rect(c, b.x + 1, b.y + 1, b.w - 2, b.h - 2, UI_WARN);
    gfx_text_in(c, b, TR(PB_ACC_HOLD), UI_FONT_BAND, UI_WARN, 1,
                GFX_ALIGN_CENTER);
    return a.y + a.h;
}

void pb_draw_accept(gfx_canvas_t *c)
{
    const int x = PL_RX + 10, w = PL_RW - 20;
    ui_panel_header(c, gfx_rect_make(PL_RX, PL_Y, PL_RW, PL_CH), TR(PB_ACC_HEAD), UI_ACCENT);
    int y = pb_para(c, x, PL_Y + 38, w, 4, TR(PB_ACC_HOW), UI_TEXT) + 8;
    y = draw_picture(c, y) + 8;
    (void)pb_para(c, x, y, w, 3, TR(PB_ACC_WHY), UI_TEXT_DIM);
    char buf[32];
    pl_button(c, PLANE_C_ACCEPT, 0, pb_label(PLANE_C_ACCEPT, 0, buf,
                                             sizeof(buf)), true, false);
}
