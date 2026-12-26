/**
 * @file wifi_access.c
 * @brief The panel's Wi-Fi over esp_wifi, esp_http_server, esp_http_client
 *        and a UDP (user datagram protocol) socket for the mDNS name.
 *
 * The radio under esp_wifi is the board's ESP32-C6 on SDIO, brought up by
 * c6_link.h, whose link Bluetooth LE shares.
 *
 * Three tasks touch the session: the UI loop (start, close, tick), the event
 * loop (what the radio reports) and the HTTP server (requests).  Everything
 * they share is under one mutex, held for copies and counters only, never
 * across a socket or a card read.  A fourth task, the worker, owns bringing
 * the radio up and down: it compares what the session wants with what runs
 * and acts, so a stop that waits for a download to end never waits on the
 * UI loop.  A fifth, the fetch task, runs one job's requests to GitHub
 * (wa_fetch.h) and ends with it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_access.h"

#include <errno.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

#include "esp_crt_bundle.h"
#include "esp_event.h"
#include "esp_http_client.h"
#include "esp_http_server.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "c6_link.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "nvs.h"
#include "storage.h"
#include "wa_mdns.h"
#include "wa_page.h"
#include "wa_send.h"
#include "wifi_dns.h"
#include "wifi_ntp.h"
#include "wifi_req.h"
#include "wifi_sig.h"
#include "wifi_sock.h"
#include "wa_text.h"
#include "wa_walk.h"
#include "wall_clock.h"
#include "wifi_access_int.h"
#include "wifi_files.h"
#include "wifi_http.h"
#include "wifi_zip.h"

static const char *TAG = "wifi";  /**< ESP-IDF log tag. */

#define NVS_NS        "wifi"  /**< The NVS namespace of the kept settings. */
#define NVS_AP_PASS   "ap_pass"   /**< HOTSPOT PASSWORD; no key: RANDOM */
#define NVS_WEB_CODE  "web_code"  /**< ACCESS CODE; no key: RANDOM */
/** @brief Stack of the wifi_ctl task, in bytes, from internal RAM. The
 *  deepest call chain, the radio stop down to snprintf(), is 3744 bytes;
 *  6912 leaves 2144 above tools/stack_check.py's 1024-byte margin. */
#define WORKER_STACK  6912u
#define MDNS_STACK    4096u  /**< Stack of the mDNS task, bytes. */
#define HTTPD_STACK   8192u  /**< Stack of the page server's task, bytes. */
/** @brief A receive or a send of the page's server waits this long at a
 *         time, s: esp_http_server's own default (HTTPD_DEFAULT_CONFIG()),
 *         written out.  A request whose client goes quiet for it ends. */
#define HTTPD_WAIT_S  5u
/** @brief Waits of HTTPD_WAIT_S an upload rides out: 30s quiet. */
#define UPLOAD_WAITS  6u
/**
 * @brief Below the UI loop's priority would starve the page; above it a ZIP
 *        download would starve the frame.  Equal shares the core by time
 *        slice.
 */
#define NET_PRIORITY  1u
#define WORKER_PRIO   2u  /**< Priority of the wifi_ctl task. */
/**
 * @brief Core 0, with the UI: core 1 runs the control task, which owns STOP
 *        and the heartbeat, and nothing of the radio's goes there.
 */
#define NET_CORE      0
#define IO_CHUNK      4096u  /**< Bytes of one transfer buffer. */
#define SCAN_READ     24u  /**< Scan results asked of the driver at most. */
/**
 * @brief The fetch task: TLS (transport layer security) needs the stack of
 *        the page's server, which never runs beside it.
 */
#define FETCH_STACK   8192u
/** @brief The radio goes off after this much, task ended or not, ms.  A
 *         connection ends with the radio; a name lookup only when lwIP
 *         gives up on it, up to about 7s a DNS server, and the radio does
 *         not wait for that (wa_fetch_start_gate()). */
#define FETCH_GRACE_MS 1500u
/** @brief How long the worker waits for the event loop to pass the radio's
 *         last events at its stop (drain()), ms. */
#define DRAIN_MS       2000u

/** @brief The worker's marker in the default event loop (drain()). */
ESP_EVENT_DEFINE_BASE(WA_DRAIN_EVENT);

/**
 * @brief The service's state: the fields under the lock, those set once, the
 *        worker's and the fetch task's.
 */
static struct {
    SemaphoreHandle_t lock;  /**< Guards the fields marked under the lock. */

    /* Under the lock. */
    wa_t            w;  /**< The session. */
    wa_conf_t       conf;  /**< The kept settings. */
    wa_pending_t    pend;         /**< the settings' writes owed to NVS */
    wa_scan_t       scan;  /**< The last scan's result. */
    bool            scanned;  /**< Whether a scan has run. */
    fw_upload_t     up;  /**< The upload being received or staged. */
    /** @brief Whether the installer holds the staged image. */
    bool            taken;
    fw_offer_t      offer;  /**< The offer the staged image makes. */
    uint32_t        gen;          /**< sessions started */
    wa_fetch_t      f;            /**< the job asking GitHub */
    wa_fetch_t      f_own;        /**< the panel's job a DEVICE job replaced */
    struct {
        uint32_t     gen;         /**< the job's, wa_fetch_t.gen */
        wa_job_t     job;  /**< What the job fetches. */
        wa_channel_t channel;     /**< CHECK's */
        fw_version_t want;  /**< The release a DOWNLOAD wants. */
        uint32_t     start_ms;  /**< When the job started, ms. */
        char         name[WIFI_DEV_NAME_MAX]; /**< DEVICE: the file */
        uint32_t     cap;         /**< DEVICE: its most bytes */
    } job;                        /**< what the fetch task runs */
    /** @brief DEVICE: the next job's file and cap, set by its start only
     *         (wa_fetch_start_req()). */
    wa_dev_req_t    dev;
    uint8_t        *dev_buf;      /**< DEVICE: a file fetched, not taken */
    uint32_t        dev_bytes;    /**< its length */
    fw_sig_t        dev_sig;      /**< the verdict on its .sig */
    uint32_t        dev_gen;      /**< the job that fetched it */

    /* Set once. */
    /** @brief The name of the access point and the page. */
    char            name[WA_NAME_MAX];
    uint32_t        slot;  /**< The largest image taken, bytes. */
    fw_image_info_t running;  /**< The build that runs. */
    bool            running_ok;   /**< running.version parsed */
    TaskHandle_t    worker;  /**< The wifi_ctl task. */

    /* The worker's. */
    /**
     * @brief Whether the network interface layer and the event loop are up.
     */
    bool            net_ready;
    bool            radio_up;  /**< Whether the radio is up. */
    bool            held;         /**< up past its session for the clock */
    /** @brief The session number the radio was brought up for. */
    uint32_t        up_gen;
    wa_mode_t       up_mode;  /**< The mode the radio was brought up in. */
    esp_netif_t    *netif;  /**< The station or access point interface. */
    httpd_handle_t  httpd;  /**< The page server. */
    atomic_bool     mdns_alive;  /**< Whether the mDNS task runs. */
    wa_mdns_tries_t mdns_tries;  /**< The mDNS task's start attempts. */
    uint8_t         ip[4];  /**< The IPv4 address the page is served on. */

    atomic_bool     abort;        /**< requests under way end now */
    atomic_bool     mdns_run;  /**< Whether the mDNS task is to run. */
    atomic_bool     down;  /**< Whether the radio is wholly off. */
    /**
     * @brief The session wants the radio: written under the lock, by a start
     *        and by the worker as it reads the session, so wifi_access_down()
     *        never sees a start that has not reached the radio as a radio
     *        off.
     */
    atomic_bool     asked;
    atomic_bool     unlinger;     /**< wifi_access_end_linger() asked: the
                                       worker ends the session's linger */
    atomic_bool     de;  /**< Whether the page is in German. */
    SemaphoreHandle_t drained;    /**< the event loop passed the marker */

    /**
     * @brief The fetch task's.  fetch_alive from its creation to its last
     *        touch of anything shared, which can be past the radio's end;
     *        fetch_stop asks it to end, and only a new job, never started
     *        while it lives, clears it.
     */
    atomic_bool     fetch_alive;
    atomic_bool     fetch_stop;  /**< Asks the fetch task to end. */
    fw_upload_t     fup;          /**< its image, until staged */
} s;  /**< The service's state. */

/**
 * @brief The server's buffers, in PSRAM (pseudo-static random-access memory)
 *        and taken once: the server runs one request at a time, and internal
 *        RAM is what the display and the radio are short of.  The mDNS task
 *        has its own.
 */
typedef struct {
    wa_out_t        out;  /**< The response writer. */
    char            text[512];  /**< The text of an upload's answer. */
    /** @brief The transfer buffer of a page or file request. */
    uint8_t         io[IO_CHUNK];
    /** @brief A file's Content-Disposition value. */
    char            disp[WA_NAME_BYTES * 3u + 64u];
    /** @brief A response head. */
    char            head[WA_NAME_BYTES * 3u + 64u + 192u];
    char            path[WA_PATH_MAX + 1u];  /**< A decoded path. */
    wifi_req_bufs_t req;          /**< a request's headers for the guard */
    /** @brief The Cookie header, whole up to the server's header limit. */
    char            cookie[CONFIG_HTTPD_MAX_REQ_HDR_LEN + 1];
    wa_send_t       snd;  /**< The state of a file send. */
    uint8_t         mdns_q[WA_MDNS_MAX];  /**< An mDNS query. */
    uint8_t         mdns_out[WA_MDNS_MAX];  /**< An mDNS answer. */
    /* The fetch task's. */
    /** @brief The fetch task's request URL. */
    char            url[FW_REL_URL_MAX + 1u];
    /** @brief The Location header of its answer. */
    char            loc[FW_REL_URL_MAX + 1u];
    uint8_t         fio[IO_CHUNK];  /**< The fetch task's transfer buffer. */
    /** @brief The release's checksums file. */
    char            sums[FW_REL_SUMS_MAX];
} bufs_t;

static bufs_t *b;  /**< The server's buffers, taken once. */

/**
 * @brief Milliseconds since boot, truncated to 32 bits.
 * @return the time in ms; wraps after 49.7 days
 */
static uint32_t ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

/** @brief Take the lock. */
static void lock(void)   { xSemaphoreTake(s.lock, portMAX_DELAY); }
/** @brief Give the lock back. */
static void unlock(void) { xSemaphoreGive(s.lock); }

