/**
 * @file
 * @brief Random runs of a Dial at a panel: the input task's code
 *        (dial_touch.c, dial_button.c, dk518_input.c) every 5ms, a radio
 *        that pauses and refuses packets, a glass whose reads fail, and a
 *        panel that changes its screen and arms.  The seed is fixed.
 *
 * The failures this is about: a touch on MOTOR & ESC while ARMED that does
 * not bring the throttle to 0%; a HOLD lost or doubled; and a CENTER or a
 * SELECT from a touch that was a hold, before its DISARM or BACK.  A panel
 * that reads the stop's DK_BTN_SCREEN has none.  With one that does not it
 * is possible in one case, which the runs count apart: the panel had changed
 * its screen and the Dial had not read the SCREEN packet yet.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "dial_button.h"
#include "dial_touch.h"
#include "dk518_input.h"

/** @brief The input task's period, ms. */
#define STEP 5u
/** @brief A run's length, ms. */
#define RUN_MS 40000u
/** @brief Runs for each Dial. */
#define RUNS 300u
/** @brief The packets on the air, either way. */
#define AIR 64u

/** @brief A packet on the air: a SCREEN with ARMED, or an EVENT. */
typedef struct {
    uint32_t at;     /**< when it arrives */
    uint8_t  face;   /**< the screen; to the panel, the one the Dial knew,
                          0 for none */
    bool     armed;  /**< the bench's state */
    uint8_t  gesture; /**< dk_gesture_t */
    uint8_t  buttons; /**< DK_BTN_* */
    uint32_t touch;  /**< the touch it came from */
    uint32_t made;   /**< when it was made */
} air_t;

/** @brief Packets in order. */
typedef struct {
    air_t    p[AIR]; /**< them */
    unsigned n;      /**< how many */
    uint32_t last;   /**< the last one's arrival */
} air_q_t;

/** @brief The Dial, the radio and the panel. */
typedef struct {
    bool          bit;  /**< the panel reads a PRESS's DK_BTN_SCREEN */
    bool          k518; /**< the glass, else the button */
    uint32_t      rng;  /**< the random numbers' state */
    uint32_t      now;  /**< the time, ms; 0 is the run's start */
    dial_button_t b;    /**< the M5's button */
    dk518_still_t s;    /**< the K518's touch */
    dk518_glass_t g;    /**< its reads */
    dial_touch_t  t;    /**< the touch-down */
    dial_queue_t  q;    /**< gestures that wait */
    dk_face_t     f;    /**< the panel's model */
    uint32_t      heard; /**< the last panel packet */
    bool          turned; /**< a detent to tell */
    uint32_t      down_ms; /**< the finger's touch-down */
    uint32_t      up_ms;   /**< and its lift */
    bool          down; /**< a finger is down */
    uint32_t      touch; /**< the touches' count */
    uint32_t      read;  /**< the last one the Dial read */
    uint32_t      fail_to; /**< the glass's reads fail until */
    uint32_t      pause_to; /**< no packet arrives until */
    uint32_t      refuse_to; /**< the radio takes none until */
    uint32_t      sent_ms;   /**< the last EVENT */
    air_q_t       up;    /**< EVENTs */
    air_q_t       dn;    /**< the panel's packets */
    uint8_t       face;  /**< the panel's screen */
    bool          armed; /**< the bench */
    int           thr;   /**< the throttle, % */
    uint32_t      act_ms; /**< the panel's next change */
    uint32_t      put_ms; /**< its last packet */
    uint32_t      event_ms; /**< the last EVENT it took */
    uint32_t      moved;  /**< the last touch that moved or opened */
    bool          moved_race; /**< ahead of the SCREEN packet */
    uint32_t      held;   /**< when the last HOLD taken was made */
    bool          due;    /**< a 0% is due */
    uint32_t      due_ms; /**< since */
    /* What the runs found. */
    unsigned      stops;  /**< touches on MOTOR & ESC while ARMED */
    unsigned      missed; /**< of these, no 0% within DK_LOST_MS + 200ms */
    unsigned      holds;  /**< HOLDs made */
    unsigned      took;   /**< HOLDs the panel took */
    unsigned      twice;  /**< the same HOLD taken again */
    unsigned      gone;   /**< HOLDs dropped after DK_LOST_MS */
    unsigned      before; /**< a CENTER or SELECT before the touch's HOLD */
    unsigned      race;   /**< the same, ahead of the SCREEN packet */
    unsigned      cues;   /**< cues */
} world_t;

