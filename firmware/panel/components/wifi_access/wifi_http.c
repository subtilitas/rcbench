/**
 * @file wifi_http.c
 * @brief The HTTPS (HTTP over TLS, transport layer security) client the
 *        fetch jobs of wa_fetch.c run against (wifi_http.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "wifi_http.h"

#include <fcntl.h>
#include <string.h>
#include <strings.h>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "fw_release.h"
#include "wa_read.h"

/** @brief esp_http_client's log tag. */
#define FETCH_IDF_TAG  "HTTP_CLIENT"
/** @brief The User-Agent of the GitHub requests. */
#define FETCH_AGENT    "rcbench-panel"

/**
 * @brief Milliseconds since boot, truncated to 32 bits.
 * @return the time in ms; wraps after 49.7 days
 */
static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

/**
 * @brief The HTTP client wa_fetch.c runs against: esp_http_client over TLS,
 *        the server's chain checked against the certificate bundle, one
 *        request per connection, no redirect followed by the client.
 *        esp_http_client keeps every header value in memory of its own,
 *        without a bound of its own; only a server whose chain checks reaches
 *        it.
 */
typedef struct {
    esp_http_client_handle_t c;  /**< The client handle; NULL when closed. */
    char  *loc;  /**< The caller's buffer for the Location header. */
    size_t loc_cap;  /**< Bytes of loc. */
    size_t loc_n;  /**< Bytes of Location kept. */
    bool   loc_cut;  /**< Whether Location did not fit. */
    bool   loc_seen;  /**< Whether a Location header came. */
    bool   chunked;     /**< Transfer-Encoding: chunked */
    /* The last answer's head and body bytes read, for the console at the
     * job's end: kept past h_close(). */
    int      last_status;  /**< The last answer's HTTP status. */
    int64_t  last_length;  /**< Its Content-Length, -1 for none. */
    bool     last_chunked;  /**< Whether it was chunked. */
    uint32_t last_read;  /**< Body bytes read of it. */
    const wa_read_t *rd;  /**< The body read under way; NULL for none. */
    bool     quiet;  /**< FETCH_IDF_TAG's W lines are off for the body. */
    esp_log_level_t was_level;  /**< FETCH_IDF_TAG's level before that. */
} http_ctx_t;

/** @brief The HTTP client's state; one request at a time. */
static http_ctx_t s_http;

/** @brief The fetch task's stop flag (wifi_http_init()). */
static const atomic_bool *s_stop;

/**
 * @brief esp_http_client's event hook: take Transfer-Encoding and Location
 *        from the headers, and set the wait again after each piece of a body
 *        read (wa_read.h).
 * @param e the client's event; its user_data is the http_ctx_t
 * @return ESP_OK
 */
static esp_err_t on_http(esp_http_client_event_t *e)
{
    http_ctx_t *h = e->user_data;
    if (e->event_id == HTTP_EVENT_ON_DATA && h != NULL && h->rd != NULL) {
        wa_read_piece(h->rd);    /* the client reads on: its wait again */
        return ESP_OK;
    }
    if (e->event_id != HTTP_EVENT_ON_HEADER || h == NULL
        || e->header_key == NULL || e->header_value == NULL) {
        return ESP_OK;
    }
    /* The client's own test, exactly "chunked": anything else is read as
     * an answer without a length. */
    if (strcasecmp(e->header_key, "Transfer-Encoding") == 0) {
        h->chunked = strcasecmp(e->header_value, "chunked") == 0;
        return ESP_OK;
    }
    if (h->loc == NULL || strcasecmp(e->header_key, "Location") != 0) {
        return ESP_OK;
    }
    if (h->loc_seen) {
        /* Two of them: neither is taken, and the answer is refused as one
         * whose Location does not fit. */
        h->loc_n = 0u;
        h->loc_cut = true;
        return ESP_OK;
    }
    h->loc_seen = true;
    size_t n = strlen(e->header_value);
    if (n > h->loc_cap) {
        n = h->loc_cap;
        h->loc_cut = true;
    }
    memcpy(h->loc, e->header_value, n);
    h->loc_n = n;
    return ESP_OK;
}

