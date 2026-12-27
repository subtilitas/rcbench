/**
 * @file
 * @brief The Guition JC3636K518C's input, pure: the still touch on the
 *        glass that is the K518's button, and the vibration effects it
 *        plays.  The encoder's decode is dk518_enc.h.
 *
 * The still touch: a finger held still on the glass
 * is the screen button of shared/dial/dial_button.c.
 * - Lifted before 1,000ms (DK_HOLD_MS) with no move over 20px
 *   (DK518_STILL_PX) from where it started: PRESS.
 * - Down 1,000ms: HOLD; 5,000ms the switch-off's warning, 10,000ms the
 *   forget, as on the M5Stack Dial.
 * - A move over 20px before 1,000ms ends the press: no PRESS, no TAP, no
 *   answer to an update.  The hold's clock starts again at the new point,
 *   and again with each further move over 20px: 1,000ms still there gives
 *   HOLD, once, and nothing after it, neither the warning nor the forget.
 *   So a finger that slid still switches the bench SAFE without a lift.
 *   From HOLD on the finger may move.  In the switch-off's choice the press stays the choice's and answers on its
 *   lift, moved or not.
 * - Lifted within 500ms (DK518_TAP_MS) with no move over 20px: also a TAP
 *   at the point it started, as the M5Stack Dial's glass sends one beside
 *   the screen button's PRESS.
 *
 * The update's confirming key (dk518_key_step(), dk518_key_down()) is
 * made from the still touch's events, never from the raw touch, since the
 * update's own rule (bleota) takes any short down and up as its accept and
 * any 1,000ms down as its refusal.  Only a touch that starts while the
 * offer is open (bleota's CONFIRM) moves the key:
 * - A still lift before 1,000ms: the key goes down for 50ms
 *   (DK518_KEY_PRESS_MS), which the `ota` task's 10ms polls with their
 *   2-poll debounce take as a press: the accept.
 * - Held still for 1,000ms: the key goes down until the lift, and for
 *   1,100ms (DK518_KEY_HOLD_MS) at least, so bleota's 1,000ms hold ends in
 *   the refusal whenever the finger lifts.
 * - Moved over 20px before 1,000ms: the key stays up.
 * - A window never shortens or merges: a still lift while a window runs,
 *   or within 30ms (DK518_KEY_GAP_MS) of its end, moves nothing.
 * - The offer opening or closing (an answer, its time out, a lost link),
 *   or another offer in its place (bleota's offer count), ends the
 *   window, and the touch under way moves nothing until it lifts; the key
 *   is up while no offer is open.
 * - The face must have sent that offer's question whole before a touch
 *   can count for it: an empty read of the glass counts only while the
 *   question for the offer standing is on the display (@p shown of
 *   dk518_key_step()), so no tap aimed at an earlier screen answers it.
 *   While another face covers the question (the battery's EMPTY), the
 *   key disarms: the touch under way answers nothing, and the glass must
 *   read empty again after the question returns.
 * - The offer and its identity are read before the touch controller is,
 *   on every step, and a touch counts for an offer only when a read of
 *   the glass found no finger while that offer already stood: so a
 *   finger that came down before the offer opened, however close, never
 *   answers it.
 * - The key names the offer its window was opened in
 *   (dk518_key_offer()); the `ota` task takes it for that offer alone
 *   (bleota_dev_key_for()), so an offer that replaces another between two
 *   steps gets no key from the first one's touch.
 *
 * A read of the touch controller has three results (dk518_read_t):
 * touched, not touched, failed.  dk518_glass_read() keeps the last
 * state through a failed read, so an I2C (inter-integrated circuit)
 * error never ends a press and never counts as an empty glass.  The
 * 5th failed read in a row (DK518_READ_FAILS, 100ms at the 20ms reads)
 * cancels the touch under way: dk518_still_lost() ends it without PRESS,
 * TAP or the update's accept.  A finger read after 5 such failures,
 * with no empty glass between, is taken for one that rested through them
 * (dk518_glass_again()): dk518_still_again() starts the hold's clock at
 * its point as after a move, so 1,000ms still there gives HOLD and a lift
 * nothing: no PRESS, no TAP, no warning, no forget, no answer to an
 * update.  The next touch after an empty glass is a new one.
 *
 * The glass is empty, and the finger lifted, after 2 reads in a row
 * without a finger (DK518_UP_READS, 40ms); a failed read between them
 * says nothing and leaves the count.  The lift happened at the first of
 * them: dk518_glass_ms() gives that time to the step that lifts, and while
 * the second one is out it stands at the last step before the first.  So
 * one read that missed a finger neither ends its hold nor splits it into
 * two presses, and no hold, warning or forget comes while an empty read is
 * out: they come once a read finds the finger again.  Up to 4 failed reads
 * leave the finger down, so a hold can come up to 80ms after its lift.
 *
 * The watch over the touch controller (dk518_watch_step()): the glass is
 * the K518's only button, so with a silent controller nothing on the knob
 * can switch an ARMED bench SAFE.  A gap is 5 failed reads in a row
 * (DK518_READ_FAILS) up to the next read that works: it cancels a touch,
 * so gaps that come again and again keep every HOLD from its 1,000ms.
 * - The controller is silent once a gap lasts 600ms from its first failed
 *   read (DK518_WATCH_MS), or with the second gap within 3,000ms
 *   (DK518_WATCH_AGAIN_MS).  Silent, the caller counts no detents and
 *   sends no EVENT, so the panel's loss rule takes an ARMED bench to SAFE.
 * - It answers again 1,000ms after the last gap (DK518_WATCH_CLEAR_MS),
 *   and 1,200ms after it fell silent at the earliest
 *   (DK518_WATCH_LEAST_MS): longer than the panel's 1,000ms (DK_LOST_MS),
 *   so every silence switches the bench SAFE.
 * - 500ms into a gap (DK518_WATCH_RESET_MS) the caller resets the part and
 *   writes its settings again, and every 1,000ms (DK518_WATCH_RETRY_MS)
 *   while the gap lasts.
 * Fewer failed reads in a row are no gap: the finger stays through them.
 *
 * Points are the panel's native 0 to 359; EVENT carries 0 to 239
 * (dk518_touch_scale()).
 *
 * Pure C: no clock read, no I/O; the host suite runs the same code.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "dial_button.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A move over this many native px ends a press, px. */
