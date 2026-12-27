/**
 * @file
 * @brief The input task: the encoder on PCNT (the pulse counter), the screen
 *        and Stamp buttons, the touch controller, the gestures, the click
 *        per detent, and the EVENT packets they make.
 *
 * Every 5ms (DIAL_INPUT_MS) the task reads the encoder's count, the buttons
 * and, every 20ms, the touch controller.  It sends an EVENT at once when
 * the detent counter, a button, the touch point or a gesture changed, and
 * every 200ms (DK_KEEPALIVE_MS) when nothing did.  One gesture goes in each
 * packet; a second one waits for the next tick.  While the Dial's side of
 * the link is lost, no panel packet for 500ms (DK_DIAL_LOST_MS) or none
 * since the connection, no EVENT goes, keepalives included.
 *
 * The encoder: quadrature x4 on PCNT with its glitch filter at 1,000ns,
 * channel A on GPIO41 and B on GPIO40, 4 counts a detent.  The detent
 * follows the count with hysteresis (dk_detent_follow()): it moves when the
 * count is 3 counts from the current detent's center, so a detent counts
 * at three quarters of its travel, and a jitter of 1 count at any rest
 * position never clicks.  The encoder's count falls clockwise on the
 * Dial v1.1; DIAL_ENC_SIGN turns it so that clockwise counts up.  Where in
 * its 4 counts the encoder rests is not measured.
 *
 * The screen button (shared/dial/dial_button.c): released before 1,000ms
 * is PRESS, held for 1,000ms is HOLD (sent once, while it is down).  Held
 * for 5,000ms (DIAL_OFF_MS) it beeps at 600Hz for 150ms and the face
 * blinks red; a release before 10,000ms opens the choice OFF / KEEP ON,
 * and OFF switches the Dial off (dial_power_off()).  Held for 10,000ms it
 * forgets the bound panel and the Dial stays on.  While the warning or
 * the choice is up, a turn moves the choice's focus, clicks, and leaves
 * EVENT's counter alone; no gesture of the screen button goes to the
 * panel.  A tap on the glass is a touch of at most 500ms that moves at
 * most 24px; it is TAP at the point it started.
 *
 * What goes at the touch-down is dial_touch.h's: the cue, and on MOTOR &
 * ESC while ARMED the PRESS, which sets the throttle to 0%.  A gesture
 * waits until an EVENT took it.
 *
 * The Guition JC3636K518C (CONFIG_RCBENCH_DIAL_BOARD_K518) runs the same
 * task with its own sources (shared/dial/dk518_input.h, dk518_enc.h).  Its
 * encoder is two lines, GPIO8 low once a detent clockwise and GPIO7
 * anticlockwise, with their pull-ups.  An interrupt on every edge reads
 * both levels and the time into a ring of ENC_RING edges; every 5ms the
 * task hands them to dk518_enc_edge(), then the time to dk518_enc_poll().
 * `enc` prints the last ENC_HIST
 * edges in every build.  The CST816S is read every 20ms (dial_k518_io.c).
 * While it does not answer (dk518_watch_step()) the task resets it, counts
 * no detents and sends no EVENT.  The still touch as the screen button (dk518_still_step()), which sends
 * DK_BTN_TOUCH, never DK_BTN_STAMP, and DK_BTN_SCREEN with a PRESS of the
 * touch-down alone (dial_queue_buttons()).  The cues
 * vibrate: the touch-down, HOLD, the warning, the forget, and a still lift while
 * an update waits for its accept.  It has no mark pin.
 *
 * A test build (RCBENCH_DIAL_HOOKS) takes input from the console as well:
 * an injected turn moves the counter one detent every 20ms, and the packet
 * of each injected detent raises GPIO1 (PORT.B G1) for 1ms when it is
 * handed to the BLE stack.  With no link no packet goes, and GPIO1 stays
 * low.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "dial.h"
#include "dial_touch.h"
#include "dial_button.h"
#include "devota.h"
#if CONFIG_RCBENCH_DIAL_BOARD_K518
#include "bleota.h"
#include "dk518_enc.h"
#include "dk518_input.h"
#endif

#include "driver/gpio.h"
#include "driver/pulse_cnt.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

/** @brief +1 or -1: which way of the encoder counts up.  The count falls
 *         clockwise on the Dial v1.1, and clockwise positive is the
 *         protocol's rule. */
#define DIAL_ENC_SIGN (-1)
/** @brief PCNT's count limits; the driver accumulates past them. @{ */
#define ENC_LIMIT 1000
/** @} */
/** @brief The glitch filter, ns. */
#define ENC_GLITCH_NS 1000u
/** @brief A button's level must hold this long to count, ms. */
#define DEBOUNCE_MS 20u
/** @brief The touch controller's poll period, ms. */
#define TOUCH_MS 20u
/** @brief A tap: at most this long, ms, and this far, px. @{ */
#define TAP_MS   500u
#define TAP_MOVE 24 /**< the most a tap moves, px */
/** @} */
/** @brief An injected turn's period per detent, ms. */
#define INJ_STEP_MS 20u
/** @brief The mark's length on GPIO1, us. */
#define MARK_US 1000u
/** @brief The input task's stack, bytes. */
#define INPUT_STACK 4096u

/** @brief The log's tag. */
static const char *TAG = "input";

/** @brief A debounced button. */
typedef struct {
    int      pin;      /**< its GPIO, low when pressed */
    bool     down;     /**< the debounced state */
    bool     raw;      /**< the last level read, pressed */
    uint32_t raw_ms;   /**< when raw last changed */
} button_t;

