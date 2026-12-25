/*
 * FINE CENTER's states (servo_fine.h).
 *
 * Under test: the new center against a servo that takes NEUTRAL as a pulse
 * and one that takes it as a place; the keys, their limit and the walk back;
 * the way through a write to the check, back to the first center and on; a
 * wrong sign seen at the check; every end in every state asks SAFE and the
 * supply off and nothing on again; what the servo holds after a cut write;
 * the current limits, the time without a touch, a pulse not taken; the
 * clock's wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "greatest.h"

#include "servo_fine.h"

/* A servo and the bench around it. */
typedef struct {
    servo_fine_t f;
    servo_fine_read_t servo;
    servo_fine_sign_t is;       /* what the servo really does */
    servo_fine_in_t in;
    uint32_t now, win;
    int16_t ma;
    bool on;                    /* the supply */
    unsigned arms, offs, writes;
} rig_t;

/* The shaft at pulse @p us, in shares of a side's travel, -1 to 1. */
static double shaft(const servo_fine_read_t *s, servo_fine_sign_t is,
                    double us)
{
    const double p = us * 10.0, n = s->neutral_dus;
    if (is == SERVO_FINE_SIGN_CENTER) {
        return (p - 15000.0 + n - 15000.0) / 5000.0;
    }
    return p >= n ? (p - n) / (s->upper_dus - n)
                  : -(n - p) / (n - s->lower_dus);
}

static void rig_init(rig_t *g, servo_fine_sign_t sign, uint32_t t0)
{
    memset(g, 0, sizeof(*g));
    g->servo = (servo_fine_read_t){ 15000u, 10000u, 20000u };
    g->is    = sign == SERVO_FINE_SIGN_NONE ? SERVO_FINE_SIGN_PULSE : sign;
    g->now   = t0;
    g->win   = t0;
    g->ma    = 30;
    g->on    = true;
    CHECK(servo_fine_start(&g->f, 1500u, sign, t0));
}

/* What the run asked, but the programmer's steps. */
static void bench(rig_t *g)
{
    servo_fine_do_t *d = &g->f.pend;
    if (d->arm) {
        d->arm = false;
        g->in.armed = true;
        ++g->arms;
    }
    if (d->safe) {
        d->safe = false;
        g->in.armed = false;
    }
    if (d->off) {
        d->off = false;
        g->on = false;
        ++g->offs;
    }
}

/* @p ms of 10ms frames with a window each 50ms; no answer of the programmer. */
static void run(rig_t *g, uint32_t ms)
{
    for (uint32_t k = 0u; k < ms; k += 10u) {
        g->now += 10u;
        bench(g);
        g->in.supply = g->on;
        servo_fine_tick(&g->f, &g->in, g->now);
        if ((int32_t)(g->now - g->win) >= 50) {
            g->win = g->now;
            const servo_test_win_t w = { .taken_ms = g->now, .current = true,
                                         .mean_ma = g->ma, .max_ma = g->ma,
                                         .min_ma = g->ma };
            servo_fine_window(&g->f, &w);
        }
        bench(g);
    }
}

/* On to @p s, the programmer answering; false when it does not come. */
static bool to(rig_t *g, servo_fine_state_t s)
{
    for (int k = 0; k < 1000 && g->f.state != (uint8_t)s; ++k) {
        run(g, 10u);
        servo_fine_do_t *d = &g->f.pend;
        if (g->f.state == (uint8_t)s) {
            break;
        }
        if (d->connect) {
            d->connect = false;
            servo_fine_connected(&g->f, &g->servo, g->now);
        } else if (d->write) {
            d->write = false;
            ++g->writes;
            g->servo.neutral_dus = d->dus;
            servo_fine_written(&g->f, &g->servo, g->now);
        } else if (d->leave) {
            d->leave = false;
            servo_fine_left(&g->f, true, g->now);
        }
    }
    return g->f.state == (uint8_t)s;
}

static void nudge(rig_t *g, int us)
{
    for (int k = 0; k < (us < 0 ? -us : us); k += SERVO_FINE_STEP_US) {
        CHECK(servo_fine_key(&g->f, us > 0, g->now));
    }
    CHECK_EQ(g->f.us, us);
}

