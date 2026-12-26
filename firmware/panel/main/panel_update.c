/**
 * @file panel_update.c
 * @brief The updates: the IOmcu's over CAN (Controller Area Network) from
 * the image this panel carries, the panel's own from WI-FI or
 * from GitHub, and the IOmcu update's screen on the render side.
 * cu_service() runs on the control task; the rest runs on app_main.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "arming.h"
#include "bench_state.h"
#include "can_twai.h"
#include "coproc_update_screen.h"
#include "display.h"
#include "flash_gate.h"
#include "fw_cu.h"
#include "fw_install.h"
#include "fw_ota.h"
#include "fw_version.h"
#include "fw_release.h"
#include "fw_sig.h"
#include "gfx.h"
#include "link_host.h"
#include "link_pages.h"
#include "link_port.h"
#include "link_update_host.h"
#include "log_viewer_screen.h"
#include "out_bind.h"
#include "outputs.h"
#include "panel.h"
#include "panel_art.h"
#include "panel_bench.h"
#include "panel_c6.h"
#include "panel_control.h"
#include "panel_cu_images.h"
#include "panel_devimg.h"
#include "panel_devupd.h"
#include "panel_frame.h"
#include "panel_link.h"
#include "panel_log.h"
#include "panel_poll.h"
#include "panel_render.h"
#include "panel_update.h"
#include "rcbench_version.h"
#include "settings.h"
#include "upd_screen.h"
#include "upd_wizard.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "wa_fetch.h"
#include "wifi_access.h"
#include "wifi_screen.h"

static const char *TAG = "rcbench";  /**< ESP-IDF log tag. */

/*
 * The panel's own update.  An install about to write the flash asks the
 * control task to stand still (s_fw_quiet_req) and waits for it to say so
 * (s_fw_quiet_ack): no polls, no exchanges, and the heartbeat withheld on
 * purpose, so the IOmcu goes to failsafe as it does at any restart of
 * the panel.  A write that fails lets it go again.
 */
atomic_bool s_fw_quiet_req;
atomic_bool s_fw_quiet_ack;
/*
 * An install and the IOmcu's update exclude each other.  An install
 * says so from INSTALL's hold until its write has failed (s_fw_installing);
 * the control task says so for an update, and for the BUY of an image on
 * trial (s_cu_busy).  Each side stores its own flag before it reads the
 * other's, so of two starting at once at least one sees the other.
 */
/**
 * @brief The panel's own download or install runs, from INSTALL's hold until
 *        its write has failed; render side stores.
 */
static atomic_bool s_fw_installing;
/**
 * @brief The IOmcu's update or the BUY of an image on trial runs; control
 *        task stores.
 */
static atomic_bool s_cu_busy;
/* False when wifi_access_init() failed: no call into wifi_access then. */
bool        s_wifi_ok;
/** @brief Where PANEL UPDATE's CLOSE leads: after an upload's install to WI-FI's
 * parent (SETUP, or the LOGS or UPDATES that opened it), after a download to
 * UPDATES or OVERVIEW. */
static ui_screen_id_t s_update_back = SCREEN_SETUP;


/* -------------------------------------------- the IOmcu's update */

/* The IOmcu images this panel carries: panel_cu_images.h. */

/** @brief Control task: the update, the offer and the switch (fw_cu.h). */
static fw_cu_t s_cu;
/** @brief Control task: the update's last exchange went unanswered. */
static bool    s_cu_missed;
/**
 * @brief Render side -> control task: STARTs given by UPDATES' holds, and
 *        the offer UPDATES showed that was declined (its offer_gen; 0
 *        none).
 */
static atomic_uint s_cu_starts;
/**
 * @brief Render side -> control task: the offer_gen the newest START was
 *        held for; stored before s_cu_starts grows.
 */
static atomic_uint s_cu_start_gen;
/**
 * @brief The offer that was declined, its offer_gen; 0 for none.
 */
static atomic_uint s_cu_declined_gen;

/*
 * The switch between the normal image and the logic analyser image
 * (SETUP > IOMCU): the render side counts each hold in s_cu_switch_asks and
 * names the image in s_cu_switch_la.
 */
/** @brief Render side -> control task: holds given on SETUP > IOMCU. */
static atomic_uint s_cu_switch_asks;
/** @brief Render side -> control task: the newest hold asks for the logic
 *         analyser image (true) or the normal one; stored before
 *         s_cu_switch_asks grows. */
static atomic_bool s_cu_switch_la;

void panel_cu_switch(bool la)
{
    atomic_store(&s_cu_switch_la, la);
    atomic_fetch_add(&s_cu_switch_asks, 1u);
}

/* Whether the update may start: see fw_coproc_may_start().  From any task. */
bool cu_may_start(void)
{
    /* The C6 radio's update restarts the panel at its end: not under an
     * IOmcu update. */
    return !panel_c6_busy()
           && fw_coproc_may_start(!s_wifi_ok || wifi_access_down(),
                                  atomic_load(&s_fw_installing));
}

bool panel_cu_busy(void) { return atomic_load(&s_cu_busy); }


/**
 * @brief The update's own wire: exchange() after the bus has been asked back.
 *        An IOmcu that restarts answers nothing for a few hundred
 *        milliseconds, and a transmitter nobody acknowledges is off the bus
 *        in about 4ms and does not come back on its own (probe_identity()).
 *        Asked only after an exchange went unanswered, so a block costs no
 *        status read.
 * @param ctx unused
 * @param host the link host state
 * @param req the request
 * @param reply receives the answer
 * @return true with an answer in @p reply, a refusal included; false when none
 *         came
 */
static bool cu_port_exchange(void *ctx, link_host_t *host,
                             const link_msg_t *req, link_msg_t *reply)
{
    (void)ctx;
    if (s_cu_missed && can_twai_recover() == CAN_TWAI_RECOVERING) {
        ++s_recoveries;
        ++s_recoveries_total;
    }
    s_cu_missed = !exchange(host, req, reply);
    return !s_cu_missed;
}

/** @brief The update's link port: cu_port_exchange() and the clock. */
static const link_port_t k_cu_port = {
    cu_port_exchange, port_now, NULL, port_between,
};

/** @brief The poll's own state, which the link-down edge changes. */
typedef struct {
    bool          *link_up;     /**< the poll's link flag          */
    bench_state_t *bench;       /**< the bench sample              */
    uint32_t      *last_poll;   /**< the bench poll gate's clock   */
    uint32_t      *last_status; /**< the status gate's clock       */
} cu_poll_t;

