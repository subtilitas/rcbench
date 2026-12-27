/**
 * @file panel_la.c
 * @brief The panel's side of the logic analyser image; see panel_la.h.
 *
 * The control task owns the link, LA_CTL as read last, the fetch and its
 * buffer.  SETUP > IOMCU's commands come from the render task through
 * s_ask under the snapshot's lock, the console's `la get` the same way;
 * what the screen shows goes back through s_pub.  The task "lasave" owns
 * the buffer from the fetch's end to its own, and says it is done through
 * s_saved.
 *
 * The save's time on a panel and the deflate's ratio are not measured.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_la.h"

#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "miniz.h"

#include "arming.h"
#include "board_ask.h"
#include "coproc_update_screen.h"
#include "fm_ops.h"
#include "iomcu_screen.h"
#include "la_cfg.h"
#include "la_get.h"
#include "la_save.h"
#include "la_xfer.h"
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_la.h"
#include "out_bind.h"
#include "outputs.h"
#include "panel.h"
#include "panel_bench.h"
#include "panel_cu_images.h"
#include "panel_files.h"
#include "panel_link.h"
#include "panel_update.h"
#include "storage.h"
#include "ui_board.h"

/** @brief The log tag of the panel's lines. */
static const char *TAG = "rcbench";

/** @brief The share of a control pass a fetch takes, ms (panel_art.c's). */
#define LA_SLICE_MS 15u
/** @brief The save task's stack, bytes: la_save_run()'s frames, the
 *         sidecar's 1KiB and la_sr's 512B fill buffer. */
#define LA_SAVE_STACK 8192
/** @brief Its priority: below the render loop. */
#define LA_SAVE_PRIO 0
/** @brief Its core: the render loop's. */
#define LA_SAVE_CORE 0
/** @brief The longest wait for the card's job lock, ms. */
#define LA_SAVE_LOCK_MS 2000u
/** @brief Dictionary probes of the deflate: few, for speed. */
#define LA_DEFLATE_PROBES 16

/* ------------------------------------------------------------- the state */

/** @brief What the render side sees; under the snapshot's lock. */
typedef struct {
    la_ctl_t ctl;      /**< LA_CTL as read last                 */
    bool     ctl_ok;   /**< it was read since the LA image came */
    uint8_t  save;     /**< an iomcu_save_t                     */
    uint8_t  why;      /**< an iomcu_why_t                      */
    uint16_t number;   /**< nnn saved last                      */
    uint32_t blocks;   /**< blocks fetched                      */
    uint32_t total;    /**< blocks the capture takes            */
    uint16_t board;    /**< LINK_ID_HARDWARE                    */
} la_pub_t;

/** @brief A command to the control task; under the snapshot's lock. */
typedef struct {
    uint32_t    gen;      /**< one more for every command   */
    iomcu_cmd_t cmd;      /**< the newest                   */
    bool        console;  /**< `la get` asked it            */
} la_ask_t;

static la_pub_t s_pub;      /**< the render side's copy */
static la_ask_t s_ask;      /**< the newest command     */

/* Control task only. */
static la_ctl_t  s_ctl;          /**< LA_CTL as read last           */
static bool      s_ctl_ok;       /**< it was read                   */
static uint32_t  s_ask_taken;    /**< the command taken last        */
static la_get_t  s_get;          /**< the fetch                     */
static uint8_t  *s_buf;          /**< its buffer, PSRAM             */
static uint8_t   s_save;         /**< an iomcu_save_t               */
static uint8_t   s_why;          /**< an iomcu_why_t                */
static uint16_t  s_number;       /**< nnn saved last                */
static bool      s_console;      /**< the console asked this save   */
static uint32_t  s_said;         /**< blocks the console was told   */
static uint16_t  s_la_board;        /**< LINK_ID_HARDWARE              */
static char      s_iomcu[24];    /**< the IOmcu's firmware version  */

/** @brief The save task's answer: its fm_err_t + 1, 0 while it runs. */
static atomic_int s_saved;
/** @brief The save task's job. */
typedef struct {
    la_save_t     save;    /**< the save            */
    la_save_out_t out;     /**< what it came to     */
    la_get_t      get;     /**< the fetch it saves  */
    bool          console; /**< print its end       */
} la_job_t;

/** @brief The task's job; written before it starts, read by it. */
static la_job_t s_job;

