/**
 * @file
 * @brief The seam of servo_screen_arm.c: ARM's state as the SERVO screen's
 *        other files read and move it.
 *
 * The state itself is static in servo_screen_arm.c.  Whoever draws, gates
 * or runs asks here whether the bench is ARMED, an ARM is asked, or a
 * finger is on ARM; whoever posts an ARM or a DISARM, stops or leaves says
 * so here.  A function that changes what the button shows says whether it
 * counts s.arm_rev.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "gfx.h"
#include "servo_test.h"
#include "touch_types.h"
#include "ui_footer.h"
#include "ui_widgets.h"

/** @brief ARM's state at the screen's start: nothing known, nothing asked,
 *         no press. */
void svs_arm_reset(void);

/* --- what it is now ------------------------------------------------------ */

/** @brief The bench as last reported, or as the screen reads it after a
 *         leave: what the ARM button reads.  @return true while ARMED */
bool svs_armed(void);
/** @brief An ARM is posted and not answered.  @return true while it is */
bool svs_arm_asked(void);
/** @brief The button reads DISARM: ARMED, or an ARM asked and not
 *         answered.  @return true while the button reads DISARM */
static inline bool svs_arm_stops(void)
{
    return svs_armed() || svs_arm_asked();
}
/**
 * @brief Whether the commanded value follows its controls: only in UI_VALUE_LIVE.
 * The one question every input, the drawing, a run and a late callback ask:
 * not on a disarmed bench, whose pins carry no pulse, not while an ARM is
 * on its way, and not from a DISARM or a STOP until the bench reports
 * itself disarmed.
 *
 * @return true while it does
 */
bool value_live(void);
/** @brief The bench is armed for any role, the motor's included
 *         (servo_screen_set_bench_armed()).  @return true while it is */
bool svs_bench_armed(void);
/**
 * @brief Armed, asked to arm, or a finger on ARM, or the bench armed for the
 * motor: the programmer takes no port.
 *
 * @return true while any of these holds
 */
bool bench_arming(void);
/** @brief Whether ARM takes no press: the programmer or a limit run holds
 *         the port and the bench is not armed.
 * @return true when ARM is locked
 */
bool svs_arm_locked(void);
/** @brief Whether the rest is said again when the profile changes: ARMED by
 *         this screen, or its ARM on its way.  A bench the RECEIVER screen
 *         armed is left alone.
 *  @return true when a change of profile is answered with the rest */
bool svs_arm_rests(void);

/* --- asked, dropped, left ------------------------------------------------ */

/** @brief An ARM is posted: asked from now, this screen's own, with the
 *         profile in force.  @return its stamp (ui_value_new_ask()) */
uint32_t svs_arm_posted(void);
/** @brief A DISARM is posted: an ARM asked is dropped, and the ARM is this
 *         screen's no more. */
void svs_disarm_posted(void);
/** @brief An ARM asked is dropped: the panel never takes it. */
void svs_arm_dropped(void);
/**
 * @brief A DISARM or a STOP is on its way: out of LIVE, a run ends as
 *        @p why, and so does every motion.
 * @param why why a run ends, when one does
 */
void svs_arm_leave(servo_test_abort_t why);
/** @brief DISARM asked of an armed bench: the value leaves LIVE now.  Also
 *         the automatic test's end on an error (servo_test_abort_error()). */
void svs_ask_disarm(void);
/** @brief The screen is left: the button reads ARM when it comes back, a
 *         DISARM asked of an armed bench stands until the bench answers it,
 *         and the hold is dropped. */
void svs_arm_left(void);

/** @brief What a command carries changed: the profile, a pulse, the trim or
 *         TRAVEL. */
void svs_profile_moved(void);
/** @brief The pins' rest is said under the profile in force: an arm that
 *         lands says it no more. */
void svs_profile_said(void);

/* --- the hold ------------------------------------------------------------ */

/** @brief ARM / DISARM's button: the footer's middle slot.
 *  @return the button, relative to the body */
static inline gfx_rect_t svs_arm_rect(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}
/** @brief A finger is on ARM and its hold stands.
 *  @return true while the finger is down */
bool svs_arm_down(void);
/** @brief ARM's hold, for ui_action_hold() alone, which notes the fill it
 *         drew in it.  @return the hold, with its fill and flash */
ui_hold_t *svs_arm_hold(void);
/** @brief A press of ARM begins its hold; counted in s.arm_rev.
 *  @param id the contact  @param hint the hint an early release shows */
void svs_arm_hold_begin(int id, int hint);
/** @brief The hold fired and its press is spent; the flash runs on. */
void svs_arm_hold_spend(void);
/** @brief The hold and its press are dropped. */
void svs_arm_hold_drop(void);
/** @brief The finger's hold is abandoned (ui_hold_leave()).
 *  @return true when one stood */
bool svs_arm_hold_leave(void);
/** @brief A STOP: a hold under way is abandoned.  @return true when there
 *         was a press or a part of a hold */
bool svs_arm_stop(void);
/** @brief Touch events were lost: a press on DISARM is a DISARM asked. */
void svs_arm_touch_lost(void);
/**
 * @brief The moves and the release of the press on ARM.
 * @param evt the event
 * @return true when it was that press's
 */
bool svs_arm_event(const touch_event_t *evt);

/* --- the frame ----------------------------------------------------------- */

/** @brief The frame's start: an ARM the receiver's output or a programmer
 *         forbids ends, and the alert says why. */
void svs_arm_follow(void);
/** @brief The hold's frame: dropped once ARM is locked, the ARM posted when
 *         it completes, and its flash.  @param dt_s the frame, s */
void svs_arm_frame(float dt_s);