/** @brief fw_cu_io_t.image: the board's image among those carried.
 *  @param ctx Unused.
 *  @param board The board.
 *  @param la The logic analyser image.
 *  @param out Receives it.
 *  @return false for none. */
static bool cu_image(void *ctx, uint16_t board, bool la,
                     fw_coproc_image_t *out)
{
    (void)ctx;
    fw_coproc_image_t tab[2];
    const size_t n = panel_cu_images(tab, la);
    const fw_coproc_image_t *img = fw_coproc_image(tab, n, board);
    if (img == NULL) {
        return false;
    }
    *out = *img;
    return true;
}

/** @brief fw_cu_io_t.rbmod: the generic image runs on the rbmod carrier.
 *  @param ctx Unused.
 *  @param board The board.
 *  @param la It runs the logic analyser image.
 *  @param out Receives the rbmod image.
 *  @return false for no such offer. */
static bool cu_rbmod(void *ctx, uint16_t board, bool la,
                     fw_coproc_image_t *out)
{
    (void)ctx;
    return panel_cu_rbmod_offer(board, la, out);
}

/** @brief fw_cu_io_t.busy: see s_fw_installing.
 *  @param ctx Unused.
 *  @param on It is. */
static void cu_busy(void *ctx, bool on)
{
    (void)ctx;
    atomic_store(&s_cu_busy, on);
}

/** @brief fw_cu_io_t.may_start: a radio held for the clock's NTP (Network
 *         Time Protocol) answer goes off now, so an offer made again opens
 *         as soon as it is down.
 *  @param ctx Unused.
 *  @return cu_may_start()'s answer. */
static bool cu_claim(void *ctx)
{
    (void)ctx;
    if (s_wifi_ok) {
        wifi_access_end_linger();
    }
    return cu_may_start();
}

/** @brief fw_cu_io_t.step: on the poll's wire, or on the update's own.
 *  @param ctx Unused.
 *  @param u The run.
 *  @param own The update's own wire.
 *  @return The phase after it. */
static link_uph_phase_t cu_step(void *ctx, link_uph_t *u, bool own)
{
    (void)ctx;
    return link_uph_step(u, &s_host, own ? &k_cu_port : &k_port);
}

/** @brief fw_cu_io_t.now.  @param ctx Unused.  @return The time, ms. */
static uint32_t cu_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/** @brief fw_cu_io_t.take_down: s_link_quiet takes the link down at this
 *         poll without a request.  @param ctx A cu_poll_t. */
static void cu_take_down(void *ctx)
{
    const cu_poll_t *p = ctx;
    s_cu_missed = false;
    if (*p->link_up) {
        s_link_quiet = true;
        (void)poll_far_end(p->link_up, p->bench, p->last_poll,
                           p->last_status);
    }
}

/** @brief fw_cu_io_t.give_back.  An IOmcu of another protocol major gives no
 *         link-up, and its next answer to the probe checks it.
 *  @param ctx Unused. */
static void cu_give_back(void *ctx)
{
    (void)ctx;
    link_uph_mismatch_rearm(&s_mismatch);
    s_cu_missed = false;
    /* The link-lost screen counts from here, not from the update's start:
     * the poll finds the IOmcu inside its LINK_LOST_SCREEN_MS. */
    if (atomic_load(&s_link_lost_ms) != 0u) {
        atomic_store(&s_link_lost_ms, now_ms());
    }
}

/** @brief fw_cu_io_t.publish: into the snapshot, in one lock.
 *  @param ctx Unused.
 *  @param v The view. */
static void cu_publish(void *ctx, const fw_cu_view_t *v)
{
    (void)ctx;
    snap_lock();
    s_snap.cu.offer_gen = v->offer_gen;
    s_snap.cu.offered = v->offered;
    s_snap.cu.running = v->running;
    s_snap.cu.active = v->active;
    s_snap.cu.step = (uint8_t)coproc_update_step_of(v->phase);
    s_snap.cu.block = v->block;
    s_snap.cu.blocks = v->blocks;
    s_snap.cu.starts_taken = v->starts_taken;
    s_snap.cu.check = (uint8_t)v->check;
    snap_unlock();
}

/** @brief The failure UPDATES' IOmcu step shows until a success or the next
 *         start.  @param why Its words; "" for none. */
static void cu_fail_set(const char *why)
{
    snap_lock();
    snprintf(s_snap.cu.fail, sizeof(s_snap.cu.fail), "%s", why);
    snap_unlock();
}

/** @brief The update started: a new attempt, no failure yet. */
static void cu_say_started(void)
{
    ESP_LOGI(TAG, "IOmcu %s: board %u, %lu bytes",
             s_cu.switch_to == 1u   ? "switch to its logic analyser image"
             : s_cu.switch_to == 2u ? "switch to its normal image"
                                    : "update",
             (unsigned)s_cu.img.board, (unsigned long)s_cu.img.len);
    cu_fail_set("");
}

/** @brief The update ended well. */
static __attribute__((noinline)) void cu_say_updated(void)
{
    char line[ALERT_MAX];
    ESP_LOGI(TAG, "IOmcu updated to %s", RCBENCH_VERSION_STRING);
    snprintf(line, sizeof(line), TR(ALERT_CU_DONE), RCBENCH_VERSION_STRING);
    control_done(line);
}

/** @brief Why an update stopped, in the alert's words. */
static __attribute__((noinline)) void cu_say_failed(void)
{
    char why[48];
    char line[ALERT_MAX];
    ESP_LOGW(TAG, "IOmcu update ended %u, error %u, block %u of %u",
             (unsigned)s_cu.uph.result, (unsigned)s_cu.uph.error,
             (unsigned)s_cu.uph.block, (unsigned)s_cu.uph.blocks);
    coproc_update_why(s_cu.uph.result, s_cu.uph.error, why, sizeof(why));
    snprintf(line, sizeof(line), TR(ALERT_CU_FAILED), why);
    control_alert(line);
    cu_fail_set(why);
}

/** @brief Another build runs.  The band line is the frame's
 *         (coproc_update_drive()): it names what the opening of UPDATES waits
 *         for, which this task does not know. */
static __attribute__((noinline)) void cu_say_offered(void)
{
    char run[FW_VERSION_TEXT_MAX];
    coproc_update_version_text(run, sizeof(run), s_cu.running);
    ESP_LOGI(TAG, "IOmcu %s runs another build; %s offered", run,
             RCBENCH_VERSION_STRING);
}