/** @brief Wake the worker task. */
static void poke(void)
{
    if (s.worker != NULL) {
        xTaskNotifyGive(s.worker);
    }
}

/**
 * @brief The random source for wa_start(): the hardware generator.
 * @param ctx unused
 * @return 32 random bits
 */
static uint32_t rand32(void *ctx)
{
    (void)ctx;
    return esp_random();
}

/* ------------------------------------------------------------ the store */

/**
 * @brief wa_store_t's load hook: read the kept settings from NVS.
 * @param ctx unused
 * @param out receives the settings; a key that is not kept leaves its default:
 *        the access code on, no home network, both passwords RANDOM
 * @return true when the namespace opened; false when nothing is kept, with @p
 *         out untouched
 */
static bool nvs_conf_load(void *ctx, wa_conf_t *out)
{
    (void)ctx;
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) {
        return false;
    }
    wa_conf_defaults(out);
    uint8_t code = 1u;
    if (nvs_get_u8(h, "code", &code) == ESP_OK) {
        out->code_on = (code != 0u);
    }
    size_t sl = sizeof(out->ssid), pl = sizeof(out->pass);
    if (nvs_get_str(h, "ssid", out->ssid, &sl) == ESP_OK
        && nvs_get_str(h, "pass", out->pass, &pl) == ESP_OK) {
        out->have_net = true;
    } else {
        out->ssid[0] = out->pass[0] = '\0';
    }
    /* A key not there, as on a panel from a build without them, is RANDOM. */
    size_t al = sizeof(out->ap_pass), cl = sizeof(out->web_code);
    if (nvs_get_str(h, NVS_AP_PASS, out->ap_pass, &al) != ESP_OK) {
        out->ap_pass[0] = '\0';
    }
    if (nvs_get_str(h, NVS_WEB_CODE, out->web_code, &cl) != ESP_OK) {
        out->web_code[0] = '\0';
    }
    nvs_close(h);
    return true;
}

/**
 * @brief A kept value into the store, its key gone for RANDOM.
 * @param h     The open store.
 * @param key   Its key.
 * @param value The value, "" for RANDOM.
 * @return true when written
 */
static bool nvs_kept_save(nvs_handle_t h, const char *key, const char *value)
{
    if (value[0] != '\0') {
        return nvs_set_str(h, key, value) == ESP_OK;
    }
    const esp_err_t e = nvs_erase_key(h, key);
    return e == ESP_OK || e == ESP_ERR_NVS_NOT_FOUND;
}

/**
 * @brief wa_store_t's save hook: write the kept settings to NVS and commit
 *        them.  Without a home network its two keys are erased.
 * @param ctx unused
 * @param c the settings
 * @return true when every key was written and committed; after a failure the
 *         store can hold a part of them
 */