/**
 * @brief wa_http_t's close hook: close the client and free it.
 * @param ctx the http_ctx_t; nothing happens when no request is open
 */
static void h_close(void *ctx)
{
    http_ctx_t *h = ctx;
    if (h->c != NULL) {
        (void)esp_http_client_close(h->c);
        (void)esp_http_client_cleanup(h->c);
        h->c = NULL;
    }
    if (h->quiet) {
        esp_log_level_set(FETCH_IDF_TAG, h->was_level);
        h->quiet = false;
    }
}

/**
 * @brief Make the reads of the body return with what has arrived.
 *
 * On a blocking socket mbedTLS waits for a whole TLS record, up to 16KB, and
 * each byte of it that arrives starts the socket's receive time-out again:
 * no limit of a caller holds.  On a non-blocking one a part of a record ends
 * the read, which esp_http_client reports as a time-out, and the next wait
 * is select()'s.  esp_http_client logs a W line at each such end; its tag is
 * at E until h_close().
 * @param h the request, its head read
 * @return false when the socket does not take the mode
 */
static bool body_begin(http_ctx_t *h)
{
    const int fd = esp_http_client_get_socket(h->c);
    const int fl = (fd >= 0) ? fcntl(fd, F_GETFL, 0) : -1;
    if (fl < 0 || fcntl(fd, F_SETFL, fl | O_NONBLOCK) < 0) {
        return false;
    }
    h->was_level = esp_log_level_get(FETCH_IDF_TAG);
    h->quiet = true;
    if (h->was_level > ESP_LOG_ERROR) {
        esp_log_level_set(FETCH_IDF_TAG, ESP_LOG_ERROR);
    }
    return true;
}

/**
 * @brief wa_http_t's open hook: connect to @p url and read the answer's head.
 * @param ctx the http_ctx_t; a request still open is closed first
 * @param url the address
 * @param timeout_ms the longest wait of each step, in ms
 * @param api true to send GitHub's Accept and X-GitHub-Api-Version headers
 * @param head receives the status, the body's length in bytes and what the
 *        Location header held
 * @param loc receives the Location, not terminated
 * @param loc_cap its size in bytes; a longer Location is cut and marked so
 * @return true with a head; false for no connection or no head in time
 */
static bool h_open(void *ctx, const char *url, uint32_t timeout_ms,
                   bool api, wa_http_head_t *head, char *loc, size_t loc_cap)
{
    http_ctx_t *h = ctx;
    h_close(h);
    h->loc = loc;
    h->loc_cap = loc_cap;
    h->loc_n = 0u;
    h->loc_cut = false;
    h->loc_seen = false;
    h->chunked = false;
    h->last_status = 0;
    h->last_length = -1;
    h->last_chunked = false;
    h->last_read = 0u;
    const esp_http_client_config_t cfg = {
        .url = url,
        .method = HTTP_METHOD_GET,
        .timeout_ms = (int)timeout_ms,
        .disable_auto_redirect = true,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .event_handler = on_http,
        .user_data = h,
        .user_agent = FETCH_AGENT,
        .keep_alive_enable = false,
        .buffer_size = 2048,
        /* The request line carries the whole address: FW_REL_URL_MAX. */
        .buffer_size_tx = (int)(FW_REL_URL_MAX + 512u),
    };
    h->c = esp_http_client_init(&cfg);
    if (h->c == NULL) {
        return false;
    }
    /* GitHub's REST API asks for both: the media type of its answer, and
     * the version of the API it is written in, so its form stays put. */
    if (api
        && (esp_http_client_set_header(h->c, "Accept", FW_REL_API_ACCEPT)
                != ESP_OK
            || esp_http_client_set_header(h->c, "X-GitHub-Api-Version",
                                          FW_REL_API_VERSION)
                   != ESP_OK)) {
        return false;
    }
    if (esp_http_client_open(h->c, 0) != ESP_OK) {
        return false;
    }
    if (esp_http_client_fetch_headers(h->c) < 0) {
        return false;
    }
    head->status = esp_http_client_get_status_code(h->c);
    head->length = esp_http_client_get_content_length(h->c);
    /* The header itself: esp_http_client_is_chunked_response() calls every
     * answer without a length chunked (esp_http_client_fetch_headers()). */
    head->chunked = h->chunked;
    h->last_status = head->status;
    h->last_length = head->length;
    h->last_chunked = head->chunked;
    head->loc_n = h->loc_n;
    head->loc_cut = h->loc_cut;
    return body_begin(h);
}