/** @brief The build check's log lines, and its one alert.  @param what It. */
static void cu_say_check(fw_cu_say_t what)
{
    switch (what) {
    case FW_CU_SAY_LA_UNCHECKED:
        ESP_LOGW(TAG, "IOmcu runs the logic analyser image; this panel "
                      "carries none for board %u to check it against",
                 (unsigned)s_cu.board);
        break;
    case FW_CU_SAY_NO_BOARD:
        ESP_LOGW(TAG, "IOmcu board %u: this panel carries no image for it",
                 (unsigned)s_cu.board);
        break;
    case FW_CU_SAY_SAME:
        ESP_LOGI(TAG, "IOmcu runs the build this panel carries");
        break;
    case FW_CU_SAY_OFFERED:
        cu_say_offered();
        break;
    case FW_CU_SAY_WAS_DECLINED:
        ESP_LOGI(TAG, "IOmcu runs another build; its update was declined");
        break;
    case FW_CU_SAY_TRIAL:
        ESP_LOGI(TAG, "IOmcu runs an image on trial; buying it");
        break;
    case FW_CU_SAY_CHECK_USB:
        ESP_LOGW(TAG, "IOmcu takes no update over CAN");
        control_alert(TR(ALERT_CU_USB));
        break;
    case FW_CU_SAY_CHECK_FAILED:
    default:
        ESP_LOGW(TAG, "IOmcu build check ended %u, error %u",
                 (unsigned)s_cu.uph.result, (unsigned)s_cu.uph.error);
        break;
    }
}

/** @brief fw_cu_io_t.say: the alert and the log line.
 *  @param ctx Unused.
 *  @param what What. */
static void cu_say(void *ctx, fw_cu_say_t what)
{
    (void)ctx;
    switch (what) {
    case FW_CU_SAY_KEPT:
        control_alert(TR(ALERT_CU_KEPT));
        break;
    case FW_CU_SAY_NOT_KEPT:
        ESP_LOGW(TAG, "the image on trial was not bought: %u, error %u",
                 (unsigned)s_cu.uph.result, (unsigned)s_cu.uph.error);
        break;
    case FW_CU_SAY_RBMOD:
        ESP_LOGW(TAG, "IOmcu runs the generic image on the rbmod carrier; "
                      "rcbench-iomcu-rbmod offered");
        break;
    case FW_CU_SAY_DECLINED:
        ESP_LOGI(TAG, "IOmcu update declined");
        break;
    case FW_CU_SAY_START_OLD:
        ESP_LOGW(TAG, "IOmcu update START for a replaced offer: spent");
        break;
    case FW_CU_SAY_START_REFUSED:
        ESP_LOGW(TAG, "IOmcu update refused: the radio is on or the panel "
                      "installs");
        break;
    case FW_CU_SAY_STARTED:
        cu_say_started();
        break;
    case FW_CU_SAY_NO_LINK:
        control_alert(TR(ALERT_LA_NO_LINK));
        break;
    case FW_CU_SAY_ARMED:
        control_alert(TR(ALERT_LA_ARMED));
        break;
    case FW_CU_SAY_NO_IMAGE:
        control_alert(TR(ALERT_LA_NO_IMAGE));
        break;
    case FW_CU_SAY_SWITCH_REFUSED:
        control_alert(TR(ALERT_LA_BUSY));
        break;
    case FW_CU_SAY_UPDATED:
        cu_say_updated();
        break;
    case FW_CU_SAY_LA_ON:
        ESP_LOGI(TAG, "IOmcu switched to its logic analyser image");
        control_done(TR(ALERT_LA_ON));
        break;
    case FW_CU_SAY_LA_OFF:
        ESP_LOGI(TAG, "IOmcu switched to its normal image");
        control_done(TR(ALERT_LA_OFF));
        break;
    case FW_CU_SAY_NEEDS_USB:
        control_alert(TR(ALERT_CU_USB));
        break;
    case FW_CU_SAY_FAILED:
        cu_say_failed();
        break;
    default:
        cu_say_check(what);
        break;
    }
}

/** @brief The sequence, its hands set once.  Control task.  @return It. */
static fw_cu_t *cu_seq(void)
{
    static const fw_cu_io_t k_io = {
        .image = cu_image, .rbmod = cu_rbmod, .busy = cu_busy,
        .may_start = cu_claim, .step = cu_step, .now = cu_now,
        .take_down = cu_take_down, .give_back = cu_give_back,
        .publish = cu_publish, .say = cu_say,
    };
    static bool ready;
    if (!ready) {
        fw_cu_init(&s_cu, &k_io);
        ready = true;
    }
    return &s_cu;
}

/*
 * An IOmcu answered its identity: a link-up, or a probe from an
 * IOmcu of another major.  Its build is checked against the carried
 * image, whatever was decided for the IOmcu before it.
 */
void cu_link_up(const link_msg_t *reply)
{
    if (reply == NULL
        || !fw_cu_answered(cu_seq(), reply->regs[LINK_ID_HARDWARE],
                           (reply->regs[LINK_ID_CAPABILITIES]
                            & (uint16_t)LINK_CAP_LA_IMAGE) != 0u)
        || !panel_cu_any_image()) {
        return;
    }
    fw_cu_check(&s_cu, cu_read_running(reply));
}

/*
 * One pass of the update, before the poll (fw_cu_pass()).  Returns true
 * while the update holds the link, and the poll is then not run.
 *
 * The check and the BUY of an image on trial share the link with the poll,
 * one step a pass.  An update takes the link down first -- the poll's own
 * edge, with everything that ends there: the arm, the supply, the pages'
 * state -- and then runs alone for FW_CU_SLICE_MS a pass.  The IOmcu
 * refuses ARM for the whole session, and the panel shows no band.
 */
bool cu_service(bool *link_up, bench_state_t *bench,
                uint32_t *last_poll, uint32_t *last_status)
{
    cu_poll_t poll = { link_up, bench, last_poll, last_status };
    fw_cu_t *c = cu_seq();
    /* A count before what it counts: the render side stores them the other
     * way round. */
    fw_cu_in_t in = {
        .starts       = atomic_load(&s_cu_starts),
        .declined_gen = atomic_load(&s_cu_declined_gen),
        .switches     = atomic_load(&s_cu_switch_asks),
        .said         = panel_cu_take_said(),
        .unsaid       = panel_cu_take_unsaid(),
        .link_up      = *link_up,
        .armed        = arming_link_needed(&s_arm, outputs_armed(&s_out)),
    };
    in.start_gen = atomic_load(&s_cu_start_gen);
    in.switch_la = atomic_load(&s_cu_switch_la);
    c->io.ctx = &poll;
    const bool holds = fw_cu_pass(c, &in);
    c->io.ctx = NULL;
    return holds;
}