#define DK518_STILL_PX 20
/** @brief A lift within this long is also a TAP, ms. */
#define DK518_TAP_MS 500u
/** @brief The confirming key's press after a still lift, ms. */
#define DK518_KEY_PRESS_MS 50u
/** @brief The confirming key's least time down after a still hold, ms. */
#define DK518_KEY_HOLD_MS 1100u
/** @brief The confirming key's least time up between two windows, ms:
 *         three of the `ota` task's 10ms polls. */
#define DK518_KEY_GAP_MS 30u
/** @brief Failed reads of the touch controller in a row that cancel the
 *         touch under way. */
#define DK518_READ_FAILS 5u
/** @brief Reads without a finger in a row that lift it. */
#define DK518_UP_READS 2u
/** @brief The part is reset this long into a gap, ms. */
#define DK518_WATCH_RESET_MS 500u
/** @brief The next resets while the gap lasts, ms. */
#define DK518_WATCH_RETRY_MS 1000u
/** @brief The controller is silent this long into a gap, ms: the reset's
 *         60ms and the read after it. */
#define DK518_WATCH_MS 600u
/** @brief It is silent with a gap within this long of the one before,
 *         start to start, ms. */
#define DK518_WATCH_AGAIN_MS 3000u
/** @brief It answers again after this long without a gap, ms. */
#define DK518_WATCH_CLEAR_MS 1000u
/** @brief A silence lasts this long at least, ms: over DK_LOST_MS. */
#define DK518_WATCH_LEAST_MS 1200u
/** @brief The panel's native size, px. */
#define DK518_TOUCH_SIZE 360u

/** @brief The DRV2605's ROM effects (library 6, LRA) the K518 plays. @{ */
#define DK518_FX_TICK   26u /**< "Sharp Tick 3": a detent */
#define DK518_FX_PRESS  4u  /**< "Sharp Click 100%": PRESS taken */
#define DK518_FX_STRONG 1u  /**< "Strong Click 100%": HOLD taken, an
                                 update accepted, a tone */
#define DK518_FX_BUZZ   47u /**< "Buzz 1 100%": the 5s warning */
#define DK518_FX_DOUBLE 10u /**< "Double Click 100%": the forget, twice */
/** @} */

/** @brief One read of the touch controller. */
typedef enum {
    DK518_READ_UP = 0, /**< read: no finger on the glass */
    DK518_READ_DOWN,   /**< read: a finger, at the point given */
    DK518_READ_FAIL,   /**< the read failed: nothing is known */
} dk518_read_t;