static bool nvs_conf_save(void *ctx, const wa_conf_t *c)
{
    (void)ctx;
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    bool ok = nvs_set_u8(h, "code", c->code_on ? 1u : 0u) == ESP_OK;
    if (c->have_net) {
        ok = ok && nvs_set_str(h, "ssid", c->ssid) == ESP_OK
             && nvs_set_str(h, "pass", c->pass) == ESP_OK;
    } else {
        const esp_err_t a = nvs_erase_key(h, "ssid");
        const esp_err_t b = nvs_erase_key(h, "pass");
        ok = ok && (a == ESP_OK || a == ESP_ERR_NVS_NOT_FOUND)
             && (b == ESP_OK || b == ESP_ERR_NVS_NOT_FOUND);
    }
    ok = nvs_kept_save(h, NVS_AP_PASS, c->ap_pass) && ok;
    ok = nvs_kept_save(h, NVS_WEB_CODE, c->web_code) && ok;
    ok = ok && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

/**
 * @brief wa_store_t's erase hook: erase the NVS namespace and commit.
 * @param ctx unused
 * @return true when it was erased and committed
 */
static bool nvs_conf_erase(void *ctx)
{
    (void)ctx;
    nvs_handle_t h;
    if (nvs_open(NVS_NS, NVS_READWRITE, &h) != ESP_OK) {
        return false;
    }
    const bool ok = nvs_erase_all(h) == ESP_OK && nvs_commit(h) == ESP_OK;
    nvs_close(h);
    return ok;
}

/** @brief The settings store, in NVS. */
static const wa_store_t k_store = {
    nvs_conf_load, nvs_conf_save, nvs_conf_erase, NULL,
};

/* ------------------------------------------------------------- the card */

/**
 * @brief Write the full path of @p rel under the mount point into @p out.
 * @param out receives the terminated path
 * @param cap its size in bytes
 * @param rel the path from the card's root, without a leading "/"; "" is the
 *        root
 * @return the path's length; 0 when it does not fit @p cap
 */
static size_t card_path(char *out, size_t cap, const char *rel)
{
    const int n = snprintf(out, cap, "%s%s%s", STORAGE_MOUNT_POINT,
                           (rel[0] != '\0') ? "/" : "", rel);
    return (n < 0 || (size_t)n >= cap) ? 0u : (size_t)n;
}

/**
 * @brief wa_fs_t.stopped(): a request under way ends now (s.abort).
 * @param ctx  unused
 * @return true once the radio is going down or held
 */
static bool card_stopped(void *ctx)
{
    (void)ctx;
    return atomic_load(&s.abort);
}

/**
 * @brief wa_fs_t's opendir hook: open a folder of the card, under a hold.
 * @param ctx unused
 * @param path the folder, a path from the card's root
 * @return the folder, for card_readdir() and card_closedir(); NULL when it
 *         does not open, the path is too long or the walk is stopped
 */
static void *card_opendir(void *ctx, const char *path)
{
    if (card_stopped(ctx)) {
        return NULL;
    }
    char full[sizeof(STORAGE_MOUNT_POINT) + WA_PATH_MAX + 2u];
    return (card_path(full, sizeof(full), path) > 0u)
           ? storage_dir_open(full) : NULL;
}

/**
 * @brief wa_fs_t's readdir hook: the next entry of a folder.
 * @param ctx unused
 * @param dir the folder card_opendir() returned
 * @param out receives the entry's name, kind, size in bytes and time; zeroed
 *        when there is none
 * @return 1 with an entry, 0 at the end, -1 on an error
 */
static int card_readdir(void *ctx, void *dir, wa_dirent_t *out)
{
    (void)ctx;
    storage_stat_t st;
    memset(out, 0, sizeof(*out));
    const int r = storage_dir_read(dir, out->name, sizeof(out->name), &st);
    if (r == 1) {
        out->dir = st.is_dir;
        out->size = st.size;
        out->mtime = st.mtime;
    }
    return r;
}

/**
 * @brief wa_fs_t's closedir hook: close the folder and give its hold back.
 * @param ctx unused
 * @param dir the folder card_opendir() returned
 */
static void card_closedir(void *ctx, void *dir)
{
    (void)ctx;
    storage_dir_close(dir);
}

/**
 * @brief wa_fs_t.open(): a file of the card, read-only, under a hold.  A
 *        failure is logged with its errno.
 * @param ctx   unused
 * @param path  the path from the card's root
 * @return the file, or NULL
 */
static void *card_open(void *ctx, const char *path)
{
    (void)ctx;
    char full[sizeof(STORAGE_MOUNT_POINT) + WA_PATH_MAX + 2u];
    if (card_path(full, sizeof(full), path) == 0u || !storage_hold()) {
        return NULL;
    }
    const int fd = open(full, O_RDONLY);
    if (fd < 0) {
        ESP_LOGW(TAG, "card: open of %s failed, errno %d", path, errno);
        storage_release();
        return NULL;
    }
    return (void *)(intptr_t)(fd + 1);
}

/**
 * @brief wa_fs_t.read(): the next bytes of a file.  A failure is logged
 *        with its errno.
 * @param ctx   unused
 * @param file  the file
 * @param dst   where they go
 * @param len   how many at most
 * @return the bytes read, 0 at the file's end, -1 on a failure
 */
static int32_t card_read(void *ctx, void *file, uint8_t *dst, uint32_t len)
{
    (void)ctx;
    const ssize_t n = read((int)(intptr_t)file - 1, dst, len);
    if (n < 0) {
        ESP_LOGW(TAG, "card: read of %luB failed, errno %d",
                 (unsigned long)len, errno);
    }
    return (n < 0) ? -1 : (int32_t)n;
}

/**
 * @brief wa_fs_t's close hook: close the file and give its hold back.
 * @param ctx unused
 * @param file the handle card_open() returned, the file descriptor + 1
 */
static void card_close(void *ctx, void *file)
{
    (void)ctx;
    (void)close((int)(intptr_t)file - 1);
    storage_release();
}

/** @brief The file API's view of the card. */
static const wa_fs_t k_card = {
    card_opendir, card_readdir, card_closedir,
    card_open, card_read, card_close, NULL, card_stopped,
};

/* ------------------------------------------------------------- the page */

/**
 * @brief Count a request as under way, so the idle time-out waits for it.
 * @return true when it was counted, matched by one req_end(); false while the
 *         page is not served, with nothing counted
 */
static bool req_begin(void)
{
    lock();
    const bool serving = wa_serving(&s.w);
    if (serving) {
        wa_request_begin(&s.w, ms());
    }
    unlock();
    return serving;
}

/** @brief End a request counted by req_begin(). */
static void req_end(void)
{
    lock();
    wa_request_end(&s.w, ms());
    unlock();
}

/**
 * @brief wifi_req_guard() before anything else of a handler's.
 * @param r     the request
 * @param kind  what it is
 * @param e     takes the handler's return on a refusal
 * @return true when the request may be answered
 */
static bool req_guard(httpd_req_t *r, wa_req_kind_t kind, esp_err_t *e)
{
    return wifi_req_guard(r, kind, s.name, &b->req, e);
}

/**
 * @brief The access code check, the cookie's.  A wrong value counts like a
 *        typed one, once: wa_code_check_cookie().
 *
 * The Cookie header is read whole, up to the server's header limit
 * (CONFIG_HTTPD_MAX_REQ_HDR_LEN): at 192.168.4.1 it carries the cookies of
 * every gadget at that address, the panel's among them.
 * @param r      the request
 * @param force  check the code also while ACCESS CODE is off
 * @return the check's verdict
 */
static wa_code_t req_code(httpd_req_t *r, bool force)
{
    char given[WA_PASS_MAX + 2u];
    given[0] = '\0';
    const char *hdr = wifi_req_hdr(r, "Cookie", b->cookie, sizeof(b->cookie));
    if (hdr != NULL
        && !wa_code_of_cookie(hdr, WA_COOKIE, given, sizeof(given))) {
        given[0] = '\0';
    }
    lock();
    const wa_code_t c = wa_code_check_cookie(&s.w, given,
                                             s.conf.code_on || force);
    unlock();
    return c;
}

/**
 * @brief Fill @p pi with the page's name, version, slot size, language and
 *        highlighting.
 * @param pi receives them; the texts are borrowed from the state
 */
static void page_info(wa_page_info_t *pi)
{
    pi->name = s.name;
    pi->version = s.running.version_text;
    pi->slot = s.slot;
    pi->de = atomic_load(&s.de);
    pi->hl = wifi_files_hl();
}

/* ------------------------------------------- lent to the file API */

/**
 * @brief Answers @p status with no body.
 * @param r       the request
 * @param status  the status line
 * @return what the send returned
 */
static esp_err_t refused(httpd_req_t *r, const char *status)
{
    httpd_resp_set_status(r, status);
    return httpd_resp_sendstr(r, "");
}

/**
 * @brief Answers 503: the page's server is closing.
 * @param r  the request
 * @return what the send returned
 */
static esp_err_t closed(httpd_req_t *r)
{
    return refused(r, "503 Service Unavailable");
}

wifi_page_go_t wifi_page_begin(httpd_req_t *r, wa_req_kind_t kind,
                               esp_err_t *e, wa_guard_t *guard)
{
    *guard = wifi_req_check(r, kind, s.name, &b->req);
    if (*guard != WA_GUARD_OK) {
        return WIFI_PAGE_REFUSED;
    }
    if (!req_begin()) {
        *e = closed(r);
        return WIFI_PAGE_DONE;
    }
    return (req_code(r, false) == WA_CODE_OK) ? WIFI_PAGE_ANSWER
                                              : WIFI_PAGE_NO_CODE;
}

wa_code_t wifi_page_code(httpd_req_t *r) { return req_code(r, true); }

void wifi_page_end(void) { req_end(); }

const atomic_bool *wifi_page_abort(void) { return &s.abort; }

wa_out_t *wifi_page_out(void) { return &b->out; }

void wifi_page_info(wa_page_info_t *pi) { page_info(pi); }

const wa_fs_t *wifi_page_card(void) { return &k_card; }

uint8_t *wifi_page_io(size_t *cap)
{
    *cap = sizeof(b->io);
    return b->io;
}

const char *wifi_page_name(void) { return s.name; }

void wifi_page_traffic(void)
{
    lock();
    wa_request_begin(&s.w, ms());
    wa_request_end(&s.w, ms());
    unlock();
}

/**
 * @brief wa_out_t's sink: send one chunk of the page.
 * @param ctx the request
 * @param data the bytes
 * @param n how many
 * @return true when it was sent; false once the radio goes off or the send
 *         fails
 */
static bool sink_chunk(void *ctx, const void *data, size_t n)
{
    if (atomic_load(&s.abort)) {
        return false;
    }
    return httpd_resp_send_chunk(ctx, data, (ssize_t)n) == ESP_OK;
}

/**
 * @brief Send the page: the access code form when @p code_form, with a
 *        wrong-code notice when @p wrong.
 * @param r the request
 * @param code_form true for the access code form, false for the page with the
 *        card's files
 * @param wrong true for the wrong-code notice; read with @p code_form only
 * @return ESP_OK when the page went out, else the error that closes the
 *         connection
 */
static esp_err_t send_page(httpd_req_t *r, bool code_form, bool wrong)
{
    httpd_resp_set_type(r, "text/html; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    wa_page_info_t pi;
    page_info(&pi);
    wa_out_init(&b->out, sink_chunk, r);
    if (code_form) {
        wa_page_code(&b->out, &pi, wrong);
    } else {
        wa_page_main(&b->out, &pi, &k_card);
    }
    if (!wa_out_flush(&b->out)) {
        return ESP_FAIL;
    }
    return httpd_resp_send_chunk(r, NULL, 0);
}

/**
 * @brief GET /: the page, or the access code form when the request carries no
 *        valid code.
 * @param r the request
 * @return ESP_OK when the answer went out, else the error that closes the
 *         connection
 */
static esp_err_t h_root(httpd_req_t *r)
{
    esp_err_t g = ESP_OK;
    if (!req_guard(r, WA_REQ_READ, &g)) {
        return g;
    }
    if (!req_begin()) {
        return closed(r);
    }
    const wa_code_t c = req_code(r, false);
    esp_err_t e;
    if (c == WA_CODE_CLOSED) {
        e = closed(r);
    } else {
        e = send_page(r, c != WA_CODE_OK, false);
    }
    req_end();
    return e;
}

/**
 * @brief POST of the access code: check it.  The right code answers 303 to /
 *        with the session cookie, a wrong one the form with its notice.
 * @param r the request; at most WA_CODE_BODY_MAX (200) bytes of its body are
 *        read
 * @return ESP_OK when the answer went out; ESP_FAIL when the body did not
 *         arrive
 */
static esp_err_t h_code(httpd_req_t *r)
{
    esp_err_t g = ESP_OK;
    if (!req_guard(r, WA_REQ_CODE, &g)) {
        return g;          /* no guess counted, no body read */
    }
    if (!req_begin()) {
        return closed(r);
    }
    char body[WA_CODE_BODY_MAX + 1u];
    size_t n = 0u;
    esp_err_t e = ESP_OK;
    while (n < (size_t)r->content_len && n < sizeof(body) - 1u) {
        const int got = httpd_req_recv(r, body + n, sizeof(body) - 1u - n);
        if (got <= 0) {
            e = ESP_FAIL;
            break;
        }
        n += (size_t)got;
    }
    body[n] = '\0';
    char given[WA_PASS_MAX + 2u];
    if (!wa_form_get(body, n, "code", given, sizeof(given))) {
        given[0] = '\0';
    }
    lock();
    const wa_code_t c = (e == ESP_OK) ? wa_code_check(&s.w, given, true)
                                      : WA_CODE_CLOSED;
    char value[WA_CODE_COOKIE_MAX + 1u];
    (void)wa_code_cookie(s.w.code, value, sizeof(value));
    unlock();
    char cookie[sizeof(WA_COOKIE "=; Path=/; HttpOnly; SameSite=Strict")
                + WA_CODE_COOKIE_MAX];
    snprintf(cookie, sizeof(cookie),
             WA_COOKIE "=%s; Path=/; HttpOnly; SameSite=Strict", value);
    if (e != ESP_OK) {
        req_end();
        return ESP_FAIL;
    }
    if (c == WA_CODE_OK) {
        httpd_resp_set_status(r, "303 See Other");
        httpd_resp_set_hdr(r, "Set-Cookie", cookie);
        httpd_resp_set_hdr(r, "Location", "/");
        e = httpd_resp_send(r, "", 0);
    } else if (c == WA_CODE_CLOSED) {
        e = closed(r);
    } else {
        e = send_page(r, true, true);
    }
    req_end();
    return e;
}

/**
 * @brief wa_out_t's sink: collect the upload answer's text in b->text.
 * @param ctx b->text, terminated
 * @param data the text to append
 * @param n its length in bytes
 * @return true when it was appended; false when it does not fit, with nothing
 *         appended
 */
static bool upload_text(void *ctx, const void *data, size_t n)
{
    char *t = ctx;
    const size_t have = strlen(t);
    if (have + n >= sizeof(b->text)) {
        return false;
    }
    memcpy(t + have, data, n);
    t[have + n] = '\0';
    return true;
}

/**
 * @brief Answer an upload with its result as text; @p cut closes the
 *        connection with the answer.
 * @param r the request
 * @param e the upload's result
 * @param info the image's version and the signature's verdict
 * @param same true when the image is the build that runs
 * @param cut true for a body that was not read: the connection closes
 * @return ESP_FAIL with @p cut, which closes the connection; else what the
 *         send returned
 */
static esp_err_t answer_upload(httpd_req_t *r, fw_err_t e,
                               const fw_image_info_t *info, bool same,
                               bool cut)
{
    b->text[0] = '\0';
    wa_out_init(&b->out, upload_text, b->text);
    wa_page_upload_result(&b->out, atomic_load(&s.de), e, info, same);
    (void)wa_out_flush(&b->out);
    httpd_resp_set_type(r, "text/plain; charset=utf-8");
    httpd_resp_set_hdr(r, "Cache-Control", "no-store");
    if (cut) {
        /* The body was not read: the connection goes with the answer. */
        httpd_resp_set_hdr(r, "Connection", "close");
    }
    const esp_err_t s_ = httpd_resp_sendstr(r, b->text);
    return cut ? ESP_FAIL : s_;
}

/**
 * @brief The upload: the body as sent, Content-Length bytes.  A size the
 *        receiver refuses is answered before a byte is read, and the
 *        connection closes with the answer.
 * @param r the request
 * @return ESP_OK when the answer went out; ESP_FAIL when the sender is gone or
 *         the connection closes with the answer, or without one for an upload
 *         the panel dropped while it arrived
 */
static esp_err_t h_update(httpd_req_t *r)
{
    esp_err_t g = ESP_OK;
    if (!req_guard(r, WA_REQ_UPLOAD, &g)) {
        return g;
    }
    if (!req_begin()) {
        return closed(r);
    }
    if (req_code(r, false) != WA_CODE_OK) {
        req_end();
        return refused(r, "403 Forbidden");
    }
    const uint32_t bytes = (r->content_len > UINT32_MAX)
                           ? UINT32_MAX : (uint32_t)r->content_len;
    static fw_image_info_t none;

    /* Every refusal the receiver makes on the size alone, before a byte
     * is stored or memory is taken. */
    lock();
    fw_err_t e = FW_OK;
    if (s.taken) {
        e = FW_ERR_BUSY;
    } else if (!fw_upload_busy(&s.up) && s.up.state != FW_UP_STAGED) {
        heap_caps_free(s.up.buf);
        s.up.buf = NULL;
        s.up.cap = 0u;
    }
    if (e == FW_OK) {
        e = fw_upload_begin(&s.up, bytes);   /* MEMORY when all else is */
    }
    unlock();
    if (e != FW_ERR_MEMORY) {
        req_end();
        return answer_upload(r, e, &none, false, true);
    }
    uint8_t *buf = heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
    lock();
    s.up.buf = buf;
    s.up.cap = (buf != NULL) ? bytes : 0u;
    e = fw_upload_begin(&s.up, bytes);
    unlock();
    if (e != FW_OK) {
        req_end();
        return answer_upload(r, e, &none, false, true);
    }

    uint32_t left = bytes;
    bool whole = true;
    unsigned waits = 0u;
    while (left > 0u) {
        if (atomic_load(&s.abort)) {
            whole = false;
            break;
        }
        const int got = httpd_req_recv(r, (char *)b->io,
                                       (left < IO_CHUNK) ? left : IO_CHUNK);
        if (got == HTTPD_SOCK_ERR_TIMEOUT && ++waits < UPLOAD_WAITS) {
            continue;
        }
        if (got <= 0) {
            whole = false;
            break;
        }
        waits = 0u;
        lock();
        e = fw_upload_add(&s.up, b->io, (uint32_t)got);
        wa_request_begin(&s.w, ms());   /* traffic: the idle clock waits */
        wa_request_end(&s.w, ms());
        unlock();
        if (e != FW_OK) {
            whole = false;
            break;
        }
        left -= (uint32_t)got;
    }

    /* The check, a SHA-256 over up to the whole slot, runs without the
     * lock: the seal keeps the buffer the check's (fw_upload_busy()), and
     * every path that frees it asks first. */
    lock();
    e = fw_upload_seal(&s.up, whole);
    const uint8_t *img = s.up.buf;
    const uint32_t img_n = s.up.bytes;
    const uint32_t img_slot = s.up.slot;
    unlock();
    fw_image_info_t got;
    memset(&got, 0, sizeof(got));
    const fw_err_t ce = (e == FW_OK)
                        ? fw_image_check(img, img_n, img_slot, &got) : e;
    if (ce == FW_OK) {               /* the release key's verdict, too */
        got.sig = wifi_sig_upload(r, img, img_n);
    }
    fw_image_info_t info;
    bool same = false;
    lock();
    if (e == FW_OK) {
        e = fw_upload_checked(&s.up, ce, &got);
    }
    info = s.up.info;
    if (e == FW_OK) {
        s.offer = fw_offer(&s.running, &info);
        same = (s.offer == FW_OFFER_INSTALLED);
    } else if (!fw_upload_busy(&s.up) && s.up.state != FW_UP_STAGED) {
        heap_caps_free(s.up.buf);    /* refused: nothing to keep */
        s.up.buf = NULL;
        s.up.cap = 0u;
    }
    unlock();
    req_end();
    if (!whole) {
        /* The sender is gone, or the panel dropped the upload.  Every drop
         * goes with the radio (wifi_access_discard()): an answer would
         * reach a sender that still sends only after its rest is read
         * (wifi_req_close()), up to 10s for which the radio would stay. */
        return ESP_FAIL;
    }
    return answer_upload(r, e, &info, same, false);
}

wa_send_res_t wifi_page_raw_send(httpd_req_t *r, const void *data, size_t n)
{
    wifi_sock_t c = { httpd_req_to_sockfd(r), &s.abort };
    const wa_sink_t k = wifi_sock_sink(&c);
    return wa_sink_all(&k, data, (uint32_t)n);
}

wa_send_res_t wifi_page_raw_head(httpd_req_t *r, uint64_t length,
                                const char *name)
{
    char *disp = b->disp;
    if (wa_disposition(disp, sizeof(b->disp), name) == 0u) {
        snprintf(disp, sizeof(b->disp), "attachment");
    }
    const int n = snprintf(b->head, sizeof(b->head),
                           "HTTP/1.1 200 OK\r\n"
                           "Content-Type: application/octet-stream\r\n"
                           "Content-Length: %llu\r\n"
                           "Content-Disposition: %s\r\n"
                           "Cache-Control: no-store\r\n\r\n",
                           (unsigned long long)length, disp);
    return (n > 0 && (size_t)n < sizeof(b->head))
           ? wifi_page_raw_send(r, b->head, (size_t)n) : WA_SEND_GONE;
}

/**
 * @brief GET of a file of the card, sent as an attachment.  400 for a path
 *        that does not decode, 404 for no card and for a name that is no file.
 * @param r the request
 * @return ESP_OK when every byte went out; else the connection is dropped, so
 *         the browser sees fewer bytes than announced
 */
static esp_err_t h_file(httpd_req_t *r)
{
    esp_err_t g = ESP_OK;
    if (!req_guard(r, WA_REQ_READ, &g)) {
        return g;
    }
    if (!req_begin()) {
        return closed(r);
    }
    if (req_code(r, false) != WA_CODE_OK) {
        req_end();
        return refused(r, "403 Forbidden");
    }
    const char *in = r->uri + strlen(WA_URL_FILE);
    const char *q = strchr(in, '?');
    const size_t n = (q != NULL) ? (size_t)(q - in) : strlen(in);
    char *path = b->path;
    if (wa_path_decode(in, n, path, sizeof(b->path)) != WA_PATH_OK) {
        req_end();
        return refused(r, "400 Bad Request");
    }
    char full[sizeof(STORAGE_MOUNT_POINT) + WA_PATH_MAX + 2u];
    storage_stat_t st;
    /* One volume from the size to the last byte: held across the stat and
     * the open, so a card swapped between them is not read under the old
     * card's size. */
    if (!storage_hold()) {
        req_end();
        return refused(r, "404 Not Found");
    }
    if (card_path(full, sizeof(full), path) == 0u
        || storage_stat(full, &st) != ESP_OK || st.is_dir) {
        storage_release();
        req_end();
        return refused(r, "404 Not Found");
    }
    wa_send_t *snd = &b->snd;
    if (!wa_send_begin(snd, &k_card, path, st.size)) {
        storage_release();
        req_end();
        return refused(r, "404 Not Found");
    }
    const uint32_t t0 = ms();
    wa_send_res_t res = wifi_page_raw_head(r, st.size, wa_basename(path));
    if (res == WA_SEND_DONE) {
        wifi_sock_t c = { httpd_req_to_sockfd(r), &s.abort };
        const wa_sink_t k = wifi_sock_sink(&c);
        res = wa_send_run(snd, b->io, sizeof(b->io), &k);
    }
    wa_send_end(snd);
    storage_release();
    req_end();
    /* Cut short, the browser has fewer bytes than announced: failed. */
    const esp_log_level_t lv = (res == WA_SEND_DONE) ? ESP_LOG_INFO
                                                     : ESP_LOG_WARN;
    ESP_LOG_LEVEL_LOCAL(lv, TAG, "file: %s, %llu of %llu B read in %lu ms",
                        wa_send_res_name(res), (unsigned long long)snd->sent,
                        (unsigned long long)st.size,
                        (unsigned long)(ms() - t0));
    return (res == WA_SEND_DONE) ? ESP_OK
                                 : wifi_sock_drop(httpd_req_to_sockfd(r));
}

/**
 * @brief Start the page server and register its handlers.
 * @return ESP_OK, or httpd_start()'s error, with no server running
 */
static esp_err_t httpd_up(void)
{
    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = HTTPD_STACK;
    cfg.task_priority = NET_PRIORITY;
    cfg.core_id = NET_CORE;
    cfg.max_open_sockets = 4;
    cfg.lru_purge_enable = true;
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    cfg.max_uri_handlers = 6 + WIFI_FILES_URIS;
    cfg.recv_wait_timeout = HTTPD_WAIT_S;
    cfg.send_wait_timeout = HTTPD_WAIT_S;
    esp_err_t e = httpd_start(&s.httpd, &cfg);
    if (e != ESP_OK) {
        s.httpd = NULL;
        return e;
    }
    static const httpd_uri_t uris[] = {
        { .uri = "/",               .method = HTTP_GET,  .handler = h_root },
        { .uri = WA_URL_CODE,       .method = HTTP_POST, .handler = h_code },
        { .uri = WA_URL_UPDATE,     .method = HTTP_POST, .handler = h_update },
        { .uri = WA_URL_ZIP,        .method = HTTP_GET,  .handler = wifi_zip_get },
        { .uri = WA_URL_FILE "*",   .method = HTTP_GET,  .handler = h_file },
    };
    for (size_t i = 0; i < sizeof(uris) / sizeof(uris[0]); ++i) {
        (void)httpd_register_uri_handler(s.httpd, &uris[i]);
    }
    wifi_files_register(s.httpd);
    return ESP_OK;
}

/* ------------------------------------------------------------ the name */

/**
 * @brief The mDNS responder: answer queries for the access point's name until
 *        asked to end.
 * @param arg unused
 */
static void mdns_task(void *arg)
{
    (void)arg;
    const int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock >= 0) {
        const int one = 1;
        (void)setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));
        struct sockaddr_in a = { 0 };
        a.sin_family = AF_INET;
        a.sin_port = htons(WA_MDNS_PORT);
        a.sin_addr.s_addr = htonl(INADDR_ANY);
        struct ip_mreq m = { 0 };
        m.imr_multiaddr.s_addr = inet_addr("224.0.0.251");
        memcpy(&m.imr_interface.s_addr, s.ip, 4);
        const uint8_t ttl = 255u;
        if (bind(sock, (struct sockaddr *)&a, sizeof(a)) == 0
            && setsockopt(sock, IPPROTO_IP, IP_ADD_MEMBERSHIP, &m,
                          sizeof(m)) == 0) {
            (void)setsockopt(sock, IPPROTO_IP, IP_MULTICAST_TTL, &ttl,
                             sizeof(ttl));
            struct sockaddr_in group = { 0 };
            group.sin_family = AF_INET;
            group.sin_port = htons(WA_MDNS_PORT);
            group.sin_addr.s_addr = m.imr_multiaddr.s_addr;
            uint8_t *q = b->mdns_q, *out = b->mdns_out;
            size_t n = wa_mdns_announce(s.name, s.ip, out, WA_MDNS_MAX);
            if (n > 0u) {
                (void)sendto(sock, out, n, 0, (struct sockaddr *)&group,
                             sizeof(group));
            }
            while (atomic_load(&s.mdns_run)) {
                fd_set fds;
                FD_ZERO(&fds);
                FD_SET(sock, &fds);
                struct timeval tv = { .tv_sec = 0, .tv_usec = 250000 };
                if (select(sock + 1, &fds, NULL, NULL, &tv) <= 0) {
                    continue;
                }
                struct sockaddr_in from;
                socklen_t fl = sizeof(from);
                const int got = recvfrom(sock, q, WA_MDNS_MAX, 0,
                                         (struct sockaddr *)&from, &fl);
                if (got <= 0) {
                    continue;
                }
                const uint16_t port = ntohs(from.sin_port);
                n = wa_mdns_reply(q, (size_t)got, port, s.name, s.ip, out,
                                  WA_MDNS_MAX);
                if (n > 0u) {
                    /* A one-shot query from another port is answered to
                     * it alone; the rest to the group. */
                    const struct sockaddr_in *to =
                        (port == WA_MDNS_PORT) ? &group : &from;
                    (void)sendto(sock, out, n, 0, (const struct sockaddr *)to,
                                 sizeof(*to));
                }
            }
        }
        (void)close(sock);
    }
    /* Asked to end, or failed to start: either way not running, so the
     * worker may start it again (wa_mdns_tries_due()). */
    atomic_store(&s.mdns_run, false);
    atomic_store(&s.mdns_alive, false);
    xTaskNotifyGive(s.worker);
    vTaskDelete(NULL);
}