TEST_CASE(the_new_center_turns_the_shaft_as_the_nudged_pulse_did)
{
    static const uint16_t n[] = { 14000u, 15000u, 15002u, 15400u };
    static const uint16_t ends[][2] = { { 10000u, 20000u }, { 9000u, 21000u },
                                        { 9500u, 20500u } };
    for (unsigned i = 0u; i < 4u; ++i) {
        for (unsigned e = 0u; e < 3u; ++e) {
            for (int d = -40; d <= 40; d += 2) {
                const servo_fine_read_t old = { n[i], ends[e][0], ends[e][1] };
                servo_fine_read_t now = old;
                if (!servo_fine_neutral(&old, 1500u, d, SERVO_FINE_SIGN_PULSE,
                                        &now.neutral_dus)) {
                    CHECK(n[i] == 14000u && d > 0);  /* under 1360us */
                    continue;
                }
                const double want = shaft(&old, SERVO_FINE_SIGN_PULSE,
                                          1500 + d);
                const double is = shaft(&now, SERVO_FINE_SIGN_PULSE, 1500);
                CHECK(fabs(is - want) < 0.0003);    /* 0.1us of 500us */
            }
        }
    }
    const servo_fine_read_t r = { 15000u, 10000u, 20000u };
    uint16_t to_dus = 0u;
    CHECK(servo_fine_neutral(&r, 1500u, 40, SERVO_FINE_SIGN_PULSE, &to_dus));
    CHECK_EQ(to_dus, 14565u);
    CHECK(servo_fine_neutral(&r, 1500u, -40, SERVO_FINE_SIGN_PULSE, &to_dus));
    CHECK_EQ(to_dus, 15435u);
    CHECK(servo_fine_neutral(&r, 1500u, 40, SERVO_FINE_SIGN_CENTER, &to_dus));
    CHECK_EQ(to_dus, 15400u);
}

TEST_CASE(a_center_the_servo_does_not_take_is_refused)
{
    servo_fine_read_t r = { 16300u, 10000u, 20000u };
    uint16_t to_dus = 7u;
    CHECK(!servo_fine_neutral(&r, 1500u, 20, SERVO_FINE_SIGN_CENTER, &to_dus));
    r.neutral_dus = 13700u;
    CHECK(!servo_fine_neutral(&r, 1500u, 40, SERVO_FINE_SIGN_PULSE, &to_dus));
    r.neutral_dus = 15000u;
    CHECK(!servo_fine_neutral(&r, 1500u, 6, SERVO_FINE_SIGN_NONE, &to_dus));
    r.upper_dus = 15000u;
    CHECK(!servo_fine_neutral(&r, 1500u, 6, SERVO_FINE_SIGN_PULSE, &to_dus));
    r.upper_dus = 15060u;           /* the pulse stands at the end */
    CHECK(!servo_fine_neutral(&r, 1500u, 6, SERVO_FINE_SIGN_PULSE, &to_dus));
    r = (servo_fine_read_t){ 15000u, 15000u, 20000u };
    CHECK(!servo_fine_neutral(&r, 1500u, 6, SERVO_FINE_SIGN_PULSE, &to_dus));
    CHECK(!servo_fine_neutral(NULL, 1500u, 6, SERVO_FINE_SIGN_PULSE, &to_dus));
    CHECK(!servo_fine_neutral(&r, 1500u, 6, SERVO_FINE_SIGN_PULSE, NULL));
    CHECK_EQ(to_dus, 7u);
}