/** @brief The input task's state. */
typedef struct {
#if CONFIG_RCBENCH_DIAL_BOARD_K518
    dk518_enc_t   enc;           /**< the encoder's decode */
    dk518_still_t still;         /**< the still touch: the screen button */
    dk518_key_t   key;           /**< the update's confirming key */
    dk518_glass_t glass;         /**< the glass as the reads tell it: a
                                      failed read keeps the last state */
    dk518_watch_t watch;         /**< whether the controller answers */
#else
    pcnt_unit_handle_t pcnt;     /**< the encoder's unit */
    int32_t   detent;            /**< the last detent read from PCNT */
    dial_button_t button;        /**< the screen button's gestures */
    bool      touch_moved;       /**< it moved more than TAP_MOVE */
    uint8_t   tx0;               /**< where the touch started */
    uint8_t   ty0;               /**< where the touch started */
    uint32_t  touch_ms;          /**< when it started */
#endif
    int16_t   counter;           /**< EVENT's counter, wrapping */
    button_t  screen;            /**< GPIO42; never down on the K518 */
    button_t  stamp;             /**< GPIO0; never down on the K518 */
    int32_t   local_turns;       /**< detents the switch-off's choice takes */
    bool      touch_down;        /**< a finger is on the glass */
    uint8_t   tx;                /**< the touch point */
    uint8_t   ty;                /**< the touch point */
    uint32_t  touch_poll_ms;     /**< the last touch read */
    dial_queue_t queue;          /**< gestures waiting for an EVENT */
    dial_touch_t touch;          /**< what the touch under way did */
    int16_t   touch_counter;     /**< the counter at the last touch_down() */
    bool      wake;              /**< the press or the finger of the start is
                                      not up yet: it is nobody's */
    uint8_t   seq;               /**< the next EVENT's seq */
    bool      sent_any;          /**< an EVENT went since start */
    int16_t   sent_counter;      /**< the last EVENT's counter */
    uint8_t   sent_buttons;      /**< the last EVENT's buttons */
    uint8_t   sent_x;            /**< the last EVENT's touch x */
    uint8_t   sent_y;            /**< the last EVENT's touch y */
    uint32_t  sent_ms;           /**< when the last EVENT went */
    bool      force;             /**< send at the next tick */
#if RCBENCH_DIAL_HOOKS
    int32_t   inj_left;          /**< injected detents still to step */
    uint32_t  inj_next_ms;       /**< when the next one steps */
    bool      inj_mark;          /**< the next packet carries one */
#endif
} input_t;

#if CONFIG_RCBENCH_DIAL_BOARD_K518
/** @brief The screen button's gestures: the still touch's. */
#define BUTTON (&s_in.still.button)
/** @brief The update's key for the `ota` task: KEY_DOWN while
 *         dk518_key_down(), and the offer it belongs to in KEY_OFFER. */
static atomic_uint_least32_t s_key;
/** @brief s_key's fields. @{ */
#define KEY_DOWN  0x80000000u
#define KEY_OFFER 0x7FFFFFFFu /**< the offer's identity, low 31 bits */
/** @} */
/** @brief The offer whose question the face last sent whole: KEY_DOWN
 *         set once one was, the identity in KEY_OFFER. */
static atomic_uint_least32_t s_shown;
#else
/** @brief The screen button's gestures. */
#define BUTTON (&s_in.button)
#endif

/** @brief The task's state; the task alone touches it. */
static input_t s_in;
/** @brief The counts the console reads. */
static dial_input_stats_t s_stats;
/** @brief The switch-off for the face: DIAL_OFF_* in bits 0-1, the
 *         blink's red half in bit 2, the focus on OFF in bit 3, the
 *         choice's seconds left in bits 8-15. */
static atomic_uint_least32_t s_off;
/** @brief Whether a detent clicks; the face and console tasks set it. */
static atomic_bool s_sound = true;
/** @brief The K518's touch controller does not answer: the knob turns
 *         nothing and sends no EVENT.  Always false on the M5Stack Dial,
 *         whose screen button is a pin. */
static atomic_bool s_touch_silent;
/** @brief The face task's view of the link: a panel packet came on this
 *         connection, and the last one's arrival, ms.  dk_link_lost() of
 *         them mutes the EVENTs. @{ */
static atomic_bool s_link_any;
static atomic_uint_least32_t s_link_ms; /**< the last panel packet, ms */
/** @} */
/** @brief Turns and touches since the start (dial_input_acts()). */
static atomic_uint_least32_t s_acts;
/** @brief When a PRESS goes, dial_view_t of the panel's model. */
static atomic_uint_least8_t s_view;

#if RCBENCH_DIAL_HOOKS
/** @brief An injected input on its way to the task. */
typedef struct {
    uint8_t kind; /**< dial_inj_kind_t */
    uint8_t x;    /**< TAP: column */
    uint8_t y;    /**< TAP: row */
    int32_t arg;  /**< TURN: detents */
} inject_t;
/** @brief The console's queue to the task. */
static QueueHandle_t s_inject;
#ifdef DIAL_PIN_MARK
/** @brief The timer that ends the mark on GPIO1. */
static esp_timer_handle_t s_mark_off;
#endif
#endif

/** @brief The ms clock, low 32 bits. @return ms since start */
static uint32_t now_ms(void)
{
    return (uint32_t)(esp_timer_get_time() / 1000);
}

void dial_input_sound(bool on)
{
    atomic_store(&s_sound, on);
}

bool dial_input_sound_on(void)
{
    return atomic_load(&s_sound);
}

uint32_t dial_input_acts(void)
{
    return (uint32_t)atomic_load(&s_acts);
}