/* ------------------------------------------------- Wi-Fi and the update */

/**
 * @brief Whether flash may be written now, and if not why: see fw_gate().
 * @param armed true while the bench is armed or an arm waits
 * @return FW_GATE_OPEN, or what holds the gate
 */
static fw_gate_t fw_gate_now(bool armed)
{
    /* A wireless device's update ends with the restart an install makes:
     * no install or download under it (panel_devupd.c, the other way). */
    return fw_gate(armed, supplies_live_or_coming(), panel_run_open(),
                   atomic_load(&s_artbusy) || atomic_load(&s_keeping),
                   atomic_load(&s_cu_busy) || panel_c6_busy()
                       || panel_devupd_busy());
}

/** @brief The release key's verdict on the image being installed, which
 *         PANEL UPDATE shows while it writes (fw_sig.h). */
static fw_sig_t s_sig;

/**
 * @brief The update screen, drawn now: the install's loop runs no router
 *        tick.
 * @param st      where the update stands
 * @param version the image's version
 * @param written bytes written
 * @param total   the image's bytes
 * @param why     UPDATE_FAILED: the reason's line (update_fail_text());
 *                NULL for none
 */
static void update_frame(update_state_t st, const char *version,
                         uint32_t written, uint32_t total, const char *why)
{
    update_view_t v = { .state = st, .written = written, .total = total,
                        .sig = s_sig };
    snprintf(v.version, sizeof(v.version), "%s", version);
    snprintf(v.what, sizeof(v.what), "%s", why != NULL ? why : "");
    update_screen_set(&v);
    gfx_canvas_t *c = panel_canvas();
    if (c != NULL) {
        ui_router_render(c, display_back_index());
        display_flip();
    }
}

/** @brief An image the release key does not vouch for waits on PANEL
 *         UPDATE for the second hold, INSTALL ANYWAY: only in a build that
 *         enforces the signature (fw_sig_enforced()). */
static bool s_sig_wait;
/** @brief The version of the image that waits. */
static char s_sig_version[WIFI_VER_MAX + 1];

/**
 * @brief The wait for INSTALL ANYWAY ends without the install: the image is
 *        dropped.
 * @param show a safety event (STOP, ARM) ended it while PANEL UPDATE still
 *             shows: the screen leaves the hold for the failed state, whose
 *             CLOSE leads back; CANCEL, or a screen already left, needs no
 *             view
 */
static void sig_wait_drop(bool show)
{
    s_sig_wait = false;
    atomic_store(&s_fw_installing, false);
    wifi_access_release();
    if (show) {
        update_view_t v = { .state = UPDATE_FAILED, .sig = s_sig };
        snprintf(v.version, sizeof(v.version), "%s", s_sig_version);
        update_screen_set(&v);
    }
}

/**
 * @brief Whether the image waits for INSTALL ANYWAY after this call: in a
 *        build that enforces the signature, an image the release key does
 *        not vouch for stops here, with the radio off and nothing written.
 * @param info  the image
 * @param bytes its length
 * @param acked INSTALL ANYWAY completed for it
 * @return true when it waits; PANEL UPDATE shows UNSIGNED
 */
static bool sig_wait_begin(const fw_image_info_t *info, uint32_t bytes,
                           bool acked)
{
    if (acked || !fw_sig_needs_ack(info->sig, fw_sig_enforced())) {
        return false;
    }
    ESP_LOGW(TAG, "image %s: %s; waiting for INSTALL ANYWAY",
             info->version_text, fw_sig_str(info->sig));
    wifi_access_close(WA_OFF_INSTALL);
    /* Waiting for the operator is not an install under way: the bench may
     * arm, which ends the wait (wifi_service()). */
    atomic_store(&s_fw_installing, false);
    s_sig_wait = true;
    snprintf(s_sig_version, sizeof(s_sig_version), "%s", info->version_text);
    update_view_t v = { .state = UPDATE_UNSIGNED, .total = bytes,
                        .sig = info->sig };
    snprintf(v.version, sizeof(v.version), "%s", info->version_text);
    update_screen_set(&v);
    return true;
}

/**
 * @brief INSTALL: the 2s hold completed on the question.
 *
 * In order: the update screen, the radio off and waited for, the image
 * checked once more against the slot and the running build, the gate once
 * more, the control task stood still, then the write a piece at a time with
 * the bytes on screen, the check of what the slot holds, otadata, and the
 * restart.  Nothing touches the flash before the control task stands still
 * and the radio is off.  A failure before the first erase changes nothing;
 * one after it leaves the running build as the one that starts.
 *
 * The release key's verdict (fw_image_info_t.sig) shows on PANEL UPDATE
 * while it writes.  In a build that enforces the signature, an image it
 * does not vouch for stops before the radio goes and waits for INSTALL
 * ANYWAY (sig_wait_begin()); the call after that hold has @p acked.
 *
 * @param acked INSTALL ANYWAY completed for the image that waits
 * @return false when no staged image waits: nothing ran and no screen
 *         changed; true after an install that failed or that waits for
 *         INSTALL ANYWAY (a successful one restarts the panel)
 */