TEST_CASE(the_keys_step_to_the_limit_and_to_0_walks_back)
{
    rig_t g;
    rig_init(&g, SERVO_FINE_SIGN_PULSE, 1000u);
    CHECK(!servo_fine_key(&g.f, true, g.now));      /* not in HOLD yet */
    CHECK(to(&g, SERVO_FINE_HOLD));
    CHECK_EQ(servo_fine_pulse(&g.f), 1500u);
    nudge(&g, 40);
    CHECK_EQ(servo_fine_pulse(&g.f), 1540u);
    CHECK(!servo_fine_key(&g.f, true, g.now));
    CHECK_EQ(g.f.us, 40);
    CHECK(!servo_fine_straight(&g.f));              /* only at 0 */
    CHECK(servo_fine_zero(&g.f, g.now));
    CHECK(!servo_fine_write(&g.f, g.now));          /* not while it walks */
    int last = 40;
    for (int k = 0; k < 400 && g.f.us != 0; ++k) {
        run(&g, 10u);
        CHECK(last - g.f.us == 0 || last - g.f.us == SERVO_FINE_STEP_US);
        CHECK(servo_fine_zero(&g.f, g.now) == (g.f.us != 0));
        last = g.f.us;
    }
    CHECK_EQ(g.f.us, 0);
    CHECK(!servo_fine_zero(&g.f, g.now));
    CHECK(!servo_fine_write(&g.f, g.now));          /* grey at 0 */
    nudge(&g, -40);
    CHECK(!servo_fine_key(&g.f, false, g.now));
    CHECK(servo_fine_zero(&g.f, g.now));
    run(&g, 20u);
    CHECK_EQ(g.f.us, -38);
    CHECK(servo_fine_key(&g.f, false, g.now));      /* a key ends the walk */
    run(&g, 1000u);
    CHECK_EQ(g.f.us, -40);
    CHECK_EQ(servo_fine_pulse(&g.f), 1460u);
    CHECK_EQ(g.writes, 0u);
}

TEST_CASE(a_write_leads_to_the_check_and_the_first_center_comes_back)
{
    rig_t g;
    rig_init(&g, SERVO_FINE_SIGN_PULSE, 1000u);
    CHECK(to(&g, SERVO_FINE_HOLD));
    CHECK(!servo_fine_back(&g.f, g.now));
    CHECK(!servo_fine_adjust(&g.f, g.now));
    nudge(&g, 20);
    const double want = shaft(&g.servo, g.is, servo_fine_pulse(&g.f));
    CHECK(servo_fine_write(&g.f, g.now));
    CHECK(!servo_fine_driven(&g.f));
    CHECK(to(&g, SERVO_FINE_CHECK));
    CHECK_EQ(servo_fine_pulse(&g.f), 1500u);
    CHECK(fabs(shaft(&g.servo, g.is, 1500) - want) < 0.0003);
    CHECK_EQ(g.f.was_dus, 15000u);
    CHECK_EQ(g.f.now_dus, g.servo.neutral_dus);
    CHECK_EQ(g.f.wrote_us, 20);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_NEW);
    CHECK(!servo_fine_key(&g.f, true, g.now));      /* not at the check */

    /* Once more from there: the first center stays the one kept. */
    CHECK(servo_fine_adjust(&g.f, g.now));
    CHECK_EQ(g.f.us, 0);
    nudge(&g, -6);
    const double again = shaft(&g.servo, g.is, 1494);
    CHECK(servo_fine_write(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_CHECK));
    CHECK(fabs(shaft(&g.servo, g.is, 1500) - again) < 0.0003);
    CHECK_EQ(g.f.was_dus, 15000u);

    CHECK(servo_fine_back(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_CHECK));
    CHECK_EQ(g.servo.neutral_dus, 15000u);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_OLD);
    CHECK_EQ(g.f.wrote_us, 0);
    CHECK(!servo_fine_back(&g.f, g.now));           /* it holds it already */
    CHECK_EQ(g.writes, 3u);
    CHECK_EQ(g.offs, 0u);
    CHECK(servo_fine_straight(&g.f));
    CHECK_EQ(g.f.end, SERVO_FINE_END_STRAIGHT);
    run(&g, 20u);
    CHECK(!g.on && !g.in.armed);
}

