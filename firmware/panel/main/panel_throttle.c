/**
 * @file
 * @brief The throttle asked and the throttle sent, the limit while
 *        balancing between them; see panel_throttle.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_throttle.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "link_pages_control.h"
#include "outputs.h"
#include "panel_bench.h"
#include "panel_control_settings.h"

/** @brief Hundredths of a percent in one unit of OUT_SPAN. */
#define SPAN_STEP (LINK_THROTTLE_MAX / OUT_SPAN)

/** @brief Guards s_ref: three values that belong together. */
static portMUX_TYPE s_ref_mux = portMUX_INITIALIZER_UNLOCKED;
/** @brief The BASELINE run that stands, guarded by s_ref_mux. */
static rpm_limit_ref_t s_ref;
/** @brief The limit.  Control task only. */
static rpm_limit_t s_limit;
/** @brief What the last pass or command sent.  Control task only. */
static rpm_limit_out_t s_sent;

void throttle_limit_init(void)
{
    rpm_limit_init(&s_limit);
    s_sent = (rpm_limit_out_t){ 0 };
}

/**
 * @brief The limit's step on what is asked now, its output into
 *        s_throttle_hundredths.
 */
static void limit_step(void)
{
    rpm_limit_in_t in = {
        .on = control_settings()->bal_limit,
        .armed = outputs_armed(&s_out),
        .whole = s_throttle_ask.whole,
        .asked = s_throttle_ask.hundredths,
    };
    taskENTER_CRITICAL(&s_ref_mux);
    in.ref = s_ref;
    taskEXIT_CRITICAL(&s_ref_mux);
    rpm_limit_step(&s_limit, &in, &s_sent);
    s_throttle_hundredths = s_sent.out;
}

/** @brief The throttle sent, into the bank's channel. */
static void to_bank(void)
{
    (void)outputs_set(&s_out, PANEL_CH_THROTTLE,
                      (uint16_t)((s_throttle_hundredths + SPAN_STEP / 2u)
                                 / SPAN_STEP),
                      now_ms());
}

void throttle_ask(float pct, bool whole)
{
    uint16_t h = 0u;                       /* NaN counts as 0 */
    if (pct >= 100.0f) {
        h = (uint16_t)LINK_THROTTLE_MAX;
    } else if (pct > 0.0f) {
        h = (uint16_t)((pct * 100.0f) + 0.5f);
    }
    s_throttle_ask = (throttle_ask_t){ .hundredths = h, .whole = whole };
    limit_step();
    to_bank();
}

void throttle_limit_service(void)
{
    const uint16_t before = s_throttle_hundredths;
    limit_step();
    if (s_throttle_hundredths != before) {
        to_bank();
    }
}

void throttle_limit_view(rpm_limit_out_t *out)
{
    *out = s_sent;
    out->out = outputs_role_armed(&s_out, OUT_ROLE_THROTTLE)
                   ? s_throttle_hundredths : 0u;
}

void throttle_limit_reference(const rpm_limit_ref_t *ref)
{
    taskENTER_CRITICAL(&s_ref_mux);
    s_ref = *ref;
    taskEXIT_CRITICAL(&s_ref_mux);
}
