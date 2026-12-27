/**
 * @file
 * @brief FINE CENTER: a servo holds PULSE CENTER while a person sets its
 *        linkage by hand; the rest is set by a few microseconds of pulse and
 *        written into the servo as its new center (NEUTRAL).
 *
 * The states (servo_fine_state_t):
 *
 *     ARM -> CENTER -> HOLD -> SAFE -> CONNECT -> WRITE -> LEAVE
 *                       ^                                    |
 *                       +-- ADJUST -- CHECK <- CENTER <- ARM +
 *
 *  - HOLD: the servo has its pulse, PULSE CENTER + servo_fine_t.us.
 *    servo_fine_key() moves it by a step, servo_fine_zero() walks it back
 *    by the same steps, servo_fine_write() begins the write.
 *  - SAFE to LEAVE: one session of the programmer.  CONNECT reads the
 *    center the servo holds; the new one is worked out from it
 *    (servo_fine_neutral()), written and read back.  The first center read
 *    is kept for servo_fine_back().
 *  - CHECK: PULSE CENTER with the new center.  servo_fine_straight() ends
 *    it well, servo_fine_adjust() goes on at 0 from the new center,
 *    servo_fine_back() writes the first one back.
 *
 * The start is a completed 2s hold, the caller's to check.  So are the holds
 * before servo_fine_write() and servo_fine_back().
 *
 * Every end, a good one too, asks for SAFE and for the supply off in the
 * same step (servo_fine_t.pend), and nothing here asks for either again on:
 * another start does.  An end in any state of the session says what the
 * servo holds (servo_fine_held_t).
 *
 * What ends it by itself: SERVO_FINE_IDLE_MS without a touch in HOLD or
 * CHECK, window means over SERVO_FINE_PUSH_MA for SERVO_FINE_PUSH_MS, a
 * pulse the IOmcu did not take for SERVO_FINE_ACK_MS, a step that does not
 * come to its end in its time.  A resting current ends nothing: a linkage
 * that presses is what the page is there for.  It runs inside LIMIT RUN's
 * shell (servo_limrun_cfg_t.fine), which has the protections of every run:
 * the highest current, the meter's silence, the supply, STOP.
 *
 * Which way NEUTRAL turns a KST servo is not measured: SERVO_FINE_KST_SIGN
 * is SERVO_FINE_SIGN_NONE, and a write is refused with it.
 *
 * Pure: no screen, no link, no clock of its own.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "servo_test.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a tap on a key adds to the pulse, us. */
#define SERVO_FINE_STEP_US 2
/** @brief The pulse at most off PULSE CENTER, us. */
#define SERVO_FINE_MOST_US 40
/** @brief servo_fine_zero(): a step each, ms; a held key's rate, 8 a second. */
#define SERVO_FINE_WALK_MS 125u
/** @brief HOLD and CHECK end without a touch after this long, ms. */
#define SERVO_FINE_IDLE_MS 600000u
/** @brief Of that, the last part a page counts down, ms. */
#define SERVO_FINE_LAST_MS 60000u
/** @brief Window means over this, mA, ... */
#define SERVO_FINE_PUSH_MA 1000
/** @brief ... for this long end the run, ms.  Chosen, not measured: a ball
 *         link that snaps on pushes the horn for a moment. */
#define SERVO_FINE_PUSH_MS 1500u
/** @brief A pulse that the IOmcu did not take for this long ends the run, ms:
 *         after 500ms without one it gives the middle of the range by
 *         itself.  It counts from the last one taken, and the position
 *         repeats every 100ms: with the target unknown the end can come from
 *         260ms on. */
#define SERVO_FINE_ACK_MS 300u
/** @brief The bench has to read ARMED or SAFE within this of being asked,
 *         ms. */
#define SERVO_FINE_BENCH_MS 3000u
/** @brief A step of the programmer at most, ms. */
#define SERVO_FINE_PROG_MS 150000u
/** @brief At PULSE CENTER: this long before its rest counts, ms. */
#define SERVO_FINE_SETTLE_MS 1000u
/** @brief At rest: the window means within this of each other, mA, ... */
#define SERVO_FINE_REST_MA 100
/** @brief ... for this long, ms. */
#define SERVO_FINE_REST_MS 500u
/** @brief Not at rest after this long ends the run, ms. */
#define SERVO_FINE_REST_MAX_MS 6000u
/** @brief A center read back is the one sent within this, 0.1us: a step of
 *         the register is 0.2us. */
