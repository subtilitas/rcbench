/**
 * @file
 * @brief The 4S LiPo watch.  See pack_watch.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "pack_watch.h"

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "mstime.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief The input as the control task last published it, mV. */
static atomic_uint s_input;

/** @brief The watch's state, one instance per image. */
static struct {
    bool     on;            /**< SET_LIPO_WATCH as last given           */
    uint16_t vin_mv;        /**< the reading, mV; 0 for none            */
    pack_watch_state_t sign;  /**< LOW, NOT_4S, or OFF for neither      */
    pack_watch_state_t next;  /**< what the reading says before the hold */
    uint32_t next_ms;       /**< since when it says so                  */
    uint32_t alert;         /**< the watch's alert on the band, its number;
                                 0 while none of its stands there       */
    uint32_t alert_ms;      /**< when one was last seen there           */
    bool     alert_blind;   /**< that alert is the missing reading's    */
    bool     owed;          /**< the sign's alert waits for a free band */
    uint32_t blind_ms;      /**< since when no reading has come         */
    bool     blind_said;    /**< this gap's alert has been posted       */
    uint32_t shown;         /**< the line's volts and state, for rev    */
    uint32_t rev;           /**< pack_watch_rev()                       */
} w;    /**< The watch's state. */

/**
 * @brief What a reading says of the pack, by the sign that stands: its way
 *        back lies past the limit that raised it.
 * @param mv the input, mV, not 0
 * @return LOW, NOT_4S, or OFF for neither
 */
static pack_watch_state_t judge(uint16_t mv)
{
    const bool was_high = w.sign == PACK_WATCH_NOT_4S;
    const bool was_low  = w.sign == PACK_WATCH_LOW;
    if (mv > (was_high ? PACK_WATCH_HIGH_BACK_MV : PACK_WATCH_HIGH_MV)) {
        return PACK_WATCH_NOT_4S;
    }
    if (mv <= PACK_WATCH_LOW_MV || (was_low && mv < PACK_WATCH_BACK_MV)) {
        return PACK_WATCH_LOW;
    }
    return PACK_WATCH_OFF;
}

/**
 * @brief Whether an alert may go on the band: nothing stands there, no
 *        alert, notice or success of another source, and no held alert,
 *        which one set now would cover.
 * @return true while the band is free
 */
static bool band_free(void) { return ui_router_alert() == NULL; }

/** @brief Take the watch's alert off the band if it still shows.  Another's
 *         has another number and stays. */
static void alert_back(void)
{
    (void)ui_router_withdraw_alert(w.alert);
    w.alert = 0u;
}

/**
 * @brief Forget the watch's alert once it is not the one on the band.
 *
 * It ran out, was tapped away or another replaced it.  Every tick, before
 * anything is posted or taken back, so no number is kept that a later alert
 * could have.
 * @param now_ms the time, ms
 */
static void alert_follow(uint32_t now_ms)
{
    if (w.alert == 0u) {
        return;
    }
    if (ui_router_alert_number() == w.alert) {
        w.alert_ms = now_ms;
    } else {
        w.alert = 0u;
    }
}

/**
 * @brief Post an alert on a free band and keep its number.
 * @param text   the text
 * @param blind  it is the missing reading's
 * @param now_ms the time, ms
 */
static void alert_post(const char *text, bool blind, uint32_t now_ms)
{
    ui_router_set_alert(text);
    w.alert       = ui_router_alert_number();
    w.alert_ms    = now_ms;
    w.alert_blind = blind;
}

/**
 * @brief The sign follows the reading once it has stood for the hold.
 * @param now_ms the time, ms
 * @return true when the sign changed
 */
static bool sign_follow(uint32_t now_ms)
{
    const pack_watch_state_t says = (w.vin_mv != 0u) ? judge(w.vin_mv)
                                                     : w.sign;
    if (says == w.sign || says != w.next) {
        w.next    = says;
        w.next_ms = now_ms;
        return false;
    }
    if (!mstime_elapsed(now_ms, w.next_ms, PACK_WATCH_HOLD_MS)) {
        return false;
    }
    w.sign = says;
    return true;
}

/**
 * @brief The alert of a sign: at once when it is new, again while it stands
 *        and PACK_WATCH_AGAIN_MS after the watch's last one left.
 *
 * Both wait for a free band, a new one until the moment it is free.  A new
 * sign takes the watch's own older alert back.  One still owed as the sign
 * goes is dropped, and one owed without a reading waits for the volts.
 * @param is_new the sign changed now
 * @param now_ms the time, ms
 */