bool dial_input_touch_silent(void)
{
    return atomic_load(&s_touch_silent);
}

void dial_input_link(bool any, uint32_t last_ms, uint8_t view)
{
    atomic_store(&s_view, view);
    /* The time first: a reader that sees any sees the time with it. */
    atomic_store(&s_link_ms, last_ms);
    atomic_store(&s_link_any, any);
}

void dial_input_stats(dial_input_stats_t *out)
{
    *out = s_stats;
}

void dial_input_off(dial_face_view_t *v)
{
    const uint32_t w = (uint32_t)atomic_load(&s_off);
    v->off = (uint8_t)(w & 3u);
    v->off_lit = (w & 4u) != 0u;
    v->off_focus = (w & 8u) != 0u;
    v->off_secs = (uint8_t)(w >> 8);
}

/**
 * @brief Queue a gesture for a packet (dial_queue_add()).
 * @param g    the gesture
 * @param x    TAP: column
 * @param y    TAP: row
 * @param stop a PRESS at the touch-down or a HOLD
 */
static void gesture_push(uint8_t g, uint8_t x, uint8_t y, bool stop)
{
    const dial_gest_t e = { g, x, y, stop, now_ms() };
    dial_queue_add(&s_in.queue, &e);
}

/**
 * @brief Move the counter by detents that turned, with a click and the
 *        link's latency back to 0; while the switch-off's warning or
 *        choice is up, the detents go to the choice instead.  With a
 *        silent touch controller nothing counts and nothing clicks: the
 *        knob must not turn what it cannot switch SAFE.
 * @param d   detents
 * @param now the time, ms
 */
static void turned(int32_t d, uint32_t now)
{
    atomic_fetch_add(&s_acts, 1u);
    if (atomic_load(&s_touch_silent)) {
        return;
    }
    if (atomic_load(&s_sound)) {
        dial_buzz_click();
    }
    if (dial_button_local(BUTTON)) {
        s_in.local_turns += d;
        return;
    }
    s_in.counter = (int16_t)(uint16_t)((uint16_t)s_in.counter + (uint16_t)d);
    dial_ble_turned(now);
}

#if !CONFIG_RCBENCH_DIAL_BOARD_K518
/**
 * @brief Debounce one button.
 * @param b   the button
 * @param now the time, ms
 * @return true when its debounced state changed
 */
static bool button_poll(button_t *b, uint32_t now)
{
    const bool raw = gpio_get_level(b->pin) == 0;
    if (raw != b->raw) {
        b->raw = raw;
        b->raw_ms = now;
    }
    if (b->down != b->raw && now - b->raw_ms >= DEBOUNCE_MS) {
        b->down = b->raw;
        return true;
    }
    return false;
}
#endif

/** @brief Whether EVENTs go: the link carries them, the panel's packets
 *         come and the touch controller answers.  @return true while they do */
static bool link_open(void)
{
    /* The face task stamps, perhaps on the other core: its stamp first, then
     * the clock.  Against the pass's clock a stamp 1ms later would read as
     * LINK LOST and hold back the gestures waiting here, the hold that
     * disarms the bench among them. */
    const bool any = atomic_load(&s_link_any);
    const uint32_t heard_ms = (uint32_t)atomic_load(&s_link_ms);
    const bool lost = dk_link_lost(any, heard_ms, now_ms());
    return dial_ble_ready() && !lost && !atomic_load(&s_touch_silent);
}

/**
 * @brief The touch-down's step after the button's: the cue and the stop
 *        (dial_touch_step()).
 * @param in    the step; its counts, panel and local as the button's rules
 *              have them, its view set here
 * @return DIAL_BTN_* bits for button_acts()
 */
static unsigned touch_down(dial_touch_in_t *in)
{
    if (atomic_load(&s_touch_silent)) {
        in->counts = false;     /* the knob is off */
        in->panel = false;
        in->local = true;
    }
    in->view = (uint8_t)dial_view_now((dial_view_t)atomic_load(&s_view),
                                      link_open());
    in->turned = s_in.counter != s_in.touch_counter;
    s_in.touch_counter = s_in.counter;
    return dial_touch_step(&s_in.touch, in);
}

/** @brief The screen button's actions, and the switch-off's state for
 *         the face.  @param act DIAL_BTN_* bits  @param now the time, ms */
static void button_acts(unsigned act, uint32_t now)
{
    dial_face_view_t v;
    if ((act & DIAL_BTN_CUE) != 0u) {
        dial_buzz_cue(DIAL_CUE_PRESS);
    }
    if ((act & DIAL_BTN_STOP) != 0u) {
        gesture_push(DK_G_PRESS, 0, 0, true);
    }
    if ((act & DIAL_BTN_PRESS) != 0u) {
        gesture_push(DK_G_PRESS, 0, 0, false);
    }
    if ((act & DIAL_BTN_HOLD) != 0u) {
        gesture_push(DK_G_HOLD, 0, 0, true);
        dial_buzz_cue(DIAL_CUE_HOLD);
    }
    if ((act & DIAL_BTN_WARN) != 0u) {
        ESP_LOGI(TAG, "5s hold: release to switch off, hold on to unbind");
        dial_buzz_cue(DIAL_CUE_WARN);
    }
    if ((act & DIAL_BTN_FORGET) != 0u) {
        ESP_LOGI(TAG, "10s hold: the bound panel is forgotten");
        dial_ble_forget();
        dial_buzz_cue(DIAL_CUE_FORGET);
    }
    if ((act & DIAL_BTN_KEEP) != 0u) {
        ESP_LOGI(TAG, "switch-off: KEEP ON");
    }
    if ((act & DIAL_BTN_OFF) != 0u) {
        ESP_LOGI(TAG, "switch-off: OFF");
        dial_power_off();
    }
    dial_button_view(BUTTON, now, &v);
    atomic_store(&s_off, (uint_least32_t)v.off | (v.off_lit ? 4u : 0u)
                             | (v.off_focus ? 8u : 0u)
                             | ((uint32_t)v.off_secs << 8));
}

