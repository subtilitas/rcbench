/**
 * @file
 * @brief The Dial's touch-down and its waiting gestures (dial_touch.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial_touch.h"

#include <string.h>

#include "dial_button.h"

void dial_touch_reset(dial_touch_t *t)
{
    memset(t, 0, sizeof *t);
}

unsigned dial_touch_step(dial_touch_t *t, const dial_touch_in_t *in)
{
    unsigned act = in->act;
    t->turned = t->turned || (t->sent && in->turned);
    if (t->stopped || (t->sent && in->view == DIAL_VIEW_LIFT)) {
        act &= ~DIAL_BTN_PRESS;
    }
    if (!in->down) {
        if ((t->down && !in->broken) || in->empty) {
            dial_touch_reset(t);
        }
        t->down = false;
        return act;
    }
    if (!t->down) {
        /* A finger read again goes on with the touch it was, or, with none
         * known, starts one.  After a detent it is a new one: the knob may
         * have turned the throttle up under the failed reads. */
        if (!in->broken || t->turned) {
            dial_touch_reset(t);
        }
        t->down = true;
        t->counted = t->counted || in->counts;
        t->panel = t->panel || in->panel;
    }
    if (t->counted && !t->felt) {
        t->felt = true;
        act |= DIAL_BTN_CUE;
    }
    if (!t->panel || in->local) {
        return act;
    }
    if ((in->view == DIAL_VIEW_STOP && !t->stopped)
        || (in->view == DIAL_VIEW_MAYBE && !t->sent)) {
        t->sent = true;
        t->stopped = in->view == DIAL_VIEW_STOP;
        act = (act & ~DIAL_BTN_PRESS) | DIAL_BTN_STOP;
    }
    return act;
}

dial_view_t dial_view(const dk_face_t *f)
{
    if (!f->have_screen) {
        return DIAL_VIEW_STOP;
    }
    if (f->screen.face != DK_FACE_MOTOR) {
        return DIAL_VIEW_LIFT;
    }
    if (!f->have_state && !f->have_motor) {
        return DIAL_VIEW_STOP;
    }
    /* Either says ARMED: the older one costs a PRESS that does nothing. */
    const bool armed = (f->have_state
                        && (f->state.flags & DK_STA_ARMED) != 0u)
                       || (f->have_motor
                           && (f->motor.flags & DK_LIVE_ARMED) != 0u);
    return armed ? DIAL_VIEW_STOP : DIAL_VIEW_MAYBE;
}

dial_view_t dial_view_now(dial_view_t view, bool open)
{
    return !open && view == DIAL_VIEW_MAYBE ? DIAL_VIEW_STOP : view;
}

/**
 * @brief Take gesture @p i out.
 * @param q the queue
 * @param i its place, below q->n
 */
static void take_out(dial_queue_t *q, unsigned i)
{
    --q->n;
    memmove(&q->g[i], &q->g[i + 1u], (q->n - i) * sizeof q->g[0]);
}

void dial_queue_add(dial_queue_t *q, const dial_gest_t *g)
{
    if (q->n == DIAL_QUEUE_MAX && g->stop) {
        for (unsigned i = q->n; i-- > 0u;) {
            if (!q->g[i].stop) {
                take_out(q, i);
                break;
            }
        }
    }
    if (q->n < DIAL_QUEUE_MAX) {
        q->g[q->n++] = *g;
    }
}

const dial_gest_t *dial_queue_front(const dial_queue_t *q)
{
    return q->n > 0u ? &q->g[0] : NULL;
}

uint8_t dial_queue_buttons(uint8_t buttons, const dial_gest_t *g)
{
    if (g == NULL || g->gesture != DK_G_PRESS) {
        return buttons;
    }
    return (uint8_t)(g->stop ? buttons | DK_BTN_SCREEN
                             : buttons & (uint8_t)~DK_BTN_SCREEN);
}

void dial_queue_sent(dial_queue_t *q)
{
    if (q->n > 0u) {
        take_out(q, 0u);
    }
}

void dial_queue_view(dial_queue_t *q, dial_view_t view)
{
    for (unsigned i = q->n; view == DIAL_VIEW_LIFT && i-- > 0u;) {
        if (q->g[i].stop && q->g[i].gesture == DK_G_PRESS) {
            take_out(q, i);
        }
    }
}

void dial_queue_age(dial_queue_t *q, bool link, uint32_t now)
{
    for (unsigned i = q->n; i-- > 0u;) {
        /* Made after the pass read its clock: 0ms old, not 49 days. */
        const int32_t age = (int32_t)(now - q->g[i].ms);
        if (q->g[i].stop ? age >= (int32_t)DK_LOST_MS
                         : !link || age >= (int32_t)DK_STALE_MS) {
            take_out(q, i);
        }
    }
}