static bool fw_install_run(bool acked)
{
    const uint8_t  *img = NULL;
    uint32_t        bytes = 0u;
    fw_image_info_t info;
    if (!wifi_access_take(&img, &bytes, &info)) {
        return false;
    }
    s_sig_wait = false;
    s_sig = info.sig;
    /* Before the gate is read: see s_fw_installing. */
    atomic_store(&s_fw_installing, true);
    ui_router_goto(SCREEN_UPDATE);
    (void)wifi_screen_take();        /* the screen's leave: radio off */
    if (sig_wait_begin(&info, bytes, acked)) {
        return true;
    }
    ESP_LOGI(TAG, "image %s: %s", info.version_text, fw_sig_str(info.sig));
    update_frame(UPDATE_WRITING, info.version_text, 0u, bytes, NULL);

    /* The radio goes first, and wholly: no request may be under way. */
    wifi_access_close(WA_OFF_INSTALL);
    bool down;
    const uint32_t t0 = now_ms();
    do {
        vTaskDelay(pdMS_TO_TICKS(20));
        down = wifi_access_down();
    } while (!down && (uint32_t)(now_ms() - t0) < 20000u);

    static fw_install_t in;
    fw_image_info_t running;
    (void)fw_ota_running(&running);
    /* The radio still up, or the gate shut since the hold: nothing is
     * written. */
    fw_err_t e = down ? FW_ERR_GATE : FW_ERR_RADIO;
    if (down && fw_gate_now(arm_live_or_coming()) == FW_GATE_OPEN) {
        e = fw_install_begin(&in, fw_ota_flash(), img, bytes,
                             fw_ota_slot_bytes(), &running);
    }
    fw_install_status_t st = FW_INSTALL_FAILED;
    if (e == FW_OK) {
        atomic_store(&s_fw_quiet_req, true);
        const uint32_t t1 = now_ms();
        while (!atomic_load(&s_fw_quiet_ack)
               && (uint32_t)(now_ms() - t1) < FW_INSTALL_QUIET_WAIT_MS) {
            vTaskDelay(pdMS_TO_TICKS(CONTROL_PERIOD_MS));
        }
        if (!atomic_load(&s_fw_quiet_ack)) {
            /* No flash is touched: the install ends FW_ERR_QUIET. */
            st = fw_install_not_quiet(&in);
        } else {
            ESP_LOGI(TAG, "writing %s, %lu bytes", info.version_text,
                     (unsigned long)bytes);
            do {
                st = fw_install_step(&in, true);
                update_frame(UPDATE_WRITING, info.version_text, in.done,
                             bytes, NULL);
            } while (st == FW_INSTALL_RUNNING);
        }
        /* Only an image written whole and checked notes the update run:
         * a power cut before this line leaves no run. */
        (void)fw_ota_run_installed(st, info.version_text);
        if (st == FW_INSTALL_DONE) {
            update_frame(UPDATE_RESTARTING, info.version_text, bytes, bytes,
                         NULL);
            fw_ota_note_restart(info.version_text);
            ESP_LOGI(TAG, "written and checked; restarting");
            vTaskDelay(pdMS_TO_TICKS(1500));
            esp_restart();
        }
    }
    const fw_err_t why = (e != FW_OK) ? e : in.err;
    ESP_LOGE(TAG, "install of %s failed: %s", info.version_text,
             fw_err_str(why));
    atomic_store(&s_fw_quiet_req, false);
    atomic_store(&s_fw_installing, false);
    wifi_access_release();
    update_frame(UPDATE_FAILED, info.version_text, in.done, bytes,
                 update_fail_text(why));
    return true;
}

/**
 * @brief The WI-FI screen without Wi-Fi: it says so and offers nothing, and
 *        what it asks for is dropped.
 */
static void wifi_unavailable_service(void)
{
    (void)wifi_screen_take();
    if (ui_router_current() == SCREEN_WIFI) {
        wifi_screen_set_unavailable();
    }
}

/*
 * WI-FI, once a frame: the radio's gate, STOP, what the screen
 * asked for, and what it shows.
 *
 * The radio's gate is wa_gate(): SAFE, the supply off, no log run open and
 * no update of the IOmcu or the C6 radio.
 * STOP and ARM end the session and drop an image that waits; the supply
 * coming on or a run opening ends the session and leaves the image, which
 * the question then says cannot be installed yet.
 */
