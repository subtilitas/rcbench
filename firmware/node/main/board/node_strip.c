/**
 * @file node_strip.c
 * @brief The LED strip's frames, the cap before every send, and the
 *        update by mode (node_strip.h).
 *
 * `strip` (node_strip_rmt.c) runs node_strip_begin() and node_strip_tick();
 * the console reads the figures and starts `strip white`, so those are
 * atomics.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_strip.h"

#include <stdatomic.h>
#include <string.h>

#include "node_light.h"
#include "node_strip_hw.h"

static uint8_t s_tx[LS_FRAME_BYTES];  /**< the capped copy that goes out */
static bool    s_hw_on;               /**< strip_hw_init() holds */
static bool    s_dark;                /**< the last frame sent was all off */

static atomic_uint s_shows;           /**< frames sent */
static atomic_uint s_fails;           /**< frames the hardware did not take */
static atomic_uint s_est_ua;          /**< the last frame's estimate, µA */
static atomic_int  s_cap;             /**< the last frame's ls_cap_t */
static atomic_int  s_mode;            /**< the last update's ls_mode_t */
static atomic_int  s_share = -1;      /**< the last update's share */
static atomic_bool s_white;           /**< `strip white` asked or runs */
static atomic_uint s_white_end;       /**< when it ends, ms */
static atomic_bool s_hw_flag;         /**< s_hw_on, for the console */
static atomic_bool s_down;            /**< node_strip_quiesce() ran */

/**
 * @brief Whether a frame is all off.
 * @param grb The bytes.  @param len Their count.
 * @return true when every byte is 0.
 */
static bool all_off(const uint8_t *grb, size_t len)
{
    for (size_t i = 0; i < len; ++i) {
        if (grb[i] != 0u) {
            return false;
        }
    }
    return true;
}

/**
 * @brief node_strip_show()'s body: copy, cap, check, send.
 * @param grb   The frame; NULL sends all off.
 * @param n     LEDs in it.
 * @param built What ls_build() did to it before; LS_CAP_PASS for a frame
 *              from elsewhere.  The figures report it when this cap
 *              passes the frame unchanged.
 * @return true when the hardware took the frame.
 */
static bool show(const uint8_t *grb, size_t n, ls_cap_t built)
{
    memset(s_tx, 0, sizeof s_tx);
    ls_cap_t r = LS_CAP_REFUSED;
    if (grb != NULL && n <= LS_N) {
        memcpy(s_tx, grb, n * LS_BYTES_PER_LED);
        r = ls_limit(s_tx, LS_N, NULL);
        if (r == LS_CAP_PASS) {
            r = built;
        }
    }
    /* The check once more on the bytes as they now are, right before they
     * go: it zeroes a frame above the cap. */
    if (!ls_check(s_tx, LS_N)) {
        r = LS_CAP_REFUSED;
    }
    if (!s_hw_on) {
        s_hw_on = strip_hw_init();
        atomic_store(&s_hw_flag, s_hw_on);
    }
    if (!s_hw_on || !strip_hw_send(s_tx, sizeof s_tx)) {
        atomic_fetch_add(&s_fails, 1u);
        return false;
    }
    s_dark = all_off(s_tx, sizeof s_tx);
    atomic_store(&s_est_ua, ls_estimate_ua(s_tx, LS_N));
    atomic_store(&s_cap, (int)r);
    atomic_fetch_add(&s_shows, 1u);
    return true;
}

bool node_strip_show(const uint8_t *grb, size_t n)
{
    return !atomic_load(&s_down) && show(grb, n, LS_CAP_PASS);
}

/** @brief Send an all-off frame.  @return true when it went out. */
static bool show_off(void)
{
    static const uint8_t off[LS_FRAME_BYTES];
    return show(off, LS_N, LS_CAP_PASS);
}

bool node_strip_begin(void)
{
    s_hw_on = false;
    s_dark = false;
    atomic_store(&s_shows, 0u);
    atomic_store(&s_fails, 0u);
    atomic_store(&s_est_ua, 0u);
    atomic_store(&s_cap, (int)LS_CAP_PASS);
    atomic_store(&s_mode, (int)LS_MODE_OFF);
    atomic_store(&s_share, -1);
    atomic_store(&s_white, false);
    atomic_store(&s_hw_flag, false);
    atomic_store(&s_down, false);
    return show_off();
}

bool node_strip_quiesce(void)
{
    atomic_store(&s_down, true);
    atomic_store(&s_white, false);
    atomic_store(&s_share, -1);
    bool ok = s_dark && !s_hw_on;   /* dark and let go: nothing to send */
    for (unsigned k = 0; !ok && k < NS_DOWN_TRIES; ++k) {
        ok = show_off();
        if (ok && !strip_hw_flush()) {
            atomic_fetch_add(&s_fails, 1u);
            ok = false;
        }
    }
    if (s_hw_on) {
        strip_hw_stop();
        s_hw_on = false;
        atomic_store(&s_hw_flag, false);
    }
    return ok;
}

void node_strip_white(uint32_t now_ms)
{
    atomic_store(&s_white_end, now_ms + NS_WHITE_MS);
    atomic_store(&s_white, true);
}

void node_strip_tick(uint8_t light, const ls_input_t *in, uint32_t now_ms)
{
    if (atomic_load(&s_down)) {
        return;
    }
    const ls_mode_t mode = nl_mode(light);
    atomic_store(&s_mode, (int)mode);
    if (atomic_load(&s_white)) {
        const uint32_t end = atomic_load(&s_white_end);
        if ((int32_t)(now_ms - end) < 0) {
            uint8_t white[LS_FRAME_BYTES];
            memset(white, 0xFF, sizeof white);
            atomic_store(&s_share, -1);
            (void)show(white, LS_N, LS_CAP_PASS);
            return;
        }
        atomic_store(&s_white, false);
    }
    if (mode == LS_MODE_OFF) {
        atomic_store(&s_share, -1);
        /* The channel goes only after an all-off frame went out: a failed
         * one (also the start's) is sent again at the next tick, as long
         * as LIGHT stays OFF.  Until then IO44 stays driven. */
        if (!s_dark && !show_off()) {
            return;
        }
        if (s_hw_on) {
            strip_hw_stop();
            s_hw_on = false;
            atomic_store(&s_hw_flag, false);
        }
        return;
    }
    atomic_store(&s_share, ls_share(mode, in));
    ls_frame_t f;
    const ls_cap_t built = ls_build(&f, mode, in);
    (void)show(f.grb, LS_N, built);
}

void node_strip_stats(node_strip_stats_t *st)
{
    if (st == NULL) {
        return;
    }
    st->mode = (ls_mode_t)atomic_load(&s_mode);
    st->share = atomic_load(&s_share);
    st->est_ua = atomic_load(&s_est_ua);
    st->cap = (ls_cap_t)atomic_load(&s_cap);
    st->shows = atomic_load(&s_shows);
    st->fails = atomic_load(&s_fails);
    st->white = atomic_load(&s_white);
    st->hw_on = atomic_load(&s_hw_flag);
    st->down = atomic_load(&s_down);
}