/**
 * @brief wa_read_io_t's stopped hook: the fetch task's stop flag, or no
 *        request open.
 * @param ctx the http_ctx_t
 * @return true when the read is to end
 */
static bool rd_stopped(void *ctx)
{
    const http_ctx_t *h = ctx;
    return (s_stop != NULL && atomic_load(s_stop)) || h->c == NULL;
}

/**
 * @brief wa_read_io_t's clock hook.
 * @param ctx unused
 * @return ms since boot; wraps after 49.7 days
 */
static uint32_t rd_now(void *ctx)
{
    (void)ctx;
    return now_ms();
}

/**
 * @brief wa_read_io_t's set_wait hook: esp_http_client reads the value
 *        before each read of the connection, also within one call.
 * @param ctx the http_ctx_t
 * @param ms  the wait; 0 returns at once
 */
static void rd_set_wait(void *ctx, uint32_t ms)
{
    const http_ctx_t *h = ctx;
    (void)esp_http_client_set_timeout_ms(h->c, (int)ms);
}

/**
 * @brief wa_read_io_t's read hook: one esp_http_client_read().
 * @param ctx the http_ctx_t
 * @param dst receives the bytes
 * @param n   the most bytes to read
 * @return the bytes read; 0 at the body's end; WA_READ_AGAIN when none came
 *         in the wait; WA_READ_FAILED for an error or a chunked body closed
 *         before its last chunk
 */
static int32_t rd_read(void *ctx, uint8_t *dst, uint32_t n)
{
    const http_ctx_t *h = ctx;
    const int got = esp_http_client_read(h->c, (char *)dst, (int)n);
    if (got == 0 && h->chunked
        && !esp_http_client_is_complete_data_received(h->c)) {
        return WA_READ_FAILED;   /* closed before the last chunk */
    }
    if (got >= 0) {
        /* 0: the end; with a Content-Length the server closed: short */
        return got;
    }
    return (got == -ESP_ERR_HTTP_EAGAIN) ? WA_READ_AGAIN : WA_READ_FAILED;
}

/**
 * @brief wa_http_t's read hook: read up to @p n bytes, @p timeout_ms at most
 *        however they arrive; a stop is seen within WA_READ_SLICE_MS
 *        (1000ms).
 * @param ctx the http_ctx_t
 * @param dst receives the bytes
 * @param n the most bytes to read
 * @param timeout_ms the longest the call lasts, in ms
 * @return the bytes read; 0 at the body's end; -1 for an error, a chunked
 *         body closed before its last chunk, and for the time passed or a
 *         stop with no byte read
 */
static int32_t h_read(void *ctx, uint8_t *dst, uint32_t n,
                      uint32_t timeout_ms)
{
    http_ctx_t *h = ctx;
    const wa_read_io_t io = { rd_stopped, rd_now, rd_set_wait, rd_read, h };
    wa_read_t rd;
    memset(&rd, 0, sizeof(rd));
    rd.io = &io;
    h->rd = &rd;
    const int32_t got = wa_read_run(&rd, &io, dst, n, timeout_ms);
    h->rd = NULL;
    if (got > 0) {
        h->last_read += (uint32_t)got;
    }
    return got;
}

const wa_http_t wifi_http = { h_open, h_read, h_close, &s_http };

void wifi_http_init(const atomic_bool *stop)
{
    s_stop = stop;
}

void wifi_http_forget(void)
{
    s_http.last_status = 0;
    s_http.last_length = -1;
    s_http.last_chunked = false;
    s_http.last_read = 0u;
}

void wifi_http_last(int *status, int64_t *length, bool *chunked,
                    uint32_t *read)
{
    *status = s_http.last_status;
    *length = s_http.last_length;
    *chunked = s_http.last_chunked;
    *read = s_http.last_read;
}