#if CONFIG_RCBENCH_DIAL_BOARD_K518
/** @brief The watch over the touch controller after a read: its reset,
 *         which takes the task about 60ms, and the knob off while it is
 *         silent.  @param ok the read worked  @param now the time, ms */
static void touch_watch(bool ok, uint32_t now)
{
    const bool was = s_in.watch.silent;
    if (dk518_watch_step(&s_in.watch, ok, now)) {
        if (!was) {
            ESP_LOGW(TAG, "touch: no answer for %ums, reset",
                     (unsigned)DK518_WATCH_RESET_MS);
        }
        (void)dial_k518_touch_again();
    }
    if (s_in.watch.silent != was) {
        atomic_store(&s_touch_silent, !was);
        if (was) {
            ESP_LOGI(TAG, "touch: it answers again, the knob works");
        } else {
            ESP_LOGE(TAG, "touch: silent, the knob is off and sends "
                          "nothing");
        }
    }
}

/** @brief The touch, read every TOUCH_MS, stepped every DIAL_INPUT_MS as
 *         the still touch: the screen button, the TAP, and the update's
 *         accept.  @param now the time, ms */
static void screen_button(uint32_t now)
{
    dk518_still_out_t o;
    /* The offer first, then the glass: a touch is judged against the
     * offer that stood before it was read, never one that opened after
     * (dk518_key_step()).  Nothing below reads the offer again. */
    uint32_t id = 0u;
    const bool open = devota_offer(&id);
    /* While an update runs, its key takes the touch: no press may answer
     * a hidden choice.  The finger that lay there at the start is no input. */
    const bool yield = devota_active() || s_in.wake;
    bool empty = false;
    bool broken = false;
    if (now - s_in.touch_poll_ms >= TOUCH_MS) {
        s_in.touch_poll_ms = now;
        uint16_t nx = 0u;
        uint16_t ny = 0u;
        const dk518_read_t r = dial_k518_touch(&nx, &ny);
        if (dk518_glass_read(&s_in.glass, r, nx, ny, now)) {
            ESP_LOGW(TAG, "touch: %u failed reads, the touch is cancelled",
                     (unsigned)DK518_READ_FAILS);
            dk518_still_lost(&s_in.still, now);
            broken = true;
        }
        if (dk518_glass_again(&s_in.glass)) {
            dk518_still_again(&s_in.still, nx, ny, now);
            broken = true;
        }
        /* Reads that worked and found no finger: a failed one says
         * nothing (dk518_glass_read()). */
        empty = r == DK518_READ_UP && dk518_glass_empty(&s_in.glass);
        s_in.touch_down = s_in.glass.down;
        if (s_in.touch_down) {
            s_in.tx = dk518_touch_scale(s_in.glass.x);
            s_in.ty = dk518_touch_scale(s_in.glass.y);
        }
        touch_watch(r != DK518_READ_FAIL, now);
    }
    const unsigned act = dk518_still_step(&s_in.still, s_in.touch_down,
                                          s_in.glass.x, s_in.glass.y,
                                          s_in.local_turns, yield,
                                          dk518_glass_ms(&s_in.glass, now),
                                          &o);
    s_in.local_turns = 0;
    /* The update takes the still touch's events, never the raw touch:
     * a swipe, or a touch from before the offer, must not answer it. */
    const uint32_t shown = (uint32_t)atomic_load(&s_shown);
    const bool seen = (shown & KEY_DOWN) != 0u
                      && (shown & KEY_OFFER) == (id & KEY_OFFER);
    if (dk518_key_step(&s_in.key, open, id, seen, empty, &o, now)) {
        dial_buzz_cue(DIAL_CUE_ACCEPT);
    }
    /* The key and its offer in one word, so the `ota` task never pairs
     * one offer's key with another's identity. */
    atomic_store(&s_key, (dk518_key_down(&s_in.key, now) ? KEY_DOWN : 0u)
                             | (dk518_key_offer(&s_in.key) & KEY_OFFER));
    if (o.tap) {
        gesture_push(DK_G_TAP, o.tap_x, o.tap_y, false);
    }
    /* With an update on the display a touch counts when it can answer the
     * question; the choice's own never goes to the panel. */
    dial_touch_in_t in = {
        .down = s_in.touch_down, .broken = broken, .empty = empty,
        .counts = yield ? s_in.key.touch_ok : true,
        .panel = !yield && (broken || !s_in.still.button.own),
        .local = yield || dial_button_local(BUTTON), .act = act,
    };
    button_acts(touch_down(&in), now);
    s_in.wake = s_in.wake && !empty;
}
#else
/** @brief The screen button: PRESS and HOLD for the panel, the
 *         switch-off's warning and choice, the forget.  @param now the
 *         time, ms */