/* ----------------------------------------------------------- GitHub */


/**
 * @brief wa_run_t's clock hook.
 * @param ctx unused
 * @return ms since boot; wraps after 49.7 days
 */
static uint32_t f_now(void *ctx)
{
    (void)ctx;
    return ms();
}

/**
 * @brief wa_run_t's stopped hook: the task was asked to end, or the job ended
 *        under it.
 * @param ctx unused
 * @return true when the runner is to end
 */
static bool f_stopped(void *ctx)
{
    (void)ctx;
    if (atomic_load(&s.fetch_stop)) {
        return true;
    }
    lock();
    const bool over = (s.f.gen != s.job.gen) || !wa_fetch_busy(&s.f);
    unlock();
    return over;
}

/**
 * @brief wa_run_t's report hook: record the job's phase and the bytes done.
 * @param ctx unused
 * @param ph the phase begun
 * @param done bytes received; used in WA_PH_IMAGE only
 * @param total the image's bytes, 0 when not known; used in WA_PH_IMAGE only
 */
static void f_report(void *ctx, wa_phase_t ph, uint32_t done, uint32_t total)
{
    (void)ctx;
    lock();
    wa_fetch_on_phase(&s.f, s.job.gen, ph);
    if (ph == WA_PH_IMAGE) {
        wa_fetch_on_bytes(&s.f, s.job.gen, done, total);
    }
    unlock();
}