void wifi_service(bool armed, uint32_t stops_now)
{
    if (!s_wifi_ok) {
        wifi_unavailable_service();
        return;
    }
    static uint32_t seen_stops;
    static bool     started;
    if (!started) {
        seen_stops = stops_now;
        started = true;
    }
    const bool supply = supplies_live_or_coming();
    const bool run = panel_run_open();
    /* The C6 radio's update has the C6, and the IOmcu's runs with the radio
     * off: no session starts under either. */
    const wa_off_t gate = wa_gate(armed, supply, run,
                                  panel_c6_busy() || panel_cu_busy());
    const bool stop = (stops_now != seen_stops);
    seen_stops = stops_now;
    const fw_gate_t fgate = fw_gate_now(armed);

    wifi_access_set_german(ui_text_language() == UI_LANG_DE);
    (void)wifi_access_tick(gate, stop,
                           fgate == FW_GATE_OPEN || fgate == FW_GATE_RUN);
    if (stop || gate == WA_OFF_ARMED) {
        wifi_access_discard();
    }

    /* What a browser needs to write to the card; the hold's window ends
     * with the radio, and opens only while it is up. */
    const wa_writes_t writes = (wa_writes_t)settings_get_int(SET_WEB_WRITES);
    wifi_access_set_writes(writes);
    const bool down = wifi_access_down();
    if (down) {
        wifi_access_writes_allow(false);
    }
    const unsigned req = wifi_screen_take();
    if ((req & WIFI_REQ_WRITES_ON) != 0u && !down) {
        wifi_access_writes_allow(true);
    }
    if ((req & WIFI_REQ_WRITES_OFF) != 0u) {
        wifi_access_writes_allow(false);
    }
    if ((req & WIFI_REQ_OFF) != 0u) {
        wifi_access_close(WA_OFF_ASKED);
    }
    if ((req & WIFI_REQ_DISCARD) != 0u) {
        wifi_access_discard();
    }
    if ((req & WIFI_REQ_SAVE_NET) != 0u) {
        char ssid[WIFI_SSID_MAX + 1], pass[WIFI_PASS_MAX + 1];
        wifi_screen_net(ssid, pass);
        (void)wifi_access_save_net(ssid, pass);
        memset(pass, 0, sizeof(pass));
    }
    if ((req & WIFI_REQ_FORGET) != 0u) {
        wifi_access_forget();
    }
    if ((req & WIFI_REQ_CODE_ON) != 0u) {
        wifi_access_set_code(true);
    }
    if ((req & WIFI_REQ_CODE_OFF) != 0u) {
        wifi_access_set_code(false);
    }
    if ((req & (WIFI_REQ_KEPT_PASS | WIFI_REQ_KEPT_CODE)) != 0u) {
        char value[WIFI_PASS_MAX + 1];
        wifi_screen_kept(value);
        (void)wifi_access_set_kept((req & WIFI_REQ_KEPT_PASS) != 0u
                                       ? WA_KEPT_PASS : WA_KEPT_CODE, value);
        memset(value, 0, sizeof(value));
    }
    if ((req & (WIFI_REQ_AP | WIFI_REQ_JOIN)) != 0u) {
        /* The file API's rules keep the log folders in force; they change
         * only on SETUP, never while WI-FI is open. */
        wifi_access_set_log_dirs(log_viewer_tab_dir(LOG_TAB_USER),
                                 log_viewer_tab_dir(LOG_TAB_BENCH));
    }
    if ((req & WIFI_REQ_AP) != 0u) {
        (void)wifi_access_start(WA_MODE_AP, gate);
    }
    if ((req & WIFI_REQ_JOIN) != 0u) {
        (void)wifi_access_start(WA_MODE_JOIN, gate);
    }
    if ((req & WIFI_REQ_SCAN) != 0u) {
        (void)wifi_access_start(WA_MODE_SCAN, gate);
    }
    if ((req & WIFI_REQ_INSTALL) != 0u) {
        s_update_back = ui_router_parent(SCREEN_WIFI);
        (void)fw_install_run(false);
    }
    /* The wait for INSTALL ANYWAY ends for STOP, ARMED and a screen left. */
    if (s_sig_wait && (stop || armed || ui_router_current() != SCREEN_UPDATE)) {
        sig_wait_drop(ui_router_current() == SCREEN_UPDATE);
    }
    if (update_screen_take_go() && s_sig_wait) {
        (void)fw_install_run(true);
    }
    if (update_screen_take_close()) {
        if (s_sig_wait) {
            sig_wait_drop(false);
        }
        ui_router_goto(s_update_back);
    }

    if (ui_router_current() != SCREEN_WIFI) {
        return;
    }
    /* What the screen shows: the session's and the receiver's enums map
     * one to one onto the screen's, which test_wifi_screen holds. */
    /* 2kB of copies, in PSRAM: internal RAM is what the radio is short of. */
    static wifi_access_state_t *ap;
    static wifi_view_t         *vp;
    if (ap == NULL || vp == NULL) {
        /* A pair or neither: a half kept would be read as both next frame. */
        free(ap);
        free(vp);
        ap = heap_caps_malloc(sizeof(*ap), MALLOC_CAP_SPIRAM);
        vp = heap_caps_malloc(sizeof(*vp), MALLOC_CAP_SPIRAM);
        if (ap == NULL || vp == NULL) {
            free(ap);
            free(vp);
            ap = NULL;
            vp = NULL;
            return;
        }
    }
    wifi_access_state_t *const a = ap;
    wifi_view_t *const v = vp;
    wifi_access_get(a);
    memset(v, 0, sizeof(*v));
    v->block = (wifi_why_t)gate;
    v->have_net = a->conf.have_net;
    snprintf(v->net, sizeof(v->net), "%s", a->conf.ssid);
    v->code_on = a->conf.code_on;
    v->save_failed = a->save_failed;
    v->radio = (wifi_radio_t)a->w.state;
    v->off = (wifi_why_t)a->w.off;
    v->join = (wifi_join_t)a->w.join_err;
    snprintf(v->name, sizeof(v->name), "%s", a->name);
    snprintf(v->pass, sizeof(v->pass), "%s", a->w.pass);
    snprintf(v->code, sizeof(v->code), "%s", a->w.code);
    snprintf(v->kept_pass, sizeof(v->kept_pass), "%s", a->conf.ap_pass);
    snprintf(v->kept_code, sizeof(v->kept_code), "%s", a->conf.web_code);
    memcpy(v->ip, &a->w.ip, sizeof(v->ip));
    v->channel = a->channel;
    v->idle_left_s = a->idle_left_ms / 1000u;
    v->scanned = a->scanned;
    v->scan_n = (int)((a->scan.n < WIFI_SCAN_ROWS) ? a->scan.n : WIFI_SCAN_ROWS);
    for (int i = 0; i < v->scan_n; ++i) {
        snprintf(v->scan[i], sizeof(v->scan[i]), "%s", a->scan.net[i].ssid);
        v->rssi[i] = a->scan.net[i].rssi;
    }
    v->up = (wifi_up_t)a->up;
    v->received = a->received;
    v->total = a->total;
    v->offer = (wifi_offer_t)a->offer;
    v->gate = (wifi_gate_t)fgate;
    snprintf(v->new_ver, sizeof(v->new_ver), "%s", a->info.version_text);
    v->sig = a->info.sig;
    snprintf(v->run_ver, sizeof(v->run_ver), "%s", RCBENCH_VERSION_STRING);
    v->writes = (wifi_writes_t)writes;
    v->writes_open = wifi_access_writes(&v->written);
    wifi_screen_set(v);
}

/* ------------------------------------------- GitHub: check and download */

/**
 * @brief SETUP > UPDATES, the start-up check and the reminder (upd_screen.h),
 *        on wifi_access's fetch jobs (wa_fetch.h).
 *
 * A check needs what the radio needs: SAFE, the supply off, no log run,
 * and neither a panel install nor the IOmcu's update.  A download
 * needs what an install needs (fw_gate_now()): it is one, from its hold
 * on, and says so in s_fw_installing before it reads the IOmcu's
 * flag.  Each frame a running job is ended for STOP, for WI-FI
 * opening, for CANCEL, and for its gate closing.
 */
static upd_driver_t s_upd;
static uint32_t     s_upd_boot_gen;   /**< the start-up check's job; 0 none */
static bool         s_upd_dl;         /**< a download, from its hold to its end */

/**
 * @brief The job as it stands, and the panel's own last job.
 * @param raw takes the job, whichever it is
 * @param own takes the last CHECK or DOWNLOAD
 */
static void fetch_get(wa_fetch_t *raw, wa_fetch_t *own)
{
    /* A device's image (DEVICE, panel_devimg.c) runs on the same job and
     * never shows as PANEL's check or download; the job it replaced is
     * kept where it was replaced (wa_fetch_keep()). */
    wifi_access_fetch_get_own(raw, own);
}

/**
 * @brief The Wi-Fi reason (WA_WHY_*) a flash gate state stands for;
 *        WA_WHY_NONE for an open gate.
 * @param g the gate's state
 * @return the reason
 */
static wa_why_t why_of_fw_gate(fw_gate_t g)
{
    switch (g) {
    case FW_GATE_ARMED:   return WA_WHY_ARMED;
    case FW_GATE_SUPPLY:  return WA_WHY_SUPPLY;
    case FW_GATE_RUN:     return WA_WHY_RUN;
    case FW_GATE_DRAWING: return WA_WHY_DRAWING;
    case FW_GATE_COPROC:  return WA_WHY_COPROC;
    case FW_GATE_OPEN:
    default:              return WA_WHY_NONE;
    }
}

/**
 * @brief The reason UPDATES' check may not run now, WA_WHY_NONE when it may.
 *
 * A wireless device's update holds the gate as the IOmcu's and the C6's
 * do: a check under it would take the card from the device's ask and
 * join Wi-Fi on the C6 while its Bluetooth LE controller carries the
 * transfer.  CHECK FOR UPDATES is grey for its length and the start-up
 * check waits.
 */
