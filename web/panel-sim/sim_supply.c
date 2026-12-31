/**
 * @file
 * @brief The browser simulator's supply: the panel's model of a supply on a
 *        servo-like load, as panel_supply.c runs it while the model is the
 *        supply.  The set points under the screen's caps, an ON judged by
 *        cmd_on_judge(), an OFF, every stop and a change of the supply in
 *        SETUP cutting the output, a step every 1/PANEL_SAMPLE_HZ (50ms),
 *        the trips.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sim_supply.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "cmd_say.h"
#include "servo_source.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_text.h"

/** @brief The step, ms: PANEL_SAMPLE_HZ (panel_samples.h) is 20. */
#define SIM_SUPPLY_STEP_MS 50u

/** @brief The model, its last reading and the trips, as s_supply_sim,
 *         s_supply and s_supply_trip. */
static supply_sim_t s_sim;
static supply_state_t s_st;        /**< see s_sim */
static supply_trip_t s_trip;       /**< see s_sim */
/** @brief The output is on, as s_supply_on. */
static bool s_on;
/** @brief The first reading of a run starts the extremes. */
static bool s_fresh;
/** @brief When the last step was taken and the totals counted, ms. */
static uint32_t s_step_ms;
/** @brief The stop count the output has answered. */
static uint32_t s_stops_served;
/** @brief OFFs asked, and one not yet applied. */
static uint32_t s_offs;
static bool s_off_request;         /**< see s_offs */
/** @brief An ON waiting for the pass, with its counts. */
static bool s_on_request;
static cmd_on_counts_t s_on_asked; /**< see s_on_request */
/** @brief The levels the screen published, as s_supply_set_mv and the
 *         limits; read by the pass. */
static float s_set_v, s_set_i;
static supply_limits_t s_lim;      /**< see s_set_v */
/** @brief The samples for the render side, as s_supply_q. */
static supply_state_t s_q[SIM_SUPPLY_Q];
static int s_q_head;               /**< the oldest sample */
static int s_q_count;              /**< samples waiting */
/** @brief The servo rail's meter, as s_servo_source: the model while no
 *         IOmcu answers. */
static servo_source_t s_src;
/** @brief The example's servo: its load replaces the model's. */
static bool s_example;
/** @brief The horn's angle and where it goes, deg; the current over the
 *         rest while it travels, A. */
static float s_horn, s_horn_goal;
static float s_rise;              /**< see s_horn */
/** @brief The example servo's current at rest, A. */
#define SIM_EX_REST_A 0.12f
/** @brief What it draws more while the horn travels, A. */
#define SIM_EX_MOVE_A 0.55f
/** @brief How fast the horn travels: 60 degrees in 0.18s. */
#define SIM_EX_DEG_PER_S 333.0f
/** @brief How fast the rise falls off once the horn stands, s. */
#define SIM_EX_TAU_S 0.08f
/** @brief The trip's alert, kept for the pass's return. */
static char s_line[96];
/** @brief SETUP's PD mini as the last pass read it, its edits, and whether
 *         a pass has read it (supply_real_follow()). */
static uint32_t s_wiring, s_edits;
static bool s_real, s_wiring_read;  /**< see s_wiring */

void sim_supply_init(uint32_t now_ms)
{
    supply_sim_init(&s_sim);
    memset(&s_st, 0, sizeof(s_st));
    supply_sim_step(&s_sim, 0.0f, &s_st);
    supply_trip_reset(&s_trip);
    s_on = false;
    s_step_ms = now_ms;
    s_set_v = s_sim.set_v;
    s_set_i = s_sim.set_i;
    s_lim = supply_screen_limits();
    servo_source_init(&s_src);
}

void sim_supply_levels(void)
{
    s_lim = supply_screen_limits();
    s_set_v = supply_screen_set_v();
    s_set_i = supply_screen_set_i();
}

void sim_supply_cmd(const supply_cmd_t *c, const cmd_on_counts_t *asked)
{
    if (c->reset) {
        supply_reset_peaks(&s_st);
    }
    /* The module's RESET switches the PD mini's output off first
     * (apply_supply_cmd()). */
    if (c->off || (c->module_reset && s_real)) {
        /* send_cmd(): an OFF acts through its flag. */
        ++s_offs;
        s_off_request = true;
        s_on_request = false;
    } else if (c->on) {
        s_on_request = true;
        s_on_asked = *asked;
        s_on_asked.offs = s_offs;
        s_on_asked.edits = s_edits;
    }
}