/** @brief The glass as the reads tell it. */
typedef struct {
    bool     down;  /**< a finger is on the glass, as last known */
    uint16_t x;     /**< its column, native px */
    uint16_t y;     /**< its row, native px */
    uint8_t  fails; /**< failed reads in a row */
    uint8_t  ups;   /**< reads without a finger since the last one with
                         one, up to DK518_UP_READS */
    uint32_t up_ms; /**< when the first of them came */
    bool     lifted; /**< the last read lifted the finger */
    uint32_t step_ms; /**< the last step's time with no empty read out */
    bool     lost;  /**< DK518_READ_FAILS reads in a row failed and none
                         found a finger or the glass empty since */
    bool     again; /**< the last read found a finger while lost */
} dk518_glass_t;

/** @brief The watch over the touch controller. */
typedef struct {
    uint8_t  fails;     /**< failed reads in a row, up to
                             DK518_READ_FAILS: from there it is a gap */
    uint32_t fail_ms;   /**< the first of them */
    bool     seen;      /**< a gap began within DK518_WATCH_AGAIN_MS */
    uint32_t gap_ms;    /**< when the last gap reached DK518_READ_FAILS */
    uint32_t last_ms;   /**< the last failed read of a gap */
    bool     reset;     /**< the part was reset in this gap */
    uint32_t reset_ms;  /**< the last reset */
    bool     silent;    /**< the controller does not answer */
    uint32_t silent_ms; /**< since when */
} dk518_watch_t;

/** @brief The still touch: the button's state and the touch's. */
typedef struct {
    dial_button_t button;  /**< PRESS, HOLD, the switch-off, the forget */
    bool          down;    /**< a finger is on the glass */
    bool          moved;   /**< it moved over DK518_STILL_PX */
    uint16_t      x0;      /**< where it started, native px */
    uint16_t      y0;      /**< where it started, native px */
    uint32_t      down_ms; /**< when it started */
    bool          held;    /**< this touch was held still 1,000ms */
    bool          again;   /**< it moved, and its hold runs again from
                                hx, hy and hold_ms */
    uint16_t      hx;      /**< where that hold started, native px */
    uint16_t      hy;      /**< where that hold started, native px */
    uint32_t      hold_ms; /**< when it started */
} dk518_still_t;

/** @brief The update's confirming key. */
typedef struct {
    bool     offer;    /**< the offer is open, as the last step saw */
    uint32_t id;       /**< its identity, bleota's offer count */
    bool     clear;    /**< a read found the glass empty while this offer
                            stood */
    bool     touch_ok; /**< the touch under way started in this offer */
    bool     hold;     /**< its window lasts until the touch lifts */
    bool     on;       /**< a window was opened in this offer */
    uint32_t until;    /**< the window's end, past the lift */
} dk518_key_t;

/** @brief What a step of the still touch gives beside DIAL_BTN_* bits. */
typedef struct {
    bool    tap;   /**< a TAP: lifted within DK518_TAP_MS, still */
    uint8_t tap_x; /**< TAP: its column, 0 to 239 */
    uint8_t tap_y; /**< TAP: its row, 0 to 239 */
    bool    began; /**< a finger came down this step */
    bool    held;  /**< the touch reached DK_HOLD_MS still this step */
    bool    lifted; /**< the finger lifted this step */
    bool    still_lift; /**< lifted still, with no hold told: the press an
                             update's offer takes as its accept */
} dk518_still_out_t;

/** @brief Start with no finger on the glass.  @param s the state */
void dk518_still_init(dk518_still_t *s);

/**
 * @brief One step, every DIAL_INPUT_MS: the touch as last read.
 * @param s      the state
 * @param touch  a finger is on the glass
 * @param x      its column, native px; read while @p touch
 * @param y      its row, native px; read while @p touch
 * @param turns  detents since the last step, for the switch-off's choice
 * @param yield  an update's offer has the screen: dial_button_yield()
 *               instead of dial_button_step()
 * @param now    the time, ms (dk518_glass_ms())
 * @param out    the TAP and the still lift; may be NULL
 * @return DIAL_BTN_* bits, 0 for nothing (always 0 while @p yield)
 */
unsigned dk518_still_step(dk518_still_t *s, bool touch, uint16_t x,
                          uint16_t y, int32_t turns, bool yield,
                          uint32_t now, dk518_still_out_t *out);