#define SERVO_FINE_SAME_DUS 3
/** @brief The centers a KST or Chaservo servo takes, 0.1us. */
#define SERVO_FINE_MIN_DUS 13600
#define SERVO_FINE_MAX_DUS 16400 /**< see SERVO_FINE_MIN_DUS */

/** @brief Which way NEUTRAL turns the shaft at a pulse that stays. */
typedef enum {
    SERVO_FINE_SIGN_NONE = 0, /**< not known: no write                   */
    SERVO_FINE_SIGN_PULSE,    /**< it is the pulse of the center: raised, it
                                   turns the shaft as a shorter pulse
                                   does                                  */
    SERVO_FINE_SIGN_CENTER,   /**< it is the place of the center: raised, it
                                   turns the shaft as a longer pulse
                                   does                                  */
} servo_fine_sign_t;

/** @brief A KST or Chaservo servo's; not measured. */
#define SERVO_FINE_KST_SIGN SERVO_FINE_SIGN_NONE

/** @brief Where the run is. */
typedef enum {
    SERVO_FINE_IDLE = 0, /**< none                                       */
    SERVO_FINE_ARM,      /**< ARMED is asked, waited for                 */
    SERVO_FINE_CENTER,   /**< to PULSE CENTER, until it rests            */
    SERVO_FINE_HOLD,     /**< it holds; the keys move it                 */
    SERVO_FINE_SAFE,     /**< SAFE is asked before the session           */
    SERVO_FINE_CONNECT,  /**< the programmer connects and reads          */
    SERVO_FINE_WRITE,    /**< it writes and reads back                   */
    SERVO_FINE_LEAVE,    /**< it gives the port back                     */
    SERVO_FINE_CHECK,    /**< PULSE CENTER with the new center           */
    SERVO_FINE_DONE,     /**< over                                       */
} servo_fine_state_t;

/** @brief Why it is over. */
typedef enum {
    SERVO_FINE_END_NONE = 0,  /**< it is not                             */
    SERVO_FINE_END_STRAIGHT,  /**< a person said the surface is straight */
    SERVO_FINE_END_STOP,      /**< STOP, STOP RUN or an OFF              */
    SERVO_FINE_END_IDLE,      /**< no touch for SERVO_FINE_IDLE_MS       */
    SERVO_FINE_END_PUSH,      /**< the current of a servo that pushes    */
    SERVO_FINE_END_PULSE,     /**< the IOmcu did not take the pulse      */
    SERVO_FINE_END_BENCH,     /**< ARMED or SAFE did not come, or went   */
    SERVO_FINE_END_REST,      /**< it did not come to rest               */
    SERVO_FINE_END_CONNECT,   /**< no servo read                         */
    SERVO_FINE_END_RANGE,     /**< the new center is one the servo does not
                                   take, or its sign is not known        */
    SERVO_FINE_END_WRITE,     /**< the write failed, or another value was
                                   read back                             */
    SERVO_FINE_END_LEAVE,     /**< the port did not come back            */
    SERVO_FINE_END_ERROR,     /**< the shell ended it: its reason counts  */
} servo_fine_end_t;

/** @brief The center in the servo. */
typedef enum {
    SERVO_FINE_HELD_OLD = 0, /**< the one it came with                   */
    SERVO_FINE_HELD_NEW,     /**< servo_fine_t.now_dus, read back        */
    SERVO_FINE_HELD_UNKNOWN, /**< not known: a write was cut or read back
                                  as nothing                             */
} servo_fine_held_t;

/** @brief What a person asks of FINE CENTER. */
typedef enum {
    SERVO_FINE_ASK_TOUCH = 0, /**< a finger anywhere: the time starts anew */
    SERVO_FINE_ASK_DOWN,      /**< `-`, a tap or a repeat                  */
    SERVO_FINE_ASK_UP,        /**< `+`                                     */
    SERVO_FINE_ASK_ZERO,      /**< TO 0                                    */
    SERVO_FINE_ASK_WRITE,     /**< the write's 2s hold is complete         */
    SERVO_FINE_ASK_ADJUST,    /**< ADJUST                                  */
    SERVO_FINE_ASK_BACK,      /**< the 2s hold of OLD CENTER BACK is       */
    SERVO_FINE_ASK_STRAIGHT,  /**< STANDS STRAIGHT                         */
} servo_fine_ask_t;

