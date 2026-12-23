/**
 * @file render_iomcu.c
 * @brief IOMCU's views for tools/render_ui.py (render_iomcu.h).
 *
 * iomcu: the normal image on the rbmod carrier, both images carried, the
 * install's hold ready.  iomcu-la: the logic analyser image, an edge
 * capture of 19,660 events held, its trigger at event 1,811, the buffer
 * full, saved as LA007.  The views the fit check draws and no page shows:
 * iomcu-la-wait, a raw capture waiting for its trigger while a save
 * fetches block 800 of 1,586; iomcu-la-run, recording with the trigger at
 * a sample while the fetch waits for the link; iomcu-la-idle, no capture
 * and no pin while the files are written; iomcu-la-failed, a save that
 * found no card.  iomcu-carrier: the generic image with NO stored to the
 * question about the rbmod carrier, ASK AGAIN ready; iomcu-carrier-wait,
 * not answered and the bench not idle, ASK AGAIN grey; iomcu-carrier-offered,
 * the carrier's image on offer.  board-ask, the question itself, takes the
 * band's status here and is driven until its buttons take a press.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_iomcu.h"

#include <string.h>

#include "board_ask.h"
#include "fw_carrier.h"
#include "iomcu_screen.h"
#include "link_pages.h"
#include "ui_band.h"

bool render_iomcu_view(const char *view)
{
    return strcmp(view, "iomcu") == 0 || strcmp(view, "board-ask") == 0
           || strncmp(view, "iomcu-", 6) == 0;
}

void render_iomcu_status(const char *view, ui_bench_status_t *st)
{
    if (!render_iomcu_view(view)) {
        return;
    }
    st->link_up = true;
    st->simulated = false;
    st->armed = false;
    st->armed_roles = 0u;
    if (strncmp(view, "iomcu-la", 8) == 0) {
        st->capabilities = (uint16_t)LINK_CAP_LA_IMAGE;
        st->mode = ui_band_mode_la();
    } else {
        st->mode = ui_band_mode(true);
    }
}

void render_iomcu_pose(const char *view)
{
    if (!render_iomcu_view(view)) {
        return;
    }
    if (strcmp(view, "board-ask") == 0) {
        /* Past the time its buttons are grey after the opening. */
        board_ask_feed_t f = { .link_up = true, .carried = true,
                               .idle = true,
                               .board = FW_CARRIER_GENERIC_BOARD,
                               .check = CU_CHECK_SAME };
        board_ask_drive(&f);
        f.now_ms = BOARD_ASK_GUARD_MS;
        board_ask_drive(&f);
        return;
    }
    /* The rbmod carrier's LA pins: J1, J2, J3, J4 and J9. */
    static const uint8_t k_pins[] = { 0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u,
                                      13u, 14u, 15u, 18u, 19u, 22u };
    iomcu_view_t v;
    memset(&v, 0, sizeof(v));
    v.link_up = true;
    v.la_carried = true;
    v.normal_carried = true;
    v.trig = LINK_LA_NO_TRIG;
    if (strncmp(view, "iomcu-la", 8) == 0) {
        v.la_image = true;
        memcpy(v.pins, k_pins, sizeof(k_pins));
        v.pin_count = (uint8_t)sizeof(k_pins);
        v.state = LINK_LA_DONE;
        v.format = LINK_LA_FMT_EDGE;
        v.end = LINK_LA_END_FULL;
        v.count = 19660u;
        v.trig = 1811u;
        v.save = IOMCU_SAVE_DONE;
        v.number = 7u;
    }
    if (strcmp(view, "iomcu-carrier") == 0) {
        v.carrier = (uint8_t)BOARD_ASK_ROW_NO;
        v.carrier_ready = true;
    } else if (strcmp(view, "iomcu-carrier-wait") == 0) {
        v.carrier = (uint8_t)BOARD_ASK_ROW_OPEN;
    } else if (strcmp(view, "iomcu-carrier-offered") == 0) {
        v.carrier = (uint8_t)BOARD_ASK_ROW_OFFERED;
    }
    if (strcmp(view, "iomcu-la-wait") == 0) {
        v.state = LINK_LA_WAIT;
        v.format = LINK_LA_FMT_RAW4;
        v.end = LINK_LA_END_NONE;
        v.count = 0u;
        v.trig = LINK_LA_NO_TRIG;
        v.save = IOMCU_SAVE_FETCH;
        v.blocks = 800u;
        v.blocks_total = 1586u;
    } else if (strcmp(view, "iomcu-la-run") == 0) {
        v.state = LINK_LA_RUN;
        v.format = LINK_LA_FMT_RAW8;
        v.end = LINK_LA_END_TIMEOUT;
        v.count = 196608u;
        v.trig = 23u;
        v.save = IOMCU_SAVE_WAIT;
    } else if (strcmp(view, "iomcu-la-idle") == 0) {
        v.state = LINK_LA_IDLE;
        v.end = LINK_LA_END_PIN;
        v.pin_count = 0u;
        v.save = IOMCU_SAVE_WRITE;
    } else if (strcmp(view, "iomcu-la-failed") == 0) {
        v.save = IOMCU_SAVE_FAILED;
        v.why = IOMCU_WHY_NO_CARD;
    }
    iomcu_screen_set_view(&v);
}
