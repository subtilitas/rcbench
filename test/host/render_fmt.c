/**
 * @file
 * @brief FORMAT CARD's views for tools/render_ui.py (render_fmt.h).
 *
 * The card is fmt_host_io.h's: 64GB, exFAT, labelled UNITEST, with 12 servos,
 * 4 planes, 231 logs, 9 backups and 6 printer files on it, 1.4GB in all.
 *
 * setup-format: the counts, the hold open.  setup-format-held: a download in
 * the browser keeps it shut.  setup-format-unknown: a card the panel cannot
 * read.  setup-format-running: the bar at 62%.  setup-format-done: the new
 * card.  setup-format-failed: a write failed.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_fmt.h"

#include <stdio.h>
#include <string.h>

#include "fmt_host_io.h"
#include "fmt_int.h"
#include "ui_screen.h"

/** @brief The card task. */
static fmth_t s_h;

bool render_fmt_view(const char *view)
{
    return strncmp(view, "setup-format", 12) == 0;
}

/** @brief Frames of 16ms. @param n how many */
static void frames(int n)
{
    for (int i = 0; i < n; ++i) {
        ui_router_tick(0.016f);
    }
}

/** @brief @p n files of a folder. @param c the card @param form a path with a
 *         number in it @param n how many @param size their bytes */
static void files(fk_card_t *c, const char *form, int n, size_t size)
{
    char path[64];
    for (int i = 1; i <= n; ++i) {
        (void)snprintf(path, sizeof(path), "%.*s%03d%s",
                       (int)strcspn(form, "#"), form, i,
                       form + strcspn(form, "#") + 1u);
        fk_file(c, path, NULL, size);
    }
}

/** @brief The card's folders and files. @param c the card */
static void fill(fk_card_t *c)
{
    char path[64];
    for (int i = 1; i <= 12; ++i) {
        (void)snprintf(path, sizeof(path), "Servos/KST_X10-%05d", i);
        fk_dir(c, path);
    }
    fk_dir(c, "Planes/ASW28");
    fk_dir(c, "Planes/DISCUS");
    fk_dir(c, "Planes/FOX");
    fk_dir(c, "Planes/PILATUS");
    files(c, "BENCH/LOGS/MOTOR#.CSV", 190, 64u);
    files(c, "USER/LOGS/ATEST#.CSV", 41, 64u);
    files(c, "USER/LOGS/ATEST#.TXT", 41, 64u);
    files(c, "BENCH/KST/CONF/KST#.TXT", 6, 64u);
    files(c, "BENCH/ESCW/CONF/ESC#.TXT", 3, 64u);
    files(c, "BENCH/PRINTER/CONF/P#.TXT", 6, 64u);
}

/** @brief The hold pressed and held 2s. */
static void hold(void)
{
    const gfx_rect_t r = fmt_screen_part(FMT_PART_HOLD);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(UI_BAND_H + r.y
                                                  + r.h / 2) } };
    ui_router_event(&e);
    frames(130);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    frames(60);
}

void render_fmt_pose(const char *view)
{
    if (!render_fmt_view(view)) {
        return;
    }
    const fmt_io_t io = fmth_init(&s_h, "UNITEST", NULL);
    fill(s_h.card);
    fmt_screen_set_io(&io);
    if (strcmp(view, "setup-format-unknown") == 0) {
        s_h.slot.state = CARD_STATE_NO_FAT;
        s_h.slot.fs_type = 0u;
        (void)snprintf(s_h.slot.name, sizeof(s_h.slot.name), "%s", "");
    }
    ui_router_goto(SCREEN_SETUP);
    ui_router_goto(SCREEN_SET_FMT);
    frames(3);
    /* The fake holds each file whole: the sum of a real card is set. */
    fmt_v.count.bytes = 1503238553u;
    if (strcmp(view, "setup-format-held") == 0) {
        s_h.now.busy.held = true;
        frames(2);
    } else if (strcmp(view, "setup-format-running") == 0) {
        s_h.defer = true;
        s_h.total = 159u;
        s_h.done = 99u;
        hold();
    } else if (strcmp(view, "setup-format-done") == 0) {
        hold();
    } else if (strcmp(view, "setup-format-failed") == 0) {
        s_h.answer = CARD_FMT_WRITE;
        hold();
    }
    fmt_screen_invalidate();
}