/**
 * @brief wa_run_t's allocator: PSRAM for the staged image.
 * @param ctx unused
 * @param bytes the size
 * @return the buffer, or NULL with too little PSRAM free
 */
static uint8_t *f_alloc(void *ctx, uint32_t bytes)
{
    (void)ctx;
    return heap_caps_malloc(bytes, MALLOC_CAP_SPIRAM);
}

/**
 * @brief One job's requests, from the join on.  A staged image moves to where
 *        an upload leaves one, for wifi_access_take(), if the job is still
 *        the one running; anything else is freed here.
 * @param arg unused; the job is in s.job
 */
static void fetch_task(void *arg)
{
    (void)arg;
    lock();
    const uint32_t     gen = s.job.gen;
    const wa_job_t     job = s.job.job;
    const wa_channel_t channel = s.job.channel;
    const fw_version_t want = s.job.want;
    const uint32_t     start_ms = s.job.start_ms;
    const uint32_t     cap = s.job.cap;
    unlock();
    /* No answer yet in this job: none of an earlier one is logged. */
    wifi_http_forget();
    fw_upload_init(&s.fup, NULL, 0u, s.slot);
    const wa_run_t run = {
        .http = &wifi_http,
        .now = f_now,
        .stopped = f_stopped,
        .report = f_report,
        .alloc = f_alloc,
        .verify = wifi_sig_verify,
        .ctx = NULL,
        .start_ms = start_ms,
        .budget_ms = (job == WA_JOB_CHECK) ? WA_FETCH_CHECK_MS
                                           : WA_FETCH_DOWNLOAD_MS,
        .slot = (job == WA_JOB_DEVICE) ? cap : s.slot,
        .running = s.running.version,
        .running_ok = s.running_ok,
        .channel = channel,
        .url = b->url,
        .loc = b->loc,
        .io = b->fio,
        .io_cap = sizeof(b->fio),
        .sums = b->sums,
        .up = &s.fup,
        .name = s.job.name,
    };
    wa_fetch_res_t res;
    if (job == WA_JOB_CHECK) {
        wa_run_check(&run, &res);
    } else if (job == WA_JOB_DEVICE) {
        wa_run_device(&run, want, &res);
    } else {
        wa_run_download(&run, want, &res);
    }
    wifi_http.close(wifi_http.ctx);

    bool moved = false;
    lock();
    /* One reading of the stop flag decides the image's place and what is
     * said of it, under this one lock: radio_down() sets the flag without
     * the lock, and a stop after the reading finds the image in place. */
    if (wa_fetch_keeps_image(&s.f, gen, atomic_load(&s.fetch_stop),
                             job != WA_JOB_DEVICE && s.taken, &res)) {
        if (job == WA_JOB_DEVICE) {
            /* The file waits for wifi_access_dev_take(); one untaken
             * goes. */
            uint8_t *const old = s.dev_buf;
            s.dev_buf = res.buf;
            s.dev_bytes = res.bytes;
            s.dev_sig = res.sig;
            s.dev_gen = gen;
            res.buf = old;
        } else {
            heap_caps_free(s.up.buf);
            s.up = s.fup;
            s.offer = fw_offer(&s.running, &s.up.info);
            moved = true;
        }
    }
    wa_fetch_on_end(&s.f, gen, &res);
    unlock();
    if (!moved) {
        heap_caps_free(s.fup.buf);
    }
    heap_caps_free(res.buf);
    memset(&s.fup, 0, sizeof(s.fup));
    /* The last answer's head, for a result the screen names only by its
     * kind: no address, no header value but these. */
    ESP_LOGI(TAG, "GitHub: job %lu ended: %d", (unsigned long)gen,
             (int)res.got);
    int st;
    int64_t len;
    bool chunked;
    uint32_t got;
    wifi_http_last(&st, &len, &chunked, &got);
    ESP_LOGI(TAG, "GitHub: job %lu last answer: HTTP %d, Content-Length "
             "%lld, chunked %d, body %lu B read, rel %d (%s)",
             (unsigned long)gen, st, (long long)len, (int)chunked,
             (unsigned long)got, (int)res.rel, fw_rel_err_str(res.rel));
    atomic_store(&s.fetch_alive, false);
    poke();
    vTaskDelete(NULL);
}

/* ------------------------------------------------------------ the radio */

/**
 * @brief The reasons a refused key gives, auth-class to wa_on_drop().
 *        ESP-IDF reports 15 (4WAY_HANDSHAKE_TIMEOUT) and 204
 *        (HANDSHAKE_TIMEOUT) for a wrong key and for a key handshake that ran
 *        out of time, and its supplicant sends 15 itself after a 4th message
 *        1 of the handshake: one of them alone does not tell the two apart
 *        (WA_AUTH_TRIES).
 * @param reason the event's reason, a wifi_err_reason_t
 * @return true for reasons 14 (MIC failure), 15, 23 (802.1X), 202 (AUTH_FAIL)
 *         and 204
 */
static bool auth_refused(uint8_t reason)
{
    switch (reason) {
    case WIFI_REASON_MIC_FAILURE:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_802_1X_AUTH_FAILED:
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:
        return true;
    default:
        return false;
    }
}

/**
 * @brief Start the scan of @p tok, all channels, the driver's default
 *        times, while it is still the scan under way; a refusal ends the
 *        session WA_OFF_FAILED only while it still is.
 *
 * Called with the lock not held, from the event loop: the request goes to
 * the C6 and waits for its answer, and a session can end and another start
 * meanwhile (wa_scan_begin()).
 *
 * @param tok The scan's token.
 * @param run The scan's number in the session, from 1.
 */
static void scan_start(uint32_t tok, unsigned run)
{
    lock();
    const bool mine = wa_scan_is(&s.w, tok);
    unlock();
    if (!mine) {
        ESP_LOGI(TAG, "scan %u: the session ended, not started",
                 (unsigned)tok);
        return;
    }
    wifi_scan_config_t sc = { 0 };
    ESP_LOGI(TAG, "scan %u: start, try %u of %u", (unsigned)tok, run,
             WA_SCAN_TRIES);
    const esp_err_t e = esp_wifi_scan_start(&sc, false);
    if (e != ESP_OK) {
        lock();
        const bool ended = wa_scan_refused(&s.w, tok);
        unlock();
        ESP_LOGW(TAG, "scan %u: refused: %s%s", (unsigned)tok,
                 esp_err_to_name(e), ended ? "" : "; the session had ended");
    }
}

/**
 * @brief WIFI_EVENT_SCAN_DONE in a scan session: read the list of the scan
 *        under way, or start it again, or end the session.
 *
 * A done report with no scan of this session under way reads nothing: its
 * list, if any, goes with the driver at the radio's stop.  A failed scan, a
 * list that cannot be read and a read that does not hold what the report
 * counts each count as a failure (wa_scan_read_ok()), never as an empty
 * list.  The scan's token carries the report through the read, which runs
 * without the lock.
 *
 * @param d The event's data; NULL reads as a success that counts nothing.
 */