/** @brief What the servo's registers say, 0.1us. */
typedef struct {
    uint16_t neutral_dus; /**< NEUTRAL                                   */
    uint16_t lower_dus;   /**< PULSE LOWER                               */
    uint16_t upper_dus;   /**< PULSE UPPER                               */
} servo_fine_read_t;

/** @brief What the caller is to do, once; it clears it, all of it at once if
 *         it likes: nothing here is read back. */
typedef struct {
    bool     arm;       /**< switch the bench to ARMED                   */
    bool     safe;      /**< switch it to SAFE                           */
    bool     off;       /**< switch the supply off                       */
    bool     connect;   /**< the programmer's CONNECT                    */
    bool     write;     /**< write @c dus as NEUTRAL                     */
    bool     leave;     /**< the programmer's LEAVE                      */
    uint16_t dus;       /**< with @c write, 0.1us                        */
} servo_fine_do_t;

/** @brief What the caller sees of the bench in a frame. */
typedef struct {
    bool     armed;      /**< the bench reads ARMED                      */
    uint32_t ack_age_ms; /**< since the IOmcu took a position last, ms;
                              counted from the ARM's end at the earliest */
} servo_fine_in_t;

/** @brief A run.  Zeroed: none. */
typedef struct {
    uint8_t  state;      /**< a servo_fine_state_t                       */
    uint8_t  end;        /**< a servo_fine_end_t                         */
    uint8_t  held;       /**< a servo_fine_held_t                        */
    uint8_t  sign;       /**< a servo_fine_sign_t                        */
    uint16_t center_us;  /**< PULSE CENTER, us                           */
    int8_t   us;         /**< the pulse less PULSE CENTER, us            */
    int8_t   wrote_us;   /**< CHECK: what the last write took in, us; 0
                              after the first center went back           */
    bool     walk;       /**< back to 0 step by step                     */
    bool     back;       /**< the write brings the first center back     */
    bool     read;       /**< @c was_dus holds                           */
    bool     sent;       /**< a write is out, its answer is not in       */
    uint16_t sent_dus;   /**< the center the last write sent, 0.1us      */
    uint16_t was_dus;    /**< the center it came with, 0.1us             */
    uint16_t now_dus;    /**< the center as last read, 0.1us             */
    uint32_t since_ms;   /**< in this state since, ms                    */
    uint32_t drive_ms;   /**< the ARM the pulse stands by read, ms       */
    uint32_t touch_ms;   /**< the last touch, ms                         */
    uint32_t walk_ms;    /**< the last step back, ms                     */
    uint32_t push_ms;    /**< over SERVO_FINE_PUSH_MA since, ms          */
    bool     push;       /**< @c push_ms holds                           */
    bool     rest;       /**< the three below hold                       */
    uint32_t rest_ms;    /**< at rest since, ms                          */
    int32_t  rest_lo;    /**< the least window mean since, mA            */
    int32_t  rest_hi;    /**< the highest, mA                            */
    servo_fine_do_t pend; /**< what the caller is to do                  */
} servo_fine_t;

/**
 * @brief The center that turns the shaft at @p center_us to where a pulse
 *        @p d_us further had it.
 *
 * SERVO_FINE_SIGN_PULSE takes the shaft's angle as linear in the pulse from
 * NEUTRAL to PULSE LOWER and to PULSE UPPER, each side with its own end
 * angle, as LIMIT RUN and RUDDER AUTO do.
 *
 * @param r         The servo as read.
 * @param center_us PULSE CENTER, us.
 * @param d_us      The pulse less PULSE CENTER, us.
 * @param sign      Which way the servo turns.
 * @param dus       Receives the new center, 0.1us.
 * @return false for a sign not known, registers out of order, and a center
 *         outside SERVO_FINE_MIN_DUS to SERVO_FINE_MAX_DUS.
 */
bool servo_fine_neutral(const servo_fine_read_t *r, uint16_t center_us,
                        int d_us, servo_fine_sign_t sign, uint16_t *dus);