/* --------------------------------------------------------- console lines */

/**
 * @brief A line for `la get`: printed in the console build, logged in
 *        every other.
 */
#if RCBENCH_PANEL_CONSOLE
#define LA_SAY(...) (void)printf(__VA_ARGS__)
#else
#define LA_SAY(...) ESP_LOGI(TAG, __VA_ARGS__)
#endif

/* --------------------------------------------------------- the transport */

/**
 * @brief la_transport_t's read: read_regs() of the control task's link.
 * @param ctx unused
 * @param page the page
 * @param off its first register
 * @param count registers to read
 * @param regs receives them; untouched unless the return is LA_LINK_OK
 * @return LA_LINK_OK, LA_LINK_LOST for no answer, LA_LINK_REFUSED for a
 *         refusal or another count
 */
static la_link_t t_read(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                        uint16_t *regs)
{
    (void)ctx;
    link_msg_t r;
    if (!read_regs(&s_host, page, off, count, &r)) {
        return LA_LINK_LOST;
    }
    if (r.op != LINK_OP_DATA || r.count != count) {
        return LA_LINK_REFUSED;
    }
    memcpy(regs, r.regs, (size_t)count * sizeof(regs[0]));
    return LA_LINK_OK;
}

/**
 * @brief la_transport_t's write: write_regs() of the control task's link.
 * @param ctx unused
 * @param page the page
 * @param off its first register
 * @param count registers to write
 * @param regs their values
 * @return LA_LINK_OK when acknowledged, LA_LINK_LOST for no answer,
 *         LA_LINK_REFUSED for a refusal
 */
static la_link_t t_write(void *ctx, uint8_t page, uint8_t off, uint8_t count,
                         const uint16_t *regs)
{
    (void)ctx;
    link_msg_t r;
    if (!write_regs(&s_host, page, off, count, regs, &r)) {
        return LA_LINK_LOST;
    }
    return r.op == LINK_OP_ACK ? LA_LINK_OK : LA_LINK_REFUSED;
}

/** @brief The control task's link as la_xfer.h asks for it. */
static const la_transport_t k_t = { t_read, t_write, NULL };

/* ------------------------------------------------------------ the poll */

bool panel_la_image(void)
{
    return (atomic_load(&s_capabilities) & (unsigned)LINK_CAP_LA_IMAGE)
           != 0u;
}

/** @brief The control task's state to the render side. */
static void publish(void)
{
    snap_lock();
    s_pub.ctl = s_ctl;
    s_pub.ctl_ok = s_ctl_ok;
    s_pub.save = s_save;
    s_pub.why = s_why;
    s_pub.number = s_number;
    s_pub.blocks = (s_save == IOMCU_SAVE_FETCH || s_save == IOMCU_SAVE_WAIT)
                       ? la_get_blocks(&s_get) : 0u;
    s_pub.total = s_get.f.ctl.blocks;
    s_pub.board = s_la_board;
    snap_unlock();
}

void panel_la_came_up(const link_msg_t *reply)
{
    s_la_board = reply->regs[LINK_ID_HARDWARE];
    coproc_update_version_text(s_iomcu, sizeof(s_iomcu),
                               cu_read_running(reply));
    s_ctl_ok = false;
    memset(&s_ctl, 0, sizeof(s_ctl));
    ESP_LOGI(TAG, "IOmcu runs the logic analyser image, board %u, %s",
             (unsigned)s_la_board, s_iomcu);
    publish();
}

bool panel_la_poll(void)
{
    link_msg_t r;
    if (!poll_page(&s_host, LINK_PAGE_LA_CTL, LINK_LC_COUNT, &r)) {
        return false;
    }
    if (r.op == LINK_OP_DATA && r.count >= LINK_LC_COUNT) {
        la_ctl_decode(r.regs, &s_ctl);
        s_ctl_ok = true;
    }
    publish();
    return true;
}

/* ------------------------------------------------------- the save task */

/** @brief The deflate: the ROM's tdefl and where its output goes now. */
typedef struct {
    tdefl_compressor *d;       /**< its state, PSRAM          */
    la_sr_put_fn      put;     /**< the archive's sink         */
    void             *put_ctx; /**< its pointer               */
} tz_t;

/**
 * @brief tdefl's output: to the archive's sink.
 * @param buf  The bytes.
 * @param len  Their count.
 * @param user The tz_t.
 * @return MZ_TRUE when the sink took them.
 */