TEST_CASE(a_wrong_sign_shows_twice_the_nudge_and_goes_back)
{
    rig_t g;
    rig_init(&g, SERVO_FINE_SIGN_PULSE, 1000u);
    g.is = SERVO_FINE_SIGN_CENTER;
    CHECK(to(&g, SERVO_FINE_HOLD));
    nudge(&g, 20);
    const double want = shaft(&g.servo, g.is, 1520);
    CHECK(servo_fine_write(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_CHECK));
    const double off = shaft(&g.servo, g.is, 1500) - want;
    CHECK(fabs(off + 2.0 * want) < 0.002);
    CHECK(servo_fine_back(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_CHECK));
    CHECK_EQ(g.servo.neutral_dus, 15000u);
}

TEST_CASE(a_sign_not_known_writes_nothing)
{
    rig_t g;
    rig_init(&g, SERVO_FINE_KST_SIGN, 1000u);
    CHECK(to(&g, SERVO_FINE_HOLD));
    nudge(&g, 6);
    CHECK(servo_fine_write(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_DONE));
    CHECK_EQ(g.f.end, SERVO_FINE_END_RANGE);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_OLD);
    CHECK_EQ(g.writes, 0u);
}

/* A rig brought to @p s. */
static void rig_at(rig_t *g, servo_fine_state_t s)
{
    rig_init(g, SERVO_FINE_SIGN_PULSE, 1000u);
    if (s == SERVO_FINE_ARM) {
        return;
    }
    if (s == SERVO_FINE_CENTER) {
        CHECK(to(g, s));
        return;
    }
    CHECK(to(g, SERVO_FINE_HOLD));
    if (s == SERVO_FINE_HOLD) {
        nudge(g, 40);
        return;
    }
    nudge(g, 6);
    CHECK(servo_fine_write(&g->f, g->now));
    if (s != SERVO_FINE_SAFE) {
        CHECK(to(g, s));
    }
}

TEST_CASE(every_end_in_every_state_switches_all_off_and_nothing_on)
{
    for (int s = SERVO_FINE_ARM; s <= SERVO_FINE_CHECK; ++s) {
        for (int why = SERVO_FINE_END_STOP; why <= SERVO_FINE_END_ERROR;
             ++why) {
            rig_t g;
            rig_at(&g, (servo_fine_state_t)s);
            CHECK_EQ(g.f.state, s);
            const unsigned arms = g.arms;
            servo_fine_stop(&g.f, (servo_fine_end_t)why);
            CHECK(g.f.pend.safe && g.f.pend.off);
            CHECK(!g.f.pend.arm && !g.f.pend.connect && !g.f.pend.write
                  && !g.f.pend.leave);
            CHECK(!servo_fine_driven(&g.f) && !servo_fine_running(&g.f));
            CHECK_EQ(servo_fine_pulse(&g.f), 1500u);
            CHECK_EQ(g.f.held, s == SERVO_FINE_WRITE ? SERVO_FINE_HELD_UNKNOWN
                               : s >= SERVO_FINE_LEAVE ? SERVO_FINE_HELD_NEW
                                                       : SERVO_FINE_HELD_OLD);
            run(&g, 10000u);
            /* Late answers of the programmer start nothing either. */
            servo_fine_connected(&g.f, &g.servo, g.now);
            servo_fine_written(&g.f, &g.servo, g.now);
            servo_fine_left(&g.f, true, g.now);
            CHECK(!servo_fine_straight(&g.f));
            run(&g, 100u);
            CHECK(!g.on && !g.in.armed);
            CHECK_EQ(g.arms, arms);
            CHECK_EQ(g.offs, 1u);
            CHECK_EQ(g.f.end, why);
        }
    }
}