static void screen_button(uint32_t now)
{
    unsigned act = 0u;
    (void)button_poll(&s_in.screen, now);
    const bool yield = devota_active() || s_in.wake;
    if (yield) {
        /* The update's offer reads the screen button itself
         * (dial_ble.c): its press must not answer a hidden choice.  The
         * press of WAKE that switched the Dial on is no input. */
        dial_button_yield(&s_in.button, s_in.screen.down, now);
    } else {
        act = dial_button_step(&s_in.button, s_in.screen.down,
                               s_in.local_turns, now);
    }
    s_in.local_turns = 0;
    dial_touch_in_t in = {
        .down = s_in.screen.down, .counts = !yield,
        .panel = !yield && !s_in.button.own,
        .local = yield || dial_button_local(BUTTON), .act = act,
    };
    button_acts(touch_down(&in), now);
    s_in.wake = s_in.wake
                && (s_in.screen.down || gpio_get_level(DIAL_PIN_BTN) == 0);
}

/** @brief Read the touch controller every TOUCH_MS; a short touch that
 *         stays put is a TAP.  @param now the time, ms */
static void touch_poll(uint32_t now)
{
    uint8_t x = 0;
    uint8_t y = 0;
    bool down;
    if (now - s_in.touch_poll_ms < TOUCH_MS) {
        return;
    }
    s_in.touch_poll_ms = now;
    down = dial_touch_read(&x, &y);
    if (down && !s_in.touch_down) {
        s_in.touch_down = true;
        s_in.touch_moved = false;
        s_in.touch_ms = now;
        s_in.tx0 = x;
        s_in.ty0 = y;
    } else if (!down && s_in.touch_down) {
        s_in.touch_down = false;
        if (!s_in.touch_moved && now - s_in.touch_ms <= TAP_MS) {
            gesture_push(DK_G_TAP, s_in.tx0, s_in.ty0, false);
        }
    }
    if (down) {
        if (x - s_in.tx0 > TAP_MOVE || s_in.tx0 - x > TAP_MOVE
            || y - s_in.ty0 > TAP_MOVE || s_in.ty0 - y > TAP_MOVE) {
            s_in.touch_moved = true;
        }
        s_in.tx = x;
        s_in.ty = y;
    }
}
#endif

#if RCBENCH_DIAL_HOOKS
#ifdef DIAL_PIN_MARK
/** @brief End the mark on GPIO1. @param arg unused */
static void mark_off(void *arg)
{
    (void)arg;
    gpio_set_level(DIAL_PIN_MARK, 0);
}

/** @brief Raise GPIO1 for MARK_US: a packet of an injected detent went. */
static void mark(void)
{
    gpio_set_level(DIAL_PIN_MARK, 1);
    esp_timer_stop(s_mark_off);
    esp_timer_start_once(s_mark_off, MARK_US);
}
#else
/** @brief The K518 has no mark pin: GPIO1 is its cell's divider. */
static void mark(void)
{
}
#endif

bool dial_input_inject(uint8_t kind, int32_t arg, uint8_t x, uint8_t y)
{
    const inject_t i = { kind, x, y, arg };
    return s_inject != NULL && xQueueSend(s_inject, &i, 0) == pdTRUE;
}

/** @brief Take the console's injections: turns step one detent every
 *         INJ_STEP_MS.  @param now the time, ms */
static void inject_poll(uint32_t now)
{
    inject_t i;
    if (s_in.inj_left == 0 && xQueueReceive(s_inject, &i, 0) == pdTRUE) {
        switch (i.kind) {
        case DIAL_INJ_TURN:
            s_in.inj_left = i.arg;
            s_in.inj_next_ms = now;
            break;
        case DIAL_INJ_PRESS:
            gesture_push(DK_G_PRESS, 0, 0, false);
            break;
        case DIAL_INJ_HOLD:
            gesture_push(DK_G_HOLD, 0, 0, true);
            break;
        case DIAL_INJ_TAP:
            gesture_push(DK_G_TAP, i.x, i.y, false);
            break;
        default:
            s_in.force = true;
            break;
        }
    }
    if (s_in.inj_left != 0 && (int32_t)(now - s_in.inj_next_ms) >= 0) {
        const int32_t d = s_in.inj_left > 0 ? 1 : -1;
        s_in.inj_left -= d;
        s_in.inj_next_ms = now + INJ_STEP_MS;
        s_in.inj_mark = true;
        turned(d, now);
    }
}
#endif

/** @brief Build and send an EVENT when something changed or the keepalive
 *         is due.  @param now the time, ms */