/** @brief Start with no finger and no failed read.  @param g the glass */
void dk518_glass_init(dk518_glass_t *g);

/**
 * @brief Take one read of the touch controller.
 * @param g the glass
 * @param r the read's result
 * @param x the finger's column, native px; read for DK518_READ_DOWN
 * @param y its row, native px; read for DK518_READ_DOWN
 * @param now the time, ms
 * @return true when this read is the DK518_READ_FAILS-th failure in a row
 *         while a finger was down: the touch is lost, g->down is false,
 *         and the caller ends the touch with dk518_still_lost()
 */
bool dk518_glass_read(dk518_glass_t *g, dk518_read_t r, uint16_t x,
                      uint16_t y, uint32_t now);

/**
 * @brief Whether the last read found a finger that may have rested on the
 *        glass through DK518_READ_FAILS failed reads: the caller takes it
 *        with dk518_still_again() before the next dk518_still_step().
 * @param g the glass
 * @return true for the read that found it
 */
bool dk518_glass_again(const dk518_glass_t *g);

/**
 * @brief Whether the glass is empty: DK518_UP_READS reads without a finger.
 * @param g the glass
 * @return true while it is
 */
bool dk518_glass_empty(const dk518_glass_t *g);

/**
 * @brief The time for the still touch's step, called once a step: in the
 *        step that lifts the finger the first read without it, while the
 *        second is out the time of the last step before the first, else
 *        now.
 * @param g   the glass
 * @param now the time, ms
 * @return the time for dk518_still_step()
 */
uint32_t dk518_glass_ms(dk518_glass_t *g, uint32_t now);

/** @brief Start with a controller taken to answer.  @param w the watch */
void dk518_watch_init(dk518_watch_t *w);

/**
 * @brief One read of the touch controller.
 * @param w   the watch; w->silent tells whether the knob is off
 * @param ok  the read worked
 * @param now the time, ms
 * @return true when the caller resets the part now and writes its settings
 */
bool dk518_watch_step(dk518_watch_t *w, bool ok, uint32_t now);

/**
 * @brief End the touch under way without an answer: its lift, in the next
 *        dk518_still_step(), gives no PRESS, no TAP and no still lift,
 *        and the button takes it as yielded.  No effect without a finger.
 * @param s   the state
 * @param now the time, ms
 */
void dk518_still_lost(dk518_still_t *s, uint32_t now);

/**
 * @brief Go on with a finger read again after failed reads: HOLD after
 *        DK_HOLD_MS still from here, and nothing else until it lifts.
 * @param s   the state
 * @param x   its column, native px
 * @param y   its row, native px
 * @param now the time, ms
 */
void dk518_still_again(dk518_still_t *s, uint16_t x, uint16_t y,
                       uint32_t now);

/** @brief Start with the key up and no offer.  @param k the key */
void dk518_key_init(dk518_key_t *k);

/**
 * @brief One step of the update's confirming key, after
 *        dk518_still_step().
 * @param k     the key
 * @param offer the offer is open (bleota's CONFIRM), read before this
 *              step's touch read
 * @param id    its identity (bleota_dev_offer()), read with @p offer
 * @param shown the face sent the question of offer @p id whole and no
 *              other face has covered it since, read with @p offer
 * @param empty this step read the touch controller, after @p offer, and
 *              found the glass empty (dk518_glass_empty())
 * @param o     the still touch's events of this step
 * @param now   the time, ms
 * @return true when this step opened a press window: the accept's cue
 */
bool dk518_key_step(dk518_key_t *k, bool offer, uint32_t id, bool shown,
                    bool empty, const dk518_still_out_t *o, uint32_t now);

/**
 * @brief The offer the key belongs to, for bleota_dev_key_for().
 * @param k the key
 * @return the identity the last step saw
 */
uint32_t dk518_key_offer(const dk518_key_t *k);

/**
 * @brief The update's confirming key, for the `ota` task.
 * @param k   the key
 * @param now the time, ms
 * @return true while it is down
 */
bool dk518_key_down(const dk518_key_t *k, uint32_t now);

/**
 * @brief A native coordinate on EVENT's scale.
 * @param v 0 to 359; more counts as 359
 * @return v * 2 / 3, 0 to 239
 */
uint8_t dk518_touch_scale(uint16_t v);

#ifdef __cplusplus
}
#endif