static void sign_alert(bool is_new, uint32_t now_ms)
{
    if (is_new) {
        alert_back();
        w.owed = w.sign != PACK_WATCH_OFF;
    }
    if (w.sign == PACK_WATCH_OFF || w.vin_mv == 0u || !band_free()) {
        return;
    }
    if (w.owed || mstime_elapsed(now_ms, w.alert_ms, PACK_WATCH_AGAIN_MS)) {
        char text[UI_ALERT_MAX];
        w.owed = false;
        alert_post(pack_watch_why(text, sizeof(text)), false, now_ms);
    }
}

/**
 * @brief The alert of a missing reading: once a gap, on a free band.  A
 *        reading takes it back, or drops it while it still waits.
 * @param now_ms the time, ms
 */
static void blind_alert(uint32_t now_ms)
{
    if (w.vin_mv != 0u) {
        if (w.alert_blind) {
            alert_back();
        }
        w.alert_blind = false;
        w.blind_said  = false;
        w.blind_ms    = now_ms;
        return;
    }
    if (!w.blind_said && band_free()
        && mstime_elapsed(now_ms, w.blind_ms, PACK_WATCH_BLIND_MS)) {
        w.blind_said = true;
        alert_post(TR(ALERT_PACK_BLIND), true, now_ms);
    }
}

/** @brief Move the line's number when its volts or its state moved. */
static void rev_follow(void)
{
    /* The figures of the line: tenths of a volt, under 656, and hundredths
     * a cell, under 1639.  Neither step falls on every one of the other. */
    const uint32_t shown = ((uint32_t)pack_watch_state() << 28)
                           | ((uint32_t)w.sign << 24)
                           | ((w.vin_mv / 100u) << 12)
                           | (w.vin_mv / (10u * PACK_WATCH_CELLS));
    if (shown != w.shown) {
        w.shown = shown;
        ++w.rev;
    }
}

void pack_watch_publish(uint16_t vin_mv) { atomic_store(&s_input, vin_mv); }

uint16_t pack_watch_input_mv(void) { return (uint16_t)atomic_load(&s_input); }

void pack_watch_tick(bool on, uint16_t vin_mv, uint32_t now_ms)
{
    if (on != w.on) {
        const uint32_t rev = w.rev;
        alert_back();
        memset(&w, 0, sizeof(w));
        w.rev      = rev;
        w.on       = on;
        w.blind_ms = now_ms;
    }
    w.vin_mv = on ? vin_mv : 0u;
    if (on && ui_router_current() == SCREEN_SPLASH) {
        /* No band yet: the times start with it. */
        w.blind_ms = now_ms;
    } else if (on) {
        alert_follow(now_ms);
        blind_alert(now_ms);    /* first: a reading frees the band of it */
        sign_alert(sign_follow(now_ms), now_ms);
    }
    rev_follow();
}

pack_watch_state_t pack_watch_state(void)
{
    if (!w.on) {
        return PACK_WATCH_OFF;
    }
    if (w.vin_mv == 0u) {
        return PACK_WATCH_NO_READING;
    }
    return (w.sign != PACK_WATCH_OFF) ? w.sign : PACK_WATCH_READS;
}

pack_watch_state_t pack_watch_sign(void) { return w.sign; }

const char *pack_watch_line(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const pack_watch_state_t st = pack_watch_state();
    if (st == PACK_WATCH_NO_READING) {
        snprintf(buf, n, "%s", TR(PACK_NOT_WATCHED));
    } else if (st != PACK_WATCH_OFF) {
        /* Rounded down, so 2.999V a cell reads 2.99V, not 3.00V. */
        const unsigned cell = w.vin_mv / (10u * PACK_WATCH_CELLS);
        snprintf(buf, n, TR(PACK_LINE), w.vin_mv / 1000u,
                 (w.vin_mv % 1000u) / 100u, cell / 100u, cell % 100u);
    }
    return buf;
}

const char *pack_watch_why(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    if (w.sign == PACK_WATCH_OFF || w.vin_mv == 0u) {
        return buf;
    }
    const unsigned v = w.vin_mv / 1000u;
    const unsigned t = (w.vin_mv % 1000u) / 100u;
    const unsigned cell = w.vin_mv / (10u * PACK_WATCH_CELLS);
    if (w.sign == PACK_WATCH_NOT_4S) {
        snprintf(buf, n, TR(ALERT_PACK_HIGH), v, t);
    } else if (w.vin_mv < PACK_WATCH_DEEP_MV) {
        snprintf(buf, n, TR(ALERT_PACK_DEEP), v, t);
    } else {
        snprintf(buf, n, TR(ALERT_PACK_LOW), v, t, cell / 100u, cell % 100u);
    }
    return buf;
}

uint32_t pack_watch_rev(void) { return w.rev; }

void pack_watch_reset(void)
{
    memset(&w, 0, sizeof(w));
    pack_watch_publish(0u);
}
