/**
 * @file
 * @brief The browser simulator's example card, for FILES and LOGS: the
 *        folders and names of render_files.c's card, and one motor run in
 *        BENCH/LOGS written from the panel's own bench model as
 *        render_screen.c's make_log_csv() writes it.
 *
 * FILES reaches the card through the host card task (files_host_io.c over
 * fm_fake.c), LOGS through its hooks (log_viewer_io_t), SETUP > SD CARD's
 * settings backup through its folder in memory (sbk_card_rig.h) and its
 * FORMAT CARD through FILES' card (fmt_host_io.h).  The
 * other files hold the fake card's byte pattern.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_card.h"

#include <stdio.h>
#include <string.h>

#include "bench_state.h"
#include "card_tree.h"
#include "files_host_io.h"
#include "files_screen.h"
#include "fmt_host_io.h"
#include "log_csv.h"
#include "log_select.h"
#include "log_viewer_screen.h"
#include "sbk_card_rig.h"
#include "sbk_ctl.h"
#include "telemetry_sim.h"

/** @brief The run's name and folder. */
#define SIM_RUN_NAME "MOTOR001.CSV"
#define SIM_RUN_PATH CARD_AUTO_LOGS "/" SIM_RUN_NAME  /**< see SIM_RUN_NAME */
/** @brief Bytes the card still takes.  The page's memory is 64MB: a copy
 *         past it ends as on a full card, not the page. */
#define SIM_CARD_FREE (8u << 20)
/** @brief Every entry's time as stat() answers: 2026-12-17 20:03:00. */
#define SIM_CARD_MTIME 1797537780

/** @brief The card task and its card in memory. */
static fh_t s_fh;
/** @brief FORMAT CARD's card task; its card is s_fh's. */
static fmth_t s_fmt;
/** @brief The run, as the logger writes it. */
static char s_csv[32768];
/** @brief Its reader's state while LOGS has it open. */
static log_mem_ctx_t s_csv_ctx;
/** @brief The folder LOGS pointed its calls at last. */
static char s_dir[CARD_PLANE_DIR_MAX] = CARD_AUTO_LOGS;

/**
 * @brief A 16s run of the bench model (telemetry_sim.c) at 24%, 58%, 92%
 *        and 40% throttle, a row every 50ms, in the logger's columns.
 * @return its bytes
 */
static size_t make_run(void)
{
    telemetry_sim_t sim;
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    telemetry_sim_init(&sim, NULL);
    size_t n = (size_t)snprintf(s_csv, sizeof(s_csv),
                                "time (s);voltage (V);current (A);"
                                "power (W);rpm (rpm);throttle (%%)\n");
    for (int i = 0; i < 320 && n + 80u < sizeof(s_csv); ++i) {
        const float t = (float)i * 0.05f;
        float th = 40.0f;
        if (t < 1.0f) {
            th = 0.0f;
        } else if (t < 5.0f) {
            th = 24.0f;
        } else if (t < 9.0f) {
            th = 58.0f;
        } else if (t < 11.0f) {
            th = 92.0f;
        }
        telemetry_sim_step(&sim, th, 0.05f, &b);
        n += (size_t)snprintf(s_csv + n, sizeof(s_csv) - n,
                              "%.2f;%.2f;%.2f;%.0f;%.0f;%.0f\n",
                              (double)t, (double)b.voltage, (double)b.current,
                              (double)b.power, (double)b.rpm, (double)th);
    }
    return n;
}

/** @brief log_viewer_io_t.list: the run in BENCH/LOGS, nothing elsewhere. */
static int card_list(log_viewer_file_t *out, int max_entries,
                     log_viewer_page_t *page, void *ctx)
{
    (void)ctx;
    log_select_page_t sel;
    log_select_page_begin(&sel, out, max_entries, page);
    int n = 0;
    if (strcmp(s_dir, CARD_AUTO_LOGS) == 0
        && fk_get(&s_fh.card, SIM_RUN_PATH) != NULL) {
        log_viewer_file_t f;
        memset(&f, 0, sizeof(f));
        snprintf(f.name, sizeof(f.name), "%s", SIM_RUN_NAME);
        f.size = strlen(s_csv);
        f.mtime = SIM_CARD_MTIME;
        log_select_page_offer(&sel, &f);
        n = 1;
    }
    (void)log_select_page_end(&sel, page);
    return n;
}