static void send_poll(uint32_t now)
{
    dk_evt_t e;
    uint8_t pkt[DK_LEN_EVENT];
    bool changed;
    const bool open = link_open();
    dial_queue_age(&s_in.queue, open, now);
    dial_queue_view(&s_in.queue, (dial_view_t)atomic_load(&s_view));
    /* A stop that waits for the link asks for no EVENT until it is back. */
    const dial_gest_t *g = open ? dial_queue_front(&s_in.queue) : NULL;
    e.buttons = (uint8_t)((s_in.screen.down ? DK_BTN_SCREEN : 0u)
                          | (s_in.touch_down ? DK_BTN_TOUCH : 0u)
                          | (s_in.stamp.down ? DK_BTN_STAMP : 0u));
    e.touch_x = s_in.touch_down ? s_in.tx : 0u;
    e.touch_y = s_in.touch_down ? s_in.ty : 0u;
    changed = !s_in.sent_any || s_in.counter != s_in.sent_counter
              || e.buttons != s_in.sent_buttons || e.touch_x != s_in.sent_x
              || e.touch_y != s_in.sent_y || g != NULL || s_in.force;
    if (!changed && now - s_in.sent_ms < DK_KEEPALIVE_MS) {
        return;
    }
    if (g != NULL && g->gesture == DK_G_TAP) {
        e.touch_x = g->x;
        e.touch_y = g->y;
    }
    e.buttons = dial_queue_buttons(e.buttons, g);
    e.seq = s_in.seq;
    e.counter = s_in.counter;
    e.gesture = g != NULL ? g->gesture : (uint8_t)DK_G_NONE;
    e.ms = (uint16_t)now;
    e.echo = dial_ble_echo();
    s_in.sent_any = true;
    s_in.sent_counter = s_in.counter;
    s_in.sent_buttons = e.buttons;
    s_in.sent_x = e.touch_x;
    s_in.sent_y = e.touch_y;
    s_in.sent_ms = now;
    s_in.force = false;
    if (!open || dk_evt_encode(&e, pkt) == 0u) {
        /* No link, LINK LOST or a silent touch controller: no EVENT and no
         * keepalive, so the panel's clock runs out as the Dial's did.  The
         * turn goes stale; the panel takes the next EVENT, more than 300ms
         * later, as a new reference (DK_STALE_MS).  A stop waits
         * (dial_queue_age()). */
        ++s_stats.unsent;
        if (open) {
            dial_queue_sent(&s_in.queue);   /* it has no packet */
        }
#if RCBENCH_DIAL_HOOKS
        s_in.inj_mark = false;
#endif
        return;
    }
    ++s_in.seq;
    if (dial_ble_send_event(pkt, sizeof pkt)) {
        ++s_stats.sent;
        dial_queue_sent(&s_in.queue);
#if RCBENCH_DIAL_HOOKS
        if (s_in.inj_mark) {
            mark();
        }
#endif
    } else {
        ++s_stats.unsent;       /* its gesture goes with the next one */
    }
#if RCBENCH_DIAL_HOOKS
    s_in.inj_mark = false;
#endif
    s_stats.seq = e.seq;
    s_stats.counter = e.counter;
}

#if CONFIG_RCBENCH_DIAL_BOARD_K518
/** @brief Edges the interrupt holds for the task; a power of 2. */
#define ENC_RING 64u

/** @brief One edge: both lines' levels after it and its time. */
typedef struct {
    uint8_t  pair; /**< (GPIO8 << 1) | GPIO7 */
    uint64_t us;   /**< when, us since the start */
} enc_edge_t;

/** @brief The edges, written by the interrupt, read by the task. */
static enc_edge_t s_ring[ENC_RING];
/** @brief Edges written; the interrupt's alone. */
static atomic_uint s_ring_head;
/** @brief Edges read; the task's alone. */
static atomic_uint s_ring_tail;
/** @brief Edges dropped on a full ring since the task last looked. */
static atomic_uint s_ring_lost;
/** @brief Guards the decode and the edge history between the input task
 *         and the console. */
static portMUX_TYPE s_enc_lock = portMUX_INITIALIZER_UNLOCKED;

/** @brief Raw edges the console's `enc` shows. */
#define ENC_HIST 32u

/** @brief One raw edge as the interrupt read it, for `enc`. */
typedef struct {
    uint64_t dt;                 /**< us since the edge before */
    uint64_t lasted[DK518_LINES]; /**< us each line had its level */
    uint8_t  from;               /**< the pair before it */
    uint8_t  to;                 /**< the pair after it */
} enc_hist_t;

/** @brief The last ENC_HIST edges, oldest at s_hist_n - ENC_HIST. */
static enc_hist_t s_hist[ENC_HIST];
/** @brief Edges put in s_hist since the start. */
static uint32_t s_hist_n;
/** @brief The last edge's time, for the next one's entry, us. */
static uint64_t s_hist_us;
/** @brief Edges a full ring dropped since the start. */
static uint32_t s_lost_total;

/** @brief Both lines now.
 *  @return (GPIO8 << 1) | GPIO7, 1 for high */
static uint8_t enc_pair(void)
{
    return (uint8_t)((gpio_get_level(DIAL_PIN_ENC_CW) != 0 ? 2u : 0u)
                     | (gpio_get_level(DIAL_PIN_ENC_CCW) != 0 ? 1u : 0u));
}

/** @brief An edge on either line: both levels and the time into the ring.
 *  @param arg unused */
static void enc_isr(void *arg)
{
    (void)arg;
    const unsigned h = atomic_load_explicit(&s_ring_head,
                                            memory_order_relaxed);
    const unsigned t = atomic_load_explicit(&s_ring_tail,
                                            memory_order_acquire);
    if (h - t >= ENC_RING) {
        atomic_fetch_add_explicit(&s_ring_lost, 1u, memory_order_relaxed);
        return;
    }
    s_ring[h & (ENC_RING - 1u)] = (enc_edge_t){
        enc_pair(), (uint64_t)esp_timer_get_time()
    };
    atomic_store_explicit(&s_ring_head, h + 1u, memory_order_release);
}

/**
 * @brief One edge into the decode, and into the history for `enc`.
 * @param g the edge
 * @return the detents counted, clockwise positive
 */
static int enc_take(const enc_edge_t *g)
{
    const dk518_enc_line_t *const l = s_in.enc.line;
    portENTER_CRITICAL(&s_enc_lock);
    enc_hist_t *const e = &s_hist[s_hist_n++ % ENC_HIST];
    e->dt = g->us - s_hist_us;
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        /* An edge from before a resync lasted nothing. */
        e->lasted[i] = g->us > l[i].since ? g->us - l[i].since : 0u;
    }
    e->from = dk518_enc_pair(&s_in.enc);
    e->to = g->pair;
    s_hist_us = g->us;
    const int d = dk518_enc_edge(&s_in.enc, g->pair, g->us);
    portEXIT_CRITICAL(&s_enc_lock);
    return d;
}