TEST_CASE(a_lost_bench_ends_each_state_that_needs_it)
{
    for (int s = SERVO_FINE_ARM; s <= SERVO_FINE_CHECK; ++s) {
        const bool sess = s >= SERVO_FINE_CONNECT && s <= SERVO_FINE_LEAVE;
        rig_t g;
        rig_at(&g, (servo_fine_state_t)s);
        servo_fine_in_t in = { .armed = s != SERVO_FINE_ARM, .supply = false };
        servo_fine_tick(&g.f, &in, g.now);  /* the supply went */
        CHECK_EQ(g.f.end, sess ? SERVO_FINE_END_NONE : SERVO_FINE_END_SUPPLY);

        const bool drives = s == SERVO_FINE_CENTER || s == SERVO_FINE_HOLD
                            || s == SERVO_FINE_CHECK;
        rig_at(&g, (servo_fine_state_t)s);
        in = (servo_fine_in_t){ .armed = true, .supply = true,
                                .ack_age_ms = SERVO_FINE_ACK_MS };
        servo_fine_tick(&g.f, &in, g.now);
        CHECK_EQ(g.f.end, SERVO_FINE_END_NONE);
        rig_at(&g, (servo_fine_state_t)s);
        in.ack_age_ms = SERVO_FINE_ACK_MS + 1u;
        servo_fine_tick(&g.f, &in, g.now);  /* the pulse is not taken */
        CHECK_EQ(g.f.end, drives ? SERVO_FINE_END_PULSE : SERVO_FINE_END_NONE);

        rig_at(&g, (servo_fine_state_t)s);
        in = (servo_fine_in_t){ .armed = false, .supply = true };
        servo_fine_tick(&g.f, &in, g.now);  /* SAFE by itself */
        CHECK_EQ(g.f.end, drives ? SERVO_FINE_END_BENCH : SERVO_FINE_END_NONE);

        rig_at(&g, (servo_fine_state_t)s);
        in.armed = s != SERVO_FINE_ARM;
        servo_fine_tick(&g.f, &in, g.f.win_ms + SERVO_FINE_WIN_MS);
        CHECK_EQ(g.f.end, SERVO_FINE_END_METER);
    }
}

TEST_CASE(a_step_that_does_not_come_ends_the_run)
{
    static const struct { servo_fine_state_t s; uint32_t ms; bool armed;
                          servo_fine_end_t end; } k[] = {
        { SERVO_FINE_ARM, SERVO_FINE_BENCH_MS, false, SERVO_FINE_END_BENCH },
        { SERVO_FINE_SAFE, SERVO_FINE_BENCH_MS, true, SERVO_FINE_END_BENCH },
        { SERVO_FINE_CONNECT, SERVO_FINE_PROG_MS, false,
          SERVO_FINE_END_CONNECT },
        { SERVO_FINE_WRITE, SERVO_FINE_PROG_MS, false, SERVO_FINE_END_WRITE },
        { SERVO_FINE_LEAVE, SERVO_FINE_PROG_MS, false, SERVO_FINE_END_LEAVE },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        rig_t g;
        rig_at(&g, k[i].s);
        const servo_fine_in_t in = { .armed = k[i].armed, .supply = true };
        const uint32_t end = g.f.since_ms + k[i].ms;
        g.f.win_ms = end;
        servo_fine_tick(&g.f, &in, end - 1u);
        CHECK_EQ(g.f.end, SERVO_FINE_END_NONE);
        servo_fine_tick(&g.f, &in, end);
        CHECK_EQ(g.f.end, k[i].end);
        CHECK(g.f.pend.safe && g.f.pend.off);
    }
}

TEST_CASE(the_programmers_failures_say_what_the_servo_holds)
{
    rig_t g;
    rig_at(&g, SERVO_FINE_CONNECT);
    servo_fine_connected(&g.f, NULL, g.now);
    CHECK_EQ(g.f.end, SERVO_FINE_END_CONNECT);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_OLD);

    rig_at(&g, SERVO_FINE_WRITE);
    servo_fine_written(&g.f, NULL, g.now);
    CHECK_EQ(g.f.end, SERVO_FINE_END_WRITE);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_UNKNOWN);

    /* Refused: the old one is read back.  Torn: another one. */
    rig_at(&g, SERVO_FINE_WRITE);
    servo_fine_written(&g.f, &g.servo, g.now);
    CHECK_EQ(g.f.end, SERVO_FINE_END_WRITE);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_OLD);
    rig_at(&g, SERVO_FINE_WRITE);
    g.servo.neutral_dus = 15511u;
    servo_fine_written(&g.f, &g.servo, g.now);
    CHECK_EQ(g.f.end, SERVO_FINE_END_WRITE);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_NEW);
    CHECK_EQ(g.f.now_dus, 15511u);

    rig_at(&g, SERVO_FINE_LEAVE);
    servo_fine_left(&g.f, false, g.now);
    CHECK_EQ(g.f.end, SERVO_FINE_END_LEAVE);
    CHECK_EQ(g.f.held, SERVO_FINE_HELD_NEW);

    /* Another servo at the second session. */
    rig_at(&g, SERVO_FINE_CHECK);
    CHECK(servo_fine_back(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_CONNECT));
    g.servo.neutral_dus = 15200u;
    servo_fine_connected(&g.f, &g.servo, g.now);
    CHECK_EQ(g.f.end, SERVO_FINE_END_CONNECT);
    CHECK_EQ(g.writes, 1u);
}