wa_why_t upd_dev_gate(bool armed)
{
    return wa_fetch_gate(armed, supplies_live_or_coming(), panel_run_open(),
                         atomic_load(&s_cu_busy) || panel_c6_busy()
                             || panel_devupd_busy(),
                         atomic_load(&s_fw_installing));
}

/**
 * @brief The check's gate: upd_dev_gate(), and a device's image on its
 *        way (panel_devimg_busy()) holds it as a device's update does.
 * @param armed true while the bench is armed or an arm waits
 * @return WA_WHY_NONE when the check may run, else why not
 */
static wa_why_t upd_check_gate(bool armed)
{
    const wa_why_t g = upd_dev_gate(armed);
    return (g == WA_WHY_NONE && panel_devimg_busy()) ? WA_WHY_COPROC : g;
}

/**
 * @brief SETUP > UPDATES' RELEASES, now: 1 is TESTING.
 * @return the channel the check looks in: TESTING, or STABLE for 0
 */
static wa_channel_t upd_channel(void)
{
    return (wa_channel_t)(settings_get_int(SET_UPD_CHANNEL) == 1);
}

/**
 * @brief The inputs of the start-up check and of the reminder, as they are in
 *        this frame.
 * @param armed true while the bench is armed or an arm waits
 * @param unsafe ARMED, an arm waiting, or the supply's output on or coming
 * @param cs the IOmcu update's state
 * @param f the panel's own Wi-Fi job
 * @param have_net true when a home network is kept
 * @return the inputs
 */
static upd_feed_t upd_feed_now(bool armed, bool unsafe, const cu_snap_t *cs,
                               const wa_fetch_t *f, bool have_net)
{
    return (upd_feed_t){
        .now_ms     = now_ms(),
        .remind     = settings_get_bool(SET_UPD_REMIND),
        .available  = s_wifi_ok,
        .have_net   = have_net,
        .gate_open  = upd_check_gate(armed) == WA_WHY_NONE,
        .files_open = ui_router_current() == SCREEN_WIFI,
        .coproc     = cs->offered || cs->active || atomic_load(&s_cu_busy)
                      || panel_c6_busy(),
        .unsafe     = unsafe,
        .newer      = s_upd_boot_gen != 0u && f->gen == s_upd_boot_gen
                      && wa_fetch_offers(f, upd_channel()),
        /* An update run, or a start that has not read its note yet: the
         * start-up check would switch the radio on and hold the IOmcu's
         * step. */
        .run        = fw_ota_run_active() || !fw_ota_run_settled(),
    };
}

/*
 * The reminder, before the IOmcu's offer is served: it yields to that
 * offer in the same frame the offer may open UPDATES.
 */
void upd_remind_service(bool armed, bool unsafe, const cu_snap_t *cs)
{
    if (!s_wifi_ok) {
        return;
    }
    wa_fetch_t raw, f;
    fetch_get(&raw, &f);
    char ssid[WIFI_SSID_MAX + 1];
    const bool have_net = wifi_access_home(ssid, sizeof(ssid));
    const upd_feed_t feed = upd_feed_now(armed, unsafe, cs, &f, have_net);
    upd_remind_drive(&s_upd, &feed);
}

/**
 * @brief Write a firmware version as text.
 * @param v the version
 * @param out receives the terminated text
 * @param n its size in bytes; a longer text is cut
 */
static void upd_ver_text(fw_version_t v, char *out, size_t n)
{
    char t[FW_REL_VER_TEXT];
    fw_release_version_text(v, t);
    snprintf(out, n, "%s", t);
}

/**
 * @brief Once a frame, after wifi_service(): the start-up check, what
 *        UPDATES and the reminder ask for, the job's aborts, the
 *        download's screen, and what UPDATES shows.  @p armed includes an
 *        arm waiting; panel_update.h names each parameter.
 */