static void on_scan_done(const wifi_event_sta_scan_done_t *d)
{
    const uint32_t status = (d != NULL) ? d->status : 0u;
    const unsigned reported = (d != NULL) ? d->number : 0u;
    lock();
    const uint32_t tok = wa_scan_pending(&s.w);
    unlock();
    if (tok == 0u) {
        ESP_LOGW(TAG, "scan: done report with no scan under way, "
                 "status %u, %u counted: ignored", (unsigned)status,
                 reported);
        return;
    }
    uint16_t n = SCAN_READ;
    bool read_ok = false;
    wifi_ap_record_t *rec = NULL;
    if (status == 0u) {
        rec = heap_caps_malloc(n * sizeof(*rec), MALLOC_CAP_SPIRAM);
        read_ok = (rec != NULL
                   && esp_wifi_scan_get_ap_records(&n, rec) == ESP_OK);
    }
    if (!read_ok) {
        n = 0u;
        (void)esp_wifi_clear_ap_list();
    }
    const bool ok = wa_scan_read_ok(status, reported, read_ok, n, SCAN_READ);
    uint32_t next = 0u;
    lock();
    const unsigned run = s.w.scan_runs;
    const wa_scan_step_t step = wa_on_scan_end(&s.w, tok, ok, &next);
    unsigned listed = 0u;
    unsigned dropped = 0u;
    if (step == WA_SCAN_TAKE) {
        wa_scan_clear(&s.scan);
        for (uint16_t i = 0; i < n; ++i) {
            const wifi_auth_mode_t m = rec[i].authmode;
            const bool usable = (m == WIFI_AUTH_WPA2_PSK
                                 || m == WIFI_AUTH_WPA_WPA2_PSK
                                 || m == WIFI_AUTH_WPA3_PSK
                                 || m == WIFI_AUTH_WPA2_WPA3_PSK);
            wa_scan_add(&s.scan, rec[i].ssid,
                        strnlen((const char *)rec[i].ssid,
                                sizeof(rec[i].ssid)),
                        rec[i].rssi, usable);
        }
        s.scanned = true;
        listed = s.scan.n;
        dropped = s.scan.dropped;
    }
    unlock();
    heap_caps_free(rec);
    ESP_LOGI(TAG, "scan %u: done, try %u, status %u, %u counted, %u read%s; "
             "%u listed, %u left off%s", (unsigned)tok, run,
             (unsigned)status, reported, (unsigned)n,
             read_ok ? "" : " (list not read)", listed, dropped,
             (step == WA_SCAN_IGNORE) ? "; the session had ended" : "");
    if (step == WA_SCAN_AGAIN) {
        scan_start(next, run + 1u);
    } else if (step == WA_SCAN_FAILED) {
        ESP_LOGW(TAG, "scan %u: failed after %u tries", (unsigned)tok, run);
    }
}

/**
 * @brief The event handler of the Wi-Fi and IP events and of the drain
 *        marker.
 * @param arg unused
 * @param base WIFI_EVENT or IP_EVENT
 * @param id the event
 * @param data the event's own data, borrowed for the call
 */
static void on_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    (void)arg;
    bool retry = false;
    if (base == WIFI_EVENT) {
        switch (id) {
        case WIFI_EVENT_AP_START:
            lock();
            wa_on_ap_up(&s.w, ms());
            unlock();
            break;
        case WIFI_EVENT_STA_START:
            if (s.up_mode == WA_MODE_SCAN) {
                /* One scan at a time: esp_hosted can report one start
                 * twice, and a second esp_wifi_scan_start() replaces the
                 * first, which then reports done with nothing found. */
                lock();
                const uint32_t tok = wa_scan_begin(&s.w);
                const unsigned run = s.w.scan_runs;
                unlock();
                if (tok != 0u) {
                    scan_start(tok, run);
                } else {
                    ESP_LOGI(TAG, "scan: station start again, no new scan");
                }
            } else {
                retry = true;
            }
            break;
        case WIFI_EVENT_SCAN_DONE:
            if (s.up_mode == WA_MODE_SCAN) {
                on_scan_done(data);
            }
            break;
        case WIFI_EVENT_STA_CONNECTED:
            lock();
            wa_on_associated(&s.w, ms());
            unlock();
            break;
        case WIFI_EVENT_STA_DISCONNECTED: {
            const wifi_event_sta_disconnected_t *d = data;
            const bool auth = auth_refused(d->reason);
            lock();
            const wa_state_t was = s.w.state;
            retry = wa_on_drop(&s.w, auth);
            const unsigned drops = s.w.auth_drops;
            unlock();
            ESP_LOGW(TAG, "station dropped: reason %u%s, state %d, "
                     "auth-class %u of %u, %s",
                     (unsigned)d->reason, auth ? " (auth-class)" : "",
                     (int)was, drops, WA_AUTH_TRIES,
                     retry ? "connecting again" : "no retry");
            break;
        }
        default:
            break;
        }
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *g = data;
        memcpy(s.ip, &g->ip_info.ip.addr, 4);
        lock();
        wa_on_address(&s.w, g->ip_info.ip.addr, ms());
        unlock();
    }
    if (retry) {
        (void)esp_wifi_connect();
    }
    poke();
}

/**
 * @brief A step of a start that failed: its name, the error, and what
 *        internal RAM held at that moment.  A start that finds too little
 *        internal RAM fails at the allocation that runs short; how much the
 *        radio's driver through the ESP32-C6 takes is not measured.
 * @param step the step's name
 * @param e its error
 */
static void start_failed(const char *step, esp_err_t e)
{
    ESP_LOGE(TAG, "%s: %s; internal RAM %u B free, largest block %u B",
             step, esp_err_to_name(e),
             (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
             (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
}

/**
 * @brief The marker drain() posts: every event posted before it is handled.
 * @param arg  Unused.
 * @param base WA_DRAIN_EVENT.
 * @param id   Unused.
 * @param data Unused.
 */
static void on_drain(void *arg, esp_event_base_t base, int32_t id,
                     void *data)
{
    (void)arg;
    (void)base;
    (void)id;
    (void)data;
    (void)xSemaphoreGive(s.drained);
}

/**
 * @brief Wait, DRAIN_MS at most, until the event loop has handled every
 *        event the radio posted before its stop.
 *
 * Binds each scan's done report to its radio: the next radio's station
 * start, which starts its scan (wa_scan_begin()), comes after the marker,
 * so a done report of the radio taken down is never read as the next
 * one's.
 */
static void drain(void)
{
    (void)xSemaphoreTake(s.drained, 0);
    if (esp_event_post(WA_DRAIN_EVENT, 0, NULL, 0, pdMS_TO_TICKS(DRAIN_MS))
            != ESP_OK
        || xSemaphoreTake(s.drained, pdMS_TO_TICKS(DRAIN_MS)) != pdTRUE) {
        ESP_LOGW(TAG, "radio off: events not drained within %ums",
                 (unsigned)DRAIN_MS);
    }
}

/**
 * @brief The network interface layer, the default event loop and the
 *        handlers, once.  A step that fails is tried again at the next start.
 * @return true when all of it stands; false for a failed step, which is logged
 */
static bool net_once(void)
{
    if (s.net_ready) {
        return true;
    }
    if (s.drained == NULL) {
        s.drained = xSemaphoreCreateBinary();
        if (s.drained == NULL) {
            start_failed("drain semaphore", ESP_ERR_NO_MEM);
            return false;
        }
    }
    esp_err_t e = esp_netif_init();
    if (e != ESP_OK) {
        start_failed("esp_netif_init", e);
        return false;
    }
    e = esp_event_loop_create_default();
    if (e != ESP_OK && e != ESP_ERR_INVALID_STATE) {
        start_failed("esp_event_loop_create_default", e);
        return false;
    }
    e = esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_event,
                                   NULL);
    if (e != ESP_OK) {
        start_failed("esp_event_handler_register WIFI_EVENT", e);
        return false;
    }
    e = esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_event,
                                   NULL);
    if (e != ESP_OK) {
        (void)esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                           on_event);
        start_failed("esp_event_handler_register IP_EVENT", e);
        return false;
    }
    e = esp_event_handler_register(WA_DRAIN_EVENT, ESP_EVENT_ANY_ID,
                                   on_drain, NULL);
    if (e != ESP_OK) {
        (void)esp_event_handler_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                           on_event);
        (void)esp_event_handler_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                           on_event);
        start_failed("esp_event_handler_register WA_DRAIN_EVENT", e);
        return false;
    }
    s.net_ready = true;
    return true;
}

/**
 * @brief Wait until the fetch task has ended, @p wait_ms at most.
 * @param wait_ms the longest wait in ms; looked at every 50ms and at each wake
 *        of the calling task
 * @return true when the task has ended
 */
static bool fetch_wait(uint32_t wait_ms)
{
    const uint32_t t0 = ms();
    while (atomic_load(&s.fetch_alive)
           && (uint32_t)(ms() - t0) < wait_ms) {
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50));
    }
    return !atomic_load(&s.fetch_alive);
}

/**
 * @brief Take the radio down: mDNS, the fetch, the page's server, the
 *        driver and the interface.
 *
 * The fetch task gets FETCH_GRACE_MS.  One still in a name lookup after it
 * is not waited for: the radio counts as down once the interface is gone,
 * and the task ends when lwIP gives up on the lookup.  It reads no state
 * the radio's end frees, its report is dropped by the job's generation,
 * and no job starts while it lives (wa_fetch_start_gate()).  A lookup that
 * a next session's station answers leads to one connection over it, whose
 * result is dropped; f_stopped() ends the job before any further request.
 *
 * After a failed C6 link, esp_wifi_stop() and esp_wifi_deinit() are not
 * called: each is a request to the C6, which is held in reset then, and
 * would end only at esp_hosted's response time-out, 5s each.
 */
static void radio_down(void)
{
    atomic_store(&s.abort, true);
    atomic_store(&s.fetch_stop, true);
    atomic_store(&s.mdns_run, false);
    while (atomic_load(&s.mdns_alive)) {
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50));
    }
    /* A read ends within a slice (wifi_http.c); a connection or a name lookup
     * under way ends when the radio goes, after the grace. */
    (void)fetch_wait(FETCH_GRACE_MS);
    if (s.httpd != NULL) {
        /* Waits for a request under way, which ends within a slice. */
        (void)httpd_stop(s.httpd);
        s.httpd = NULL;
    }
    /* No request runs now: the file API's PSRAM goes. */
    wifi_files_free();
    /* Before the interface goes: SNTP sends through it. */
    wifi_ntp_stop();
    if (s.radio_up) {
        if (!c6_link_failed()) {
            (void)esp_wifi_stop();
            (void)esp_wifi_deinit();
            drain();
        }
        if (s.netif != NULL) {
            esp_netif_destroy_default_wifi(s.netif);
            s.netif = NULL;
        }
    }
    s.radio_up = false;
    s.held = false;
    memset(s.ip, 0, sizeof(s.ip));
    if (atomic_load(&s.fetch_alive)) {
        /* In a name lookup: it ends on its own, and no job starts before. */
        ESP_LOGW(TAG, "GitHub: the fetch task has not ended; radio off "
                 "without it");
    }
    atomic_store(&s.abort, false);
    atomic_store(&s.down, true);
}