static mz_bool tz_out(const void *buf, int len, void *user)
{
    const tz_t *z = (const tz_t *)user;
    return (len <= 0 || z->put(z->put_ctx, buf, (size_t)len) == 0) ? MZ_TRUE
                                                                  : MZ_FALSE;
}

/**
 * @brief la_sr_comp_t's begin: a new raw deflate stream.
 * @param ctx The tz_t.
 * @return 0, or -1 when tdefl refused.
 */
static int tz_begin(void *ctx)
{
    tz_t *z = (tz_t *)ctx;
    const tdefl_status st = tdefl_init(z->d, tz_out, z,
                                       LA_DEFLATE_PROBES
                                           | TDEFL_GREEDY_PARSING_FLAG);
    return (st == TDEFL_STATUS_OKAY) ? 0 : -1;
}

/**
 * @brief la_sr_comp_t's run: @p n bytes into the stream.
 * @param ctx the tz_t
 * @param in the bytes; NULL when @p n is 0
 * @param n how many
 * @param last true to finish the stream after them
 * @param put takes the compressed bytes
 * @param put_ctx passed to @p put
 * @return 0, or -1 when tdefl or the sink failed.
 */
static int tz_run(void *ctx, const uint8_t *in, size_t n, bool last,
                  la_sr_put_fn put, void *put_ctx)
{
    tz_t *z = (tz_t *)ctx;
    z->put = put;
    z->put_ctx = put_ctx;
    const tdefl_status st = tdefl_compress_buffer(
        z->d, in, n, last ? TDEFL_FINISH : TDEFL_NO_FLUSH);
    return (st == TDEFL_STATUS_OKAY || st == TDEFL_STATUS_DONE) ? 0 : -1;
}

/**
 * @brief The board's name for the sidecar.
 * @param board LINK_ID_HARDWARE.
 * @return The name, or "?".
 */
static const char *board_name(uint16_t board)
{
    if (board == (uint16_t)OUTBIND_BOARD_PICO_HEADER) {
        return la_board_module.name;
    }
    if (board == (uint16_t)OUTBIND_BOARD_RBMOD) {
        return la_board_rbmod.name;
    }
    return "?";
}

/**
 * @brief The save: the buffers it writes with, the card's lock, the files.
 * @return What it came to; FM_ERR_TOO_BIG for no memory.
 */
static fm_err_t run_save(void)
{
    la_save_t *s = &s_job.save;
    const bool edge = s->cap.fmt == LA_SR_FMT_EDGE
                      || s->cap.fmt == LA_SR_FMT_WIDE;
    const uint32_t caps = MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT;
    const size_t scratch_n = edge ? (size_t)s->cap.count : 0u;
    la_sr_edge_t *scratch = (scratch_n != 0u)
        ? heap_caps_malloc(scratch_n * sizeof(la_sr_edge_t), caps) : NULL;
    uint8_t *chunk = heap_caps_malloc(FM_CHUNK, MALLOC_CAP_INTERNAL
                                                    | MALLOC_CAP_DMA
                                                    | MALLOC_CAP_8BIT);
    tdefl_compressor *d = heap_caps_malloc(sizeof(*d), caps);
    la_sr_t *w = heap_caps_malloc(sizeof(*w), caps);
    fm_err_t e = FM_ERR_TOO_BIG;
    if (chunk != NULL && d != NULL && w != NULL
        && (scratch_n == 0u || scratch != NULL)) {
        tz_t z = { .d = d, .put = NULL, .put_ctx = NULL };
        const la_sr_comp_t comp = { tz_begin, tz_run, &z };
        s->scratch = scratch;
        s->scratch_n = scratch_n;
        s->chunk = chunk;
        s->chunk_size = FM_CHUNK;
        s->comp = &comp;
        s->w = w;
        s->io = panel_files_card();
        e = FM_ERR_BUSY;
        if (panel_files_lock(LA_SAVE_LOCK_MS)) {
            (void)storage_check();
            const int64_t t0 = esp_timer_get_time();
            e = la_save_run(s, &s_job.out);
            panel_files_unlock(e == FM_OK);
            ESP_LOGI(TAG, "la save: %s in %lldms: %d, archive %s; lasave "
                          "stack %uB unused",
                     (e == FM_OK) ? s_job.out.sr : "nothing",
                     (long long)((esp_timer_get_time() - t0) / 1000),
                     (int)e, la_sr_err_name(s_job.out.sr_err),
                     (unsigned)uxTaskGetStackHighWaterMark(NULL));
        }
    } else {
        ESP_LOGW(TAG, "la save: no memory for its buffers");
    }
    heap_caps_free(scratch);
    heap_caps_free(chunk);
    heap_caps_free(d);
    heap_caps_free(w);
    return e;
}