TEST_CASE(the_current_ends_it_at_its_limits_and_not_before)
{
    rig_t g;
    rig_at(&g, SERVO_FINE_HOLD);
    g.ma = -(SERVO_FINE_PUSH_MA + 1);
    run(&g, SERVO_FINE_PUSH_MS - 100u);
    CHECK_EQ(g.f.end, SERVO_FINE_END_NONE);
    g.ma = SERVO_FINE_PUSH_MA;                      /* one window under */
    run(&g, 50u);
    g.ma = SERVO_FINE_PUSH_MA + 1;
    run(&g, SERVO_FINE_PUSH_MS - 100u);
    CHECK_EQ(g.f.end, SERVO_FINE_END_NONE);
    run(&g, 100u);
    CHECK_EQ(g.f.end, SERVO_FINE_END_PUSH);

    servo_test_win_t w = { .current = true };
    rig_at(&g, SERVO_FINE_HOLD);
    w.taken_ms = g.now;
    w.max_ma = SERVO_FINE_HARD_MA - 1;
    servo_fine_window(&g.f, &w);
    CHECK_EQ(g.f.end, SERVO_FINE_END_NONE);
    w.min_ma = -SERVO_FINE_HARD_MA;
    servo_fine_window(&g.f, &w);
    CHECK_EQ(g.f.end, SERVO_FINE_END_PUSH);

    rig_at(&g, SERVO_FINE_CHECK);
    w = (servo_test_win_t){ .current = true, .clipped = 1u,
                            .taken_ms = g.now };
    servo_fine_window(&g.f, &w);
    CHECK_EQ(g.f.end, SERVO_FINE_END_METER);

    /* A window without a current counts as none. */
    rig_at(&g, SERVO_FINE_HOLD);
    const uint32_t last = g.f.win_ms;
    w = (servo_test_win_t){ .taken_ms = last + 100u };
    servo_fine_window(&g.f, &w);
    CHECK_EQ(g.f.win_ms, last);
}

TEST_CASE(a_servo_that_does_not_rest_ends_the_way_to_the_center)
{
    rig_t g;
    rig_at(&g, SERVO_FINE_CENTER);
    for (int k = 0; k < 200 && servo_fine_running(&g.f); ++k) {
        g.ma = (int16_t)((k & 1) != 0 ? 400 : 100);
        run(&g, 50u);
        CHECK(g.f.state != (uint8_t)SERVO_FINE_HOLD);
    }
    CHECK_EQ(g.f.end, SERVO_FINE_END_REST);
    /* A linkage that presses rests, whatever it takes under the limit. */
    rig_at(&g, SERVO_FINE_CENTER);
    g.ma = 600;
    CHECK(to(&g, SERVO_FINE_HOLD));
}