/** @brief supply_switch() (panel_supply.c) with the model as the supply. */
static void supply_switch(bool on, uint32_t now_ms)
{
    if (s_on == on) {
        return;
    }
    s_on = on;
    supply_sim_output(&s_sim, on);
    s_st.output = on;
    if (on) {
        supply_reset_totals(&s_st);
        supply_trip_reset(&s_trip);
        s_st.trip = (uint8_t)SUPPLY_TRIP_NONE;
        s_fresh = true;
        s_step_ms = now_ms;
    }
}

/** @brief supply_follow_set(): the set points under the caps. */
static void follow_set(void)
{
    const float v = (s_set_v > s_lim.v_max) ? s_lim.v_max : s_set_v;
    const float i = (s_set_i > s_lim.i_max) ? s_lim.i_max : s_set_i;
    supply_sim_set(&s_sim, v, i);
    s_st.set_v = s_sim.set_v;
    s_st.set_i = s_sim.set_i;
}

/** @brief A sample for the render side; the oldest goes on a full queue. */
static void queue_sample(void)
{
    if (s_q_count == SIM_SUPPLY_Q) {
        s_q_head = (s_q_head + 1) % SIM_SUPPLY_Q;
        --s_q_count;
    }
    s_q[(s_q_head + s_q_count) % SIM_SUPPLY_Q] = s_st;
    ++s_q_count;
}

/**
 * @brief on_counts() (panel_supply.c): whether the ON still counts.
 * @param now  the counts now
 * @param held an operator's STOP stands
 * @param out  takes the alert of a refusal
 * @return true to switch on
 */
static bool on_judged(const cmd_on_counts_t *now, bool held,
                      sim_supply_out_t *out)
{
    cmd_on_t c;
    memset(&c, 0, sizeof(c));
    c.held = held;
    c.asked = s_on_asked;
    c.now = *now;
    c.now.offs = s_offs;
    c.now.edits = s_edits;
    const cmd_on_verdict_t v = cmd_on_judge(&c);
    if (v == CMD_ON_HELD) {
        out->alert = TR(ALERT_STOP_HELD);
        out->stop = true;
        return false;
    }
    const ui_text_id_t say = cmd_say_on(v, &c, false, false);
    if (say != TX_COUNT) {
        out->alert = ui_tr(say);
        out->stop = say == TX_ALERT_STOP_HELD;
    }
    return v == CMD_ON_GO;
}

/**
 * @brief The example's servo in place of the model's load: SIM_EX_REST_A
 *        at rest, SIM_EX_MOVE_A more while the horn travels at
 *        SIM_EX_DEG_PER_S, falling off with SIM_EX_TAU_S once it stands.
 *        The voltage drops over the source's SUPPLY_SIM_SOURCE_OHMS; the
 *        current stays under the limit, so the supply holds CV.
 * @param step_s the step, s
 */
static void example_load(float step_s)
{
    const float gap = s_horn_goal - s_horn;
    const float most = SIM_EX_DEG_PER_S * step_s;
    const bool moving = fabsf(gap) > 0.5f;
    s_horn += (gap > most) ? most : (gap < -most) ? -most : gap;
    s_rise = moving ? SIM_EX_MOVE_A : s_rise * expf(-step_s / SIM_EX_TAU_S);
    if (!s_st.output) {
        return;
    }
    s_st.i = SIM_EX_REST_A + s_rise;
    s_st.v = s_sim.set_v - s_st.i * SUPPLY_SIM_SOURCE_OHMS;
    s_st.p = s_st.v * s_st.i;
    s_st.mode = SUPPLY_MODE_CV;
}

/**
 * @brief supply_real_follow() (panel_supply.c): SETUP's PD mini, its enable,
 *        pins and baud rate.  A change under a live output switches it off.
 * @param now_ms the clock, ms
 * @param out    takes the alert of a change under a live output
 */
static void follow_setup(uint32_t now_ms, sim_supply_out_t *out)
{
    const bool real = settings_get_bool(SET_PDMINI_EN);
    /* publish_pdmini()'s word. */
    const uint32_t wiring =
        (real ? 1u << 24 : 0u)
        | ((uint32_t)(settings_get_int(SET_PDMINI_TX) + 1) & 0xFFu) << 16
        | ((uint32_t)(settings_get_int(SET_PDMINI_RX) + 1) & 0xFFu) << 8
        | ((uint32_t)settings_get_int(SET_PDMINI_BAUD) & 0xFFu);
    if (s_wiring_read && wiring != s_wiring) {
        ++s_edits;
        if (s_on && (real || s_real)) {
            supply_switch(false, now_ms);
            out->alert = real == s_real ? TR(ALERT_PDMINI_WIRING)
                                        : TR(ALERT_SUPPLY_CHANGED);
        }
    }
    s_wiring = wiring;
    s_real = real;
    s_wiring_read = true;
}

/**
 * @brief The reading of the step: the example's servo on its PD mini, the
 *        panel's model without a PD mini, and nothing from a PD mini that no
 *        IOmcu can reach (supply_link_state()).
 * @param step_s the step, s
 */