/**
 * @brief Bring the radio up in @p mode: the C6's link, the interface, the
 *        driver, the configuration and, in AP and JOIN, the page's server.
 *
 * @param mode The session's mode.
 * @param w    The session, for the access point's password.
 * @param c    The kept home network, for JOIN and FETCH.
 * @return true when every step worked; false after the first that failed,
 *         logged by start_failed().
 */
static bool radio_bring_up(wa_mode_t mode, const wa_t *w, const wa_conf_t *c)
{
    atomic_store(&s.down, false);
    if (!net_once()) {
        return false;
    }
    esp_err_t e = c6_link_up();
    if (e != ESP_OK) {
        start_failed("c6_link_up", e);
        return false;
    }
    s.up_mode = mode;
    s.netif = (mode == WA_MODE_AP) ? esp_netif_create_default_wifi_ap()
                                   : esp_netif_create_default_wifi_sta();
    if (s.netif == NULL) {
        start_failed((mode == WA_MODE_AP)
                         ? "esp_netif_create_default_wifi_ap"
                         : "esp_netif_create_default_wifi_sta", ESP_FAIL);
        return false;
    }
    wifi_init_config_t ic = WIFI_INIT_CONFIG_DEFAULT();
    ic.nvs_enable = 0;   /* nothing of the radio's is kept */
    e = esp_wifi_init(&ic);
    if (e != ESP_OK) {
        start_failed("esp_wifi_init", e);
        esp_netif_destroy_default_wifi(s.netif);
        s.netif = NULL;
        return false;
    }
    s.radio_up = true;
    (void)esp_wifi_set_storage(WIFI_STORAGE_RAM);
    wifi_config_t cfg = { 0 };
    const char *step = "esp_wifi_set_mode";
    if (mode == WA_MODE_AP) {
        memcpy(cfg.ap.ssid, s.name, strlen(s.name));
        cfg.ap.ssid_len = (uint8_t)strlen(s.name);
        memcpy(cfg.ap.password, w->pass, strlen(w->pass));
        cfg.ap.channel = WIFI_ACCESS_AP_CHANNEL;
        cfg.ap.authmode = WIFI_AUTH_WPA2_PSK;
        cfg.ap.max_connection = 1;
        cfg.ap.pmf_cfg.required = false;
        e = esp_wifi_set_mode(WIFI_MODE_AP);
        if (e == ESP_OK) {
            step = "esp_wifi_set_config";
            e = esp_wifi_set_config(WIFI_IF_AP, &cfg);
        }
    } else {
        e = esp_wifi_set_mode(WIFI_MODE_STA);
        /* No power save: with the default, the access point holds TCP's
         * acks to each DTIM beacon (docs/Performance.md, Wi-Fi downloads). */
        if (e == ESP_OK && esp_wifi_set_ps(WIFI_PS_NONE) != ESP_OK) {
            ESP_LOGW(TAG, "esp_wifi_set_ps failed");
        }
        if (e == ESP_OK
            && (mode == WA_MODE_JOIN || mode == WA_MODE_FETCH)) {
            memcpy(cfg.sta.ssid, c->ssid, strnlen(c->ssid, sizeof(cfg.sta.ssid)));
            memcpy(cfg.sta.password, c->pass,
                   strnlen(c->pass, sizeof(cfg.sta.password) - 1u));
            /* WPA2 or WPA3 personal; nothing weaker, no enterprise. */
            cfg.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
            cfg.sta.pmf_cfg.capable = true;
            cfg.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
            cfg.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
            cfg.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
            step = "esp_wifi_set_config";
            e = esp_wifi_set_config(WIFI_IF_STA, &cfg);
            if (e == ESP_OK) {
                (void)esp_netif_set_hostname(s.netif, s.name);
            }
        }
    }
    if (e == ESP_OK) {
        step = "esp_wifi_start";
        e = esp_wifi_start();
        if (e == ESP_OK) {
            /* From here a failed link holds the C6 and owes no restart. */
            c6_link_wifi_started();
        }
    }
    /* The page in AP and JOIN only: FETCH serves nothing. */
    if (e == ESP_OK && (mode == WA_MODE_AP || mode == WA_MODE_JOIN)) {
        step = "httpd_start";
        e = httpd_up();
    }
    if (e != ESP_OK) {
        start_failed(step, e);
        return false;
    }
    return true;
}

/**
 * @brief Keep the radio up past its session's end for the clock's NTP
 *        answer (wifi_ntp.h): the page's requests under way and the mDNS
 *        name end now, the station and the interface stay until
 *        radio_down().  Logged once a radio.
 */
static void radio_hold(void)
{
    if (!s.held) {
        s.held = true;
        atomic_store(&s.abort, true);
        atomic_store(&s.mdns_run, false);
        ESP_LOGI(TAG, "radio held for the NTP answer, %ums at most from "
                 "the request", (unsigned)WALL_NTP_TIMEOUT_MS);
    }
}

/**
 * @brief The task that owns the radio: compares what the session wants
 *        with what runs, and brings the radio up or down; a failed C6 link
 *        takes it down.  A session that ended and lingers (wa_lingers())
 *        keeps the radio while the clock's NTP request asks.
 *
 * @param arg Unused.
 */
static void worker(void *arg)
{
    (void)arg;
    for (;;) {
        (void)ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100));
        lock();
        if (atomic_exchange(&s.unlinger, false)) {
            wa_unlinger(&s.w);
        }
        const bool want = wa_radio(&s.w);
        atomic_store(&s.asked, want);
        const uint32_t gen = s.gen;
        const wa_t w = s.w;
        const wa_conf_t c = s.conf;
        unlock();
        /* The clock from the home network, once a join; this radio's
         * session only, and never past a failed C6 link. */
        const bool same = s.radio_up && gen == s.up_gen
                          && !c6_link_failed();
        const bool held = wifi_ntp_poll(same && w.state == WA_ST_JOINED,
                                        same && wa_lingers(&w));
        wifi_dns_poll(s.netif, same && w.state == WA_ST_JOINED);
        if (s.radio_up || !atomic_load(&s.down)) {
            if (held) {
                radio_hold();
            } else if (!want || gen != s.up_gen || c6_link_failed()) {
                radio_down();
                ESP_LOGI(TAG, "radio off");
            }
        }
        if (want && atomic_load(&s.down)) {
            s.up_gen = gen;
            if (!radio_bring_up(w.mode, &w, &c)) {
                radio_down();
                lock();
                if (s.gen == gen) {
                    wa_on_failed(&s.w);
                }
                unlock();
            } else {
                wa_mdns_tries_reset(&s.mdns_tries);
                ESP_LOGI(TAG, "radio up, mode %d; internal RAM %u B free",
                         (int)w.mode, (unsigned)heap_caps_get_free_size(
                                          MALLOC_CAP_INTERNAL));
            }
        }
        if (s.radio_up && w.state == WA_ST_JOINED
            && !atomic_load(&s.mdns_alive) && !atomic_load(&s.mdns_run)
            && s.up_mode == WA_MODE_JOIN
            && wa_mdns_tries_due(&s.mdns_tries, ms())) {
            wa_mdns_tries_started(&s.mdns_tries, ms());
            atomic_store(&s.mdns_run, true);
            atomic_store(&s.mdns_alive, true);
            if (xTaskCreatePinnedToCore(mdns_task, "mdns", MDNS_STACK, NULL,
                                        WORKER_PRIO, NULL, NET_CORE)
                != pdPASS) {
                start_failed("mdns task", ESP_ERR_NO_MEM);
                atomic_store(&s.mdns_run, false);
                atomic_store(&s.mdns_alive, false);
            }
        }
    }
}

/* ------------------------------------------------------------ the API */

esp_err_t wifi_access_init(uint32_t slot, const fw_image_info_t *running)
{
    s.lock = xSemaphoreCreateMutex();
    b = heap_caps_calloc(1, sizeof(*b), MALLOC_CAP_SPIRAM);
    if (s.lock == NULL || b == NULL) {
        /* Neither half is kept: the caller does not call in again. */
        if (s.lock != NULL) {
            vSemaphoreDelete(s.lock);
            s.lock = NULL;
        }
        heap_caps_free(b);
        b = NULL;
        return ESP_ERR_NO_MEM;
    }
    s.slot = slot;
    s.running = *running;
    s.running_ok = fw_version_parse(running->version_text,
                                    strnlen(running->version_text,
                                            sizeof(running->version_text)),
                                    NULL);
    wa_init(&s.w);
    wa_conf_load(&k_store, &s.conf);
    wa_pending_init(&s.pend);
    wa_scan_clear(&s.scan);
    fw_upload_init(&s.up, NULL, 0u, slot);
    wa_fetch_init(&s.f, running->version);
    wifi_http_init(&s.fetch_stop);
    uint8_t mac[6] = { 0 };
    /* The P4's base MAC (media access control) address from eFuse. */
    (void)esp_read_mac(mac, ESP_MAC_BASE);
    wa_name(mac, s.name);
    atomic_store(&s.down, true);
    return ESP_OK;
}

void wifi_access_set_german(bool de) { atomic_store(&s.de, de); }

wa_off_t wifi_access_start(wa_mode_t mode, wa_off_t gate)
{
    /* The worker's stack is internal RAM: taken at the first start, not at
     * every start of the panel. */
    if (s.worker == NULL && gate == WA_OFF_NONE
        && xTaskCreatePinnedToCore(worker, "wifi_ctl", WORKER_STACK, NULL,
                                   WORKER_PRIO, &s.worker, NET_CORE)
           != pdPASS) {
        s.worker = NULL;
        start_failed("wifi_ctl task", ESP_ERR_NO_MEM);
        lock();
        s.w.off = WA_OFF_FAILED;
        unlock();
        return WA_OFF_FAILED;
    }
    lock();
    if (mode == WA_MODE_JOIN && !s.conf.have_net) {
        unlock();
        return WA_OFF_FAILED;
    }
    const wa_off_t r = wa_start(&s.w, mode, gate, ms(), rand32, NULL);
    if (r == WA_OFF_NONE) {
        wa_kept_use(&s.w, &s.conf);
        atomic_store(&s.asked, true);
        ++s.gen;
        if (mode == WA_MODE_SCAN) {
            s.scanned = false;
            wa_scan_clear(&s.scan);
        }
    }
    unlock();
    poke();
    return r;
}