/**
 * @brief The task: one save, then gone.
 * @param arg Unused.
 */
static void la_save_task(void *arg)
{
    (void)arg;
    const fm_err_t e = run_save();
    if (s_job.console) {
        if (e == FM_OK) {
            LA_SAY("la saved %s bytes=%" PRIu64 " samples=%" PRIu64
                   " rate=%" PRIu64 "Hz crc=ok\n", s_job.out.sr,
                   s_job.out.bytes, s_job.out.info.samples,
                   s_job.out.info.samplerate_hz);
        } else {
            LA_SAY("la get: not saved, card answer %d\n", (int)e);
        }
    }
    atomic_store(&s_saved, (int)e + 1);
    vTaskDelete(NULL);
}

/* ------------------------------------------------------- the commands */

/** @brief The fetch's buffer goes. */
static void buf_free(void)
{
    heap_caps_free(s_buf);
    s_buf = NULL;
}

/**
 * @brief A save that ends without files.
 * @param why An iomcu_why_t.
 * @param line The console's words.
 */
static void save_failed(uint8_t why, const char *line)
{
    s_save = (uint8_t)IOMCU_SAVE_FAILED;
    s_why = why;
    buf_free();
    if (s_console) {
        LA_SAY("la get: %s\n", line);
    }
    ESP_LOGW(TAG, "la save: %s", line);
}