/** @brief A random number below @p n.  @param w the world @param n > 0
 *  @return it */
static uint32_t rnd(world_t *w, uint32_t n)
{
    w->rng = w->rng * 1664525u + 1013904223u;
    return (w->rng >> 8) % n;
}

/** @brief Put a packet on the air, behind those before it.
 *  @param q the way @param p the packet; its time is the delay
 *  @param now the time */
static void put(air_q_t *q, air_t p, uint32_t now)
{
    p.at += now;
    if (q->n > 0u && p.at < q->last) {
        p.at = q->last;
    }
    q->last = p.at;
    if (q->n < AIR) {
        q->p[q->n++] = p;
    }
}

/** @brief The next packet that arrived.  @param q the way @param w the
 *  world @param out it @return true with one */
static bool take(air_q_t *q, const world_t *w, air_t *out)
{
    if (q->n == 0u || w->now < w->pause_to || w->now < q->p[0].at) {
        return false;
    }
    *out = q->p[0];
    memmove(&q->p[0], &q->p[1], --q->n * sizeof q->p[0]);
    return true;
}

/** @brief A gesture arrives at the panel.  @param w the world
 *  @param e its EVENT */
static void panel_gesture(world_t *w, const air_t *e)
{
    if (e->gesture == DK_G_HOLD) {
        ++w->took;
        w->twice += e->made == w->held;
        w->held = e->made;
        if (w->moved == e->touch) {
            ++*(w->moved_race ? &w->race : &w->before);
        }
        w->armed = false;           /* DISARM, or BACK */
        w->due = false;
        w->thr = 0;
    } else if (e->gesture == DK_G_PRESS && w->face == DK_FACE_MOTOR) {
        w->thr = 0;
        w->due = false;
    } else if (e->gesture == DK_G_PRESS
               && !(w->bit && (e->buttons & DK_BTN_SCREEN) != 0u)
               && (w->face == DK_FACE_NAV || w->armed)) {
        w->moved = e->touch;        /* SELECT, or CENTER */
        w->moved_race = e->face != w->face;
    }
}

/** @brief The panel's step: its loss rule, EVENTs, a person at it, and
 *         the packets.  @param w the world */
static void panel_step(world_t *w)
{
    const uint8_t face = w->face;
    const bool armed = w->armed;
    air_t e;
    while (take(&w->up, w, &e)) {
        w->event_ms = w->now;
        panel_gesture(w, &e);
    }
    if (w->armed && w->now - w->event_ms >= DK_LOST_MS) {
        w->armed = false;
        w->due = false;
    }
    if (w->now >= w->act_ms) {
        static const uint8_t k_face[] = { DK_FACE_MOTOR, DK_FACE_SERVO,
                                          DK_FACE_NAV };
        w->act_ms = w->now + 300u + rnd(w, 3000u);
        if (!w->armed && rnd(w, 2u) == 0u) {
            w->face = k_face[rnd(w, 3u)];
        } else {
            w->armed = w->face != DK_FACE_NAV && rnd(w, 4u) != 0u
                       && w->now - w->event_ms < DK_STALE_MS;
        }
        if (!w->armed) {
            w->due = false;
        }
        w->thr = w->armed && w->face == DK_FACE_MOTOR ? 40 : 0;
    }
    if (w->face != face || w->armed != armed || w->now - w->put_ms >= 50u) {
        const air_t p = { .at = 10u + rnd(w, 90u), .face = w->face,
                          .armed = w->armed };
        put(&w->dn, p, w->now);
        w->put_ms = w->now;
    }
}

/** @brief Whether the Dial sends EVENTs.  @param w the world
 *  @return true while the panel's packets come */
static bool open_now(const world_t *w)
{
    return w->now - w->heard < DK_DIAL_LOST_MS;
}

/** @brief The Dial's send: the queue's rules, then an EVENT.
 *  @param w the world */