void wifi_access_close(wa_off_t why)
{
    lock();
    wa_close(&s.w, why);
    unlock();
    poke();
}

bool wifi_access_tick(wa_off_t gate, bool stop, bool may_write)
{
    lock();
    /* Under the lock: a request's end or an event stamps the session while
     * this waits for it, and a stamp after now would read as 49.7 days idle
     * and close the session. */
    const uint32_t now = ms();
    const bool closed_now = wa_tick(&s.w, now, gate, stop);
    /* An NVS commit closes the cache for its length: only on a frame that
     * may write flash, as the settings' save. */
    const bool write = wa_pending_due(&s.pend, may_write, now);
    const wa_pending_t snap = s.pend;
    const wa_conf_t c = s.conf;
    unlock();
    if (closed_now) {
        poke();
    }
    if (write) {
        bool erase_ok, save_ok;
        wa_pending_write(&k_store, &snap, &c, &erase_ok, &save_ok);
        lock();
        wa_pending_done(&s.pend, &snap, erase_ok, save_ok, ms());
        unlock();
        if (!erase_ok || !save_ok) {
            ESP_LOGE(TAG, "the Wi-Fi settings were not written (%s)",
                     erase_ok ? "save" : "erase");
        }
    }
    return closed_now;
}

void wifi_access_get(wifi_access_state_t *out)
{
    lock();
    out->w = s.w;
    out->conf = s.conf;
    out->save_failed = s.pend.failed;
    memcpy(out->name, s.name, sizeof(out->name));
    out->channel = (s.w.state == WA_ST_AP) ? WIFI_ACCESS_AP_CHANNEL : 0u;
    out->scanned = s.scanned;
    out->scan = s.scan;
    out->up = s.up.state;
    out->up_err = s.up.err;
    out->received = s.up.done;
    out->total = s.up.bytes;
    out->info = s.up.info;
    out->offer = s.offer;
    out->idle_left_ms = wa_idle_left(&s.w, ms());
    unlock();
    out->down = atomic_load(&s.down);
}

bool wifi_access_down(void)
{
    return atomic_load(&s.down) && !atomic_load(&s.asked);
}

void wifi_access_end_linger(void)
{
    atomic_store(&s.unlinger, true);
    poke();
}

bool wifi_access_save_net(const char *ssid, const char *pass)
{
    lock();
    const bool ok = wa_conf_set_net(&s.conf, ssid, strlen(ssid), pass,
                                    strlen(pass)) == WA_CONF_OK;
    if (ok) {
        wa_pending_change(&s.pend);
    }
    unlock();
    return ok;
}

void wifi_access_forget(void)
{
    lock();
    wa_forget(&s.conf, &s.pend);
    unlock();
}

bool wifi_access_set_kept(wa_kept_t which, const char *value)
{
    lock();
    const bool ok = wa_conf_set_kept(&s.conf, which, value, strlen(value))
                    == WA_CONF_OK;
    if (ok) {
        wa_pending_change(&s.pend);
    }
    unlock();
    return ok;
}

void wifi_access_set_code(bool on)
{
    lock();
    s.conf.code_on = on;
    wa_pending_change(&s.pend);
    unlock();
}

void wifi_access_discard(void)
{
    lock();
    if (!s.taken && !fw_upload_busy(&s.up)) {
        fw_upload_discard(&s.up);
        heap_caps_free(s.up.buf);
        s.up.buf = NULL;
        s.up.cap = 0u;
    } else if (!s.taken) {
        /* Under way or in its check: refused now.  The sender's next piece
         * finds it so and the connection closes with no answer; after the
         * check the answer is FW_ERR_DROPPED.  h_update() frees the
         * buffer. */
        fw_upload_discard(&s.up);
    }
    unlock();
}

bool wifi_access_take(const uint8_t **img, uint32_t *bytes,
                      fw_image_info_t *info)
{
    lock();
    const bool ok = (s.up.state == FW_UP_STAGED && s.up.buf != NULL);
    if (ok) {
        s.taken = true;
        *img = s.up.buf;
        *bytes = s.up.bytes;
        *info = s.up.info;
    }
    unlock();
    return ok;
}

void wifi_access_release(void)
{
    lock();
    s.taken = false;
    /* A download that ended STAGED says the install runs: it did not. */
    wa_fetch_install_failed(&s.f);
    unlock();
    wifi_access_discard();
}

_Static_assert(WIFI_DEV_NAME_MAX == WA_DEV_NAME_MAX,
               "a DEVICE job's name fits as asked");

/**
 * @brief Start @p job (wifi_access_fetch_start(), wifi_access_fetch_dev()).
 * @param job   the job
 * @param want  the release a DOWNLOAD or a DEVICE job fetches
 * @param ch    the channel a CHECK reads
 * @param gate  the bench's gate
 * @param asset DEVICE: the caller's number of the file
 * @param req   DEVICE: the file and its most bytes, kept only when the job
 *              starts; NULL for the other jobs
 * @return WA_GOT_NONE when the job started, else how it ended at once
 */
static wa_got_t fetch_start(wa_job_t job, fw_version_t want, wa_channel_t ch,
                            wa_why_t gate, uint8_t asset,
                            const wa_dev_req_t *req)
{
    bool no_worker = false;
    if (s.worker == NULL && gate == WA_WHY_NONE
        && xTaskCreatePinnedToCore(worker, "wifi_ctl", WORKER_STACK, NULL,
                                   WORKER_PRIO, &s.worker, NET_CORE)
           != pdPASS) {
        s.worker = NULL;
        start_failed("wifi_ctl task", ESP_ERR_NO_MEM);
        no_worker = true;
    }
    lock();
    const wa_why_t g = wa_fetch_start_gate(
        gate, s.taken, atomic_load(&s.fetch_alive),
        wa_radio(&s.w) && s.w.mode != WA_MODE_FETCH);
    wa_fetch_keep(&s.f, job, &s.f_own);
    /* A start refused for a running job changes nothing of it: not its
     * asset, not the file a DEVICE job fetches (wa_fetch_start_req()). */
    const wa_got_t r = wa_fetch_start_req(&s.f, &s.dev, job, want, ch, req,
                                          asset, s.conf.have_net, g, ms());
    if (r == WA_GOT_NONE) {
        if (job == WA_JOB_DOWNLOAD && !fw_upload_busy(&s.up)) {
            /* What the page left: the download takes its place. */
            fw_upload_discard(&s.up);
            heap_caps_free(s.up.buf);
            s.up.buf = NULL;
            s.up.cap = 0u;
        }
        (void)wa_start(&s.w, WA_MODE_FETCH, WA_OFF_NONE, ms(), rand32, NULL);
        atomic_store(&s.asked, true);
        ++s.gen;
        if (no_worker) {
            /* Ends the job as the radio's failure on the next tick. */
            wa_close(&s.w, WA_OFF_FAILED);
        }
    }
    unlock();
    poke();
    return r;
}

wa_got_t wifi_access_fetch_start(wa_job_t job, fw_version_t want,
                                 wa_channel_t ch, wa_why_t gate)
{
    return fetch_start(job, want, ch, gate, 0u, NULL);
}

wa_got_t wifi_access_fetch_dev(uint8_t asset, fw_version_t rel,
                               const char *name, uint32_t cap, wa_why_t gate)
{
    wa_dev_req_t req = { .cap = cap };
    snprintf(req.name, sizeof(req.name), "%s", name);
    return fetch_start(WA_JOB_DEVICE, rel, WA_CH_STABLE, gate, asset, &req);
}

bool wifi_access_dev_take(uint32_t gen, uint8_t **buf, uint32_t *bytes,
                          fw_sig_t *sig)
{
    lock();
    const bool ok = s.dev_buf != NULL && s.dev_gen == gen;
    if (ok) {
        *buf = s.dev_buf;
        *bytes = s.dev_bytes;
        *sig = s.dev_sig;
        s.dev_buf = NULL;
    }
    unlock();
    return ok;
}

fw_sig_t wifi_access_sig_verify(const uint8_t *img, uint32_t bytes,
                                const uint8_t *sig, uint32_t sig_n)
{
    return wifi_sig_verify(NULL, img, bytes, sig, sig_n);
}

void wifi_access_fetch_tick(wa_why_t abort)
{
    lock();
    wa_fetch_tick(&s.f, ms(), abort, &s.w);
    const bool off = wa_fetch_take_off(&s.f);
    const bool run = wa_fetch_take_run(&s.f);
    if (off) {
        atomic_store(&s.fetch_stop, true);
        if (s.w.mode == WA_MODE_FETCH) {
            wa_close(&s.w, WA_OFF_ASKED);   /* not WI-FI's session */
            /* Only the job's own end leaves the radio for the clock. */
            if (abort != WA_WHY_NONE) {
                wa_unlinger(&s.w);
            }
        }
    }
    if (run) {
        s.job.gen = s.f.gen;
        s.job.job = s.f.job;
        s.job.channel = s.f.channel;
        s.job.want = s.f.found;
        s.job.start_ms = s.f.start_ms;
        memcpy(s.job.name, s.dev.name, sizeof(s.job.name));
        s.job.cap = s.dev.cap;
        atomic_store(&s.fetch_stop, false);
        atomic_store(&s.fetch_alive, true);
    }
    unlock();
    if (run
        && xTaskCreatePinnedToCore(fetch_task, "wifi_get", FETCH_STACK, NULL,
                                   NET_PRIORITY, NULL, NET_CORE)
           != pdPASS) {
        start_failed("wifi_get task", ESP_ERR_NO_MEM);
        atomic_store(&s.fetch_alive, false);
        const wa_fetch_res_t r = { .got = WA_GOT_MEMORY };
        lock();
        wa_fetch_on_end(&s.f, s.job.gen, &r);
        unlock();
    }
    if (off) {
        poke();
    }
}

void wifi_access_fetch_get(wa_fetch_t *out)
{
    lock();
    *out = s.f;
    unlock();
}

void wifi_access_fetch_get_own(wa_fetch_t *raw, wa_fetch_t *own)
{
    lock();
    *raw = s.f;
    wa_fetch_own(&s.f, &s.f_own, own);
    unlock();
}

bool wifi_access_home(char *ssid, size_t n)
{
    lock();
    const bool have = s.conf.have_net;
    snprintf(ssid, n, "%s", have ? s.conf.ssid : "");
    unlock();
    return have;
}