static void reading(float step_s)
{
    supply_sim_step(&s_sim, step_s, &s_st);
    if (s_real && s_example) {
        example_load(step_s);
    } else if (s_real) {
        s_st.online = false;
        s_st.mode = SUPPLY_MODE_OFF;
        s_st.ok = 0u;
        s_st.v = s_st.i = s_st.p = 0.0f;
    }
}

/**
 * @brief supply_step() (panel_supply.c) with the model.
 * @param step_s the step, s
 * @param now_ms the clock, ms
 * @param out    takes a trip's or a silent supply's alert and the error
 */
static void step(float step_s, uint32_t now_ms, sim_supply_out_t *out)
{
    reading(step_s);
    if (s_on && !s_st.online) {
        /* supply_reading_fault(): a supply that does not answer. */
        supply_switch(false, now_ms);
        out->alert = TR(ALERT_SUPPLY_SILENT);
        out->error = true;
    }
    s_st.taken_ms = now_ms;
    s_st.stamped = true;
    if (s_st.output) {
        if (s_fresh) {
            supply_reset_peaks(&s_st);
            s_fresh = false;
        } else {
            supply_track_peaks(&s_st);
        }
    }
    const supply_trip_kind_t trip =
        supply_trip_step(&s_trip, &s_lim, &s_st, step_s);
    if (trip != SUPPLY_TRIP_NONE) {
        queue_sample();
        supply_switch(false, now_ms);
        s_st.trip = (uint8_t)trip;
        const unsigned milli = (unsigned)lroundf(
            ((trip == SUPPLY_TRIP_CURRENT) ? s_lim.trip_i : s_lim.trip_v)
            * 1000.0f);
        snprintf(s_line, sizeof(s_line), TR(ALERT_SUPPLY_TRIP),
                 milli / 1000u, (milli % 1000u) / 10u,
                 (trip == SUPPLY_TRIP_CURRENT) ? "A" : "V");
        out->alert = s_line;
        out->error = true;      /* supply_error_cut() */
    }
    supply_count_totals(&s_st, step_s);
    queue_sample();
}

sim_supply_out_t sim_supply_pass(uint32_t now_ms, const cmd_on_counts_t *now,
                                 bool held)
{
    sim_supply_out_t out = { NULL, false, false };
    follow_setup(now_ms, &out);
    /* poll_far_end() with the link down: the model is the meter. */
    const sense_link_meter_t none = { 0 };
    (void)servo_source_step(&s_src, now_ms, false, 0u, &none);
    /* supply_follow_stops(), then supply_service(). */
    if (now->stops != s_stops_served) {
        s_stops_served = now->stops;
        supply_switch(false, now_ms);
    }
    if (s_off_request) {
        s_off_request = false;
        supply_switch(false, now_ms);
    }
    follow_set();
    if (s_on_request) {
        s_on_request = false;
        if (on_judged(now, held, &out)) {
            supply_switch(true, now_ms);
        }
    }
    const uint32_t since = (uint32_t)(now_ms - s_step_ms);
    if (since >= SIM_SUPPLY_STEP_MS) {
        s_step_ms = now_ms;
        const float step_s = (float)since / 1000.0f;
        step(step_s > 1.0f ? 1.0f : step_s, now_ms, &out);
    }
    return out;
}

bool sim_supply_take(supply_state_t *out, uint32_t *changes)
{
    *changes = sim_supply_changes();
    if (s_q_count == 0) {
        return false;
    }
    *out = s_q[s_q_head];
    s_q_head = (s_q_head + 1) % SIM_SUPPLY_Q;
    --s_q_count;
    return true;
}

uint32_t sim_supply_changes(void)
{
    /* The example's INA3221 is a meter change of its own. */
    return servo_source_changes(&s_src) + (s_example ? 1u : 0u);
}

servo_source_id_t sim_supply_source(void)
{
    /* The carrier's INA3221 is soldered: SETUP cannot take it out. */
    return s_example ? SERVO_SOURCE_INA3221 : servo_source_id(&s_src);
}

uint32_t sim_supply_offs(void)
{
    return s_offs;
}

bool sim_supply_on(void)
{
    return s_on;
}

bool sim_supply_live_or_coming(void)
{
    return s_on || s_on_request;
}

bool sim_supply_real(void)
{
    return s_real;
}

void sim_supply_example(bool on)
{
    s_example = on;
}

void sim_supply_horn(float deg)
{
    s_horn_goal = deg;
}

float sim_supply_amps(void)
{
    return s_st.output ? s_st.i : 0.0f;
}

float sim_supply_volts(void)
{
    return s_st.output ? s_st.v : 0.0f;
}
