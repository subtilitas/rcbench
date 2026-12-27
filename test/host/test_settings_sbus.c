/**
 * @file
 * @brief The two S.BUS scales: sbus_in_scale (the RECEIVER screen's, in no
 *         category) and sbus_out_scale (the SERVO list's S.BUS scale row),
 *         their keys, ranges and order, which is protocols/sbus's sbus_scale_t.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus.h"
#include "sbus.h"
#include "settings_rig.h"

TEST_CASE(the_two_scales_are_settings_in_the_order_of_the_protocol)
{
    const setting_def_t *out = settings_def(SET_SBUS_OUT_SCALE);
    const setting_def_t *in = settings_def(SET_SBUS_IN_SCALE);

    CHECK_STR_EQ(out->key, "sbus_out_scale");
    CHECK_STR_EQ(in->key, "sbus_in_scale");
    /* The output's is a choice on the SERVO list, kept with the list's other
     * rows; the input's is the RECEIVER screen's own. */
    CHECK_EQ(out->type, SET_TYPE_ENUM);
    CHECK_EQ(out->cat, SET_CAT_SERVO);
    CHECK_EQ(in->cat, SET_CAT_COUNT);
    CHECK_EQ(out->option_count, (int)SBUS_SCALE_COUNT);
    CHECK_FEQ(in->max, (float)(SBUS_SCALE_COUNT - 1));
    for (int i = 0; i < (int)SBUS_SCALE_COUNT; ++i) {
        CHECK_STR_EQ(out->options[i], sbus_scale_name((sbus_scale_t)i));
    }
}

TEST_CASE(the_output_scale_starts_at_futaba_and_goes_back_with_its_category)
{
    fresh_model();
    CHECK_EQ(settings_get_int(SET_SBUS_OUT_SCALE), (int)SBUS_SCALE_DEFAULT);
    settings_set(SET_SBUS_OUT_SCALE, 2.0f);
    CHECK_EQ(settings_get_int(SET_SBUS_OUT_SCALE), 2);
    CHECK_STR_EQ(settings_label(SET_SBUS_OUT_SCALE), "S.BUS scale");
    /* A value past the options never reaches the IOmcu as a scale of 3. */
    settings_set(SET_SBUS_OUT_SCALE, 9.0f);
    CHECK(settings_get_int(SET_SBUS_OUT_SCALE) < (int)SBUS_SCALE_COUNT);
    settings_reset(SET_CAT_SERVO);
    CHECK_EQ(settings_get_int(SET_SBUS_OUT_SCALE), 0);
}

TEST_CASE(the_receiver_bus_setting_takes_ppm_as_8_and_nothing_past_it)
{
    fresh_model();
    CHECK_EQ(settings_get_int(SET_RX_BUS), 1);          /* S.BUS by default */
    settings_set(SET_RX_BUS, (float)((unsigned)RXBUS_PPM + 1u));
    CHECK_EQ(settings_get_int(SET_RX_BUS), 8);
    CHECK_EQ(rxbus_resolve((unsigned)settings_get_int(SET_RX_BUS)), RXBUS_PPM);
    /* A value past it is held at 8, and a panel that did not know it would
     * resolve it to S.BUS. */
    settings_set(SET_RX_BUS, 9.0f);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 8);
    CHECK_EQ(rxbus_resolve(9u), RXBUS_SBUS);
    settings_set(SET_RX_BUS, 0.0f);
    CHECK_EQ(settings_get_int(SET_RX_BUS), (int)RXBUS_CHOICE_AUTO);
}

TEST_CASE(the_output_scale_is_a_safe_only_setting)
{
    CHECK(settings_safe_only(SET_SBUS_OUT_SCALE));
    CHECK(!settings_safe_only(SET_SBUS_IN_SCALE));
    CHECK(!settings_safe_only(SET_SBUS_ID));
    CHECK(!settings_safe_only(SET_SBUS_CH17));
}

int main(void)
{
    RUN(the_two_scales_are_settings_in_the_order_of_the_protocol);
    RUN(the_output_scale_starts_at_futaba_and_goes_back_with_its_category);
    RUN(the_receiver_bus_setting_takes_ppm_as_8_and_nothing_past_it);
    RUN(the_output_scale_is_a_safe_only_setting);
    return test_summary("settings_sbus");
}