void upd_service(bool armed, bool unsafe, uint32_t stops_now,
                 const cu_snap_t *cs)
{
    static uint32_t seen_stops;
    static bool     started;
    if (!started) {
        seen_stops = stops_now;
        started = true;
    }
    const bool stop = (stops_now != seen_stops);
    seen_stops = stops_now;

    /* UPDATES' steps wait for a target that comes up by itself while an
     * update run stands after a restart. */
    upd_screen_set_run(fw_ota_run_active());

    static upd_view_t v;     /* off the stack: the loop's is the display's */
    memset(&v, 0, sizeof(v));
    snprintf(v.running, sizeof(v.running), "%s", RCBENCH_VERSION_STRING);
    v.line_capped = fw_release_line_capped();
    if (!s_wifi_ok) {
        (void)upd_screen_take();
        v.unavailable = true;
        upd_screen_set(&v);
        return;
    }

    v.have_net = wifi_access_home(v.net, sizeof(v.net));
    wa_fetch_t raw, f;
    fetch_get(&raw, &f);
    const unsigned req = upd_screen_take();
    const fw_version_t none = { 0u, 0u, 0u, 0u };
    const wa_channel_t ch = upd_channel();

    /* The start-up check, once, at a moment the bench allows it. */
    const upd_feed_t feed = upd_feed_now(armed, unsafe, cs, &f, v.have_net);
    if (upd_startup_due(&s_upd, &feed)
        && wifi_access_fetch_start(WA_JOB_CHECK, none, ch,
                                   upd_check_gate(armed))
           == WA_GOT_NONE) {
        fetch_get(&raw, &f);
        s_upd_boot_gen = f.gen;
        ESP_LOGI(TAG, "GitHub: start-up check");
    }
    if ((req & UPD_REQ_CHECK) != 0u && !wa_fetch_busy(&raw)) {
        (void)wifi_access_fetch_start(WA_JOB_CHECK, none, ch,
                                      upd_check_gate(armed));
        fetch_get(&raw, &f);
    }
    if ((req & UPD_REQ_DOWNLOAD) != 0u && !wa_fetch_busy(&raw) && !s_upd_dl
        && wa_fetch_offers(&f, ch)) {
        /* Before the gate is read: see s_fw_installing. */
        atomic_store(&s_fw_installing, true);
        s_upd_dl = true;
        s_update_back = (ui_router_current() == SCREEN_UPDATES)
                            ? SCREEN_UPDATES : SCREEN_OVERVIEW;
        (void)wifi_access_fetch_start(WA_JOB_DOWNLOAD, f.found, ch,
                                      why_of_fw_gate(fw_gate_now(armed)));
        (void)update_screen_take_cancel();
        ui_router_goto(SCREEN_UPDATE);
        fetch_get(&raw, &f);
    }

    /* A job under way ends for any of these; a device's image also for
     * its CANCEL UPDATE (panel_devimg_take_cancel()). */
    wa_why_t abort = WA_WHY_NONE;
    const bool dev_cancel = panel_devimg_take_cancel();
    const bool cancel = (req & UPD_REQ_CANCEL) != 0u
                        || (s_upd_dl && update_screen_take_cancel());
    if (wa_fetch_busy(&raw)) {
        if (stop) {
            abort = WA_WHY_STOP;
        } else if (ui_router_current() == SCREEN_WIFI) {
            abort = WA_WHY_FILES;
        } else if (raw.job == WA_JOB_DEVICE) {
            abort = dev_cancel ? WA_WHY_CANCEL : upd_dev_gate(armed);
        } else if (cancel) {
            abort = WA_WHY_CANCEL;
        } else if (raw.job == WA_JOB_DOWNLOAD) {
            abort = why_of_fw_gate(fw_gate_now(armed));
        } else {
            abort = upd_check_gate(armed);
        }
    }
    wifi_access_fetch_tick(abort);
    fetch_get(&raw, &f);

    /* What UPDATES and the download's screen show. */
    const bool busy = wa_fetch_busy(&f);
    v.block = (upd_why_t)upd_check_gate(armed);
    v.radio_free = wifi_access_down();
    if (s_upd_dl || wa_fetch_busy(&raw)) {
        v.dl_block = UPD_WHY_BUSY;
    } else {
        v.dl_block = (upd_why_t)why_of_fw_gate(fw_gate_now(armed));
        if (v.dl_block == UPD_WHY_NONE && atomic_load(&s_fw_installing)) {
            v.dl_block = UPD_WHY_INSTALL;
        }
    }
    /* A check on the other channel than RELEASES now shows as none. */
    if (!wa_fetch_stale(&f, ch)) {
        v.job = (upd_job_t)f.job;
        v.phase = (upd_phase_t)f.phase;
        v.got = (upd_got_t)f.got;
        v.why = (upd_why_t)f.why;
        v.join = (wifi_join_t)f.join;
        v.rel = (upd_rel_t)f.rel;
        v.status = f.status;
        v.budget_s = f.budget_ms / 1000u;
        if (wa_fetch_has_found(&f)) {
            upd_ver_text(f.found, v.found, sizeof(v.found));
        }
    }
    const uint32_t left_ms = wa_fetch_left(&f, now_ms());
    v.left_s = (left_ms + 999u) / 1000u;
    v.done = f.done;
    v.total = f.total;
    upd_screen_set(&v);

    if (!s_upd_dl) {
        return;
    }
    static update_view_t u;
    memset(&u, 0, sizeof(u));
    snprintf(u.version, sizeof(u.version), "%s", v.found);
    u.written = f.done;
    u.total = f.total;
    upd_result_text(&v, u.what, sizeof(u.what), u.why, sizeof(u.why));
    if (busy) {
        u.state = UPDATE_FETCHING;
        update_screen_set(&u);
        return;
    }
    s_upd_dl = false;
    if (f.got == WA_GOT_STAGED) {
        /* The installer's own flag from here: it sets it before it reads
         * the IOmcu's again. */
        atomic_store(&s_fw_installing, false);
        ESP_LOGI(TAG, "GitHub: %s downloaded and checked", v.found);
        if (!fw_install_run(false)) {
            /* The staged image is gone: the job ends INSTALL as after a
             * failed write, and PANEL UPDATE says the firmware stays. */
            ESP_LOGE(TAG, "GitHub: %s staged, no image to install", v.found);
            wifi_access_release();
            update_frame(UPDATE_FAILED, v.found, 0u, f.total,
                         TR(UP_WHY_GONE));
        }
        return;
    }
    atomic_store(&s_fw_installing, false);
    ESP_LOGW(TAG, "GitHub: the download of %s ended: %d", v.found,
             (int)f.got);
    u.state = UPDATE_FETCH_FAILED;
    update_screen_set(&u);
}

/*
 * The IOmcu update's offer and progress, once a frame on the render side:
 * coproc_update_drive() moves the router and drains UPDATES' latches, and
 * its STARTs and decline go to the control task.
 * @p unsafe: armed, an arm waiting, or the supply's output on or coming.
 * @p run_waits: an update run waits to open UPDATES (updrun_service()).
 */
void cu_render_service(bool unsafe, bool link_up, const cu_snap_t *cs,
                       bool run_waits)
{
    static cu_driver_t driver;

    const cu_feed_t feed = {
        .offered      = cs->offered,
        .offer_gen    = cs->offer_gen,
        .active       = cs->active,
        .step         = (cu_step_t)cs->step,
        .block        = cs->block,
        .blocks       = cs->blocks,
        .starts_taken = cs->starts_taken,
        .running      = cs->running,
        .carried      = panel_cu_carried(),
        .have_image   = panel_cu_any_image(),
        .reachable    = link_up || cs->mismatch,
        .check        = (cu_check_t)cs->check,
        .radio_up     = s_wifi_ok && !wifi_access_down(),
        .installing   = atomic_load(&s_fw_installing),
        .run_waits    = run_waits,
    };
    /* The last failure on UPDATES' IOmcu step, as the band said it. */
    if (cs->fail[0] != '\0') {
        char line[ALERT_MAX];
        snprintf(line, sizeof(line), TR(ALERT_CU_FAILED), cs->fail);
        upd_screen_set_result(UPD_WIZ_IOMCU, line);
    } else {
        upd_screen_set_result(UPD_WIZ_IOMCU, NULL);
    }
    cu_hand_t hand;
    coproc_update_drive(&driver, &feed, unsafe, &hand);
    if (hand.starts > 0u) {
        atomic_store(&s_cu_start_gen, hand.start_gen);
        atomic_fetch_add(&s_cu_starts, hand.starts);
    }
    if (hand.decline) {
        atomic_store(&s_cu_declined_gen, feed.offer_gen);
    }
}

bool panel_update_busy(void)
{
    wa_fetch_t f;
    wifi_access_fetch_get(&f);   /* whichever job: each holds the radio */
    return atomic_load(&s_cu_busy) || atomic_load(&s_fw_installing) || s_upd_dl
           || wa_fetch_busy(&f) || panel_c6_busy();
}

bool panel_fw_busy(void)
{
    return atomic_load(&s_fw_installing) || s_upd_dl;
}