static void dial_send(world_t *w)
{
    const bool open = open_now(w);
    unsigned held = 0u;
    for (unsigned i = 0u; i < w->q.n; ++i) {
        held += w->q.g[i].gesture == DK_G_HOLD;
    }
    dial_queue_age(&w->q, open, w->now);
    dial_queue_view(&w->q, dial_view(&w->f));
    for (unsigned i = 0u; i < w->q.n; ++i) {
        held -= w->q.g[i].gesture == DK_G_HOLD;
    }
    w->gone += held;
    const dial_gest_t *g = open ? dial_queue_front(&w->q) : NULL;
    if (!open || (g == NULL && w->now - w->sent_ms < DK_KEEPALIVE_MS)) {
        return;
    }
    w->sent_ms = w->now;
    if (w->now < w->refuse_to) {
        return;
    }
    /* touch_x carries the touch's number, as the queue has no other. */
    const air_t e = {
        .at = 10u + rnd(w, 60u),
        .face = w->f.have_screen ? w->f.screen.face : 0u,
        .gesture = g != NULL ? g->gesture : (uint8_t)DK_G_NONE,
        .buttons = dial_queue_buttons(w->down && !w->k518 ? DK_BTN_SCREEN
                                                          : 0u, g),
        .touch = g == NULL ? 0u : g->x + ((uint32_t)g->y << 8),
        .made = g != NULL ? g->ms : 0u,
    };
    put(&w->up, e, w->now);
    if (g != NULL) {
        dial_queue_sent(&w->q);
    }
}

/** @brief Queue a gesture of the touch under way.  @param w the world
 *  @param g dk_gesture_t @param stop a stop */
static void push(world_t *w, uint8_t g, bool stop)
{
    const dial_gest_t e = { g, (uint8_t)w->touch, (uint8_t)(w->touch >> 8),
                            stop, w->now };
    dial_queue_add(&w->q, &e);
}

/** @brief The Dial's button or glass, one step.  @param w the world
 *  @param in the step's inputs, filled in */
static void dial_read(world_t *w, dial_touch_in_t *in)
{
    if (!w->k518) {
        in->down = w->down;
        in->act = dial_button_step(&w->b, w->down, 0, w->now);
        in->panel = !w->b.own;
        in->local = dial_button_local(&w->b);
        return;
    }
    if (w->now % 20u == 0u) {
        const dk518_read_t r = w->now < w->fail_to ? DK518_READ_FAIL
                               : w->down ? DK518_READ_DOWN : DK518_READ_UP;
        if (dk518_glass_read(&w->g, r, 180u, 180u, w->now)) {
            dk518_still_lost(&w->s, w->now);
            in->broken = true;
        }
        if (dk518_glass_again(&w->g)) {
            dk518_still_again(&w->s, 180u, 180u, w->now);
            in->broken = true;
        }
        in->empty = r == DK518_READ_UP && dk518_glass_empty(&w->g);
    }
    in->act = dk518_still_step(&w->s, w->g.down, w->g.x, w->g.y, 0, false,
                               dk518_glass_ms(&w->g, w->now), NULL);
    in->down = w->g.down;
    in->panel = in->broken || !w->s.button.own;
    in->local = dial_button_local(&w->s.button);
}

/** @brief The Dial's step: the panel's packets, the finger, the send.
 *  @param w the world */
static void dial_step(world_t *w)
{
    air_t p;
    while (take(&w->dn, w, &p)) {
        w->heard = w->now;
        w->f.have_screen = true;
        w->f.have_state = true;
        w->f.screen.face = p.face;
        w->f.state.flags = p.armed ? DK_STA_ARMED : 0u;
    }
    if (!w->down && w->now >= w->down_ms) {
        const uint32_t k = rnd(w, 4u);
        w->down = true;
        ++w->touch;
        w->up_ms = w->now + (k == 0u ? 1050u + rnd(w, 1500u)
                                     : 60u + rnd(w, 700u));
    } else if (w->down && w->now >= w->up_ms) {
        w->down = false;
        w->down_ms = w->now + 60u + rnd(w, 2500u);
    }
    dial_touch_in_t in = { .counts = true, .turned = w->turned };
    w->turned = false;
    dial_read(w, &in);
    if (w->read != w->touch && w->down && w->face == DK_FACE_MOTOR
        && w->armed && w->thr > 0 && dial_view(&w->f) == DIAL_VIEW_STOP
        && !w->due
        && (w->k518 ? w->g.down && w->g.fails == 0u && !w->g.lost
                    : true)) {
        ++w->stops;             /* the finger was read, whatever it was before */
        w->due = true;
        w->due_ms = w->now;
    }
    if (w->down && (!w->k518 || (w->g.down && w->g.fails == 0u))) {
        w->read = w->touch;
    }
    in.view = (uint8_t)dial_view_now(dial_view(&w->f), open_now(w));
    const unsigned a = dial_touch_step(&w->t, &in);
    w->cues += (a & DIAL_BTN_CUE) != 0u;
    if ((a & DIAL_BTN_STOP) != 0u) {
        push(w, DK_G_PRESS, true);
    }
    if ((a & DIAL_BTN_PRESS) != 0u) {
        push(w, DK_G_PRESS, false);
    }
    if ((a & DIAL_BTN_HOLD) != 0u) {
        ++w->holds;
        push(w, DK_G_HOLD, true);
    }
    dial_send(w);
    if (w->due && w->now - w->due_ms >= DK_LOST_MS + 200u) {
        ++w->missed;
        w->due = false;
    }
}