TEST_CASE(ten_minutes_without_a_touch_end_it)
{
    static const servo_fine_state_t k[] = { SERVO_FINE_HOLD,
                                            SERVO_FINE_CHECK };
    for (unsigned i = 0u; i < 2u; ++i) {
        rig_t g;
        rig_at(&g, k[i]);
        servo_fine_touch(&g.f, g.now);
        const uint32_t t0 = g.now;
        CHECK_EQ(servo_fine_left_s(&g.f, t0), 0u);
        CHECK_EQ(servo_fine_left_s(&g.f, t0 + 539999u), 0u);
        CHECK_EQ(servo_fine_left_s(&g.f, t0 + 540000u), 60u);
        CHECK_EQ(servo_fine_left_s(&g.f, t0 + 599999u), 1u);
        CHECK_EQ(servo_fine_left_s(&g.f, t0 + 700000u), 1u);
        run(&g, 599000u);
        servo_fine_touch(&g.f, g.now);              /* at 9min 59s */
        run(&g, 599990u);
        CHECK(servo_fine_running(&g.f));
        run(&g, 10u);
        CHECK_EQ(g.f.end, SERVO_FINE_END_IDLE);
        CHECK(!g.on && !g.in.armed);
        CHECK_EQ(servo_fine_left_s(&g.f, g.now), 0u);
    }
}

TEST_CASE(the_clocks_wrap_changes_nothing)
{
    rig_t g;
    rig_init(&g, SERVO_FINE_SIGN_PULSE, 0xFFFFFFFFu - 2500u);
    CHECK(to(&g, SERVO_FINE_HOLD));
    nudge(&g, 6);
    CHECK(servo_fine_zero(&g.f, g.now));
    run(&g, 1000u);
    CHECK_EQ(g.f.us, 0);
    nudge(&g, 6);
    CHECK(servo_fine_write(&g.f, g.now));
    CHECK(to(&g, SERVO_FINE_CHECK));
    CHECK(g.now < 0x80000000u);
    run(&g, 5000u);
    CHECK_EQ(g.f.end, SERVO_FINE_END_NONE);
}

TEST_CASE(null_and_idle_are_no_run)
{
    servo_fine_t f;
    memset(&f, 0, sizeof(f));
    const servo_fine_in_t in = { .supply = true };
    servo_fine_tick(&f, &in, 5u);
    servo_fine_touch(&f, 5u);
    servo_fine_stop(&f, SERVO_FINE_END_STOP);
    CHECK_EQ(f.state, SERVO_FINE_IDLE);
    CHECK(!f.pend.off && !f.pend.safe);
    CHECK(!servo_fine_running(NULL) && !servo_fine_driven(NULL));
    CHECK(!servo_fine_start(NULL, 1500u, SERVO_FINE_SIGN_PULSE, 0u));
    CHECK(!servo_fine_key(NULL, true, 0u) && !servo_fine_zero(NULL, 0u));
    CHECK(!servo_fine_write(NULL, 0u) && !servo_fine_back(NULL, 0u));
    CHECK(!servo_fine_adjust(NULL, 0u) && !servo_fine_straight(NULL));
    CHECK_EQ(servo_fine_left_s(NULL, 0u), 0u);
    CHECK(servo_fine_start(&f, 1500u, SERVO_FINE_SIGN_PULSE, 0u));
    CHECK(!servo_fine_start(&f, 1500u, SERVO_FINE_SIGN_PULSE, 0u));
    servo_fine_tick(&f, NULL, 5u);
    servo_fine_window(&f, NULL);
    CHECK_EQ(f.state, SERVO_FINE_ARM);
}

int main(void)
{
    RUN(the_new_center_turns_the_shaft_as_the_nudged_pulse_did);
    RUN(a_center_the_servo_does_not_take_is_refused);
    RUN(the_keys_step_to_the_limit_and_to_0_walks_back);
    RUN(a_write_leads_to_the_check_and_the_first_center_comes_back);
    RUN(a_wrong_sign_shows_twice_the_nudge_and_goes_back);
    RUN(a_sign_not_known_writes_nothing);
    RUN(every_end_in_every_state_switches_all_off_and_nothing_on);
    RUN(a_lost_bench_ends_each_state_that_needs_it);
    RUN(a_step_that_does_not_come_ends_the_run);
    RUN(the_programmers_failures_say_what_the_servo_holds);
    RUN(the_current_ends_it_at_its_limits_and_not_before);
    RUN(a_servo_that_does_not_rest_ends_the_way_to_the_center);
    RUN(ten_minutes_without_a_touch_end_it);
    RUN(the_clocks_wrap_changes_nothing);
    RUN(null_and_idle_are_no_run);
    return test_summary("servo_fine");
}