/** @brief Hand the ring's edges to the decode, then the time for a line
 *         that stays low, and turn by the detents they give.  A full ring takes both lines anew.
 *  @param now the time, ms */
static void encoder_poll(uint32_t now)
{
    /* Before the ring's head: every edge up to here is in it. */
    const uint64_t us = (uint64_t)esp_timer_get_time();
    unsigned t = atomic_load_explicit(&s_ring_tail, memory_order_relaxed);
    const unsigned h = atomic_load_explicit(&s_ring_head,
                                            memory_order_acquire);
    int32_t d = 0;
    while (t != h) {
        const enc_edge_t e = s_ring[t & (ENC_RING - 1u)];
        ++t;
        d += enc_take(&e);
    }
    atomic_store_explicit(&s_ring_tail, t, memory_order_release);
    const unsigned lost = atomic_exchange_explicit(&s_ring_lost, 0u,
                                                   memory_order_relaxed);
    if (lost != 0u) {
        portENTER_CRITICAL(&s_enc_lock);
        s_lost_total += lost;
        /* The time before the levels: an edge between the two is not older
         * than the resync, and shows the level read. */
        const uint64_t since = (uint64_t)esp_timer_get_time();
        dk518_enc_resync(&s_in.enc, enc_pair(), since);
        portEXIT_CRITICAL(&s_enc_lock);
    }
    portENTER_CRITICAL(&s_enc_lock);
    d += dk518_enc_poll(&s_in.enc, us);
    portEXIT_CRITICAL(&s_enc_lock);
    if (d != 0) {
#if RCBENCH_DIAL_HOOKS
        ESP_LOGI(TAG, "detents %+ld", (long)d);
#endif
        turned(d, now);
    }
}

/** @brief us as the two arguments of "%lu.%02lu", ms.  @param us the time */
#define ENC_MS(us) (unsigned long)((us) / 1000u), \
                   (unsigned long)((us) % 1000u / 10u)

void dial_input_enc_dump(void)
{
    static const char *const k_pair[4] = { "00", "01", "10", "11" };
    enc_hist_t h[ENC_HIST];
    portENTER_CRITICAL(&s_enc_lock);
    const uint32_t n = s_hist_n;
    const uint32_t lost = s_lost_total;
    memcpy(h, s_hist, sizeof h);
    portEXIT_CRITICAL(&s_enc_lock);
    const uint32_t k = n < ENC_HIST ? n : ENC_HIST;
    printf("encoder: %lu edges since the start, the last %lu, %lu lost\n"
           "+ms since the edge before, GPIO8 and GPIO7 before>after, the "
           "level that ended\n",
           (unsigned long)n, (unsigned long)k, (unsigned long)lost);
    for (uint32_t i = 0; i < k; ++i) {
        const enc_hist_t *e = &h[(n - k + i) % ENC_HIST];
        printf("+%lu.%02lu %s>%s", ENC_MS(e->dt), k_pair[e->from & 3u],
               k_pair[e->to & 3u]);
        for (unsigned j = DK518_LINES; j-- > 0u;) {
            if ((((unsigned)e->from ^ e->to) >> j & 1u) != 0u) {
                printf("  GPIO%d %s for %lu.%02lums",
                       j == DK518_LINE_CW ? DIAL_PIN_ENC_CW
                                          : DIAL_PIN_ENC_CCW,
                       (e->from >> j & 1u) != 0u ? "high" : "low",
                       ENC_MS(e->lasted[j]));
            }
        }
        printf("\n");
    }
    printf("now GPIO%d %d, GPIO%d %d\n",
           DIAL_PIN_ENC_CW, gpio_get_level(DIAL_PIN_ENC_CW),
           DIAL_PIN_ENC_CCW, gpio_get_level(DIAL_PIN_ENC_CCW));
}

void dial_input_enc_counts(dk518_enc_t *out)
{
    portENTER_CRITICAL(&s_enc_lock);
    *out = s_in.enc;
    portEXIT_CRITICAL(&s_enc_lock);
}
#else
/** @brief Read the count and turn when the detent moved.
 *  @param now the time, ms */
static void encoder_poll(uint32_t now)
{
    int count = 0;
    if (pcnt_unit_get_count(s_in.pcnt, &count) == ESP_OK) {
        const int32_t d = dk_detent_follow(s_in.detent,
                                           (int32_t)count * DIAL_ENC_SIGN);
        if (d != s_in.detent) {
            turned(d - s_in.detent, now);
            s_in.detent = d;
        }
    }
}
#endif

/** @brief The input task: every DIAL_INPUT_MS. @param arg unused */
static void input_task(void *arg)
{
    TickType_t wake = xTaskGetTickCount();
    (void)arg;
    for (;;) {
        const uint32_t now = now_ms();
        encoder_poll(now);
#if RCBENCH_DIAL_HOOKS
        inject_poll(now);
#endif
        screen_button(now);
        if (s_in.screen.down || s_in.touch_down || s_in.stamp.down) {
            atomic_fetch_add(&s_acts, 1u);
        }
#if !CONFIG_RCBENCH_DIAL_BOARD_K518
        (void)button_poll(&s_in.stamp, now);
        touch_poll(now);
#endif
        send_poll(now);
        vTaskDelayUntil(&wake, pdMS_TO_TICKS(DIAL_INPUT_MS));
    }
}

#if CONFIG_RCBENCH_DIAL_BOARD_K518
/** @brief Both encoder lines as inputs with their pull-ups and an
 *         interrupt on every edge; the decode starts at their levels.
 *  @return true when both interrupts are on */