/** @brief One run, added to @p w's counts.  @param w the world */
static void one_run(world_t *w)
{
    w->now = 0u;
    dial_button_init(&w->b);
    dk518_still_init(&w->s);
    dk518_glass_init(&w->g);
    dial_touch_reset(&w->t);
    memset(&w->q, 0, sizeof w->q);
    memset(&w->f, 0, sizeof w->f);
    memset(&w->up, 0, sizeof w->up);
    memset(&w->dn, 0, sizeof w->dn);
    w->down = false;
    w->down_ms = 300u;
    w->fail_to = w->pause_to = w->refuse_to = 0u;
    w->heard = w->sent_ms = w->act_ms = w->put_ms = w->event_ms = 0u;
    w->face = DK_FACE_NAV;
    w->armed = w->due = false;
    w->moved = w->held = 0u;
    w->touch = w->read = 0u;
    for (; w->now < RUN_MS; w->now += STEP) {
        if (w->now < RUN_MS - 3000u) {
            if (w->now >= w->pause_to && rnd(w, 1200u) == 0u) {
                w->pause_to = w->now + rnd(w, 1300u);
            }
            if (w->now >= w->refuse_to && rnd(w, 1200u) == 0u) {
                w->refuse_to = w->now + rnd(w, 700u);
            }
            if (w->now >= w->fail_to && rnd(w, 600u) == 0u) {
                w->fail_to = w->now + rnd(w, 400u);
            }
            w->turned = rnd(w, 40u) == 0u;
            if (w->turned && w->armed && w->face == DK_FACE_MOTOR) {
                w->thr += 5;
            }
        }
        panel_step(w);
        dial_step(w);
    }
    /* What still waits or flies is neither lost nor taken. */
    for (unsigned i = 0u; i < w->q.n; ++i) {
        w->holds -= w->q.g[i].gesture == DK_G_HOLD;
    }
    for (unsigned i = 0u; i < w->up.n; ++i) {
        w->holds -= w->up.p[i].gesture == DK_G_HOLD;
    }
}

TEST_CASE(every_stop_stops_and_a_hold_moves_nothing_first)
{
    for (int k = 0; k < 4; ++k) {
        static world_t w;
        memset(&w, 0, sizeof w);
        w.k518 = (k & 1) != 0;
        w.bit = k >= 2;
        w.rng = 20261227u;
        for (unsigned i = 0u; i < RUNS; ++i) {
            one_run(&w);
        }
        printf("%s, %s panel: %u stops, %u missed; %u holds, %u taken, %u twice, %u "
               "after 1,000ms; first a CENTER or SELECT: %u, %u in the "
               "SCREEN packet's time\n", w.k518 ? "K518" : "M5",
               w.bit ? "this" : "older", w.stops,
               w.missed, w.holds, w.took, w.twice, w.gone, w.before, w.race);
        CHECK(w.stops > 300u);
        CHECK_EQ(w.missed, 0u);
        CHECK(w.took > 300u);
        CHECK_EQ(w.twice, 0u);
        CHECK_EQ(w.took + w.gone, w.holds);
        CHECK_EQ(w.before, 0u);
        CHECK(w.bit ? w.race == 0u : w.race < w.holds / 50u);
    }
}

int main(void)
{
    RUN(every_stop_stops_and_a_hold_moves_nothing_first);
    return test_summary("dial_runs");
}