/**
 * @brief Start: ARMED is asked, then PULSE CENTER.
 * @param f         The run; one under way is left as it is.
 * @param center_us PULSE CENTER, us.
 * @param sign      Which way the servo's center turns it.
 * @param now_ms    The time, ms.
 * @return Whether it started.
 */
bool servo_fine_start(servo_fine_t *f, uint16_t center_us,
                      servo_fine_sign_t sign, uint32_t now_ms);
/** @brief Whether a run is under way.  @param f The run.
                       *  @return True when a run is under way. */
bool servo_fine_running(const servo_fine_t *f);
/** @brief Whether the servo is to have a pulse now: ARM to HOLD and CHECK.
 *  @param f The run.  @return True when the servo is to have a pulse now. */
bool servo_fine_driven(const servo_fine_t *f);
/** @brief The pulse, while servo_fine_driven().
 *  @param f The run.  @return It, us; PULSE CENTER otherwise. */
uint16_t servo_fine_pulse(const servo_fine_t *f);
/** @brief What is left without a touch, once SERVO_FINE_LAST_MS or less.
 *  @param f The run.  @param now_ms The time, ms.
 *  @return It, s, from 60 down to 1; 0 before that and in other states. */
unsigned servo_fine_left_s(const servo_fine_t *f, uint32_t now_ms);

/** @brief A frame.  @param f The run.  @param in The bench.
 *  @param now_ms The time, ms. */
void servo_fine_tick(servo_fine_t *f, const servo_fine_in_t *in,
                     uint32_t now_ms);
/** @brief A meter window.  @param f The run.  @param w It. */
void servo_fine_window(servo_fine_t *f, const servo_test_win_t *w);

/** @brief A finger on the panel, anywhere.  @param f The run.
 *  @param now_ms The time, ms. */
void servo_fine_touch(servo_fine_t *f, uint32_t now_ms);
/** @brief `-` or `+`, once a tap and once a repeat; HOLD alone.
 *  @param f The run.  @param up `+`.  @param now_ms The time, ms.
 *  @return Whether the pulse moved. */
bool servo_fine_key(servo_fine_t *f, bool up, uint32_t now_ms);
/** @brief TO 0; a key ends the walk.  @param f The run.
 *  @param now_ms The time, ms.  @return Whether it walks. */
bool servo_fine_zero(servo_fine_t *f, uint32_t now_ms);
/** @brief The write's hold is complete.  @param f The run.
 *  @param now_ms The time, ms.
 *  @return false at 0, while it walks, and in any state but HOLD. */
bool servo_fine_write(servo_fine_t *f, uint32_t now_ms);
/** @brief CHECK: `-` and `+` again, at 0.  @param f The run.
 *  @param now_ms The time, ms.  @return Whether it went there. */
bool servo_fine_adjust(servo_fine_t *f, uint32_t now_ms);
/** @brief CHECK: the hold for the first center is complete.
 *  @param f The run.  @param now_ms The time, ms.
 *  @return false when the servo holds it already, and in other states. */
bool servo_fine_back(servo_fine_t *f, uint32_t now_ms);
/** @brief STANDS STRAIGHT: HOLD at 0, or CHECK.  @param f The run.
 *  @return Whether it ended. */
bool servo_fine_straight(servo_fine_t *f);
/** @brief End it: STOP, an error.  @param f The run.
 *  @param why SERVO_FINE_END_STOP, _ERROR or what the caller saw. */
void servo_fine_stop(servo_fine_t *f, servo_fine_end_t why);

/** @brief CONNECT's answer.  @param f The run.
 *  @param r The servo; NULL for none read.  @param now_ms The time, ms. */
void servo_fine_connected(servo_fine_t *f, const servo_fine_read_t *r,
                          uint32_t now_ms);
/** @brief The write's answer.  @param f The run.
 *  @param r The servo as read back; NULL where nothing was.
 *  @param now_ms The time, ms. */
void servo_fine_written(servo_fine_t *f, const servo_fine_read_t *r,
                        uint32_t now_ms);
/** @brief The write did not go out: the servo holds what it held.
 *  @param f The run. */
void servo_fine_refused(servo_fine_t *f);
/** @brief LEAVE's answer.  @param f The run.  @param ok The port is back.
 *  @param now_ms The time, ms. */
void servo_fine_left(servo_fine_t *f, bool ok, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