/** @brief SAVE TO CARD, or `la get`: the fetch begins. */
static void save_begin(void)
{
    if (s_save == IOMCU_SAVE_FETCH || s_save == IOMCU_SAVE_WAIT
        || s_save == IOMCU_SAVE_WRITE) {
        if (s_console) {
            LA_SAY("la get: refused, a save runs\n");
        }
        return;
    }
    const fm_io_t *io = panel_files_card();
    if (io == NULL || !io->mounted(io->ctx)) {
        save_failed((uint8_t)IOMCU_WHY_NO_CARD, "refused, the card is "
                                                "missing");
        return;
    }
    if (!s_ctl_ok || s_ctl.state != LINK_LA_DONE) {
        save_failed((uint8_t)IOMCU_WHY_NOTHING, "refused, no capture is "
                                                "held");
        return;
    }
    s_buf = heap_caps_malloc(s_ctl.bytes != 0u ? s_ctl.bytes : 1u,
                             MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (s_buf == NULL) {
        save_failed((uint8_t)IOMCU_WHY_MEMORY, "refused, no memory");
        return;
    }
    if (!la_get_begin(&s_get, &s_ctl, s_buf,
                      s_ctl.bytes != 0u ? s_ctl.bytes : 1u)) {
        save_failed((uint8_t)IOMCU_WHY_NOTHING, la_get_why(&s_get));
        return;
    }
    s_save = (uint8_t)IOMCU_SAVE_FETCH;
    s_why = (uint8_t)IOMCU_WHY_NONE;
    s_said = 0u;
    if (s_console) {
        LA_SAY("la get: %u blocks\n", (unsigned)s_get.f.ctl.blocks);
    }
}

/** @brief The fetch is whole: the task "lasave" takes the buffer. */
static void save_hand_over(void)
{
    memset(&s_job, 0, sizeof(s_job));
    s_job.get = s_get;
    s_job.console = s_console;
    la_save_t *s = &s_job.save;
    if (!la_get_cap(&s_job.get, &s->cap)) {
        save_failed((uint8_t)IOMCU_WHY_FETCH, "the capture's layout is not "
                                              "known");
        return;
    }
    const la_ctl_t *c = &s_get.f.ctl;
    s->board = board_name(s_la_board);
    s->iomcu = s_iomcu;
    s->trig = (c->trig == LINK_LA_NO_TRIG) ? LA_SAVE_NO_TRIG : c->trig;
    s->end = la_get_end_word(c->end);
    s->overflow = (c->flags & LINK_LC_F_OVERFLOW) != 0u;
    s->crc = c->crc;
    s->blocks = s_get.f.blocks_read;
    s->refetched = s_get.f.blocks_read - c->blocks;
    s->links_lost = s_get.waits;
    s->mtime = (int64_t)time(NULL);
    atomic_store(&s_saved, 0);
    s_save = (uint8_t)IOMCU_SAVE_WRITE;
    if (xTaskCreatePinnedToCore(la_save_task, "lasave", LA_SAVE_STACK, NULL,
                                LA_SAVE_PRIO, NULL, LA_SAVE_CORE) != pdPASS) {
        save_failed((uint8_t)IOMCU_WHY_MEMORY, "no internal RAM for its "
                                               "task");
    }
}

/**
 * @brief An fm_err_t as the screen's reason.
 * @param e The card's answer.
 * @return An iomcu_why_t.
 */
static uint8_t why_of(fm_err_t e)
{
    switch (e) {
    case FM_ERR_NO_CARD: return (uint8_t)IOMCU_WHY_NO_CARD;
    case FM_ERR_FULL:    return (uint8_t)IOMCU_WHY_FULL;
    case FM_ERR_TOO_BIG: return (uint8_t)IOMCU_WHY_MEMORY;
    default:             return (uint8_t)IOMCU_WHY_CARD;
    }
}

/**
 * @brief One pass of the save, on the control task: up to LA_SLICE_MS (15ms)
 *        of the fetch, plus the exchange under way when the time passes, or
 *        the save task's end taken.
 * @param link_up true while the IOmcu answers
 */
static void save_step(bool link_up)
{
    if (s_save == IOMCU_SAVE_WRITE) {
        const int done = atomic_load(&s_saved);
        if (done != 0) {
            const fm_err_t e = (fm_err_t)(done - 1);
            s_number = (uint16_t)s_job.out.number;
            s_save = (e == FM_OK) ? (uint8_t)IOMCU_SAVE_DONE
                                  : (uint8_t)IOMCU_SAVE_FAILED;
            s_why = (e == FM_OK) ? (uint8_t)IOMCU_WHY_NONE : why_of(e);
            buf_free();
        }
        return;
    }
    if (s_save != IOMCU_SAVE_FETCH && s_save != IOMCU_SAVE_WAIT) {
        return;
    }
    const uint32_t began = now_ms();
    la_get_state_t st = s_get.state;
    do {
        const la_get_in_t in = {
            .link_up = link_up,
            .armed = arming_link_needed(&s_arm, outputs_armed(&s_out)),
            .now_ms = now_ms(),
        };
        st = la_get_step(&s_get, &k_t, &in, 1u);
    } while (st == LA_GET_RUN && (uint32_t)(now_ms() - began) < LA_SLICE_MS);
    switch (st) {
    case LA_GET_RUN:
        s_save = (uint8_t)IOMCU_SAVE_FETCH;
        if (s_console && la_get_blocks(&s_get) >= s_said + 200u) {
            s_said = la_get_blocks(&s_get);
            LA_SAY("la get: %u/%u\n", (unsigned)s_said,
                   (unsigned)s_get.f.ctl.blocks);
        }
        break;
    case LA_GET_WAIT:
        s_save = (uint8_t)IOMCU_SAVE_WAIT;
        break;
    case LA_GET_DONE:
        save_hand_over();
        break;
    case LA_GET_FAILED:
    default:
        save_failed(s_get.end == LA_GET_LINK    ? (uint8_t)IOMCU_WHY_LINK
                    : s_get.end == LA_GET_FETCH ? (uint8_t)IOMCU_WHY_FETCH
                                                : (uint8_t)IOMCU_WHY_STOPPED,
                    la_get_why(&s_get));
        break;
    }
}

/**
 * @brief ARM: one pin, the trigger on its first edge, the console's other
 *        defaults; a fetch under way stops first.
 * @param cmd The command.
 */
static void arm(const iomcu_cmd_t *cmd)
{
    if (s_save == IOMCU_SAVE_FETCH || s_save == IOMCU_SAVE_WAIT) {
        la_get_stop(&s_get);
        save_failed((uint8_t)IOMCU_WHY_STOPPED, "stopped by ARM");
    }
    la_req_t r;
    la_req_default(&r);
    r.pins[0] = cmd->pin;
    r.pin_count = 1u;
    r.mode = cmd->raw ? LA_MODE_RAW : LA_MODE_EDGE;
    r.rate_hz = 1000000u;
    const la_link_t got = la_xfer_command(&k_t, LINK_LA_OP_ARM,
                                          (uint16_t)(s_ctl.seq + 1u), &r);
    ESP_LOGI(TAG, "la arm: GPIO %u, %s: %s", (unsigned)cmd->pin,
             cmd->raw ? "raw 1MHz" : "edge",
             got == LA_LINK_OK ? "sent" : "not taken");
}

void panel_la_pass(bool link_up)
{
    la_ask_t ask;
    snap_lock();
    ask = s_ask;
    snap_unlock();
    if (ask.gen != s_ask_taken) {
        s_ask_taken = ask.gen;
        if (!link_up || !panel_la_image()) {
            ESP_LOGW(TAG, "la: command %d dropped, the LA image does not "
                          "answer", (int)ask.cmd.op);
        } else if (ask.cmd.op == IOMCU_CMD_ARM) {
            arm(&ask.cmd);
        } else if (ask.cmd.op == IOMCU_CMD_STOP) {
            (void)la_xfer_command(&k_t, LINK_LA_OP_STOP,
                                  (uint16_t)(s_ctl.seq + 1u), NULL);
        } else if (ask.cmd.op == IOMCU_CMD_SAVE) {
            s_console = ask.console;
            save_begin();
        }
    }
    save_step(link_up && panel_la_image());
    publish();
}

/* ------------------------------------------------------- the render side */

/**
 * @brief The board's LA pins, GPIO order, into the view.
 * @param v The view.
 * @param board LINK_ID_HARDWARE.
 */
static void view_pins(iomcu_view_t *v, uint16_t board)
{
    const la_board_t *b = (board == (uint16_t)OUTBIND_BOARD_RBMOD)
                              ? &la_board_rbmod
                          : (board == (uint16_t)OUTBIND_BOARD_PICO_HEADER)
                              ? &la_board_module : NULL;
    v->pin_count = 0u;
    for (uint8_t g = 0u; b != NULL && g < b->gpio_count
                         && v->pin_count < IOMCU_PINS_MAX; ++g) {
        if (b->cls[g] == (uint8_t)LA_PIN_FREE) {
            v->pins[v->pin_count++] = g;
        }
    }
}

void panel_la_frame(bool link_up, bool arming)
{
    la_pub_t p;
    snap_lock();
    p = s_pub;
    snap_unlock();
    const uint16_t board = ui_board();
    iomcu_view_t v;
    memset(&v, 0, sizeof(v));
    v.link_up = link_up;
    v.la_image = link_up && panel_la_image();
    v.la_carried = panel_cu_carries(board, true);
    v.normal_carried = panel_cu_carries(board, false);
    v.switching = panel_cu_busy();
    v.arming = arming;
    v.carrier = (uint8_t)board_ask_row();
    v.carrier_ready = board_ask_ready();
    if (v.la_image && p.ctl_ok) {
        v.state = (uint8_t)p.ctl.state;
        v.format = (uint8_t)p.ctl.format;
        v.end = (uint8_t)p.ctl.end;
        v.ref = (uint8_t)p.ctl.ref;
        v.count = p.ctl.count;
        v.trig = p.ctl.trig;
    } else {
        v.trig = LINK_LA_NO_TRIG;
    }
    v.save = p.save;
    v.why = p.why;
    v.number = p.number;
    v.blocks = p.blocks;
    v.blocks_total = p.total;
    view_pins(&v, board);
    iomcu_screen_set_view(&v);

    iomcu_cmd_t c;
    if (!iomcu_screen_take(&c)) {
        return;
    }
    if (c.op == IOMCU_CMD_CARRIER) {
        board_ask_again();
        return;
    }
    if (c.op == IOMCU_CMD_INSTALL || c.op == IOMCU_CMD_NORMAL) {
        panel_cu_switch(c.op == IOMCU_CMD_INSTALL);
        return;
    }
    snap_lock();
    s_ask.cmd = c;
    s_ask.console = false;
    ++s_ask.gen;
    snap_unlock();
}

void panel_la_console_get(void)
{
    snap_lock();
    s_ask.cmd.op = IOMCU_CMD_SAVE;
    s_ask.console = true;
    ++s_ask.gen;
    snap_unlock();
}