static bool encoder_init(void)
{
    const gpio_config_t lines = {
        .pin_bit_mask = (1ULL << DIAL_PIN_ENC_CW) | (1ULL << DIAL_PIN_ENC_CCW),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    if (gpio_config(&lines) != ESP_OK) {
        return false;
    }
    const esp_err_t svc = gpio_install_isr_service(0);
    if (svc != ESP_OK && svc != ESP_ERR_INVALID_STATE) {
        return false;
    }
    s_hist_us = (uint64_t)esp_timer_get_time();
    dk518_enc_init(&s_in.enc, enc_pair(), s_hist_us);
    return gpio_isr_handler_add(DIAL_PIN_ENC_CW, enc_isr, NULL) == ESP_OK
           && gpio_isr_handler_add(DIAL_PIN_ENC_CCW, enc_isr, NULL) == ESP_OK;
}

void dial_input_start(void)
{
    memset(&s_in, 0, sizeof s_in);
    s_in.wake = true;
    dk518_still_init(&s_in.still);
    dk518_key_init(&s_in.key);
    dk518_glass_init(&s_in.glass);
    dk518_watch_init(&s_in.watch);
    if (!encoder_init()) {
        ESP_LOGE(TAG, "the encoder's interrupts did not start");
    }
#if RCBENCH_DIAL_HOOKS
    s_inject = xQueueCreate(8, sizeof(inject_t));
#endif
    xTaskCreate(input_task, "input", INPUT_STACK, NULL, 5, NULL);
}

bool dial_input_update_key(void)
{
    return (atomic_load(&s_key) & KEY_DOWN) != 0u;
}

void dial_input_offer_shown(bool shown, uint32_t offer)
{
    atomic_store(&s_shown, shown ? KEY_DOWN | (offer & KEY_OFFER) : 0u);
}

bool dial_input_offer_key(uint32_t *offer)
{
    const uint32_t w = (uint32_t)atomic_load(&s_key);
    *offer = w & KEY_OFFER;
    return (w & KEY_DOWN) != 0u;
}
#else
/** @brief Set up PCNT for the encoder, x4 with the glitch filter.
 *  @return true when the unit runs */
static bool encoder_init(void)
{
    const pcnt_unit_config_t unit = {
        .low_limit = -ENC_LIMIT,
        .high_limit = ENC_LIMIT,
        .flags.accum_count = 1,
    };
    const pcnt_glitch_filter_config_t filter = {
        .max_glitch_ns = ENC_GLITCH_NS,
    };
    const pcnt_chan_config_t a = {
        .edge_gpio_num = DIAL_PIN_ENC_A,
        .level_gpio_num = DIAL_PIN_ENC_B,
    };
    const pcnt_chan_config_t b = {
        .edge_gpio_num = DIAL_PIN_ENC_B,
        .level_gpio_num = DIAL_PIN_ENC_A,
    };
    pcnt_channel_handle_t ca = NULL;
    pcnt_channel_handle_t cb = NULL;
    if (pcnt_new_unit(&unit, &s_in.pcnt) != ESP_OK
        || pcnt_unit_set_glitch_filter(s_in.pcnt, &filter) != ESP_OK
        || pcnt_new_channel(s_in.pcnt, &a, &ca) != ESP_OK
        || pcnt_new_channel(s_in.pcnt, &b, &cb) != ESP_OK) {
        return false;
    }
    pcnt_channel_set_edge_action(ca, PCNT_CHANNEL_EDGE_ACTION_DECREASE,
                                 PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_level_action(ca, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                  PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    pcnt_channel_set_edge_action(cb, PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                                 PCNT_CHANNEL_EDGE_ACTION_DECREASE);
    pcnt_channel_set_level_action(cb, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                  PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    gpio_pullup_en(DIAL_PIN_ENC_A);
    gpio_pullup_en(DIAL_PIN_ENC_B);
    return pcnt_unit_add_watch_point(s_in.pcnt, ENC_LIMIT) == ESP_OK
           && pcnt_unit_add_watch_point(s_in.pcnt, -ENC_LIMIT) == ESP_OK
           && pcnt_unit_enable(s_in.pcnt) == ESP_OK
           && pcnt_unit_clear_count(s_in.pcnt) == ESP_OK
           && pcnt_unit_start(s_in.pcnt) == ESP_OK;
}

void dial_input_start(void)
{
    const gpio_config_t buttons = {
        .pin_bit_mask = (1ULL << DIAL_PIN_BTN) | (1ULL << DIAL_PIN_STAMP_BTN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    memset(&s_in, 0, sizeof s_in);
    s_in.wake = true;
    dial_button_init(&s_in.button);
    s_in.screen.pin = DIAL_PIN_BTN;
    s_in.stamp.pin = DIAL_PIN_STAMP_BTN;
    gpio_config(&buttons);
    if (!encoder_init()) {
        ESP_LOGE(TAG, "the encoder's PCNT unit did not start");
    }
#if RCBENCH_DIAL_HOOKS
    {
        const gpio_config_t mark_pin = {
            .pin_bit_mask = 1ULL << DIAL_PIN_MARK,
            .mode = GPIO_MODE_OUTPUT,
        };
        const esp_timer_create_args_t off = {
            .callback = mark_off,
            .name = "mark",
        };
        gpio_set_level(DIAL_PIN_MARK, 0);
        gpio_config(&mark_pin);
        esp_timer_create(&off, &s_mark_off);
        s_inject = xQueueCreate(8, sizeof(inject_t));
    }
#endif
    xTaskCreate(input_task, "input", INPUT_STACK, NULL, 5, NULL);
}

bool dial_input_update_key(void)
{
    return gpio_get_level(DIAL_PIN_BTN) == 0;
}
#endif