/** @brief log_viewer_io_t.open: the run, read from memory. */
static bool card_open(const char *name, log_source_t *src, void *ctx)
{
    (void)ctx;
    if (strcmp(name, SIM_RUN_NAME) != 0) {
        return false;
    }
    log_source_memory(src, &s_csv_ctx, s_csv, strlen(s_csv));
    return true;
}

/** @brief log_viewer_io_t.volume: the card's label. */
static const char *card_volume(void *ctx)
{
    (void)ctx;
    return "RCBENCH";
}

/** @brief log_viewer_io_t.folder: where the next calls look. */
static void card_folder(const char *dir, void *ctx)
{
    (void)ctx;
    snprintf(s_dir, sizeof(s_dir), "%s", dir);
}

/** @brief log_viewer_io_t.mounts: one card, mounted again by a format. */
static unsigned card_mounts(void *ctx)
{
    (void)ctx;
    return s_fh.card.mount;
}

/** @brief LOGS' hooks: read only, nothing is deleted. */
static const log_viewer_io_t k_logs_io = {
    .list = card_list, .open = card_open, .close = NULL,
    .volume = card_volume, .remove = NULL, .folder = card_folder,
    .mounts = card_mounts, .ctx = NULL,
};

void sim_card_init(void)
{
    const size_t run = make_run();
    fh_init(&s_fh);
    fk_card_t *c = &s_fh.card;
    fk_dir(c, CARD_AUTO_LOGS);
    fk_dir(c, "BENCH/ESC/CONF");
    fk_dir(c, "BENCH/KST/CONF");
    fk_dir(c, CARD_USER_LOGS);
    fk_file(c, SIM_RUN_PATH, (const uint8_t *)s_csv, run);
    fk_file(c, "BENCH/RCBENCH.LOG", NULL, 812u);
    fk_file(c, "BENCH/KST/CONF/KST.TXT", NULL, 1200u);
    fk_file(c, "BENCH/ESC/CONF/YGE-135.JSON", NULL, 2140u);
    fk_file(c, "NOTES.TXT", NULL, 512u);
    fk_file(c, "WIRING.JPG", NULL, 3355443u);
    fk_file(c, "SETUP.JSON", NULL, 914u);
    c->mtime = SIM_CARD_MTIME;
    c->free_bytes = SIM_CARD_FREE;
    s_fh.volume = "RCBENCH";
    s_fh.link_up = true;
    const files_io_t io = fh_files_io(&s_fh);
    files_screen_set_io(&io);
    /* FORMAT CARD's requests run between frames (sim_card_frame()). */
    const fmt_io_t fmt = fmth_init(&s_fmt, "RCBENCH", c);
    s_fmt.defer = true;
    fmt_screen_set_io(&fmt);
    log_viewer_set_io(&k_logs_io);
}

void sim_card_backup_init(bool mounted)
{
    fake_fresh();
    g_fake.mounted = mounted;
    sbk_init();
}

/** @brief Sectors the example's format writes a frame, of SIM_FMT_TOTAL. */
#define SIM_FMT_STEP 32u
/** @brief Sectors it writes in all: a 64GB card's 2.2MB. */
#define SIM_FMT_TOTAL 4218u

/**
 * @brief FORMAT CARD's request: a count at once, a format after its bar, in
 *        about 2s.
 * @param armed the bench is ARMED
 */
static void fmt_frame(bool armed)
{
    s_fmt.now.busy.armed = armed;
    if (s_fmt.held == NULL) {
        s_fmt.done = 0u;
        s_fmt.total = 0u;
    } else if (s_fmt.held->ask == CARD_FMT_COUNT
               || s_fmt.done >= SIM_FMT_TOTAL) {
        (void)fmth_run(&s_fmt);
    } else {
        s_fmt.total = SIM_FMT_TOTAL;
        s_fmt.done += SIM_FMT_STEP;
    }
}

void sim_card_frame(bool armed)
{
    s_fh.armed = armed;
    fmt_frame(armed);
    /* The settings backup's driver and its request, as panel_sbk.c runs
     * them on the logger task.  No clock is set: a write waits for one. */
    const sbk_feed_t f = { .mounted = g_fake.mounted, .armed = armed,
                           .committed = false, .wall_s = 0,
                           .mount = g_fake.mounted ? 1u : 0u };
    sb_req_t q;
    if (sbk_tick(&f, &q)) {
        sb_done_t d;
        sb_run(&k_io, &q, sbk_buffer(), sbk_buffer_size(), &d);
        sbk_done(&d, armed);
    }
}
