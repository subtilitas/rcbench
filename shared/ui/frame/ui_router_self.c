/**
 * @file
 * @brief The screens the panel opens by itself (ui_screen.h): what each
 *        waits for, and the time one takes no press after it opened.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ui_router_int.h"

#include "shot_hold.h"
#include "ui_screen.h"

/** @brief The waits' and the guard's state. */
typedef struct {
    bool  after_ask; /**< ui_router_goto_after() waits since the last frame */
    float after_s;   /**< how long it has waited, s                         */
    float guard_s;   /**< what is left of ui_router_guard(), s              */
    bool  guard_new; /**< it began, and no frame ran since                  */
} router_self_t;

/** @brief The one state, render task only. */
static router_self_t self;

void ui_router_self_reset(void) { self = (router_self_t){ 0 }; }

bool ui_router_goto_self(ui_screen_id_t id, ui_self_t kind)
{
    const bool stop = ui_router_status()->stop_latched
                      || ui_router_stop_down();
    if (shot_hold_glass_clear() ? (stop && kind == UI_SELF_OFFER)
                                : (stop || !shot_hold_glass_free())) {
        return false;
    }
    ui_router_goto(id);
    if (ui_router_current() != id) {
        return false;               /* the LA image keeps it shut */
    }
    if (kind == UI_SELF_OFFER) {
        ui_router_guard();
    }
    return true;
}

bool ui_router_goto_after(ui_screen_id_t id, bool held)
{
    if (held && self.after_s * 1000.0f < (float)UI_AFTER_MS) {
        self.after_ask = true;
        return false;
    }
    ui_router_goto(id);
    return ui_router_current() == id;
}

void ui_router_guard(void)
{
    self.guard_s = (float)UI_GUARD_MS / 1000.0f;
    self.guard_new = true;
    ui_router_invalidate();
}

void ui_router_guard_end(void) { self.guard_s = 0.0f; }

bool ui_router_guarded(void) { return self.guard_s > 0.0f; }

void ui_router_self_tick(float dt_s)
{
    self.after_s = self.after_ask ? self.after_s + dt_s : 0.0f;
    self.after_ask = false;
    if (self.guard_new) {
        self.guard_new = false;     /* this frame began before it */
    } else if (self.guard_s > 0.0f) {
        self.guard_s -= dt_s;
        if (self.guard_s <= 0.0f) {
            ui_router_invalidate();
        }
    }
}
